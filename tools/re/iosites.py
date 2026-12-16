#!/usr/bin/env python3
"""Accesses that executed code makes to the Apple II I/O page, $C000-$C0FF.

    iosites.py scan --work DIR [--images FILE]
    iosites.py collect --work DIR --kb KB ID=IMAGE...

DIR holds memory images as images.py build writes them: DIR/<id>.ram, .lc and
.acc. An instruction is a site when its opcode has the X flag in the access map
(main RAM and both language-card banks, as zpuse.py reads them), it is legal,
and its operand is absolute or absolute-indexed (abs, abx, aby) with a base
address in $C000-$C0FF.

scan prints one TSV row per site, with no header, sorted by image and then ram:

  image ram insn io kind access

ram is the address of the opcode, four hex digits, with :1 or :2 for a
language-card bank at $D000-$DFFF. insn is the mnemonic and operand, for example
"LDA $C08C,X". io is the base address of the operand. kind is from the base
address: kbd, kbdstrb, speaker, video, annunc, button, paddle, ptrig, lc,
slotN (N = (io >> 4) & 7 for $C090-$C0FF) or other. An indexed operand in
$C080-$C08F is slot-indexed: X holds slot * 16 there, so it is a card access,
not the language card. access is r, w or rw from the opcode: loads, BIT,
compares and the ALU operations read; STA, STX and STY write; INC, DEC, ASL,
LSR, ROL and ROR read and write. JMP and JSR do neither, so their access is -.

collect merges the scan of every image into KB/iosites.tsv. A row is one
instruction at one place: its disk coordinate (found as oplist.py collect finds
the disk location of a RAM byte, from the ID=IMAGE disks) or, with no coordinate,
its ram. Columns: disk track sector offset ram insn io kind access images timing
comment confidence evidence. images counts the images where the opcode had the
X flag. The hand columns (timing, comment, confidence, evidence) of an existing
row are kept; the row key is the coordinate or ram, and insn. A second run
changes nothing.

Standard library only; uses zpuse (reading images), images (layout), op6502
(decoding), oplist (RAM to disk location), provenance (sector hits), loadmap
(disk registry) and kb.
"""

import argparse
import collections
import os
import sys

import images
import kb
import loadmap
import op6502
import oplist
import provenance
import zpuse

FLAG_X = zpuse.FLAG_X
ACC_SIZE = zpuse.ACC_SIZE
IO_START = 0xC000
IO_END = 0xC0FF
ABS_MODES = {'abs': '', 'abx': ',X', 'aby': ',Y'}
READS = ('LDA', 'LDX', 'LDY', 'BIT', 'CMP', 'CPX', 'CPY', 'ADC', 'SBC', 'AND', 'ORA', 'EOR')
WRITES = ('STA', 'STX', 'STY')
READ_WRITES = ('INC', 'DEC', 'ASL', 'LSR', 'ROL', 'ROR')
KINDS = (
    (0xC000, 0xC00F, 'kbd'),
    (0xC010, 0xC01F, 'kbdstrb'),
    (0xC030, 0xC03F, 'speaker'),
    (0xC050, 0xC057, 'video'),
    (0xC058, 0xC05F, 'annunc'),
    (0xC061, 0xC063, 'button'),
    (0xC064, 0xC067, 'paddle'),
    (0xC070, 0xC07F, 'ptrig'),
    (0xC080, 0xC08F, 'lc'),
)
HEADER = ['disk', 'track', 'sector', 'offset', 'ram', 'insn', 'io', 'kind', 'access',
          'images', 'timing', 'comment', 'confidence', 'evidence']
HAND_COLUMNS = ('timing', 'comment', 'confidence', 'evidence')

Site = collections.namedtuple('Site', 'ram insn io kind access cpu bank')


def access_of(mnemonic):
    """r, w, rw, or - for an instruction that neither reads nor writes its operand."""
    if mnemonic in READS:
        return 'r'
    if mnemonic in WRITES:
        return 'w'
    if mnemonic in READ_WRITES:
        return 'rw'
    return '-'


def kind_of(io, indexed):
    """The kind of an I/O address (section 3.4): from the base address alone."""
    if indexed and 0xC080 <= io <= 0xC08F:
        return 'slot-indexed'
    for low, high, name in KINDS:
        if low <= io <= high:
            return name
    if 0xC090 <= io <= 0xC0FF:
        return f'slot{(io >> 4) & 7}'
    return 'other'


def read_sites(work, image_id):
    """The I/O sites of one image: (sites, illegal, unstored).

    illegal counts X-flagged bytes with illegal opcodes; unstored counts sites
    whose operand bytes are not in the image (skipped).
    """
    phys, acc = zpuse.read_image(work, image_id)
    sites = []
    illegal = 0
    unstored = 0
    for index in range(ACC_SIZE):
        if not acc[index] & FLAG_X:
            continue
        cpu, bank = images.opcode_location(index)
        inst = op6502.decode(images.CpuView(phys, bank), cpu)
        if not inst.legal:
            illegal += 1
            continue
        if inst.mode not in ABS_MODES or not IO_START <= inst.operand <= IO_END:
            continue
        layout = images.Layout(bank)
        if any(layout.index((cpu + k) & 0xFFFF) is None for k in (1, 2)):
            unstored += 1
            continue
        io = inst.operand
        indexed = inst.mode != 'abs'
        suffix = ABS_MODES[inst.mode]
        ram = f'{cpu:04X}' + (f':{bank}' if bank else '')
        insn = f'{inst.mnemonic} ${io:04X}{suffix}'
        sites.append(Site(ram, insn, f'{io:04X}', kind_of(io, indexed),
                          access_of(inst.mnemonic), cpu, bank))
    return sites, illegal, unstored


def report_skips(image_id, illegal, unstored):
    if illegal or unstored:
        print(f'iosites: {image_id}: skipped {illegal} X-flagged bytes with illegal opcodes '
              f'and {unstored} sites with an operand that is not stored', file=sys.stderr)


def cmd_scan(args):
    if not os.path.isdir(args.work):
        kb.die(f'error: {args.work}: not a directory', 2)
    for image_id in zpuse.image_ids(args.work, args.images):
        sites, illegal, unstored = read_sites(args.work, image_id)
        report_skips(image_id, illegal, unstored)
        for site in sorted(sites, key=lambda s: s.ram):
            print('\t'.join((image_id, site.ram, site.insn, site.io, site.kind, site.access)))
    return 0


def row_key(disk, track, sector, offset, ram, insn):
    """The key of a row for its hand columns: the coordinate, or ram for - rows."""
    if disk != '-':
        return ('c', disk, track, sector, offset, insn)
    return ('r', ram, insn)


def read_hand_columns(path):
    """{row key: (timing, comment, confidence, evidence)} of an existing file, or {}."""
    if not os.path.exists(path):
        return {}
    header, rows = kb.read_tsv(path)
    if header != HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.4', 2)
    hand = {}
    for row in rows:
        v = dict(zip(header, row))
        key = row_key(v['disk'], v['track'], v['sector'], v['offset'], v['ram'], v['insn'])
        hand[key] = tuple(v[name] for name in HAND_COLUMNS)
    return hand


def cmd_collect(args):
    if not os.path.isdir(args.work):
        kb.die(f'error: {args.work}: not a directory', 2)
    disk_order = {row[0]: index for index, row in enumerate(loadmap.read_disks(args.kb))}
    sectors = provenance.disk_sectors(args.kb, args.disks)
    hand = read_hand_columns(os.path.join(args.kb, 'iosites.tsv'))

    groups = {}
    for image_id in zpuse.image_ids(args.work, None):
        sites, illegal, unstored = read_sites(args.work, image_id)
        report_skips(image_id, illegal, unstored)
        if not sites:
            continue
        regions = provenance.read_regions(os.path.join(args.work, image_id))
        index = oplist.hit_index(provenance.find_sectors(regions, sectors))
        for site in sites:
            region, offset = oplist.region_of(site.cpu, site.bank)
            spot = oplist.locate(index, region, offset)
            location = ('c',) + spot if spot else ('r', site.ram)
            key = (location, site.ram, site.insn)
            if key not in groups:
                groups[key] = {'site': site, 'images': set()}
            groups[key]['images'].add(image_id)

    out = []
    for (location, ram, insn), group in groups.items():
        if location[0] == 'c':
            disk, track, sector, offset = location[1:]
        else:
            disk, track, sector, offset = '-', '-', '-', '-'
        images_seen = sorted(group['images'])
        evidence = f'iosites:{images_seen[0]}' + (f',+{len(images_seen) - 1}'
                                                 if len(images_seen) > 1 else '')
        site = group['site']
        key = row_key(disk, track, sector, offset, ram, insn)
        timing, comment, confidence, kept_evidence = hand.get(
            key, ('-', '-', 'observed', evidence))
        out.append([disk, track, sector, offset, ram, insn, site.io, site.kind, site.access,
                    str(len(images_seen)), timing, comment, confidence, kept_evidence])

    def sort_key(row):
        if row[0] != '-':
            return (0, disk_order.get(row[0], len(disk_order)), int(row[1], 16),
                    int(row[2], 16), int(row[3], 16), row[4], row[5])
        return (1, row[4], row[5])

    out.sort(key=sort_key)
    kb.write_tsv(os.path.join(args.kb, 'iosites.tsv'), HEADER, out)
    with_coord = sum(1 for row in out if row[0] != '-')
    print(f'iosites: {len(out)} rows, {with_coord} with a disk location', file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Accesses by executed code to the I/O page, $C000-$C0FF.')
    sub = parser.add_subparsers(dest='command', required=True)

    scan = sub.add_parser('scan', help='print the I/O sites of the images')
    scan.add_argument('--work', required=True, metavar='DIR',
                      help='directory of images (ID.ram, ID.lc, ID.acc)')
    scan.add_argument('--images', metavar='FILE',
                      help='image ids to read, one per line (default: all with a .acc)')
    scan.set_defaults(func=cmd_scan)

    col = sub.add_parser('collect', help='write iosites.tsv from the scan of every image')
    col.add_argument('--work', required=True, metavar='DIR',
                     help='directory of images (ID.ram, ID.lc, ID.acc)')
    col.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    col.add_argument('disks', nargs='+', metavar='DISKID=IMAGE', help='disk id and image path')
    col.set_defaults(func=cmd_collect)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
