"""The other worlds: cratered ones (heights stamped on a map) and banded ones (stirred by winds)."""
import numpy as np

from planet import F, Map, fbm, frame, mix, noise, rgb, rows, step


def grid(box, ppd):
    """Points of the unit sphere for a map of `box` (lat0, lat1, lon0, lon1)."""
    h, w = round((box[1] - box[0]) * ppd), round((box[3] - box[2]) * ppd)
    la = np.radians(box[1] - (np.arange(h) + .5) / ppd)[:, None]
    lo = np.radians(box[2] + (np.arange(w) + .5) / ppd)[None]
    return np.stack([np.cos(la) * np.cos(lo), np.cos(la) * np.sin(lo), np.broadcast_to(np.sin(la), (h, w))], -1).astype(F)


def field(box, ppd, fn):
    """fn(P) over the whole map, on several cores."""
    h = round((box[1] - box[0]) * ppd)
    top = lambda y: box[1] - y / ppd
    return rows(lambda a, b: fn(grid((top(b), top(a), box[2], box[3]), ppd)), h)


def craters(h, bright, box, ppd, km, n, sizes, seed, slope=1.9, fresh=.03, deep=1.):
    """Stamps n craters, the big ones first, into the heights (km) and the brightness."""
    r_ = np.random.default_rng(seed)
    lo, hi = sizes
    size = (lo ** -slope + r_.uniform(0, 1, n) * (hi ** -slope - lo ** -slope)) ** (-1 / slope)
    size = size[np.argsort(-size * r_.uniform(.6, 1.6, n))]
    H, W = h.shape
    for r in size:
        la, lo_ = r_.uniform(box[0], box[1]), r_.uniform(box[2], box[3])
        new = r_.uniform() < fresh * (3 if r > 8 * lo else 1)
        c, rp = np.cos(np.radians(la)), r / km * ppd  # radius in cells
        reach = 7. if new else 2.4
        y, x = (box[1] - la) * ppd, (lo_ - box[2]) * ppd
        y0, y1 = int(max(0, y - reach * rp)), int(min(H, y + reach * rp + 2))
        x0, x1 = int(max(0, x - reach * rp / c)), int(min(W, x + reach * rp / c + 2))
        if y1 - y0 < 2 or x1 - x0 < 2:
            continue
        dy, dx = (np.arange(y0, y1) - y)[:, None] / rp, (np.arange(x0, x1) - x)[None] * c / rp
        d = np.sqrt(dx * dx + dy * dy)
        a = np.arctan2(dy, dx)
        k = r_.uniform(0, 6.28, 3)
        d = d * (1 + .05 * np.sin(3 * a + k[0]) + .035 * np.sin(5 * a + k[1]))
        D = deep * min(.36 * r, 2.2 + .045 * r) * (1 if new else r_.uniform(.35, .95))
        rim = .24 * D
        bowl = -D * (1 - np.minimum(d, 1) ** 2)
        if r > 18:
            bowl = np.maximum(bowl, -.62 * D) + .34 * D * np.exp(-(d / .15) ** 2)
        lift = rim * np.where(d < 1, np.exp(-((1 - d) / .13) ** 2), np.maximum(d, 1) ** -3.4)
        old = h[y0:y1, x0:x1]
        w = step(1.08, .80, d)
        h[y0:y1, x0:x1] = old * (1 - w) + old.mean() * w + np.where(d < 1, bowl, 0) + lift
        if new:
            rays = .5 + .5 * np.sin(a * 9 + k[2] + 2 * np.sin(a * 4 + k[0]))
            rays = rays * (.5 + .5 * np.sin(a * 23 + k[1]))
            glow = np.exp(-np.maximum(d - 1, 0) / .55) + .9 * rays ** 2 * np.exp(-np.maximum(d - 1, 0) / 2.1)
            bright[y0:y1, x0:x1] += .55 * glow * step(reach, reach * .5, d)
    return h, bright


class Rock:
    """A world of rock: maps of height and brightness, and a ramp of paint.

    `ramp`: dark to light, `plain` the paint of the lowlands, `shade` the light in the shadows."""

    def __init__(self, h, bright, plains, box, km, ramp, plain, shade, relief=2., rough=.0, gloss=.85):
        ppd = h.shape[0] / (box[1] - box[0])
        lat = np.radians(np.linspace(box[1], box[0], h.shape[0], dtype=F))[:, None]
        dy, dx = np.gradient(h.astype(F))
        self.slope = Map(np.stack([dx * ppd / (km * np.cos(lat)), -dy * ppd / km], -1), *box)
        self.bright, self.plains = Map(bright, *box), Map(plains, *box)
        self.ramp, self.plain, self.shade = [rgb(c) for c in ramp], [rgb(c) for c in plain], np.array(shade, F)
        self.relief, self.rough, self.gloss = relief, rough, gloss

    def paint(self, P, V, sun):
        e, n = frame(P)
        g = self.slope(P)
        if self.rough:
            g = g + self.rough * np.stack([noise(P * 420), noise(P * 420 + 40)], -1)
        N = P - (g[..., :1] * e + g[..., 1:] * n) * self.relief
        N /= np.linalg.norm(N, axis=-1, keepdims=True)
        flat, lit = np.clip(P @ sun, 0, 1), np.clip(N @ sun, 0, 1)
        t = np.clip(.46 + .34 * fbm(P * 14, 5, gain=.58) + .20 * fbm(P * 120, 3) + self.bright(P), 0, 1)
        b = lambda c: np.broadcast_to(c, P.shape)
        c = mix(mix(b(self.ramp[0]), b(self.ramp[1]), step(0, .5, t)), b(self.ramp[2]), step(.5, 1, t))
        low = mix(b(self.plain[0]), b(self.plain[1]), step(.25, .9, t))
        c = mix(c, low, np.clip(self.plains(P), 0, 1))
        # Mostly the slope, a little of the round body, so the ground stays readable near the edge.
        k = (lit ** self.gloss * .92 + .14 * flat) * step(-.04, .10, P @ sun)
        return c * k[..., None] + c * self.shade * step(-.25, .4, P @ sun)[..., None]


class Bands:
    """A world of clouds: colours by latitude, stirred along the winds."""

    def __init__(self, box, ppd, stops, spots=(), seed=0., steps=70, wind=.9, churn=1., dark=.0):
        h, w = round((box[1] - box[0]) * ppd), round((box[3] - box[2]) * ppd)
        la0 = (box[1] - (np.arange(h, dtype=F) + .5) / ppd)[:, None] * np.ones((1, w), F)
        lo0 = (box[2] + (np.arange(w, dtype=F) + .5) / ppd)[None] * np.ones((h, 1), F)
        at = np.array([s[0] for s in stops], F)
        col = np.stack([rgb(s[1]) for s in stops])
        # Jets blow along the edges of the bands, one way and then the other.
        edge = (at[1:] + at[:-1]) / 2
        jet = sum(((-1) ** i) * np.exp(-((la0 - e) / 2.2) ** 2) for i, e in enumerate(edge)) * wind
        psi = field(box, ppd, lambda P: sum(
            a * noise(P * f * churn * np.array([1, 1, 1.5], F) + seed + 31 * k)
            for k, (f, a) in enumerate(((9, 1.9), (21, 1.35), (46, .80), (95, .40)))))
        # The poles are quiet, the edges of the bands are not.
        busy = .35 + sum(np.exp(-((la0 - e) / 2.8) ** 2) for e in edge)
        psi = psi * np.clip(busy, 0, 1.3)
        for (sa, so, ra, ro, k, *_r) in spots:
            d = ((la0 - sa) / ra) ** 2 + ((lo0 - so) / ro) ** 2
            psi = psi * (1 - .9 * np.exp(-d * .8)) + k * ra * np.exp(-d * .9)
            jet = jet * (1 - np.exp(-d * .55))
        dy, dx = np.gradient(psi)
        v, u = dx * ppd * .10, dy * ppd * .10 + jet  # north, east in degrees a step
        V = Map(np.stack([v, u], -1).astype(F), *box)

        def sample(la, lo):
            y = np.clip((box[1] - la) * ppd - .5, 0, h - 1.001)
            x = np.clip((lo - box[2]) * ppd - .5, 0, w - 1.001)
            i, j = y.astype(np.int32), x.astype(np.int32)
            q, p = (y - i)[..., None], (x - j)[..., None]
            a = V.a
            return (a[i, j] * (1 - p) + a[i, j + 1] * p) * (1 - q) + (a[i + 1, j] * (1 - p) + a[i + 1, j + 1] * p) * q

        def stir(y0, y1):  # back along the wind to where the cloud came from
            la, lo = la0[y0:y1], lo0[y0:y1]
            for _ in range(steps):
                g = sample(la, lo)
                la, lo = la - g[..., 0] * .22, lo - g[..., 1] * .22
            a, o = np.radians(la), np.radians(lo)
            Q = np.stack([np.cos(a) * np.cos(o), np.cos(a) * np.sin(o), np.sin(a)], -1).astype(F)
            fine = fbm(Q * np.array([16, 16, 70], F) + seed, 4, gain=.6)
            return la, lo, fine, la + 1.5 * fine + 1.0 * noise(Q * np.array([5, 5, 34], F) + 9)

        la, lo, fine, l = rows(stir, h)
        c = np.stack([np.interp(l, at, col[:, i]) for i in range(3)], -1).astype(F)
        c = c * (1 + .30 * fine[..., None])
        for (sa, so, ra, ro, k, tint, amount) in spots:
            d = np.sqrt(((la - sa) / ra) ** 2 + ((lo - so) / ro) ** 2)
            d0 = np.sqrt(((la0 - sa) / ra) ** 2 + ((lo0 - so) / ro) ** 2)
            ring = np.exp(-((d0 - 1.20) / .16) ** 2)
            c = mix(c, np.broadcast_to(rgb('#f3e6cf'), c.shape), .45 * ring * amount)
            m = step(1.12, .70, d0) * amount
            swirl = .86 + .16 * np.sin(d * 7 + 2.5 * fine)
            c = mix(c, rgb(tint) * swirl[..., None], m)
        self.map, self.dark = Map(np.clip(c, 0, 1).astype(F), *box), dark

    def paint(self, P, V, sun):
        s = P @ sun
        lit = step(-.12, 1.05, s) * 1.1
        mu = np.clip((P * V).sum(-1), 0, 1)
        return self.map(P) * (lit * (.42 + .58 * mu ** .45))[..., None] * (1 - self.dark)


class Rings:
    """Saturn's: a flat disc with gaps, seen by `strip` through View.extra or `over`."""

    def __init__(self, inner=1.24, outer=2.27, tint=('#6d5f50', '#e3cfa8'), seed=5):
        r = np.linspace(inner, outer, 2400, dtype=F)
        P = np.stack([r * 46, np.full_like(r, seed), np.zeros_like(r)], -1)
        t = .55 + .34 * fbm(P, 6, gain=.72) + .12 * noise(P * .22)
        dens = np.interp(r, [1.24, 1.50, 1.53, 1.60, 1.94, 1.955, 2.02, 2.03, 2.20, 2.27],
                         [.05, .16, .62, .95, .98, .04, .04, .72, .66, .40]).astype(F)
        dens = dens * np.clip(.55 + .75 * t, .1, 1.05)
        dens = np.where(np.abs(r - 2.214) < .006, .03, dens)
        self.r0, self.r1, self.dens = inner, outer, np.clip(dens, 0, .97)
        self.col = mix(np.broadcast_to(rgb(tint[0]), P.shape), np.broadcast_to(rgb(tint[1]), P.shape), np.clip(t * 1.05, 0, 1))

    def at(self, r):
        i = np.clip((r - self.r0) / (self.r1 - self.r0) * (len(self.dens) - 1), 0, len(self.dens) - 1).astype(np.int32)
        inside = (r > self.r0) & (r < self.r1)
        return self.col[i], np.where(inside, self.dens[i], 0)

    def over(self, img, C, d, near, sun):
        """Draws the rings where they are nearer than `near` (distance to the globe, inf beside it)."""
        t = -C[2] / np.where(np.abs(d[..., 2]) < 1e-9, 1e-9, d[..., 2])
        Q = C + d * t[..., None]
        r = np.linalg.norm(Q, axis=-1)
        col, a = self.at(r)
        a = np.where((t > 0) & (t < near), a, 0)
        # The globe's shadow falls across them.
        along = Q @ sun
        off = np.sqrt(np.maximum(r * r - along * along, 0))
        dark = np.where(along < 0, step(1.012, .985, off), 0)
        lit = (.90 - .87 * dark) * (.55 + .45 * min(1., abs(float(sun[2])) * 2.4))
        return img * (1 - a[..., None]) + (col * lit[..., None] * a[..., None]).astype(F)

    def shadow(self, P, sun):
        """How much light the rings let through to the points P of the globe."""
        if abs(sun[2]) < 1e-3:
            return np.ones(P.shape[:-1], F)
        t = -P[..., 2] / sun[2]
        Q = P + sun * t[..., None]
        _, a = self.at(np.linalg.norm(Q, axis=-1))
        return np.where(t > 0, 1 - .86 * a, 1).astype(F)
