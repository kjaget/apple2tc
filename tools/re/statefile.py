#!/usr/bin/env python3
"""Read, compare and edit machine state files (.a2st).

A state file is the magic A2STATE1 followed by sections, each a 4-byte ASCII tag,
a 32-bit little-endian payload length and the payload. RAM is the 65,536-byte
main memory snapshot; LC is the 16,384-byte language-card copy (bank 1, bank 2,
high half). Unknown tags are kept and skipped. Address spaces:

  main   $0000-$BFFF  RAM
  bank1  $D000-$DFFF  LC offset 0      (needs --bank 1)
  bank2  $D000-$DFFF  LC offset $1000  (needs --bank 2)
  high   $E000-$FFFF  LC offset $2000

Subcommands:
  statefile.py info STATE
  statefile.py hash STATE [--exclude FILE]...
  statefile.py diff A B [--exclude FILE]...
  statefile.py peek STATE ADDR [LEN] [--bank 1|2]
  statefile.py poke STATE OUT ADDR=HEX [ADDR=HEX]... [--bank 1|2]

Exit 2 for bad input. The functions read_state, write_state, load_excludes,
state_hash and diff_states are also used by other tools in this directory.
Parent plan: docs/plans/2026-12-14-eos-understanding-plan.md (P6).
"""

import argparse
import hashlib
import os
import re
import sys

import checkpoint
import kb

MAGIC = b'A2STATE1'
SECTION_HEADER_SIZE = 8
RAM_SIZE = 0x10000
LC_SIZE = 0x4000
# space name -> (first CPU address, last CPU address, section tag, offset of its first byte)
SPACES = {
    'main': (0x0000, 0xBFFF, 'RAM ', 0x0000),
    'bank1': (0xD000, 0xDFFF, 'LC  ', 0x0000),
    'bank2': (0xD000, 0xDFFF, 'LC  ', 0x1000),
    'high': (0xE000, 0xFFFF, 'LC  ', 0x2000),
}
SPACE_ORDER = ['main', 'bank1', 'bank2', 'high']
HEX_ADDR = re.compile(r'[0-9A-Fa-f]{1,4}')
HEX_BYTES = re.compile(r'(?:[0-9A-Fa-f]{2})+')


def die(message, status=2):
    kb.die(message, status)


def read_state(path):
    """Return [(tag, payload bytes)] in file order; exit 2 on a bad file."""
    try:
        with open(path, 'rb') as f:
            data = f.read()
    except OSError as err:
        die(f'error: cannot read {path}: {err.strerror}')
    if data[:len(MAGIC)] != MAGIC:
        die(f'error: {path}: not a state file (bad magic)')
    sections = []
    pos = len(MAGIC)
    while pos < len(data):
        if pos + SECTION_HEADER_SIZE > len(data):
            die(f'error: {path}: short section header at byte {pos}')
        tag_bytes = data[pos:pos + 4]
        try:
            tag = tag_bytes.decode('ascii')
        except UnicodeDecodeError:
            die(f'error: {path}: section tag at byte {pos} is not ASCII')
        length = int.from_bytes(data[pos + 4:pos + 8], 'little')
        start = pos + SECTION_HEADER_SIZE
        if start + length > len(data):
            die(f'error: {path}: section {tag!r} is {length} bytes but the file ends first')
        sections.append((tag, data[start:start + length]))
        pos = start + length
    return sections


def write_state(path, sections):
    """Write sections (as read_state returns them) through PATH.tmp and os.replace."""
    tmp = path + '.tmp'
    with open(tmp, 'wb') as f:
        f.write(MAGIC)
        for tag, payload in sections:
            f.write(tag.encode('ascii'))
            f.write(len(payload).to_bytes(4, 'little'))
            f.write(payload)
    os.replace(tmp, path)


def find_section(sections, tag, path):
    """Return the payload of the first section with TAG; exit 2 if missing."""
    for name, payload in sections:
        if name == tag:
            return payload
    die(f'error: {path}: no {tag!r} section')


def memory_spaces(sections, path):
    """Return the four address spaces as {name: bytearray}; exit 2 if RAM or LC is bad."""
    ram = find_section(sections, 'RAM ', path)
    lc = find_section(sections, 'LC  ', path)
    if len(ram) != RAM_SIZE:
        die(f'error: {path}: RAM section is {len(ram)} bytes, want {RAM_SIZE}')
    if len(lc) != LC_SIZE:
        die(f'error: {path}: LC section is {len(lc)} bytes, want {LC_SIZE}')
    spaces = {}
    for name in SPACE_ORDER:
        first, last, tag, base = SPACES[name]
        source = ram if tag == 'RAM ' else lc
        spaces[name] = bytearray(source[base:base + last - first + 1])
    return spaces


def load_excludes(paths):
    """Return the sorted [(lo, hi)] ranges of all exclude files; exit 2 if bad."""
    ranges = []
    for path in paths:
        ranges.extend(checkpoint.read_excludes(path))
    return sorted(ranges)


def excluded_offsets(name, ranges):
    """Return the set of offsets within space NAME that EXCLUDES covers."""
    first, last, _, _ = SPACES[name]
    covered = set()
    for lo, hi in ranges:
        for address in range(max(lo, first), min(hi, last) + 1):
            covered.add(address - first)
    return covered


def state_hash(sections, excludes, path='state'):
    """Return the first 16 hex digits of SHA-256 over the spaces, excluded bytes zeroed."""
    spaces = memory_spaces(sections, path)
    digest = hashlib.sha256()
    for name in SPACE_ORDER:
        data = spaces[name]
        for offset in excluded_offsets(name, excludes):
            data[offset] = 0
        digest.update(bytes(data))
    return digest.hexdigest()[:16]


def diff_states(a, b, excludes, path_a='A', path_b='B'):
    """Return ([(space, lo, hi)] runs of differing bytes, count of differing bytes)."""
    spaces_a = memory_spaces(a, path_a)
    spaces_b = memory_spaces(b, path_b)
    runs = []
    count = 0
    for name in SPACE_ORDER:
        first = SPACES[name][0]
        skip = excluded_offsets(name, excludes)
        differing = [offset for offset in range(len(spaces_a[name]))
                     if offset not in skip and spaces_a[name][offset] != spaces_b[name][offset]]
        count += len(differing)
        start = None
        previous = None
        for offset in differing + [None]:
            if start is not None and (offset is None or offset != previous + 1):
                runs.append((name, first + start, first + previous))
                start = None
            if offset is not None:
                if start is None:
                    start = offset
                previous = offset
    return runs, count


def locate(address, bank):
    """Return (space name, section tag, index in section) for one CPU address.

    Exits 2 for $C000-$CFFF, for $D000-$DFFF without BANK, and for addresses
    above $FFFF. BANK is ignored outside $D000-$DFFF.
    """
    if not 0 <= address <= 0xFFFF:
        die(f'error: address {address:04X} is outside $0000-$FFFF')
    if address < 0xC000:
        name = 'main'
    elif address < 0xD000:
        die(f'error: address {address:04X} is in the I/O range $C000-$CFFF')
    elif address < 0xE000:
        if bank not in (1, 2):
            die(f'error: address {address:04X} needs --bank 1 or --bank 2')
        name = 'bank1' if bank == 1 else 'bank2'
    else:
        name = 'high'
    first, _, tag, base = SPACES[name]
    return name, tag, base + address - first


def peek_bytes(sections, path, address, length, bank):
    """Return the bytes at ADDRESS..ADDRESS+LENGTH-1 as the section copies hold them."""
    out = bytearray()
    for address_i in range(address, address + length):
        _, tag, index = locate(address_i, bank)
        out.append(find_section(sections, tag, path)[index])
    return bytes(out)


def parse_address(text):
    """Return an address parsed from 1-4 hex digits; exit 2 otherwise."""
    if not HEX_ADDR.fullmatch(text):
        die(f'error: address {text!r} is not 1 to 4 hex digits')
    return int(text, 16)


def parse_edit(text):
    """Return (address, bytes) for an ADDR=HEX argument; exit 2 if bad."""
    if '=' not in text:
        die(f'error: expected ADDR=HEX, got {text!r}')
    addr_text, hex_text = text.split('=', 1)
    address = parse_address(addr_text)
    if not HEX_BYTES.fullmatch(hex_text):
        die(f'error: {text!r}: the value is not whole hex bytes')
    data = bytes.fromhex(hex_text)
    if address + len(data) - 1 > 0xFFFF:
        die(f'error: {text!r}: bytes run past $FFFF')
    return address, data


def poke_sections(sections, path, edits, bank):
    """Return new sections with the bytes of EDITS [(address, bytes)] changed."""
    new = [(tag, bytearray(payload)) for tag, payload in sections]
    for address, data in edits:
        for offset, value in enumerate(data):
            _, tag, index = locate(address + offset, bank)
            target = [payload for name, payload in new if name == tag]
            if not target:
                die(f'error: {path}: no {tag!r} section')
            target[0][index] = value
    return [(tag, bytes(payload)) for tag, payload in new]


def text_lines(payload, tag):
    """Return the lines of a text section; exit 2 if it is not ASCII."""
    try:
        return payload.decode('ascii').splitlines()
    except UnicodeDecodeError:
        die(f'error: {tag!r} section is not text')


def info_lines(sections):
    """Return the lines of the info report: INFO lines, sections, then counters."""
    lines = []
    for tag, payload in sections:
        if tag == 'INFO':
            lines.extend(text_lines(payload, tag))
    for tag, payload in sections:
        lines.append(f'section {tag.rstrip()} {len(payload)}')
    for tag, payload in sections:
        if tag == 'PROB':
            for line in text_lines(payload, tag):
                if line.strip():
                    parts = line.split(None, 1)
                    if len(parts) != 2:
                        die(f'error: PROB line {line!r} is not NAME VALUE')
                    lines.append(f'counter {parts[0]} {parts[1].strip()}')
    return lines


def cmd_info(args):
    sections = read_state(args.state)
    print('\n'.join(info_lines(sections)))
    return 0


def cmd_hash(args):
    sections = read_state(args.state)
    print(state_hash(sections, load_excludes(args.exclude), args.state))
    return 0


def cmd_diff(args):
    excludes = load_excludes(args.exclude)
    runs, count = diff_states(read_state(args.a), read_state(args.b), excludes, args.a, args.b)
    for name, lo, hi in runs:
        print(f'{name} {lo:04X} {hi:04X}')
    print(f'differ {count}')
    return 0


def cmd_peek(args):
    sections = read_state(args.state)
    address = parse_address(args.address)
    length = args.length
    if length < 1 or address + length - 1 > 0xFFFF:
        die(f'error: length {length} from {address:04X} is outside $0000-$FFFF')
    memory_spaces(sections, args.state)
    data = peek_bytes(sections, args.state, address, length, args.bank)
    for start in range(0, len(data), 16):
        chunk = data[start:start + 16]
        print(f'{address + start:04X}: ' + ' '.join(f'{b:02X}' for b in chunk))
    return 0


def cmd_poke(args):
    sections = read_state(args.state)
    edits = [parse_edit(text) for text in args.edits]
    memory_spaces(sections, args.state)
    new = poke_sections(sections, args.state, edits, args.bank)
    write_state(args.out, new)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Read, compare and edit .a2st machine state files.')
    sub = parser.add_subparsers(dest='command', required=True)

    p = sub.add_parser('info', help='print INFO lines, sections and probe counters')
    p.add_argument('state')
    p.set_defaults(func=cmd_info)

    p = sub.add_parser('hash', help='hash of the memory spaces, excluded bytes zeroed')
    p.add_argument('state')
    p.add_argument('--exclude', action='append', default=[], metavar='FILE',
                   help='exclude file: lo, hi, reason, confidence, evidence')
    p.set_defaults(func=cmd_hash)

    p = sub.add_parser('diff', help='runs of differing bytes between two states')
    p.add_argument('a')
    p.add_argument('b')
    p.add_argument('--exclude', action='append', default=[], metavar='FILE',
                   help='exclude file: lo, hi, reason, confidence, evidence')
    p.set_defaults(func=cmd_diff)

    p = sub.add_parser('peek', help='print bytes at an address, 16 per line')
    p.add_argument('state')
    p.add_argument('address', metavar='ADDR')
    p.add_argument('length', metavar='LEN', type=int, nargs='?', default=1)
    p.add_argument('--bank', type=int, choices=(1, 2), help='language-card bank for $D000')
    p.set_defaults(func=cmd_peek)

    p = sub.add_parser('poke', help='write a copy of a state with bytes changed')
    p.add_argument('state')
    p.add_argument('out')
    p.add_argument('edits', metavar='ADDR=HEX', nargs='+')
    p.add_argument('--bank', type=int, choices=(1, 2), help='language-card bank for $D000')
    p.set_defaults(func=cmd_poke)
    return parser


def main(argv=None):
    args = build_parser().parse_args(argv)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
