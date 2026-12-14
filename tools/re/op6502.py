#!/usr/bin/env python3
"""6502 opcode table and decoder for the P2 static-analysis tools.

The table covers the 151 documented NMOS 6502 opcodes. Every other byte is
`illegal`: mnemonic `???`, size 1, flow `illegal`.

Each legal opcode has a mode, a size, a flow kind, the flags it writes (a
string of N V Z C) and the registers it writes (space-separated a x y sp). The flags and
registers feed the known-flag analysis in flagtrack.py.

Flow kinds: next, branch (conditional relative), jump (JMP abs), jump_ind
(JMP (abs)), call (JSR), return (RTS, RTI), brk (BRK), illegal.

The table is checked against the project's assembler (tests/re-analysis-test.sh)
and against the instructions the emulator executes (T13).

Standard library only.

Usage as a library:
    import op6502
    inst = op6502.decode(image, pc)      # image: bytes-like, mem[i] for 0 <= i < 65536
"""

import collections

MODE_SIZE = {
    'imp': 1, 'acc': 1,
    'imm': 2, 'zp': 2, 'zpx': 2, 'zpy': 2, 'izx': 2, 'izy': 2, 'rel': 2,
    'abs': 3, 'abx': 3, 'aby': 3, 'ind': 3,
}

# (opcode, mnemonic, mode) for the 151 legal opcodes.
LEGAL = [
    # ADC
    (0x69, 'ADC', 'imm'), (0x65, 'ADC', 'zp'), (0x75, 'ADC', 'zpx'), (0x6D, 'ADC', 'abs'),
    (0x7D, 'ADC', 'abx'), (0x79, 'ADC', 'aby'), (0x61, 'ADC', 'izx'), (0x71, 'ADC', 'izy'),
    # AND
    (0x29, 'AND', 'imm'), (0x25, 'AND', 'zp'), (0x35, 'AND', 'zpx'), (0x2D, 'AND', 'abs'),
    (0x3D, 'AND', 'abx'), (0x39, 'AND', 'aby'), (0x21, 'AND', 'izx'), (0x31, 'AND', 'izy'),
    # ASL
    (0x0A, 'ASL', 'acc'), (0x06, 'ASL', 'zp'), (0x16, 'ASL', 'zpx'), (0x0E, 'ASL', 'abs'),
    (0x1E, 'ASL', 'abx'),
    # branches
    (0x90, 'BCC', 'rel'), (0xB0, 'BCS', 'rel'), (0xF0, 'BEQ', 'rel'), (0x30, 'BMI', 'rel'),
    (0xD0, 'BNE', 'rel'), (0x10, 'BPL', 'rel'), (0x50, 'BVC', 'rel'), (0x70, 'BVS', 'rel'),
    # BIT
    (0x24, 'BIT', 'zp'), (0x2C, 'BIT', 'abs'),
    # BRK
    (0x00, 'BRK', 'imp'),
    # flag clears and sets
    (0x18, 'CLC', 'imp'), (0xD8, 'CLD', 'imp'), (0x58, 'CLI', 'imp'), (0xB8, 'CLV', 'imp'),
    # CMP
    (0xC9, 'CMP', 'imm'), (0xC5, 'CMP', 'zp'), (0xD5, 'CMP', 'zpx'), (0xCD, 'CMP', 'abs'),
    (0xDD, 'CMP', 'abx'), (0xD9, 'CMP', 'aby'), (0xC1, 'CMP', 'izx'), (0xD1, 'CMP', 'izy'),
    # CPX, CPY
    (0xE0, 'CPX', 'imm'), (0xE4, 'CPX', 'zp'), (0xEC, 'CPX', 'abs'),
    (0xC0, 'CPY', 'imm'), (0xC4, 'CPY', 'zp'), (0xCC, 'CPY', 'abs'),
    # DEC, DEX, DEY
    (0xC6, 'DEC', 'zp'), (0xD6, 'DEC', 'zpx'), (0xCE, 'DEC', 'abs'), (0xDE, 'DEC', 'abx'),
    (0xCA, 'DEX', 'imp'), (0x88, 'DEY', 'imp'),
    # EOR
    (0x49, 'EOR', 'imm'), (0x45, 'EOR', 'zp'), (0x55, 'EOR', 'zpx'), (0x4D, 'EOR', 'abs'),
    (0x5D, 'EOR', 'abx'), (0x59, 'EOR', 'aby'), (0x41, 'EOR', 'izx'), (0x51, 'EOR', 'izy'),
    # INC, INX, INY
    (0xE6, 'INC', 'zp'), (0xF6, 'INC', 'zpx'), (0xEE, 'INC', 'abs'), (0xFE, 'INC', 'abx'),
    (0xE8, 'INX', 'imp'), (0xC8, 'INY', 'imp'),
    # JMP, JSR
    (0x4C, 'JMP', 'abs'), (0x6C, 'JMP', 'ind'), (0x20, 'JSR', 'abs'),
    # LDA
    (0xA9, 'LDA', 'imm'), (0xA5, 'LDA', 'zp'), (0xB5, 'LDA', 'zpx'), (0xAD, 'LDA', 'abs'),
    (0xBD, 'LDA', 'abx'), (0xB9, 'LDA', 'aby'), (0xA1, 'LDA', 'izx'), (0xB1, 'LDA', 'izy'),
    # LDX, LDY
    (0xA2, 'LDX', 'imm'), (0xA6, 'LDX', 'zp'), (0xB6, 'LDX', 'zpy'), (0xAE, 'LDX', 'abs'),
    (0xBE, 'LDX', 'aby'),
    (0xA0, 'LDY', 'imm'), (0xA4, 'LDY', 'zp'), (0xB4, 'LDY', 'zpx'), (0xAC, 'LDY', 'abs'),
    (0xBC, 'LDY', 'abx'),
    # LSR
    (0x4A, 'LSR', 'acc'), (0x46, 'LSR', 'zp'), (0x56, 'LSR', 'zpx'), (0x4E, 'LSR', 'abs'),
    (0x5E, 'LSR', 'abx'),
    # NOP
    (0xEA, 'NOP', 'imp'),
    # ORA
    (0x09, 'ORA', 'imm'), (0x05, 'ORA', 'zp'), (0x15, 'ORA', 'zpx'), (0x0D, 'ORA', 'abs'),
    (0x1D, 'ORA', 'abx'), (0x19, 'ORA', 'aby'), (0x01, 'ORA', 'izx'), (0x11, 'ORA', 'izy'),
    # stack
    (0x48, 'PHA', 'imp'), (0x08, 'PHP', 'imp'), (0x68, 'PLA', 'imp'), (0x28, 'PLP', 'imp'),
    # ROL, ROR
    (0x2A, 'ROL', 'acc'), (0x26, 'ROL', 'zp'), (0x36, 'ROL', 'zpx'), (0x2E, 'ROL', 'abs'),
    (0x3E, 'ROL', 'abx'),
    (0x6A, 'ROR', 'acc'), (0x66, 'ROR', 'zp'), (0x76, 'ROR', 'zpx'), (0x6E, 'ROR', 'abs'),
    (0x7E, 'ROR', 'abx'),
    # RTI, RTS
    (0x40, 'RTI', 'imp'), (0x60, 'RTS', 'imp'),
    # SBC
    (0xE9, 'SBC', 'imm'), (0xE5, 'SBC', 'zp'), (0xF5, 'SBC', 'zpx'), (0xED, 'SBC', 'abs'),
    (0xFD, 'SBC', 'abx'), (0xF9, 'SBC', 'aby'), (0xE1, 'SBC', 'izx'), (0xF1, 'SBC', 'izy'),
    # SEC, SED, SEI
    (0x38, 'SEC', 'imp'), (0xF8, 'SED', 'imp'), (0x78, 'SEI', 'imp'),
    # STA, STX, STY
    (0x85, 'STA', 'zp'), (0x95, 'STA', 'zpx'), (0x8D, 'STA', 'abs'), (0x9D, 'STA', 'abx'),
    (0x99, 'STA', 'aby'), (0x81, 'STA', 'izx'), (0x91, 'STA', 'izy'),
    (0x86, 'STX', 'zp'), (0x96, 'STX', 'zpy'), (0x8E, 'STX', 'abs'),
    (0x84, 'STY', 'zp'), (0x94, 'STY', 'zpx'), (0x8C, 'STY', 'abs'),
    # transfers
    (0xAA, 'TAX', 'imp'), (0xA8, 'TAY', 'imp'), (0xBA, 'TSX', 'imp'), (0x8A, 'TXA', 'imp'),
    (0x9A, 'TXS', 'imp'), (0x98, 'TYA', 'imp'),
]

BRANCHES = {'BCC', 'BCS', 'BEQ', 'BMI', 'BNE', 'BPL', 'BVC', 'BVS'}

# Flags each mnemonic writes, from the usual 6502 table. Decimal and interrupt
# flags are not tracked, so CLD, SED, CLI, SEI and BRK write none of N V Z C.
FLAGS = {
    'ADC': 'NVZC', 'SBC': 'NVZC', 'PLP': 'NVZC', 'RTI': 'NVZC',
    'AND': 'NZ', 'ORA': 'NZ', 'EOR': 'NZ',
    'ASL': 'NZC', 'LSR': 'NZC', 'ROL': 'NZC', 'ROR': 'NZC',
    'BIT': 'NVZ',
    'CLC': 'C', 'SEC': 'C', 'CLV': 'V',
    'CMP': 'NZC', 'CPX': 'NZC', 'CPY': 'NZC',
    'DEC': 'NZ', 'DEX': 'NZ', 'DEY': 'NZ', 'INC': 'NZ', 'INX': 'NZ', 'INY': 'NZ',
    'LDA': 'NZ', 'LDX': 'NZ', 'LDY': 'NZ', 'PLA': 'NZ',
    'TAX': 'NZ', 'TAY': 'NZ', 'TXA': 'NZ', 'TYA': 'NZ', 'TSX': 'NZ',
}

# Registers each mnemonic writes, as space-separated names from a x y sp.
# Shifts and rotates write A only in accumulator mode (see _regs).
REGS = {
    'ADC': 'a', 'SBC': 'a', 'AND': 'a', 'ORA': 'a', 'EOR': 'a', 'LDA': 'a',
    'PLA': 'a sp', 'TXA': 'a', 'TYA': 'a',
    'LDX': 'x', 'INX': 'x', 'DEX': 'x', 'TAX': 'x', 'TSX': 'x',
    'LDY': 'y', 'INY': 'y', 'DEY': 'y', 'TAY': 'y',
    'TXS': 'sp', 'PHA': 'sp', 'PHP': 'sp', 'PLP': 'sp',
    'JSR': 'sp', 'RTS': 'sp', 'RTI': 'sp', 'BRK': 'sp',
}
ACC_SHIFTS = {'ASL', 'LSR', 'ROL', 'ROR'}


def _flow(mnemonic, mode):
    if mnemonic in BRANCHES:
        return 'branch'
    if mnemonic == 'JMP':
        return 'jump_ind' if mode == 'ind' else 'jump'
    if mnemonic == 'JSR':
        return 'call'
    if mnemonic in ('RTS', 'RTI'):
        return 'return'
    if mnemonic == 'BRK':
        return 'brk'
    return 'next'


def _regs(mnemonic, mode):
    names = set(REGS.get(mnemonic, '').split())
    if mnemonic in ACC_SHIFTS and mode == 'acc':
        names.add('a')
    return ' '.join(r for r in ('a', 'x', 'y', 'sp') if r in names)


Op = collections.namedtuple('Op', 'opcode mnemonic mode size flow flags regs legal')


def _build():
    by_code = {code: (mnemonic, mode) for code, mnemonic, mode in LEGAL}
    if len(by_code) != len(LEGAL):
        raise AssertionError('duplicate opcode in LEGAL')
    table = []
    for code in range(256):
        if code in by_code:
            mnemonic, mode = by_code[code]
            table.append(Op(code, mnemonic, mode, MODE_SIZE[mode], _flow(mnemonic, mode),
                            FLAGS.get(mnemonic, ''), _regs(mnemonic, mode), True))
        else:
            table.append(Op(code, '???', '-', 1, 'illegal', '', '', False))
    return table


OPS = _build()
assert sum(1 for op in OPS if op.legal) == 151


Inst = collections.namedtuple('Inst', 'opcode mnemonic mode size flow operand target legal')


def _signed8(value):
    return value - 256 if value >= 128 else value


def decode(mem, pc):
    """Decode the instruction at pc.

    mem[i] gives the byte at address i; addresses wrap at 16 bits, so a read
    past $FFFF takes the byte at the low end of memory. operand is the value
    of the operand bytes (0 if there are none; for a branch, the raw offset
    byte). target is the address a branch, JMP abs or JSR goes to, else None.
    The offset of a branch is relative to pc + 2 and wraps within 16 bits.
    """
    def byte(i):
        return mem[i & 0xFFFF]

    op = OPS[byte(pc)]
    operand = 0
    if op.size == 2:
        operand = byte(pc + 1)
    elif op.size == 3:
        operand = byte(pc + 1) | (byte(pc + 2) << 8)
    target = None
    if op.flow == 'branch':
        target = (pc + 2 + _signed8(operand)) & 0xFFFF
    elif op.flow in ('jump', 'call'):
        target = operand
    return Inst(op.opcode, op.mnemonic, op.mode, op.size, op.flow, operand, target, op.legal)


def legal_opcodes():
    """The legal opcodes in ascending order."""
    return [op.opcode for op in OPS if op.legal]
