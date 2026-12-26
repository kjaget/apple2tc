"""The moons, each as a globe on one sheet, in dots of 2 x 2. Lit from the upper left as the places are.

python3 moons.py OUTDIR [NAMES...]
  OUTDIR/moons.png   cells of 256 px, 7 a row
  OUTDIR/moons.inc   the planet and the place of each, by the numbers of the game
With NAMES only OUTDIR/NAME.png of each, to look at.
"""
import argparse
import math
import os
from multiprocessing import get_context

os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')
import numpy as np
from PIL import Image

import bodies as b
import planet as p
import style

F = np.float32
BOX = (-89.5, 89.5, -180, 180)
CELL, ACROSS = 128, 7  # in dots
SUN = np.array([-.66, .44, .61], F) / np.linalg.norm([-.66, .44, .61])


def latlon(P):
    return np.degrees(np.arcsin(np.clip(P[..., 2], -1, 1))), np.degrees(np.arctan2(P[..., 1], P[..., 0]))


def apart(P, la, lo):
    """Degrees from the point at this latitude and longitude."""
    a, o = math.radians(la), math.radians(lo)
    c = P @ np.array([math.cos(a) * math.cos(o), math.cos(a) * math.sin(o), math.sin(a)], F)
    return np.degrees(np.arccos(np.clip(c, -1, 1)))


def one(c, P):
    return np.broadcast_to(p.rgb(c), P.shape)


def over(col, c, k):
    return p.mix(col, one(c, col), np.clip(k, 0, 1))


class Moon:
    """`size` in dots of its half width, `axes` of the ellipsoid, `lump`: how far it is from one.

    `ramp`: dark to light. `stamps` of craters: how many, radii in degrees, how many of them fresh.
    `paint`(col, P, lat, lon) changes the colours, `land`(h, bright, P) the ground. `turn`: the side seen."""

    def __init__(self, size, ramp, seed, stamps=((260, (2.2, 16), .03),), axes=(1, 1, 1), lump=0., relief=1.5, turn=(8, 0, 6), paint=None, land=None,
                 patches=.34, air=None, night=.05, deep=1., contrast=1.):
        self.size, self.ramp, self.seed, self.stamps, self.axes, self.lump = size, ramp, seed, stamps, np.array(axes, F), lump
        self.relief, self.turn, self.paint, self.land, self.patches, self.air = relief, turn, paint, land, patches, air
        self.night, self.deep, self.contrast = night, deep, contrast

    def radius(self, D):
        r = 1 / np.sqrt(((D / self.axes) ** 2).sum(-1))
        if self.lump:
            r = r * (1 + self.lump * (p.fbm(D * 1.35 + self.seed, 3, gain=.5) * 1.5 + .18 * p.fbm(D * 4.2 + self.seed + 5, 3)))
        return r

    def ground(self):
        ppd = 3
        P = b.grid(BOX, ppd)
        h = (.9 * p.fbm(P * 7 + self.seed, 5, gain=.55)).astype(F)
        br = np.zeros(h.shape, F)
        for n, sizes, fresh in self.stamps:
            b.craters(h, br, BOX, ppd, 1., n, sizes, self.seed, fresh=fresh, deep=self.deep)
        if self.land:
            self.land(h, br, P)
        lat = np.radians(np.linspace(BOX[1], BOX[0], h.shape[0], dtype=F))[:, None]
        dy, dx = np.gradient(h)
        # Heights are in units of a degree of the ground, more or less.
        slope = np.stack([dx * ppd / np.maximum(np.cos(lat), .08), -dy * ppd], -1) * .30
        return p.Map(slope, *BOX), p.Map(br, *BOX)

    def render(self, ss=4):
        n = CELL * ss
        slope, bright = self.ground()
        la, lo, roll = (math.radians(v) for v in self.turn)
        f = np.array([math.cos(la) * math.cos(lo), math.cos(la) * math.sin(lo), math.sin(la)], F)  # to the viewer
        r0 = np.array([-math.sin(lo), math.cos(lo), 0], F)
        u0 = np.cross(f, r0)
        right, up = r0 * math.cos(roll) + u0 * math.sin(roll), u0 * math.cos(roll) - r0 * math.sin(roll)
        unit = self.size * ss
        y, x = np.mgrid[0:n, 0:n].astype(F)
        x, y = (x + .5 - n / 2) / unit, -(y + .5 - n / 2) / unit
        flat = x[..., None] * right + y[..., None] * up
        near = x * x + y * y < 1.75 ** 2
        z = np.full(x.shape, np.nan, F)
        inside = lambda Q: np.linalg.norm(Q, axis=-1) < self.radius(Q / np.maximum(np.linalg.norm(Q, axis=-1, keepdims=True), 1e-6))
        if not self.lump and np.ptp(self.axes) == 0:
            d = 1 - x * x - y * y
            z = np.where(d > 0, np.sqrt(np.maximum(d, 0)), np.nan).astype(F)
        else:
            step_ = .04
            at = np.full(x.shape, 1.6, F)
            open_ = near.copy()
            while open_.any() and at.max() > -1.2:
                Q = flat[open_] + at[open_][:, None] * f
                hit = inside(Q)
                k = np.where(open_.ravel())[0]
                z.ravel()[k[hit]] = at.ravel()[k[hit]]
                open_.ravel()[k[hit]] = False
                at -= step_
                if at.max() < -1.0:
                    break
            on = ~np.isnan(z)
            a, c = z[on], z[on] + step_
            for _ in range(7):
                m = (a + c) / 2
                k = inside(flat[on] + m[:, None] * f)
                a, c = np.where(k, m, a), np.where(k, c, m)
            z[on] = a
        on = ~np.isnan(z)
        Q = flat[on] + z[on][:, None] * f
        D = Q / np.linalg.norm(Q, axis=-1, keepdims=True)
        if self.lump or np.ptp(self.axes):
            G = lambda q: np.linalg.norm(q, axis=-1) - self.radius(q / np.linalg.norm(q, axis=-1, keepdims=True))
            g0 = G(Q)
            N = np.stack([(G(Q + np.eye(3, dtype=F)[i] * .012) - g0) / .012 for i in range(3)], -1)
            N /= np.linalg.norm(N, axis=-1, keepdims=True)
        else:
            N = D
        e, north = p.frame(D)
        g = slope(D)
        M = N - (g[..., :1] * e + g[..., 1:] * north) * self.relief * (1 if self.lump else 2.5)
        M /= np.linalg.norm(M, axis=-1, keepdims=True)
        sun = (SUN[0] * right + SUN[1] * up + SUN[2] * f).astype(F)
        t = np.clip(.48 + self.contrast * (self.patches * p.fbm(D * 3.4 + self.seed * 1.7, 5, gain=.58) + .20 * p.fbm(D * 17 + 3, 3) + bright(D)), 0, 1)
        col = p.mix(p.mix(one(self.ramp[0], D), one(self.ramp[1], D), p.step(.02, .5, t)), one(self.ramp[2], D), p.step(.5, .98, t))
        if self.paint:
            lat, lon = latlon(D)
            col = self.paint(col, D, lat, lon)
        lit = np.clip(M @ sun, 0, 1) ** .85 * p.step(-.06, .14, N @ sun)
        lit = lit * 1.06 + self.night * p.step(-.5, .6, N @ sun)
        out = col * lit[..., None]
        if self.air is not None:
            mu = np.clip(N @ f, 0, 1)
            out = out * (.80 + .20 * mu[..., None]) + p.rgb(self.air) * ((1 - mu) ** 2.6 * np.clip(N @ sun + .30, 0, 1) * .75)[..., None]
        img = np.zeros((n, n, 3), F)
        img[on] = out
        a = on.astype(F)
        small = lambda v: v.reshape(CELL, ss, CELL, ss, -1).mean((1, 3))
        alpha = small(a)[..., 0]
        img = small(img) / np.maximum(alpha, .02)[..., None]
        img = style.palette(p.tone(np.where(alpha[..., None] > .02, img, 0), 1.16), 40, .05)
        return np.concatenate([np.clip(img, 0, 1), np.where(alpha > .35, np.clip(alpha * 1.15, 0, 1), 0)[..., None]], -1)


# ---- what is particular to some
def basin(la, lo, r, depth, peak=0.):
    """One large crater, with rings on its floor when `peak` is below 0."""
    def land(h, br, P):
        d = apart(P, la, lo) / r
        w = p.step(1.10, .86, d)
        h[...] = h * (1 - .8 * w) + np.where(d < 1, -depth * (1 - np.minimum(d, 1) ** 2), 0) + .30 * depth * np.where(d < 1, np.exp(-((1 - d) / .12) ** 2), np.maximum(d, 1) ** -4.)
        if peak:
            h += peak * np.exp(-(d / .17) ** 2)
    return land


def moon_paint(col, P, lat, lon):
    seas = [(32, -16, 17), (8, 30, 14), (26, 17, 11), (-20, -38, 13), (16, 58, 9), (-4, 51, 12), (-15, 34, 8), (6, -46, 18), (28, -44, 13), (-11, -22, 10), (55, 2, 9)]
    sea = sum(p.step(1.25, .72, (apart(P, a, o) + 5 * p.fbm(P * 6 + a, 4)) / r) for a, o, r in seas)
    col = over(col, '#6b6a6e', np.clip(sea, 0, 1) * .84)
    for a, o, r in [(-43, -11, 3.4), (9.6, -20, 3.2), (8, -38, 2.2), (-52, 36, 2.6)]:
        d = apart(P, a, o)
        rays = p.step(.05, .5, p.noise(np.stack([P[..., 0] * 9 + a, P[..., 1] * 9, P[..., 2] * 9], -1)) + .35)
        col = over(col, '#f8f2e4', np.exp(-np.maximum(d - r, 0) / (r * 2.4)) * (.35 + .65 * rays) * .85)
    return col


def io_paint(col, P, lat, lon):
    t = .5 + .85 * p.fbm(P * 3.2 + 4, 5, gain=.6)
    col = p.mix(p.mix(one('#b06a18', P), one('#f0cf4a', P), p.step(.18, .52, t)), one('#fdf6c2', P), p.step(.58, .92, t))
    col = over(col, '#8d4a1c', p.step(48, 78, np.abs(lat) + 9 * p.fbm(P * 5, 3)) * .75)
    r = np.random.default_rng(12)
    for i in range(26):  # its volcanoes
        a, o, s = r.uniform(-60, 60), r.uniform(-90, 90), r.uniform(1.6, 5.2)
        d = apart(P, a, o) + 1.4 * p.noise(P * 21 + i)
        if i % 4 == 0:
            col = over(col, '#fff7d8' if i % 8 else '#c8421a', np.exp(-((d - s * 3.0) / (s * .9)) ** 2) * .75)
        col = over(col, '#2a1a10', p.step(s, s * .55, d) * .95)
    return col


def arcs(P, seed, n, wide, wobble=.05, tilt=.55):
    """Long lines that run round the globe, each for a part of its way (0..1)."""
    r = np.random.default_rng(seed)
    k = np.zeros(P.shape[:-1], F)
    for i in range(n):
        a, c = r.normal(size=3), r.normal(size=3)
        a, c = (a / np.linalg.norm(a)).astype(F), (c / np.linalg.norm(c)).astype(F)
        a[0] *= tilt  # so that they cross the side that is seen
        w = wide * r.uniform(.5, 1.5)
        d = np.abs(P @ a - F(r.uniform(-.35, .35)) + F(wobble) * p.noise(P * 3.1 + 7 * i))
        k = np.maximum(k, p.step(w, w * .35, d) * p.step(-.35, .15, P @ c + .15 * p.noise(P * 5 + i)) * F(r.uniform(.5, 1)))
    return k


def canyons(seed, n, wide, depth):
    def land(h, br, P):
        h -= depth * arcs(P, seed, n, wide)
    return land


def cracks(col, P, tint, scale, seed, wide, amount):
    s = p.step(wide, 0, np.abs(p.noise(P * scale + seed))) + .7 * p.step(wide * .8, 0, np.abs(p.noise(P * scale * 1.9 + seed + 9))) + .5 * p.step(wide * .7, 0, np.abs(p.noise(P * scale * 3.3 + seed + 21)))
    return over(col, tint, np.clip(s, 0, 1) * amount)


def europa_paint(col, P, lat, lon):
    col = over(col, '#b98a5e', p.step(.0, .5, p.fbm(P * 2.6 + 8, 4)) * .55)
    col = over(col, '#9c5c38', arcs(P, 4, 34, .013, .06) * .85)
    col = over(col, '#6e3820', arcs(P, 9, 12, .016, .04) * .9)
    return over(col, '#fffaf0', arcs(P, 9, 12, .005, .04) * .8)


def ganymede_paint(col, P, lat, lon):
    old = p.step(-.03, .06, p.fbm(P * 1.9 + 6.5, 3, gain=.45))
    col = p.mix(col, one('#5a4c3e', P) * (.72 + .9 * p.fbm(P * 9, 4)[..., None] * .4 + .25), .88 * old)
    col = over(col, '#efe7d8', arcs(P, 6, 22, .02, .08) * (1 - old) * .55)
    return over(col, '#f4f2ec', p.step(58, 74, np.abs(lat) + 7 * p.fbm(P * 6, 3)) * .60)


def callisto_paint(col, P, lat, lon):
    d = apart(P, 15, -22)
    d = d + 2.2 * p.noise(P * 6)
    rings = p.step(.35, 1, np.sin(d ** .82 * 2.3)) * p.step(44, 14, d) * p.step(6, 10, d) * p.step(-.35, .25, p.noise(P * 7 + 5))
    col = over(col, '#c9b9a0', rings * .38)
    return over(col, '#d8c9b0', p.step(12, 3, d) * .62)


def titan_paint(col, P, lat, lon):
    t = p.fbm(P * np.array([2, 2, 6], F) + 3, 4)
    col = one('#d98a2c', P) * (1 + .16 * t[..., None])
    return over(col, '#a85e1c', p.step(30, 62, lat) * .55)


def enceladus_paint(col, P, lat, lon):
    col = cracks(col, P, '#a8c4d2', 3.4, 7, .045, .55)
    s = p.step(.35, .0, np.abs(np.sin((P[..., 1] * .9 + P[..., 0] * .35 + .10 * p.noise(P * 5)) * 13)))
    return over(col, '#4fa6c8', s * p.step(-34, -56, lat) * .95)


def tethys_paint(col, P, lat, lon):
    return over(col, '#8a8680', p.step(30, 44, apart(P, 5, 60)) * p.step(66, 50, apart(P, 5, 60)) * .25)


def tethys_land(h, br, P):  # its great crater and the long canyon
    basin(28, -34, 17, 4.5, 2.0)(h, br, P)
    line = np.abs(P[..., 1] * .92 - .34 - .28 * P[..., 2] + .05 * p.fbm(P * 7, 3))
    h -= 3.4 * p.step(.055, .02, line)


def dione_paint(col, P, lat, lon):
    w = arcs(P, 31, 14, .05, .10) * (.45 + .75 * np.clip(.5 + p.fbm(P * 9, 4), 0, 1))
    return over(col, '#fbfaf6', w * p.step(-20, 24, lon) * .9)


def rhea_paint(col, P, lat, lon):
    d = apart(P, 14, 22)
    rays = p.step(.0, .5, p.noise(P * 11 + 4) + .3)
    return over(col, '#fbfaf4', np.exp(-np.maximum(d - 4, 0) / 13) * (.35 + .65 * rays) * .9)


def iapetus_paint(col, P, lat, lon):
    d = apart(P, 0, 62) + 13 * p.fbm(P * 4.4 + 2, 5, gain=.6)
    return over(col, '#3a2417', p.step(74, 58, d) * .96)


def iapetus_land(h, br, P):
    lat = latlon(P)[0]
    h += 2.6 * np.exp(-(lat / 1.7) ** 2)  # the ridge round its middle


def hyperion_paint(col, P, lat, lon):
    return over(col, '#4a3222', p.step(.12, .45, p.fbm(P * 8 + 5, 4)) * .55)


def miranda_fields(P):
    """Its patchwork: three fields of grooves, one of them with a bend. How much, and the lines."""
    k, line = np.zeros(P.shape[:-1], F), np.zeros(P.shape[:-1], F)
    wob = .05 * p.noise(P * 5) + .02 * p.noise(P * 13)
    for x, y, a, s, bend in [(-.08, -.16, .50, .36, 1), (.58, .38, -.3, .36, 0), (-.60, .44, .9, .32, 0)]:
        u, v = P[..., 1] - x, P[..., 2] - y
        c, n = math.cos(a), math.sin(a)
        u, v = u * c + v * n, -u * n + v * c
        d = ((np.abs(u) ** 3.2 + np.abs(v * 1.15) ** 3.2) ** (1 / 3.2) + wob).astype(F)
        here = p.step(s, s - .03, d) * (P[..., 0] > 0)
        run = np.abs(u) * .9 + v if bend else d
        k = np.maximum(k, here)
        line = np.where(here > .3, np.sin((run + wob) * 44), line)
    return k, line.astype(F)


def miranda_paint(col, P, lat, lon):
    k, line = miranda_fields(P)
    return over(col, '#75777c', k * (.42 + .24 * line))


def miranda_land(h, br, P):
    k, line = miranda_fields(P)
    h += k * line * 1.1
    canyons(5, 4, .05, 2.2)(h, br, P)


def umbriel_paint(col, P, lat, lon):
    d = apart(P, 58, -14)
    return over(col, '#e6e4de', np.exp(-((d - 8) / 2.6) ** 2) * .95)


def oberon_paint(col, P, lat, lon):
    for a, o, r in [(-16, -14, 6), (22, 26, 4.4), (-34, 30, 3.6), (30, -34, 3.4)]:
        d = apart(P, a, o)
        col = over(col, '#e8dfd2', np.exp(-np.maximum(d - r, 0) / (r * 1.4)) * p.step(-.3, .3, p.noise(P * 12 + a)) * .75)
        col = over(col, '#3c2a24', p.step(r * .75, r * .4, d) * .9)
    return col


def triton_paint(col, P, lat, lon):
    cap = p.step(12, -8, lat + 26 * p.fbm(P * 3.6 + 3, 5, gain=.6))
    col = over(col, '#f0cbbd', cap * .85)
    cells = p.step(.16, .0, np.abs(p.noise(P * 8.5 + 2)))  # the skin of a melon
    col = over(col, '#86a0a4', cells * (1 - cap) * .5)
    dark = p.step(.34, .52, p.noise(P * np.array([4, 6, 11], F) + 31)) * cap  # what its geysers leave
    return over(col, '#6e5450', dark * .7)


def charon_paint(col, P, lat, lon):
    col = over(col, '#7c4030', p.step(46, 68, lat + 6 * p.fbm(P * 6, 4)) * .85)
    return col


def charon_land(h, br, P):  # a belt of canyons
    lat = latlon(P)[0] - 5 + 9 * p.fbm(P * 3 + 2, 4)
    broken = p.step(-.30, .15, p.noise(P * 5 + 8))
    h -= 4.2 * p.step(4.4, 1.6, np.abs(lat)) * broken + 2.6 * p.step(3.2, 1., np.abs(lat - 11)) * (1 - broken)


def phobos_paint(col, P, lat, lon):
    lines = np.sin((P[..., 1] * .5 + P[..., 2] + .06 * p.noise(P * 3)) * 46)
    return over(col, '#4a3d34', p.step(.55, .95, lines) * p.step(20, 46, apart(P, -4, -34)) * .55)


DARK = ('#3a3430', '#6a6058', '#a4988a')
BROWN = ('#3c2c22', '#745846', '#b2927a')
GREY = ('#55524e', '#98948e', '#dedad2')
ICE = ('#a09e9a', '#dcdad4', '#ffffff')


def potato(size, seed, axes, ramp=DARK, turn=(12, 20, 0), lump=.20, n=90):
    return Moon(size, ramp, seed, ((n, (4, 22), .02),), axes, lump, 1.2, turn, patches=.30, night=.07)


# name: planet and place in the game, what it looks like
MOONS = {
    'moon': (2, 3, Moon(61, ('#77726c', '#b4aea4', '#f2ece0'), 3, ((900, (1.0, 6), .02),), turn=(6, 0, 10), paint=moon_paint, relief=1.0, patches=.20)),
    'phobos': (3, 1, Moon(47, ('#4e4038', '#8a7466', '#c4ab98'), 8, ((130, (3, 14), .02),), (1.18, 1.0, .86), .12, 1.3, (4, -10, -12), phobos_paint, basin(-4, -34, 24, 7.), .24, night=.07)),
    'deimos': (3, 2, Moon(41, ('#6a5a4e', '#a18d7c', '#d6c2ae'), 27, ((50, (3, 12), .02),), (1.16, .98, .82), .16, .9, (10, 24, 14), patches=.30, night=.07)),
    'amalthea': (4, 1, Moon(46, ('#532a1e', '#96523a', '#d49a78'), 15, ((80, (4, 20), .03),), (.78, 1.32, .76), .14, 1.2, (8, 0, 12), patches=.40, night=.07)),
    'io': (4, 2, Moon(61, ('#a8741c', '#e6c24a', '#fff6b8'), 2, (), relief=.5, paint=io_paint, turn=(-8, 8, 4))),
    'europa': (4, 3, Moon(59, ('#b8a88e', '#e6dcc8', '#fffaf0'), 5, ((14, (1.4, 4), .3),), relief=.45, paint=europa_paint, patches=.24, turn=(6, -20, 14))),
    'ganymede': (4, 4, Moon(62, ('#6e6152', '#a89a86', '#e6decf'), 7, ((260, (1.4, 5), .16),), relief=.6, paint=ganymede_paint, turn=(4, 12, 8))),
    'callisto': (4, 5, Moon(61, ('#322a24', '#5e5247', '#94866f'), 11, ((800, (1.2, 5), .22),), relief=.6, paint=callisto_paint, patches=.22, turn=(6, -4, 0))),
    'leda': (4, 6, potato(30, 41, (1.1, .95, .88))),
    'himalia': (4, 7, potato(44, 52, (1.12, 1.0, .84), BROWN, lump=.16)),
    'elara': (4, 8, potato(39, 63, (1.0, 1.1, .90), BROWN, (4, 60, 10))),
    'lysithea': (4, 9, potato(33, 74, (1.2, .9, .86), DARK, (20, -40, 24))),
    'ananke': (4, 10, potato(32, 85, (.90, 1.22, .80), BROWN, (0, 10, -24), .26)),
    'carme': (4, 11, potato(35, 96, (1.15, 1.05, .78), ('#40241c', '#7c4a3a', '#ba8468'), (14, 80, 8), .22)),
    'pasiphae': (4, 12, potato(37, 107, (1.0, 1.18, .86), DARK, (-10, 0, 30), .24)),
    'sinope': (4, 13, potato(33, 118, (1.2, 1.0, .74), ('#42281e', '#80523c', '#be906c'), (16, 30, -10), .20)),
    'janus': (5, 1, Moon(43, GREY, 17, ((110, (4, 20), .03),), (1.10, 1.02, .86), .13, 1.3, (8, 30, 10), patches=.24, night=.07)),
    'mimas': (5, 2, Moon(48, ('#77756f', '#b2aea6', '#ece8e0'), 21, ((420, (2.4, 9), .0),), relief=1.35, land=basin(4, -20, 21, 8.5, 5.5), patches=.18, turn=(2, 0, 0))),
    'enceladus': (5, 3, Moon(49, ('#c4cfd6', '#f0f4f6', '#ffffff'), 23, ((60, (2, 6), .0),), relief=.55, paint=enceladus_paint, patches=.18, turn=(-22, 0, 10))),
    'tethys': (5, 4, Moon(53, ('#8c8a86', '#c8c6c0', '#fbfaf6'), 26, ((420, (2, 8), .03),), relief=1.05, paint=tethys_paint, land=tethys_land, patches=.20)),
    'dione': (5, 5, Moon(53, ('#74726e', '#aeaca6', '#e8e6e0'), 29, ((360, (2, 9), .03),), relief=1.0, paint=dione_paint, patches=.24, turn=(4, 6, -10))),
    'rhea': (5, 6, Moon(56, ('#7c7872', '#b4b0a8', '#ece8e0'), 34, ((620, (1.8, 9), .03),), relief=1.05, paint=rhea_paint, patches=.22)),
    'titan': (5, 7, Moon(62, ('#a8641c', '#d98a2c', '#f0b050'), 36, (), relief=.0, paint=titan_paint, air='#ffb040', night=.03)),
    'hyperion': (5, 8, Moon(46, ('#4e3828', '#9a7a5e', '#d8bc9c'), 39, ((420, (5, 15), .0),), (1.24, .94, .80), .18, 1.7, (6, 40, -14), hyperion_paint, patches=.22, night=.06, deep=1.35)),
    'iapetus': (5, 9, Moon(56, ('#9a948a', '#d8d2c6', '#fffaf0'), 43, ((420, (2, 11), .02),), relief=1.0, paint=iapetus_paint, land=iapetus_land, patches=.20, turn=(8, 0, 8))),
    'phoebe': (5, 10, Moon(42, ('#2c2826', '#544e4a', '#968e86'), 47, ((170, (3, 18), .04),), (1.05, 1.0, .93), .11, 1.4, (10, 10, 0), patches=.26, night=.08)),
    'miranda': (6, 1, Moon(49, ('#8a8c8e', '#bcbec0', '#f0f0ee'), 51, ((260, (2, 6), .02),), relief=.9, paint=miranda_paint, land=miranda_land, patches=.18, turn=(0, 0, 12))),
    'ariel': (6, 2, Moon(54, ('#8c8a88', '#c4c0bc', '#f8f4ee'), 54, ((300, (2, 6), .10),), relief=.95, land=canyons(13, 9, .06, 3.0), patches=.22)),
    'umbriel': (6, 3, Moon(54, ('#36363a', '#5c5c60', '#8a8a8c'), 57, ((420, (2, 11), .0),), relief=1.0, paint=umbriel_paint, patches=.18)),
    'titania': (6, 4, Moon(57, ('#645c58', '#a0968e', '#dcd2c8'), 61, ((420, (2, 9), .05),), relief=1.0, land=canyons(40, 5, .06, 4.2), patches=.26)),
    'oberon': (6, 5, Moon(57, ('#584a44', '#92807a', '#cabab0'), 66, ((420, (2, 10), .02),), relief=1.0, paint=oberon_paint, patches=.22)),
    'triton': (7, 1, Moon(60, ('#8a969a', '#b8bebc', '#e4e2da'), 69, ((20, (2, 5), .0),), relief=.7, paint=triton_paint, patches=.20, turn=(-6, 0, 8))),
    'nereid': (7, 2, Moon(37, ('#4c4c4c', '#86848a', '#c8c6c4'), 72, ((90, (4, 18), .02),), (1.14, 1.0, .84), .17, 1.2, (12, 14, 6), patches=.28, night=.07)),
    'charon': (8, 1, Moon(55, ('#5c5a5a', '#96928e', '#d0ccc6'), 77, ((420, (2, 9), .04),), relief=1.0, paint=charon_paint, land=charon_land, patches=.20, turn=(10, 0, 8))),
}


def job(name):
    img = MOONS[name][2].render()
    print(name, flush=True)
    return name, img


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('out')
    ap.add_argument('names', nargs='*')
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    b.rows = p.rows = lambda fn, n, cores=None: fn(0, n)  # one process a moon here
    names = args.names or list(MOONS)
    with get_context('fork').Pool(min(10, len(names))) as pool:
        done = dict(pool.map(job, names, 1))
    big = lambda a: Image.fromarray((a * 255 + .5).astype(np.uint8).repeat(2, 0).repeat(2, 1), 'RGBA')
    if args.names:
        for name in names:
            big(done[name]).save(f'{args.out}/{name}.png')
        raise SystemExit
    rows = (len(names) + ACROSS - 1) // ACROSS
    sheet = Image.new('RGBA', (ACROSS * CELL * 2, rows * CELL * 2))
    with open(f'{args.out}/moons.inc', 'w') as f:
        f.write('// Written by art/backdrops/moons.py: planet, place, half of its size in the cell in px\n')
        for i, name in enumerate(names):
            sheet.paste(big(done[name]), (i % ACROSS * CELL * 2, i // ACROSS * CELL * 2))
            f.write(f'{{{MOONS[name][0]}, {MOONS[name][1]}, {MOONS[name][2].size * 2}}}, // {name}\n')
    sheet.save(f'{args.out}/moons.png', optimize=True)
