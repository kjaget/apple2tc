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
#   0F00 JSR $0E00; JSR $1000; RTS      1000 never ran: JSR $1100; RTS; 1100: RTS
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
grep -q $'^R\t1100\t-\tstatic\tjsr\t1\t' "$tmp/scan-static.out" || fail "1100 with --static"
grep -q $'^R\t1100' "$tmp/scan.out" && fail "1100 without --static"
has "$tmp/scan-static.out" 'E\t1000\t-\tjsr\t1100:-'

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
awk -F'\t' '$2 == "1100" && $8 == 1 && $9 == "s1"' "$tmp/kb2/routines.tsv" | grep -q . ||
  fail "1100 should be found in s1 only"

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

echo "re-routines-test: ok ($nroutines routines, $nedges edges in the dos33.dsk snapshot)"
