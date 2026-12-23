#!/usr/bin/env python3
"""Pack the pictures of the cargo-built stations for the game.

    python3 art/stations/render.py    first: draws the pictures, about a minute
    python3 art/pack_stations.py      needs numpy and Pillow

Writes one image for each stage of building, frontend/art/station_art_25.png, _50, _75 and _100,
and frontend/art/StationArtTable.inc (where each picture is). The build embeds them in eos-modern.
"""
import importlib.util
import sys
from multiprocessing import Pool
from pathlib import Path
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
OUT = HERE.parent / 'frontend/art'


def load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


P, T = load('pack', HERE / 'pack.py'), load('stations', HERE / 'stations/render.py')
PAD, WIDTH = P.PAD, 2048


def path(key, stage):
    return HERE / 'stations/pictures' / f'{T.picture(key, stage)}.png'


def pack(stage):
    """One stage's image; its size and table rows."""
    parts = []
    for key in T.STATIONS:
        a = np.asarray(Image.open(path(key, stage)).convert('RGBA'), np.float32) / 255
        a = (np.clip(P.bleed(a, 4), 0, 1) * 255 + .5).astype(np.uint8)
        drawn = a[..., 3] > 0
        ys, xs = np.nonzero(drawn.any(1))[0], np.nonzero(drawn.any(0))[0]
        x0, x1, y0, y1 = xs[0], xs[-1] + 1, ys[0], ys[-1] + 1
        cut = np.pad(a[y0:y1, x0:x1], ((PAD, PAD), (PAD, PAD), (0, 0)), mode='edge')
        parts.append((key, x0, y0, cut))
    parts.sort(key=lambda s: -s[3].shape[0])        # shelves of nearly equal height
    x = y = shelf = 0
    rows, at = [], []
    for key, left, top, a in parts:
        h, w = a.shape[:2]
        if x + w > WIDTH:
            x, y, shelf = 0, y + shelf, 0
        at.append((x, y, a))
        rows.append((T.STATIONS[key][0], stage, x + PAD, y + PAD, w - 2 * PAD, h - 2 * PAD, left, top))
        x, shelf = x + w, max(shelf, h)
    sheet = np.zeros((y + shelf, WIDTH, 4), np.uint8)
    for x, y, a in at:
        sheet[y:y + a.shape[0], x:x + a.shape[1]] = a
    file = OUT / f'station_art_{stage * 25}.png'
    Image.fromarray(sheet).save(file, optimize=True)
    print(f'{file.name}: {len(rows)} pictures, {WIDTH}x{sheet.shape[0]}, {file.stat().st_size // 1024} KB')
    return sheet.shape[0], rows


def main():
    drawn = (HERE / 'stations/render.py').stat().st_mtime
    for key in T.STATIONS:
        for stage in (1, 2, 3, 4):
            if not path(key, stage).exists() or path(key, stage).stat().st_mtime < drawn:
                sys.exit(f'{path(key, stage).name} is missing or older than render.py: run art/stations/render.py first')
    with Pool(4) as p:
        sheets = p.map(pack, (1, 2, 3, 4), 1)
    with open(OUT / 'StationArtTable.inc', 'w', newline='\n') as f:
        f.write('// Written by art/pack_stations.py; do not edit.\n'
                f'constexpr float kSheetWidth = {WIDTH}.0f;\n'
                '// one image for each stage of building\n'
                f'constexpr float kSheetHeight[] = {{{", ".join(f"{h}.0f" for h, _ in sheets)}}};\n'
                f'constexpr float kPicturePx = {T.N * T.PX}.0f;\n'
                '// station class, stage, x, y, width, height (px in the image), left, top (px in the picture)\n'
                'constexpr Entry kEntries[] = {\n')
        for r in sorted(r for _, rows in sheets for r in rows):
            f.write('    {%d, %d, %d, %d, %d, %d, %d, %d},\n' % r)
        f.write('};\n')


if __name__ == '__main__':
    main()
