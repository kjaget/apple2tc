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

echo "re-analysis-test: ok"
