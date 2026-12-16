#!/usr/bin/env python3
"""Summarises interpreter traces into op lengths and control-flow ops (P3 T11).

An interpreter trace (format: section 3.5 of the P3 plan) has one line per
executed op: IP OP USED DEPTH BYTES. This tool reads each trace line by line and
keeps only aggregates, so a trace of several GB is fine.

  interp.py summary TRACE... [--routines FILE] [--kb DIR] [--instances OUT]

Without --kb the ops.tsv rows (section 3.6, with a header line) go to stdout.
With --kb DIR they are merged into DIR/ops.tsv, which is created if missing:
the columns are computed from the traces named, and the hand columns class,
name, confidence and comment of an existing row for the same op are kept. An existing
row for an op not in these traces is kept if it has hand content (its derived
columns become count 0 and `-`; a row that already has count 0 is kept whole), and
dropped otherwise; both cases are noted on
stderr.
--instances OUT writes every distinct (IP, OP, USED, BYTES) with its count.
--routines FILE is a TSV with op and addr columns (other columns are ignored;
an op with several addresses lists them all, ascending, comma-separated).

Flow: for each depth d, the tool remembers the op that finished last at depth d
and the IP it expects next (IP + USED). A later op at depth d either starts there
(that op gets a `next` observation) or not (that op is marked `flow`). A deeper
list has ended when an op at depth d arrives, so deeper expectations are dropped.

Standard library only (uses kb.py from the same directory).

Exit status: 0 ok, 1 file error, 2 bad input format.
"""

import argparse
import collections
import os
import re
import sys

import kb

TRACE_MAGIC = '# interp trace v1'
TRACE_LINE = re.compile(r'([0-9A-Fa-f]{4}) ([0-9A-Fa-f]{2}) ([0-9]+) ([0-9]+) ([0-9A-Fa-f]{16})')
HEX_OP = re.compile(r'[0-9A-Fa-f]{1,2}')
HEX_ADDR = re.compile(r'[0-9A-Fa-f]{1,4}')
OPS_HEADER = ['op', 'count', 'len_min', 'len_max', 'lens', 'flow', 'class', 'routine',
              'name', 'confidence', 'evidence', 'comment']
HAND_COLUMNS = ('class', 'name', 'confidence', 'comment')
INSTANCES_HEADER = ['ip', 'op', 'used', 'bytes', 'count']
LENS_SHOWN = 8


def load_routines(path):
    """Return {op: 'ADDR,ADDR'} from the op and addr columns of a TSV.

    Lines starting with # are skipped anywhere, including before the header.
    """
    try:
        with open(path, encoding='utf-8') as f:
            lines = [line.rstrip('\n') for line in f
                     if line.strip() and not line.startswith('#')]
    except OSError as err:
        kb.die(f'error: {path}: {err.strerror}', 1)
    if not lines:
        kb.die(f'error: {path}: empty', 2)
    header = lines[0].split('\t')
    rows = [line.split('\t') for line in lines[1:]]
    if 'op' not in header or 'addr' not in header:
        kb.die(f'error: {path}: needs op and addr columns', 2)
    op_col = header.index('op')
    addr_col = header.index('addr')
    found = {}
    for row in rows:
        if max(op_col, addr_col) >= len(row):
            kb.die(f'error: {path}: malformed row {row!r}', 2)
        op, addr = row[op_col], row[addr_col]
        if not HEX_OP.fullmatch(op) or not HEX_ADDR.fullmatch(addr):
            kb.die(f'error: {path}: bad op or addr in row {row!r}', 2)
        found.setdefault(f'{int(op, 16):02X}', set()).add(int(addr, 16))
    return {op: ','.join(f'{addr:04X}' for addr in sorted(addrs))
            for op, addrs in found.items()}


# Rows of the last ops.tsv read that have count 0: ops that never ran, described from
# their routine (evidence code:...). They are kept whole when the ops are not in the traces.
untraced = {}


def read_hand_columns(path):
    """Return {op: [class, name, confidence, comment]} from an existing ops.tsv, or {}."""
    if not os.path.exists(path):
        return {}
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#'):
                kb.die(f'error: {path}: has a line that starts with #; refusing to rewrite it', 1)
    header, rows = kb.read_tsv(path)
    if header != OPS_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.6 of the P3 plan', 2)
    col = [OPS_HEADER.index(name) for name in HAND_COLUMNS]
    hand = {}
    untraced.clear()
    for row in rows:
        if len(row) != len(OPS_HEADER):
            kb.die(f'error: {path}: malformed row {row!r}', 2)
        hand[row[0]] = [row[index] for index in col]
        if row[OPS_HEADER.index('count')] == '0':
            untraced[row[0]] = row
    return hand


class Summary:
    """Aggregates over one or more traces. Each trace is scanned on its own."""

    def __init__(self, want_instances):
        self.ops = {}
        self.instances = collections.Counter() if want_instances else None
        self.names = []

    def read_trace(self, path):
        if path == '-':
            self.scan(sys.stdin, '-')
            return
        try:
            with open(path, encoding='utf-8') as f:
                self.scan(f, os.path.basename(path))
        except OSError as err:
            kb.die(f'error: {path}: {err.strerror}', 1)

    def scan(self, f, name):
        self.names.append(name)
        first = f.readline().rstrip('\n')
        if first != TRACE_MAGIC:
            kb.die(f'error: {name}: not an interpreter trace (first line must be '
                   f'{TRACE_MAGIC!r})', 2)
        expect = {}  # depth -> (IP expected next, op that finished last at that depth)
        for number, line in enumerate(f, start=2):
            line = line.rstrip('\n')
            if not line or line.startswith('#'):
                continue
            match = TRACE_LINE.fullmatch(line)
            if match is None:
                kb.die(f'error: {name}:{number}: malformed op line {line!r}', 2)
            ip = int(match.group(1), 16)
            op = f'{int(match.group(2), 16):02X}'
            used = int(match.group(3))
            depth = int(match.group(4))
            bytes_hex = match.group(5).upper()
            self.add_op(expect, ip, op, used, depth, bytes_hex)

    def add_op(self, expect, ip, op, used, depth, bytes_hex):
        for deeper in [d for d in expect if d > depth]:
            del expect[deeper]
        if depth in expect:
            want, prev_op = expect[depth]
            if ip == want:
                self.ops[prev_op]['next'] = True
            else:
                self.ops[prev_op]['flow'] = True
        expect[depth] = (ip + used, op)
        entry = self.ops.setdefault(op, {'count': 0, 'used': set(), 'next': False,
                                         'flow': False})
        entry['count'] += 1
        entry['used'].add(used)
        if self.instances is not None:
            self.instances[(ip, op, used, bytes_hex)] += 1

    def rows(self, routines, hand):
        evidence = 'interp:' + ','.join(self.names)
        rows = []
        for op in sorted(self.ops):
            entry = self.ops[op]
            used = sorted(entry['used'])
            lens = ','.join(str(n) for n in used[:LENS_SHOWN])
            if len(used) > LENS_SHOWN:
                lens += '+'
            if entry['flow']:
                flow = 'flow'
            elif entry['next']:
                flow = 'next'
            else:
                flow = '-'
            klass, name, confidence, comment = hand.get(op, ['-', '-', '-', '-'])
            rows.append([op, str(entry['count']), str(used[0]), str(used[-1]), lens, flow, klass,
                         routines.get(op, '-'), name, confidence, evidence, comment])
        return rows


def write_instances(path, counter):
    rows = []
    order = sorted(counter, key=lambda key: (key[0], key[3], key[1], key[2]))
    for ip, op, used, bytes_hex in order:
        rows.append([f'{ip:04X}', op, str(used), bytes_hex, str(counter[(ip, op, used, bytes_hex)])])
    try:
        kb.write_tsv(path, INSTANCES_HEADER, rows)
    except OSError as err:
        kb.die(f'error: {path}: {err.strerror}', 1)


def cmd_summary(args):
    kb_path = None
    hand = {}
    if args.kb is not None:
        if not os.path.isdir(args.kb):
            kb.die(f'error: {args.kb}: not a directory', 1)
        kb_path = os.path.join(args.kb, 'ops.tsv')
        hand = read_hand_columns(kb_path)
    routines = load_routines(args.routines) if args.routines else {}

    summary = Summary(want_instances=args.instances is not None)
    for path in args.traces:
        summary.read_trace(path)
    rows = summary.rows(routines, hand)

    if args.instances is not None:
        write_instances(args.instances, summary.instances)

    if kb_path is None:
        for row in [OPS_HEADER] + rows:
            print('\t'.join(row))
        return 0

    # Hand-written content is never dropped. An existing row for an op that is not
    # in these traces is kept if it has hand content, with its derived columns
    # emptied; a row with no hand content is dropped. A row with count 0 (an op that
    # never ran, from its routine) is kept whole.
    seen = {row[0] for row in rows}
    kept, dropped = [], []
    for op in sorted(set(hand) - seen):
        klass, name, confidence, comment = hand[op]
        if klass == '-' and name == '-' and confidence == '-' and comment == '-':
            dropped.append(op)
            continue
        kept.append(op)
        if op in untraced:
            rows.append(untraced[op])
            continue
        rows.append([op, '0', '-', '-', '-', '-', klass, routines.get(op, '-'), name,
                     confidence, '-', comment])
    rows.sort(key=lambda row: row[0])
    if kept:
        print(f'interp: note: kept hand rows for ops not in these traces: '
              f'{" ".join(kept)}', file=sys.stderr)
    if dropped:
        print(f'interp: note: dropped rows with no hand content for ops not in these '
              f'traces: {" ".join(dropped)}', file=sys.stderr)
    try:
        kb.write_tsv(kb_path, OPS_HEADER, rows)
    except OSError as err:
        kb.die(f'error: {kb_path}: {err.strerror}', 1)
    print(f'interp: {len(rows)} ops from {len(summary.names)} trace(s) -> {kb_path}')
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Summarise interpreter traces into op lengths and control-flow ops.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_summary = sub.add_parser('summary', help='ops table from one or more traces')
    p_summary.add_argument('traces', nargs='+', metavar='TRACE',
                           help='trace file (section 3.5), or - for stdin')
    p_summary.add_argument('--routines', metavar='FILE',
                           help='TSV with op and addr columns (routine column of ops.tsv)')
    p_summary.add_argument('--kb', metavar='DIR',
                           help='merge into DIR/ops.tsv instead of printing it')
    p_summary.add_argument('--instances', metavar='OUT',
                           help='write distinct (IP, OP, USED, BYTES) rows with counts')
    p_summary.set_defaults(func=cmd_summary)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
