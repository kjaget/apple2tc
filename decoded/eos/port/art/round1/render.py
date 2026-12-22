#!/usr/bin/env python3
"""Module art, round 1: five station modules in three styles.

Each module is a small 3D description (surfaces of revolution, boxes, dishes) seen
straight down, drawn into height/normal/colour buffers and then lit. Rotated sprites
are lit after rotating, so the sun stays in the same place on screen.

    python3 render.py [outdir]      needs numpy and Pillow

Module space: x right, y up, 1 unit = 1 grid cell, the anchor cell is (0,0)-(1,1).
Every docking port is `port()`: centred on a cell edge, flange flush with that edge.
"""
import sys
from multiprocessing import Pool
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

F = np.float32
EMPTY = -9.0


def rgb(h):
    """sRGB hex to linear."""
    return np.array([(int(h[i:i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4)], F)


class Style:
    def __init__(self, name, title, S, out, **k):
        self.name, self.title, self.S, self.out = name, title, S, out
        self.__dict__.update(k)


PAINT = Style(
    'concept', 'A  NASA concept painting', 256, 128, seam=0.010, seamk=0.50, vary=0.07, greeble=0,
    white=rgb('efe9dc'), grey=rgb('a9adb0'), dark=rgb('3b4149'), foil=rgb('d9a441'),
    tube=rgb('d8dcdc'), cell=rgb('1c3f86'), cellline=rgb('c79a4a'), window=rgb('ffd894'), glow=0.9,
    core=rgb('e2702a'), energy=rgb('f0b429'), comm=rgb('2f8fc4'), resource=rgb('4c9f50'),
    amber=rgb('f2a93b'), sun=np.array([1.0, .90, .74], F) * 2.05, fill=np.array([.16, .40, .95], F) * .75,
    amb=np.array([.085, .115, .20], F), softshadow=0.035)
MODEL = Style(
    'model', 'B  2001 model work', 256, 128, seam=0.0045, seamk=0.45, vary=0.13, greeble=1,
    white=rgb('d9d9d5'), grey=rgb('9a9b9b'), dark=rgb('2b2d30'), foil=rgb('a89f8d'),
    tube=rgb('c4c4c1'), cell=rgb('181c26'), cellline=rgb('6d7078'), window=rgb('fff0cf'), glow=1.5,
    core=rgb('b0492c'), energy=rgb('b8923a'), comm=rgb('47718c'), resource=rgb('5c7f57'),
    amber=rgb('c98a35'), sun=np.array([1.0, .98, .94], F) * 2.3, fill=np.array([.5, .6, .8], F) * .10,
    amb=np.array([.030, .033, .042], F), softshadow=0.0)
PIXEL = Style(
    'pixel', 'C  16-bit pixel art', 192, 48, seam=0.013, seamk=0.5, vary=0.04, greeble=0,
    white=rgb('e8e8f0'), grey=rgb('9098a8'), dark=rgb('343a50'), foil=rgb('e0a030'),
    tube=rgb('c0c8d8'), cell=rgb('2048b0'), cellline=rgb('80a8f0'), window=rgb('ffe070'), glow=1.2,
    core=rgb('f06820'), energy=rgb('f8c020'), comm=rgb('20a0e0'), resource=rgb('40b048'),
    amber=rgb('f8b030'), sun=np.array([1.0, .95, .85], F) * 1.95, fill=np.array([.25, .35, .9], F) * .45,
    amb=np.array([.09, .10, .19], F), softshadow=0.0)
STYLES = [PAINT, MODEL, PIXEL]


# ---------------------------------------------------------------- helpers
def boxblur(a, r):
    r = int(r)
    if r < 1:
        return a
    for ax in (0, 1):
        pad = [(0, 0)] * a.ndim
        pad[ax] = (r + 1, r)
        c = np.cumsum(np.pad(a, pad, mode='edge'), axis=ax, dtype=np.float64)
        n = a.shape[ax]
        a = ((np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), ax)
              - np.take(c, np.arange(0, n), ax)) / (2 * r + 1)).astype(F)
    return a


def blur(a, r):
    return boxblur(boxblur(a, r), r)


def hash2(i, j, k=0):
    v = np.sin(i * 127.1 + j * 311.7 + k * 74.7) * 43758.5453
    return (v - np.floor(v)).astype(F)


def noise(x, y, k=0):
    i, j = np.floor(x), np.floor(y)
    u, v = x - i, y - j
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return ((hash2(i, j, k) * (1 - u) + hash2(i + 1, j, k) * u) * (1 - v)
            + (hash2(i, j + 1, k) * (1 - u) + hash2(i + 1, j + 1, k) * u) * v)


def fbm(x, y, k=0, o=4):
    return sum(noise(x * 2 ** i, y * 2 ** i, k + i) / 2 ** (i + 1) for i in range(o))


class Buf:
    """Height, normal and material buffers. metal: 0 paint, 1 mirror-like."""
    CH = ('z', 'n', 'alb', 'metal', 'gloss', 'em')

    def __init__(self, W, H, S):
        self.W, self.H, self.S = W, H, S
        h, w = round(H * S), round(W * S)
        self.X, self.Y = np.meshgrid((np.arange(w, dtype=F) + .5) / S,
                                     H - (np.arange(h, dtype=F) + .5) / S)
        self.z = np.full((h, w), EMPTY, F)
        self.n = np.zeros((h, w, 3), F)
        self.alb = np.zeros((h, w, 3), F)
        self.em = np.zeros((h, w, 3), F)
        self.metal = np.zeros((h, w), F)
        self.gloss = np.zeros((h, w), F)

    def put(self, mask, z, n, alb, metal=0., gloss=.3, em=0.):
        m = mask & (z > self.z)
        self.z[m] = z[m]
        nn = np.stack(np.broadcast_arrays(*n), -1).astype(F)
        nn /= np.linalg.norm(nn, axis=-1, keepdims=True) + 1e-9
        self.n[m] = nn[m]
        for ch, v in (('alb', alb), ('em', em)):
            v = np.asarray(v, F)
            getattr(self, ch)[m] = v[m] if v.ndim == 3 else v
        for ch, v in (('metal', metal), ('gloss', gloss)):
            v = np.asarray(v, F)
            getattr(self, ch)[m] = v[m] if v.ndim == 2 else v

    def rotated(self, k):
        """k clockwise quarter turns, the game's rotation number."""
        r = Buf.__new__(Buf)
        r.W, r.H = (self.H, self.W) if k & 1 else (self.W, self.H)
        r.S = self.S
        for ch in self.CH:
            setattr(r, ch, np.rot90(getattr(self, ch), -k).copy())
        for _ in range(k):
            r.n = np.stack([r.n[..., 1], -r.n[..., 0], r.n[..., 2]], -1)
        return r

    def paste(self, o, x, y):
        """Place o with its lower-left corner at (x, y)."""
        h, w = o.z.shape
        r0, c0 = round((self.H - y) * self.S) - h, round(x * self.S)
        s = np.s_[r0:r0 + h, c0:c0 + w]
        m = o.z > self.z[s]
        for ch in self.CH:
            getattr(self, ch)[s][m] = getattr(o, ch)[m]


# ---------------------------------------------------------------- materials
def hull(st, base, su=(), nv=0, bands=(), wins=(), metal=0., gloss=.35, seed=0, du=0.):
    """Panelled skin. u runs along the axis, v is -1..1 around the visible half."""
    def f(u, v, r):
        a = np.broadcast_to(np.asarray(base, F), u.shape + (3,)).copy()
        em = np.zeros_like(a)
        cuts = list(su)
        if du:
            cuts += list(np.arange(np.floor(u.min() / du) * du, u.max() + du, du))
        idx = sum(((u > c).astype(F) for c in cuts), np.zeros_like(u))
        jv = np.floor((v + 1) * nv / 2) if nv else np.zeros_like(u)
        a *= (1 + st.vary * 2 * (hash2(idx, jv, seed) - .5))[..., None]
        for u0, u1, col in bands:
            a[(u > u0) & (u < u1)] = col
        w = st.seam
        line = np.zeros(u.shape, bool)
        for c in cuts:
            line |= np.abs(u - c) < w / 2
        if nv:
            q = (v + 1) * nv / 2
            line |= np.abs(q - np.round(q)) * (np.pi * r / nv) < w / 2
        a[line] *= st.seamk
        for wu, wv, hw, hv in wins:
            d = np.maximum(np.abs(u - wu) / hw, np.abs(v - wv) / hv)
            a[d < 1.45] = st.dark
            a[d < 1] = st.window * .5
            em[d < 1] = st.window * st.glow
        return a, metal, gloss, em
    return f


def plain(col, metal=0., gloss=.3):
    return lambda u, v, r: (np.asarray(col, F), metal, gloss, 0.)


def foil(st, seed=0):
    def f(u, v, r):
        k = .75 + .55 * noise(u * 26, v * 9, seed)
        return st.foil * k[..., None], .55, .6, 0.
    return f


# ---------------------------------------------------------------- shapes
def rev(b, axis, prof, c, mat, z0=0.):
    """Surface of revolution. prof: (position along the axis, radius) points."""
    t, d = (b.X, b.Y - c) if axis == 'x' else (b.Y, b.X - c)
    p = np.array(sorted(prof), F)
    r = np.interp(t, p[:, 0], p[:, 1]).astype(F)
    e = .004
    dr = np.clip((np.interp(t + e, p[:, 0], p[:, 1]) - np.interp(t - e, p[:, 0], p[:, 1])) / (2 * e), -4, 4)
    m = (t >= p[0, 0]) & (t <= p[-1, 0]) & (np.abs(d) < r)
    r = np.maximum(r, 1e-4)
    zz = np.sqrt(np.maximum(r * r - d * d, 0))
    n = (-dr, d / r, zz / r) if axis == 'x' else (d / r, -dr, zz / r)
    v = np.arcsin(np.clip(d / r, -1, 1)) / (np.pi / 2)
    b.put(m, z0 + zz, n, *mat(t, v, r))


def ball(b, cx, cy, r, mat, z0=0., axis='x'):
    a = np.linspace(-np.pi / 2, np.pi / 2, 41)
    c, k = (cx, cy) if axis == 'x' else (cy, cx)
    rev(b, axis, [(c + r * np.sin(q), r * np.cos(q)) for q in a], k, mat, z0)


def can(t0, t1, r, ch=.05):
    """Profile of a cylinder with rounded shoulders."""
    a = np.linspace(0, np.pi / 2, 7)
    return ([(t0 + ch * (1 - np.sin(q)), r - ch * (1 - np.cos(q))) for q in a[::-1]]
            + [(t1 - ch * (1 - np.sin(q)), r - ch * (1 - np.cos(q))) for q in a])


def box(b, x0, x1, y0, y1, z, col, bev=.012, metal=0., gloss=.3, tilt=(0, 0), em=0.):
    X, Y = b.X, b.Y
    m = (X > x0) & (X < x1) & (Y > y0) & (Y < y1)
    nx = (X > x1 - bev).astype(F) - (X < x0 + bev) + tilt[0]
    ny = (Y > y1 - bev).astype(F) - (Y < y0 + bev) + tilt[1]
    b.put(m, np.full_like(X, z), (nx, ny, np.ones_like(X)), col, metal, gloss, em)


def rod(b, x0, y0, x1, y1, r, z, col, metal=.1):
    L = np.hypot(x1 - x0, y1 - y0)
    ux, uy = (x1 - x0) / L, (y1 - y0) / L
    t = np.clip((b.X - x0) * ux + (b.Y - y0) * uy, 0, L)
    dx, dy = b.X - x0 - t * ux, b.Y - y0 - t * uy
    q = np.sqrt(np.maximum(r * r - dx * dx - dy * dy, 0))
    b.put(q > 0, z + q, (dx / r, dy / r, q / r), col, metal, .4)


def dish(b, cx, cy, r, z, st, col):
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    k = .35
    a = np.broadcast_to(np.asarray(col, F), dx.shape + (3,)).copy()
    ang = np.arctan2(dy, dx) * 12 / (2 * np.pi)
    a[(np.abs(ang - np.round(ang)) * q * r * 2 * np.pi / 12 < st.seam / 2) & (q > .25)] *= .75
    a[np.abs(q - .62) * r < st.seam / 2] *= .75
    b.put(q < 1, z + k * r * q * q, (-2 * k * dx / r, -2 * k * dy / r, np.ones_like(dx)), a, .1, .4)
    b.put((q < 1) & (q > .92), np.full_like(dx, z + k * r + .005), (dx, dy, np.full_like(dx, r)), st.white)
    for t in (.5, 2.6, 4.7):
        rod(b, cx + .8 * r * np.cos(t), cy + .8 * r * np.sin(t), cx, cy, .008, z + r * .5, st.grey)
    ball(b, cx, cy, r * .15, plain(st.dark), z + r * .5)


def dome(b, cx, cy, r, z, st, ribs=6):
    """Glazed cupola looking at the viewer."""
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    a = np.broadcast_to(st.white * .9, dx.shape + (3,)).copy()
    em = np.zeros_like(a)
    ang = (np.arctan2(dy, dx) / (2 * np.pi) + .5) * ribs
    pane = (q < .80) & (q > .36) & (np.abs(ang - np.round(ang)) * q * r * 2 * np.pi / ribs > .013)
    pane |= q < .27
    a[pane] = rgb('12283f')
    em[pane] = st.window * .035 * st.glow
    em[pane & (q < .27)] = st.window * .30 * st.glow
    h = np.sqrt(np.maximum(1 - (q * .85) ** 2, .05))
    b.put(q < 1, z + r * .7 * h, (dx / r * .8, dy / r * .8, h), a, np.where(pane, .5, 0), np.where(pane, .95, .3), em)


def port(b, st, cx, cy, side, reach=.30):
    """The standard docking port. side: 'L' 'U' 'R' 'D' of cell centre (cx, cy)."""
    ax, sg = ('x', -1) if side == 'L' else ('x', 1) if side == 'R' else ('y', 1) if side == 'U' else ('y', -1)
    mid, off = (cx, cy) if ax == 'x' else (cy, cx)
    e = mid + sg * .5
    P = lambda *q: [(e - sg * d, r) for d, r in q]
    rev(b, ax, P((reach, .185), (.15, .15), (.10, .15)), off, plain(st.dark * 1.6))
    if st is not PIXEL:
        for d in (.125, .16, .195):
            rev(b, ax, P((d + .009, .165), (d - .009, .165)), off, plain(st.grey))
    rev(b, ax, P((.105, .19), (.062, .215)), off, plain(st.amber, 0, .5))
    rev(b, ax, P((.062, .215), (.055, .235), (.008, .235), (0, .225)), off, plain(st.white, .1, .5))
    if st is not PIXEL:
        for s in (-.15, 0, .15):
            q = ((e - sg * .032), off + s)
            x, y = q if ax == 'x' else q[::-1]
            ball(b, x, y, .012, plain(st.dark), np.sqrt(.235 ** 2 - s * s))


def greebles(b, st, x0, x1, y, r, n, seed, axis='x'):
    """Kit-bashed surface detail for the model style: small boxes and pipes on a hull."""
    if not st.greeble:
        return
    g = np.random.default_rng(seed)
    for _ in range(n):
        u, d = g.uniform(x0, x1), g.uniform(-.8, .8) * r
        w, h = g.choice([.015, .025, .04, .07]), g.choice([.012, .02, .03])
        z = np.sqrt(r * r - d * d) + g.uniform(.006, .02)
        c = st.white * g.uniform(.5, 1.0)
        q = (u - w, u + w, y + d - h, y + d + h)
        if axis == 'y':
            q = (y + d - h, y + d + h, u - w, u + w)
        box(b, *q, z, c, bev=.006, tilt=(0, d / r * .6) if axis == 'x' else (d / r * .6, 0))


# ---------------------------------------------------------------- the modules
def command(st):
    b = Buf(2, 1, st.S)
    for s in 'LUD':
        port(b, st, .5, .5, s)
    port(b, st, 1.5, .5, 'R')
    ball(b, .5, .5, .345, hull(st, st.white, su=(.3, .7), nv=6, seed=1))
    rev(b, 'x', [(.72, .24), (.80, .27), (.86, .27)], .5, plain(st.grey))
    wins = [(x, -.42, .032, .075) for x in (1.10, 1.21, 1.32, 1.43, 1.54)]
    rev(b, 'x', can(.86, 1.74, .345, .07), .5,
        hull(st, st.white, su=(1.01, 1.63), nv=5, bands=[(.925, .985, st.core)], wins=wins, seed=2))
    greebles(b, st, 1.05, 1.6, .5, .345, 26, 5)
    dome(b, .5, .5, .20, .25, st)
    box(b, 1.10, 1.30, .60, .70, .33, st.grey, tilt=(0, .3))
    rod(b, 1.52, .64, 1.52, .78, .014, .33, st.grey)
    dish(b, 1.52, .80, .115, .34, st, st.white)
    return b


def connector(st):
    b = Buf(2, 1, st.S)
    ribs = []
    for x in np.arange(.70, 1.31, .075):
        ribs += [(x, .165), (x + .02, .185), (x + .045, .185), (x + .065, .165)]
    rev(b, 'x', ribs, .5, hull(st, st.tube, seed=3))
    rev(b, 'x', [(.955, .19), (.965, .205), (1.035, .205), (1.045, .19)], .5, plain(st.core, 0, .4))
    for y in (.355, .645):
        rod(b, .62, y, 1.38, y, .012, .13, st.foil * .9, .3)
    for cx, sides in ((.5, 'LUD'), (1.5, 'URD')):
        for s in sides:
            port(b, st, cx, .5, s, .28)
        ball(b, cx, .5, .262, hull(st, st.white, nv=4, su=(cx,), seed=4 + cx))
        q = np.hypot(b.X - cx, b.Y - .5)
        b.put(q < .115, np.full_like(q, .262), ((b.X - cx) * 2, (b.Y - .5) * 2, np.ones_like(q)), st.grey, .1, .4)
        b.put(q < .078, np.full_like(q, .266), ((b.X - cx) * 5, (b.Y - .5) * 5, np.ones_like(q)),
              rgb('12283f'), .5, .95, st.window * .10 * st.glow)
    greebles(b, st, .72, 1.28, .5, .185, 10, 8)
    return b


def blanket(b, st, x0, x1, y0, y1, nx, ny, tilt, z=.02):
    """One solar panel: frame, cells, gold grid lines."""
    box(b, x0, x1, y0, y1, z, st.grey, bev=.01)
    X, Y = b.X, b.Y
    if st is PIXEL:         # whole output pixels: 1 px frame, 8 px cells, 1 px lines
        i, j = np.floor((X - x0) * 48 + .01) - 1, np.floor((Y - y0) * 48 + .01) - 1
        nx, ny = 3, 5
        u, v = i / 8, j / 8
        line = ((i % 8 == 0) & (i > 0)) | ((j % 8 == 0) & (j > 0))
        k = (i >= 0) & (i < 24) & (j >= 0) & (j < 40)
        shine = (np.floor(u) + np.floor(v)) % 4 == 0
        a = np.where(shine[..., None], st.cell * 1.7, st.cell)
    else:
        m = .018
        u, v = (X - x0 - m) / (x1 - x0 - 2 * m) * nx, (Y - y0 - m) / (y1 - y0 - 2 * m) * ny
        a = np.broadcast_to(st.cell, X.shape + (3,)).copy()
        a *= (.8 + .45 * hash2(np.floor(u), np.floor(v), x0 * 7 + y0))[..., None]
        w = st.seam
        line = ((np.abs(u - np.round(u)) * (x1 - x0) / nx < w / 2)
                | (np.abs(v - np.round(v)) * (y1 - y0) / ny < w / 2))
        k = (u > 0) & (u < nx) & (v > 0) & (v < ny)
    a[line] = st.cellline
    # a slight bow makes the reflection run across the sheet
    b.put(k, np.full_like(X, z + .004),
          (tilt[0] + (u / nx - .5) * .16, tilt[1] + (v / ny - .5) * .10, np.ones_like(X)), a,
          np.where(line, .1, .35), .8)


def solar(st):
    b = Buf(4, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.24, .90, .31, .06), .5,
        hull(st, st.white, su=(.44, .74), nv=5, bands=[(.32, .39, st.energy)], seed=11))
    greebles(b, st, .45, .85, .5, .31, 14, 12)
    rev(b, 'y', [(.74, .13), (1.3, .13)], .5, plain(st.grey))
    ball(b, .5, 1.0, .20, foil(st, 3), .02)
    dish(b, .5, 1.55, .36, .05, st, st.foil * 1.05 if st is not MODEL else st.white)
    # truss spine from the gimbal
    for y in (.955, 1.045):
        rod(b, .62, y, 3.92, y, .014 if st is not PIXEL else .018, .07, st.white)
    n = 22 if st is not PIXEL else 0
    for i in range(n):
        x = .72 + i * 3.18 / n
        s = .045 if i % 2 else -.045
        rod(b, x, 1 - s, x + 3.18 / n, 1 + s, .008, .07, st.grey)
    for i in range(5):
        x0 = (51 + 28 * i) / 48
        x1 = x0 + 26 / 48
        for y0, y1, s in ((2 / 48, 44 / 48, -1), (52 / 48, 94 / 48, 1)):
            blanket(b, st, x0, x1, y0, y1, 5, 8, (.03 * ((i * 7) % 3 - 1), .05 * s))
        for x in (x0 + .13, x1 - .13):
            rod(b, x, .86, x, 1.14, .016, .05, st.grey)
        box(b, (x0 + x1) / 2 - .05, (x0 + x1) / 2 + .05, .935, 1.065, .10, st.white)
    return b


def telescope(st):
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, 1.5, .5, 'R')
    rev(b, 'x', [(.7, .2), (1.3, .2)], .5, hull(st, st.tube, du=.075))
    for cx, sd in ((.5, 21), (1.5, 22)):
        ball(b, cx, .5, .345, hull(st, st.white, su=(cx - .19, cx + .19), nv=6, seed=sd,
                                   wins=[(cx - .08, -.45, .03, .06), (cx + .08, -.45, .03, .06)]))
        greebles(b, st, cx - .2, cx + .2, .5, .33, 9, sd)
    rev(b, 'x', [(.965, .215), (.97, .23), (1.03, .23), (1.035, .215)], .5, plain(st.comm, 0, .4))
    # pier and fork mount
    rev(b, 'y', [(.72, .16), (.90, .12), (1.2, .12)], .5, plain(st.grey), .02)
    rev(b, 'y', [(.93, .165), (1.0, .165)], .5, plain(st.dark * 1.5), .02)
    # telescope tube, aperture to the right
    skin = np.array([.66, .69, .72], F) if st is not MODEL else st.white
    prof = can(.09, .42, .27, .06) + [(.421, .335), (.44, .35), (1.80, .36)]
    rev(b, 'x', prof, 1.50, hull(st, skin, su=(.42, .62, .86, 1.10, 1.34), nv=5, metal=.30, gloss=.7,
                                 bands=[(.47, .54, st.comm)], seed=23), .10)
    greebles(b, st, .60, 1.25, 1.5, .37, 18, 24)
    for x in (.40, .74):
        rev(b, 'x', [(x, .372), (x + .045, .372)], 1.5, plain(st.dark * 1.6), .10)
    # opening: the front third of the barrel is cut away to show the baffles and mirror
    d = b.Y - 1.5
    cut = (b.X > 1.40 + .5 * np.abs(d)) & (b.X < 1.80) & (np.abs(d) < .315)
    ringk = .6 + .8 * (np.mod(b.X, .075) < .018)
    a = rgb('26364c') * ringk[..., None]
    g = np.exp(-((b.X - 1.50) ** 2 + d ** 2) / .012)
    b.put(cut, .115 + np.sqrt(np.maximum(.36 ** 2 - d * d, 0)), (np.zeros_like(d), -d * 2.4, np.ones_like(d)), a, .25, .6,
          rgb('58b4f0')[None, None] * (g * .9)[..., None])
    # sunshade door, hinged open
    box(b, 1.835, 1.90, 1.17, 1.83, .30, skin, bev=.016, metal=.2)
    rod(b, 1.78, 1.5, 1.86, 1.5, .02, .30, st.grey)
    return b


def agriculture(st):
    b = Buf(4, 2, st.S)
    port(b, st, .5, .5, 'L')
    ball(b, .5, .5, .345, hull(st, st.white, su=(.3, .7), nv=6, seed=31,
                               wins=[(.42, -.45, .03, .06), (.58, -.45, .03, .06)]))
    greebles(b, st, .3, .7, .5, .33, 9, 32)
    rev(b, 'y', [(.70, .22), (.80, .17), (1.22, .17)], .5, hull(st, st.tube, du=.075))
    rev(b, 'y', [(.93, .185), (.935, .2), (1.0, .2), (1.005, .185)], .5, plain(st.resource, 0, .4))
    # water tanks
    for x in (.33, .67):
        rev(b, 'y', can(1.18, 1.90, .155, .12), x, foil(st, 5) if st is not MODEL else
            hull(st, st.white, su=(1.35, 1.72), nv=3, seed=33))
        rev(b, 'y', [(1.50, .16), (1.55, .16)], x, plain(st.grey))
    # central service trunk
    rev(b, 'x', [(.62, .115)] + can(3.6, 3.94, .115, .05)[7:], 1.0, hull(st, st.tube, du=.16, nv=3, seed=34))
    ball(b, 2.5, 1.0, .20, hull(st, st.white, nv=4, su=(2.5,), seed=35), .02)
    X, Y = b.X, b.Y
    crops = [('5f9e34', 'a8c84a'), ('3f8a3a', '7cc05a'), ('c9a63c', 'e6cf6a'), ('4c9a4a', 'd06a4a')]
    if st is MODEL:
        crops = [('56704a', '8d9a62'), ('4a6a4c', '7f9b70'), ('8f8458', 'b3a878'), ('55704f', '94806a')]
    for i, (cx, cy) in enumerate(((1.76, .5), (3.24, .5), (1.76, 1.5), (3.24, 1.5))):
        L, r = .69, .425
        dx = np.maximum(np.abs(X - cx) - (L - r), 0)
        d = Y - cy
        q = np.hypot(dx, d) / r
        sx = np.sign(X - cx) * dx
        h = np.sqrt(np.maximum(1 - q * q, 0))
        n = (sx / r, d / r, np.maximum(h, .05))
        # crop rows under glass
        c0, c1 = rgb(crops[i][0]), rgb(crops[i][1])
        row = np.abs(np.mod(d / .098, 1) - .5) * 2
        leaf = fbm(X * 24, Y * 24, i) if st is not PIXEL else noise(X * 11, Y * 20, i)
        t = np.clip(leaf * 1.7 - .35, 0, 1)[..., None]
        a = (c0 * (1 - t) + c1 * t) * (.35 + .75 * (row < .72))[..., None]
        path = (np.abs(d) < .035)
        a[path] = st.white * .8
        em = a * (.18 if st is not MODEL else .16)
        em[path] = st.window * (.55 if st is not PIXEL else .3)
        # frame: hoops, keel lines, end ring
        fr = np.abs(np.mod(X - cx + .11, .22) - .11) < (.011 if st is not PIXEL else .013)
        fr |= q > .90
        fr |= np.abs(np.abs(d) - .235) < (.006 if st is not PIXEL else 0)
        a[fr] = st.white
        em[fr] = 0
        b.put(q < 1, .02 + r * .8 * h, n, a, np.where(fr, 0, .22), np.where(fr, .4, 1.), em)
        # link to the trunk
        y0, y1 = sorted((1.0, cy + (.42 if cy < 1 else -.42)))
        rev(b, 'y', [(y0, .10), (y1, .10)], cx, plain(st.grey), .05)
    return b


#        id  name                 game group  size    build        ports (cell, sides)
MODULES = [
    (0, 'Command', 'core', command),
    (8, 'Long Connector', 'core', connector),
    (9, 'Solar Collector', 'energy', solar),
    (12, 'Space Telescope', 'comm', telescope),
    (19, 'Agriculture Lab', 'resource', agriculture),
]


# ---------------------------------------------------------------- lighting
SUN = np.array([-.56, .60, .57], F)
SUN /= np.linalg.norm(SUN)
EARTH = np.array([.45, -.70, .35], F)
EARTH /= np.linalg.norm(EARTH)


def shade(b, st):
    """Linear light, and coverage."""
    z, n, S = b.z, b.n, b.S
    cov = z > EMPTY + 1
    # sun shadow: walk the height field towards the sun
    steps, reach = 60, .95
    sh = np.zeros(z.shape, F)
    h, w = z.shape
    for i in range(1, steps + 1):
        t = reach * (i / steps) ** 1.4
        ox, oy = int(round(t * SUN[0] * S)), int(round(-t * SUN[1] * S))
        r0, r1, c0, c1 = max(0, -oy), min(h, h - oy), max(0, -ox), min(w, w - ox)
        if r0 >= r1 or c0 >= c1:
            continue
        src = z[r0 + oy:r1 + oy, c0 + ox:c1 + ox]
        over = src - (z[r0:r1, c0:c1] + t * SUN[2])
        sh[r0:r1, c0:c1] = np.maximum(sh[r0:r1, c0:c1], np.clip((over - .012) * 60, 0, 1))
    if st.softshadow:
        k = cov.astype(F)
        r = st.softshadow * S / 2
        sh = blur(sh * k, r) / np.maximum(blur(k, r), .05)
    zz = np.where(cov, z, -.30).astype(F)
    ao = np.exp(-3.2 * np.maximum(blur(zz, .05 * S) - zz, 0)) * np.exp(-1.6 * np.maximum(blur(zz, .16 * S) - zz, 0))
    nl = np.maximum(n @ SUN, 0)
    lit = nl * (1 - sh)
    half = SUN + np.array([0, 0, 1], F)
    half /= np.linalg.norm(half)
    p = 8 + 120 * b.gloss ** 2
    sp = np.maximum(n @ half, 0) ** p * (.06 + .9 * b.gloss * (b.metal + .15)) * (1 - sh)
    fe = np.maximum(n @ EARTH, 0) * ao
    dif = b.alb * (1 - .75 * b.metal[..., None])
    c = dif * (lit[..., None] * st.sun / 1.7 + fe[..., None] * st.fill + ao[..., None] * st.amb * 1.6)
    # reflections of a dark sky with the blue Earth low on one side
    rx, ry = 2 * n[..., 2] * n[..., 0], 2 * n[..., 2] * n[..., 1]
    rz = 2 * n[..., 2] ** 2 - 1
    env = (np.clip(-ry * .8 + rx * .4 + .25, 0, 1)[..., None] ** 2 * np.array([.35, .60, 1.0], F) * (st.fill[2] * .8 + .25)
           + np.clip(rx * SUN[0] + ry * SUN[1] + rz * SUN[2], 0, 1)[..., None] ** 5 * st.sun * .55)
    fres = b.metal[..., None] + .04
    c += env * fres * (.35 + b.alb) * ao[..., None]
    c += sp[..., None] * st.sun + b.em
    return c, cov


def tone(c):
    c = np.maximum(c, 0)
    c = c * (2.51 * c + .03) / (c * (2.43 * c + .59) + .14)     # ACES fit
    return np.clip(c, 0, 1) ** (1 / 2.2)


def down(a, k):
    h, w = a.shape[0] // k, a.shape[1] // k
    return a[:h * k, :w * k].reshape((h, k, w, k) + a.shape[2:]).mean((1, 3))


def kuwahara(c, r):
    """Edge-keeping smoothing that leaves flat dabs of colour, like opaque paint."""
    r = int(r)
    m, m2 = boxblur(c, r // 2), boxblur(c * c, r // 2)
    var = (m2 - m * m).sum(-1)
    q = r - r // 2
    best = np.full(var.shape, 1e9, F)
    out = c.copy()
    for ox, oy in ((-q, -q), (q, -q), (-q, q), (q, q), (0, 0)):
        v = np.roll(var, (oy, ox), (0, 1))
        k = v < best
        best[k] = v[k]
        out[k] = np.roll(m, (oy, ox), (0, 1))[k]
    return out


def finish(c, cov, st, bg=None):
    """Lit buffer to an RGBA (or opaque, over bg) float image at the style's output size."""
    a = cov.astype(F)[..., None]
    img = tone(c)
    if st is PAINT:
        w = blur(a, 4)
        pre = kuwahara(img * a, 7) / np.maximum(kuwahara(a.repeat(3, 2), 7), .2)
        h, wd = cov.shape
        Y, X = np.mgrid[0:h, 0:wd].astype(F) / st.S
        br = noise(X * 9 + Y * 5, (Y - X * .6) * 42, 3) * .6 + noise(X * 40, Y * 40, 4) * .4
        img = np.clip(.72 * pre + .28 * img, 0, 1) * (1 + .10 * (br - .5))[..., None]
        img = np.where(w > .02, img, 0)
    if bg is not None:
        img, a = img * a + bg * (1 - a), np.ones_like(a)
    k = st.S // st.out
    al = down(a, k)
    im = down(img * a, k) / np.maximum(al, 1e-4)
    return np.clip(np.concatenate([im, al], -1), 0, 1)


BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], F) / 16 - .47


def pixelate(im, pal):
    """Hard alpha, darkened outline, ordered dither to the shared palette."""
    a = im[..., 3] > .5
    p = np.pad(a, 1, mode='edge')                    # the sprite edge is a docking face, not an outline
    edge = a & ~(p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:])
    c = im[..., :3].copy()
    c[edge] = c[edge] * .42 + np.array([.02, .03, .10], F)
    h, w = a.shape
    c += np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w, None] * .022
    d = ((c[..., None, :] - pal) ** 2 * np.array([.3, .5, .2], F)).sum(-1)
    return np.concatenate([pal[d.argmin(-1)], a[..., None].astype(F)], -1)


PALETTE = np.array([[int(h[i:i + 2], 16) for i in (0, 2, 4)] for h in (
    '0a0c1a 161a30 252b48 3a4264 566084 7a86a6 a0abc4 c4ccdc e2e6ee fbfbf6 '      # hull ramp
    '101c50 16307c 2048ac 3a6cd4 6c9cf0 a8ccfc '                                  # panels, glass
    '0e5c8c 1c94d0 62ccf4 '                                                       # comm
    '4a2410 8a4a14 c07c1c e8ac30 f8d868 fff0b0 '                                  # gold, amber
    '7c2810 c04c18 f07828 f8a868 '                                                # core
    '123c28 1e6434 3c9040 6cbc4c acdc68 '                                         # crops, resource
    '6c6428 a49c3c d0cc5c 9c5034').split()], F) / 255


# ---------------------------------------------------------------- output
def to_image(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))


def space(W, H, S, st, seed=4):
    """Stars and a planet limb behind the station mock-up."""
    h, w = H * S, W * S
    Y, X = np.mgrid[0:h, 0:w].astype(F) / S
    c = np.zeros((h, w, 3), F) + np.array([.018, .022, .045], F)
    c += (np.clip(fbm(X * .35, Y * .35, 9) - .45, 0, 1) * .10)[..., None] * np.array([.5, .6, 1.], F)
    R, px, py = 13., W * .62, H + 10.9
    d = np.hypot(X - px, Y - py)
    land = fbm(X * .9 + 3, Y * 2.2, 20, 5)
    cl = np.clip(fbm(X * 1.3 + 7, Y * 3.6, 40, 5) * 2.6 - 1.15, 0, 1)
    sea = np.array([.05, .15, .34], F) * (.8 + .5 * land)[..., None]
    earth = sea * (1 - cl[..., None]) + np.array([.62, .70, .80], F) * cl[..., None]
    earth *= np.clip(.45 + (d / R) ** 8 * .55, 0, 1)[..., None] * .62
    c = np.where((d < R)[..., None], earth, c)
    c += (np.exp(-np.abs(d - R) * np.where(d < R, 5, 9)) * .42)[..., None] * np.array([.30, .60, 1.], F)
    g = np.random.default_rng(seed)
    dot = S // st.out
    for _ in range(int(W * H * 9)):
        x, y = g.integers(0, w - 8), g.integers(0, h - 8)
        if np.hypot(x / S - px, y / S - py) < R + .15:
            continue
        s = dot * (2 if g.random() < .08 and st is not PIXEL else 1)
        x, y = x // dot * dot, y // dot * dot
        c[y:y + s, x:x + s] += g.random() ** 3 * .8 + .10
    ln = ((X * S) % S < dot) | ((Y * S) % S < dot)        # build grid
    c[ln] = c[ln] * .9 + np.array([.10, .16, .24], F) * .32
    return np.clip(c, 0, 1)


#           module index, column, row (from the bottom), rotation; lower-left of its footprint
STATION = [(0, 4, 3, 0), (1, 6, 3, 0), (4, 8, 3, 0), (2, 0, 2, 2), (3, 3, 4, 3), (1, 6, 1, 1), (2, 7, 1, 0)]


def font(n, bold=False):
    for f in ('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',):
        try:
            return ImageFont.truetype(f, n)
        except OSError:
            return ImageFont.load_default(n)


def sprites(j, i, out):
    """The four rotations of module i in style j."""
    st, (mid, name, _, build) = [PAINT, MODEL, PIXEL][j], MODULES[i]
    b = build(st)
    for k in range(4):
        s = finish(*shade(b.rotated(k), st), st)
        if st is PIXEL:
            s = pixelate(s, PALETTE)
        to_image(s).save(out / 'sprites' / f"{mid:02d}-{name.lower().replace(' ', '-')}-{st.name}-r{k}.png")


def station(j, out):
    """The mock-up: modules docked by the game's rules, lit together."""
    st = [PAINT, MODEL, PIXEL][j]
    big = Buf(12, 6, st.S)
    bufs = [m[3](st) for m in MODULES]
    for i, x, y, k in STATION:
        big.paste(bufs[i].rotated(k), x, y)
    bg = space(12, 6, st.S, st)
    c, cov = shade(big, st)
    if st is PIXEL:
        fg = pixelate(finish(c, cov, st), PALETTE)
        back = down(bg, st.S // st.out)
        back = np.round(back * 15 + np.tile(BAYER, (72, 144))[..., None] * .7) / 15
        mock = to_image(np.where(fg[..., 3:] > .5, fg[..., :3], back))
        mock = mock.resize((mock.width * 3, mock.height * 3), Image.NEAREST)
    else:
        mock = to_image(finish(c, cov, st, bg)[..., :3])
    mock.save(out / f'station-{st.name}.png')


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).parent)
    (out / 'sprites').mkdir(parents=True, exist_ok=True)
    with Pool(8) as p:
        jobs = [p.apply_async(station, (j, out)) for j in range(3)]
        jobs += [p.apply_async(sprites, (j, i, out)) for i in (2, 4, 3, 0, 1) for j in range(3)]
        for q in jobs:
            q.get()
    shown = {st.name: [Image.open(out / 'sprites' / f"{m[0]:02d}-{m[1].lower().replace(' ', '-')}-{st.name}-r0.png")
                       for m in MODULES] for st in STYLES}

    # comparison sheet: one row per module, original then the three styles
    ref = out / 'original-modules.png'
    C, pad, lab = 128, 28, 34
    cols = 4
    sizes = [(im.width // 128, im.height // 128) for im in shown['concept']]
    colw = 4 * C + pad
    H = 70 + sum(h * C + lab + pad for _, h in sizes)
    sheet = Image.new('RGB', (cols * colw + pad, H), (14, 17, 27))
    d = ImageDraw.Draw(sheet)
    for j, t in enumerate(['Original (Apple II)'] + [s.title for s in STYLES]):
        d.text((pad + j * colw, 22), t, font=font(24, True), fill=(235, 238, 245))
    y = 70
    orig = Image.open(ref).convert('L') if ref.exists() else None
    for i, (w, h) in enumerate(sizes):
        d.line((pad, y, sheet.width - pad, y), fill=(48, 56, 78))
        d.text((pad, y + 8), f'{MODULES[i][1]}   {w}x{h}', font=font(17), fill=(160, 170, 190))
        yy = y + lab
        if orig:
            mid = MODULES[i][0]
            o = orig.crop(((mid % 8) * 56, (mid // 8) * 56 + 56 - h * 14, (mid % 8) * 56 + w * 14, (mid // 8) * 56 + 56))
            sheet.paste(o.resize((w * C, h * C), Image.NEAREST).convert('RGB'), (pad, yy))
        for j, st in enumerate(STYLES):
            s = shown[st.name][i]
            s = s.resize((w * C, h * C), Image.NEAREST if st is PIXEL else Image.LANCZOS)
            sheet.paste(s, (pad + (j + 1) * colw, yy), s)
        y += h * C + lab + pad
    sheet.save(out / 'compare.png')


if __name__ == '__main__':
    main()
