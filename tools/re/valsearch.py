#!/usr/bin/env python3
"""Search for known values in many encodings, in disk images or a memory snapshot.

Numbers in a program's tables and records are often stored in a form the
disassembly does not show: big-endian, BCD, signed, split into a low-byte and a
high-byte table, and scaled (a manual's 60.0 may be stored as 600). Given a few
values known to be in the data, this tool lists where they sit, in each
encoding and scale, with the stride between the first two values:

    valsearch.py --kb DIR DISKID=IMAGE ... --values V1,V2,... [options]
    valsearch.py --image PREFIX --values V1,V2,... [options]

--kb mode checks the images against the knowledge base first (as loadmap.py
locate does) and searches each disk image as one byte array. --image mode reads
the snapshot PREFIX.ram and PREFIX.lc (provenance.py) and searches each of its
four regions on its own.

Output is TSV with the columns enc, scale, place, stride, matched. A place is a
disk coordinate (disk:track:sector:offset, two hex digits each) or
region:offset. At most 200 rows are printed; the rest are counted on stderr.
General: works on any image or snapshot. Standard library only.
"""

import argparse
import bisect
import sys

import kb
import loadmap
import provenance

ENCODINGS = ('u8', 's8', 'le16', 'be16', 'bcd', 'split')
DEFAULT_SCALES = '1,10,100'
MAX_ROWS = 200
TRACK_BYTES = kb.SECTORS_PER_TRACK * kb.SECTOR_SIZE


def encode(enc, value):
    """The bytes of value in encoding enc, or None if it cannot be encoded."""
    if enc == 'u8':
        return bytes([value]) if 0 <= value <= 255 else None
    if enc == 's8':
        return bytes([value & 0xFF]) if -128 <= value <= 127 else None
    if enc in ('le16', 'be16'):
        if not -32768 <= value <= 65535:
            return None
        order = 'little' if enc == 'le16' else 'big'
        return (value & 0xFFFF).to_bytes(2, order)
    if enc == 'bcd':
        if 0 <= value <= 99:
            return bytes.fromhex(f'{value:02d}')
        if 100 <= value <= 9999:
            return bytes.fromhex(f'{value:04d}')
        return None
    raise ValueError(enc)


def split_bytes(value):
    """(low, high) byte of value for a split table, or None if it is not 0..65535."""
    if 0 <= value <= 65535:
        return bytes([value & 0xFF]), bytes([value >> 8])
    return None


def positions(data, needle):
    """Ascending offsets where needle occurs in data, overlaps included."""
    found = []
    pos = data.find(needle)
    while pos >= 0:
        found.append(pos)
        pos = data.find(needle, pos + 1)
    return found


def search_run(data, encoded, max_stride, min_match):
    """(offset, stride, matched) for each run of values in one array.

    encoded holds the bytes of each value in order. The first value is at p1
    and the second at p2 = p1 + stride, with p1 + width(V1) <= p2 <= p1 +
    max_stride; value k (0-based) is then looked for at p1 + k * stride. A hit
    needs at least min_match values matched, the first two among them.
    """
    first, second = encoded[0], encoded[1]
    starts = positions(data, second)
    hits = []
    for p1 in positions(data, first):
        lo = bisect.bisect_left(starts, p1 + len(first))
        hi = bisect.bisect_right(starts, p1 + max_stride)
        for p2 in starts[lo:hi]:
            stride = p2 - p1
            matched = 0
            for k, need in enumerate(encoded):
                at = p1 + k * stride
                if data[at:at + len(need)] == need:
                    matched += 1
            if matched >= min_match:
                hits.append((p1, stride, matched))
    return hits


def search_split(data, pairs, max_stride, min_match):
    """(offset, stride, matched) for split tables in one array.

    pairs holds (low, high) bytes per value. The low bytes of the values are at
    p, p+1, ... and the high bytes at q, q+1, ..., with 1 <= |q - p| <= max_stride.
    The stride reported is q - p; the second value must match.
    """
    lows = [low for low, _high in pairs]
    highs = [high for _low, high in pairs]
    high_starts = positions(data, highs[0])
    hits = []
    for p in positions(data, lows[0]):
        lo = bisect.bisect_left(high_starts, p - max_stride)
        hi = bisect.bisect_right(high_starts, p + max_stride)
        for q in high_starts[lo:hi]:
            stride = q - p
            if stride == 0:
                continue
            matched = 0
            second = False
            for k in range(len(pairs)):
                ok = (data[p + k:p + k + 1] == lows[k]
                      and data[q + k:q + k + 1] == highs[k])
                if ok:
                    matched += 1
                    second = second or k == 1
            if second and matched >= min_match:
                hits.append((p, stride, matched))
    return hits


def scan(arrays, values, encs, scales, max_stride, min_match):
    """Rows (enc, scale, place, stride, matched) over arrays of (data, place_fn)."""
    rows = []
    for enc in encs:
        for scale in scales:
            scaled = [value * scale for value in values]
            if enc == 'split':
                pairs = [split_bytes(value) for value in scaled]
                if None in pairs:
                    continue
            else:
                encoded = [encode(enc, value) for value in scaled]
                if None in encoded:
                    continue
            for data, place in arrays:
                if enc == 'split':
                    found = search_split(data, pairs, max_stride, min_match)
                else:
                    found = search_run(data, encoded, max_stride, min_match)
                for offset, stride, matched in found:
                    rows.append((enc, scale, place(offset), stride, matched))
    rows.sort(key=lambda row: (row[2], row[0], row[1], row[3]))
    return rows


def disk_place(disk_id, offset):
    """disk:track:sector:offset for a byte offset in a disk image."""
    track, rest = divmod(offset, TRACK_BYTES)
    sector, within = divmod(rest, kb.SECTOR_SIZE)
    return f'{disk_id}:{track:02X}:{sector:02X}:{within:02X}'


def parse_int_list(text, what):
    try:
        return [int(item) for item in text.split(',')]
    except ValueError:
        kb.die(f'error: {what} must be comma-separated integers, got {text!r}', 2)


def cmd_valsearch(args):
    if (args.kb is None) == (args.image is None):
        kb.die('error: give either --kb DIR DISKID=IMAGE ... or --image PREFIX', 2)
    if args.kb is not None and not args.disks:
        kb.die('error: --kb needs at least one DISKID=IMAGE', 2)
    if args.image is not None and args.disks:
        kb.die('error: --image takes no DISKID=IMAGE arguments', 2)

    values = parse_int_list(args.values, '--values')
    if len(values) < 2:
        kb.die('error: --values needs at least two values', 2)
    min_match = len(values) if args.min_match is None else args.min_match
    if not 2 <= min_match <= len(values):
        kb.die(f'error: --min-match must be from 2 to {len(values)}', 2)
    if args.max_stride < 1:
        kb.die('error: --max-stride must be at least 1', 2)

    if args.enc == 'all':
        encs = ENCODINGS
    else:
        encs = tuple(args.enc.split(','))
        for enc in encs:
            if enc not in ENCODINGS:
                kb.die(f'error: unknown encoding {enc!r} (use {", ".join(ENCODINGS)})', 2)
    scales = parse_int_list(args.scale, '--scale')

    if args.kb is not None:
        disk_rows = loadmap.read_disks(args.kb)
        images = loadmap.read_images(args.kb, disk_rows, args.disks)
        arrays = [(images[disk_id], lambda off, d=disk_id: disk_place(d, off))
                  for disk_id, _file, _nbytes, _sha, _fmt in disk_rows]
    else:
        regions = provenance.read_regions(args.image)
        arrays = [(regions[name], lambda off, n=name: f'{n}:{off:04X}')
                  for name in provenance.REGION_ORDER]

    rows = scan(arrays, values, encs, scales, args.max_stride, min_match)
    print('\t'.join(['enc', 'scale', 'place', 'stride', 'matched']))
    for enc, scale, place, stride, matched in rows[:MAX_ROWS]:
        print('\t'.join([enc, str(scale), place, str(stride), str(matched)]))
    if len(rows) > MAX_ROWS:
        print(f'... {len(rows) - MAX_ROWS} more', file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Find known values in disk images or a snapshot, in many encodings.')
    parser.add_argument('--kb', metavar='DIR', help='knowledge-base directory')
    parser.add_argument('--image', metavar='PREFIX',
                        help='snapshot prefix: PREFIX.ram and PREFIX.lc (for example WORK/<id>)')
    parser.add_argument('disks', nargs='*', metavar='DISKID=IMAGE',
                        help='disk id and image path (with --kb)')
    parser.add_argument('--values', required=True, metavar='V1,V2,...',
                        help='known values, decimal, possibly negative (at least two)')
    parser.add_argument('--enc', default='all', metavar='LIST',
                        help='encodings from ' + ', '.join(ENCODINGS) + ' (default all)')
    parser.add_argument('--scale', default=DEFAULT_SCALES, metavar='LIST',
                        help='each value is multiplied by these (default 1,10,100)')
    parser.add_argument('--max-stride', type=int, default=256, metavar='N',
                        help='largest distance between the first two values (default 256)')
    parser.add_argument('--min-match', type=int, default=None, metavar='K',
                        help='values that must match, the first two included (default all)')
    parser.set_defaults(func=cmd_valsearch)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
