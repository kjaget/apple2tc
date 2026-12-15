#!/usr/bin/env python3
"""References to known targets: who points at a string, a record or a routine.

    xref.py image   --image WORK/<id> --reach FILE --targets FILE [--out FILE] [--bank 1|2]
    xref.py collect --kb DIR --work WORK/work DISKID=IMAGE ...

image finds, in one memory image, the places that refer to a target. FILE for
--targets is TSV `addr len kind name` (hex address, decimal length, kind `code`
for code targets), the same file tabfind.py reads. A target t of length L is
referred to by any address in [t, t+L). The kinds found (the `kind` column):

  abs       a claimed instruction (obs or static rows of the reach.py output)
            with mode abs, abx, aby or ind and an operand in [t, t+L)
  imm-pair  in claimed code, two LDA/LDX/LDY immediates within 6 instructions of
            each other on a straight-line path, whose bytes make exactly t
            (either order: lo first or hi first)
  word-le,  a 16-bit word equal to t exactly, in bytes that are not claimed
  word-be   code and not in $0000-$01FF or $0400-$07FF; also the entries of the
            word tables of WORK/<id>.tabfind.tsv (including the address-minus-one
            entries of an RTS dispatch table)
  split     an entry of a split table of WORK/<id>.tabfind.tsv, if present

Output (--out, default WORK/<id>.xref.tsv, or WORK/<id>.b1.xref.tsv with
--bank 1, and the tabfind file read with the same tag) is TSV `from kind to
name`, sorted: `from` is the address of the instruction or of the word (for a
split entry, of its lo byte), `to` the address of the target.

collect maps those addresses to disk coordinates and merges them into
DIR/refs.tsv (`from kind to evidence`, evidence `xref:<n images>`). An address
maps if its byte is in exactly one place of one disk sector in that image
(through the unique full hits of provenance.py, including the decoded chunks of
transforms.tsv); every other reference is counted as unmapped. The union with
the existing file is written, so a repeated run changes nothing. It reads the
images of DIR/images.tsv that have WORK/<id>.xref.tsv (bank 2) or
WORK/<id>.b1.xref.tsv (bank 1). Prints
`xref collect: N refs, M new, U unmapped`.

General: works on any image and any target list. Standard library only.
"""

import argparse
import collections
import os
import sys

import coverage
import dispatch
import kb
import loadmap
import op6502
import provenance
import reach
import regions
import tabfind

REFS_HEADER = ['from', 'kind', 'to', 'evidence']
XREF_HEADER = ['from', 'kind', 'to', 'name']
LOW_RANGES = tabfind.LOW_RANGES
ABS_MODES = ('abs', 'abx', 'aby', 'ind')
LOADS = ('LDA', 'LDX', 'LDY')
PAIR_WINDOW = 6
KIND_ORDER = ('abs', 'imm-pair', 'word-le', 'word-be', 'split')


def read_target_rows(path):
    """[(addr, length, name)] in file order, and the set of code target addresses.

    The parsing and the rule for code targets are those of tabfind.read_targets,
    which is called first so that both tools accept and reject the same files.
    """
    _names, code = tabfind.read_targets(path)
    rows = []
    with open(path, encoding='utf-8') as f:
        for line in f:
            line = line.rstrip('\n')
            if not line or line.startswith('#') or line.startswith('addr\t'):
                continue
            parts = line.split('\t')
            rows.append((int(parts[0], 16), max(int(parts[1]), 1), parts[3]))
    return rows, code


class Targets:
    def __init__(self, rows, code):
        self.code = code
        self.cover = collections.defaultdict(list)
        self.by_addr = collections.defaultdict(list)
        for addr, length, name in rows:
            self.by_addr[addr].append((addr, name))
            for a in range(addr, min(addr + length, 0x10000)):
                self.cover[a].append((addr, name))

    def covering(self, value):
        """[(target address, name)] of the targets whose range holds value."""
        return self.cover.get(value, ())

    def entry(self, value):
        """Targets a table entry hits: by range, or code target at value + 1 (RTS tables)."""
        found = list(self.cover.get(value, ()))
        plus = (value + 1) & 0xFFFF
        if plus in self.code:
            found.extend(self.by_addr[plus])
        return found

    def exact_at(self, value):
        return self.by_addr.get(value, ())


def add_ref(found, src, kind, pairs):
    for addr, name in pairs:
        found.setdefault((src, kind, addr), name)


def abs_refs(found, insts, targets):
    for pc in sorted(insts):
        inst = insts[pc]
        if inst.mode in ABS_MODES:
            add_ref(found, pc, 'abs', targets.covering(inst.operand))


def imm_pair_refs(found, insts, targets):
    ordered = sorted(insts)
    for pc in ordered:
        first = insts[pc]
        if first.mnemonic not in LOADS or first.mode != 'imm':
            continue
        inst = first
        at = pc
        for _ in range(PAIR_WINDOW):
            if inst.flow in tabfind.CODE_STOPS:
                break
            at += inst.size
            if at not in insts:
                break
            inst = insts[at]
            if inst.mnemonic in LOADS and inst.mode == 'imm':
                for value in (first.operand | inst.operand << 8,
                              inst.operand | first.operand << 8):
                    add_ref(found, pc, 'imm-pair', targets.exact_at(value))


def word_refs(found, view, claimed, targets):
    mem = view.mem
    ok = bytearray(0x10000)
    for a in range(0x10000):
        if not view.readable[a] or claimed[a]:
            continue
        if any(lo <= a <= hi for lo, hi in LOW_RANGES):
            continue
        ok[a] = 1
    for a in range(0xFFFF):
        if not (ok[a] and ok[a + 1]):
            continue
        add_ref(found, a, 'word-le', targets.exact_at(mem[a + 1] << 8 | mem[a]))
        add_ref(found, a, 'word-be', targets.exact_at(mem[a] << 8 | mem[a + 1]))


def read_tabfind(path):
    """[(kind, addr text, count)] of a tabfind.py output file; [] if there is none."""
    if not os.path.exists(path):
        return []
    header, rows = kb.read_tsv(path)
    if header[:3] != ['kind', 'addr', 'count']:
        kb.die(f'error: {path}: not a tabfind.py output', 2)
    return [(row[0], row[1], int(row[2])) for row in rows]


def table_refs(found, view, tables, targets):
    mem = view.mem
    for kind, addr_text, count in tables:
        if kind in ('word-le', 'word-be'):
            start = int(addr_text, 16)
            for i in range(count):
                a = start + 2 * i
                if a + 1 > 0xFFFF:
                    break
                value = (mem[a + 1] << 8 | mem[a]) if kind == 'word-le' \
                    else (mem[a] << 8 | mem[a + 1])
                add_ref(found, a, kind, targets.entry(value))
        elif kind.startswith('split-'):
            lo_text, hi_text = addr_text.split('/')
            lo_base, hi_base = int(lo_text, 16), int(hi_text, 16)
            for i in range(count):
                lo_a, hi_a = lo_base + i, hi_base + i
                if lo_a > 0xFFFF or hi_a > 0xFFFF:
                    break
                add_ref(found, lo_a, 'split', targets.entry(mem[hi_a] << 8 | mem[lo_a]))


def cmd_image(args):
    tag = 'b1.' if args.bank == 1 else ''
    out = args.out or f'{args.image}.{tag}xref.tsv'
    view = reach.read_image(args.image, args.bank)
    rows = dispatch.read_reach(args.reach)
    claimed = dispatch.claimed_bytes(rows)
    trows, code = read_target_rows(args.targets)
    targets = Targets(trows, code)
    insts = {}
    for pc in dispatch.instruction_starts(view, claimed):
        inst = op6502.decode(view.mem, pc)
        if inst.legal:
            insts[pc] = inst
    found = {}
    abs_refs(found, insts, targets)
    imm_pair_refs(found, insts, targets)
    word_refs(found, view, claimed, targets)
    table_refs(found, view, read_tabfind(f'{args.image}.{tag}tabfind.tsv'), targets)
    order = {kind: i for i, kind in enumerate(KIND_ORDER)}
    lines = ['\t'.join(XREF_HEADER)]
    for src, kind, to in sorted(found, key=lambda k: (k[0], order[k[1]], k[2])):
        lines.append(f'{src:04X}\t{kind}\t{to:04X}\t{found[(src, kind, to)]}')
    with open(out, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    print(f'xref image: {len(found)} refs -> {out}')
    return 0


# ---- collect ----------------------------------------------------------------

def read_xref(path):
    header, rows = kb.read_tsv(path)
    if header != XREF_HEADER:
        kb.die(f'error: {path}: not an xref.py image output', 2)
    return [(int(r[0], 16), r[1], int(r[2], 16)) for r in rows]


def read_refs_state(path):
    """{(from, kind, to): n images} of an existing refs.tsv."""
    state = {}
    for row in kb.read_table_or_empty(path, REFS_HEADER):
        src, kind, to, evidence = row
        state[(src, kind, to)] = int(evidence.split(':', 1)[1].split()[0])
    return state


def coord(entry):
    disk, track, sector, offset = entry
    return f'{disk}:{track:02X}:{sector:02X}:{offset:02X}'


def cmd_collect(args):
    disk_rows = loadmap.read_disks(args.kb)
    disk_order = {row[0]: i for i, row in enumerate(disk_rows)}
    image_rows = kb.read_table_or_empty(os.path.join(args.kb, 'images.tsv'), kb.IMAGES_HEADER)
    sectors = provenance.disk_sectors(args.kb, args.disks)
    images = loadmap.read_images(args.kb, disk_rows, args.disks)
    derived_source = {}
    for chunk in provenance.derived_sectors(args.kb, images):
        if chunk.data == bytes([chunk.data[0]]) * provenance.SECTOR:
            continue
        key = ('@' + chunk.name, chunk.index, 0)
        derived_source[key] = chunk.source
        sectors.append(key + (chunk.data,))

    found = collections.defaultdict(set)
    unmapped = 0
    for row in image_rows:
        image_id = row[0]
        prefix = os.path.join(args.work, image_id)
        todo = [(bank, f'{prefix}.{tag}xref.tsv')
                for bank, tag in ((2, ''), (1, 'b1.'))
                if os.path.exists(f'{prefix}.{tag}xref.tsv')]
        if not todo:
            continue
        data = provenance.read_regions(prefix)
        hits = [h for h in provenance.find_sectors(data, sectors) if h.kind == 'full']
        mapping = coverage.offset_map(hits, derived_source)

        for bank, path in todo:
            def locate(addr):
                place = regions.from_cpu(addr, bank)
                if place is None:
                    return None
                places = set(mapping.get(place, ()))
                return coord(next(iter(places))) if len(places) == 1 else None

            for src, kind, to in sorted(set(read_xref(path))):
                a, b = locate(src), locate(to)
                if a is None or b is None:
                    unmapped += 1
                    continue
                found[(a, kind, b)].add(image_id)

    path = os.path.join(args.kb, 'refs.tsv')
    state = read_refs_state(path)
    new = 0
    for key, ids in found.items():
        if key not in state:
            new += 1
            state[key] = len(ids)
        else:
            state[key] = max(state[key], len(ids))

    def sort_key(item):
        (src, kind, to), _n = item
        keys = []
        for text in (src, to):
            disk, track, sector, offset = text.split(':')
            keys.append((disk_order.get(disk, len(disk_order)), disk, int(track, 16),
                         int(sector, 16), int(offset, 16)))
        return (keys[0], KIND_ORDER.index(kind) if kind in KIND_ORDER else len(KIND_ORDER),
                kind, keys[1])

    out = [[src, kind, to, f'xref:{n}']
           for (src, kind, to), n in sorted(state.items(), key=sort_key)]
    kb.write_tsv(path, REFS_HEADER, out)
    print(f'xref collect: {len(out)} refs, {new} new, {unmapped} unmapped')
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='References to known targets in an image, and their disk coordinates.')
    sub = parser.add_subparsers(dest='command', required=True)
    p = sub.add_parser('image', help='find the references to targets in one image')
    p.add_argument('--image', required=True, metavar='PREFIX',
                   help='image prefix: PREFIX.ram, PREFIX.lc and optional PREFIX.acc')
    p.add_argument('--reach', required=True, metavar='FILE', help='reach.py output')
    p.add_argument('--targets', required=True, metavar='FILE', help='TSV addr len kind name')
    p.add_argument('--out', metavar='FILE', help='output (default PREFIX.xref.tsv)')
    p.add_argument('--bank', type=int, choices=(1, 2), default=2,
                   help='language-card bank for $D000-$DFFF (default 2, as reach.py)')
    p.set_defaults(func=cmd_image)
    p = sub.add_parser('collect', help='merge the references of all images into refs.tsv')
    p.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p.add_argument('--work', required=True, metavar='DIR', help='work directory of the images')
    p.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    p.set_defaults(func=cmd_collect)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
