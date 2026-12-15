#!/usr/bin/env python3
"""Records: read a table of fixed-size records and show what its columns hold.

A table is stride * count bytes: count records of stride bytes each. The bytes
come from a disk image, starting at a disk coordinate (disk:track:sector:offset,
read through the logical sectors and tracks that follow), or from a RAM
snapshot, starting at an address.

  records.py show --kb DIR --at disk:track:sector:offset DISKID=IMAGE ... --stride N --count M
  records.py show --image PREFIX --addr HHHH --stride N --count M

Without --struct, show prints each record as hex (record number from 0, its
location, the bytes), then a column profile with one row per offset: the byte
statistics over the records, the 16-bit statistics of the pair at the offset
and the next byte (big and little endian), whether every record has a Pascal
string at the offset, and the first values. With --struct NAME it prints one
row per record instead, with the fields of NAME from DIR/structs.tsv (or
--structs FILE) decoded by their type and divided by their scale.

Disk images are checked against DIR/disks.tsv first, as loadmap.py locate does.
General: it works for any table in any knowledge base made by kb.py. The
layouts are described in section 3.3 and 3.4 of the P3 plan. Standard library only.
"""

import argparse
import collections
import os
import sys

import kb
import loadmap

STRIDE_MAX = 256
TRACK_BYTES = kb.SECTORS_PER_TRACK * kb.SECTOR_SIZE
RAM_SIZE = 0x10000
STRUCT_HEADER = ['struct', 'field', 'offset', 'width', 'type', 'scale', 'meaning',
                 'confidence', 'evidence']
PROFILE_HEADER = ['off', 'u8_min', 'u8_max', 'distinct', 'const', 'be16_min', 'be16_max',
                  'le16_min', 'le16_max', 'pstr', 'sample']
SAMPLE_COUNT = 6
NUMERIC_TYPES = {'u8', 's8', 'u16le', 's16le', 'u16be', 's16be'}
NUMERIC_WIDTHS = {'u8': 1, 's8': 1, 'u16le': 2, 's16le': 2, 'u16be': 2, 's16be': 2}
RAW_TYPES = {'pstr', 'bytes', 'bits'}
# scale value -> decimal places in the output
SCALE_DIGITS = {'10': 1, '100': 2}

Field = collections.namedtuple('Field', 'name offset width type digits')


def parse_hex(text, what, limit):
    """Return the hex number text, which must be below limit; exit 2 otherwise."""
    try:
        value = int(text, 16)
    except ValueError:
        kb.die(f'error: {what} {text!r} is not a hex number', 2)
    if not 0 <= value < limit:
        kb.die(f'error: {what} {text} is out of range', 2)
    return value


def parse_coord(text):
    """Return (disk id, byte position on the disk) for disk:track:sector:offset."""
    parts = text.split(':')
    if len(parts) != 4 or not kb.ID_RE.fullmatch(parts[0]):
        kb.die(f'error: --at expects disk:track:sector:offset, got {text!r}', 2)
    disk_id = parts[0]
    track = parse_hex(parts[1], 'track', kb.TRACKS)
    sector = parse_hex(parts[2], 'sector', kb.SECTORS_PER_TRACK)
    offset = parse_hex(parts[3], 'offset', kb.SECTOR_SIZE)
    return disk_id, track * TRACK_BYTES + sector * kb.SECTOR_SIZE + offset


def read_records(args):
    """Return (labels, records): the location text and the bytes of each record."""
    length = args.stride * args.count
    if args.at is not None:
        if args.kb is None:
            kb.die('error: --at needs --kb', 2)
        disk_id, start = parse_coord(args.at)
        disk_rows = loadmap.read_disks(args.kb)
        images = loadmap.read_images(args.kb, disk_rows, args.disks)
        if disk_id not in images:
            kb.die(f'error: {disk_id}: not a disk id in '
                   f'{os.path.join(args.kb, "disks.tsv")}', 2)
        data = images[disk_id]
        if start + length > len(data):
            kb.die(f'error: the {length} bytes from {args.at} run past the end of the disk', 2)
        labels = []
        for number in range(args.count):
            track, rest = divmod(start + number * args.stride, TRACK_BYTES)
            sector, offset = divmod(rest, kb.SECTOR_SIZE)
            labels.append(f'{disk_id}:{track:02X}:{sector:02X}:{offset:02X}')
    else:
        if args.disks:
            kb.die('error: disk images are not used with --image', 2)
        if args.addr is None:
            kb.die('error: --image needs --addr', 2)
        ram = kb.read_file_or_none(args.image + '.ram')
        if ram is None or len(ram) != RAM_SIZE:
            kb.die(f'error: {args.image}.ram is not a {RAM_SIZE}-byte snapshot', 2)
        data = ram
        start = parse_hex(args.addr, 'addr', RAM_SIZE)
        if start + length > RAM_SIZE:
            kb.die(f'error: the {length} bytes from {args.addr} run past the end of memory', 2)
        labels = [f'{start + number * args.stride:04X}' for number in range(args.count)]
    records = [data[start + number * args.stride:start + (number + 1) * args.stride]
               for number in range(args.count)]
    return labels, records


def is_pstr(record, offset, stride):
    """True if offset holds a length n that fits the record, followed by n printable bytes."""
    n = record[offset]
    if n > stride - offset - 1:
        return False
    return all(0x20 <= c <= 0x7E for c in record[offset + 1:offset + 1 + n])


def profile(records, stride):
    """Return the column profile rows (one per offset, as PROFILE_HEADER)."""
    rows = []
    for offset in range(stride):
        column = [record[offset] for record in records]
        distinct = len(set(column))
        if offset + 1 < stride:
            be = [(record[offset] << 8) | record[offset + 1] for record in records]
            le = [(record[offset + 1] << 8) | record[offset] for record in records]
            be16 = [f'{min(be):04X}', f'{max(be):04X}']
            le16 = [f'{min(le):04X}', f'{max(le):04X}']
        else:
            be16 = ['-', '-']
            le16 = ['-', '-']
        pstr = all(is_pstr(record, offset, stride) for record in records)
        rows.append([f'{offset:02X}', f'{min(column):02X}', f'{max(column):02X}',
                     str(distinct), 'yes' if distinct == 1 else 'no']
                    + be16 + le16
                    + ['yes' if pstr else 'no',
                       ','.join(f'{value:02X}' for value in column[:SAMPLE_COUNT])])
    return rows


def read_fields(path, name, stride):
    """Return the fields of struct NAME in a structs.tsv file, in file order."""
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    header, rows = kb.read_tsv(path)
    if header != STRUCT_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.3', 2)
    fields = []
    for row in rows:
        if len(row) != len(STRUCT_HEADER):
            kb.die(f'error: {path}: malformed row {row!r}', 2)
        struct, field, offset_text, width_text, typ, scale = row[:6]
        if struct != name:
            continue
        offset = parse_hex(offset_text, f'{name}.{field} offset', STRIDE_MAX)
        if not width_text.isdigit() or int(width_text) < 1:
            kb.die(f'error: {path}: {name}.{field} width {width_text!r} is not a size', 2)
        width = int(width_text)
        if typ in NUMERIC_TYPES:
            if width != NUMERIC_WIDTHS[typ]:
                kb.die(f'error: {path}: {name}.{field} type {typ} needs width '
                       f'{NUMERIC_WIDTHS[typ]}', 2)
            if scale == '-':
                digits = None
            elif scale in SCALE_DIGITS:
                digits = SCALE_DIGITS[scale]
            else:
                kb.die(f'error: {path}: {name}.{field} scale {scale!r} is not -, 10 or 100', 2)
        elif typ in RAW_TYPES:
            if scale != '-':
                kb.die(f'error: {path}: {name}.{field} type {typ} takes no scale', 2)
            digits = None
        else:
            kb.die(f'error: {path}: {name}.{field} type {typ!r} is not known', 2)
        if offset + width > stride:
            kb.die(f'error: {name}.{field} ends past the record ({stride} bytes)', 2)
        fields.append(Field(field, offset, width, typ, digits))
    if not fields:
        kb.die(f'error: {path}: no fields for struct {name}', 2)
    return fields


def scaled(value, digits):
    """Return value / 10**digits as text with exactly digits decimal places."""
    sign = '-' if value < 0 else ''
    whole, fraction = divmod(abs(value), 10 ** digits)
    return f'{sign}{whole}.{fraction:0{digits}d}'


def escape(chunk):
    """Text for bytes as in strings.tsv (section 3.1): backslash doubled, others as \\xNN."""
    out = []
    for c in chunk:
        if c == 0x5C:
            out.append('\\\\')
        elif 0x20 <= c <= 0x7E:
            out.append(chr(c))
        else:
            out.append(f'\\x{c:02X}')
    return ''.join(out)


def decode(field, record):
    """Return the printed value of one field of a record."""
    raw = record[field.offset:field.offset + field.width]
    if field.type in NUMERIC_TYPES:
        order = 'big' if field.type.endswith('be') else 'little'
        value = int.from_bytes(raw, order, signed=field.type.startswith('s'))
        if field.digits is None:
            return str(value)
        return scaled(value, field.digits)
    if field.type == 'pstr':
        n = raw[0]
        if n > field.width - 1:
            return '?'
        return escape(raw[1:1 + n])
    if field.type == 'bytes':
        return raw.hex().upper()
    return format(int.from_bytes(raw, 'big'), f'0{8 * field.width}b')


def cmd_show(args):
    if not 1 <= args.stride <= STRIDE_MAX:
        kb.die(f'error: --stride must be 1 to {STRIDE_MAX}', 2)
    if args.count < 1:
        kb.die('error: --count must be at least 1', 2)
    if args.structs is not None and args.struct is None:
        kb.die('error: --structs needs --struct', 2)

    labels, records = read_records(args)
    if args.struct is None:
        for number, (label, record) in enumerate(zip(labels, records)):
            print(f'{number}\t{label}\t{record.hex().upper()}')
        print('\t'.join(PROFILE_HEADER))
        for row in profile(records, args.stride):
            print('\t'.join(row))
        return 0

    if args.structs is not None:
        path = args.structs
    elif args.kb is not None:
        path = os.path.join(args.kb, 'structs.tsv')
    else:
        kb.die('error: --struct needs --kb or --structs', 2)
    fields = read_fields(path, args.struct, args.stride)
    print('\t'.join(field.name for field in fields))
    for record in records:
        print('\t'.join(decode(field, record) for field in fields))
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Show the records of a table on a disk or in a RAM snapshot.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_show = sub.add_parser('show', help='print the records and a column profile')
    source = p_show.add_mutually_exclusive_group(required=True)
    source.add_argument('--at', metavar='DISK:TRACK:SECTOR:OFFSET',
                        help='disk coordinate of the first record (needs --kb)')
    source.add_argument('--image', metavar='PREFIX',
                        help='snapshot prefix: PREFIX.ram is read (needs --addr)')
    p_show.add_argument('--addr', metavar='HHHH', help='address of the first record (with --image)')
    p_show.add_argument('--kb', metavar='DIR', help='knowledge-base directory')
    p_show.add_argument('--stride', type=int, required=True, metavar='N',
                        help='bytes per record')
    p_show.add_argument('--count', type=int, required=True, metavar='M',
                        help='number of records')
    p_show.add_argument('--struct', metavar='NAME',
                        help='print one row per record with the fields of this struct')
    p_show.add_argument('--structs', metavar='FILE',
                        help='structs file (default DIR/structs.tsv)')
    p_show.add_argument('disks', nargs='*', metavar='ID=IMAGE',
                        help='disk id and image path (with --at)')
    p_show.set_defaults(func=cmd_show)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
