#!/usr/bin/env python3
"""Module art, round 3: round 2 made less cartoony, with some of round 1 B's detail back.

Same shapes and states as round 2. Softer outlines and quieter colours; two weights of panel
line; bolts, handrails, truss lattice and small hull equipment, kept to one patch per hull so
the rest stays calm. Everything that carries meaning is still at least 1 px at 44 px per cell;
the fine detail is there for 64 px and up and blends into the shading below that.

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

LAMP = {'research': rgb('ff4fc8'), 'commerce': rgb('4fe070'), 'on': rgb('fff0c4'), 'off': rgb('141a2a')}


def style(state, S=256):
    return R.Style(
'merged', '', S, 128, seam=.014, seamk=.45, fine=.007, finek=.70, vary=.09, greeble=0, state=state,
        white=rgb('d6d8dc'), mid=rgb('a3a9b4'), grey=rgb('8b92a0'), slate=rgb('565e70'), dark=rgb('262a38'),
        foil=rgb('c48f3c'), tube=rgb('b2b7c0'), cell=rgb('1f429f'), cellline=rgb('7d9cd6'),
        window=LAMP[state], glow=0. if state == 'off' else 1.15,
        core=rgb('d8602a'), energy=rgb('dcab2c'), comm=rgb('2b8fc4'), resource=rgb('479a50'),
        shuttle=rgb('c0403a'), fabrication=rgb('9565bd'), cargo=rgb('c9ae88'), amber=rgb('de9a34'),
        sun=np.array([1., .97, .91], F) * 2.3, fill=np.array([.24, .40, .85], F) * .30,
        amb=np.array([.048, .056, .085], F), softshadow=.012)


# ---------------------------------------------------------------- parts
def skin(st, base, su=(), nv=0, bands=(), patches=(), wins=(), seed=0, metal=0., gloss=.4, flat=()):
    """Panelled hull. patches: (u0, u1, v0, v1, colour); wins: (u, v, half u, half v), lit by state.

    flat: windows as (u, d, half u, half d), d being the distance from the axis as seen. A row of
    these is straight on a sphere too, where a row at one v curves with the hull."""
    def f(u, v, r):
        a = np.broadcast_to(np.asarray(base, F), u.shape + (3,)).copy()
        idx = sum(((u > c).astype(F) for c in su), np.zeros_like(u))
        jv = np.floor((v + 1) * nv / 2) if nv else np.zeros_like(u)
        a *= (1 + 2 * st.vary * (R.hash2(idx, jv, seed) - .5))[..., None]
        fu, fv = np.floor(u / .11), np.floor((v + 1) * 4)
        a *= (1 + .11 * (R.hash2(fu, fv, seed + 7) - .5))[..., None]
        for u0, u1, v0, v1, col in patches:
            a[(u > u0) & (u < u1) & (v > v0) & (v < v1)] = col
        q = (v + 1) * 4
        fine = np.abs(u / .11 - np.round(u / .11)) * .11 < st.fine / 2
        fine |= (np.abs(q - np.round(q)) * np.pi * r / 8 < st.fine / 2) & (np.abs(v) < .9)
        a[fine] *= st.finek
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
        panes = [(np.abs(u - wu) - hu, (np.abs(v - wv) - hv) * r * np.pi / 2) for wu, wv, hu, hv in wins]
        if flat:
            d = r * np.sin(v * np.pi / 2)
            panes += [(np.abs(u - wu) - hu, np.abs(d - wd) - hd) for wu, wd, hu, hd in flat]
        for du, dv in panes:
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
    for d in (.145, .175, .205, .235):
        rev(b, ax, P((d + .009, .176), (d - .009, .176)), off, plain(st.tube))
    rev(b, ax, P((.125, .205), (.062, .222)), off, plain(st.amber, 0, .5))
    rev(b, ax, P((.062, .24), (0, .24)), off, plain(st.white, .1, .5))
    rev(b, ax, P((.012, .241), (0, .241)), off, plain(st.slate))
    for q in (-.15, 0, .15):
        x, y = (e - sg * .036, off + q) if ax == 'x' else (off + q, e - sg * .036)
        ball(b, x, y, .013, plain(st.dark), np.sqrt(.24 ** 2 - q * q))


def on_hull(axis, c, u, d):
    return (u, c + d) if axis == 'x' else (c + d, u)


def kit(b, st, axis, c, r, u0, u1, d0, d1, seed, fill=.5, z0=0.):
    """Hull equipment: boxes on a regular grid inside one patch, some places left empty."""
    g = np.random.default_rng(seed)
    nu, nd = max(1, round((u1 - u0) / .085)), max(1, round((d1 - d0) / .07))
    pu, pd = (u1 - u0) / nu, (d1 - d0) / nd
    for i in range(nu):
        for j in range(nd):
            if g.random() > fill:
                continue
            w, h = pu * g.choice([.5, .8, 1.]), pd * g.choice([.4, .75])
            u, d = u0 + i * pu, d0 + j * pd
            dm = d + h / 2
            z = z0 + np.sqrt(max(r * r - dm * dm, 0)) + g.choice([.012, .022])
            t = dm / r * .8
            (x0, y0), (x1, y1) = on_hull(axis, c, u, d), on_hull(axis, c, u + w, d + h)
            box(b, x0, x1, y0, y1, z, [st.white * .92, st.mid, st.mid, st.grey][g.integers(4)], bev=.008,
                tilt=(0, t) if axis == 'x' else (t, 0))


def rail(b, st, axis, c, r, u0, u1, d, z0=0.):
    """Handrail along a hull, on short posts."""
    z = z0 + np.sqrt(r * r - d * d)
    for u in np.linspace(u0, u1, max(2, round((u1 - u0) / .14) + 1)):
        x, y = on_hull(axis, c, u, d)
        box(b, x - .012, x + .012, y - .012, y + .012, z + .018, st.grey, bev=.004)
    rod(b, *on_hull(axis, c, u0, d), *on_hull(axis, c, u1, d), .008, z + .022, st.foil)


def truss(b, st, x0, x1, c, h, n, z):
    """Lattice between two rails."""
    p = (x1 - x0) / n
    for i in range(n):
        k = h if i % 2 else -h
        rod(b, x0 + i * p, c - k, x0 + (i + 1) * p, c + k, .009, z, st.grey)


def tiles(b, col, pitch, k, seed):
    """Flat colour with thin joints, for wings and radiators."""
    i, j = b.X / pitch, b.Y / pitch
    a = col * (1 + .10 * (R.hash2(np.floor(i), np.floor(j), seed) - .5))[..., None]
    a[(np.abs(i - np.round(i)) * pitch < .0035) | (np.abs(j - np.round(j)) * pitch < .0035)] *= k
    return a.astype(F)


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
    pane = (q < .84) & ((np.abs(ang - np.round(ang)) * q * r * 2 * np.pi / 6 > .014) | (q < .30))
    core = q < .30
    a = np.broadcast_to(rgb('1b3a62'), dx.shape + (3,)).copy()
    a[core] = st.window * .5
    em = np.where(core[..., None], st.window * st.glow, 0).astype(F)
    h = np.sqrt(np.maximum(1 - (q * .8) ** 2, .05))
    b.put(pane, z + .01 + r * .4 * h, (dx / r * .8, dy / r * .8, h), a, .35, .95, em)


def lamps(b, st, x0, x1, y0, y1, z, n=1):
    """A flat roof light in the state's colour, in n panes."""
    box(b, x0 - .022, x1 + .022, y0 - .022, y1 + .022, z, st.dark)
    p = (x1 - x0) / n
    for i in range(n):
        g = .011 if n > 1 else 0
        box(b, x0 + i * p + g, x0 + (i + 1) * p - g, y0, y1, z + .005, st.window * .5, bev=.001,
            em=st.window * st.glow)


def dish(b, st, cx, cy, r, z, col):
    """Antenna bowl from above: two rings on the bowl, thin feed struts, a small feed horn where they meet."""
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    a = np.broadcast_to(np.asarray(col, F), dx.shape + (3,)).copy()
    for ring in (.40, .70):
        a[np.abs(q - ring) * r < max(st.fine, .035 * r) / 2] *= .74
    t = np.arctan2(dy, dx) * 12 / (2 * np.pi)
    a[(np.abs(t - np.round(t)) * q * r * np.pi / 6 < st.fine / 2) & (q > .25)] *= .7
    zb = z + .35 * r * np.maximum(q * q, .17)                    # flat in the middle, over the arm that carries the dish
    b.put(q < 1, zb, (-.75 * dx / r, -.75 * dy / r, np.ones_like(dx)), a, .1, .4)
    b.put((q < 1) & (q > 1 - .028 / r), np.full_like(dx, z + .36 * r), (dx, dy, np.full_like(dx, r)), st.white)
    w = max(.005, .016 * r)
    lift = .008 + (.012 + .03 * r) * (1 - q)                     # the struts stay close to the bowl: a strut is a wall
    for t in (.5, 2.6, 4.7):                                     # to the shadow pass, and a high one throws a blade
        ux, uy = np.cos(t), np.sin(t)
        s, e = dx * ux + dy * uy, dx * uy - dy * ux
        c = np.sqrt(np.maximum(w * w - e * e, 0))
        b.put((s > 0) & (s < .92 * r) & (np.abs(e) < w), zb + lift + c, (uy * e / w, -ux * e / w, c / w), st.slate, .1, .4)
    ball(b, cx, cy, max(r * .10, .02), plain(st.slate), z + .02 + .09 * r)


def node(b, st, cx, cy, seed, r=.345, wins=True):
    """Pressure sphere with a darker belt, used by many modules.

    Its windows are one straight strip of three panes, to one side. The hull equipment is on the same
    line as the strip: boxes above or below a lit strip read as eyes over a mouth."""
    ball(b, cx, cy, r, skin(st, st.white, su=(cx - .17, cx + .17), nv=4, seed=seed,
                            patches=[(cx - .17, cx + .17, -1, 1, st.mid)],
                            flat=[(cx + k, 0, .028, .034) for k in (.07, .14, .21)] if wins else ()))
    if wins:
        kit(b, st, 'x', cy, r, cx - .21, cx - .02, -.05, .05, seed, .8)
    else:
        kit(b, st, 'x', cy, r, cx - .13, cx + .13, .03, .17, seed, .55)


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
             patches=[(1.08, 1.62, -.16, .27, st.grey), (1.62, 1.8, -1, 1, st.mid)],
             wins=[(x, -.42, .036, .085) for x in (1.13, 1.235, 1.34, 1.445, 1.55)]))
    kit(b, st, 'x', .5, .35, 1.12, 1.60, -.075, .13, 5, .5)
    rail(b, st, 'x', .5, .35, 1.12, 1.58, -.135)
    cupola(b, st, .5, .5, .20, .30)
    dish(b, st, 1.47, .72, .15, .34, st.white)
    box(b, 1.13, 1.25, .57, .69, .36, st.mid, bev=.02)
    return b


def connector(st):
    b = Buf(2, 1, st.S)
    rev(b, 'x', [(.6, .165), (1.4, .165)], .5, plain(st.slate))
    for x in np.arange(.735, 1.30, .066):
        rev(b, 'x', [(x - .018, .19), (x + .018, .19)], .5, plain(st.tube))
    for d in (-.115, .115):
        rod(b, .62, .5 + d, 1.38, .5 + d, .012, .165, st.foil)
    rev(b, 'x', [(.945, .215), (1.055, .215)], .5, plain(st.dark))
    rev(b, 'x', [(.96, .222), (1.04, .222)], .5, plain(st.core, 0, .4))
    for cx, sides in ((.5, 'LUD'), (1.5, 'URD')):
        for s in sides:
            port(b, st, cx, .5, s, .28)
        ball(b, cx, .5, .27, skin(st, st.white, su=(cx - .15, cx + .15), nv=4, seed=4))
        disc(b, cx, .5, .13, .272, st.slate)
        disc(b, cx, .5, .085, .28, rgb('1b3a62'), .35, .9)
    return b


def panel(b, st, x0, y0, w, h, tilt):
    """Solar panel on a 1/64 cell grid: frame 1, cells 8, lines 1; each cell split by a finer line."""
    n = 64
    box(b, x0, x0 + w / n, y0, y0 + h / n, .02, st.slate, bev=.001)
    i, j = (b.X - x0) * n - 1, (b.Y - y0) * n - 1
    k = (i >= 0) & (i < w - 2) & (j >= 0) & (j < h - 2)
    line = (np.mod(i, 8) < 1) & (i > 1) | (np.mod(j, 8) < 1) & (j > 1)
    a = st.cell * (.82 + .42 * R.hash2(np.floor(i / 8), np.floor(j / 8), x0 * 7 + y0))[..., None]
    half = (np.abs(np.mod(i, 8) - 4.5) < .22) | (np.abs(np.mod(j, 8) - 4.5) < .22)
    a[half] = a[half] * .72 + st.cellline * .12
    a[line] = a[line] * .45 + st.cellline * .55
    b.put(k, np.full_like(b.X, .024), (tilt[0] + (i / w - .5) * .2, tilt[1] + (j / h - .5) * .15, np.ones_like(b.X)),
          a, np.where(line, 0, .25), .7)


def solar(st):
    b = Buf(4, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.23, .91, .32, .06), .5,
        skin(st, st.white, su=(.68,), nv=4, bands=[(.33, .42, st.energy)], seed=11,
             patches=[(.68, 1, -1, 1, st.mid), (.45, .68, -.1, .45, st.grey)],
             wins=[(.51, -.40, .035, .10), (.62, -.40, .035, .10)]))
    kit(b, st, 'x', .5, .32, .47, .67, -.03, .18, 12, .6)
    rev(b, 'y', [(.76, .13), (1.3, .13)], .5, plain(st.slate))
    ball(b, .5, 1.0, .20, plain(st.foil, .3, .6), .02)
    dish(b, st, .5, 1.56, .37, .05, st.foil)
    for y in (.945, 1.055):
        rod(b, .62, y, 3.90, y, .016, .07, st.white)
    truss(b, st, .70, 3.90, 1.0, .05, 30, .06)
    for i in range(5):
        x0 = (68 + 37 * i) / 64
        for y0, s in ((2 / 64, -1), (68 / 64, 1)):
            panel(b, st, x0, y0, 35, 58, (.04 * ((i * 7) % 3 - 1), .07 * s))
        x = x0 + 17.5 / 64
        for k in (-.14, .14):
            rod(b, x + k, .87, x + k, 1.13, .013, .05, st.grey)
        box(b, x - .06, x + .06, .93, 1.07, .10, st.white, bev=.02)
    return b


def telescope(st):
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, 1.5, .5, 'R')
    rev(b, 'x', [(.7, .2), (1.3, .2)], .5, plain(st.slate))
    node(b, st, .5, .5, 21)
    node(b, st, 1.5, .5, 22, wins=False)                         # one sphere with windows: two would be a pair of eyes
    rev(b, 'x', [(.945, .225), (1.055, .225)], .5, plain(st.dark))
    rev(b, 'x', [(.96, .235), (1.04, .235)], .5, plain(st.energy, 0, .4))
    rev(b, 'y', [(.76, .16), (.90, .12), (1.2, .12)], .5, plain(st.slate), .02)
    rev(b, 'x', can(.09, .44, .28, .06), 1.5, skin(st, st.slate, su=(.27,), nv=3, seed=20), .1)
    rev(b, 'x', [(.42, .34), (.45, .36), (1.80, .36)], 1.50,
        skin(st, st.white, su=(.94, 1.24), nv=4, metal=.12, gloss=.6, seed=23, bands=[(.50, .60, st.energy)],
             patches=[(.94, 1.24, -1, 1, st.mid)]), .10)
    kit(b, st, 'x', 1.5, .36, .97, 1.22, -.16, .10, 24, .5, .10)
    rail(b, st, 'x', 1.5, .36, .66, 1.34, .21, .10)
    for x in (.70, 1.70):
        rev(b, 'x', [(x, .368), (x + .03, .368)], 1.5, plain(st.slate), .10)
    d = b.Y - 1.5
    z = .115 + np.sqrt(np.maximum(.36 ** 2 - d * d, 0))
    for grow, col in ((.03, st.slate), (0, None)):
        cut = (b.X > 1.38 - grow + .5 * np.abs(d)) & (b.X < 1.80) & (np.abs(d) < .30 + grow)
        if col is not None:
            b.put(cut, z, (0 * d, d, np.ones_like(d)), col)
            continue
        a = rgb('1b2846') * (.6 + .9 * (np.mod(b.X, .066) < .018))[..., None]
        b.put(cut, z + .004, (0 * d, -d * 2, np.ones_like(d)), a, .2, .7)   # dark inside: baffle rings, no light
    ball(b, 1.593, 1.5, .05, plain(rgb('1b3a62'), .35, .9), .464)  # the secondary mirror on its ring: only the sun's glint
    lamps(b, st, .755, .915, 1.465, 1.535, .465, 3)                # the state shows on the body, not in the optics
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
        rev(b, 'y', can(1.18, 1.91, .155, .12), x, skin(st, st.foil, nv=2, seed=33, metal=.3, gloss=.6))
        rev(b, 'y', [(1.49, .162), (1.57, .162)], x, plain(st.slate))
    rev(b, 'x', [(.62, .115)] + can(3.6, 3.94, .115, .05)[7:], 1.0, skin(st, st.mid, seed=34))
    ball(b, 2.5, 1.0, .20, skin(st, st.white, su=(2.5,), seed=35), .02)
    X, Y = b.X, b.Y
    crops = [('4a7a34', '93b858'), ('2f6638', '5f9e58'), ('9c8038', 'd8c06a'), ('4a7a40', 'c07a4a')]
    for i, (cx, cy) in enumerate(((1.76, .5), (3.24, .5), (1.76, 1.5), (3.24, 1.5))):
        L, r = .69, .425
        dx = np.maximum(np.abs(X - cx) - (L - r), 0)
        d = Y - cy
        q = np.hypot(dx, d) / r
        h = np.sqrt(np.maximum(1 - q * q, 0))
        n = (np.sign(X - cx) * dx / r, d / r, np.maximum(h, .05))
        # planting beds: four rows, plants in clumps
        row = np.abs(np.mod(d / .107, 1) - .5) * 2
        t = np.clip(R.fbm(X * 15, Y * 15, i) * 1.8 - .4, 0, 1)[..., None] * .85
        a = (rgb(crops[i][0]) * (1 - t) + rgb(crops[i][1]) * t) * np.where(row < .66, 1., .25)[..., None]
        fr = np.abs(np.mod(X - cx + .11, .22) - .11) < .009
        fr |= np.abs(d) < .026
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
    """Sphere plus an open rack of process plant: a reactor drum, a column under it and a receiver, piped together."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.7, .2), (1.0, .2)], .5, plain(st.slate))
    node(b, st, .5, .5, 41)
    rev(b, 'x', [(.80, .215), (.88, .215)], .5, plain(st.energy, 0, .4))
    box(b, .93, 1.90, .11, .24, .16, st.slate, bev=.02)
    box(b, .93, 1.90, .78, .88, .16, st.slate, bev=.02)
    box(b, .90, .99, .11, .88, .20, st.white, bev=.02)
    box(b, 1.84, 1.93, .11, .88, .20, st.white, bev=.02)
    rev(b, 'x', can(1.03, 1.61, .17, .11), .605,                 # reactor drum
        skin(st, st.white, su=(1.20, 1.45), nv=4, seed=46, gloss=.5, bands=[(1.275, 1.365, rgb('cdb04a'))]), .08)
    box(b, 1.105, 1.175, .57, .64, .255, st.mid, bev=.014)       # its manway
    rail(b, st, 'x', .605, .17, 1.42, 1.56, .09, .08)
    rev(b, 'x', [(1.03, .052), (1.61, .052)], .335, plain(st.tube, .4, .7), .10)   # column, in flanged lengths
    for x in (1.03, 1.17, 1.31, 1.45, 1.588):
        rev(b, 'x', [(x, .068), (x + .022, .068)], .335, plain(st.slate), .10)
    rev(b, 'y', can(.27, .80, .098, .08), 1.735,                 # receiver
        skin(st, st.white, su=(.42,), nv=2, seed=47, gloss=.5, bands=[(.565, .655, rgb('4a9c94'))]), .10)
    rod(b, 1.02, .855, 1.82, .855, .014, .19, st.foil)           # header, and the lines down from it
    for x, y in ((1.14, .64), (1.735, .78)):
        rod(b, x, y, x, .855, .011, .225, st.foil)
    for x in (1.30, 1.56):
        box(b, x, x + .05, .83, .88, .215, st.grey, bev=.008)
    rod(b, 1.60, .335, 1.70, .335, .018, .135, st.tube)
    lamps(b, st, 1.05, 1.78, .135, .205, .24, 6)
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
    rail(b, st, 'x', .5, .37, .96, 1.62, .135)
    rail(b, st, 'x', .5, .37, .96, 1.62, -.135)
    for v, h in ((.70, .075), (.44, .10), (.18, .075)):
        y0 = v - .02
        z = np.sqrt(.37 ** 2 - (y0 + h / 2 - .5) ** 2) + .012
        for x in (.96, 1.32):
            box(b, x - .02, x + .32, y0 - .02, y0 + h + .02, z, st.dark, bev=.01)
            t = np.clip(R.noise(b.X * 14, b.Y * 14, 5) * 2 - .5, 0, 1)[..., None]
            leaf = rgb('3a7a48') * (1 - t) + rgb('8fbc70') * t
            lit = v == .44
            box(b, x, x + .30, y0, y0 + h, z + .005, st.window * .5 if lit else leaf, bev=.001, metal=.1, gloss=.9,
                em=st.window * st.glow if lit else leaf * (.35 if st.glow else 0))
            for k in (.1, .2):
                box(b, x + k - .008, x + k + .008, y0, y0 + h, z + .008, st.slate, bev=.001)
    return b


def pharma(st):
    """Vertical tunnel with two centrifuge drums seen end-on."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'U')
    port(b, st, .5, .5, 'D')
    rev(b, 'y', can(.20, .80, .31, .05), .5,
        skin(st, st.white, su=(.35, .65), nv=0, seed=45, patches=[(.35, .65, -1, 1, st.mid)],
                                                   bands=[(.70, .755, st.resource)]))
    kit(b, st, 'y', .5, .31, .26, .42, -.13, .13, 47, .6)
    rail(b, st, 'y', .5, .31, .25, .66, .22)
    lamps(b, st, .34, .66, .47, .55, .32, 3)
    box(b, .74, 1.62, .36, .64, .12, st.slate, bev=.03)
    for cx, cy, r, c in ((1.17, .645, .29, st.white), (1.61, .36, .29, st.white)):
        disc(b, cx, cy, r, .22, st.slate, bev=.03)
        disc(b, cx, cy, r - .045, .26, c, bev=.03)
        for t in np.arange(16) * np.pi / 8:
            disc(b, cx + (r - .022) * np.cos(t), cy + (r - .022) * np.sin(t), .009, .235, st.tube, bev=.004)
        q = np.hypot(b.X - cx, b.Y - cy)
        for k in range(6):
            t = k * np.pi / 3 + .3
            disc(b, cx + .155 * np.cos(t), cy + .155 * np.sin(t), .043, .27, st.dark, bev=.005)
            disc(b, cx + .155 * np.cos(t), cy + .155 * np.sin(t), .026, .275, st.tube, bev=.005)
        disc(b, cx, cy, .085, .29, st.dark, bev=.01)
        disc(b, cx, cy, .062, .30, st.window * .5, bev=.01, em=st.window * st.glow)
    return b


def shuttleport(st):
    """Docking tower, service arm and tug, with an orbiter berthed above."""
    b = Buf(4, 4, st.S)
    port(b, st, .5, .5, 'L')
    # tower
    rev(b, 'y', can(.18, .95, .33, .05), .5,
        skin(st, st.white, su=(.42,), seed=51, bands=[(.72, .80, st.shuttle)], patches=[(.1, .42, -1, 1, st.mid)]))
    lamps(b, st, .30, .70, .54, .615, .335, 4)
    kit(b, st, 'y', .5, .33, .23, .40, -.20, .20, 54, .55)
    box(b, .20, 1.36, .90, 1.52, .22, tiles(b, st.white, .145, .6, 55), bev=.03)
    kit(b, st, 'x', 1.21, 9., .84, .93, -.26, .26, 56, .7, -8.78)
    kit(b, st, 'x', 1.21, 9., .97, 1.32, .20, .27, 57, .7, -8.78)
    box(b, .28, .80, .98, 1.44, .24, st.slate, bev=.02)
    for i in range(3):
        lamps(b, st, .36, .72, 1.05 + i * .13, 1.095 + i * .13, .25, 4)
    disc(b, 1.12, 1.21, .17, .27, st.slate)
    disc(b, 1.12, 1.21, .10, .30, st.amber)
    rev(b, 'y', [(1.45, .17), (2.1, .17)], .62, plain(st.slate), .02)
    for y in (1.60, 1.68, 1.76, 1.84, 1.92):
        rev(b, 'y', [(y - .018, .195), (y + .018, .195)], .62, plain(st.tube), .02)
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
    kit(b, st, 'x', .42, .25, 1.40, 1.60, .02, .15, 62, .6)
    # orbiter, nose left
    c = 2.42
    for s in (1, -1):
        P = lambda *q: [(x, c + s * y) for x, y in q]
        poly(b, P((1.05, .30), (1.75, .46), (2.38, .62), (3.22, 1.46), (3.74, 1.46), (3.80, .30)), .06, tiles(b, st.white, .12, .72, 58))
        poly(b, P((1.05, .30), (1.75, .46), (2.38, .62), (3.22, 1.46), (3.30, 1.38), (2.50, .52), (1.8, .36)), .064,
             st.dark, bev=.01)
        poly(b, P((3.56, .44), (3.56, 1.44), (3.735, 1.44), (3.775, .44)), .07, tiles(b, st.grey, .12, .7, 59), bev=.015)
        poly(b, P((3.56, .93), (3.56, .945), (3.77, .945), (3.77, .93)), .076, st.dark, bev=.004)
        poly(b, P((3.54, .44), (3.54, 1.46), (3.565, 1.46), (3.565, .44)), .075, st.dark, bev=.004)
        poly(b, P((2.86, .72), (2.86, .94), (3.40, .94), (3.40, .72)), .064, tiles(b, st.mid, .055, .75, 60), bev=.01)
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
            box(b, x, x + .46, y0, y0 + .14, .48, tiles(b, st.tube * 1.1, .0575, .75, 61), bev=.015, metal=.25, gloss=.7)
    box(b, .98, 3.02, c - .115, c + .115, .475, st.dark, bev=.01)
    rev(b, 'x', can(1.75, 2.55, .095, .03), c, skin(st, st.foil, su=(1.95, 2.35), metal=.3, gloss=.6), .42)
    for x in np.arange(1.08, 3.0, .16):
        if not 1.65 < x < 2.6:
            box(b, x, x + .03, c - .115, c + .115, .485, st.slate, bev=.006)
    # tail: engine pods, fin, bells
    for s in (1, -1):
        rev(b, 'x', [(3.12, .05), (3.22, .13), (3.68, .15), (3.74, .12)], c + s * .22, plain(st.white), .36)
        rev(b, 'x', [(3.70, .07), (3.92, .12)], c + s * .22, plain(st.dark * 1.5), .05)
    rod(b, 3.10, c, 3.82, c, .03, .62, st.slate)
    rev(b, 'x', [(3.70, .07), (3.94, .12)], c, plain(st.dark * 1.5), .15)
    return b


def carrier(st):
    """The open frame all cargo modules share. The load goes in x .48-1.76, y .19-.81, below z .40."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.24, .42, .36, .03), .5, skin(st, st.white, bands=[(.29, .36, st.cargo)]))
    for y0 in (.08, .83):
        box(b, .38, 1.90, y0, y0 + .09, .30, st.slate, bev=.02)
        truss(b, st, .42, 1.78, y0 + .045, .03, 14, .30)
        for x in (.62, 1.05, 1.48):
            box(b, x, x + .07, y0, y0 + .09, .31, st.cargo, bev=.01)
    rev(b, 'x', can(1.78, 1.92, .40, .03), .5, skin(st, st.mid))
    return b


def bed(b, st, z=.02):
    """Pallet under loads that don't fill the frame."""
    box(b, .44, 1.80, .16, .84, z, tiles(b, st.dark * 1.6, .085, .6, 90), bev=.01)


def colony(st):
    """Packed habitat drums: rolled sections and one glazed garden end."""
    b = carrier(st)
    for i, x in enumerate((.50, .78, 1.06)):
        rev(b, 'x', can(x, x + .26, .29, .07), .5,
            skin(st, st.white if i != 1 else st.foil, seed=60 + i, wins=[(x + .13, 0, .05, .13)]))
    rev(b, 'x', can(1.36, 1.72, .29, .12), .5, plain(rgb('4a8a50'), .15, 1.))
    for d in (-.12, .12):
        rod(b, 1.38, .5 + d, 1.70, .5 + d, .008, .255, st.white)
    for x in (1.42, 1.54, 1.66):
        rev(b, 'x', [(x - .013, .293), (x + .013, .293)], .5, plain(st.white))
    rev(b, 'x', [(1.33, .30), (1.38, .30)], .5, plain(st.slate))
    return b


def hospital(st):
    """Ward capsule with a blue cross on the roof, and two oxygen bottles."""
    b = carrier(st)
    bed(b, st)
    rev(b, 'x', can(.50, 1.42, .30, .10), .5,
        skin(st, st.white, su=(.66, 1.26), nv=4, seed=91,
             wins=[(x, v, .035, .075) for x in (.60, 1.33) for v in (-.42, .42)]))
    box(b, .72, 1.20, .27, .73, .312, tiles(b, st.white, .12, .75, 103), bev=.02)
    blue = rgb('2558b0')
    box(b, .91, 1.01, .30, .70, .326, blue, bev=.008)
    box(b, .76, 1.16, .45, .55, .328, blue, bev=.008)
    for y in (.33, .67):
        rev(b, 'x', can(1.48, 1.75, .125, .07), y, skin(st, rgb('7fb4c8'), nv=2, seed=92, gloss=.7), .06)
        rev(b, 'x', [(1.59, .131), (1.63, .131)], y, plain(st.slate), .06)
    return b


def drydock(st):
    """Girders for the dock, with a folded crane arm on top."""
    b = carrier(st)
    bed(b, st)
    for y in (.27, .50, .73):
        for d in (-.075, .075):
            rod(b, .50, y + d, 1.74, y + d, .020, .12, st.white)
        truss(b, st, .52, 1.72, y, .065, 12, .10)
        for x in (.50, 1.70):
            box(b, x, x + .06, y - .10, y + .10, .16, st.slate, bev=.012)
    for x0, y0, x1, y1 in ((.72, .32, 1.44, .40), (1.44, .40, .86, .66)):
        rod(b, x0, y0, x1, y1, .040, .24, st.amber)
    for x, y, r in ((.72, .32, .085), (1.44, .40, .075)):
        disc(b, x, y, r, .30, st.slate)
        disc(b, x, y, r * .55, .32, st.white, bev=.01)
    for dx, dy in ((-.11, .07), (-.13, -.03)):                   # grab
        rod(b, .86, .66, .86 + dx, .66 + dy, .022, .26, st.white)
    ball(b, .86, .66, .055, plain(st.slate), .25)
    return b


def dome(b, st, cx, cy, r, z, col, seed):
    """Glazed ribbed dome, seen from above."""
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    h = np.sqrt(np.maximum(1 - q * q, .02))
    ang = (np.arctan2(dy, dx) / (2 * np.pi) + .5) * 8
    rib = (np.abs(ang - np.round(ang)) * q * r * np.pi / 4 < .009) | (np.abs(q - .45) * r < .009) | (q > .92)
    a = np.asarray(col, F) * (.7 + .5 * R.fbm(b.X * 12, b.Y * 12, seed))[..., None]
    em = a * (.16 if st.glow else 0)
    a[rib], em[rib] = st.white, 0
    b.put(q < 1, z + r * .7 * h, (dx / r, dy / r, h), a, np.where(rib, 0, .2), np.where(rib, .4, 1.), em)


def settlement_life(st):
    """Two surface domes, one for living and one for planting."""
    b = carrier(st)
    bed(b, st)
    box(b, .74, 1.50, .43, .57, .14, st.mid, bev=.03)
    dome(b, st, .80, .5, .30, .06, rgb('c9a860'), 93)
    dome(b, st, 1.45, .5, .30, .06, rgb('5a9a58'), 94)
    box(b, 1.07, 1.18, .38, .62, .22, st.white, bev=.02)
    lamps(b, st, 1.10, 1.15, .43, .57, .225)
    return b


def settlement_power(st):
    """Reactor sphere, and folded solar sheets standing in a rack."""
    b = carrier(st)
    bed(b, st)
    ball(b, .76, .5, .26, skin(st, st.foil, su=(.64, .88), nv=3, seed=95, metal=.3, gloss=.6), .06)
    rev(b, 'x', [(.735, .275), (.785, .275)], .5, plain(st.slate), .06)
    disc(b, .76, .5, .06, .345, st.window * .5, bev=.01, em=st.window * st.glow)
    box(b, 1.02, 1.08, .20, .80, .20, st.slate, bev=.01)
    for i in range(3):                                           # stacked sheets, each set back
        panel(b, st, (71 + 15 * i) / 64, 13 / 64, 13, 38, (.10 - .05 * i, 0))
    for x in (1.10, 1.335, 1.57):
        rod(b, x, .19, x, .81, .012, .05, st.white)
    return b


def mine(st):
    """A tracked loader with a toothed bucket, and two bins of ore."""
    b = carrier(st)
    bed(b, st)
    X, Y = b.X, b.Y
    tread = st.dark * (1.7 + 1.5 * (np.mod(X, .052) < .022))[..., None]
    for y0 in (.205, .695):                                      # tracks
        box(b, .80, 1.20, y0, y0 + .10, .12, tread, bev=.012)
    body = st.amber * .92
    box(b, .84, 1.17, .31, .69, .18, body, bev=.03)
    box(b, .93, 1.09, .42, .66, .215, body, bev=.02)             # cab
    lamps(b, st, .975, 1.045, .56, .60, .22)
    box(b, 1.125, 1.165, .34, .66, .185, tiles(b, st.slate, .032, .6, 96), bev=.008)
    for y in (.33, .625):                                        # lift arms
        box(b, .70, .90, y, y + .045, .22, st.slate, bev=.012)
    rod(b, .79, .35, .79, .65, .016, .19, st.tube)
    poly(b, [(.54, .20), (.72, .25), (.76, .25), (.76, .75), (.72, .75), (.54, .80)], .16, st.tube, bev=.022,
         metal=.35, gloss=.6)                                    # bucket, wider at the lip
    box(b, .585, .72, .275, .725, .165, st.dark * 1.5, bev=.03, metal=.3, gloss=.5)
    for j in range(5):                                           # its teeth
        y = .235 + j * .12
        poly(b, [(.545, y), (.545, y + .05), (.487, y + .025)], .15, st.white, bev=.01, metal=.3, gloss=.6)
    for x0, x1, y0, y1, ore in ((1.28, 1.72, .23, .445, rgb('8a5a3a')), (1.28, 1.72, .555, .77, rgb('6d7078'))):
        box(b, x0 - .04, x1 + .04, y0 - .04, y1 + .04, .20, st.mid, bev=.02)
        k = (X > x0) & (X < x1) & (Y > y0) & (Y < y1)
        z = .10 + .22 * R.noise(X * 17, Y * 17, 97 + y0) + .06 * R.noise(X * 40, Y * 40, 98)
        gy, gx = np.gradient(z)
        b.put(k, z + .10, (-gx * b.S * .28, gy * b.S * .28, np.ones_like(X)),
              ore * (.6 + .6 * R.noise(X * 17, Y * 17, 97 + y0))[..., None], .1, .3)
    return b


def massdriver(st):
    """A length of launch rail inside copper coils, with a bucket on it."""
    b = carrier(st)
    bed(b, st)
    for y in (.41, .59):
        rod(b, .47, y, 1.77, y, .024, .16, st.white)
    rev(b, 'x', [(.47, .10), (1.77, .10)], .5, plain(st.dark))
    copper = rgb('b8693a')
    for x in np.arange(.56, 1.75, .165):
        rev(b, 'x', [(x - .036, .27), (x + .036, .27)], .5, plain(st.slate))
        rev(b, 'x', can(x - .026, x + .026, .295, .012), .5, plain(copper, .45, .7))
        box(b, x - .04, x + .04, .17, .22, .20, st.mid, bev=.01)
        box(b, x - .04, x + .04, .78, .83, .20, st.mid, bev=.01)
    return b


def catcher(st):
    """The catching net: a wide hoop and mesh, with its closing arms folded beside it."""
    b = carrier(st)
    bed(b, st)
    cx, cy, r = .86, .5, .31
    dx, dy = b.X - cx, b.Y - cy
    q = np.hypot(dx, dy) / r
    a = np.broadcast_to(st.dark * .55, dx.shape + (3,)).copy()
    ang = (np.arctan2(dy, dx) / (2 * np.pi) + .5) * 12
    net = (np.abs(ang - np.round(ang)) * q * r * np.pi / 6 < .008) | (np.abs(q * 4 - np.round(q * 4)) * r / 4 < .008)
    a[net] = st.white
    b.put(q < .9, .05 + .16 * q * q, (-.7 * dx / r, -.7 * dy / r, np.ones_like(q)), a, 0., .3)
    h = np.sqrt(np.maximum(1 - ((q - .92) / .10) ** 2, 0))
    b.put(np.abs(q - .92) < .10, .20 + .035 * h, (dx / r * (q - .92) / .10, dy / r * (q - .92) / .10, h + .05), st.amber, .1, .6)
    for t in np.arange(4) * np.pi / 2 + np.pi / 4:
        box(b, cx + .92 * r * np.cos(t) - .035, cx + .92 * r * np.cos(t) + .035,
            cy + .92 * r * np.sin(t) - .035, cy + .92 * r * np.sin(t) + .035, .26, st.white, bev=.012)
    for i, y in enumerate((.26, .42, .58, .74)):
        rod(b, 1.27, y, 1.70, y, .032, .14, st.white if i % 2 else st.mid)
        ball(b, 1.27, y, .050, plain(st.amber), .14)
    box(b, 1.66, 1.75, .19, .81, .19, st.slate, bev=.015)
    return b


def materials(st):
    """One smelting pot at work, the strand it casts cooling on a roller bed, and a stack of ingots."""
    b = carrier(st)
    bed(b, st)
    hot = rgb('ff7a1e')
    cx = .74
    disc(b, cx, .5, .235, .20, st.mid, bev=.04)
    disc(b, cx, .5, .175, .22, st.dark, bev=.02)
    q = np.hypot(b.X - cx, b.Y - .5) / .145
    t = R.fbm(b.X * 11, b.Y * 11, 99)
    crust = np.clip((t - .42) * 7, 0, 1) * np.clip(1.25 - q, .25, 1)    # cooling skin on the melt
    glow = hot * (.06 + .75 * crust)[..., None]
    b.put(q < 1, np.full_like(q, .225), (0 * q, 0 * q, np.ones_like(q)), hot * .12, 0., .3, glow * (1. if st.glow else 0))
    for s in (-1, 1):
        box(b, cx - .05, cx + .05, .5 + s * .255 - .035, .5 + s * .255 + .035, .21, st.slate, bev=.012)
    box(b, .95, 1.08, .44, .56, .24, st.slate, bev=.01)             # tap
    box(b, 1.03, 1.46, .35, .65, .10, st.slate, bev=.02)            # roller bed: two rails, rollers between them
    for y in (.375, .595):
        box(b, 1.05, 1.46, y, y + .03, .145, st.mid, bev=.008)
    for x in np.arange(1.12, 1.44, .10):
        rev(b, 'y', can(.405, .595, .022, .006), x, plain(st.grey, .25, .6), .105)
    k = np.clip((b.X - 1.08) / .36, 0, 1)[..., None]                # the strand: orange at the tap, metal at the far end
    box(b, 1.05, 1.47, .455, .545, .15, hot * .12 * (1 - k) + st.tube * 1.1 * k, bev=.012, metal=.2, gloss=.5,
        em=hot * (.85 * (1 - k) ** 2 * (1. if st.glow else 0)))
    for i in range(3):
        for j in range(4):
            x0, y0 = 1.49 + .088 * i, .20 + .152 * j
            box(b, x0, x0 + .076, y0, y0 + .138, .14 + .03 * ((i + j) % 2), st.tube * 1.1, bev=.016, metal=.35, gloss=.8)
    return b


def fabrication(st):
    """Machine shop: one heavy lathe in the plant's purple, with a steel shaft between its centres."""
    b = carrier(st)
    bed(b, st)
    paint = st.fabrication * .88
    c = .53                                                      # the line of the centres
    box(b, .50, 1.74, c - .21, c + .21, .10, paint * .8, bev=.025)             # bed casting
    box(b, .86, 1.56, c - .04, c + .04, .104, st.dark, bev=.01)
    for y in (c - .10, c + .10):                                 # ways
        box(b, .84, 1.72, y - .02, y + .02, .112, st.tube, bev=.008, metal=.4, gloss=.7)
    box(b, .50, .86, c - .26, c + .26, .27, tiles(b, paint, .19, .8, 100), bev=.04)         # headstock
    lamps(b, st, .57, .79, c + .16, c + .21, .275, 3)
    rev(b, 'x', can(.57, .81, .042, .012), .232, plain(st.mid, .2, .5), .17)   # its motor, on the flank
    box(b, .50, .565, .20, .30, .21, st.slate, bev=.012)
    rev(b, 'x', [(.86, .135), (.95, .135)], c, plain(st.tube * .8, .4, .7), .14)            # chuck
    rev(b, 'x', [(.895, .138), (.912, .138)], c, plain(st.dark), .14)
    rev(b, 'x', [(.95, .065), (1.17, .065), (1.171, .048), (1.40, .048), (1.401, .03), (1.55, .03)], c,
        plain(st.tube * 1.12, .5, .85), .14)                     # the shaft it is turning
    box(b, 1.55, 1.74, c - .14, c + .14, .23, paint, bev=.03)    # tailstock
    rev(b, 'x', [(1.50, .035), (1.56, .035)], c, plain(st.slate), .14)
    box(b, 1.19, 1.37, c - .23, c + .23, .15, st.slate, bev=.015)               # saddle, cross slide and tool
    box(b, 1.23, 1.33, c + .07, c + .26, .19, st.mid, bev=.012)
    box(b, 1.25, 1.31, c + .045, c + .10, .22, st.dark, bev=.006)
    return b


def explorer(st):
    """The probe ship: one large antenna dish and one gold-wrapped body, its engine at the far end."""
    b = carrier(st)
    bed(b, st)
    dish(b, st, .79, .5, .29, .16, st.white)
    rev(b, 'x', [(1.04, .07), (1.14, .07)], .5, plain(st.slate), .06)
    c = .045
    poly(b, [(1.12 + c, .29), (1.57 - c, .29), (1.57, .29 + c), (1.57, .71 - c), (1.57 - c, .71), (1.12 + c, .71),
             (1.12, .71 - c), (1.12, .29 + c)], .24, tiles(b, st.foil, .08, .72, 101), bev=.035, metal=.35, gloss=.7)
    lamps(b, st, 1.19, 1.31, .575, .635, .245)
    box(b, 1.39, 1.50, .345, .445, .25, st.white, bev=.015)
    rev(b, 'x', [(1.57, .09), (1.60, .09), (1.62, .075), (1.75, .20)], .5, plain(st.mid, .35, .6), .05)
    return b


# ---------------------------------------------------------------- the basic station
def logistics(st):
    """Cargo drum with a big freight door, and a round control end."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.95, .24), (1.25, .24)], .5, plain(st.slate))
    for x in (1.05, 1.11):
        rev(b, 'x', [(x - .016, .26), (x + .016, .26)], .5, plain(st.tube))
    rev(b, 'x', can(.24, 1.02, .37, .05), .5,
        skin(st, st.white, su=(.92,), nv=4, bands=[(.29, .37, st.core)], seed=71, patches=[(.92, 1.1, -1, 1, st.mid)]))
    box(b, .43, .88, .27, .73, .365, st.slate, bev=.02)
    for y0 in (.29, .51):                                        # door leaves with ribs
        box(b, .45, .86, y0, y0 + .20, .375, tiles(b, st.mid, .1025, .6, 72), bev=.012)
        box(b, .45, .86, y0 + .085, y0 + .115, .385, st.grey, bev=.008)
    rail(b, st, 'x', .5, .37, .44, .87, .285)
    rail(b, st, 'x', .5, .37, .44, .87, -.285)
    ball(b, 1.54, .5, .36, skin(st, st.white, su=(1.36, 1.72), nv=4, seed=73, patches=[(1.36, 1.72, -1, 1, st.mid)],
                                flat=[(x, 0, .028, .03) for x in (1.63, 1.70, 1.77)]))
    kit(b, st, 'x', .5, .36, 1.42, 1.66, .16, .24, 74, .7)
    cupola(b, st, 1.45, .5, .115, .362)                          # porthole and windows in one line along the hull
    return b


def power(st):
    """Battery and converter spine between two short rows of cells."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    for i in range(2):
        for y0, s in ((3 / 64, -1), (42 / 64, 1)):
            panel(b, st, (36 + 45 * i) / 64, y0, 43, 19, (.04 * (1 - 2 * i), .06 * s))
    for x in (.74, 1.07, 1.44, 1.77):
        rod(b, x, .30, x, .70, .016, .05, st.grey)
    rev(b, 'x', can(.40, 1.92, .155, .04), .5, skin(st, st.mid, su=(.98, 1.42), seed=75))
    for x in np.arange(.66, 1.86, .10):                          # cooling ribs
        rev(b, 'x', [(x - .012, .17), (x + .012, .17)], .5, plain(st.tube))
    lamps(b, st, .70, 1.80, .465, .535, .18, 8)
    rev(b, 'x', can(.24, .56, .31, .05), .5,
        skin(st, st.white, nv=4, seed=76, bands=[(.30, .37, st.core)]))
    kit(b, st, 'x', .5, .31, .40, .52, -.14, .14, 77, .7)
    return b


def life_a(st):
    """One pressure sphere, straight through."""
    b = Buf(1, 1, st.S)
    port(b, st, .5, .5, 'L', .27)
    port(b, st, .5, .5, 'R', .27)
    ball(b, .5, .5, .365, skin(st, st.white, su=(.40, .68), nv=4, seed=78, bands=[(.28, .34, st.core)],
                               patches=[(.40, .68, -1, 1, st.mid)],
                               flat=[(x, 0, .033, .03) for x in (.661, .746)]))
    cupola(b, st, .48, .5, .125, .36)                            # porthole and windows in one line along the hull
    kit(b, st, 'x', .5, .365, .43, .66, .225, .285, 79, .8)
    return b


def life_b(st):
    """The long version: a capsule with two decks of windows."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L', .27)
    port(b, st, 1.5, .5, 'R', .27)
    rev(b, 'x', can(.17, 1.83, .38, .22), .5,
        skin(st, st.white, su=(.42, .80, 1.20, 1.58), nv=4, seed=80,
             bands=[(.31, .38, st.core)], patches=[(.80, 1.20, -1, 1, st.mid)],
             wins=[(x, v, .036, .085) for x in (.52, .61, .70, 1.30, 1.39, 1.48) for v in (-.44, )]
             + [(x, .44, .036, .07) for x in (.91, 1.0, 1.09)]))
    cupola(b, st, .60, .5, .135, .375)
    disc(b, 1.40, .5, .125, .385, st.slate)                     # airlock hatch
    disc(b, 1.40, .5, .095, .395, st.white, bev=.03)
    box(b, 1.34, 1.46, .49, .51, .405, st.grey, bev=.006)
    kit(b, st, 'x', .5, .38, .86, 1.15, -.13, .08, 81, .5)
    rail(b, st, 'x', .5, .38, .82, 1.18, -.20)
    return b


def galley(st):
    """Galley drum with a stack of windows, then three gym and store tubes."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    for y in (.19, .5, .81):
        rev(b, 'x', can(1.16, 1.93, .14, .06), y,
            skin(st, st.white, su=(1.30, 1.80), seed=82 + round(y * 10), patches=[(1.80, 2, -1, 1, st.mid)]))
        rev(b, 'x', [(1.24, .147), (1.275, .147)], y, plain(st.slate))
    lamps(b, st, 1.36, 1.75, .455, .545, .14, 4)
    for y in (.19, .81):
        box(b, 1.38, 1.73, y - .03, y + .03, .145, st.mid, bev=.01)
    box(b, 1.10, 1.21, .08, .92, .15, st.slate, bev=.02)         # manifold
    rev(b, 'x', [(.92, .25), (1.13, .25)], .5, plain(st.slate))
    for x in (.99, 1.06):
        rev(b, 'x', [(x - .016, .265), (x + .016, .265)], .5, plain(st.tube))
    rev(b, 'x', can(.24, .95, .38, .05), .5,
        skin(st, st.white, su=(.40, .66), nv=4, seed=85, bands=[(.29, .36, st.core)],
             patches=[(.40, .66, -1, 1, st.grey)],
             wins=[(.53, v, .085, .055) for v in (-.52, -.26, 0, .26, .52)]))
    kit(b, st, 'x', .5, .38, .71, .90, -.20, .20, 86, .45)
    return b


def short_connector(st):
    """Four-way junction."""
    b = Buf(1, 1, st.S)
    for s in 'LURD':
        port(b, st, .5, .5, s, .28)
    ball(b, .5, .5, .27, skin(st, st.white, su=(.35, .65), nv=4, seed=87))
    disc(b, .5, .5, .155, .270, st.core)
    disc(b, .5, .5, .125, .274, st.slate)
    disc(b, .5, .5, .085, .28, rgb('1b3a62'), .35, .9)
    return b


# ---------------------------------------------------------------- the remaining modules
def wheel(b, st, cx, cy, r, z, col, holes=6):
    """Round machine housing with bolts."""
    disc(b, cx, cy, r, z, st.slate, bev=.03)
    disc(b, cx, cy, r - .03, z + .03, col, bev=.03)
    for t in np.arange(holes) * 2 * np.pi / holes:
        disc(b, cx + (r - .07) * np.cos(t), cy + (r - .07) * np.sin(t), .016, z + .035, st.dark, bev=.005)


def life_lh2(st):
    """A long insulated hydrogen tank behind a small lock."""
    b = Buf(3, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.55, .20), (.90, .20)], .5, plain(st.slate))
    rev(b, 'x', can(.24, .66, .30, .05), .5,
        skin(st, st.white, nv=4, seed=110, bands=[(.29, .36, st.core)],
             wins=[(.46, -.42, .036, .09), (.56, -.42, .036, .09)]))
    kit(b, st, 'x', .5, .30, .42, .60, -.02, .16, 111, .6)
    rev(b, 'x', can(.76, 2.93, .40, .20), .5, skin(st, st.white, su=(1.10, 1.62, 2.14, 2.62), nv=6, seed=112))
    for x in (1.04, 1.56, 2.08, 2.56):
        rev(b, 'x', [(x, .408), (x + .07, .408)], .5, plain(st.grey))
    for y in (.26, .33):                                         # feed lines
        rod(b, .62, y, 2.62, y, .017, .325 if y < .3 else .37, st.foil)
    box(b, 1.68, 2.02, .44, .70, .405, st.mid, bev=.02)
    lamps(b, st, 1.73, 1.97, .50, .56, .41, 4)
    box(b, 1.73, 1.97, .61, .66, .415, st.slate, bev=.01)
    disc(b, 2.36, .55, .115, .40, st.slate)
    disc(b, 2.36, .55, .085, .41, st.white, bev=.03)
    return b


def energy_platform(st):
    """Beamed power: a receiving panel, a transmitting dish and a converter drum."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.7, .22), (1.0, .22)], .5, plain(st.slate))
    node(b, st, .5, .5, 113)
    rev(b, 'x', can(.94, 1.92, .36, .05), .5,
        skin(st, st.white, su=(1.24, 1.58), nv=4, seed=114, bands=[(1.0, 1.08, st.energy)],
             patches=[(1.24, 1.58, -1, 1, st.mid)]))
    for y in (.36, .57):
        lamps(b, st, 1.29, 1.53, y, y + .07, .365, 3)
    kit(b, st, 'x', .5, .36, 1.64, 1.84, -.18, .18, 115, .55)
    rev(b, 'y', [(.78, .10), (1.15, .10)], .5, plain(st.slate), .02)
    panel(b, st, 6 / 64, 70 / 64, 51, 51, (.05, .05))
    for x in (.30, .70):
        rod(b, x, 1.10, x, 1.88, .014, .05, st.white)
    rod(b, 1.42, .78, 1.42, 1.40, .045, .08, st.slate)
    dish(b, st, 1.45, 1.46, .39, .12, st.foil)
    return b


def weather(st):
    """One cell: a big Earth-watching lens, with a scanner bar above."""
    b = Buf(1, 1, st.S)
    port(b, st, .5, .5, 'L')
    box(b, .26, .93, .14, .80, .24, tiles(b, st.white, .11, .7, 116), bev=.05)
    box(b, .29, .355, .145, .795, .245, st.energy, bev=.008)
    disc(b, .665, .495, .235, .26, st.slate, bev=.03)
    disc(b, .665, .495, .190, .29, st.tube, bev=.03, metal=.3, gloss=.6)
    disc(b, .665, .495, .150, .295, st.dark, bev=.01)
    dx, dy = b.X - .665, b.Y - .495
    q = np.hypot(dx, dy) / .13
    h = np.sqrt(np.maximum(1 - (q * .8) ** 2, .05))               # the lens stays dark: glass, with the sun's glint
    a = np.where((np.abs(q - .5) < .035)[..., None], rgb('2c4a78'), rgb('16294a'))
    b.put(q < 1, .30 + .05 * h, (dx / .13 * .7, dy / .13 * .7, h), a, .35, .95)
    lamps(b, st, .385, .505, .19, .26, .245, 2)                 # the state light, in a corner of the body
    rod(b, .60, .78, .60, .88, .025, .20, st.slate)
    box(b, .32, .88, .855, .93, .26, st.mid, bev=.02)
    for x in (.40, .52, .68, .80):
        box(b, x, x + .025, .855, .93, .265, st.slate, bev=.005)
    return b


def computer(st):
    """Trunk with ports on three sides; on the right a bank of furnace tubes for growing crystals, and a sealed cell."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, .5, .5, 'D')
    port(b, st, .5, 1.5, 'U')
    rev(b, 'y', can(.24, 1.76, .32, .06), .5,
        skin(st, st.white, su=(.62, 1.10, 1.50), nv=4, seed=117, bands=[(1.52, 1.60, st.energy)],
             patches=[(.62, 1.10, -1, 1, st.mid)]))
    kit(b, st, 'y', .5, .32, .68, 1.04, -.16, .16, 118, .55)
    cupola(b, st, .5, 1.29, .13, .335)
    lamps(b, st, .37, .63, .40, .47, .325, 3)
    box(b, .78, .96, .24, 1.80, .14, st.slate, bev=.02)
    box(b, 1.63, 1.93, .44, 1.84, .10, tiles(b, st.slate, .085, .6, 119), bev=.01)          # loading deck
    for x in (.93, 1.575):                                       # the plates that carry the tubes
        box(b, x, x + .065, .44, 1.84, .20, st.mid, bev=.015)
    wafers = st.tube * (.55 + .6 * (np.mod(b.X, .026) < .013))[..., None]
    for i, y in enumerate((.62, .96, 1.30, 1.64)):               # furnace tubes, wrapped
        rev(b, 'x', can(.97, 1.62, .105, .03), y,
            skin(st, st.foil, su=(1.08, 1.52), nv=2, seed=120 + i, metal=.3, gloss=.6), .14)
        x = 1.14 + .085 * i                                      # the heater coil, further along on each tube
        rev(b, 'x', can(x, x + .075, .125, .012), y, plain(rgb('b8693a'), .45, .7), .14)
        rev(b, 'x', [(1.62, .08), (1.65, .08)], y, plain(st.tube, .3, .6), .14)             # door
        box(b, 1.65, 1.90, y - .018, y + .018, .15, st.white, bev=.006)                     # paddle
        x = (1.75, 1.70, 1.76, 1.72)[i]                          # the boat of wafers on it
        box(b, x - .012, x + .122, y - .07, y + .07, .16, st.slate, bev=.01)
        box(b, x, x + .11, y - .055, y + .055, .19, wafers, bev=.012, metal=.5, gloss=.85)
    box(b, 1.885, 1.93, .44, 1.84, .22, st.slate, bev=.012)
    rev(b, 'x', can(.93, 1.92, .115, .05), .245,                 # sealed cell
        skin(st, st.white, su=(1.12, 1.56), nv=2, seed=122, flat=[(1.21 + .085 * k, 0, .028, .034) for k in range(4)]), .12)
    kit(b, st, 'x', .245, .115, 1.62, 1.84, -.05, .05, 123, .7, .12)
    return b


def communications(st):
    """A long yagi boom across the module, and a dish."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.24, .92, .36, .06), .5,
        skin(st, st.white, su=(.42, .72), nv=4, seed=123, bands=[(.30, .38, st.comm)],
             patches=[(.42, .72, -1, 1, st.mid)], wins=[(x, -.42, .036, .085) for x in (.49, .58, .67)]))
    kit(b, st, 'x', .5, .36, .46, .68, 0., .18, 124, .55)
    rod(b, .70, .70, 1.0, 1.0, .06, .10, st.slate)
    rod(b, .13, 1.87, 1.87, .13, .026, .36, st.white)
    for k in range(9):
        t = -.80 + k * .20
        L = .16 - .008 * k
        if abs(t) > .1:
            x, y = 1 + t, 1 - t
            rod(b, x - L * .7, y - L * .7, x + L * .7, y + L * .7, .012, .37, st.tube)
    ball(b, 1.0, 1.0, .12, skin(st, st.comm, seed=125, gloss=.6), .28)
    rod(b, 1.0, 1.0, 1.40, 1.40, .040, .14, st.slate)
    dish(b, st, 1.46, 1.46, .40, .16, st.white)
    return b


def relay(st):
    """The big oval mesh antenna, on a receiver drum."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', can(.24, 1.80, .30, .06), .47,
        skin(st, st.white, su=(.60, 1.02, 1.42), nv=4, seed=126, bands=[(.30, .38, st.comm)],
             patches=[(1.02, 1.42, -1, 1, st.mid)],
             wins=[(x, -.40, .036, .10) for x in (.67, .77, .87, 1.52, 1.62)]))
    kit(b, st, 'x', .47, .30, 1.06, 1.38, -.15, .10, 127, .55)
    rev(b, 'y', [(.60, .13), (1.05, .09)], 1.0, plain(st.slate), .10)
    rx, ry = .92, .47
    dx, dy = (b.X - 1.0) / rx, (b.Y - 1.43) / ry
    q = np.hypot(dx, dy)
    a = np.broadcast_to(st.mid * .62, dx.shape + (3,)).copy()
    grid = (np.abs(np.mod(b.X + .0525, .105) - .0525) < .010) | (np.abs(np.mod(b.Y - 1.43 + .0525, .105) - .0525) < .010)
    a[grid] = st.white
    a[(np.abs(dx) * rx < .022)] = st.tube
    b.put(q < 1, .22 + .16 * q * q, (-.65 * dx, -.65 * dy, np.ones_like(q)), a, .15, .5)
    b.put((q < 1) & (q > .945), np.full_like(q, .39), (dx, dy, np.full_like(q, .8)), st.white)
    for x, y in ((.45, 1.62), (1.55, 1.62), (1.0, 1.05)):
        rod(b, x, y, 1.0, 1.43, .012, .46, st.slate)
    ball(b, 1.0, 1.43, .062, plain(st.comm), .46)
    return b


def resource_platform(st):
    """Survey deck: three ground scanners in a row."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.7, .2), (1.0, .2)], .5, plain(st.slate))
    node(b, st, .5, .5, 128)
    rev(b, 'x', [(.80, .225), (.87, .225)], .5, plain(st.resource, 0, .4))
    box(b, .91, 1.93, .16, .72, .20, tiles(b, st.white, .128, .65, 129), bev=.03)
    for i, x in enumerate((1.09, 1.42, 1.75)):
        wheel(b, st, x, .43, .15, .21, st.mid)
        disc(b, x, .43, .072, .25, st.dark, bev=.01)
        disc(b, x, .43, .050, .255, st.window * .5, bev=.01, em=st.window * st.glow)
    box(b, .96, 1.88, .19, .235, .21, st.slate, bev=.008)
    for x, h in ((1.06, .90), (1.42, .86), (1.72, .91)):         # antennas
        rod(b, x, .70, x, h, .016, .16, st.white)
        box(b, x - .07, x + .07, h - .05, h, .20, st.mid, bev=.012)
    return b


def forestry(st):
    """One cell: a camera for the forests of the Earth. A foil-wrapped body, and the lens deep inside its sunshade."""
    b = Buf(1, 1, st.S)
    port(b, st, .5, .5, 'L')
    box(b, .25, .93, .10, .90, .20, tiles(b, st.white, .11, .7, 130), bev=.05)
    box(b, .28, .335, .105, .895, .205, st.resource, bev=.008)
    X, Y = b.X, b.Y
    for y0 in (.17, .29, .41):                                   # the state lights, in a corner of the body
        lamps(b, st, .385, .435, y0, y0 + .085, .205)
    box(b, .47, .905, .14, .875, .25, tiles(b, st.foil, .08, .72, 131), bev=.04, metal=.35, gloss=.7)
    cx, cy, hx, hy = .6875, .655, .185, .185                     # sunshade: four walls sloping in to the lens
    dx, dy = X - cx, Y - cy
    d = np.maximum(np.abs(dx) / hx, np.abs(dy) / hy)
    side = np.abs(dx) / hx > np.abs(dy) / hy
    b.put((d < 1) & (d >= .42), .265 + .12 * (d - .42) / .58,
          (np.where(side, -np.sign(dx) * 1.1, 0), np.where(side, 0, -np.sign(dy) * 1.1), np.ones_like(X)), st.white * .9)
    b.put(d < .42, np.full_like(X, .265), (0 * X, 0 * X, np.ones_like(X)), st.dark * .6)
    disc(b, cx, cy, .068, .27, st.tube, bev=.012, metal=.3, gloss=.6)
    q = np.hypot(dx, dy) / .05
    h = np.sqrt(np.maximum(1 - (q * .8) ** 2, .05))
    b.put(q < 1, .275 + .02 * h, (dx / .05 * .7, dy / .05 * .7, h), rgb('16294a'), .35, .95)
    box(b, .52, .68, .20, .31, .26, st.white, bev=.012)          # electronics
    rod(b, .74, .20, .87, .20, .008, .262, st.grey)
    return b


def spacetug(st):
    """A tug parked in its open berth."""
    b = Buf(2, 1, st.S)
    port(b, st, .5, .5, 'L')
    box(b, .24, 1.93, .07, .93, .02, tiles(b, st.dark * 1.7, .12, .6, 134), bev=.01)
    for y0 in (.06, .85):
        box(b, .24, 1.94, y0, y0 + .09, .22, st.mid, bev=.02)
        box(b, .52, 1.80, y0 + .03, y0 + .06, .225, st.slate, bev=.006)
    box(b, 1.86, 1.94, .06, .94, .22, st.mid, bev=.02)
    box(b, .24, .44, .06, .94, .24, tiles(b, st.white, .11, .7, 135), bev=.03)
    box(b, .36, .42, .065, .935, .245, st.shuttle, bev=.008)
    lamps(b, st, .285, .335, .25, .75, .245)
    rod(b, .44, .5, .62, .5, .05, .12, st.slate)                  # clamp
    rev(b, 'x', can(.62, 1.24, .25, .09), .5,
        skin(st, st.white, su=(.86, 1.10), nv=4, seed=136, bands=[(1.12, 1.18, st.shuttle)],
             patches=[(.86, 1.10, -1, 1, st.mid)]), .06)
    cupola(b, st, .77, .5, .11, .30)
    lamps(b, st, .90, 1.06, .47, .53, .315, 2)
    for y in (.27, .73):
        rev(b, 'x', can(.80, 1.26, .070, .05), y, plain(st.foil, .3, .6), .08)
        rod(b, .66, .5 + (y - .5) * .6, .52, y, .022, .16, st.amber)
    rev(b, 'x', [(1.22, .14), (1.36, .14), (1.40, .09), (1.72, .23)], .5, plain(st.dark * 2.2, .3, .6), .06)
    return b


def alloys(st):
    """Corner module: two drums at right angles around a zero-g furnace."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, 1.5, .5, 'R')
    port(b, st, .5, 1.5, 'U')
    rev(b, 'x', [(.7, .22), (1.0, .22)], .5, plain(st.slate))
    rev(b, 'y', [(.7, .22), (1.0, .22)], .5, plain(st.slate))
    node(b, st, .5, .5, 137)
    rev(b, 'x', can(.94, 1.76, .31, .05), .5,
        skin(st, st.white, su=(1.16, 1.56), nv=4, seed=138, bands=[(1.0, 1.08, st.fabrication)],
             patches=[(1.16, 1.56, -1, 1, st.mid)], wins=[(x, -.42, .036, .09) for x in (1.24, 1.36, 1.48)]))
    kit(b, st, 'x', .5, .31, 1.18, 1.54, -.04, .13, 139, .55)
    rev(b, 'y', can(.94, 1.76, .31, .05), .5,
        skin(st, st.white, su=(1.16, 1.56), nv=4, seed=140, bands=[(1.0, 1.08, st.fabrication)],
             patches=[(1.16, 1.56, -1, 1, st.mid)]))
    lamps(b, st, .47, .53, 1.20, 1.52, .315)
    for x0, y0, x1, y1 in ((.80, 1.36, 1.2, 1.36), (1.36, .78, 1.36, 1.2)):
        rod(b, x0, y0, x1, y1, .055, .08, st.foil)
    ball(b, 1.38, 1.38, .36, skin(st, st.mid, su=(1.2, 1.56), nv=4, seed=141, metal=.25, gloss=.6), .02)
    dx, dy = b.X - 1.38, b.Y - 1.38                              # field coil
    q = np.hypot(dx, dy)
    e = (q - .40) / .055
    turn = np.mod(np.arctan2(dy, dx) * 36 / np.pi, 1) < .3
    b.put(np.abs(e) < 1, .20 + .055 * np.sqrt(np.maximum(1 - e * e, 0)),
          (dx / np.maximum(q, .01) * e, dy / np.maximum(q, .01) * e, np.sqrt(np.maximum(1 - e * e, .02))),
          rgb('b8693a') * np.where(turn, .5, 1.)[..., None], .4, .7)
    for t in np.arange(4) * np.pi / 2 + np.pi / 4:
        x, y = 1.38 + .40 * np.cos(t), 1.38 + .40 * np.sin(t)
        box(b, x - .055, x + .055, y - .055, y + .055, .275, st.white, bev=.02)
    disc(b, 1.38, 1.38, .22, .375, st.slate, bev=.02)
    disc(b, 1.38, 1.38, .175, .385, st.dark, bev=.02)
    disc(b, 1.38, 1.38, .115, .39, st.window * .5, bev=.01, em=st.window * st.glow)
    return b


def fabrication_lab(st):
    """Work drum below, two long assembly bays above."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    port(b, st, 1.5, .5, 'R')
    rev(b, 'x', can(.24, 1.76, .35, .06), .5,
        skin(st, st.white, su=(.46, .92, 1.10), nv=4, seed=142, bands=[(.31, .39, st.fabrication)],
             patches=[(.92, 1.10, -1, 1, st.grey)], wins=[(x, -.42, .036, .085) for x in (.54, .64, .74, .84)]))
    kit(b, st, 'x', .5, .35, .52, .86, -.02, .17, 143, .55)
    wheel(b, st, 1.42, .5, .25, .362, st.white, 8)
    disc(b, 1.42, .5, .10, .40, st.slate, bev=.02)
    disc(b, 1.42, .5, .062, .405, st.window * .5, bev=.01, em=st.window * st.glow)
    for x in (.52, 1.48):
        rev(b, 'y', [(.75, .13), (1.12, .13)], x, plain(st.slate), .02)
        for y in (.90, .98):
            rev(b, 'y', [(y, .145), (y + .035, .145)], x, plain(st.tube), .02)
    for x0 in (.08, 1.02):
        box(b, x0, x0 + .90, 1.08, 1.92, .20, st.white, bev=.03)
        box(b, x0 + .06, x0 + .84, 1.27, 1.86, .21, st.dark, bev=.01)
        for i in range(8):                                       # rollers
            x = x0 + .115 + i * .096
            rev(b, 'y', can(1.29, 1.84, .032, .01), x, plain(st.tube, .25, .6), .19)
        lamps(b, st, x0 + .12, x0 + .78, 1.145, 1.205, .205, 6)
    box(b, .28, .70, 1.44, 1.70, .235, tiles(b, st.mid, .07, .65, 144), bev=.015, metal=.25, gloss=.7)
    box(b, 1.20, 1.78, 1.52, 1.62, .235, st.fabrication, bev=.015)
    return b


def building(st):
    """Construction deck: a frame going up, and the crane that builds it."""
    b = Buf(2, 2, st.S)
    port(b, st, .5, .5, 'L')
    rev(b, 'x', [(.7, .2), (1.0, .2)], .5, plain(st.slate))
    node(b, st, .5, .5, 145)
    rev(b, 'x', [(.80, .225), (.88, .225)], .5, plain(st.fabrication, 0, .4))
    box(b, .93, 1.93, .12, .74, .14, tiles(b, st.mid, .125, .6, 146), bev=.02)
    for i, y in enumerate((.21, .32, .43)):                      # girder stock
        rev(b, 'x', can(1.02, 1.80 - .10 * i, .045, .01), y, plain(st.white, .2, .5), .13)
    lamps(b, st, 1.02, 1.80, .60, .665, .15, 6)
    g = [(1.10, 1.02), (1.86, 1.02), (1.10, 1.44), (1.86, 1.44), (1.10, 1.86), (1.86, 1.86)]
    for i, j in ((0, 1), (2, 3), (4, 5), (0, 2), (1, 3), (2, 4), (3, 5), (0, 3), (2, 5)):
        rod(b, *g[i], *g[j], .022, .10, st.white)
    for x, y in g:
        ball(b, x, y, .050, plain(st.fabrication, 0, .5), .09)
    for x in (1.14, 1.82):
        rod(b, x, .72, x, 1.02, .022, .08, st.slate)
    box(b, 1.13, 1.46, 1.05, 1.41, .115, tiles(b, st.tube, .09, .65, 147), bev=.015, metal=.15)
    rev(b, 'y', [(.78, .15), (1.20, .12)], .42, plain(st.slate), .02)
    wheel(b, st, .42, 1.30, .20, .24, st.white, 6)               # crane
    rod(b, .42, 1.30, .78, 1.78, .046, .32, st.amber)
    rod(b, .78, 1.78, 1.40, 1.64, .036, .34, st.amber)
    ball(b, .78, 1.78, .068, plain(st.slate), .32)
    ball(b, 1.40, 1.64, .048, plain(st.slate), .33)
    rod(b, 1.40, 1.64, 1.48, 1.55, .018, .33, st.white)
    rod(b, .42, 1.30, .20, 1.10, .050, .28, st.grey)
    box(b, .10, .27, 1.00, 1.17, .34, st.slate, bev=.03)
    return b


def propulsion(st):
    """Three engines behind a tall propellant tank."""
    b = Buf(2, 3, st.S)
    port(b, st, .5, 1.5, 'L', .27)
    rev(b, 'y', can(.08, 2.92, .33, .22), .54,
        skin(st, st.white, su=(.46, .90, 1.24, 1.76, 2.10, 2.54), nv=4, seed=148, bands=[(1.80, 1.88, st.core)],
             patches=[(1.24, 1.76, -1, 1, st.mid)]))
    for y in (.66, 1.12, 2.30):
        rev(b, 'y', [(y, .337), (y + .05, .337)], .54, plain(st.grey))
    kit(b, st, 'y', .54, .33, 1.28, 1.72, -.16, .06, 149, .5)
    lamps(b, st, .62, .69, 1.32, 1.68, .325, 1)
    rail(b, st, 'y', .54, .33, .30, 1.10, -.18)
    for i, y in enumerate((.5, 1.5, 2.5)):
        box(b, .84, 1.44, y - .42, y + .42, .22, tiles(b, st.white, .14, .7, 150 + i), bev=.03)
        box(b, .92, 1.36, y - .34, y + .34, .23, st.slate, bev=.015)
        for k in range(7):                                       # cooling fins
            yy = y - .30 + k * .10
            if abs(yy - y) > .06:
                box(b, .95, 1.33, yy - .028, yy + .028, .25, st.tube, bev=.012)
        lamps(b, st, .98, 1.30, y - .030, y + .030, .25, 3)
        rev(b, 'x', [(1.42, .13), (1.53, .13), (1.57, .09), (1.92, .29)], y, plain(st.dark * 2.4, .3, .6), .02)
        for x in (1.68, 1.80):
            r = .09 + (x - 1.57) / .35 * .20
            rev(b, 'x', [(x, r + .010), (x + .022, r + .022)], y, plain(st.grey), .02)
    for y in (1.0, 2.0):
        rod(b, .84, y, 1.40, y, .035, .10, st.foil)
    return b


#  id  name                 build        states
LAB, SUP, FIX = ('research', 'commerce', 'off'), ('on', 'off'), ('on',)
MODULES = {
    'command': (0, 'Command', command, FIX),
    'logistics': (1, 'Logistics', logistics, FIX),
    'power': (2, 'Station Power', power, SUP),
    'life_a': (3, 'Life A', life_a, SUP),
    'life_b': (4, 'Life B', life_b, SUP),
    'life_lh2': (5, 'Life LH2', life_lh2, SUP),
    'galley': (6, 'Galley & Gym', galley, SUP),
    'short': (7, 'Short Connector', short_connector, FIX),
    'connector': (8, 'Long Connector', connector, FIX),
    'solar': (9, 'Solar Collector', solar, LAB),
    'energy_platform': (10, 'Energy Platform', energy_platform, LAB),
    'chemical': (11, 'Chemical Lab', chemical, LAB),
    'telescope': (12, 'Space Telescope', telescope, LAB),
    'weather': (13, 'Weather Center', weather, LAB),
    'computer': (14, 'Computer Lab', computer, LAB),
    'communications': (15, 'Communications', communications, LAB),
    'relay': (16, 'Deep Space Relay', relay, LAB),
    'resource_platform': (17, 'Resource Platform', resource_platform, LAB),
    'forestry': (18, 'Forestry Lab', forestry, LAB),
    'agriculture': (19, 'Agriculture Lab', agriculture, LAB),
    'biology': (20, 'Biology Lab', biology, LAB),
    'pharma': (21, 'Pharmaceutic Lab', pharma, LAB),
    'shuttleport': (22, 'ShuttlePort', shuttleport, LAB),
    'spacetug': (23, 'SpaceTug', spacetug, LAB),
    'alloys': (24, 'Space Alloys Lab', alloys, LAB),
    'fabrication_lab': (25, 'Fabrication Lab', fabrication_lab, LAB),
    'building': (26, 'Building Platform', building, LAB),
    'hospital': (27, 'Space Hospital', hospital, FIX),
    'drydock': (28, 'Dry Dock', drydock, FIX),
    'settlement_life': (29, 'Settlement Life', settlement_life, FIX),
    'settlement_power': (30, 'Settlement Power', settlement_power, FIX),
    'mine': (31, 'Mine/Ore Benef', mine, FIX),
    'massdriver': (32, 'Mass Driver', massdriver, FIX),
    'catcher': (33, 'Catcher', catcher, FIX),
    'materials': (34, 'Materials Plant', materials, FIX),
    'fabrication': (35, 'Fabrication Plant', fabrication, FIX),
    'colony': (36, 'Space Colony', colony, FIX),
    'explorer': (37, 'Jupiter Explorer', explorer, FIX),
    'propulsion': (38, 'Propulsion Unit', propulsion, SUP),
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
    c = np.clip(c + .40 * (c - soft), 0, 1)
    c[rim] = c[rim] * .78 + np.array([.006, .008, .018], F)
    return np.concatenate([np.clip(c, 0, 1), al[..., None]], -1)


def slug(key):
    return f"{MODULES[key][0]:02d}-{MODULES[key][1].lower().replace(' & ', '-').replace(' ', '-').replace('/', '-')}"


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
    ('pharma', 6, 1, 0, 'commerce'), ('life_a', 5, 5, 0, 'on'), ('short', 4, 5, 0, 'on'),
    ('logistics', 5, 3, 2, 'on'), ('life_b', 4, 9, 3, 'on'), ('short', 4, 11, 0, 'on'),
    ('power', 3, 11, 2, 'on'), ('galley', 5, 11, 0, 'on')]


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
    W = pad + sum(colw) + 4 * 64 + 100 + pad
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
