#!/usr/bin/env python3
"""The modules as cargo, at 128 px per cell: twice the size of the station's, for the shuttle's bay.

    python3 cargo.py OUTDIR      needs numpy, Pillow and ../round3/sprites (../round3/render.py)

Writes cargo.png and cargo.inc: by the number of the module, where its picture is, in px.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
SPRITES = HERE.parent / 'round3/sprites'
PAD, WIDTH = 8, 2048


def bleed(a, n):
    """Colour carried into the transparent part, so that filtering makes no dark edge."""
    c, known = a[..., :3].astype(np.float32), a[..., 3] > 8
    for _ in range(n):
        s, w = np.zeros_like(c), np.zeros(known.shape, np.float32)
        for d in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            k = np.roll(known, d, (0, 1))
            s += np.roll(c, d, (0, 1)) * k[..., None]
            w += k
        new = ~known & (w > 0)
        c[new] = s[new] / w[new][:, None]
        known |= new
    return np.concatenate([np.clip(c + .5, 0, 255).astype(np.uint8), a[..., 3:]], -1)


def main():
    out = Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    found = {}
    for state in ('on', 'commerce'):  # in commerce where there is a choice, as the lists show them
        for path in SPRITES.glob(f'??-*-{state}-r0.png'):
            found[int(path.name[:2])] = path
    pictures = {n: np.asarray(Image.open(p).convert('RGBA')) for n, p in found.items()}
    x = y = shelf = 0
    at = {}
    for n in sorted(pictures, key=lambda n: (-pictures[n].shape[0], -pictures[n].shape[1], n)):
        h, w = pictures[n].shape[:2]
        if x + w + 2 * PAD > WIDTH:
            x, y, shelf = 0, y + shelf, 0
        at[n] = (x + PAD, y + PAD, w, h)
        x, shelf = x + w + 2 * PAD, max(shelf, h + 2 * PAD)
    sheet = np.zeros((y + shelf, WIDTH, 4), np.uint8)
    for n, (x, y, w, h) in at.items():
        a = np.pad(pictures[n], ((PAD, PAD), (PAD, PAD), (0, 0)), mode='edge')
        sheet[y - PAD:y + h + PAD, x - PAD:x + w + PAD] = bleed(a, 4)
    Image.fromarray(sheet, 'RGBA').save(out / 'cargo.png', optimize=True)
    with open(out / 'cargo.inc', 'w', newline='\n') as f:
        f.write(f'// Written by art/skin/cargo.py: x, y, width, height in a sheet of {WIDTH} x {sheet.shape[0]}, by module\n')
        for n in range(max(at) + 1):
            f.write('{%d, %d, %d, %d},\n' % at.get(n, (0, 0, 0, 0)))
    with open(out / 'cargo_size.inc', 'w', newline='\n') as f:
        f.write(f'{WIDTH}.0f, {sheet.shape[0]}.0f\n')
    print(len(at), 'modules', sheet.shape, (out / 'cargo.png').stat().st_size // 1024, 'KB')


if __name__ == '__main__':
    main()
