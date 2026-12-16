#!/usr/bin/env python3
"""Checkpoints of a running program: probe scripts, comparison and key-file shifts.

A checkpoint is a point where the program has accepted a key. A probe run writes
one C line per checkpoint, then H lines (240 page hashes) and, with
--dump-pages, D lines (16 bytes each). Two runs are compared checkpoint by
checkpoint. Subcommands:

  checkpoint.py probe --waits FILE --mode observe|record|play [--dump-pages PP,...]
      write the probe script for a waits file (site, role, guard, ... columns)
      to stdout
  checkpoint.py diff A B [--exclude FILE] [--row REC VARIANT]
      compare two probe outputs; exit 0 if they are the same
  checkpoint.py shift KEYS --by D [--from K]
      copy a key file with the stamps moved by D: every stamp, or with --from K
      only the K-th and later key lines (counted from 1, host actions included)
  checkpoint.py summary A
      count the checkpoints of one probe output

Pages: the 240 pages are $00-$BF and $D0-$FF in that order. The H lines are
in groups of 30 pages (8 lines): the k-th hash of a line is the k-th page of
the group, so the page of a hash comes from the canonical list, not from pp
alone (the last group starts at $B4 and is not contiguous).

Exit status: probe and shift exit 2 on bad input. diff exits 0 when the two
outputs have the same number of checkpoints and none differs, else 1.
"""

import argparse
import os
import re
import sys

import kb

PAGES = list(range(0x00, 0xC0)) + list(range(0xD0, 0x100))
GROUP = 30
GROUP_FIRST = [PAGES[i] for i in range(0, len(PAGES), GROUP)]
MAX_DUMP_PAGES = 15
GUARD_BYTE_LIMIT = 3
WAITS_HEADER = ['site', 'role', 'guard', 'image', 'comment', 'confidence', 'evidence']
EXCLUDE_HEADER = ['lo', 'hi', 'reason', 'confidence', 'evidence']
HEX2 = re.compile(r'[0-9A-Fa-f]{2}')
HEX4 = re.compile(r'[0-9A-Fa-f]{4}')
HEX_BYTES = re.compile(r'(?:[0-9A-Fa-f]{2})+')
HEX8 = re.compile(r'[0-9A-Fa-f]{8}')
HEX32 = re.compile(r'[0-9A-Fa-f]{32}')
KEY_LINE = re.compile(r'(\d+)(\s.*)?')


def read_table(path, header, what):
    """Return the data rows of a TSV table with the given header; exit 2 on error."""
    if not os.path.exists(path):
        kb.die(f'error: {what} {path}: missing', 2)
    found, rows = kb.read_tsv(path)
    if found != header:
        kb.die(f'error: {what} {path}: header is not the one in its section', 2)
    for row in rows:
        if len(row) != len(header):
            kb.die(f'error: {what} {path}: malformed row {row!r}', 2)
    return [dict(zip(header, row)) for row in rows]


def parse_guard(site, guard):
    """Return the guard as a list of byte values ([] for none); exit 2 if bad."""
    if guard == '-':
        return []
    if not HEX_BYTES.fullmatch(guard):
        kb.die(f'error: site {site}: guard {guard!r} is not whole hex bytes', 2)
    if len(guard) // 2 > GUARD_BYTE_LIMIT:
        kb.die(f'error: site {site}: guard {guard!r} is longer than {GUARD_BYTE_LIMIT} bytes', 2)
    return [int(guard[i:i + 2], 16) for i in range(0, len(guard), 2)]


def parse_dump_pages(text):
    """Return the sorted dump pages as ints from 'PP,PP,...'; exit 2 if bad."""
    if text is None:
        return []
    pages = []
    for item in text.split(','):
        if not HEX2.fullmatch(item):
            kb.die(f'error: dump page {item!r} is not two hex digits', 2)
        value = int(item, 16)
        if value not in PAGES:
            kb.die(f'error: dump page {item!r} is not one of the 240 pages', 2)
        if value in pages:
            kb.die(f'error: dump page {item!r} is given twice', 2)
        pages.append(value)
    if len(pages) > MAX_DUMP_PAGES:
        kb.die(f'error: {len(pages)} dump pages; at most {MAX_DUMP_PAGES}', 2)
    return sorted(pages)


def probe_script(waits_name, mode, polls, ckpts, dump_pages):
    """Return the probe script text (see the module docstring)."""
    out = [f'# checkpoint probe: waits {waits_name}, mode {mode}',
           'counter polls', 'counter n', '']
    for site, guard in polls:
        address = int(site, 16)
        guard_bytes = parse_guard(site, guard)
        if guard_bytes:
            params = ', '.join(f'g{i} = peek8(${address + i:04X})'
                               for i in range(len(guard_bytes)))
            cond = ' && '.join(f'g{i} == ${b:02X}' for i, b in enumerate(guard_bytes))
        else:
            params = ''
            cond = None
        body = ['inc polls']
        if mode == 'record':
            body.append('record polls')
        elif mode == 'play':
            body.append('key polls')
        out.append(f'probe poll_{site}({params}) {{')
        if cond is None:
            out.extend(f'  {line}' for line in body)
        else:
            out.append(f'  if ({cond}) {{')
            out.extend(f'    {line}' for line in body)
            out.append('  }')
        out.append('}')
        out.append(f'install poll_{site} at ${site}')
        out.append('')

    terms = []
    for site, guard in ckpts:
        address = int(site, 16)
        guard_bytes = parse_guard(site, guard)
        term = f'pc == ${site}'
        for i, b in enumerate(guard_bytes):
            term += f' && peek8(${address + i:04X}) == ${b:02X}'
        terms.append(f'({term})')
    out.append('probe ckpt() {')
    out.append(f'  if ({" || ".join(terms)}) {{')
    out.append('    inc n')
    out.append('    printf("C %u %u %04X\\n", n, polls, pc)')
    for index, lead in enumerate(GROUP_FIRST):
        group = PAGES[index * GROUP:index * GROUP + GROUP]
        args = ''.join(f', hash(${p << 8:04X}, ${(p << 8) | 0xFF:04X})' for p in group)
        fmt = 'H %u %02X' + ' %08X' * len(group) + '\\n'
        out.append(f'    printf("{fmt}", n, ${lead:02X}{args})')
    line_fmt = '%02X' * 16
    for page in dump_pages:
        for j in range(16):
            address = (page << 8) + 16 * j
            reads = ''.join(f', peek8(${address + k:04X})' for k in range(16))
            out.append(f'    printf("D %u %04X {line_fmt}\\n", n, ${address:04X}{reads})')
    out.append('  }')
    out.append('}')
    for site, _ in ckpts:
        out.append(f'install ckpt at ${site}')
    return '\n'.join(out) + '\n'


def cmd_probe(args):
    rows = read_table(args.waits, WAITS_HEADER, 'waits file')
    polls = []
    ckpts = []
    seen = set()
    for row in rows:
        site = row['site']
        if not HEX4.fullmatch(site):
            kb.die(f'error: site {site!r} is not four hex digits', 2)
        if site in seen:
            kb.die(f'error: site {site} is listed more than once', 2)
        seen.add(site)
        if row['role'] == 'poll':
            polls.append((site.upper(), row['guard']))
        elif row['role'] == 'ckpt':
            ckpts.append((site.upper(), row['guard']))
        else:
            kb.die(f'error: site {site}: role {row["role"]!r} is not poll or ckpt', 2)
        parse_guard(site, row['guard'])
    if not ckpts:
        kb.die('error: the waits file has no ckpt row', 2)
    polls.sort()
    ckpts.sort()
    dump_pages = parse_dump_pages(args.dump_pages)
    sys.stdout.write(probe_script(os.path.basename(args.waits), args.mode,
                                  polls, ckpts, dump_pages))
    return 0


def read_output(path):
    """Return {n: checkpoint} for a probe output; exit 2 if it is malformed.

    A checkpoint is {'polls', 'site', 'hashes': {page: 'HHHHHHHH'},
    'bytes': {address: value}, 'dumped': set of pages}.
    """
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    checkpoints = {}
    current = None
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, 1):
            parts = line.split()
            where = f'{path}:{number}'
            if not parts:
                continue
            kind = parts[0]
            if kind == 'C' and len(parts) == 4:
                n = int(parts[1])
                if n in checkpoints:
                    kb.die(f'error: {where}: checkpoint {n} is given twice', 2)
                current = {'polls': int(parts[2]), 'site': parts[3], 'hashes': {},
                           'bytes': {}, 'dumped': set()}
                checkpoints[n] = current
            elif kind == 'H' and len(parts) == 3 + GROUP:
                n, lead = int(parts[1]), parts[2]
                if current is None or n != max(checkpoints):
                    kb.die(f'error: {where}: H line without its C line', 2)
                if int(lead, 16) not in GROUP_FIRST:
                    kb.die(f'error: {where}: {lead} is not a group first page', 2)
                group = PAGES[GROUP_FIRST.index(int(lead, 16)) * GROUP:][:GROUP]
                for page, value in zip(group, parts[3:]):
                    if not HEX8.fullmatch(value):
                        kb.die(f'error: {where}: hash {value!r} is not eight hex digits', 2)
                    current['hashes'][page] = value.upper()
            elif kind == 'D' and len(parts) == 4:
                n, address, data = int(parts[1]), int(parts[2], 16), parts[3]
                if current is None or n != max(checkpoints) or not HEX32.fullmatch(data):
                    kb.die(f'error: {where}: bad D line', 2)
                for k in range(16):
                    current['bytes'][address + k] = int(data[2 * k:2 * k + 2], 16)
                current['dumped'].add(address >> 8)
            else:
                kb.die(f'error: {where}: not a C, H or D line', 2)
    for n, ckpt in checkpoints.items():
        if set(ckpt['hashes']) != set(PAGES):
            kb.die(f'error: {path}: checkpoint {n} has no hash for every page', 2)
        for page in ckpt['dumped']:
            if any((page << 8) + k not in ckpt['bytes'] for k in range(256)):
                kb.die(f'error: {path}: checkpoint {n} dumps page {page:02X} only in part', 2)
    return checkpoints


def read_excludes(path):
    """Return [(lo, hi)] from an exclude file; exit 2 if bad."""
    ranges = []
    for row in read_table(path, EXCLUDE_HEADER, 'exclude file'):
        if not (HEX4.fullmatch(row['lo']) and HEX4.fullmatch(row['hi'])):
            kb.die(f'error: exclude file {path}: range {row["lo"]}-{row["hi"]} is not hex', 2)
        lo, hi = int(row['lo'], 16), int(row['hi'], 16)
        if lo > hi:
            kb.die(f'error: exclude file {path}: {row["lo"]} is above {row["hi"]}', 2)
        ranges.append((lo, hi))
    return sorted(ranges)


def excluded(ranges, address):
    return any(lo <= address <= hi for lo, hi in ranges)


def compare(a, b, ranges):
    """Compare one pair of checkpoints: (differing pages, differing byte addresses)."""
    pages_differ = []
    bytes_differ = []
    for page in PAGES:
        lo, hi = page << 8, (page << 8) | 0xFF
        inside = [r for r in ranges if r[0] <= hi and r[1] >= lo]
        if any(r[0] <= lo and hi <= r[1] for r in inside):
            continue
        both = page in a['dumped'] and page in b['dumped']
        partly = bool(inside)
        if both:
            diffs = [addr for addr in range(lo, hi + 1)
                     if a['bytes'][addr] != b['bytes'][addr] and not excluded(ranges, addr)]
            bytes_differ.extend(diffs)
            if partly:
                if diffs:
                    pages_differ.append(page)
                continue
        if a['hashes'][page] != b['hashes'][page]:
            pages_differ.append(page)
    return pages_differ, bytes_differ


def cmd_diff(args):
    ranges = read_excludes(args.exclude) if args.exclude else []
    first_run = read_output(args.a)
    second_run = read_output(args.b)
    same = differ = polls_differ = 0
    first = None
    page_counts = {}
    byte_counts = {}
    for n in sorted(set(first_run) & set(second_run)):
        a, b = first_run[n], second_run[n]
        if a['polls'] != b['polls']:
            polls_differ += 1
        pages_differ, bytes_differ = compare(a, b, ranges)
        for addr in bytes_differ:
            byte_counts[addr] = byte_counts.get(addr, 0) + 1
        if pages_differ:
            differ += 1
            if first is None:
                first = (n, pages_differ)
            for page in pages_differ:
                page_counts[page] = page_counts.get(page, 0) + 1
        else:
            same += 1
    counts = f'checkpoints A={len(first_run)} B={len(second_run)}'
    pages_text = ','.join(f'{p:02X}:{page_counts[p]}' for p in sorted(page_counts)) or '-'
    if args.row:
        row = [args.row[0], args.row[1], str(len(first_run)), str(len(second_run)),
               str(same), str(differ), str(polls_differ),
               str(first[0]) if first else '-', pages_text]
        print('\t'.join(row))
    else:
        print(counts)
        print(f'same {same}')
        print(f'differ {differ}')
        print(f'polls_differ {polls_differ}')
        if first:
            print(f'first {first[0]} pages={",".join(f"{p:02X}" for p in first[1])}')
        else:
            print('first -')
        for page in sorted(page_counts):
            print(f'page {page:02X} {page_counts[page]}')
        for addr in sorted(byte_counts):
            print(f'byte {addr:04X} {byte_counts[addr]}')
    return 0 if len(first_run) == len(second_run) and differ == 0 else 1


def cmd_shift(args):
    if not os.path.exists(args.keys):
        kb.die(f'error: {args.keys}: missing', 2)
    if args.start < 1:
        kb.die(f'error: --from {args.start}: must be 1 or more', 2)
    out = []
    index = 0
    with open(args.keys, encoding='utf-8') as f:
        for number, line in enumerate(f, 1):
            line = line.rstrip('\n')
            if line.startswith('#') or line == '':
                out.append(line)
                continue
            match = KEY_LINE.fullmatch(line)
            if not match:
                kb.die(f'error: {args.keys}:{number}: no stamp at the start of the line', 2)
            index += 1
            if index < args.start:
                out.append(line)
                continue
            stamp = int(match.group(1)) + args.by
            if stamp < 0:
                kb.die(f'error: {args.keys}:{number}: shifted stamp is below 0', 2)
            out.append(f'{stamp}{match.group(2) or ""}')
    sys.stdout.write(''.join(line + '\n' for line in out))
    return 0


def cmd_summary(args):
    checkpoints = read_output(args.a)
    order = sorted(checkpoints)
    sites = {}
    for n in order:
        site = checkpoints[n]['site']
        sites[site] = sites.get(site, 0) + 1
    print(f'checkpoints {len(order)}')
    if order:
        print(f'polls {checkpoints[order[0]]["polls"]} {checkpoints[order[-1]]["polls"]}')
    else:
        print('polls - -')
    print('sites ' + ' '.join(f'{site}:{sites[site]}' for site in sorted(sites)))
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(
        description='Checkpoint probes, comparison and key-file shifts for a2run.')
    sub = parser.add_subparsers(dest='command', required=True)

    p = sub.add_parser('probe', help='write the probe script for a waits file to stdout')
    p.add_argument('--waits', required=True, metavar='FILE', help='waits file: site, role, guard, ... columns')
    p.add_argument('--mode', required=True, choices=['observe', 'record', 'play'],
                   help='observe: count polls; record: record keys at polls; '
                        'play: deliver keys at polls')
    p.add_argument('--dump-pages', metavar='PP,PP,...',
                   help='pages to dump as D lines, two hex digits each (at most 15)')
    p.set_defaults(func=cmd_probe)

    p = sub.add_parser('diff', help='compare two probe outputs')
    p.add_argument('a', metavar='A', help='first probe output')
    p.add_argument('b', metavar='B', help='second probe output')
    p.add_argument('--exclude', metavar='FILE', help='exclude file: lo, hi, reason, confidence, evidence')
    p.add_argument('--row', nargs=2, metavar=('REC', 'VARIANT'),
                   help='print the first nine columns of a timing-runs.tsv row')
    p.set_defaults(func=cmd_diff)

    p = sub.add_parser('shift', help='copy a key file with every stamp moved')
    p.add_argument('keys', metavar='KEYS', help='key file: stamp and key per line')
    p.add_argument('--by', required=True, type=int, metavar='D',
                   help='amount to add to every stamp (may be negative)')
    p.add_argument('--from', dest='start', type=int, default=1, metavar='K',
                   help='shift only the K-th and later key lines, counted from 1 (default 1: all)')
    p.set_defaults(func=cmd_shift)

    p = sub.add_parser('summary', help='count the checkpoints of one probe output')
    p.add_argument('a', metavar='A', help='probe output')
    p.set_defaults(func=cmd_summary)

    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
