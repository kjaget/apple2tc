#!/usr/bin/env python3
"""Find data in an image: text, and the tables the program reads or indexes.

    datafind.py strings --image WORK/<id> [--min 4] [--reach FILE --bank B]
    datafind.py tables  --image WORK/<id> --reach FILE [--bank B]

strings: text among the bytes not claimed as code. Apple II text is high-bit
ASCII ($A0-$FE, and $8D for a carriage return) or plain ASCII ($20-$7E, and $0D),
with $00 allowed once as a terminator at the end of a run. A run is reported
if it has at least --min bytes (default 4) and at least 3 letters. Output TSV
`region start end style text read`: style is high, low or mixed; text is the
run with the high bit cleared and non-printable bytes as `.`; read is `read=yes`
if some byte has an R flag in the .acc, else `-`. start and end are offsets in
the region (see regions.py); end includes a `$00` terminator, which is not in
the text.

tables: observed data ranges, not claimed as code. A range is a maximal run of
R or B flagged bytes, merged over gaps of at most 2 bytes (kind `data-obs`,
note `read`). A B flag at b marks a table based at b; it extends to the highest
R offset within 256 bytes of b, stopping at the first claimed code byte (kind
`data-obs`, note `table base=XXXX`). Output TSV `kind region start end note`.

Code claims come from --reach (reach.py output, CPU addresses). A claim at
$D000-$DFFF applies to the language-card bank given by --bank only, so one call
covers main, that bank and high RAM (the other bank is not scanned); run it once
per bank.

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T10). Standard library only.
"""

import argparse
import sys

import dispatch
import regions

FLAG_R = 2
FLAG_B = 8
MERGE_GAP = 2
TABLE_SPAN = 256
PRINTABLE = range(0x20, 0x7F)
HIGH_PRINTABLE = range(0xA0, 0xFF)
CR_LOW = 0x0D
CR_HIGH = 0x8D
TERMINATOR = 0x00


def is_high_text(byte):
    return byte in HIGH_PRINTABLE or byte == CR_HIGH


def is_low_text(byte):
    return byte in PRINTABLE or byte == CR_LOW


def decode(chunk):
    """The text of a run: high bit cleared, printable bytes kept, others as '.'."""
    out = []
    for byte in chunk:
        low = byte & 0x7F
        out.append(chr(low) if low in PRINTABLE else '.')
    return ''.join(out)


def text_runs(data, claimed_or_none):
    """(start, end) of runs of text bytes in data. claimed_or_none(i) says a byte is code."""
    runs = []
    i = 0
    size = len(data)
    while i < size:
        if claimed_or_none(i) or not (is_high_text(data[i]) or is_low_text(data[i])):
            i += 1
            continue
        start = i
        while i < size and not claimed_or_none(i) and (
                is_high_text(data[i]) or is_low_text(data[i])):
            i += 1
        end = i - 1
        if i < size and data[i] == TERMINATOR and not claimed_or_none(i):
            end = i
        runs.append((start, end))
    return runs


def classify_run(chunk):
    """(style, letters): style is high, low or mixed; letters counts the A-Z and a-z letters."""
    body = chunk.rstrip(bytes([TERMINATOR]))
    has_high = any(is_high_text(b) for b in body)
    has_low = any(is_low_text(b) for b in body)
    if has_high and has_low:
        style = 'mixed'
    elif has_high:
        style = 'high'
    else:
        style = 'low'
    letters = sum(1 for b in body if chr(b & 0x7F).isascii() and chr(b & 0x7F).isalpha())
    return style, letters


def claimed_map(rows, region_for_claims):
    """A bytearray per region: 1 where a code claim (obs or static) covers the byte."""
    claimed = {name: bytearray(regions.SIZES[name]) for name in regions.REGION_ORDER}
    for kind, start, end, _note in rows:
        if kind not in ('obs', 'static'):
            continue
        for addr in range(start, end + 1):
            mapped = region_for_claims(addr)
            if mapped is not None:
                name, offset = mapped
                claimed[name][offset] = 1
    return claimed


def scanned_regions(bank):
    """Main RAM, the language-card bank this call is for, and high RAM (not the other bank)."""
    own = regions.LC1 if bank == 1 else regions.LC2
    return [regions.MAIN, own, regions.HI]


def cmd_strings(args, regions_data, acc, claimed):
    min_run = args.min
    rows = []
    for name in scanned_regions(args.bank):
        data = regions_data[name]
        flags = regions.flags_of(acc, name)
        for start, end in text_runs(data, lambda i, c=claimed[name]: c[i]):
            if end - start + 1 < min_run:
                continue
            chunk = data[start:end + 1]
            style, letters = classify_run(chunk)
            if letters < 3:
                continue
            read = any(flags[i] & FLAG_R for i in range(start, end + 1))
            text = decode(chunk.rstrip(bytes([TERMINATOR])))
            rows.append((name, start, end, style, text, 'read=yes' if read else '-'))
    print('region\tstart\tend\tstyle\ttext\tread')
    for name, start, end, style, text, read in rows:
        print(f'{name}\t{start:04X}\t{end:04X}\t{style}\t{text}\t{read}')
    print(f'datafind strings: {len(rows)} runs', file=sys.stderr)
    return 0


def table_ranges(flags, claimed):
    """(merged R ranges, B tables) of one region: ranges as (start, end), tables as (base, end)."""
    size = len(flags)
    ranges = []
    for p in range(size):
        if not (flags[p] & FLAG_R) or claimed[p]:
            continue
        if ranges:
            last = ranges[-1][1]
            gap = range(last + 1, p)
            if len(gap) <= MERGE_GAP and not any(claimed[k] for k in gap):
                ranges[-1][1] = p
                continue
        ranges.append([p, p])
    ranges = [tuple(r) for r in ranges]
    tables = []
    for b in range(size):
        if not (flags[b] & FLAG_B) or claimed[b]:
            continue
        end = b
        for o in range(b, min(size, b + TABLE_SPAN)):
            if claimed[o]:
                break
            if flags[o] & FLAG_R:
                end = o
        tables.append((b, end))
    return ranges, tables


def cmd_tables(args, regions_data, acc, claimed):
    out = []
    for name in scanned_regions(args.bank):
        ranges, tables = table_ranges(regions.flags_of(acc, name), claimed[name])
        for start, end in ranges:
            out.append(('data-obs', name, start, end, 'read'))
        for base, end in tables:
            out.append(('data-obs', name, base, end, f'table base={base:04X}'))
    print('kind\tregion\tstart\tend\tnote')
    for kind, name, start, end, note in out:
        print(f'{kind}\t{name}\t{start:04X}\t{end:04X}\t{note}')
    print(f'datafind tables: {len(out)} ranges', file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Find text and data tables in a memory image.')
    sub = parser.add_subparsers(dest='command', required=True)
    p_str = sub.add_parser('strings', help='text among the bytes not claimed as code')
    p_str.add_argument('--image', required=True, metavar='PREFIX')
    p_str.add_argument('--min', type=int, default=4, help='shortest run (default 4)')
    p_str.add_argument('--reach', metavar='FILE', help='reach.py output: exclude code claims')
    p_str.add_argument('--bank', type=int, choices=(1, 2), default=2)
    p_str.set_defaults(func=cmd_strings)
    p_tab = sub.add_parser('tables', help='observed data ranges and based tables')
    p_tab.add_argument('--image', required=True, metavar='PREFIX')
    p_tab.add_argument('--reach', required=True, metavar='FILE', help='reach.py output')
    p_tab.add_argument('--bank', type=int, choices=(1, 2), default=2)
    p_tab.set_defaults(func=cmd_tables)
    return parser


def main():
    args = build_parser().parse_args()
    regions_data, acc = regions.read_image(args.image)
    rows = dispatch.read_reach(args.reach) if args.reach else []

    def region_for_claims(addr):
        return regions.from_cpu(addr, args.bank)

    claimed = claimed_map(rows, region_for_claims)
    return args.func(args, regions_data, acc, claimed)


if __name__ == '__main__':
    sys.exit(main())
