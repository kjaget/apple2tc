#!/usr/bin/env python3
"""Look at bytes of a memory image: as hex, as text, or as a 1-bit bitmap.

    view.py hex  --image WORK/<id> --range LO-HI [--region main|lc1|lc2|hi]
    view.py text --image WORK/<id> --range LO-HI [--region ...]
    view.py png  --image WORK/<id> --range LO-HI --bytes-per-row N --out FILE.png
                 [--region ...] [--scale S]

LO and HI are hex offsets inside the region (default region main), inclusive.

hex: 16 bytes a line: the offset, the bytes in hex, then the ASCII form in bars.
text: the range as high-bit ASCII: the high bit cleared, carriage returns
(`$0D`, `$8D`) as line breaks, other non-printable bytes as `.`.
png: the range as a bitmap of N bytes a row, 7 pixels a byte, bit 0 leftmost, bit 7
ignored (the Apple II hi-res layout). A set bit is a white pixel. Written with zlib
and struct only, 8-bit grayscale; each pixel is --scale by --scale (default 2).

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T10). Standard library only.
"""

import argparse
import struct
import sys
import zlib

import kb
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
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
