#!/usr/bin/env python3
"""The patches of the seven missions, as sewn ones: every part is filled with threads that catch
the light by the way they run, and the rim is wound round with thread.

    python3 patches.py OUTDIR [NUMBERS...]      needs numpy and Pillow; writes OUTDIR/patches/N.png
"""
import math
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

SIZE = 384            # px of a patch
N = SIZE * 2          # drawn at twice that
S = N * 2             # its shapes at twice that again
F = np.float32
FONT = Path(__file__).resolve().parents[2] / 'frontend/skin/data/fonts/ChakraPetch-SemiBold.ttf'
LIGHT = (-.55, .83)   # where the light comes from, y up

yy, xx = np.mgrid[0:N, 0:N].astype(F)
X, Y = (xx + .5) / N * 2 - 1, 1 - (yy + .5) / N * 2


def rgb(h):
    return np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)], F)


def hash1(i, seed):
    v = np.sin(i * 127.1 + seed * 311.7) * 43758.5453
    return (v - np.floor(v)).astype(F)


def blur(a, r):
    im = Image.fromarray(np.clip(a * 65535 / 256, 0, 255).astype(np.uint8))
    return np.asarray(im.filter(ImageFilter.GaussianBlur(r)), F) / 255


class Shape:
    """A mask to draw into; units: the patch reaches from -1 to 1, y up."""

    def __init__(self):
        self.im = Image.new('L', (S, S), 0)
        self.d = ImageDraw.Draw(self.im)

    @staticmethod
    def at(p):
        return ((p[0] + 1) * S / 2, (1 - p[1]) * S / 2)

    def poly(self, *p, v=255):
        self.d.polygon([self.at(q) for q in p], fill=v)
        return self

    def disc(self, x, y, r, ry=None, v=255):
        ry = ry or r
        self.d.ellipse([*self.at((x - r, y + ry)), *self.at((x + r, y - ry))], fill=v)
        return self

    def line(self, p, w, v=255):
        q = [self.at(a) for a in p]
        k = w * S / 2
        self.d.line(q, fill=v, width=max(1, round(k)), joint='curve')
        for x, y in (q[0], q[-1]):
            self.d.ellipse([x - k / 2, y - k / 2, x + k / 2, y + k / 2], fill=v)
        return self

    def star(self, x, y, r, thin=.30, v=255):
        self.poly(*[(x + (r if i % 2 == 0 else r * thin) * math.sin(math.pi * i / 4), y + (r if i % 2 == 0 else r * thin) * math.cos(math.pi * i / 4)) for i in range(8)], v=v)
        return self

    def word(self, text, size, radius=None, middle=(0, 0), top=False, spread=1.06, bend=1.):
        """Letters `size` high: on a line round `middle`, or on a circle, upright at its foot (or its top)."""
        font = ImageFont.truetype(str(FONT), round(size / .70 * S / 2))
        wide = [font.getlength(c) * 2 / S * spread for c in text]
        at = -sum(wide) / 2
        for c, w in zip(text, wide):
            u = at + w / 2
            at += w
            box = round(size * S * 1.2)
            g = Image.new('L', (box, box), 0)
            ImageDraw.Draw(g).text((box / 2, box / 2 + size * S / 4), c, font=font, fill=255, anchor='ms')
            if radius is None:
                x, y, turn = middle[0] + u, middle[1], 0.
            else:
                a = u / radius * bend
                turn = -math.degrees(a) if top else math.degrees(a)
                x = middle[0] + radius * math.sin(a)
                y = middle[1] + (radius if top else -radius) * math.cos(a)
            g = g.rotate(turn, Image.BICUBIC)
            px, py = self.at((x, y))
            self.im.paste(255, (round(px - box / 2), round(py - box / 2)), g)
        return self

    def keep(self, other):
        """Only what lies inside another shape."""
        self.im = Image.fromarray((np.asarray(self.im, F) * np.asarray(other.im, F) / 255).astype(np.uint8))
        self.d = ImageDraw.Draw(self.im)
        return self

    def mask(self):
        return np.asarray(self.im.resize((N, N), Image.BOX), F) / 255


def circle(x=0., y=0., r=1., ry=None):
    return Shape().disc(x, y, r, ry)


def arc(cx, cy, r, a, b, ry=None, turn=0., n=80):
    ry = ry or r
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    q = []
    for i in range(n + 1):
        t = math.radians(a + (b - a) * i / n)
        u, v = r * math.cos(t), ry * math.sin(t)
        q.append((cx + u * c - v * s, cy + u * s + v * c))
    return q


class Patch:
    def __init__(self, outline, ground, rim, rim_width=.062):
        self.edge = outline            # a closed line of points
        self.cloth = Shape().poly(*outline).mask()
        weave = np.sin((xx + yy) * .9) * .5 + np.sin((xx - yy) * .45) * .25
        self.c = rgb(ground)[None, None] * (1 + .055 * weave)[..., None]
        self.rim, self.rim_width = rgb(rim), rim_width
        self.seed = 1

    def sew(self, shape, colour, angle=20., pitch=5.2, stitch=46., lift=1., shadow=.5, sheen=.20, fade=None):
        """Fills the shape with threads that run at `angle`. `fade`: a second colour and how much of it, 0..1."""
        self.seed += 1
        m = shape.mask() if isinstance(shape, Shape) else shape
        if m.max() <= 0:
            return self
        a = math.radians(angle)
        along, across = xx * math.cos(a) - yy * math.sin(a), xx * math.sin(a) + yy * math.cos(a)
        i = np.floor(across / pitch)
        t = across / pitch - i - .5
        r1, r2 = hash1(i, self.seed), hash1(i, self.seed + .37)
        gap = 0.
        if stitch:
            u = along / stitch + r1 * 7
            gap = np.exp(-((u - np.floor(u) - .5) / .035) ** 2)
        # Threads that run across the light shine, those that run with it do not.
        turned = abs(math.sin(a) * LIGHT[1] + math.cos(a) * LIGHT[0])
        k = .80 + .30 * np.sqrt(np.clip(1 - (2 * t) ** 2, 0, 1)) - .10 * t + .09 * (r2 - .5) + sheen * (.55 - turned) - .14 * gap
        base = rgb(colour)[None, None]
        if fade is not None:
            other, part = fade
            base = base + (rgb(other)[None, None] - base) * np.clip(part, 0, 1)[..., None]
        # Raised a little: lighter at the edge to the light, darker at the other.
        soft = blur(m, 3.2)
        gy, gx = np.gradient(soft)
        k = k + lift * 2.6 * (gx * -LIGHT[0] + gy * LIGHT[1]) * (m > .02)
        fall = np.roll(blur(m, 3.0), (5, 3), (0, 1)) * shadow * (1 - m)
        self.c = self.c * (1 - fall)[..., None]
        self.c = self.c * (1 - m)[..., None] + base * k[..., None] * m[..., None]
        return self

    def stars(self, n, seed, inside, size=(.012, .03), colour='#ffffff'):
        rng = np.random.default_rng(seed)
        s = Shape()
        for _ in range(n):
            x, y = rng.uniform(-.95, .95, 2)
            r = size[0] + (size[1] - size[0]) * rng.random() ** 3
            s.star(x, y, r) if r > .02 else s.disc(x, y, r * .8)
        return self.sew(s.keep(inside), colour, 90, stitch=0, shadow=.3)

    def done(self):
        """Winds the rim and cuts the patch out. Returns RGBA, SIZE px."""
        q = np.array(self.edge, F)
        d = np.full((N, N), 9., F)      # the distance to the outline, and the way to its nearest point
        nx, ny = np.zeros((N, N), F), np.zeros((N, N), F)
        run = np.zeros((N, N), F)
        far = 0.
        for a, b in zip(q, np.roll(q, -1, 0)):
            e = b - a
            long = float(np.hypot(*e))
            if long < 1e-6:
                continue
            t = np.clip(((X - a[0]) * e[0] + (Y - a[1]) * e[1]) / long ** 2, 0, 1)
            ux, uy = X - a[0] - t * e[0], Y - a[1] - t * e[1]
            h = np.hypot(ux, uy)
            near = h < d
            d = np.where(near, h, d)
            nx, ny = np.where(near, ux, nx), np.where(near, uy, ny)
            run = np.where(near, far + t * long, run)
            far += long
        inside = self.cloth > .5
        w = self.rim_width
        s = np.where(inside, d, -d) / w      # 0 at the outer edge, 1 at the inner
        px = 2 / N
        cover = np.clip((s * w) / px + .5, 0, 1) * np.clip((w - s * w) / px + .5, 0, 1)
        turns = max(8, round(far / (5.6 * px)))
        u = run / far * turns + s * .9       # the thread leans a little
        i = np.floor(u)
        t = u - i - .5
        way = np.where(inside, 1., -1.) / np.maximum(d, 1e-5)
        inx, iny = nx * way, ny * way        # inwards
        bulge = 1 - 2 * np.clip(s, 0, 1)     # 1 at the outer edge
        tilt = -(inx * LIGHT[0] + iny * LIGHT[1]) * bulge
        k = .74 + .28 * np.sqrt(np.clip(1 - (2 * t) ** 2, 0, 1)) + .34 * tilt - .16 * np.abs(bulge) ** 3 + .09 * (hash1(np.mod(i, turns), 5) - .5)
        under = np.clip(np.exp(-np.clip(s - 1, 0, 9) * w / .022), 0, 1) * (s > 1) * .45
        c = self.c * (1 - under)[..., None]
        c = c * (1 - cover)[..., None] + (self.rim[None, None] * k[..., None]) * cover[..., None]
        alpha = np.clip((s * w) / px + .5, 0, 1)
        c = np.clip(c, 0, 1)
        small = lambda a: np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).resize((SIZE, SIZE), Image.BOX))
        rgba = np.dstack([small(c), small(alpha)])
        # Colour under the transparent part, so that filtering makes no dark edge.
        out = rgba[..., 3] < 8
        rgba[out, :3] = (self.rim * .8 * 255).astype(np.uint8)
        return Image.fromarray(rgba, 'RGBA')


# ------------------------------------------------------------ outlines
def rounded(corners, r, n=14):
    """A polygon with its corners rounded."""
    q = []
    m = len(corners)
    for i in range(m):
        a, b, c = np.array(corners[i - 1], float), np.array(corners[i], float), np.array(corners[(i + 1) % m], float)
        u, v = (a - b) / np.hypot(*(a - b)), (c - b) / np.hypot(*(c - b))
        half = math.acos(np.clip(u @ v, -1, 1)) / 2
        cut = min(r / math.tan(half), np.hypot(*(a - b)) * .49, np.hypot(*(c - b)) * .49)
        real = cut * math.tan(half)
        mid = b + (u + v) / np.hypot(*(u + v)) * real / math.sin(half)
        p, e = b + u * cut - mid, b + v * cut - mid
        t0, t1 = math.atan2(p[1], p[0]), math.atan2(e[1], e[0])
        t1 = t0 + (t1 - t0 + math.pi) % (2 * math.pi) - math.pi
        q += [tuple(mid + real * np.array([math.cos(t0 + (t1 - t0) * k / n), math.sin(t0 + (t1 - t0) * k / n)])) for k in range(n + 1)]
    return q


def ring(r=.975, ry=None):
    return arc(0, 0, r, 0, 360 * (1 - 1 / 120), ry, n=119)


def ball(p, x, y, r, dark, light, angle=20., sun=(-.6, .6), **more):
    """A globe, lighter towards the sun."""
    s = circle(x, y, r)
    part = np.clip(.5 + .62 * ((X - x) * sun[0] + (Y - y) * sun[1]) / r, 0, 1)
    p.sew(s, dark, angle, fade=(light, part), **more)
    return s


def limb(y, r, x=0.):
    """The edge of a world below."""
    return Shape().disc(x, y - r, r)


# ------------------------------------------------------------ the seven
def americas(x, y, r):
    """North and South America on a globe, coarse as thread is."""
    n = [(-.62, .62), (-.30, .80), (.10, .82), (.30, .66), (.12, .50), (.30, .36), (.10, .30), (-.02, .10), (-.10, .16), (-.22, .02), (-.02, -.10), (-.08, -.14), (-.32, .04), (-.40, .30), (-.66, .44)]
    s = [(.00, -.10), (.22, -.10), (.50, -.30), (.42, -.52), (.24, -.66), (.12, -.92), (.02, -.88), (.04, -.56), (-.10, -.30)]
    one = lambda q: [(x + u * r, y + v * r) for u, v in q]
    return Shape().poly(*one(n)).poly(*one(s))


def research():
    p = Patch(ring(), '#14265c', '#e2ae3a')
    all_ = circle(0, 0, .90)
    p.stars(26, 5, all_)
    cy = .13
    for turn, c in ((0, '#7fd0ff'), (60, '#ffffff'), (120, '#ffc648')):
        p.sew(Shape().line(arc(0, cy, .70, 0, 360, .245, turn), .042), c, turn + 90, stitch=0, shadow=.6)
    for turn, t in ((0, 200), (60, 25), (120, 330)):
        x, y = arc(0, cy, .70, t, t, .245, turn, 1)[0]
        p.sew(Shape().disc(x, y, .062), '#ff6a3d', 45, stitch=0, shadow=.7)
    e = ball(p, 0, cy, .235, '#16479c', '#49a8ee', 10, shadow=.7)
    p.sew(americas(0, cy, .235).keep(e), '#58b04b', 70, shadow=.2)
    p.sew(Shape().line(arc(-.02, cy - .02, .16, 200, 330, .06), .022).line(arc(.05, cy + .10, .11, 20, 170, .04), .020).keep(e), '#ffffff', 0, stitch=0, shadow=.2)
    p.sew(Shape().word('RESEARCH', .135, .775, bend=1.), '#ffe9a8', 90, stitch=0, shadow=.7)
    return p


def orbiter(x, y, s, turn=0.):
    """A shuttle from above, nose up, 1 long: the hull, the wings, the dark parts."""
    c, k = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    at = lambda q: [(x + (u * c - v * k) * s, y + (u * k + v * c) * s) for u, v in q]
    both = lambda q: q + [(-u, v) for u, v in reversed(q)]
    hull = both([(0, .50), (.045, .46), (.075, .38), (.085, .28), (.085, -.44), (.06, -.47)])
    wing = both([(.075, .12), (.13, -.06), (.34, -.33), (.34, -.41), (.085, -.43)])
    dark = [at(both([(0, .50), (.045, .46), (.052, .43)])), at(both([(.045, .345), (.06, .30)])), at([(-.012, -.18), (.012, -.18), (.020, -.46), (-.020, -.46)])]
    edge = [at([(.075, .12), (.13, -.06), (.34, -.33), (.34, -.36), (.115, -.10)]), at([(-.075, .12), (-.13, -.06), (-.34, -.33), (-.34, -.36), (-.115, -.10)])]
    return at(hull), at(wing), dark, edge


def dry_dock():
    out = rounded([(math.cos(math.radians(a)) * 1.075, math.sin(math.radians(a)) * 1.01) for a in range(30, 390, 60)][::-1], .20)
    p = Patch(out, '#1b1440', '#f07a2a')
    inner = Shape().poly(*out)
    p.stars(26, 8, inner)
    e = limb(-.27, 1.7).keep(inner)
    p.sew(e, '#1b57ad', 8, fade=('#59b6f2', np.clip((Y + .72) * 2.4, 0, 1)))
    p.sew(Shape().line(arc(0, -1.97, 1.70, 60, 120), .030).keep(inner), '#d9f3ff', 90, stitch=0)
    # The dock: two frames one behind the other, with struts between them.
    a, b, c, up = .47, .345, .11, .125
    far = [(-b, -b + c + up), (b, -b + c + up), (b, b + c - .02 + up), (-b, b + c - .02 + up)]
    near = [(-a, -a + up), (a, -a + up), (a, a + up), (-a, a + up)]
    s = Shape().line(far + far[:1], .040)
    for u, v in zip(far, near):
        s.line([u, v], .034)
    p.sew(s, '#8d97b4', 45, stitch=0, shadow=.6)
    s = Shape()
    for u, v in zip(near, near[1:] + near[:1]):
        s.line([u, v], .118)
    p.sew(s, '#f4f6fb', 45, stitch=0, shadow=.8)
    # The lattice in its beams.
    s = Shape()
    n, k, d = 8, .036, .012
    for i in range(n):
        t0, t1 = -a + .03 + (2 * a - .06) * i / n, -a + .03 + (2 * a - .06) * (i + 1) / n
        j = k if i % 2 else -k
        for y in (-a + up, a + up):
            s.poly((t0 + d, y - j - d * 0), (t0 + 2.6 * d, y - j), (t1 - d, y + j), (t1 - 2.6 * d, y + j))
        for x in (-a, a):
            s.poly((x - j, t0 + up + d), (x - j, t0 + up + 2.6 * d), (x + j, t1 + up - d), (x + j, t1 + up - 2.6 * d))
    p.sew(s, '#3d4867', 45, stitch=0, shadow=0, lift=0)
    for x, y in near:
        p.sew(Shape().poly((x - .085, y - .085), (x + .085, y - .085), (x + .085, y + .085), (x - .085, y + .085)), '#ffc648', 90, stitch=0, shadow=.6)
    hull, wing, dark, edge = orbiter(0, .135, .72)
    p.sew(Shape().poly(*wing), '#dfe5f0', 0, shadow=.75)
    s = Shape()
    for q in edge:
        s.poly(*q)
    p.sew(s, '#434a60', 0, stitch=0, shadow=.1)
    p.sew(Shape().poly(*hull), '#ffffff', 90, shadow=.6)
    s = Shape()
    for q in dark:
        s.poly(*q)
    p.sew(s, '#2d3346', 0, stitch=0, shadow=.1)
    for x in (-.56, .56):  # the arms that hold it
        s = Shape().line([(x * .78, .18), (x * .46, .125), (x * .155, .165)], .038)
        p.sew(s, '#f07a2a', 0, stitch=0, shadow=.6)
    p.sew(Shape().word('DRY DOCK', .118, middle=(0, -.635), spread=1.05), '#ffffff', 90, stitch=0, shadow=.7)
    return p


def shuttle():
    p = Patch(ring(.80, .975), '#0f1f55', '#ffffff')
    inner = Shape().poly(*ring(.80, .975))
    p.stars(30, 12, inner)
    # The sun of 1987: stripes that grow thinner towards the foot.
    sun = circle(0, .02, .60)
    s = Shape()
    y, band = .62, .20
    while y > -.62:
        s.poly((-1, y), (1, y), (1, y - band), (-1, y - band))
        y -= band + .038 + (.62 - y) * .012
        band *= .78
        if band < .02:
            break
    p.sew(s.keep(sun).keep(inner), '#ff4f7a', 0, fade=('#ffcf3d', np.clip((Y + .35) / .95, 0, 1)), shadow=.4)
    # The trail and its fire.
    x0 = .02
    trail = [(x0 - .10, -.20), (x0 + .10, -.20), (.18, -.55), (.40, -1.05), (-.42, -1.05), (-.18, -.55)]
    p.sew(Shape().poly(*trail).keep(inner), '#e9eef8', 90, shadow=.5, fade=('#a9b9dc', np.clip((-.45 - Y) * 1.7, 0, 1)))
    fire = Shape()
    for x, w, l in ((-.115, .045, .34), (.115, .045, .34), (0, .05, .26)):
        fire.poly((x0 + x - w, -.17), (x0 + x + w, -.17), (x0 + x, -.17 - l))
    p.sew(fire, '#ff7a22', 90, stitch=0, shadow=.3, fade=('#fff0a0', np.clip((Y + .42) * 4, 0, 1)))
    # Boosters beside the tank, the shuttle before it.
    both = lambda q: [(x0 + u, v) for u, v in q] + [(x0 - u, v) for u, v in reversed(q)]
    p.sew(Shape().poly(*both([(0, .70), (.040, .64), (.075, .52), (.075, -.10)])), '#e8752a', 90, shadow=.7)
    for k in (-1, 1):
        q = [(x0 + k * (.115 + u), v) for u, v in ((-.036, -.17), (-.036, .42), (0, .52), (.036, .42), (.036, -.17))]
        p.sew(Shape().poly(*q), '#ffffff', 90, shadow=.6)
        p.sew(Shape().poly(*[(x0 + k * (.115 + u), v) for u, v in ((-.036, .33), (-.036, .36), (.036, .36), (.036, .33))]), '#2d3346', 0, stitch=0, shadow=0)
    hull, wing, dark, edge = orbiter(x0, .11, .66)
    p.sew(Shape().poly(*wing), '#e3e8f2', 0, shadow=.75)
    s = Shape()
    for q in edge:
        s.poly(*q)
    p.sew(s, '#434a60', 0, stitch=0, shadow=.1)
    p.sew(Shape().poly(*hull), '#ffffff', 90, shadow=.6)
    s = Shape()
    for q in dark:
        s.poly(*q)
    p.sew(s, '#2d3346', 0, stitch=0, shadow=.1)
    # A ribbon with the name.
    q = [(x, -.60 - .10 * (x / .8) ** 2) for x in np.linspace(-.9, .9, 30)]
    band = lambda h: Shape().poly(*[(x, y + h) for x, y in q], *[(x, y - h) for x, y in reversed(q)]).keep(inner)
    p.sew(band(.135), '#ffffff', 0, stitch=0, shadow=.8)
    p.sew(band(.112), '#d5283f', 90, shadow=0, lift=.4)
    p.sew(Shape().word('SHUTTLE!', .128, 3.2, middle=(0, -.605 - 3.2), top=True, spread=1.05), '#ffffff', 90, stitch=0, shadow=.6)
    return p


def mars_rescue():
    p = Patch(ring(), '#0d1838', '#c9d2e4', .035)
    # A lifebuoy with the name on it, as ships have them, and Mars in it.
    p.stars(30, 3, circle(0, 0, .62))
    mars = ball(p, 0, 0, .50, '#8e2f16', '#ef7b3c', 12, shadow=.6)
    dark = Shape()
    for q in ([(-.42, .06), (-.20, .16), (.02, .08), (.18, .14), (.16, .02), (-.04, -.04), (-.20, .02), (-.36, -.02)],
              [(-.30, -.20), (-.06, -.26), (.14, -.18), (.34, -.24), (.24, -.34), (.00, -.36), (-.20, -.32)],
              [(.20, .28), (.36, .22), (.40, .14), (.26, .18)]):
        dark.poly(*q)
    p.sew(dark.keep(mars), '#6e2412', 12, shadow=.15)
    p.sew(circle(0, .47, .20, .07).keep(mars), '#ffffff', 0, stitch=0, shadow=.2)
    beat = [(-.62, -.02), (-.28, -.02), (-.21, .06), (-.14, -.02), (-.08, -.02), (-.02, .30), (.07, -.30), (.13, .05), (.17, -.02), (.62, -.02)]
    p.sew(Shape().line(beat, .080).keep(circle(0, 0, .63)), '#0d1838', 90, stitch=0, shadow=.0)
    p.sew(Shape().line(beat, .046).keep(circle(0, 0, .63)), '#9ff4ff', 0, stitch=0, shadow=.3)
    buoy = Shape().disc(0, 0, .955).disc(0, 0, .615, v=0)
    round_ = np.hypot(X, Y)
    part = np.clip(np.abs((round_ - .785) / .17), 0, 1) ** 2.2
    p.sew(buoy, '#fbfcff', 0, fade=('#aeb9d2', part), lift=1.6, shadow=.8)
    for a in (0, 180):
        q = arc(0, 0, .955, a - 34, a + 34) + arc(0, 0, .615, a + 34, a - 34)
        p.sew(Shape().poly(*q), '#f4571f', 90, fade=('#a02c08', part), shadow=.15)
    for a in (-34, 34, 146, 214):  # the rope is tied here
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        p.sew(Shape().line([(c * .60, s * .60), (c * .955, s * .955)], .040), '#e2ae3a', a + 90, stitch=0, shadow=.5)
    p.sew(Shape().word('MARS', .185, .785, top=True, spread=1.12), '#142a6a', 90, stitch=0, shadow=.3)
    p.sew(Shape().word('RESCUE', .180, .785, spread=1.10), '#142a6a', 90, stitch=0, shadow=.3)
    return p


def lunar_base():
    foot, wide = -.93, .90
    out = arc(0, .06, wide, 0, 180, n=60) + [(-wide, .06 - i * .1) for i in range(1, 8)]
    out += [(-wide + .16 * (1 - math.cos(t)), foot + .16 * (1 - math.sin(t))) for t in np.linspace(0, math.pi / 2, 12)]
    out += [(x, foot) for x in np.linspace(-wide + .2, wide - .2, 16)]
    out += [(wide - .16 * (1 - math.sin(t)), foot + .16 * (1 - math.cos(t))) for t in np.linspace(0, math.pi / 2, 12)]
    out += [(wide, .06 - i * .1) for i in range(7, 0, -1)]
    p = Patch(out, '#0a1030', '#8fb4e8')
    inner = Shape().poly(*out)
    p.stars(40, 21, inner)
    e = ball(p, -.30, .46, .275, '#123f92', '#56b4f4', 10, sun=(.75, .5), shadow=.6)
    p.sew(americas(-.30, .46, .275).keep(e), '#5aae4e', 70, shadow=.2)
    p.sew(Shape().line(arc(-.30, .40, .20, 190, 340, .06), .026).line(arc(-.26, .58, .13, 20, 160, .04), .024).line(arc(-.34, .28, .12, 200, 340, .03), .022).keep(e), '#ffffff', 0, stitch=0, shadow=.2)
    # Its night side.
    night = circle(-.30, .46, .275).mask() * np.clip(((X + .30) * -.83 + (Y - .46) * -.55) / .275 * 3.2 - .9, 0, 1)
    p.sew(night * .86, '#060a20', 10, shadow=0, lift=0)
    hills = Shape().poly((-1, -.30), (-.70, -.16), (-.52, -.24), (-.30, -.14), (-.05, -.25), (.30, -.20), (.55, -.08), (.76, -.20), (1, -.12), (1, -1), (-1, -1))
    p.sew(hills.keep(inner), '#7d8499', 14)
    ground = Shape().poly((-1, -.42), (-.6, -.36), (-.1, -.40), (.4, -.34), (1, -.42), (1, -1), (-1, -1))
    p.sew(ground.keep(inner), '#b9bdc9', 6)
    # The base: a great dome, two small ones and the tubes between them.
    p.sew(Shape().poly((-.62, -.40), (.70, -.40), (.70, -.33), (-.62, -.33)), '#eef1f8', 0, stitch=0)
    for x, r, c, l in ((.10, .315, '#d98b2b', '#ffd76a'), (-.46, .175, '#3a74c9', '#9ad4ff'), (.62, .155, '#3a74c9', '#9ad4ff')):
        dome = Shape().poly(*arc(x, -.42, r, 0, 180))
        part = np.clip(.5 + ((X - x) * -.6 + (Y + .42) * .7) / r * .7, 0, 1)
        p.sew(dome, c, 30, fade=(l, part), shadow=.7)
        s = Shape()
        for k in (.36, .74):  # its ribs
            s.line(arc(x, -.42, r * k, 0, 180, r), .013)
        s.line(arc(x, -.42, r, 0, 180), .022).line([(x - r * .86, -.42 + r * .5), (x + r * .86, -.42 + r * .5)], .013)
        p.sew(s, '#ffffff', 0, stitch=0, shadow=.2)
    p.sew(Shape().line([(.36, -.34), (.36, .12)], .022).line([(.29, .02), (.43, .02)], .016).line([(.31, -.08), (.41, -.08)], .016), '#eef1f8', 0, stitch=0)
    p.sew(circle(.36, .14, .030), '#ff4a3a', 0, stitch=0)
    s = Shape()
    for x, y, r in ((-.70, -.86, .07), (.72, -.84, .08), (-.30, -.485, .045), (.44, -.50, .05)):
        s.disc(x, y, r, r * .36)
    p.sew(s.keep(inner), '#8d93a5', 6, shadow=0, lift=-1)
    p.sew(Shape().word('LUNAR BASE', .150, middle=(0, -.675), spread=1.05), '#16224f', 90, stitch=0, shadow=.3)
    return p


def space_colony():
    p = Patch(ring(), '#2c1a63', '#36c0b4')
    inner = circle(0, 0, .92)
    # Rays behind, as of the sun at the left.
    s = Shape()
    for i in range(12):
        a = math.radians(i * 30 + 6)
        b = math.radians(i * 30 + 19)
        s.poly((-.30, .52), (-.30 + 3 * math.cos(a), .52 + 3 * math.sin(a)), (-.30 + 3 * math.cos(b), .52 + 3 * math.sin(b)))
    p.sew(s.keep(inner), '#3d2783', 24, shadow=.1)
    p.stars(26, 17, inner)
    ball(p, -.30, .56, .115, '#ffb52e', '#fff3b0', 20, shadow=.2)
    e = ball(p, .56, .42, .165, '#16479c', '#53b2f2', 10)
    p.sew(americas(.56, .42, .165).keep(e), '#58b04b', 70, shadow=.1)
    ball(p, .60, -.27, .085, '#7e8395', '#e3e6ee', 20)
    # The wheel in which ten thousand people live: its far half, the spokes and the hub, the near half.
    cx, cy, rx, ry, turn = .02, .02, .63, .27, 14.
    def tube(a, b):  # thicker where it is near
        q = Shape()
        for t in np.arange(a, b + .1, .5):
            x, y = arc(cx, cy, rx, t, t, ry, turn, 1)[0]
            r = .058 - .014 * math.sin(math.radians(t))
            q.disc(x, y, r)
        return q
    p.sew(tube(0, 180), '#9aa3bb', 60, stitch=0, shadow=.6)
    p.sew(Shape().line(arc(cx, cy - .012, rx - .012, 8, 172, ry - .02, turn), .030), '#2a7f86', 90, stitch=0, shadow=.1)
    s = Shape()
    for a in range(20, 380, 60):
        s.line([(cx, cy), arc(cx, cy, rx, a, a, ry, turn, 1)[0]], .036)
    p.sew(s, '#dfe4ef', 20, stitch=0, shadow=.6)
    c, k = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    up = lambda u, v: (cx + u * c - v * k, cy + u * k + v * c)
    p.sew(Shape().poly(up(-.055, -.15), up(.055, -.15), up(.055, .20), up(-.055, .20)), '#ffffff', 90, shadow=.7)
    p.sew(Shape().line([up(0, .20), up(0, .33)], .020), '#ffffff', 90, stitch=0)
    x, y = up(0, .36)
    p.sew(Shape().poly(*arc(x, y, .20, 0, 360, .052, turn)), '#ffc648', 30, fade=('#fff2bd', np.clip(.5 - (X - x) * 3, 0, 1)), shadow=.7)
    x, y = up(0, 0)
    p.sew(Shape().poly(*arc(x, y, .115, 0, 360, .058, turn)), '#c9cfde', 0, shadow=.6)
    part = np.clip(.5 - (X - cx) * .8 + (Y - cy) * .5, 0, 1)
    p.sew(tube(180, 360), '#aab3ca', 75, stitch=0, shadow=.85, fade=('#ffffff', part))
    windows = Shape()
    for i in range(23):
        a = 190 + i * 160 / 22
        q = arc(cx, cy, rx, a - 1.6, a + 1.6, ry, turn, 2)
        windows.line([(q[0][0], q[0][1] + .006), (q[-1][0], q[-1][1] + .006)], .040)
    p.sew(windows, '#ffcf4d', 0, stitch=0, shadow=.1)
    p.sew(Shape().word('SPACE COLONY', .122, .775, spread=1.05), '#a8fff2', 90, stitch=0, shadow=.7)
    return p


def search_life():
    # Three bowed sides, the point below.
    q = []
    r = 1.62
    for a in (90, 210, 330):
        cx, cy = .93 * math.cos(math.radians(a + 180)) * .72, .93 * math.sin(math.radians(a + 180)) * .72
        q.append((a, cx, cy))
    corners = [(-.98, .66), (.98, .66), (0, -1.10)]
    def bow(a, b, h, n=12):
        a, b = np.array(a), np.array(b)
        d = b - a
        m = np.array([-d[1], d[0]]) / np.hypot(*d)
        return [tuple(a + d * t + m * h * 4 * t * (1 - t)) for t in np.linspace(0, 1, n, endpoint=False)]
    line = bow(corners[0], corners[1], .20) + bow(corners[1], corners[2], .20) + bow(corners[2], corners[0], .20)
    out = rounded(line, .12, 6)
    top = max(y for _, y in out)
    out = [(x * .95, y - top + .975) for x, y in out]
    p = Patch(out, '#071a33', '#4cc46e')
    inner = Shape().poly(*out)
    p.stars(34, 33, inner)
    # Jupiter at the right.
    jx, jy, jr = .47, .12, .44
    j = circle(jx, jy, jr).keep(inner)
    p.sew(j, '#e7c999', 8)
    for y, h, c in ((.36, .07, '#b5703f'), (.17, .10, '#96502c'), (-.02, .06, '#c98a55'), (-.17, .10, '#8f4a2a'), (-.36, .08, '#a9775a')):
        p.sew(Shape().poly(*[(jx + u, jy + y + h / 2 - .03 * (u / jr) ** 2 * (1 if y > 0 else -1)) for u in np.linspace(-.6, .6, 20)],
                           *[(jx + u, jy + y - h / 2 - .03 * (u / jr) ** 2 * (1 if y > 0 else -1)) for u in np.linspace(.6, -.6, 20)]).keep(j), c, 0, shadow=.1, lift=.3)
    p.sew(circle(jx + .10, jy - .17, .095, .058).keep(j), '#d8482a', 0, stitch=0, shadow=.2)
    dark = j.mask() * np.clip(((X - jx) * .75 + (Y - jy) * -.65) / jr * 1.9 - .55, 0, 1)
    p.sew(dark * .8, '#0a1226', 8, shadow=0, lift=0)
    # The helix from the lower end up to the left, with what is looked for in its rungs.
    a, b = np.array([.00, -.72]), np.array([-.38, .50])
    d = (b - a) / np.hypot(*(b - a))
    m = np.array([-d[1], d[0]])
    long, half, turns = float(np.hypot(*(b - a))), .165, 1.55
    ts = np.linspace(0, 1, 120)
    strand = lambda k: [tuple(a + d * long * t + m * half * math.sin(2 * math.pi * turns * t + k)) for t in ts]
    one, two = strand(.35), strand(.35 + math.pi)
    colours = ['#ff5a5a', '#ffd23f', '#4fd6ff', '#c07bff']
    for i in range(16):
        k = 4 + i * 7.4
        u, v = np.array(one[int(k)]), np.array(two[int(k)])
        if np.hypot(*(u - v)) < .07:
            continue
        mid = (u + v) / 2
        p.sew(Shape().line([tuple(u), tuple(mid)], .030), colours[i % 4], 80, stitch=0, shadow=.4)
        p.sew(Shape().line([tuple(mid), tuple(v)], .030), colours[(i + 2) % 4], 80, stitch=0, shadow=.4)
    front = [math.cos(2 * math.pi * turns * t + .35) > 0 for t in ts]
    def pieces(line_, keep):
        s, run = Shape(), []
        for q_, k in zip(line_, keep):
            if k:
                run.append(q_)
            elif len(run) > 1:
                s.line(run, .056)
                run = []
            else:
                run = []
        if len(run) > 1:
            s.line(run, .056)
        return s
    back = [not k for k in front]
    p.sew(pieces(one, back), '#2fa45a', 20, stitch=0, shadow=.5)
    p.sew(pieces(two, front), '#2fa45a', 20, stitch=0, shadow=.5)
    p.sew(pieces(one, front), '#8ff2a4', 20, stitch=0, shadow=.8)
    p.sew(pieces(two, back), '#8ff2a4', 20, stitch=0, shadow=.8)
    p.sew(Shape().word('SEARCH LIFE', .128, 1.75, middle=(0, .800 - 1.75), top=True, spread=1.08), '#ffffff', 90, stitch=0, shadow=.8)
    return p


ALL = [research, dry_dock, shuttle, mars_rescue, lunar_base, space_colony, search_life]


def job(a):
    i, out = a
    ALL[i]().done().save(out / f'{i}.png', optimize=True)
    print(i, ALL[i].__name__, flush=True)


if __name__ == '__main__':
    out = Path(sys.argv[1]).resolve() / 'patches'
    out.mkdir(parents=True, exist_ok=True)
    which = [int(n) for n in sys.argv[2:]] or list(range(len(ALL)))
    with Pool(min(7, len(which))) as pool:
        pool.map(job, [(i, out) for i in which], 1)
