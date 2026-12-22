#!/usr/bin/env python3
"""Pack the module art for the game.

    python3 art/pack.py      needs numpy and Pillow; run after changing the art

Renders every module in art/round3/render.py at 64 px per cell, in each state and rotation,
and writes frontend/art/module_art.png (one image) and frontend/art/ModuleArtTable.inc (where
each sprite is). The build embeds the image in eos-modern. A module that is not in the
renderer's MODULES has no sprite, and the game draws its plain coloured cells instead.
"""
import importlib.util
from multiprocessing import Pool
from pathlib import Path
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
OUT = HERE.parent / 'frontend/art'
_s = importlib.util.spec_from_file_location('round3', HERE / 'round3/render.py')
M = importlib.util.module_from_spec(_s)
_s.loader.exec_module(M)
PX, PAD, WIDTH = 64, 8, 2048
STATE = {'on': 0, 'research': 0, 'commerce': 1, 'off': 2}


def bleed(a, n):
    """Carry colour n pixels into the transparent area, so filtering makes no dark fringe."""
    c, known = a[..., :3].copy(), a[..., 3] > .02
    for _ in range(n):
        s, w = np.zeros_like(c), np.zeros(known.shape, np.float32)
        for d in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            k = np.roll(known, d, (0, 1))
            s += np.roll(c, d, (0, 1)) * k[..., None]
            w += k
        new = ~known & (w > 0)
        c[new] = s[new] / w[new][:, None]
        known = known | new
    return np.concatenate([c, a[..., 3:]], -1)


def render(job):
    key, state = job
    st = M.style(state)
    b = M.MODULES[key][2](st)
    out = []
    for k in range(4):
        a = M.scale(*M.lit(b.rotated(k), st, True if state == 'off' else None), st.S, PX)
        h, w = a.shape[0] // PX, a.shape[1] // PX
        cells = sum(1 << (4 * r + c) for r in range(h) for c in range(w)
                    if (a[r * PX:(r + 1) * PX, c * PX:(c + 1) * PX, 3] > .05).any())
        # docking faces touch the edge, so the border repeats the edge pixels
        a = np.pad(a, ((PAD, PAD), (PAD, PAD), (0, 0)), mode='edge')
        out.append((M.MODULES[key][0], STATE[state], k, w, h, cells, (np.clip(bleed(a, 4), 0, 1) * 255 + .5).astype(np.uint8)))
    return out


def main():
    jobs = [(k, s) for k in M.MODULES for s in M.MODULES[k][3]]
    jobs.sort(key=lambda j: j[0] != 'shuttleport')
    with Pool(8) as p:
        got = [x for r in p.imap_unordered(render, jobs, 1) for x in r]
    got.sort(key=lambda s: (-s[4], -s[3], s[:3]))        # shelves of equal height
    x = y = shelf = 0
    rows, at = [], []
    for s in got:
        h, w = s[6].shape[:2]
        if x + w > WIDTH:
            x, y, shelf = 0, y + shelf, 0
        at.append((x, y, s[6]))
        rows.append((*s[:3], x + PAD, y + PAD, *s[3:6]))
        x, shelf = x + w, max(shelf, h)
    sheet = np.zeros((y + shelf, WIDTH, 4), np.uint8)
    for x, y, a in at:
        sheet[y:y + a.shape[0], x:x + a.shape[1]] = a
    OUT.mkdir(parents=True, exist_ok=True)
    Image.fromarray(sheet).save(OUT / 'module_art.png', optimize=True)
    with open(OUT / 'ModuleArtTable.inc', 'w', newline='\n') as f:
        f.write('// Written by art/pack.py; do not edit.\n'
                f'constexpr float kSheetWidth = {WIDTH}.0f, kSheetHeight = {sheet.shape[0]}.0f, kCellPx = {PX}.0f;\n'
                '// module, state (0 on or Research, 1 Commerce, 2 Inactive), rotation, x, y (px),\n'
                '// width, height (cells), cells drawn on (bit 4 * row + column, from the top left)\n'
                'constexpr Entry kEntries[] = {\n')
        for r in sorted(rows):
            f.write('    {%d, %d, %d, {%d, %d, %d, %d, 0x%04X}},\n' % r)
        f.write('};\n')
    print(f'{len(rows)} sprites, {WIDTH}x{sheet.shape[0]}, {(OUT / "module_art.png").stat().st_size // 1024} KB')


if __name__ == '__main__':
    main()
