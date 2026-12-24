#!/usr/bin/env python3
"""Lay two or three sets of pictures side by side, the first being the reference.

    python3 art/compare.py --out DIR --label NAME=ARTDIR --label NAME=ARTDIR [--label NAME=ARTDIR]
                           [--only modules|stations]

An ARTDIR is a port's art directory after both renders. DIR gets pages of modules and of their
rotations, the station mock-ups, each station picture, diff.tsv and index.html.
"""
import argparse
import html
import re
from functools import lru_cache
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

BG, INK, DIM, LINE = (14, 18, 30), (235, 238, 245), (160, 170, 190), (48, 56, 78)
STATES = ('on', 'research', 'commerce', 'off')
STATIONS = ('hospital', 'drydock', 'settlement', 'depot', 'mine', 'catcher', 'materials',
            'fabrication', 'colony', 'explorer')
STAGES = (25, 50, 75, 100)
WIDTH, HEIGHT = 1800, 2000          # limits of a page of modules
PAD, GAP, HEAD = 16, 8, 26


@lru_cache(None)
def font(n, bold=False):
    try:
        return ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', n)
    except OSError:
        return ImageFont.load_default(n)


def load(path):
    return Image.open(path).convert('RGBA') if path.is_file() else None


def canvas(w, h):
    return Image.new('RGBA', (w, h), BG + (255,))


def text(im, xy, s, size=16, fill=INK, bold=False):
    ImageDraw.Draw(im).text(xy, s, font=font(size, bold), fill=fill)


def put(im, picture, x, y, size):
    """The picture at x, y; an empty place of that size with "missing" if there is none."""
    if picture is None:
        d = ImageDraw.Draw(im)
        d.rectangle((x, y, x + size[0] - 1, y + size[1] - 1), outline=LINE)
        text(im, (x + 3, y + 3), 'missing', 12 if size[0] < 80 else 16, DIM)
    else:
        im.alpha_composite(picture, (x, y))


def shrink(picture, size):
    return picture and picture.resize(size, Image.LANCZOS)


def save(im, out, name):
    im.convert('RGB').save(out / name)
    return name


def side_by_side(labels, columns, height):
    """A picture for each label, with the label over it. columns holds (picture, size)."""
    im = canvas(PAD + sum(s[0] + PAD for _, s in columns), HEAD + height + 2 * PAD)
    x = PAD
    for label, (picture, size) in zip(labels, columns):
        text(im, (x, PAD // 2), label, 18, bold=True)
        put(im, picture, x, HEAD + PAD, size)
        x += size[0] + PAD
    return im


def size_of(paths, unit):
    """Width and height in cells, from the first of the pictures that exists."""
    for p in paths:
        if p.is_file():
            w, h = Image.open(p).size
            return max(1, w // unit), max(1, h // unit)
    return 1, 1


def module_block(labels, dirs, slug, states):
    rows, width = [], 0
    for state in states:
        stem = f'{slug}-{state}'
        w, h = size_of([d / 'round3/sprites' / f'{stem}-r0.png' for d in dirs], 128)
        # the two small sizes beside the big one, or below it where three labels do not fit
        beside = PAD + len(dirs) * (226 * w + 2 * GAP + PAD) <= WIDTH
        cw = 226 * w + 2 * GAP if beside else max(128 * w, 98 * w + GAP)
        ch = 128 * h if beside else 192 * h + GAP
        row = canvas(PAD + len(dirs) * (cw + PAD), HEAD + ch + GAP)
        text(row, (PAD, 4), state, 14, DIM)
        x = PAD
        for d in dirs:
            big = load(d / 'round3/sprites' / f'{stem}-r0.png')
            mid = load(d / 'round3/small' / f'{stem}-64.png')
            put(row, big, x, HEAD, (128 * w, 128 * h))
            sx, sy = (x + 128 * w + GAP, HEAD) if beside else (x, HEAD + 128 * h + GAP)
            put(row, mid, sx, sy, (64 * w, 64 * h))
            put(row, shrink(mid, (34 * w, 34 * h)), sx + 64 * w + GAP, sy, (34 * w, 34 * h))
            x += cw + PAD
        rows.append((row, cw))
        width = max(width, row.width)
    number, name = slug.split('-', 1)
    block = canvas(width, 2 * HEAD + PAD + sum(r.height for r, _ in rows))
    ImageDraw.Draw(block).line((PAD, 2, width - PAD, 2), fill=LINE)
    text(block, (PAD, 8), f'{number}  {name.replace("-", " ")}', 18, bold=True)
    # all states of a module have one size, so the columns of the first row serve for all
    for i, label in enumerate(labels):
        text(block, (PAD + i * (rows[0][1] + PAD), HEAD + 8), label, 15, bold=True)
    y = 2 * HEAD + 8
    for row, _ in rows:
        block.alpha_composite(row, (0, y))
        y += row.height
    return block


def rotation_block(labels, dirs, slug, state):
    paths = [[d / 'round3/sprites' / f'{slug}-{state}-r{k}.png' for d in dirs] for k in range(4)]
    cells = [size_of(p, 128) for p in paths]
    gw = sum(64 * w for w, _ in cells) + 3 * GAP
    gh = HEAD + 64 * max(h for _, h in cells)
    across = PAD + len(dirs) * (gw + 2 * PAD) <= WIDTH
    n = len(dirs)
    block = canvas(PAD + (n * (gw + 2 * PAD) if across else gw + PAD),
                   HEAD + PAD + (gh if across else n * (gh + GAP)))
    ImageDraw.Draw(block).line((PAD, 2, block.width - PAD, 2), fill=LINE)
    number, name = slug.split('-', 1)
    title = f'{number}  {name.replace("-", " ")}  ({state})'
    # a narrow block is widened so that its name is not cut off
    need = PAD + int(font(18, True).getlength(title)) + PAD
    if need > block.width:
        wide = canvas(need, block.height)
        wide.alpha_composite(block)
        block = wide
        ImageDraw.Draw(block).line((PAD, 2, need - PAD, 2), fill=LINE)
    text(block, (PAD, 8), title, 18, bold=True)
    for i, (label, d) in enumerate(zip(labels, dirs)):
        x = PAD + (i * (gw + 2 * PAD) if across else 0)
        y = HEAD + PAD + (0 if across else i * (gh + GAP))
        text(block, (x, y), label, 15, bold=True)
        for k, (w, h) in enumerate(cells):
            big = load(paths[k][i])
            put(block, shrink(big, (64 * w, 64 * h)), x, y + HEAD, (64 * w, 64 * h))
            x += 64 * w + GAP
    return block


def pages(blocks, out, prefix):
    """The blocks one under the other, on pages at most HEIGHT high (but for a taller block)."""
    groups, h = [[]], PAD
    for b in blocks:
        if groups[-1] and h + b.height + PAD > HEIGHT:
            groups.append([])
            h = PAD
        groups[-1].append(b)
        h += b.height + PAD
    names = []
    for n, group in enumerate((g for g in groups if g), 1):
        im = canvas(max(b.width for b in group), PAD + sum(b.height + PAD for b in group))
        y = PAD
        for b in group:
            im.alpha_composite(b, (0, y))
            y += b.height + PAD
        names.append(save(im, out, f'{prefix}-{n:02d}.png'))
    return names


def modules(labels, dirs, out):
    found = {}                                          # slug: its states
    for d in dirs:
        for f in (d / 'round3/sprites').glob('*-r[0-3].png'):
            m = re.fullmatch(r'(\d\d-.+)-(on|research|commerce|off)-r[0-3]', f.stem)
            if m:
                found.setdefault(m[1], set()).add(m[2])
    found = {k: sorted(found[k], key=STATES.index) for k in sorted(found)}
    names = pages((module_block(labels, dirs, k, s) for k, s in found.items()), out, 'modules')
    names += pages((rotation_block(labels, dirs, k, s[0]) for k, s in found.items()),
                   out, 'rotations')
    grid = [load(d / 'round3/station-64px.png') for d in dirs]
    size = next((g.size for g in grid if g), (768, 768))
    grid = [(g, g.size if g else size) for g in grid]
    names.append(save(side_by_side(labels, grid, max(s[1] for _, s in grid)), out, 'grid.png'))
    return names


def station_file(key, stage):
    return f'stations/pictures/{key}.png' if stage == 100 else f'stations/pictures/{key}-{stage}.png'


def stations(labels, dirs, out):
    found = {re.sub(r'-(25|50|75)$', '', f.stem)
             for d in dirs for f in (d / 'stations/pictures').glob('*.png')}
    keys = [k for k in STATIONS if k in found] + sorted(found - set(STATIONS))
    names = []
    for key in keys:
        for stage in STAGES:
            columns = [(load(d / station_file(key, stage)), (768, 768)) for d in dirs]
            columns = [(p, p.size if p else s) for p, s in columns]
            im = side_by_side(labels, columns, max(s[1] for _, s in columns))
            names.append(save(im, out, f'station-{key}-{stage}.png'))
    cell, left = 384, 140
    sh = canvas(left + len(dirs) * (cell + PAD), HEAD + PAD + len(keys) * (cell + PAD))
    for i, label in enumerate(labels):
        text(sh, (left + i * (cell + PAD), PAD // 2), label, 18, bold=True)
    for j, key in enumerate(keys):
        y = HEAD + PAD + j * (cell + PAD)
        text(sh, (PAD, y), key, 18, bold=True)
        for i, d in enumerate(dirs):
            p = load(d / station_file(key, 100))
            put(sh, shrink(p, (cell, cell)), left + i * (cell + PAD), y, (cell, cell))
    names.append(save(sh, out, 'stations.png'))
    return names


def difference(a, b):
    if not (a.is_file() and b.is_file()):
        return 'missing'
    a, b = (np.asarray(load(p), np.int16) for p in (a, b))
    return 'size' if a.shape != b.shape else f'{np.abs(a - b).mean():.2f}'


def diff(labels, dirs, out, only):
    patterns = []
    if only != 'stations':
        patterns.append('round3/sprites/*-r[0-3].png')
    if only != 'modules':
        patterns.append('stations/pictures/*.png')
    names = sorted({f.relative_to(d).as_posix() for d in dirs for p in patterns for f in d.glob(p)})
    with open(out / 'diff.tsv', 'w', newline='\n') as f:
        f.write('\t'.join(['picture', *labels[1:]]) + '\n')
        for n in names:
            f.write('\t'.join([n, *(difference(dirs[0] / n, d / n) for d in dirs[1:])]) + '\n')


def index(names, out):
    with open(out / 'index.html', 'w', newline='\n') as f:
        f.write('<!DOCTYPE html>\n<meta charset="utf-8">\n<title>Art comparison</title>\n'
                '<body style="background:#0e121e;color:#ebeef5;font-family:sans-serif">\n')
        for n in names:
            n = html.escape(n)
            f.write(f'<h2>{n}</h2>\n<img src="{n}" alt="{n}">\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--out', required=True, type=Path)
    ap.add_argument('--label', required=True, action='append', metavar='NAME=ARTDIR')
    ap.add_argument('--only', choices=('modules', 'stations'))
    args = ap.parse_args()
    if not 2 <= len(args.label) <= 3 or any('=' not in x for x in args.label):
        ap.error('give --label NAME=ARTDIR two or three times')
    labels, dirs = zip(*(x.split('=', 1) for x in args.label))
    dirs = [Path(d) for d in dirs]
    for d in dirs:
        if not d.is_dir():
            ap.error(f'no directory {d}')
    args.out.mkdir(parents=True, exist_ok=True)
    names = []
    if args.only != 'stations':
        names += modules(labels, dirs, args.out)
    if args.only != 'modules':
        names += stations(labels, dirs, args.out)
    diff(labels, dirs, args.out, args.only)
    index(names, args.out)
    print(f'{len(names)} pictures in {args.out}')


if __name__ == '__main__':
    main()
