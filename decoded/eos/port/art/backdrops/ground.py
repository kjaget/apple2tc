"""Pictures from the ground, for the news: the dry lake where shuttles land, the runway at the Cape
before sunrise, and the launch pad at night. The program puts the vehicles into them.

python3 ground.py OUTDIR [desert] [cape] [pad]        writes OUTDIR/places/NAME.png

960 x 540 dots in 96 colours, each dot 2 x 2 in the file, as the other places. What stands on the
ground (the wheels of an orbiter, the foot of a stack) stands at y = 326 dots.
"""
import os
import sys

os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')
import numpy as np

import style

F = np.float32
W, H = 960, 540
SS = 2  # painted finer, for smooth edges
Y, X = np.mgrid[0:H * SS, 0:W * SS].astype(F)
X, Y = (X + .5) / SS, (Y + .5) / SS
C = lambda h: np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)], F)


def hash2(i, j, k=0):
    v = np.sin(i * 127.1 + j * 311.7 + k * 74.7) * 43758.5453
    return (v - np.floor(v)).astype(F)

def noise(x, y, k=0):
    i, j = np.floor(x), np.floor(y)
    u, v = x - i, y - j
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return (hash2(i, j, k) * (1 - u) + hash2(i + 1, j, k) * u) * (1 - v) + (hash2(i, j + 1, k) * (1 - u) + hash2(i + 1, j + 1, k) * u) * v

def fbm(x, y, k=0, o=5, gain=.5):
    s = sum(gain ** i for i in range(o))
    return sum(noise(x * 2.03 ** i, y * 2.03 ** i, k + 13 * i) * gain ** i for i in range(o)) / s

def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)

def ramp(t, *stops):
    """Colours by t: (place, colour) in rising order."""
    at = [s[0] for s in stops]
    return np.stack([np.interp(t, at, [s[1][c] for s in stops]) for c in range(3)], -1).astype(F)

def over(img, a, col):
    """Paints with the cover a."""
    a = np.clip(a, 0, 1)[..., None]
    img *= 1 - a
    img += a * np.asarray(col, F)

def light(img, a, col):
    img += np.maximum(a, 0)[..., None] * np.asarray(col, F)

def box(x0, x1, y0, y1, soft=.6):
    """Cover of a rectangle."""
    return np.clip((X - x0) / soft + .5, 0, 1) * np.clip((x1 - X) / soft + .5, 0, 1) * np.clip((Y - y0) / soft + .5, 0, 1) * np.clip((y1 - Y) / soft + .5, 0, 1)

def line(x0, y0, x1, y1, w):
    L = max(np.hypot(x1 - x0, y1 - y0), 1e-3)
    t = np.clip(((X - x0) * (x1 - x0) + (Y - y0) * (y1 - y0)) / L / L, 0, 1)
    return np.clip(w / 2 + .5 - np.hypot(X - x0 - t * (x1 - x0), Y - y0 - t * (y1 - y0)), 0, 1)

def spot(x, y, r, power=2.):
    return np.exp(-(np.hypot(X - x, Y - y) / r) ** power)

def finish(img, contrast=1.):
    img = img.reshape(H, SS, W, SS, 3).mean((1, 3))
    img = np.clip((img - .5) * contrast + .5, 0, 1)
    return style.big(style.palette(img, 96, .04))

def ground(horizon):
    """Where a dot of the ground is: to the side, and how far away. 1 is at the wheels."""
    depth = (326 - horizon) / np.maximum(Y - horizon, .25)
    return (X - 480) * depth, depth


def desert():
    hor = 286
    sky = ramp(Y / hor, (0, C('2f62a6')), (.45, C('6a9acb')), (.80, C('b9cfdc')), (.95, C('ebe3cf')), (1, C('f2dfc2')))
    img = sky.copy()
    v = fbm(X / 150 + .3 * fbm(X / 60, Y / 20, 4), Y / 17, 3)
    over(img, step(.52, .80, v) * .60 * step(0, 60, Y) * step(290, 200, Y), C('fbf6ea'))
    # Two ranges of hills in the haze, lit from the left.
    for k, high, wide, near, far, haze in ((0, 44, 92, C('8d93a8'), C('a9adbd'), .38), (1, 22, 50, C('8a7466'), C('b29a83'), .20)):
        u = X[0] / wide
        top = hor - high * (.30 + .95 * fbm(u, u * 0 + 3.3 + k, 21 + k, 6, .52)) + (6 if k else 0)
        body = step(-.6, .6, Y - top[None])
        slope = fbm(X / 9 + (Y - top[None]) * .10, (Y - top[None]) / 13, 31 + k, 4)
        col = near + (far - near) * step(.36, .66, slope)[..., None]
        t = np.clip((Y - top[None]) / (hor - top[None] + 1), 0, 1)
        col = col * (1 - (haze + .30 * t)[..., None]) + C('ecdcc4') * (haze + .30 * t)[..., None]
        over(img, body * (Y < hor + 1), col)
    # The dry lake: pale clay, darker in patches, its cracks seen close by.
    g, d = ground(hor)
    m = Y > hor
    clay = ramp(np.clip((Y - hor) / 200, 0, 1), (0, C('e8d6b6')), (.10, C('dcc49c')), (.45, C('cbae84')), (1, C('a98a64')))
    clay *= (1 + .16 * (fbm(g / 90, d * 9, 5) - .5) + .10 * (fbm(g / 14, d * 60 + 2, 6) - .5))[..., None]
    near = step(.62, .28, d)
    cell = np.minimum(np.abs(fbm(g / 16, 40 / np.maximum(d, .1), 8, 3) - .5), np.abs(fbm(g / 13 + 7, 40 / np.maximum(d, .1), 9, 3) - .5))
    clay *= (1 - .34 * near * step(.022, .004, cell))[..., None]
    img[m] = clay[m]
    # The runway is rolled and marked with tar.
    for a, b in ((304, 349),):
        over(img, step(a - 1, a + 1, Y) * step(b + 1, b - 1, Y) * .34, C('b89d78'))
        for y, w in ((a, 1.6), (b, 3.0)):
            over(img, np.clip(w / 2 + .5 - np.abs(Y - y), 0, 1) * .88, C('38302c'))
    over(img, np.clip(1.5 - np.abs(Y - 324), 0, 1) * (np.mod(X + 26, 92) < 52) * .80, C('453b34'))
    over(img, step(.56, .78, fbm(X / 80, Y / 1.7, 12, 4)) * step(306, 312, Y) * step(347, 341, Y) * .45, C('6b5b4b'))  # rubber
    # At the edge of the lake: hangars, a tower, and the convoy that waits.
    for x0, x1, top, col in ((214, 236, 277, 'dcd8cc'), (238, 263, 273, 'cfcabc'), (266, 280, 279, 'b9b4a8'), (300, 303, 268, 'c9c4b8'), (298, 305, 265, '6f7f8e'), (640, 668, 279, 'c8c2b4'), (671, 680, 281, 'a8a294')):
        over(img, box(x0, x1, top, hor + 1), C(col)); over(img, box(x0, x1, top + 3.5, hor + 1) * .30, C('5a5450'))
    for x, w, col in ((700, 7, 'f2f0ea'), (711, 5, 'e0b040'), (719, 8, 'f2f0ea'), (731, 5, 'c04a34'), (739, 6, 'f2f0ea')):
        over(img, box(x, x + w, 293, 298), C(col)); over(img, box(x, x + w, 298, 299.4), C('3a332e'))
    light(img, spot(760, 296, 30, 1.6) * .10 * (Y < 300), C('f0dcc0'))
    # Brush at the near edge.
    top = 512 - 26 * fbm(X[0] / 34, X[0] * 0 + 1, 44, 5)
    b = step(-1.5, 1.5, Y - top[None] + 5 * noise(X / 2.2, Y / 5, 45))
    over(img, b * .92, ramp(fbm(X / 3, Y / 3, 46, 3), (.3, C('3b3a28')), (.7, C('7d7450'))))
    return finish(img, 1.06)


def cape():
    hor = 284
    img = ramp(Y / hor, (0, C('0a1230')), (.34, C('1c2352')), (.62, C('55386f')), (.80, C('b4566a')), (.92, C('ef8d5c')), (1, C('ffc987')))
    light(img, spot(655, hor + 6, 210, 1.5) * .34, C('ffb070'))
    i, j = np.floor(X), np.floor(Y)
    light(img, (hash2(i, j, 2) > .9982) * hash2(i, j, 3) * step(170, 30, Y) * .95, C('dfe6ff'))
    # Bars of cloud, dark above and lit from below.
    v = fbm(X / 170 + .5 * fbm(X / 70, Y / 30, 4), Y / 11, 7)
    c = step(.55, .74, v) * step(70, 150, Y) * step(286, 262, Y)
    under = step(.02, -.05, v - fbm(X / 170 + .5 * fbm(X / 70, (Y + 3) / 30, 4), (Y + 3) / 11, 7))
    over(img, c * .72, C('3a2a58') + (C('ff9a6a') - C('3a2a58')) * (under * step(90, 250, Y))[..., None])
    # The far shore: trees, the assembly building, and a pad with its lights.
    far = C('14152c')
    trees = hor - 4 - 6 * fbm(X[0] / 7, X[0] * 0, 51, 4)
    over(img, step(-.5, .5, Y - trees[None]) * (Y < hor + 2), far)
    x0, x1, top = 212, 292, 214
    over(img, box(x0, x1, top, hor), C('2b2b4a')); over(img, box(x1 - 22, x1, top, hor), C('52405e')); over(img, box(x0 - 34, x0, hor - 24, hor), C('232442'))
    for x in (x0 + 12, x0 + 34):  # its two high doors
        over(img, box(x, x + 12, top + 8, hor), C('1a1b34'))
        for y in np.arange(top + 12, hor - 4, 5): over(img, box(x + 1, x + 11, y, y + 1) * .7, C('43406a'))
    for y in np.arange(hor - 20, hor - 3, 5):
        for x in np.arange(x0 - 31, x0 - 3, 4): over(img, box(x, x + 1.6, y, y + 1.4) * (hash2(np.float32(x), np.float32(y)) > .35), C('ffd98a'))
    for x, y in ((x0 + 1, top - 1), (x1 - 1, top - 1)):
        over(img, spot(x, y, 1.3, 4), C('ff5a48')); light(img, spot(x, y, 6) * .30, C('ff5a48'))
    for x, h_ in ((742, 52), (806, 44)):  # the pads
        over(img, box(x - 1.6, x + 1.6, hor - h_, hor), far); over(img, box(x - 6, x + 4, hor - h_ * .72, hor - 3) * .9, far); over(img, box(x - .5, x + .5, hor - h_ - 14, hor - h_), far)
        for k in (.2, .45, .7, .95):
            over(img, spot(x + 1, hor - h_ * k, 1.1, 4), C('ffe7b0')); light(img, spot(x, hor - h_ * k, 7) * .16, C('ffdf9f'))
    for x, h_, lean in ((330, 21, 3), (338, 15, -2), (560, 19, -3), (572, 24, 3), (884, 27, 4), (902, 19, -3), (110, 26, 3), (126, 17, -3), (60, 21, 2)):  # palms
        over(img, line(x, hor, x + lean, hor - h_, 1.4), far)
        for a in np.radians((-160, -125, -90, -50, -18, 15, 165)):
            over(img, line(x + lean, hor - h_, x + lean + 6 * np.cos(a), hor - h_ + 5 * np.sin(a) + 2.0 * abs(np.cos(a)), 1.5), far)
    # Water, then grass, then the runway in the light of the xenon lamps.
    m = (Y > hor) & (Y < 298)
    t = (Y - hor) / 14
    wave = fbm(X / 26, Y * 1.3, 61, 3)
    water = ramp(t, (0, C('f2a070')), (.45, C('a85a70')), (1, C('3c2f5c'))) * (.72 + .56 * wave)[..., None]
    img[m] = water[m]
    g, d = ground(hor)
    m = Y >= 298
    grass = ramp((Y - 298) / 240, (0, C('1b2438')), (1, C('0d1520'))) * (.75 + .5 * fbm(g / 5, 90 / np.maximum(d, .05), 62, 4))[..., None]
    img[m] = grass[m]
    a, b = 304, 350
    deck = ramp((Y - a) / (b - a), (0, C('47455f')), (.5, C('54506a')), (1, C('5d586f'))) * (.92 + .16 * fbm(g / 40, 20 / np.maximum(d, .05), 63, 4))[..., None]
    over(img, step(a - .8, a + .8, Y) * step(b + .8, b - .8, Y), deck)
    over(img, (step(a - .8, a + .8, Y) * step(b + .8, b - .8, Y)) * (np.mod(X, 74) < 1.4) * .4, C('2a283c'))
    over(img, np.clip(1.4 - np.abs(Y - 325), 0, 1) * (np.mod(X + 10, 74) < 40) * .85, C('e6e4e4'))
    for y, w in ((a + 2.5, .9), (b - 3.5, 1.8)): over(img, np.clip(w / 2 + .5 - np.abs(Y - y), 0, 1) * .8, C('d8d6da'))
    over(img, step(.55, .80, fbm(X / 90, Y / 1.8, 64, 4)) * step(a + 4, a + 9, Y) * step(b - 4, b - 10, Y) * .45, C('26243a'))
    pool = np.exp(-(((X - 430) / 300) ** 2 + ((Y - 326) / 24) ** 2) ** 1.2)
    light(img, pool * step(a - 5, a, Y) * .30, C('dce8ff'))
    for x in np.arange(20, 960, 62):  # lights along both edges
        for y, r_, s in ((a - 1.5, 1.0, .55), (b + 2.5, 1.7, 1.)):
            over(img, spot(x + (0 if y < 320 else 24), y, r_, 4), C('fff6dc')); light(img, spot(x + (0 if y < 320 else 24), y, 9 * s + 2) * .30, C('ffdf9a'))
            light(img, np.exp(-((X - x - (0 if y < 320 else 24)) / (2.2 * s + .6)) ** 2) * step(y, y + 3, Y) * np.exp(-(Y - y) / (13 * s)) * .16, C('ffdf9a'))
    return finish(img, 1.04)


def pad():
    base = 326
    img = ramp(Y / 330, (0, C('050a1c')), (.55, C('0c1838')), (.85, C('1d2f58')), (1, C('39507c')))
    i, j = np.floor(X), np.floor(Y)
    light(img, (hash2(i, j, 2) > .9972) * hash2(i, j, 3) ** 2 * step(330, 120, Y) * 1.1, C('dfe8ff'))
    v = fbm(X / 210, Y / 26, 7)
    over(img, step(.52, .78, v) * step(90, 220, Y) * .30, C('5a6a94'))
    # Beams of light that meet at the stack.
    for x0, tilt, s in ((250, .36, .85), (330, .21, .7), (640, -.23, .7), (726, -.38, .85)):
        t = base + 12 - Y
        c = x0 + tilt * t
        w = 3.5 + .085 * t
        beam = np.exp(-((X - c) / w) ** 2) * (t > 0) * np.exp(-t / 260) * (.75 + .5 * fbm(X / 40, Y / 30, 71, 4))
        light(img, beam * .34 * s, C('bcd4ff'))
    light(img, np.exp(-(((X - 480) / 150) ** 2 + ((Y - 250) / 130) ** 2)) * .16, C('a8c0f0'))
    # Far away: the ground, water tower and lamps.
    hor = 338
    land = hor - 3 * fbm(X[0] / 40, X[0] * 0, 81, 4)
    over(img, step(-.5, .5, Y - land[None]), ramp((Y - hor) / 200, (0, C('121a2c')), (1, C('0a0f1c'))) * (.8 + .5 * fbm(X / 9, Y / 3, 82, 4))[..., None])
    for x in np.arange(18, 950, 37.7):
        y = hor + 1 + 2 * hash2(np.float32(x), np.float32(1))
        over(img, spot(x, y, .9, 4), C('ffd890')); light(img, spot(x, y, 6) * .16, C('ffc870'))
    def strut(x0, y0, x1, y1, w=1.2, col='7d879a'): over(img, line(x0, y0, x1, y1, w), C(col))
    tx, top = 640, 226  # the tank of water
    for k in (-13, -5, 5, 13): strut(tx + k, top + 14, tx + k * 1.35, base + 4, 1.5, '66718a')
    for y in (262, 286, 308): strut(tx - 15, y, tx + 15, y, 1., '5a647c'); strut(tx - 14, y, tx + 15, y + 22, .8, '4d566c')
    r = np.sqrt(((X - tx) / 21) ** 2 + ((Y - top) / 17) ** 2)
    lit = np.clip(.72 - .42 * (X - tx) / 21 - .30 * (Y - top) / 17, .15, 1)
    over(img, np.clip((1 - r) * 12, 0, 1), C('dfe5ee') * lit[..., None])
    # The pad: a hill of concrete, its deck, and the trench for the fire.
    half = 232 + np.clip(Y - base, 0, None) * 2.6
    hill = step(-1, 1, half - np.abs(X - 478)) * step(base - .6, base + .6, Y) * step(385, 383, Y)
    over(img, hill, ramp((Y - base) / 58, (0, C('8f97a6')), (.06, C('6b7486')), (.5, C('4e566a')), (1, C('343b4e'))) * (.9 + .2 * fbm(X / 12, Y / 5, 83, 4))[..., None])
    for y in np.arange(base + 10, 384, 10): over(img, hill * np.clip(.9 - np.abs(Y - y), 0, 1) * .35, C('1e2434'))
    trench = step(-1, 1, 30 + (Y - base) * .35 - np.abs(X - 480)) * step(base + 3, base + 5, Y) * step(384, 382, Y)
    over(img, trench * .92, ramp((Y - base) / 58, (0, C('161a28')), (1, C('0b0e18'))))
    over(img, box(452, 508, base - 5, base + 4), C('56607a')); over(img, box(452, 508, base - 5, base - 3.4), C('a5aebe'))  # the launch table
    pool = np.exp(-(((X - 480) / 170) ** 2 + ((Y - base) / 10) ** 2))
    light(img, pool * step(base - 1, base, Y) * .34, C('dfe8ff'))
    # The tower beside the stack, its arms and its mast.
    x0, x1, high = 386, 412, 104
    for x in (x0, x1): strut(x, high, x, base, 2.2, 'c0514a')
    strut((x0 + x1) / 2, high, (x0 + x1) / 2, base, 1.2, '7c3a3c')
    for n, y in enumerate(np.arange(high, base, 17)):
        strut(x0 - 2, y, x1 + 2, y, 1.7, 'd0605a'); strut(x0, y, x1, min(y + 17, base), 1., '8c4444'); strut(x1, y, x0, min(y + 17, base), 1., '8c4444')
        over(img, spot(x1 - 3, y + 4, 1., 4), C('fff0c8')); light(img, spot(x1 - 3, y + 4, 7) * .20, C('ffdf9a'))
        if n % 2: over(img, spot(x0 + 4, y + 4, 1., 4), C('fff0c8')); light(img, spot(x0 + 4, y + 4, 6) * .14, C('ffdf9a'))
    over(img, box(x0 - 2, x1 + 2, high - 9, high) * .95, C('8c4444')); strut(399, high - 9, 399, high - 44, 1.6, 'd8dde6')
    strut(x0 - 26, high - 11, x1 + 34, high - 11, 1.8, 'c0514a'); strut(399, high - 24, x1 + 32, high - 11, .9, '9a5050'); strut(399, high - 24, x0 - 24, high - 11, .9, '9a5050')
    over(img, spot(399, high - 45, 1.6, 4), C('ff5a48')); light(img, spot(399, high - 45, 11) * .42, C('ff5040'))
    for y, x in ((157, 466), (212, 452), (262, 452)):  # the arms that reach to it
        strut(x1, y, x, y, 2.2, 'd0605a'); strut(x1, y + 6, x, y + 1, 1.1, '9a5050'); strut(x1, y - 5, x - 10, y, .9, '9a5050')
    light(img, box(x0 - 3, x1 + 3, high, base) * .05, C('dfe8ff'))
    return finish(img, 1.05)


SCENES = {'desert': desert, 'cape': cape, 'pad': pad}
if __name__ == '__main__':
    os.makedirs(f'{sys.argv[1]}/places', exist_ok=True)
    for name in sys.argv[2:] or SCENES:
        style.save(SCENES[name](), f'{sys.argv[1]}/places/{name}.png')
        print(name, flush=True)
