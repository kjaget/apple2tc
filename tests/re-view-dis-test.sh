#!/bin/bash
# Tests of view.py dis (P7 T2): one line per instruction, the X flag from .acc,
# symbols per bank, and BRK op lists decoded or not. Synthetic images built here
# only; no disk images, no emulator. The build directory argument is optional and
# unused, so the script runs the same as the other re-*-test.sh files.
set -euo pipefail

if [ "$#" -gt 1 ]; then
  echo "Usage: $0 [<build-dir>]" >&2
  exit 2
fi

here=$(cd "$(dirname "$0")" && pwd)
re="$here/../tools/re"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

python3 - "$re" "$tmp" <<'PY' || fail "view dis checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
VIEW = os.path.join(re_dir, 'view.py')


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what}\n{detail}')


# Main RAM at $0300: every addressing mode, an illegal opcode, a BRK whose op list
# decodes (MOVE 3 bytes, HALT 1, FF end), an illegal byte, a BRK whose list does not
# decode (op 03 has no length), then RTS and JMP START.
MAIN = bytes.fromhex(
    'A912'      # 0300 LDA #$12
    'A540'      # 0302 LDA $40 (PTR)
    'B541'      # 0304 LDA $41,X
    'B642'      # 0306 LDX $42,Y
    'AD0004'    # 0308 LDA $0400 (DATA)
    'BD3412'    # 030B LDA $1234,X
    'B95634'    # 030E LDA $3456,Y
    '6C0005'    # 0311 JMP ($0500)
    'A150'      # 0314 LDA ($50,X)
    'B160'      # 0316 LDA ($60),Y
    '0A'        # 0318 ASL A
    'D0FE'      # 0319 BNE to itself (LOOP)
    '00'        # 031B BRK, op list from 031C
    '011020'    # 031C MOVE 10 20
    '02'        # 031F HALT
    'FF'        # 0320 end of list
    '02'        # 0321 illegal
    '00'        # 0322 BRK, list does not decode
    '03'        # 0323 op 03 has no length
    '60'        # 0324 RTS
    '4C0003'    # 0325 JMP START
)
# Bank 1 at $D000: LDA #$01; JMP $D000. Bank 2 at $D000: LDA #$02; RTS.
BANK1 = bytes.fromhex('A9014C00D0')
BANK2 = bytes.fromhex('A90260')
MAIN_FLAGS = (0x0300, 0x0304, 0x0311, 0x031C, 0x0322)


def build(name, acc=True):
    ram = bytearray(0x10000)
    ram[0x0300:0x0300 + len(MAIN)] = MAIN
    lc = bytearray(0x4000)
    lc[0x0000:len(BANK1)] = BANK1
    lc[0x1000:0x1000 + len(BANK2)] = BANK2
    prefix = os.path.join(tmp, name)
    with open(prefix + '.ram', 'wb') as f:
        f.write(bytes(ram))
    with open(prefix + '.lc', 'wb') as f:
        f.write(bytes(lc))
    if acc:
        flags = bytearray(0x10000)
        for addr in MAIN_FLAGS:
            flags[addr] = 1
        flags[0xC000] = 1  # bank 1 $D000 (physical index C000)
        flags[0xD000] = 1  # bank 2 $D000 (physical index D000)
        with open(prefix + '.acc', 'wb') as f:
            f.write(bytes(flags))
    return prefix


SYMBOLS = os.path.join(tmp, 'syms.tsv')
with open(SYMBOLS, 'w', encoding='utf-8') as f:
    f.write('# test symbols\n'
            '0300\tSTART\n'
            '0319\tLOOP\n'
            '0040\tPTR\n'
            '0400\tDATA\n'
            '0400\tOTHER\n'
            'D000:1\tBANK1ENTRY\n'
            'D000:2\tBANK2ENTRY\n')
OPS = os.path.join(tmp, 'ops.tsv')
with open(OPS, 'w', encoding='utf-8') as f:
    f.write('op\tlen_min\tname\n01\t3\tMOVE\n02\t1\tHALT\n03\t-\tSKIP\n')


def run(args, status=0):
    proc = subprocess.run([sys.executable, VIEW, 'dis'] + args,
                          capture_output=True, text=True)
    if proc.returncode != status:
        fail(f'exit {proc.returncode}, want {status}: {args}', proc.stderr)
    return proc.stdout, proc.stderr


main = build('main')

# 1. Every addressing mode, the flags, symbols, op lists, illegal bytes.
want = '''START:
0300 X A9 12    LDA #$12
0302 . A5 40    LDA PTR
0304 X B5 41    LDA $41,X
0306 . B6 42    LDX $42,Y
0308 . AD 00 04 LDA DATA
030B . BD 34 12 LDA $1234,X
030E . B9 56 34 LDA $3456,Y
0311 X 6C 00 05 JMP ($0500)
0314 . A1 50    LDA ($50,X)
0316 . B1 60    LDA ($60),Y
0318 . 0A       ASL A
LOOP:
0319 . D0 FE    BNE LOOP
031B . 00       BRK
031C X 01 10 20 .op 01 MOVE
031F . 02       .op 02 HALT
0320 . FF       .end
0321 . 02       .byte $02
0322 X 00       BRK
; list not decoded
0323 . 03       .byte $03
0324 . 60       RTS
0325 . 4C 00 03 JMP START
'''
got, _ = run(['--image', main, '--from', '0300', '--to', '0325',
               '--symbols', SYMBOLS, '--ops', OPS])
if got != want:
    fail('listing with symbols and ops', got)

# 2. No .acc: the flag column is blank; --to limits the instructions that start.
noacc = build('noacc', acc=False)
got, _ = run(['--image', noacc, '--from', '0300', '--to', '0302'])
if got != '0300   A9 12    LDA #$12\n0302   A5 40    LDA $40\n':
    fail('no .acc, --to 0302', got)

# 3. Bank 1 at $D000: its own symbol, its own flags.
got, _ = run(['--image', main, '--bank', '1', '--from', 'D000', '--to', 'D002',
              '--symbols', SYMBOLS])
if got != ('BANK1ENTRY:\nD000 X A9 01    LDA #$01\n'
           'D002 . 4C 00 D0 JMP BANK1ENTRY\n'):
    fail('bank 1 at D000', got)

# 4. Bank 2 at $D000: a different routine, and the bank 2 symbol only.
got, _ = run(['--image', main, '--bank', '2', '--from', 'D000', '--to', 'D002',
              '--symbols', SYMBOLS])
if got != ('BANK2ENTRY:\nD000 X A9 02    LDA #$02\n'
           'D002 . 60       RTS\n'):
    fail('bank 2 at D000', got)

# 5. Without --bank, $D000 is not in the image: the listing stops with an error.
_, err = run(['--image', main, '--from', 'D000', '--to', 'D000'], status=2)
if 'not in the image' not in err:
    fail('no bank at D000', err)

print('view dis: 5 cases', file=sys.stderr)
PY
echo "view dis tests passed"
