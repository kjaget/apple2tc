#!/usr/bin/env python3
"""Check that sprites show a docking face exactly where the game has a connection.

    python3 check_ports.py RAM_IMAGE SPRITE_DIR

Looks at every outer cell edge of each NN-name-...-rK.png (NN = module, K = clockwise
quarter turns). Connection bits are at $5400+64m+44: 1 left, 2 up, 4 right, 8 down.
Cells are 128 px, or 48 px for the round 1 pixel style.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

ram = open(sys.argv[1], 'rb').read()
files = sorted(Path(sys.argv[2]).glob('*-r[0-3].png'))
edges = bad = 0
for f in files:
    m, k, C = int(f.name[:2]), int(f.stem[-1]), 48 if '-pixel-' in f.name else 128
    a = np.rot90(np.array(Image.open(f).convert('RGBA').getchannel('A')), k)    # undo the turn
    H, W = a.shape[0] // C, a.shape[1] // C
    mid = slice(C // 2 - C // 8, C // 2 + C // 8)
    for r in range(H):
        for c in range(W):
            bits = ram[0x5400 + 64 * m + 44 + 2 * r + c] if r < 2 and c < 2 else 0
            cell = a[(H - 1 - r) * C:(H - r) * C, c * C:(c + 1) * C]
            outer = (c == 0, r == H - 1, c == W - 1, r == 0)
            faces = (cell[mid, 0], cell[0, mid], cell[mid, -1], cell[-1, mid])
            for s in range(4):
                if not outer[s]:
                    continue
                edges += 1
                if not (faces[s].min() > 200 if bits >> s & 1 else faces[s].max() == 0):
                    bad += 1
                    print('BAD', f.name, 'row', r, 'column', c, 'side', 'LURD'[s])
print(f'{len(files)} sprites, {edges} edges, {bad} bad')
sys.exit(bad > 0 or not files)
