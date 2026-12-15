#!/usr/bin/env python3
"""Zero-page use of executed code: which zero-page bytes the instructions that ran use.

    zpuse.py --work DIR [--images FILE] [--sites ZZ]

DIR holds memory images as images.py build writes them: DIR/<id>.ram, .lc and
.acc. Every image that has a .acc is read (or only the ids listed in FILE, one
per line). For each address whose opcode was fetched (the X flag in the access
map, in main RAM and in the language card), the instruction is decoded from the
image and each instruction site is counted once per zero-page byte it uses:

  izy     (zz),Y and izx (zz,X): the pointer byte zz
  ptr_hi  the high byte of a pointer: zz+1 (wrapping in zero page) for izy and izx
  rd      other reads of zz: zp, zpx and zpy operands, except STA, STX and STY
  wr      writes: STA, STX, STY, and the write half of INC, DEC, ASL, LSR, ROL, ROR
  rmw     INC, DEC, ASL, LSR, ROL, ROR (also counted in rd and wr)

zpx and zpy sites count for the base zz only. A site is (image, address), and
for a language-card address the bank is part of it too, so the same address in
bank 1 and bank 2 is two sites. An X-flagged byte whose opcode is illegal, or
whose operand is not stored (I/O), is skipped and counted on stderr.

Output (default): a TSV `zz izy izx ptr_hi rd wr rmw images`, one row per
zero-page address used, sorted by izy+izx descending, then rd+wr descending,
then zz. zz is two hex digits; images is the number of images with a use of zz.

--sites ZZ prints instead a TSV `image addr mnemonic mode` of every site that
uses ZZ (in any column, pointer high bytes included), sorted by image and
address; addr is the 6502 address of the opcode.

Standard library only; uses images (memory layout) and op6502 (decoding).
"""

import argparse
import collections
import os
import sys

import images
import kb
import op6502

FLAG_X = 1
ACC_SIZE = 0x10000
RAM_SIZE = 0x10000
LC_SIZE = 0x4000

ZP_MODES = ('zp', 'zpx', 'zpy')
POINTER_MODES = ('izy', 'izx')
STORES = ('STA', 'STX', 'STY')
RMW = ('INC', 'DEC', 'ASL', 'LSR', 'ROL', 'ROR')
COLUMNS = ('izy', 'izx', 'ptr_hi', 'rd', 'wr', 'rmw')
BANK_ORDER = {None: 0, 1: 1, 2: 2}


def uses_of(inst):
    """The (zero-page byte, column) pairs one instruction contributes to, or [].

    inst is an op6502 instruction whose opcode was fetched and is legal.
    """
    if inst.mode in POINTER_MODES:
        zz = inst.operand
        column = inst.mode
        return [(zz, column), ((zz + 1) & 0xFF, 'ptr_hi')]
    if inst.mode in ZP_MODES:
        zz = inst.operand
        columns = []
        if inst.mnemonic not in STORES:
            columns.append('rd')
        if inst.mnemonic in STORES or inst.mnemonic in RMW:
            columns.append('wr')
        if inst.mnemonic in RMW:
            columns.append('rmw')
        return [(zz, column) for column in columns]
    return []


def read_image(work, image_id):
    """Return (physical layout, access map) of one image; dies if the files are bad."""
    base = os.path.join(work, image_id)
    ram = kb.read_file_or_none(base + '.ram')
    lc = kb.read_file_or_none(base + '.lc')
    acc = kb.read_file_or_none(base + '.acc')
    if ram is None or len(ram) != RAM_SIZE:
        kb.die(f'error: {base}.ram is not a {RAM_SIZE}-byte image', 2)
    if lc is None or len(lc) != LC_SIZE:
        kb.die(f'error: {base}.lc is not a {LC_SIZE}-byte image', 2)
    if acc is None or len(acc) != ACC_SIZE:
        kb.die(f'error: {base}.acc is not a {ACC_SIZE}-byte access map', 2)
    return images.physical(ram, lc), acc


def image_ids(work, path):
    """The ids to read: from FILE if given, else every .acc in work, sorted."""
    if path is None:
        return sorted(name[:-len('.acc')] for name in os.listdir(work)
                      if name.endswith('.acc'))
    ids = []
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            text = line.strip()
            if not text:
                continue
            if not kb.ID_RE.fullmatch(text):
                kb.die(f'error: {path}:{number}: not an image id: {text!r}', 2)
            if not os.path.exists(os.path.join(work, text + '.acc')):
                kb.die(f'error: {path}:{number}: {text}.acc is missing', 2)
            ids.append(text)
    return sorted(set(ids))


def collect(work, ids):
    """Scan the images. Returns (sites, skipped).

    sites is a list of (image, bank, addr, mnemonic, mode, uses) for every site
    that uses some zero-page byte; skipped is (illegal, unstored) counts.
    """
    sites = []
    illegal = 0
    unstored = 0
    for image_id in ids:
        phys, acc = read_image(work, image_id)
        for index in range(ACC_SIZE):
            if not acc[index] & FLAG_X:
                continue
            cpu, bank = images.opcode_location(index)
            inst = op6502.decode(images.CpuView(phys, bank), cpu)
            if not inst.legal:
                illegal += 1
                continue
            if inst.mode in POINTER_MODES or inst.mode in ZP_MODES:
                if images.Layout(bank).index((cpu + 1) & 0xFFFF) is None:
                    unstored += 1
                    continue
            uses = uses_of(inst)
            if uses:
                sites.append((image_id, bank, cpu, inst.mnemonic, inst.mode, uses))
    return sites, (illegal, unstored)


def tally(sites):
    """Return (counts, images_of, site_list) keyed by zero-page byte."""
    counts = collections.defaultdict(collections.Counter)
    images_of = collections.defaultdict(set)
    site_list = collections.defaultdict(list)
    for image_id, bank, addr, mnemonic, mode, uses in sites:
        for zz, column in uses:
            counts[zz][column] += 1
            images_of[zz].add(image_id)
            site_list[zz].append((image_id, bank, addr, mnemonic, mode))
    return counts, images_of, site_list


def print_table(counts, images_of):
    print('\t'.join(('zz',) + COLUMNS + ('images',)))
    rows = []
    for zz in counts:
        c = counts[zz]
        rows.append((zz, c))
    rows.sort(key=lambda row: (-(row[1]['izy'] + row[1]['izx']),
                               -(row[1]['rd'] + row[1]['wr']), row[0]))
    for zz, c in rows:
        values = [f'{zz:02X}'] + [str(c[column]) for column in COLUMNS]
        values.append(str(len(images_of[zz])))
        print('\t'.join(values))


def print_sites(site_list, zz):
    print('\t'.join(('image', 'addr', 'mnemonic', 'mode')))
    entries = sorted(set(site_list.get(zz, [])),
                     key=lambda e: (e[0], e[2], BANK_ORDER[e[1]]))
    for image_id, _bank, addr, mnemonic, mode in entries:
        print('\t'.join((image_id, f'{addr:04X}', mnemonic, mode)))


def parse_zz(text):
    try:
        value = int(text.lstrip('$'), 16)
    except ValueError:
        kb.die(f'error: --sites: expected a hex zero-page address, got {text!r}', 2)
    if not 0 <= value <= 0xFF:
        kb.die('error: --sites: address outside zero page', 2)
    return value


def build_parser():
    parser = argparse.ArgumentParser(
        description='Zero-page bytes used by the executed code of memory images.')
    parser.add_argument('--work', required=True, metavar='DIR',
                        help='directory of images (ID.ram, ID.lc, ID.acc)')
    parser.add_argument('--images', metavar='FILE',
                        help='image ids to read, one per line (default: all with a .acc)')
    parser.add_argument('--sites', metavar='ZZ',
                        help='print the sites that use this zero-page byte instead')
    return parser


def main():
    args = build_parser().parse_args()
    if not os.path.isdir(args.work):
        kb.die(f'error: {args.work}: not a directory', 2)
    ids = image_ids(args.work, args.images)
    sites, (illegal, unstored) = collect(args.work, ids)
    if illegal or unstored:
        print(f'zpuse: skipped {illegal} X-flagged bytes with illegal opcodes and '
              f'{unstored} with an operand that is not stored', file=sys.stderr)
    counts, images_of, site_list = tally(sites)
    if args.sites is not None:
        print_sites(site_list, parse_zz(args.sites))
    else:
        print_table(counts, images_of)
    return 0


if __name__ == '__main__':
    sys.exit(main())
