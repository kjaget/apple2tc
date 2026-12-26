"""Planets seen from orbit, for the title screen and behind the station grid.

A ray for every pixel, a sphere, and a paint function for each body. Everything is computed per
point (noise on the unit sphere, bilinear samples of a map), so the picture is cut into strips
that run on several cores. numpy and Pillow only.
"""
import math
import os
from multiprocessing import get_context

import numpy as np

F = np.float32
_rng = np.random.default_rng(1987)
_p = _rng.permutation(256)
PERM = np.concatenate([_p, _p, _p]).astype(np.int32)
_g = _rng.normal(size=(256, 3))
GRAD = (_g / np.linalg.norm(_g, axis=1, keepdims=True)).astype(F)


def vec(*v):
    v = np.array(v, F)
    return v / np.linalg.norm(v)


def noise(p):
    """Gradient noise, about -1..1, at the points p (..., 3)."""
    i = np.floor(p).astype(np.int32)
    f = (p - i).astype(F)
    i &= 255
    u = f * f * f * (f * (f * 6 - 15) + 10)
    out = 0.
    for dx in (0, 1):
        a = PERM[i[..., 0] + dx]
        wx = u[..., 0] if dx else 1 - u[..., 0]
        for dy in (0, 1):
            b = PERM[a + i[..., 1] + dy]
            wy = wx * (u[..., 1] if dy else 1 - u[..., 1])
            for dz in (0, 1):
                g = GRAD[PERM[b + i[..., 2] + dz]]
                d = g[..., 0] * (f[..., 0] - dx) + g[..., 1] * (f[..., 1] - dy) + g[..., 2] * (f[..., 2] - dz)
                out = out + wy * (u[..., 2] if dz else 1 - u[..., 2]) * d
    return out * 1.6


def fbm(p, octaves, gain=.5, lac=2.07, ridged=False):
    s, a, n = 0., 1., 0.
    for k in range(octaves):
        v = noise(p + k * 17.3)
        s = s + a * (1 - 2 * np.abs(v) if ridged else v)
        n += a
        a *= gain
        p = p * lac
    return s / n


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = np.asarray(t)
    return a * (1 - t[..., None]) + b * t[..., None]


def rgb(h):
    """'#rrggbb' in linear light."""
    return (np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], F) / 255) ** 2.2


class Camera:
    """alt in radii of the body; angles in degrees; `at` moves the picture's middle."""

    def __init__(self, lat, lon, alt, head, pitch, roll, fov, at=(0, 0)):
        la, lo, h, p, r = map(math.radians, (lat, lon, head, pitch, roll))
        up = np.array([math.cos(la) * math.cos(lo), math.cos(la) * math.sin(lo), math.sin(la)])
        east = np.array([-math.sin(lo), math.cos(lo), 0])
        north = np.cross(up, east)
        f = math.cos(p) * (math.cos(h) * north + math.sin(h) * east) + math.sin(p) * up
        right = np.cross(f, up)
        right /= np.linalg.norm(right)
        u = np.cross(right, f)
        self.right = right * math.cos(r) + u * math.sin(r)
        self.up = u * math.cos(r) - right * math.sin(r)
        self.f, self.C, self.s, self.at = f, up * (1 + alt), math.tan(math.radians(fov) / 2), at
        self.ground = (up, east, north)

    def rays(self, W, H, y0, y1):
        x = ((np.arange(W) + .5) / W * 2 - 1 + self.at[0]) * self.s
        y = (1 - (np.arange(y0, y1) + .5) / H * 2 + self.at[1]) * self.s * H / W
        d = self.f + x[None, :, None] * self.right + y[:, None, None] * self.up
        return (d / np.linalg.norm(d, axis=-1, keepdims=True)).astype(np.float64)

    def sun(self, right, up, back):
        """The direction of the sun, given in the camera's axes (back: towards the viewer)."""
        v = right * self.right + up * self.up - back * self.f
        return (v / np.linalg.norm(v)).astype(F)

    def sun_at(self, azimuth, elevation):
        """The sun as seen from the ground under the camera: azimuth from the view, clockwise."""
        a, e = math.radians(azimuth), math.radians(elevation)
        up = self.ground[0]
        ahead = self.f - (self.f @ up) * up
        ahead /= np.linalg.norm(ahead)
        v = math.sin(e) * up + math.cos(e) * (math.cos(a) * ahead + math.sin(a) * np.cross(ahead, up))
        return v.astype(F)

    def project(self, p, W, H):
        """Pixel of a point in space, for things drawn on top."""
        d = np.asarray(p) - self.C
        z = d @ self.f
        return ((d @ self.right / z / self.s - self.at[0] + 1) / 2 * W,
                (1 - (d @ self.up / z / self.s * W / H - self.at[1])) / 2 * H)


def stars(W, H, y0, y1, seed, density, scale):
    """Small stars of a few sizes, the same ones whatever the strip."""
    r = np.random.default_rng(seed)
    n = int(density * 1000)
    x, y = r.uniform(0, W, n), r.uniform(0, H, n)
    m = r.uniform(0, 1, n) ** 7
    tint = np.stack([1 - .25 * r.uniform(0, 1, n), np.full(n, .93), .85 + .3 * r.uniform(0, 1, n)], 1)
    img = np.zeros((y1 - y0, W, 3), F)
    for k in range(n):
        rad = (.50 + .75 * m[k]) * scale
        a, b = int(max(0, y[k] - 3 * rad - y0)), int(min(y1 - y0, y[k] + 3 * rad + 2 - y0))
        c, d = int(max(0, x[k] - 3 * rad)), int(min(W, x[k] + 3 * rad + 2))
        if a >= b or c >= d:
            continue
        yy, xx = np.mgrid[a:b, c:d]
        g = np.exp(-((xx + .5 - x[k]) ** 2 + (yy + .5 + y0 - y[k]) ** 2) / (rad * rad) * 1.2)
        img[a:b, c:d] += (g * (.10 + .9 * m[k]))[..., None] * tint[k]
    return img


class View:
    """What to draw: a camera, a sun, the paint of the body, its air and the stars."""

    def __init__(self, cam, sun, paint, air=None, sky=1.0, seed=3, extra=None, rings=None):
        self.cam, self.sun, self.paint, self.air = cam, sun, paint, air
        self.sky, self.seed, self.extra, self.rings = sky, seed, extra, rings


def strip(view, W, H, ss, y0, y1):
    """Rows y0..y1 of the W x H picture, `ss` samples a side, in linear light."""
    cam = view.cam
    d = cam.rays(W * ss, H * ss, y0 * ss, y1 * ss)
    b = d @ cam.C
    c2 = cam.C @ cam.C
    q = b * b - (c2 - 1)
    hit = (q > 0) & (b < 0)
    img = np.zeros(d.shape, F)
    if view.sky:
        img += stars(W * ss, H * ss, y0 * ss, y1 * ss, view.seed, view.sky, ss * W / 1920 * 1.25)
    if view.extra is not None:
        img = view.extra(view, img, d, W * ss, H * ss)
    closest = (cam.C + d * (-b)[..., None])
    miss = np.sqrt(np.maximum(c2 - b * b, 0)) - 1
    if view.air is not None:
        glow, cover = view.air.outside(np.maximum(miss, 0).astype(F), closest.astype(F), view.sun)
        out = ~hit & (b < 0)
        img[out] = img[out] * (1 - cover[out])[..., None] + glow[out]
    if hit.any():
        t = -b[hit] - np.sqrt(q[hit])
        P = (cam.C + d[hit] * t[..., None]).astype(F)
        V = (-d[hit]).astype(F)
        mu = np.clip((P * V).sum(-1), 0, 1)
        col = view.paint(P, V, view.sun)
        if view.rings is not None:
            col = col * view.rings.shadow(P, view.sun)[..., None]
        if view.air is not None:
            col = view.air.inside(col, P, mu, view.sun)
        img[hit] = col
    if view.rings is not None:
        near = np.full(hit.shape, np.inf)
        if hit.any():
            near[hit] = t
        img = view.rings.over(img, cam.C, d, near, view.sun)
    if ss > 1:
        h, w = img.shape[0] // ss, img.shape[1] // ss
        img = img.reshape(h, ss, w, ss, 3).mean((1, 3))
    return img


class Air:
    """An atmosphere as thin shells: `line` at the ground, `body` above it and `veil` on top."""

    def __init__(self, line, body, veil, height, haze, haze_col, reach=.25):
        self.line, self.body, self.veil = line, body, veil
        self.h, self.haze, self.hcol, self.reach = height, haze, haze_col, reach

    def lit(self, P, sun):
        n = P / np.linalg.norm(P, axis=-1, keepdims=True)
        return step(-self.reach, self.reach * 1.4, n @ sun)

    def outside(self, miss, P, sun):
        l = self.lit(P, sun)
        a, b, c = np.exp(-miss / (self.h * .32)), np.exp(-miss / self.h), np.exp(-miss / (self.h * 3.2))
        glow = a[..., None] * self.line + b[..., None] * self.body + c[..., None] * self.veil
        return glow * l[..., None], np.clip(a + b, 0, 1) * l

    def inside(self, col, P, mu, sun):
        l = self.lit(P, sun)
        k = 1 - np.exp(-self.haze / (mu + .025))
        edge = np.exp(-mu / .055)
        return mix(col, self.hcol * l[..., None], k) + (edge * l)[..., None] * self.line * .55


class Disc:
    """Another body in the sky: at (x, y) of the picture (0..1), `size` its radius in picture
    widths; (lat, lon, roll) is the side it shows, `sun` its light in the camera's axes."""

    def __init__(self, x, y, size, paint, side=(0, 0, 0), air=None, sun=None, behind=True):
        self.x, self.y, self.size, self.paint, self.side = x, y, size, paint, side
        self.air, self.sun, self.behind = air, sun, behind

    def draw(self, view, img, d, W, H):
        cam = view.cam
        c = cam.f + (self.x * 2 - 1) * cam.s * cam.right + (1 - 2 * self.y) * cam.s * H / W * cam.up
        c = c / np.linalg.norm(c)
        right = np.cross(c, cam.up)
        right /= np.linalg.norm(right)
        up = np.cross(right, c)
        z = d @ c
        R = self.size * 2 * cam.s
        u, v = (d @ right) / z / R, (d @ up) / z / R
        q = u * u + v * v
        near = (z > 0) & (q < 1.6)
        if not near.any():
            return img
        la, lo, r = map(math.radians, self.side)
        U = np.array([math.cos(la) * math.cos(lo), math.cos(la) * math.sin(lo), math.sin(la)])
        e0 = np.array([-math.sin(lo), math.cos(lo), 0])
        n0 = np.cross(U, e0)
        E, N = e0 * math.cos(r) + n0 * math.sin(r), n0 * math.cos(r) - e0 * math.sin(r)
        s = self.sun if self.sun is not None else (view.sun @ right, view.sun @ up, -(view.sun @ c))
        sun = s[0] * E + s[1] * N + s[2] * U
        sun = (sun / np.linalg.norm(sun)).astype(F)
        on = near & (q < 1)
        if self.air is not None:
            m = near & ~on
            rad = np.sqrt(q[m])
            P = (u[m][:, None] * E + v[m][:, None] * N).astype(F)
            glow, cover = self.air.outside((rad - 1).astype(F), P, sun)
            img[m] = img[m] * (1 - cover)[..., None] + glow
        if on.any():
            w = np.sqrt(1 - q[on])
            P = (u[on][:, None] * E + v[on][:, None] * N + w[:, None] * U).astype(F)
            V = np.broadcast_to(U.astype(F), P.shape)
            col = self.paint(P, V, sun)
            if self.air is not None:
                col = self.air.inside(col, P, w.astype(F), sun)
            img[on] = col
        return img


def discs(*all):
    def extra(view, img, d, W, H):
        for x in all:
            img = x.draw(view, img, d, W, H)
        return img
    return extra


def orbit(lat, lon, alt, head, roll, fov, limb, shape=9 / 16):
    """A camera whose horizon crosses the middle column at `limb` (0 top, 1 bottom)."""
    dip = math.degrees(math.acos(1 / (1 + alt)))
    y = (1 - 2 * limb) * math.tan(math.radians(fov) / 2) * shape
    return Camera(lat, lon, alt, head, -dip - math.degrees(math.atan(y)), roll, fov)


_FN = None


def _rows(a):
    return _FN(*a)


def rows(fn, n, cores=None):
    """Runs fn(y0, y1) for strips of n rows on several cores and joins what they return."""
    global _FN
    _FN = fn
    cores = cores or min(12, os.cpu_count() or 1)
    e = np.linspace(0, n, max(1, min(n, cores * 3)) + 1).astype(int)
    with get_context('fork').Pool(cores) as pool:
        parts = pool.map(_rows, [(int(a), int(b)) for a, b in zip(e, e[1:])], 1)
    if isinstance(parts[0], tuple):
        return tuple(np.concatenate(p) for p in zip(*parts))
    return np.concatenate(parts)


def _job(a):
    return a[0], strip(_VIEW, *a[1:])


_VIEW = None


def render(view, W, H, ss=2, cores=None):
    """The whole picture, linear light, H x W x 3."""
    global _VIEW
    _VIEW = view
    cores = cores or min(12, os.cpu_count() or 1)
    edges = np.linspace(0, H, max(1, H // 24) + 1).astype(int)
    jobs = [(i, W, H, ss, int(a), int(b)) for i, (a, b) in enumerate(zip(edges, edges[1:]))]
    with get_context('fork').Pool(cores) as pool:
        parts = dict(pool.imap_unordered(_job, jobs))
    return np.concatenate([parts[i] for i in range(len(jobs))])


def tone(img, gain=1., contrast=1.):
    """Linear light to 0..1 for the screen: a soft shoulder, so that clouds keep their shading."""
    x = np.maximum(img * gain, 0)
    top = x.max(-1, keepdims=True)
    x = x * np.where(top > .6, (.6 + .4 * np.tanh((top - .6) / .55)) / np.maximum(top, 1e-6), 1)
    x = np.clip(x, 0, 1) ** (1 / 2.2)
    return np.clip((x - .5) * contrast + .5, 0, 1) if contrast != 1 else x


class Map:
    """A latitude/longitude grid with bilinear samples."""

    def __init__(self, a, lat0, lat1, lon0, lon1):
        self.a = a.astype(F)
        self.lat1, self.lon0 = lat1, lon0
        self.ky, self.kx = a.shape[0] / (lat1 - lat0), a.shape[1] / (lon1 - lon0)

    def __call__(self, P):
        lat = np.degrees(np.arcsin(np.clip(P[..., 2], -1, 1)))
        lon = np.degrees(np.arctan2(P[..., 1], P[..., 0]))
        y = np.clip((self.lat1 - lat) * self.ky - .5, 0, self.a.shape[0] - 1.001)
        x = np.clip((lon - self.lon0) * self.kx - .5, 0, self.a.shape[1] - 1.001)
        i, j = y.astype(np.int32), x.astype(np.int32)
        v, u = (y - i).astype(F), (x - j).astype(F)
        if self.a.ndim == 3:
            v, u = v[..., None], u[..., None]
        a = self.a
        return (a[i, j] * (1 - u) + a[i, j + 1] * u) * (1 - v) + (a[i + 1, j] * (1 - u) + a[i + 1, j + 1] * u) * v


def frame(P):
    """East and north at the points of the unit sphere."""
    e = np.stack([-P[..., 1], P[..., 0], np.zeros_like(P[..., 0])], -1)
    e /= np.linalg.norm(e, axis=-1, keepdims=True) + 1e-9
    return e, np.cross(P, e)
