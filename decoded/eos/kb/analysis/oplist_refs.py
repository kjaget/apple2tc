#!/usr/bin/env python3
"""Fill the refs and routine columns of oplists.tsv (EOS, P4 T9).

For each row the list is read from the first image of its evidence (the
language-card bank is the suffix of `ram`, else bank 1 or 2, whichever has the
reach output that holds the list) and walked op by op with the lengths of
ops.tsv.

refs (`;` between items, in op order; `-` if the list names nothing):
  18:d1:0A:0C:2F="text"   by-address text op (18 19 1C 3C): the address is
                          turned into a disk coordinate with the full sector
                          hits of provenance.py and, if strings.tsv has a row
                          that covers it, that row's key follows the op; the
                          text is the length-prefixed string in the image
  18:@F3C0                the address is not on a disk (a record buffer, a
                          number buffer); `@ADDR="text"` when it is a RAM
                          string that was not found on a disk
  14:list2:5="text"       ops 14 and 1F: list number and item through the word
                          table at $9F18 (items end with `*`); the text is
                          given only when the list holds printable text in
                          the image
  11:rec1:05              op 11 `kind index`: the record
  15:@0FC0                a bare 15 with no 14 in the same list: it prints $0FC0
  58:own, 63:own          ops with no arguments that draw text from their routine
  none                    a text-class list whose text ops are position ops only
  ?                       the op byte, or the argument bytes, differ between
                          images (offset in `patched`), so the record is not
                          decoded

routine: the start of the 6502 routine that holds the BRK before the list.
Decision, from the reach output of the same image: the claimed ranges (obs,
static, oplist, ...) are joined where they touch; in the joined block that
holds the BRK, the start is the highest JSR target, brkseed or ops.tsv routine
address that is at or below the BRK (the target is in the block, so it reaches
the BRK by falling through); with none, the start of the block. `-` if the
reach output has no block with the BRK.

name: the routine's name (the same for every row of a routine whose code is
the same in the images). In order: (1) the op whose BRK dispatch address in
analysis/brk-ops.txt (any image, either bank) is the routine's address and whose
first 24 code bytes there equal this image's: ops.tsv's
name of that op; (2) a class and the first words of the first string the
routine's lists name (`menu_what_space_station`); (3) a class and the address
(`draw_E2D3`). The class is the first of menu, draw, text, number, store, disk,
input, other that a list of the routine has. Each name is also a row of
labels.tsv (key: the routine's disk coordinate, when the full sector hits find
one; evidence starts `P4 T9: oplist_refs.py`); rows of an earlier run are
replaced.

Standard library only. Output is deterministic. Run:
  oplist_refs.py --kb KB --work WORK d1=D1 d2=D2 d3=D3
"""

import argparse
import hashlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', '..', '..', 'tools', 're'))

import kb  # noqa: E402
import op6502  # noqa: E402
import oplist  # noqa: E402
import provenance  # noqa: E402

TEXT_OPS = {0x18, 0x19, 0x1C, 0x3C}
LIST_OPS = {0x14, 0x1F}
CODE_KINDS = {'obs', 'static', 'oplist', 'inline', 'brk-return', 'indirect'}
LIST_TABLE = 0x9F18
BUFFER_START = 0xF000


def parse_ram(text):
    """(address, bank or None) of a ram column such as D48C:2."""
    addr, _, bank = text.partition(':')
    return int(addr, 16), int(bank) if bank else None


def read_reach(path):
    """[(kind, start, end, note)] of a reach TSV, or None."""
    if not os.path.exists(path):
        return None
    _header, rows = kb.read_tsv(path)
    return [(r[0], int(r[1], 16), int(r[2], 16), r[3]) for r in rows]


def read_seeds(path):
    try:
        with open(path, encoding='utf-8') as f:
            return {int(line.strip(), 16) for line in f if line.strip()}
    except OSError:
        return set()


def blocks_of(reach):
    """Claimed ranges joined where they touch: [[start, end]]."""
    ranges = sorted((s, e) for kind, s, e, _n in reach if kind in CODE_KINDS)
    blocks = []
    for start, end in ranges:
        if blocks and start <= blocks[-1][1] + 1:
            blocks[-1][1] = max(blocks[-1][1], end)
        else:
            blocks.append([start, end])
    return blocks


class ImageInfo:
    """Everything read once per (image, bank)."""

    def __init__(self, work, image, bank, op_routines):
        prefix = os.path.join(work, image)
        self.view = oplist.read_view(prefix, bank)
        self.bank = bank
        self.reach = read_reach(f'{prefix}.b{bank}.reach.tsv')
        self.seeds = read_seeds(f'{prefix}.b{bank}.brkseeds') | op_routines
        self.blocks = blocks_of(self.reach) if self.reach else []
        self.targets = None

    def jsr_targets(self):
        if self.targets is None:
            self.targets = set()
            for kind, start, end, _note in self.reach or []:
                if kind not in ('obs', 'static'):
                    continue
                pc = start
                while pc <= end:
                    inst = op6502.decode(self.view.mem, pc)
                    if inst.mnemonic == 'JSR' and inst.legal:
                        self.targets.add(inst.target)
                    pc += max(inst.size, 1)
        return self.targets

    def routine(self, brk):
        for start, end in self.blocks:
            if start <= brk <= end:
                found = [a for a in self.jsr_targets() | self.seeds if start <= a <= brk]
                return max(found) if found else start
        return None


def read_op_routines(path):
    _header, rows = kb.read_tsv(path)
    result = set()
    for row in rows:
        try:
            result.add(int(row[7], 16))
        except ValueError:
            pass
    return result


def item_text(view, list_no, item):
    """(text or None) of item `item` of list `list_no`, through the table at $9F18."""
    base = view.byte(LIST_TABLE + 2 * list_no)
    hi = view.byte(LIST_TABLE + 2 * list_no + 1)
    if base is None or hi is None:
        return None
    pos = base | (hi << 8)
    for _ in range(item):
        while True:
            value = view.byte(pos)
            pos += 1
            if value is None or value == 0xFF:
                return None
            if value == 0x2A:
                break
    chars = []
    while True:
        value = view.byte(pos)
        pos += 1
        if value is None or value == 0x2A:
            break
        if not 0x20 <= value < 0x7F or len(chars) > 60:
            return None
        chars.append(chr(value))
    return ''.join(chars) if chars else None


def pascal_text(view, addr):
    """The length-prefixed string at addr, or None when it is not printable text."""
    length = view.byte(addr)
    if length is None or not 1 <= length <= 0x5D:
        return None
    chars = []
    for i in range(length):
        value = view.byte(addr + 1 + i)
        if value is None:
            return None
        value &= 0x7F
        if not 0x20 <= value < 0x7F:
            return None
        chars.append(chr(value))
    return ''.join(chars)


def quote(text):
    return '"' + text.replace('"', "'") + '"'


class Strings:
    """strings.tsv rows by disk sector, for the lookup of an address."""

    def __init__(self, kb_dir):
        _header, rows = kb.read_tsv(os.path.join(kb_dir, 'strings.tsv'))
        self.by_sector = {}
        for row in rows:
            if row[7] == 'refuted':
                continue
            self.by_sector.setdefault((row[0], row[1], row[2]), []).append(
                (int(row[3], 16), int(row[4], 10), row[5]))

    def key_for(self, spot):
        disk, track, sector, offset = spot
        off = int(offset, 16)
        for start, length, _fmt in self.by_sector.get((disk, track, sector), []):
            if start <= off < start + length:
                return f'{disk}:{track}:{sector}:{start:02X}'
        return None


def describe(row, info, strings, index):
    """The refs text of one row."""
    view = info.view
    addr, _bank = parse_ram(row[4])
    ops = row[6].split(',')
    patched = {int(p, 16) for p in row[8].split(',')} if row[8] != '-' else set()
    lens = info.lens
    refs = []
    seen14 = False
    pos = addr
    for op_text in ops:
        value = view.byte(pos)
        offset = pos - addr
        if op_text == '?':
            refs.append('?')
            pos += lens.get(value, 1) if value is not None else 1
            continue
        op = int(op_text, 16)
        size = lens.get(op, 1)
        arg_offsets = set(range(offset + 1, offset + size))
        args = [view.byte(pos + i) for i in range(1, size)]
        unknown = bool(arg_offsets & patched)
        if op in TEXT_OPS:
            if unknown:
                refs.append(f'{op:02X}:?')
            else:
                target = args[0] | (args[1] << 8)
                refs.append(f'{op:02X}:{text_ref(info, strings, index, target)}')
        elif op in LIST_OPS:
            if unknown:
                refs.append(f'{op:02X}:?')
            else:
                text = item_text(view, args[0], args[1]) if args[0] < 8 else None
                body = f'list{args[0]}:{args[1]}'
                refs.append(f'{op:02X}:{body}' + (f'={quote(text)}' if text else ''))
        elif op == 0x15 and not seen14:
            refs.append('15:@0FC0')
        elif op in (0x58, 0x63):
            refs.append(f'{op:02X}:own')
        elif op == 0x11:
            if unknown:
                refs.append('11:?')
            else:
                refs.append(f'11:rec{args[0]}:{args[1]:02X}')
        if op == 0x14:
            seen14 = True
        pos += size
    if not refs and 'text' in row[7].split(','):
        return 'none'
    return ';'.join(refs) if refs else '-'


def text_ref(info, strings, index, target):
    view = info.view
    text = pascal_text(view, target) if target < BUFFER_START else None
    if target >= BUFFER_START or target == 0xA129 or text is None:
        return f'@{target:04X}'
    spot = None
    if index is not None:
        region, offset = oplist.region_of(target, info.bank)
        spot = oplist.locate(index, region, offset)
    key = strings.key_for(spot) if spot else None
    if key:
        return f'{key}={quote(text)}'
    return f'@{target:04X}={quote(text)}'


CLASS_ORDER = ['menu', 'draw', 'text', 'number', 'store', 'disk', 'input', 'other']
EVIDENCE_PREFIX = 'P4 T9: oplist_refs.py'


def read_brk_ops(path):
    """{address: [(image, bank, op)]} from brk-ops.txt."""
    result = {}
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#') or line.startswith('image\t'):
                continue
            parts = line.rstrip('\n').split('\t')
            if len(parts) >= 4:
                result.setdefault(int(parts[3], 16), []).append(
                    (parts[0], int(parts[1]), parts[2]))
    return result


def slug(texts):
    """Up to three lower-case words of the first text with at least three letters."""
    for text in texts:
        words = re.findall(r'[A-Za-z0-9]+', text)
        if sum(c.isalpha() for c in ''.join(words)) >= 3:
            return '_'.join(w.lower() for w in words[:3])
    return None


def name_routines(args, groups, col, index_for, header):
    """Fill `name` of every row and write the labels.tsv rows (see the docstring)."""
    brk_path = args.brk_ops or os.path.join(HERE, 'brk-ops.txt')
    brk_ops = read_brk_ops(brk_path)
    _h, op_rows = kb.read_tsv(os.path.join(args.kb, 'ops.tsv'))
    op_names = {r[0]: r[8] for r in op_rows}
    named = {}
    used = {}
    views = {}
    who = {}
    for (label, code), members in sorted(groups.items()):
        ops_found = set()
        classes = set()
        texts = []
        for row, image, info, found in members:
            for other, bank, op in brk_ops.get(found, []):
                if (other, bank) not in views:
                    views[(other, bank)] = oplist.read_view(os.path.join(args.work, other), bank)
                if views[(other, bank)].mem[found:found + 24] == info.view.mem[found:found + 24]:
                    ops_found.add(op)
                    who.setdefault(op, other)
            classes |= set(row[col['class']].split(','))
            texts += re.findall(r'="([^"]*)"', row[col['refs']])
        cls = next((c for c in CLASS_ORDER if c in classes), 'ops')
        how = None
        if len(ops_found) == 1:
            op = next(iter(ops_found))
            name = op_names.get(op, '-')
            how = (f'brk-ops.txt: op {op} dispatches to this address in image {who[op]}, '
                   f'whose first 24 code bytes there equal this image\'s')
        else:
            name = None
        if name in (None, '-'):
            words = slug(texts)
            if words:
                name = f'{cls}_{words}'
                how = f'class {cls}, first string "{next(t for t in texts if slug([t]))}"'
            else:
                name = f'{cls}_{label.replace(":", "_")}'
                how = f'class {cls}, no string'
        if used.setdefault(name, (label, code)) != (label, code):
            tail = label.replace(':', '_')
            if not name.endswith(tail):
                name = f'{name}_{tail}'
            letter = 0
            base = name
            while used.setdefault(name, (label, code)) != (label, code):
                letter += 1
                name = f'{base}_{chr(96 + letter)}'
        named[(label, code)] = (name, how)
        for row, _image, _info, _found in members:
            row[col['name']] = name

    path = os.path.join(args.kb, 'labels.tsv')
    lheader, lrows = kb.read_tsv(path)
    lrows = [r for r in lrows if not r[4].startswith(EVIDENCE_PREFIX)]
    have = {r[0] for r in lrows}
    new = {}
    for (label, code), members in sorted(groups.items()):
        row, image, info, found = members[0]
        region, offset = oplist.region_of(found, info.bank)
        spot = oplist.locate(index_for(image), region, offset)
        if not spot:
            continue
        key = ':'.join(spot)
        if key in have or key in new:
            continue
        name, how = named[(label, code)]
        kinds = sum(len(m[0][col['ops']].split(',')) for m in members)
        evidence = (f'{EVIDENCE_PREFIX}: routine {label} (image {image}, address from the '
                    f'BRK before the list; see the routine rule in the script) runs '
                    f'{len(members)} lists; name from {how}')
        if how.startswith('brk-ops'):
            confidence = 'inferred'
        elif how.endswith('no string'):
            confidence = 'hypothesis'
        else:
            confidence = 'hypothesis'
        new[key] = [key, 'code', name, confidence, evidence,
                    f'{len(members)} op lists in {len({m[1] for m in members})} images; '
                    f'oplists.tsv column routine']
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\t'.join(lheader) + '\n')
        for r in lrows:
            f.write('\t'.join(r) + '\n')
        for key in sorted(new):
            f.write('\t'.join(new[key]) + '\n')
    print(f'oplist_refs: {len(new)} labels, {len(named)} routine variants', file=sys.stderr)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--kb', required=True, help='knowledge-base directory')
    parser.add_argument('--work', required=True, help='directory of the image files')
    parser.add_argument('--brk-ops', help='brk-ops.txt (default: next to this script)')
    parser.add_argument('--report', help='also write routine, rows and strings to this file')
    parser.add_argument('disks', nargs='+', metavar='DISKID=IMAGE')
    args = parser.parse_args()

    path = os.path.join(args.kb, 'oplists.tsv')
    header, rows = kb.read_tsv(path)
    lens = oplist.read_ops(os.path.join(args.kb, 'ops.tsv'))
    op_routines = read_op_routines(os.path.join(args.kb, 'ops.tsv'))
    strings = Strings(args.kb)
    sectors = provenance.disk_sectors(args.kb, args.disks)

    cache = {}
    indexes = {}

    def info_for(image, bank):
        if (image, bank) not in cache:
            cache[(image, bank)] = ImageInfo(args.work, image, bank, op_routines)
            cache[(image, bank)].lens = lens
        return cache[(image, bank)]

    def index_for(image):
        if image not in indexes:
            regions = provenance.read_regions(os.path.join(args.work, image))
            indexes[image] = oplist.hit_index(provenance.find_sectors(regions, sectors))
        return indexes[image]

    col = {name: i for i, name in enumerate(header)}
    report = []
    groups = {}
    for row in rows:
        image = row[col['evidence']].split(':')[1].split(',')[0]
        addr, bank = parse_ram(row[col['ram']])
        banks = [bank] if bank else [1, 2]
        chosen = None
        for b in banks:
            info = info_for(image, b)
            if info.reach is not None and any(
                    kind == 'oplist' and start == addr for kind, start, _e, _n in info.reach):
                chosen = info
                break
        if chosen is None:
            chosen = info_for(image, banks[-1])
        row[col['refs']] = describe(row, chosen, strings, index_for(image))
        found = chosen.routine(addr - 1)
        row[col['routine']] = oplist.label(found, chosen.bank) if found is not None else '-'
        report.append((row[col['routine']], image, row[col['refs']], row))
        if found is not None:
            code = hashlib.sha256(bytes(chosen.view.mem[found:found + 24])).hexdigest()[:8]
            groups.setdefault((row[col['routine']], code), []).append(
                (row, image, chosen, found))
    name_routines(args, groups, col, index_for, header)
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\t'.join(header) + '\n')
        for row in rows:
            f.write('\t'.join(row) + '\n')
    if args.report:
        with open(args.report, 'w', encoding='utf-8') as f:
            for routine, image, refs, row in sorted(report, key=lambda r: (r[0], r[1], r[3][4])):
                f.write('\t'.join([routine, image, row[col['ram']], row[col['class']], refs]) + '\n')
    print(f'oplist_refs: {len(rows)} rows', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
