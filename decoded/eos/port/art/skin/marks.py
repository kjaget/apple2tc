"""The icons, and what lies behind the pages of the looks. The letters of the name are in name.py.

python3 marks.py OUTDIR [GEODIR]

  OUTDIR/icons.png, icons.inc          64 px each
  OUTDIR/flightdeck_page.png           painted metal
  OUTDIR/missioncontrol_page.png       the map of the world on the big board
"""
import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ART = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ART / 'backdrops'))
import style

out, geo = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else ART / 'geodata'
K = 16  # texels of the drawing per unit; icons are 24 x 24 units, 64 px in the image

ICONS = {}


def icon(f):
    im = Image.new('L', (24 * K, 24 * K), 0)
    d = ImageDraw.Draw(im)

    class P:
        def poly(s, *p, v=255): d.polygon([(x * K, y * K) for x, y in p], fill=v)
        def rect(s, a, b, c, e, r=0, v=255): d.rounded_rectangle([a * K, b * K, c * K - 1, e * K - 1], r * K, fill=v)
        def disc(s, x, y, r, v=255): d.ellipse([(x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K], fill=v)
        def line(s, *p, w=2., v=255):
            q = [(x * K, y * K) for x, y in p]
            d.line(q, fill=v, width=round(w * K), joint='curve')
            for x, y in (q[0], q[-1]): d.ellipse([x - w * K / 2, y - w * K / 2, x + w * K / 2, y + w * K / 2], fill=v)
        def arc(s, x, y, r, a, b, w=2., v=255, ry=None):
            ry = ry or r
            n = 60
            s.line(*[(x + r * math.cos(math.radians(a + (b - a) * i / n)), y + ry * math.sin(math.radians(a + (b - a) * i / n))) for i in range(n + 1)], w=w, v=v)
    f(P())
    ICONS[f.__name__] = im.resize((64, 64), Image.BOX)


@icon
def station(p):
    p.rect(9, 9, 15, 15, 1); p.rect(10.6, 3, 13.4, 21); p.rect(5, 10.9, 19, 13.1)
    p.rect(1, 6, 5, 18, .5); p.rect(19, 6, 23, 18, .5)
    for y in (9.6, 13.6): p.rect(1, y, 5, y + .8, v=0); p.rect(19, y, 23, y + .8, v=0)
@icon
def balance(p):
    p.rect(11, 4, 13, 20); p.rect(6, 19, 18, 21, .8); p.line((4, 7), (20, 7), w=1.8); p.disc(12, 4.6, 1.9)
    p.poly((0.8, 14), (8.2, 14), (6.8, 17), (2.2, 17)); p.poly((15.8, 14), (23.2, 14), (21.8, 17), (17.2, 17))
    p.line((4.5, 7), (1.6, 14), w=.9); p.line((4.5, 7), (7.4, 14), w=.9); p.line((19.5, 7), (16.6, 14), w=.9); p.line((19.5, 7), (22.4, 14), w=.9)
@icon
def commerce(p):
    p.poly((12, 2), (21, 6.8), (12, 11.6), (3, 6.8)); p.poly((2.6, 8.4), (11.2, 13), (11.2, 22), (2.6, 17.4)); p.poly((21.4, 8.4), (12.8, 13), (12.8, 22), (21.4, 17.4))
@icon
def research(p):
    p.rect(8, 2, 16, 4.2, .8); p.poly((9.4, 4), (14.6, 4), (14.6, 9.5), (21, 19.5), (19.6, 22), (4.4, 22), (3, 19.5), (9.4, 9.5))
    p.poly((11.1, 4.5), (12.9, 4.5), (12.9, 10), (15.4, 14), (8.6, 14), (11.1, 10), v=0); p.disc(10, 17.6, 1.2, v=0); p.disc(14, 19, .9, v=0)
@icon
def probes(p):
    p.arc(9, 9, 8, 20, 160 + 90, w=0.01); p.poly((2, 9.5), (14.5, 22), (15.6, 19), (15.2, 15), (12.6, 11.4), (9, 8.8), (5, 8.4))
    p.line((9.6, 14.4), (16.6, 7.4), w=1.6); p.disc(17, 7, 2.1); p.arc(17, 7, 5, -80, -10 + 0, w=1.4); p.poly((3, 16), (8, 21), (2, 22))
@icon
def standings(p):
    p.rect(9, 6, 15, 21); p.rect(2, 11, 8.2, 21); p.rect(15.8, 14, 22, 21); p.poly((12, 0.6), (13.1, 3), (15.6, 3.2), (12, 5.2), (8.4, 3.2), (10.9, 3))
@icon
def shuttle(p):
    p.poly((12, 1), (13.8, 4), (14.4, 11), (20.6, 18.6), (20.6, 20.4), (14, 20.4), (14, 22), (10, 22), (10, 20.4), (3.4, 20.4), (3.4, 18.6), (9.6, 11), (10.2, 4))
    p.rect(11.3, 13, 12.7, 20, v=0)
@icon
def crew(p):
    p.disc(12, 7, 4.4); p.rect(4, 13, 20, 26, 6)
@icon
def life(p):
    p.poly((12, 1.5), (18.4, 11), (5.6, 11)); p.disc(12, 15, 7.2); p.arc(12, 15, 4.2, 20, 80, w=1.6, v=0)
@icon
def galley(p):
    for x in (4, 6.4, 8.8): p.line((x, 3), (x, 8), w=1.3)
    p.rect(3.35, 7.4, 9.45, 10.4, 1.4); p.rect(5.4, 9, 7.4, 22, .9); p.poly((15, 2), (19.6, 5), (19.6, 13), (15, 13)); p.rect(16.4, 12, 18.6, 22, .9)
@icon
def power(p):
    p.poly((14, 1), (4, 13.4), (10.6, 13.4), (9, 23), (20, 9.8), (13, 9.8))
@icon
def tons(p):
    p.poly((6, 9), (18, 9), (21, 22), (3, 22)); p.arc(12, 6, 3, 0, 360, w=2)
@icon
def news(p):
    p.disc(12, 9, 2.4); p.poly((11, 10), (13, 10), (16, 22), (8, 22))
    p.arc(12, 9, 5.8, -40, 40, w=1.8); p.arc(12, 9, 5.8, 140, 220, w=1.8); p.arc(12, 9, 9.4, -40, 40, w=1.8); p.arc(12, 9, 9.4, 140, 220, w=1.8)
@icon
def book(p):
    p.poly((1.5, 4), (7, 3), (11.4, 5), (11.4, 21), (7, 19), (1.5, 20)); p.poly((22.5, 4), (17, 3), (12.6, 5), (12.6, 21), (17, 19), (22.5, 20))
@icon
def save(p):
    p.poly((2, 2), (18, 2), (22, 6), (22, 22), (2, 22)); p.rect(6, 2, 16, 8.4, v=0); p.rect(12, 3, 14.4, 7.4); p.disc(12, 15, 3.6, v=0)
@icon
def next(p):
    p.poly((2, 3), (12, 12), (2, 21)); p.poly((12, 3), (22, 12), (12, 21))
@icon
def rotate(p):
    p.arc(12, 12, 8, -60, 210, w=2.6); p.poly((10.5, 0), (18.5, 4.2), (11.5, 9.6))
@icon
def arrow(p):
    p.poly((12, 4), (21.5, 19), (2.5, 19))
@icon
def plus(p):
    p.rect(10.4, 3, 13.6, 21); p.rect(3, 10.4, 21, 13.6)
@icon
def alert(p):
    p.poly((12, 1.5), (23.2, 21.5), (.8, 21.5)); p.poly((10.6, 8), (13.4, 8), (12.8, 15.4), (11.2, 15.4), v=0); p.disc(12, 18.2, 1.4, v=0)
@icon
def orbit(p):
    p.disc(12, 12, 5.4)
    q = [(12 + 11 * math.cos(t) * math.cos(-.45) - 3.8 * math.sin(t) * math.sin(-.45), 12 + 11 * math.cos(t) * math.sin(-.45) + 3.8 * math.sin(t) * math.cos(-.45)) for t in np.linspace(-.35, math.pi + .35, 60)]
    p.line(*q, w=2.6, v=0); p.line(*q, w=1.3); p.line(*[(24 - x, 24 - y) for x, y in q[2:12]], w=1.3); p.line(*[(24 - x, 24 - y) for x, y in q[-12:-2]], w=1.3); p.disc(21.4, 8.6, 1.9)
@icon
def lock(p):
    p.rect(4, 10, 20, 22, 1.6); p.arc(12, 10, 5, 180, 360, w=2.4); p.disc(12, 15, 1.8, v=0); p.rect(11.2, 15, 12.8, 19, v=0)
@icon
def ads(p):
    p.poly((2, 9), (8, 9), (18, 3), (18, 21), (8, 15), (2, 15)); p.rect(5, 15, 9, 22, 1); p.arc(17, 12, 5, -50, 50, w=2)
@icon
def coin(p):
    p.disc(12, 12, 10.5); p.disc(12, 12, 8, v=0); p.disc(12, 12, 6.8); p.rect(11, 7.4, 13, 16.6, v=0)
@icon
def flag(p):
    p.rect(4, 2, 6.2, 22, 1); p.poly((7, 3), (21, 3), (17, 8), (21, 13), (7, 13))

@icon
def gear(p):
    for a in np.linspace(0, 2 * math.pi, 8, endpoint=False):
        c, s_ = math.cos(a), math.sin(a)
        p.poly(*[(12 + x * c - y * s_, 12 + x * s_ + y * c) for x, y in ((6, -2.6), (11, -1.8), (11, 1.8), (6, 2.6))])
    p.disc(12, 12, 8); p.disc(12, 12, 3.4, v=0)
@icon
def exit(p):
    p.arc(12, 13, 8.6, -55, 235, w=2.6); p.rect(10.7, 1.6, 13.3, 12.4, 1.2)
@icon
def folder(p):
    p.poly((1.5, 4), (9, 4), (11.4, 7), (22.5, 7), (22.5, 21), (1.5, 21)); p.rect(3.4, 9.6, 20.6, 10.8, v=0)

@icon
def enhance(p):
    for y in (2, 9.2):
        p.poly((12, y), (21.6, y + 9), (21.6, y + 12.6), (12, y + 4.6), (2.4, y + 12.6), (2.4, y + 9))
@icon
def breakthrough(p):
    # A star with four long rays and four short ones.
    q = []
    for i in range(16):
        a = math.pi * i / 8 - math.pi / 2
        r = 11.6 if i % 4 == 0 else 7.2 if i % 4 == 2 else 3.7
        q.append((12 + r * math.cos(a), 12 + r * math.sin(a)))
    p.poly(*q)
@icon
def atom(p):
    p.disc(12, 12, 2.6)
    for turn in (0, 60, 120):
        c, s_ = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        q = [(12 + 10.6 * math.cos(t) * c - 4.1 * math.sin(t) * s_, 12 + 10.6 * math.cos(t) * s_ + 4.1 * math.sin(t) * c) for t in np.linspace(0, 2 * math.pi, 80)]
        p.line(*q, w=1.35)
@icon
def vault(p):
    p.rect(1.5, 2, 22.5, 20, 2); p.rect(3.7, 4.2, 20.3, 17.8, 1, v=0); p.rect(4, 19, 7.4, 22.4); p.rect(16.6, 19, 20, 22.4)
    p.disc(12, 11, 5.2); p.disc(12, 11, 3.2, v=0); p.disc(12, 11, 1.5)
    for a in (45, 135, 225, 315):
        c, s_ = math.cos(math.radians(a)), math.sin(math.radians(a)); p.line((12 + 2.2 * c, 11 + 2.2 * s_), (12 + 6.6 * c, 11 + 6.6 * s_), w=1.3)
@icon
def loan(p):
    p.rect(1, 3, 23, 15, 1.2); p.rect(2.8, 4.8, 21.2, 13.2, .4, v=0); p.disc(12, 9, 3.1); p.disc(5.4, 9, 1); p.disc(18.6, 9, 1)
    p.rect(3, 16.6, 21, 18.4, .6); p.rect(5, 20, 19, 21.8, .6)
@icon
def trade(p):
    p.poly((1.5, 7.4), (8.6, 1.4), (8.6, 5.2), (21, 5.2), (21, 9.6), (8.6, 9.6), (8.6, 13.4))
    p.poly((22.5, 16.6), (15.4, 10.6), (15.4, 14.4), (3, 14.4), (3, 18.8), (15.4, 18.8), (15.4, 22.6))
@icon
def sponsor(p):
    p.poly((6.4, 13), (11.4, 15), (9, 23), (7, 20), (3.4, 20.4)); p.poly((17.6, 13), (12.6, 15), (15, 23), (17, 20), (20.6, 20.4))
    q = []
    for i in range(24):
        a = 2 * math.pi * i / 24; r = 8.6 if i % 2 == 0 else 7.2
        q.append((12 + r * math.cos(a), 9 + r * math.sin(a)))
    p.poly(*q); p.disc(12, 9, 5, v=0); p.disc(12, 9, 3.4)

@icon
def lifter(p):
    p.poly((12, .6), (15, 3.6), (16.4, 7.4), (7.6, 7.4), (9, 3.6)); p.rect(7.6, 8.2, 16.4, 18.4, .4); p.rect(9.6, 10, 14.4, 16.6, .4, v=0)
    p.rect(8.2, 19, 15.8, 20.6, .3); p.poly((8.4, 21), (11.2, 21), (11.8, 23.6), (7.6, 23.6)); p.poly((12.8, 21), (15.6, 21), (16.4, 23.6), (12.2, 23.6))
    p.rect(1, 12.4, 5.4, 19.6, .3); p.rect(18.6, 12.4, 23, 19.6, .3); p.rect(5, 15.4, 8, 16.6); p.rect(16, 15.4, 19, 16.6)
@icon
def dish(p):
    p.poly((3.2, 5), (15.4, 17.2), (12.6, 18.4), (8.6, 18), (4.9, 15.4), (2.7, 11.6), (2.4, 8)); p.line((9.6, 11), (15.2, 5.4), w=1.5); p.disc(15.8, 4.8, 1.7)
    p.arc(15.8, 4.8, 4.6, -70, 40, w=1.5); p.arc(15.8, 4.8, 7.4, -58, 30, w=1.5); p.poly((8.6, 17), (12.4, 17), (15, 22.6), (4.6, 22.6))
@icon
def clock(p):
    p.disc(12, 12, 10.4); p.disc(12, 12, 8.2, v=0); p.line((12, 6), (12, 12.4), w=2.1); p.line((12, 12.4), (16.2, 14.8), w=2.1)
@icon
def trophy(p):
    p.poly((6, 2), (18, 2), (17.4, 8.6), (14.6, 12.6), (9.4, 12.6), (6.6, 8.6)); p.arc(5.4, 6, 3.4, 60, 280, w=1.7); p.arc(18.6, 6, 3.4, -100, 120, w=1.7)
    p.rect(10.8, 12, 13.2, 17.4); p.rect(7.6, 17, 16.4, 19, .5); p.rect(5.6, 19.4, 18.4, 22.4, .5)
@icon
def find(p):
    p.disc(9.8, 9.8, 7.8); p.disc(9.8, 9.8, 5.5, v=0); p.line((15.4, 15.4), (21.2, 21.2), w=3.6); p.arc(9.8, 9.8, 3.5, 190, 260, w=1.2)
@icon
def chip(p):
    for t in (6.6, 10.9, 15.2):
        p.rect(t, 1, t + 2.2, 23, .5); p.rect(1, t, 23, t + 2.2, .5)
    p.rect(3.6, 3.6, 20.4, 20.4, 1.6, v=0); p.rect(4.6, 4.6, 19.4, 19.4, 1.4); p.rect(7.6, 7.6, 16.4, 16.4, .6, v=0); p.rect(9.2, 9.2, 14.8, 14.8, .4)
@icon
def seed(p):
    p.rect(2, 2, 22, 22, 3.4)
    for x, y in ((7.2, 7.2), (16.8, 7.2), (12, 12), (7.2, 16.8), (16.8, 16.8)): p.disc(x, y, 1.9, v=0)
@icon
def check(p):
    p.line((3.4, 12.8), (9.4, 18.8), (20.8, 6), w=3.6)
@icon
def cross(p):
    p.line((5, 5), (19, 19), w=3.5); p.line((19, 5), (5, 19), w=3.5)
@icon
def mail(p):
    p.rect(1, 4, 23, 20, 1.4); p.line((2.6, 6.2), (12, 13.6), (21.4, 6.2), w=1.7, v=0)
@icon
def globe(p):
    p.disc(12, 12, 10.8); p.disc(12, 12, 9, v=0)
    p.arc(12, 12, 4.4, 0, 360, w=1.6, ry=9.8); p.rect(11.2, 2, 12.8, 22); p.rect(2, 11.2, 22, 12.8)
    for y, w in ((6.6, 8), (17.4, 8)): p.rect(12 - w, y - .8, 12 + w, y + .8)
@icon
def wait(p):
    p.rect(4, 1.4, 20, 4, .8); p.rect(4, 20, 20, 22.6, .8)
    p.poly((5.6, 4.6), (18.4, 4.6), (18.4, 7.4), (13.4, 12), (18.4, 16.6), (18.4, 19.4), (5.6, 19.4), (5.6, 16.6), (10.6, 12), (5.6, 7.4))
    p.poly((7.6, 5.8), (16.4, 5.8), (16.4, 6.8), (7.6, 6.8), v=0); p.poly((12, 14), (15.6, 17.4), (8.4, 17.4), v=0)
@icon
def trend(p):
    p.rect(1.4, 2, 3.6, 22, .5); p.rect(1.4, 19.8, 22.6, 22, .5); p.line((6.4, 16), (11, 10.6), (14.4, 13.4), (20, 6.4), w=2.4)
    p.poly((22, 3.4), (21.4, 10), (15.8, 5))
@icon
def price(p):
    p.poly((2, 2), (12, 2), (22.4, 12.6), (12.8, 22.2), (2, 11.6)); p.disc(6.8, 6.8, 2, v=0)
@icon
def wrench(p):
    p.line((6, 18), (15, 9), w=4.6); p.disc(17, 7, 5.6); p.poly((16.4, 7.6), (18, 0), (24, 0), (24, 6), v=0); p.disc(5.6, 18.4, 3.4); p.disc(5.6, 18.4, 1.3, v=0)
@icon
def pencil(p):
    p.poly((15.4, 3.6), (20.4, 8.6), (9, 20), (4, 15)); p.poly((3.2, 16.4), (7.6, 20.8), (1.8, 22.2)); p.poly((16.6, 2.4), (18.2, .9), (23.1, 5.8), (21.6, 7.4))
@icon
def previous(p):
    p.poly((22, 3), (12, 12), (22, 21)); p.poly((12, 3), (2, 12), (12, 21))

# The sixteen technologies, in the order of the game.
@icon
def energy(p):
    p.disc(7.4, 6.8, 3.7)
    for a in range(120, 391, 45):
        c, s_ = math.cos(math.radians(a)), math.sin(math.radians(a)); p.line((7.4 + 5.2 * c, 6.8 + 5.2 * s_), (7.4 + 6.6 * c, 6.8 + 6.6 * s_), w=1.3)
    p.poly((8.6, 11.6), (23, 11.6), (20.4, 21), (3.4, 21)); p.rect(11, 21, 13, 23.2)
    p.line((3, 16.3), (24, 16.3), w=.9, v=0); p.line((13.4, 11), (9, 22), w=.9, v=0); p.line((18.2, 11), (14.9, 22), w=.9, v=0)
@icon
def sciences(p):
    q = [(12 + 6.6 * math.cos(math.radians(a)), 11.4 + 6.6 * math.sin(math.radians(a))) for a in range(-90, 271, 60)]
    p.line(*q, w=1.7)
    for i, r in ((0, 2.5), (2, 2.9), (4, 2.5)): p.disc(*q[i], r)
    p.line(q[2], (21, 20.6), w=1.7); p.line(q[4], (3, 19.4), w=1.7); p.disc(21, 20.8, 2); p.disc(3, 19.6, 1.8); p.line((9.2, 9.8), (9.2, 13), w=1.4)
@icon
def physics(p):
    p.poly((11, 3), (19.6, 19.4), (2.4, 19.4)); p.poly((11, 7.4), (16, 17.2), (6, 17.2), v=0)
    p.line((0.8, 14.8), (7.4, 11.4), w=1.5)
    for dy in (-2.6, 1, 4.6): p.line((14.8, 11.8), (23, 11.6 + dy), w=1.3)
@icon
def information(p):
    p.rect(2, 2.6, 22, 16.4, 1.6); p.rect(4, 4.6, 20, 14.4, .6, v=0); p.line((6.2, 6.8), (9, 9.4), (6.2, 12), w=1.6); p.rect(10.6, 11, 15.6, 12.6)
    p.poly((4.4, 18.2), (19.6, 18.2), (22.4, 22.2), (1.6, 22.2))
@icon
def communications(p):
    def tilt(x, y): return 12 + (x - y) * .707, 11 + (x + y) * .707
    p.poly(tilt(-2.6, -2.6), tilt(2.6, -2.6), tilt(2.6, 2.6), tilt(-2.6, 2.6))
    for k in (-1, 1):
        p.poly(tilt(k * 4, -2.7), tilt(k * 11.4, -2.7), tilt(k * 11.4, 2.7), tilt(k * 4, 2.7)); p.line(tilt(k * 2, 0), tilt(k * 5, 0), w=1.2)
        p.line(tilt(k * 7.7, -3), tilt(k * 7.7, 3), w=.9, v=0)
    p.arc(9.6, 13.4, 5.4, 100, 170, w=1.5); p.arc(9.6, 13.4, 8.6, 104, 166, w=1.5)
@icon
def entertainment(p):
    p.rect(1.6, 3.4, 22.4, 20.6, 1.4)
    for x in (3.4, 7.55, 11.7, 15.85, 20): p.rect(x - .6, 4.9, x + 1.6, 6.8, .3, v=0); p.rect(x - .6, 17.2, x + 1.6, 19.1, .3, v=0)
    p.rect(3.4, 8.2, 20.6, 15.8, .3, v=0); p.poly((9.8, 8.9), (15.4, 12), (9.8, 15.1))
@icon
def resources(p):
    p.poly((6, 3.6), (18, 3.6), (23, 9.4), (12, 22.4), (1, 9.4))
    for a, b in (((1, 9.6), (23, 9.6)), ((8.4, 9.6), (12, 22)), ((15.6, 9.6), (12, 22)), ((8.4, 9.6), (11.4, 3)), ((15.6, 9.6), (12.6, 3))): p.line(a, b, w=1., v=0)
@icon
def forestry(p):
    p.poly((12, 1), (17.2, 8.2), (6.8, 8.2)); p.poly((12, 5.4), (19.4, 14), (4.6, 14)); p.poly((12, 10.6), (21.6, 20), (2.4, 20)); p.rect(10.4, 19, 13.6, 23.4)
@icon
def agriculture(p):
    p.line((12, 23), (12, 7), w=1.5); p.poly((12, .8), (14.2, 4), (12, 7.4), (9.8, 4))
    for y in (6.4, 11, 15.6):
        for k in (-1, 1): p.poly((12 + k * .9, y + 4.6), (12 + k * 1.6, y + 1.2), (12 + k * 6, y - 1.4), (12 + k * 6, y + 2.2))
@icon
def biology(p):
    t = np.linspace(0, 1, 50); wave = lambda k: [(12 + k * 5.4 * math.cos(math.pi * 2.0 * u), 1.6 + 20.8 * u) for u in t]
    for u in (.06, .17, .33, .44, .56, .67, .83, .94):
        x = 5.4 * math.cos(math.pi * 2.0 * u); p.line((12 - x, 1.6 + 20.8 * u), (12 + x, 1.6 + 20.8 * u), w=1.2)
    p.line(*wave(1), w=2.1); p.line(*wave(-1), w=2.1)
@icon
def pharmaceutics(p):
    p.line((6.6, 17.4), (17.4, 6.6), w=9.4); p.line((8, 9.2), (14.8, 16), w=1.3, v=0); p.line((13.8, 6.8), (17.2, 5.4), w=1.4, v=0)
@icon
def medical(p):
    p.rect(1.8, 1.8, 22.2, 22.2, 4); p.rect(9.6, 5, 14.4, 19, .4, v=0); p.rect(5, 9.6, 19, 14.4, .4, v=0)
@icon
def transport(p):
    def turn(x, y): return 11.6 - (x + y) * .707, 11.6 + (y - x) * .707
    p.poly(*[turn(*q) for q in ((0, -12.6), (2.6, -9), (3.5, -4), (3.5, 5), (-3.5, 5), (-3.5, -4), (-2.6, -9))])
    for k in (-1, 1): p.poly(*[turn(k * x, y) for x, y in ((3.5, -1), (7.4, 4.4), (7.4, 7.6), (3.5, 5))])
    p.disc(*turn(0, -4.6), 1.7, v=0); p.poly(*[turn(*q) for q in ((-2.2, 6.2), (2.2, 6.2), (0, 12.6))])
@icon
def materials(p):
    for x, y in ((6.9, 4), (1.2, 13), (12.6, 13)):
        p.poly((x + 2, y), (x + 8.2, y), (x + 10.2, y + 7.6), (x, y + 7.6)); p.poly((x + 3.2, y + 1.4), (x + 7, y + 1.4), (x + 7.4, y + 2.8), (x + 2.8, y + 2.8), v=0)
@icon
def fabrication(p):
    p.rect(2, 19.4, 14, 22.6, .6); p.disc(8, 16.6, 3.2); p.line((8, 16.6), (6, 7), w=2.7); p.disc(6, 6.6, 2.9); p.disc(6, 6.6, 1, v=0); p.line((6, 6.6), (16, 4), w=2.4); p.disc(16.4, 4.2, 2.2)
    p.line((16.6, 4.4), (18, 9), w=1.6); p.line((18, 9), (15.2, 11), (15.2, 13.4), w=1.5); p.line((18, 9), (20.8, 10), (21.2, 12.6), w=1.5); p.rect(15.4, 15, 22, 21.6, .5)
@icon
def construction(p):
    p.rect(6.2, 3, 9.8, 23); p.rect(1, 5.4, 23, 7.8); p.poly((7, 0.8), (9, .8), (9.8, 5.4), (6.2, 5.4)); p.line((8, 1.6), (21, 5.8), w=.9); p.line((8, 1.6), (2, 5.8), w=.9); p.rect(1, 7, 4.6, 11.4)
    p.line((18, 7), (18, 13), w=1); p.rect(14.4, 13, 21.6, 18.4, .3); p.rect(3.4, 21.4, 12.6, 23.4)
    for y in (9.6, 13.4, 17.2): p.poly((7.1, y), (8.9, y), (8, y + 2.6), v=0)
names = list(ICONS)
sheet = Image.new('RGBA', (8 * 72, -(-len(names) // 8) * 72), (255, 255, 255, 0))
for i, n in enumerate(names):
    a = Image.new('RGBA', (64, 64), (255, 255, 255, 0)); a.putalpha(ICONS[n]); sheet.paste(a, (i % 8 * 72 + 4, i // 8 * 72 + 4))
sheet.save(f'{out}/icons.png', optimize=True)
open(f'{out}/icons.inc', 'w').write('// Written by art/skin/marks.py: 64 px icons, 8 a row, 72 px apart, from (4, 4).\n' + ''.join(f'k{n.capitalize()},\n' for n in names))


# ------------------------------------------------------------ page backgrounds, 1920 x 1080
W, H = 1920, 1080
def noise(k, seed):
    r = np.random.default_rng(seed).normal(size=(H, W))
    q, p = np.fft.fftfreq(H)[:, None], np.fft.fftfreq(W)[None]
    v = np.real(np.fft.ifft2(np.fft.fft2(r) * np.exp(-(q * q + p * p) * (k * 6.28) ** 2 / 2)))
    return (v / v.std()).astype(np.float32)

def seams(img, xs, ys, dark, light, gap=()):
    """Panel lines: a dark groove with a light lip."""
    for x in xs:
        img[:, x:x + 2] *= dark; img[:, x + 2:x + 3] *= light
    for y in ys:
        img[y:y + 2] *= dark; img[y + 2:y + 3] *= light

yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
base = np.array([.205, .230, .240], np.float32)
m = np.ones((H, W, 3), np.float32) * base
m *= (1.10 - .28 * yy / H + .020 * noise(1.0, 1) + .016 * noise(40, 2))[..., None]
seams(m, (236, 612, 1106, 1502), (300, 772), .52, 1.22)
style.save(np.floor(np.clip(m, 0, 1) * 255) / 255, f'{out}/flightdeck_page.png')

# The world on the big board: coasts, a graticule and three passes of an orbit.
S = 2
im = Image.new('RGB', (W * S, H * S), (3, 11, 20)); d = ImageDraw.Draw(im)
px = lambda lon, lat: ((lon + 180) / 360 * W * S, (H * .53 - lat / 180 * W / 2 * 1.02) * S)
for lon in range(-180, 181, 15): d.line([px(lon, -90), px(lon, 90)], fill=(9, 33, 50), width=2)
for lat in range(-90, 91, 15): d.line([px(-180, lat), px(180, lat)], fill=(9, 33, 50) if lat else (16, 62, 88), width=2 if lat else 3)
for ft in json.load(open(f'{geo}/ne_50m_land.geojson'))['features']:
    g = ft['geometry']
    for p in ([g['coordinates']] if g['type'] == 'Polygon' else g['coordinates']):
        q = np.array(p[0])[:, :2]
        if np.hypot(*(q.max(0) - q.min(0))) < 1.6: continue
        d.polygon([px(*v) for v in q], fill=(5, 22, 35)); d.line([px(*v) for v in q], fill=(26, 96, 130), width=3, joint='curve')
for n in range(3):
    pts = []
    for t in np.linspace(0, 1, 500):
        u = t * 2 * math.pi
        lat = math.degrees(math.asin(math.sin(math.radians(51.6)) * math.sin(u)))
        lon = (math.degrees(math.atan2(math.cos(math.radians(51.6)) * math.sin(u), math.cos(u))) - 23 * t - 23 * n + 75) % 360 - 180
        if pts and abs(pts[-1][0] - lon) > 180: d.line([px(*v) for v in pts], fill=(150, 104, 40) if n == 0 else (74, 62, 40), width=4 if n == 0 else 3); pts = []
        pts.append((lon, lat))
    d.line([px(*v) for v in pts], fill=(150, 104, 40) if n == 0 else (74, 62, 40), width=4 if n == 0 else 3)
f = ImageFont.truetype(str(ART.parent / 'frontend/skin/data/fonts/ChakraPetch-Medium.ttf'), 26)
for n, lon, lat in (('KSC', -80.6, 28.5), ('EDW', -117.9, 34.9), ('HSK', 149, -35.4), ('MAD', -4.2, 40.4), ('DKR', -17.5, 14.7)):
    x, y = px(lon, lat); d.rectangle([x - 6, y - 6, x + 6, y + 6], outline=(70, 170, 210), width=2); d.text((x + 14, y - 14), n, font=f, fill=(56, 138, 172))
im = im.resize((W, H), Image.LANCZOS)
im.save(f'{out}/missioncontrol_page.png', optimize=True)
print(len(names), 'icons')
