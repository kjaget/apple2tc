#!/bin/bash
# Test of tools/re/kb.py on synthetic disk images. Needs no EOS files and no build.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
kb="$here/../tools/re/kb.py"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

python3 - "$tmp" <<'PY'
import sys
out = sys.argv[1]
size = 143360
a = bytearray((i // 256 * 7 + i) & 0xFF for i in range(size))
a[0x1100:0x1200] = bytes(256)          # track 01, logical sector 01
a[0x2F00:0x3000] = bytes([0xA5]) * 256 # track 02, logical sector 0F
open(out + "/a.dsk", "wb").write(bytes(a))
open(out + "/b.dsk", "wb").write(bytes(size))
PY

fail() { echo "FAIL: $*" >&2; exit 1; }

# T1 checks 1-13.
set +e; "$kb" init --kb "$tmp/kb" x="$tmp/a.dsk" y="$tmp/b.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 0 ] || fail "init exited $rc, expected 0: $(cat "$tmp/out")"

sec="$tmp/kb/sectors.tsv"
[ "$(wc -l < "$sec")" -eq 1121 ] || fail "sectors.tsv has $(wc -l < "$sec") lines, expected 1121"

header=$'disk\ttrack\tsector\tphys\toffset\thash\tfill\tclass\toverlay\tconfidence\tevidence'
[ "$(head -n 1 "$sec")" = "$header" ] || fail "sectors.tsv header is wrong"

row=$(awk -F'\t' '$1=="x" && $2=="01" && $3=="01"' "$sec")
[ "$(echo "$row" | cut -f4)" = "0D" ] || fail "x T01 S01 phys is not 0D: $row"
[ "$(echo "$row" | cut -f5)" = "01100" ] || fail "x T01 S01 offset is not 01100: $row"
[ "$(echo "$row" | cut -f7)" = "00" ] || fail "x T01 S01 fill is not 00: $row"

row=$(awk -F'\t' '$1=="x" && $2=="02" && $3=="0F"' "$sec")
[ "$(echo "$row" | cut -f7)" = "A5" ] || fail "x T02 S0F fill is not A5: $row"

row=$(awk -F'\t' '$1=="x" && $2=="00" && $3=="00"' "$sec")
[ "$(echo "$row" | cut -f7)" = "-" ] || fail "x T00 S00 fill is not -: $row"

ycount=$(awk -F'\t' '$1=="y" && $7=="00"' "$sec" | wc -l)
[ "$ycount" -eq 560 ] || fail "y rows with fill 00: $ycount, expected 560"

want_hash=$(head -c 256 "$tmp/a.dsk" | sha256sum | cut -c1-16)
got_hash=$(awk -F'\t' '$1=="x" && $2=="00" && $3=="00"' "$sec" | cut -f6)
[ "$got_hash" = "$want_hash" ] || fail "x T00 S00 hash $got_hash, expected $want_hash"

disks="$tmp/kb/disks.tsv"
[ "$(wc -l < "$disks")" -eq 3 ] || fail "disks.tsv does not have 3 lines"
want_sha=$(sha256sum "$tmp/a.dsk" | cut -c1-64)
awk -F'\t' -v s="$want_sha" '$1=="x" && $4==s {found=1} END {exit !found}' "$disks" \
  || fail "disks.tsv does not hold the sha256 of a.dsk for x"

for f in loads.tsv overlays.tsv labels.tsv vars.tsv; do
  [ "$(wc -l < "$tmp/kb/$f")" -eq 1 ] || fail "$f does not have exactly one line"
done
[ "$(head -n 1 "$tmp/kb/loads.tsv")" = $'recording\tcycle\tdisk\ttrack\tsector\tram_lo\tram_hi\tbank\tevidence' ] \
  || fail "loads.tsv header is wrong"
[ "$(head -n 1 "$tmp/kb/overlays.tsv")" = $'overlay\tcontent_hash\tram_lo\tram_hi\tbank\tsource_sectors\tevidence' ] \
  || fail "overlays.tsv header is wrong"
[ "$(head -n 1 "$tmp/kb/labels.tsv")" = $'key\tkind\tname\tconfidence\tevidence\tcomment' ] \
  || fail "labels.tsv header is wrong"
[ "$(head -n 1 "$tmp/kb/vars.tsv")" = $'addr\twidth\tname\tmeaning\tconfidence\tevidence' ] \
  || fail "vars.tsv header is wrong"

before=$(sha256sum "$sec")
set +e; "$kb" init --kb "$tmp/kb" x="$tmp/a.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 1 ] || { echo "FAIL: second init exited $rc, expected 1" >&2; exit 1; }
grep -q 'refusing to overwrite' "$tmp/out" || fail "second init did not say 'refusing to overwrite'"
[ "$(sha256sum "$sec")" = "$before" ] || fail "second init changed sectors.tsv"

short="$tmp/short.dsk"
head -c 1000 "$tmp/a.dsk" > "$short"
set +e; "$kb" init --kb "$tmp/fresh" x="$short" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 1 ] || fail "1000-byte init exited $rc, expected 1"
[ ! -e "$tmp/fresh" ] || fail "1000-byte init created the knowledge-base directory"

set +e; "$kb" init --kb "$tmp/dup" x="$tmp/a.dsk" x="$tmp/b.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 2 ] || fail "duplicate id exited $rc, expected 2"

# T2 checks 14-18: check.
kbdir="$tmp/kb"
set +e; "$kb" check --kb "$kbdir" x="$tmp/a.dsk" y="$tmp/b.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 0 ] || fail "check exited $rc, expected 0: $(cat "$tmp/out")"
[ "$(grep -c '^OK ' "$tmp/out")" -eq 2 ] || fail "check did not print two OK lines: $(cat "$tmp/out")"

cp "$tmp/a.dsk" "$tmp/a2.dsk"
printf '\x01' | dd of="$tmp/a2.dsk" bs=1 seek=5000 conv=notrunc status=none
set +e; "$kb" check --kb "$kbdir" x="$tmp/a2.dsk" y="$tmp/b.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 1 ] || fail "check on a changed image exited $rc, expected 1"
grep -q '^MISMATCH x' "$tmp/out" || fail "check on a changed image did not print MISMATCH x"

set +e; "$kb" check --kb "$kbdir" x="$tmp/a.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 2 ] || fail "check with a disk missing exited $rc, expected 2"

cp -r "$kbdir" "$tmp/kb-class"
sed -i '2s/unread/code/' "$tmp/kb-class/sectors.tsv"
set +e; "$kb" check --kb "$tmp/kb-class" x="$tmp/a.dsk" y="$tmp/b.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 0 ] || fail "check after a class change exited $rc, expected 0"

cp -r "$kbdir" "$tmp/kb-hash"
sed -i '2s/\t[0-9a-f]\{16\}\t/\t0000000000000000\t/' "$tmp/kb-hash/sectors.tsv"
cmp -s "$kbdir/sectors.tsv" "$tmp/kb-hash/sectors.tsv" && fail "test could not change the hash of row 2"
set +e; "$kb" check --kb "$tmp/kb-hash" x="$tmp/a.dsk" y="$tmp/b.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 1 ] || fail "check after a hash change exited $rc, expected 1"
grep -q '^MISMATCH x T' "$tmp/out" || fail "check after a hash change did not print MISMATCH x T"

echo "re-kb-test: ok"
