#!/usr/bin/env python3
"""Code candidates in unclaimed bytes: which runs of not-yet-claimed memory look like routines.

    gaps.py --image WORK/<id> --reach FILE [--tables FILE] [--bank 1|2]
            [--min-insns N] > gaps.tsv

Unclaimed bytes are the readable bytes that are neither code (obs or static in
--reach) nor table (kind `table` in --tables, the output of dispatch.py). In
each run of at least 8 unclaimed bytes that is not one repeated byte, every
address s starts a candidate: a straight-line decode from s (next instruction
after each instruction; branches and calls do not change the path) that stops
at a return, JMP or JMP (ind). A candidate is valid if it ends there, all its
instructions are legal and inside the run, and it contains no BRK.

Score: +3 for each cross-reference to s (a JSR, JMP or branch in claimed code
to s, or a 16-bit word equal to s or s-1 at an even offset in a table);
+1 if the candidate joins claimed code (the byte before s, or the byte after
its last byte, is claimed); +1 if any instruction uses an address with an R or
W access flag, or an address in $C000-$C0FF.

A candidate is claimed as code-inferred only if it has a cross-reference and
does not overlap a better claimed candidate (greedy, by score then length). A
candidate of fewer than --min-insns instructions (default 3, counting the terminal)
is listed but never claimed; --min-insns 1 claims any length.
Output: TSV `start end score refs claimed` to stdout, sorted by score (high
first) then address; claimed is `yes` or `no`.

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T9). Standard library only; uses reach, dispatch and op6502.
"""

import argparse
import collections
import sys

import dispatch
import op6502
import reach

OPS = op6502.OPS
FLAG_R = 2
FLAG_W = 4
MIN_RUN = 8
MAX_INSTRUCTIONS = 64
TERMINALS = ('return', 'jump', 'jump_ind')
MEMORY_MODES_ABS = ('abs', 'abx', 'aby')
MEMORY_MODES_ZP = ('zp', 'zpx', 'zpy')


def unclaimed_runs(view, blocked):
    """(lo, hi) ranges of unblocked readable bytes, at least MIN_RUN long, not one repeated byte."""
    runs = []
    addr = 0
    while addr < 0x10000:
        if blocked[addr] or not view.can_read(addr):
            addr += 1
            continue
        lo = addr
        while addr < 0x10000 and not blocked[addr] and view.can_read(addr):
            addr += 1
        hi = addr - 1
        if hi - lo + 1 >= MIN_RUN and len(set(view.mem[lo:hi + 1])) > 1:
            runs.append((lo, hi))
    return runs


def decode_candidate(view, start, lo, hi):
    """(end, count) of the straight-line path from start to a terminal, or None if invalid."""
    pc = start
    count = 0
    while count < MAX_INSTRUCTIONS:
        if pc < lo or pc > hi:
            return None
        op = OPS[view.mem[pc]]
        if not op.legal or pc + op.size - 1 > hi or op.flow == 'brk':
            return None
        count += 1
        end = pc + op.size - 1
        if op.flow in TERMINALS:
            return end, count
        pc += op.size
    return None


def instruction_addresses(view, start, end):
    """(opcode address, Inst) for each instruction in [start, end]."""
    out = []
    pc = start
    while pc <= end:
        inst = op6502.decode(view.mem, pc)
        out.append((pc, inst))
        pc += inst.size
    return out


def uses_flagged_address(view, insts):
    """True if an instruction reads or writes an address with R or W set, or in $C000-$C0FF."""
    for _pc, inst in insts:
        if inst.mode in MEMORY_MODES_ABS or inst.mode in MEMORY_MODES_ZP:
            addr = inst.operand
            if addr >> 8 == 0xC0 or view.flags(addr) & (FLAG_R | FLAG_W):
                return True
    return False


def reference_counts(view, starts, rows, claimed):
    """Cross-references: counts of instruction targets, and of table words, keyed by address."""
    targets = collections.Counter()
    for pc in starts:
        if not claimed[pc]:
            continue
        inst = op6502.decode(view.mem, pc)
        if inst.flow in ('branch', 'call', 'jump') and inst.target is not None:
            targets[inst.target] += 1
    words = collections.Counter()
    for kind, start, end, _note in rows:
        if kind != 'table':
            continue
        for at in range(start, end, 2):
            if at + 1 <= end:
                words[dispatch.word_at(view, at)] += 1
    return targets, words


def scored(view, claimed, runs, targets, words):
    """All valid candidates as (start, end, score, refs)."""
    found = []
    for lo, hi in runs:
        for start in range(lo, hi + 1):
            decoded = decode_candidate(view, start, lo, hi)
            if decoded is None:
                continue
            end, count = decoded
            refs = targets[start] + words[start] + words[(start - 1) & 0xFFFF]
            joins = (start > 0 and claimed[start - 1]) or (end + 1 <= 0xFFFF and claimed[end + 1])
            flagged = uses_flagged_address(view, instruction_addresses(view, start, end))
            score = 3 * refs + (1 if joins else 0) + (1 if flagged else 0)
            found.append((start, end, score, refs, count))
    return found


def claim_greedy(found, min_insns):
    """Which candidates are claimed: greedy by score, then length, no overlap with a claimed one."""
    order = sorted(found, key=lambda c: (-c[2], -(c[1] - c[0]), c[0]))
    taken = bytearray(0x10000)
    claimed = set()
    for start, end, _score, refs, count in order:
        if refs < 1 or count < min_insns:
            continue
        if any(taken[start:end + 1]):
            continue
        for addr in range(start, end + 1):
            taken[addr] = 1
        claimed.add((start, end))
    return claimed


def run_gaps(view, rows, tables_rows, min_insns=3):
    claimed = dispatch.claimed_bytes(rows)
    blocked = bytearray(claimed)
    for kind, start, end, _note in tables_rows:
        if kind == 'table':
            for addr in range(start, end + 1):
                blocked[addr] = 1
    starts = dispatch.instruction_starts(view, claimed)
    runs = unclaimed_runs(view, blocked)
    targets, words = reference_counts(view, starts, tables_rows, claimed)
    found = scored(view, claimed, runs, targets, words)
    chosen = claim_greedy(found, min_insns)
    return found, chosen


def build_parser():
    parser = argparse.ArgumentParser(
        description='Score code candidates in unclaimed bytes of a memory image.')
    parser.add_argument('--image', required=True, metavar='PREFIX',
                        help='image prefix: PREFIX.ram, .lc and optional .acc')
    parser.add_argument('--bank', type=int, choices=(1, 2), default=2,
                        help='language-card bank at $D000-$DFFF (default 2)')
    parser.add_argument('--reach', required=True, metavar='FILE', help='combined reach output')
    parser.add_argument('--tables', metavar='FILE',
                        help='table claims (kind `table`), e.g. dispatch.py output')
    parser.add_argument('--min-insns', type=int, default=3, metavar='N',
                        help='a candidate needs at least N instructions to be claimed '
                             '(default 3; 1 gives the old behaviour)')
    return parser


def main():
    parser = build_parser()
    args = parser.parse_args()
    view = reach.read_image(args.image, args.bank)
    rows = dispatch.read_reach(args.reach)
    tables_rows = dispatch.read_reach(args.tables) if args.tables else []
    if args.min_insns < 1:
        parser.error('--min-insns must be at least 1')
    found, chosen = run_gaps(view, rows, tables_rows, args.min_insns)

    print('start\tend\tscore\trefs\tclaimed')
    for start, end, score, refs, _count in sorted(found, key=lambda c: (-c[2], c[0])):
        mark = 'yes' if (start, end) in chosen else 'no'
        print(f'{start:04X}\t{end:04X}\t{score}\t{refs}\t{mark}')
    print(f'gaps: {len(found)} valid candidates, {len(chosen)} claimed', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
