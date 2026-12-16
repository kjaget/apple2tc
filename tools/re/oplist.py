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

The image is PREFIX.ram, .lc and (scan only) .acc, as images.py build writes
them. The view is the 64 KiB address space as reach.py sees it: main RAM, the
language card's bank (--bank, default 2) at $D000-$DFFF, high RAM at
$E000-$FFFF. $C000-$CFFF is not in the view; a list that reaches it overruns.

--ops is a TSV with columns `op` (2 hex digits) and `len_min` (decimal, the op
byte included). Other columns are ignored.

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

walk() and read_view() are importable for other tools in tools/re.
Standard library only; uses kb.
"""

import argparse
import sys

import kb
import op6502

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
    """Return {op: len_min} from an ops TSV; exit 2 on bad input."""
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
            length = int(row[len_col], 10)
        except ValueError:
            kb.die(f'error: bad op or len_min in {path}: {row!r}', 2)
        if not 0 <= op <= 0xFF or length < 1:
            kb.die(f'error: op must be 00-FF and len_min at least 1 in {path}: {row!r}', 2)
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
                       help='TSV with columns op (hex) and len_min (decimal)')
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
                     help='TSV with columns op (hex) and len_min (decimal)')
    pat.add_argument('--scan', required=True, metavar='FILE', help='scan TSV')
    pat.add_argument('--reach', metavar='FILE', help='reach TSV (obs and static rows)')
    pat.add_argument('--out', required=True, metavar='FILE', help='output TSV')
    pat.set_defaults(func=cmd_patches)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
