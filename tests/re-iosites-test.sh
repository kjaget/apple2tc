#!/bin/bash
# Tests of tools/re/iosites.py (P5 T4: scan and collect of the I/O sites that
# executed code uses, $C000-$C0FF). Synthetic images built here, and dos33.dsk
# run with --access-map. Each section writes only in its own temporary directory.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
iosites="$here/../tools/re/iosites.py"
kb_py="$here/../tools/re/kb.py"
a2run=$build/tools/a2run/a2run
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$here"

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- (a) synthetic images: main RAM and language-card banks ---
# syn1: main RAM at $0300: LDA $C000 (flagged), STA $C030 (flagged), LDA $C08C,X
# (flagged), INC $C010 (flagged), and LDA $C000 at $030C with no X flag.
# syn2: bank 1 at $D000 has LDA $C000 (flagged); bank 2 at $D000 has STA $C030
# (flagged). The access map follows the physical layout of images.py: the
# language-card bytes are at $C000 + the .lc offset.
python3 - "$tmp" <<'PY' || fail "could not build the synthetic images"
import os
import sys

work = sys.argv[1]
os.makedirs(os.path.join(work, 'syn'))

def write(image, ram, lc, acc):
    base = os.path.join(work, 'syn', image)
    for ext, data in (('ram', ram), ('lc', lc), ('acc', acc)):
        with open(f'{base}.{ext}', 'wb') as f:
            f.write(bytes(data))

ram = bytearray(65536)
acc = bytearray(65536)
code = {0x300: [0xAD, 0x00, 0xC0],    # LDA $C000
        0x303: [0x8D, 0x30, 0xC0],    # STA $C030
        0x306: [0xBD, 0x8C, 0xC0],    # LDA $C08C,X
        0x309: [0xEE, 0x10, 0xC0],    # INC $C010
        0x30C: [0xAD, 0x00, 0xC0]}    # LDA $C000, not executed
for start, data in code.items():
    ram[start:start + len(data)] = bytes(data)
for start in (0x300, 0x303, 0x306, 0x309):
    acc[start] = 1
write('syn1', ram, bytearray(16384), acc)

lc = bytearray(16384)
lc[0:3] = bytes([0xAD, 0x00, 0xC0])          # bank 1 $D000: LDA $C000
lc[0x1000:0x1003] = bytes([0x8D, 0x30, 0xC0])  # bank 2 $D000: STA $C030
acc = bytearray(65536)
acc[0xC000] = 1
acc[0xD000] = 1
write('syn2', bytearray(65536), lc, acc)
PY

printf '%s\n' \
  "syn1	0300	LDA \$C000	C000	kbd	r" \
  "syn1	0303	STA \$C030	C030	speaker	w" \
  "syn1	0306	LDA \$C08C,X	C08C	slot-indexed	r" \
  "syn1	0309	INC \$C010	C010	kbdstrb	rw" \
  "syn2	D000:1	LDA \$C000	C000	kbd	r" \
  "syn2	D000:2	STA \$C030	C030	speaker	w" >"$tmp/syn.expected"
python3 "$iosites" scan --work "$tmp/syn" >"$tmp/syn.out" 2>"$tmp/syn.err" ||
  fail "scan of the synthetic images exited with status $?"
cmp -s "$tmp/syn.expected" "$tmp/syn.out" || {
  diff "$tmp/syn.expected" "$tmp/syn.out" >&2 || true
  fail "scan rows of the synthetic images differ"
}

# collect on the same images, with dos33.dsk as the only disk: their code is
# not on the disk, so every row has no disk location (- - - -). A second run
# changes nothing, and the hand columns of an existing row survive a run.
python3 "$kb_py" init --kb "$tmp/kb" "d1=../dsk/dos33.dsk" >/dev/null ||
  fail "kb init of dos33.dsk"
python3 "$iosites" collect --work "$tmp/syn" --kb "$tmp/kb" "d1=../dsk/dos33.dsk" \
  2>/dev/null || fail "collect (first run)"
cp "$tmp/kb/iosites.tsv" "$tmp/first.tsv"
python3 - "$tmp/kb/iosites.tsv" <<'PY' || fail "could not set a hand column"
import sys
path = sys.argv[1]
lines = open(path, encoding='utf-8').read().split('\n')
out = []
for line in lines:
    cols = line.split('\t')
    if len(cols) == 14 and cols[4] == 'D000:1':
        cols[10] = 'critical'
        cols[11] = 'test note'
    out.append('\t'.join(cols))
open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
PY
python3 "$iosites" collect --work "$tmp/syn" --kb "$tmp/kb" "d1=../dsk/dos33.dsk" \
  2>/dev/null || fail "collect (second run)"
cp "$tmp/kb/iosites.tsv" "$tmp/second.tsv"
grep -q $'^-\t-\t-\t-\tD000:1\tLDA \$C000\tC000\tkbd\tr\t1\tcritical\ttest note\tobserved\t' \
  "$tmp/second.tsv" || fail "hand columns were not kept by collect"
python3 "$iosites" collect --work "$tmp/syn" --kb "$tmp/kb" "d1=../dsk/dos33.dsk" \
  2>/dev/null || fail "collect (third run)"
cmp -s "$tmp/second.tsv" "$tmp/kb/iosites.tsv" || fail "collect is not idempotent"
[ "$(wc -l <"$tmp/kb/iosites.tsv")" -eq 7 ] || fail "collect did not write six rows"
head -1 "$tmp/kb/iosites.tsv" | cmp -s - <(printf '%s\n' \
  "disk	track	sector	offset	ram	insn	io	kind	access	images	timing	comment	confidence	evidence") ||
  fail "iosites.tsv header"

# --- (b) dos33.dsk: the DOS RWTS reads its slot-indexed I/O ---
# Snapshot at frame 699 of a 700-frame run, with --access-map. RWTS reads the
# drive controller with LDA $C08C,X (slot-indexed), so there is at least one row.
printf '699\n' >"$tmp/frames.txt"
mkdir "$tmp/d33"
"$a2run" --disk1=../dsk/dos33.dsk --frames=700 --snapshot-frames="$tmp/frames.txt" \
  --snapshot-dir="$tmp/d33" --access-map >/dev/null 2>"$tmp/a2run.err" ||
  fail "a2run --access-map exited with status $?"
python3 "$iosites" scan --work "$tmp/d33" >"$tmp/d33.out" 2>/dev/null ||
  fail "scan of the dos33.dsk snapshot"
count=$(awk -F'\t' '$3 ~ /^[A-Z]+ \$C08[0-9A-F],X$/ && $5 == "slot-indexed" && $6 == "r"' \
  "$tmp/d33.out" | wc -l)
[ "$count" -ge 1 ] || fail "no slot-indexed read of \$C08x,X in the dos33.dsk snapshot"

echo "re-iosites-test: ok ($count slot-indexed reads in the dos33.dsk snapshot)"
