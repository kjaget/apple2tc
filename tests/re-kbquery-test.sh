#!/bin/bash
# Test of tools/re/kbquery.py: symbol files and routine dossiers, on a scratch
# knowledge base built here from dsk/dos33.dsk and a synthetic memory image.
# Needs no game data, no emulator and no build; runs from any directory.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
repo="$here/.."
kbq="$repo/tools/re/kbquery.py"
kbpy="$repo/tools/re/kb.py"
dsk="$repo/dsk/dos33.dsk"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() { echo "FAIL: $*" >&2; exit 1; }

kb="$tmp/kb"
python3 "$kbpy" init --kb "$kb" "d1=$dsk" >/dev/null

# The image holds disk sector 11:05 once, at $0300, and sector 11:06 twice (at
# $0400 and $0800). The knowledge base is written here; kb init made the disk
# table, and the other tables are replaced with the rows below.
python3 - "$tmp" "$dsk" "$kb" <<'PY'
import os, sys
tmp, dsk, kb = sys.argv[1], sys.argv[2], sys.argv[3]
disk = open(dsk, 'rb').read()

def sector(track, sec):
    off = (track * 16 + sec) * 256
    return disk[off:off + 256]

a = sector(0x11, 0x05)
b = sector(0x11, 0x06)
assert len(set(a)) > 1 and len(set(b)) > 1
ram = bytearray(0x10000)
ram[0x0300:0x0400] = a
ram[0x0400:0x0500] = b
ram[0x0800:0x0900] = b
# Patched pages: sector c at $0C00 with a byte changed in every quarter (placed),
# sector d at $0D00 with 17 bytes changed (not placed). img2 changes other bytes.
def unique(number):
    data = sector(number // 16, number % 16)
    if len(set(data)) < 8:
        return False
    same = [n for n in range(len(disk) // 256)
            if sector(n // 16, n % 16)[:16] == data[:16]]
    return same == [number]

spare = [n for n in range(0x11 * 16 + 7, 35 * 16) if unique(n)]
c_number, d_number = spare[0], spare[1]
c_key = '%02x:%02x' % (c_number // 16, c_number % 16)
d_key = '%02x:%02x' % (d_number // 16, d_number % 16)

def change(data, offsets):
    page = bytearray(data)
    for o in offsets:
        page[o] ^= 0xFF
    return bytes(page)

def image(name, c_offsets, d_offsets):
    img = bytearray(ram)
    img[0x0C00:0x0D00] = change(sector(c_number // 16, c_number % 16), c_offsets)
    img[0x0D00:0x0E00] = change(sector(d_number // 16, d_number % 16), d_offsets)
    with open(os.path.join(tmp, name + '.ram'), 'wb') as f:
        f.write(img)
    with open(os.path.join(tmp, name + '.lc'), 'wb') as f:
        f.write(bytes(0x4000))

d_changes = [20, 30, 40, 50, 70, 80, 90, 100, 110, 130, 140, 150, 160, 190, 200, 210, 220]
assert len(d_changes) == 17
image('img', [40, 70, 140, 250], d_changes)
image('img2', [60, 100, 170, 200, 230], d_changes)

def write(name, header, rows):
    with open(os.path.join(kb, name), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join('\t'.join(r) for r in [header] + rows) + '\n')

write('labels.tsv', ['key', 'kind', 'name', 'confidence', 'evidence', 'comment'], [
    ['d1:11:05:00', 'code', 'cell_start', 'observed', 'test', '-'],
    ['d1:11:05:10', 'code', 'cell_mid', 'observed', 'test', '-'],
    ['d1:11:06:00', 'data', 'ambig', 'inferred', 'test', '-'],
    ['ram:0A00:1:ABCD', 'code', 'bank_routine', 'observed', 'test', '-'],
    ['d1:' + c_key + ':20', 'code', 'patched_label', 'observed', 'test', '-'],
    ['d1:' + d_key + ':20', 'code', 'far_label', 'observed', 'test', '-'],
])
write('vars.tsv', ['addr', 'width', 'name', 'meaning', 'confidence', 'evidence'], [
    ['0010', '2', 'ptr', 'pointer', 'observed', 'test'],
    ['0020', '1', 'flag', 'flag', 'observed', 'test'],
])
write('routines.tsv', ['key', 'ram', 'bank', 'seen', 'entry', 'bytes', 'variants', 'images',
                       'image', 'own', 'tags', 'subsys', 'confidence', 'evidence', 'comment'], [
    ['d1:11:05:00', '-', '-', '3', 'jsr', '256', '1', '2', 'img', '-', 'draw,loop',
     'render', 'inferred', 'test', '-'],
    ['ram:0A00:1:ABCD', '0A00', '1', '1', '-', '1', '1', '1', 'img', '-', '-', '-',
     'observed', 'test', '-'],
    ['d1:11:06:00', '-', '-', '1', 'jmp', '1', '1', '1', 'img', '-', '-', '-',
     'hypothesis', 'test', '-'],
])
write('calls.tsv', ['from', 'kind', 'to', 'images'], [
    ['d1:11:05:00', 'jsr', 'ram:0A00:1:ABCD', '1'],
    ['d1:11:05:00', 'jmp', 'd1:11:06:00', '1'],
    ['d1:11:05:00', 'opr', 'd1:11:06:00', '1'],
    ['d1:11:05:00', 'op', 'op:2A', '2'],
    ['d1:11:05:00', 'op', 'op:01', '2'],
    ['d1:11:05:00', 'list', 'd1:11:08:04', '1'],
    ['d1:11:05:00', 'list', 'ram:1F00:1', '1'],
    ['d1:11:05:00', 'r', '0010', '1'],
    ['d1:11:05:00', 'w', '0011', '1'],
    ['d1:11:05:00', 'rw', 'zp:20', '1'],
    ['d1:11:05:00', 'io', 'C0E0', '1'],
    ['d1:11:05:00', 'ind', 'zp:10', '1'],
    ['ram:0A00:1:ABCD', 'jsr', 'd1:11:05:00', '1'],
    ['d1:11:06:00', 'jmp', 'd1:11:05:00', '1'],
])
write('ops.tsv', ['op', 'count', 'len_min', 'len_max', 'lens', 'flow', 'class', 'routine',
                  'name', 'confidence', 'evidence', 'comment'], [
    ['2A', '5', '2', '3', '2,3', 'next', 'draw', '-', 'draw_box', 'observed', 'test', '-'],
    ['01', '4', '1', '1', '1', 'next', 'control', '-', 'end', 'observed', 'test', '-'],
])
write('oplists.tsv', ['disk', 'track', 'sector', 'offset', 'ram', 'length', 'ops', 'class',
                      'patched', 'refs', 'routine', 'name', 'confidence', 'evidence'], [
    ['d1', '11', '08', '04', '-', '2', '01,2A', 'draw', '-', '-', '-', 'main_menu',
     'observed', 'test'],
    ['-', '-', '-', '-', '1F00:1', '1', '03', 'control', '-', '-', '-', 'ram_list',
     'inferred', 'test'],
])
PY

# 1. syms: the disk key at 11:05:00 is at $0300, 11:05:10 at $0310; 11:06:00 is in
# two places and is skipped; the ram key is at $0A00 bank 1; vars.tsv gives ptr and
# ptr+1 at $0010-$0011 and flag at $0020.
"$kbq" syms --kb "$kb" --image "$tmp/img" "d1=$dsk" > "$tmp/syms.out"
python3 - "$tmp/syms.out" <<'PY' || fail "syms output differs (see $tmp/syms.out)"
import sys
EXPECT = (
    "0010\tptr\n"
    "0011\tptr+1\n"
    "0020\tflag\n"
    "0300\tcell_start\n"
    "0310\tcell_mid\n"
    "0A00:1\tbank_routine\n"
    "0C20\tpatched_label\n"
)
got = open(sys.argv[1], encoding='utf-8').read()
if got != EXPECT:
    print(repr(got), file=sys.stderr)
    sys.exit(1)
PY

# 1b. The second image changes other bytes of the same page: the same symbols.
"$kbq" syms --kb "$kb" --image "$tmp/img2" "d1=$dsk" | cmp -s - "$tmp/syms.out" \
  || fail "syms differs on the second patched image"

# 2. routine: the dossier of the routine with calls, ops, lists, memory and callers.
"$kbq" routine --kb "$kb" "d1:11:05:00" > "$tmp/routine.out"
python3 - "$tmp/routine.out" <<'PY' || fail "routine output differs (see $tmp/routine.out)"
import sys
EXPECT = (
    "routine\td1:11:05:00\tcell_start\tobserved\n"
    "row\tkey=d1:11:05:00\tram=-\tbank=-\tseen=3\tentry=jsr\tbytes=256\tvariants=1\t"
    "images=2\timage=img\town=-\ttags=draw,loop\tsubsys=render\tconfidence=inferred\t"
    "evidence=test\tcomment=-\n"
    "calls\tjsr\tram:0A00:1:ABCD\tbank_routine\n"
    "calls\tjmp\td1:11:06:00\tambig\n"
    "calls\topr\td1:11:06:00\tambig\n"
    "ops\top:2A\tdraw_box\tdraw\n"
    "ops\top:01\tend\tcontrol\n"
    "lists\td1:11:08:04\t01,2A\t-\tmain_menu\n"
    "lists\tram:1F00:1\t03\t-\tram_list\n"
    "mem\tr\t0010\tptr\n"
    "mem\tw\t0011\tptr\n"
    "mem\trw\tzp:20\tflag\n"
    "mem\tio\tC0E0\t-\n"
    "mem\tind\tzp:10\tptr\n"
    "callers\tjsr\tram:0A00:1:ABCD\tbank_routine\n"
    "callers\tjmp\td1:11:06:00\tambig\n"
)
got = open(sys.argv[1], encoding='utf-8').read()
if got != EXPECT:
    print(repr(got), file=sys.stderr)
    sys.exit(1)
PY

# 3. Both outputs are the same on a second run (no time stamps, no paths).
"$kbq" syms --kb "$kb" --image "$tmp/img" "d1=$dsk" | cmp -s - "$tmp/syms.out" \
  || fail "syms is not repeatable"
"$kbq" routine --kb "$kb" "d1:11:05:00" | cmp -s - "$tmp/routine.out" \
  || fail "routine is not repeatable"

# 4. An unknown key exits 2.
set +e
"$kbq" routine --kb "$kb" "d1:11:99:00" > /dev/null 2>&1
status=$?
set -e
[ "$status" -eq 2 ] || fail "unknown key exits $status, not 2"

echo "re-kbquery-test: OK"
