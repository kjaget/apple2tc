#!/bin/bash
# Tests of the P2 static-analysis tools in tools/re (op6502, images, provenance,
# flagtrack, reach, dispatch, gaps, datafind, view, coverage). Synthetic data
# only: no disk images, no emulator. The build directory is needed for a6502,
# which checks the opcode table against the project's assembler.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
re="$here/../tools/re"
a6502=$build/tools/a6502/a6502
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# ---- T4: op6502 -----------------------------------------------------------
PYTHONPATH="$re" python3 - "$a6502" "$tmp" <<'T4' || fail "op6502 checks"
import os
import subprocess
import sys

import op6502

a6502, tmp = sys.argv[1], sys.argv[2]

# 1. Exactly 151 legal opcodes; each size agrees with its mode.
legal = op6502.legal_opcodes()
assert len(legal) == 151, len(legal)
for code in legal:
    op = op6502.OPS[code]
    want = {'imp': 1, 'acc': 1, 'imm': 2, 'zp': 2, 'zpx': 2, 'zpy': 2, 'izx': 2,
            'izy': 2, 'rel': 2, 'abs': 3, 'abx': 3, 'aby': 3, 'ind': 3}[op.mode]
    assert op.size == want, (hex(code), op.mnemonic, op.mode)
assert all(op6502.OPS[c].mnemonic == '???' and op6502.OPS[c].size == 1
           for c in range(256) if c not in legal)

# 2. Spot checks.
def mem_at(pc, *bs):
    m = bytearray(65536)
    m[pc:pc + len(bs)] = bytes(bs)
    return m

assert op6502.OPS[0xA9].mnemonic == 'LDA' and op6502.OPS[0xA9].size == 2
assert op6502.OPS[0x4C].flow == 'jump'
assert op6502.OPS[0x6C].flow == 'jump_ind'
assert op6502.OPS[0x20].flow == 'call'
assert op6502.OPS[0x60].flow == 'return' and op6502.OPS[0x40].flow == 'return'
assert op6502.OPS[0x00].flow == 'brk' and op6502.OPS[0x00].size == 1
# BEQ $FE at $0300 goes to $0300 (pc + 2 - 2).
assert op6502.decode(mem_at(0x0300, 0xD0, 0xFE), 0x0300).target == 0x0300
# Offset $80 at $0300: $0302 - $80 = $0282.
assert op6502.decode(mem_at(0x0300, 0xD0, 0x80), 0x0300).target == 0x0282
# Offset $7F at $FFF0: $FFF2 + $7F wraps to $0071.
assert op6502.decode(mem_at(0xFFF0, 0xD0, 0x7F), 0xFFF0).target == 0x0071
# The illegal opcode $03 is size 1 and not legal.
assert not op6502.decode(mem_at(0x0300, 0x03), 0x0300).legal

# 3. Cross-check against a6502: one line per legal opcode, assembled alone;
# the first byte is the opcode and the length is the size.
syntax = {
    'imp': '', 'acc': ' a', 'imm': ' #$12', 'zp': ' $12', 'zpx': ' $12,x', 'zpy': ' $12,y',
    'abs': ' $1234', 'abx': ' $1234,x', 'aby': ' $1234,y', 'ind': ' ($1234)',
    'izx': ' ($12,x)', 'izy': ' ($12),y', 'rel': ' lbl',
}
checked = 0
for code in legal:
    op = op6502.OPS[code]
    src = os.path.join(tmp, f'op{code:02x}.s')
    out = os.path.join(tmp, f'op{code:02x}.bin')
    with open(src, 'w', encoding='ascii') as f:
        f.write('        org $0300\n')
        f.write(f'        {op.mnemonic.lower()}{syntax[op.mode]}\n')
        if op.mode == 'rel':
            f.write('lbl\n')
    res = subprocess.run([a6502, '--bin', src, out], capture_output=True, text=True)
    assert res.returncode == 0, (hex(code), op.mnemonic, op.mode, res.stdout, res.stderr)
    data = open(out, 'rb').read()
    assert data[0] == code, (hex(code), op.mnemonic, op.mode, data.hex())
    assert len(data) == op.size, (hex(code), op.mnemonic, op.mode, len(data), op.size)
    checked += 1
assert checked == 151
print(f'op6502: {checked} opcodes cross-checked with a6502', file=sys.stderr)
T4

# ---- T3: images.py -----------------------------------------------------------
img="$re/images.py"

# frames: bursts at 100-139 and 300-305, --frames 1000. By hand (defaults: gap
# 60, settle 30,150,600, steady 2000, periodic 50000):
#   start: 1
#   burst 1 (100..139): pre 99; settle 139+30=169 and 139+150=289 (both < 300);
#     139+600=739 is not < 300, dropped
#   burst 2 (300..305): pre 299; settle 305+30=335, 305+150=455, 305+600=905
#     (no next burst, so all kept); steady 305+2000=2305 is beyond 1000
#   final: 999 (a run of 1000 frames is numbered 0..999; snapshot frame 1000 is never
#     reached, so the last snapshot frame is total-1)
python3 - "$tmp" <<'LOG'
import sys
out = sys.argv[1]
frames = list(range(100, 140)) + [300, 301, 302, 303, 304, 305]
with open(out + "/frames.log", "w", encoding="ascii", newline="\n") as f:
    f.write("# a2host disk log v1\n")
    f.write("frame\tcycle\tdrive\timage\ttrack\tsector\tphys\n")
    for i, frame in enumerate(frames):
        f.write(f"{frame}\t{frame * 100}\t1\tx.dsk\t00\t{i % 16:02X}\t{i % 16:02X}\n")
with open(out + "/empty.log", "w", encoding="ascii", newline="\n") as f:
    f.write("# a2host disk log v1\nframe\tcycle\tdrive\timage\ttrack\tsector\tphys\n")
LOG
want=$'1\tstart\n99\tpre\n169\tsettle\n289\tsettle\n299\tpre\n335\tsettle\n455\tsettle\n905\tsettle\n999\tfinal'
[ "$("$img" frames "$tmp/frames.log" --frames 1000 --kinds)" = "$want" ] || fail "frames --kinds: $("$img" frames "$tmp/frames.log" --frames 1000 --kinds)"
[ "$("$img" frames "$tmp/frames.log" --frames 1000 | tr '\n' ' ')" = "1 99 169 289 299 335 455 905 999 " ] ||
  fail "frames plain"

# A log with no events: frames 1 and N-1 only.
[ "$("$img" frames "$tmp/empty.log" --frames 500 | tr '\n' ' ')" = "1 499 " ] || fail "frames on an empty log"

# --periodic 250 adds 250 and 500 (kind periodic); 0 turns it off. Final is 599.
[ "$("$img" frames "$tmp/empty.log" --frames 600 --periodic 250 --kinds)" = $'1\tstart\n250\tperiodic\n500\tperiodic\n599\tfinal' ] ||
  fail "frames --periodic 250"

# Over --max: nothing on stdout, a message on stderr, status 1.
set +e
out=$("$img" frames "$tmp/frames.log" --frames 1000 --max 3 2>"$tmp/err-max")
rc=$?
set -e
[ "$rc" -eq 1 ] && [ -z "$out" ] && grep -q 'raise --max to allow' "$tmp/err-max" ||
  fail "frames --max 3: rc=$rc"

# build: one run (Z, A, B, C) and a second (E, D), with the rules of T3.
#   Z is first in run r1: its flags are discarded.
#   A (after Z): R at $0400 is kept (the byte is the same in Z and A); W at $0500
#     is dropped (the byte changed from $00 to $22).
#   B (after A): W at $0500 is dropped (changed $22 to $33); R at $0400 is kept;
#     X at $0300 is dropped and counted as smc (its operand $0301 changed from
#     $01 to $02).
#   C (after B, C equal to B): W at $0500 is kept now (the byte is the same as in B).
#   E is first in run r2: its flags are discarded.
#   D (after E, D equal to A): R at $0400 is kept again, and W at $0700 is kept;
#     the byte at $0600 changed (E has $77), so a flag there would be dropped.
# So the image of A (= D) has R at $0400 from both runs, and W at $0700 from r2.
python3 - "$tmp" <<'SNAPS'
import pathlib
import sys

root = pathlib.Path(sys.argv[1])

def snap(run, frame, ram_edits, acc_flags=None):
    d = root / run
    d.mkdir(exist_ok=True)
    ram = bytearray(65536)
    for addr, data in ram_edits:
        ram[addr:addr + len(data)] = data
    lc = bytes(16384)
    base = d / f"{frame:08d}"
    base.with_suffix(".ram").write_bytes(bytes(ram))
    base.with_suffix(".lc").write_bytes(lc)
    base.with_suffix(".regs").write_text(f"frame {frame}\n")
    if acc_flags is not None:
        acc = bytearray(65536)
        for addr, bits in acc_flags:
            acc[addr] = bits
        base.with_suffix(".acc").write_bytes(bytes(acc))

Z_EDITS = [(0x0400, b"\x11")]
A_EDITS = [(0x0300, b"\xa9\x01\x60"), (0x0400, b"\x11"), (0x0500, b"\x22")]
B_EDITS = [(0x0300, b"\xa9\x02\x60"), (0x0400, b"\x11"), (0x0500, b"\x33")]
E_EDITS = A_EDITS + [(0x0600, b"\x77")]
X, R, W = 1, 2, 4
snap("r1", 2, Z_EDITS, [(0x0400, R), (0x0500, W)])        # flags discarded (first)
snap("r1", 10, A_EDITS, [(0x0400, R), (0x0500, W)])
snap("r1", 20, B_EDITS, [(0x0300, X), (0x0400, R), (0x0500, W)])
snap("r1", 30, B_EDITS, [(0x0400, R), (0x0500, W)])
snap("r2", 4, E_EDITS, [(0x0300, X), (0x0700, W)])        # flags discarded (first)
snap("r2", 8, A_EDITS, [(0x0400, R), (0x0600, R), (0x0700, W)])
SNAPS

printf '10\tsettle\n' >"$tmp/kinds.tsv"
kbi="$tmp/kbi"
mkdir "$kbi"
work="$tmp/work"
out1=$("$img" build --kb "$kbi" --recording r1 --snap "$tmp/r1" --kinds "$tmp/kinds.tsv" --out "$work")
[ "$out1" = "build: 4 snapshots, 3 new images, 4 flag bytes kept, 1 smc_dropped" ] || fail "build r1: $out1"
out2=$("$img" build --kb "$kbi" --recording r2 --snap "$tmp/r2" --kinds "$tmp/kinds.tsv" --out "$work")
[ "$out2" = "build: 2 snapshots, 1 new images, 2 flag bytes kept, 0 smc_dropped" ] || fail "build r2: $out2"

# images.tsv: one row per image, in first-seen order, with the seen lists.
python3 - "$kbi/images.tsv" <<'ROWS' || fail "images.tsv content"
import sys
rows = [line.split("\t") for line in open(sys.argv[1], encoding="utf-8").read().split("\n") if line]
assert rows[0] == ["image", "main_hash", "lc_hash", "kind", "first_recording", "first_frame", "seen"], rows[0]
body = rows[1:]
assert len(body) == 4, body
by_frame = {(r[4], r[5]): r for r in body}
zr, ar, br, er = by_frame[("r1", "2")], by_frame[("r1", "10")], by_frame[("r1", "20")], by_frame[("r2", "4")]
assert zr[6] == "r1:2", zr
assert ar[6] == "r1:10,r2:8" and ar[3] == "settle", ar      # kind from --kinds; both runs
assert br[6] == "r1:20,r1:30" and br[3] == "-", br          # C is the same image as B
assert er[6] == "r2:4", er
ROWS

# Per image: the flags. The image of A is looked up from images.tsv.
python3 - "$kbi/images.tsv" "$work" <<'FLAGS' || fail "flags per image"
import pathlib
import sys

rows = [line.split("\t") for line in open(sys.argv[1], encoding="utf-8").read().split("\n")[1:] if line]
work = pathlib.Path(sys.argv[2])
by_frame = {r[6].split(",")[0]: r[0] for r in rows}
X, R, W = 1, 2, 4

def acc(image_id):
    path = work / (image_id + ".acc")
    if not path.exists():
        return {}
    data = path.read_bytes()
    assert len(data) == 65536, len(data)
    return {i: v for i, v in enumerate(data) if v}

z = by_frame["r1:2"]
assert not (work / (z + ".acc")).exists(), "first snapshot's flags were not discarded"
a = by_frame["r1:10"]
assert acc(a) == {0x0400: R, 0x0700: W}, acc(a)
b = by_frame["r1:20"]
assert acc(b) == {0x0400: R, 0x0500: W}, acc(b)
e = by_frame["r2:4"]
assert not (work / (e + ".acc")).exists(), "E's flags were not discarded"
FLAGS

# A second identical build changes nothing: same output, same files.
cp "$kbi/images.tsv" "$tmp/before.tsv"
cp -r "$work" "$tmp/work-before"
[ "$("$img" build --kb "$kbi" --recording r1 --snap "$tmp/r1" --kinds "$tmp/kinds.tsv" --out "$work")" = "build: 4 snapshots, 0 new images, 4 flag bytes kept, 1 smc_dropped" ] ||
  fail "build r1 again"
cmp -s "$tmp/before.tsv" "$kbi/images.tsv" || fail "second build changed images.tsv"
diff -r "$tmp/work-before" "$work" >/dev/null || fail "second build changed the work directory"

# ---- T5: provenance.py -----------------------------------------------------
prov="$re/provenance.py"
kb="$re/kb.py"
PYTHONPATH="$re" python3 - "$tmp" <<'T5' || fail "provenance checks"
import hashlib
import sys

import provenance

def sector(tag):
    return b"".join(hashlib.sha256(f"{tag}:{i}".encode()).digest() for i in range(8))

A, B, C, D, F, G = (sector(t) for t in "ABCDFG")
image = {
    'main': bytearray(0xC000),
    'lc1': bytearray(0x1000),
    'lc2': bytearray(0x1000),
    'hi': bytearray(0x2000),
}
image['main'][0x0800:0x0900] = A                       # A: once, in main
image['hi'][0x0100:0x0200] = B                         # B: once, in hi (offset 0x100)
image['main'][0x1000:0x1100] = C                       # C: twice in main
image['main'][0x2000:0x2100] = C
image['main'][0x3000:0x3100] = D                       # D and E: the same bytes, once
image['main'][0x4100:0x4200] = F[:128] + bytes([0xEE]) * 128   # F: quarters 2 and 3 gone
# G is absent.
image = {k: bytes(v) for k, v in image.items()}

E = D
sectors = [("d", 0, 1, A), ("d", 0, 2, B), ("d", 0, 3, C), ("d", 0, 4, D),
           ("d", 0, 5, E), ("d", 0, 6, F), ("d", 0, 7, G)]
hits = provenance.find_sectors(image, sectors)

def key(h):
    return (h.region, h.offset, h.sector, h.kind, h.q, h.dups)

got = sorted(key(h) for h in hits)
want = sorted([
    ('main', 0x0800, 1, 'full', None, 1),                # A
    ('hi', 0x0100, 2, 'full', None, 1),                  # B
    ('main', 0x1000, 3, 'full', None, 1),                # C, twice
    ('main', 0x2000, 3, 'full', None, 1),
    ('main', 0x3000, 4, 'full', None, 2),                # D and E share the place
    ('main', 0x3000, 5, 'full', None, 2),
    ('main', 0x4100, 6, 'quarter', 0, 1),                # F: quarters 0 and 1
    ('main', 0x4100, 6, 'quarter', 1, 1),
])
assert got == want, got

# A sector with 17 places gets 16 hits.
many = bytearray(0xC000)
for i in range(17):
    many[i * 0x100:(i + 1) * 0x100] = A
capped = provenance.find_sectors({'main': bytes(many), 'lc1': b'', 'lc2': b'', 'hi': b''},
                                 [("d", 0, 1, A)])
assert len(capped) == 16, len(capped)

# Quarter hits whose sector would start before the region, or run past its end,
# are skipped. Quarter 2 of F at the very end of lc1 would start at $0F40 and run
# to $1040; quarter 1 at offset $10 of hi would start at -$30. Quarter 0 at main
# $0100 is a valid start.
lc1 = bytearray(0x1000)
lc1[0x0FC0:0x1000] = F[128:192]
hi = bytearray(0x2000)
hi[0x0010:0x0050] = F[64:128]
main = bytearray(0xC000)
main[0x0100:0x0140] = F[0:64]
hits_edge = provenance.find_sectors(
    {'main': bytes(main), 'lc1': bytes(lc1), 'lc2': b'', 'hi': bytes(hi)},
    [("d", 0, 8, F)])
assert [(h.region, h.offset, h.q) for h in hits_edge] == [('main', 0x0100, 0)], hits_edge
T5

# The command on a disk: the sector (1,2) copied to main RAM, and nothing else.
python3 - "$tmp" <<'DSK'
import hashlib
import pathlib
import sys

out = pathlib.Path(sys.argv[1])
image = bytearray()
for t in range(35):
    for s in range(16):
        image += b"".join(hashlib.sha256(f"p{t}.{s}.{i}".encode()).digest() for i in range(8))
(out / "p.dsk").write_bytes(bytes(image))
ram = bytearray(65536)
offset = (1 * 16 + 2) * 256
ram[0x0800:0x0900] = image[offset:offset + 256]
(out / "pwork").mkdir()
(out / "pwork" / "I00000000.ram").write_bytes(bytes(ram))
(out / "pwork" / "I00000000.lc").write_bytes(bytes(16384))
DSK
kbp="$tmp/kbp"
"$kb" init --kb "$kbp" p="$tmp/p.dsk" >/dev/null
"$prov" --kb "$kbp" --image "$tmp/pwork/I00000000" p="$tmp/p.dsk" >"$tmp/prov.tsv" ||
  fail "provenance command exited $?"
[ "$(cat "$tmp/prov.tsv")" = $'region\toffset\tdisk\ttrack\tsector\tkind\tq\tdups\nmain\t0800\tp\t01\t02\tfull\t-\t1' ] ||
  fail "provenance output: $(cat "$tmp/prov.tsv")"

# ---- T6: flagtrack.py ---------------------------------------------------------
PYTHONPATH="$re" python3 - <<'T6' || fail "flagtrack checks"
import flagtrack
import op6502

def branch_result(code):
    """Run the instructions in code, then decode the branch that ends it."""
    mem = bytearray(65536)
    mem[0x0300:0x0300 + len(code)] = bytes(code)
    state = flagtrack.State()
    pc = 0x0300
    while True:
        inst = op6502.decode(mem, pc)
        if inst.flow == 'branch':
            return state.branch(inst)
        state.step(inst)
        pc += inst.size

cases = [
    ([0x18, 0x90, 0x02], True),                   # CLC; BCC
    ([0x38, 0x90, 0x02], False),                  # SEC; BCC
    ([0xA9, 0x00, 0xF0, 0x02], True),             # LDA #0; BEQ
    ([0xA9, 0x01, 0xF0, 0x02], False),            # LDA #1; BEQ
    ([0xA9, 0x80, 0x30, 0x02], True),             # LDA #$80; BMI
    ([0xA2, 0x01, 0xCA, 0xF0, 0x02], True),       # LDX #1; DEX; BEQ
    ([0xA9, 0x05, 0xC9, 0x05, 0xF0, 0x02], True),  # LDA #5; CMP #5; BEQ
    ([0xA9, 0x05, 0xC9, 0x05, 0xB0, 0x02], True),  # LDA #5; CMP #5; BCS
    ([0xA9, 0x05, 0xC9, 0x06, 0x90, 0x02], True),  # LDA #5; CMP #6; BCC
    ([0xA9, 0x05, 0xC9, 0x06, 0x30, 0x02], True),  # LDA #5; CMP #6; BMI
    ([0xAD, 0x00, 0x20, 0xF0, 0x02], None),       # LDA $2000; BEQ
    ([0xB8, 0x50, 0x02], True),                   # CLV; BVC
    ([0x29, 0x00, 0xF0, 0x02], True),             # AND #0 on an unknown A; BEQ
    ([0x09, 0xFF, 0x30, 0x02], True),             # ORA #$FF on an unknown A; BMI
    ([0xA9, 0x03, 0xAA, 0xCA, 0xCA, 0xCA, 0xF0, 0x02], True),  # LDA #3; TAX; DEX x3; BEQ
    ([0xA9, 0x00, 0x69, 0x01, 0xF0, 0x02], None),  # LDA #0; ADC #1; BEQ
    ([0xA9, 0x00, 0x20, 0x00, 0x03, 0xF0, 0x02], None),  # LDA #0; JSR; BEQ
    ([0xA9, 0x00, 0xEA, 0xF0, 0x02], True),       # LDA #0; NOP; BEQ
    ([0xA9, 0x00, 0x85, 0x10, 0xF0, 0x02], True),  # LDA #0; STA $10; BEQ
]
for number, (code, want) in enumerate(cases, start=1):
    got = branch_result(code)
    assert got is want, (number, [hex(b) for b in code], got, want)
print(f'flagtrack: {len(cases)} cases', file=__import__("sys").stderr)
T6

# ---- T7: reach.py --------------------------------------------------------------
# Each case builds a synthetic image (.ram, .lc, .acc) and runs reach.py. The
# claimed bytes are checked exactly. Addresses are in the 64K view; the physical
# index of a language-card byte is its offset in .lc (bank 1 at 0, bank 2 at
# $1000, high at $2000), and the .acc index of $D000+ is $C000+ for bank 1.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T7' || fail "reach checks"
import filecmp
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
REACH = os.path.join(re_dir, 'reach.py')


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def build(name, ram=(), lc=(), x=()):
    """ram: (addr, bytes) in main RAM; lc: (lc index, bytes); x: .acc indexes with X."""
    mem = bytearray(65536)
    lc_mem = bytearray(16384)
    acc = bytearray(65536)
    for addr, data in ram:
        mem[addr:addr + len(data)] = bytes(data)
    for index, data in lc:
        lc_mem[index:index + len(data)] = bytes(data)
    for index in x:
        acc[index] = 1
    prefix = os.path.join(tmp, name)
    for suffix, data in (('.ram', mem), ('.lc', lc_mem), ('.acc', acc)):
        with open(prefix + suffix, 'wb') as f:
            f.write(data)
    return prefix


def write_list(name, text):
    path = os.path.join(tmp, name)
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)
    return path


def reach(prefix, out_name, *args):
    out = os.path.join(tmp, out_name)
    result = subprocess.run([sys.executable, REACH, '--image', prefix, *args, '--out', out],
                            capture_output=True, text=True)
    if result.returncode != 0:
        fail('reach exit', result.stderr)
    with open(out, encoding='utf-8') as f:
        lines = f.read().splitlines()
    if lines[0] != 'kind\tstart\tend\tnote':
        fail('header', lines[0])
    rows = []
    for line in lines[1:]:
        kind, start, end, note = line.split('\t')
        rows.append((kind, int(start, 16), int(end, 16), note))
    if not result.stderr.startswith('reach: '):
        fail('summary line', result.stderr)
    return rows, out


def claimed(rows):
    got = set()
    for kind, start, end, _ in rows:
        if kind in ('obs', 'static'):
            got.update(range(start, end + 1))
    return got


def pairs(rows, kind):
    return [(s, e) for k, s, e, _ in rows if k == kind]


def notes(rows, kind):
    return [note for k, _s, _e, note in rows if k == kind]


def kind_at(rows, addr):
    for kind, start, end, _ in rows:
        if kind in ('obs', 'static') and start <= addr <= end:
            return kind
    return None


def span(start, end):
    return set(range(start, end + 1))


def expect(what, got, want):
    if got != want:
        fail(what, f'got {sorted(hex(a) for a in got)} want {sorted(hex(a) for a in want)}')


def expect_eq(what, got, want):
    if got != want:
        fail(what, f'got {got!r} want {want!r}')


# 1. CLC/BCC: $0300 18 90 03 EA EA EA 60; seed $0300.
code = [0x18, 0x90, 0x03, 0xEA, 0xEA, 0xEA, 0x60]
p = build('c1', ram=[(0x0300, code)], x=[0x0300])
rows, _ = reach(p, 'c1.tsv', '--seeds', write_list('none.txt', ''))
expect('1 flags claims', claimed(rows), {0x300, 0x301, 0x302, 0x306})
expect_eq('1 skipped', pairs(rows, 'skipped'), [(0x303, 0x303)])
expect_eq('1 seed kind', kind_at(rows, 0x300), 'obs')
expect_eq('1 static kind', kind_at(rows, 0x301), 'static')
expect_eq('1 note', 'BCC' in notes(rows, 'skipped')[0] and 'C=0' in notes(rows, 'skipped')[0], True)
rows, _ = reach(p, 'c1n.tsv', '--no-flags')
expect('1 no-flags claims', claimed(rows), span(0x300, 0x306))
expect_eq('1 no-flags skipped', pairs(rows, 'skipped'), [])

# 2. LDA #0/BEQ: $0310 A9 00 F0 02 A9 05 60; seed $0310.
p = build('c2', ram=[(0x0310, [0xA9, 0x00, 0xF0, 0x02, 0xA9, 0x05, 0x60])], x=[0x0310])
rows, _ = reach(p, 'c2.tsv')
expect('2 claims', claimed(rows), {0x310, 0x311, 0x312, 0x313, 0x316})
expect_eq('2 skipped', pairs(rows, 'skipped'), [(0x314, 0x314)])

# 3. Unknown flag: $0320 AD 00 20 F0 02 EA EA 60; both arms claimed.
p = build('c3', ram=[(0x0320, [0xAD, 0x00, 0x20, 0xF0, 0x02, 0xEA, 0xEA, 0x60])], x=[0x0320])
rows, _ = reach(p, 'c3.tsv')
expect('3 claims', claimed(rows), span(0x320, 0x327))
expect_eq('3 skipped', pairs(rows, 'skipped'), [])

# 4. Label in the middle: $0330 A9 00 EA F0 02 EA EA 60. Seed $0330 only, then
#    with an extra seed at $0332.
code = [0xA9, 0x00, 0xEA, 0xF0, 0x02, 0xEA, 0xEA, 0x60]
p = build('c4', ram=[(0x0330, code)], x=[0x0330])
rows, _ = reach(p, 'c4a.tsv')
expect('4a claims', claimed(rows), {0x330, 0x331, 0x332, 0x333, 0x334, 0x337})
expect_eq('4a skipped', pairs(rows, 'skipped'), [(0x335, 0x335)])
rows, _ = reach(p, 'c4b.tsv', '--seeds', write_list('s4.txt', '0332  # the label\n'))
expect('4b claims', claimed(rows), span(0x330, 0x337))
expect_eq('4b skipped', pairs(rows, 'skipped'), [])

# 5. Illegal opcode: $0340 EA FF 60; claims $0340 only.
p = build('c5', ram=[(0x0340, [0xEA, 0xFF, 0x60])], x=[0x0340])
rows, _ = reach(p, 'c5.tsv')
expect('5 claims', claimed(rows), {0x340})
expect_eq('5 bad-op', pairs(rows, 'bad-op'), [(0x341, 0x341)])

# 6. Call and return: $0350 20 60 03 EA 60; $0360 60. With --noreturn $0360 the
#    NOP and RTS at $0353-$0354 are not claimed.
p = build('c6', ram=[(0x0350, [0x20, 0x60, 0x03, 0xEA, 0x60]), (0x0360, [0x60])], x=[0x0350])
rows, _ = reach(p, 'c6.tsv')
expect('6 claims', claimed(rows), span(0x350, 0x354) | {0x360})
rows, _ = reach(p, 'c6n.tsv', '--noreturn', write_list('nr6.txt', '0360\n'))
expect('6 noreturn claims', claimed(rows), {0x350, 0x351, 0x352, 0x360})

# 7. Inline call: $0370 20 00 04 11 22 EA 60; $0400 60; --inline-call "0400 2".
p = build('c7', ram=[(0x0370, [0x20, 0x00, 0x04, 0x11, 0x22, 0xEA, 0x60]), (0x0400, [0x60])],
          x=[0x0370])
rows, _ = reach(p, 'c7.tsv', '--inline-call', write_list('ic7.txt', '0400 2\n'))
expect('7 claims', claimed(rows), {0x370, 0x371, 0x372, 0x375, 0x376, 0x400})
expect_eq('7 inline', pairs(rows, 'inline'), [(0x373, 0x374)])

# 8. BRK: $0380 00 77 EA 60; only $0380 claimed.
p = build('c8', ram=[(0x0380, [0x00, 0x77, 0xEA, 0x60])], x=[0x0380])
rows, _ = reach(p, 'c8.tsv')
expect('8 claims', claimed(rows), {0x380})
expect_eq('8 inline', pairs(rows, 'inline'), [(0x381, 0x381)])
expect_eq('8 brk-return', pairs(rows, 'brk-return'), [(0x382, 0x382)])

# 9. Indirect jump: $0390 6C 00 05.
p = build('c9', ram=[(0x0390, [0x6C, 0x00, 0x05])], x=[0x0390])
rows, _ = reach(p, 'c9.tsv')
expect('9 claims', claimed(rows), {0x390, 0x391, 0x392})
expect_eq('9 indirect', pairs(rows, 'indirect'), [(0x390, 0x390)])
expect_eq('9 pointer note', '0500' in notes(rows, 'indirect')[0], True)

# 10. ROM call: $03A0 20 ED FD 60; $FDED holds EA EA 60 in the high bank (no X
#     flag there). $FDED is not followed; $03A3 is claimed.
p = build('c10', ram=[(0x03A0, [0x20, 0xED, 0xFD, 0x60])],
          lc=[(0x2000 + 0x1DED, [0xEA, 0xEA, 0x60])], x=[0x03A0])
rows, _ = reach(p, 'c10.tsv')
got = claimed(rows)
expect('10 claims', got, span(0x3A0, 0x3A3))
expect_eq('10 rom not followed', 0xFDED in got, False)
rows, _ = reach(p, 'c10n.tsv', '--no-flags')
expect('10 no-flags claims', claimed(rows), span(0x3A0, 0x3A3))

# 11. Determinism and bank: a bank-1 seed at $D100 (RTS, bank 1 index $C100) runs
#     under --bank 1 and is ignored under --bank 2 (bank 2 has no flag there).
p = build('c11', lc=[(0x0100, [0x60]), (0x1100, [0x60])], x=[0xC100])
rows1, out1 = reach(p, 'c11a.tsv', '--bank', '1')
expect_eq('11 bank 1 claims', claimed(rows1), {0xD100})
expect_eq('11 bank 1 kind', kind_at(rows1, 0xD100), 'obs')
rows2, _ = reach(p, 'c11b.tsv', '--bank', '2')
expect('11 bank 2 claims', claimed(rows2), set())
_, out2 = reach(p, 'c11c.tsv', '--bank', '1')
expect_eq('11 deterministic', filecmp.cmp(out1, out2, shallow=False), True)

print('reach: 11 cases', file=sys.stderr)
T7

# ---- T8: dispatch.py -----------------------------------------------------------
# Each case builds a synthetic image, runs reach.py, then dispatch.py. Seeds and
# the stdout rows are checked exactly. Flags: X = 1, W = 4 in the .acc.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T8' || fail "dispatch checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
REACH = os.path.join(re_dir, 'reach.py')
DISPATCH = os.path.join(re_dir, 'dispatch.py')


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def build(name, ram=(), x=(), w=()):
    mem = bytearray(65536)
    acc = bytearray(65536)
    for addr, data in ram:
        mem[addr:addr + len(data)] = bytes(data)
    for addr in x:
        acc[addr] |= 1
    for addr in w:
        acc[addr] |= 4
    prefix = os.path.join(tmp, name)
    with open(prefix + '.ram', 'wb') as f:
        f.write(mem)
    with open(prefix + '.lc', 'wb') as f:
        f.write(bytes(16384))
    with open(prefix + '.acc', 'wb') as f:
        f.write(acc)
    return prefix


def write_list(name, text):
    path = os.path.join(tmp, name)
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)
    return path


def reach(prefix, out_name, *args):
    out = os.path.join(tmp, out_name)
    result = subprocess.run([sys.executable, REACH, '--image', prefix, *args, '--out', out],
                            capture_output=True, text=True)
    if result.returncode != 0:
        fail('reach exit', result.stderr)
    return out


def dispatch(sub, prefix, reach_file, seeds_name=None):
    cmd = [sys.executable, DISPATCH, sub, '--image', prefix, '--reach', reach_file]
    seeds = None
    if seeds_name:
        seeds = os.path.join(tmp, seeds_name)
        cmd += ['--seeds-out', seeds]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        fail(f'dispatch {sub} exit', result.stderr)
    if not result.stderr.startswith('dispatch '):
        fail('summary line', result.stderr)
    return result.stdout, seeds, result.stderr


def tsv_rows(text):
    lines = text.splitlines()
    if not lines or lines[0] != 'kind\tstart\tend\tnote':
        fail('header', lines[:1])
    rows = []
    for line in lines[1:]:
        kind, start, end, note = line.split('\t')
        rows.append((kind, int(start, 16), int(end, 16), note))
    return rows


def seed_list(path):
    with open(path, encoding='utf-8') as f:
        return [int(line, 16) for line in f.read().split()]


def claimed(reach_file):
    got = set()
    with open(reach_file, encoding='utf-8') as f:
        next(f)
        for line in f:
            kind, start, end, _ = line.rstrip('\n').split('\t')
            if kind in ('obs', 'static'):
                got.update(range(int(start, 16), int(end, 16) + 1))
    return got


# 1. Indirect: $0300 6C 00 05 (JMP ($0500)), $0500: 00 04, $0400: 60. Seed $0300.
p = build('i1', ram=[(0x0300, [0x6C, 0x00, 0x05]), (0x0500, [0x00, 0x04]), (0x0400, [0x60])],
          x=[0x0300])
r = reach(p, 'i1.tsv')
out, seeds, _ = dispatch('indirect', p, r, 'i1.seeds')
rows = tsv_rows(out)
if [row for row in rows if row[0] == 'target'] != [('target', 0x400, 0x400, 'indirect via ptr=0500')]:
    fail('1 indirect rows', rows)
if seed_list(seeds) != [0x400]:
    fail('1 indirect seeds', seed_list(seeds))

# 1b. The same with a W flag on $0500: rejected, no seed.
p = build('i1b', ram=[(0x0300, [0x6C, 0x00, 0x05]), (0x0500, [0x00, 0x04]), (0x0400, [0x60])],
          x=[0x0300], w=[0x0500])
r = reach(p, 'i1b.tsv')
out, seeds, _ = dispatch('indirect', p, r, 'i1b.seeds')
rows = tsv_rows(out)
if [row[0] for row in rows] != ['rejected'] or 'written' not in rows[0][3]:
    fail('1b rejected', rows)
if seed_list(seeds) != []:
    fail('1b seeds', seed_list(seeds))

# 2. RTS dispatch: $0300 BD 20 03 48 BD 30 03 48 60; high table 03 04 04 at $0320,
#    low table FF 0F 1F at $0330. Targets $0400, $0410, $0420 (word + 1).
ram = [(0x0300, [0xBD, 0x20, 0x03, 0x48, 0xBD, 0x30, 0x03, 0x48, 0x60]),
       (0x0320, [0x03, 0x04, 0x04]), (0x0330, [0xFF, 0x0F, 0x1F]),
       (0x0400, [0x60]), (0x0410, [0x60]), (0x0420, [0x60])]
p = build('r2', ram=ram, x=[0x0300])
r = reach(p, 'r2.tsv')
out, seeds, _ = dispatch('rts', p, r, 'r2.seeds')
rows = tsv_rows(out)
got = seed_list(seeds)
if got != [0x400, 0x410, 0x420]:
    fail('2 rts seeds', [hex(a) for a in got])
tables = sorted((s, e) for k, s, e, n in rows if k == 'table')
if tables != [(0x320, 0x322), (0x330, 0x332)]:
    fail('2 rts tables', tables)

# 2b. Swap the two LDA operands: the same seeds and tables.
ram = [(0x0300, [0xBD, 0x30, 0x03, 0x48, 0xBD, 0x20, 0x03, 0x48, 0x60]),
       (0x0320, [0x03, 0x04, 0x04]), (0x0330, [0xFF, 0x0F, 0x1F]),
       (0x0400, [0x60]), (0x0410, [0x60]), (0x0420, [0x60])]
p = build('r2b', ram=ram, x=[0x0300])
r = reach(p, 'r2b.tsv')
out, seeds, _ = dispatch('rts', p, r, 'r2b.seeds')
if seed_list(seeds) != [0x400, 0x410, 0x420]:
    fail('2b swapped seeds', seed_list(seeds))
rows = tsv_rows(out)
if sorted((s, e) for k, s, e, n in rows if k == 'table') != [(0x320, 0x322), (0x330, 0x332)]:
    fail('2b swapped tables', rows)

# 2c. The seeds, given to reach, claim the three routines.
r2 = reach(p, 'r2c.tsv', '--seeds', write_list('r2c.seeds', '0400\n0410\n0420\n'))
for a in (0x400, 0x410, 0x420):
    if a not in claimed(r2):
        fail('2c routine not claimed', hex(a))

# 3. Pointer table: $0600 holds the words $0300 $0400 $0410 $0420 $0300. The four
#    targets are claimed code (X flags), so they are starts and not new seeds.
ram = [(0x0600, [0x00, 0x03, 0x00, 0x04, 0x10, 0x04, 0x20, 0x04, 0x00, 0x03])]
code = [(0x0300, [0x60]), (0x0400, [0x60]), (0x0410, [0x60]), (0x0420, [0x60])]
p = build('p3', ram=ram + code, x=[0x0300, 0x0400, 0x0410, 0x0420])
r = reach(p, 'p3.tsv')
out, seeds, _ = dispatch('ptrtab', p, r, 'p3.seeds')
rows = tsv_rows(out)
tables = [(s, e, n) for k, s, e, n in rows if k == 'table']
if not tables or tables[0][:2] != (0x600, 0x609) or 'count=5' not in [
        n for k, s, e, n in rows if k == 'table' and s == 0x600][0]:
    fail('3 ptrtab run of 5', tables)
if seed_list(seeds) != []:
    fail('3 ptrtab seeds', seed_list(seeds))

# 3b. A run of 3 is not a table.
ram = [(0x0600, [0x00, 0x03, 0x00, 0x04, 0x10, 0x04])]
p = build('p3b', ram=ram + code, x=[0x0300, 0x0400, 0x0410, 0x0420])
r = reach(p, 'p3b.tsv')
out, _, _ = dispatch('ptrtab', p, r, 'p3b.seeds')
if [row for row in tsv_rows(out) if row[0] == 'table' and row[1] == 0x600]:
    fail('3b run of 3 found')

# 3c. A run of 6 with one miss ($FFFF) in the middle is found.
ram = [(0x0600, [0x00, 0x03, 0x00, 0x04, 0x10, 0x04, 0xFF, 0xFF, 0x20, 0x04, 0x00, 0x03])]
p = build('p3c', ram=ram + code, x=[0x0300, 0x0400, 0x0410, 0x0420])
r = reach(p, 'p3c.tsv')
out, _, _ = dispatch('ptrtab', p, r, 'p3c.seeds')
if [row for row in tsv_rows(out) if row[0] == 'table' and row[1] == 0x600 and 'count=6' in row[3]] == []:
    fail('3c run of 6 with a miss', out)

# 3d. A miss at the start is not found: $FFFF then four good words.
ram = [(0x0600, [0xFF, 0xFF, 0x00, 0x03, 0x00, 0x04, 0x10, 0x04])]
p = build('p3d', ram=ram + code, x=[0x0300, 0x0400, 0x0410, 0x0420])
r = reach(p, 'p3d.tsv')
out, _, _ = dispatch('ptrtab', p, r, 'p3d.seeds')
if [row for row in tsv_rows(out) if row[0] == 'table' and row[1] == 0x600]:
    fail('3d miss at start found')

# 3e. Split table: lo bytes 10 20 30 40 at $0700, hi bytes 05 05 05 05 at $0710; the
#     words are $0510 $0520 $0530 $0540, so those are code too. (Hi bytes 03/04 would
#     also pair with the zero bytes at $0000, which the scan meets first.)
ram = [(0x0700, [0x10, 0x20, 0x30, 0x40]), (0x0710, [0x05, 0x05, 0x05, 0x05])]
code3e = code + [(0x0510, [0x60]), (0x0520, [0x60]), (0x0530, [0x60]), (0x0540, [0x60])]
p = build('p3e', ram=ram + code3e, x=[0x0300, 0x0400, 0x0410, 0x0420, 0x0510, 0x0520, 0x0530, 0x0540])
r = reach(p, 'p3e.tsv')
out, _, _ = dispatch('ptrtab', p, r, 'p3e.seeds')
rows = tsv_rows(out)
if not [row for row in rows if row[0] == 'table' and row[1] == 0x700 and 'count=4' in row[3]]:
    fail('3e split lo at $0700', rows)
if not [row for row in rows if row[0] == 'table' and row[1] == 0x710 and 'count=4' in row[3]]:
    fail('3e split hi at $0710', rows)

# 4. Keys: $0300 AD 00 C0 C9 C1 F0 04 C9 D0 D0 F6 60: the read at $0300 compares with C1, D0.
p = build('k4', ram=[(0x0300, [0xAD, 0x00, 0xC0, 0xC9, 0xC1, 0xF0, 0x04, 0xC9, 0xD0,
                                0xD0, 0xF6, 0x60])], x=[0x0300])
r = reach(p, 'k4.tsv')
out, _, _ = dispatch('keys', p, r)
if out != '0300\tC1,D0\n':
    fail('4 keys C1,D0', repr(out))

# 4b. A routine with no compare: $0300 20 00 04 C9 8D 60, $0400 AD 00 C0 60. The read at
#     $0400 has no compare; its caller at $0300 compares with 8D after the call.
p = build('k4b', ram=[(0x0300, [0x20, 0x00, 0x04, 0xC9, 0x8D, 0x60]),
                      (0x0400, [0xAD, 0x00, 0xC0, 0x60])], x=[0x0300, 0x0400])
r = reach(p, 'k4b.tsv')
out, _, _ = dispatch('keys', p, r)
if out != '0400\t8D\n':
    fail('4b keys through a caller', repr(out))

print('dispatch: 13 cases', file=sys.stderr)
T8

# ---- T9: gaps.py -----------------------------------------------------------------
# A routine in bank 2 at $D900 (lc index $1900). Reach does not follow a call from
# main RAM into $D000+ unless the target is fetched, so the routine stays unclaimed
# and only the JSR in claimed code at $0300 refers to it.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T9' || fail "gaps checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
REACH = os.path.join(re_dir, 'reach.py')
GAPS = os.path.join(re_dir, 'gaps.py')
ROUTINE = [0xA9, 0x01, 0x8D, 0x00, 0x03, 0x60]  # LDA #1; STA $0300; RTS


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def build(name, main=(), lc2=(), x=()):
    """main: (addr, bytes) below $C000; lc2: (addr in $D000-$DFFF, bytes) for bank 2; x: seed addrs."""
    mem = bytearray(65536)
    lc = bytearray(16384)
    acc = bytearray(65536)
    for addr, data in main:
        mem[addr:addr + len(data)] = bytes(data)
    for addr, data in lc2:
        index = addr - 0xD000 + 0x1000
        lc[index:index + len(data)] = bytes(data)
    for addr in x:
        acc[addr] |= 1
    prefix = os.path.join(tmp, name)
    for suffix, data in (('.ram', mem), ('.lc', lc), ('.acc', acc)):
        with open(prefix + suffix, 'wb') as f:
            f.write(data)
    return prefix


def reach(prefix, out_name):
    out = os.path.join(tmp, out_name)
    result = subprocess.run([sys.executable, REACH, '--image', prefix, '--out', out],
                            capture_output=True, text=True)
    if result.returncode != 0:
        fail('reach exit', result.stderr)
    return out


def gaps(prefix, reach_file, tables=None):
    cmd = [sys.executable, GAPS, '--image', prefix, '--reach', reach_file]
    if tables:
        cmd += ['--tables', tables]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        fail('gaps exit', result.stderr)
    lines = result.stdout.splitlines()
    if lines[0] != 'start\tend\tscore\trefs\tclaimed':
        fail('header', lines[0])
    rows = {}
    for line in lines[1:]:
        start, end, score, refs, mark = line.split('\t')
        rows[int(start, 16)] = (int(end, 16), int(score), int(refs), mark)
    return rows


# (a) The JSR at $0300 refers to $D900: claimed, with one reference, score 3.
p = build('ga', main=[(0x0300, [0x20, 0x00, 0xD9, 0x60])], x=[0x0300],
          lc2=[(0xD900, ROUTINE)])
r = reach(p, 'ga.tsv')
rows = gaps(p, r)
if rows.get(0xD900) != (0xD905, 3, 1, 'yes'):
    fail('(a) routine with a reference', rows.get(0xD900))
# Starting one byte later, $D902 (STA $0300; RTS), has no reference and is not claimed.
if rows.get(0xD902, (0, 0, 0, 'no'))[3] != 'no':
    fail('(a) $D902 claimed', rows.get(0xD902))

# (b) The same routine with no reference: listed, not claimed.
p = build('gb', main=[(0x0300, [0x60])], x=[0x0300], lc2=[(0xD900, ROUTINE)])
r = reach(p, 'gb.tsv')
rows = gaps(p, r)
if rows.get(0xD900) != (0xD905, 0, 0, 'no'):
    fail('(b) routine without a reference', rows.get(0xD900))

# (c) Sixteen bytes of ASCII text at $DA00: candidates exist (a JMP ends some), but
#     none has a reference, so none is claimed.
text = b'HELLO, WORLD!!!.'
p = build('gc', main=[(0x0300, [0x60])], x=[0x0300], lc2=[(0xDA00, text)])
r = reach(p, 'gc.tsv')
rows = gaps(p, r)
if any(mark == 'yes' for start, (end, s, refs, mark) in rows.items() if 0xDA00 <= start <= 0xDA0F):
    fail('(c) text claimed', rows)

# (d) A run of zero bytes at $DB00: every candidate reaches a BRK; none is valid.
p = build('gd', main=[(0x0300, [0x60])], x=[0x0300], lc2=[(0xDB00, bytes(16)), (0xDB10, [0x60])])
r = reach(p, 'gd.tsv')
rows = gaps(p, r)
if any(0xDB00 <= start <= 0xDB0F for start in rows):
    fail('(d) zero run gave a candidate', rows)

print('gaps: 4 cases', file=sys.stderr)
T9

# ---- T10: datafind.py and view.py ------------------------------------------------
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T10' || fail "datafind and view checks"
import os
import struct
import subprocess
import sys
import zlib

re_dir, tmp = sys.argv[1], sys.argv[2]
DATAFIND = os.path.join(re_dir, 'datafind.py')
VIEW = os.path.join(re_dir, 'view.py')


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def build(name, main=(), acc=()):
    """main: (addr, bytes) in main RAM; acc: (addr, flags) for the main region."""
    ram = bytearray(65536)
    flags = bytearray(65536)
    for addr, data in main:
        ram[addr:addr + len(data)] = bytes(data)
    for addr, value in acc:
        flags[addr] = value
    prefix = os.path.join(tmp, name)
    with open(prefix + '.ram', 'wb') as f:
        f.write(ram)
    with open(prefix + '.lc', 'wb') as f:
        f.write(bytes(16384))
    with open(prefix + '.acc', 'wb') as f:
        f.write(flags)
    return prefix


def reach_file(name, rows):
    path = os.path.join(tmp, name)
    with open(path, 'w', encoding='utf-8') as f:
        f.write('kind\tstart\tend\tnote\n')
        for kind, start, end in rows:
            f.write(f'{kind}\t{start:04X}\t{end:04X}\t-\n')
    return path


def run(cmd):
    result = subprocess.run([sys.executable, *cmd], capture_output=True, text=True)
    if result.returncode != 0:
        fail('exit', result.stderr)
    return result.stdout


def table(text):
    lines = text.splitlines()
    return lines[0].split('\t'), [line.split('\t') for line in lines[1:]]


# strings: $0300 high "HELLO" + CR (the terminator $00 at $0306 is in the range);
#          $0320 low "hello" + CR + terminator; $0340 "AB12" + CR has 2 letters (no);
#          $0380 "HELLO" with an obs claim over it (excluded).
p = build('s1', main=[(0x0300, [0xC8, 0xC5, 0xCC, 0xCC, 0xCF, 0x8D, 0x00]),
                      (0x0320, [0x68, 0x65, 0x6C, 0x6C, 0x6F, 0x0D, 0x00]),
                      (0x0340, [0xC1, 0xC2, 0xB1, 0xB2, 0x8D, 0x00]),
                      (0x0380, [0xC8, 0xC5, 0xCC, 0xCC, 0xCF, 0x8D])])
out = run([DATAFIND, 'strings', '--image', p])
head, rows = table(out)
if head != ['region', 'start', 'end', 'style', 'text', 'read']:
    fail('strings header', head)
got = [(r[0], r[1], r[2], r[3], r[4]) for r in rows]
want = [('main', '0300', '0306', 'high', 'HELLO.'),
        ('main', '0320', '0326', 'low', 'hello.'),
        ('main', '0380', '0386', 'high', 'HELLO.')]
if got != want:
    fail('strings rows', got)
if any(r[5] != '-' for r in rows):
    fail('read column without R flags', rows)

reach_rows = reach_file('s1.reach', [('obs', 0x0380, 0x0385)])
out = run([DATAFIND, 'strings', '--image', p, '--reach', reach_rows])
_, rows = table(out)
if [r[1] for r in rows] != ['0300', '0320']:
    fail('strings with code claim', rows)

# strings: R flags make the read column yes.
p = build('s2', main=[(0x0300, [0xC8, 0xC5, 0xCC, 0xCC, 0xCF, 0x8D])],
          acc=[(0x0302, 0x02)])
_, rows = table(run([DATAFIND, 'strings', '--image', p]))
if [r[5] for r in rows] != ['read=yes']:
    fail('strings read flag', rows)

# tables: R at $0400-$0403; B at $0410 with R at $0410, $0412, $0415.
p = build('t1', acc=[(0x0400 + i, 0x02) for i in range(4)] +
          [(0x0410, 0x08 | 0x02), (0x0412, 0x02), (0x0415, 0x02)])
reach_rows = reach_file('t1.reach', [])
head, rows = table(run([DATAFIND, 'tables', '--image', p, '--reach', reach_rows]))
if head != ['kind', 'region', 'start', 'end', 'note']:
    fail('tables header', head)
got = sorted((r[0], r[1], r[2], r[3], r[4]) for r in rows)
want = sorted([('data-obs', 'main', '0400', '0403', 'read'),
               ('data-obs', 'main', '0410', '0415', 'read'),
               ('data-obs', 'main', '0410', '0415', 'table base=0410')])
if got != want:
    fail('tables rows', got)

# tables: code claimed over $0412 splits the read range and stops the table.
reach_rows = reach_file('t1b.reach', [('obs', 0x0412, 0x0413)])
_, rows = table(run([DATAFIND, 'tables', '--image', p, '--reach', reach_rows]))
got = sorted((r[2], r[3], r[4]) for r in rows if r[1] == 'main' and r[2] == '0410')
if got != [('0410', '0410', 'read'), ('0410', '0410', 'table base=0410')]:
    fail('tables with a code claim', got)

# view hex: $0300-$0310 holds "HELLO, WORLD 1234" (17 bytes).
p = build('v1', main=[(0x0300, b'HELLO, WORLD 1234')])
out = run([VIEW, 'hex', '--image', p, '--range', '0300-0310'])
want = ('0300  48 45 4C 4C 4F 2C 20 57 4F 52 4C 44 20 31 32 33  |HELLO, WORLD 123|\n'
        '0310  34' + ' ' * 45 + '  |4|\n')
if out != want:
    fail('view hex', out)
if run([VIEW, 'text', '--image', p, '--range', '0300-0310']) != 'HELLO, WORLD 1234\n':
    fail('view text')


# view png: $0500-$0503 = 01 00 03 00, two bytes a row: 14 pixels wide, two rows.
def read_png(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        fail('png signature')
    pos = 8
    idat = b''
    width = height = None
    while pos < len(data):
        length, = struct.unpack('>I', data[pos:pos + 4])
        tag = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b'IHDR':
            width, height = struct.unpack('>II', body[:8])
        elif tag == b'IDAT':
            idat += body
    raw = zlib.decompress(idat)
    stride = 1 + width
    rows = []
    for y in range(height):
        line = raw[y * stride:(y + 1) * stride]
        if line[0] != 0:
            fail('png filter byte')
        rows.append(list(line[1:]))
    return width, height, rows


p = build('v2', main=[(0x0500, [0x01, 0x00, 0x03, 0x00])])
png = os.path.join(tmp, 'v2.png')
run([VIEW, 'png', '--image', p, '--range', '0500-0503', '--bytes-per-row', '2',
     '--out', png, '--scale', '1'])
width, height, rows = read_png(png)
if (width, height) != (14, 2):
    fail('png size', (width, height))
if rows[0] != [255] + [0] * 13:
    fail('png row 0', rows[0])
if rows[1] != [255, 255] + [0] * 12:
    fail('png row 1', rows[1])
run([VIEW, 'png', '--image', p, '--range', '0500-0503', '--bytes-per-row', '2', '--out', png])
width, height, rows = read_png(png)
if (width, height) != (28, 4):
    fail('png default scale size', (width, height))
if rows[0][:4] != [255, 255, 0, 0] or rows[2][:4] != [255, 255, 255, 255]:
    fail('png scaled pixels', (rows[0][:4], rows[2][:4]))

print('datafind and view: 8 cases', file=sys.stderr)
T10

# ---- T11: coverage.py --------------------------------------------------------------
# A synthetic disk (one disk, d1) and one image. Sectors on track 0:
#   s00 boot (uniform, read, protected)      s01 code A       s02 table B (class unread)
#   s03 text C                               s04 mixed D      s05 10 code bytes E
#   s06 uniform, read (F)                    s07 A again (identical bytes to s01)
# The image has A at main $0800, B at $1000, C at $1100, D at $1200, E at $1300.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T11' || fail "coverage checks"
import hashlib
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
COVERAGE = os.path.join(re_dir, 'coverage.py')
kbdir = os.path.join(tmp, 'kb11')
work = os.path.join(tmp, 'work11')
os.makedirs(kbdir, exist_ok=True)
os.makedirs(work, exist_ok=True)


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def write(path, text):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def tsv(header, rows):
    return '\n'.join(['\t'.join(header)] + ['\t'.join(r) for r in rows]) + '\n'


A = b'\xA9\x01' * 128
B = bytes(range(256))
C = (b'HELLO' * 52)[:256]
D = bytes((i * 37) & 0xFF for i in range(256))
E = b'\xEA' * 255 + b'\x00'
sectors_content = {(0, 0): bytes(256), (0, 1): A, (0, 2): B, (0, 3): C, (0, 4): D,
                   (0, 5): E, (0, 6): bytes(256), (0, 7): A}
disk = bytearray(143360)
for (t, s), data in sectors_content.items():
    off = (t * 16 + s) * 256
    disk[off:off + 256] = data
disk_path = os.path.join(tmp, 'd1.dsk')
with open(disk_path, 'wb') as f:
    f.write(disk)
sha = hashlib.sha256(bytes(disk)).hexdigest()

write(os.path.join(kbdir, 'disks.tsv'), tsv(
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    [['d1', 'd1.dsk', '143360', sha, 'dsk-dos33']]))
write(os.path.join(kbdir, 'images.tsv'), tsv(
    ['image', 'main_hash', 'lc_hash', 'kind', 'first_recording', 'first_frame', 'seen'],
    [['Itest', '0' * 16, '0' * 16, '-', 'eos', '1', '-']]))
sector_header = ['disk', 'track', 'sector', 'phys', 'offset', 'hash', 'fill', 'class',
                 'overlay', 'confidence', 'evidence']
write(os.path.join(kbdir, 'sectors.tsv'), tsv(sector_header, [
    ['d1', '00', '00', '00', '-', '-', '00', 'boot', '-', 'inferred', 'loads.tsv boot sector'],
    ['d1', '00', '01', '01', '-', '-', '-', 'loaded', '-', 'observed', 'loads.tsv frame 5'],
    ['d1', '00', '02', '02', '-', '-', '-', 'unread', '-', 'inferred', 'claims.tsv'],
    ['d1', '00', '03', '03', '-', '-', '-', 'loaded', '-', 'observed', 'loads.tsv frame 5'],
    ['d1', '00', '04', '04', '-', '-', '-', 'loaded', '-', 'observed', 'loads.tsv frame 5'],
    ['d1', '00', '05', '05', '-', '-', '-', 'loaded', '-', 'observed', 'loads.tsv frame 5'],
    ['d1', '00', '06', '06', '-', '-', '00', 'loaded', '-', 'observed', 'loads.tsv frame 5'],
    ['d1', '00', '07', '07', '-', '-', '-', 'loaded', '-', 'observed', 'loads.tsv frame 5'],
]))
write(os.path.join(kbdir, 'loads.tsv'), tsv(
    ['recording', 'frame', 'cycle', 'group', 'disk', 'track', 'sector', 'ram_lo', 'ram_hi',
     'bank', 'evidence'],
    [['eos', '5', '100', 'L01', 'd1', '00', f'{s:02X}', '-', '-', '-', 'loads.tsv'] for s in range(8)]))

ram = bytearray(0x10000)
for addr, data in ((0x0800, A), (0x1000, B), (0x1100, C), (0x1200, D), (0x1300, E)):
    ram[addr:addr + 256] = data
acc = bytearray(0x10000)
acc[0x0800] = 0x01  # X: the opcode at $0800 ran; $0801 is its operand (x)
prefix = os.path.join(work, 'Itest')
with open(prefix + '.ram', 'wb') as f:
    f.write(ram)
with open(prefix + '.lc', 'wb') as f:
    f.write(bytes(16384))
with open(prefix + '.acc', 'wb') as f:
    f.write(acc)
write(prefix + '.reach.tsv', tsv(['kind', 'start', 'end', 'note'], [
    ['obs', '0800', '0801', '-'], ['static', '0802', '083F', '-'],
    ['static', '1200', '127F', '-'], ['static', '1300', '1309', '-']]))
write(prefix + '.tables.tsv', tsv(['kind', 'start', 'end', 'note'], [
    ['table', '1000', '10FF', 'rts-table words count=128 seeds=0']]))
write(prefix + '.strings.tsv', tsv(['region', 'start', 'end', 'style', 'text', 'read'], [
    ['main', '1100', '11FF', 'high', 'HELLO', '-']]))
write(prefix + '.data.tsv', tsv(['kind', 'region', 'start', 'end', 'note'], [
    ['data-obs', 'main', '1280', '12FF', 'read']]))


def run(*args):
    result = subprocess.run([sys.executable, COVERAGE, *args], capture_output=True, text=True)
    if result.returncode != 0:
        fail('coverage exit', result.stderr)
    return result.stdout


def read(name):
    with open(os.path.join(kbdir, name), encoding='utf-8') as f:
        return f.read()


def snapshot():
    return {n: read(n) for n in ('access.tsv', 'claims.tsv', 'sectors.tsv')}


out = run('collect', '--kb', kbdir, '--work', work, '--image-strings', 'd1=' + disk_path)
if out.strip() != ('collect: 1 images, 842 projected bytes, 0 unprojected claimed bytes, '
                '0 transformed bytes'):
    fail('collect summary', out)
want_access = tsv(['disk', 'track', 'sector', 'start', 'end', 'flags', 'evidence'], [
    ['d1', '00', '01', '00', '00', 'X', 'P2:1'],
    ['d1', '00', '01', '01', '01', 'x', 'P2:1'],
    ['d1', '00', '07', '00', '00', 'X', 'P2:1'],
    ['d1', '00', '07', '01', '01', 'x', 'P2:1']])
if read('access.tsv') != want_access:
    fail('access.tsv', read('access.tsv'))
want_claims = tsv(['disk', 'track', 'sector', 'start', 'end', 'kind', 'evidence'], [
    ['d1', '00', '01', '00', '01', 'code-obs', 'access:1'],
    ['d1', '00', '01', '02', '3F', 'code-static', 'reach:1'],
    ['d1', '00', '02', '00', 'FF', 'table', 'dispatch:1 rts-table'],
    ['d1', '00', '03', '00', 'FF', 'text', 'datafind:1'],
    ['d1', '00', '04', '00', '7F', 'code-static', 'reach:1'],
    ['d1', '00', '04', '80', 'FF', 'data-obs', 'datafind:1'],
    ['d1', '00', '05', '00', '09', 'code-static', 'reach:1'],
    ['d1', '00', '07', '00', '01', 'code-obs', 'access:1'],
    ['d1', '00', '07', '02', '3F', 'code-static', 'reach:1']])
if read('claims.tsv') != want_claims:
    fail('claims.tsv', read('claims.tsv'))

# classify: 6 sectors change; s00 (boot) and s05 (10 bytes) do not.
out = run('classify', '--kb', kbdir)
if out.strip() != 'classify: 6 sectors changed':
    fail('classify summary', out)
rows = {line.split('\t')[2]: line.split('\t') for line in read('sectors.tsv').splitlines()[1:]}
expect = {
    '00': ('boot', 'inferred'),
    '01': ('code', 'inferred'),
    '02': ('data', 'inferred'),
    '03': ('text', 'inferred'),
    '04': ('mixed', 'inferred'),
    '05': ('loaded', 'observed'),
    '06': ('empty', 'observed'),
    '07': ('code', 'inferred'),
}
for sector, (klass, conf) in expect.items():
    got = (rows[sector][7], rows[sector][9])
    if sector in ('00', '05'):
        if got != (klass, 'observed' if sector == '05' else 'inferred'):
            fail(f'classify s{sector} unchanged', got)
    elif got != (klass, conf):
        fail(f'classify s{sector}', got)
if rows['06'][10] != 'fill=00':
    fail('empty evidence', rows['06'])

# report: the counts over the six read, non-uniform sectors.
out = run('report', '--kb', kbdir, '--list-unclaimed', '--top', '40')
lines = out.splitlines()
if lines[0] != 'd1: read_nonuniform=1536 claimed=906 code=266 oplist=0 data=384 text=256 record=0 sig=0 unclaimed=630':
    fail('report line', lines[0])
want_unclaimed = ['disk\ttrack\tsector\tstart\tend', 'd1\t00\t05\t0A\tFF',
                  'd1\t00\t01\t40\tFF', 'd1\t00\t07\t40\tFF']
if lines[1:] != want_unclaimed:
    fail('unclaimed ranges', lines[1:])

# A second collect and classify change nothing.
before = snapshot()
run('collect', '--kb', kbdir, '--work', work, '--image-strings', 'd1=' + disk_path)
if run('classify', '--kb', kbdir).strip() != 'classify: 0 sectors changed':
    fail('classify is not idempotent')
if snapshot() != before:
    fail('collect or classify is not idempotent')

# collect -j 4 (a process pool) writes the same files as -j 1.
import shutil
for tag, extra in (('j1', []), ('j4', ['-j', '4'])):
    shutil.copytree(kbdir, kbdir + '.' + tag)
    run('collect', '--kb', kbdir + '.' + tag, '--work', work, '--image-strings', '--rebuild',
        *extra, 'd1=' + disk_path)
for name in ('access.tsv', 'claims.tsv'):
    with open(os.path.join(kbdir + '.j1', name), 'rb') as f1, \
         open(os.path.join(kbdir + '.j4', name), 'rb') as f4:
        if f1.read() != f4.read():
            fail('collect -j 4 differs from -j 1', name)

print('coverage: 7 checks', file=sys.stderr)
T11

echo "re-analysis-test: ok"
