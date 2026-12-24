#!/usr/bin/env python3
"""Pictures of the ten advanced stations, in the style of the round 3 modules.

The game shows one of these instead of the 12x12 grid for a station that is built from
delivered cargo (classes 8-$1F), as the original does (extract_original.py). Each follows the
idea of its original picture and is made of round 3's parts: one unit is one cell of the grid,
and the picture is 12 x 12 cells.

    python3 render.py [outdir] [name ...]     needs numpy, Pillow and ../round3/render.py

Writes pictures/<name>.png (768 x 768, transparent) and stations.png, the sheet to look at.
"""
import importlib.util
import os
import sys
from multiprocessing import Pool
from pathlib import Path
os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')            # the pool below has a process per picture
import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
_s = importlib.util.spec_from_file_location('round3', HERE.parent / 'round3/render.py')
M = importlib.util.module_from_spec(_s)
_s.loader.exec_module(M)
R, F, rgb, Buf, can, plain, skin = M.R, M.F, M.rgb, M.Buf, M.can, M.plain, M.skin
N, S, PX = 12, 128, 64


# ---------------------------------------------------------------- drawing in a window
# A station is 144 times the area of a cell, so each part is drawn in a view of the buffer
# just around it. The modules' own functions are given the same windows.
def win(b, x0, x1, y0, y1):
    h, w = b.z.shape
    c0, c1 = max(0, int(x0 * b.S) - 2), min(w, int(np.ceil(x1 * b.S)) + 2)
    r0, r1 = max(0, h - int(np.ceil(y1 * b.S)) - 2 - b.row0), min(h, h - int(y0 * b.S) + 2 - b.row0)
    v = Buf.__new__(Buf)
    v.W, v.H, v.S, v.row0 = b.W, b.H, b.S, 0
    s = np.s_[r0:max(r0, r1), c0:max(c0, c1)]
    v.X, v.Y = b.X[s], b.Y[s]
    for ch in Buf.CH:
        setattr(v, ch, getattr(b, ch)[s])
    v.root = b.root
    return v


def windowed(fn, bounds):
    def f(b, *a, **k):
        v = win(b.root, *bounds(*a, **k))
        if v.z.size:
            fn(v, *a, **k)
    return f


def around(cx, cy, r, *_, **__):
    return cx - r, cx + r, cy - r, cy + r


def rev_bounds(axis, prof, c, *_, **__):
    t, r = [p[0] for p in prof], max(p[1] for p in prof)
    return (min(t), max(t), c - r, c + r) if axis == 'x' else (c - r, c + r, min(t), max(t))


# ---------------------------------------------------------------- stages of building
# A station is drawn at stage 1, 2 or 3 (a quarter, half, three quarters of its cargo delivered) or 4,
# complete. step() stands between the parts in the code of a station.
STAGE, SHOWN, PLATED = 4, True, 1.


def step(first, done=0, until=5):
    """What is drawn from here on arrives at stage first. With done, its hulls and big boxes are bare
    frames at first, plated bit by bit until that stage. Scaffolding goes away at stage until."""
    global SHOWN, PLATED
    SHOWN = first <= STAGE < until
    PLATED = 1. if STAGE >= max(first, done) else (STAGE - first + .4) / (done - first)
    return SHOWN


def by_stage(*values):
    return values[STAGE - 1]


_put = Buf.put
Buf.put = lambda self, *a, **k: _put(self, *a, **k) if SHOWN else None      # all drawing ends here


def bare(a, metal, gloss, e, q, w, su, sv, n, upright=False, tag=0.):
    """Replace the plates that are not on yet with dark and frames. q, w: the place in plates, su, sv: the
    size of a plate in cells. The plating goes on in n courses, from q 0 on (from w 0 if upright). A
    course is closed before the next is far on, so only the edge of the plating is ragged; tag is any
    number that tells this hull from the next one."""
    shape = q.shape
    a, e = (np.array(np.broadcast_to(np.asarray(k, F), shape + (3,))) for k in (a, e))
    metal, gloss = (np.array(np.broadcast_to(np.asarray(k, F), shape)) for k in (metal, gloss))
    course, col = (np.floor(w), np.floor(q)) if upright else (np.floor(q), np.floor(w))
    edge = PLATED * n + 2.6 * (R.noise(col * .37 + tag * 11.3, 0 * col, 900) - .5) + .9 * (R.hash2(col, 0 * col + np.floor(tag * 10), 902) - .5)
    gone = course + .5 > edge
    a[gone], e[gone] = np.array([.020, .026, .042], F), 0
    metal[gone], gloss[gone] = 0, -.42                                      # no shine
    du, dv = np.abs(q - np.round(q)) * su, np.abs(w - np.round(w)) * sv
    frame = gone & ((du < .020) | (dv < .014))
    a[frame], gloss[frame] = rgb('98a0ae'), .4
    # a work lamp on a joint of the frame here and there: amber, and too small for a window
    lamp = gone & (R.hash2(np.round(q), np.round(w), 901) > .93) & (np.hypot(du, dv) < .021)
    a[lamp], e[lamp] = rgb('de9a34') * .5, rgb('de9a34') * 1.5
    return a, metal, gloss, e


_rev = R.rev


def staged(prof, c, mat):
    """The material of a round hull as it is at this stage: bare frames where its plates are not on yet."""
    t0, t1, r1 = min(p[0] for p in prof), max(p[0] for p in prof), max(p[1] for p in prof)
    if PLATED < 1 and r1 > .16 and t1 - t0 > .3:
        nu, nv = max(2, round((t1 - t0) / .27)), max(5, round(np.pi * r1 / .27))
        inner = mat

        def mat(u, v, r):
            q, w = (u - t0) / (t1 - t0) * nu, (v + 1) / 2 * nv
            return bare(*inner(u, v, r), q, w, (t1 - t0) / nu, np.pi * r / nv, nu, tag=c * 1.7 + t0)
    return mat


def staged_rev(b, axis, prof, c, mat, z0=0.):
    _rev(b, axis, prof, c, staged(prof, c, mat), z0)


def staged_turned(b, prof, c, mat, z0=0., slant=0., part=None, lip=.035):
    """rev() along x for a hull that is seen a little from its left end, as the Catcher's net is: what
    stands w nearer to us than the axis is drawn slant * w further right. So a ring round the axis is
    half an ellipse, slant times as wide as it is high, and the left end shows. The ray of each pixel
    is walked from the near side to its first point in the solid. part 'mouth': only the left end, as
    an open one, with its lip and the inside of the hull seen through it; 'skin': all but that end."""
    if not slant:
        return staged_rev(b, 'x', prof, c, mat, z0)
    mat = staged(prof, c, mat)
    p = np.array(sorted(prof), F)
    t0, r0, rm = p[0, 0], p[0, 1], p[:, 1].max()
    X, d = b.X, b.Y - c
    zm = np.sqrt(np.maximum(rm * rm - d * d, 0))
    cf = 1 / np.hypot(1, slant)                                    # the turn of the view, for the normals
    sf = slant * cf

    def solid(z):
        r = np.interp(X - slant * z, p[:, 0], p[:, 1], left=0, right=0)
        return r * r - d * d - z * z >= 0

    def walk(za, zb, want, n=160):
        """The first place from za towards zb where being in the solid is want, found to a hair."""
        found, lo, hi = np.zeros(d.shape, bool), za.copy(), za.copy()
        for k in range(n + 1):
            z = za + (zb - za) * k / n
            g = solid(z) == want
            new = g & ~found
            hi[new] = z[new]
            lo[~found & ~g] = z[~found & ~g]
            found |= g
        for _ in range(12):
            z = (lo + hi) / 2
            g = solid(z) == want
            lo, hi = np.where(g, lo, z), np.where(g, z, hi)
        return found, hi

    def side(z, inward=False):
        """Where the ray meets the hull's side at z: along, round, the radius there and the normal."""
        u = X - slant * z
        r = np.maximum(np.hypot(d, z), 1e-4)
        e = .004
        dr = np.clip((np.interp(u + e, p[:, 0], p[:, 1]) - np.interp(u - e, p[:, 0], p[:, 1])) / (2 * e), -4, 4)
        k = -1 if inward else 1
        n = (k * (-dr * cf + z / r * sf), k * d / r, np.maximum(k * (z / r * cf + dr * sf), .02))
        return u, np.arctan2(d, z) / (np.pi / 2), r, n

    hit, z = walk(zm, -zm, True)
    end = hit & (X - slant * z < t0 + 2e-4)                        # the ray comes in through the left end
    if part != 'mouth':
        u, v, r, n = side(z)
        b.put(hit & ~end, z0 + z, n, *mat(u, v, r))
    if part == 'skin':
        return
    z = (X - t0) / slant
    rho = np.maximum(np.hypot(d, z), 1e-4)
    flat = end if part is None else end & (rho > r0 - lip)
    b.put(flat, z0 + z, (-cf + 0 * z, 0 * z, sf + 0 * z), *mat(t0 + 0 * z, np.arctan2(d, z) / (np.pi / 2), rho))
    if part == 'mouth':                                            # the far side of the hull, from inside
        out, zi = walk(z - .002, -zm, False)
        u, v, r, n = side(zi, True)
        dark = np.array([.13, .14, .165], F) * (1 + 1.6 * np.exp((t0 - u) / .035) + .4 * (np.abs(u / .13 - np.round(u / .13)) * .13 < .012))[..., None]
        b.put(end & ~flat & out, z0 + zi, n, dark.astype(F), .3, .3)


_box = R.box


def staged_box(b, x0, x1, y0, y1, z, col, bev=.012, metal=0., gloss=.3, tilt=(0, 0), em=0.):
    if PLATED < 1 and min(x1 - x0, y1 - y0) > .45:
        nu, nv = max(2, round((x1 - x0) / .27)), max(2, round((y1 - y0) / .27))
        q, w = (b.X - x0) / (x1 - x0) * nu, (b.Y - y0) / (y1 - y0) * nv
        col, metal, gloss, em = bare(col, metal, gloss, em, q, w, (x1 - x0) / nu, (y1 - y0) / nv, nv, True, x0 * 1.7 + y0)
    _box(b, x0, x1, y0, y1, z, col, bev, metal, gloss, tilt, em)


rev = windowed(staged_rev, rev_bounds)
R.rev = rev                                                      # R.ball draws with it
turned = windowed(staged_turned, lambda prof, c, mat, z0=0., slant=0., *_, **__: (
    min(p[0] for p in prof) - slant * max(p[1] for p in prof), max(p[0] for p in prof) + slant * max(p[1] for p in prof),
    c - max(p[1] for p in prof), c + max(p[1] for p in prof)))
box = windowed(staged_box, lambda x0, x1, y0, y1, *_, **__: (x0, x1, y0, y1))
rod = windowed(R.rod, lambda x0, y0, x1, y1, r, *_, **__:
               (min(x0, x1) - r, max(x0, x1) + r, min(y0, y1) - r, max(y0, y1) + r))
disc = windowed(M.disc, around)
M.rev, M.box, M.rod, M.disc, M.ball = rev, box, rod, disc, R.ball
ball, port, kit, lamps, on_hull = R.ball, M.port, M.kit, M.lamps, M.on_hull
cupola = windowed(lambda b, st, *a: M_cupola(b, st, *a), lambda st, cx, cy, r, z: around(cx, cy, r))
M_cupola = M.cupola
dish = windowed(lambda b, st, *a: M_dish(b, st, *a), lambda st, cx, cy, r, *_: around(cx, cy, r))
M_dish = M.dish
panel = windowed(lambda b, st, *a: M_panel(b, st, *a),
                 lambda st, x0, y0, w, h, tilt: (x0, x0 + w / 64, y0, y0 + h / 64))
M_panel = M.panel
dome = windowed(lambda b, st, *a: M_dome(b, st, *a), lambda st, cx, cy, r, *_: around(cx, cy, r))
M_dome = M.dome


def canvas():
    b = Buf(N, N, S)
    b.row0, b.root = 0, b
    return b


# ---------------------------------------------------------------- parts for big things
def plates(st, base, r, su=(), nv=0, bands=(), patches=(), wins=(), seed=0, metal=0., gloss=.4, em=1., pitch=.24, rim=.03):
    """skin() for a hull of any radius r: the fine panel lines keep the modules' spacing
    unless pitch makes them closer, for a bigger hull. wins: (u, v, half width, half height in cells),
    each with a dark rim."""
    n, pu = max(4, round(np.pi * r / pitch)), pitch * 11 / 12

    def f(u, v, rr):
        a = np.broadcast_to(np.asarray(base, F), u.shape + (3,)).copy()
        idx = sum(((u > c).astype(F) for c in su), np.zeros_like(u))
        q = (v + 1) / 2
        jv = np.floor(q * nv) if nv else np.zeros_like(u)
        a *= (1 + 2 * st.vary * (R.hash2(idx, jv, seed) - .5))[..., None]
        fu, fv = u / pu, q * n
        a *= (1 + .13 * (R.hash2(np.floor(fu), np.floor(fv), seed + 7) - .5))[..., None]
        for u0, u1, v0, v1, col in patches:
            a[(u > u0) & (u < u1) & (v > v0) & (v < v1)] = col
        fine = np.abs(fu - np.round(fu)) * pu < st.fine / 2
        fine |= (np.abs(fv - np.round(fv)) * np.pi * rr / n < st.fine / 2) & (np.abs(v) < .96)
        a[fine] *= st.finek
        line = np.zeros(u.shape, bool)
        for c in su:
            line |= np.abs(u - c) < st.seam * .8
        if nv:
            line |= (np.abs(q * nv - np.round(q * nv)) * np.pi * rr / nv < st.seam * .8) & (np.abs(v) < .97)
        a[line] *= st.seamk
        for u0, u1, col in bands:
            a[(u > u0 - .03) & (u < u1 + .03)] = st.dark
            a[(u > u0) & (u < u1)] = col
        e = np.zeros_like(a)
        for wu, wv, hu, hv in wins:
            du, dv = np.abs(u - wu) - hu, np.abs(v - wv) * rr * np.pi / 2 - hv
            a[(du < rim) & (dv < rim)] = st.dark
            k = (du < 0) & (dv < 0)
            a[k], e[k] = st.window * .5, st.window * st.glow * em
        return a, metal, gloss, e
    return f


def decked(f, st, rows, seed=0, hw=.0325, hh=.045, lit=.84):
    """The material f with decks of windows, some of them dark. rows: ('round', u, v0, v1, step in
    v) for a deck across the hull, or ('long', v, u0, u1, step in cells) for one along it. A window
    is 4 x 6 px, some .9 x 1.2 m at 13.5 m for each cell: PITCH apart in a row, and the rows of two
    decks .25 cells apart or more. No more than two decks together, and none on a tank."""
    rim = hw * .011 / .017                                         # the dark frame grows with the window

    def g(u, v, rr):
        a, metal, gloss, e = f(u, v, rr)
        e = np.array(np.broadcast_to(e, a.shape), F)
        k = rr * np.pi / 2
        for n, (kind, p, lo, hi, step) in enumerate(rows):
            t, s = (v, u) if kind == 'round' else (u, v)
            i = np.floor(t / step)
            along = np.abs(t / step - i - .5) * step * (k if kind == 'round' else 1)
            across = np.abs(s - p) * (1 if kind == 'round' else k)
            mid = (i + .5) * step                                  # a window is whole or it is not there
            on = (mid > lo) & (mid < hi) & (R.hash2(i, np.full_like(i, n), seed + 900) < lit)
            a[on & (along < hw + rim) & (across < hh + rim)] = st.dark
            w = on & (along < hw) & (across < hh)
            a[w], e[w] = st.window * .5, st.window * st.glow
        return a, metal, gloss, e
    return g


def girder(b, st, pts, w, z, bay=.2, rr=.024, col=None):
    """A light truss w wide along any line of points; z may be a list, one height for each point."""
    p = np.array(pts, float)
    zs = np.broadcast_to(np.asarray(z, float), (len(p),))
    L = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(p, axis=0).T))])
    n = max(1, round(L[-1] / bay))
    t = np.linspace(0, L[-1], n + 1)
    x, y, h = np.interp(t, L, p[:, 0]), np.interp(t, L, p[:, 1]), np.interp(t, L, zs)
    dx, dy = np.gradient(x), np.gradient(y)
    m = np.hypot(dx, dy)
    nx, ny = -dy / m * w / 2, dx / m * w / 2
    col = st.white if col is None else col
    for i in range(n + 1):
        rod(b, x[i] - nx[i], y[i] - ny[i], x[i] + nx[i], y[i] + ny[i], rr * .6, h[i] - .02, st.grey)
        if i == n:
            break
        s = 1 if i % 2 else -1
        rod(b, x[i] + s * nx[i], y[i] + s * ny[i], x[i + 1] - s * nx[i + 1], y[i + 1] - s * ny[i + 1], rr * .55, h[i] - .04, st.mid)
        for s in (-1, 1):
            rod(b, x[i] + s * nx[i], y[i] + s * ny[i], x[i + 1] + s * nx[i + 1], y[i + 1] + s * ny[i + 1], rr, h[i], col)


def arm(b, st, pts, z, s=.42):
    """A crane arm, s times the size of a module's."""
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        rod(b, x0, y0, x1, y1, .075 * s, z, st.amber)
    for x, y in pts[:-1]:
        disc(b, x, y, .15 * s, z + .09 * s, st.slate, bev=.01)
        disc(b, x, y, .07 * s, z + .12 * s, st.white, bev=.005)
    ball(b, *pts[-1], .10 * s, plain(st.slate), z)


def builder(b, st, pts, s=.5):
    """A crane arm at work: just over the highest thing it reaches across."""
    high = [float(b.z[min(int((N - y) * b.S), N * b.S - 1), min(int(x * b.S), N * b.S - 1)]) for p, q in zip(pts, pts[1:])
            for t in np.linspace(0, 1, 9) for x, y in [np.array(p) * (1 - t) + np.array(q) * t]]
    arm(b, st, pts, max(high + [.2]) + .06, s)


def lamp(b, st, x, y, z, r=.03, col=None):
    col = st.window if col is None else col
    disc(b, x, y, r, z, col * .5, em=col * st.glow, bev=.004)


def tug(b, st, x, y, z, face=1, s=1.):
    """A small craft for scale, .58 s long, its cabin ahead (face 1 is to the right). In the pictures in
    orbit s is TUG: the SpaceTug module's craft, 11 m."""
    X = lambda *t: sorted(x + face * s * q for q in t)
    rev(b, 'x', can(*X(-.17, .17), .080 * s, .035 * s), y, plain(st.white), z)
    rev(b, 'x', sorted([(x + face * s * .15, .08 * s), (x + face * s * .28, .045 * s)]), y, plain(rgb('16283f'), .2, .9), z)
    wing = rgb('2f5fb4')
    if s > 1:                                                      # big enough to show the module's red band and the cells of its wings
        rev(b, 'x', can(*X(-.135, -.105), .083 * s, .008), y, plain(st.shuttle), z)
        v = win(b.root, *X(-.05, .04), y - .22 * s, y + .22 * s)
        t = (v.Y - y) / (.052 * s)
        wing = np.where((np.abs(t - np.round(t)) * .052 * s < .0045)[..., None], wing * .55, wing).astype(F)
    box(b, *X(-.05, .04), y - .22 * s, y + .22 * s, z + .02, wing, bev=.01, metal=.2)
    box(b, *X(-.30, -.18), y - .06 * s, y + .06 * s, z, st.cargo, bev=.02)


TUG = 1.4                                                        # .81 cells: 11 m at 13.5 m for each cell
PITCH = .118                                                     # from one window of a deck to the next, in cells
round_pitch = lambda r: PITCH / (r * np.pi / 2)                  # the same as a step in v, on a hull of radius r


def fittings(b, st, axis, c, r, u0, u1, d0, d1, seed, z0=0.):
    """Hull equipment for a big hull, where kit()'s small boxes are noise: a few things with a purpose
    in one patch, each some .3 across. A hatch, a radiator, a locker with its pipe, an aerial."""
    g = np.random.default_rng(seed)
    along = u1 - u0 >= d1 - d0                                   # they stand in a row along the patch
    L = max(u1 - u0, d1 - d0)
    n = max(1, int(L / .36 + .55))
    kinds = [('hatch', 'radiator', 'locker', 'aerial')[i] for i in g.permutation(4)]
    for i in range(n):
        ua, ub, da, db = (u0 + i * L / n, u0 + (i + 1) * L / n, d0, d1) if along else (u0, u1, d0 + i * L / n, d0 + (i + 1) * L / n)
        um, dm, w, h = (ua + ub) / 2, (da + db) / 2, min(ub - ua, .40) * .82, min(db - da, .40) * .82
        z = z0 + np.sqrt(max(r * r - dm * dm, 0))
        tilt = (0, dm / r * .8) if axis == 'x' else (dm / r * .8, 0)

        def part(p0, p1, q0, q1, dz, col, **k):                  # a box, in halves of the room there is
            (xa, ya), (xb, yb) = on_hull(axis, c, um + p0 * w / 2, dm + q0 * h / 2), on_hull(axis, c, um + p1 * w / 2, dm + q1 * h / 2)
            box(b, min(xa, xb), max(xa, xb), min(ya, yb), max(ya, yb), z + dz, col, tilt=tilt, **k)
        kind = kinds[i % 4]
        if kind == 'aerial' and abs(dm) > .45 * r:               # a dish lies flat only near the middle of the hull
            kind = 'locker'
        if kind == 'hatch':
            q = min(w, h) / 2
            (xa, ya) = on_hull(axis, c, um, dm)
            box(b, xa - q, xa + q, ya - q, ya + q, z + .012, st.slate, bev=.02, tilt=tilt)      # the coaming
            box(b, xa - q + .03, xa + q - .03, ya - q + .03, ya + q - .03, z + .024, st.white * .95, bev=.014, tilt=tilt)
            for sy in (-.5, .5):                                     # two hinges on one side, the latch on the other
                box(b, xa - q + .008, xa - q + .05, ya + sy * q - .016, ya + sy * q + .016, z + .032, st.grey, bev=.004, tilt=tilt)
            box(b, xa + q - .05, xa + q - .012, ya - .02, ya + .02, z + .032, st.amber, bev=.004, tilt=tilt)
        elif kind == 'radiator':
            part(-1, 1, -1, 1, .010, st.dark, bev=.008)
            m = max(3, round(max(w, h) / .05))
            for j in range(m):
                t0, t1 = -.94 + 1.88 * (j + .18) / m, -.94 + 1.88 * (j + .82) / m
                part(*((t0, t1, -.9, .9) if w >= h else (-.9, .9, t0, t1)), .020, rgb('4f7fb8'), bev=.004, metal=.2, gloss=.6)
        elif kind == 'locker':
            part(-1, .25, -.62, .62, .022, st.mid, bev=.012)
            part(-.86, -.20, -.44, .44, .034, st.white * .92, bev=.008)
            part(.25, 1, -.12, .12, .014, st.foil, bev=.006, metal=.4, gloss=.6)
            part(.82, 1, -.34, .34, .020, st.grey, bev=.006)
        else:
            x, y = on_hull(axis, c, um, dm)
            q = min(w, h, .30) * .46
            disc(b, x, y, q * .55, z + .012, st.slate, bev=.012)
            dish(b, st, x, y, q, z + .035, st.white)


def stores(b, st, x, y, z, nx=4, ny=2, seed=0, s=1.):
    """Cargo waiting to be built in: a stack of small containers."""
    for i in range(nx):
        for j in range(ny):
            k = int(R.hash2(np.float32(i), np.float32(j), 910 + seed) * 5.99)
            if k < 5:
                xa, ya = x + .21 * s * i, y + .13 * s * j
                box(b, xa, xa + .185 * s, ya, ya + .105 * s, z + .05 + .04 * (k % 2), (st.white, st.cargo, st.foil, rgb('4f74ad'), st.mid)[k], bev=.012)


def rock(b, cx, cy, r, seed):
    """A small asteroid."""
    v = win(b, cx - 1.4 * r, cx + 1.4 * r, cy - 1.4 * r, cy + 1.4 * r)
    dx, dy = v.X - cx, v.Y - cy
    t = np.arctan2(dy, dx)
    edge = r * (1 + .75 * (R.fbm(np.cos(t) * 1.4 + 5, np.sin(t) * 1.4 + 5, seed) - .48)
                + .10 * (R.fbm(np.cos(t) * 5 + 9, np.sin(t) * 5 + 9, seed + 1) - .48))
    q = np.hypot(dx, dy) / edge
    z = .75 * r * np.sqrt(np.maximum(1 - q ** 2.4, 0)) + .60 * r * (R.fbm(v.X * 1.7, v.Y * 1.7, seed + 2) - .5) \
        + .14 * (R.fbm(v.X * 5, v.Y * 5, seed + 3) - .5)
    for x, y, k in ((-.35, .3, .28), (.25, .45, .17), (-.1, -.35, .22), (.4, -.1, .13)):
        z = z + crater(v.X, v.Y, cx + x * r, cy + y * r, k * r, k * r * .4)
    alb = rgb('8a8078') * (.60 + .55 * R.fbm(v.X * 2.5, v.Y * 2.5, seed + 4) + .15 * R.fbm(v.X * 9, v.Y * 9, seed + 5))[..., None]
    ground(v, q < 1, z.astype(F), alb.astype(F))


def lattice(b, st, x0, y0, x1, y1, w, z=.10, col=None, bay=.42):
    """A girder of two rails, struts and diagonals, w wide, along x or y."""
    col = st.white if col is None else col
    along = x1 - x0 > y1 - y0
    L = max(x1 - x0, y1 - y0)
    P = (lambda t, d: (x0 + t, y0 + d)) if along else (lambda t, d: (x0 + d, y0 + t))
    n = max(1, round(L / bay))
    for i in range(n):
        t0, t1 = i * L / n, (i + 1) * L / n
        d0, d1 = (-w / 2, w / 2) if i % 2 else (w / 2, -w / 2)
        rod(b, *P(t0, d0), *P(t1, d1), .022, z - .05, st.grey)
        rod(b, *P(t0, -w / 2), *P(t0, w / 2), .026, z - .02, st.mid)
    for d in (-w / 2, w / 2):
        rod(b, *P(0, d), *P(L, d), .045, z, col)


def crane(b, st, pts, z=.40):
    """A jointed arm, its grab at the last point."""
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        rod(b, x0, y0, x1, y1, .075, z, st.amber)
    for x, y in pts[:-1]:
        disc(b, x, y, .15, z + .09, st.slate)
        disc(b, x, y, .08, z + .11, st.white, bev=.01)
    x, y = pts[-1]
    for dx, dy in ((-.17, -.10), (-.02, -.21), (.15, -.10)):
        rod(b, x, y, x + dx, y + dy, .035, z + .02, st.white)
    ball(b, x, y, .09, plain(st.slate), z)


def array(b, st, x0, y0, nx, ny, w=35, h=58, gap=2, z=0.):
    """Solar panels, nx by ny. nx may be the columns that are there, a range."""
    for i in (range(nx) if isinstance(nx, int) else nx):
        for j in range(ny):
            panel(b, st, x0 + i * (w + gap) / 64, y0 + j * (h + gap) / 64, w, h,
                  (.04 * ((i * 7 + j) % 3 - 1), .05 * (1 if j % 2 else -1)))


def lift(b, x0, x1, y0, y1, dz, draw):
    """Draw with every height raised by dz (the panels are flat at z .02)."""
    t = canvas_like(b, x0, x1, y0, y1)
    draw(t)
    v = win(b, x0, x1, y0, y1)
    m = (t.view.z > R.EMPTY + 1) & (t.view.z + dz > v.z)
    for ch in Buf.CH:
        getattr(v, ch)[m] = getattr(t.view, ch)[m] + (dz if ch == 'z' else 0)


def wrap(b, x0, x1, y0, y1, cx, cy, r, z0, draw):
    """Draw on a flat ground at z 0, then lay the drawing on the ball at cx, cy, z0, whose poles are
    up and down: its upright lines follow the meridians. Heights below 0 cut into the ball."""
    t = canvas()
    draw(win(t, x0 - .1, x1 + .1, y0 - .1, y1 + .1))
    xm, ym = (x0 + x1) / 2, (y0 + y1) / 2
    lat0 = np.arcsin((ym - cy) / r)
    lon0 = np.arcsin((xm - cx) / (r * np.cos(lat0)))
    ny, nx = b.Y - cy, b.X - cx
    q = r * r - nx ** 2 - ny ** 2
    lat = np.arcsin(np.clip(ny / r, -1, 1))
    lon = np.arcsin(np.clip(nx / np.maximum(r * np.cos(lat), 1e-4), -1, 1))
    x, y = xm + (lon - lon0) * r * np.cos(lat0), ym + (lat - lat0) * r
    m = (q > .01) & (x > x0) & (x < x1) & (y > y0) & (y < y1)
    j = np.clip(((t.H - y[m]) * t.S).astype(int), 0, t.z.shape[0] - 1)
    i = np.clip((x[m] * t.S).astype(int), 0, t.z.shape[1] - 1)
    drawn = t.z[j, i] > R.EMPTY + 1
    m[m] = drawn
    j, i, la, lo = j[drawn], i[drawn], lat[m], lon[m]
    east = np.stack([np.cos(lo), 0 * lo, -np.sin(lo)], -1)
    north = np.stack([-np.sin(la) * np.sin(lo), np.cos(la), -np.sin(la) * np.cos(lo)], -1)
    up = np.stack([np.cos(la) * np.sin(lo), np.sin(la), np.cos(la) * np.cos(lo)], -1)
    n = t.n[j, i]
    for ch in ('alb', 'metal', 'gloss', 'em'):
        getattr(b, ch)[m] = getattr(t, ch)[j, i]
    b.n[m] = n[:, :1] * east + n[:, 1:2] * north + n[:, 2:] * up
    b.z[m] = z0 + np.sqrt(q[m]) + t.z[j, i] * up[:, 2]


def canvas_like(b, x0, x1, y0, y1):
    t = canvas()
    t.view = win(t, x0, x1, y0, y1)
    return t


def crater(X, Y, cx, cy, r, depth):
    d = np.hypot(X - cx, Y - cy) / r
    rim = depth * .35
    return np.where(d < 1, (d * d - 1) * depth + rim, rim * np.exp(-(d - 1) * 5))


def ground(b, mask, z, alb, gloss=.1):
    gy, gx = np.gradient(z)
    b.put(mask, z, (-gx * b.S, gy * b.S, np.ones_like(z)), alb, 0., gloss)


# ---------------------------------------------------------------- the stations
def hangar(b, st, x0, x1, y0, y1, z, craft=(('port', -1),), s=.85 * TUG, f=.09, lean=0.):
    """A bay sunk into the hull, seen straight in through its mouth. It has no floor, for nothing stands
    in free fall: the four walls are alike, with frames and lamps all round and a lock at the far end,
    and each craft is held, 'port' with its nose at a port on the end wall or 'arms' in two arms.
    craft: (how it is held, the way it faces), from the left; they are the picture's tug, a little
    smaller for being some way in. lean: in a hull that is seen a little from its left end, how far
    to the left of the mouth the far end is seen, in cells."""
    if not SHOWN:
        return
    v = win(b, x0 - f, x1 + f, y0 - f, y1 + f)
    v.z[(v.X > x0 - f) & (v.X < x1 + f) & (v.Y > y0 - f) & (v.Y < y1 + f)] = R.EMPTY + 2
    xc, yc, hw, hh = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2
    u, w = (v.X - xc) / hw, (v.Y - yc) / hh
    far = .50
    # the walls close in on the far end; u's inset is less, so all four show the same depth in cells
    iu, iw, off = 1 - (1 - far) * hh / hw, far, -lean / hw
    tu, tw = np.minimum((1 + u) / (1 - iu + off), (1 - u) / (1 - iu - off)), (1 - np.abs(w)) / (1 - iw)
    d = np.clip(np.minimum(tu, tw), 0, 1)                 # 0 at the mouth, 1 at the far end
    k = d / (d + (1 - d) * 2.2)                           # even steps in depth
    side, back = tu < tw, np.minimum(tu, tw) >= 1
    # where on its wall: cells from the wall's middle, before the walls close in
    pos = np.where(side, w * hh / (1 - d * (1 - iw)), (u - off * d) * hw / (1 - d * (1 - iu)))
    half = np.where(side, hh, hw)
    a = np.broadcast_to(np.array([.27, .29, .34], F), u.shape + (3,)).copy()
    a[side] *= .86
    a[np.abs(k * 6 - np.round(k * 6)) < .08] *= .5        # frames all round
    n = np.maximum(1, np.round(half / .21))               # lines of lamps that run in, the same on every wall
    q = (pos / half + 1) / 2 * n
    line = np.abs(q - np.floor(q) - .5) * 2 * half / n
    a[np.abs(q - np.round(q)) * 2 * half / n < .009] *= .6    # and stringers between them
    light = (.10 + .42 * k)[..., None] * np.array([1.0, .95, .86], F)
    e = a * light
    e[(line < .017) & (np.abs(k * 5 - np.floor(k * 5) - .5) < .30)] = st.window * .9
    # the far end: the lock into the station
    bu, bw = (u - off) * hw / (iw * hh), w / iw           # both in halves of the far wall's height
    e[back] = np.array([.15, .16, .19], F)
    lock = back & (np.abs(bu) < .78) & (np.abs(bw) < .70)
    e[back & (np.abs(bu) < .86) & (np.abs(bw) < .78)] = np.array([.05, .055, .07], F)
    e[lock] = np.array([.21, .22, .26], F)
    e[lock & (np.abs(bu) < .035)] = np.array([.05, .055, .07], F)
    m = (np.abs(u) < 1) & (np.abs(w) < 1)
    v.put(m, np.full_like(u, z - .45), (0 * u, 0 * u, np.ones_like(u)), a * .03, 0., .1, e.astype(F))
    # the craft, in the bay and so partly in the shadow of its upper and left edge
    inset, zc = .18 * hh, z - .13
    sl = lean * .18 / (1 - far)                           # how far the walls lean where the craft are
    for i, (hold, face) in enumerate(craft):
        if hold == 'port':                                # its nose in a collar on the end wall
            wall = (x1 - inset if face > 0 else x0 + inset) - sl
            x = wall - face * (.09 + .28 * s)
            rod(b, wall + face * .03, yc, x + face * .25 * s, yc, .050 * s, zc - .02, st.slate)
            rod(b, wall - face * .035, yc, wall - face * .075, yc, .068 * s, zc - .02, st.amber)
            tug(b, st, x, yc, zc, face, s)
        else:                                             # held between an arm from the wall over it and one from under it
            x = x0 + (i + .5) * (x1 - x0) / len(craft) - sl
            tug(b, st, x, yc, zc, face, s)
            for up, at in ((1, .105), (-1, -.115)):
                gx, gy, wy = x + face * at * s, yc + up * .07 * s, (y1 - inset if up > 0 else y0 + inset)
                arm(b, st, [(gx + face * np.sign(at) * .15, wy), (gx, gy)], zc + .08 * s, .40)
    for xa, xb, ya, yb in ((x0 - f, x1 + f, y1, y1 + f), (x0 - f, x1 + f, y0 - f, y0), (x0 - f, x0, y0, y1), (x1, x1 + f, y0, y1)):
        box(b, xa, xb, ya, yb, z + .07, st.white, bev=.03)
    for x in np.linspace(x0, x1, max(5, round((x1 - x0) / .17))):
        for y in (y0 - f / 2, y1 + f / 2):
            disc(b, x, y, .016, z + .09, st.amber * .5, em=st.amber * .8 * bool(st.glow), bev=.005)


def hospital(st):
    """An asteroid with the wards sunk into it: domes break the surface, and a hangar opens on it."""
    b = canvas()
    X, Y = b.X, b.Y
    # the rock: lumps run together, their edges broken by noise
    wx = X + .55 * (R.fbm(X * .7, Y * .7, 31) - .5) + .22 * (R.fbm(X * 2.3, Y * 2.3, 32) - .5)
    wy = Y + .55 * (R.fbm(X * .7, Y * .7, 33) - .5) + .22 * (R.fbm(X * 2.3, Y * 2.3, 34) - .5)
    acc = np.zeros_like(X)
    for x, y, rx, ry, h in ((5.3, 6.5, 4.3, 3.2, 1.75), (2.3, 6.2, 1.95, 2.5, 1.25), (3.5, 8.3, 2.3, 1.6, 1.35),
                            (7.6, 8.2, 2.7, 1.8, 1.45), (8.7, 5.2, 2.95, 2.75, 1.45), (4.3, 4.2, 2.7, 1.7, 1.2),
                            (9.9, 7.2, 1.65, 1.7, 1.15), (10.35, 4.0, 1.5, 2.1, 1.35), (7.0, 3.1, 1.5, 1.35, 1.1)):
        q = ((wx - x) / rx) ** 2 + ((wy - y) / ry) ** 2
        acc += np.where(q < 1, (h * np.sqrt(np.maximum(1 - q, 0))) ** 5, 0)
    z = acc ** .2
    rock = acc > 1e-4
    z = z + 1.0 * (R.fbm(X * .6, Y * .6, 5) - .5) + .34 * (R.fbm(X * 1.9, Y * 1.9, 6) - .5) + .05 * R.fbm(X * 9, Y * 9, 7)
    ridge = 1 - 2 * np.abs(R.fbm(X * .55 + 3, Y * .55, 12) - .5)
    z = z + .55 * np.clip(ridge - .80, 0, 1)
    for x, y, r, d in ((2.6, 8.4, .55, .20), (9.3, 8.0, .60, .22), (5.1, 5.3, .42, .15), (7.6, 9.1, .30, .11), (3.4, 7.2, .26, .09),
                       (10.5, 6.9, .30, .11), (6.7, 5.6, .24, .08), (4.6, 3.3, .30, .10), (1.4, 7.3, .32, .12)):
        z = z + crater(X, Y, x, y, r, d)
    # rock thrown up round each dome as it was dug in: x, y, radius, height of the centre, rim
    domes = ((8.55, 4.55, 2.72, -.25, 2.25), (5.45, 3.55, 1.35, .10, 1.0), (1.55, 5.0, 1.15, .62, .95),
             (3.45, 5.75, 1.45, .95, 1.0), (6.05, 9.55, 1.50, -.75, 1.2))
    built = (2, 4), (2, 3), (1, 2), (2, 3), (3, 4)
    for i, (x, y, r, c, rim) in enumerate(domes):
        a = np.hypot(X - x, Y - y)
        if STAGE < built[i][0]:                                    # only its pit so far, dug in steps
            q = np.clip(1.02 - a / rim, 0, 1) * 4.2
            z = z - .30 * (np.floor(q) + np.clip((q - np.floor(q)) / .35, 0, 1))
        z = z + (.12 + .75 * np.clip(R.fbm(X * 1.7, Y * 1.7, 40 + i) - .32, 0, 1)) * np.exp(-((a - rim - .12) / .30) ** 2)
    # level ground for the hangar
    hx0, hx1, hy0, hy1, hz = 4.85, 7.20, 7.20, 8.00, 1.80
    out = np.hypot(np.maximum(np.maximum(hx0 - X, X - hx1), 0), np.maximum(np.maximum(hy0 - Y, Y - hy1), 0))
    k = np.clip((out - .15) / .75, 0, 1)
    k = k * k * (3 - 2 * k)
    z = hz * (1 - k) + z * k + .05 * (1 - k) * (R.fbm(X * 5, Y * 5, 13) - .5)
    tone = R.fbm(X * .9, Y * .9, 8)
    alb = (rgb('8a8078') * (.62 + .5 * tone)[..., None] + rgb('6a5a4c') * np.clip(tone * 2 - 1, 0, 1)[..., None] * .4) \
        * (.86 + .28 * R.fbm(X * 6, Y * 6, 9))[..., None]
    ground(b, rock, z.astype(F), alb.astype(F))
    step(2)
    hangar(b, st, hx0, hx1, hy0, hy1, hz, (('port', -1), ('arms', 1)))
    step(*built[0])
    # the main ward: two decks of windows over its waist and two under it, and the blue cross
    blue = rgb('2558b0')
    cx, cy, r, c, _ = domes[0]
    rows = [(cy + y, v, .040, .055) for y in (.48, .76) for v in np.arange(-.52, -.10, .052)]
    rows += [(cy - y, v, .040, .055) for y in (.48, .76) for v in np.arange(-.52, .56, .052)]
    ball(b, cx, cy, r, plates(st, st.white, r, su=(cy - 1.8, cy - 1.12, cy + .18, cy + 1.2, cy + 1.8), nv=14, seed=22,
                              wins=rows, bands=[(cy - .07, cy + .07, st.cargo)],
                              patches=[(cy - 1.12, cy - .16, -1, 1, st.mid), (cy + .28, cy + 1.08, .064, .160, blue),
                                       (cy + .55, cy + .81, .010, .214, blue)]), c, axis='y')
    # the others
    for i, (x, y, r, c, rim) in enumerate(domes[1:]):
        step(*built[i + 1])
        n = (11, 9, 9, 9)[i]
        up = (0, 0, 0, .55)[i]
        wins = [(y + up + dy, v, .038, .052) for dy in (.17, .44) for v in np.linspace(-.42, .42, n)] if n else []
        ball(b, x, y, r, plates(st, st.white, r, su=(y - .55 * r, y + .5 * r), nv=8, seed=24 + i, wins=wins,
                                bands=[(y + up - .05, y + up + .03, st.cargo)] if n else [],
                                patches=[] if n else [(y - .5 * r, y + .5 * r, -1, 1, st.mid)]), c, axis='y')
    step(3)
    dish(b, st, 9.75, 8.55, .36, 1.35, st.white)
    # windows and a lock cut into the rock: the wards go on below it
    for x, y, n in ((2.55, 7.75, 5), (8.75, 7.75, 6), (3.35, 3.75, 4)):
        g = win(b, x, x + .16 * n, y - .1, y + .1)
        zz = float(g.z.max()) + .03
        box(b, x - .08, x + .16 * n + .08, y - .12, y + .12, zz, st.grey, bev=.03)
        lamps(b, st, x, x + .16 * n, y - .05, y + .05, zz + .01, n)
    step(1, until=4)                                               # the builders
    for pts in (((7.0, 6.6), (7.7, 7.0), (8.15, 6.3), (7.95, 5.6)), ((10.6, 6.6), (10.1, 6.1), (10.2, 5.4), (9.6, 5.1)),
                ((6.9, 2.6), (6.5, 3.1), (6.1, 2.9), (5.8, 3.4)), ((2.4, 7.1), (2.9, 7.0), (2.8, 6.4), (3.2, 6.2))):
        builder(b, st, pts)
    stores(b, st, 5.0, 6.35, 1.95, 5, 3, 1)
    stores(b, st, 9.4, 7.3, 1.75, 4, 2, 2)
    for x, y, f in ((.7, 9.9, 1), (10.9, 9.7, -1), (3.3, 11.0, 1), (1.0, 2.6, 1), (11.2, 1.7, -1)):
        tug(b, st, x, y, .5, f, TUG)
    return b


def drydock(st):
    """The yard: a bowed cradle of five ribs between two long girders, and in it a great ship, plated
    ahead and bare frames behind."""
    b = canvas()
    X, Y = b.X, b.Y
    c, top, bot = 5.85, 9.15, 2.55
    prof = [(1.50 + 2.9 * (1 - np.cos(t)), 1.02 * np.sin(t) ** .92) for t in np.linspace(.03, np.pi / 2, 28)] \
        + [(8.0 + 1.7 * t, 1.02 - .27 * t * t) for t in np.linspace(0, 1, 10)]
    at = lambda x: float(np.interp(x, *zip(*prof)))
    step(4)
    # inside the unplated hull: dark, with decks, a spine of tanks and work lamps
    v = win(b, 5.0, 9.7, c - 1.05, c + 1.05)
    rr = np.interp(v.X, *zip(*prof))
    deck = np.abs((v.Y - c) / .24 - np.round((v.Y - c) / .24)) < .10
    a = np.where(deck[..., None], st.slate, np.array([.018, .024, .040], F))
    spots = (R.hash2(np.floor(v.X * 9), np.floor((v.Y - c) / .24 + .5), 160) > .72) & (np.abs(v.X * 9 - np.floor(v.X * 9) - .5) < .14) \
        & (np.abs((v.Y - c) / .24 - np.floor((v.Y - c) / .24) - .70) < .10)
    v.put((np.abs(v.Y - c) < rr * .95) & (v.X > 5.0), np.full_like(v.X, -.55), (0 * v.X, 0 * v.X, np.ones_like(v.X)), a, 0., .2,
          np.where(spots[..., None], st.window * .9 * st.glow, 0).astype(F))
    for i, x in enumerate(np.arange(5.3, 9.3, .68)):
        rev(b, 'x', can(x, x + .60, .30, .12), c, plates(st, st.white if i % 2 else st.mid, .30, su=(x + .3,), nv=4, seed=161 + i, pitch=.12,
                                                         bands=[(x + .26, x + .31, st.amber if i % 3 else st.resource)]), -.30)
    # frames and stringers
    for x in np.arange(5.05, 9.72, .29):
        rev(b, 'x', [(x - .020, at(x) - .02), (x + .020, at(x) - .02)], c, plain(st.grey, .2, .5))
    v = win(b, 5.0, 9.72, c - 1.05, c + 1.05)
    d = (v.Y - c) / np.maximum(np.interp(v.X, *zip(*prof)) - .04, .01)
    th = np.arcsin(np.clip(d, -1, 1)) / (np.pi / 2) * 7
    rq = np.interp(v.X, *zip(*prof)) - .05
    v.put((np.abs(d) < 1) & (np.abs(th - np.round(th)) * rq * np.pi / 14 < .014), rq * np.sqrt(np.maximum(1 - d * d, 0)),
          (0 * d, d, np.sqrt(np.maximum(1 - d * d, 0)) + .01), st.mid, .2, .5)
    # the shell: whole ahead, plates missing towards the stern
    t = canvas()
    rows = [('long', p, 2.35, 7.2, .062) for p in (.20, .28, -.24, -.32, -.40)] + [('long', .52, 3.0, 6.2, .062)]
    rev(t, 'x', prof, c, decked(plates(st, st.white, 1.02, su=(2.4, 3.3, 4.4, 5.5, 6.6), nv=7, seed=170, pitch=.13,
                                       bands=[(3.42, 3.50, st.cargo)], patches=[(3.55, 4.4, -1, 1, st.mid), (4.4, 7.6, -.07, .09, rgb('4f74ad'))]), st, rows, 171, .017, .024))
    v, w = win(b, 1.4, 7.9, c - 1.1, c + 1.1), win(t, 1.4, 7.9, c - 1.1, c + 1.1)
    d = np.arcsin(np.clip((v.Y - c) / np.interp(v.X, *zip(*prof)), -1, 1)) / (np.pi / 2)
    i, j = np.floor((v.X - 5.05) / .29), np.floor((d + 1) * 7)
    gone = (i >= 0) & (R.hash2(i, j, 172) < .10 + i * .115)
    m = (w.z > R.EMPTY + 1) & ~gone & (w.z > v.z)
    for ch in Buf.CH:
        getattr(v, ch)[m] = getattr(w, ch)[m]
    for x, y in ((2.75, .40), (3.95, -.52), (4.75, .58)):         # locks and domes on the finished part
        z = np.sqrt(at(x) ** 2 - y * y)
        disc(b, x, c + y, .085, z + .02, st.slate, bev=.02)
        lamp(b, st, x, c + y, z + .04, .035)
    # the stern: thrust frame, two engines in place, the third on its way in
    rev(b, 'x', [(9.62, .78), (9.80, .74)], c, plain(st.slate))
    def engine(x, y, z):
        rev(b, 'x', [(x, .10), (x + .14, .15), (x + .22, .08), (x + .62, .25)], y, plain(st.dark * 2.6, .35, .6), z)
        for q in (.34, .46, .60):
            k = .08 + (q - .22) / .40 * .17
            rev(b, 'x', [(x + q, k + .014), (x + q + .025, k + .020)], y, plain(st.grey), z)
    engine(9.80, c + .42, .1)
    engine(9.80, c - .42, .1)
    engine(10.32, c + .02, .5)
    # the long girders, with a tube for the crews inside them
    for s, y in ((1, top), (-1, bot)):
        step(1 if s < 0 else 2)
        girder(b, st, [(.35, y), (11.65, y)], .50, .42, .24, .030)
        rod(b, .5, y, 11.5, y, .085, .16, st.tube)
        for k, x in enumerate(np.arange(.75, 11.4, .48)):
            lamp(b, st, x, y - s * .25, .46, .020)
    # quarters, tanks and shops along them, no two alike
    for i, (x, w, r0) in enumerate(((1.25, .95, .25), (4.05, 1.25, .30), (7.10, .85, .25), (9.35, 1.15, .28))):
        step(2 + i % 2, 3 + i % 2)
        rev(b, 'x', can(x, x + w, r0, .10), top + .36, decked(plates(st, st.white, r0, su=(x + .2, x + w - .2), nv=5, seed=180 + i, pitch=.11,
            bands=[(x + w - .16, x + w - .11, st.cargo)]), st, [('long', q, x + .14, x + w - .22, PITCH) for q in ((-.42, .42) if r0 > .27 else (0.,))], 181 + i), .28)
    for i, (x, w, r0) in enumerate(((2.05, 1.05, .28), (5.25, 1.50, .33), (8.55, 1.00, .26))):
        step(1 + i, 2 + i)
        rev(b, 'x', can(x, x + w, r0, .10), bot - .38, decked(plates(st, st.mid if i % 2 else st.white, r0, su=(x + .25, x + w - .25), nv=5, seed=186 + i, pitch=.11,
            bands=[(x + .12, x + .17, st.cargo)]), st, [('long', q, x + .23, x + w - .14, PITCH) for q in ((-.42, .42) if r0 > .27 else (0.,))], 188 + i), .28)
    step(3)
    for x, y, r0, k in ((3.15, bot - .34, .22, 0), (3.62, bot - .34, .22, 1), (4.09, bot - .34, .22, 2), (10.2, bot - .33, .20, 3), (10.62, bot - .33, .20, 4),
                        (2.85, top + .33, .19, 5), (3.25, top + .33, .19, 6), (8.55, top + .34, .21, 7)):
        ball(b, x, y, r0, plates(st, st.white if k % 3 else st.foil, r0, su=(x,), nv=4, seed=190 + k, pitch=.10), .30)
    step(2, 3)
    # the control tower and the power wings over the middle rib
    rev(b, 'y', [(top + .15, .26), (top + .45, .26), (top + .60, .42), (10.55, .42), (10.70, .30), (11.05, .30), (11.12, .16), (11.25, .10)], 6.0,
        decked(plates(st, st.white, .42, su=(top + .6, 10.2, 10.7), nv=6, seed=36, pitch=.11, bands=[(10.60, 10.65, st.cargo)]), st,
               [('round', y, -.72, .72, round_pitch(q)) for y, q in ((10.02, .42), (10.30, .42), (10.90, .30))], 37), .45)
    step(3)
    rod(b, 6.0, 11.2, 6.0, 11.75, .018, .5, st.grey)
    lamp(b, st, 6.0, 11.76, .54, .035, st.shuttle * 2)
    for s in (-1, 1):
        step(4 if s > 0 else 3)
        x0 = 6.62 if s > 0 else 3.10
        lift(b, x0 - .1, x0 + 2.4, 9.85, 11.1, .42, lambda q: array(q, st, x0, 9.98, 8, 3, 16, 20))
        rod(b, 6.0 + s * .3, 10.49, 6.0 + s * 2.95, 10.49, .030, .50, st.foil)
    step(4)
    # hull rings and plates wait their turn, held off the girders
    def section(x, y, r0, a0, a1, z=.1):
        v = win(b, x - r0 - .1, x + r0 + .1, y - r0 - .1, y + r0 + .1)
        dx, dy = v.X - x, v.Y - y
        q, t = np.hypot(dx, dy), np.degrees(np.arctan2(dy, dx)) % 360
        inside = (t > a0) & (t < a1)
        v.put(inside & (np.abs(q - r0) < .035), np.full_like(q, z + .04), (dx / r0 * (q - r0) * 20, dy / r0 * (q - r0) * 20, np.ones_like(q)), st.white)
        v.put(inside & (np.abs(q - r0 + .14) < .022), np.full_like(q, z), (0 * q, 0 * q, np.ones_like(q)), st.grey)
        k = np.abs(t / 9 - np.round(t / 9)) * 9 * np.pi / 180 * q
        v.put(inside & (q < r0) & (q > r0 - .14) & (k < .010), np.full_like(q, z - .01), (0 * q, 0 * q, np.ones_like(q)), st.mid)
    section(4.85, 7.15, .92, 28, 152)
    section(4.85, 6.90, .92, 28, 152, .0)
    section(7.35, 4.50, .90, 205, 335)
    section(9.75, 7.05, .74, 20, 160)
    for i in range(3):                                             # curved plates, seen on the slant
        rev(b, 'x', can(2.05 + .36 * i, 2.36 + .36 * i, .40, .02), 8.05, plates(st, rgb('b4bdcb'), .40, nv=6, seed=200 + i, pitch=.10), -.1)
    step(1)
    # a lighter unloading at the lower girder
    rev(b, 'x', [(3.55, .06), (3.72, .17), (4.10, .23), (5.05, .23), (5.15, .17)], 3.18,
        decked(plates(st, st.white, .23, su=(4.1, 4.6), nv=4, seed=205, pitch=.10, bands=[(4.98, 5.04, st.shuttle)]), st, [('long', .18, 3.74, 4.08, PITCH)], 206), .25)
    for s in (-1, 1):
        rod(b, 5.15, 3.18 + s * .09, 5.30, 3.18 + s * .09, .05, .25, st.dark * 2.6)
    for i in range(6):
        rev(b, 'y', can(2.92, 3.30, .085, .04), 9.05 + .20 * i, plain([st.foil, st.white, st.tube][i % 3], .2, .5), .25)
    # the ribs bow round the ship
    for k, x in enumerate((1.05, 3.45, 6.0, 8.55, 10.95)):
        bow = (k - 2) * .30
        first = (3, 2, 1, 2, 3)[k]
        step(first)
        reach = .15 if STAGE == first < 3 else 1                  # it goes up from the lower girder
        q = np.linspace(-1, reach, 15 if reach == 1 else 9)
        pts = [(x + bow * (1 - t * t), (top + bot) / 2 + t * (top - bot) / 2) for t in q]
        girder(b, st, pts, .24, [.46 + .82 * np.sqrt(1 - t * t) for t in q], .20, .024)
        for y in (top, bot)[reach < 1:]:
            ball(b, x, y, .27, plates(st, st.white, .27, su=(x - .1, x + .1), nv=5, seed=210 + k, pitch=.10), .42)    # a joint: no windows
        for t in (-.62, -.34, .34, .62)[:4 if reach == 1 else 2]:  # floodlights that face the hull
            lamp(b, st, x + bow * (1 - t * t), (top + bot) / 2 + t * (top - bot) / 2, .60 + .82 * np.sqrt(1 - t * t), .034)
    # cranes at work, some with a welder's spark
    blue = np.array([.55, .80, 1.5], F)
    for pts, spark in ((((2.35, 8.92), (2.80, 8.20), (2.50, 7.30), (2.95, 6.72)), 0), (((5.30, 8.90), (5.85, 8.25), (5.45, 7.55), (5.70, 6.80)), 1),
                       (((7.40, 8.90), (6.95, 8.10), (7.45, 7.40), (7.20, 6.72)), 1), (((9.35, 8.90), (8.85, 8.15), (9.20, 7.45), (8.95, 6.70)), 0),
                       (((2.80, 2.80), (2.35, 3.55), (2.85, 4.20), (2.65, 5.10)), 0), (((6.45, 2.80), (6.95, 3.45), (6.45, 4.15), (6.75, 4.85)), 1),
                       (((8.00, 2.80), (8.50, 3.50), (8.05, 4.20), (8.35, 4.92)), 1), (((10.30, 2.80), (9.80, 3.60), (10.55, 4.45), (10.42, 5.70)), 0)):
        step(3 if pts[0][1] > 5 else 2)
        spark = spark and STAGE == 4
        arm(b, st, pts, .95 if spark or pts[0][1] > 5 else .85)
        if spark:
            disc(b, *pts[-1], .030, 1.12, blue * .3, em=blue * 1.6 * bool(st.glow), bev=.004)
    step(1, until=4)
    stores(b, st, 7.0, 2.95, .3, 7, 3, 3)
    stores(b, st, 1.6, 2.95, .3, 5, 2, 4)
    for x, y, f in ((4.4, 5.6, 1), (8.0, 5.6, -1)):                # at this size two are enough
        tug(b, st, x, y, .3, f, TUG)
    step(1)
    for x, y, f in ((1.7, 4.4, 1), (10.3, 8.25, -1), (4.9, 4.15, -1), (1.3, 10.7, 1)):
        tug(b, st, x, y, .3, f, TUG)
    for ch in Buf.CH:                                              # to the middle of the picture
        getattr(b, ch)[...] = np.roll(getattr(b, ch), round(.70 * S), 0)
    return b


G = .22                                                          # the ground under the buildings


def terrain(seed, keep, big, routes, shape=None):
    """Lunar ground 12 x 12: craters off the kept rectangles, the big ones, and roads plowed
    through them: a crater that a road crosses keeps its parts on both sides.

    shape(X, Y, z, alb) changes the ground, and also returns how much of a crater shows (0..1)."""
    b = canvas()
    X, Y = b.X, b.Y
    k = seed * 10
    z = .55 * (R.fbm(X * .35, Y * .35, k) - .5) + .10 * R.fbm(X * 1.7, Y * 1.7, k + 1) + .035 * R.fbm(X * 7, Y * 7, k + 2)
    g = np.random.default_rng(seed + 8)
    spots, tries = [], 0
    while len(spots) < 95 and tries < 6000:
        tries += 1
        r = .07 + .55 * g.random() ** 4
        x, y = g.uniform(0, N), g.uniform(0, N)
        if any(x0 - r < x < x1 + r and y0 - r < y < y1 + r for x0, x1, y0, y1 in keep) and r > .13:
            continue
        if all(np.hypot(x - a, y - c) > (r + d) * .9 for a, c, d in spots):
            spots.append((x, y, r))
    pits = np.zeros_like(X)
    for x, y, r in spots + list(big):
        pits += crater(X, Y, x, y, r, r * .42)
    alb = rgb('96928c') * (.70 + .42 * R.fbm(X * .8, Y * .8, k + 3) + .16 * R.fbm(X * 11, Y * 11, k + 4))[..., None]
    d = np.full(X.shape, 9., F)
    for (x0, y0), (x1, y1) in routes:
        L2 = (x1 - x0) ** 2 + (y1 - y0) ** 2
        t = np.clip(((X - x0) * (x1 - x0) + (Y - y0) * (y1 - y0)) / L2, 0, 1)
        d = np.minimum(d, np.hypot(X - x0 - t * (x1 - x0), Y - y0 - t * (y1 - y0)))
    d = d + .05 * (R.fbm(X * 4, Y * 4, k + 5) - .5)
    road = np.clip((.24 - d) * 14, 0, 1)
    # the road's bed, and the loose soil the plow left along it
    z = z - .05 * road + (.03 + .05 * R.fbm(X * 6, Y * 6, k + 6)) * np.exp(-((d - .31) / .055) ** 2)
    alb = alb * (1 - .30 * road - .18 * road * (np.abs(d - .12) < .035))[..., None]
    shown = 1 - road
    if shape:
        z, alb, m = shape(X, Y, z, alb)
        shown = shown * m
    z = z + pits * shown
    ground(b, np.ones(X.shape, bool), z.astype(F), alb.astype(F))
    return b


def solar_field(b, st, x0, y0, nx, ny, w=37, h=66):
    if not nx or not ny:
        return
    x1, y1 = x0 + nx * (w + 2) / 64, y0 + ny * (h + 2) / 64
    box(b, x0 - .11, x1 + .08, y0 - .07, y1 + .08, G + .02, st.slate, bev=.02)
    lift(b, x0 - .2, x1 + .2, y0 - .2, y1 + .2, G + .12, lambda t: array(t, st, x0, y0, nx, ny, w, h))


def greenhouse(b, st, x, y0, axis='y'):
    """A half-buried glass gallery 1.34 long, from y0 up (or from x0 along, with axis x)."""
    along = lambda a0, a1, c0, c1: (c0, c1, a0, a1) if axis == 'y' else (a0, a1, c0, c1)
    c, t0 = (x, y0) if axis == 'y' else (y0, x)
    box(b, *along(t0 - .08, t0 + 1.42, c - .31, c + .31), G + .05, st.grey, bev=.04)
    rev(b, axis, can(t0, t0 + 1.34, .25, .06), c, plain(rgb('3f7f58'), .15, 1.), G)
    for k in range(7):
        t = t0 + .07 + .20 * k
        rev(b, axis, [(t - .014, .256), (t + .014, .256)], c, plain(st.white), G)
    e = (c, t0 + .04, c, t0 + 1.30) if axis == 'y' else (t0 + .04, c, t0 + 1.30, c)
    rod(b, *e, .016, G + .25, st.white)


def tunnel(b, st, x0, y0, x1, y1):
    rev(b, *(('x', can(x0, x1, .20, .04), y0) if y0 == y1 else ('y', can(y0, y1, .20, .04), x0)),
        plates(st, st.white, .2, nv=2, seed=46), G)


def biodome(b, st, x, y, col, k, r=.78):
    disc(b, x, y, r + .12, G + .10, st.mid, bev=.05)
    disc(b, x, y, r + .06, G + .12, st.slate, bev=.02)
    if PLATED == 1:
        dome(b, st, x, y, r, G + .10, rgb(col), k)
        return
    hoop = np.linspace(0, 2 * np.pi, 25)                           # ribs, still without their glass
    for q in (.99, .72, .38):
        for t0, t1 in zip(hoop, hoop[1:]):
            rod(b, x + q * r * np.cos(t0), y + q * r * np.sin(t0), x + q * r * np.cos(t1), y + q * r * np.sin(t1), .018, G + .1 + .55 * r * np.sqrt(1 - q * q), st.white)
    for t in np.arange(6) * np.pi / 3 + .2:
        for q0, q1 in ((.99, .72), (.72, .38), (.38, .02)):
            h = G + .1 + .55 * r * np.sqrt(1 - ((q0 + q1) / 2) ** 2)
            rod(b, x + q0 * r * np.cos(t), y + q0 * r * np.sin(t), x + q1 * r * np.cos(t), y + q1 * r * np.sin(t), .018, h, st.white)


GARDEN, HOME = '5a9a58', 'c9a860'


def airlock(b, st, x, y):
    box(b, x - .28, x + .28, y - .235, y + .235, G + .34, st.white, bev=.04)
    box(b, x - .28, x + .28, y - .145, y - .065, G + .345, st.cargo, bev=.01)
    lamps(b, st, x - .18, x + .18, y + .055, y + .145, G + .35, 3)


def reactor(b, st, x, y):
    """The reactor behind its own bank, with radiators."""
    v = win(b, x - 1.4, x + 1.4, y - 1.4, y + 1.5)
    q = np.hypot(v.X - x, v.Y - y)
    bank = G + .30 * np.exp(-((q - 1.08) / .13) ** 2) + .05 * R.fbm(v.X * 7, v.Y * 7, 52)
    ground(v, (q > .82) & (q < 1.36), bank.astype(F), np.broadcast_to(rgb('8a867f'), q.shape + (3,)) * (.8 + .3 * R.fbm(v.X * 8, v.Y * 8, 53))[..., None])
    for t in np.arange(8) * np.pi / 4 + .39:
        rod(b, x + .34 * np.cos(t), y + .34 * np.sin(t), x + .78 * np.cos(t), y + .78 * np.sin(t), .06, G + .10, st.white)
    ball(b, x, y, .46, plates(st, st.foil, .46, su=(x - .2, x + .2), nv=3, seed=54, metal=.3, gloss=.6), G)
    disc(b, x, y, .12, G + .46, st.window * .5, em=st.window * st.glow, bev=.01)


def pad(b, st, x, y, r=1.32, lander=True):
    disc(b, x, y, r, G + .06, rgb('6c6e74'), bev=.05)
    disc(b, x, y, r - .12, G + .07, rgb('54575e'), bev=.01)
    v = win(b, x - r, x + r, y - r, y + r)
    q = np.hypot(v.X - x, v.Y - y)
    v.put(np.abs(q - r + .34) < .035, np.full_like(q, G + .075), (0 * q, 0 * q, np.ones_like(q)), st.amber)
    for t in np.arange(8) * np.pi / 4:
        disc(b, x + (r - .22) * np.cos(t), y + (r - .22) * np.sin(t), .05, G + .09, st.window * .5, em=st.window * st.glow, bev=.01)
    # four pointers to the centre; they show between a lander's legs
    k = (r - .34) / .96
    dx, dy = np.abs(v.X - x) / k, np.abs(v.Y - y) / k
    far, off = np.maximum(dx, dy), np.minimum(dx, dy)
    point = (far > .50) & (far < .74) & (off < .42 * (far - .50)) & (off > .42 * (far - .50) - .055)
    flat = (0 * q, 0 * q, np.ones_like(q))
    v.put(point, np.full_like(q, G + .078), flat, st.amber)
    if not lander:
        # an empty pad shows the rest of its alignment target: an X that narrows to a ring
        along, across = (dx + dy) / np.sqrt(2), np.abs(dx - dy) / np.sqrt(2)
        arm = (along > .22) & (along < .80) & (across < .022 + .13 * (along - .22)) & (np.abs(along - .60) > .022)
        ring = np.abs(q / k - .125) < .022
        v.put(arm | ring, np.full_like(q, G + .078), flat, st.white)
        disc(b, x, y, .045 * k, G + .085, st.window * .5, em=st.window * st.glow, bev=.005)
        for t in np.arange(4) * np.pi / 2 + np.pi / 4:
            disc(b, x + .87 * k * np.cos(t), y + .87 * k * np.sin(t), .030, G + .085, st.window * .5, em=st.window * st.glow, bev=.005)
        return
    for t in np.arange(4) * np.pi / 2 + np.pi / 4:
        fx, fy = x + .68 * np.cos(t), y + .68 * np.sin(t)
        rod(b, x, y, fx, fy, .035, G + .2, st.white)
        disc(b, fx, fy, .10, G + .16, st.grey)
    box(b, x - .34, x + .34, y - .34, y + .34, G + .42, st.foil, bev=.12, metal=.3, gloss=.6)
    ball(b, x, y, .29, plates(st, st.white, .29, nv=4, seed=55), G + .36)
    cupola(b, st, x, y, .13, G + .62)


def tank(b, st, x, y, r, seed, col=None):
    """A round tank on its ring of footings."""
    disc(b, x, y, r + .14, G + .07, st.slate, bev=.04)
    for t in np.arange(6) * np.pi / 3 + .3:
        fx, fy = x + (r + .06) * np.cos(t), y + (r + .06) * np.sin(t)
        box(b, fx - .05, fx + .05, fy - .05, fy + .05, G + .22, st.grey, bev=.01)
    ball(b, x, y, r, plates(st, st.white, r, su=(x - .53 * r, x + .53 * r), nv=8, seed=seed,
                            bands=[(x - .07, x + .07, st.cargo if col is None else col)]), G - .05)
    disc(b, x, y, .13, G + r - .04, st.slate)
    disc(b, x, y, .07, G + r - .02, st.white, bev=.01)


def pipe(b, st, *pts):
    """A pair of pipes along the points, on low trestles."""
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        L = np.hypot(x1 - x0, y1 - y0)
        ux, uy = (x1 - x0) / L, (y1 - y0) / L
        for t in np.arange(.3, L, .62):
            x, y = x0 + ux * t, y0 + uy * t
            rod(b, x - .15 * uy, y + .15 * ux, x + .15 * uy, y - .15 * ux, .035, G + .06, st.slate)
        for o, col in ((-.075, st.foil), (.075, st.white)):
            rod(b, x0 - uy * o, y0 + ux * o, x1 - uy * o, y1 + ux * o, .048, G + .12, col)


def truck(b, st, x, y, z, along='x', load=None):
    sx, sy = (.17, .09) if along == 'x' else (.09, .17)
    box(b, x - sx, x + sx, y - sy, y + sy, z + .10, st.amber, bev=.02)
    box(b, x - sx * .55, x + sx * .85, y - sy * .7, y + sy * .7, z + .12, st.slate if load is None else rgb(load), bev=.02)
    lx, ly = (x - sx, y) if along == 'x' else (x, y - sy)
    disc(b, lx, ly, .035, z + .14, st.window * .5, em=st.window * st.glow, bev=.005)


def settlement(st):
    """The town on the Moon: homes and gardens, with its power and its landing pad."""
    b = terrain(4, ((.3, 6.0, 8.6, 11.7), (2.2, 7.0, .8, 6.3), (.3, 2.4, .3, 3.9), (6.1, 11.6, 8.6, 11.6)),
                ((11.35, 5.05, .42), (.55, 4.75, .36), (6.35, .35, .30), (9.3, 2.5, .95), (8.0, 6.9, .50), (8.75, 5.30, .52)),
                [((2.45, 5.05), (11.0, 5.05)), ((2.45, .7), (2.45, 5.05)), ((11.0, 5.05), (11.0, 8.6)),
                 ((2.45, 5.05), (2.45, 8.6)), ((5.2, 5.05), (5.2, 4.2))])
    step(2)
    solar_field(b, st, .66, 9.12, by_stage(0, 4, 6, 8), 2)
    box(b, 2.27, 2.63, 8.55, 9.05, G + .22, st.mid, bev=.03)
    for x in (.98, 1.72):
        step(3 if x < 1 else 4)
        for y0 in (.65, 2.35):
            greenhouse(b, st, x, y0)
    step(3)
    for p in ((3.75, 1.75, 6.05, 1.75), (3.75, 3.55, 6.05, 3.55), (3.75, 1.75, 3.75, 3.55), (6.05, 1.75, 6.05, 3.55)):
        tunnel(b, st, *p)
    for x, y, col, k, when in ((3.75, 1.75, HOME, 47, (1, 2)), (6.05, 3.55, HOME, 48, (2, 3)),
                               (3.75, 3.55, GARDEN, 49, (3, 4)), (6.05, 1.75, GARDEN, 50, (2, 4))):
        step(*when)
        biodome(b, st, x, y, col, k)
    step(2, 3)
    ball(b, 4.9, 2.65, .46, plates(st, st.white, .46, su=(4.7, 5.1), nv=4, seed=51, bands=[(4.84, 4.96, st.cargo)]), G - .1)
    step(3)
    cupola(b, st, 4.9, 2.65, .20, G + .34)
    for p in ((3.75, 1.75, 4.9, 2.65), (4.9, 2.65, 6.05, 3.55)):
        rod(b, *p, .09, G + .05, st.tube)
    airlock(b, st, 5.2, 4.385)
    step(3)
    reactor(b, st, 7.3, 10.2)
    step(1, until=4)                                               # the builders' stores and trucks
    stores(b, st, 8.1, 7.6, G - .05, 6, 4, 5, 1.3)
    stores(b, st, 3.0, 6.0, G - .05, by_stage(6, 4, 3, 0), 3, 6, 1.3)
    truck(b, st, 5.2, 5.1, .02, load='c48f3c')
    truck(b, st, 2.5, 2.8, .02, 'y')
    crane(b, st, [(5.35, 4.35), (5.0, 3.6), (5.6, 3.0)] if STAGE < 3 else [(2.75, 4.4), (2.45, 3.9), (2.75, 3.5)], 1.0)
    step(1)
    pad(b, st, 10.2, 10.0)
    truck(b, st, 7.6, 5.13, .02)
    return b


def depot(st):
    """The Fuel Depot: a ring of tanks round the valve house, two tanker pads and the plant."""
    hub, ring = (8.25, 8.25), 2.45
    b = terrain(9, ((4.8, 11.8, 4.8, 11.8), (.5, 3.9, 4.8, 11.6), (.4, 11.7, .4, 3.8)),
                ((4.5, 11.5, .30), (.42, 8.15, .28), (.95, 4.60, .46), (4.62, 5.55, .34), (11.6, 5.2, .24)),
                [((.0, 4.35), (12.0, 4.35)), ((4.35, 4.35), (4.35, 10.6)), ((3.2, 9.95), (4.35, 9.95)), ((3.2, 6.65), (4.35, 6.65))])
    # the tanks, and the pipes from the valve house to them, the pads and the plant
    at = [(hub[0] + ring * np.cos(t), hub[1] + ring * np.sin(t)) for t in np.arange(6) * np.pi / 3 + np.pi / 6]
    built = (1, 2), (2, 3), (2, 3), (3, 4), (3, 4), (3, 4)
    for (x, y), when in zip(at, built):
        step(when[0])
        pipe(b, st, hub, (x, y))
    step(2)
    pipe(b, st, hub, (4.85, 8.25), (2.2, 8.25))
    pipe(b, st, (2.2, 8.25), (2.2, 9.0))
    pipe(b, st, (2.2, 8.25), (2.2, 7.6))
    step(3)
    pipe(b, st, hub, (8.25, 3.2))
    green = M.LAMP['commerce']
    for i, (x, y) in enumerate(at):
        step(*built[i])
        tank(b, st, x, y, .98, 60 + i)
    step(1)
    disc(b, *hub, .78, G + .10, st.slate, bev=.04)
    rev(b, 'x', can(hub[0] - .55, hub[0] + .55, .34, .08), hub[1], plates(st, st.white, .34, su=(hub[0],), nv=4, seed=68), G + .1)
    box(b, hub[0] - .30, hub[0] + .30, hub[1] - .30, hub[1] + .30, G + .50, st.mid, bev=.05)
    disc(b, *hub, .15, G + .52, green * .5, em=green * st.glow, bev=.01)
    # one tanker down, one pad free
    pad(b, st, 2.1, 10.15, 1.30)
    step(2)
    pad(b, st, 2.1, 6.45, 1.30, lander=False)
    box(b, 2.02, 2.38, 8.05, 8.45, G + .34, st.white, bev=.04)
    # the plant that makes the fuel: a process block and four long tanks
    box(b, 5.0, 9.05, .55, 3.35, G + .05, rgb('5a5c62'), bev=.03)
    for i in range(4):
        step(2 + i // 2, 3 + i // 2)
        y = .98 + .64 * i
        rev(b, 'x', can(5.25, 7.45, .26, .16), y,
            plates(st, st.white, .26, su=(5.8, 6.9), nv=3, seed=75 + i, bands=[(6.28, 6.42, st.resource if i % 2 else st.cargo)]), G + .1)
        rod(b, 7.4, y, 7.75, y, .05, G + .15, st.foil)
    step(2, 3)
    box(b, 7.70, 8.80, .72, 3.18, G + .40, M.tiles(win(b, 7.70, 8.80, .72, 3.18), st.mid, .3, .7, 79), bev=.05)
    step(3)
    box(b, 7.70, 8.80, 2.86, 2.98, G + .41, st.cargo, bev=.01)
    for y in (1.15, 1.85):
        disc(b, 8.25, y, .28, G + .46, st.slate, bev=.04)
        for t in np.arange(3) * np.pi / 3:
            rod(b, 8.25 - .2 * np.cos(t), y - .2 * np.sin(t), 8.25 + .2 * np.cos(t), y + .2 * np.sin(t), .025, G + .47, st.grey)
    lamps(b, st, 7.95, 8.55, 2.45, 2.56, G + .42, 4)
    solar_field(b, st, 9.72, .62, 3, by_stage(0, 0, 2, 3))
    # the crew: one dome, a garden and the lock on the road
    step(2)
    tunnel(b, st, 1.45, 1.75, 3.45, 1.75)
    step(1, 2)
    biodome(b, st, 1.45, 1.75, HOME, 47, .82)
    step(2, 3)
    biodome(b, st, 3.40, 1.75, GARDEN, 49, .62)
    step(2)
    tunnel(b, st, 1.45, 1.75, 1.45, 3.3)
    airlock(b, st, 1.45, 3.40)
    step(1, until=4)
    stores(b, st, 5.0, 4.85, G - .05, 6, 3, 7, 1.3)
    stores(b, st, 9.8, 4.75, G - .05, by_stage(6, 6, 3, 0), 3, 8, 1.3)
    truck(b, st, 9.4, 4.42, .02, load='d6d8dc')
    x, y = at[by_stage(0, 1, 3, 0)]
    crane(b, st, [(x + 1.15, y - .75), (x + .95, y + .1), (x + .35, y + .35)] if x < 9.9 else [(x - 1.2, y - .8), (x - 1.0, y), (x - .35, y + .35)], 1.2)
    step(1)
    truck(b, st, 6.2, 4.42, .02)
    truck(b, st, 4.43, 7.5, .02, 'y')
    return b


def mine(st):
    """The Ore Mine: an open pit in terraces, the ore works, and the mass driver up the east side."""
    px, py, pr = 3.75, 8.15, by_stage(1.9, 2.5, 3.0, 3.35)            # the pit grows, and the heaps with it
    deep = by_stage(1.6, 2.6, 3.6, 4.6)
    rust = rgb('7d5a44')

    def pit(X, Y, z, alb):
        a = np.arctan2(Y - py, X - px)
        q = np.hypot(X - px, (Y - py) * 1.04) + .30 * (R.fbm(np.cos(a) * 1.6 + 4, np.sin(a) * 1.6 + 4, 81) - .5) + .10 * (R.fbm(X * 3, Y * 3, 82) - .5)
        t = np.clip((pr - q) / .56, 0, 5)
        # the haul road winds down from the road in the south: the terraces are one long screw
        turn = (((a + .96) / (2 * np.pi)) % 1 - .5) * np.clip(t, 0, 1)
        t = np.clip(t + turn * (t > .02), 0, deep)
        step = np.floor(t) + np.clip((t - np.floor(t)) / .30, 0, 1)
        face = (t - np.floor(t) < .30) & (t > .02)
        inside = np.clip((pr - q) / .1, 0, 1)
        z = z * (1 - .8 * inside) - .27 * np.maximum(step - turn, 0) * inside + .10 * np.exp(-((q - pr - .12) / .16) ** 2)
        tone = .75 + .5 * R.fbm(X * 5, Y * 5, 83)
        soil = (rust * .55 + alb * .45) * tone[..., None]
        soil = np.where(face[..., None], soil * .72, soil)
        k = (inside * np.clip(step / 1.5, .35, 1))[..., None]
        alb = alb * (1 - k) + soil * k
        # spoil heaps in a row, clear of the roads and the works; they run into each other
        up = np.zeros_like(X)
        for x, y, r, h in ((6.64, 5.02, .53, .40), (7.43, 5.16, .67, .52), (8.21, 5.06, .54, .42)):
            d = np.hypot(X - x, Y - y) / r + .16 * (R.fbm(X * 2.5, Y * 2.5, 84) - .5)
            up += np.maximum(h * by_stage(.45, .7, .85, 1.) * (1 - d), 0) ** 3                 # a soft join in place of a crease
        up = up ** (1 / 3)
        z = z + up * (.92 + .16 * R.fbm(X * 6, Y * 6, 85))
        m = np.clip(up * 14, 0, .8)
        alb = alb * (1 - m[..., None]) + rust * .8 * tone[..., None] * m[..., None]
        return z, alb, (1 - inside) * (1 - m / .8)

    b = terrain(14, ((.2, 7.4, 4.6, 11.7), (9.7, 11.9, .2, 11.9), (.3, 9.4, .3, 3.6), (7.0, 9.7, 5.8, 11.8)),
                ((11.7, .35, .22), (1.05, 3.72, .46), (.5, 11.55, .34)),
                [((.0, 3.95), (9.3, 3.95)), ((9.3, 3.95), (9.3, 8.6)), ((5.6, 3.95), (5.6, 5.5))], pit)
    at = lambda x, y: float(b.z[int((N - y) * b.S), int(x * b.S)])
    # trucks on the terraces and a digger at the bottom
    k = pr / 3.35
    for x, y, d, load in ((3.2, 10.75, 'x', '7d5a44'), (6.25, 8.9, 'y', '7d5a44'), (1.75, 7.0, 'y', None), (4.6, 6.05, 'x', None)):
        x, y = px + (x - px) * k, py + (y - py) * k
        truck(b, st, x, y, at(x, y), d, load)
    zz = at(3.5, 8.0)
    disc(b, 3.5, 8.0, .24, zz + .12, st.slate, bev=.03)
    box(b, 3.32, 3.68, 7.84, 8.16, zz + .26, st.amber, bev=.04)
    crane(b, st, [(3.6, 8.1), (4.15, 8.45), (4.45, 8.05)], zz + .30)
    for t in np.arange(5) * 1.257 + .4:                          # lights round the rim
        x, y = px + (pr + .18) * np.cos(t), py + (pr + .18) * np.sin(t)
        step(2)
        if x < 7 and y < 11.8:
            disc(b, x, y, .10, at(x, y) + .16, st.slate, bev=.02)
            disc(b, x, y, .06, at(x, y) + .20, st.window * .5, em=st.window * st.glow, bev=.01)
    step(3)
    # the conveyor from the pit to the works
    for t in np.linspace(0, 1, 6):
        x = 4.9 + 2.6 * t
        box(b, x - .05, x + .05, 7.35, 7.95, .20, st.slate, bev=.01)
    box(b, 4.75, 7.6, 7.47, 7.83, .42, st.mid, bev=.04)
    v = win(b, 4.80, 7.6, 7.53, 7.77)
    ore = R.noise(v.X * 9, v.Y * 9, 71)
    ground(v, (v.X > 4.80) & (v.X < 7.6) & (v.Y > 7.53) & (v.Y < 7.77), (.43 + .10 * ore).astype(F), rgb('8a5a3a') * (.6 + .6 * ore)[..., None])
    step(2, 3)
    # the works: crusher, hoppers, smelter
    box(b, 7.45, 9.05, 6.15, 9.05, G + .30, M.tiles(win(b, 7.45, 9.05, 6.15, 9.05), st.mid, .3, .7, 70), bev=.05)
    step(3)
    box(b, 7.45, 9.05, 8.72, 8.84, G + .31, st.cargo, bev=.01)
    for i, y0 in enumerate((6.32, 7.10)):
        box(b, 7.60, 8.90, y0, y0 + .64, G + .36, st.slate, bev=.03)
        v = win(b, 7.65, 8.85, y0 + .05, y0 + .59)
        ore = R.noise(v.X * 9, v.Y * 9, 73 + i)
        ground(v, (v.X > 7.65) & (v.X < 8.85) & (v.Y > y0 + .05) & (v.Y < y0 + .59), (G + .36 + .22 * ore).astype(F),
               (rgb('8a5a3a') if i else rgb('6d7078')) * (.6 + .6 * ore)[..., None])
    rev(b, 'x', can(7.65, 8.85, .30, .08), 8.25, plates(st, st.white, .30, su=(8.05, 8.45), nv=4, seed=72), G + .15)
    lamps(b, st, 7.75, 8.75, 8.90, 8.98, G + .32, 6)
    # the mass driver
    step(2)
    x, copper = 10.75, rgb('b8693a')
    head = by_stage(0, 5.2, 8.6, 11.45)                            # it is laid from the loader up
    box(b, x - .30, x + .30, 1.6, head, G + .06, rgb('5a5c62'), bev=.03)
    for d in (-.13, .13):
        rod(b, x + d, 1.7, x + d, max(head - .05, 1.8), .035, G + .16, st.white)
    for y in np.arange(3.15, 11.2, .42):
        step(2 if y < head - .25 else 5)
        rev(b, 'y', [(y - .075, .30), (y + .075, .30)], x, plain(st.slate), G)
        rev(b, 'y', can(y - .055, y + .055, .335, .02), x, plain(copper, .45, .7), G)
    for y in (4.2, 6.72, 9.24):
        step(2 if y < head - .6 else 5)
        box(b, x + .46, x + .78, y - .20, y + .20, G + .26, st.white, bev=.03)
        lamps(b, st, x + .55, x + .69, y - .10, y + .10, G + .27, 1)
        rod(b, x + .32, y, x + .46, y, .04, G + .1, st.foil)
    step(4)
    rev(b, 'y', [(11.3, .37), (11.52, .37)], x, plain(st.amber), G)
    step(4)
    # its loader, fed by a second conveyor from the works
    box(b, 9.0, 10.15, 6.55, 6.80, G + .28, st.mid, bev=.04)
    box(b, 9.85, 10.15, 2.05, 6.80, G + .28, st.mid, bev=.04)
    for y in np.arange(2.3, 6.5, .36):
        box(b, 9.91, 10.09, y, y + .20, G + .33, rgb('b9bec8'), bev=.04, metal=.3)
    step(2, 3)
    box(b, 9.75, 11.60, .70, 2.35, G + .32, M.tiles(win(b, 9.75, 11.60, .70, 2.35), st.white, .3, .7, 76), bev=.06)
    step(3)
    box(b, 9.75, 11.60, .95, 1.07, G + .325, st.cargo, bev=.01)
    rev(b, 'y', can(1.55, 2.95, .42, .10), x, plates(st, st.white, .42, su=(2.1,), nv=4, seed=77, bands=[(2.55, 2.67, st.amber)]), G)
    lamps(b, st, 9.95, 10.25, 1.30, 1.39, G + .33, 3)
    # the camp: two domes, a gallery, power
    step(2)
    tunnel(b, st, 1.35, 1.95, 3.35, 1.95)
    step(1, 2)
    biodome(b, st, 1.35, 1.95, HOME, 47, .82)
    step(2, 3)
    biodome(b, st, 3.30, 1.95, GARDEN, 49, .66)
    step(2)
    tunnel(b, st, 3.30, 1.95, 3.30, 3.2)
    airlock(b, st, 3.30, 3.22)
    step(3)
    greenhouse(b, st, 2.2, .62, 'x')
    step(1)
    solar_field(b, st, 4.75, .62, by_stage(2, 4, 6, 7), 2)
    pad(b, st, 8.15, 10.55, 1.15)
    step(1, until=4)
    stores(b, st, 9.7, 4.6 if STAGE < 2 else 9.9, G - .05, 4 if STAGE < 2 else 3, 5, 9, 1.3)
    stores(b, st, 7.6, 7.0, G - .05, by_stage(6, 0, 0, 0), 5, 10, 1.3)
    if STAGE > 1:
        crane(b, st, [(x - 1.0, head + .1), (x - .55, head + .55), (x, head + .1)], .9)
    truck(b, st, 5.0, 4.02, .02, load='c48f3c')
    step(1)
    truck(b, st, 7.2, 4.02, .02)
    return b


def catcher(st):
    """A vast net, seen a little from the front, with ore from the Moon flying into it. Its
    neck feeds the works, where a carrier loads; a mast holds the power wings and the silos.
    The works and the carrier lie on the net's axis and are seen from the same side as the net."""
    b = canvas()
    yc, u0, u1, r0, r1 = 6.0, 1.42, 6.95, 4.85, .52
    hoops = 2.95, 4.45, 5.75
    slant = .17                                  # how far the mouth is turned to us
    rad = lambda u: r1 + (r0 - r1) * (1 - np.clip((u - u0) / (u1 - u0), 0, 1) ** 1.75)

    def on(u, t, k=1.):
        """The place on the net at u, t round it: 0 is the side near us, pi / 2 the top."""
        w = k * rad(u) * np.cos(t)
        return u + slant * w, yc + k * rad(u) * np.sin(t)

    def thread(b, us, ts, r, col, k=1., dz=0.):
        x, y = on(np.asarray(us, float), np.asarray(ts, float), k)
        for i in range(len(x) - 1):
            rod(b, x[i], y[i], x[i + 1], y[i + 1], r, dz, col)

    def laid(dz, draw, solid=False):
        """Draw apart, then lay it dz over what is there: a net is too open to shade what is
        in it. A solid part keeps its own heights."""
        q = canvas()
        draw(q)
        m = q.z > R.EMPTY + 1
        q.z[m] = np.where((b.z[m] > R.EMPTY + 1) & (not solid), b.z[m], q.z[m]) + dz
        for ch in Buf.CH:
            getattr(b, ch)[m] = getattr(q, ch)[m]

    # ---- the net, drawn strictly from the back to the front; every layer covers the ones before it
    n, us = 56, np.linspace(u0, u1, 36)
    half = np.linspace(-np.pi / 2, np.pi / 2, 41)                  # round one side, from the foot to the top

    wide, deep, bays = .32, .26, 72

    def rim(b, near):
        """Half of the ring that holds the mouth open: a square girder with four round rails, set in space
        and then seen on the slant, so it narrows and turns at the top as a real one does. The net hangs
        from its back inner rail."""
        c = 1. if near else .55
        def at(i, back, out):
            t, r = 2 * np.pi * i / bays, r0 + deep * out
            u = u0 - wide * (1 - back)
            return u + slant * r * np.cos(t), yc + r * np.sin(t), .12 + .5 * (deep * out * np.cos(t) - slant * wide * back)
        def bar(p, q, r, col):
            rod(b, *p[:2], *q[:2], r, (p[2] + q[2]) / 2, col * c)
        def plate(b, pts, col):
            xs, ys, zs = zip(*pts)
            v = win(b, min(xs), max(xs), min(ys), max(ys))
            m = np.zeros(v.X.shape, bool)
            for (x0, y0), (x1, y1) in zip(zip(xs, ys), zip(xs[1:] + xs[:1], ys[1:] + ys[:1])):
                m ^= ((y0 > v.Y) != (y1 > v.Y)) & (v.X < x0 + (v.Y - y0) * (x1 - x0) / (y1 - y0 if y1 != y0 else 1))
            v.put(m, np.full_like(v.X, sum(zs) / 4 - .02), (0 * v.X, 0 * v.X, np.ones_like(v.X)), col, .1, .3)
        for i in range(bays):
            t = 2 * np.pi * (i + .5) / bays
            if (np.cos(t) > 0) != near:
                continue
            # only the faces turned to us: the one round the mouth, and the outer or the inner one
            for p, q in (((0, 0), (0, 1)), ((0, 1), (1, 1)) if near else ((0, 0), (1, 0))):
                plate(b, [at(i, *p), at(i + 1, *p), at(i + 1, *q), at(i, *q)], (st.slate if p == (0, 0) and q == (0, 1) else st.dark * 1.6) * c)
                bar(at(i, *p), at(i, *q), .012, st.mid)
                bar(at(i + i % 2, *p), at(i + 1 - i % 2, *q), .010, st.mid)
                for w in (p, q):
                    bar(at(i, *w), at(i + 1, *w), .026, st.amber)
            if i % 4 == 2:
                x, y, z = at(i + .5, .5, 1. if near else 0.)
                lamp(b, st, x, y, z + .05, .028)

    def house(b, a, r, z=.06):
        x, y = on(u0, a, 1 + deep / 2 / r0)
        x -= wide / 2
        ball(b, x, y, r, plates(st, st.white, r, su=(x,), nv=4, seed=87, pitch=.09), z)       # where a spar meets the ring: no windows

    # the near side ends where the net turns away from us, a little short of a = +-pi / 2
    slope = np.gradient(rad(us), us)
    edge = np.arccos(np.clip(-slant * slope, 0, 1))

    woven = by_stage(9, 9, 3.6, 0)                                 # the net is made from the neck out

    def spar(b, a, c=1.):
        """A girder along the net from the ring to the works; at first only from the last hoop."""
        m = np.linspace(u0, u1, 41)
        (xa, ya), (xb, yb) = (on(m, a + k * .10 / rad(m), 1.01) for k in (-1, 1))
        for i in range(40):
            if STAGE == 1 and m[i + 1] < hoops[-1]:
                continue
            rod(b, xa[i], ya[i], xb[i], yb[i], .012, .16, st.grey * c)
            p, q = ((xa, ya), (xb, yb))[::1 if i % 2 else -1]
            rod(b, p[0][i], p[1][i], q[0][i + 1], q[1][i + 1], .011, .15, st.mid * c)
            for x, y in ((xa, ya), (xb, yb)):
                rod(b, x[i], y[i], x[i + 1], y[i + 1], .022, .18, st.amber * c)
            if i % 5 == 3:
                lamp(b, st, (xa[i] + xb[i]) / 2, (ya[i] + yb[i]) / 2, .24, .024)

    def far(b):
        step(2)
        rim(b, False)
        step(2)
        for s in (-1, 1):
            house(b, np.pi + s * .707, .19)
        for i in range(n):
            a = -np.pi / 2 + 2 * np.pi * i / n
            k = np.cos(a) < np.cos(edge) + .03
            k &= us >= woven
            if k.sum() > 1:
                thread(b, us[k], np.full(k.sum(), a), .0100, rgb('35548c'))
        for x, e in zip(us[1:-1], edge[1:-1]):
            step(1 if x >= woven else 5)
            thread(b, np.full(41, x), np.linspace(e, 2 * np.pi - e, 41), .0100, rgb('35548c'))
        step(2)
        for x in hoops:
            step(1 if x == hoops[-1] else 2)                       # the one next to the works comes first
            e = np.interp(x, us, edge)
            thread(b, np.full(41, x), np.linspace(e, 2 * np.pi - e, 41), .020, st.amber * .38)
        step(1, until=2)                                           # braces behind the first hoop
        for a in (-.707, .707):
            spar(b, np.pi + a, .5)

    # the ore: a stream from the left that gathers in the neck
    def ore(b):
        step(4)
        g = np.random.default_rng(86)
        for i in range(230):
            k = g.random() ** .75
            x = .12 + 6.6 * k
            wide = (.62 * rad(x) if x > u0 else 1.9 + .5 * x) * (1 - .35 * k)
            y = yc + .25 * (1 - k) + wide * np.clip(g.normal(0, .42), -1, 1)
            q = g.choice([.024, .036, .050, .075, .11], p=[.28, .30, .23, .14, .05])
            if q > .06:
                rock(b, x, y, q, 300 + i)
            else:
                ball(b, x, y, q, plain(rgb('a0968a') * g.uniform(.7, 1.2), 0., .1))
        for i in range(120):
            x = 6.90 - 1.5 * g.random() ** 1.6
            rock(b, x, yc + .80 * rad(x) * g.uniform(-1, 1), g.uniform(.06, .15), 500 + i)

    def near(b):
        step(3)
        col = rgb('b9d2ee')
        for i in range(n // 2 + 1):
            a = -np.pi / 2 + 2 * np.pi * i / n
            k = (np.abs(a) <= edge + .03) & (us >= woven)
            if k.sum() > 1:
                thread(b, us[k], np.full(k.sum(), a), .0095, col, dz=.02)
        for x, e in zip(us[1:-1], edge[1:-1]):
            step(3 if x >= woven else 5)
            thread(b, np.full(41, x), half * e / (np.pi / 2), .0095, col, dz=.02)
        step(3)
        k = us >= woven
        for s in (-1, 1):                                          # its outline
            thread(b, us[k], s * edge[k], .022, st.white, dz=.05)

    def bands(b):
        step(2)
        for x in hoops:
            step(1 if x == hoops[-1] else 2)                       # the one next to the works comes first
            e = np.interp(x, us, edge)
            thread(b, np.full(41, x), half * e / (np.pi / 2), .030, st.amber, dz=.05)
        step(1)
        for a in (-.707, .707):                                    # two spars from the ring to the works
            spar(b, a)

    step(2)
    for s in (-1, 1):                                              # stays from the mast, behind it all
        x, y = u0, yc + s * (r0 + deep)
        rod(b, x, y, 9.35, yc + s * 5.28, .011, -.30, st.tube)
    # Everything on the net's axis is seen as the net is: turned() draws its hulls, and what stands on a
    # hull w in front of the axis is moved slant * w to the right. The mast, the silos and the wings
    # stand upright in the plane of the axis, so they keep their places.
    neck = [(6.72, .60), (6.98, .72), (7.02, .84), (7.12, .84)]
    collar = plates(st, st.mid, .8, nv=14, seed=91, pitch=.13, bands=[(7.03, 7.10, st.amber)])
    laid(.03, far)
    step(1, 3)                                                     # its open end is in the net, the ore before it; laid low,
    laid(-.10, lambda q: turned(q, neck, yc, collar, .05, slant, 'mouth'), True)    # so that the net on its lip shades nothing
    for draw in (ore, near):
        laid(.03, draw)
    laid(.14, bands, True)
    step(2)
    laid(.24, lambda b: rim(b, True), True)
    for s in (-1, 1):
        house(b, s * .707, .19, .46)

    step(1)
    # the mast
    mx = 9.35
    girder(b, st, [(mx, .75), (mx, 11.35)], .40, .10, .24, .028, st.amber)

    # power wings on the mast: at a half the cross girders and the panels next to the mast, at three quarters all
    step(2)
    for x0 in (6.98, 9.72):
        left = x0 < mx
        cols = range(7 - by_stage(0, 3, 7, 7), 7) if left else range(by_stage(0, 3, 7, 7))
        lift(b, x0 - .1, x0 + 2.2, 8.4, 11.2, .30, lambda q: array(q, st, x0, 8.55, cols, 8, 16, 19))
        for y in (9.20, 10.50):                                    # from the mast's rail to the tip
            girder(b, st, [(x0 - .05, y), (mx - .20, y)] if left else [(mx + .20, y), (x0 + 2.05, y)], .09, .38, .12, .012)
    step(1)
    # the ends of the mast: nobody lives there, so no windows
    rev(b, 'y', can(11.10, 11.62, .24, .08), mx, plates(st, st.white, .24, su=(11.3,), nv=5, seed=89, pitch=.10), .15)
    rev(b, 'y', can(.42, .84, .24, .08), mx, plates(st, st.white, .24, su=(.6,), nv=5, seed=100, pitch=.10), .15)

    step(1, 3)
    # the works at the neck
    turned(b, neck, yc, collar, .05, slant, 'skin')
    wr, wz = 1.12, -.15
    decks = [('long', q, 7.68, 9.50, PITCH) for q in (-.59, -.44, .36, .51)]    # two decks under the bay and two over it
    turned(b, can(7.12, 9.92, wr, .24), yc,
           decked(plates(st, st.white, wr, su=(7.40, 7.64, 9.40), nv=12, seed=92, pitch=.13, bands=[(7.55, 7.61, st.cargo), (9.56, 9.62, st.cargo)],
                         patches=[(7.64, 9.40, -.37, .30, st.mid)]), st, decks, 93), wz, slant)
    step(3)
    sx = slant * wr                                                # the bay and the fittings are on the near side of the drum
    hangar(b, st, 7.78 + sx, 8.82 + sx, yc - .42, yc + .32, wz + wr + .06, lean=slant * .45)
    fittings(b, st, 'x', yc, wr, 8.98 + sx, 9.32 + sx, -.42, .30, 95, wz)
    for x in (7.85, 8.25, 8.65):
        ball(b, x, yc + 1.02, .15, plates(st, st.white, .15, su=(x,), nv=4, seed=96, pitch=.09), .0)
    step(2)
    rod(b, 9.05, yc + .9, 9.05, yc + 1.55, .030, .3, st.slate)
    dish(b, st, 8.62, yc + 1.62, .36, .40, st.white)
    rod(b, 9.05, yc + 1.5, 8.62, yc + 1.62, .030, .38, st.slate)

    step(4)
    # a carrier with its nose in the loading port, all but two of its holds full. The port is in the far
    # end of the drum, so the drum's near edge hides the nose; ca is where its cabin starts
    ca, hs = 10.12, slant * .30                                    # the holds' face is .30 in front of the axis
    rod(b, 9.85, yc, ca + .08, yc, .11, .10, st.slate)
    turned(b, [(ca, .12), (ca + .16, .24), (ca + .42, .27), (ca + .48, .22)], yc,
           decked(plates(st, st.white, .27, su=(ca + .34,), nv=5, seed=98, pitch=.09), st, [('long', 0., ca + .11, ca + .41, .10)], 99, lit=1.), .08, slant)
    box(b, ca + .46 - hs, ca + .46 + hs, yc - .30, yc + .30, .10, st.slate * 1.25, bev=0., tilt=(-1 / slant, 0))    # its end to the net
    box(b, ca + .46 + hs, ca + 1.60 + hs, yc - .30, yc + .30, .12, st.slate, bev=.03)
    for i in range(4):
        for j in range(2):
            xa, ya = ca + .50 + hs + .27 * i, yc - .27 + .28 * j
            box(b, xa, xa + .25, ya, ya + .26, .20, st.white, bev=.02)
            v = win(b, xa + .03, xa + .22, ya + .03, ya + .23)
            heap = R.noise(v.X * 22, v.Y * 22, 97 + i)
            m = (v.X > xa + .03) & (v.X < xa + .22) & (v.Y > ya + .03) & (v.Y < ya + .23)
            if i < 3:
                ground(v, m, (.21 + .06 * heap).astype(F), rgb('8a8078') * (.5 + .7 * heap)[..., None])
            else:
                v.put(m, np.full_like(v.X, .205), (0 * v.X, 0 * v.X, np.ones_like(v.X)), st.dark)
    for s in (-1, 1):
        rev(b, 'x', [(ca + 1.58, .05), (ca + 1.78, .11)], yc + s * .16, plain(st.dark * 2.4, .3, .6), .08)

    step(2)
    # silos along the foot of the mast
    for y in (1.62, 3.30):
        girder(b, st, [(7.35, y), (11.35, y)], .13, .10, .14, .014)
    for i, x in enumerate((7.62, 8.62, 10.08, 11.08)):
        step(*((3, 4), (2, 3), (2, 3), (3, 4))[i])
        rev(b, 'y', can(1.05, 3.95, .42, .30), x,                  # a silo has no windows
            plates(st, st.white, .42, su=np.arange(1.5, 3.8, .46), nv=7, seed=84 + i, pitch=.12, bands=[(3.18, 3.28, st.cargo)]), .12)
        rev(b, 'y', [(3.9, .09), (4.30, .09)], x, plain(st.slate), .12)
        for y in (1.62, 2.45):
            rev(b, 'y', [(y, .435), (y + .035, .435)], x, plain(st.grey), .12)
        for k in (-.03, .03):
            rod(b, x + .16 + k, 1.3, x + .16 + k, 3.75, .007, .505, st.slate)
    step(3)
    for y, col in ((4.24, st.foil), (4.34, st.white)):
        rod(b, 7.62, y, 11.08, y, .032, .20, col)
    for x, col in ((8.60, st.foil), (8.70, st.white)):
        rod(b, x, 4.28, x, 5.05, .032, .20, col)
    step(1, until=4)
    stores(b, st, 10.15, 5.75, .1, 6, 5, 11)
    for x, y, f in ((4.6, 1.2, 1), (3.3, 6.4, 1)):                 # at this size a few are enough
        tug(b, st, x, y, .6, f, TUG)
    step(1)
    for x, y, f in ((.55, 11.42, 1), (10.9, 7.55, -1), (6.35, 2.2, 1), (6.2, 10.55, -1)):
        tug(b, st, x, y, .5, f, TUG)
    return b


def materials(st):
    """The smelter: a tower of decks, the works drum, a tank farm, and the melting hall eating a rock."""
    b = canvas()
    tx, tr, tz = 9.35, 1.42, -.55
    step(3)
    for side, y in (('U', 11.5), ('D', .5)):
        port(b, st, tx, y, side)
    step(1, 3)
    decks = [1.45, 1.71, 3.17, 3.43, 8.02, 8.28, 10.00, 10.26, 10.95]
    rev(b, 'y', can(.30, 11.70, tr, .22), tx,
        decked(plates(st, st.white, tr, su=(1.2, 1.95, 2.9, 3.7, 7.8, 8.5, 9.1, 9.8, 10.45, 11.2), nv=12, seed=100, pitch=.13,
                      bands=[(1.02, 1.09, st.cargo), (10.60, 10.67, st.cargo)],
                      patches=[(1.95, 2.5, -1, 1, st.mid), (9.1, 9.8, -1, 1, st.mid), (0, 12, .62, .70, st.mid), (0, 12, -.70, -.62, st.mid)]), st,
               [('round', y, -.44, .46, round_pitch(tr)) for y in decks], 101), tz)                # between the mains up the side
    step(3)
    for y0, y1, k in ((1.98, 2.46, 102), (9.16, 9.72, 103)):
        fittings(b, st, 'y', tx, tr, y0, y1, -.85, .85, k, tz)
    hull = lambda q: tz + np.sqrt(tr * tr - q * q)
    for q, col in ((-1.02, st.foil), (-.93, st.tube), (.96, st.white)):   # mains up the side
        rod(b, tx + q, .8, tx + q, 4.3, .030, hull(q) + .02, col)
        rod(b, tx + q, 7.3, tx + q, 11.3, .030, hull(q) + .02, col)
        for y in np.r_[np.arange(1.0, 4.2, .42), np.arange(7.6, 11.2, .42)]:
            box(b, tx + q - .045, tx + q + .045, y - .018, y + .018, hull(q) + .06, st.slate, bev=.005)
    step(1, 2)
    # the works drum
    dr, dz = 1.92, -.72
    face = lambda q: dz + np.sqrt(dr * dr - q * q)
    rev(b, 'y', can(4.05, 7.55, dr, .38), tx,
        decked(plates(st, st.white, dr, su=(4.45, 4.95, 6.15, 6.75, 7.15), nv=16, seed=104, pitch=.13, bands=[(6.95, 7.02, st.cargo)],
                      patches=[(4.95, 6.15, -1, 1, st.mid)]), st,
               [('round', y, -.72, .70, round_pitch(dr)) for y in (4.58, 4.84, 6.32, 6.58)], 105), dz)
    step(2)
    hangar(b, st, 8.58, 10.08, 5.16, 5.94, face(.55) + .10, (('arms', 1),))
    step(3)
    v = win(b, tx - 1.55, tx - 1.05, 5.0, 6.1)                     # radiators bent round the drum
    q = v.X - tx
    m = (np.abs(q + 1.30) < .22) & (np.abs(v.Y - 5.55) < .50)
    fin = np.abs(v.Y / .075 - np.round(v.Y / .075)) < .30
    v.put(m, face(np.clip(q, -1.9, 1.9)) + .03 - .02 * ~fin, (q / dr, 0 * q, np.sqrt(np.maximum(1 - (q / dr) ** 2, .01))),
          np.where(fin[..., None], rgb('4f7fb8'), st.dark), .2, .6)
    for y in (5.30, 5.78):
        disc(b, tx + 1.15, y, .125, face(1.15) + .06, st.slate, bev=.03)
        disc(b, tx + 1.15, y, .090, face(1.15) + .07, st.white, bev=.02)
        lamp(b, st, tx + 1.15, y, face(1.15) + .08, .035)
    step(2, 3)
    # the long hull to the dish
    rev(b, 'x', can(1.75, 7.8, .56, .18), 5.35,
        decked(plates(st, st.white, .56, su=np.arange(2.4, 7.4, .62), nv=6, seed=106, pitch=.12, bands=[(6.90, 6.97, st.cargo)],
                      patches=[(3.64, 4.26, -1, 1, st.mid), (5.5, 6.12, -1, 1, st.mid)]), st,
               [('long', p, 2.0, 6.85, PITCH) for p in (-.38, .38)], 107), .1)
    step(3)
    fittings(b, st, 'x', 5.35, .56, 3.68, 4.22, -.15, .15, 108, .1)
    fittings(b, st, 'x', 5.35, .56, 5.54, 6.08, -.15, .15, 126, .1)
    rod(b, 1.2, 5.35, 1.85, 5.35, .05, .3, st.slate)
    dish(b, st, 1.10, 5.35, .46, .25, st.white)
    # the tank farm: three great tanks with walkways, and small ones at their feet
    for i, x in enumerate((2.45, 3.85, 5.25)):
        step(*((3, 4), (2, 4), (2, 3))[i])
        rev(b, 'y', can(6.45, 10.55, .56, .40), x,
            plates(st, st.white, .56, su=np.arange(6.9, 10.4, .52), nv=7, seed=110 + i, pitch=.13, bands=[(9.38, 9.52, st.resource)]))    # a tank: no windows
        step(4 - (i == 2))
        for y in np.arange(7.15, 10.3, .52):
            rev(b, 'y', [(y, .575), (y + .035, .575)], x, plain(st.grey))
        for k in (-.035, .035):                                    # a ladder up each
            rod(b, x + .22 + k, 6.6, x + .22 + k, 10.35, .008, np.sqrt(.56 ** 2 - .05) + .03, st.slate)
        rev(b, 'y', [(5.85, .13), (6.55, .20)], x, plain(st.slate))
        rev(b, 'y', [(10.45, .08), (10.85, .08)], x, plain(st.slate))
        lamp(b, st, x, 10.52, .30, .028)
    step(2)
    for y in (7.62, 9.02):
        girder(b, st, [(1.75, y), (6.35, y)], .13, .62, .13, .014)
        for x in (1.78, 3.15, 4.55, 5.95):
            lamp(b, st, x, y, .66, .024)
    step(4)
    for o, col in ((0, st.foil), (.10, st.white)):
        rod(b, 2.45, 10.85 + o, 6.60 + o, 10.85 + o, .032, .03, col)
        rod(b, 6.60 + o, 10.85 + o, 6.60 + o, 5.9, .032, .03, col)
    step(3)
    for x in (1.72, 3.15, 4.55, 5.95):
        for y in (6.10, 6.42):
            ball(b, x, y, .145, plates(st, st.white, .145, su=(x,), nv=4, seed=116, pitch=.09), .05)
    step(3)
    # cooling coils on the riser
    for y in np.arange(6.55, 10.45, .125):
        rev(b, 'y', [(y - .030, .27), (y + .030, .27)], 6.65, plain(rgb('4f7fb8'), .3, .6))
        rev(b, 'y', [(y + .030, .21), (y + .095, .21)], 6.65, plain(st.slate))
    # the melting hall: a row of crucibles, each running into the casting line
    step(2, 4)
    x0, x1, y0, y1 = 3.15, 7.15, 1.55, 4.45
    box(b, x0, x1, y0, y1, .16, M.tiles(win(b, x0, x1, y0, y1), st.dark * 1.7, .14, .6, 117), bev=.03)
    hot = rgb('ff7a1e')
    glow = bool(st.glow)
    for i in range(8):
        step(3)
        cx = x0 + .36 + .47 * i
        k = 1 - .35 * R.hash2(np.float32(i), np.float32(3), 118)
        disc(b, cx, 3.72, .185, .34, st.mid, bev=.05)
        disc(b, cx, 3.72, .135, .36, st.dark, bev=.02)
        step(4)
        v = win(b, cx - .13, cx + .13, 3.59, 3.85)
        q = np.hypot(v.X - cx, v.Y - 3.72) / .118
        crust = np.clip((R.fbm(v.X * 11, v.Y * 11, 119 + i) - .40) * 7, 0, 1) * np.clip(1.3 - q, .3, 1)
        v.put(q < 1, np.full_like(q, .37), (0 * q, 0 * q, np.ones_like(q)), hot * .12, 0., .3, hot * (.10 + .8 * k * crust)[..., None] * glow)
        step(3)
        box(b, cx - .045, cx + .045, 3.24, 3.56, .28, st.slate, bev=.01)
        step(4)
        box(b, cx - .022, cx + .022, 3.22, 3.56, .30, hot * .12, bev=.004, em=hot * .8 * k * glow)
    step(3)
    box(b, x0 + .15, x1 - .15, 3.12, 3.26, .28, st.slate, bev=.01)
    step(4)
    box(b, x0 + .18, x1 - .18, 3.165, 3.215, .30, hot * .12, bev=.004, em=hot * .75 * glow)
    v = win(b, x0 + .18, x1 - .18, 1.80, 2.98)                    # ingots by the hundred, cooling as they go
    i, j = np.floor((v.X - x0) / .098), np.floor((v.Y - 1.80) / .197)
    m = (np.abs((v.X - x0) / .098 - i - .5) < .38) & (np.abs((v.Y - 1.80) / .197 - j - .5) < .36) & (R.hash2(i, j, 120) > .08) & (v.Y > 1.80) & (v.Y < 2.98) \
        & (v.X > x0 + .19) & (v.X < x1 - .19) & (j != 3)
    heat = np.clip((v.Y - 1.95) / 1.0, 0, 1) ** 2.2 * (.75 + .5 * R.hash2(i, j, 121))
    v.put(m, .24 + .02 * (R.hash2(i, j, 122) > .5), (0 * v.X, 0 * v.X, np.ones_like(v.X)), st.tube * (1.1 - .9 * np.clip(heat * 2, 0, 1))[..., None], .35, .8,
          (hot * (heat * .75)[..., None] * glow).astype(F))
    step(2)
    for a in ((x0 - .05, x1 + .05, y0 - .10, y0 + .08), (x0 - .05, x1 + .05, y1 - .08, y1 + .10), (x0 - .07, x0 + .08, y0, y1), (x1 - .08, x1 + .07, y0, y1)):
        box(b, *a, .46, st.white, bev=.03)
    step(3)
    for x in np.arange(x0 + .1, x1, .125):
        for y in (y0 - .01, y1 + .01):
            if R.hash2(np.float32(round(x * 100)), np.float32(round(y * 10)), 123) > .18:
                box(b, x - .018, x + .018, y - .022, y + .022, .47, st.window * .5, bev=.003, em=st.window * st.glow)
    for x in (x0 + .82, x0 + 2.0, x0 + 3.18):                      # roof frames, and the crane under them
        girder(b, st, [(x, y0), (x, y1)], .12, .80, .14, .014)
    box(b, x0, x1, 2.33, 2.42, .66, st.amber, bev=.02)
    box(b, 4.62, 4.86, 2.27, 2.48, .72, st.white, bev=.03)
    for x in (4.2, 6.0):
        rev(b, 'y', can(4.40, 4.95, .13, .02), x, plain(st.slate), .1)
    step(4)
    # the rock, held in the jaws and cut away on the hall's side
    rock(b, 1.72, 2.95, 1.02, 124)
    v = win(b, 2.35, 3.15, 2.2, 3.7)
    e = np.exp(-(np.abs(v.X - 2.72 - .06 * np.sin(v.Y * 21)) / .035)) * (np.abs(v.Y - 2.95) < .52)
    v.em[...] += (hot * (e * 1.1)[..., None] * glow * SHOWN * (v.z > R.EMPTY + 1)[..., None]).astype(F)
    step(3)
    box(b, 2.72, 3.10, 2.62, 3.28, .40, M.tiles(win(b, 2.72, 3.10, 2.62, 3.28), st.mid, .11, .6, 125), bev=.05)
    for sgn in (-1, 1):
        t = np.linspace(0, 1, 12)
        pts = [(3.10 - 2.05 * k, 2.95 + sgn * (.62 + .78 * np.sin(np.pi * min(1, .12 + .62 * k)) - .30 * k * k)) for k in t]
        girder(b, st, pts, .17, .78, .14, .020, st.amber)
        for k in (3, 6, 9):
            lamp(b, st, *pts[k], .84, .026)
        ball(b, *pts[-1], .12, plain(st.slate), .74)
    step(1, until=4)
    stores(b, st, 4.0, 5.9 if STAGE == 1 else 1.0, .1, 6, 3, 12)
    step(1, until=3)
    for pts in (((7.75, 8.9), (7.0, 8.6), (7.4, 9.5), (8.2, 9.8)), ((7.2, 4.6), (6.7, 5.0), (7.0, 5.7), (7.5, 5.9))):
        builder(b, st, pts, .55)
    step(1, until=4)
    for x, y, f in ((11.4, 2.6, -1), (5.2, 2.9, 1)):
        if STAGE == 1 or (x, y) == (11.4, 2.6):
            tug(b, st, x, y, .8, f, TUG)
    step(1)
    for x, y, f in ((11.35, 9.0, -1), (1.3, 1.25, 1), (.95, 8.7, 1)):
        tug(b, st, x, y, .8, f, TUG)
    return b


def fabrication(st):
    """The works: a great sphere, some 120 m through, hung from its supply neck, its halls behind great doors."""
    b = canvas()
    cx, cy, r = 6.2, 5.35, 4.35
    step(3)
    port(b, st, cx, 11.5, 'U')
    step(1, 2)
    rev(b, 'y', can(9.0, 11.62, 1.35, .15), cx,
        plates(st, st.white, 1.35, su=(10.2, 10.82), nv=15, seed=120, bands=[(11.02, 11.12, st.cargo)],
               patches=[(9, 12, v - .010, v + .010, st.slate) for v in (-.66, -.22, .22, .66)] + [(9.6, 10.2, -.22, .22, st.mid)],
               wins=[(y, v, .045, .0325) for y in (10.37, 10.64) for v in np.arange(-.60, .61, .06)], rim=.018))
    rev(b, 'y', [(9.32, 1.62), (9.58, 1.55)], cx, plain(st.slate))
    step(2)
    fittings(b, st, 'y', cx, 1.35, 9.7, 10.15, -.42, .42, 124)
    step(1, 4)
    # decks of windows, two together at most; the hull lines are closer together than on a module
    decks = [(6.05, -.62, .50), (6.31, -.62, .10), (8.98, -.50, .55), (4.52, -.70, .02), (4.26, -.60, .02), (2.90, -.55, .50)]
    wide = lambda y: np.sqrt(r * r - (y - cy) ** 2)                # the hull's radius at that height
    rows = [(y, v, .045 * wide(y) / r, .0325) for y, v0, v1 in decks for v in np.arange(v0, v1, 1.1 * round_pitch(wide(y)))
            if R.hash2(np.float32(round(v * 1000)), np.float32(round(y * 100)), 7) > .16]
    ball(b, cx, cy, r, plates(st, st.white, r, su=(1.75, 2.4, 3.2, 3.9, 4.7, 5.9, 6.6, 7.4, 8.2, 8.8), nv=26, seed=121, wins=rows, rim=.018,
                              bands=[(5.26, 5.44, st.fabrication)],
                              patches=[(0, 1.75, -1, 1, st.slate), (6.6, 8.2, -1, 1, st.mid), (2.4, 3.9, -1, 1, st.mid)]), -.5, axis='y')
    if STAGE == 1:                                                 # the frames grow down from the neck, round the core
        lon = np.arcsin(np.clip((b.X - cx) / np.sqrt(np.maximum(r * r - (b.Y - cy) ** 2, 1e-4)), -1, 1))
        i = np.floor(lon / np.pi * 50)
        low = cy + .55 - .27 * np.floor(4 * R.noise(i * .45, 0 * i, 904) + 1.2 * R.hash2(i, 0 * i, 905))
        b.z[(b.Y < low) & (np.hypot(b.X - cx, b.Y - cy) < r + .02)] = R.EMPTY
        step(1, 3)
        rev(b, 'y', can(1.7, 8.9, .62, .15), cx, plates(st, st.white, .62, su=np.arange(2.4, 8.8, .8), nv=8, seed=906), -3.)
        for y in (2.2, 3.4, 4.6):
            disc_ = [(cx + 1.5 * np.cos(t), y + .28 * np.sin(t)) for t in np.linspace(0, 2 * np.pi, 33)]
            girder(b, st, disc_, .10, -2.2, .16, .016)
        step(1)
    top = lambda x, y: -.5 + np.sqrt(r * r - (x - cx) ** 2 - (y - cy) ** 2)

    def hall(b, x0, x1, y0, y1, levels, bays, glow, seed, f=.07):
        """A furnace hall: floors with machines on them, behind glass set into the hull."""
        X, Y = b.X, b.Y
        box(b, x0 - f, x1 + f, y0 - f, y1 + f, .05, st.white, bev=.03)
        cut = (X > x0) & (X < x1) & (Y > y0) & (Y < y1)
        b.z[cut] = R.EMPTY
        t = (Y - y0) / (y1 - y0) * levels
        fl = np.floor(t)
        h = t - fl
        g = (X - x0) * 16
        # machines: blocks of differing height on every floor, with a crane beam under the ceiling
        tall = .12 + .50 * R.hash2(np.floor(g), fl, seed) * (R.hash2(np.floor(g / 3), fl, seed + 1) > .30)
        light = (.35 + .65 * h) * (.65 + .5 * R.hash2(np.floor(g / 4), fl, seed + 2))
        e = np.asarray(glow, F) * light[..., None]
        e[h < tall] *= .22
        e[(h > .78) & (h < .84)] *= .35
        spot = (h > tall) & (h < tall + .10) & (R.hash2(np.floor(g), fl, seed + 3) > .80)
        e[spot] = st.window * 1.1
        e[h < .09] = np.array([.015, .02, .035], F)
        e[h > .93] = np.asarray(glow, F) * 1.25
        b.put(cut, np.full_like(X, -.10), (0 * X, 0 * X, np.ones_like(X)), np.array([.02, .03, .05], F), .25, .9,
              (e if st.glow else e * 0).astype(F))
        for i in range(1, bays):
            x = x0 + (x1 - x0) * i / bays
            box(b, x - .017, x + .017, y0, y1, .0, st.grey, bev=.008)
        box(b, x0, x1, (y0 + y1) / 2 - .017, (y0 + y1) / 2 + .017, .0, st.grey, bev=.008)

    hot = np.array([1.0, .36, .07], F)

    def main_door(b):
        """The great hangar door: curved slats that roll up, a third open, the works lit inside."""
        x0, x1, y0, y1, f = 2.62, 5.02, 6.84, 8.66, .10
        X, Y = b.X, b.Y
        box(b, x0 - f, x1 + f, y0 - f, y1 + f, .07, st.white, bev=.035)
        cut = (X > x0) & (X < x1) & (Y > y0) & (Y < y1)
        b.z[cut] = R.EMPTY
        # inside: a deep hall with a ship on the stocks, lamps along the roof
        sill = y0 + .62
        u, t = (X - x0) / (x1 - x0), (Y - y0) / (sill - y0)
        e = np.array([1.0, .66, .32], F) * (.10 + .42 * np.clip(t, 0, 1) ** 1.5)[..., None]
        e[np.abs(u * 8 - np.round(u * 8)) < .07] *= .45                       # frames of the hall
        e[np.abs(t - .80) < .035] *= .35                                       # crane rail
        for c in (.27, .71):                                                   # cranes and their hooks
            e[(np.abs(u - c) < .035) & (np.abs(t - .73) < .06)] *= .2
            e[(np.abs(u - c) < .006) & (t > .52) & (t < .7)] *= .3
        hull = ((u - .48) / .30) ** 2 + ((t - .33) / .17) ** 2 < 1
        hull |= (np.abs(u - .24) < .055) & (np.abs(t - .33) < .20)
        e[hull] = np.array([.42, .50, .62], F) * (.35 + .9 * np.clip((t[hull] - .15) / .4, 0, 1))[..., None]
        e[hull & (np.abs(t - .36) < .03) & (np.abs(u * 40 - np.floor(u * 40) - .5) < .3) & (u > .3)] = np.array([.02, .03, .05], F)
        e[t < .07] = np.array([.05, .05, .06], F)
        b.put(cut & (Y < sill), np.full_like(X, -.16), (0 * X, 0 * X, np.ones_like(X)), np.array([.03, .03, .04], F), 0., .2, e.astype(F))
        # the slats, blue and pale in turn, each a little proud of the one above
        n = 7
        h = (y1 - sill) / n
        blue, pale = rgb('3f74bd'), rgb('aebfd8')
        for k in range(n):
            ya = sill + h * k
            v = win(b.root, x0, x1, ya + .012, ya + h - .012)
            box(b, x0, x1, ya + .012, ya + h - .012, .0, M.tiles(v, pale if k % 2 else blue, .30, .74, 150 + k), bev=.022, metal=.1, gloss=.5)
            box(b, x0, x1, ya - .012, ya + .012, -.05, st.dark, bev=.004)
        # the bottom edge: a striped beam; warning lamps on the frame
        v = win(b.root, x0, x1, sill - .07, sill + .03)
        s = ((v.X + v.Y) * 7) % 1 < .5
        col = np.where(s[..., None], st.amber, st.dark)
        box(b, x0, x1, sill - .07, sill + .03, .03, col, bev=.012)
        for x in np.linspace(x0 + .02, x1 - .02, 13):
            for y in (y0 - f / 2, y1 + f / 2):
                disc(b, x, y, .020, .09, st.window * .5, em=st.window * st.glow, bev=.004)

    def furnaces(b):
        for x0, x1, y0, y1, k in ((7.35, 9.35, 4.02, 4.40, 133), (7.20, 9.20, 3.40, 3.78, 136)):
            hall(b, x0, x1, y0, y1, 2, 5, hot, k)

    def vents(b):
        for x, y in ((8.30, 8.02), (8.42, 7.72)):
            box(b, x - .50, x + .50, y - .085, y + .085, .03, st.grey, bev=.02)
            box(b, x - .46, x + .46, y - .045, y + .045, .04, st.dark, bev=.005)

    for bounds, draw in (((2.4, 5.2, 6.65, 8.88), main_door), ((7.0, 9.55, 3.2, 4.6), furnaces), ((7.6, 9.1, 7.5, 8.2), vents)):
        step(3 if draw is not vents else 4)
        wrap(b, *bounds, cx, cy, r, -.5, draw)
    step(3)
    # small things on the hull, and a tug on its way to the furnaces
    for x, y in ((4.3, 3.55), (6.9, 7.3), (5.9, 2.3)):
        zz = top(x, y)
        disc(b, x, y, .10, zz + .06, st.slate, bev=.02)
        disc(b, x, y, .05, zz + .08, st.window * .5, em=st.window * st.glow, bev=.01)
    step(1, until=4)
    for a, z in ((2.72, 1.0), (.42, 1.0), (-.75, 1.0), (3.7, 1.0))[:by_stage(2, 4, 4, 4)]:    # cranes that stand on the frames
        k = lambda q, o: (cx + (r + q) * np.cos(a + o), cy + (r + q) * np.sin(a + o))
        arm(b, st, [k(-.1, 0), k(.55, .06), k(.42, .20), k(-.25, .26)], z, .6)
    stores(b, st, 9.6, 9.3, .2, 5, 4, 14)
    stores(b, st, 1.2, 1.5, .2, 5, 3, 15)
    for x, y, f in ((2.2, 9.9, 1), (11.0, 8.5, -1), (1.3, 3.0, 1), (10.4, 1.3, -1)):
        tug(b, st, x, y, .3, f, TUG)
    step(1)
    tug(b, st, 10.92, 3.35, .3, -1, TUG)
    step(3)
    rev(b, 'x', [(1.15, .07), (2.15, .16)], cy, plain(st.slate))
    dish(b, st, 1.12, cy, .66, .05, st.white)
    return b


def colony(st):
    """The wheel: a rim of decks with terraces of crops under its glass, four spokes and the still hub."""
    b = canvas()
    X, Y = b.X, b.Y
    c, R0, r = 6.0, 5.03, .80
    dx, dy = X - c, Y - c
    q = np.hypot(dx, dy)
    d = (q - R0) / r
    h = np.sqrt(np.maximum(1 - d * d, 0))
    ang = np.arctan2(dy, dx) / (2 * np.pi) + .5
    ux, uy = dx / np.maximum(q, 1e-3), dy / np.maximum(q, 1e-3)
    round_ = 2 * np.pi * q
    v = np.arcsin(np.clip(d, -1, 1)) / (np.pi / 2)
    a = np.broadcast_to(st.white, X.shape + (3,)).copy()
    em = np.zeros_like(a)
    near = lambda n, w: np.abs(ang * n - np.round(ang * n)) * round_ / n < w
    # hull plates
    a *= (1 + 2 * st.vary * (R.hash2(np.floor(ang * 64), np.floor((v + 1) * 5), 130) - .5))[..., None]
    a *= (1 + .16 * (R.hash2(np.floor(ang * 320), np.floor((v + 1) * 14), 131) - .5))[..., None]
    a[near(320, st.fine / 2) | (np.abs((v + 1) * 14 - np.round((v + 1) * 14)) * .09 < st.fine / 2)] *= st.finek
    a[near(64, st.seam * .6)] *= st.seamk
    a[(v > .62) & (v < .84) & (np.floor(ang * 64) % 4 == 1)] = st.mid
    a[(v > .425) & (v < .475)] = st.cargo
    a[(np.abs(v - .42) < .006) | (np.abs(v - .48) < .006)] = st.dark
    # two decks of windows all the way round, four windows to a section of the rim
    for k, vv in enumerate((.09, .30)):
        t = ang * 256
        on = R.hash2(np.floor(t), np.full_like(t, k), 136) < .88
        on &= R.hash2(np.floor(t / 8), np.full_like(t, k), 137) < .70                       # by the block
        across, along = np.abs(v - vv) * r * np.pi / 2, np.abs(t - np.floor(t) - .5) * round_ / 256
        a[on & (across < .056) & (along < .0435)] = st.dark
        w = on & (across < .045) & (along < .0325)
        a[w], em[w] = st.window * .5, st.window * st.glow
    # Under the glass: terraces of crops, seen from the side as the whole wheel is. The ground is the inside
    # of the outer rim and up is to the hub, so no land can face us here. A terrace is a deck one storey over
    # the last one, with a bed along its edge: its plants stand toward the hub, the lamps hang under the deck
    # above, and each has its own row of panes. The crops are the Agriculture Lab's.
    glass = (v < 0) & (v > -.84)
    storey = r * np.sin(.84 * np.pi / 2) / 3                       # .26 cells, 3.5 m: three terraces fill the glass
    high = np.maximum(R0 - q, 0) / storey
    tier, f = np.floor(high), high - np.floor(high)                # f: 0 at a terrace's deck, 1 at the deck above
    sect = np.floor(ang * 64)
    sown = R.hash2(sect, np.zeros_like(ang), 902) >= by_stage(1, .9, .5, 0)     # the last thing done in a section
    kind = np.floor(R.hash2(np.floor((sect + tier) / 2), tier, 141) * 3.99).astype(int)    # one crop for two sections
    crops = np.array([[rgb(k) for k in two] for two in (('4a7a34', '93b858'), ('2f6638', '5f9e58'), ('9c8038', 'd8c06a'), ('4a7a40', 'c07a4a'))], F)
    one = ang * np.array([520, 340, 1400, 460], F)[kind]           # each plant: bushes, small trees, grain, bushes
    over, each = 2 * (one - np.floor(one)) - 1, R.hash2(np.floor(one), tier, 142)    # -1 to 1 over a plant; its own number
    tall = np.array([.36, 0, .44, .42], F)[kind] * (.55 + .25 * each + .35 * (1 - np.abs(over) ** 3))    # round tops
    tall = np.where(kind == 1, .50 + .10 * each, tall)
    grown = (f - .17) / tall                                       # 0 at the bed, 1 at the plant's top
    leaf = np.clip(R.fbm(X * 15, Y * 15, 143) * 1.8 - .4, 0, 1)[..., None] * .85
    green = (crops[kind, 0] * (1 - leaf) + crops[kind, 1] * leaf) * (.62 + .55 * np.clip(grown, 0, 1))[..., None]
    trunk = (kind == 1) & (np.abs(over) < .22) & (grown < .5)      # a tree is a crown on a trunk, and the wall shows between two
    green[trunk] = rgb('5c4a36')
    plant = sown & (grown > 0) & (grown < 1) & ((kind != 1) | trunk | ((over / .86) ** 2 + ((grown - .66) / .34) ** 2 < 1))
    lamps = sown & (f > .88) & (f < .96) & (np.abs(ang * 512 - np.round(ang * 512)) > .10)
    bed = (f > .07) & (f <= .17)
    inside = np.where(plant[..., None], green, np.array([.045, .056, .072], F)).astype(F)     # the wall behind is dark
    inside[bed] = (rgb('77664f') * (.45 + .5 * R.fbm(X * 9, Y * 9, 903))[..., None])[bed]
    inside[lamps] = st.window * .5
    lights = np.where(plant[..., None], green * .35, st.window * (.006 + .03 * f ** 4)[..., None] * sown[..., None])
    lights = np.where(lamps[..., None], st.window * .55, lights)
    ribs = near(256, .0045)
    bars = (f < .07) & (tier > 0)                                  # the decks' edges, between the rows of panes
    main = near(64, .013)
    a[glass] = inside[glass]
    em[glass] = lights[glass] * bool(st.glow)
    a[glass & ribs], em[glass & ribs] = (a * .55 + st.white * .30)[glass & ribs], em[glass & ribs] * .5
    a[glass & (bars | main)], em[glass & (bars | main)] = st.white * .9, 0
    a[((v > -.022) & (v < .012)) | ((v > -.87) & (v < -.83))] = st.slate
    clear = glass & ~main
    # the rim is built from the ends of the four spokes: hull, frames, then nothing yet
    p = np.abs((np.floor(ang * 64) + .5) / 16 - np.round((np.floor(ang * 64) + .5) / 16)) * 2
    there, plated = p < by_stage(.45, .80, 2, 2), p < by_stage(0, .42, .80, 2)
    if STAGE < 4:
        a[~plated], em[~plated] = np.array([.020, .026, .042], F), 0
        frame = near(128, .020) | (np.abs((v + 1) * 5 - np.round((v + 1) * 5)) * .25 < .016)
        a[~plated & frame] = rgb('98a0ae')
    b.put((np.abs(d) < 1) & there, h * r, (ux * d, uy * d, h + .02), a, np.where(clear, .12, 0.), np.where(clear, .92, .4), em)
    # collars where the rim's sections join, with a lift shaft's cap on each
    v2 = near(16, .055) & (np.abs(d) < .995) & ((v > .0) | (v < -.80))
    b.put(v2 & plated, h * r + .035, (ux * d, uy * d, h + .02), st.mid, 0., .4)
    step(3)
    # louvred mirrors that send the sunlight in through the glass
    clearway = np.minimum(np.abs(dx), np.abs(dy)) > .36
    n = 300
    f = ang * n - np.floor(ang * n)
    slat = (q > 3.66) & (q < 4.02) & (f < .74) & clearway & (np.abs(ang * 20 - np.round(ang * 20)) * round_ / 20 > .03)
    tilt = .38 * (R.hash2(np.floor(ang * n), np.zeros_like(ang), 149) - .3)
    b.put(slat & (p < by_stage(0, 0, .55, 2)), np.full_like(q, .10), (-uy * tilt - .25 * ux, ux * tilt - .25 * uy, np.ones_like(q)), rgb('a98a4c'), .55, .8)
    for rr in (3.62, 4.06):
        b.put((np.abs(q - rr) < .020) & clearway, np.full_like(q, .14), (ux * (q - rr) * 40, uy * (q - rr) * 40, np.ones_like(q)), st.grey)
    step(3)
    # stays, then the spokes with their lifts
    for k in range(8):
        for off in (-.055, .055):
            t = (k + .5) * np.pi / 4 + off
            t0 = np.round(t / (np.pi / 2)) * np.pi / 2
            rod(b, c + .95 * np.cos(t0 + (t - t0) * .4), c + .95 * np.sin(t0 + (t - t0) * .4), c + 4.24 * np.cos(t), c + 4.24 * np.sin(t), .011, .05, st.grey)
    for sgn in (-1, 1):
        for axis in 'xy':
            lo, hi = sorted((c + sgn * .8, c + sgn * 4.30))
            mid = (lo + hi) / 2
            step(1, 2)
            rev(b, axis, can(lo, hi, .215, .02), c,
                decked(plates(st, st.white, .215, su=np.arange(lo + .3, hi, .44), nv=4, seed=133, pitch=.10,
                              bands=[(mid - .03, mid + .03, st.cargo)], patches=[(mid - .9, mid + .9, -.12, .12, st.mid)]), st,
                       [('long', p, lo + .3, hi - .35, 1.15 * PITCH) for p in (-.40, .40)], 134), .10)
            step(1)
            for o in (-.30, .30):
                p = ((lo, c + o), (hi, c + o)) if axis == 'x' else ((c + o, lo), (c + o, hi))
                rod(b, *p[0], *p[1], .026, .06, st.grey)
            for t in np.arange(lo + .25, hi - .1, .40):
                p = (t, c - .30, t, c + .30) if axis == 'x' else (c - .30, t, c + .30, t)
                rod(b, *p, .016, .05, st.grey)
            e = c + sgn * 4.12
            rev(b, axis, sorted([(e - sgn * .26, .24), (e + sgn * .02, .42), (e + sgn * .16, .46)]), c,
                plates(st, st.mid, .44, nv=8, seed=135, pitch=.10), .10)
            step(3)
            car = c + sgn * (2.05 if axis == 'x' else 3.0)          # a lift on its way
            x, y = (car, c) if axis == 'x' else (c, car)
            box(b, x - .075, x + .075, y - .075, y + .075, .36, st.amber, bev=.02)
    step(1, 2)
    # the hub: decks round the axis, and the bay at its centre that stands still for the ships
    ball(b, c, c, 1.08, decked(plates(st, st.white, 1.08, su=(c - .75, c - .3, c + .3, c + .75), nv=12, seed=137, pitch=.11,
                                      patches=[(c - .75, c + .75, -1, 1, st.mid)]), st, [], 138))
    step(2)
    v = win(b, c - 1.1, c + 1.1, c - 1.1, c + 1.1)
    ex, ey = v.X - c, v.Y - c
    e, t = np.hypot(ex, ey), np.arctan2(ey, ex) / (2 * np.pi) + .5
    rr, m = .93, 46                                                # one deck of windows round it
    z = np.sqrt(np.maximum(1.08 ** 2 - e * e, 0))
    f = np.abs(t * m - np.floor(t * m) - .5) * 2 * np.pi * rr / m
    on = R.hash2(np.floor(t * m / 4), np.zeros_like(t), 139) < .75
    v.put(on & (np.abs(e - rr) < .056 * z / 1.08) & (f < .0435), z + .004, (ex, ey, z), st.dark, 0., .4)
    v.put(on & (np.abs(e - rr) < .045 * z / 1.08) & (f < .0325), z + .006, (ex, ey, z), st.window * .5, 0., .4, st.window * st.glow)
    # the ball ends in a flat face, wide enough for a bay that takes a tug
    if SHOWN:
        v.z[e < .80] = R.EMPTY + 2
    disc(b, c, c, .80, .80, st.white, bev=.05)
    disc(b, c, c, .73, .81, st.amber, bev=.02)
    disc(b, c, c, .69, .82, st.slate, bev=.03)
    for t in np.arange(24) * np.pi / 12:
        lamp(b, st, c + .765 * np.cos(t), c + .765 * np.sin(t), .84, .014)
    hangar(b, st, c - .50, c + .50, c - .31, c + .31, .84, (('arms', 1),), .8 * TUG, .06)
    # traffic
    step(1, until=4)
    stores(b, st, 7.0, 8.3, .2, 5, 4, 16)
    stores(b, st, 3.9, 3.1, .2, 5, 3, 17)
    for a in (np.arange(4) + .5) * np.pi / 2:
        for s in (-1, 1):                                          # a crane at each end that grows
            o = a + s * by_stage(.44, .17, .10, 0) * np.pi / 2
            k = lambda q, w: (c + q * np.cos(o - s * w), c + q * np.sin(o - s * w))
            builder(b, st, [k(4.35, -.06), k(3.75, .02), k(3.95, .12), k(4.6, .14)], .55)
    for x, y, f in ((4.1, 7.75, 1), (7.75, 4.15, -1)):
        tug(b, st, x, y, .3, f, TUG)
    step(1)
    for x, y, f in ((7.3, 7.7, -1), (4.3, 4.3, 1), (11.35, 11.2, -1), (.85, 10.9, 1)):
        tug(b, st, x, y, .3, f, TUG)
    return b


def explorer(st):
    """The long ship: engines, a thin spine of four stages, and the crew's quarters far ahead."""
    b = canvas()
    y = 6.0
    # the spine
    x0, x1 = 2.95, 8.75
    lattice(b, st, x0, y, x1, y, .34, .20, bay=.20)
    L = (x1 - .25 - x0) / 4
    for i in range(4):
        a = x0 + .10 + L * i
        # each stage: a run of square containers between two amber collars, no two runs alike
        w = (L - .22) / 5
        step(2 + i // 2)
        for j in range(5):
            h = (.30, .34, .27, .34, .30)[(j + 2 * i) % 5]
            xa = a + .06 + w * j
            box(b, xa + .015, xa + w - .015, y - h, y + h, .40, M.tiles(win(b, xa + .015, xa + w - .015, y - h, y + h), st.white if (i + j) % 3 else st.mid, .13, .72, 141 + i * 5 + j), bev=.05)
            box(b, xa + .05, xa + w - .05, y - .10, y + .10, .47, st.mid, bev=.03)
        step(1)
        rev(b, 'x', [(a - .05, .36), (a + .05, .36)], y, plain(st.amber, 0, .5), .12)
        # a radiator each side
        step(3 + i // 2)
        for s in (-1, 1):
            ya, yb = sorted((y + s * .50, y + s * .74))
            box(b, a + .12, a + L - .14, ya, yb, .16, M.tiles(win(b, a + .12, a + L - .14, ya, yb), rgb('3f74bd'), .12, .70, 145 + i), bev=.02, metal=.15)
            for t in (.25, .75):
                rod(b, a + L * t, y + s * .3, a + L * t, y + s * .55, .025, .20, st.white)
    step(3)
    rod(b, x0, y, x1, y, .035, .50, st.foil)
    # engine block, longer than it is wide, with its own radiators
    e0, e1 = 1.05, 2.95
    step(1, 3)
    box(b, e0 + .12, e1, y - .74, y + .74, .50, M.tiles(win(b, e0 + .12, e1, y - .74, y + .74), st.white, .19, .72, 146), bev=.10)
    step(3)
    box(b, e0 + .34, e1 - .55, y - .52, y + .52, .52, st.slate, bev=.04)
    for k in range(9):
        yy = y - .42 + .105 * k
        box(b, e0 + .40, e1 - .61, yy - .030, yy + .030, .55, st.tube, bev=.012)
    box(b, e1 - .34, e1 - .24, y - .70, y + .70, .53, st.shuttle, bev=.02)
    rev(b, 'x', [(e1 - .05, .52), (e1 + .22, .30)], y, plain(st.slate), .1)
    for s in (-1, 1):
        ya, yb = sorted((y + s * .84, y + s * 1.10))
        box(b, e0 + .30, e1 - .15, ya, yb, .20, st.white, bev=.02)
        box(b, e0 + .35, e1 - .20, ya + .05, yb - .05, .21, rgb('3f74bd'), bev=.02, metal=.15)
        rod(b, e0 + .6, y + s * .7, e0 + .6, y + s * .9, .04, .2, st.slate)
        rod(b, e1 - .45, y + s * .7, e1 - .45, y + s * .9, .04, .2, st.slate)
    for s in (-.48, 0, .48):
        step(2 if s == 0 else 3)
        rev(b, 'x', [(.18, .23), (.80, .10), (.86, .17), (1.25, .17)], y + s, plain(st.dark * 2.4, .3, .6), .05)
        for x in (.32, .52):
            rr = .10 + (.80 - x) / .62 * .13
            rev(b, 'x', [(x, rr + .025), (x + .04, rr + .012)], y + s, plain(st.grey), .05)
    # the quarters: a neck that swells into the round head, with the bridge at the front
    hx, hr = 10.72, 1.04
    q = np.linspace(-1.08, np.pi / 2, 24)
    head = [(8.62, .22), (8.80, .34), (9.60, .40), (9.76, .46)] + [(hx + hr * np.sin(t), hr * np.cos(t)) for t in q]
    step(2, 4)
    rev(b, 'x', head, y,
        plates(st, st.white, 1.04, su=(9.30, 9.76, 10.40, 11.0), nv=10, seed=147, bands=[(9.05, 9.15, st.cargo)],
               patches=[(9.30, 9.76, -1, 1, st.mid)],
               wins=[(11.27, w, .055, .075) for w in (-.38, -.19, 0, .19, .38)]
               + [(10.22 + .13 * i, w, .035, .045) for i in range(3) for w in (-.62, .60)]))
    step(4)
    kit(b, st, 'x', y, .40, 9.34, 9.72, -.26, .26, 148, .55)
    # three round doors for the work pods
    for dy in (-.34, 0, .34):
        zz = np.sqrt(hr ** 2 - dy * dy)
        disc(b, hx, y + dy, .145, zz + .01, st.slate, bev=.02)
        disc(b, hx, y + dy, .115, zz + .02, st.mid, bev=.02)
        box(b, hx - .10, hx + .10, y + dy - .012, y + dy + .012, zz + .03, st.dark, bev=.004)
    step(3)
    # the antennas that talk to Earth, amidships
    mx = x0 + .10 + 2 * L
    box(b, mx - .13, mx + .13, y - .22, y + .22, .56, st.slate, bev=.04)
    rod(b, mx, y, mx, y + .95, .05, .60, st.slate)
    dish(b, st, mx, y + 1.22, .56, .70, st.white)
    for s in (-1, 1):
        rod(b, mx, y + .62, mx + s * .62, y + .80, .03, .60, st.white)
        dish(b, st, mx + s * .72, y + .90, .22, .66, st.white)
    # the cradle it is put together in
    step(1, until=4)
    for s in (-1, 1):
        girder(b, st, [(.5, y + s * 1.95), (11.7, y + s * 1.95)], .26, .30, .22, .024)
        for x in np.arange(1.0, 11.6, 1.05):
            lamp(b, st, x, y + s * 1.95, .36, .026)
    for x in (2.05, 5.0, 7.75, 10.7):
        for s in (-1, 1):
            girder(b, st, [(x, y + s * 1.85), (x, y + s * (1.10 if x > 10 or x < 3 else .55))], .16, .24, .16, .016)
    for (x, s), (dx, e) in zip(((3.6, 1), (6.6, -1), (9.4, 1), (9.7, -1)), ((.35, .45), (-.3, .45), (.5, .75), (.5, .8))):
        builder(b, st, [(x, y + s * 1.85), (x + dx, y + s * 1.45), (x - .15, y + s * 1.05), (x + dx * .5, y + s * e)], .5)
    stores(b, st, 4.0, y + 2.25, .2, 6, 3, 18)
    stores(b, st, 7.6, y - 2.75, .2, 7, 3, 19)
    for x, dy, f in ((2.2, 2.7, 1), (9.6, 2.6, -1), (4.6, -2.7, 1), (8.4, 1.2, 1)):
        tug(b, st, x, y + dy, .3, f, .7)
    return b


# class code, name, build
STATIONS = {
    'hospital': (8, 'Space Hospital', hospital),
    'drydock': (9, 'Dry Dock', drydock),
    'settlement': (10, 'Settlement', settlement),
    'depot': (19, 'Fuel Depot', depot),
    'mine': (20, 'Ore Mine', mine),
    'catcher': (11, 'Catcher', catcher),
    'materials': (12, 'Materials Plant', materials),
    'fabrication': (13, 'Fabrication Plant', fabrication),
    'colony': (14, 'Space Colony', colony),
    'explorer': (15, 'Jupiter Explorer', explorer),
}


def render(what):
    """The picture of (name, stage) as floats, PX per cell, with coverage in the last channel."""
    global STAGE
    key, STAGE = what
    step(1)
    st = M.style('on', S)
    b = STATIONS[key][2](st)
    step(1)
    img, cov = M.lit(b, st)
    return what, M.scale(img, cov, S, PX)


def picture(key, stage):
    return key if stage == 4 else f'{key}-{stage * 25}'


def sheet(out, keys, stages, name, cell=384):
    """The pictures: one stage five to a row, or each station's stages side by side."""
    pad, both = 16, len(stages) > 1
    shown = [(k, t) for k in STATIONS if k in keys for t in stages]
    cols = 2 * len(stages) if both and len(keys) > 1 else len(stages) if both else min(5, len(shown))
    im = Image.new('RGB', (cols * (cell + pad) + pad, -(-len(shown) // cols) * (cell + 40) + pad), (14, 17, 27))
    d = ImageDraw.Draw(im)
    for i, (k, t) in enumerate(shown):
        x, y = pad + i % cols * (cell + pad), pad + i // cols * (cell + 40)
        d.text((x, y), STATIONS[k][1] + (f' {t * 25}%' if both else ''), font=R.font(18, True), fill=(235, 238, 245))
        p = Image.open(out / 'pictures' / f'{picture(k, t)}.png').resize((cell, cell), Image.LANCZOS)
        im.paste(p, (x, y + 26), p)
    im.save(out / name)


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else HERE).resolve()
    keys = sys.argv[2:] or list(STATIONS)
    (out / 'pictures').mkdir(parents=True, exist_ok=True)
    with Pool(min(10, os.cpu_count())) as p:                       # some 0.6 GB each
        for (key, stage), a in p.imap_unordered(render, [(k, t) for t in (1, 2, 3, 4) for k in keys]):
            R.to_image(a).save(out / 'pictures' / f'{picture(key, stage)}.png')
    sheet(out, keys, (4,), 'stations.png')
    sheet(out, keys, (1, 2, 3, 4), 'stages.png', 288)


if __name__ == '__main__':
    main()
