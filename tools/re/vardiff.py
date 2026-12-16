#!/usr/bin/env python3
"""Memory bytes that changed per action over the explored runs.

For each row of DIR/runs.tsv whose status is not timeout and whose node is not
its parent, compare the four memory spaces (statefile.py: main, bank1, bank2,
high) of DIR/states/PARENT.a2st and DIR/states/NODE.a2st, minus the excluded
ranges. Slices of 256 bytes are compared first; only bytes inside differing
slices are looked at. A run's label is the last line of DIR/out/RUN.txt that
matches --label, its fields joined by ':'; without a match it is key:KEY.

--out FILE writes one row per byte that changed in at least --min-changed runs:
  space addr changed runs labels top values
  changed  runs where the byte differs
  runs     runs compared
  labels   distinct labels of the changed runs
  top      up to 5 label=count (count down, then label)
  values   up to 4 BB>AA@run from the lowest run numbers (old, new, run)

--by-label FILE writes, for each label, the bytes that changed in at least
--frac of the label's runs and in less than --scratch-frac of all runs:
  label runs addrs
  addrs    space:LO-HI ranges joined by ',' ('-' when none)

Output is sorted and deterministic. With -j N the work is split over N
processes; the output equals that of -j 1.

Usage:
  vardiff.py --explore DIR [--exclude FILE]... [--label REGEX] [--min-changed N]
             --out FILE [--by-label FILE] [--frac 0.5] [--scratch-frac 0.9] [-j N]

Exit 2 for bad input.
"""

import argparse
import concurrent.futures
import csv
import functools
import os
import re
import sys

import statefile

SLICE = 256
TOP_LABELS = 5
TOP_VALUES = 4
REQUIRED_COLUMNS = ('run', 'parent', 'key', 'status', 'node')


def load_runs(explore):
    """Return the compared runs as [(run number, run, parent, node, key)] in run order."""
    path = os.path.join(explore, 'runs.tsv')
    if not os.path.exists(path):
        statefile.die(f'error: {path}: missing')
    with open(path, newline='', encoding='ascii') as f:
        reader = csv.DictReader(f, delimiter='\t')
        if reader.fieldnames is None or not set(REQUIRED_COLUMNS) <= set(reader.fieldnames):
            statefile.die(f'error: {path}: needs the columns {" ".join(REQUIRED_COLUMNS)}')
        rows = []
        for row in reader:
            if row['status'] == 'timeout' or row['node'] == row['parent']:
                continue
            try:
                number = int(row['run'])
            except ValueError:
                statefile.die(f'error: {path}: run {row["run"]!r} is not a number')
            rows.append((number, row['run'], row['parent'], row['node'], row['key']))
    rows.sort()
    return rows


@functools.lru_cache(maxsize=4)
def cached_spaces(path):
    """Return the memory spaces of a state file; the result is shared, never changed."""
    return statefile.memory_spaces(statefile.read_state(path), path)


def run_label(explore, run, key, pattern):
    """Return the label of one run: last matching line of out/RUN.txt, else key:KEY.

    PATTERN is the --label regex as text, or None.
    """
    if pattern is not None:
        path = os.path.join(explore, 'out', f'{run}.txt')
        last = None
        if os.path.exists(path):
            with open(path, encoding='utf-8', errors='replace') as f:
                for line in f:
                    line = line.rstrip('\r\n')
                    if re.search(pattern, line):
                        last = line
        if last is not None:
            return ':'.join(last.split())
    return f'key:{key}'


def run_changes(job):
    """Return (run, label, [(space, offset, old, new)]) for one compared run."""
    explore, excluded, pattern, run, key, parent, node = job
    before = cached_spaces(os.path.join(explore, 'states', f'{parent}.a2st'))
    after = cached_spaces(os.path.join(explore, 'states', f'{node}.a2st'))
    changes = []
    for name in statefile.SPACE_ORDER:
        a = before[name]
        b = after[name]
        skip = excluded[name]
        for base in range(0, len(a), SLICE):
            if a[base:base + SLICE] == b[base:base + SLICE]:
                continue
            for offset in range(base, base + SLICE):
                if a[offset] != b[offset] and offset not in skip:
                    changes.append((name, offset, a[offset], b[offset]))
    label = run_label(explore, run, key, pattern)
    return run, label, changes


def space_rank(name):
    return statefile.SPACE_ORDER.index(name)


def main(argv=None):
    parser = argparse.ArgumentParser(
        description='Memory bytes that changed per action over the explored runs.')
    parser.add_argument('--explore', required=True, metavar='DIR',
                        help='explored set: runs.tsv, states/, out/')
    parser.add_argument('--exclude', action='append', default=[], metavar='FILE',
                        help='exclude file: lo, hi, reason, confidence, evidence')
    parser.add_argument('--label', metavar='REGEX',
                        help='label each run by the last out/RUN.txt line matching REGEX')
    parser.add_argument('--min-changed', type=int, default=1, metavar='N',
                        help='--out: only bytes that changed in at least N runs (default 1)')
    parser.add_argument('--out', required=True, metavar='FILE', help='per-byte table')
    parser.add_argument('--by-label', metavar='FILE', help='per-label byte ranges')
    parser.add_argument('--frac', type=float, default=0.5, metavar='F',
                        help='--by-label: changed in at least this fraction of a label\'s runs '
                             '(default 0.5)')
    parser.add_argument('--scratch-frac', type=float, default=0.9, metavar='F',
                        help='--by-label: changed in less than this fraction of all runs '
                             '(default 0.9)')
    parser.add_argument('-j', type=int, default=1, metavar='N',
                        help='worker processes (default 1)')
    args = parser.parse_args(argv)
    if args.j < 1:
        statefile.die('error: -j must be at least 1')
    if args.min_changed < 1:
        statefile.die('error: --min-changed must be at least 1')
    if args.label is not None:
        try:
            re.compile(args.label)
        except re.error as err:
            statefile.die(f'error: --label: {err}')

    excludes = statefile.load_excludes(args.exclude)
    excluded = {name: statefile.excluded_offsets(name, excludes)
                for name in statefile.SPACE_ORDER}
    runs = load_runs(args.explore)
    jobs = [(args.explore, excluded, args.label, run, key, parent, node)
            for _, run, parent, node, key in runs]

    if args.j == 1:
        results = [run_changes(job) for job in jobs]
    else:
        with concurrent.futures.ProcessPoolExecutor(max_workers=args.j) as pool:
            results = list(pool.map(run_changes, jobs, chunksize=64))

    total = len(results)
    changed = {}      # (space, offset) -> number of runs where it changed
    labels_of = {}    # (space, offset) -> {label: count}
    values_of = {}    # (space, offset) -> [BB>AA@run, ...] up to TOP_VALUES
    label_runs = {}   # label -> runs compared
    by_label = {}     # label -> {(space, offset): runs changed}
    for run, label, changes in results:
        label_runs[label] = label_runs.get(label, 0) + 1
        for name, offset, old, new in changes:
            key = (name, offset)
            changed[key] = changed.get(key, 0) + 1
            counts = labels_of.setdefault(key, {})
            counts[label] = counts.get(label, 0) + 1
            values = values_of.setdefault(key, [])
            if len(values) < TOP_VALUES:
                values.append(f'{old:02X}>{new:02X}@{run}')
            if args.by_label:
                per = by_label.setdefault(label, {})
                per[key] = per.get(key, 0) + 1

    keys = sorted((k for k, n in changed.items() if n >= args.min_changed),
                  key=lambda k: (space_rank(k[0]), k[1]))
    with open(args.out, 'w', encoding='ascii') as f:
        f.write('space\taddr\tchanged\truns\tlabels\ttop\tvalues\n')
        for name, offset in keys:
            counts = labels_of[(name, offset)]
            top = sorted(counts.items(), key=lambda kv: (-kv[1], kv[0]))[:TOP_LABELS]
            address = statefile.SPACES[name][0] + offset
            f.write('\t'.join([
                name,
                f'{address:04X}',
                str(changed[(name, offset)]),
                str(total),
                str(len(counts)),
                ','.join(f'{label}={count}' for label, count in top) or '-',
                ','.join(values_of[(name, offset)]) or '-',
            ]) + '\n')

    if args.by_label:
        with open(args.by_label, 'w', encoding='ascii') as f:
            f.write('label\truns\taddrs\n')
            for label in sorted(label_runs):
                runs_here = label_runs[label]
                picked = []
                for key, count in by_label.get(label, {}).items():
                    if count < args.frac * runs_here:
                        continue
                    if changed[key] >= args.scratch_frac * total:
                        continue
                    picked.append(key)
                picked.sort(key=lambda k: (space_rank(k[0]), k[1]))
                ranges = []
                for name, offset in picked:
                    address = statefile.SPACES[name][0] + offset
                    if ranges and ranges[-1][0] == name and ranges[-1][2] == address - 1:
                        ranges[-1][2] = address
                    else:
                        ranges.append([name, address, address])
                addrs = ','.join(f'{name}:{lo:04X}-{hi:04X}' for name, lo, hi in ranges)
                f.write(f'{label}\t{runs_here}\t{addrs or "-"}\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
