#!/usr/bin/env python3
"""Queries on a knowledge base: symbol files for an image, and routine dossiers.

    kbquery.py syms    --kb KB --image PREFIX ID=IMAGE...
    kbquery.py routine --kb KB KEY

syms writes a symbol file for one memory image (PREFIX.ram and PREFIX.lc, as
images.py writes them) and the disk images ID=IMAGE that the knowledge base
describes. A labels.tsv row whose key is a disk key (disk:track:sector:offset)
gets an address when exactly one byte of the image holds that disk byte (the
coverage.py collect map, inverted, plus the near placement of provenance.NearPlacer
for a page that is a sector with at most 16 bytes changed and that the map leaves
unplaced); a disk key with no place or two places is skipped. A labels.tsv row with a ram: key is at its ADDR and BANK. Each vars.tsv
row gives NAME at addr, and NAME+i for byte i of a wider one. Every line is
ADDR[:BANK]<tab>NAME, with ADDR four hex digits; no bank means every bank.
Lines are sorted by address, bank (none first), then name, with no repeats.

routine writes the dossier of one routine key (a key of routines.tsv). Exit 2
if KEY is not in routines.tsv. One item a line, tab-separated:
    routine  KEY NAME CONFIDENCE      NAME and CONFIDENCE from the labels.tsv row
                                      of KEY, else -
    row      field=value ...          the routines.tsv row, every column; - if empty
    calls    KIND TO NAME             each jsr, jmp or opr edge from KEY; NAME of TO
    ops      op:XX NAME CLASS         each op edge; the ops.tsv name and class
    lists    TO OPS REFS NAME         each list edge; the oplists.tsv row of TO
                                      (matched by its disk coordinate, or by its
                                      ram column for a ram: key)
    mem      KIND TO NAME             each r, w, rw, io or ind edge; the vars.tsv
                                      name whose range holds the address
    callers  KIND FROM NAME           each edge into KEY; NAME of FROM
Items keep the order of calls.tsv inside each group, and the groups are in the
order above.

Formats (the knowledge-base formats of section 3.5; all TSV, header row first, `-`
for an empty field, hex upper case without prefix, file ends with a newline):

* routines.tsv: key ram bank seen entry bytes variants images image own tags
  subsys confidence evidence comment. key is disk:track:sector:offset or
  ram:ADDR:BANK:HASH (BANK 1, 2 or -). entry is the sorted entry kinds.
  variants is the number of distinct body hashes; images the number of images;
  image the smallest image id of the most common variant. own and tags are
  sorted and ,-joined. subsys, confidence, evidence and comment are hand columns.
  Sorted: coordinate keys in disks.tsv order, track, sector, offset; then ram:
  keys.
* calls.tsv: from kind to images. Kinds in this order: jsr, jmp, opr, op, list,
  r, w, rw, io, ind. to is a routine key; op:XX; a list key (the oplists.tsv
  coordinate of the first op, else ram: and its ram column); ADDR; C0XX; or
  zp:XX. Sorted by from in routines.tsv order, kind, to. Derived; may be rebuilt.
* labels.tsv: key kind name confidence evidence comment. keys may also be
  ram:ADDR:BANK:HASH.

Other files read: vars.tsv (addr width name meaning confidence evidence),
ops.tsv (op count len_min len_max lens flow class routine name confidence
evidence comment), oplists.tsv (disk track sector offset ram length ops class
patched refs routine name confidence evidence). A missing file is empty.

Standard library only.
"""

import argparse
import collections
import os
import sys

import coverage
import kb
import loadmap
import provenance
import regions

ROUTINES_HEADER = ['key', 'ram', 'bank', 'seen', 'entry', 'bytes', 'variants', 'images',
                   'image', 'own', 'tags', 'subsys', 'confidence', 'evidence', 'comment']
CALLS_HEADER = ['from', 'kind', 'to', 'images']
LABELS_HEADER = ['key', 'kind', 'name', 'confidence', 'evidence', 'comment']
VARS_HEADER = ['addr', 'width', 'name', 'meaning', 'confidence', 'evidence']
OPS_HEADER = ['op', 'count', 'len_min', 'len_max', 'lens', 'flow', 'class', 'routine',
              'name', 'confidence', 'evidence', 'comment']
OPLISTS_HEADER = ['disk', 'track', 'sector', 'offset', 'ram', 'length', 'ops', 'class',
                  'patched', 'refs', 'routine', 'name', 'confidence', 'evidence']
CALL_KINDS = ['jsr', 'jmp', 'opr', 'op', 'list', 'r', 'w', 'rw', 'io', 'ind']
CODE_KINDS = ('jsr', 'jmp', 'opr')
MEM_KINDS = ('r', 'w', 'rw', 'io', 'ind')
BANK_OF_REGION = {'lc1': 1, 'lc2': 2}
SECTOR = kb.SECTOR_SIZE


def read_table(kb_dir, name, header):
    """Rows of DIR/name as dicts keyed by the header; [] if the file is missing."""
    rows = kb.read_table_or_empty(os.path.join(kb_dir, name), header)
    return [dict(zip(header, row)) for row in rows]


def parse_disk_key(key):
    """(disk, track, sector, offset) ints of disk:track:sector:offset, or None."""
    parts = key.split(':')
    if len(parts) != 4 or parts[0] == 'ram':
        return None
    try:
        return (parts[0],) + tuple(int(p, 16) for p in parts[1:])
    except ValueError:
        return None


def parse_addr(text):
    """The address of a calls.tsv target: ADDR, C0XX or zp:XX; None if not one."""
    if text.startswith('zp:'):
        text = text[3:]
    try:
        return int(text, 16)
    except ValueError:
        return None


def image_places(kb_dir, prefix, pairs):
    """{(disk, track, sector, offset): {(region, offset)}} for the image at prefix.

    The sectors are the disk sectors and the decoded chunks of transforms.tsv, as
    coverage.py collect uses them; a hit on a chunk is mapped to its source sector.
    """
    disk_rows = loadmap.read_disks(kb_dir)
    images = loadmap.read_images(kb_dir, disk_rows, pairs)
    sectors = provenance.disk_sectors(kb_dir, pairs)
    sources = {}
    for chunk in provenance.derived_sectors(kb_dir, images):
        if chunk.data == bytes([chunk.data[0]]) * SECTOR:
            continue
        key = ('@' + chunk.name, chunk.index, 0)
        sources[key] = chunk.source
        sectors.append(key + (chunk.data,))
    image = provenance.read_regions(prefix)
    hits = provenance.find_sectors(image, sectors)
    inverse = collections.defaultdict(set)
    mapping = coverage.offset_map(hits, sources)
    for place, targets in mapping.items():
        for target in targets:
            inverse[target].add(place)
    # A page that the map does not place wholly, and that is a sector with at most
    # 16 bytes changed, places its unmapped bytes (provenance.NearPlacer).
    placer = provenance.NearPlacer(sectors, sources)
    runs = provenance.code_runs(range(SECTOR))
    for name in provenance.REGION_ORDER:
        data = image[name]
        for base in range(0, len(data) - SECTOR + 1, SECTOR):
            page = data[base:base + SECTOR]
            if page == bytes([page[0]]) * SECTOR:
                continue
            missing = [o for o in range(SECTOR) if (name, base + o) not in mapping]
            if not missing:
                continue
            placed = placer.place(page, runs)
            if placed:
                (disk, track, sector), _patched = placed
                for o in missing:
                    inverse[(disk, track, sector, o)].add((name, base + o))
    return inverse


def cpu_of(region, offset):
    """(address, bank or None) of a region offset."""
    return regions.to_cpu(region, offset), BANK_OF_REGION.get(region)


def cmd_syms(args):
    labels = read_table(args.kb, 'labels.tsv', LABELS_HEADER)
    variables = read_table(args.kb, 'vars.tsv', VARS_HEADER)
    places = image_places(args.kb, args.image, args.disks)
    found = set()
    for row in labels:
        name = row['name']
        if name in ('', '-'):
            continue
        if row['key'].startswith('ram:'):
            parts = row['key'].split(':')
            if len(parts) != 4:
                continue
            try:
                addr = int(parts[1], 16)
            except ValueError:
                continue
            bank = None if parts[2] == '-' else int(parts[2])
            found.add((addr, bank, name))
            continue
        disk_place = parse_disk_key(row['key'])
        if disk_place is None:
            continue
        mapped = places.get(disk_place, ())
        if len(mapped) != 1:
            continue
        region, offset = next(iter(mapped))
        addr, bank = cpu_of(region, offset)
        found.add((addr, bank, name))
    for row in variables:
        name = row['name']
        if name in ('', '-'):
            continue
        addr, width = int(row['addr'], 16), int(row['width'])
        for i in range(width):
            found.add((addr + i, None, name if i == 0 else f'{name}+{i}'))
    lines = []
    for addr, bank, name in sorted(found, key=lambda t: (t[0], t[1] or 0, t[2])):
        if addr > 0xFFFF:
            continue
        suffix = '' if bank is None else f':{bank}'
        lines.append(f'{addr:04X}{suffix}\t{name}')
    sys.stdout.write(''.join(line + '\n' for line in lines))
    return 0


def cell(value):
    return value if value not in ('', None) else '-'


def cmd_routine(args):
    routines = read_table(args.kb, 'routines.tsv', ROUTINES_HEADER)
    calls = read_table(args.kb, 'calls.tsv', CALLS_HEADER)
    labels = read_table(args.kb, 'labels.tsv', LABELS_HEADER)
    variables = read_table(args.kb, 'vars.tsv', VARS_HEADER)
    ops = read_table(args.kb, 'ops.tsv', OPS_HEADER)
    oplists = read_table(args.kb, 'oplists.tsv', OPLISTS_HEADER)

    by_key = {row['key']: row for row in routines}
    if args.key not in by_key:
        kb.die(f'error: {args.key} is not in routines.tsv', 2)
    row = by_key[args.key]
    name_of = {}
    confidence_of = {}
    for label in labels:
        name_of.setdefault(label['key'], label['name'])
        confidence_of.setdefault(label['key'], label['confidence'])
    op_of = {o['op']: o for o in ops}

    def label_name(key):
        return cell(name_of.get(key))

    out = []
    out.append(['routine', args.key, cell(name_of.get(args.key)),
                cell(confidence_of.get(args.key))])
    out.append(['row'] + [f'{field}={cell(row[field])}' for field in ROUTINES_HEADER])
    for edge in calls:
        if edge['from'] == args.key and edge['kind'] in CODE_KINDS:
            out.append(['calls', edge['kind'], edge['to'], label_name(edge['to'])])
    for edge in calls:
        if edge['from'] == args.key and edge['kind'] == 'op':
            code = edge['to'][3:] if edge['to'].startswith('op:') else edge['to']
            found = op_of.get(code, {})
            out.append(['ops', edge['to'], cell(found.get('name')), cell(found.get('class'))])
    for edge in calls:
        if edge['from'] == args.key and edge['kind'] == 'list':
            found = find_oplist(oplists, edge['to'])
            out.append(['lists', edge['to'], cell(found.get('ops')),
                        cell(found.get('refs')), cell(found.get('name'))])
    for edge in calls:
        if edge['from'] == args.key and edge['kind'] in MEM_KINDS:
            addr = parse_addr(edge['to'])
            out.append(['mem', edge['kind'], edge['to'], var_name(variables, addr)])
    for edge in calls:
        if edge['to'] == args.key:
            out.append(['callers', edge['kind'], edge['from'], label_name(edge['from'])])
    sys.stdout.write(''.join('\t'.join(item) + '\n' for item in out))
    return 0


def find_oplist(oplists, target):
    """The oplists.tsv row of a list key: ram:X matches its ram column X, a disk key
    matches disk, track, sector and offset. {} if there is none."""
    if target.startswith('ram:'):
        want = target[4:]
        for row in oplists:
            if row['ram'] == want:
                return row
        return {}
    parts = target.split(':')
    if len(parts) != 4:
        return {}
    for row in oplists:
        if [row['disk'], row['track'], row['sector'], row['offset']] == parts:
            return row
    return {}


def var_name(variables, addr):
    """The name of the first vars.tsv row whose range holds addr, else -."""
    if addr is None:
        return '-'
    for row in variables:
        start = int(row['addr'], 16)
        if start <= addr < start + int(row['width']):
            return row['name']
    return '-'


def build_parser():
    parser = argparse.ArgumentParser(
        description='Symbol files for an image, and routine dossiers, from a knowledge base.')
    sub = parser.add_subparsers(dest='command', required=True)

    syms = sub.add_parser('syms', help='symbol file for one memory image')
    syms.add_argument('--kb', required=True, metavar='KB', help='knowledge-base directory')
    syms.add_argument('--image', required=True, metavar='PREFIX',
                      help='memory image prefix (PREFIX.ram and PREFIX.lc)')
    syms.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    syms.set_defaults(func=cmd_syms)

    routine = sub.add_parser('routine', help='dossier of one routine key')
    routine.add_argument('--kb', required=True, metavar='KB', help='knowledge-base directory')
    routine.add_argument('key', metavar='KEY', help='a key of routines.tsv')
    routine.set_defaults(func=cmd_routine)
    return parser


def main(argv=None):
    args = build_parser().parse_args(argv)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
