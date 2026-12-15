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
