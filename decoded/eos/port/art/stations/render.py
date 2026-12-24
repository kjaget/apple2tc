#!/usr/bin/env python3
"""Pictures of the ten advanced stations, in the style of the round 3 modules.

The game shows one of these instead of the 12x12 grid for a station that is built from
delivered cargo (classes 8-$1F), as the original does (extract_original.py). Each follows the
idea of its original picture and is made of round 3's parts: one unit is one cell of the grid,
and the picture is 12 x 12 cells.

    python3 render.py [outdir] [name ...]     needs numpy, Pillow and ../round3/render.py

Writes pictures/<name>.png (768 x 768, transparent) and stations.png, the sheet to look at.
"""
import copy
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
STAGE, SHOWN, PLATED, DOWN = 4, True, 1., False


def step(first, done=0, until=5, down=False):
    """What is drawn from here on arrives at stage first. With done, its hulls and big boxes are bare
    frames at first, plated course by course until that stage, from the left or the foot, or with down from
    the right or the top. Scaffolding goes away at stage until."""
    global SHOWN, PLATED, DOWN
    SHOWN, DOWN = first <= STAGE < until, down
    PLATED = 1. if STAGE >= max(first, done) else (STAGE - first + .4) / (done - first)
    return SHOWN


def by_stage(*values):
    return values[STAGE - 1]


_put = Buf.put
Buf.put = lambda self, *a, **k: _put(self, *a, **k) if SHOWN else None      # all drawing ends here


def bare(a, metal, gloss, e, q, w, dq, dw, n):
    """Replace the plates that are not on yet with dark and frames. q, w: the place counted in plates, along
    the plating and across it; dq, dw: a plate's size in cells; n: how many courses there are. Each strake is
    a little ahead of the next or behind it, so the edge is ragged but there are no holes behind it."""
    shape = q.shape
    a, e = (np.array(np.broadcast_to(np.asarray(c, F), shape + (3,))) for c in (a, e))
    metal, gloss = (np.array(np.broadcast_to(np.asarray(c, F), shape)) for c in (metal, gloss))
    course, strake = np.floor(q), np.floor(w)
    ahead = 2.2 * (R.noise(strake * .45, 0 * strake, 900 + n) - .5) + 1.6 * (R.hash2(strake, 0 * strake, 902 + n) - .5)
    gone = (n - 1 - course if DOWN else course) + .5 > PLATED * n + ahead * min(1, n / 9)
    a[gone], e[gone] = np.array([.020, .026, .042], F), 0
    metal[gone], gloss[gone] = 0, -.42                                      # no shine
    du, dv = np.abs(q - np.round(q)) * dq, np.abs(w - np.round(w)) * dw
    frame = gone & ((du < .020) | (dv < .014))
    a[frame], gloss[frame] = rgb('98a0ae'), .4
    # a few amber work lamps, on joints of the frame: a light between two frames looks like a window
    lit = gone & (np.hypot(du, dv) < .027) & (R.hash2(np.round(q), np.round(w), 901 + n) > .95)
    a[lit], e[lit] = rgb('de9a34') * .5, rgb('de9a34') * 1.1
    return a, metal, gloss, e


_rev = R.rev


def staged(prof, mat):
    """The material of a round hull at this stage of its plating."""
    t0, t1, r1 = min(p[0] for p in prof), max(p[0] for p in prof), max(p[1] for p in prof)
    if PLATED == 1 or r1 <= .16 or t1 - t0 <= .3:
        return mat
    nu, nv = max(2, round((t1 - t0) / .27)), max(5, round(np.pi * r1 / .27))

    def f(u, v, r):
        q, w = (u - t0) / (t1 - t0) * nu, (v + 1) / 2 * nv
        return bare(*mat(u, v, r), q, w, (t1 - t0) / nu, np.pi * r / nv, nu)
    return f


def staged_rev(b, axis, prof, c, mat, z0=0.):
    _rev(b, axis, prof, c, staged(prof, mat), z0)


_box = R.box


def staged_box(b, x0, x1, y0, y1, z, col, bev=.012, metal=0., gloss=.3, tilt=(0, 0), em=0.):
    if PLATED < 1 and min(x1 - x0, y1 - y0) > .45:
        nu, nv = max(2, round((x1 - x0) / .27)), max(2, round((y1 - y0) / .27))
        q, w = (b.X - x0) / (x1 - x0) * nu, (b.Y - y0) / (y1 - y0) * nv
        col, metal, gloss, em = bare(col, metal, gloss, em, w, q, (y1 - y0) / nv, (x1 - x0) / nu, nv)
    _box(b, x0, x1, y0, y1, z, col, bev, metal, gloss, tilt, em)


rev = windowed(staged_rev, rev_bounds)
R.rev = rev                                                      # R.ball draws with it
box = windowed(staged_box, lambda x0, x1, y0, y1, *_, **__: (x0, x1, y0, y1))
rod = windowed(R.rod, lambda x0, y0, x1, y1, r, *_, **__:
               (min(x0, x1) - r, max(x0, x1) + r, min(y0, y1) - r, max(y0, y1) + r))
disc = windowed(M.disc, around)
M.rev, M.box, M.rod, M.disc, M.ball = rev, box, rod, disc, R.ball
ball, port, kit, lamps = R.ball, M.port, M.kit, M.lamps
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
    b.row0, b.root, b.tall = 0, b, []
    return b


# ---------------------------------------------------------------- parts for big things
def plates(st, base, r, su=(), nv=0, bands=(), patches=(), wins=(), seed=0, metal=0., gloss=.4, em=1., pitch=.24):
    """skin() for a hull of any radius r: the fine panel lines keep the modules' spacing
    unless pitch makes them closer, for a bigger hull. wins: (u, v, half width, half height in cells)."""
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
            a[(du < .03) & (dv < .03)] = st.dark
            k = (du < 0) & (dv < 0)
            a[k], e[k] = st.window * .5, st.window * st.glow * em
        return a, metal, gloss, e
    return f


# In the six pictures in orbit a cell is some 12 to 15 m: a window is 4 x 6 px, decks are .25 cells apart or more.
PITCH = .11                                                      # from one window to the next, in cells


def storey(y, v0, v1, r):
    """A row for decked() across a hull of radius r."""
    return 'round', y, v0, v1, PITCH / (r * np.pi / 2)


def decked(f, st, rows, seed=0, hw=.032, hh=.045, lit=.84):
    """The material f with decks of windows, some of them dark. rows: ('round', u, v0, v1, step in
    v) for a deck across the hull, or ('long', v, u0, u1, step in cells) for one along it."""
    def g(u, v, rr):
        a, metal, gloss, e = f(u, v, rr)
        e = np.array(np.broadcast_to(e, a.shape), F)
        k = rr * np.pi / 2
        for n, (kind, p, lo, hi, step) in enumerate(rows):
            t, s = (v, u) if kind == 'round' else (u, v)
            i = np.floor(t / step)
            along = np.abs(t / step - i - .5) * step * (k if kind == 'round' else 1)
            across = np.abs(s - p) * (1 if kind == 'round' else k)
            mid = (i + .5) * step                                  # whole windows only
            on = (mid > lo) & (mid < hi) & (R.hash2(i, np.full_like(i, n), seed + 900) < lit)
            a[on & (along < hw + .011) & (across < hh + .011)] = st.dark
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


TUG = 1.4                                                        # an 11 m craft at 12 to 15 m a cell


def tug(b, st, x, y, z, face=1, s=TUG):
    """A small craft for scale, .58 s long, its cabin ahead (face 1 is to the right)."""
    X = lambda *t: sorted(x + face * s * q for q in t)

    def cabin(u, v, r):                                          # a pale nose with a windscreen round it
        t = (u - x) * face / s
        pane = (t > .175) & (t < .250) & (np.abs(np.abs(v) - .30) > .05)
        return np.where(pane[..., None], rgb('16283f'), st.mid).astype(F), np.where(pane, .2, 0.).astype(F), np.where(pane, .9, .4).astype(F), 0 * u[..., None] + np.zeros(3, F)

    rev(b, 'x', can(*X(-.17, .17), .080 * s, .035 * s), y, plain(st.white), z)
    rev(b, 'x', [(t, .0815 * s) for t in X(.085, .115)], y, plain(st.shuttle), z)
    rev(b, 'x', [(t, .0815 * s) for t in X(-.115, -.105)], y, plain(st.slate), z)
    rev(b, 'x', sorted([(x + face * s * .15, .08 * s), (x + face * s * .28, .045 * s)]), y, cabin, z)
    box(b, *X(-.05, .04), y - .22 * s, y + .22 * s, z + .02, rgb('2f5fb4'), bev=.01, metal=.2)
    for k in (-.17, -.12, .12, .17):                              # the cells of its wings
        box(b, *X(-.05, .04), y + k * s - .005, y + k * s + .005, z + .025, st.cellline, bev=.001)
    box(b, *X(-.30, -.18), y - .06 * s, y + .06 * s, z, st.cargo, bev=.02)
    box(b, *X(-.247, -.233), y - .062 * s, y + .062 * s, z + .01, st.slate, bev=.002)


def bent(b, axis, c, r, u0, u1, d0, d1, dz, col, metal=0., gloss=.3, em=0., bev=.012, z0=0.):
    """A plate that follows a round hull, dz over it: u along the axis, d across from it."""
    v = win(b, u0, u1, c + d0, c + d1) if axis == 'x' else win(b, c + d0, c + d1, u0, u1)
    u, d = (v.X, v.Y - c) if axis == 'x' else (v.Y, v.X - c)
    q = np.clip(d / r, -.99, .99)
    h = np.sqrt(1 - q * q)
    nu, nd = (u > u1 - bev).astype(F) - (u < u0 + bev), (d > d1 - bev).astype(F) - (d < d0 + bev)
    n = nu, q + nd * h, h - nd * q
    v.put((u > u0) & (u < u1) & (d > d0) & (d < d1), z0 + r * h + dz, n if axis == 'x' else (n[1], n[0], n[2]), col, metal, gloss, em)


def fittings(b, st, axis, c, r, items, z0=0.):
    """What a great hull carries for a reason: round 3's kit() is noise at this size. items: a kind
    (radiator, door, lock or valves) and its place, u0, u1 along the axis and d0, d1 across it."""
    for kind, u0, u1, d0, d1 in items:
        put = lambda a0, a1, e0, e1, dz, col, **k: bent(b, axis, c, r, a0, a1, e0, e1, dz, col, z0=z0, **k)
        um, dm = (u0 + u1) / 2, (d0 + d1) / 2
        if kind == 'radiator':
            put(u0, u1, d0, d1, .03, st.white, bev=.02)
            put(u0 + .035, u1 - .035, d0 + .035, d1 - .035, .035, st.dark)
            n = max(3, round((u1 - u0 - .08) / .065))
            p = (u1 - u0 - .08) / n
            for i in range(n):
                put(u0 + .04 + p * (i + .16), u0 + .04 + p * (i + .84), d0 + .045, d1 - .045, .05, rgb('4f7fb8'), metal=.2, gloss=.6)
        elif kind == 'door':                                       # a cargo door in two leaves
            put(u0, u1, d0, d1, .04, st.white, bev=.025)
            put(u0 + .05, u1 - .05, d0 + .05, d1 - .05, .045, st.slate)
            for e0, e1 in ((d0 + .06, dm - .010), (dm + .010, d1 - .06)):
                put(u0 + .06, u1 - .06, e0, e1, .055, st.mid, bev=.02)
            for e in (dm - .055, dm + .055):
                put(um - .06, um + .06, e - .012, e + .012, .07, st.amber, bev=.004)
        elif kind == 'lock':                                       # a round hatch for the crew, with its rails
            x, y = (um, c + dm) if axis == 'x' else (c + dm, um)
            z, k = z0 + np.sqrt(r * r - dm * dm), (u1 - u0) / 2
            disc(b, x, y, k, z + .04, st.white, bev=.03)
            disc(b, x, y, k - .035, z + .045, st.slate, bev=.01)
            disc(b, x, y, k - .055, z + .055, st.mid, bev=.02)
            put(um - .012, um + .012, dm - k + .07, dm + k - .07, .08, st.amber, bev=.004)
            for e in (dm - k - .05, dm + k + .05):
                put(u0, u1, e - .009, e + .009, .05, st.foil, bev=.004)
        elif kind == 'valves':                                     # a box on a main
            put(u0, u1, d0, d1, .07, st.white, bev=.025)
            put(u0 + .05, u1 - .05, d0 + .04, d1 - .04, .09, st.mid, bev=.02)
            put(um - .02, um + .02, d0 + .06, d1 - .06, .10, st.slate, bev=.006)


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


# What stands high over the Moon. The eye is EYE cells over the middle of the picture and looks straight down. For
# low things that makes no difference, but the top of a crane is seen further from the middle than its foot, and
# larger. A crane is kept apart from the ground, as beams and slabs in space, and raised() draws it over the lit
# picture: in the height field it would be a wall, with the shadow of a wall.
EYE = 10.


def seen(p, z0):
    """Where the point p, over ground at z0, is in the picture, and how much larger things look there."""
    k = EYE / (EYE - (p[2] - z0))
    return N / 2 + (p[0] - N / 2) * k, N / 2 + (p[1] - N / 2) * k, k


def raised(b, st, img, z0, parts):
    """Draw parts over img, the lit picture of b, with their shadows on it and on each other. A part is a beam
    (p, q, radius, colour) or a level slab (centre, along, half length, half width, colour)."""
    down = lambda x, y, z: (x - R.SUN[0] / R.SUN[2] * z, y - R.SUN[1] / R.SUN[2] * z)      # along the sun's rays to z 0
    ends = [e for q in parts for e in (q[:2] if len(q) == 4 else [q[0]])]
    at = np.array([seen(e, z0)[:2] for e in ends] + [down(e[0], e[1], e[2] - z0) for e in ends])
    (xa, ya), (xb, yb) = at.min(0) - .5, at.max(0) + .5
    v = win(b, xa, xb, ya, yb)
    top, left = round(N * S - .5 - v.Y[0, 0] * S), round(v.X[0, 0] * S - .5)
    to = np.s_[top:top + v.z.shape[0], left:left + v.z.shape[1]]
    t = Buf.__new__(Buf)
    t.S, t.X, t.Y = v.S, v.X, v.Y
    for ch in Buf.CH:
        setattr(t, ch, np.full_like(getattr(v, ch), R.EMPTY if ch == 'z' else 0))

    def line(X, Y, x0, y0, x1, y1):                               # how far along it, and how far off to each side
        dx, dy = x1 - x0, y1 - y0
        q = np.clip(((X - x0) * dx + (Y - y0) * dy) / (dx * dx + dy * dy + 1e-9), 0, 1)
        return q, X - x0 - q * dx, Y - y0 - q * dy

    for q in parts:
        if len(q) == 4:
            p0, p1, r, col = q
            (x0, y0, k0), (x1, y1, k1) = seen(p0, z0), seen(p1, z0)
            u, ex, ey = line(t.X, t.Y, x0, y0, x1, y1)
            rr = r * (k0 + (k1 - k0) * u)
            # the side of a round beam that faces the eye
            a = np.subtract(p1, p0) / np.linalg.norm(np.subtract(p1, p0))
            w = np.array([N / 2 - p0[0], N / 2 - p0[1], EYE])
            w = w - w @ a * a
            w /= np.linalg.norm(w)
            e = np.cross(a, w)
            m = np.hypot(e[0], e[1]) + 1e-6
            c = np.clip((ex * e[0] + ey * e[1]) / (m * rr), -1, 1)
            h = np.sqrt(1 - c * c)
            t.put(np.hypot(ex, ey) < rr, (p0[2] + (p1[2] - p0[2]) * u + r * h).astype(F), [c * e[i] + h * w[i] for i in range(3)], col, .1, .4)
        else:
            p0, a, hl, hw, col = q
            x0, y0, k = seen(p0, z0)
            f, g = (t.X - x0) * a[0] + (t.Y - y0) * a[1], (t.Y - y0) * a[0] - (t.X - x0) * a[1]
            f, g = f / (hl * k), g / (hw * k)
            rim = [(np.abs(i) > 1 - .02 / d) * np.sign(i) for i, d in ((f, hl), (g, hw))]
            t.put((np.abs(f) < 1) & (np.abs(g) < 1), np.full_like(t.X, p0[2]),
                  (rim[0] * a[0] - rim[1] * a[1], rim[0] * a[1] + rim[1] * a[0], np.ones_like(t.X)), col)

    def shadow(z, clear):
        X, Y = down(t.X, t.Y, z)
        s = np.zeros_like(z)
        for q in parts:
            x0, y0 = down(*q[0])
            if len(q) == 4:
                u, ex, ey = line(X, Y, x0, y0, *down(*q[1]))
                off, h = q[2] * 1.15 - np.hypot(ex, ey), q[0][2] + (q[1][2] - q[0][2]) * u
            else:
                _, a, hl, hw, _ = q
                f, g = (X - x0) * a[0] + (Y - y0) * a[1], (Y - y0) * a[0] - (X - x0) * a[1]
                off, h = np.minimum(hl - np.abs(f), hw - np.abs(g)), q[0][2]
            s = np.maximum(s, np.clip(off / .014 + .5, 0, 1) * (h > z + clear))
        return s[..., None]

    night = copy.copy(st)
    night.sun = st.sun * 0
    s = shadow(v.z, .01)
    img[to] = img[to] * (1 - s) + M.lit(v, night)[0] * s
    on = t.z > v.z
    s = shadow(t.z, .07)
    t.z = np.where(t.z > R.EMPTY + 1, .01 * t.z, t.z)             # flat: its own shadows are done
    img[to][on] = (M.lit(t, st)[0] * (1 - s) + M.lit(t, night)[0] * s)[on]


def crane(b, st, x, y, to, h=1.5, low=.6, load=None):
    """A tower crane with its foot at x, y: a lattice mast h high, and a jib that holds a load at the place to in the
    picture, low over the ground. load: half length, half width, colour, angle."""
    if not SHOWN:
        return
    G = float(win(b, x - .25, x + .25, y - .25, y + .25).z.max())  # the soil here
    for i in (-1, 1):                                              # the foot: two sleepers, a frame and its ballast
        box(b, x - .25, x + .25, y + i * .16 - .05, y + i * .16 + .05, G + .03, st.slate, bev=.015)
        box(b, x + i * .16 - .05, x + i * .16 + .05, y - .23, y + .23, G + .07, st.amber, bev=.015)
        for j in (-1, 1):
            box(b, x + i * .165 - .065, x + i * .165 + .065, y + j * .165 - .065, y + j * .165 + .065, G + .15, st.mid, bev=.02)
    parts, top, w = [], G + h, .075
    beam = lambda p, q, r=.017, col=st.amber: parts.append((tuple(map(float, p)), tuple(map(float, q)), r, col))
    # the mast
    side = [(-w, -w), (w, -w), (w, w), (-w, w)]
    for i, (dx, dy) in enumerate(side):
        beam((x + dx, y + dy, G + .05), (x + dx, y + dy, top), .019)
        ex, ey = side[(i + 1) % 4]
        n = round(h / .19)
        for j in range(n):
            za, zb = (G + .05 + (h - .05) * (j + k) / n for k in (0, 1))
            p, q = ((dx, dy), (ex, ey))[::1 if j % 2 else -1]
            beam((x + p[0], y + p[1], za), (x + q[0], y + q[1], zb), .009)
            beam((x + dx, y + dy, zb), (x + ex, y + ey, zb), .009)
    beam((x, y, top), (x, y, top + .05), .095, st.grey)
    # the jib, the short arm behind it with its counterweight, and the ties from the peak to both
    hx, hy = (N / 2 + (c - N / 2) * (EYE - low) / EYE for c in to)
    R0 = np.hypot(hx - x, hy - y)
    a = np.array([(hx - x) / R0, (hy - y) / R0])
    at = lambda s, d, z: (x + a[0] * s - a[1] * d, y + a[1] * s + a[0] * d, top + z)
    end, back, w = R0 + .16, -.52, .065
    for d in (-w, w):
        beam(at(back, d, .07), at(end, d, .07), .018)
    beam(at(.08, 0, .19), at(end - .10, 0, .19), .015)
    beam(at(end - .10, 0, .19), at(end, 0, .07), .012)
    n = round(end / .15)
    for i in range(n):
        s0, s1 = end * i / n, end * (i + 1) / n
        for d in (-w, w):
            beam(at(s0, d, .07), at((s0 + s1) / 2, 0, .19), .008)
            beam(at((s0 + s1) / 2, 0, .19), at(s1, d, .07), .008)
        beam(at(s1, -w, .07), at(s1, w, .07), .009)
    for s in (back, back / 2):
        beam(at(s, -w, .07), at(s, w, .07), .010)
    peak = at(0, 0, .46)
    for d in (-w, w):
        for s in (-.05, .05):
            beam(at(s, d, .07), peak, .012)
    beam(peak, at(end * .68, 0, .19), .007, st.white)
    beam(peak, at(back + .05, 0, .10), .007, st.white)
    parts.append((at(back + .02, 0, .12), a, .10, .105, st.mid))
    parts.append((at(.11, -w - .055, .02), a, .075, .05, st.white))
    # the trolley, the line and the load
    parts.append((at(R0, 0, .05), a, .045, .085, st.slate))
    z = G + low
    beam((hx, hy, z + .14), (hx, hy, top + .05), .013, st.white)
    beam((hx, hy, z + .12), (hx, hy, z + .18), .034, st.amber)
    if load:
        hl, hw, col, t = load
        u = np.array([np.cos(t), np.sin(t)])
        parts.append(((hx, hy, z), u, hl, hw, col))
        for s in (-.8, .8):
            beam((hx + u[0] * hl * s, hy + u[1] * hl * s, z), (hx, hy, z + .14), .009, st.white)
    b.tall.append((G, parts))


def digger(b, st, x, y, elbow, to):
    """A digger with its boom, which rises to the elbow (x, y, height over the ground), and its stick, which goes
    down from there to the bucket in the ground at to."""
    at = lambda x, y: float(b.z[int((N - y) * b.S), int(x * b.S)])
    z, zt = at(x, y), at(*to)
    disc(b, x, y, .24, z + .12, st.slate, bev=.03)
    box(b, x - .18, x + .18, y - .16, y + .16, z + .26, st.amber, bev=.04)
    if not SHOWN:
        return
    parts = []
    beam = lambda p, q, r, col: parts.append((tuple(map(float, p)), tuple(map(float, q)), r, col))
    e, tip = np.array([*elbow[:2], z + elbow[2]]), np.array([*to, zt + .16])
    u = (tip - e)[:2] / np.hypot(*(tip - e)[:2])
    n = np.array([-u[1], u[0], 0])
    foot = np.array([x + .06, y + .06, z + .24])
    for d in (-.040, .040):                                        # the boom is two beams side by side
        beam(foot + n * d, e + n * d, .036, st.amber)
    over = e + (e - tip) * .16                                     # the stick, and the rams that move both
    beam(over, tip, .042, st.amber)
    beam(foot * .4 + e * .6 + (0, 0, .07), over, .018, st.white)
    beam(e - n * .07, e + n * .07, .045, st.slate)
    beam(tip - n * .11, tip + n * .11, .060, st.slate)             # the bucket, open to the digger
    parts.append(((*(to - u * .06), zt + .15), u, .07, .16, st.slate))
    for d in (-.13, -.045, .045, .13):
        beam((*(to - u * .12), zt + .13) + n * d, (*(to - u * .21), zt + .06) + n * d, .017, st.white)
    b.tall.append((z, parts))


def array(b, st, x0, y0, nx, ny, w=35, h=58, gap=2, z=0.):
    """Solar panels, nx by ny."""
    for i in range(nx):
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


# A long thing on an axis along x whose left end is turned a little to us: a ring of radius r round the axis is an
# ellipse, slant * r wide each way, and what stands z in front of the axis is slant * z further to the right.
def turned(b, prof, c, mat, slant, z0=0.):
    """rev() for such a hull. Where we look into its left end nothing is drawn: see turned_end()."""
    p = np.array(sorted(prof), F)
    t0, t1, r1 = p[0, 0], p[-1, 0], p[:, 1].max()
    b = win(b, t0 - slant * r1, t1 + slant * r1, c - r1, c + r1)
    d, mat = b.Y - c, staged(prof, mat)
    rad = lambda u: np.interp(u, p[:, 0], p[:, 1])

    def inside(z):
        u = b.X - slant * z
        return (u > t0) & (u < t1) & (d * d + z * z < rad(u) ** 2)
    # along each line of sight from the front to the first point in the hull, then closer by halves
    lo, hi, hit = np.full(d.shape, -r1), np.full(d.shape, r1 * 1.001), np.zeros(d.shape, bool)
    for z in np.linspace(r1 * 1.001, -r1, 160)[1:]:
        new = ~hit & inside(z)
        lo[new], hit = z, hit | new
        hi[~hit] = z
    for _ in range(12):
        z = (lo + hi) / 2
        k = inside(z)
        lo, hi = np.where(k, z, lo), np.where(k, hi, z)
    u = b.X - slant * lo
    r, e = np.maximum(rad(u), 1e-4), .004
    dr = np.clip((rad(u + e) - rad(u - e)) / (2 * e), -4, 4)
    end = (u - t0 < .002) & (np.hypot(d, lo) < p[0, 1] - .004)
    v = np.arctan2(d, lo) / (np.pi / 2)
    b.put(hit & ~end, (z0 + lo).astype(F), (-dr + slant * lo / r, d / r, lo / r + slant * dr),
          *mat(u.astype(F), v.astype(F), r.astype(F)))


def turned_end(b, u, c, r, mat, slant, z0=0.):
    """The flat left end of such a hull. mat gives the colour and the light for the distances from the axis.
    Its far half is raised, or the lighting takes it for the bottom of a pit."""
    b = win(b, u - slant * r, u + slant * r, c - r, c + r)
    z, d = (b.X - u) / slant, b.Y - c
    q = np.hypot(z, d)
    col, em = mat(q, z)
    b.put(q < r, z0 + np.where(z > 0, z, .1 * z), (-np.ones_like(d), 0 * d, np.full_like(d, slant)), col, 0., .2, em)


def leaned(b, c, r, slant, draw):
    """Draw square on what a turned hull of radius r carries on its near side, then move it with the hull."""
    t = canvas()
    draw(t)
    k = slant * np.sqrt(np.maximum(r * r - (b.Y[:, 0] - c) ** 2, 0))
    for j in np.nonzero(k)[0]:
        n = round(float(k[j]) * b.S)
        z = t.z[j, :-n or None]
        m = (z > R.EMPTY + 1) & (z > b.z[j, n:])
        for ch in Buf.CH:
            getattr(b, ch)[j, n:][m] = getattr(t, ch)[j, :-n or None][m]


def scaled(b, s, x, y, draw):
    """Draw on a canvas of its own at s times the size, with the canvas's corner at x, y."""
    if not SHOWN:
        return
    t = Buf(N / s, N / s, S * s)                                   # as many pixels as any other
    t.row0, t.root = 0, t
    draw(t)
    on = t.z > R.EMPTY + 1
    t.z[on] *= s
    dx, dy = round(x * S), round(y * S)
    h, w = t.z.shape
    to = np.s_[max(0, -dy):min(h, h - dy), max(0, dx):min(w, w + dx)]
    fr = np.s_[max(0, dy):min(h, h + dy), max(0, -dx):min(w, w - dx)]
    m = on[fr] & (t.z[fr] > b.z[to])
    for ch in Buf.CH:
        getattr(b, ch)[to][m] = getattr(t, ch)[fr][m]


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
def hangar(b, st, x0, x1, y0, y1, z, craft=((.5, .5, 1),), turn=0.):
    """An open bay sunk into a hull, seen from its mouth. Its four walls are alike, for nothing stands on a
    floor in free fall: each craft hangs clear of them, held by two arms. craft: the place in the bay, 0..1
    across and up, and the way the cabin points. turn: how far to the left its far wall is, in cells, when
    the hull is turned."""
    if not SHOWN:
        return
    f = .09
    v = win(b, x0 - f, x1 + f, y0 - f, y1 + f)
    v.z[(v.X > x0 - f) & (v.X < x1 + f) & (v.Y > y0 - f) & (v.Y < y1 + f)] = R.EMPTY + 2
    xc, yc, hw, hh = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2
    u, w = (v.X - xc) / hw, (v.Y - yc) / hh
    far = .56
    # the walls close in on the far end; u's inset is less, so all four show the same depth in cells
    iu, iw = 1 - (1 - far) * hh / hw, far
    tu, tw = (1 - np.abs(u)) / (1 - iu + np.sign(u) * turn / hw), (1 - np.abs(w)) / (1 - iw)
    d = np.clip(np.minimum(tu, tw), 0, 1)                 # 0 at the mouth, 1 at the far end
    k = d / (d + (1 - d) * 2.0)                           # even steps in depth
    back = np.minimum(tu, tw) >= 1
    warm = np.array([1.0, .95, .86], F)
    a = np.where((tu < tw)[..., None], np.array([.25, .27, .32], F), np.array([.33, .35, .39], F))
    a[np.abs(k * 4 - np.round(k * 4)) < .07] *= .45                        # frames
    e = a * (.12 + .42 * k)[..., None] * warm
    edge = ~back & (np.abs(tu - tw) < .10 * (1 - .45 * d)) & (np.abs(k * 4 - np.floor(k * 4) - .5) < .33)
    e[edge] = st.window * .95                                              # lamps down the four corners
    # the far wall
    X, Y = v.X - xc, v.Y - yc
    e[back] = np.array([.085, .092, .115], F)
    e[back & ((np.abs(X / .16 - np.round(X / .16)) < .05) | (np.abs(Y / .16 - np.round(Y / .16)) < .05))] = np.array([.045, .05, .065], F)
    m = (np.abs(u) < 1) & (np.abs(w) < 1)
    v.put(m, np.full_like(u, z - .02), (0 * u, 0 * u, np.ones_like(u)), a * .03, 0., .1, e.astype(F))
    # the craft and their arms, drawn apart, then lit by the lamps of the bay
    t = canvas_like(b, x0 - f, x1 + f, y0 - f, y1 + f)
    s = .94 * TUG                                                          # it hangs a little way in
    for px, py, face in craft:
        px, py = x0 + (x1 - x0) * px - .4 * turn, y0 + (y1 - y0) * py
        for end in (-1, 1):                                                # one from each side, or both from the nearer
            sg = end if abs(py - yc) < .05 else np.sign(py - yc)
            grip, foot, wall = px + end * face * .125 * s, px + end * face * .25 * s, yc + sg * hh * .84
            knee = grip + .10 * end * face, py + sg * max(.17 * s, abs(wall - py) * .5)
            box(t, foot - .06, foot + .06, *sorted((wall - sg * .05, wall)), .30, st.slate, bev=.01)
            rod(t, foot, wall - sg * .03, *knee, .022, .32, st.amber)
            rod(t, *knee, grip, py + sg * .08 * s, .022, .32, st.amber)
            disc(t, *knee, .036, .36, st.white, bev=.01)
            box(t, grip - .028, grip + .028, py - .085 * s, py + .085 * s, .30, st.slate, bev=.01)
        tug(t, st, px, py, .15, face, s)
    t = t.view
    on = m & (t.z > R.EMPTY + 1)
    light = .10 + .34 * t.n[..., 2] + .36 * np.abs(t.n[..., 1]) + .16 * np.abs(t.n[..., 0])
    v.put(on, np.full_like(u, z - .012), (0 * u, 0 * u, np.ones_like(u)), t.alb * .08, 0., .2,
          (t.alb * light[..., None] * warm + t.em).astype(F))
    for xa, xb, ya, yb in ((x0 - f, x1 + f, y1, y1 + f), (x0 - f, x1 + f, y0 - f, y0), (x0 - f, x0, y0, y1), (x1, x1 + f, y0, y1)):
        box(b, xa, xb, ya, yb, z + .07, st.white, bev=.03)
    for x in np.linspace(x0, x1, max(3, round((x1 - x0) / .22) + 1)):
        for y in (y0 - f / 2, y1 + f / 2):
            disc(b, x, y, .018, z + .09, st.amber * .5, em=st.amber * .8 * bool(st.glow), bev=.005)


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
    hangar(b, st, hx0, hx1, hy0, hy1, hz, ((.25, .5, 1), (.75, .5, -1)))
    step(*built[0])
    # the main ward: four decks of windows, and the blue cross
    blue = rgb('2558b0')
    cx, cy, r, c, _ = domes[0]
    # a window to a plate, in its middle: the ragged edge of the plating cuts none in half
    rows = [(cy + y, v / 32, .040, .055) for y in (.408, .680) for v in np.arange(-17, -2, 2)]
    rows += [(cy - y, v / 32, .040, .055) for y in (.408, .680) for v in np.arange(-17, 18, 2)]
    ball(b, cx, cy, r, plates(st, st.white, r, su=(cy - 1.8, cy - 1.12, cy + .18, cy + 1.2, cy + 1.8), nv=14, seed=22,
                              wins=rows, bands=[(cy - .07, cy + .07, st.cargo)],
                              patches=[(cy - 1.12, cy - .16, -1, 1, st.mid), (cy + .28, cy + 1.08, .064, .160, blue),
                                       (cy + .55, cy + .81, .010, .214, blue)]), c, axis='y')
    # the others
    for i, (x, y, r, c, rim) in enumerate(domes[1:]):
        step(*built[i + 1])
        n = (11, 9, 9, 9)[i]
        up = (0, 0, 0, .55)[i]
        wins = [(y + up + dy, v, .038, .052) for dy in ((.20,), (.20,), (.26, .53), (.20,))[i] for v in np.linspace(-.42, .42, n)]
        ball(b, x, y, r, plates(st, st.white, r, su=(y - .55 * r, y + .5 * r), nv=8, seed=24 + i, wins=wins,
                                bands=[(y + up - .05, y + up + .03, st.cargo)]), c, axis='y')
    step(3)
    dish(b, st, 9.75, 8.55, .36, 1.35, st.white)
    # windows and a lock cut into the rock: the wards go on below it
    for x, y, n in ((2.55, 7.75, 5), (8.75, 7.75, 6), (3.35, 3.75, 4)):
        g = win(b, x, x + .16 * n, y - .1, y + .1)
        zz = float(g.z.max()) + .03
        box(b, x - .08, x + .16 * n + .08, y - .12, y + .12, zz, st.grey, bev=.03)
        lamps(b, st, x, x + .16 * n, y - .05, y + .05, zz + .01, n)
    step(1, until=4)                                               # the builders
    for until, pts in ((4, ((7.0, 6.6), (7.7, 7.0), (8.15, 6.3), (7.95, 5.6))), (3, ((10.6, 6.6), (10.1, 6.1), (10.2, 5.4), (9.6, 5.1))),
                       (3, ((6.9, 2.6), (6.5, 3.1), (6.1, 2.9), (5.8, 3.4))), (3, ((2.4, 7.1), (2.9, 7.0), (2.8, 6.4), (3.2, 6.2)))):
        step(1, until=until)                                       # each leaves when its work is done
        builder(b, st, pts)
    step(3, until=4)
    for pts in (((10.6, 6.6), (10.3, 6.0), (9.85, 6.15), (9.6, 5.7)), ((4.2, 8.7), (3.85, 9.25), (4.35, 9.75), (4.95, 9.95))):
        builder(b, st, pts)
    step(1, until=4)
    stores(b, st, 5.0, 6.35, 1.95, 5, 3, 1)
    stores(b, st, 9.4, 7.3, 1.75, 4, 2, 2)
    for x, y, f in ((.75, 10.1, 1), (10.9, 9.7, -1), (3.6, 11.1, 1), (1.0, 2.4, 1), (11.1, 1.5, -1)):
        tug(b, st, x, y, .5, f)
    return b


def drydock(st):
    """The yard: a bowed cradle of five ribs between two long girders, and in it a Jupiter Explorer, its engine
    block and half of its spine done, its round head half plated. The ship is there once all five ribs and the
    cranes that hold it are, from stage 3: then its block and its head have fewer plates."""
    global STAGE
    b = canvas()
    c, top, bot = 5.85, 9.15, 2.55
    # the ship, a little smaller than in its own picture and between two of its own stages, with the parts it
    # waits for: an engine and a run of containers held by the cranes, and at last two radiators hung from the girder
    k, left = .86, .97
    low = c - 6 * k
    ship = lambda x, y: ((x - left) / k, (y - low) / k)            # a place in the yard on the ship's canvas

    def parts(q):
        long_ship(q, st)
        step(1)
        ship_engine(q, st, *ship(.98, 4.72))
        ship_load(q, st, *ship(6.55, 6.88), 2)
        for i, x in enumerate((3.72, 4.82)[:2 if stage == 4 else 0]):
            ship_radiator(q, st, *ship(x, 8.26), i)
    step(3)
    stage, STAGE = STAGE, by_stage(0, 0, 2.3, 2.9)
    scaled(b, k, left, low, parts)
    STAGE = stage
    step(4)
    for x in (3.92, 4.49, 5.02, 5.59):
        rod(b, x, 8.30, x, 8.95, .020, .20, st.white)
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
            bands=[(x + w - .16, x + w - .11, st.cargo)]), st, [('long', q, x + .12, x + w - .22, PITCH) for q in ((-.34, .24) if r0 > .27 else (-.05,))], 181 + i), .28)
    for i, (x, w, r0) in enumerate(((2.05, 1.05, .28), (5.25, 1.50, .33), (8.55, 1.00, .26))):
        step(1 + i, 2 + i)
        rev(b, 'x', can(x, x + w, r0, .10), bot - .38, decked(plates(st, st.mid if i % 2 else st.white, r0, su=(x + .25, x + w - .25), nv=5, seed=186 + i, pitch=.11,
            bands=[(x + .12, x + .17, st.cargo)]), st, [('long', q, x + .22, x + w - .12, PITCH) for q in ((-.30, .26) if r0 > .27 else (.05,))], 188 + i), .28)
    step(3)
    for x, y, r0, k in ((3.15, bot - .34, .22, 0), (3.62, bot - .34, .22, 1), (4.09, bot - .34, .22, 2), (10.2, bot - .33, .20, 3), (10.62, bot - .33, .20, 4),
                        (2.85, top + .33, .19, 5), (3.25, top + .33, .19, 6), (8.55, top + .34, .21, 7)):
        ball(b, x, y, r0, plates(st, st.white if k % 3 else st.foil, r0, su=(x,), nv=4, seed=190 + k, pitch=.10), .30)
    step(2, 3)
    # the control tower and the power wings over the middle rib
    rev(b, 'y', [(top + .15, .26), (top + .45, .26), (top + .60, .42), (10.55, .42), (10.70, .30), (11.05, .30), (11.12, .16), (11.25, .10)], 6.0,
        decked(plates(st, st.white, .42, su=(top + .6, 10.2, 10.7), nv=6, seed=36, pitch=.11, bands=[(10.60, 10.65, st.cargo)]), st,
               [storey(10.00, -.72, .72, .42), storey(10.30, -.72, .72, .42), storey(10.90, -.62, .62, .30)], 37), .45)
    step(3)
    rod(b, 6.0, 11.2, 6.0, 11.75, .018, .5, st.grey)
    lamp(b, st, 6.0, 11.76, .54, .035, st.shuttle * 2)
    for s in (-1, 1):
        step(4 if s > 0 else 3)
        x0 = 6.62 if s > 0 else 3.10
        lift(b, x0 - .1, x0 + 2.4, 9.85, 11.1, .42, lambda q: array(q, st, x0, 9.98, 8, 3, 16, 20))
        rod(b, 6.0 + s * .3, 10.49, 6.0 + s * 2.95, 10.49, .030, .50, st.foil)
    step(1)
    # a lighter unloading at the lower girder
    rev(b, 'x', [(3.55, .06), (3.72, .17), (4.10, .23), (5.05, .23), (5.15, .17)], 3.18,
        decked(plates(st, st.white, .23, su=(4.1, 4.6), nv=4, seed=205, pitch=.10, bands=[(4.98, 5.04, st.shuttle)]), st, [('long', .10, 3.88, 4.35, PITCH)], 206), .25)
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
        girder(b, st, pts, .24, [.46 + .40 * np.sqrt(1 - t * t) for t in q], .20, .024)
        for y in (top, bot)[reach < 1:]:
            ball(b, x, y, .27, plates(st, st.white, .27, su=(x - .1, x + .1), nv=5, seed=210 + k, pitch=.10), .42)
        for t in (-.62, -.34, .34, .62)[:4 if reach == 1 else 2]:  # floodlights that face the hull
            lamp(b, st, x + bow * (1 - t * t), (top + bot) / 2 + t * (top - bot) / 2, .60 + .40 * np.sqrt(1 - t * t), .034)
    # cranes at work, some with a welder's spark
    blue = np.array([.55, .80, 1.5], F)
    for pts, spark in ((((2.35, 8.92), (2.80, 8.15), (2.35, 7.35), (2.60, 6.46)), 0), (((5.30, 8.90), (5.70, 8.00), (5.20, 7.20), (5.55, 6.16)), 1),
                       (((7.40, 8.90), (7.75, 8.35), (6.85, 7.80), (7.05, 7.16)), 0), (((9.35, 8.90), (8.95, 8.15), (9.50, 7.45), (9.75, 6.65)), 1),
                       (((2.80, 2.80), (2.30, 3.35), (2.55, 4.15), (1.95, 4.72)), 0), (((6.45, 2.80), (6.95, 3.50), (6.45, 4.35), (6.85, 5.66)), 1),
                       (((8.00, 2.80), (8.35, 3.45), (7.95, 4.35), (8.50, 5.56)), 1), (((10.30, 2.80), (9.70, 3.50), (10.60, 4.20), (10.30, 4.97)), 0)):
        step(3 if pts[0][1] > 5 else 2)
        spark = spark and STAGE == 4
        arm(b, st, pts, .60)
        if spark:
            disc(b, *pts[-1], .030, .77, blue * .3, em=blue * 1.6 * bool(st.glow), bev=.004)
    step(1, until=4)
    stores(b, st, 7.0, 2.95, .3, 7, 3, 3)
    stores(b, st, 1.6, 2.95, .3, 5, 2, 4)
    step(1, until=3)                                               # where the ship will lie
    for x, y, f in ((4.4, 5.6, 1), (7.45, 5.75, -1)):
        tug(b, st, x, y, .3, f)
    step(1)
    for x, y, f in ((1.75, 4.05, 1), (10.0, 8.2, -1), (1.3, 10.7, 1)):
        tug(b, st, x, y, 1.2, f)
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
    truck(b, st, 2.5, 1.5, .02, 'y')
    # one crane, which works on the first dome, then the middle, then the garden
    crane(b, st, *((3.1, 3.3) if STAGE < 3 else (3.0, 4.5)), by_stage((3.75, 1.75), (4.98, 2.72), (3.75, 3.55), None), 1.35, .80,
          (.17, .11, by_stage(rgb(HOME), st.white, rgb(GARDEN), None), .5))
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
    # what the plant gives off goes to the sky: a radiator let into its roof, as on the long ship's engine block
    box(b, 7.86, 8.64, .90, 2.18, G + .42, st.slate, bev=.04)
    for i in range(10):
        y = .99 + .122 * i
        box(b, 7.93, 8.57, y - .034, y + .034, G + .45, st.tube, bev=.012)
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
    x, y = at[by_stage(0, 1, 5, 0)]
    crane(b, st, *((8.95, 9.4) if STAGE < 3 else (9.6, 5.6)), (x + .36, y + .12), 1.8, 1.35, (.18, .13, st.white, .3))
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
    digger(b, st, 3.70, 8.14, (4.02, 8.48, .95), np.array([4.38, 8.80]))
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
        crane(b, st, x - .75, head + .9, (x, head + .05), 1.25, .55, (.33, .055, copper, 0.))
    truck(b, st, 5.0, 4.02, .02, load='c48f3c')
    step(1)
    truck(b, st, 7.2, 4.02, .02)
    return b


def catcher(st):
    """A vast net, seen a little from the front, with ore from the Moon flying into it. Its
    neck feeds the works, where a carrier loads; a mast holds the power wings and the silos.
    All that lies on the net's axis is turned to us as the net is; the mast and the silos stand
    upright in the plane of the axis, so the turn does not show on them."""
    b = canvas()
    yc, u0, u1, r0, r1 = 6.0, 1.42, 6.95, 4.85, .52
    hoops = 2.95, 4.45, 5.75
    slant = .17                                  # how far the mouth is turned to us
    neck = 6.70                                  # where the net ends, on the lip of the works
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
    n, us = 56, np.linspace(u0, neck, 35)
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
        ball(b, x, y, r, plates(st, st.white, r, su=(x,), nv=4, seed=87, pitch=.09), z)

    # the near side ends where the net turns away from us, a little short of a = +-pi / 2
    slope = np.gradient(rad(us), us)
    edge = np.arccos(np.clip(-slant * slope, 0, 1))

    woven = by_stage(9, 9, 3.6, 0)                                 # the net is made from the neck out

    def spar(b, a, c=1.):
        """A girder along the net from the ring to the works; at first only from the last hoop."""
        m = np.linspace(u0, neck, 41)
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

    lip, yn = .92, .05                                             # the mouth of the works: its radius and height

    def throat(b):
        """The way in, seen through the net: a lip, and the dark inside with the far wall catching some light."""
        step(1)

        def mat(q, z):
            wall = np.clip(-z / lip, 0, 1)[..., None] * np.clip((q / .80) ** 6, 0, 1)[..., None]
            a = np.array([.012, .015, .026], F) + st.slate * .8 * wall
            a[q > .80] = st.mid
            a[(q > .785) & (q < .815)] = st.dark
            return a.astype(F), 0 * a
        turned_end(b, neck - .04, yc, lip, mat, slant, yn)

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
            x = 6.74 - 1.5 * g.random() ** 1.6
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
    for draw in (far, throat, ore, near):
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

    # power wings on the mast: at half built the bare frames, then all the panels at once
    for x0, out, sg in ((6.98, 6.91, -1), (9.72, 11.76, 1)):
        step(2)
        for y in (9.20, 10.50):
            girder(b, st, [(out, y), (mx + sg * .19, y)], .09, .38, .12, .012)
        girder(b, st, [(out, 8.55), (out, 11.17)], .09, .38, .12, .012)
        step(3)
        lift(b, x0 - .1, x0 + 2.2, 8.4, 11.2, .30, lambda q: array(q, st, x0, 8.55, 7, 8, 16, 19))
    step(1)
    rev(b, 'y', can(11.10, 11.62, .24, .08), mx, plates(st, st.white, .24, su=(11.3,), nv=5, seed=89, pitch=.10), .15)
    rev(b, 'y', can(.42, .84, .24, .08), mx, plates(st, st.white, .24, su=(.6,), nv=5, seed=100, pitch=.10), .15)

    step(1, 3)
    # the works at the neck
    turned(b, [(neck - .04, lip), (6.77, lip), (6.80, .70), (7.20, .70)], yc, plates(st, st.mid, .8, nv=14, seed=91, pitch=.13), slant, yn)
    turned_end(b, 7.01, yc, .78, lambda q, z: (st.amber, 0.), slant, yn)
    turned(b, [(7.01, .78), (7.10, .78)], yc, plain(st.amber), slant, yn)
    wr, wz = 1.12, -.15
    decks = [('long', q, 7.72, 9.42, PITCH) for q in (-.60, -.44, .40, .56)]
    turned_end(b, 7.12, yc, wr - .24, lambda q, z: (st.mid, 0.), slant, wz)
    turned(b, can(7.12, 9.92, wr, .24), yc,
        decked(plates(st, st.white, wr, su=(7.40, 7.66, 9.02, 9.40), nv=12, seed=92, pitch=.13, bands=[(7.50, 7.56, st.cargo), (9.56, 9.62, st.cargo)],
                      patches=[(7.66, 9.02, -.32, .27, st.mid)]), st, decks, 93), slant, wz)
    step(3)
    leaned(b, yc, wr, slant, lambda q: hangar(q, st, 7.80, 8.88, yc - .37, yc + .33, wz + wr + .06, turn=.08))
    leaned(b, yc, wr, slant, lambda q: fittings(q, st, 'x', yc, wr, [('radiator', 9.09, 9.33, -.40, .34)], wz))
    for x in (7.85, 8.25, 8.65):
        ball(b, x, yc + 1.02, .15, plates(st, st.white, .15, su=(x,), nv=4, seed=96, pitch=.09), .0)
    step(2)
    rod(b, 9.05, yc + .9, 9.05, yc + 1.55, .030, .3, st.slate)
    dish(b, st, 8.62, yc + 1.62, .36, .40, st.white)
    rod(b, 9.05, yc + 1.5, 8.62, yc + 1.62, .030, .38, st.slate)

    step(4)
    # a carrier with its nose in the loading port, all but two of its holds full
    cx = 10.58                                                     # its holds start here
    turned(b, [(9.80, .11), (cx - .40, .11)], yc, plain(st.slate), slant, .10)
    box(b, cx - .05, cx + .05, yc - .30, yc + .30, .06, st.mid, tilt=(-1.2, 0))         # their end, that faces the works
    turned(b, [(cx - .46, .12), (cx - .30, .24), (cx - .04, .27), (cx + .02, .22)], yc,
           decked(plates(st, st.white, .27, su=(cx - .12,), nv=5, seed=98, pitch=.09), st, [('long', .10, cx - .33, cx - .01, PITCH)], 99, lit=1), slant, .08)
    box(b, cx + .04, cx + 1.18, yc - .30, yc + .30, .12, st.slate, bev=.03)
    for i in range(4):
        for j in range(2):
            xa, ya = cx + .08 + .27 * i, yc - .27 + .28 * j
            box(b, xa, xa + .25, ya, ya + .26, .20, st.white, bev=.02)
            v = win(b, xa + .03, xa + .22, ya + .03, ya + .23)
            heap = R.noise(v.X * 22, v.Y * 22, 97 + i)
            m = (v.X > xa + .03) & (v.X < xa + .22) & (v.Y > ya + .03) & (v.Y < ya + .23)
            if i < 3:
                ground(v, m, (.21 + .06 * heap).astype(F), rgb('8a8078') * (.5 + .7 * heap)[..., None])
            else:
                v.put(m, np.full_like(v.X, .205), (0 * v.X, 0 * v.X, np.ones_like(v.X)), st.dark)
    for sg in (-1, 1):
        turned(b, [(cx + 1.10, .05), (cx + 1.31, .11)], yc + sg * .16, plain(st.dark * 2.4, .3, .6), slant, .08)

    step(2)
    # silos along the foot of the mast
    for y in (1.62, 3.30):
        girder(b, st, [(7.35, y), (11.35, y)], .13, .10, .14, .014)
    for i, x in enumerate((7.62, 8.62, 10.08, 11.08)):
        step(*((3, 4), (2, 3), (2, 3), (3, 4))[i])
        rev(b, 'y', can(1.05, 3.95, .42, .30), x,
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
    for x, y, f in ((5.4, 9.6, 1), (4.3, 1.35, 1), (2.85, 6.2, 1)):
        tug(b, st, x, y, .6, f)
    step(1)
    for x, y, f in ((3.3, 11.62, 1), (10.9, 7.55, -1), (6.2, 2.2, 1), (6.1, 10.7, -1), (10.75, 4.85, -1)):
        tug(b, st, x, y, .5, f)
    return b


def materials(st):
    """The smelter: a tower, the works drum, a tank farm, and the melting hall eating a rock."""
    b = canvas()
    tx, tr, tz = 9.35, 1.42, -.55
    step(3)
    for side, y in (('U', 11.5), ('D', .5)):
        port(b, st, tx, y, side)
    step(1, 3)
    decks = 1.42, 1.70, 3.16, 3.44, 8.02, 8.30, 9.98, 10.26
    rev(b, 'y', can(.30, 11.70, tr, .22), tx,
        decked(plates(st, st.white, tr, su=(1.2, 1.95, 2.9, 3.7, 7.8, 8.5, 9.1, 9.8, 10.45, 11.2), nv=12, seed=100, pitch=.13,
                      bands=[(1.02, 1.09, st.cargo), (10.60, 10.67, st.cargo)],
                      patches=[(1.95, 2.5, -1, 1, st.mid), (9.1, 9.8, -1, 1, st.mid), (0, 12, .62, .70, st.mid), (0, 12, -.70, -.62, st.mid)]), st,
               [storey(y, -.40, .40, tr) for y in decks], 101), tz)
    step(3)
    # a pump on the mains, a radiator and a lock on each of the grey courses
    fittings(b, st, 'y', tx, tr, [('radiator', 2.05, 2.41, -.10, .52), ('lock', 2.10, 2.36, -.51, -.25), ('valves', 2.10, 2.38, -1.12, -.78),
                                  ('radiator', 9.25, 9.65, -.62, .00), ('lock', 9.32, 9.58, .27, .53), ('valves', 9.30, 9.60, .82, 1.08)], tz)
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
               [storey(y, -.52, .52, dr) for y in (4.56, 4.84, 6.32, 6.60)], 105), dz)
    step(2)
    hangar(b, st, 8.62, 9.90, 5.20, 5.92, face(.65) + .14)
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
               [('long', p, 2.0, 6.8, PITCH) for p in (-.42, .40)], 107), .1)
    step(3)
    fittings(b, st, 'x', 5.35, .56, [('radiator', 3.70, 4.20, -.17, .17), ('lock', 5.69, 5.93, -.12, .12)], .1)
    rod(b, 1.2, 5.35, 1.85, 5.35, .05, .3, st.slate)
    dish(b, st, 1.10, 5.35, .46, .25, st.white)
    # the tank farm: three great tanks with walkways, and small ones at their feet
    for i, x in enumerate((2.45, 3.85, 5.25)):
        step(*((3, 4), (2, 4), (2, 3))[i])
        rev(b, 'y', can(6.45, 10.55, .56, .40), x,
            plates(st, st.white, .56, su=np.arange(6.9, 10.4, .52), nv=7, seed=110 + i, pitch=.13, bands=[(9.38, 9.52, st.resource)]))
        step(4 - (i == 2))
        for y in np.arange(7.15, 10.3, .52):
            rev(b, 'y', [(y, .575), (y + .035, .575)], x, plain(st.grey))
        for k in (-.035, .035):                                    # a ladder up each, on the sunny side: it throws no shadow
            rod(b, x - .22 + k, 6.9, x - .22 + k, 10.12, .008, np.sqrt(.56 ** 2 - (k - .22) ** 2) + .008, st.slate)
        rev(b, 'y', [(5.85, .13), (6.55, .20)], x, plain(st.slate))
        rev(b, 'y', [(10.45, .08), (10.85, .08)], x, plain(st.slate))
        lamp(b, st, x, 10.52, .30, .028)
    step(2)
    # the walkways go round each tank close to its wall, and from tank to tank and to the tower at the level of its axis
    for y in (7.62, 9.02):
        girder(b, st, [(2.45 if STAGE > 2 else 3.85, y), (8.00, y)], .13, .02, .13, .014)
        for i, x in enumerate((2.45, 3.85, 5.25)):
            step(3 if i == 0 else 2)
            rev(b, 'y', [(y - .070, .590), (y + .070, .590)], x, plain(st.slate))
            for e in (-.065, .065):
                rev(b, 'y', [(y + e - .012, .606), (y + e + .012, .606)], x, plain(st.white))
            for q in (-.30, .30):
                lamp(b, st, x + q, y, np.sqrt(.59 ** 2 - q * q) + .02, .020)
        step(2)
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
    for x in np.arange(x0 + .25, x1, .50):                         # work lamps, not windows: the frame is a girder
        for y in (y0 - .01, y1 + .01):
            lamp(b, st, x, y, .47, .024, st.amber)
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
    for x, y, f in ((5.2, 3.2, 1), (3.4, 10.2, 1), (2.6, 6.7, 1)):
        if STAGE == 1:
            tug(b, st, x, y, .8, f)
    step(1)
    for x, y, f in ((.75, 7.35, 1), (1.5, 1.05, 1), (.9, 9.9, 1)):
        tug(b, st, x, y, .8, f)
    return b


def fabrication(st):
    """The works: a sphere some 110 m across, hung from its supply neck, its halls behind great doors."""
    b = canvas()
    cx, cy, r = 6.2, 5.35, 4.35
    step(3)
    port(b, st, cx, 11.5, 'U')
    step(1, 2, down=True)
    rev(b, 'y', can(9.0, 11.62, 1.35, .15), cx,
        plates(st, st.white, 1.35, su=(10.2, 10.6), nv=15, seed=120, bands=[(11.02, 11.12, st.cargo)],
               patches=[(9, 12, v - .010, v + .010, st.slate) for v in (-.66, -.22, .22, .66)] + [(9.6, 10.2, -.22, .22, st.mid)],
               wins=[(10.40, v, .045, .032) for v in np.arange(-.60, .61, .08)]))
    rev(b, 'y', [(9.32, 1.62), (9.58, 1.55)], cx, plain(st.slate))
    step(2)
    fittings(b, st, 'y', cx, 1.35, [('door', 9.66, 10.14, -.36, .36)])
    step(1, 4, down=True)
    # a few decks of windows; the hull lines are closer together than on a module
    decks = (6.38, -.62, .10), (6.10, -.62, .50), (8.95, -.45, .45), (4.40, -.66, .02), (2.90, -.50, .45)
    rows = [(y, v, .045, .032) for y, v0, v1 in decks for v in np.arange(v0, v1, .16 / (np.sqrt(r * r - (y - cy) ** 2) * np.pi / 2))
            if R.hash2(np.float32(round(v * 1000)), np.float32(round(y * 100)), 7) > .16]
    ball(b, cx, cy, r, plates(st, st.white, r, su=(1.75, 2.4, 3.2, 3.9, 4.7, 5.9, 6.6, 7.4, 8.2, 8.8), nv=26, seed=121, wins=rows,
                              bands=[(5.26, 5.44, st.fabrication)],
                              patches=[(0, 1.75, -1, 1, st.slate), (6.6, 8.2, -1, 1, st.mid), (2.4, 3.9, -1, 1, st.mid)]), -.5, axis='y')
    if STAGE == 1:                                                 # the frames grow down from the neck, round the core
        lon = np.arcsin(np.clip((b.X - cx) / np.sqrt(np.maximum(r * r - (b.Y - cy) ** 2, 1e-4)), -1, 1))
        i = np.floor(lon / np.pi * 50)
        low = cy + .55 - .27 * np.floor(4 * R.noise(i * .45, 0 * i, 904) + 1.2 * R.hash2(i, 0 * i, 905))
        b.z[(b.Y < low) & (np.hypot(b.X - cx, b.Y - cy) < r + .02)] = R.EMPTY
        step(1, 3)
        rev(b, 'y', can(1.7, 8.9, .62, .15), cx, plates(st, st.white, .62, su=np.arange(2.4, 8.8, .8), nv=8, seed=906), -3.)
        # the first decks, seen from the side as all the rest is: they run through the core and are braced to it
        for y, out in ((2.35, 1.30), (3.35, 2.00), (4.35, 2.70)):
            girder(b, st, [(cx - out, y), (cx + out, y)], .16, -3., .20, .018)
            rev(b, 'y', [(y - .13, .68), (y + .13, .68)], cx, plain(st.mid), -3.)
            for sg in (-1, 1):
                rod(b, cx + sg * .60, y - .62, cx + sg * out * .72, y - .08, .022, -3., st.white)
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
        """The great hangar: two doors slid half open, and two craft held in the bay behind them."""
        x0, x1, y0, y1 = 2.62, 5.02, 6.84, 8.66
        hangar(b.root, st, x0, x1, y0, y1, 0., ((.5, .72, -1), (.5, .28, 1)))
        w = .56                                                                # what is still shut on each side
        teeth = np.linspace(y0, y1, 8)
        for sg, xa, xb in ((1, x0, x0 + w), (-1, x1 - w, x1)):                 # hull plates on a stiff frame, like the hull round them
            edge = xb if sg > 0 else xa
            v = win(b.root, xa, xb, y0, y1)
            box(b, xa, xb, y0, y1, .02, M.tiles(v, st.mid, .28, .74, 150), bev=.02, gloss=.4)
            for y in np.linspace(y0, y1, 5)[1:-1]:                             # stiffeners
                box(b, xa, xb, y - .035, y + .035, .06, st.white, bev=.02)
            box(b, *sorted((edge, edge - sg * .13)), y0, y1, .07, st.white, bev=.02)
            for i in range(7):                                                 # the edges lock into each other like teeth
                if i % 2 == (sg > 0):
                    box(b, *sorted((edge - sg * .02, edge + sg * .10)), teeth[i] + .02, teeth[i + 1] - .02, .06, st.amber, bev=.02)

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
    for sg, n, seed in ((1, 4, 14), (-1, 3, 15)):                  # the stores stand on two booms from the neck
        girder(b, st, [(cx + sg * 1.30, 10.02), (cx + sg * 4.55, 10.02)], .16, .1, .20, .020)
        rod(b, cx + sg * 1.30, 9.72, cx + sg * 2.60, 9.95, .022, .1, st.white)
        stores(b, st, cx + 3.35 if sg > 0 else cx - 4.45, 10.115, .1, 5, n, seed)
    for x, y, f in ((1.9, 8.6, 1), (1.1, 2.9, 1), (10.4, 1.1, -1)):
        tug(b, st, x, y, .3, f)
    step(1)
    tug(b, st, 11.1, 3.35, .3, -1)
    step(3)
    rev(b, 'x', [(1.15, .07), (2.15, .16)], cy, plain(st.slate))
    dish(b, st, 1.12, cy, .66, .05, st.white)
    return b


def colony(st):
    """The wheel: a rim some 400 m round with farms and parks behind a glass wall, four spokes and the still hub."""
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
    # decks of windows all the way round
    for k, vv in enumerate((.10, .31)):
        t = ang * 288
        on = R.hash2(np.floor(t), np.full_like(t, k), 136) < .88
        on &= R.hash2(np.floor(t / 6), np.full_like(t, k), 137) < .66                       # by the block
        across, along = np.abs(v - vv) * r * np.pi / 2, np.abs(t - np.floor(t) - .5) * round_ / 288
        a[on & (across < .056) & (along < .043)] = st.dark
        w = on & (across < .045) & (along < .032)
        a[w], em[w] = st.window * .5, st.window * st.glow
    # the rim is built from the ends of the four spokes: hull, frames, then nothing yet. p: how far a bay is from one
    p = np.abs((np.floor(ang * 64) + .5) / 16 - np.round((np.floor(ang * 64) + .5) / 16)) * 2
    there, plated = p < by_stage(.45, .80, 2, 2), p < by_stage(0, .42, .80, 2)
    # the gardens behind the glass wall. The ground is the inside of the outer rim: from here each floor is edge on,
    # and what grows on it points to the hub. By the spokes farms, three decks of beds; between them parks, one high hall
    glass = (v < 0) & (v > -.84)
    storeys, up = .25, R0 - .015 - q                               # a deck; the height over the lowest floor
    arc = ang * 2 * np.pi * R0
    farm, green = p < .5, p < by_stage(0, .15, .5, 2)              # planted from the spokes outwards too
    tier = np.floor(up / storeys)
    h1 = up - tier * storeys                                       # over the floor of its own deck
    leaf = np.clip(R.fbm(arc * 15, up * 15, 140) * 1.8 - .4, 0, 1)[..., None]
    soil = rgb('77664f') * (.6 + .7 * R.fbm(arc * 9, up * 9, 903))[..., None]
    # a farm: a slab, a bed, a crop of its own for each two bays of a deck, and lamps under the next slab
    kind = np.floor(R.hash2(np.floor(ang * 32), tier, 141) * 3.99).astype(int)
    crops = np.array([[rgb(k) for k in c] for c in (('4a7a34', '93b858'), ('2f6638', '5f9e58'), ('9c8038', 'd8c06a'), ('4a7a40', 'c07a4a'))], F)
    row = arc / .070
    f = (row - np.floor(row) - .5) * 2
    tall = np.array([.085, .135, .125, .105], F)[kind] * (.75 + .45 * R.hash2(np.floor(row), tier, 142)) * np.sqrt(1 - .75 * f * f)
    land = np.array([.040, .050, .046], F) * (.6 + 2.2 * h1 / storeys)[..., None]
    glow = land * .5
    crop = crops[kind, 0] * (1 - leaf) + crops[kind, 1] * leaf
    k = (h1 < .055 + tall) & green
    land[k], glow[k] = (crop * (.55 + 4 * np.clip(h1 - .05, 0, .11))[..., None])[k], (crop * .30)[k]
    k = h1 < .060
    land[k], glow[k] = soil[k], (soil * .12)[k]
    strip = (h1 > storeys - .020) & (h1 < storeys - .004)
    land[strip], glow[strip] = st.window * .5, st.window * .7
    slab = farm & (h1 < .026)
    # a park: grass, bushes, and two rows of trees under a lit roof
    sky = np.clip(up / .75, 0, 1)[..., None]
    hall = np.array([.052, .062, .058], F) * (.6 + 1.5 * sky)
    shine = hall * .5
    k = (up > 3 * storeys - .030) & (np.abs(arc / .165 - np.floor(arc / .165) - .5) < .36)
    hall[k], shine[k] = st.window * .5, st.window * .7
    wind = R.fbm(arc * 9, up * 9, 143) - .5
    for gap, dark, lo, hi, seed in ((.23, .55, .30, .46, 144), (.40, 1., .34, .54, 150)):
        for o in (-1, 0, 1):
            i = np.floor(arc / gap) + o
            rnd = lambda n: R.hash2(i, 0 * i, seed + n)
            x = arc - (i + .5 + .5 * (rnd(0) - .5)) * gap
            top = lo + (hi - lo) * rnd(1)
            w, t = .34 * top * (.8 + .5 * rnd(2)), .34 * top
            crown = np.hypot(x / w, (up - top) / t) + 1.1 * wind < 1
            trunk = (np.abs(x) < .011) & (up < top) & (up > .04)
            tone = rgb('2f5e34') * (1 - rnd(3))[..., None] + rgb('6f8f3e') * rnd(3)[..., None]
            tone = tone * (dark * (.55 + .8 * leaf[..., 0]) * (1 + .7 * (up - top) / t).clip(.4, 1.5))[..., None]
            for m, col in ((trunk, rgb('5c4634') * dark), (crown, tone)):
                m = m & green
                hall[m], shine[m] = (col * np.ones_like(hall))[m], (col * .28 * np.ones_like(hall))[m]
    bush = up < .055 + .075 * np.clip(R.fbm(arc * 3.5, 0 * arc, 145) * 2.6 - 1.0, 0, 1) * (.75 + leaf[..., 0] * .4)
    k = (bush | (up < .070)) & green
    lawn = rgb('5f8a3c') * (.6 + .7 * leaf)
    hall[k], shine[k] = lawn[k], (lawn * .28)[k]
    k = up < .050
    hall[k], shine[k] = soil[k], (soil * .12)[k]
    land[~farm], glow[~farm] = hall[~farm], shine[~farm]
    slab |= up < .026
    land[slab], glow[slab] = st.mid, 0
    ribs = near(256, .0045) | (~farm & (np.abs(h1) < .006))
    main = near(64, .013)
    a[glass] = land[glass]
    em[glass] = glow[glass] * bool(st.glow)
    a[glass & ribs] = (a * .55 + st.white * .30)[glass & ribs]
    a[glass & main], em[glass & main] = st.white * .9, 0
    a[((v > -.022) & (v < .012)) | ((v > -.87) & (v < -.83))] = st.slate
    clear = glass & ~main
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
            step(1, 2, down=sgn < 0)                                # plated from the hub outwards
            rev(b, axis, can(lo, hi, .215, .02), c,
                decked(plates(st, st.white, .215, su=np.arange(lo + .3, hi, .44), nv=4, seed=133, pitch=.10,
                              bands=[(mid - .03, mid + .03, st.cargo)], patches=[(mid - .9, mid + .9, -.12, .12, st.mid)]), st,
                       [('long', .40, lo + .3, hi - .35, PITCH)], 134), .10)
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
    ball(b, c, c, 1.08, plates(st, st.white, 1.08, su=(c - .75, c - .3, c + .3, c + .75), nv=12, seed=137, pitch=.11,
                               patches=[(c - .75, c + .75, -1, 1, st.mid)]))
    step(2)
    v = win(b, c - 1.1, c + 1.1, c - 1.1, c + 1.1)
    ex, ey = v.X - c, v.Y - c
    e, t = np.hypot(ex, ey), np.arctan2(ey, ex) / (2 * np.pi) + .5
    rr, m = .90, 48                                                # one deck of windows round the bay
    z = np.sqrt(np.maximum(1.08 ** 2 - e * e, 0)) + .006
    f = np.abs(t * m - np.floor(t * m) - .5) * 2 * np.pi * rr / m
    on = R.hash2(np.floor(t * m), np.zeros_like(t), 139) < .88
    v.put(on & (np.abs(e - rr) < .040) & (f < .032), z, (ex, ey, z), st.window * .5, 0., .4, st.window * st.glow)
    disc(b, c, c, .78, 1.00, st.white, bev=.05)
    disc(b, c, c, .72, 1.01, st.amber, bev=.02)
    disc(b, c, c, .69, 1.02, st.slate, bev=.03)
    hangar(b, st, c - .43, c + .43, c - .31, c + .31, 1.04)
    # traffic
    step(1, until=4)
    stores(b, st, 7.0, 8.3, .2, 5, 4, 16)
    stores(b, st, 3.9, 3.1, .2, 5, 3, 17)
    for a in (np.arange(4) + .5) * np.pi / 2:
        for s in (-1, 1):                                          # a crane at each end that grows
            o = a + s * by_stage(.44, .17, .10, 0) * np.pi / 2
            k = lambda q, w: (c + q * np.cos(o - s * w), c + q * np.sin(o - s * w))
            builder(b, st, [k(4.35, -.06), k(3.75, .02), k(3.95, .12), k(4.6, .14)], .55)
    for x, y, f in ((3.5, 7.7, 1), (8.3, 4.2, -1)):
        tug(b, st, x, y, .3, f)
    step(1)
    for x, y, f in ((7.8, 7.4, -1), (4.3, 4.35, 1), (11.3, 11.2, -1), (.85, 10.9, 1)):
        tug(b, st, x, y, .3, f)
    return b


SPAN = 1.3875                                                    # one of the four stages of the long ship's spine


def ship_load(b, st, x, y, i):
    """A run of five square containers for the spine of the long ship, 1.17 long. i: which of the four."""
    w = (SPAN - .22) / 5
    for j in range(5):
        h = (.30, .34, .27, .34, .30)[(j + 2 * i) % 5]
        xa = x + w * j
        box(b, xa + .015, xa + w - .015, y - h, y + h, .40, M.tiles(win(b, xa + .015, xa + w - .015, y - h, y + h), st.white if (i + j) % 3 else st.mid, .13, .72, 141 + i * 5 + j), bev=.05)
        box(b, xa + .05, xa + w - .05, y - .10, y + .10, .47, st.mid, bev=.03)


def ship_radiator(b, st, x, y, i):
    """A radiator of its spine."""
    xb, ya, yb = x + SPAN - .26, y - .12, y + .12
    box(b, x, xb, ya, yb, .16, M.tiles(win(b, x, xb, ya, yb), rgb('3f74bd'), .12, .70, 145 + i), bev=.02, metal=.15)


def ship_engine(b, st, x, y):
    """One of its three engines: a silver bell, open to the left, on a dark chamber."""
    def bell(u, v, r):                                           # bright along the top, and never as dark as the sky
        t = np.clip(1 - np.abs(v - .34) / .5, 0, 1)
        return (rgb('7f8a9e') + (rgb('e6eaf2') - rgb('7f8a9e')) * t[..., None]).astype(F), .12, .55, 0.

    rev(b, 'x', [(x + .18, .23), (x + .80, .10)], y, bell, .05)
    rev(b, 'x', [(x + .80, .10), (x + .86, .17), (x + 1.25, .17)], y, plain(st.slate, .2, .5), .05)
    for u in (.18, .34, .52):
        rr = .10 + (.80 - u) / .62 * .13
        rev(b, 'x', [(x + u, rr + .022), (x + u + .04, rr + .012)], y, plain(st.white), .05)


def long_ship(b, st, y=6.):
    """The Jupiter Explorer at this stage, with no cradle."""
    # the spine
    x0, x1 = 2.95, 8.75
    lattice(b, st, x0, y, x1, y, .34, .20, bay=.20)
    L = SPAN
    for i in range(4):
        a = x0 + .10 + L * i
        # each stage: a run of square containers between two amber collars, no two runs alike
        step(2 + i // 2)
        ship_load(b, st, a + .06, y, i)
        step(1)
        rev(b, 'x', [(a - .05, .36), (a + .05, .36)], y, plain(st.amber, 0, .5), .12)
        # a radiator each side
        step(3 + i // 2)
        for s in (-1, 1):
            ship_radiator(b, st, a + .12, y + s * .62, i)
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
        ship_engine(b, st, 0., y + s)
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


def explorer(st):
    """The long ship: engines, a thin spine of four stages, and the crew's quarters far ahead."""
    b = canvas()
    y = 6.0
    long_ship(b, st, y)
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
    for z0, parts in b.tall:
        raised(b, st, img, z0, parts)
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
