"""The pieces of the interface for each look: one image per look, the same layout in all.

A piece is drawn at 2 texels a pixel, 80 px square with 8 px of room round it for a glow or a
shadow, and is stretched in the middle by the game (nine slices). The LARGE ones are 208 px.
python3 pieces.py OUTDIR writes <look>.png, <look>_grain.png and pieces.inc.
"""
import sys

import numpy as np
from PIL import Image

T = 2       # texels a pixel
IN, ROOM = 80, 8
CELL = (IN + 2 * ROOM) * T
WIN_IN = 208
WIN = (WIN_IN + 2 * ROOM) * T
NAMES = ['panel', 'head', 'inset', 'card', 'cardOn', 'button', 'buttonHot', 'buttonDown', 'buttonOff',
         'primary', 'primaryHot', 'primaryDown', 'primaryOff', 'tab', 'tabHot', 'tabOn',
         'track', 'fill', 'seg', 'segOn', 'tile', 'tileHot', 'tileOn', 'bar', 'foot', 'plate', 'lamp', 'field']
LARGE = ['window', 'tank', 'tankFront']  # tank: the vessel behind what is in it, and its shell before it
COLS = 7


def col(h):
    return np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32) / 255


class Pad:
    """One piece: premultiplied colour, coordinates in pixels from its upper left corner."""

    def __init__(self, n=IN):
        m = (n + 2 * ROOM) * T
        a = (np.arange(m) + .5) / T - ROOM
        self.x, self.y = a[None, :] * np.ones((m, 1)), a[:, None] * np.ones((1, m))
        self.n = n
        self.c = np.zeros((m, m, 3), np.float32)
        self.a = np.zeros((m, m), np.float32)

    def box(self, inset=0., r=0., cut=(0, 0, 0, 0)):
        """Distance to a box `inset` px inside the piece, rounded by r; cut: corners tl tr br bl."""
        w = self.n / 2 - inset
        px, py = np.abs(self.x - self.n / 2) - (w - r), np.abs(self.y - self.n / 2) - (w - r)
        d = np.hypot(np.maximum(px, 0), np.maximum(py, 0)) + np.minimum(np.maximum(px, py), 0) - r
        lo, hi = inset, self.n - inset
        for k, (cx, cy, sx, sy) in zip(cut, ((lo, lo, 1, 1), (hi, lo, -1, 1), (hi, hi, -1, -1), (lo, hi, 1, -1))):
            if k:
                d = np.maximum(d, (k - (self.x - cx) * sx - (self.y - cy) * sy) / 2 ** .5)
        return d

    def over(self, rgb, a):
        a = np.clip(a, 0, 1)
        rgb = np.broadcast_to(np.asarray(rgb, np.float32), self.c.shape)
        self.c = rgb * a[..., None] + self.c * (1 - a)[..., None]
        self.a = a + self.a * (1 - a)
        return self

    def fill(self, d, top, bottom=None, a=1., k=1.):
        """Inside of d, from the colour `top` to `bottom`."""
        t = np.clip(self.y / self.n, 0, 1)[..., None] ** k
        c = col(top) if bottom is None else col(top) * (1 - t) + col(bottom) * t
        return self.over(c, np.clip(.5 - d * T, 0, 1) * a)

    def line(self, d, width, c, a=1., at=0.):
        """A line of `width` px whose outer edge is at distance `at`."""
        e = np.abs(d - at + width / 2) - width / 2
        return self.over(col(c), np.clip(.5 - e * T, 0, 1) * a)

    def glow(self, d, size, c, a, inside=False):
        g = np.exp(-(np.maximum(-d if inside else d, 0) / size) ** 1.4) * (d < 0 if inside else d > -.5)
        return self.over(col(c), g * a)

    def edge(self, d, width, light, dark, at=0., r=0.):
        """A bevel: light from the upper left."""
        e = np.abs(d - at + width / 2) - width / 2
        on = np.clip(.5 - e * T, 0, 1)
        gy, gx = np.gradient(d)
        n = np.hypot(gx, gy) + 1e-6
        s = -(gx * .55 + gy * .84) / n  # > 0 towards the light
        return self.over(np.ones(3), on * np.clip(s, 0, 1) * light).over(np.zeros(3), on * np.clip(-s, 0, 1) * dark)

    def dot(self, x, y, r, c, a=1.):
        return self.over(col(c), np.clip(.5 - (np.hypot(self.x - x, self.y - y) - r) * T, 0, 1) * a)


def screw(p, x, y, r=3.6, turn=.6):
    """A quarter-turn fastener."""
    d = np.hypot(p.x - x, p.y - y)
    p.over(np.zeros(3), np.clip(.5 - (d - r - 1.1) * T, 0, 1) * .55)
    t = np.clip((p.y - y + r) / (2 * r), 0, 1)[..., None]
    p.over(col('#aab2b3') * (1 - t) + col('#59615f') * t, np.clip(.5 - (d - r) * T, 0, 1))
    u = (p.x - x) * np.cos(turn) + (p.y - y) * np.sin(turn)
    v = -(p.x - x) * np.sin(turn) + (p.y - y) * np.cos(turn)
    p.over(col('#1c2021'), np.clip(.5 - (np.maximum(np.abs(u) - r * .78, np.abs(v) - .62)) * T, 0, 1))


# ---------------------------------------------------------------- the looks
def flightdeck(name):
    """Painted metal, black glass, key caps, lamps."""
    p = Pad(WIN_IN if name in LARGE else IN)
    if name in ('panel', 'plate'):
        d = p.box(1, 5)
        p.glow(p.box(1, 5), 3.5, '#000000', .55)
        p.fill(d, '#666f72', '#565f62')
        p.edge(d, 1.4, .42, .50)
        p.line(p.box(0, 5.5), 1.0, '#15191a')
        if name == 'panel':
            for i, (x, y) in enumerate(((10, 10), (70, 10), (10, 70), (70, 70))):
                screw(p, x, y, turn=(.5, -.4, 1.2, .2)[i])
    elif name == 'head':
        p.fill(p.box(0, 2), '#1b2022', '#14181a')
        p.edge(p.box(0, 2), 1, .0, .3)
    elif name in ('inset', 'field'):
        d = p.box(0, 4)
        p.over(np.ones(3), np.clip(.5 - np.abs(p.box(-1, 5) + .5) * T, 0, 1) * np.clip((p.y - 40) / 40, 0, 1) * .34)
        p.fill(d, '#080b0c', '#12181a' if name == 'inset' else '#0e1314')
        p.line(d, 1.4, '#000000')
        p.over(np.zeros(3), np.clip(1 - (p.y - 1) / 7, 0, 1) * (d < 0) * .55)
        p.over(np.ones(3), np.clip(.5 - np.abs(p.box(3, 3) + .5) * T, 0, 1) * .035)
    elif name in ('card', 'cardOn'):
        d = p.box(0, 4)
        on = name == 'cardOn'
        if on:
            p.glow(d, 4, '#ffbf52', .40)
        p.fill(d, '#20272a' if on else '#141a1c', '#1a2022' if on else '#101517')
        p.line(d, 1.6 if on else 1.2, '#ffc561' if on else '#000000')
        if not on:
            p.over(np.ones(3), np.clip(.5 - np.abs(p.box(-1, 5) + .5) * T, 0, 1) * np.clip((p.y - 40) / 40, 0, 1) * .25)
    elif name.startswith('button') or name.startswith('primary'):
        big = name.startswith('primary')
        state = name[len('primary' if big else 'button'):]
        d = p.box(0, 5)
        p.fill(d, '#0d1011').line(d, 1, '#000000')
        p.over(np.ones(3), np.clip(.5 - np.abs(p.box(-1, 6) + .5) * T, 0, 1) * np.clip((p.y - 40) / 40, 0, 1) * .28)
        c = {'': ('#ddd8c8', '#bdb7a4'), 'Hot': ('#fbf6e6', '#d9d3bf'), 'Down': ('#aaa593', '#c2bca9'), 'Off': ('#6f7674', '#646b69')}
        b = {'': ('#ff8a3c', '#dd4e14'), 'Hot': ('#ffb066', '#f0661f'), 'Down': ('#c94a14', '#e0601e'), 'Off': ('#5d5650', '#524c47')}
        top, bot = (b if big else c)[state]
        cap = p.box(2.6 if state != 'Down' else 3.2, 4)
        if big and state in ('', 'Hot'):
            p.glow(d, 6, '#ff7a2a', .30 if state == '' else .55)
        p.fill(cap, top, bot)
        if state != 'Off':
            p.edge(cap, 1.5, .55 if state != 'Down' else .15, .38)
            p.over(np.ones(3), (cap < -3) * np.clip(1 - p.y / 34, 0, 1) * .12)
    elif name.startswith('tab'):
        d = p.box(0, 4)
        on = name == 'tabOn'
        if on:
            p.glow(d, 6, '#ffd27a', .42)
        p.fill(d, '#0a0d0e').line(d, 1, '#000000')
        p.over(np.ones(3), np.clip(.5 - np.abs(p.box(-1, 5) + .5) * T, 0, 1) * np.clip((p.y - 40) / 40, 0, 1) * .28)
        top, bot = {'tab': ('#2b3336', '#1e2527'), 'tabHot': ('#414c50', '#2d3639'), 'tabOn': ('#fff3cf', '#ffc85e')}[name]
        cap = p.box(2.4, 3)
        p.fill(cap, top, bot)
        p.edge(cap, 1.2, .5 if on else .22, .30)
    elif name == 'track':
        d = p.box(0, 3)
        p.fill(d, '#040607', '#0c1112').line(d, 1, '#000000')
        p.over(np.ones(3), np.clip(.5 - np.abs(p.box(-1, 4) + .5) * T, 0, 1) * np.clip((p.y - 40) / 40, 0, 1) * .22)
    elif name == 'fill':
        p.fill(p.box(0, 1), '#ffffff', '#c8c8c8')
    elif name in ('seg', 'segOn'):
        d = p.box(0, 4)
        p.fill(d, '#0a0d0e').line(d, 1, '#000000')
        cap = p.box(2.2, 3)
        if name == 'seg':
            p.fill(cap, '#2a3235', '#1f2628').edge(cap, 1.1, .20, .3)
        else:
            p.fill(cap, '#ffffff', '#d4d4d4').edge(cap, 1.2, .5, .25)
    elif name.startswith('tile'):
        d = p.box(0, 4)
        on, hot = name == 'tileOn', name == 'tileHot'
        if on:
            p.glow(d, 4, '#ffbf52', .40)
        p.fill(d, '#262f33' if on or hot else '#12181a', '#1c2326' if on or hot else '#0e1214')
        p.line(d, 1.6 if on else 1., '#ffc561' if on else '#5a666a' if hot else '#000000')
    elif name in ('bar', 'foot'):
        d = p.box(-2, 0)
        p.fill(d, '#4c5558', '#3b4345')
        y = p.y - (IN - 1.5 if name == 'bar' else 1.5)
        p.over(np.zeros(3), np.clip(.5 - (np.abs(y) - 1.0) * T, 0, 1) * .85)
        y2 = p.y - (IN - 3.2 if name == 'bar' else 3.2)
        p.over(np.ones(3), np.clip(.5 - (np.abs(y2) - .5) * T, 0, 1) * (.10 if name == 'bar' else .3))
    elif name == 'lamp':
        r = np.hypot(p.x - 40, p.y - 40)
        p.over(np.zeros(3), np.clip(.5 - (r - 40) * T, 0, 1))
        t = np.clip(r / 34, 0, 1)[..., None]
        p.over(np.ones(3) * (1 - .45 * t ** 2), np.clip(.5 - (r - 33) * T, 0, 1))
        p.over(np.ones(3), np.clip(.5 - (np.hypot(p.x - 30, p.y - 28) - 8) * .2, 0, 1) * .5)
    elif name == 'window':
        n = WIN_IN
        out, inn = p.box(0, 34), p.box(20, 24)
        ring = np.maximum(out, -inn)
        p.fill(ring, '#7c8689', '#5a6467')
        p.edge(out, 1.6, .5, .55)
        g = np.maximum(p.box(15, 27), -inn)
        p.fill(g, '#0c0f10')
        p.line(p.box(15, 27), 1.2, '#000000')
        p.over(np.ones(3), np.clip(.5 - np.abs(inn + .6) * T, 0, 1) * np.clip(p.y / n * 1.4 - .3, 0, 1) * .30)
        p.over(np.zeros(3), np.exp(-(np.maximum(-inn, 0) / 5.) ** 1.2) * (inn < 0) * .75)
        for x, y in ((13, 40), (40, 13), (n - 13, 40), (n - 40, 13), (13, n - 40), (40, n - 13), (n - 13, n - 40), (n - 40, n - 13)):
            screw(p, (x * 1. if x not in (13, n - 13) else (8.5 if x == 13 else n - 8.5)), (y * 1. if y not in (13, n - 13) else (8.5 if y == 13 else n - 8.5)), 2.8, (x + y) * .13)
    elif name == 'tank':
        d = p.box(12, 34)
        p.fill(d, '#050809', '#0d1315')
        p.over(np.zeros(3), np.exp(-(np.maximum(-d, 0) / 9.) ** 1.2) * (d < 0) * .7)
    elif name == 'tankFront':
        out, inn = p.box(0, 46), p.box(14, 32)
        ring = np.maximum(out, -inn)
        p.over(np.zeros(3), np.exp(-(np.maximum(out, 0) / 3.) ** 1.3) * (out > -.5) * .55)
        p.fill(ring, '#8d979a', '#59635f')
        p.edge(out, 1.8, .55, .55)
        p.line(p.box(6.2, 39.8), 1.1, '#2a3032', .8)
        p.over(np.ones(3), np.clip(.5 - np.abs(p.box(7.4, 38.6) + .5) * T, 0, 1) * .16)
        p.line(p.box(12.6, 33.4), 1.8, '#000000', .95)
        p.over(np.zeros(3), np.exp(-(np.maximum(-inn, 0) / 5.) ** 1.2) * (inn < 0) * .50)
        # The light on the glass: a broad stripe at the left and a thin one at the right.
        for x, w, a in ((27, 5.5, .17), (37, 1.6, .10), (WIN_IN - 24, 1.8, .13)):
            stripe = np.maximum(np.abs(p.x - x) - w, p.box(22, 24))
            p.over(np.ones(3), np.clip(.5 - stripe * .9, 0, 1) * a)
    return p


CY, CYD, AM = '#62d8ff', '#1d6488', '#ffb648'


def missioncontrol(name):
    """Lines of light on dark glass."""
    p = Pad(WIN_IN if name in LARGE else IN)
    c1 = (0, 9, 0, 9)
    if name in ('panel', 'plate'):
        d = p.box(.5, 0, c1 if name == 'panel' else (0, 0, 0, 0))
        p.fill(d, '#071a2c', '#04101e', .86)
        p.line(d, 1, CYD, .95)
        corner = np.maximum(np.minimum(np.abs(p.x - .5), np.abs(p.x - IN + .5)), np.minimum(np.abs(p.y - .5), np.abs(p.y - IN + .5))) < 14
        e = np.abs(d + .75) - .75
        p.over(col(CY), np.clip(.5 - e * T, 0, 1) * corner * .95)
        p.glow(d, 3.2, '#1f86b8', .16)
    elif name == 'head':
        d = p.box(0, 0, (0, 0, 9, 0))
        p.fill(d, '#1c5f82', '#154b69')
    elif name in ('inset', 'field'):
        d = p.box(.5, 0)
        p.fill(d, '#020a14', '#03101e', .92)
        p.line(d, 1, '#1a5270' if name == 'inset' else '#2f87ad')
    elif name in ('card', 'cardOn'):
        on = name == 'cardOn'
        d = p.box(.5, 0, (0, 8, 0, 0))
        if on:
            p.glow(d, 4, '#2aa6dc', .34)
        p.fill(d, '#10405c' if on else '#082036', '#0b2c44' if on else '#061829', .92 if on else .74)
        p.line(d, 1.4 if on else 1, CY if on else '#1b567a')
        if on:
            p.over(col(CY), np.clip(.5 - (np.abs(p.x - 2.5) - 2) * T, 0, 1) * (d < 0))
    elif name.startswith('button'):
        d = p.box(.5, 0, (0, 6, 0, 6))
        st = name[6:]
        fill = {'': ('#0d3a55', '#0a2c42'), 'Hot': ('#1d6d96', '#14506f'), 'Down': (CY, '#4bbfe6'), 'Off': ('#071a29', '#061521')}[st]
        if st == 'Hot':
            p.glow(d, 4, '#2aa6dc', .40)
        p.fill(d, *fill, .95)
        p.line(d, 1, {'': '#3a9cc6', 'Hot': '#a5ecff', 'Down': '#d9f7ff', 'Off': '#1b455d'}[st])
    elif name.startswith('primary'):
        d = p.box(.5, 0, (0, 11, 0, 11))
        st = name[7:]
        if st != 'Off':
            p.glow(d, 5, '#ff9a2e', {'': .28, 'Hot': .55, 'Down': .4}[st])
        fill = {'': ('#ffc060', '#f79c2b'), 'Hot': ('#ffe0a0', '#ffb648'), 'Down': ('#e08a1e', '#f0a030'), 'Off': ('#1a1c1e', '#15171a')}[st]
        p.fill(d, *fill)
        p.line(d, 1, '#ffe7bd' if st != 'Off' else '#5a4a30')
    elif name.startswith('tab'):
        d = p.box(.5, 0, (0, 8, 0, 0))
        if name == 'tabOn':
            p.glow(d, 5, '#2aa6dc', .45).fill(d, '#8fe6ff', '#4cc4ee')
        elif name == 'tabHot':
            p.fill(d, '#165376', '#0f3d58').line(d, 1, '#6fd2f5')
        else:
            p.fill(d, '#0a2a40', '#071e2f', .9).line(d, 1, '#1f6184')
    elif name == 'track':
        d = p.box(.5, 0)
        p.fill(d, '#020a13').line(d, 1, '#1b5270')
    elif name == 'fill':
        p.fill(p.box(0, 0), '#ffffff')
    elif name in ('seg', 'segOn'):
        d = p.box(.5, 0)
        if name == 'seg':
            p.fill(d, '#0a2538', '#081d2d').line(d, 1, '#236a8e')
        else:
            p.glow(d, 4, '#ffffff', .22).fill(d, '#ffffff', '#dcdcdc')
    elif name.startswith('tile'):
        on, hot = name == 'tileOn', name == 'tileHot'
        d = p.box(.5, 0, (0, 6, 0, 0))
        if on:
            p.glow(d, 4, '#2aa6dc', .35)
        p.fill(d, '#0f3b55' if on or hot else '#061a2b', '#0b2c42' if on or hot else '#051422', .92)
        p.line(d, 1.5 if on else 1, CY if on else '#4db4dc' if hot else '#184a67')
    elif name in ('bar', 'foot'):
        p.fill(p.box(-2, 0), '#05121f', '#081b2c', .94)
        y = p.y - (IN - 1 if name == 'bar' else 1)
        p.over(col('#3fb4de'), np.clip(.5 - (np.abs(y) - .7) * T, 0, 1))
        p.over(col('#2aa6dc'), np.exp(-np.abs(y) / 2.6) * .30)
    elif name == 'lamp':
        r = np.hypot(p.x - 40, p.y - 40)
        p.over(np.ones(3), np.clip(.5 - (r - 24) * T, 0, 1))
        p.over(np.ones(3), np.clip(.5 - (np.abs(r - 34) - 3) * T, 0, 1) * .55)
    elif name == 'window':
        n = WIN_IN
        d = p.box(4, 0)
        p.line(d, 1, '#3a9cc6', .45)
        near = np.maximum(np.minimum(np.abs(p.x - 4), np.abs(p.x - n + 4)), np.minimum(np.abs(p.y - 4), np.abs(p.y - n + 4))) < 30
        e = np.abs(d + 1.25) - 1.25
        p.over(col(CY), np.clip(.5 - e * T, 0, 1) * near)
    elif name == 'tank':
        p.fill(p.box(9, 27), '#020912', '#03101d', .86)
    elif name == 'tankFront':
        out, inn = p.box(1, 36), p.box(9, 28)
        ring = np.maximum(out, -inn)
        p.glow(out, 5, '#2aa6dc', .30)
        p.fill(ring, '#0f4562', '#0a2f46', .95)
        p.line(out, 1.2, CY, .95)
        p.line(inn, 1.0, '#8fe6ff', .80, at=1.)
        # Rungs, as the hoops of a pressure vessel.
        for y in (WIN_IN * .5 - 34, WIN_IN * .5 + 34):
            p.over(col(CY), np.clip(.5 - (np.abs(p.y - y) - .5) * T, 0, 1) * (ring < 0) * .8)
        for x, w, a in ((21, 3.5, .20), (28, 1.0, .14), (WIN_IN - 18, 1.2, .16)):
            stripe = np.maximum(np.abs(p.x - x) - w, p.box(17, 20))
            p.over(col('#c9f3ff'), np.clip(.5 - stripe * .9, 0, 1) * a)
    return p


OR = '#e4552b'


LOOKS = {'flightdeck': flightdeck, 'missioncontrol': missioncontrol}
# How far the corners reach (px); the rest is stretched.
MARGIN = {'panel': 24, 'plate': 14, 'head': 12, 'inset': 10, 'field': 9, 'card': 14, 'cardOn': 14, 'track': 5, 'fill': 3, 'lamp': 40, 'window': 64, 'tank': 56, 'tankFront': 56}


def straight(c, a):
    """Straight alpha, the colour spread into the clear texels, so that edges stay clean."""
    rgb = c / np.maximum(a, 1e-4)[..., None]
    w = (a > .004).astype(np.float32)
    v = rgb * w[..., None]
    for _ in range(6):
        s, t = v.copy(), w.copy()
        for ax in (0, 1):
            for k in (-1, 1):
                s += np.roll(v, k, ax)
                t += np.roll(w, k, ax)
        grown = s / np.maximum(t, 1e-6)[..., None]
        v = np.where((w > 0)[..., None], v, grown * (t > 0)[..., None])
        w = np.maximum(w, (t > 0).astype(np.float32))
    return np.dstack([np.clip(v, 0, 1), np.clip(a, 0, 1)])


def grain(look, n=256):
    """A tile laid over the panels: paint, or scan lines."""
    r = np.random.default_rng(7)
    a = np.zeros((n, n, 4), np.float32)
    if look == 'missioncontrol':
        y = np.arange(n) % 4
        a[..., 3] = np.where(y < 2, .16, 0)[:, None]
        return a
    v = r.normal(size=(n, n))
    def blur(v, k):
        f = np.fft.fft2(v)
        q = np.fft.fftfreq(n)
        return np.real(np.fft.ifft2(f * np.exp(-(q[:, None] ** 2 + q[None] ** 2) * (k * 6.28) ** 2 / 2)))
    fine, wide = blur(v, 1.1), blur(r.normal(size=(n, n)), 14)
    # Sprayed paint: a fine skin and hardly any clouds, else it looks like concrete.
    v = fine / fine.std() + wide / wide.std() * .22
    a[..., :3] = (v > 0)[..., None]
    a[..., 3] = np.clip(np.abs(v) * .020, 0, .3)
    return a


def main(out):
    rows = -(-len(NAMES) // COLS)
    W, H = max(COLS * CELL, len(LARGE) * WIN), rows * CELL + WIN
    for look, draw in LOOKS.items():
        sheet = np.zeros((H, W, 4), np.float32)
        for i, name in enumerate(NAMES):
            p = draw(name)
            y, x = i // COLS * CELL, i % COLS * CELL
            sheet[y:y + CELL, x:x + CELL] = straight(p.c, p.a)
        for i, name in enumerate(LARGE):
            p = draw(name)
            sheet[rows * CELL:, i * WIN:(i + 1) * WIN] = straight(p.c, p.a)
        Image.fromarray((sheet * 255 + .5).astype(np.uint8)).save(f'{out}/{look}.png', optimize=True)
        Image.fromarray((grain(look) * 255 + .5).astype(np.uint8)).save(f'{out}/{look}_grain.png', optimize=True)
    with open(f'{out}/pieces.inc', 'w') as f:
        f.write('// Written by art/skin/pieces.py: x, y, inner size (px), corner (px); 2 texels a px, 8 px of room.\n')
        for i, name in enumerate(NAMES):
            f.write(f'{{{i % COLS * CELL}, {i // COLS * CELL}, {IN}, {MARGIN.get(name, 12)}}}, // {name}\n')
        for i, name in enumerate(LARGE):
            f.write(f'{{{i * WIN}, {rows * CELL}, {WIN_IN}, {MARGIN[name]}}}, // {name}\n')
    print(W, H, len(NAMES) + len(LARGE), 'pieces')


if __name__ == '__main__':
    main(sys.argv[1])
