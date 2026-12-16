#!/usr/bin/env python3
"""Lists of fixed-length records after a trigger byte, read from a memory image.

Some 6502 programs keep a list of operations: a trigger byte, then records of a
fixed length each (an op byte and its arguments), ended by a terminator byte
where the next record would start. This tool reads such lists. It knows no
program: the trigger, the terminator and the record lengths are arguments.

    oplist.py decode --image PREFIX [--bank 1|2] --ops OPS.tsv --addr HEX [--end FF]
    oplist.py scan   --image PREFIX [--bank 1|2] --ops OPS.tsv [--end FF]
                     [--trigger 00] --out FILE
    oplist.py patches --image PREFIX [--bank 1|2] --ops OPS.tsv --scan SCAN.tsv
                     [--reach REACH.tsv] --out FILE
    oplist.py collect --kb KB --work WORK DISKID=IMAGE ...

The image is PREFIX.ram, .lc and (scan only) .acc, as images.py build writes
them. The view is the 64 KiB address space as reach.py sees it: main RAM, the
language card's bank (--bank, default 2) at $D000-$DFFF, high RAM at
$E000-$FFFF. $C000-$CFFF is not in the view; a list that reaches it overruns.

--ops is a TSV with columns `op` (2 hex digits) and `len_min` (decimal, the op
byte included). Other columns are ignored. A row whose len_min is `-` is an op
with no known length: it is not stepped over, so a list that reaches it stops
there with status unknown:OP (the op is simply not in the table).

decode walks one list from --addr and prints one line per op, `ADDR  OP  ARGS`
(hex), then `end ADDR` where the terminator is. An op not in --ops prints
`unknown ADDR OP`; a list that runs past $FFFF, past the view, or past 256 ops
prints `overrun ADDR`. Both exit with status 2.

scan lists every byte equal to --trigger that has the X flag in the image's
.acc (for the bank); the list starts at the next byte. It writes a TSV
`brk ram length ops status`, sorted by brk:
  brk     the trigger byte's address
  ram     the first op's address (the byte after the trigger)
  length  for status ok: bytes from the first op to the terminator, inclusive;
          otherwise bytes from the first op up to where the walk stopped
  ops     the op bytes decoded, comma-separated hex (18,16,0D)
  status  ok, unknown:OP, or overrun
Addresses in $D000-$DFFF carry the bank as a suffix (D123:2).

collect writes KB/oplists.tsv (section 3.1 of the P4 plan) from the scan,
reach and patches outputs that P4 put in WORK/work: <id>.bN.scan.tsv,
<id>.bN.reach.tsv and <id>.bN.patches.tsv for every image id in KB/images.tsv,
N = 1 and 2 where those files exist. The disk coordinate of a list's first op
comes from the full sector hits of provenance.py (one coordinate, else `-`).
The hand columns refs, routine and name of an existing row are kept, keyed by
the coordinate (or by ram for a `-` row). Output is sorted and idempotent.

walk() and read_view() are importable for other tools in tools/re.
Standard library only; uses kb.
"""

import argparse
import os
import sys

import kb
import loadmap
import op6502
import provenance

FLAG_X = 1
FLAG_W = 4
MAIN_END = 0xC000
ROM_START = 0xD000
HIGH_START = 0xE000
TOP = 0xFFFF
MAX_OPS = 256


class View:
    """The 64 KiB view of one image for one language-card bank."""

    def __init__(self, ram, lc, bank, acc):
        self.bank = bank
        self.mem = bytearray(0x10000)
        self.readable = bytearray(0x10000)
        self.mem[0:MAIN_END] = ram[0:MAIN_END]
        self.readable[0:MAIN_END] = b'\x01' * MAIN_END
        bank_start = 0x0000 if bank == 1 else 0x1000
        self.mem[ROM_START:HIGH_START] = lc[bank_start:bank_start + 0x1000]
        self.readable[ROM_START:HIGH_START] = b'\x01' * 0x1000
        self.mem[HIGH_START:0x10000] = lc[0x2000:0x4000]
        self.readable[HIGH_START:0x10000] = b'\x01' * 0x2000
        self.acc = acc

    def byte(self, addr):
        """The byte at addr, or None when addr is outside the view."""
        if 0 <= addr <= TOP and self.readable[addr]:
            return self.mem[addr]
        return None

    def index(self, addr):
        """Index of an address in the access map, or None (I/O is not stored)."""
        if addr < MAIN_END:
            return addr
        if addr < ROM_START:
            return None
        if addr < HIGH_START:
            return (MAIN_END + addr - ROM_START) if self.bank == 1 else addr
        return addr

    def flags(self, addr):
        """The access flags at addr (0 when addr is not in the view or no .acc)."""
        index = self.index(addr)
        if index is None or self.acc is None:
            return 0
        return self.acc[index]

    def has_x(self, addr):
        index = self.index(addr)
        return index is not None and self.acc is not None and bool(self.acc[index] & FLAG_X)


def read_view(prefix, bank):
    """Load PREFIX.ram, .lc and .acc (optional) into a View; exit 2 on bad sizes."""
    ram = kb.read_file_or_none(prefix + '.ram')
    lc = kb.read_file_or_none(prefix + '.lc')
    if ram is None or len(ram) != 0x10000:
        kb.die(f'error: {prefix}.ram is not a 65536-byte image', 2)
    if lc is None or len(lc) != 0x4000:
        kb.die(f'error: {prefix}.lc is not a 16384-byte image', 2)
    acc = kb.read_file_or_none(prefix + '.acc')
    if acc is not None and len(acc) != 0x10000:
        kb.die(f'error: {prefix}.acc is not 65536 bytes', 2)
    return View(ram, lc, bank, acc)


def read_ops(path):
    """Return {op: len_min} from an ops TSV; exit 2 on bad input.

    A row with len_min `-` is skipped (the op has no known length).
    """
    try:
        header, rows = kb.read_tsv(path)
    except OSError:
        kb.die(f'error: cannot read {path}', 2)
    for name in ('op', 'len_min'):
        if name not in header:
            kb.die(f'error: {path} has no {name} column', 2)
    op_col, len_col = header.index('op'), header.index('len_min')
    lens = {}
    for row in rows:
        if len(row) <= max(op_col, len_col):
            kb.die(f'error: short row in {path}: {row!r}', 2)
        try:
            op = int(row[op_col], 16)
            length = None if row[len_col] == '-' else int(row[len_col], 10)
        except ValueError:
            kb.die(f'error: bad op or len_min in {path}: {row!r}', 2)
        if not 0 <= op <= 0xFF or (length is not None and length < 1):
            kb.die(f'error: op must be 00-FF and len_min at least 1 in {path}: {row!r}', 2)
        if length is None:
            continue  # no known length: the op is left out, so a list stops at it
        if lens.get(op, length) != length:
            kb.die(f'error: op {op:02X} has two len_min values in {path}', 2)
        lens[op] = length
    if not lens:
        kb.die(f'error: {path} has no ops', 2)
    return lens


def walk(view, start, end, lens, max_ops=MAX_OPS):
    """Walk one list from start, record by record, until it stops.

    Return (records, stop, pos, op). records is [(addr, op, args)] for the ops
    before the stop, args being bytes. stop is 'end' (pos is the terminator),
    'unknown' (pos is an op not in lens, op is its byte) or 'overrun' (pos is
    where the next op would start, or the first byte outside the view).
    """
    records = []
    pos = start
    while True:
        value = view.byte(pos)
        if value is None:
            return records, 'overrun', pos, None
        if value == end:
            return records, 'end', pos, None
        if len(records) >= max_ops:
            return records, 'overrun', pos, None
        if value not in lens:
            return records, 'unknown', pos, value
        args = bytearray()
        for i in range(1, lens[value]):
            arg = view.byte(pos + i)
            if arg is None:
                return records, 'overrun', pos, None
            args.append(arg)
        records.append((pos, value, bytes(args)))
        pos += lens[value]


def hex_bytes(values):
    return ' '.join(f'{value:02X}' for value in values)


def parse_hex(text, limit, what):
    try:
        value = int(text, 16)
    except ValueError:
        kb.die(f'error: {what} must be hex, got {text!r}', 2)
    if not 0 <= value <= limit:
        kb.die(f'error: {what} out of range: {text}', 2)
    return value


def label(addr, bank):
    """An address as 4 hex digits, with the bank as a suffix in $D000-$DFFF."""
    text = f'{addr:04X}'
    if ROM_START <= addr < HIGH_START:
        text += f':{bank}'
    return text


def cmd_decode(args):
    lens = read_ops(args.ops)
    end = parse_hex(args.end, 0xFF, '--end')
    start = parse_hex(args.addr, TOP, '--addr')
    view = read_view(args.image, args.bank)
    records, stop, pos, op = walk(view, start, end, lens)
    for addr, value, arg in records:
        print(f'{addr:04X}  {value:02X}  {hex_bytes(arg)}'.rstrip())
    if stop == 'end':
        print(f'end {pos:04X}')
        return 0
    if stop == 'unknown':
        print(f'unknown {pos:04X} {op:02X}')
        return 2
    print(f'overrun {pos:04X}')
    return 2


def cmd_scan(args):
    lens = read_ops(args.ops)
    end = parse_hex(args.end, 0xFF, '--end')
    trigger = parse_hex(args.trigger, 0xFF, '--trigger')
    view = read_view(args.image, args.bank)
    if view.acc is None:
        kb.die(f'error: {args.image}.acc is missing; scan needs the X flags', 2)
    rows = []
    for brk in range(0x10000):
        if view.byte(brk) != trigger or not view.has_x(brk):
            continue
        start = brk + 1
        records, stop, pos, op = walk(view, start, end, lens)
        ops = ','.join(f'{value:02X}' for _, value, _ in records)
        if stop == 'end':
            status = 'ok'
            length = pos - start + 1
        elif stop == 'unknown':
            status = f'unknown:{op:02X}'
            length = pos - start
        else:
            status = 'overrun'
            length = pos - start
        rows.append([f'{brk:04X}', label(start, args.bank), str(length), ops, status])
    kb.write_tsv(args.out, ['brk', 'ram', 'length', 'ops', 'status'], rows)
    ok = sum(1 for row in rows if row[4] == 'ok')
    print(f'oplist: {len(rows)} lists, {ok} ok', file=sys.stderr)
    return 0


def read_scan(path):
    """(brk, ram address, length) of each `ok` row of a scan TSV; exit 2 on bad input."""
    try:
        header, rows = kb.read_tsv(path)
    except OSError:
        kb.die(f'error: cannot read {path}', 2)
    for name in ('brk', 'ram', 'length', 'status'):
        if name not in header:
            kb.die(f'error: {path} has no {name} column', 2)
    brk_col, ram_col, len_col, status_col = (header.index(n) for n in
                                             ('brk', 'ram', 'length', 'status'))
    lists = []
    for row in rows:
        if len(row) <= max(brk_col, ram_col, len_col, status_col):
            kb.die(f'error: short row in {path}: {row!r}', 2)
        if row[status_col] != 'ok':
            continue
        try:
            brk = int(row[brk_col], 16)
            ram = int(row[ram_col].split(':', 1)[0], 16)
            length = int(row[len_col], 10)
        except ValueError:
            kb.die(f'error: bad brk, ram or length in {path}: {row!r}', 2)
        if length < 1:
            kb.die(f'error: length must be at least 1 in {path}: {row!r}', 2)
        lists.append((brk, ram, length))
    return lists


def read_claims(path):
    """(start, end) of each obs or static row of a reach TSV; exit 2 on bad input."""
    try:
        header, rows = kb.read_tsv(path)
    except OSError:
        kb.die(f'error: cannot read {path}', 2)
    for name in ('kind', 'start', 'end'):
        if name not in header:
            kb.die(f'error: {path} has no {name} column', 2)
    kind_col, start_col, end_col = (header.index(n) for n in ('kind', 'start', 'end'))
    claims = []
    for row in rows:
        if len(row) <= max(kind_col, start_col, end_col):
            kb.die(f'error: short row in {path}: {row!r}', 2)
        if row[kind_col] not in ('obs', 'static'):
            continue
        try:
            claims.append((int(row[start_col], 16), int(row[end_col], 16)))
        except ValueError:
            kb.die(f'error: bad start or end in {path}: {row!r}', 2)
    return claims


STORE_MNEMONICS = ('STA', 'STX', 'STY')
STORE_MODES = ('abs', 'abx', 'aby')


def cmd_patches(args):
    lens = read_ops(args.ops)
    view = read_view(args.image, args.bank)
    if view.acc is None:
        kb.die(f'error: {args.image}.acc is missing; patches needs the W flags', 2)
    lists = read_scan(args.scan)
    claims = read_claims(args.reach) if args.reach else []

    # hits[(brk, offset)] collects what writes one list byte.
    hits = {}
    owners = {}  # address -> [(brk, offset)] for every list byte
    for brk, start, length in lists:
        end_addr = start + length - 1
        end = view.byte(end_addr)
        if end is None:
            kb.die(f'error: list at {brk:04X} runs outside the view', 2)
        records, stop, pos, op = walk(view, start, end, lens)
        if stop != 'end' or pos != end_addr:
            kb.die(f'error: list at {brk:04X} does not match its scan row', 2)
        for addr, value, arg in records:
            cells = [(addr, 'op')] + [(addr + 1 + i, 'arg') for i in range(len(arg))]
            for byte_addr, role in cells:
                key = (brk, byte_addr - start)
                hit = hits.setdefault(key, {'addr': byte_addr, 'role': role,
                                            'written': False, 'writers': set()})
                if view.flags(byte_addr) & FLAG_W:
                    hit['written'] = True
                owners.setdefault(byte_addr, []).append(key)

    # Static stores: STA/STX/STY absolute, or indexed by X or Y, in claimed code.
    for lo, hi in claims:
        pc = lo
        while pc <= hi:
            inst = op6502.decode(view.mem, pc)
            if inst.mnemonic in STORE_MNEMONICS and inst.mode in STORE_MODES:
                for key in owners.get(inst.operand, []):
                    hits[key]['writers'].add(pc)
            pc += inst.size

    rows = []
    for (brk, offset), hit in sorted(hits.items(), key=lambda kv: (kv[0][0], kv[0][1])):
        if hit['written'] and hit['writers']:
            how = 'written,static'
        elif hit['written']:
            how = 'written'
        elif hit['writers']:
            how = 'static'
        else:
            continue
        writer = ','.join(f'{w:04X}' for w in sorted(hit['writers'])) or '-'
        rows.append([f'{brk:04X}', label(hit['addr'], args.bank), str(offset),
                     hit['role'], how, writer])
    kb.write_tsv(args.out, ['list', 'byte', 'offset', 'role', 'how', 'writer'], rows)
    print(f'oplist: {len(rows)} patched bytes', file=sys.stderr)
    return 0


COLLECT_HEADER = ['disk', 'track', 'sector', 'offset', 'ram', 'length', 'ops', 'class',
                  'patched', 'refs', 'routine', 'name', 'confidence', 'evidence']
HAND_COLUMNS = ('refs', 'routine', 'name')


def read_classes(path):
    """{op: class} from an ops TSV, exit 2 on bad input."""
    try:
        header, rows = kb.read_tsv(path)
    except OSError:
        kb.die(f'error: cannot read {path}', 2)
    if 'op' not in header or 'class' not in header:
        kb.die(f'error: {path} has no op or class column', 2)
    op_col, class_col = header.index('op'), header.index('class')
    classes = {}
    for row in rows:
        if len(row) <= max(op_col, class_col):
            kb.die(f'error: short row in {path}: {row!r}', 2)
        classes.setdefault(int(row[op_col], 16), row[class_col])
    return classes


def read_list_image(prefix, bank, lens, sources):
    """Lists of one image and bank: {ram label: [start, ops, length, observed, brk]}.

    sources maps 'scan' and 'reach' to the file to read (or None). A list is
    kept only if walk() decodes it to the terminator. observed is true when the
    BRK byte has an X flag in this image.
    """
    lists = {}
    view = read_view(prefix, bank)

    def add(start, observed):
        records, stop, pos, _op = walk(view, start, 0xFF, lens)
        if stop != 'end':
            return False
        ops = [value for _addr, value, _arg in records]
        key = label(start, bank)
        if key in lists:
            lists[key][3] = lists[key][3] or observed
        else:
            lists[key] = [start, ops, pos - start + 1, observed, start - 1]
        return True

    if sources.get('reach'):
        header, rows = kb.read_tsv(sources['reach'])
        for name in ('kind', 'start', 'end'):
            if name not in header:
                kb.die(f'error: {sources["reach"]} has no {name} column', 2)
        kind_col, start_col, end_col = (header.index(n) for n in ('kind', 'start', 'end'))
        for row in rows:
            if len(row) <= max(kind_col, start_col, end_col) or row[kind_col] != 'oplist':
                continue
            start, end_addr = int(row[start_col], 16), int(row[end_col], 16)
            records, stop, pos, _op = walk(view, start, 0xFF, lens)
            if stop == 'end' and pos == end_addr:
                add(start, view.has_x(start - 1))
    if sources.get('scan'):
        for brk, ram, _length in read_scan(sources['scan']):
            add(ram, True)
    return lists


def read_patch_rows(path, bank):
    """{ram label of the first op: set of offsets} from a patches TSV (decimal offsets)."""
    try:
        header, rows = kb.read_tsv(path)
    except OSError:
        kb.die(f'error: cannot read {path}', 2)
    for name in ('list', 'offset'):
        if name not in header:
            kb.die(f'error: {path} has no {name} column', 2)
    list_col, offset_col = header.index('list'), header.index('offset')
    patched = {}
    for row in rows:
        if len(row) <= max(list_col, offset_col):
            kb.die(f'error: short row in {path}: {row!r}', 2)
        start = int(row[list_col], 16) + 1
        patched.setdefault(label(start, bank), set()).add(int(row[offset_col], 10))
    return patched


def read_hand_columns(path):
    """{identity: (refs, routine, name)} of an existing oplists.tsv, or {}."""
    if not os.path.exists(path):
        return {}
    header, rows = kb.read_tsv(path)
    if header != COLLECT_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.1', 2)
    hand = {}
    for row in rows:
        values = dict(zip(header, row))
        if values['disk'] != '-':
            key = ('c', values['disk'], values['track'], values['sector'], values['offset'])
        else:
            key = ('r', values['ram'])
        hand[key] = tuple(values[name] for name in HAND_COLUMNS)
    return hand


def disk_coordinate(hits, region, offset):
    """(disk, track, sector, offset) of the byte at region offset, or None.

    Only full hits count. None also when no coordinate or more than one.
    """
    found = set()
    for hit in hits:
        if hit.region == region and hit.offset <= offset < hit.offset + kb.SECTOR_SIZE:
            found.add((hit.disk, f'{hit.track:02X}', f'{hit.sector:02X}',
                       f'{offset - hit.offset:02X}'))
    return found.pop() if len(found) == 1 else None


def cmd_collect(args):
    lens = read_ops(os.path.join(args.kb, 'ops.tsv'))
    classes = read_classes(os.path.join(args.kb, 'ops.tsv'))
    disk_order = {row[0]: index for index, row in enumerate(loadmap.read_disks(args.kb))}
    try:
        header, image_rows = kb.read_tsv(os.path.join(args.kb, 'images.tsv'))
    except OSError:
        kb.die(f'error: cannot read {args.kb}/images.tsv', 2)
    sectors = provenance.disk_sectors(args.kb, args.disks)

    # identity -> merged row; the first image (images.tsv order) fixes ram and evidence.
    merged = {}
    for image_row in image_rows:
        image = image_row[0]
        prefix = os.path.join(args.work, image)
        hits = None
        for bank in (1, 2):
            sources = {}
            for kind in ('scan', 'reach'):
                path = f'{prefix}.b{bank}.{kind}.tsv'
                sources[kind] = path if os.path.exists(path) else None
            if not any(sources.values()):
                continue
            lists = read_list_image(prefix, bank, lens, sources)
            patched = {}
            patch_path = f'{prefix}.b{bank}.patches.tsv'
            if os.path.exists(patch_path):
                patched = read_patch_rows(patch_path, bank)
            if lists and hits is None:
                regions = provenance.read_regions(prefix)
                hits = provenance.find_sectors(regions, sectors)
                hits = [hit for hit in hits if hit.kind == 'full']
            for ram, (start, ops, length, observed, _brk) in lists.items():
                region = 'main' if start < ROM_START else (
                    ('lc1' if bank == 1 else 'lc2') if start < HIGH_START else 'hi')
                base = {'main': 0, 'lc1': ROM_START, 'lc2': ROM_START, 'hi': HIGH_START}[region]
                coordinate = disk_coordinate(hits, region, start - base)
                key = ('c',) + coordinate if coordinate else ('r', ram)
                if key not in merged:
                    merged[key] = {'ram': ram, 'ops': ops, 'length': length,
                                   'observed': observed, 'images': [], 'patched': set(),
                                   'coordinate': coordinate}
                row = merged[key]
                if row['ops'] != ops or row['length'] != length:
                    kb.die(f'error: {image} list {ram} differs from an earlier image', 2)
                row['observed'] = row['observed'] or observed
                if image not in row['images']:
                    row['images'].append(image)
                row['patched'] |= patched.get(ram, set())

    hand = read_hand_columns(os.path.join(args.kb, 'oplists.tsv'))
    out = []
    for key, row in merged.items():
        ops = row['ops']
        coordinate = row['coordinate']
        disk, track, sector, offset = coordinate if coordinate else ('-', '-', '-', '-')
        images = row['images']
        evidence = f'oplist:{images[0]}' + (f',+{len(images) - 1}' if len(images) > 1 else '')
        patched = ','.join(f'{value:02X}' for value in sorted(row['patched'])) or '-'
        classes_of = sorted({classes.get(op, '-') for op in ops})
        hand_values = hand.get(key, ('-', '-', '-'))
        out.append([disk, track, sector, offset, row['ram'], str(row['length']),
                    ','.join(f'{op:02X}' for op in ops), ','.join(classes_of), patched,
                    *hand_values, 'observed' if row['observed'] else 'inferred', evidence])
    out.sort(key=lambda r: (0, disk_order[r[0]], int(r[1], 16), int(r[2], 16), int(r[3], 16))
             if r[0] != '-' else (1, 0, 0, 0, r[4]))
    kb.write_tsv(os.path.join(args.kb, 'oplists.tsv'), COLLECT_HEADER, out)
    observed = sum(1 for r in out if r[12] == 'observed')
    with_coord = sum(1 for r in out if r[0] != '-')
    print(f'oplist: {len(out)} lists, {observed} observed, {with_coord} with a disk coordinate',
          file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Read lists of fixed-length records that follow a trigger byte.')
    sub = parser.add_subparsers(dest='command', required=True)

    def common(p):
        p.add_argument('--image', required=True, metavar='PREFIX',
                       help='image prefix: PREFIX.ram, .lc and (scan) .acc')
        p.add_argument('--bank', type=int, choices=(1, 2), default=2,
                       help='language-card bank at $D000-$DFFF (default 2)')
        p.add_argument('--ops', required=True, metavar='FILE',
                       help='TSV with columns op (hex) and len_min (decimal; - = unknown '
                            'length, the op is not stepped over)')
        p.add_argument('--end', default='FF', metavar='HEX',
                       help='terminator byte (default FF)')

    dec = sub.add_parser('decode', help='decode one list from an address')
    common(dec)
    dec.add_argument('--addr', required=True, metavar='HEX', help='address of the first op')
    dec.set_defaults(func=cmd_decode)

    scan = sub.add_parser('scan', help='find and decode every list after a trigger')
    common(scan)
    scan.add_argument('--trigger', default='00', metavar='HEX',
                      help='trigger byte (default 00)')
    scan.add_argument('--out', required=True, metavar='FILE', help='output TSV')
    scan.set_defaults(func=cmd_scan)

    pat = sub.add_parser('patches', help='bytes of ok lists that a store writes')
    pat.add_argument('--image', required=True, metavar='PREFIX',
                     help='image prefix: PREFIX.ram, .lc and .acc')
    pat.add_argument('--bank', type=int, choices=(1, 2), default=2,
                     help='language-card bank at $D000-$DFFF (default 2)')
    pat.add_argument('--ops', required=True, metavar='FILE',
                     help='TSV with columns op (hex) and len_min (decimal; - = unknown '
                          'length, the op is not stepped over)')
    pat.add_argument('--scan', required=True, metavar='FILE', help='scan TSV')
    pat.add_argument('--reach', metavar='FILE', help='reach TSV (obs and static rows)')
    pat.add_argument('--out', required=True, metavar='FILE', help='output TSV')
    pat.set_defaults(func=cmd_patches)

    col = sub.add_parser('collect', help='write oplists.tsv from the scan, reach and patches')
    col.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    col.add_argument('--work', required=True, metavar='DIR',
                     help='directory with <id>.bN.scan.tsv, .reach.tsv and .patches.tsv')
    col.add_argument('disks', nargs='+', metavar='DISKID=IMAGE', help='disk id and image path')
    col.set_defaults(func=cmd_collect)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
