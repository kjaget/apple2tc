#!/bin/bash
# Tests of tools/re/routines.py (P7 T1: routines and the call graph from memory
# images). Synthetic images built here, and dos33.dsk run with --access-map.
# Each section writes only in its own temporary directory.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
routines="$here/../tools/re/routines.py"
kb_py="$here/../tools/re/kb.py"
a2run=$build/tools/a2run/a2run
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$here"

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- (a) synthetic images ---
# Main RAM (every instruction below has the X flag unless it says otherwise):
#   0300 main: JSR 0400, 0500, 0600, 0700, 0A00, 0D00, 0F00; RTS (reset vector)
#   0400 LDA $0200; RTS                 called from 0300 and 0600
#   0500 JMP $0400                      tail jump into another entry
#   0600 JSR $0400; LDA #0; BEQ +1; NOP; RTS   both arms of the branch ran
#   0700 JMP ($0800)  -> 0900 RTS       0900 is reached only through JMP (ind)
#   0A00 BRK; list 01 12, 02, FF; RTS   0B00 matches its dispatch check, 0C00 not
#   0D00 JSR $D000; RTS                 D000 in bank 1: STA $C030; in bank 2: LDA $C000
#   0E00 STA $2000; LDA $C000; STA ($06),Y; RTS
#   0F00 JSR $0E00; JSR $1000; RTS      1000 never ran: JSR $1100; RTS; 1100: RTS (no routine: its JSR never ran)
python3 - "$tmp" <<'PY' || fail "could not build the synthetic images"
import os
import sys

work = sys.argv[1]
os.makedirs(os.path.join(work, 'syn'))
ram = bytearray(65536)
lc = bytearray(16384)
acc = bytearray(65536)

def put(addr, data, flagged):
    ram[addr:addr + len(data)] = bytes(data)
    for offset in flagged:
        acc[addr + offset] = 1

put(0x300, [0x20, 0, 4, 0x20, 0, 5, 0x20, 0, 6, 0x20, 0, 7, 0x20, 0, 0x0A, 0x20, 0, 0x0D,
            0x20, 0, 0x0F, 0x60], [0, 3, 6, 9, 12, 15, 18, 21])
put(0x400, [0xAD, 0, 2, 0x60], [0, 3])
put(0x500, [0x4C, 0, 4], [0])
put(0x600, [0x20, 0, 4, 0xA9, 0, 0xF0, 1, 0xEA, 0x60], [0, 3, 5, 7, 8])
put(0x700, [0x6C, 0, 8], [0])
put(0x800, [0, 9], [])
put(0x900, [0x60], [0])
put(0xA00, [0x00, 0x01, 0x12, 0x02, 0xFF, 0x60], [0, 5])
put(0xB00, [0xA9, 1, 0x60, 0], [0, 2])
put(0xC00, [0xA9, 2, 0x60, 0], [0, 2])
put(0xD00, [0x20, 0, 0xD0, 0x60], [0, 3])
put(0xE00, [0x8D, 0, 0x20, 0xAD, 0, 0xC0, 0x91, 6, 0x60], [0, 3, 6, 8])
put(0xF00, [0x20, 0, 0x0E, 0x20, 0, 0x10, 0x60], [0, 3, 6])
put(0x1000, [0x20, 0, 0x11, 0x60], [])
put(0x1100, [0x60], [])
lc[0:4] = bytes([0x8D, 0x30, 0xC0, 0x60])          # bank 1 $D000: STA $C030; RTS
acc[0xC000] = acc[0xC003] = 1
lc[0x1000:0x1004] = bytes([0xAD, 0x00, 0xC0, 0x60])  # bank 2 $D000: LDA $C000; RTS
acc[0xD000] = acc[0xD003] = 1
lc[0x3FFC:0x3FFE] = bytes([0x00, 0x03])            # reset vector -> $0300

def write(image, ram, lc, acc):
    base = os.path.join(work, 'syn', image)
    for ext, data in (('ram', ram), ('lc', lc), ('acc', acc)):
        with open(f'{base}.{ext}', 'wb') as f:
            f.write(bytes(data))

write('s1', ram, lc, acc)
ram2 = bytearray(ram)
ram2[0x402] = 0x03                                  # s2: 0400 reads $0300 and not $0200
write('s2', ram2, lc, acc)

with open(os.path.join(work, 'ops.tsv'), 'w', newline='\n') as f:
    f.write('op\tlen_min\tclass\n01\t2\tdraw\n02\t1\tsound\n')
with open(os.path.join(work, 'dispatch.tsv'), 'w', newline='\n') as f:
    f.write('op\taddr\tbank\tcheck\tevidence\n'
            '01\t0B00\t-\tA9016000\ttest\n'
            '02\t0C00\t-\tDEADBEEF\ttest\n')
with open(os.path.join(work, 'entries.txt'), 'w', newline='\n') as f:
    f.write('# a given entry\n0E00\n')
with open(os.path.join(work, 'syn', 'static.txt'), 'w', newline='\n') as f:
    f.write('s1\n')
PY

scan() {
  python3 "$routines" scan --image "$tmp/syn/s1" --oplists "$tmp/ops.tsv" \
    --dispatch "$tmp/dispatch.tsv" "$@"
}
scan >"$tmp/scan.out" || fail "scan exited with status $?"
scan --entries "$tmp/entries.txt" >"$tmp/scan-given.out" || fail "scan --entries"
scan --static >"$tmp/scan-static.out" || fail "scan --static"

has() {   # has FILE TEXT: an exact line (fields tab-separated, written with %b)
  grep -qxF -- "$(printf '%b' "$2")" "$1" || {
    cat "$1" >&2
    fail "missing line in $1: $2"
  }
}
lacks() {
  if grep -qxF -- "$(printf '%b' "$2")" "$1"; then fail "unexpected line in $1: $2"; fi
}

# entries and their kinds
has "$tmp/scan.out" 'R\t0300\t-\tobs\tvector\t22\t'"$(python3 - <<'PY'
import hashlib
data = bytes([0x20,0,4,0x20,0,5,0x20,0,6,0x20,0,7,0x20,0,0x0A,0x20,0,0x0D,0x20,0,0x0F,0x60])
print(hashlib.sha256(data).hexdigest()[:8])
PY
)"'\t-'
has "$tmp/scan.out" 'R\t0400\t-\tobs\tjsr\t4\t'"$(python3 -c "
import hashlib
print(hashlib.sha256(bytes([0xAD,0,2,0x60])).hexdigest()[:8])")"'\t-'
grep -q $'^R\t0500\t-\tobs\tjsr\t3\t' "$tmp/scan.out" || fail "0500 is not a jsr entry"
grep -q $'^R\t0700\t-\tobs\tjsr\t3\t' "$tmp/scan.out" || fail "0700 is not a jsr entry"
grep -q $'^R\t0900\t-\tobs\torphan\t1\t' "$tmp/scan.out" || fail "0900 is not an orphan"
grep -q $'^R\t0B00\t-\tobs\tdispatch\t3\t' "$tmp/scan.out" || fail "0B00 is not a dispatch entry"
grep -q $'^R\t0C00\t-\tobs\torphan\t3\t' "$tmp/scan.out" || fail "0C00 (check differs) is not an orphan"
grep -q $'^R\t0E00\t-\tobs\tgiven,jsr\t9\t' "$tmp/scan-given.out" || fail "0E00 is not given and jsr"
grep -q $'^R\t0600\t-\tobs\tjsr\t9\t' "$tmp/scan.out" || fail "0600 body is not 9 bytes (both branch arms)"
grep -q $'^R\tD000\t1\tobs\tjsr\t4\t[0-9a-f]*\tspeaker$' "$tmp/scan.out" || fail "D000 bank 1 routine"
grep -q $'^R\tD000\t2\tobs\tjsr\t4\t[0-9a-f]*\tkbd$' "$tmp/scan.out" || fail "D000 bank 2 routine"
# edges
has "$tmp/scan.out" 'E\t0300\t-\tjsr\t0400:-'
has "$tmp/scan.out" 'E\t0600\t-\tjsr\t0400:-'
has "$tmp/scan.out" 'E\t0500\t-\tjmp\t0400:-'
has "$tmp/scan.out" 'E\t0400\t-\tr\t0200'
has "$tmp/scan.out" 'E\t0A00\t-\tlist\t0A01:-'
has "$tmp/scan.out" 'E\t0A00\t-\top\top:01'
has "$tmp/scan.out" 'E\t0A00\t-\top\top:02'
has "$tmp/scan.out" 'E\t0A00\t-\topr\t0B00:-'
lacks "$tmp/scan.out" 'E\t0A00\t-\topr\t0C00:-'
has "$tmp/scan.out" 'E\t0D00\t-\tjsr\tD000:1'
has "$tmp/scan.out" 'E\t0D00\t-\tjsr\tD000:2'
has "$tmp/scan.out" 'E\t0E00\t-\tw\t2000'
has "$tmp/scan.out" 'E\t0E00\t-\tio\tC000'
has "$tmp/scan.out" 'E\t0E00\t-\tind\tzp:06'
has "$tmp/scan.out" 'E\tD000\t1\tio\tC030'
# own tags (0A00 gets its op classes from its list)
grep -q $'^R\t0E00\t-\t.*\thgr,ind,kbd$' "$tmp/scan.out" || fail "own tags of 0E00"
grep -q $'^R\t0A00\t-\t.*\top:draw,op:sound$' "$tmp/scan.out" || fail "own tags of 0A00"
grep -q $'^R\t0F00\t-\t.*\t-$' "$tmp/scan.out" || fail "0F00 has no own tags"
# --static adds the routines that never ran, and nothing else changes
grep -q $'^R\t1000\t-\tstatic\tjsr\t0\t' "$tmp/scan.out" || fail "1000 without --static"
grep -q $'^R\t1000\t-\tstatic\tjsr\t4\t' "$tmp/scan-static.out" || fail "1000 with --static"
grep -q $'^R\t1100' "$tmp/scan-static.out" && fail "1100 (its JSR never ran) with --static"
grep -q $'^R\t1100' "$tmp/scan.out" && fail "1100 without --static"
lacks "$tmp/scan-static.out" 'E\t1000\t-\tjsr\t1100:-'

# collect: two images, ram: keys (the code is not on dos33.dsk)
python3 "$kb_py" init --kb "$tmp/kb" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init"
mkdir "$tmp/work"
for ext in ram lc acc; do
  cp "$tmp/syn/s1.$ext" "$tmp/work/s1.$ext"
  cp "$tmp/syn/s2.$ext" "$tmp/work/s2.$ext"
done
collect() {   # collect KB [-j N] ...
  local kb=$1
  shift
  python3 "$routines" collect --work "$tmp/work" --kb "$kb" --oplists "$tmp/ops.tsv" \
    --dispatch "$tmp/dispatch.tsv" "$@" "d1=../dsk/dos33.dsk"
}
collect "$tmp/kb" -j 1 2>"$tmp/collect.err" || fail "collect -j 1"
cp -r "$tmp/kb" "$tmp/kb2"
rm "$tmp/kb2/routines.tsv" "$tmp/kb2/calls.tsv"
collect "$tmp/kb2" -j 2 2>/dev/null || fail "collect -j 2"
cmp -s "$tmp/kb/routines.tsv" "$tmp/kb2/routines.tsv" || fail "routines.tsv differs with -j 2"
cmp -s "$tmp/kb/calls.tsv" "$tmp/kb2/calls.tsv" || fail "calls.tsv differs with -j 2"
head -1 "$tmp/kb/routines.tsv" | cmp -s - <(printf '%s\n' \
  "key	ram	bank	seen	entry	bytes	variants	images	image	own	tags	subsys	confidence	evidence	comment") ||
  fail "routines.tsv header"
head -1 "$tmp/kb/calls.tsv" | cmp -s - <(printf 'from\tkind\tto\timages\n') || fail "calls.tsv header"
# 0400 differs between the images: two ram: keys (the hash is in the key), one image each
[ "$(awk -F'\t' '$2 == "0400" && $7 == 1 && $8 == 1' "$tmp/kb/routines.tsv" | wc -l)" -eq 2 ] ||
  fail "0400 should be two routines of one image each"
awk -F'\t' '$2 == "0300" && $7 == 1 && $8 == 2' "$tmp/kb/routines.tsv" | grep -q . ||
  fail "0300 should have one variant over two images"
# closure: 0300 reaches everything through jsr edges, 0F00 inherits the tags of 0E00
f00=$(awk -F'\t' '$2 == "0F00" {print $10 "|" $11}' "$tmp/kb/routines.tsv")
[ "$f00" = "-|hgr,ind,kbd" ] || fail "closure tags of 0F00: $f00"
tags300=$(awk -F'\t' '$2 == "0300" {print $11}' "$tmp/kb/routines.tsv")
[ "$tags300" = "hgr,ind,kbd,op:draw,op:sound,speaker" ] || fail "closure tags of 0300: $tags300"
# 0A00 reaches 0B00 over an opr edge; 0A00's tags include its op classes
tags_a00=$(awk -F'\t' '$2 == "0A00" {print $11}' "$tmp/kb/routines.tsv")
[ "$tags_a00" = "op:draw,op:sound" ] || fail "closure tags of 0A00: $tags_a00"
# calls.tsv: one row per edge, with the number of images
k300=$(awk -F'\t' '$2 == "0300" {print $1}' "$tmp/kb/routines.tsv")
k400_s1=$(awk -F'\t' '$2 == "0400" && $9 == "s1" {print $1}' "$tmp/kb/routines.tsv")
grep -q "^$k300"$'\tjsr\t'"$k400_s1"$'\t1$' "$tmp/kb/calls.tsv" || fail "calls.tsv jsr row of 0300 to 0400"
grep -q "^$k300"$'\tjsr\t'"$(awk -F'\t' '$2 == "0500" {print $1}' "$tmp/kb/routines.tsv")"$'\t2$' \
  "$tmp/kb/calls.tsv" || fail "calls.tsv jsr row of 0300 to 0500 (two images)"
grep -q $'\tlist\tram:0A01\t' "$tmp/kb/calls.tsv" || fail "calls.tsv list row"
grep -q $'\top\top:01\t2$' "$tmp/kb/calls.tsv" || fail "calls.tsv op row"

# the hand columns survive; a row with hand content and a vanished key is stale
python3 - "$tmp/kb/routines.tsv" <<'PY' || fail "could not set a hand column"
import sys
path = sys.argv[1]
lines = open(path, encoding='utf-8').read().split('\n')
out = []
for line in lines:
    cols = line.split('\t')
    if len(cols) == 15 and cols[1] == '0E00':
        cols[11:15] = ['draw', 'observed', 'test run', 'writes the screen']
    out.append('\t'.join(cols))
out.insert(-1, '\t'.join(['ram:9999:-:DEADBEEF', '9999', '-', 'obs', 'jsr', '1', '1', '1',
                          's1', '-', '-', 'gone', 'hypothesis', 'test', 'vanished']))
open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
PY
collect "$tmp/kb" -j 1 2>"$tmp/collect2.err" || fail "collect (second run)"
cp "$tmp/kb/routines.tsv" "$tmp/second.tsv"
cp "$tmp/kb/calls.tsv" "$tmp/second-calls.tsv"
grep -q $'\t0E00\t-\tobs\t.*\tdraw\tobserved\ttest run\twrites the screen$' "$tmp/second.tsv" ||
  fail "hand columns were not kept by collect"
grep -q $'^ram:9999:-:DEADBEEF\t' "$tmp/second.tsv" || fail "the stale row was dropped"
grep -q '1 stale' "$tmp/collect2.err" || fail "stale rows were not counted"
collect "$tmp/kb" -j 1 2>/dev/null || fail "collect (third run)"
cmp -s "$tmp/second.tsv" "$tmp/kb/routines.tsv" || fail "collect is not idempotent (routines.tsv)"
cmp -s "$tmp/second-calls.tsv" "$tmp/kb/calls.tsv" || fail "collect is not idempotent (calls.tsv)"
# --static-images: s1 gets the static routines, s2 does not
collect "$tmp/kb2" -j 2 --static-images "$tmp/syn/static.txt" 2>/dev/null || fail "collect --static-images"
awk -F'\t' '$2 == "1000" && $8 == 1 && $9 == "s1"' "$tmp/kb2/routines.tsv" | grep -q . ||
  fail "1000 should be found in s1 only"

# --- (b) dos33.dsk: a real image, 300 frames ---
printf '299\n' >"$tmp/frames.txt"
mkdir "$tmp/d33"
"$a2run" --disk1=../dsk/dos33.dsk --frames=300 --snapshot-frames="$tmp/frames.txt" \
  --snapshot-dir="$tmp/d33" --access-map >/dev/null 2>"$tmp/a2run.err" ||
  fail "a2run --access-map exited with status $?"
python3 "$kb_py" init --kb "$tmp/kb33" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init"
python3 "$routines" collect --work "$tmp/d33" --kb "$tmp/kb33" "d1=../dsk/dos33.dsk" \
  2>"$tmp/d33.err" || fail "collect of the dos33.dsk snapshot"
nroutines=$(($(wc -l <"$tmp/kb33/routines.tsv") - 1))
nedges=$(($(wc -l <"$tmp/kb33/calls.tsv") - 1))
[ "$nroutines" -ge 1 ] || fail "no routines in the dos33.dsk snapshot"
awk -F'\t' '$2 == "jsr"' "$tmp/kb33/calls.tsv" | grep -q . || fail "no jsr edge in the dos33.dsk snapshot"
grep -q $'^d1:' "$tmp/kb33/routines.tsv" || fail "no routine with a disk coordinate in dos33.dsk"

# --- (c) near placement: a page that is a dos33.dsk sector with bytes changed ---
# An unreached routine (an orphan) sits in a page that holds a disk sector with a
# few bytes changed in every quarter. pa1 and pa2 change different bytes (at most
# 16): the routine is keyed by the sector coordinate in both. pb changes 17 bytes:
# not placed, so a ram: key.
mkdir "$tmp/workp"
python3 - "$here/../tools/re" "$here/../dsk/dos33.dsk" "$tmp/workp" "$tmp/near.txt" <<'PY' ||
import os
import sys

sys.path.insert(0, sys.argv[1])
import op6502

disk = open(sys.argv[2], 'rb').read()
work = sys.argv[3]
sectors = [disk[i:i + 256] for i in range(0, len(disk), 256)]


def chain(data, start):
    """End offset of >= 17 bytes of legal instructions that fall through, or None."""
    pos = start
    while pos < 17 + start:
        inst = op6502.decode(data, pos)
        if not inst.legal or inst.flow != 'next' or pos + inst.size > 250:
            return None
        pos += inst.size
    return pos


found = None
for number, data in enumerate(sectors):
    if len(set(data)) < 8:
        continue
    for start in range(0, 200):
        end = chain(data, start)
        if end is None:
            continue
        run = data[start:start + 16]
        same = sum(1 for other in sectors if other[start:start + 16] == run)
        if same == 1:
            found = (number, start, end)
            break
    if found:
        break
assert found, 'no sector with a unique run of plain instructions'
number, start, end = found
data = sectors[number]
starts = []
pos = start
while pos < end:
    starts.append(pos)
    pos += op6502.decode(data, pos).size
code = [pos for pos in range(start, end + 1)]
free = [[o for o in range(64 * q, 64 * q + 64) if o not in code] for q in range(4)]


def build(name, picks):
    page = bytearray(data)
    page[end] = 0x60
    for o in picks:
        page[o] ^= 0xFF
    diffs = sum(1 for i in range(256) if page[i] != data[i])
    ram = bytearray(0x10000)
    ram[0x2000:0x2100] = page
    acc = bytearray(0x10000)
    for o in starts + [end]:
        acc[0x2000 + o] = 1
    for ext, blob in (('ram', ram), ('lc', bytes(0x4000)), ('acc', acc)):
        with open(os.path.join(work, f'{name}.{ext}'), 'wb') as f:
            f.write(bytes(blob))
    return diffs


quarters = lambda picks: {o // 64 for o in picks}
one = [q[0] for q in free]
two = [q[-1] for q in free]
many = [o for q in free for o in q[:5]][:16]
for picks in (one, two):
    assert quarters(picks) == {0, 1, 2, 3}
assert build('pa1', one) <= 16
assert build('pa2', two) <= 16
diffs_b = build('pb', many)
if diffs_b == 16:                                   # the byte after the code was an RTS
    diffs_b = build('pb', many + [free[0][5]])
assert diffs_b == 17, diffs_b
track, sector = divmod(number, 16)
with open(sys.argv[4], 'w') as f:
    f.write(f'd1:{track:02X}:{sector:02X}:{start:02X}\n')
PY
  fail "could not build the near-placement images"
near_key=$(cat "$tmp/near.txt")
python3 "$kb_py" init --kb "$tmp/kbp" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init (near)"
printf 'pa1\npa2\n' >"$tmp/near-images.txt"
printf 'pb\n' >"$tmp/far-images.txt"
python3 "$routines" collect --work "$tmp/workp" --kb "$tmp/kbp" --images "$tmp/near-images.txt" \
  "d1=../dsk/dos33.dsk" 2>/dev/null || fail "collect (near placement)"
[ "$(awk -F'\t' -v k="$near_key" '$1 == k && $8 == 2' "$tmp/kbp/routines.tsv" | wc -l)" -eq 1 ] ||
  { cat "$tmp/kbp/routines.tsv" >&2; fail "near placement: $near_key should key the routine in two images"; }
grep -q '^ram:' "$tmp/kbp/routines.tsv" && fail "near placement: a ram: key for a changed sector"
python3 "$kb_py" init --kb "$tmp/kbq" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init (17)"
python3 "$routines" collect --work "$tmp/workp" --kb "$tmp/kbq" --images "$tmp/far-images.txt" \
  "d1=../dsk/dos33.dsk" 2>/dev/null || fail "collect (17 changes)"
grep -q $'^ram:2[0-9A-F]*:-:' "$tmp/kbq/routines.tsv" || { cat "$tmp/kbq/routines.tsv" >&2; fail "17 changes should not be placed"; }
grep -q '^d1:' "$tmp/kbq/routines.tsv" && fail "17 changes: a coordinate key"

# a list edge takes the coordinate of the oplists.tsv row with its address and ops
cp -r "$tmp/kb" "$tmp/kbl"
printf '%s\n' \
  "disk	track	sector	offset	ram	length	ops	class	patched	refs	routine	name	confidence	evidence" \
  "d1	11	08	04	0A01	2	01,02	draw	-	-	-	-	observed	test" >"$tmp/kbl/oplists.tsv"
collect "$tmp/kbl" -j 1 2>/dev/null || fail "collect with oplists.tsv"
grep -q $'\tlist\td1:11:08:04\t' "$tmp/kbl/calls.tsv" || fail "list edge not keyed by oplists.tsv"
printf '%s\n' \
  "disk	track	sector	offset	ram	length	ops	class	patched	refs	routine	name	confidence	evidence" \
  "d1	11	08	04	0A01	2	01,03	draw	-	-	-	-	observed	test" >"$tmp/kbl/oplists.tsv"
collect "$tmp/kbl" -j 1 2>/dev/null || fail "collect with other ops"
grep -q $'\tlist\tram:0A01\t' "$tmp/kbl/calls.tsv" || fail "list edge with other ops should stay ram:"

# a RAM-only oplists.tsv row gives ram:RAM even where the map places the page on disk
python3 - "$here/../dsk/dos33.dsk" "$tmp/workp" "$tmp/listram.txt" <<'PY' || fail "could not build the list image"
import os
import sys

disk = open(sys.argv[1], 'rb').read()
sectors = [disk[i:i + 256] for i in range(0, len(disk), 256)]
for number, data in enumerate(sectors):
    if len(set(data)) < 8 or sectors.count(data) != 1:
        continue
    for o in range(250):
        if data[o] == 0 and data[o + 1] == 1 and data[o + 3] == 0xFF:
            ram = bytearray(0x10000)
            ram[0x2000:0x2100] = data
            acc = bytearray(0x10000)
            acc[0x2000 + o] = 1
            for ext, blob in (('ram', ram), ('lc', bytes(0x4000)), ('acc', acc)):
                with open(os.path.join(sys.argv[2], f'pc.{ext}'), 'wb') as f:
                    f.write(bytes(blob))
            track, sector = divmod(number, 16)
            with open(sys.argv[3], 'w') as f:
                f.write(f'{0x2000 + o + 1:04X} d1:{track:02X}:{sector:02X}:{o + 1:02X}\n')
            sys.exit(0)
sys.exit(1)
PY
read -r list_ram list_coord <"$tmp/listram.txt"
printf 'pc\n' >"$tmp/pc-images.txt"
python3 "$kb_py" init --kb "$tmp/kbr" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init (list)"
python3 "$routines" collect --work "$tmp/workp" --kb "$tmp/kbr" --images "$tmp/pc-images.txt" \
  --oplists "$tmp/ops.tsv" "d1=../dsk/dos33.dsk" 2>/dev/null || fail "collect (list on disk)"
grep -q $'\tlist\t'"$list_coord"$'\t' "$tmp/kbr/calls.tsv" || fail "list edge should be the map coordinate"
printf '%s\n' \
  "disk	track	sector	offset	ram	length	ops	class	patched	refs	routine	name	confidence	evidence" \
  "-	-	-	-	$list_ram	1	01	draw	-	-	-	-	observed	test" >"$tmp/kbr/oplists.tsv"
python3 "$routines" collect --work "$tmp/workp" --kb "$tmp/kbr" --images "$tmp/pc-images.txt" \
  --oplists "$tmp/ops.tsv" "d1=../dsk/dos33.dsk" 2>/dev/null || fail "collect (RAM-only row)"
grep -q $'\tlist\tram:'"$list_ram"$'\t' "$tmp/kbr/calls.tsv" ||
  { cat "$tmp/kbr/calls.tsv" >&2; fail "list edge should be ram:$list_ram"; }

# collect merges the code set over images: the same page in two images with the X flags of
# one half of a routine each (a BRK op list between), a page with other bytes that does not
# take them, and a 0-byte variant of a JSR target
python3 - "$tmp" <<'PY' || fail "could not build the merge images"
import os
import sys

work = os.path.join(sys.argv[1], 'merge')
os.makedirs(work)
# 0300: LDA #0; BRK; list 01 12, 02, FF; JSR $0500; RTS     0500: RTS
def build(name, flagged, other=False, flag500=False):
    ram = bytearray(65536)
    acc = bytearray(65536)
    ram[0x300:0x30C] = bytes([0xA9, 0, 0, 1, 0x12, 2, 0xFF, 0xEA, 0x20, 0, 5, 0x60])
    ram[0x307] = 0xEA
    ram[0x500] = 0x60
    if other:
        ram[0x3F0] = 0x55
    for addr in flagged:
        acc[addr] = 1
    if flag500:
        acc[0x500] = 1
    lc = bytearray(16384)
    lc[0x3FFC:0x3FFE] = bytes([0x00, 0x03])   # reset vector -> $0300
    for ext, data in (('ram', ram), ('lc', lc), ('acc', acc)):
        with open(os.path.join(work, f'{name}.{ext}'), 'wb') as f:
            f.write(bytes(data))

first = [0x300, 0x302]
second = [0x307, 0x308, 0x30B]
build('ma', first)
build('mb', second, flag500=True)
build('mc', second, other=True)
build('me', first + second)
for name, ids in (('ab', 'ma mb'), ('abc', 'ma mb mc'), ('abe', 'ma mb me')):
    with open(os.path.join(work, name + '.txt'), 'w') as f:
        f.write('\n'.join(ids.split()) + '\n')
PY
mcollect() {   # mcollect KB LIST [-j N]
  local kb=$1 list=$2
  shift 2
  python3 "$kb_py" init --kb "$kb" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init (merge)"
  python3 "$routines" collect --work "$tmp/merge" --kb "$kb" --images "$tmp/merge/$list.txt" \
    --oplists "$tmp/ops.tsv" "$@" "d1=../dsk/dos33.dsk" 2>/dev/null || fail "collect (merge $list)"
}
nrows() { tail -n +2 "$1/routines.tsv" | wc -l; }
mcollect "$tmp/m_ab" ab -j 1
mcollect "$tmp/m_ab2" ab -j 2
cmp -s "$tmp/m_ab/routines.tsv" "$tmp/m_ab2/routines.tsv" || fail "merge: routines.tsv differs with -j 2"
cmp -s "$tmp/m_ab/calls.tsv" "$tmp/m_ab2/calls.tsv" || fail "merge: calls.tsv differs with -j 2"
# one routine with both halves and no orphan (0500 is the other routine)
[ "$(nrows "$tmp/m_ab")" = 2 ] || { cat "$tmp/m_ab/routines.tsv" >&2; fail "merge: two images give two routines"; }
grep -q orphan "$tmp/m_ab/routines.tsv" && fail "merge: an orphan entry is left"
awk -F'\t' 'NR>1 && $2=="0300" && $5=="vector" && $6=="8" && $8=="2"{f=1} END{exit !f}' \
  "$tmp/m_ab/routines.tsv" || { cat "$tmp/m_ab/routines.tsv" >&2; fail "merge: 0300 with both halves"; }
# a page with other bytes does not take the flags of the others
mcollect "$tmp/m_abc" abc -j 1
mcollect "$tmp/m_abc2" abc -j 2
cmp -s "$tmp/m_abc/routines.tsv" "$tmp/m_abc2/routines.tsv" || fail "merge: abc differs with -j 2"
# an orphan after the op list of a body held by another image is merged into that body
# (its page has other bytes, so it is a key of its own)
awk -F'\t' 'NR>1 && $5=="orphan"{f=1} END{exit f}' "$tmp/m_abc/routines.tsv" ||
  { cat "$tmp/m_abc/routines.tsv" >&2; fail "merge: 0307 orphan inside the body of 0300"; }
awk -F'\t' 'NR>1 && $2=="0300" && $8=="3"{f=1} END{exit !f}' "$tmp/m_abc/routines.tsv" ||
  { cat "$tmp/m_abc/routines.tsv" >&2; fail "merge: 0300 should take the image of the orphan"; }
# a 0-byte variant of a JSR target is dropped (me has no flag at 0500)
mcollect "$tmp/m_abe" abe -j 1
mcollect "$tmp/m_abe2" abe -j 2
cmp -s "$tmp/m_abe/routines.tsv" "$tmp/m_abe2/routines.tsv" || fail "merge: abe differs with -j 2"
cmp -s "$tmp/m_abe/calls.tsv" "$tmp/m_abe2/calls.tsv" || fail "merge: abe calls differ with -j 2"
[ "$(nrows "$tmp/m_abe")" = 2 ] || { cat "$tmp/m_abe/routines.tsv" >&2; fail "merge: 0500 kept as two rows"; }
awk -F'\t' 'NR>1 && $6=="0"{f=1} END{exit f}' "$tmp/m_abe/routines.tsv" || fail "merge: 0-byte row kept"
# every edge target is a routine key
python3 - "$tmp/m_abe" <<'PY' || fail "merge: an edge goes to a dropped row"
import sys
keys = {l.split('\t')[0] for l in open(sys.argv[1] + '/routines.tsv')}
for l in list(open(sys.argv[1] + '/calls.tsv'))[1:]:
    src, kind, to, _n = l.rstrip('\n').split('\t')
    if kind in ('jsr', 'jmp', 'opr', 'list') and to not in keys and not to.startswith('ram:'):
        sys.exit(1)
    if kind in ('jsr', 'jmp', 'opr') and to not in keys:
        sys.exit(1)
PY

# orphans inside another body: a loop head in a page with other bytes is merged, a JSR
# target inside a body is kept
python3 - "$tmp" <<'PY' || fail "could not build the inside images"
import os
import sys

work = os.path.join(sys.argv[1], 'inside')
os.makedirs(work)
# 0600: LDX #3; DEX; BNE $0602; RTS     0700: JSR $0602; RTS
def build(name, flagged, other, jsr=False):
    ram = bytearray(65536)
    acc = bytearray(65536)
    ram[0x600:0x606] = bytes([0xA2, 3, 0xCA, 0xD0, 0xFD, 0x60])
    ram[0x700:0x704] = bytes([0x20, 2, 6, 0x60])
    ram[0x6F0] = other
    for addr in flagged + ([0x700, 0x703] if jsr else []):
        acc[addr] = 1
    lc = bytearray(16384)
    lc[0x3FFC:0x3FFE] = bytes([0x00, 0x06])   # reset vector -> $0600
    for ext, data in (('ram', ram), ('lc', lc), ('acc', acc)):
        with open(os.path.join(work, f'{name}.{ext}'), 'wb') as f:
            f.write(bytes(data))

build('ia', [0x600, 0x602, 0x603, 0x605], 0x11)
build('ib', [0x602, 0x603, 0x605], 0x22)
build('ic', [0x602, 0x603, 0x605], 0x33, jsr=True)
for name, ids in (('ab', 'ia ib'), ('abc', 'ia ib ic'), ('ac', 'ia ic')):
    with open(os.path.join(work, name + '.txt'), 'w') as f:
        f.write('\n'.join(ids.split()) + '\n')
PY
icollect() {   # icollect KB LIST [-j N]
  local kb=$1 list=$2
  shift 2
  python3 "$kb_py" init --kb "$kb" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init (inside)"
  python3 "$routines" collect --work "$tmp/inside" --kb "$kb" --images "$tmp/inside/$list.txt" \
    --oplists "$tmp/ops.tsv" "$@" "d1=../dsk/dos33.dsk" 2>/dev/null || fail "collect (inside $list)"
}
icollect "$tmp/i_ab" ab -j 1
icollect "$tmp/i_ab2" ab -j 2
cmp -s "$tmp/i_ab/routines.tsv" "$tmp/i_ab2/routines.tsv" || fail "inside: routines.tsv differs with -j 2"
cmp -s "$tmp/i_ab/calls.tsv" "$tmp/i_ab2/calls.tsv" || fail "inside: calls.tsv differs with -j 2"
[ "$(nrows "$tmp/i_ab")" = 1 ] || { cat "$tmp/i_ab/routines.tsv" >&2; fail "inside: the loop head is not merged"; }
awk -F'\t' 'NR>1 && $2=="0600" && $8=="2"{f=1} END{exit !f}' "$tmp/i_ab/routines.tsv" ||
  { cat "$tmp/i_ab/routines.tsv" >&2; fail "inside: 0600 should take the image of the orphan"; }
icollect "$tmp/i_abc" abc -j 1
icollect "$tmp/i_abc2" abc -j 2
cmp -s "$tmp/i_abc/routines.tsv" "$tmp/i_abc2/routines.tsv" || fail "inside: abc differs with -j 2"
cmp -s "$tmp/i_abc/calls.tsv" "$tmp/i_abc2/calls.tsv" || fail "inside: abc calls differ with -j 2"
awk -F'\t' 'NR>1 && $2=="0602" && $5 ~ /jsr/{f=1} END{exit !f}' "$tmp/i_abc/routines.tsv" ||
  { cat "$tmp/i_abc/routines.tsv" >&2; fail "inside: the JSR target is dropped"; }

# X flags that do not fit the bytes, and static calls from code that never ran
python3 - "$tmp" <<'PY' || fail "could not build the fit images"
import os
import sys

work = os.path.join(sys.argv[1], 'fit')
os.makedirs(work)

def build(name, bytes_at, flagged, entry):
    ram = bytearray(65536)
    acc = bytearray(65536)
    for addr, data in bytes_at.items():
        ram[addr:addr + len(data)] = bytes(data)
    for addr in flagged:
        acc[addr] = 1
    lc = bytearray(16384)
    lc[0x3FFC:0x3FFE] = bytes([entry & 0xFF, entry >> 8])   # reset vector
    for ext, data in (('ram', ram), ('lc', lc), ('acc', acc)):
        with open(os.path.join(work, f'{name}.{ext}'), 'wb') as f:
            f.write(bytes(data))

# 0900: LDA #$60; NOP; RTS. fa flags the operand $60 as an opcode (the flags do not fit
# the bytes); fb flags LDA, NOP and RTS
page = {0x900: [0xA9, 0x60, 0xEA, 0x60]}
build('fa', page, [0x900, 0x901], 0x900)
build('fb', page, [0x900, 0x902, 0x903], 0x900)
# 0A00: JSR $0B00; RTS  (ran)   0B00: RTS (never ran)
# 0C00: JSR $0D00; RTS (never ran, reached by BNE from 0A00's arm)   0D00: 'RTS' as text
build('sa', {0xA00: [0x20, 0, 0xB, 0xD0, 0x0D, 0x60], 0xB00: [0x60],
             0xA12: [0x20, 0, 0xD, 0x60], 0xD00: [0x60]},
      [0xA00, 0xA03, 0xA05], 0xA00)
for name, ids in (('a', 'fa'), ('ab', 'fa fb'), ('s', 'sa')):
    with open(os.path.join(work, name + '.txt'), 'w') as f:
        f.write('\n'.join(ids.split()) + '\n')
PY
fcollect() {   # fcollect KB LIST [-j N]; stderr to KB.err
  local kb=$1 list=$2
  shift 2
  python3 "$kb_py" init --kb "$kb" "d1=../dsk/dos33.dsk" >/dev/null || fail "kb init (fit)"
  python3 "$routines" collect --work "$tmp/fit" --kb "$kb" --images "$tmp/fit/$list.txt" \
    --oplists "$tmp/ops.tsv" "$@" "d1=../dsk/dos33.dsk" 2>"$kb.err" || fail "collect (fit $list)"
}
fcollect "$tmp/f_a" a -j 1
[ "$(nrows "$tmp/f_a")" = 0 ] || { cat "$tmp/f_a/routines.tsv" >&2; fail "fit: conflicting flags gave a routine"; }
grep -q '1 pages with X flags that do not fit' "$tmp/f_a.err" || { cat "$tmp/f_a.err" >&2; fail "fit: conflict count"; }
fcollect "$tmp/f_ab" ab -j 1
fcollect "$tmp/f_ab2" ab -j 2
cmp -s "$tmp/f_ab/routines.tsv" "$tmp/f_ab2/routines.tsv" || fail "fit: routines.tsv differs with -j 2"
cmp -s "$tmp/f_ab/calls.tsv" "$tmp/f_ab2/calls.tsv" || fail "fit: calls.tsv differs with -j 2"
awk -F'\t' 'NR>1 && $2=="0900" && $6=="4" && $8=="2"{f=1} END{exit !f}' "$tmp/f_ab/routines.tsv" ||
  { cat "$tmp/f_ab/routines.tsv" >&2; fail "fit: the fitting image should give the routine to both"; }
# a static JSR of code that ran keeps its target; one of code that never ran does not
fcollect "$tmp/f_s" s -j 1 --static-images "$tmp/fit/s.txt"
fcollect "$tmp/f_s2" s -j 2 --static-images "$tmp/fit/s.txt"
cmp -s "$tmp/f_s/routines.tsv" "$tmp/f_s2/routines.tsv" || fail "fit: static routines.tsv differs with -j 2"
awk -F'\t' 'NR>1 && $2=="0B00"{f=1} END{exit !f}' "$tmp/f_s/routines.tsv" ||
  { cat "$tmp/f_s/routines.tsv" >&2; fail "static: 0B00 (JSR ran) is lost"; }
awk -F'\t' 'NR>1 && $2=="0D00"{f=1} END{exit f}' "$tmp/f_s/routines.tsv" ||
  { cat "$tmp/f_s/routines.tsv" >&2; fail "static: 0D00 (JSR never ran) is a routine"; }

echo "re-routines-test: ok ($nroutines routines, $nedges edges in the dos33.dsk snapshot)"
