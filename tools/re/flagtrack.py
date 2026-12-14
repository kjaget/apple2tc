#!/usr/bin/env python3
"""Known-flag tracking: which conditional branches always go one way.

The 6502 has no branch-always instruction, so a program often writes an
unconditional jump as a conditional branch whose flag is already known (parent
plan, section 7). This module follows the registers and flags through a
straight-line run of instructions and says, for a branch, whether it is always
taken, never taken, or unknown.

The model is deliberately small. A value is known only when it follows from
immediate operands: loads, transfers, increments and decrements, compares and
the logical operations with an immediate operand, and the flag clears and sets.
Any other instruction makes every register and flag it writes unknown
(op6502 says which those are). A JSR makes everything unknown, because the
callee can do anything. Unknown is None; known flags are True or False.

Standard library only. Uses op6502 for the instruction table.
"""

import op6502

# Conditional branches: the flag each reads, and the flag value that takes it.
BRANCH_FLAG = {
    'BCC': ('C', False), 'BCS': ('C', True),
    'BEQ': ('Z', True), 'BNE': ('Z', False),
    'BMI': ('N', True), 'BPL': ('N', False),
    'BVC': ('V', False), 'BVS': ('V', True),
}

# Load immediate and compare immediate: the register each one uses.
LOAD_REG = {'LDA': 'a', 'LDX': 'x', 'LDY': 'y'}
COMPARE_REG = {'CMP': 'a', 'CPX': 'x', 'CPY': 'y'}
STEP_REG = {'INX': ('x', 1), 'DEX': ('x', -1), 'INY': ('y', 1), 'DEY': ('y', -1)}
TRANSFER = {'TAX': ('a', 'x'), 'TAY': ('a', 'y'), 'TXA': ('x', 'a'), 'TYA': ('y', 'a')}
LOGIC = {'AND', 'ORA', 'EOR'}


class State:
    """The known values of a, x, y and the flags C, Z, N, V after some instructions.

    Every value starts unknown (None).
    """

    def __init__(self):
        self.reg = {'a': None, 'x': None, 'y': None}
        self.flag = {'C': None, 'Z': None, 'N': None, 'V': None}

    def _set_reg(self, name, value):
        """Set a register to a known value, with Z and N from that value."""
        self.reg[name] = value
        self.flag['Z'] = value == 0
        self.flag['N'] = bool(value & 0x80)

    def _unknown(self, inst):
        """Make everything the instruction writes unknown (its op6502 entry)."""
        op = op6502.OPS[inst.opcode]
        for name in op.regs.split():
            if name in self.reg:
                self.reg[name] = None
        for name in op.flags:
            self.flag[name] = None

    def step(self, inst):
        """Update the state after one decoded instruction (an op6502.Inst)."""
        m = inst.mnemonic
        if not inst.legal:
            self.reg = {name: None for name in self.reg}
            self.flag = {name: None for name in self.flag}
            return
        if m == 'JSR':
            self.reg = {name: None for name in self.reg}
            self.flag = {name: None for name in self.flag}
            return
        if m in ('CLC', 'SEC'):
            self.flag['C'] = m == 'SEC'
            return
        if m == 'CLV':
            self.flag['V'] = False
            return
        if m in LOAD_REG and inst.mode == 'imm':
            self._set_reg(LOAD_REG[m], inst.operand)
            return
        if m in STEP_REG:
            name, delta = STEP_REG[m]
            if self.reg[name] is not None:
                self._set_reg(name, (self.reg[name] + delta) & 0xFF)
            else:
                self._unknown(inst)
            return
        if m in TRANSFER:
            src, dst = TRANSFER[m]
            if self.reg[src] is not None:
                self._set_reg(dst, self.reg[src])
            else:
                self._unknown(inst)
            return
        if m in LOGIC and inst.mode == 'imm':
            a = self.reg['a']
            if a is not None:
                value = {'AND': a & inst.operand, 'ORA': a | inst.operand,
                         'EOR': a ^ inst.operand}[m]
                self._set_reg('a', value)
            elif m == 'AND' and inst.operand == 0x00:
                self._set_reg('a', 0x00)
            elif m == 'ORA' and inst.operand == 0xFF:
                self._set_reg('a', 0xFF)
            else:
                self._unknown(inst)
            return
        if m in COMPARE_REG and inst.mode == 'imm':
            value = self.reg[COMPARE_REG[m]]
            if value is None:
                self.flag['C'] = self.flag['Z'] = self.flag['N'] = None
            else:
                imm = inst.operand
                self.flag['C'] = value >= imm
                self.flag['Z'] = value == imm
                self.flag['N'] = bool(((value - imm) & 0xFF) & 0x80)
            return
        # Everything else, including the instructions that write nothing
        # (stores, NOP, JMP, branches, SEI, CLI, SED, CLD): _unknown changes only
        # what op6502 says the instruction writes.
        self._unknown(inst)

    def branch(self, inst):
        """True if the branch is always taken, False if never, None if unknown."""
        flag, taken_when = BRANCH_FLAG[inst.mnemonic]
        value = self.flag[flag]
        if value is None:
            return None
        return value == taken_when
