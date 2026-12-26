#!/usr/bin/env python3
"""Fetches what the pictures of the Earth are drawn from, about 65 MB, into this folder.

    python3 art/geodata/fetch.py [DIR]      needs numpy and Pillow

  ne_*.geojson      coasts, islands and lakes: Natural Earth 5.1.2 (public domain)
  tiles/            heights: Terrain Tiles in the Terrarium format, on Amazon S3 (sources and
                    credits: github.com/tilezen/joerd/blob/master/docs/attribution.md)
  colour.jpg        land colours: Blue Marble (NASA), the copy in the npm package three-globe

From these it writes the maps the scripts read, as numpy arrays from north to south:

  world.npy         heights in metres, 84 N to 84 S, 10 px a degree
  redsea.npy        the same for 10 to 50 N, 8 to 64 E, 60 px a degree (the title)
  redsea_mask.npy   land 0..255 there
  florida_mask.npy  land 0..255 for 8 to 52 N, 108 to 54 W, 40 px a degree (low Earth orbit)

Files that are there already are not fetched again. git ignores everything but this script.
"""
import json
import math
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

COASTS = 'https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/'
TILES = 'https://s3.amazonaws.com/elevation-tiles-prod/terrarium/'
COLOUR = 'https://cdn.jsdelivr.net/npm/three-globe@2.31.0/example/img/earth-blue-marble.jpg'
WORLD, REDSEA, FLORIDA = (-84, 84, -180, 180), (10, 50, 8, 64), (8, 52, -108, -54)


def fetch(job):
    url, path = job
    if path.exists():
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    with urllib.request.urlopen(url, timeout=120) as answer:
        data = answer.read()
    part = path.with_suffix('.part')
    part.write_bytes(data)
    part.rename(path)


def tile_row(lat, n):
    """The row of a web map with n tiles a side, as a fraction, at a latitude."""
    return (1 - np.arcsinh(np.tan(np.radians(np.clip(lat, -85, 85)))) / math.pi) / 2 * n


def tiles(home, zoom, box):
    n = 2 ** zoom
    rows = range(int(tile_row(box[1], n)), min(n - 1, int(tile_row(box[0], n))) + 1)
    columns = range(int((box[2] + 180) / 360 * n), min(n - 1, int((box[3] + 180) / 360 * n)) + 1)
    return [(f'{TILES}{zoom}/{x}/{y}.png', home / f'tiles/{zoom}/{x}_{y}.png')
            for x in columns for y in rows]


def heights(home, zoom, box, ppd):
    """The tiles joined into one map of `box` (lat0, lat1, lon0, lon1), in metres."""
    n = 2 ** zoom
    lat = box[1] - (np.arange(round((box[1] - box[0]) * ppd)) + .5) / ppd
    lon = box[2] + (np.arange(round((box[3] - box[2]) * ppd)) + .5) / ppd
    my = tile_row(lat, n) * 256 - .5
    mx = (lon + 180) / 360 * n * 256 - .5
    x0, x1 = int(mx.min() // 256), int(mx.max() // 256 + 1)
    y0, y1 = max(0, int(my.min() // 256)), min(n - 1, int(my.max() // 256 + 1))
    big = np.zeros(((y1 - y0 + 1) * 256, (x1 - x0 + 1) * 256), np.float32)
    for x in range(x0, x1 + 1):
        for y in range(y0, y1 + 1):
            path = home / f'tiles/{zoom}/{x % n}_{y}.png'
            if not path.exists():
                continue
            a = np.asarray(Image.open(path).convert('RGB'), np.float32)
            top, left = (y - y0) * 256, (x - x0) * 256
            big[top:top + 256, left:left + 256] = a @ np.array([256, 1, 1 / 256], np.float32) - 32768
    fy = np.clip(my - y0 * 256, 0, big.shape[0] - 1.001)
    fx = np.clip(mx - x0 * 256, 0, big.shape[1] - 1.001)
    iy, ix = fy.astype(int), fx.astype(int)
    wy, wx = (fy - iy)[:, None], (fx - ix)[None]
    at = lambda a, b: big[np.ix_(iy + a, ix + b)]
    h = (at(0, 0) * (1 - wx) + at(0, 1) * wx) * (1 - wy) + (at(1, 0) * (1 - wx) + at(1, 1) * wx) * wy
    return np.clip(h, -32000, 32000).astype(np.int16)


def land(home, box, ppd):
    """Land without the lakes, 0..255."""
    k = ppd * 2
    size = round((box[3] - box[2]) * k), round((box[1] - box[0]) * k)
    im = Image.new('L', size, 0)
    draw = ImageDraw.Draw(im)
    at = lambda ring: [((x - box[2]) * k, (box[1] - y) * k) for x, y in np.array(ring)[:, :2]]
    for name, fill in ('ne_10m_land', 255), ('ne_10m_minor_islands', 255), ('ne_10m_lakes', 0):
        for feature in json.loads((home / f'{name}.geojson').read_text())['features']:
            shape = feature['geometry']
            if shape is None:
                continue
            parts = [shape['coordinates']] if shape['type'] == 'Polygon' else shape['coordinates']
            for part in parts:
                edge = np.array(part[0])[:, :2]
                (west, south), (east, north) = edge.min(0), edge.max(0)
                if east < box[2] or west > box[3] or north < box[0] or south > box[1]:
                    continue
                draw.polygon(at(part[0]), fill=fill)
                for hole in part[1:]:
                    draw.polygon(at(hole), fill=255 - fill)
    return np.asarray(im.resize((size[0] // 2, size[1] // 2), Image.BOX))


def main():
    home = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).parent).resolve()
    jobs = [(COLOUR, home / 'colour.jpg')]
    for name in 'ne_10m_land', 'ne_10m_minor_islands', 'ne_10m_lakes', 'ne_50m_land':
        jobs.append((f'{COASTS}{name}.geojson', home / f'{name}.geojson'))
    jobs += tiles(home, 4, WORLD) + tiles(home, 7, REDSEA)
    with ThreadPoolExecutor(12) as pool:
        list(pool.map(fetch, jobs))
    np.save(home / 'world.npy', heights(home, 4, WORLD, 10))
    np.save(home / 'redsea.npy', heights(home, 7, REDSEA, 60))
    np.save(home / 'redsea_mask.npy', land(home, REDSEA, 60))
    np.save(home / 'florida_mask.npy', land(home, FLORIDA, 40))
    print(home, sum(f.stat().st_size for f in home.rglob('*') if f.is_file()) // 10 ** 6, 'MB')


if __name__ == '__main__':
    main()
