#!/usr/bin/env python3
"""Module art, round 2: ten modules in one merged style, with use states.

Round 1's painting (A) with the greys, colour and contrast of the pixel version (C), the
crisp edges of the model version (B) and blue panels. Drawn for the real grid: nothing
that matters is thinner than about 1 px at 44 px per cell.

    python3 render.py [outdir]      needs numpy, Pillow and ../round1/render.py

States: 'research' and 'commerce' for labs, 'on' for the others, 'off' = Inactive.
"""
import sys
from multiprocessing import Pool
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'round1'))
import importlib.util
_s = importlib.util.spec_from_file_location('round1', Path(__file__).resolve().parent.parent / 'round1/render.py')
R = importlib.util.module_from_spec(_s)
_s.loader.exec_module(R)
F, rgb, rev, ball, box, rod, can, plain, Buf = R.F, R.rgb, R.rev, R.ball, R.box, R.rod, R.can, R.plain, R.Buf

LAMP = {'research': rgb('58d8ff'), 'commerce': rgb('ffb52e'), 'on': rgb('fff0c4'), 'off': rgb('141a2a')}


def style(state, S=256):
    return R.Style(
        'merged', '', S, 128, seam=.018, seamk=.42, vary=.09, greeble=0, state=state,
        white=rgb('d3d8e2'), mid=rgb('9aa4b6'), grey=rgb('8a94a8'), slate=rgb('566179'), dark=rgb('262d42'),
        foil=rgb('dd9a2c'), tube=rgb('aeb7c6'), cell=rgb('1f45b4'), cellline=rgb('86aef2'),
        window=LAMP[state], glow=0. if state == 'off' else 1.25,
        core=rgb('ee6a22'), energy=rgb('f4bd22'), comm=rgb('1f9fe0'), resource=rgb('44b04c'),
        shuttle=rgb('d8423a'), fabrication=rgb('a868d8'), cargo=rgb('d9b98a'), amber=rgb('f5a828'),
        sun=np.array([1., .96, .88], F) * 2.25, fill=np.array([.18, .38, .95], F) * .42,
        amb=np.array([.050, .064, .115], F), softshadow=.012)


# ---------------------------------------------------------------- parts
def skin(st, base, su=(), nv=0, bands=(), patches=(), wins=(), seed=0, metal=0., gloss=.4):
    """Panelled hull. patches: (u0, u1, v0, v1, colour); wins: (u, v, half u, half v), lit by state."""
    def f(u, v, r):
        a = np.broadcast_to(np.asarray(base, F), u.shape + (3,)).copy()
        idx = sum(((u > c).astype(F) for c in su), np.zeros_like(u))
        jv = np.floor((v + 1) * nv / 2) if nv else np.zeros_like(u)
        a *= (1 + 2 * st.vary * (R.hash2(idx, jv, seed) - .5))[..., None]
        for u0, u1, v0, v1, col in patches:
            a[(u > u0) & (u < u1) & (v > v0) & (v < v1)] = col
        line = np.zeros(u.shape, bool)
        for c in su:
            line |= np.abs(u - c) < st.seam / 2
        if nv:
            q = (v + 1) * nv / 2
            line |= (np.abs(q - np.round(q)) * np.pi * r / nv < st.seam / 2) & (np.abs(v) < .9)
        a[line] *= st.seamk
        for u0, u1, col in bands:
            k = (u > u0 - .014) & (u < u1 + .014)
            a[k] = st.dark
            a[(u > u0) & (u < u1)] = col
        em = np.zeros_like(a)
        for wu, wv, hu, hv in wins:
            du, dv = np.abs(u - wu) - hu, (np.abs(v - wv) - hv) * r * np.pi / 2
            a[(du < .02) & (dv < .02)] = st.dark
            k = (du < 0) & (dv < 0)
            a[k] = st.window * .5
            em[k] = st.window * st.glow
        return a, metal, gloss, em
    return f


def port(b, st, cx, cy, side, reach=.30):
    """The standard docking port: flange flush with the cell edge, amber collar behind it."""
    ax, sg = ('x', -1) if side == 'L' else ('x', 1) if side == 'R' else ('y', 1) if side == 'U' else ('y', -1)
    mid, off = (cx, cy) if ax == 'x' else (cy, cx)
    e = mid + sg * .5
    P = lambda *q: [(e - sg * d, r) for d, r in q]
    rev(b, ax, P((reach, .18), (.10, .15)), off, plain(st.slate))
    for d in (.155, .215):
        rev(b, ax, P((d + .015, .178), (d - .015, .178)), off, plain(st.dark))
    rev(b, ax, P((.125, .205), (.062, .222)), off, plain(st.amber, 0, .5))
    rev(b, ax, P((.062, .24), (0, .24)), off, plain(st.white, .1, .5))
    rev(b, ax, P((.012, .241), (0, .241)), off, plain(st.slate))


def disc(b, cx, cy, r, z, col, metal=0., gloss=.4, em=0., bev=.02):
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy)
    e = np.clip((q - (r - bev)) / bev, 0, 1) / np.maximum(q, 1e-4)
    b.put(q < r, np.full_like(q, z), (dx * e, dy * e, np.ones_like(q)), col, metal, gloss, em)


def poly(b, pts, z, col, bev=.03, **k):
    """Convex or concave flat plate with a bevelled rim."""
    inside = np.zeros(b.X.shape, bool)
    dist, gx, gy = np.full(b.X.shape, 9., F), np.zeros_like(b.X), np.zeros_like(b.X)
    for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
        if y0 != y1:
            c = ((y0 > b.Y) != (y1 > b.Y)) & (b.X < (x1 - x0) * (b.Y - y0) / (y1 - y0) + x0)
            inside ^= c
        L2 = (x1 - x0) ** 2 + (y1 - y0) ** 2
        t = np.clip(((b.X - x0) * (x1 - x0) + (b.Y - y0) * (y1 - y0)) / L2, 0, 1)
        dx, dy = x0 + t * (x1 - x0) - b.X, y0 + t * (y1 - y0) - b.Y
        d = np.hypot(dx, dy)
        m = d < dist
        dist[m], gx[m], gy[m] = d[m], dx[m], dy[m]
    e = np.clip(1 - dist / bev, 0, 1) / np.maximum(dist, 1e-4)
    b.put(inside, np.full_like(b.X, z), (gx * e, gy * e, np.ones_like(b.X)), col, **k)


def cupola(b, st, cx, cy, r, z):
    disc(b, cx, cy, r, z, st.slate)
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    ang = (np.arctan2(dy, dx) / (2 * np.pi) + .5) * 6
    pane = (q < .84) & ((np.abs(ang - np.round(ang)) * q * r * 2 * np.pi / 6 > .014) | (q < .36))
    core = q < .36
    a = np.broadcast_to(rgb('1c4a86'), dx.shape + (3,)).copy()
    a[core] = st.window * .5
    em = np.where(core[..., None], st.window * st.glow, 0).astype(F)
    h = np.sqrt(np.maximum(1 - (q * .8) ** 2, .05))
    b.put(pane, z + .01 + r * .4 * h, (dx / r * .8, dy / r * .8, h), a, .35, .95, em)


def lamps(b, st, x0, x1, y0, y1, z):
    """A flat roof light in the state's colour."""
    box(b, x0 - .022, x1 + .022, y0 - .022, y1 + .022, z, st.dark)
    box(b, x0, x1, y0, y1, z + .005, st.window * .5, bev=.001, em=st.window * st.glow)


def dish(b, st, cx, cy, r, z, col):
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    a = np.broadcast_to(np.asarray(col, F), dx.shape + (3,)).copy()
    a[(np.abs(q - .58) * r < st.seam / 2)] *= .55
    b.put(q < 1, z + .35 * r * q * q, (-.75 * dx / r, -.75 * dy / r, np.ones_like(dx)), a, .1, .4)
    b.put((q < 1) & (q > 1 - .028 / r), np.full_like(dx, z + .36 * r), (dx, dy, np.full_like(dx, r)), st.white)
    for t in (.5, 2.6, 4.7):
        rod(b, cx + .85 * r * np.cos(t), cy + .85 * r * np.sin(t), cx, cy, .013, z + r * .5, st.slate)
    ball(b, cx, cy, max(r * .17, .03), plain(st.dark), z + r * .5)


def node(b, st, cx, cy, seed, r=.345, wins=True):
    """Pressure sphere with a darker belt, used by many modules."""
    ball(b, cx, cy, r, skin(st, st.white, su=(cx - .17, cx + .17), nv=4, seed=seed,
                            patches=[(cx - .17, cx + .17, -1, 1, st.mid)],
                            wins=[(cx - .075, -.42, .042, .085), (cx + .075, -.42, .042, .085)] if wins else ()))


# ---------------------------------------------------------------- round 1 modules, revised
def command(st):
    b = Buf(2, 1, st.S)
    for s in 'LUD':
        port(b, st, .5, .5, s)
    port(b, st, 1.5, .5, 'R')
    ball(b, .5, .5, .345, skin(st, st.white, su=(.29, .71), nv=4, seed=1))
    rev(b, 'x', [(.72, .24), (.86, .27)], .5, plain(st.slate))
    rev(b, 'x', can(.86, 1.75, .35, .07), .5,
        skin(st, st.white, su=(1.08, 1.62), nv=4, bands=[(.93, 1.02, st.core)], seed=2,
             patches=[(1.08, 1.62, 0, .5, st.slate), (1.62, 1.8, -1, 1, st.mid)],
             wins=[(x, -.40, .040, .10) for x in (1.155, 1.285, 1.415, 1.545)]))
    cupola(b, st, .5, .5, .20, .30)
    dish(b, st, 1.47, .72, .15, .34, st.white)
    box(b, 1.13, 1.25, .57, .69, .36, st.mid, bev=.02)
    return b


def connector(st):
    b = Buf(2, 1, st.S)
    rev(b, 'x', [(.6, .165), (1.4, .165)], .5, plain(st.slate))
    for x in np.arange(.735, 1.30, .088):
        rev(b, 'x', [(x - .024, .19), (x + .024, .19)], .5, plain(st.tube))
    rev(b, 'x', [(.945, .215), (1.055, .215)], .5, plain(st.dark))
    rev(b, 'x', [(.96, .222), (1.04, .222)], .5, plain(st.core, 0, .4))
    for cx, sides in ((.5, 'LUD'), (1.5, 'URD')):
        for s in sides:
            port(b, st, cx, .5, s, .28)
        ball(b, cx, .5, .27, skin(st, st.white, seed=4))
        disc(b, cx, .5, .13, .272, st.slate)
        disc(b, cx, .5, .085, .28, rgb('1c4a86'), .35, .9)
    return b


def panel(b, st, x0, y0, w, h, tilt):
    """Solar panel on a 1/64 cell grid: frame 1, cells 8, lines 1."""
    n = 64
    box(b, x0, x0 + w / n, y0, y0 + h / n, .02, st.slate, bev=.001)
    i, j = (b.X - x0) * n - 1, (b.Y - y0) * n - 1
    k = (i >= 0) & (i < w - 2) & (j >= 0) & (j < h - 2)
    line = (np.mod(i, 8) < 1) & (i > 1) | (np.mod(j, 8) < 1) & (j > 1)
    a = st.cell * (.72 + .75 * R.hash2(np.floor(i / 8), np.floor(j / 8), x0 * 7 + y0))[..., None]
    a[line] = st.cellline
    b.put(k, np.full_like(b.X, .024), (tilt[0] + (i / w - .5) * .2, tilt[1] + (j / h - .5) * .15, np.ones_like(b.X)),
          a, np.where(line, 0, .25), .7)


def solar(st):
    b = Buf(4, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.23, .91, .32, .06), .5,
        skin(st, st.white, su=(.68,), nv=4, bands=[(.33, .42, st.energy)], seed=11,
             patches=[(.68, 1, -1, 1, st.mid), (.45, .68, 0, .5, st.slate)],
             wins=[(.51, -.40, .035, .10), (.62, -.40, .035, .10)]))
    rev(b, 'y', [(.76, .13), (1.3, .13)], .5, plain(st.slate))
    ball(b, .5, 1.0, .20, plain(st.foil, .3, .6), .02)
    dish(b, st, .5, 1.56, .37, .05, st.foil)
    for y in (.945, 1.055):
        rod(b, .62, y, 3.90, y, .018, .07, st.white)
    for i in range(5):
        x0 = (68 + 37 * i) / 64
        for y0, s in ((2 / 64, -1), (68 / 64, 1)):
            panel(b, st, x0, y0, 35, 58, (.04 * ((i * 7) % 3 - 1), .07 * s))
        x = x0 + 17.5 / 64
        rod(b, x, .86, x, 1.14, .024, .05, st.grey)
        box(b, x - .06, x + .06, .93, 1.07, .10, st.white, bev=.02)
    return b


def telescope(st):
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, 1.5, .5, 'R')
    rev(b, 'x', [(.7, .2), (1.3, .2)], .5, plain(st.slate))
    node(b, st, .5, .5, 21)
    node(b, st, 1.5, .5, 22)
    rev(b, 'x', [(.945, .225), (1.055, .225)], .5, plain(st.dark))
    rev(b, 'x', [(.96, .235), (1.04, .235)], .5, plain(st.energy, 0, .4))
    rev(b, 'y', [(.76, .16), (.90, .12), (1.2, .12)], .5, plain(st.slate), .02)
    rev(b, 'x', can(.09, .44, .28, .06), 1.5, skin(st, st.slate, su=(.27,), nv=3, seed=20), .1)
    rev(b, 'x', [(.42, .34), (.45, .36), (1.80, .36)], 1.50,
        skin(st, st.white, su=(.94, 1.24), nv=4, metal=.12, gloss=.6, seed=23, bands=[(.50, .60, st.energy)],
             patches=[(.94, 1.24, -1, 1, st.mid)]), .10)
    d = b.Y - 1.5
    z = .115 + np.sqrt(np.maximum(.36 ** 2 - d * d, 0))
    for grow, col in ((.03, st.slate), (0, None)):
        cut = (b.X > 1.38 - grow + .5 * np.abs(d)) & (b.X < 1.80) & (np.abs(d) < .30 + grow)
        if col is not None:
            b.put(cut, z, (0 * d, d, np.ones_like(d)), col)
            continue
        a = rgb('1b2846') * (.6 + .9 * (np.mod(b.X, .10) < .03))[..., None]
        g = (np.hypot((b.X - 1.52) * 1.1, d) < .115)[..., None]
        b.put(cut, z + .004, (0 * d, -d * 2, np.ones_like(d)), np.where(g, st.window * .5, a), .2, .7,
              np.where(g, st.window * st.glow * .8, 0))
    box(b, 1.835, 1.91, 1.16, 1.84, .30, st.mid, bev=.02)
    rod(b, 1.78, 1.5, 1.86, 1.5, .025, .30, st.grey)
    return b


def agriculture(st):
    b = Buf(4, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'y', [(.70, .22), (.80, .17), (1.22, .17)], .5, plain(st.slate))
    node(b, st, .5, .5, 31)
    rev(b, 'y', [(.915, .19), (1.025, .19)], .5, plain(st.dark))
    rev(b, 'y', [(.93, .2), (1.01, .2)], .5, plain(st.resource, 0, .4))
    for x in (.33, .67):
        rev(b, 'y', can(1.18, 1.91, .155, .12), x, plain(st.foil, .3, .6))
        rev(b, 'y', [(1.49, .162), (1.57, .162)], x, plain(st.slate))
    rev(b, 'x', [(.62, .115)] + can(3.6, 3.94, .115, .05)[7:], 1.0, plain(st.mid))
    ball(b, 2.5, 1.0, .20, skin(st, st.white, su=(2.5,), seed=35), .02)
    X, Y = b.X, b.Y
    crops = [('3f8a2c', '8fd04a'), ('1f6e34', '4fb04e'), ('b88a24', 'f0cf58'), ('2f8a3c', 'e07038')]
    for i, (cx, cy) in enumerate(((1.76, .5), (3.24, .5), (1.76, 1.5), (3.24, 1.5))):
        L, r = .69, .425
        dx = np.maximum(np.abs(X - cx) - (L - r), 0)
        d = Y - cy
        q = np.hypot(dx, d) / r
        h = np.sqrt(np.maximum(1 - q * q, 0))
        n = (np.sign(X - cx) * dx / r, d / r, np.maximum(h, .05))
        # planting beds: four rows, plants in clumps
        row = np.abs(np.mod(d / .16, 1) - .5) * 2
        t = np.clip(R.noise(X * 11, np.floor(d / .16 + 9) * 5.3, i) * 1.6 - .3, 0, 1)[..., None] * .75
        a = (rgb(crops[i][0]) * (1 - t) + rgb(crops[i][1]) * t) * np.where(row < .62, 1., .12)[..., None]
        fr = np.abs(np.mod(X - cx + .165, .33) - .165) < .013
        fr |= (np.abs(d) < .022)
        em = a * (.35 if st.glow else 0)
        rim = q > .92
        a[fr], em[fr] = st.white, 0
        a[rim], em[rim] = st.mid, 0
        b.put(q < 1, .02 + r * .8 * h, n, a, np.where(fr | rim, 0, .18), np.where(fr | rim, .4, 1.), em)
        y0, y1 = sorted((1.0, cy + (.42 if cy < 1 else -.42)))
        rev(b, 'y', [(y0, .10), (y1, .10)], cx, plain(st.slate), .05)
    return b


# ---------------------------------------------------------------- new modules
def chemical(st):
    """Sphere plus an open rack of three reagent tanks."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.7, .2), (1.0, .2)], .5, plain(st.slate))
    node(b, st, .5, .5, 41)
    rev(b, 'x', [(.80, .215), (.88, .215)], .5, plain(st.energy, 0, .4))
    box(b, .93, 1.90, .11, .24, .16, st.slate, bev=.02)
    box(b, .93, 1.90, .78, .88, .16, st.slate, bev=.02)
    box(b, .90, .99, .11, .88, .20, st.white, bev=.02)
    box(b, 1.84, 1.93, .11, .88, .20, st.white, bev=.02)
    for x, c in ((1.13, rgb('e8c840')), (1.415, rgb('e4e8f0')), (1.70, rgb('3fb8a8'))):
        rev(b, 'y', can(.16, .84, .125, .09), x, plain(c, .05, .7), .10)
        rev(b, 'y', [(.45, .13), (.53, .13)], x, plain(st.dark), .10)
    lamps(b, st, 1.05, 1.78, .135, .205, .24)
    return b


def biology(st):
    """Straight-through lab: a drum with three glazed culture bays."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, 1.5, .5, 'R')
    node(b, st, .47, .5, 43, .32, wins=False)
    cupola(b, st, .47, .5, .13, .29)
    rev(b, 'x', [(.70, .26), (.80, .26)], .5, plain(st.slate))
    rev(b, 'x', can(.78, 1.74, .37, .05), .5, skin(st, st.white, seed=44, patches=[(1.66, 1.8, -1, 1, st.mid)],
                                                   bands=[(.83, .90, st.resource)]))
    for v, h in ((.70, .075), (.44, .10), (.18, .075)):
        y0 = v - .02
        z = np.sqrt(.37 ** 2 - (y0 + h / 2 - .5) ** 2) + .012
        for x in (.96, 1.32):
            box(b, x - .02, x + .32, y0 - .02, y0 + h + .02, z, st.dark, bev=.01)
            t = np.clip(R.noise(b.X * 14, b.Y * 14, 5) * 2 - .5, 0, 1)[..., None]
            leaf = rgb('2f9a4c') * (1 - t) + rgb('9fe070') * t
            lit = v == .44
            box(b, x, x + .30, y0, y0 + h, z + .005, st.window * .5 if lit else leaf, bev=.001, metal=.1, gloss=.9,
                em=st.window * st.glow if lit else leaf * (.35 if st.glow else 0))
    return b


def pharma(st):
    """Vertical tunnel with two centrifuge drums seen end-on."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'U')
    port(b, st, .5, .5, 'D')
    rev(b, 'y', can(.20, .80, .31, .05), .5,
        skin(st, st.white, su=(.35, .65), nv=0, seed=45, patches=[(.35, .65, -1, 1, st.mid)],
                                                   bands=[(.70, .755, st.resource)]))
    lamps(b, st, .34, .66, .455, .545, .32)
    box(b, .74, 1.62, .36, .64, .12, st.slate, bev=.03)
    for cx, cy, r, c in ((1.17, .645, .29, st.white), (1.61, .36, .29, st.white)):
        disc(b, cx, cy, r, .22, st.slate, bev=.03)
        disc(b, cx, cy, r - .045, .26, c, bev=.03)
        q = np.hypot(b.X - cx, b.Y - cy)
        for k in range(6):
            t = k * np.pi / 3 + .3
            disc(b, cx + .155 * np.cos(t), cy + .155 * np.sin(t), .043, .27, st.dark, bev=.005)
            disc(b, cx + .155 * np.cos(t), cy + .155 * np.sin(t), .026, .275, st.resource, bev=.005)
        disc(b, cx, cy, .075, .30, st.window * .5, bev=.01, em=st.window * st.glow)
    return b


def shuttleport(st):
    """Docking tower, service arm and tug, with an orbiter berthed above."""
    b = Buf(4, 4, st.S)
    port(b, st, .5, .5, 'L')
    # tower
    rev(b, 'y', can(.18, .95, .33, .05), .5,
        skin(st, st.white, su=(.42,), seed=51, bands=[(.72, .80, st.shuttle)], patches=[(.1, .42, -1, 1, st.mid)]))
    lamps(b, st, .30, .70, .53, .62, .335)
    box(b, .20, 1.36, .90, 1.52, .22, st.white, bev=.03)
    box(b, .28, .80, .98, 1.44, .24, st.slate, bev=.02)
    for i in range(3):
        lamps(b, st, .36, .72, 1.05 + i * .13, 1.095 + i * .13, .25)
    disc(b, 1.12, 1.21, .17, .27, st.slate)
    disc(b, 1.12, 1.21, .10, .30, st.amber)
    rev(b, 'y', [(1.45, .17), (2.1, .17)], .62, plain(st.slate), .02)
    for y in (1.62, 1.74, 1.86):
        rev(b, 'y', [(y - .025, .195), (y + .025, .195)], .62, plain(st.tube), .02)
    # arm
    rod(b, 1.12, 1.21, 1.85, 1.02, .035, .32, st.white)
    rod(b, 1.85, 1.02, 2.45, 1.42, .030, .34, st.white)
    for x, y in ((1.85, 1.02), (2.45, 1.42)):
        ball(b, x, y, .06, plain(st.amber), .33)
    # tug
    rev(b, 'x', [(.80, .10), (1.2, .10)], .42, plain(st.slate))
    rev(b, 'x', can(1.16, 1.92, .25, .05), .42,
        skin(st, st.white, su=(1.62,), seed=52, bands=[(1.26, 1.34, st.shuttle)], patches=[(1.62, 2, -1, 1, st.mid)],
             wins=[(1.45, -.35, .045, .12)]))
    rev(b, 'x', [(1.90, .10), (1.98, .10), (2.24, .20)], .42, plain(st.dark))
    # orbiter, nose left
    c = 2.42
    for s in (1, -1):
        P = lambda *q: [(x, c + s * y) for x, y in q]
        poly(b, P((1.05, .30), (1.75, .46), (2.38, .62), (3.22, 1.46), (3.74, 1.46), (3.80, .30)), .06, st.white)
        poly(b, P((1.05, .30), (1.75, .46), (2.38, .62), (3.22, 1.46), (3.30, 1.38), (2.50, .52), (1.8, .36)), .064,
             st.dark, bev=.01)
        poly(b, P((3.56, .44), (3.56, 1.44), (3.735, 1.44), (3.775, .44)), .07, st.slate, bev=.015)
        poly(b, P((3.54, .44), (3.54, 1.46), (3.565, 1.46), (3.565, .44)), .075, st.dark, bev=.004)
        poly(b, P((2.86, .72), (2.86, .94), (3.40, .94), (3.40, .72)), .07, st.mid, bev=.01)
    rev(b, 'x', [(.10, .03), (.13, .09), (.22, .17), (.40, .26), (.62, .34), (.85, .38), (3.62, .39), (3.72, .36)], c,
        skin(st, st.white, seed=53, su=(.80, 3.10), patches=[(0, .27, -1, 1, st.dark)]), .06)
    # flight deck glass
    dx, d = b.X - .60, b.Y - c
    q = np.hypot(dx, d)
    ang = np.abs(np.arctan2(d, -dx))
    k = (q > .115) & (q < .225) & (ang < 1.35) & (np.abs(np.mod(ang, .55) - .275) < .22)
    b.put(k, np.full_like(q, .46), (dx, d, np.full_like(q, .3)), rgb('16365c'), .3, .9)
    # open payload bay with radiators and a berthed lab
    box(b, .98, 3.02, c - .30, c + .30, .47, st.slate, bev=.02)
    for i in range(4):
        x = 1.02 + i * .50
        for y0 in (c - .275, c + .135):
            box(b, x, x + .46, y0, y0 + .14, .48, st.tube * 1.1, bev=.015, metal=.25, gloss=.7)
    box(b, .98, 3.02, c - .115, c + .115, .475, st.dark, bev=.01)
    rev(b, 'x', can(1.75, 2.55, .095, .03), c, plain(st.foil, .3, .6), .42)
    # tail: engine pods, fin, bells
    for s in (1, -1):
        rev(b, 'x', [(3.12, .05), (3.22, .13), (3.68, .15), (3.74, .12)], c + s * .22, plain(st.white), .36)
        rev(b, 'x', [(3.70, .07), (3.92, .12)], c + s * .22, plain(st.dark * 1.5), .05)
    rod(b, 3.10, c, 3.82, c, .03, .62, st.slate)
    rev(b, 'x', [(3.70, .07), (3.94, .12)], c, plain(st.dark * 1.5), .15)
    return b


def colony(st):
    """Cargo carrier holding packed habitat drums. The carrier is the frame every cargo module shares."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.24, .42, .36, .03), .5, skin(st, st.white, bands=[(.29, .36, st.cargo)]))
    # payload: rolled habitat sections and one glazed garden end
    for i, x in enumerate((.50, .78, 1.06)):
        rev(b, 'x', can(x, x + .26, .29, .07), .5,
            skin(st, st.white if i != 1 else st.foil, seed=60 + i, wins=[(x + .13, 0, .05, .13)]))
    rev(b, 'x', can(1.36, 1.72, .29, .12), .5, plain(rgb('2f9a4c'), .15, 1.))
    for x in (1.42, 1.54, 1.66):
        rev(b, 'x', [(x - .013, .293), (x + .013, .293)], .5, plain(st.white))
    rev(b, 'x', [(1.33, .30), (1.38, .30)], .5, plain(st.slate))
    # carrier frame
    for y0 in (.08, .83):
        box(b, .38, 1.90, y0, y0 + .09, .30, st.slate, bev=.02)
        for x in (.62, 1.05, 1.48):
            box(b, x, x + .07, y0, y0 + .09, .31, st.cargo, bev=.01)
    rev(b, 'x', can(1.78, 1.92, .40, .03), .5, skin(st, st.mid))
    return b


#  id  name                 build        states
LAB, SUP, FIX = ('research', 'commerce', 'off'), ('on', 'off'), ('on',)
MODULES = {
    'command': (0, 'Command', command, FIX),
    'connector': (8, 'Long Connector', connector, FIX),
    'solar': (9, 'Solar Collector', solar, LAB),
    'chemical': (11, 'Chemical Lab', chemical, LAB),
    'telescope': (12, 'Space Telescope', telescope, LAB),
    'agriculture': (19, 'Agriculture Lab', agriculture, LAB),
    'biology': (20, 'Biology Lab', biology, LAB),
    'pharma': (21, 'Pharmaceutic Lab', pharma, LAB),
    'shuttleport': (22, 'ShuttlePort', shuttleport, LAB),
    'colony': (36, 'Space Colony', colony, FIX),
}


# ---------------------------------------------------------------- output
def lit(b, st, dim=None):
    """Lit, tone-mapped image. dim: 0..1 mask of Inactive modules (or True for all)."""
    c, cov = R.shade(b, st)
    c += R.blur(b.em, .035 * b.S) * .55                      # light spilling from the windows
    img = R.tone(c)
    if dim is not None:
        g = img.mean(-1, keepdims=True) * np.array([.86, .95, 1.15], F)
        img = np.where(np.asarray(dim)[..., None] if dim is not True else True, (img * .45 + g * .55) * .58, img)
    return img, cov


def scale(img, cov, S, px):
    """To px per cell: area average, a thin dark rim, then sharpen."""
    h, w = cov.shape
    size = (round(w / S * px), round(h / S * px))
    a = cov.astype(F)
    ch = [np.asarray(Image.fromarray(x.astype(F)).resize(size, Image.BOX), F)
          for x in (a, *(np.moveaxis(img * a[..., None], -1, 0)))]
    al, c = ch[0], np.stack(ch[1:], -1) / np.maximum(ch[0], 1e-3)[..., None]
    k = max(1, round(px / 64))
    p = np.pad(al, k, mode='edge')
    e = np.minimum.reduce([p[2 * k:, k:-k], p[:-2 * k, k:-k], p[k:-k, 2 * k:], p[k:-k, :-2 * k]])
    rim = (al > .5) & (e < .5)
    soft = R.boxblur(c * al[..., None], k) / np.maximum(R.boxblur(al, k), 1e-3)[..., None]
    c = np.clip(c + .55 * (c - soft), 0, 1)
    c[rim] = c[rim] * .45 + np.array([.02, .03, .07], F)
    return np.concatenate([np.clip(c, 0, 1), al[..., None]], -1)


def slug(key):
    return f"{MODULES[key][0]:02d}-{MODULES[key][1].lower().replace(' ', '-')}"


def sprites(key, state, out):
    st = style(state)
    b = MODULES[key][2](st)
    for k in range(4):
        img, cov = lit(b.rotated(k), st, True if state == 'off' else None)
        R.to_image(scale(img, cov, st.S, 128)).save(out / 'sprites' / f'{slug(key)}-{state}-r{k}.png')
        if k == 0:
            for px in (44, 64):
                R.to_image(scale(img, cov, st.S, px)).save(out / 'small' / f'{slug(key)}-{state}-{px}.png')


# module, column, row (from the bottom) of the anchor cell, rotation, state
STATION = [
    ('command', 4, 6, 0, 'on'), ('connector', 6, 6, 0, 'on'), ('agriculture', 8, 6, 0, 'commerce'),
    ('solar', 3, 6, 2, 'commerce'), ('telescope', 4, 7, 3, 'research'), ('solar', 7, 7, 3, 'off'),
    ('connector', 6, 5, 1, 'on'), ('connector', 6, 3, 1, 'on'), ('shuttleport', 7, 2, 0, 'commerce'),
    ('chemical', 5, 4, 2, 'off'), ('biology', 5, 2, 2, 'research'), ('colony', 3, 2, 2, 'on'),
    ('pharma', 6, 1, 0, 'commerce')]


def station(out):
    S = 192
    big = Buf(12, 12, S)
    dim = np.zeros(big.z.shape, bool)
    for key, x, y, k, state in STATION:
        b = MODULES[key][2](style(state, S)).rotated(k)
        # lower-left corner of the footprint, from the anchor cell and the turn
        lx, ly = {0: (x, y), 1: (x, y + 1 - b.H), 2: (x + 1 - b.W, y + 1 - b.H), 3: (x + 1 - b.W, y)}[k]
        assert lx >= 0 and ly >= 0 and lx + b.W <= 12 and ly + b.H <= 12, key
        r0, c0 = round((12 - ly) * S) - b.z.shape[0], round(lx * S)
        s = np.s_[r0:r0 + b.z.shape[0], c0:c0 + b.z.shape[1]]
        both = (big.z[s] > R.EMPTY + 1) & (b.z > R.EMPTY + 1)
        assert not both.any(), f'{key} overlaps'
        big.paste(b, lx, ly)
        dim[s] |= (b.z > R.EMPTY + 1) & (state == 'off')
    st = style('on', S)
    img, cov = lit(big, st, dim)
    st.out = 64
    bg = R.space(12, 12, S, st) * .8
    for px in (44, 64):
        f = scale(img, cov, S, px)
        back = np.asarray(R.to_image(bg).resize((12 * px, 12 * px), Image.BOX), F) / 255
        R.to_image(f[..., :3] * f[..., 3:] + back * (1 - f[..., 3:])).save(out / f'station-{px}px.png')


def sheet(out):
    """Every module: original, then its states at 128 px per cell, then at true size."""
    old = Image.open(out.parent / 'round1/original-modules.png').convert('L')
    keys = list(MODULES)
    C, pad = 96, 26
    colw = [4 * C + pad] * 4
    rows = [(k, *[s // 128 for s in Image.open(out / 'sprites' / f'{slug(k)}-{MODULES[k][3][0]}-r0.png').size]) for k in keys]
    W = pad + sum(colw) + 4 * 64 + 40 + pad
    sh = Image.new('RGB', (W, 64 + sum(h * C + 34 + pad for _, _, h in rows)), (14, 17, 27))
    d = ImageDraw.Draw(sh)
    x0 = pad
    for t, w in zip(('Original', 'On  /  Research', 'Commerce', 'Inactive', 'True size: 64 and 44 px'), colw + [0]):
        d.text((x0, 20), t, font=R.font(21, True), fill=(235, 238, 245))
        x0 += w
    y = 64
    for k, w, h in rows:
        mid, name, _, states = MODULES[k]
        d.line((pad, y, W - pad, y), fill=(48, 56, 78))
        d.text((pad, y + 6), name, font=R.font(16), fill=(160, 170, 190))
        yy = y + 32
        o = old.crop((mid % 8 * 56, mid // 8 * 56 + 56 - h * 14, mid % 8 * 56 + w * 14, mid // 8 * 56 + 56))
        sh.paste(o.resize((w * C, h * C), Image.NEAREST).convert('RGB'), (pad, yy))
        for s in states:
            col = {'on': 1, 'research': 1, 'commerce': 2, 'off': 3}[s]
            im = Image.open(out / 'sprites' / f'{slug(k)}-{s}-r0.png').resize((w * C, h * C), Image.LANCZOS)
            sh.paste(im, (pad + sum(colw[:col]), yy), im)
        x = pad + sum(colw)
        big, small = (Image.open(out / 'small' / f'{slug(k)}-{states[0]}-{px}.png') for px in (64, 44))
        sh.paste(big, (x, yy), big)
        if h == 1:
            sh.paste(small, (x + 64 * w + 20, yy), small)
        elif w == 2:
            sh.paste(small, (x + 148, yy), small)
        elif h == 4:
            pass
        y += h * C + 34 + pad
    sh.save(out / 'modules.png')


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).parent).resolve()
    for sub in ('sprites', 'small'):
        (out / sub).mkdir(parents=True, exist_ok=True)
    with Pool(8) as p:
        jobs = [p.apply_async(station, (out,))]
        jobs += [p.apply_async(sprites, (k, s, out))
                 for k in sorted(MODULES, key=lambda k: k != 'shuttleport') for s in MODULES[k][3]]
        for q in jobs:
            q.get()
    sheet(out)


if __name__ == '__main__':
    main()
