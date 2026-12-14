#!/usr/bin/env python3
"""Static reachability: which bytes of a memory image are code.

Starting from seeds (addresses known to be code: the opcodes that ran, and
any the user gives), this follows the control flow of the image the way a
disassembler does, and claims the bytes of every instruction it reaches.
Two kinds of claim are kept apart: obs, for an opcode that the emulator
fetched (its X flag is set in the access map), and static, for one found
only by tracing. The known-flag analysis (flagtrack.py) drops a branch arm
that cannot be taken; bytes reachable only through such an arm are not
claimed.

    reach.py --image WORK/<id> [--bank 1|2] [--seeds FILE] [--noreturn FILE]
             [--inline-call FILE] [--no-flags] --out FILE

The image is WORK/<id>.ram, .lc and (optional) .acc, as images.py build writes
them. The view is the 64 KiB address space: main RAM, the language card's bank
(--bank, default 2) at $D000-$DFFF, and high RAM at $E000-$FFFF. $C000-$CFFF is
not in the view; a byte outside the view is never claimed.

Output: a TSV of `kind start end note`, ascending by start. Kinds obs and
static are claims (adjacent bytes of one kind are merged). The others mark
what was not claimed: bad-op, indirect, inline, brk-return and skipped, one
row each.

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T7). Standard library only; uses op6502 and flagtrack.
"""

import argparse
import heapq
import os
import sys

import flagtrack
import kb
import op6502

FLAG_X = 1
ROM_START = 0xD000
MAIN_END = 0xC000
ACC_SIZE = 0x10000
CLAIM_KINDS = ('obs', 'static')


class View:
    """The 64 KiB view of one image, with the access flags for its bank."""

    def __init__(self, ram, lc, bank, acc):
        self.bank = bank
        self.mem = bytearray(0x10000)
        self.readable = bytearray(0x10000)
        self.mem[0:MAIN_END] = ram[0:MAIN_END]
        self.readable[0:MAIN_END] = b'\x01' * MAIN_END
        bank_start = 0x0000 if bank == 1 else 0x1000
        self.mem[ROM_START:0xE000] = lc[bank_start:bank_start + 0x1000]
        self.readable[ROM_START:0xE000] = b'\x01' * 0x1000
        self.mem[0xE000:0x10000] = lc[0x2000:0x4000]
        self.readable[0xE000:0x10000] = b'\x01' * 0x2000
        self.acc = acc

    def can_read(self, addr):
        return addr <= 0xFFFF and self.readable[addr] == 1

    def index(self, addr):
        """Index of an address in the access map, or None (I/O is not stored)."""
        if addr < MAIN_END:
            return addr
        if addr < ROM_START:
            return None
        if addr < 0xE000:
            return (0xC000 + addr - ROM_START) if self.bank == 1 else addr
        return addr

    def flags(self, addr):
        if self.acc is None:
            return 0
        index = self.index(addr)
        return 0 if index is None else self.acc[index]

    def has_x(self, addr):
        return bool(self.flags(addr) & FLAG_X)

    def x_seeds(self):
        """Addresses of the opcodes the emulator fetched, in this view."""
        return [addr for addr in range(0x10000) if self.has_x(addr)]


class Tracer:
    """One pass over the view. With fresh_at set, the known-flag analysis runs."""

    def __init__(self, view, noreturn, inline_calls, fresh_at=None):
        self.view = view
        self.noreturn = noreturn
        self.inline_calls = inline_calls
        self.fresh_at = fresh_at
        self.claims = {}
        self.rows = []
        self.visited = set()
        self.targets = set()
        self.heap = []
        self.counter = 0

    def push(self, addr, state, origin):
        heapq.heappush(self.heap, (addr, self.counter, state, origin))
        self.counter += 1

    def run(self, seeds):
        for addr in seeds:
            self.push(addr, None, 'seed')
        while self.heap:
            addr, _order, state, origin = heapq.heappop(self.heap)
            if addr in self.visited:
                continue
            self.visit(addr, state, origin)

    def bad(self, addr, origin, why):
        if origin == 'seed':
            note = f'seed: {why}'
        else:
            note = f'from {origin}: {why}'
        self.rows.append(('bad-op', addr, addr, note))

    def visit(self, addr, state, origin):
        self.visited.add(addr)
        view = self.view
        if self.fresh_at is not None and addr in self.fresh_at:
            state = flagtrack.State()
        if not view.can_read(addr):
            self.bad(addr, origin, 'outside the view')
            return
        opcode = view.mem[addr]
        op = op6502.OPS[opcode]
        if not op.legal:
            self.bad(addr, origin, f'illegal opcode {opcode:02X}')
            return
        if addr + op.size - 1 > 0xFFFF or not all(
                view.can_read(addr + k) for k in range(op.size)):
            self.bad(addr, origin, 'instruction runs outside the view')
            return
        inst = op6502.decode(view.mem, addr)

        kind = 'obs' if view.has_x(addr) else 'static'
        for k in range(inst.size):
            at = addr + k
            if self.claims.get(at) != 'obs':
                self.claims[at] = kind

        if inst.flow == 'next':
            if state is not None:
                state.step(inst)
            self.push(addr + inst.size, state, f'{addr:04X}')
        elif inst.flow == 'branch':
            self.branch(addr, inst, state)
        elif inst.flow == 'jump':
            target = inst.target
            self.targets.add(target)
            if self.may_follow(addr, target):
                self.push(target, None, f'{addr:04X}')
        elif inst.flow == 'jump_ind':
            self.rows.append(('indirect', addr, addr, f'ptr={inst.operand:04X}'))
        elif inst.flow == 'call':
            self.call(addr, inst)
        elif inst.flow == 'brk':
            self.rows.append(('inline', addr + 1, addr + 1, 'brk signature byte'))
            self.rows.append(('brk-return', addr + 2, addr + 2, 'continues here after the handler'))
            if view.has_x(addr + 2):
                self.push(addr + 2, None, f'{addr:04X}')
        elif inst.flow != 'return':  # RTS and RTI end the path
            raise AssertionError(inst.flow)

    def may_follow(self, addr, target):
        """A jump or call target at or above $D000 is followed only from there, or if fetched."""
        if target < ROM_START:
            return True
        return addr >= ROM_START or self.view.has_x(target)

    def branch(self, addr, inst, state):
        """Both arms, unless the known flags decide the branch (then the other arm is skipped)."""
        fall = addr + 2
        target = inst.target
        self.targets.add(target)
        self.targets.add(fall)
        decision = state.branch(inst) if state is not None else None
        if decision is None:
            follow_target, follow_fall = True, True
        elif decision:
            follow_target, follow_fall = True, False
            self.skip(fall, inst, state)
        else:
            follow_target, follow_fall = False, True
            self.skip(target, inst, state)
        if follow_target:
            self.push(target, None, f'{addr:04X}')
        if follow_fall:
            self.push(fall, None, f'{addr:04X}')

    def skip(self, arm, inst, state):
        flag, taken_when = flagtrack.BRANCH_FLAG[inst.mnemonic]
        taken = 'taken' if state.flag[flag] == taken_when else 'not taken'
        note = f'{inst.mnemonic} always {taken}: {flag}={int(state.flag[flag])}'
        self.rows.append(('skipped', arm, arm, note))

    def call(self, addr, inst):
        target = inst.target
        size = inst.size
        inline = self.inline_calls.get(target)
        after = addr + size + (inline or 0)
        self.targets.add(target)
        self.targets.add(after)
        if inline:
            self.rows.append(('inline', addr + size, addr + size + inline - 1,
                              f'arguments of the call to {target:04X}'))
        # inline is a count N: the call returns to pc + 3 + N (N may be 0).
        if self.may_follow(addr, target):
            self.push(target, None, f'{addr:04X}')
        if target not in self.noreturn:
            self.push(after, None, f'{addr:04X}')


def read_hex_lines(path):
    """Addresses from a file of hex values, one per line; # starts a comment."""
    values = []
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            try:
                value = int(text, 16)
            except ValueError:
                kb.die(f'error: {path}:{number}: expected a hex address, got {text!r}', 2)
            if not 0 <= value <= 0xFFFF:
                kb.die(f'error: {path}:{number}: address out of range', 2)
            values.append(value)
    return values


def read_inline_calls(path):
    """{address: N} from lines `ADDR N` (hex address, decimal count)."""
    calls = {}
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            text = line.split('#', 1)[0].split()
            if not text:
                continue
            if len(text) != 2:
                kb.die(f'error: {path}:{number}: expected ADDR N', 2)
            try:
                addr, count = int(text[0], 16), int(text[1])
            except ValueError:
                kb.die(f'error: {path}:{number}: expected ADDR N', 2)
            calls[addr] = count
    return calls


def read_image(prefix, bank):
    ram = kb.read_file_or_none(prefix + '.ram')
    lc = kb.read_file_or_none(prefix + '.lc')
    if ram is None or len(ram) != 0x10000:
        kb.die(f'error: {prefix}.ram is not a 65536-byte image', 2)
    if lc is None or len(lc) != 0x4000:
        kb.die(f'error: {prefix}.lc is not a 16384-byte image', 2)
    acc = kb.read_file_or_none(prefix + '.acc')
    if acc is not None and len(acc) != ACC_SIZE:
        kb.die(f'error: {prefix}.acc is not {ACC_SIZE} bytes', 2)
    return View(ram, lc, bank, acc)


def output_rows(claims, rows):
    """The output rows: claims merged by kind, then the other rows, by start."""
    out = []
    run = None
    for addr in sorted(claims):
        kind = claims[addr]
        if run and run[0] == kind and run[2] == addr - 1:
            run[2] = addr
        else:
            if run:
                out.append(tuple(run))
            run = [kind, addr, addr]
    if run:
        out.append(tuple(run))
    out = [(kind, start, end, '-') for kind, start, end in out]
    out.extend(rows)
    out.sort(key=lambda row: (row[1], row[2], row[0]))
    return out


def run_reach(view, seeds, noreturn, inline_calls, use_flags):
    """Return (claims, rows). With use_flags, phase 2 restarts the known flags at each L address."""
    first = Tracer(view, noreturn, inline_calls)
    first.run(seeds)
    if not use_flags:
        return first.claims, first.rows
    fresh = set(seeds) | first.targets
    second = Tracer(view, noreturn, inline_calls, fresh_at=fresh)
    second.run(seeds)
    return second.claims, second.rows


def cmd_reach(args):
    view = read_image(args.image, args.bank)
    noreturn = set(read_hex_lines(args.noreturn)) if args.noreturn else set()
    inline_calls = read_inline_calls(args.inline_call) if args.inline_call else {}
    seeds = set(view.x_seeds())
    if args.seeds:
        seeds.update(read_hex_lines(args.seeds))
    seeds = sorted(seeds)

    claims, rows = run_reach(view, seeds, noreturn, inline_calls, not args.no_flags)
    out = output_rows(claims, rows)
    with open(args.out, 'w', encoding='utf-8', newline='\n') as f:
        f.write('kind\tstart\tend\tnote\n')
        for kind, start, end, note in out:
            f.write(f'{kind}\t{start:04X}\t{end:04X}\t{note}\n')

    obs = sum(1 for kind in claims.values() if kind == 'obs')
    static = sum(1 for kind in claims.values() if kind == 'static')
    skipped = sum(1 for row in out if row[0] == 'skipped')
    badop = sum(1 for row in out if row[0] == 'bad-op')
    indirect = sum(1 for row in out if row[0] == 'indirect')
    print(f'reach: {obs} obs bytes, {static} static bytes, {len(seeds)} seeds, '
          f'{skipped} skipped arms, {badop} bad ops, {indirect} indirect jumps',
          file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Static reachability: claim the bytes of the code in a memory image.')
    parser.add_argument('--image', required=True, metavar='PREFIX',
                        help='image prefix: PREFIX.ram, .lc and optional .acc')
    parser.add_argument('--bank', type=int, choices=(1, 2), default=2,
                        help='language-card bank at $D000-$DFFF (default 2)')
    parser.add_argument('--seeds', metavar='FILE', help='extra seed addresses, one per line')
    parser.add_argument('--noreturn', metavar='FILE',
                        help='subroutines that never return, one address per line')
    parser.add_argument('--inline-call', metavar='FILE',
                        help='lines ADDR N: a call to ADDR is followed by N inline bytes')
    parser.add_argument('--no-flags', action='store_true',
                        help='do not use the known-flag analysis (both branch arms)')
    parser.add_argument('--out', required=True, metavar='FILE', help='output TSV')
    parser.set_defaults(func=cmd_reach)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
