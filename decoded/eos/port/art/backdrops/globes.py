"""The worlds a probe can be sent to, for the map of the Probes page, in dots of 2 x 2.

python3 globes.py OUTDIR [NAMES...] [--geo DIR]
  OUTDIR/sun.png             the Sun with its glow
  OUTDIR/globes/NAME.png     each world small, lit from where the Sun is on the map
  OUTDIR/worlds/NAME.png     a picture of each from close by, with some of its moons
  OUTDIR/worlds.inc          where the worlds are on the map and how large, for the program
"""
import argparse
import math
import os
from multiprocessing import get_context

os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')
import numpy as np
from PIL import Image

import bodies as b
import earth as e
import planet as p
import style

F = np.float32
BOX = (-89, 89, -100, 100)

# On the map the Sun is at the lower left corner and the worlds lie round it on rings, one step a
# quarter of flight. `turn` is the place on the ring in degrees from the right, `size` the
# diameter in px, `room` that of the whole picture with rings and air.
#        name      turn size room
MAP = [('mercury', 64, 28, 36),
       ('venus', 25, 46, 60),
       ('earth', 50, 60, 76),
       ('mars', 38, 40, 52),
       ('jupiter', 67, 116, 132),
       ('saturn', 13.5, 84, 208),
       ('uranus', 49, 60, 72),
       ('neptune', 31, 58, 70),
       ('pluto', 45, 22, 30)]
CARD = (496, 200)


def rock(ppd, km, seed, plains, stamps, ramp, plain, shade, relief=2.2, rough=.0, more=None):
    """A ball of rock: `plains`(P) says where the lowlands are, `stamps` the craters."""
    low, h = b.field(BOX, ppd, lambda P: (plains(P), .9 * p.fbm(P * 9 + seed, 5, gain=.55)))
    h = h * (1 - .8 * low)
    br = np.zeros(h.shape, F)
    for n, sizes, fresh in stamps:
        b.craters(h, br, BOX, ppd, km, n, sizes, seed, fresh=fresh)
    if more is not None:
        more(h, br, b.grid(BOX, ppd))
    return b.Rock(h, br, low, BOX, km, ramp, plain, shade, relief=relief, rough=rough)


class Gas:
    """Clouds without a map: `colour`(P) is the paint, `edge` how much the limb darkens."""

    def __init__(self, colour, edge=.55):
        self.colour, self.edge = colour, edge

    def paint(self, P, V, sun):
        lit = p.step(-.12, 1.05, P @ sun) * 1.1
        mu = np.clip((P * V).sum(-1), 0, 1)
        return self.colour(P) * (lit * (1 - self.edge + self.edge * mu ** .5))[..., None]


def latlon(P):
    return np.degrees(np.arcsin(np.clip(P[..., 2], -1, 1))), np.degrees(np.arctan2(P[..., 1], P[..., 0]))


def by_latitude(P, stops, wobble):
    la = latlon(P)[0] + wobble
    at = np.array([s[0] for s in stops], F)
    col = np.stack([p.rgb(s[1]) for s in stops])
    return np.stack([np.interp(la, at, col[:, i]) for i in range(3)], -1).astype(F)


def venus(P):
    la, lo = latlon(P)
    s = la + .42 * np.abs(lo + 12) * np.sign(la + 1e-3) * p.step(80, 0, np.abs(la))  # the lying Y of its clouds
    q = np.stack([np.cos(np.radians(lo)) * 1.2, np.sin(np.radians(lo)) * 1.2, np.radians(s) * 5.2], -1).astype(F)
    t = .52 + .55 * p.fbm(q + 4.4, 5, gain=.55) + .10 * p.fbm(P * 22, 3)
    dark, mid, pale = p.rgb('#a5702c'), p.rgb('#e2b768'), p.rgb('#fdf0c8')
    one = lambda c: np.broadcast_to(c, P.shape)
    return p.mix(p.mix(one(dark), one(mid), p.step(.05, .5, t)), one(pale), p.step(.5, .95, t))


def uranus(P):
    w = 5 * p.fbm(P * np.array([3, 3, 14], F) + 2, 3)
    return by_latitude(P, [(-90, '#6fb7c4'), (-30, '#86cbd2'), (0, '#9bd9db'), (28, '#aee6e2'), (52, '#c6f1ea'), (90, '#e6fbf4')], w)


def neptune(P):
    la, lo = latlon(P)
    w = 6 * p.fbm(P * np.array([4, 4, 20], F) + 7, 4, gain=.6)
    c = by_latitude(P, [(-90, '#142b86'), (-60, '#2a56c4'), (-42, '#1c40a6'), (-24, '#3a74e0'), (-6, '#2a5ed0'), (14, '#4585ea'),
                        (34, '#2650bc'), (58, '#2f62cc'), (90, '#16308e')], w)
    d = np.sqrt(((la + 19) / 9) ** 2 + ((lo - 6) / 17) ** 2)
    c = p.mix(c, np.broadcast_to(p.rgb('#0d1f66'), P.shape), .85 * p.step(1.15, .75, d))
    wisp = p.fbm(P * np.array([5, 5, 60], F) + 1.7, 5, gain=.62)
    here = np.exp(-((la + 31) / 3.2) ** 2) * np.exp(-((lo - 10) / 22) ** 2) + .8 * np.exp(-((la - 27) / 3.2) ** 2) * np.exp(-((lo + 16) / 26) ** 2)
    return p.mix(c, np.broadcast_to(p.rgb('#eef7ff'), P.shape), np.clip(here * p.step(-.15, .3, wisp) * 1.2, 0, .95))


def ice(tint, seam, seed):
    """A moon of ice with dark seams, as Europa."""
    def colour(P):
        s = p.step(.10, .0, np.abs(p.noise(P * 3.1 + seed))) * .8 + p.step(.06, .0, np.abs(p.noise(P * 5.7 + seed + 9))) * .5
        t = .5 + .6 * p.fbm(P * 6 + seed, 4)
        return p.mix(np.broadcast_to(p.rgb(tint), P.shape) * (.75 + .3 * t[..., None]), np.broadcast_to(p.rgb(seam), P.shape), np.clip(s, 0, .8))
    return Gas(colour, .35).paint


def spotted(ramp, seed, scale=4.):
    """A moon in patches of three colours."""
    def colour(P):
        t = np.clip(.5 + .75 * p.fbm(P * scale + seed, 5, gain=.58), 0, 1)
        one = [np.broadcast_to(p.rgb(c), P.shape) for c in ramp]
        return p.mix(p.mix(one[0], one[1], p.step(.05, .5, t)), one[2], p.step(.5, .95, t))
    return Gas(colour, .3).paint


JUP = [(-90, '#6f5f5c'), (-62, '#8a7a70'), (-52, '#b09a84'), (-45, '#8d6a50'), (-38, '#d9c6a6'), (-31, '#a77a58'), (-25, '#ead9b8'),
       (-19, '#b06a3c'), (-13, '#8a4527'), (-8, '#c98a55'), (-4, '#f1e4c8'), (3, '#f4e9d2'), (7, '#c37f4a'), (12, '#96502c'), (17, '#b9774a'),
       (21, '#ecdcba'), (27, '#b98d68'), (32, '#e2cfab'), (38, '#a98467'), (45, '#c3ab8e'), (55, '#8f8078'), (90, '#6a6264')]
SAT = [(-90, '#7f7258'), (-60, '#a08c68'), (-45, '#c4aa7a'), (-34, '#94764a'), (-25, '#dcc290'), (-16, '#a98552'), (-8, '#e8d2a0'), (0, '#f1e0b4'),
       (8, '#e3c892'), (16, '#ad8a54'), (24, '#e0c898'), (34, '#a08355'), (46, '#c9b183'), (60, '#9b8a70'), (72, '#8a8478'), (90, '#6f7480')]


def small_earth(geo):
    hgt = np.load(geo + '/world.npy')[::2, ::2]
    bm = np.asarray(Image.open(geo + '/colour.jpg').convert('RGB').resize((1800, 900), Image.BOX))[30:870]
    w = lambda lat, lon: -.13 + .10 * np.cos(np.radians(lat * 6)) + .12 * p.step(40, 62, np.abs(lat))
    g = e.Earth(np.where(hgt > 0, 255, 0).astype(np.uint8), hgt, bm, (-84, 84, -180, 180), e.weather(w, seed=4, puffs=-1.2, cells=.38), relief=5, dry=.75)
    return g.paint


def the_moon(ppd):
    mare = lambda P: p.step(-.12, .26, p.fbm(P * 2.2 + 7.7, 4) - .02) * .9
    return rock(ppd, 30.3, 3, mare, [(1600, (24, 130), .012)], ('#777069', '#b0a89c', '#f6efe0'), ('#474b55', '#77797f'), (.020, .026, .046), 2.0).paint


def polar(h, br, P):
    la = latlon(P)[0] + 5 * p.fbm(P * 8, 4)
    br += .9 * p.step(72, 79, la) + .7 * p.step(-80, -86, la)


class World:
    """`side`: latitude, longitude and turn of the side that is seen; `moons` for the picture: x and y
    (0..1; clear of its left part, where the text is), size (in radii of the world), paint."""

    def __init__(self, paint, air=None, side=(0, 0, 0), rings=None, moons=(), at=(.70, .56), size=.92, card_side=None, sun=(-.80, -.34, .50)):
        self.paint, self.air, self.side, self.rings, self.moons = paint, air, side, rings, moons
        self.at, self.size, self.card_side, self.sun = at, size, card_side or side, sun


def haze(line, body, height, thick, amount=1.):
    c = lambda h: p.rgb(h) * amount
    return p.Air(line=c(line) * .9, body=c(body) * .7, veil=c(body) * .3, height=height, haze=thick, haze_col=p.rgb(line) * .8)


def world(name, geo):
    if name == 'mercury':
        r = rock(6, 42.6, 5, lambda P: .55 * p.step(.05, .30, p.fbm(P * 2.4 + 3, 4)), [(900, (40, 210), .05), (2600, (14, 60), .02)],
                 ('#5a5048', '#a59684', '#f2e6d2'), ('#4c4540', '#8a7c6c'), (.018, .018, .022), 2.4)
        return World(r.paint, side=(6, 0, 8), at=(.69, .66), size=.94)
    if name == 'venus':
        return World(Gas(venus, .45).paint, haze('#ffe9b0', '#d08a3c', .020, .05, .8), (-6, -14, 10), at=(.70, .70), size=1.02)
    if name == 'earth':
        moon = the_moon(5)
        return World(small_earth(geo), e.AIR, (18, -62, -20), moons=[(.43, .58, .235, moon, (8, 0, 14))], at=(.69, .74), size=1.06, card_side=(22, -80, -18))
    if name == 'mars':
        r = rock(6, 59., 21, lambda P: .75 * p.step(-.06, .22, p.fbm(P * 2.2 + 11, 4)), [(420, (50, 240), .0), (1500, (20, 80), .0)],
                 ('#6a2c16', '#b85a2a', '#f0b878'), ('#4a221a', '#8c452a'), (.03, .018, .016), 2.4, more=polar)
        air = haze('#ffc090', '#a04a24', .012, .035, .7)
        moons = [(.445, .40, .052, spotted(('#5a4c42', '#8d7a68', '#c7b196'), 3), (0, 0, 0)), (.43, .82, .034, spotted(('#5a4c42', '#9a8672', '#cdb89c'), 8), (0, 0, 0))]
        return World(r.paint, air, (14, -10, 16), moons=moons, at=(.71, .70), size=.98)
    if name == 'jupiter':
        w = b.Bands((-89, 89, -100, 100), 6, JUP, spots=[(-22, -16, 5.4, 10., -5.0, '#b0481e', .95), (-33.5, 9, 1.8, 2.8, -2.2, '#efe2c8', .45)], seed=3, churn=.8, wind=1.0, steps=50)
        air = haze('#f2d6a8', '#6a5040', .006, .012, .5)
        moons = [(.445, .42, .040, spotted(('#b87a1c', '#ecc84e', '#fff2ae'), 2, 5), (0, 0, 0)), (.405, .16, .034, ice('#e9e0cc', '#9c6a44', 3), (0, 0, 0)),
                 (.33, .57, .054, spotted(('#6b5c50', '#a29482', '#ded4c2'), 7), (0, 0, 0)), (.43, .88, .050, spotted(('#3c342e', '#6a5e52', '#a89a88'), 5, 7), (0, 0, 0))]
        return World(w.paint, air, (-4, -10, 4), moons=moons, at=(.76, .60), size=1.36, card_side=(-6, -26, 4))
    if name == 'saturn':
        w = b.Bands((-89, 89, -100, 100), 6, SAT, seed=9, steps=30, wind=.6, churn=.7)
        air = haze('#f2dcae', '#6a5a40', .006, .012, .4)
        moons = [(.29, .60, .075, Gas(lambda P: np.broadcast_to(p.rgb('#dc9438'), P.shape) * (1 + .12 * p.fbm(P * 5, 3))[..., None], .5).paint, (0, 0, 0)),
                 (.43, .15, .030, ice('#f0eee6', '#a8a49a', 5), (0, 0, 0)), (.92, .86, .026, ice('#d8d4cc', '#8c8880', 2), (0, 0, 0))]
        return World(w.paint, air, (17, 0, 14), b.Rings(), moons=moons, at=(.665, .50), size=.66)
    if name == 'uranus':
        moons = [(.33, .56, .050, ice('#cfd4d6', '#6e7478', 11), (0, 0, 0)), (.45, .86, .036, spotted(('#54524e', '#8a8680', '#bcb8b0'), 4), (0, 0, 0)), (.42, .24, .028, ice('#c6cacc', '#70767a', 6), (0, 0, 0))]
        return World(Gas(uranus, .6).paint, haze('#c8fff4', '#4aa6b8', .012, .02, .5), (34, 0, 82), moons=moons, at=(.71, .64), size=1.0)
    if name == 'neptune':
        moons = [(.42, .54, .115, spotted(('#8a6a5e', '#d4b2a4', '#fbeee4'), 9, 6), (0, 0, 0))]
        return World(Gas(neptune, .5).paint, haze('#8cc4ff', '#1e48c8', .014, .03, .7), (-8, -8, 22), moons=moons, at=(.70, .66), size=1.02)
    if name == 'pluto':
        def heart(h, br, P):  # a bright plain
            la, lo = latlon(P)
            y, x = (la + 4) / 26, (lo - 8) / 30
            q = x * x + (y - .50 * np.sqrt(np.abs(x))) ** 2 + .75 * p.fbm(P * 4.5 + 2, 5, gain=.6)
            k = p.step(1.10, .62, q)
            h *= 1 - .9 * k
            br += k * (.62 + .30 * p.fbm(P * 11, 4))
        r = rock(6, 20.7, 14, lambda P: .5 * p.step(.0, .3, p.fbm(P * 2 + 5, 4)), [(420, (16, 80), .01), (900, (7, 24), .0)],
                 ('#4a2f22', '#a3795a', '#f7e6cf'), ('#3a241c', '#6e4c38'), (.018, .016, .022), 2.0, more=heart)
        moons = [(.425, .47, .42, rock(5, 10.6, 31, lambda P: .6 * p.step(58, 74, latlon(P)[0]), [(500, (10, 60), .02)], ('#4c4a4a', '#8e8a88', '#ccc6c0'), ('#5a3428', '#7a4a38'), (.016, .017, .022), 2.0).paint, (0, 0, 10))]
        return World(r.paint, None, (4, -6, -12), moons=moons, at=(.68, .70), size=.92)
    raise KeyError(name)


def view_of(w, W, H, radius, at, side, sun, sky, seed):
    """The world with this radius (in dots) at this place of a picture of W x H dots."""
    dist = 14.
    s = W / 2 / radius / dist
    cam = p.Camera(side[0], side[1], dist - 1, 0, -89.9, side[2], 2 * math.degrees(math.atan(s)), at=(1 - 2 * at[0], (2 * at[1] - 1)))
    return p.View(cam, cam.sun(*sun), w.paint, w.air, sky=sky, seed=seed, rings=w.rings)


def light(name):
    """Where the Sun is, seen from the world on the map; a little of it from the viewer's side."""
    t = math.radians(dict((m[0], m[1]) for m in MAP)[name])
    return (-math.cos(t) * .80, -math.sin(t) * .66, .56)


def dots(img, colours, dither=.05):
    return style.palette(img, colours, dither)


def save(rgb, alpha, path):
    a = np.concatenate([np.clip(rgb, 0, 1), np.clip(alpha, 0, 1)[..., None]], -1)
    a = (a * 255 + .5).astype(np.uint8).repeat(2, 0).repeat(2, 1)
    Image.fromarray(a, 'RGBA').save(path, optimize=True)


def globe(name, geo, out):
    _, _, size, room = next(m for m in MAP if m[0] == name)
    w = world(name, geo)
    n = room // 2
    parts = []
    for k in (0., 1.):
        v = view_of(w, n, n, size / 4, (.5, .5), w.side, light(name), 0, 1)
        v.extra = lambda view, img, d, W, H, k=k: img + np.float32(k)
        parts.append(p.strip(v, n, n, 6, 0, n))
    alpha = np.clip(1 - (parts[1] - parts[0]).mean(-1), 0, 1)
    col = parts[0] / np.maximum(alpha, .03)[..., None]
    img = p.tone(np.where(alpha[..., None] > .02, col, 0), 1.12)
    save(dots(img, 40), np.where(alpha > .02, alpha, 0), f'{out}/globes/{name}.png')


def card(name, geo, out):
    w = world(name, geo)
    W, H = CARD[0] // 2, CARD[1] // 2
    r = w.size * H * .5
    v = view_of(w, W, H, r, w.at, w.card_side, w.sun, 1.1, 5 + len(name))
    discs = [p.Disc(x - w.at[0] + .5, y - w.at[1] + .5, m * r / W, paint, side, None, sun=w.sun) for x, y, m, paint, side in w.moons]
    band = milky(.16, 40 + len(name))
    def extra(view, img, d, W, H):
        img = band(view, img, d, W, H)
        for x in discs:
            img = x.draw(view, img, d, W, H)
        return img
    v.extra = extra
    img = p.tone(p.strip(v, W, H, 5, 0, H), 1.1)
    style.save(style.big(dots(img, 96)), f'{out}/worlds/{name}.png')


def milky(strength, seed, tilt=None):
    """The Milky Way, faint, across the sky: a hook for View.extra."""
    r = np.random.default_rng(seed)
    def extra(view, img, d, W, H):
        c = view.cam
        a = math.radians(r.uniform(20, 50) if tilt is None else tilt)
        n = -math.sin(a) * c.right + math.cos(a) * c.up  # the pole of its plane
        z = (d @ c.f).astype(F)
        u, v = ((d @ c.right) / z / c.s).astype(F), ((d @ n) / z / c.s).astype(F)
        q = np.stack([u * 2.6, v * 4.4, np.full_like(u, seed * .37)], -1)
        cloud = .5 + .8 * p.fbm(q, 6, gain=.58)
        dust = p.step(.10, .55, p.fbm(q * 1.7 + 9, 5, gain=.6) + .5 * np.exp(-(v / .10) ** 2))
        s = np.exp(-(v / .30) ** 2) * np.clip(cloud, 0, 1.4) * (1 - .8 * dust)
        warm = p.mix(np.broadcast_to(np.array([.20, .30, .62], F), d.shape), np.broadcast_to(np.array([.62, .42, .46], F), d.shape), np.exp(-(v / .13) ** 2))
        return img + warm * (s * strength)[..., None]
    return extra


def sun(out):
    """Its disc 300 px wide, the glow out to three times as far."""
    n, r = 440, 75.
    y, x = np.mgrid[0:n, 0:n].astype(F) + .5 - n / 2
    q = np.hypot(x, y) / r
    a = np.arctan2(y, x)
    z = np.sqrt(np.clip(1 - q * q, 0, 1))
    P = np.stack([x / r, -y / r, z], -1)
    grain = p.fbm(P * 9, 5, gain=.62)
    spots = p.step(.44, .60, p.noise(P * 3.4 + 21.3) * np.exp(-((np.abs(P[..., 1]) - .3) / .22) ** 2))
    mu = np.clip(z, 0, 1)
    heat = np.clip((.30 + .70 * mu ** .55) + .20 * grain * (.4 + .6 * mu) - .55 * spots, 0, 1.15)
    one = lambda c: np.broadcast_to(p.rgb(c), P.shape)
    disc = p.mix(p.mix(one('#a8240a'), one('#ff7a1c'), p.step(.10, .52, heat)), p.mix(one('#ffc048'), one('#fff6cf'), p.step(.75, 1.02, heat)), p.step(.48, .80, heat))
    # The corona: streamers, and tongues of fire at the edge.
    ring = np.stack([np.cos(a) * 1.7, np.sin(a) * 1.7, np.full_like(a, 3.)], -1)
    ray = p.fbm(ring * 2.2, 4, gain=.6)
    far = np.maximum(q - 1, 0)
    glow = .62 * np.exp(-far / .085) + .34 * np.exp(-far / (.34 * (1 + .9 * ray))) + .11 * np.exp(-far / .85)
    flame = p.step(.02, .0, far - .10 * np.maximum(p.fbm(np.stack([np.cos(a) * 7, np.sin(a) * 7, q * 3], -1), 4) + .06, 0))
    glow = np.maximum(glow, .85 * flame * np.exp(-far / .10))
    glow *= p.step(n / 2 / r, n / 2 / r * .72, q)  # nothing at the edge of the picture
    tint = p.mix(one('#ffd890'), one('#ff6a1e'), p.step(0, .55, far))
    on = p.step(1.012, .988, q)
    alpha = np.maximum(on, np.clip(glow, 0, 1))
    rgb = p.tone(p.mix(tint * 1.1, disc * 1.05, on), 1.)
    # The glow in steps, as the dots of the pictures are.
    d = np.tile(style.BAYER, (n // 4 + 1, n // 4 + 1))[:n, :n]
    steps = 22
    soft = np.clip(np.floor(alpha * steps + .5 + d * .95) / steps, 0, 1)
    save(dots(rgb, 40), np.where(on > .5, 1, soft), f'{out}/sun.png')


def job(a):
    kind, name, geo, out = a
    {'globe': lambda: globe(name, geo, out), 'card': lambda: card(name, geo, out), 'sun': lambda: sun(out)}[kind]()
    print(kind, name, flush=True)


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('out')
    ap.add_argument('names', nargs='*')
    ap.add_argument('--geo', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '../geodata'))
    args = ap.parse_args()
    for sub in ('globes', 'worlds'):
        os.makedirs(f'{args.out}/{sub}', exist_ok=True)
    names = args.names or [m[0] for m in MAP] + ['sun']
    jobs = [(k, n, args.geo, args.out) for n in names if n != 'sun' for k in ('globe', 'card')] + [('sun', 'sun', '', args.out)] * ('sun' in names)
    b.rows = p.rows = lambda fn, n, cores=None: fn(0, n)  # one process a picture here
    with get_context('fork').Pool(min(10, len(jobs))) as pool:
        pool.map(job, jobs, 1)
    with open(f'{args.out}/worlds.inc', 'w') as f:
        f.write('// Written by art/backdrops/globes.py: file, turn on its ring, size and room of the picture in px\n')
        for name, turn, size, room in MAP:
            f.write(f'{{"{name}", {float(turn)}f, {float(size)}f, {float(room)}f}},\n')
