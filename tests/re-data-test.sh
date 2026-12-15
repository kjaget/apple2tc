#!/bin/bash
# Tests of the P3 data tools in tools/re (reach/gaps fixes, coverage --rebuild,
# transforms, textfind, sigscan, valsearch, records, zpuse, fingerprint,
# view hgr, interp, tabfind, xref). Synthetic data only, except where a section
# says it reads ../dsk/dos33.dsk. No EOS files. Plan:
# docs/plans/2026-12-15-eos-p3-data-text-tables-plan.md
#
# Each task of the plan writes only between its own begin and end markers.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
re="$here/../tools/re"
dsk="$here/../dsk"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- T2: reach bad paths, gaps --min-insns (begin) ---
# --- T2 (end) ---

# --- T3: coverage --rebuild, new claim sources (begin) ---
# --- T3 (end) ---

# --- T4: transforms (begin) ---
# --- T4 (end) ---

# --- T5: textfind (begin) ---
# --- T5 (end) ---

# --- T6: sigscan (begin) ---
# --- T6 (end) ---

# --- T7: valsearch (begin) ---
vs="$re/valsearch.py"

# Synthetic images: d1 has records, fields and tables on noise; r is pure noise;
# snap holds one record set in main memory.
python3 - "$tmp" <<'PY'
import random
import sys

out = sys.argv[1]
size = 143360


def put(buf, offset, data):
    buf[offset:offset + len(data)] = data


def be16(value):
    return (value & 0xFFFF).to_bytes(2, 'big')


rng = random.Random(20261215)
d1 = bytearray(rng.randbytes(size))
for i, value in enumerate([600, 300, 260]):       # 64-byte records, be16 at $1E
    put(d1, 0x1000 + 64 * i + 0x1E, be16(value))
for i, value in enumerate([600, 300, 261]):       # third value differs
    put(d1, 0x5000 + 64 * i + 0x1E, be16(value))
put(d1, 0x2010, bytes([0x64, 0xEC, 0xF6]))        # s8: 100, -20, -10
put(d1, 0x3020, bytes([0x58, 0x2C, 0x04]))        # split: low bytes of 600, 300, 260
put(d1, 0x3100, bytes([0x02, 0x01, 0x01]))        # split: high bytes
put(d1, 0x4010, bytes([0x12, 0x34]))              # bcd 1234
put(d1, 0x4020, bytes([0x45]))                    # bcd 45
open(out + '/d1.dsk', 'wb').write(bytes(d1))
open(out + '/rand.dsk', 'wb').write(random.Random(7).randbytes(size))

snap_ram = bytearray(random.Random(8).randbytes(0x10000))
for i, value in enumerate([600, 300, 260]):
    put(snap_ram, 0x1000 + 64 * i + 0x1E, be16(value))
open(out + '/snap.ram', 'wb').write(bytes(snap_ram))
open(out + '/snap.lc', 'wb').write(random.Random(9).randbytes(0x4000))
PY

"$re/kb.py" init --kb "$tmp/kb" d1="$tmp/d1.dsk" >/dev/null
"$re/kb.py" init --kb "$tmp/kbr" r="$tmp/rand.dsk" >/dev/null

has_row() {
  grep -Fxq -- "$(printf '%s\t%s\t%s\t%s\t%s' "$@")" "$tmp/out"
}

# be16 at $1E of 64-byte records: 600, 300, 260 at stride 64; scale 10 finds 60, 30, 26.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc be16 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "be16 search exited $?: $(cat "$tmp/err")"
has_row be16 1 d1:01:00:1E 64 3 || fail "be16 600,300,260 not at d1:01:00:1E stride 64: $(cat "$tmp/out")"

"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 60,30,26 --enc be16 --scale 10 \
  >"$tmp/out" 2>"$tmp/err" || fail "be16 scale 10 search exited $?"
has_row be16 10 d1:01:00:1E 64 3 || fail "be16 60,30,26 scale 10 not at d1:01:00:1E: $(cat "$tmp/out")"

# Signed bytes 64 EC F6 are 100, -20, -10 at stride 1.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 100,-20,-10 --enc s8 \
  >"$tmp/out" 2>"$tmp/err" || fail "s8 search exited $?"
has_row s8 1 d1:02:00:10 1 3 || fail "s8 100,-20,-10 not at d1:02:00:10: $(cat "$tmp/out")"

# Split table: low bytes at p, high bytes at q = p + 224.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc split \
  >"$tmp/out" 2>"$tmp/err" || fail "split search exited $?"
has_row split 1 d1:03:00:20 224 3 || fail "split 600,300,260 not at d1:03:00:20 stride 224: $(cat "$tmp/out")"

# BCD: 1234 is 12 34, and 45 is 45, 16 bytes on.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 1234,45 --enc bcd --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "bcd search exited $?"
has_row bcd 1 d1:04:00:10 16 2 || fail "bcd 1234,45 not at d1:04:00:10: $(cat "$tmp/out")"

# The third value of the record at $5000 is 261: found with --min-match 2 only.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc be16 --scale 1 --min-match 2 \
  >"$tmp/out" 2>"$tmp/err" || fail "min-match search exited $?"
has_row be16 1 d1:05:00:1E 64 2 || fail "min-match 2 did not find d1:05:00:1E: $(cat "$tmp/out")"
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc be16 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "all-match search exited $?"
has_row be16 1 d1:05:00:1E 64 2 && fail "default matching found a record with a wrong third value"

# Random bytes with three values: no match in any encoding or scale (default search).
"$vs" --kb "$tmp/kbr" r="$tmp/rand.dsk" --values 600,300,260 >"$tmp/out" 2>"$tmp/err" \
  || fail "random search exited $?"
[ "$(wc -l < "$tmp/out")" -eq 1 ] || fail "random bytes gave matches: $(cat "$tmp/out")"

# More than 200 rows: 200 rows on stdout, the rest counted on stderr.
"$vs" --kb "$tmp/kbr" r="$tmp/rand.dsk" --values 1,1 --enc u8 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "row cap search exited $?"
[ "$(wc -l < "$tmp/out")" -eq 201 ] || fail "row cap: $(wc -l < "$tmp/out") lines, expected 201"
grep -Eq '^\.\.\. [0-9]+ more$' "$tmp/err" || fail "row cap: no '... N more' on stderr: $(cat "$tmp/err")"

# --image mode reads the snapshot's main region.
"$vs" --image "$tmp/snap" --values 600,300,260 --enc be16 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "image search exited $?"
has_row be16 1 main:101E 64 3 || fail "image mode did not find main:101E: $(cat "$tmp/out")"

# Bad arguments exit 2: one value; both --kb and --image; --kb without images.
set +e
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 5 >/dev/null 2>&1; rc1=$?
"$vs" --kb "$tmp/kb" --image "$tmp/snap" d1="$tmp/d1.dsk" --values 1,2 >/dev/null 2>&1; rc2=$?
"$vs" --kb "$tmp/kb" --values 1,2 >/dev/null 2>&1; rc3=$?
set -e
[ "$rc1" -eq 2 ] && [ "$rc2" -eq 2 ] && [ "$rc3" -eq 2 ] \
  || fail "bad arguments exited $rc1 $rc2 $rc3, expected 2 2 2"
# --- T7 (end) ---

# --- T8: records (begin) ---
# --- T8 (end) ---

# --- T9: zpuse (begin) ---
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T9' || fail "zpuse checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
ZPUSE = os.path.join(re_dir, 'zpuse.py')
WORK = os.path.join(tmp, 'zpuse-work')
os.makedirs(WORK)


def fail(what, detail=''):
    raise SystemExit(f'FAIL zpuse {what} {detail}')


def image(name, main=(), lc=(), x=()):
    """main: (addr, bytes) in main RAM; lc: (lc index, bytes); x: .acc indexes with X."""
    ram = bytearray(65536)
    lc_mem = bytearray(16384)
    acc = bytearray(65536)
    for addr, data in main:
        ram[addr:addr + len(data)] = bytes(data)
    for index, data in lc:
        lc_mem[index:index + len(data)] = bytes(data)
    for index in x:
        acc[index] = 1
    for suffix, data in (('.ram', ram), ('.lc', lc_mem), ('.acc', acc)):
        with open(os.path.join(WORK, name + suffix), 'wb') as f:
            f.write(data)


# Image 1: LDA (E0),Y twice; STA $36; INC $36; LDX $10,Y; ADC $36 in bank 2
# (.acc index $D000 is bank 2 at $D000; its .lc byte is at offset $1000).
image('I00000001',
      main=[(0x0300, [0xB1, 0xE0]), (0x0310, [0xB1, 0xE0]), (0x0320, [0x85, 0x36]),
            (0x0322, [0xE6, 0x36]), (0x0324, [0xB6, 0x10])],
      lc=[(0x1000, [0x65, 0x36])],
      x=[0x0300, 0x0310, 0x0320, 0x0322, 0x0324, 0xD000])
# Image 2: LDA (E0),Y; LDA (20,X); STY $36,X; an illegal opcode with X; an
# LDA (E0),Y at $BFFF whose operand is at $C000 (I/O, not stored).
image('I00000002',
      main=[(0x0400, [0xB1, 0xE0]), (0x0410, [0xA1, 0x20]), (0x0420, [0x94, 0x36]),
            (0x0500, [0x02]), (0xBFFF, [0xB1])],
      x=[0x0400, 0x0410, 0x0420, 0x0500, 0xBFFF])


def run(*extra):
    proc = subprocess.run([sys.executable, ZPUSE, '--work', WORK, *extra],
                          capture_output=True, text=True)
    if proc.returncode != 0:
        fail('exit status', f'{extra}: {proc.returncode} {proc.stderr}')
    return proc.stdout, proc.stderr


def lines(*rows):
    return ''.join('\t'.join(row) + '\n' for row in rows)


SKIPPED = ('zpuse: skipped 1 X-flagged bytes with illegal opcodes and 1 with an operand '
           'that is not stored\n')
TABLE_HEADER = ['zz', 'izy', 'izx', 'ptr_hi', 'rd', 'wr', 'rmw', 'images']

# The table over both images.
out, err = run()
want = lines(TABLE_HEADER,
             ['E0', '3', '0', '0', '0', '0', '0', '2'],
             ['20', '0', '1', '0', '0', '0', '0', '1'],
             ['36', '0', '0', '0', '2', '3', '1', '2'],
             ['10', '0', '0', '0', '1', '0', '0', '1'],
             ['21', '0', '0', '1', '0', '0', '0', '1'],
             ['E1', '0', '0', '3', '0', '0', '0', '2'])
if out != want:
    fail('table', repr(out))
if err != SKIPPED:
    fail('stderr', repr(err))

# --sites: the sites that use $36 (sorted by image and address), and those that
# use $E1 as a pointer high byte.
out, err = run('--sites', '36')
want = lines(['image', 'addr', 'mnemonic', 'mode'],
             ['I00000001', '0320', 'STA', 'zp'],
             ['I00000001', '0322', 'INC', 'zp'],
             ['I00000001', 'D000', 'ADC', 'zp'],
             ['I00000002', '0420', 'STY', 'zpx'])
if out != want:
    fail('--sites 36', repr(out))
out, err = run('--sites', 'E1')
want = lines(['image', 'addr', 'mnemonic', 'mode'],
             ['I00000001', '0300', 'LDA', 'izy'],
             ['I00000001', '0310', 'LDA', 'izy'],
             ['I00000002', '0400', 'LDA', 'izy'])
if out != want:
    fail('--sites E1', repr(out))

# --images restricts the images read; the counts and the sort follow.
ids = os.path.join(tmp, 'zpuse-ids.txt')
with open(ids, 'w', encoding='utf-8') as f:
    f.write('I00000002\n')
out, err = run('--images', ids)
want = lines(TABLE_HEADER,
             ['20', '0', '1', '0', '0', '0', '0', '1'],
             ['E0', '1', '0', '0', '0', '0', '0', '1'],
             ['36', '0', '0', '0', '0', '1', '0', '1'],
             ['21', '0', '0', '1', '0', '0', '0', '1'],
             ['E1', '0', '0', '1', '0', '0', '0', '1'])
if out != want:
    fail('--images table', repr(out))
if err != SKIPPED:
    fail('--images stderr', repr(err))

# A bad --sites value is refused.
proc = subprocess.run([sys.executable, ZPUSE, '--work', WORK, '--sites', 'XYZ'],
                      capture_output=True, text=True)
if proc.returncode != 2:
    fail('--sites XYZ status', str(proc.returncode))
T9
# --- T9 (end) ---

# --- T10: fingerprint, view hgr (begin) ---
# --- T10 (end) ---

# --- T11: interp (begin) ---
# --- T11 (end) ---

# --- T12: provenance ram, tabfind (begin) ---
# --- T12 (end) ---

# --- T13: xref (begin) ---
# --- T13 (end) ---

echo "re-data-test: ok"
