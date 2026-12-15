#!/usr/bin/env python3
"""Pointer tables whose entries hit known targets.

    tabfind.py --image WORK/<id> --reach FILE --targets FILE
               [--max-split-gap N] [--allow-low] [--bank 1|2]

Finds tables of addresses in a memory image where the entries are known
things: addresses of strings, records or code. Looking for plausible addresses
alone finds tables in zero page, the stack and fill bytes, so every entry must
hit a target. FILE for --targets is TSV `addr len kind name` (hex address,
decimal length, kind `code` for code targets, whose length is 1). A 16-bit
value v hits if v is a target address, or if v + 1 is a code target (an RTS
dispatch table holds the address minus one).

Kinds found (the `kind` column):

  word-le, word-be  runs of at least 4 consecutive words, at most one miss
                    and never the first or the last entry a miss
  split-adj         a lo-byte array and a hi-byte array in memory, `n` >= 4
                    entries each, separated by a gap of at most --max-split-gap
                    bytes, in either order
  split-code        two instructions in claimed code, within 8 instructions of
                    each other on a straight-line path, indexed by X (or both
                    by Y) with bases at most 256 apart, whose two arrays form
                    a table of at least 2 entries; split-code is `observed`
                    when both bases carry the B flag in the image's .acc

A table is skipped if it touches $0000-$01FF or $0400-$07FF (unless
--allow-low), if all its entries are equal, or if it overlaps claimed code
(obs or static rows of the reach.py output FILE).

Output is TSV `kind addr count hits order confidence targets`, sorted by
address. addr is the first byte of the table; for splits it is `LLLL/HHHH`
(the lo array, then the hi array). order is `lo-hi` or `hi-lo` (which array is
first in memory) for splits and `-` for word tables. targets are the names of
the first 5 targets hit, comma separated. The image is read through the bank
of the language card given by --bank (default 2, as reach.py).

General: works on any image and any target list. Standard library only.
"""

import argparse
import sys

import dispatch
import kb
import op6502
import reach

FLAG_B = 8
LOW_RANGES = ((0x0000, 0x01FF), (0x0400, 0x07FF))
MAX_DISTANCE = 136
MIN_WORDS = 4
CODE_WINDOW = 8
NAMES_SHOWN = 5
CODE_STOPS = ('jump', 'jump_ind', 'return', 'brk')


def read_targets(path):
    """({addr: name}, set of code target addresses) from a targets file."""
    names = {}
    code = set()
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            line = line.rstrip('\n')
            if not line or line.startswith('#') or line.startswith('addr\t'):
                continue
            parts = line.split('\t')
            if len(parts) != 4:
                kb.die(f'error: {path}:{number}: expected addr, len, kind, name', 2)
            try:
                addr = int(parts[0], 16)
                int(parts[1])
            except ValueError:
                kb.die(f'error: {path}:{number}: bad address or length', 2)
            names.setdefault(addr, parts[3])
            if parts[2] == 'code':
                code.add(addr)
    return names, code


class Finder:
    def __init__(self, view, claimed, names, code, allow_low, max_gap):
        self.view = view
        self.mem = view.mem
        self.readable = view.readable
        self.claimed = claimed
        self.names = names
        self.code = code
        self.allow_low = allow_low
        self.max_gap = max_gap
        self.rows = {}

    def hit(self, value):
        """The target name a 16-bit value hits, or None."""
        name = self.names.get(value)
        if name is not None:
            return name
        plus = (value + 1) & 0xFFFF
        if plus in self.code:
            return self.names[plus]
        return None

    def usable(self, addrs):
        """False if a table made of these addresses must be skipped."""
        for addr in addrs:
            if not self.readable[addr] or self.claimed[addr]:
                return False
            if not self.allow_low and any(lo <= addr <= hi for lo, hi in LOW_RANGES):
                return False
        return True

    def add(self, kind, addr_text, first, count, hits, order, confidence, values, spans):
        if len(set(values)) <= 1:
            return
        if not self.usable(a for lo, hi in spans for a in range(lo, hi + 1)):
            return
        named = []
        for value in values:
            name = self.hit(value)
            if name is not None and name not in named:
                named.append(name)
        row = (kind, addr_text, str(count), str(hits), order, confidence,
               ','.join(named[:NAMES_SHOWN]))
        self.rows[(kind, addr_text, order)] = (first, row)

    # ---- word tables -------------------------------------------------------

    def words(self):
        mem = self.mem
        for kind, big in (('word-le', False), ('word-be', True)):
            hits = {}
            for a in range(0, 0xFFFF):
                if not (self.readable[a] and self.readable[a + 1]):
                    continue
                v = (mem[a] << 8 | mem[a + 1]) if big else (mem[a + 1] << 8 | mem[a])
                if self.hit(v) is not None:
                    hits[a] = v
            for start, last, misses in segments(sorted(hits), set(hits), 2):
                count = (last - start) // 2 + 1
                if count < MIN_WORDS:
                    continue
                values = [(mem[a] << 8 | mem[a + 1]) if big else (mem[a + 1] << 8 | mem[a])
                          for a in range(start, last + 2, 2)]
                self.add(kind, f'{start:04X}', start, count, count - misses, '-', 'inferred',
                         values, [(start, last + 1)])

    # ---- adjacent split tables ---------------------------------------------

    def split_adj(self):
        mem = self.mem
        # Candidates: bytes that are the lo or the hi byte of some value that hits.
        values = {v for v in range(0x10000) if self.hit(v) is not None}
        by_lo = {}
        for v in values:
            by_lo.setdefault(v & 0xFF, set()).add(v >> 8)
        by_hi = {}
        for v in values:
            by_hi.setdefault(v >> 8, set()).add(v & 0xFF)
        rd = self.readable
        top = 0x10000
        found = []
        for order in ('lo-hi', 'hi-lo'):
            first_of = by_lo if order == 'lo-hi' else by_hi
            starts = [a for a in range(top) if rd[a] and mem[a] in first_of]
            for d in range(MIN_WORDS, MAX_DISTANCE + 1):
                hits = {}
                for a in starts:
                    b = a + d
                    if b >= top or not rd[b]:
                        continue
                    if mem[b] in first_of[mem[a]]:
                        hits[a] = (mem[a], mem[b])
                for start, last, misses in segments(sorted(hits), set(hits), 1):
                    n = last - start + 1
                    if n < MIN_WORDS or n > d or d - n > self.max_gap:
                        continue
                    pairs = [(mem[a], mem[a + d]) for a in range(start, last + 1)]
                    if order == 'lo-hi':
                        vals = [lo | hi << 8 for lo, hi in pairs]
                        lo_a, hi_a = start, start + d
                    else:
                        vals = [hi << 8 | lo for hi, lo in pairs]
                        hi_a, lo_a = start, start + d
                    found.append((start, last, d, n, n - misses, order, lo_a, hi_a, vals))
        # A table whose arrays lie inside the arrays of a longer candidate (the same
        # data read with a shifted pairing) is dropped.
        for cand in found:
            start, last, d = cand[0], cand[1], cand[2]
            if any(o is not cand and o[5] == cand[5] and o[0] <= start and last <= o[1]
                   and o[0] + o[2] <= start + d and last + d <= o[1] + o[2]
                   and (o[1] - o[0], o[0]) != (last - start, start) for o in found):
                continue
            _s, _l, _d, n, hits, order, lo_a, hi_a, vals = cand
            self.add('split-adj', f'{lo_a:04X}/{hi_a:04X}', start, n, hits, order, 'inferred',
                     vals, [(start, last), (start + d, last + d)])

    # ---- code-paired split tables ------------------------------------------

    def split_code(self, starts):
        mem = self.mem
        ordered = sorted(starts)
        insts = {a: op6502.decode(mem, a) for a in ordered}
        for a in ordered:
            first = insts[a]
            if first.mode not in ('abx', 'aby') or not first.legal:
                continue
            pc = a
            inst = first
            for _ in range(CODE_WINDOW):
                if inst.flow in CODE_STOPS:
                    break
                pc += inst.size
                if pc not in insts:
                    break
                inst = insts[pc]
                if inst.mode == first.mode and inst.operand != first.operand \
                        and abs(inst.operand - first.operand) <= 256:
                    self.pair(first.operand, inst.operand)

    def pair(self, b1, b2):
        best = None
        for bl, bh in ((b1, b2), (b2, b1)):
            entries = self.code_entries(bl, bh)
            if entries is not None and (best is None or entries[0] > best[0]):
                best = entries + (bl, bh)
        if best is None:
            return
        count, misses, bl, bh = best
        vals = [self.mem[(bh + i) & 0xFFFF] << 8 | self.mem[(bl + i) & 0xFFFF]
                for i in range(count)]
        acc = self.view.acc
        both_b = acc is not None and all(
            self.view.index(b) is not None and acc[self.view.index(b)] & FLAG_B
            for b in (bl, bh))
        spans = [(bl, bl + count - 1), (bh, bh + count - 1)]
        order = 'lo-hi' if bl < bh else 'hi-lo'
        self.add('split-code', f'{bl:04X}/{bh:04X}', min(bl, bh), count, count - misses, order,
                 'observed' if both_b else 'inferred', vals, spans)

    def code_entries(self, bl, bh):
        """(count, misses) of the table with lo array bl and hi array bh, or None."""
        limit = min(abs(bl - bh), 256)
        last = None
        misses = 0
        missed = 0
        for i in range(limit):
            lo_a, hi_a = bl + i, bh + i
            if lo_a > 0xFFFF or hi_a > 0xFFFF or not (self.readable[lo_a] and self.readable[hi_a]):
                break
            if self.hit(self.mem[hi_a] << 8 | self.mem[lo_a]) is not None:
                last = i
                misses = missed
            elif i == 0 or missed:
                break
            else:
                missed = 1
        if last is None or last + 1 < 2:
            return None
        return last + 1, misses


def segments(hit_list, hit_set, step):
    """(start, last, misses): maximal runs of hits at `step`, at most one miss inside.

    A run starts at a hit and never ends with a miss. Starts inside an earlier
    run are not tried.
    """
    covered = set()
    out = []
    for start in hit_list:
        if start in covered:
            continue
        last = start
        misses = 0
        pos = start + step
        while True:
            if pos in hit_set:
                last = pos
                pos += step
            elif misses == 0 and pos + step in hit_set:
                misses = 1
                pos += step
            else:
                break
        covered.update(range(start, last + 1, step))
        out.append((start, last, misses))
    return out


def cmd_tabfind(args):
    view = reach.read_image(args.image, args.bank)
    rows = dispatch.read_reach(args.reach)
    claimed = dispatch.claimed_bytes(rows)
    names, code = read_targets(args.targets)
    finder = Finder(view, claimed, names, code, args.allow_low, args.max_split_gap)
    finder.words()
    finder.split_adj()
    finder.split_code(dispatch.instruction_starts(view, claimed))
    print('\t'.join(['kind', 'addr', 'count', 'hits', 'order', 'confidence', 'targets']))
    for _key, (first, row) in sorted(finder.rows.items(), key=lambda kv: (kv[1][0], kv[0])):
        print('\t'.join(row))
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Find pointer tables whose entries hit known targets.')
    parser.add_argument('--image', required=True, metavar='PREFIX',
                        help='image prefix: PREFIX.ram, PREFIX.lc and optional PREFIX.acc')
    parser.add_argument('--reach', required=True, metavar='FILE', help='reach.py output')
    parser.add_argument('--targets', required=True, metavar='FILE',
                        help='TSV addr len kind name')
    parser.add_argument('--max-split-gap', type=int, default=0, metavar='N',
                        help='largest gap between the arrays of a split table (default 0)')
    parser.add_argument('--allow-low', action='store_true',
                        help='also report tables in $0000-$01FF and $0400-$07FF')
    parser.add_argument('--bank', type=int, choices=(1, 2), default=2,
                        help='language-card bank for $D000-$DFFF (default 2, as reach.py)')
    parser.set_defaults(func=cmd_tabfind)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
