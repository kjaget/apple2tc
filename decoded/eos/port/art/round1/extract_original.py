#!/usr/bin/env python3
"""Draw the 40 original module pictures from a 64 KB RAM image of the running game.

    python3 extract_original.py RAM_IMAGE OUT.png      (8 x 5 atlas, 56 x 56 pixels each)

Same steps as the game's picture op ($A48E, op 20) at rotation 0: the 16 tile numbers of
module record m ($5430+64m) go through the table at $1000 ($FF = no tile) to shapes of
14 rows x 2 bytes at $1100+32n. Tile row 0 is the bottom row of the picture.
"""
import sys
from PIL import Image

ram = open(sys.argv[1], 'rb').read()
out = Image.new('L', (8 * 56, 5 * 56))
for m in range(40):
    for t in range(16):
        n = ram[0x1000 + ram[0x5430 + 64 * m + t]]
        if n == 0xFF:
            continue
        shape = ram[0x1100 + 32 * n:][:28]
        x0, y0 = (m % 8) * 56 + (t % 4) * 14, (m // 8) * 56 + (3 - t // 4) * 14
        for y in range(14):
            for x in range(14):
                if shape[2 * y + x // 7] >> (x % 7) & 1:
                    out.putpixel((x0 + x, y0 + y), 255)
out.save(sys.argv[2])
