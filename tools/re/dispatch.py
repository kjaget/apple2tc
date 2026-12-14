#!/usr/bin/env python3
"""Dispatch and table finder: where static tracing cannot follow, find the code anyway.

Four subcommands. Each reads a memory image and the combined output of
reach.py, and never changes the knowledge base:

    dispatch.py indirect --image WORK/<id> --reach FILE --seeds-out FILE
    dispatch.py rts      --image WORK/<id> --reach FILE --seeds-out FILE
    dispatch.py ptrtab   --image WORK/<id> --reach FILE --seeds-out FILE
    dispatch.py keys     --image WORK/<id> --reach FILE

indirect  JMP (ind) targets, read from the image, when the pointer was not
          written in the interval (no W flag in the access map).
rts       the "push address minus one, then RTS" dispatch: LDA tbl1,X; PHA;
          LDA tbl2,X; PHA; RTS, with the two tables read as high and low bytes.
ptrtab    pointer tables with no instruction pattern (words, or split lo/hi
          byte runs) whose entries are instruction starts.
keys      the keyboard reads ($C000) and the constants they are compared with.

The seeds written by indirect, rts and ptrtab are addresses to pass to
reach.py (--seeds, with the union of all earlier seed files). Standard
library only; uses op6502, reach (for the image and the view) and kb.

Instruction starts are recovered from the claimed bytes: linear decoding from
the start of each maximal run of claimed bytes. An address reached only
through a jump into the middle of a run is not a start, so every test that
asks for a start is conservative.

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T8). The table-orientation rule for rts is stated in rts_orientation().
"""

import argparse
import sys

import kb
import op6502
import reach

FLAG_W = 4
SEED_RANGES = ((0x0200, 0xBFFF), (0xD000, 0xFFFF))
KEY_READ = 0xC000
KEY_MNEMONICS = {'LDA', 'LDX', 'LDY', 'BIT', 'CMP'}
COMPARE_MNEMONICS = {'CMP', 'CPX', 'CPY'}
KEYS_BUDGET = 48
# Split tables: hi candidates tried per lo start (see cmd_ptrtab).
SPLIT_CANDIDATES = 16
JSR_REACH = 32
OPS = op6502.OPS


def in_seed_range(addr):
    return any(lo <= addr <= hi for lo, hi in SEED_RANGES)


def plausible(view, addr):
    """A seed-like address: in a code range, readable, first byte a legal opcode."""
    return (in_seed_range(addr) and view.can_read(addr)
            and OPS[view.mem[addr]].legal)


def read_reach(path):
    """Rows (kind, start, end, note) of a reach.py output file."""
    rows = []
    with open(path, encoding='utf-8') as f:
        header = f.readline().rstrip('\n')
        if header != 'kind\tstart\tend\tnote':
            kb.die(f'error: {path}: not a reach.py output (header {header!r})', 2)
        for number, line in enumerate(f, start=2):
            parts = line.rstrip('\n').split('\t')
            if len(parts) != 4:
                kb.die(f'error: {path}:{number}: expected 4 columns', 2)
            kind, start, end, note = parts
            rows.append((kind, int(start, 16), int(end, 16), note))
    return rows


def claimed_bytes(rows):
    """A bytearray: 1 for each byte claimed as code (obs or static)."""
    claimed = bytearray(0x10000)
    for kind, start, end, _note in rows:
        if kind in reach.CLAIM_KINDS:
            for addr in range(start, end + 1):
                claimed[addr] = 1
    return claimed


def instruction_starts(view, claimed):
    """Addresses that start an instruction, by linear decoding of each claimed run."""
    starts = set()
    addr = 0
    while addr < 0x10000:
        if not claimed[addr]:
            addr += 1
            continue
        run_start = addr
        while addr < 0x10000 and claimed[addr]:
            addr += 1
        run_end = addr - 1
        pc = run_start
        while pc <= run_end:
            size = OPS[view.mem[pc]].size
            if pc + size - 1 > run_end:
                break
            starts.add(pc)
            pc += size
    return starts


def write_seeds(path, seeds):
    """Replace the seeds file: one hex address per line, ascending."""
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        for addr in sorted(seeds):
            f.write(f'{addr:04X}\n')


def write_rows(rows):
    """The TSV on stdout, rows ascending by start."""
    print('kind\tstart\tend\tnote')
    for kind, start, end, note in sorted(rows, key=lambda r: (r[1], r[2], r[0])):
        print(f'{kind}\t{start:04X}\t{end:04X}\t{note}')


# ---- indirect ---------------------------------------------------------------

def cmd_indirect(view, rows, _claimed, _starts):
    """JMP (ptr) targets. The page-wrap rule: a pointer at $xxFF takes its high byte from $xx00."""
    out = []
    seeds = set()
    for kind, pointer, _end, note in rows:
        if kind != 'indirect':
            continue
        ptr = int(note.split('=', 1)[1], 16)
        if ptr & 0xFF == 0xFF:
            hi_addr = ptr & 0xFF00
        else:
            hi_addr = (ptr + 1) & 0xFFFF
        reason = None
        target = None
        if not (view.can_read(ptr) and view.can_read(hi_addr)):
            reason = 'pointer not in the view'
        elif (view.flags(ptr) | view.flags(hi_addr)) & FLAG_W:
            reason = 'pointer bytes written in the interval'
        else:
            target = view.mem[ptr] | (view.mem[hi_addr] << 8)
            if not in_seed_range(target):
                reason = f'target {target:04X} outside $0200-$BFFF and $D000-$FFFF'
            elif not plausible(view, target):
                reason = f'target {target:04X} does not start with a legal opcode'
        if reason is not None:
            out.append(('rejected', pointer, pointer, reason))
        else:
            out.append(('target', target, target, f'indirect via ptr={ptr:04X}'))
            seeds.add(target)
    return out, seeds


# ---- rts --------------------------------------------------------------------

def rts_orientation(view, a, b):
    """Which of two tables is the high-byte table: the one with the smaller mean of its first 8 bytes.

    The plan's wording said "larger"; that contradicts its own T8 test (a high
    table of 03 04 04 must be recognised), so the rule here is "smaller".
    """
    def mean(base):
        vals = [view.mem[(base + i) & 0xFFFF] for i in range(8) if view.can_read((base + i) & 0xFFFF)]
        return sum(vals) / len(vals) if vals else 256.0
    return (a, b) if mean(a) <= mean(b) else (b, a)


def rts_entries(view, hi_base, lo_base):
    """Count the entries N (at most 64) of a high/low table pair whose targets (word + 1) are plausible."""
    n = 0
    while n < 64:
        hi_a = (hi_base + n) & 0xFFFF
        lo_a = (lo_base + n) & 0xFFFF
        if not (view.can_read(hi_a) and view.can_read(lo_a)):
            break
        target = (((view.mem[hi_a] << 8) | view.mem[lo_a]) + 1) & 0xFFFF
        if not plausible(view, target):
            break
        n += 1
    return n


def cmd_rts(view, _rows, _claimed, starts):
    out = []
    seeds = set()
    tables = set()
    for a in sorted(starts):
        first = op6502.decode(view.mem, a)
        if first.mnemonic != 'LDA' or first.mode not in ('abx', 'aby'):
            continue
        # The five instructions, in order: LDA tbl1,X; PHA; LDA tbl2,X; PHA; RTS.
        pha1 = a + first.size
        if pha1 not in starts or view.mem[pha1] != 0x48:
            continue
        second_addr = pha1 + 1
        if second_addr not in starts:
            continue
        second = op6502.decode(view.mem, second_addr)
        if second.mnemonic != 'LDA' or second.mode != first.mode:
            continue
        pha2 = second_addr + second.size
        if pha2 not in starts or view.mem[pha2] != 0x48:
            continue
        ret = pha2 + 1
        if ret not in starts or view.mem[ret] != 0x60:
            continue
        tbl_a, tbl_b = first.operand, second.operand
        hi_base, lo_base = rts_orientation(view, tbl_a, tbl_b)
        n = rts_entries(view, hi_base, lo_base)
        if n < 2:
            out.append(('rejected', a, a, f'rts dispatch: {n} plausible entries'))
            continue
        for base in (hi_base, lo_base):
            tables.add((base, base + n - 1))
        for i in range(n):
            hi = view.mem[(hi_base + i) & 0xFFFF]
            lo = view.mem[(lo_base + i) & 0xFFFF]
            target = (((hi << 8) | lo) + 1) & 0xFFFF
            out.append(('target', target, target, f'rts at {a:04X}'))
            seeds.add(target)
    for start, end in sorted(tables):
        out.append(('table', start, end, 'rts-table'))
    return out, seeds


# ---- ptrtab -----------------------------------------------------------------

def good_words(starts):
    """Words w such that w or w+1 is an instruction start."""
    good = set()
    for s in starts:
        good.add(s)
        good.add((s - 1) & 0xFFFF)
    return good


def target_of(word, starts):
    return word if word in starts else (word + 1) & 0xFFFF


def word_at(view, addr):
    return view.mem[addr] | (view.mem[(addr + 1) & 0xFFFF] << 8)


def ptr_run(view, blocked, good, a):
    """Length in words of the pointer table starting at a: it starts with a good word and
    has at most one miss, and it does not end on a miss. 0 if there is none."""
    last_good = 0
    misses = 0
    i = 0
    while True:
        addr = a + 2 * i
        if addr + 1 > 0xFFFF or blocked(addr) or blocked(addr + 1):
            break
        if word_at(view, addr) in good:
            last_good = i + 1
        else:
            if i == 0:
                return 0
            misses += 1
            if misses > 1:
                break
        i += 1
    return last_good


def split_run(view, blocked, good, p, q):
    """Length of a split (lo at p, hi at q) table: good word at each index, at most one miss."""
    last_good = 0
    misses = 0
    i = 0
    while True:
        lo_a, hi_a = p + i, q + i
        if lo_a > 0xFFFF or hi_a > 0xFFFF or abs(p - q) <= i:
            break
        if blocked(lo_a) or blocked(hi_a):
            break
        if (view.mem[hi_a] << 8 | view.mem[lo_a]) in good:
            last_good = i + 1
        else:
            if i == 0:
                return 0
            misses += 1
            if misses > 1:
                break
        i += 1
    return last_good


def cmd_ptrtab(view, _rows, claimed, starts):
    out = []
    seeds = set()
    good = good_words(starts)
    covered = bytearray(0x10000)

    def blocked(addr):
        return bool(claimed[addr] or covered[addr] or not view.can_read(addr))

    # Word tables.
    addr = 0
    while addr <= 0xFFFF:
        if blocked(addr):
            addr += 1
            continue
        count = ptr_run(view, blocked, good, addr)
        if count >= 4:
            added = 0
            for i in range(count):
                word = word_at(view, addr + 2 * i)
                target = target_of(word, starts)
                if not claimed[target] and target not in seeds:
                    seeds.add(target)
                    added += 1
                    out.append(('target', target, target, f'ptrtab word at {addr + 2 * i:04X}'))
            end = addr + 2 * count - 1
            for k in range(end - addr + 1):
                covered[addr + k] = 1
            out.append(('table', addr, end, f'ptrtab words count={count} seeds={added}'))
            addr = end + 1
        else:
            addr += 1

    # Split tables: lo bytes at p, hi bytes at q, both not yet covered. A candidate
    # hi start q must make a good word with the lo byte at each of the first four
    # indexes: found by intersecting bitsets of addresses (one bit per address).
    # This is stricter than the plan (no miss allowed among the first four
    # indexes); the at-most-one-miss rule still applies after them.
    hi_for_lo = {}
    for word in good:
        hi_for_lo.setdefault(word & 0xFF, set()).add(word >> 8)
    masks = [bytearray(0x2000) for _ in range(256)]
    free = bytearray(0x2000)
    for addr in range(0x10000):
        if not blocked(addr):
            masks[view.mem[addr]][addr >> 3] |= 1 << (addr & 7)
            free[addr >> 3] |= 1 << (addr & 7)
    hi_bits = [int.from_bytes(mask, 'little') for mask in masks]
    free_bits = int.from_bytes(free, 'little')
    capped_starts = 0
    cache = {}

    def candidates_for(lo_value, index):
        """Bitset of q such that q + index has a hi byte making a good word with lo_value."""
        key = (lo_value, index)
        if key not in cache:
            if index == 0:
                bits = 0
                for h in hi_for_lo.get(lo_value, ()):
                    bits |= hi_bits[h]
            else:
                bits = candidates_for(lo_value, 0) >> index
            cache[key] = bits
        return cache[key]

    for p in range(0x10000):
        if blocked(p) or p + 3 > 0xFFFF:
            continue
        cand = candidates_for(view.mem[p], 0)
        for i in range(1, 4):
            cand &= candidates_for(view.mem[p + i], i)
        cand &= free_bits
        tried = 0
        while cand:
            if tried == SPLIT_CANDIDATES:
                capped_starts += 1
                break
            low = cand & -cand
            q = low.bit_length() - 1
            cand ^= low
            if q == p:
                continue
            tried += 1
            count = split_run(view, blocked, good, p, q)
            if count >= 4:
                added = 0
                for i in range(count):
                    word = (view.mem[q + i] << 8) | view.mem[p + i]
                    target = target_of(word, starts)
                    if not claimed[target] and target not in seeds:
                        seeds.add(target)
                        added += 1
                for base in (p, q):
                    for k in range(count):
                        covered[base + k] = 1
                out.append(('table', p, p + count - 1,
                            f'ptrtab split-lo count={count} seeds={added}'))
                out.append(('table', q, q + count - 1,
                            f'ptrtab split-hi count={count} seeds={added}'))
                break
    if capped_starts:
        print(f'dispatch ptrtab: {capped_starts} lo starts had more than {SPLIT_CANDIDATES} '
              f'hi candidates; the rest were not tried', file=sys.stderr)
    return out, seeds


# ---- keys -------------------------------------------------------------------

def walk_keys(view, starts, start_addr):
    """Compare immediates in the next KEYS_BUDGET instructions from start_addr.

    Follows next and both arms of a branch; stops at a jump, a call, BRK, a
    non-start address, or an RTS (returned as reached_rts). Returns (keys, reached_rts).
    """
    keys = set()
    reached_rts = False
    seen = set()
    work = [start_addr]
    count = 0
    while work and count < KEYS_BUDGET:
        addr = work.pop(0)
        if addr in seen or addr not in starts:
            continue
        seen.add(addr)
        count += 1
        inst = op6502.decode(view.mem, addr)
        if inst.mnemonic in COMPARE_MNEMONICS and inst.mode == 'imm':
            keys.add(inst.operand)
        if inst.flow == 'next':
            work.append(addr + inst.size)
        elif inst.flow == 'branch':
            work.append(inst.target)
            work.append(addr + inst.size)
        elif inst.flow == 'return':
            if inst.mnemonic == 'RTS':
                reached_rts = True
        # jump, jump_ind, call and brk end this path.
    return keys, reached_rts


def cmd_keys(view, _rows, _claimed, starts):
    calls = []
    for addr in sorted(starts):
        inst = op6502.decode(view.mem, addr)
        if inst.flow == 'call' and inst.target is not None:
            calls.append((addr, inst.target, inst.size))
    results = []
    for site in sorted(starts):
        inst = op6502.decode(view.mem, site)
        if not (inst.mnemonic in KEY_MNEMONICS and inst.mode == 'abs' and inst.operand == KEY_READ):
            continue
        keys, reached_rts = walk_keys(view, starts, site + inst.size)
        if not keys and reached_rts:
            # The routine ends without a compare: look at its callers.
            for call_addr, entry, size in calls:
                if not entry <= site < entry + JSR_REACH:
                    continue
                more, _ = walk_keys(view, starts, call_addr + size)
                keys |= more
        if keys:
            results.append((site, sorted(keys)))
    return results


# ---- command line ----------------------------------------------------------

def build_parser():
    parser = argparse.ArgumentParser(
        description='Find dispatch tables, indirect jumps and keyboard alphabets in code.')
    sub = parser.add_subparsers(dest='command', required=True)
    for name, help_text in (
            ('indirect', 'targets of JMP (ptr) read from the image'),
            ('rts', 'targets of the push-and-RTS dispatch'),
            ('ptrtab', 'pointer tables and split lo/hi tables whose entries are code'),
            ('keys', 'keyboard reads and the constants they are compared with')):
        p = sub.add_parser(name, help=help_text)
        p.add_argument('--image', required=True, metavar='PREFIX',
                       help='image prefix: PREFIX.ram, .lc and optional .acc')
        p.add_argument('--bank', type=int, choices=(1, 2), default=2,
                       help='language-card bank at $D000-$DFFF (default 2)')
        p.add_argument('--reach', required=True, metavar='FILE',
                       help='combined reach.py output')
        if name != 'keys':
            p.add_argument('--seeds-out', required=True, metavar='FILE',
                           help='new seed addresses, replaces the file')
    return parser


def main():
    args = build_parser().parse_args()
    view = reach.read_image(args.image, args.bank)
    rows = read_reach(args.reach)
    claimed = claimed_bytes(rows)
    starts = instruction_starts(view, claimed)

    if args.command == 'keys':
        results = cmd_keys(view, rows, claimed, starts)
        for site, keys in results:
            print(f'{site:04X}\t{",".join(f"{k:02X}" for k in keys)}')
        print(f'dispatch keys: {len(results)} keyboard reads with compares', file=sys.stderr)
        return 0

    handler = {'indirect': cmd_indirect, 'rts': cmd_rts, 'ptrtab': cmd_ptrtab}[args.command]
    out, seeds = handler(view, rows, claimed, starts)
    new_seeds = sorted(s for s in seeds if not claimed[s])
    write_seeds(args.seeds_out, new_seeds)
    write_rows(out)
    rejected = sum(1 for row in out if row[0] == 'rejected')
    print(f'dispatch {args.command}: {len(seeds)} targets, {len(new_seeds)} unclaimed seeds, '
          f'{rejected} rejected', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
