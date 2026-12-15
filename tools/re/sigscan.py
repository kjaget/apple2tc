#!/usr/bin/env python3
"""Apple II signature tables: find the byte patterns the Apple II itself uses.

The signatures are general facts about the machine, built into this tool:
hi-res and text line address tables, divide and modulo by 7, the 7-bit masks,
the 6-and-2 disk nibble tables and the powers of ten. A sequence signature
matches a maximal run of bytes equal to consecutive entries of its sequence,
of at least a minimum length. The read-table signature (nib62-read) matches a
106-byte window whose bytes at the write-table positions give the read values.

Two subcommands:

  disks  scan disk images (ID=IMAGE, checked against the knowledge base) and
         write sigs.tsv rows
  image  scan the four regions of one memory image (PREFIX.ram and PREFIX.lc)

Standard library only.
"""

import argparse
import sys

import kb
import loadmap
import provenance

# The 6-and-2 write table: 64 disk nibbles, indexed by the 6-bit value.
NIB62_WRITE = bytes.fromhex(
    '96 97 9A 9B 9D 9E 9F A6 A7 AB AC AD AE AF B2 B3 B4 B5 B6 B7 B9 BA BB BC BD BE BF '
    'CB CD CE CF D3 D6 D7 D9 DA DB DC DD DE DF E5 E6 E7 E9 EA EB EC ED EE EF F2 F3 F4 '
    'F5 F6 F7 F9 FA FB FC FD FE FF')
# The read table is indexed by (nibble - $96) and covers $96-$FF.
READ_BASE = 0x96
WINDOW = 0x100 - READ_BASE
# A sequence needle is at most this long (the shorter of this and the minimum run).
NEEDLE_MAX = 8
# Columns of image output and of sigs.tsv.
IMAGE_HEADER = ['sig', 'region', 'addr', 'length', 'detail']
SIGS_HEADER = ['sig', 'disk', 'track', 'sector', 'offset', 'length', 'detail']
# CPU address of offset 0 in each image region (provenance.read_regions).
REGION_BASE = {'main': 0x0000, 'lc1': 0xD000, 'lc2': 0xD000, 'hi': 0xE000}
SECTOR_BYTES = kb.SECTORS_PER_TRACK * kb.SECTOR_SIZE


def hr(y, base):
    """Address of hi-res line y (0-191) on the page at base."""
    return base + (y & 7) * 0x400 + ((y >> 3) & 7) * 0x80 + (y >> 6) * 0x28


def tr(r):
    """Address of text line r (0-23) on page 1."""
    return 0x400 + (r & 7) * 0x80 + (r >> 3) * 0x28


def sequence_table():
    """Return [(name, seq, minrun, prefix, fixed)] for the sequence signatures.

    prefix is the letter of a range detail (y, r or x: the entries matched);
    when it is None, fixed is the detail text.
    """
    table = []
    for name, base in (('hgr-hi-p1', 0x2000), ('hgr-hi-p2', 0x4000), ('hgr-hi-rel', 0x0000)):
        table.append((name, bytes(hr(y, base) >> 8 for y in range(192)), 32, 'y', None))
    table.append(('hgr-lo', bytes(hr(y, 0x2000) & 0xFF for y in range(192)), 32, 'y', None))
    table.append(('text-hi', bytes(tr(r) >> 8 for r in range(24)), 16, 'r', None))
    table.append(('text-lo', bytes(tr(r) & 0xFF for r in range(24)), 16, 'r', None))
    table.append(('div7', bytes(x // 7 for x in range(256)), 32, 'x', None))
    table.append(('mod7', bytes(x % 7 for x in range(256)), 32, 'x', None))
    table.append(('div7x2', bytes((2 * x) // 7 for x in range(256)), 32, 'x', None))
    table.append(('mask7', bytes([0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40]), 7, None, '-'))
    table.append(('mask7-inv', bytes([0x7E, 0x7D, 0x7B, 0x77, 0x6F, 0x5F, 0x3F]), 7, None, '-'))
    table.append(('mask7-hi', bytes([0x81, 0x82, 0x84, 0x88, 0x90, 0xA0, 0xC0]), 7, None, '-'))
    table.append(('nib62-write', NIB62_WRITE, 32, None, '-'))
    words = [1, 10, 100, 1000, 10000]
    for order, label in ((words, 'asc'), (words[::-1], 'desc')):
        table.append(('pow10-le', b''.join(w.to_bytes(2, 'little') for w in order), 10, None,
                      label))
        table.append(('pow10-be', b''.join(w.to_bytes(2, 'big') for w in order), 10, None,
                      label))
    # Low bytes of the five words, then their high bytes; each part ascending or descending.
    for lo_order, lo_label in ((words, 'asc'), (words[::-1], 'desc')):
        for hi_order, hi_label in ((words, 'asc'), (words[::-1], 'desc')):
            seq = bytes([w & 0xFF for w in lo_order] + [w >> 8 for w in hi_order])
            if lo_label == hi_label:
                label = lo_label
            else:
                label = f'lo-{lo_label},hi-{hi_label}'
            table.append(('pow10-split', seq, 10, None, label))
    return table


def sequence_runs(data, seq, minrun):
    """Return [(start, length, j0)] for the maximal runs of data that match seq.

    A run is a stretch of data equal to seq[j0:j0+length], extended as far as
    both data and seq agree, and at least minrun long. Needles of
    min(8, minrun) bytes are searched for at every position of seq; a hit is
    extended only at its left-most start, so each run is found once. j0 is the
    smallest index at which the run's bytes occur in seq (seq may repeat). A run
    lying inside a longer run is dropped.
    """
    size = len(seq)
    needle_len = min(NEEDLE_MAX, minrun)
    spans = set()
    for j in range(size - needle_len + 1):
        needle = seq[j:j + needle_len]
        p = data.find(needle)
        while p != -1:
            # Not a left-most start if the byte before the hit also matches the one before j.
            if not (j > 0 and p > 0 and data[p - 1] == seq[j - 1]):
                n = needle_len
                while j + n < size and p + n < len(data) and data[p + n] == seq[j + n]:
                    n += 1
                if n >= minrun:
                    spans.add((p, n))
            p = data.find(needle, p + 1)
    runs = []
    for start, n in sorted(spans):
        content = data[start:start + n]
        j0 = next(j for j in range(size - n + 1) if seq[j:j + n] == content)
        runs.append((start, n, j0))
    return [run for run in runs
            if not any(other[0] <= run[0] and run[0] + run[1] <= other[0] + other[1]
                       and other[:2] != run[:2] for other in runs)]


def window_starts(data, write, scale):
    """Start offsets of the 106-byte read windows in data (the nib62-read signature).

    The window has w[v - $96] = i * scale for each entry i of the write table v.
    Every one of the 64 positions must match; the other bytes are ignored.
    """
    pairs = [(v - READ_BASE, i * scale) for i, v in enumerate(write)]
    return [s for s in range(len(data) - WINDOW + 1)
            if all(data[s + off] == val for off, val in pairs)]


def find_all(data):
    """Return [(sig, start, length, detail)] for every signature found in data."""
    found = []
    for name, seq, minrun, prefix, fixed in sequence_table():
        for start, length, j0 in sequence_runs(data, seq, minrun):
            if prefix is None:
                detail = fixed
            else:
                detail = f'{prefix}={j0:02X}-{j0 + length - 1:02X}'
            found.append((name, start, length, detail))
    for name, scale in (('nib62-read', 1), ('nib62-read-x4', 4)):
        for start in window_starts(data, NIB62_WRITE, scale):
            found.append((name, start, WINDOW, '-'))
    return found


def emit(header, rows, out):
    """Print header and rows as TSV, or write them to the file out (kb.write_tsv)."""
    if out is not None:
        kb.write_tsv(out, header, rows)
        return
    print('\t'.join(header))
    for row in rows:
        print('\t'.join(row))


def cmd_disks(args):
    disk_rows = loadmap.read_disks(args.kb)
    images = loadmap.read_images(args.kb, disk_rows, args.disks)
    found = []
    for index, row in enumerate(disk_rows):
        disk_id = row[0]
        for name, start, length, detail in find_all(images[disk_id]):
            track, rest = divmod(start, SECTOR_BYTES)
            sector, offset = divmod(rest, kb.SECTOR_SIZE)
            line = [name, disk_id, f'{track:02X}', f'{sector:02X}', f'{offset:02X}',
                    str(length), detail]
            found.append((index, track, sector, offset, name, line))
    found.sort()
    emit(SIGS_HEADER, [item[5] for item in found], args.out)
    return 0


def cmd_image(args):
    regions = provenance.read_regions(args.image)
    found = []
    for region in provenance.REGION_ORDER:
        for name, start, length, detail in find_all(regions[region]):
            addr = REGION_BASE[region] + start
            order = provenance.REGION_ORDER.index(region)
            line = [name, region, f'{addr:04X}', str(length), detail]
            found.append((order, addr, name, line))
    found.sort()
    emit(IMAGE_HEADER, [item[3] for item in found], None)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Find Apple II signature tables in disk images and memory images.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_disks = sub.add_parser('disks', help='scan disk images and write sigs.tsv rows')
    p_disks.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_disks.add_argument('--out', metavar='FILE', help='write the rows to FILE, not stdout')
    p_disks.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    p_disks.set_defaults(func=cmd_disks)

    p_image = sub.add_parser('image', help='scan the regions of one memory image')
    p_image.add_argument('--image', required=True, metavar='PREFIX',
                         help='image prefix: PREFIX.ram and PREFIX.lc (for example WORK/<id>)')
    p_image.set_defaults(func=cmd_image)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
