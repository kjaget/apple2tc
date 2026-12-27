"""The name of the game in letters that are striped tracks: for the title, and as the small mark of
the top bar. The program has the name from here too (its window, the title, the Quit question).

python3 name.py OUTDIR        writes OUTDIR/name.png, mark.png and name.inc

The name and the tag line are there until better ones come up. To change them: TEXT, TAG, ROWS, SMALL
and MARK below, and in LETTERS the letters that are not there yet.

The title is made of the same dots as the picture behind it (backdrops/style.py): 2 x 2 px each at
1920 x 1080, in a small palette with an ordered dither. The mark of the bar is smooth.
"""
import math
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'backdrops'))
import style

T, B, M = 20., 112., 66.  # top, bottom and middle of the tracks in a row that is 132 high
GAP, ROW = 36., 126.
# Of each letter its width and its tracks: the points, and the radius of the corners.
LETTERS = {
    'A': (92, [([(0, B), (0, T), (92, T), (92, B)], 28), ([(4, 76), (88, 76)], 0)]),
    'B': (92, [([(0, T), (88, T), (88, M), (0, M)], 22.9), ([(0, M), (92, M), (92, B), (0, B)], 22.9), ([(0, T), (0, B)], 0)]),
    'C': (92, [([(92, T), (0, T), (0, B), (92, B)], 28)]),
    'D': (92, [([(0, T), (92, T), (92, B), (0, B)], 40), ([(0, T), (0, B)], 0)]),
    'E': (92, [([(92, T), (0, T), (0, B), (92, B)], 24), ([(6, M), (84, M)], 0)]),
    'I': (0, [([(0, T), (0, B)], 0)]),
    'K': (84, [([(0, T), (0, B)], 0), ([(0, M), (30, M)], 0), ([(84, T), (30, M), (84, B)], 8)]),
    'L': (78, [([(0, T), (0, B), (78, B)], 24)]),
    'M': (132, [([(0, B), (0, T), (66, T), (66, B - 20)], 24), ([(66, B - 20), (66, T), (132, T), (132, B)], 24)]),
    'N': (92, [([(0, B), (0, T), (92, T), (92, B)], 28)]),
    'O': (92, [([(46, T), (92, T), (92, B), (0, B), (0, T), (47, T)], 28)]),
    'P': (92, [([(0, B), (0, T), (92, T), (92, 74), (0, 74)], 26)]),
    'R': (92, [([(0, B), (0, T), (92, T), (92, M), (0, M)], 22.9), ([(48, M), (90, B)], 0)]),
    'S': (92, [([(92, T), (0, T), (0, M), (92, M), (92, B), (0, B)], 22.9)]),
    'T': (92, [([(0, T), (92, T)], 0), ([(46, T), (46, B)], 0)]),
    'U': (92, [([(0, T), (0, B), (92, B), (92, T)], 28)]),
    'W': (132, [([(0, T), (0, B), (66, B), (66, T + 20)], 24), ([(66, T + 20), (66, B), (132, B), (132, T)], 24)]),
    '.': (0, [([(0, B), (0, B)], 0)]),
}
TEXT = 'Orbital Works, Inc.'
TAG = 'Vertical Integration in the Space Age'
ROWS = ['ORBITAL', 'WORKS']  # of the title
SMALL = 'INC.'  # after the last row, to the end of the longest; or nothing
SMALL_SIZE, SMALL_GAP = .33, 13.  # of the letters, and units between them
MARK = 'OW'
UNIT = 1.28  # px a unit of the letters, at 1920 x 1080
DOTS = UNIT / 2  # a unit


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


def place(d, k, char, x0, y0, size=1., grid=None):
    """Lowers the distances `d`, k texels a unit, to the tracks of a letter at x0, y0. With `grid`, in
    dots a unit, the points of the tracks are moved to the middle of a dot."""
    def at(v):
        return v if grid is None else (round(v * grid - .5) + .5) / grid
    width, tracks = LETTERS[char]
    a, b = max(0, int((x0 - 34) * k)), min(d.shape[1], int((x0 + width * size + 34) * k))
    top, end = max(0, int((y0 - 14) * k)), min(d.shape[0], int((y0 + 132 * size + 14) * k))
    y, x = np.mgrid[top:end, a:b]
    for points, r in tracks:
        points = [(at(x0 + u * size), at(y0 + v * size)) for u, v in points]
        d[top:end, a:b] = np.minimum(d[top:end, a:b], track((x + .5) / k, (y + .5) / k, points, r * size))


def width_of(row):
    return sum(LETTERS[c][0] for c in row) + GAP * (len(row) - 1)


def letters(rows, k, grid=None):
    """The distance to the tracks of some rows of text, k texels a unit."""
    wide, high = max(map(width_of, rows)) + 40, 132 + ROW * (len(rows) - 1)
    d = np.full((round(high * k), round(wide * k)), 1e9)
    for i, row in enumerate(rows):
        x0 = 20.
        for c in row:
            place(d, k, c, x0, ROW * i, 1., grid)
            x0 += LETTERS[c][0] + GAP
    return d, wide, high


def small(shape, k, grid):
    """The distance to SMALL, which ends with the longest row and stands on the last one's line."""
    d = np.full(shape, 1e9)
    edge = (9.5 - 3.5) / grid  # these letters are thinner
    x0 = 20 + max(map(width_of, ROWS)) + edge
    y0 = ROW * (len(ROWS) - 1) + B + edge - B * SMALL_SIZE
    for c in reversed(SMALL):
        x0 -= LETTERS[c][0] * SMALL_SIZE
        place(d, k, c, x0, y0, SMALL_SIZE, grid)
        x0 -= SMALL_GAP
    return d


def on(d, k):
    return np.clip(.5 - d * k, 0, 1)


def dots(rows):
    """The letters of the title in the finish of the backdrops. The tracks lie on the middle of a
    dot and the stripes are whole dots wide, so that every straight stroke is even."""
    fine = 4  # and then averaged, for the curves
    d, _, _ = letters(rows, DOTS * fine, DOTS)
    h, w = d.shape[0] // fine * fine, d.shape[1] // fine * fine
    d = d[:h, :w] * DOTS  # in dots
    e = small((h, w), DOTS * fine, DOTS) * DOTS
    rgb = np.empty((h, w, 3), np.float32)
    rgb[:] = (.02, .04, .09)
    for a, b, c in ((7.5, 9.5, (.98, .97, .93)), (4.5, 6.5, (.93, .32, .13)),
                    (1.5, 3.5, (.98, .63, .16)), (-1, .5, (.99, .90, .66))):
        rgb[(d >= a) & (d < b)] = c
    for a, b, c in ((2.5, 3.5, (.98, .97, .93)), (-1, 1.5, (.98, .63, .16))):
        rgb[(e >= a) & (e < b)] = c
    d = np.minimum(d, e + 6)  # from here on one shape
    shade = 1.03 - .17 * ((np.arange(h) / fine / DOTS - T + 16) % ROW / (B - T + 32)).clip(0, 1)
    rgb *= shade[:, None, None]  # the light comes from above, as dithered as the sky
    mean = lambda v: v.reshape(h // fine, fine, w // fine, fine, -1).mean((1, 3))
    inside = (d < 9.5).astype(np.float32)[..., None]
    cover = mean(inside)
    rgb = style.palette(mean(rgb * inside) / np.maximum(cover, 1e-4), 28, .06)
    # The shadow around them darkens the dots of the picture behind, which stay to be seen: a dither of
    # black dots would stand out where that picture is light. It is gone at the edge of this one.
    shadow = mean(.9 * np.clip(1 - (d - 9.5) / 2.5, 0, 1)[..., None])
    a = cover + (1 - cover) * shadow
    c = (cover * rgb + (1 - cover) * shadow * .01) / np.maximum(a, 1e-4)
    return style.big(np.dstack([c, a]))


if __name__ == '__main__':
    out = sys.argv[1]
    title = dots(ROWS)
    Image.fromarray((np.clip(title, 0, 1) * 255 + .5).astype(np.uint8)).save(f'{out}/name.png', optimize=True)
    high, wide = (n / UNIT for n in title.shape[:2])
    # The mark, one colour: a solid track with a slit.
    d, mark, _ = letters([MARK], 1.)
    a = np.maximum(on(d - 13.5, 1.) - on(np.abs(d - 5.) - 1.6, 1.), 0)
    white = np.full(d.shape + (3,), 255, np.uint8)
    Image.fromarray(np.dstack([white, (a * 255).astype(np.uint8)])).save(f'{out}/mark.png', optimize=True)
    with open(f'{out}/name.inc', 'w') as f:
        f.write('// Written by art/skin/name.py: the name, the size of the title in units of its letters, px a\n'
                '// unit, how wide the mark is, and the tag line.\n')
        f.write(f'{{"{TEXT}", {wide:.4f}f, {high:.4f}f, {UNIT}f, {mark:.0f}, "{TAG}"}}\n')
