"""The Earth as a painted globe: real coasts and heights, invented weather."""
import numpy as np

from planet import F, Air, Map, fbm, frame, mix, noise, rgb, step

AIR = Air(line=np.array([.70, .90, 1.0], F) * 1.15, body=np.array([.07, .28, .95], F) * .72,
          veil=np.array([.012, .055, .30], F) * .42, height=.0046, haze=.040,
          haze_col=np.array([.24, .46, .86], F))

DEEP, SEA, SHELF, SHOAL = rgb('#041a45'), rgb('#0a3277'), rgb('#1c68a8'), rgb('#4fb0bf')
ROCK, RUST, OCHRE, SAND = rgb('#45281c'), rgb('#96502a'), rgb('#cf8d49'), rgb('#efcd92')
FIELD, SCRUB = rgb('#2f6a2c'), rgb('#7d8a3f')


class Earth:
    """`land` 0..255, `height` metres and `colour` (sRGB 0..255), all over the same region."""

    def __init__(self, land, height, colour, box, weather, relief=16., dry=1., shoal=1.):
        km = 111.2 / (height.shape[0] / (box[1] - box[0]))  # one cell, north-south
        lat = np.radians(np.linspace(box[1], box[0], height.shape[0], dtype=F))[:, None]
        h = height.astype(F)
        dy, dx = np.gradient(np.maximum(h, -20) / 1000)
        self.slope = Map(np.stack([dx / (km * np.cos(lat)), -dy / km], -1), *box)
        self.land, self.height = Map(land.astype(F) / 255, *box), Map(h, *box)
        c = (colour.astype(F) / 255) ** 2.2
        self.colour = Map(c, *box)
        self.weather, self.relief, self.dry, self.shoal = weather, relief, dry, shoal

    def ground(self, P, sun):
        """Land and sea, lit, without the clouds."""
        e, n = frame(P)
        land = step(.38, .62, self.land(P) + .10 * noise(P * 900))
        g = self.slope(P)
        N = P - (g[..., :1] * e + g[..., 1:] * n) * self.relief
        N /= np.linalg.norm(N, axis=-1, keepdims=True)
        flat = np.clip(P @ sun, 0, 1)
        lit = np.clip(N @ sun, 0, 1)

        c = self.colour(P)
        grey = c @ np.array([.3, .6, .1], F)
        # The desert goes through a painted ramp, from basalt to sand; what grows stays green.
        t = np.clip((grey ** .45 - .36) / .46 + .26 * fbm(P * 150, 5, gain=.6) + .08 * noise(P * 30), 0, 1)
        ramp = mix(mix(np.broadcast_to(ROCK, P.shape), np.broadcast_to(RUST, P.shape), step(0, .40, t)),
                   mix(np.broadcast_to(OCHRE, P.shape), np.broadcast_to(SAND, P.shape), step(.62, 1, t)),
                   step(.30, .72, t))
        green = (step(.70, .92, c[..., 1] / (c[..., 0] + 1e-4) + .05 * noise(P * 260)) * step(.30, .16, grey)
                 * step(.62, .42, c[..., 2] / (c[..., 1] + 1e-4)))
        plant = mix(np.broadcast_to(FIELD, P.shape), np.broadcast_to(SCRUB, P.shape), step(.02, .16, grey))
        green = np.maximum(green, 1 - self.dry)
        plant = plant * (.62 + .38 * self.dry) * (1 + .30 * fbm(P * 90, 4)[..., None])
        c = mix(ramp * .72 + c * np.array([1.10, .90, .68], F) * .28, plant, green)
        bump = np.clip(lit - flat, -.55, .55)
        c = c * (.10 + 1.02 * flat + 1.15 * bump)[..., None].clip(.03)

        depth = -self.height(P)
        depth = depth / self.shoal * (1 + .35 * noise(P * 140)) + (self.shoal > 1) * 5 * noise(P * 300)
        s = mix(np.broadcast_to(SHOAL, P.shape), np.broadcast_to(SHELF, P.shape), step(-6, 14, depth))
        s = mix(s, np.broadcast_to(SEA, P.shape), step(6, 95, depth))
        s = mix(s, np.broadcast_to(DEEP, P.shape), step(300, 2400, depth))
        s = s * (1 + .10 * fbm(P * 60, 3)[..., None]) * (.10 + 1.05 * flat)[..., None]
        return mix(s, c, land), land

    def paint(self, P, V, sun):
        col, land = self.ground(P, sun)
        flat = np.clip(P @ sun, 0, 1)
        # glint: a broad sheen on the sea
        H = V + sun
        H /= np.linalg.norm(H, axis=-1, keepdims=True)
        spec = np.clip((P * H).sum(-1), 0, 1)
        col = col + ((1 - land) * (.32 * spec ** 160 + .10 * spec ** 24) * flat)[..., None] * np.array([1., .93, .78], F)

        d, thick = self.weather(P)
        along = sun - (P @ sun)[..., None] * P
        along /= np.linalg.norm(along, axis=-1, keepdims=True) + 1e-6
        shadow = self.weather(P + along * .0034)[0]
        col = col * (1 - .66 * shadow * (1 - .5 * d))[..., None]
        slope = thick - self.weather(P + along * .0022)[1]
        body = np.clip(.88 + 1.5 * np.clip(slope, -.32, .22), .35, 1.2) * (.22 + 1.05 * flat ** .8)
        white = mix(np.broadcast_to(np.array([.50, .62, .86], F), P.shape),
                    np.broadcast_to(np.array([1., .985, .95], F), P.shape), np.clip(body * 1.15 - .15, 0, 1))
        return mix(col, white * (body * 1.02)[..., None], np.clip(d * 1.12, 0, .97))


def weather(where, seed=0., cells=1., puffs=.0, wind=(.4, .1, 1.)):
    """Cloud cover 0..1: banks, streaks along the wind and fields of small puffs.

    `where(lat, lon)` says how much of it there is, about -.4 (clear) to .4 (overcast)."""
    wind = np.array(wind, F) / np.linalg.norm(wind)

    def cover(P):
        lat = np.degrees(np.arcsin(np.clip(P[..., 2], -1, 1)))
        lon = np.degrees(np.arctan2(P[..., 1], P[..., 0]))
        much = where(lat, lon)
        q = P + seed
        w = np.stack([noise(q * 7 + 3), noise(q * 7 + 9), noise(q * 7 + 15)], -1)
        q = q + .034 * w
        big = fbm(q * 9, 3)
        mid = fbm(q * 34 * cells + .6 * w, 5, gain=.56)
        fine = fbm(q * 190 * cells, 3, gain=.6)
        bank = step(.02, .40, .60 * big + .74 * mid + .20 * fine + much) ** 1.1
        along = q - .86 * (q @ wind)[..., None] * wind
        cirrus = step(.10, .62, .8 * fbm(along * 95, 4, gain=.6) + .45 * big + much * .9) * .55
        small = fbm(P * 430 * cells + 2 * w, 3, gain=.55)
        field = step(-.05, .35, big + .5 * noise(q * 22) + much * .8 + puffs)
        puff = step(.17, .40, small * (.55 + .45 * field)) * field * .95
        thick = np.clip(.60 * big + .74 * mid + .34 * fine + much + .35, 0, 1.6) * (bank > 0) + .5 * puff
        return 1 - (1 - bank) * (1 - cirrus) * (1 - puff), thick

    return cover


def blob(lat, lon, a, o, ra, ro, k):
    return k * np.exp(-((lat - a) / ra) ** 2 - ((lon - o) / ro) ** 2)
