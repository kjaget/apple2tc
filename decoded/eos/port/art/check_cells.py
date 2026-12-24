#!/usr/bin/env python3
"""Check that two sets of sprites draw on the same cells.

    python3 check_cells.py BASE_SPRITES SPRITES

Compares the *-r[0-3].png files of two round3/sprites directories. A cell (128 px square) is
drawn on if one of its pixels has alpha over 12 of 255. Prints a BAD line for each file that is
missing, extra, of another size or with other cells, and exits 1 if there is one.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

C = 128


def cells(f):
    """The size of the picture and the (row, column) of each cell drawn on."""
    im = Image.open(f).convert('RGBA')
    y, x = np.nonzero(np.asarray(im)[..., 3] > 12)
    return im.size, set(zip((y // C).tolist(), (x // C).tolist()))


def main():
    base, new = (Path(p) for p in sys.argv[1:3])
    old = {f.name for f in base.glob('*-r[0-3].png')}
    got = {f.name for f in new.glob('*-r[0-3].png')}
    bad = 0
    for name in sorted(old | got):
        if name not in got:
            what = 'missing'
        elif name not in old:
            what = 'extra'
        else:
            (s0, c0), (s1, c1) = cells(base / name), cells(new / name)
            if s0 != s1:
                what = f'size {s0[0]}x{s0[1]} -> {s1[0]}x{s1[1]}'
            elif c0 != c1:
                what = f'cells (row, column) gained {sorted(c1 - c0)} lost {sorted(c0 - c1)}'
            else:
                continue
        bad += 1
        print('BAD', name, what)
    print(f'{len(old)} sprites, {bad} changed')
    sys.exit(bad > 0 or not old)


if __name__ == '__main__':
    main()
