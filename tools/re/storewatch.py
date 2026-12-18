#!/usr/bin/env python3
"""Probes on the store instructions that can reach given RAM ranges.

    storewatch.py probe --work DIR --out ODIR --range LO-HI [--range ...]
                        [--let NAME=EXPR]... [--when EXPR] [--show NAME]...
    storewatch.py summary [--show NAME]... LOG [LOG ...]

probe reads every image in DIR (ID.ram, ID.lc, ID.acc as tools/re/images.py
builds them; an image without ID.acc is skipped and counted on stderr). A site
is an address whose byte has the X flag in some image and is a store opcode of
a family that can reach a range: abs when its operand is in a range; absx and
absy when operand..operand+255 meets a range; indy and indx always; zp, zpx and
zpy only when a range starts below $0100. Language-card addresses use the bank
the image maps. ODIR gets sites-FAMILY.txt (one four-digit address per line, for
each family with sites) and storewatch.probe, which prints a line
"W PC EA [shown values]" for each store that hits a range. Exit 2 when there are
more sites than the probe limit (8192).

summary reads the W lines of run logs and writes TSV: one row per distinct
(pc, shown values), with the number of stores (count), the lowest and highest
effective address, and the number of logs the row occurs in.
"""
import argparse
import os
import re
import sys

import images
import op6502
import zpuse

SITE_LIMIT = 8192
IDENT = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')

# name, store opcodes (in table order), extra parameter (or None), effective address
FAMILIES = [
    ('abs', [0x8D, 0x8E, 0x8C, 0xEE, 0xCE, 0x0E, 0x4E, 0x2E, 0x6E], None,
     'peek16(pc + 1)'),
    ('absx', [0x9D, 0xFE, 0xDE, 0x1E, 0x5E, 0x3E, 0x7E], None,
     '(peek16(pc + 1) + x) & $FFFF'),
    ('absy', [0x99], None, '(peek16(pc + 1) + y) & $FFFF'),
    ('indy', [0x91], None,
     '((peek8(peek8(pc + 1)) | (peek8((peek8(pc + 1) + 1) & $FF) << 8)) + y) & $FFFF'),
    ('indx', [0x81], 'z = (peek8(pc + 1) + x) & $FF',
     'peek8(z) | (peek8((z + 1) & $FF) << 8)'),
    ('zp', [0x85, 0x86, 0x84, 0xE6, 0xC6, 0x06, 0x46, 0x26, 0x66], None,
     'peek8(pc + 1)'),
    ('zpx', [0x95, 0x94, 0xF6, 0xD6, 0x16, 0x56, 0x36, 0x76], None,
     '(peek8(pc + 1) + x) & $FF'),
    ('zpy', [0x96], None, '(peek8(pc + 1) + y) & $FF'),
]
FAMILY_OF = {op: name for name, ops, _, _ in FAMILIES for op in ops}


def die(message, status=2):
    sys.stderr.write('storewatch: %s\n' % message)
    sys.exit(status)


def parse_range(text):
    match = re.match(r'^([0-9A-Fa-f]{1,4})-([0-9A-Fa-f]{1,4})$', text)
    if not match:
        raise argparse.ArgumentTypeError('expected LO-HI in hex, got %r' % text)
    lo, hi = int(match.group(1), 16), int(match.group(2), 16)
    if lo > hi:
        raise argparse.ArgumentTypeError('range %r is empty' % text)
    return lo, hi


def parse_let(text):
    name, sep, expr = text.partition('=')
    if not sep or not IDENT.match(name) or not expr.strip():
        raise argparse.ArgumentTypeError('expected NAME=EXPR, got %r' % text)
    return name, expr.strip()


def parse_name(text):
    if not IDENT.match(text):
        raise argparse.ArgumentTypeError('not a name: %r' % text)
    return text


def image_ids(work):
    """Sorted ids of the images in work, and how many of them have no .acc."""
    stems = set()
    have_acc = set()
    for name in os.listdir(work):
        stem, ext = os.path.splitext(name)
        if ext in ('.ram', '.lc', '.acc'):
            stems.add(stem)
        if ext == '.acc':
            have_acc.add(stem)
    ids = sorted(stems & have_acc)
    return ids, len(stems) - len(ids)


def reaches(family, operand, ranges):
    if family == 'abs':
        return any(lo <= operand <= hi for lo, hi in ranges)
    if family in ('absx', 'absy'):
        return any(lo <= operand + 255 and hi >= operand for lo, hi in ranges)
    if family in ('indy', 'indx'):
        return True
    return any(lo < 0x100 for lo, _ in ranges)


def collect_sites(work, ranges):
    """Map family name to the set of site addresses, plus image counts."""
    ids, skipped = image_ids(work)
    sites = {name: set() for name, _, _, _ in FAMILIES}
    for image_id in ids:
        phys, acc = zpuse.read_image(work, image_id)
        for index in range(zpuse.ACC_SIZE):
            if not acc[index] & zpuse.FLAG_X:
                continue
            family = FAMILY_OF.get(phys[index])
            if family is None:
                continue
            cpu, bank = images.opcode_location(index)
            inst = op6502.decode(images.CpuView(phys, bank), cpu)
            if reaches(family, inst.operand, ranges):
                sites[family].add(cpu)
    return sites, len(ids), skipped


def probe_block(name, opcodes, pre, ea, ranges, lets, when, shows):
    params = ['op = peek8(pc)']
    if pre:
        params.append(pre)
    params.append('ea = ' + ea)
    params.extend('%s = %s' % (n, e) for n, e in lets)
    ops = ' || '.join('op == $%02X' % op for op in opcodes)
    rng = '(' + ' || '.join('(ea >= $%04X && ea <= $%04X)' % r for r in ranges) + ')'
    cond = '(%s) && %s' % (ops, rng)
    if when:
        cond += ' && (%s)' % when
    fmt = 'W %04X %04X' + ' %X' * len(shows) + '\\n'
    args = ''.join(', ' + s for s in ['pc', 'ea'] + list(shows))
    return ('probe w_%s(%s) {\n'
            '  if (%s) {\n'
            '    printf("%s"%s)\n'
            '  }\n'
            '}\n'
            'install w_%s at @"sites-%s.txt"\n') % (
                name, ', '.join(params), cond, fmt, args, name, name)


def cmd_probe(args):
    ranges = args.range
    sites, count, skipped = collect_sites(args.work, ranges)
    total = sum(len(s) for s in sites.values())
    for name, _, _, _ in FAMILIES:
        sys.stderr.write('%s %d\n' % (name, len(sites[name])))
    sys.stderr.write('storewatch: %d images read, %d skipped without .acc\n' %
                     (count, skipped))
    if total > SITE_LIMIT:
        die('%d sites exceed the probe limit of %d' % (total, SITE_LIMIT))
    os.makedirs(args.out, exist_ok=True)
    for name, _, _, _ in FAMILIES:
        path = os.path.join(args.out, 'sites-%s.txt' % name)
        if os.path.exists(path):
            os.remove(path)
        if sites[name]:
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                for cpu in sorted(sites[name]):
                    f.write('%04X\n' % cpu)
    spans = ', '.join('%04X-%04X' % r for r in ranges)
    text = ['# storewatch: ranges %s, %d sites\n' % (spans, total)]
    for name, opcodes, pre, ea in FAMILIES:
        if sites[name]:
            text.append(probe_block(name, opcodes, pre, ea, ranges, args.let, args.when,
                                    args.show))
    with open(os.path.join(args.out, 'storewatch.probe'), 'w', encoding='utf-8',
              newline='\n') as f:
        f.write(''.join(text))
    return 0


def cmd_summary(args):
    shows = args.show
    rows = {}
    for log_index, path in enumerate(args.logs):
        with open(path, encoding='utf-8') as f:
            for number, line in enumerate(f, start=1):
                fields = line.split()
                if not fields or fields[0] != 'W':
                    continue
                if len(fields) != 3 + len(shows):
                    die('%s:%d: W line has %d shown values, expected %d' %
                        (path, number, len(fields) - 3, len(shows)), 2)
                try:
                    pc = int(fields[1], 16)
                    ea = int(fields[2], 16)
                    vals = tuple(int(v, 16) for v in fields[3:])
                except ValueError:
                    die('%s:%d: bad W line' % (path, number), 2)
                row = rows.setdefault((pc, vals), [0, ea, ea, set()])
                row[0] += 1
                row[1] = min(row[1], ea)
                row[2] = max(row[2], ea)
                row[3].add(log_index)
    out = ['\t'.join(['pc'] + shows + ['count', 'ea_min', 'ea_max', 'logs']) + '\n']
    for (pc, vals), (count, ea_min, ea_max, logs) in sorted(rows.items()):
        fields = ['%04X' % pc] + ['%X' % v for v in vals]
        fields += [str(count), '%04X' % ea_min, '%04X' % ea_max, str(len(logs))]
        out.append('\t'.join(fields) + '\n')
    sys.stdout.write(''.join(out))
    return 0


def build_parser():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='command', required=True)
    pr = sub.add_parser('probe', help='write site lists and a probe script')
    pr.add_argument('--work', required=True, metavar='DIR', help='directory of images')
    pr.add_argument('--out', required=True, metavar='ODIR', help='output directory')
    pr.add_argument('--range', required=True, action='append', type=parse_range,
                    metavar='LO-HI', help='hex address range (repeatable)')
    pr.add_argument('--let', action='append', default=[], type=parse_let,
                    metavar='NAME=EXPR', help='extra probe parameter (repeatable)')
    pr.add_argument('--when', metavar='EXPR', help='extra condition for printing')
    pr.add_argument('--show', action='append', default=[], type=parse_name,
                    metavar='NAME', help='value printed after the address (repeatable)')
    pr.set_defaults(func=cmd_probe)
    su = sub.add_parser('summary', help='summarise W lines of probe logs as TSV')
    su.add_argument('--show', action='append', default=[], type=parse_name,
                    metavar='NAME', help='shown value column (repeatable, in probe order)')
    su.add_argument('logs', nargs='+', metavar='LOG', help='probe output file')
    su.set_defaults(func=cmd_summary)
    return ap


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
