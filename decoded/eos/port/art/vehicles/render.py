#!/usr/bin/env python3
"""The vehicles of the Shuttles, Ranks and Probes pages, with the toolkit of the modules (../round3).

    python3 render.py OUTDIR [NAMES...]

OUTDIR/vehicles/orbiter.png  from above, nose left, its payload bay open: room for 2 tons
OUTDIR/vehicles/lifter.png   the heavy lifter without wings: 4 tons
OUTDIR/vehicles/stack.png    the orbiter and its boosters at launch, nose up; tank.png goes under it,
                             in grey, to be tinted in a player's colour; flame0 to 2 are their fire
OUTDIR/vehicles/probe.png    a deep space probe
OUTDIR/vehicles/relay.png    a relay satellite for the network games, its two umbrellas and the small
                             dish between them towards the Earth, which is below: 8 x 4.2 units
OUTDIR/vehicles/glider.png   the orbiter from its side on its wheels, nose left; 13.8 x 6.6 units,
                             the ground .11 above the lower edge
OUTDIR/vehicles.inc          where the bays are, for the program

Units: 1 = 64 px, as a cell of the station.
"""
import importlib.util
import os
import sys
from multiprocessing import Pool
from pathlib import Path

os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')
import numpy as np
from PIL import Image

_s = importlib.util.spec_from_file_location('round3', Path(__file__).resolve().parent.parent / 'round3/render.py')
M = importlib.util.module_from_spec(_s)
_s.loader.exec_module(M)
R, F, rgb, Buf = M.R, M.F, M.rgb, M.Buf
rev, ball, box, rod, can, plain, poly, disc, skin, tiles, kit, rail = M.rev, M.ball, M.box, M.rod, M.can, M.plain, M.poly, M.disc, M.skin, M.tiles, M.kit, M.rail

WIDE, HIGH, MID = 13.8, 8.8, 4.4
BAY = {'orbiter': (3.75, 10.65, .95), 'lifter': (1.75, 12.15, .95)}  # from, to, half as wide


def cut(b, mask, z, n, alb, metal=0., gloss=.3, em=0.):
    """As put(), but over what is there: a hole."""
    b.z[mask] = R.EMPTY + 2
    b.put(mask, z, n, alb, metal, gloss, em)


def bay(b, st, x0, x1, half, c, step):
    """The open hold: a trough with frames, stringers and a sill on both sides."""
    X, d = b.X, b.Y - c
    for s in (1, -1):  # the sills
        box(b, x0 - .10, x1 + .10, min(c + s * half, c + s * (half + .20)), max(c + s * half, c + s * (half + .20)), 1.22, tiles(b, st.mid, .23, .7, 71), bev=.03)
        for x in np.arange(x0 + .25, x1, step / 2):
            box(b, x, x + .10, *sorted((c + s * (half + .03), c + s * (half + .17))), 1.25, st.foil, bev=.02, metal=.3, gloss=.6)
    r = 1.18
    zz = 1.02 - np.sqrt(np.maximum(r * r - d * d, .02))
    n = (np.zeros_like(X), -d / r, np.sqrt(np.maximum(1 - (d / r) ** 2, .05)))
    a = np.broadcast_to(rgb('4b5468'), X.shape + (3,)).copy()
    a *= (1 + .16 * (R.hash2(np.floor(X / step * 2), np.floor((d + 2) / .27), 5) - .5))[..., None]
    a[np.abs(np.mod(d + .135, .27) - .135) < .010] *= .62
    q = np.abs(np.mod(X - x0 + step / 4, step / 2) - step / 4)
    frame = q < .055
    a[frame] = rgb('7d879b')
    a[(q >= .055) & (q < .075)] *= .5
    a[np.abs(d) < .045] = rgb('8f99ab')
    hole = (X > x0) & (X < x1) & (np.abs(d) < half)
    cut(b, hole, zz + frame * .05, n, a.astype(F), .10, .35)
    for x, w in ((x0, .16), (x1 - .16, .16)):  # the bulkheads, seen from above as a rim
        box(b, x, x + w, c - half, c + half, 1.16, st.tube, bev=.03)


def door(b, st, x0, x1, c, s, near, far, cells, inside, metal, gloss, pitch):
    """A door laid open: its inner side up, bent like the hull it closes."""
    X, d = b.X, (b.Y - c) * s
    t = (d - near) / (far - near)
    a = np.broadcast_to(np.asarray(inside, F), X.shape + (3,)).copy()
    w = (x1 - x0) / cells
    i = np.floor((X - x0) / w)
    a *= (1 + .10 * (R.hash2(i, np.zeros_like(i), 81) - .5))[..., None]
    a[np.abs(np.mod(X, pitch) - pitch / 2) < pitch * .10] *= .80
    joint = np.abs(np.mod(X - x0 + w / 2, w) - w / 2)
    a[(joint < .030) | (t < .05) | (t > .955)] = st.mid * .8
    a[joint < .012] = st.dark
    m = (X > x0) & (X < x1) & (t > 0) & (t < 1)
    b.put(m, .62 + .34 * t * t, (np.zeros_like(X), -s * (.10 + .62 * t), np.ones_like(X)), a.astype(F), metal, gloss)
    for x in np.arange(x0 + w / 2, x1, w):  # hinges
        box(b, x - .10, x + .10, *sorted((c + s * (near - .10), c + s * (near + .07))), .98, st.slate, bev=.02)


def bell(b, st, x, c, r, z, long=.7):
    """An engine at the tail, seen from the side: the nozzle opens to the right."""
    rev(b, 'x', [(x - .25, r * .42), (x, r * .46), (x + long * .35, r * .72), (x + long, r)], c, plain(st.dark * 2.2, .35, .6), z)
    for k in (.45, .72, .96):
        q = r * (.46 + .54 * min(1, k * 1.05))
        rev(b, 'x', [(x + long * k - .018, q + .012), (x + long * k + .018, q + .018)], c, plain(st.slate, .3, .6), z)


def orbiter(st, open_=True):
    b, c = Buf(WIDE, HIGH, st.S), MID
    white = st.white * 1.04
    for s in (1, -1):
        P = lambda *q: [(x, c + s * y) for x, y in q]
        poly(b, P((4.2, 1.0), (7.0, 1.74), (8.45, 2.30), (11.85, 4.22), (12.75, 4.22), (13.02, 1.0)), .12, tiles(b, white, .30, .86, 58), bev=.07)
        poly(b, P((12.14, 1.34), (12.14, 2.62), (12.86, 2.62), (12.96, 1.34)), .14, tiles(b, st.mid, .30, .8, 59), bev=.04)
        poly(b, P((12.14, 2.68), (12.14, 4.16), (12.70, 4.16), (12.85, 2.68)), .14, tiles(b, st.mid, .30, .8, 60), bev=.04)
        edge = (4.2, 1.0), (7.0, 1.74), (8.45, 2.30), (11.85, 4.22)
        poly(b, P(*edge, (12.02, 4.08), (8.52, 2.10), (7.06, 1.58), (4.5, 1.0)), .14, st.dark * 1.5, bev=.03)
        for i in range(9):  # the pieces of the leading edge
            x = 8.55 + i * .37
            y = 2.30 + (x - 8.45) * (4.22 - 2.30) / (11.85 - 8.45)
            rod(b, x, c + s * (y - .01), x + .11, c + s * (y - .20), .014, .15, st.slate)
    prof = [(.16, .02), (.20, .16), (.32, .34), (.62, .62), (1.05, .84), (1.60, 1.02), (2.30, 1.15), (3.10, 1.22), (12.55, 1.22), (12.95, 1.10)]
    rev(b, 'x', prof, c, skin(st, white, seed=53, nv=6, su=(1.30, 3.20, 3.62, 10.80, 11.60, 12.40),
                              patches=[(0, .60, -1, 1, st.dark * 1.3), (.60, .74, -1, 1, st.slate), (12.55, 13, -1, 1, st.slate)]), .10)
    # thrusters of the nose
    for y in (-.17, 0, .17):
        disc(b, 1.12, c + y, .055, 1.02, st.dark, bev=.02)
    for s in (1, -1):
        for x in (1.02, 1.18):
            disc(b, x, c + s * .46, .045, .92, st.dark, bev=.02)
    # flight deck: six panes round the front, two in the roof
    dx, d = b.X - 2.62, b.Y - c
    q, ang = np.hypot(dx, d), np.arctan2(d, -dx)
    k = (q > .50) & (q < .80) & (np.abs(ang) < 1.42)
    b.put((q > .44) & (q < .86) & (np.abs(ang) < 1.50), np.full_like(q, 1.33), (dx * .6, d * .6, np.full_like(q, 1.)), st.slate)
    pane = k & (np.abs(np.mod(ang, .47) - .235) < .195)
    b.put(pane, np.full_like(q, 1.34), (dx, d, np.full_like(q, .5)), rgb('16365c'), .35, .95, rgb('16365c') * .15)
    for s in (1, -1):
        box(b, 2.78, 3.06, *sorted((c + s * .10, c + s * .42)), 1.35, st.slate, bev=.02)
        box(b, 2.82, 3.02, *sorted((c + s * .14, c + s * .38)), 1.36, rgb('16365c'), bev=.02, metal=.35, gloss=.95, em=rgb('ffe2a0') * .10)
    x0, x1, half = BAY['orbiter']
    if open_:
        for s in (1, -1):
            door(b, st, x0, x1, c, s, 1.27, 2.34, 4, st.tube * 1.12, .34, .8, .075)
        bay(b, st, x0, x1, half, c, 1.15)
        # the arm on its sill
        y = c + half + .10
        for a, e in ((4.20, 7.05), (7.05, 9.60)):
            rod(b, a, y, e, y, .055, 1.34, st.white)
            for u in (a + .5, (a + e) / 2, e - .5):
                box(b, u - .05, u + .05, y - .066, y + .066, 1.42, st.slate, bev=.01)
        for x in (4.15, 7.05, 9.55):
            ball(b, x, y, .115, plain(st.amber, 0, .5), 1.32)
        rev(b, 'x', [(9.6, .07), (9.95, .07), (10.0, .10), (10.15, .10)], y, plain(st.slate), 1.32)
    else:
        for x in np.arange(x0, x1 + .1, (x1 - x0) / 4):  # the seams of the closed doors
            rev(b, 'x', [(x - .022, 1.226), (x + .022, 1.226)], c, plain(st.grey), .10)
        box(b, x0, x1, c - .022, c + .022, 1.33, st.slate, bev=.004)
    # tail: pods, fin, engines, flap
    box(b, 12.9, 13.40, c - .92, c + .92, .10, tiles(b, st.slate, .3, .8, 77), bev=.04)
    for s in (1, -1):
        rev(b, 'x', [(10.75, .04), (10.95, .22), (11.35, .38), (11.95, .47), (12.90, .47), (13.12, .38)], c + s * .84,
            skin(st, white, seed=54, su=(11.4, 12.3), nv=4), .78)
        for i in range(3):
            disc(b, 12.55 + i * .13, c + s * 1.17, .040, 1.12, st.dark, bev=.02)
        bell(b, st, 13.05, c + s * .92, .19, .80, .42)
        bell(b, st, 13.00, c + s * .46, .36, .30, .72)
    bell(b, st, 12.98, c, .36, .92, .74)
    P = [(10.95, c - .012), (11.4, c - .055), (12.7, c - .085), (13.55, c - .03), (13.55, c + .03), (12.7, c + .085), (11.4, c + .055), (10.95, c + .012)]
    poly(b, P, 2.3, st.white, bev=.05)
    box(b, 12.80, 13.52, c - .040, c + .040, 2.31, st.slate, bev=.02)
    return b


def lifter(st):
    b, c = Buf(WIDE, HIGH, st.S), MID
    # wings of solar cells on their boom
    for s in (1, -1):
        rod(b, 12.62, c + s * 1.0, 12.62, c + s * 4.15, .055, .36, st.white)
        for y0, y1 in ((2.30, 3.22), (3.28, 4.20)):  # beyond the open doors
            for x0 in (11.66, 12.70):
                lo, hi = sorted((c + s * y0, c + s * y1))
                R.blanket(b, st, x0, x0 + .88, lo, hi, 5, 5, (.03 * s, .05 * s), z=.30)
    prof = [(.18, .02), (.24, .22), (.42, .50), (.72, .78), (1.08, 1.0), (1.42, 1.14), (1.70, 1.20), (12.30, 1.22), (12.38, 1.32), (13.02, 1.32), (13.10, 1.22)]
    rev(b, 'x', prof, c, skin(st, st.white, seed=63, nv=6, su=(1.10, 1.66, 12.36, 12.72), bands=[(1.20, 1.40, st.amber)],
                              patches=[(0, .60, -1, 1, st.slate), (12.36, 13.2, -1, 1, st.mid)]), .10)
    x0, x1, half = BAY['lifter']
    for s in (1, -1):
        door(b, st, x0, x1, c, s, 1.27, 2.16, 6, st.white * .92, .05, .35, .16)
    bay(b, st, x0, x1, half, c, 1.3)
    kit(b, st, 'x', c, 1.32, 12.45, 12.68, -.7, .7, 64, .6, .10)
    kit(b, st, 'x', c, 1.32, 12.76, 13.0, -.9, .9, 65, .5, .10)
    for s in (1, -1):
        bell(b, st, 13.02, c + s * .62, .44, .30, .74)
        disc(b, .95, c + s * .30, .050, 1.02, st.dark, bev=.02)
    bell(b, st, 13.02, c, .40, .95, .72)
    M.dish(b, st, .80, c + 1.45, .34, .35, st.white)
    rod(b, 1.02, c + .95, .80, c + 1.45, .035, .34, st.grey)
    return b


def glider(st):
    """The orbiter as it lands: flat sides under a round back, black tiles below."""
    b, up = Buf(WIDE, 6.6, st.S), 1.25
    X, Y = b.X, b.Y
    tops = [(.16, .62), (.30, .98), (.62, 1.32), (1.2, 1.63), (1.9, 1.84), (2.28, 1.95), (2.78, 2.42), (3.15, 2.62), (3.75, 2.68), (10.9, 2.68), (12.4, 2.58), (13.05, 2.30)]
    feet = [(.16, .56), (.30, .34), (.62, .16), (1.2, .05), (2.0, 0), (11.6, 0), (12.6, .10), (13.05, .34)]
    at = lambda line, x: np.interp(x, *zip(*line)).astype(F)
    def smooth(line, x): return sum(at(line, x + k) for k in (-.12, -.06, 0, .06, .12)) / 5
    t, f = smooth(tops, X) + up, smooth(feet, X) + up
    c, r = (t + f) / 2, np.maximum((t - f) / 2, 1e-4)
    d = np.clip((Y - c) / r, -1, 1)
    slope = np.where(d > 0, (smooth(tops, X + .02) - smooth(tops, X - .02)), -(smooth(feet, X + .02) - smooth(feet, X - .02))) / .04
    n = (-slope * np.abs(d) ** 1.5, np.sign(d) * np.abs(d) ** 2.4, np.sqrt(np.maximum(1 - np.abs(d) ** 3.4, .02)))
    a = np.broadcast_to(st.white * 1.02, X.shape + (3,)).copy()
    a *= (1 + .10 * (R.hash2(np.floor(X / .60), np.floor(Y / .42), 7) - .5) + .08 * (R.hash2(np.floor(X / .115), np.floor(Y / .115), 9) - .5))[..., None]
    a[(np.abs(np.mod(X, .115) - .0575) > .0535) | (np.abs(np.mod(Y, .115) - .0575) > .0535)] *= .90
    blanket = (X > 3.8) & (X < 10.6) & (Y > up + .55) & (Y < up + 1.72)
    a[blanket] *= np.array([.95, .955, .97], F)
    for x in (3.72, 5.45, 7.18, 8.91, 10.64):  # the doors of the bay
        a[(np.abs(X - x) < .018) & (Y > up + 1.74)] *= .42
    a[(np.abs(Y - up - 1.74) < .016) & (X > 3.72) & (X < 10.64)] *= .42
    black = Y < up + np.interp(X, [.2, .9, 2.2, 3.6, 13], [.86, .62, .46, .36, .34])
    a[black] = st.dark * 1.15
    a[black & ((np.abs(np.mod(X, .115) - .0575) > .052) | (np.abs(np.mod(Y, .115) - .0575) > .052))] *= .72
    a[X < .46] = st.slate * .62
    # round the windows, and the thrusters of the nose
    a[(X > 2.18) & (X < 2.92) & (Y > up + 1.84) & (Y < up + 2.34)] = st.dark * 1.3
    a[(np.abs(np.maximum(np.abs(X - 1.42) / .34, np.abs(Y - up - 1.42) / .17) - 1) < .05)] *= .6
    q = np.hypot(X - 3.12, Y - up - 1.28)
    a[np.abs(q - .22) < .020] *= .5
    b.put((X > .16) & (X < 13.05) & (np.abs(Y - c) < r), .4 + 1.0 * np.sqrt(np.maximum(1 - np.abs(d) ** 3.4, 0)), n, a.astype(F), .0, .42)
    for x in (1.24, 1.42, 1.60):
        disc(b, x, up + 1.42, .050, 1.6, st.dark, bev=.02)
    glass = dict(metal=.35, gloss=.95, em=rgb('16365c') * .15)
    poly(b, [(2.30, up + 1.92), (2.52, up + 1.92), (2.62, up + 2.24), (2.56, up + 2.24)], 1.62, rgb('16365c'), bev=.02, **glass)
    poly(b, [(2.60, up + 1.94), (2.84, up + 1.94), (2.86, up + 2.26), (2.70, up + 2.26)], 1.62, rgb('16365c'), bev=.02, **glass)
    # the fin, its rudder and the pod
    poly(b, [(10.45, up + 2.6), (11.0, up + 2.78), (12.70, up + 5.02), (13.50, up + 5.02), (13.44, up + 4.55), (12.98, up + 2.75), (12.95, up + 2.3)], .55, tiles(b, st.white, .30, .88, 61), bev=.06)
    rod(b, 11.05, up + 2.82, 12.68, up + 4.96, .035, .60, st.slate)
    rod(b, 12.42, up + 2.75, 13.00, up + 4.98, .012, .62, st.dark)
    for k in (.33, .66):
        rod(b, 12.42 + .58 * k, up + 2.75 + 2.23 * k, 12.98 + .44 * k, up + 2.75 + 2.2 * k, .010, .62, st.dark)
    rev(b, 'x', [(10.75, .04), (10.98, .22), (11.45, .38), (12.1, .47), (12.92, .47), (13.10, .38)], up + 2.36, skin(st, st.white * 1.04, seed=54, su=(11.5, 12.4), nv=4), 1.0)
    for i in range(3):
        disc(b, 12.60 + i * .13, up + 2.40, .042, 1.50, st.dark, bev=.02)
    bell(b, st, 13.08, up + 2.30, .19, 1.0, .40)
    bell(b, st, 13.00, up + 1.72, .35, .40, .72)
    bell(b, st, 13.00, up + .84, .35, .80, .72)
    # the wing from its edge, and the flap
    box(b, 12.98, 13.52, up + .08, up + .21, .9, tiles(b, st.slate, .2, .8, 5), bev=.03)
    poly(b, [(4.30, up + .16), (6.2, up + .25), (8.4, up + .31), (11.95, up + .25), (12.92, up + .16), (12.92, up - .02), (11.9, up - .08), (8.4, up - .10), (4.7, up + .02)], 1.75, tiles(b, st.white, .30, .86, 58), bev=.06)
    poly(b, [(4.30, up + .16), (4.7, up + .02), (8.4, up - .10), (11.9, up - .08), (12.92, up - .02), (12.92, up + .05), (11.9, up + .06), (8.4, up + .08)], 1.78, st.dark * 1.2, bev=.02)
    rod(b, 12.12, up - .02, 12.12, up + .24, .012, 1.8, st.dark)
    # the wheels, with their doors
    for x, foot, big, lean, z in ((8.75, 8.95, .31, .30, 1.2), (2.42, 2.30, .21, -.24, 1.0)):
        box(b, x - .42, x - .10, up - .46, up + .04, z - .4, st.white * .9, bev=.02)
        rod(b, x, up + .05, foot, .11 + big, .075, z, st.grey)
        rod(b, x + lean, up + .05, foot, .11 + big * 1.7, .035, z - .05, st.slate)
        disc(b, foot, .11 + big, big, z + .15, rgb('1b1d24'), 0, .3, bev=.07)
        disc(b, foot, .11 + big, big * .50, z + .20, st.mid, .2, .5, bev=.03)
        disc(b, foot, .11 + big, big * .16, z + .24, st.dark, bev=.01)
    return b


def stack_parts(st):
    """The launch, nose up, 9 x 21.4 units: the tank alone, and what is in front of it."""
    W, H, c = 9., 21.4, 4.5
    tank = Buf(W, H, st.S)
    grey = np.array([.78, .78, .78], F)
    rev(tank, 'y', [(3.2, .7), (3.5, 1.30), (4.1, 1.54), (15.4, 1.54), (16.8, 1.36), (18.2, .95), (19.4, .45), (20.1, .18), (20.9, .05)], c,
        skin(st, grey, su=(4.2, 9.8, 10.9, 15.3), nv=0, seed=91))
    for y in np.arange(9.95, 10.9, .14):  # the ribs between the two tanks
        rev(tank, 'y', [(y - .02, 1.575), (y + .02, 1.575)], c, plain(grey * .8))
    b = Buf(W, H, st.S)
    for s in (1, -1):
        x = c + s * 2.30
        rev(b, 'y', [(.9, .92), (1.5, .80), (1.9, .69), (16.0, .69), (16.9, .46), (17.5, .22), (17.8, .05)], x,
            skin(st, st.white, su=(1.9, 5.2, 8.6, 12.0, 14.6), nv=0, seed=92, bands=[(14.85, 15.25, st.dark)], patches=[(0, 1.9, -1, 1, st.slate)]), -.2)
        for y in (4.3, 14.0):
            rod(b, c + s * 1.3, y, c + s * 1.9, y, .09, -.1, st.slate)
    # The orbiter rides on the tank, well above the boosters: its wings pass over them.
    o = orbiter(st, False).rotated(1)
    o.z[o.z > R.EMPTY + 1] += 1.05
    b.paste(o, c - o.W / 2, 2.0)
    return tank, b


def probe(st):
    b = Buf(5.2, 3.4, st.S)
    x, y = 1.95, 1.75
    # the booms, thin first
    rod(b, x + .3, y - .3, 5.0, .34, .016, .10, st.grey)
    for t in np.arange(.12, 1.0, .11):
        u, v = x + .3 + t * (5.0 - x - .3), y - .3 + t * (.34 - y + .3)
        rod(b, u - .04, v - .05, u + .04, v + .05, .012, .11, st.grey)
    box(b, 4.90, 5.08, .26, .44, .20, st.white, bev=.02)
    rod(b, x + .5, y + .1, 4.4, y + .42, .035, .14, st.white)
    for i in range(3):  # power from isotopes
        o = M.turned(b, 3.28 + i * .52, y + .30 + i * .056, .11)
        rev(o, 'x', can(0, .46, .20, .04), 0, skin(st, st.dark * 2.2, su=(.15, .30), metal=.3, gloss=.6), .16)
        for k in (.10, .23, .36):
            rev(o, 'x', [(k - .016, .235), (k + .016, .235)], 0, plain(st.slate, .2, .5), .16)
    rod(b, x - .5, y - .4, .56, .62, .035, .14, st.white)
    box(b, .30, .78, .40, .82, .30, M.tiles(b, st.foil, .12, .7, 5), bev=.04, metal=.4, gloss=.6)
    disc(b, .42, .52, .10, .36, st.dark, .4, .9, bev=.03)
    disc(b, .64, .64, .085, .38, st.slate, .4, .9, bev=.03)
    box(b, .70, .96, .74, .98, .32, st.white, bev=.03)
    # the body in gold foil, and the dish that looks home
    for a in np.arange(0, 2 * np.pi, np.pi / 5):
        rod(b, x + .62 * np.cos(a), y + .62 * np.sin(a), x + .62 * np.cos(a + np.pi / 5), y + .62 * np.sin(a + np.pi / 5), .20, .10, st.foil, .5)
    M.dish(b, st, x, y, 1.28, .40, st.white * 1.05)
    return b


def relay(st):
    b, c, m = Buf(8.0, 4.2, st.S), 4.0, 2.22
    # the wings of cells, on a boom that goes through both
    rod(b, .55, m, 7.45, m, .045, .06, st.white)
    for s in (1, -1):
        for i in range(4):
            x = c + s * (1.02 + i * .60)
            M.panel(b, st, min(x, x + s * 35 / 64), m - 29 / 64, 35, 58, (.05 * s, .06 * ((i % 2) * 2 - 1)))
        for d in (-.20, .20):  # the yoke
            rod(b, c + s * .62, m, c + s * 1.05, m + d, .022, .10, st.grey)
        box(b, *sorted((c + s * 3.42, c + s * 3.52)), m - .50, m + .50, .10, st.white, bev=.02)
    # the booms of the two umbrellas, and the masts of the dishes
    for s in (1, -1):
        rod(b, c + s * .45, m - .30, c + s * 1.55, 1.02, .040, .16, st.white)
        rod(b, c + s * .60, m - .10, c + s * 1.55, 1.02, .022, .12, st.grey)
    rod(b, c, m, c, 1.10, .050, .20, st.white)
    rod(b, c, m, c, 3.48, .070, .20, st.white)
    # the bus: six sides in gold foil, with radiators and boxes on it
    hexagon = [(c - .74, m), (c - .44, m - .56), (c + .44, m - .56), (c + .74, m), (c + .44, m + .56), (c - .44, m + .56)]
    poly(b, hexagon, .42, tiles(b, st.foil * 1.05, .17, .62, 91), bev=.10, metal=.35, gloss=.65)
    for s in (1, -1):
        box(b, *sorted((c + s * .16, c + s * .46)), m - .34, m + .34, .50, tiles(b, st.white, .11, .75, 92), bev=.03)
    box(b, c - .11, c + .11, m - .44, m + .44, .52, st.slate, bev=.03)
    for y in (-.28, 0, .28):
        disc(b, c, m + y, .070, .56, st.window * .6, .1, .8, st.window * st.glow, bev=.02)
    # helices round the mast of the large dish
    for s in (1, -1):
        for i in range(2):
            x = c + s * (.36 + .22 * i)
            rod(b, x, m + .45 - .16 * i, x, m + .98 - .16 * i, .016, .20, st.grey)
            for k in range(6):
                y = m + .58 - .16 * i + k * .072
                rod(b, x - .055, y, x + .055, y + .022, .013, .22, st.foil, .4)
    # two umbrellas of mesh, the small dish between them, and the one that looks at the other satellites
    for s in (1, -1):
        M.dish(b, st, c + s * 1.62, .98, .90, .46, st.foil * 1.25 + .10)
        M.disc(b, c + s * 1.62, .98, .10, .66, st.white, bev=.03)
    M.dish(b, st, c, .92, .44, .50, st.white * 1.05)
    M.dish(b, st, c, 3.48, .60, .56, st.white * 1.05)
    return b


def flame(S, seed):
    """The fire under the stack, 9 x 12 units. Its upper end lies behind the stack, 2.8 units from below."""
    W, H = 9., 12.
    y, x = np.mgrid[0:round(H * S), 0:round(W * S)].astype(F)
    x, y = (x + .5) / S - W / 2, (y + .5) / S
    rgbs, alpha = np.zeros(x.shape + (3,), F), np.zeros(x.shape, F)
    n = R.fbm(x * 1.6 + 40 + seed * 7, y * .75 + seed * 3, seed, 5) - .5
    def plume(cx, top, half, long, spread, core, mid, edge, strength):
        nonlocal rgbs, alpha
        t = (y - top) / long
        w = half * (1 + spread * np.clip(t, 0, 1) ** .8)
        d = np.abs(x - cx + n * .35 * np.clip(t * 3, 0, 1)) / np.maximum(w, 1e-3)
        body = np.clip(1 - d ** 2.2, 0, 1) * (t > 0) * np.clip(1.02 - t - .55 * n * np.clip(t * 2, 0, 1), 0, 1) ** .9
        heat = np.clip(body * 1.25 - .25 * t, 0, 1)
        c = np.where(heat[..., None] > .55, mid + (core - mid) * ((heat[..., None] - .55) / .45), edge + (mid - edge) * (heat[..., None] / .55))
        a = np.clip(body * 1.9, 0, 1) * strength
        rgbs = rgbs * (1 - a[..., None]) + c * a[..., None]
        alpha = alpha * (1 - a) + a
    one = lambda h: np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)], F)
    for s in (-1, 1):
        plume(s * 2.30, 1.75, .66, 9.8, 1.5, one('fffbe6'), one('ffc24a'), one('f0561a'), 1.)
    for cx in (-.5, .5, 0):
        plume(cx, .35, .30, 5.4, .5, one('ffffff'), one('9fd0ff'), one('4a78f0'), .8)
    return np.concatenate([rgbs / np.maximum(alpha, 1e-3)[..., None], alpha[..., None]], -1)


def save(img, path):
    Image.fromarray((np.clip(img, 0, 1) * 255 + .5).astype(np.uint8), 'RGBA').save(path, optimize=True)


def job(a):
    name, out = a
    if name in ('orbiter', 'lifter'):
        st = M.style('on', 256)
        img, cov = M.lit({'orbiter': orbiter, 'lifter': lifter}[name](st), st)
        save(M.scale(img, cov, 256, 128), out / f'{name}.png')
    elif name == 'stack':
        st = M.style('on', 96)
        for file, b in zip(('tank', 'stack'), stack_parts(st)):
            img, cov = M.lit(b, st)
            save(M.scale(img, cov, 96, 32), out / f'{file}.png')
    elif name == 'flame':
        for i in range(3):
            save(flame(24, i), out / f'flame{i}.png')
    elif name == 'glider':
        st = M.style('on', 192)
        img, cov = M.lit(glider(st), st)
        save(M.scale(img, cov, 192, 64), out / 'glider.png')
    elif name == 'probe':
        st = M.style('on', 256)
        img, cov = M.lit(probe(st), st)
        save(M.scale(img, cov, 256, 96), out / 'probe.png')
    elif name == 'relay':
        st = M.style('on', 256)
        img, cov = M.lit(relay(st), st)
        save(M.scale(img, cov, 256, 96), out / 'relay.png')
    print(name, flush=True)


if __name__ == '__main__':
    out = Path(sys.argv[1]).resolve()
    (out / 'vehicles').mkdir(parents=True, exist_ok=True)
    names = sys.argv[2:] or ['orbiter', 'lifter', 'stack', 'flame', 'probe', 'glider', 'relay']
    with Pool(min(6, len(names))) as pool:
        pool.map(job, [(n, out / 'vehicles') for n in names], 1)
    with open(out / 'vehicles.inc', 'w') as f:
        f.write('// Written by art/vehicles/render.py: the bays, in parts of the picture: from, to, upper and lower end\n')
        for name, (x0, x1, half) in BAY.items():
            f.write(f'{{{(x0 + .16) / WIDE:.5f}f, {(x1 - .16) / WIDE:.5f}f, {(MID - half) / HIGH:.5f}f, {(MID + half) / HIGH:.5f}f}}, // {name}\n')
