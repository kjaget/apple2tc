"""The name of the game in letters that are striped tracks: for the title, and as the small mark of
the top bar. The program has the name from here too (its window, the title, the Quit question).

python3 name.py OUTDIR        writes OUTDIR/name.png, mark.png and name.inc

The name is a stand-in until one is chosen. To change it: TEXT, ROWS and MARK below, and in LETTERS
the letters that are not there yet.
"""
import math
import sys

import numpy as np
from PIL import Image

T, B, M = 20., 112., 66.  # top, bottom and middle of the tracks in a row that is 132 high
GAP, ROW = 36., 126.
# Of each letter its width and its tracks: the points, and the radius of the corners.
LETTERS = {
    'A': (92, [([(0, B), (0, T), (92, T), (92, B)], 28), ([(4, 76), (88, 76)], 0)]),
    'B': (92, [([(0, T), (88, T), (88, M), (0, M)], 22.9), ([(0, M), (92, M), (92, B), (0, B)], 22.9), ([(0, T), (0, B)], 0)]),
    'D': (92, [([(0, T), (92, T), (92, B), (0, B)], 40), ([(0, T), (0, B)], 0)]),
    'E': (92, [([(92, T), (0, T), (0, B), (92, B)], 24), ([(6, M), (84, M)], 0)]),
    'I': (0, [([(0, T), (0, B)], 0)]),
    'K': (84, [([(0, T), (0, B)], 0), ([(0, M), (30, M)], 0), ([(84, T), (30, M), (84, B)], 8)]),
    'L': (78, [([(0, T), (0, B), (78, B)], 24)]),
    'M': (132, [([(0, B), (0, T), (66, T), (66, B - 20)], 24), ([(66, B - 20), (66, T), (132, T), (132, B)], 24)]),
    'O': (92, [([(46, T), (92, T), (92, B), (0, B), (0, T), (47, T)], 28)]),
    'P': (92, [([(0, B), (0, T), (92, T), (92, 74), (0, 74)], 26)]),
    'R': (92, [([(0, B), (0, T), (92, T), (92, M), (0, M)], 22.9), ([(48, M), (90, B)], 0)]),
    'S': (92, [([(92, T), (0, T), (0, M), (92, M), (92, B), (0, B)], 22.9)]),
    'T': (92, [([(0, T), (92, T)], 0), ([(46, T), (46, B)], 0)]),
    'U': (92, [([(0, T), (0, B), (92, B), (92, T)], 28)]),
    'W': (132, [([(0, T), (0, B), (66, B), (66, T + 20)], 24), ([(66, T + 20), (66, B), (132, B), (132, T)], 24)]),
}
TEXT = 'Dual Keel'
ROWS = ['DUAL', 'KEEL']  # of the title
MARK = 'DK'
UNIT = 1.28  # px a unit of the letters, at 1920 x 1080


def seg(px, py, ax, ay, bx, by):
    vx, vy = bx - ax, by - ay
    t = np.clip(((px - ax) * vx + (py - ay) * vy) / (vx * vx + vy * vy + 1e-9), 0, 1)
    return np.hypot(px - ax - t * vx, py - ay - t * vy)


def track(px, py, pts, r):
    """Distance to a line through pts whose corners are rounded by r."""
    path = [np.array(pts[0], float)]
    for a, b, c in zip(pts, pts[1:], pts[2:]):
        a, b, c = map(lambda v: np.array(v, float), (a, b, c))
        u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b)
        half = math.acos(np.clip(u @ v, -1, 1)) / 2
        reach = r / math.tan(half)
        p0, p1 = b + u * reach, b + v * reach
        o = b + (u + v) / np.linalg.norm(u + v) * (r / math.sin(half))
        a0, a1 = math.atan2(*(p0 - o)[::-1]), math.atan2(*(p1 - o)[::-1])
        if a1 - a0 > math.pi: a1 -= 2 * math.pi
        if a1 - a0 < -math.pi: a1 += 2 * math.pi
        path += [o + r * np.array([math.cos(t), math.sin(t)]) for t in np.linspace(a0, a1, 14)]
    path.append(np.array(pts[-1], float))
    d = np.full(px.shape, 1e9)
    for a, b in zip(path, path[1:]):
        d = np.minimum(d, seg(px, py, *a, *b))
    return d


def letters(rows, k):
    """The distance to the tracks of some rows of text, k texels a unit."""
    wide = max(sum(LETTERS[c][0] for c in row) + GAP * (len(row) - 1) for row in rows) + 40
    high = 132 + ROW * (len(rows) - 1)
    w, h = round(wide * k), round(high * k)
    d = np.full((h, w), 1e9)
    for i, row in enumerate(rows):
        x0 = 20.
        for c in row:
            width, tracks = LETTERS[c]
            a, b = max(0, int((x0 - 34) * k)), min(w, int((x0 + width + 34) * k))
            top, end = max(0, int((ROW * i - 14) * k)), min(h, int((ROW * i + 146) * k))
            y, x = np.mgrid[top:end, a:b]
            x, y = (x + .5) / k - x0, (y + .5) / k - ROW * i
            for points, r in tracks:
                d[top:end, a:b] = np.minimum(d[top:end, a:b], track(x, y, points, r))
            x0 += width + GAP
    return d, wide, high


def on(d, k):
    return np.clip(.5 - d * k, 0, 1)


def striped(d, k):
    """A dark body with a white outline and three stripes: orange, amber, cream."""
    rgba = np.zeros(d.shape + (4,), np.float32)

    def over(c, a):
        a = np.clip(a, 0, 1)[..., None]
        rgba[..., :3] = np.asarray(c, np.float32) * a + rgba[..., :3] * (1 - a)
        rgba[..., 3:] = a + rgba[..., 3:] * (1 - a)
    over((.01, .02, .05), np.exp(-(np.maximum(d - 15.5, 0) / 3.2) ** 1.3) * .75)
    over((.02, .04, .09), on(d - 15.5, k) * .94)
    over((.98, .97, .93), on(np.abs(d - 13.9) - 1.6, k))
    over((.91, .31, .13), on(np.abs(d - 8.0) - 1.75, k))
    over((.97, .62, .16), on(np.abs(d - 3.7) - 1.3, k))
    over((.99, .90, .66), on(d - 1.05, k))
    c = rgba[..., :3] / np.maximum(rgba[..., 3:], 1e-4)
    return Image.fromarray((np.dstack([np.clip(c, 0, 1), rgba[..., 3]]) * 255 + .5).astype(np.uint8))


if __name__ == '__main__':
    out = sys.argv[1]
    d, wide, high = letters(ROWS, 3.)
    striped(d, 3.).save(f'{out}/name.png', optimize=True)
    # The mark, one colour: a solid track with a slit.
    d, mark, _ = letters([MARK], 1.)
    a = np.maximum(on(d - 13.5, 1.) - on(np.abs(d - 5.) - 1.6, 1.), 0)
    white = np.full(d.shape + (3,), 255, np.uint8)
    Image.fromarray(np.dstack([white, (a * 255).astype(np.uint8)])).save(f'{out}/mark.png', optimize=True)
    with open(f'{out}/name.inc', 'w') as f:
        f.write('// Written by art/skin/name.py: the name, the size of the title in units of its letters, px a\n'
                '// unit, and how wide the mark is.\n')
        f.write(f'{{"{TEXT}", {wide:.0f}, {high:.0f}, {UNIT}f, {mark:.0f}}}\n')
