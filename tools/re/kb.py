#!/usr/bin/env python3
"""Knowledge-base tool for reverse engineering Apple II programs.

This script is general: it works for any game or program on a 16-sector
DOS 3.3 disk image (143360 bytes). It records facts about the images in
tab-separated files under a knowledge-base directory (see the layout in
docs/decompiling/reverse-engineering.md). Parent plan:
docs/plans/2026-12-14-eos-understanding-plan.md (P0).

Subcommands:
  init   create a knowledge base from .dsk images
  check  verify the images against an existing knowledge base
"""

import argparse
import hashlib
import os
import re
import sys

DSK_SIZE = 143360
TRACKS = 35
SECTORS_PER_TRACK = 16
SECTOR_SIZE = 256
DISK_FORMAT = 'dsk-dos33'

# DOS 3.3 logical sector -> physical sector (same table as
# dos33_logical_to_phys in lib/a2io/disk2_tables.h).
DOS33_LOGICAL_TO_PHYS = [0x0, 0xD, 0xB, 0x9, 0x7, 0x5, 0x3, 0x1,
                         0xE, 0xC, 0xA, 0x8, 0x6, 0x4, 0x2, 0xF]

DISKS_HEADER = ['disk', 'file', 'bytes', 'sha256', 'format']
SECTORS_HEADER = ['disk', 'track', 'sector', 'phys', 'offset', 'hash', 'fill',
                  'class', 'overlay', 'confidence', 'evidence']
# Files that init creates with only their header line (section 3.3).
HEADER_ONLY_FILES = {
    'recordings.tsv': ['recording', 'keys', 'frames', 'disk1', 'disk1_alt', 'disk2',
                       'disk2_alt', 'extra_args', 'notes'],
    'loads.tsv': ['recording', 'frame', 'cycle', 'group', 'disk', 'track', 'sector',
                  'ram_lo', 'ram_hi', 'bank', 'evidence'],
    'overlays.tsv': ['overlay', 'content_hash', 'ram_lo', 'ram_hi', 'bank',
                     'source_sectors', 'evidence'],
    'labels.tsv': ['key', 'kind', 'name', 'confidence', 'evidence', 'comment'],
    'vars.tsv': ['addr', 'width', 'name', 'meaning', 'confidence', 'evidence'],
    'structs.tsv': ['struct', 'field', 'offset', 'width', 'type', 'scale', 'meaning',
                    'confidence', 'evidence'],
    'tables.tsv': ['table', 'struct', 'disk', 'track', 'sector', 'offset', 'stride',
                   'count', 'ram', 'confidence', 'evidence'],
    'ops.tsv': ['op', 'count', 'len_min', 'len_max', 'lens', 'flow', 'class', 'routine',
                'name', 'confidence', 'evidence', 'comment'],
}

# P2 files (section 3 of the P2 plan). init does not create them; the tools that
# write them create them on first use.
IMAGES_HEADER = ['image', 'main_hash', 'lc_hash', 'kind', 'first_recording', 'first_frame',
                 'seen']
ACCESS_HEADER = ['disk', 'track', 'sector', 'start', 'end', 'flags', 'evidence']
CLAIMS_HEADER = ['disk', 'track', 'sector', 'start', 'end', 'kind', 'evidence']
KEYS_HEADER = ['disk', 'track', 'sector', 'offset', 'keys', 'evidence']

ID_RE = re.compile(r'[A-Za-z0-9_-]+')


def die(message, status):
    print(message, file=sys.stderr)
    sys.exit(status)


def parse_disk_args(args):
    """Return [(id, path)] for ID=PATH arguments; exit 2 on bad input."""
    disks = []
    seen = set()
    for arg in args:
        if '=' not in arg:
            die(f'error: expected ID=PATH, got {arg!r}', 2)
        disk_id, path = arg.split('=', 1)
        if not ID_RE.fullmatch(disk_id):
            die(f'error: bad disk id {disk_id!r} (use letters, digits, _ and -)', 2)
        if disk_id in seen:
            die(f'error: disk id {disk_id!r} given more than once', 2)
        seen.add(disk_id)
        disks.append((disk_id, path))
    return disks


def read_dsk(path):
    """Return the bytes of a .dsk image; exit 1 if it is not one."""
    try:
        size = os.path.getsize(path)
    except OSError:
        size = None
    if size != DSK_SIZE:
        die(f'error: {path}: not a {DSK_SIZE}-byte .dsk image', 1)
    with open(path, 'rb') as f:
        return f.read()


def sector_rows(disk_id, data):
    """Return the sectors.tsv rows (section 3.2) for one disk image."""
    rows = []
    for track in range(TRACKS):
        for sector in range(SECTORS_PER_TRACK):
            offset = (track * SECTORS_PER_TRACK + sector) * SECTOR_SIZE
            chunk = data[offset:offset + SECTOR_SIZE]
            phys = DOS33_LOGICAL_TO_PHYS[sector]
            digest = hashlib.sha256(chunk).hexdigest()[:16]
            if chunk == bytes([chunk[0]]) * SECTOR_SIZE:
                fill = f'{chunk[0]:02X}'
            else:
                fill = '-'
            rows.append([disk_id, f'{track:02X}', f'{sector:02X}', f'{phys:02X}',
                         f'{offset:05X}', digest, fill, 'unread', '-', '-', '-'])
    return rows


def write_tsv(path, header, rows):
    """Write header and rows as TSV, through NAME.tmp and os.replace."""
    tmp = path + '.tmp'
    with open(tmp, 'w', encoding='utf-8', newline='\n') as f:
        for row in [header] + rows:
            for value in row:
                if '\t' in value or '\n' in value:
                    raise ValueError(f'tab or newline in TSV value: {value!r}')
            f.write('\t'.join(row) + '\n')
    os.replace(tmp, path)


def read_tsv(path):
    """Return (header, rows) for a TSV file. Lines starting with # are skipped."""
    with open(path, encoding='utf-8') as f:
        text = f.read()
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    if not lines:
        return [], []
    header = lines[0].split('\t')
    rows = [line.split('\t') for line in lines[1:] if line and not line.startswith('#')]
    return header, rows


def cmd_init(args):
    disks = parse_disk_args(args.disks)
    images = [(disk_id, path, read_dsk(path)) for disk_id, path in disks]

    for name in ('disks.tsv', 'sectors.tsv'):
        existing = os.path.join(args.kb, name)
        if os.path.exists(existing):
            die(f'error: {existing} exists; refusing to overwrite', 1)

    os.makedirs(args.kb, exist_ok=True)

    disk_rows = []
    sector_all = []
    for disk_id, path, data in images:
        disk_rows.append([disk_id, os.path.basename(path), str(len(data)),
                          hashlib.sha256(data).hexdigest(), DISK_FORMAT])
        sector_all.extend(sector_rows(disk_id, data))

    write_tsv(os.path.join(args.kb, 'disks.tsv'), DISKS_HEADER, disk_rows)
    write_tsv(os.path.join(args.kb, 'sectors.tsv'), SECTORS_HEADER, sector_all)
    for name, header in HEADER_ONLY_FILES.items():
        path = os.path.join(args.kb, name)
        if not os.path.exists(path):
            write_tsv(path, header, [])

    print(f'kb init: {len(images)} disks, {len(sector_all)} sectors -> {args.kb}')
    return 0


def read_table_or_empty(path, header):
    """Return the data rows of a P2 TSV, or [] if it does not exist.

    Exit 2 if the header is not `header`; exit 1 if the file has a # line,
    because rewriting it would drop that line.
    """
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#'):
                die(f'error: {path}: has a line that starts with #; refusing to rewrite it', 1)
    head, rows = read_tsv(path)
    if head != header:
        die(f'error: {path}: header is not the one in section 3 of the P2 plan', 2)
    for row in rows:
        if len(row) != len(header):
            die(f'error: {path}: malformed row {row!r}', 2)
    return rows


def read_file_or_none(path):
    try:
        with open(path, 'rb') as f:
            return f.read()
    except OSError:
        return None


def cmd_check(args):
    """Verify the images named on the command line against the knowledge base.

    Only the columns that come from the images are compared (disks.tsv
    file, bytes and sha256; sectors.tsv phys, offset, hash and fill). The
    class, overlay, confidence and evidence columns are left alone: later
    phases change them. Writes nothing.
    """
    disks_path = os.path.join(args.kb, 'disks.tsv')
    sectors_path = os.path.join(args.kb, 'sectors.tsv')
    for path in (disks_path, sectors_path):
        if not os.path.exists(path):
            die(f'error: {path}: missing', 2)
    disk_header, disk_rows = read_tsv(disks_path)
    sector_header, sector_rows_known = read_tsv(sectors_path)
    if disk_header != DISKS_HEADER:
        die(f'error: {disks_path}: header is not the one in section 3.1', 2)
    if sector_header != SECTORS_HEADER:
        die(f'error: {sectors_path}: header is not the one in section 3.2', 2)
    for row in disk_rows:
        if len(row) != len(DISKS_HEADER):
            die(f'error: {disks_path}: malformed row {row!r}', 2)
    for row in sector_rows_known:
        if len(row) != len(SECTORS_HEADER):
            die(f'error: {sectors_path}: malformed row {row!r}', 2)

    given = dict(parse_disk_args(args.disks))
    known_ids = [row[0] for row in disk_rows]
    missing = [disk_id for disk_id in known_ids if disk_id not in given]
    unknown = [disk_id for disk_id in given if disk_id not in known_ids]
    if missing:
        die(f'error: no ID=PATH given for: {" ".join(missing)}', 2)
    if unknown:
        die(f'error: ID not in {disks_path}: {" ".join(unknown)}', 2)

    col = {name: SECTORS_HEADER.index(name) for name in ('phys', 'offset', 'hash', 'fill')}
    failures = 0
    for disk_id, file_name, nbytes, sha, _fmt in disk_rows:
        path = given[disk_id]
        before = failures
        data = read_file_or_none(path)
        if data is None:
            print(f'MISMATCH {disk_id} {path}: file not found')
            failures += 1
            continue
        diffs = []
        if str(len(data)) != nbytes:
            diffs.append(f'size {len(data)}, expected {nbytes}')
        if hashlib.sha256(data).hexdigest() != sha:
            diffs.append('sha256 differs')
        if diffs:
            print(f'MISMATCH {disk_id} {path}: ' + '; '.join(diffs))
            failures += 1
            continue

        expected = {(row[1], row[2]): row for row in sector_rows(disk_id, data)}
        actual = [row for row in sector_rows_known if row[0] == disk_id]
        if len(actual) != TRACKS * SECTORS_PER_TRACK:
            print(f'MISMATCH {disk_id}: {len(actual)} rows, expected '
                  f'{TRACKS * SECTORS_PER_TRACK}')
            failures += 1

        seen = set()
        for row in actual:
            key = (row[1], row[2])
            tag = f'{disk_id} T{row[1]} S{row[2]}'
            if key in seen:
                print(f'MISMATCH {tag}: duplicate row')
                failures += 1
                continue
            seen.add(key)
            exp = expected.get(key)
            if exp is None:
                print(f'MISMATCH {tag}: no such sector')
                failures += 1
                continue
            for name, index in col.items():
                if row[index] != exp[index]:
                    print(f'MISMATCH {tag}: {name}')
                    failures += 1
        for key in expected:
            if key not in seen:
                print(f'MISMATCH {disk_id} T{key[0]} S{key[1]}: row missing')
                failures += 1

        if failures == before:
            print(f'OK {disk_id} {file_name}')

    return 0 if failures == 0 else 1


def build_parser():
    parser = argparse.ArgumentParser(
        description='Create and verify a knowledge base for an Apple II disk image set.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_init = sub.add_parser('init', help='create a knowledge base from .dsk images')
    p_init.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_init.add_argument('disks', nargs='+', metavar='ID=PATH', help='disk id and image path')
    p_init.set_defaults(func=cmd_init)

    p_check = sub.add_parser('check', help='verify .dsk images against a knowledge base')
    p_check.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_check.add_argument('disks', nargs='+', metavar='ID=PATH', help='disk id and image path')
    p_check.set_defaults(func=cmd_check)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
