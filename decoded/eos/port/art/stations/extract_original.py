#!/usr/bin/env python3
"""Draw the original pictures of the ten advanced stations from the third disk image.

    python3 extract_original.py d3_mission.dsk OUT.png [SCALE]

The game shows them instead of the 12x12 grid for classes 8-$1F: op 41 runs op 4C ($D349-$D35A),
whose code is d3 track $1F at $E100-$E1DB. Each class reads a bitmap from the disk (op 0F
track sector 1 count page) and copies it to the hi-res screen (op 26 xbyte y width height).
The Fuel Depot and the Ore Mine are the Settlement with one and two more pieces copied over.
Rows are top to bottom, 7 pixels a byte, bit 0 at the left, as on the screen.
"""
import sys
from PIL import Image, ImageDraw

# (track, sector, xbyte, y, width in bytes, height)
SETTLEMENT = (0x1F, 0x04, 0x03, 0x1F, 0x16, 0x8B)
DEPOT = (0x1E, 0x08, 0x0F, 0x79, 0x0A, 0x2C)
MINE = (0x1E, 0x0A, 0x03, 0x52, 0x16, 0x17)
PICTURES = [
    ('Space Hospital', 8, [(0x20, 0x00, 0x02, 0x2F, 0x18, 0x69)]),
    ('Dry Dock', 9, [(0x20, 0x0A, 0x03, 0x34, 0x16, 0x61)]),
    ('Settlement', 10, [SETTLEMENT]),
    ('Fuel Depot', 19, [SETTLEMENT, DEPOT]),
    ('Ore Mine', 20, [SETTLEMENT, DEPOT, MINE]),
    ('Catcher', 11, [(0x21, 0x03, 0x04, 0x2C, 0x14, 0x71)]),
    ('Materials Plant', 12, [(0x21, 0x0C, 0x03, 0x20, 0x17, 0x85)]),
    ('Fabrication Plant', 13, [(0x0E, 0x07, 0x04, 0x28, 0x14, 0x6E)]),
    ('Space Colony', 14, [(0x22, 0x08, 0x05, 0x29, 0x11, 0x77)]),
    ('Jupiter Explorer', 15, [(0x1E, 0x06, 0x03, 0x5A, 0x16, 0x16)]),
]
BLACK, WHITE = (0, 0, 0), (255, 255, 255)
# By the byte's top bit, then the parity of the screen column.
COLOURS = (((200, 60, 255), (60, 220, 60)), ((50, 140, 255), (255, 120, 40)))


def screen(disk, pieces):
    rows = [bytearray(40) for _ in range(192)]
    for track, sector, xbyte, y, width, height in pieces:
        start = (track * 16 + sector) * 256
        data = disk[start:start + width * height]
        for r in range(height):
            rows[y + r][xbyte:xbyte + width] = data[r * width:(r + 1) * width]
    return rows


def picture(disk, pieces):
    """The picture in hi-res colours, cropped to the area it is copied to."""
    rows = screen(disk, pieces)
    image = Image.new('RGB', (280, 192))
    for y, row in enumerate(rows):
        bits = [row[x // 7] >> (x % 7) & 1 for x in range(280)]
        for x in range(280):
            near = (x > 0 and bits[x - 1]) or (x < 279 and bits[x + 1])
            if bits[x]:
                colour = WHITE if near else COLOURS[row[x // 7] >> 7][x & 1]
            elif 0 < x < 279 and bits[x - 1] and bits[x + 1]:
                colour = COLOURS[row[x // 7] >> 7][(x - 1) & 1]
            else:
                colour = BLACK
            image.putpixel((x, y), colour)
    left = min(p[2] for p in pieces) * 7
    right = max(p[2] + p[4] for p in pieces) * 7
    return image.crop((left, min(p[3] for p in pieces), right, max(p[3] + p[5] for p in pieces)))


def main():
    disk = open(sys.argv[1], 'rb').read()
    scale = int(sys.argv[3]) if len(sys.argv) > 3 else 2
    w, h, columns = 176, 156, 5
    sheet = Image.new('RGB', (columns * w * scale, 2 * h * scale), (40, 40, 48))
    draw = ImageDraw.Draw(sheet)
    for i, (name, _, pieces) in enumerate(PICTURES):
        x, y = i % columns * w * scale, i // columns * h * scale
        art = picture(disk, pieces)
        art = art.resize((art.width * scale, art.height * scale), Image.NEAREST)
        sheet.paste(art, (x + 4 * scale, y + 14 * scale))
        draw.text((x + 4 * scale, y + 2 * scale), name, fill=WHITE)
    sheet.save(sys.argv[2])


if __name__ == '__main__':
    main()
