"""The pictures behind the title, behind the station grid and behind the pages.

python3 render.py OUTDIR [NAMES...]           title low-earth moon mars jupiter saturn lagrange
                                              mercury venus uranus neptune pluto
                                              space (the sky of the Probes page) ascent (of the Ranks page)
  --quick    one sample a dot, to look at a change
  --geo DIR  heights, coasts and colours (../geodata, written by its fetch.py)

Writes OUTDIR/places/NAME.png: 960 x 540 dots in 96 colours, each dot 2 x 2 in the file. One picture
after the other; each uses several cores itself.
"""
import argparse
import os
import time

os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')
import numpy as np
from PIL import Image

import bodies as b
import earth as e
import globes
import planet as p
import style

F = np.float32
ap = argparse.ArgumentParser()
ap.add_argument('out')
ap.add_argument('names', nargs='*')
ap.add_argument('--quick', action='store_true')
ap.add_argument('--geo', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '../geodata'))
args = ap.parse_args()
GEO = args.geo + '/'
Q = .5  # how fine the maps are; 1 is enough for 1920 x 1080 dots


def title():
    """Low over the Red Sea, looking north-west along the Nile to the Mediterranean: the limb
    rises from the lower left, as on the title of 1987."""
    box = (10, 50, 8, 64)
    land, hgt = np.load(GEO + 'redsea_mask.npy'), np.load(GEO + 'redsea.npy')
    bm = Image.open(GEO + 'colour.jpg').convert('RGB')
    k = bm.width / 360
    bm = np.asarray(bm.crop((round((box[2] + 180) * k), round((90 - box[1]) * k), round((box[3] + 180) * k), round((90 - box[0]) * k))))
    def where(lat, lon):
        b = lambda *a: e.blob(lat, lon, *a)
        front = .62 * np.exp(-((lat - 31.5 + .75 * (lon - 44) + .06 * (lon - 44) ** 2) / 2.3) ** 2) * np.exp(-((lon - 45) / 7.5) ** 2)
        return (-.27 + b(36, 24, 5, 10, .42) + b(43, 38, 5, 14, .40) + b(19, 31, 3.0, 4, .46) + front
                + b(20.4, 38.6, 2.4, 1.8, .36) - b(29, 34, 3.5, 3, .30) - b(30.6, 31.2, 2, 2, .3))
    world = e.Earth(land, hgt, bm, box, e.weather(where, puffs=.02), relief=12)
    cam = p.Camera(21, 38.5, 640 / 6371, 338, -30, -20, 62)
    return p.View(cam, cam.sun_at(-78, 32), world.paint, e.AIR, sky=.55)


def small_earth():
    """The whole globe from coarse maps, for a disc in the sky."""
    hgt = np.load(GEO + 'world.npy')[::2, ::2]
    bm = np.asarray(Image.open(GEO + 'colour.jpg').convert('RGB').resize((1800, 900), Image.BOX))[30:870]
    w = lambda lat, lon: -.13 + .10 * np.cos(np.radians(lat * 6)) + .12 * p.step(40, 62, np.abs(lat))
    g = e.Earth(np.where(hgt > 0, 255, 0).astype(np.uint8), hgt, bm, (-84, 84, -180, 180), e.weather(w, seed=4, puffs=-1.2, cells=.38), relief=5, dry=.75)
    return g.paint, e.AIR

def low_earth():
    """Over the Caribbean, looking north to Florida and the Bahamas."""
    box = (8, 52, -108, -54)
    land = np.load(GEO + 'florida_mask.npy')
    w = np.load(GEO + 'world.npy')[int((84 - box[1]) * 10):int((84 - box[0]) * 10), int((box[2] + 180) * 10):int((box[3] + 180) * 10)]
    hgt = np.asarray(Image.fromarray(w.astype(F)).resize((land.shape[1], land.shape[0]), Image.BICUBIC))
    bm = Image.open(GEO + 'colour.jpg').convert('RGB'); k = bm.width / 360
    bm = np.asarray(bm.crop((round((box[2] + 180) * k), round((90 - box[1]) * k), round((box[3] + 180) * k), round((90 - box[0]) * k))))
    def where(lat, lon):
        b = lambda *a: e.blob(lat, lon, *a)
        front = .55 * np.exp(-((lat - 33.5 - .35 * (lon + 80)) / 2.2) ** 2)
        return -.16 + front + b(37, -95, 5, 9, .3) + b(20.5, -70, 3.5, 5, .42) + b(22, -89, 3, 4, .30) - b(27.5, -81, 3.4, 3.2, .34) - b(24.5, -77.5, 1.8, 2.2, .22)
    g = e.Earth(land, hgt, bm, box, e.weather(where, seed=2.3, puffs=.10, cells=.9), relief=7, dry=.12, shoal=3.2)
    cam = p.orbit(14.2, -80.5, .105, 2, -7, 60, .60)
    return p.View(cam, cam.sun_at(-74, 34), g.paint, e.AIR, sky=.6, seed=4)

def lagrange():
    """Open sky with the Earth and the Moon, for the two Lagrange points."""
    paint, air = small_earth()
    box, ppd, km = (-89, 89, -100, 100), round(8 * max(Q, .5) * 2), 30.3
    mare, h = b.field(box, ppd, lambda P: (p.step(-.12, .26, p.fbm(P * 2.2 + 7.7, 4) - .02), .9 * p.fbm(P * 9, 5, gain=.55)))
    br = np.zeros(h.shape, F)
    b.craters(h, br, box, ppd, km, 2600, (22, 120), 3, fresh=.012)
    rock = b.Rock(h, br, mare * .9, box, km, ('#777069', '#b0a89c', '#f6efe0'), ('#474b55', '#77797f'), (.020, .026, .046), relief=2.0)
    cam = p.Camera(0, 0, 3, 0, 60, 0, 60)
    sun = (-.78, .42, .46)
    return p.View(cam, cam.sun(*sun), lambda P, V, s: P * 0, None, sky=1.0, seed=5, extra=p.discs(
        p.Disc(.455, .66, .118, paint, (16, -58, -18), air, sun=sun), p.Disc(.655, .335, .031, rock.paint, (8, 0, 14), None, sun=sun)))

def moon():
    box, ppd, km = (-40, 45, -50, 50), 36, 30.3
    ppd = round(ppd * Q)
    mare, h = b.field(box, ppd, lambda P: (p.step(.02, .16, p.fbm(P * 2.6 + 7.7, 4) - .05), .9 * p.fbm(P * 9, 5, gain=.55)))
    h = h * (1 - .85 * mare)
    br = np.zeros(h.shape, F)
    b.craters(h, br, box, ppd, km, 760, (20, 95), 11, fresh=.02)
    h = h * (1 - .82 * mare) - .6 * mare  # the seas flood most of what was there
    b.craters(h, br, box, ppd, km, 15000, (2.6, 26), 5, slope=2.0, fresh=.006)
    rock = b.Rock(h, br, mare * .9, box, km, ('#777069', '#b0a89c', '#f6efe0'), ('#474b55', '#77797f'), (.020, .026, .046), relief=2.6, rough=.05)
    cam = p.orbit(-4, 0, .22, 12, -8, 60, .60)
    paint, air = small_earth()
    rise = p.Disc(.655, .27, .030, paint, (12, -40, -24), air, sun=(-.80, .46, .42))
    return p.View(cam, cam.sun_at(-80, 21), rock.paint, None, sky=.7, seed=8, extra=p.discs(rise))

def mars():
    box, ppd, km = (-45, 45, -60, 60), 30, 59.
    ppd = round(ppd * Q)
    P = b.grid(box, ppd)
    plains, h, n1, n2 = b.field(box, ppd, lambda P: (p.step(-.06, .22, p.fbm(P * 2.2 + 11, 4)), 1.6 * p.fbm(P * 7, 6, gain=.56), p.noise(P * 9 + 3), p.fbm(P * 26 + 8, 4)))
    h = h * (1 - .6 * plains)
    br = np.zeros(h.shape, F)
    b.craters(h, br, box, ppd, km, 420, (22, 130), 21, fresh=.0, deep=.75)
    h *= (1 - .55 * plains)
    b.craters(h, br, box, ppd, km, 5200, (4.5, 40), 9, slope=2.0, fresh=.002, deep=.8)
    # The great canyon: a long crack along the equator with side branches.
    la = np.degrees(np.arcsin(P[..., 2])); lo = np.degrees(np.arctan2(P[..., 1], P[..., 0]))
    line = la - (-6.5 + .16 * lo + 1.5 * n1 + .5 * n2)
    half = 2.6 * (1 + .55 * n2 + .5 * n1) * p.step(-34, -20, lo) * p.step(34, 12, lo) + 1e-3
    d = np.abs(line) / half
    side = np.abs(la - (-2.4 + .19 * lo + .9 * n1 + .5 * n2)) / (.75 * (1 + .6 * n2) * p.step(-30, -16, lo) * p.step(10, -4, lo) + 1e-3)
    gully = 1 + .16 * p.noise(P * 60) + .10 * p.noise(P * 130)
    cut = np.maximum(p.step(1.35, .55, d * gully), .7 * p.step(1.3, .5, side * gully))
    h = h * (1 - .8 * cut) - 6.0 * cut
    br -= .26 * cut
    for sa, so, sr, sh in ((17, -14, 4.6, 15), (11, -21, 2.6, 9), (22, 6, 2.2, 7)):
        r = np.hypot(la - sa, (lo - so) * np.cos(np.radians(sa))) / sr
        h = h * (1 - .8 * p.step(1.3, .7, r)) + sh * np.exp(-r * r * 1.6) - .3 * sh * p.step(.20, .14, r)
    rock = b.Rock(h, br, plains * .8, box, km, ('#5b2412', '#a84c22', '#e0a064'), ('#3c1c16', '#7c3a22'), (.03, .018, .016), relief=3.2, rough=.05)
    air = p.Air(line=np.array([1.0, .72, .50], F) * .62, body=np.array([.62, .30, .18], F) * .38, veil=np.array([.16, .07, .06], F) * .22,
                height=.0060, haze=.030, haze_col=np.array([.62, .34, .20], F))
    cam = p.orbit(-24, -2, .30, 6, 7, 60, .55)
    return p.View(cam, cam.sun_at(-80, 20), rock.paint, air, sky=.7, seed=12)

JUP = [(-90, '#6f5f5c'), (-62, '#8a7a70'), (-52, '#b09a84'), (-45, '#8d6a50'), (-38, '#d9c6a6'), (-31, '#a77a58'), (-25, '#ead9b8'),
       (-19, '#b06a3c'), (-13, '#8a4527'), (-8, '#c98a55'), (-4, '#f1e4c8'), (3, '#f4e9d2'), (7, '#c37f4a'), (12, '#96502c'), (17, '#b9774a'),
       (21, '#ecdcba'), (27, '#b98d68'), (32, '#e2cfab'), (38, '#a98467'), (45, '#c3ab8e'), (55, '#8f8078'), (90, '#6a6264')]
def jupiter():
    w = b.Bands((-75, 75, -75, 75), 18 * Q, JUP, spots=[(-22, -12, 4.6, 8.6, -5.0, '#a8502c', .82), (-33.5, 9, 1.5, 2.3, -2.2, '#efe2c8', .45), (-34, 17, 1.3, 2.1, -2.0, '#efe2c8', .40)], seed=3, churn=1.0, wind=1.1, steps=90)
    air = p.Air(line=np.array([.95, .80, .62], F) * .35, body=np.array([.42, .32, .26], F) * .2, veil=np.array([.10, .08, .09], F) * .1, height=.004, haze=.012, haze_col=np.array([.6, .5, .42], F))
    cam = p.orbit(-44, -6, .95, 6, -12, 62, .44)
    return p.View(cam, cam.sun(-.66, .50, .60), w.paint, air, sky=.7, seed=21)

SAT = [(-90, '#7f7258'), (-60, '#a08c68'), (-45, '#c4aa7a'), (-34, '#94764a'), (-25, '#dcc290'), (-16, '#a98552'), (-8, '#e8d2a0'), (0, '#f1e0b4'),
       (8, '#e3c892'), (16, '#ad8a54'), (24, '#e0c898'), (34, '#a08355'), (46, '#c9b183'), (60, '#9b8a70'), (72, '#8a8478'), (90, '#6f7480')]
def saturn():
    w = b.Bands((-85, 85, -100, 100), 12 * Q, SAT, seed=9, steps=40, wind=.7, churn=.8)
    rings = b.Rings()
    air = p.Air(line=np.array([.95, .84, .62], F) * .3, body=np.array([.40, .34, .24], F) * .2, veil=np.array([.10, .09, .08], F) * .1, height=.004, haze=.012, haze_col=np.array([.6, .5, .36], F))
    cam = p.Camera(14, 0, 3.0, 0, -89.9, 15, 56, at=(-.12, .34))
    return p.View(cam, cam.sun(-.70, .40, .60), w.paint, air, sky=.7, seed=33, rings=rings)

def mercury():
    """Close to the Sun: bare rock in hard light, with the rays of young craters."""
    box, ppd, km = (-40, 45, -50, 50), round(32 * Q), 42.6
    low, h = b.field(box, ppd, lambda P: (.6 * p.step(.04, .24, p.fbm(P * 2.4 + 3, 4)), .9 * p.fbm(P * 9 + 5, 5, gain=.55)))
    h = h * (1 - .8 * low)
    br = np.zeros(h.shape, F)
    b.craters(h, br, box, ppd, km, 620, (30, 170), 5, fresh=.035)
    h = h * (1 - .6 * low)
    b.craters(h, br, box, ppd, km, 12000, (5, 36), 9, slope=2.0, fresh=.010)
    rock = b.Rock(h, br, low, box, km, ('#5a5048', '#a59684', '#f2e6d2'), ('#4c4540', '#8a7c6c'), (.018, .018, .022), relief=2.6, rough=.05)
    cam = p.orbit(3, -8, .24, -10, 9, 60, .60)
    return p.View(cam, cam.sun_at(-76, 24), rock.paint, None, sky=.7, seed=41)

def venus():
    air = globes.haze('#ffe9b0', '#d08a3c', .020, .05, .8)
    cam = p.orbit(-10, -20, .55, 10, -9, 62, .50)
    return p.View(cam, cam.sun_at(-74, 26), globes.Gas(globes.venus, .40).paint, air, sky=.6, seed=42)

def uranus():
    air = globes.haze('#c8fff4', '#4aa6b8', .012, .02, .5)
    cam = p.orbit(18, 0, .80, 62, -8, 62, .48)
    moons = p.discs(p.Disc(.660, .270, .017, globes.ice('#cfd4d6', '#6e7478', 11), (0, 0, 0), None, sun=(-.80, .46, .42)),
                    p.Disc(.742, .405, .010, globes.spotted(('#54524e', '#8a8680', '#bcb8b0'), 4), (0, 0, 0), None, sun=(-.80, .46, .42)))
    return p.View(cam, cam.sun_at(-70, 30), globes.Gas(globes.uranus, .55).paint, air, sky=.7, seed=43, extra=moons)

def neptune():
    air = globes.haze('#8cc4ff', '#1e48c8', .014, .03, .7)
    cam = p.orbit(-44, 30, .62, -14, 10, 62, .50)
    triton = p.discs(p.Disc(.672, .285, .024, globes.spotted(('#8a6a5e', '#d4b2a4', '#fbeee4'), 9, 6), (0, 0, 0), None, sun=(-.80, .46, .42)))
    return p.View(cam, cam.sun_at(-72, 28), globes.Gas(globes.neptune, .5).paint, air, sky=.7, seed=44, extra=triton)

def pluto():
    """Far out: brown ice, the bright plain, and Charon close by."""
    box, ppd, km = (-45, 45, -55, 55), round(26 * Q), 20.7
    P = b.grid(box, ppd)
    dark, h = b.field(box, ppd, lambda P: (.5 * p.step(.0, .3, p.fbm(P * 2 + 5, 4)), .9 * p.fbm(P * 9 + 14, 5, gain=.55)))
    h = h * (1 - .7 * dark)
    br = np.zeros(h.shape, F)
    b.craters(h, br, box, ppd, km, 380, (9, 60), 14, fresh=.01)
    b.craters(h, br, box, ppd, km, 5200, (2.4, 14), 6, slope=2.0, fresh=.004)
    la, lo = globes.latlon(P)
    y, x = (la - 2) / 12.5, (lo - 9) / 15
    k = p.step(1.10, .66, x * x + (y - .50 * np.sqrt(np.abs(x))) ** 2 + .60 * p.fbm(P * 5 + 2, 5, gain=.6))
    h = h * (1 - .94 * k) - .9 * k + .05 * k * p.fbm(P * 60, 3)
    br += k * (.62 + .24 * p.fbm(P * 13, 4))
    rock = b.Rock(h, br, dark, box, km, ('#4a2f22', '#a3795a', '#f7e6cf'), ('#3a241c', '#6e4c38'), (.018, .016, .022), relief=2.4, rough=.04)
    cam = p.orbit(-15, 0, .26, 4, -9, 60, .60)
    charon = globes.rock(6, 10.6, 31, lambda P: .6 * p.step(58, 74, globes.latlon(P)[0]), [(500, (10, 60), .02)], ('#4c4a4a', '#8e8a88', '#ccc6c0'), ('#5a3428', '#7a4a38'), (.016, .017, .022), 2.0)
    air = p.Air(line=np.array([.30, .50, .95], F) * .28, body=np.zeros(3, F), veil=np.zeros(3, F), height=.004, haze=.006, haze_col=np.array([.2, .3, .5], F))
    return p.View(cam, cam.sun_at(-78, 20), rock.paint, air, sky=.9, seed=45, extra=p.discs(p.Disc(.668, .250, .046, charon.paint, (0, 0, 10), None, sun=(-.80, .46, .42))))

def space():
    """Open sky with the Milky Way, for the map of the worlds."""
    cam = p.Camera(0, 0, 3, 0, 60, 0, 60)
    return p.View(cam, cam.sun(-.7, -.5, .5), lambda P, V, s: P * 0, None, sky=1.5, seed=14, extra=globes.milky(.13, 9, tilt=38))

class NoGlow(p.Air):
    """Air that is only seen before the ground: what is above the horizon is painted elsewhere."""
    def outside(self, miss, P, sun):
        return np.zeros(P.shape, F), np.zeros(miss.shape, F)

def ascent():
    """From the edge of space over Florida out to the ocean: down there it is blue, up there black,
    and the air between has as many shades as the climb is long."""
    view = low_earth()
    view.cam = cam = p.orbit(27.2, -82.4, .0125, 78, -3, 62, .84)
    view.sun = cam.sun_at(-68, 36)
    view.air = NoGlow(line=np.array([.66, .90, 1.0], F) * .8, body=np.zeros(3, F), veil=np.zeros(3, F), height=.0056, haze=.017, haze_col=np.array([.32, .58, .94], F))
    view.sky, view.seed = 1.1, 17
    dip = np.arccos(1 / np.linalg.norm(cam.C))
    up = cam.ground[0]
    def sky(view, img, d, W, H):
        a = np.maximum(np.arcsin(np.clip(d @ up, -1, 1)) + dip, 0).astype(F)  # above the horizon
        g = (np.exp(-a / .010)[..., None] * np.array([.75, .93, 1.0], F) * .95 + np.exp(-a / .050)[..., None] * np.array([.16, .46, 1.0], F) * .62
             + np.exp(-(a / .20) ** 1.15)[..., None] * np.array([.020, .100, .46], F) * .80 + np.exp(-(a / .42) ** 1.6)[..., None] * np.array([.012, .022, .13], F) * .55)
        band = globes.milky(.06, 5, tilt=62)(view, img * 0, d, W, H)
        clear = p.step(.10, .46, a)[..., None]
        return (img + band) * clear + g
    view.extra = sky
    return view


SCENES = {'mercury': mercury, 'venus': venus, 'uranus': uranus, 'neptune': neptune, 'pluto': pluto, 'space': space, 'ascent': ascent, 'title': title, 'low-earth': low_earth, 'moon': moon, 'mars': mars, 'jupiter': jupiter, 'saturn': saturn, 'lagrange': lagrange}

if __name__ == '__main__':
    os.makedirs(f'{args.out}/places', exist_ok=True)
    for name in args.names or SCENES:
        t = time.time()
        view = SCENES[name]()
        t1 = time.time()
        img = p.tone(p.render(view, 960, 540, 1 if args.quick else 2), 1.04 if name == 'title' else 1.)
        style.save(style.big(style.palette(img, 96, .05)), f'{args.out}/places/{name}.png')
        print(name, 'maps', round(t1 - t, 1), 's, picture', round(time.time() - t1, 1), 's', flush=True)
