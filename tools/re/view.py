#!/usr/bin/env python3
"""Look at bytes of a memory image: as hex, as text, or as a 1-bit bitmap.

    view.py hex  --image WORK/<id> --range LO-HI [--region main|lc1|lc2|hi]
    view.py text --image WORK/<id> --range LO-HI [--region ...]
    view.py png  --image WORK/<id> --range LO-HI --bytes-per-row N --out FILE.png
                 [--region ...] [--scale S]
    view.py hgr  (--image WORK/<id> --addr HHHH | --kb DIR --at disk:track:sector
                 DISKID=IMAGE ...) --out FILE.png [--scale S]

LO and HI are hex offsets inside the region (default region main), inclusive.

hex: 16 bytes a line: the offset, the bytes in hex, then the ASCII form in bars.
text: the range as high-bit ASCII: the high bit cleared, carriage returns
(`$0D`, `$8D`) as line breaks, other non-printable bytes as `.`.
png: the range as a bitmap of N bytes a row, 7 pixels a byte, bit 0 leftmost, bit 7
ignored (the Apple II hi-res layout). A set bit is a white pixel. Written with zlib
and struct only, 8-bit grayscale; each pixel is --scale by --scale (default 2).
hgr: 8,192 bytes as a 280 x 192 one-bit hi-res screen: row y is the 40 bytes at
start + (y & 7)*$400 + ((y >> 3) & 7)*$80 + (y >> 6)*$28, 7 pixels a byte, bit 0
leftmost, bit 7 ignored. --addr is a CPU address in main RAM (the 8,192 bytes must
fit below $C000). With --kb, the bytes are 8,192 bytes of the disk images from the
logical sector given by --at (hex disk:track:sector) on, continuing through tracks;
the images are checked against disks.tsv first, as loadmap.py locate does.

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T10). Standard library only.
"""

import argparse
import struct
import sys
import zlib

import kb
import loadmap
import regions

PIXELS_PER_BYTE = 7
CR_VALUES = (0x0D, 0x8D)


def parse_range(text, region):
    if '-' not in text:
        kb.die(f'error: --range expects LO-HI, got {text!r}', 2)
    lo_text, hi_text = text.split('-', 1)
    try:
        lo, hi = int(lo_text, 16), int(hi_text, 16)
    except ValueError:
        kb.die(f'error: --range expects hex LO-HI, got {text!r}', 2)
    size = regions.SIZES[region]
    if not 0 <= lo <= hi < size:
        kb.die(f'error: range {lo:X}-{hi:X} is outside the {region} region ({size:X} bytes)', 2)
    return lo, hi


def region_bytes(args):
    regions_data, _acc = regions.read_image(args.image)
    return regions_data[args.region]


def ascii_form(chunk):
    return ''.join(chr(b) if 0x20 <= b < 0x7F else '.' for b in chunk)


def cmd_hex(args):
    lo, hi = parse_range(args.range, args.region)
    data = region_bytes(args)
    for start in range(lo, hi + 1, 16):
        chunk = data[start:min(start + 16, hi + 1)]
        hex_part = ' '.join(f'{b:02X}' for b in chunk).ljust(47)
        print(f'{start:04X}  {hex_part}  |{ascii_form(chunk)}|')
    return 0


def cmd_text(args):
    lo, hi = parse_range(args.range, args.region)
    data = region_bytes(args)
    out = []
    for b in data[lo:hi + 1]:
        if b in CR_VALUES:
            out.append('\n')
            continue
        low = b & 0x7F
        out.append(chr(low) if 0x20 <= low < 0x7F else '.')
    print(''.join(out))
    return 0


def bitmap_rows(chunk, bytes_per_row):
    """Rows of pixels (0 or 1) from the bytes: 7 pixels a byte, bit 0 leftmost."""
    width = bytes_per_row * PIXELS_PER_BYTE
    rows = []
    for row_start in range(0, len(chunk), bytes_per_row):
        row_bytes = chunk[row_start:row_start + bytes_per_row]
        row_bytes = row_bytes + bytes(bytes_per_row - len(row_bytes))
        pixels = []
        for b in row_bytes:
            for bit in range(PIXELS_PER_BYTE):
                pixels.append((b >> bit) & 1)
        rows.append(pixels[:width])
    return rows


def write_png(path, rows, scale):
    """A grayscale PNG: white pixels on black, each pixel scale x scale."""
    height = len(rows) * scale
    width = len(rows[0]) * scale if rows else 0

    def chunk(tag, body):
        crc = zlib.crc32(tag + body) & 0xFFFFFFFF
        return struct.pack('>I', len(body)) + tag + body + struct.pack('>I', crc)

    raw = bytearray()
    for row in rows:
        line = bytearray()
        for pixel in row:
            line.extend([255 if pixel else 0] * scale)
        for _ in range(scale):
            raw.append(0)  # filter: none
            raw.extend(line)
    header = struct.pack('>IIBBBBB', width, height, 8, 0, 0, 0, 0)
    data = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) + chunk(
        b'IDAT', zlib.compress(bytes(raw))) + chunk(b'IEND', b'')
    with open(path, 'wb') as f:
        f.write(data)


def cmd_png(args):
    if args.bytes_per_row < 1:
        kb.die('error: --bytes-per-row must be at least 1', 2)
    lo, hi = parse_range(args.range, args.region)
    chunk = region_bytes(args)[lo:hi + 1]
    rows = bitmap_rows(chunk, args.bytes_per_row)
    write_png(args.out, rows, args.scale)
    print(f'view png: {len(rows)} rows of {len(rows[0]) if rows else 0} pixels, '
          f'{len(chunk)} bytes -> {args.out}', file=sys.stderr)
    return 0


HGR_BYTES = 8192
HGR_ROWS = 192
HGR_ROW_BYTES = 40


def hgr_row_offset(y):
    """Offset of screen row y from the start of the 8,192 bytes (the Apple II hi-res layout)."""
    return (y & 7) * 0x400 + ((y >> 3) & 7) * 0x80 + (y >> 6) * 0x28


def hgr_bitmap(chunk):
    """Pixel rows of an 8,192-byte hi-res screen, 280 pixels wide."""
    rows = []
    for y in range(HGR_ROWS):
        start = hgr_row_offset(y)
        rows.append(bitmap_rows(chunk[start:start + HGR_ROW_BYTES], HGR_ROW_BYTES)[0])
    return rows


def hgr_chunk_from_image(args):
    """The 8,192 bytes of an hgr screen: from a memory image (--addr) or disk images (--at)."""
    if args.image is not None:
        if args.addr is None or args.kb is not None or args.at is not None or args.disks:
            kb.die('error: hgr: --image needs --addr and no --kb, --at or disk images', 2)
        if args.addr < 0 or args.addr + HGR_BYTES > 0xC000:
            kb.die('error: hgr: the screen does not fit in main RAM', 2)
        regions_data, _acc = regions.read_image(args.image)
        return regions_data[regions.MAIN][args.addr:args.addr + HGR_BYTES]
    if args.kb is None or args.at is None or not args.disks:
        kb.die('error: hgr: give --image WORK/<id> --addr HHHH, or --kb DIR --at '
               'disk:track:sector DISKID=IMAGE ...', 2)
    parts = args.at.split(':')
    if len(parts) != 3:
        kb.die(f'error: hgr: --at expects disk:track:sector, got {args.at!r}', 2)
    disk_id, track_text, sector_text = parts
    try:
        track, sector = int(track_text, 16), int(sector_text, 16)
    except ValueError:
        kb.die(f'error: hgr: --at track and sector are hex, got {args.at!r}', 2)
    if not (0 <= track < kb.TRACKS and 0 <= sector < kb.SECTORS_PER_TRACK):
        kb.die(f'error: hgr: --at track or sector out of range: {args.at!r}', 2)
    disk_rows = loadmap.read_disks(args.kb)
    if disk_id not in [row[0] for row in disk_rows]:
        kb.die(f'error: hgr: disk {disk_id!r} is not in disks.tsv', 2)
    images = loadmap.read_images(args.kb, disk_rows, args.disks)
    data = images[disk_id]
    start = (track * kb.SECTORS_PER_TRACK + sector) * kb.SECTOR_SIZE
    if start + HGR_BYTES > len(data):
        kb.die(f'error: hgr: 8,192 bytes from {args.at} run past the end of the disk', 2)
    return data[start:start + HGR_BYTES]


def cmd_hgr(args):
    if args.scale < 1:
        kb.die('error: --scale must be at least 1', 2)
    chunk = hgr_chunk_from_image(args)
    rows = hgr_bitmap(chunk)
    write_png(args.out, rows, args.scale)
    print(f'view hgr: {len(rows)} rows of {len(rows[0])} pixels -> {args.out}', file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(description='Look at bytes of a memory image.')
    sub = parser.add_subparsers(dest='command', required=True)
    for name in ('hex', 'text', 'png'):
        p = sub.add_parser(name)
        p.add_argument('--image', required=True, metavar='PREFIX')
        p.add_argument('--range', required=True, metavar='LO-HI', help='hex offsets, inclusive')
        p.add_argument('--region', choices=regions.REGION_ORDER, default=regions.MAIN)
    sub.choices['png'].add_argument('--bytes-per-row', type=int, required=True)
    sub.choices['png'].add_argument('--out', required=True, metavar='FILE.png')
    sub.choices['png'].add_argument('--scale', type=int, default=2)
    sub.choices['hex'].set_defaults(func=cmd_hex)
    sub.choices['text'].set_defaults(func=cmd_text)
    sub.choices['png'].set_defaults(func=cmd_png)
    p_hgr = sub.add_parser('hgr', help='render 8,192 bytes as a hi-res screen')
    p_hgr.add_argument('--image', metavar='PREFIX', help='memory image (with --addr)')
    p_hgr.add_argument('--addr', type=lambda text: int(text, 16), metavar='HHHH',
                       help='CPU address of the screen in main RAM')
    p_hgr.add_argument('--kb', metavar='DIR', help='knowledge-base directory (with --at)')
    p_hgr.add_argument('--at', metavar='disk:track:sector',
                       help='first logical sector of the screen, in hex')
    p_hgr.add_argument('disks', nargs='*', metavar='ID=IMAGE', help='disk id and image path')
    p_hgr.add_argument('--out', required=True, metavar='FILE.png')
    p_hgr.add_argument('--scale', type=int, default=2)
    p_hgr.set_defaults(func=cmd_hgr)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
