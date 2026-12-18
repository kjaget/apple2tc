#!/usr/bin/env python3
"""Scene logs: decode a probe log against a drawing-op spec, and cut the decoded
rows into scenes at the key rows.

    scenelog.py decode   --spec FILE LOG
    scenelog.py scenes   --spec FILE RUN=DECODED [RUN=DECODED ...]
    scenelog.py segment  DECODED SEG

The probe's lines, one per line, the first word is the tag (numbers are decimal
unless named hex; HEX20 and HEX80 are hex bytes):
    O polls frame cycles depth ip HEX20     an op about to run
    T polls frame cycles x y len HEX80      the text core draws len bytes
    S polls frame cycles slot cell op       a selection (cell and op hex)
    H polls frame cycles name k=v ...       a hook outside the bytecode
    C n polls pc                            a key was accepted (pc is hex)
Any other line is ignored and counted on stderr. A line with a known tag and
the wrong fields is an error.

decode writes TSV, header row first: polls frame cycles depth call args. The
spec is drawops.tsv (op name kind args confidence evidence comment; op is hex,
args are name:type). Each O line of an op in the spec gives one row: call is
the spec name, args the operands as name=value, read from the bytes after the
op byte by type: u8 and u16 and u16be, u32be decimal; x8 two hex digits; a16
four hex digits; u16 and a16 little-endian, the others big-endian. O lines of
ops not in the spec are dropped and counted on stderr. A T line gives call
text and args x=X y=Y s="..." (the first min(len, 40) bytes, each shown as its
byte with the high bit cleared if that is $20-$7E, else as \\xNN of the byte;
" and \\ escaped with \\; ... after the quote when len > 40). An S line gives
call select and args slot=S cell=CC op=OO. An H line gives call = its name and
args = the rest of the line. A C line gives frame, cycles and depth -, call
key and args n=N pc=PC (pc in four hex digits). Rows of the other calls have depth -.

scenes reads decoded files (RUN=DECODED) and cuts each one at its key rows:
segment 0 is before the first key, segment k after key k, and a segment starts
with its key row. A segment with no row other than the key is skipped. Its sig
is the first 12 hex digits of the SHA-1 of its non-key rows' "call args" lines,
joined by newlines. One output row per distinct sig, in order of first
occurrence (runs in command-line order, then segments):
    sig screen screens count runs run seg polls first_frame last_frame
    next_frame ncalls calls texts slots
screen is the first screen call whose first argument is 0, else the first screen
call, as the op (hex) and the first argument's value (hex), or - if none. screens
lists all screen calls the same way, a repeat of the one before merged. count is
the number of segments with the sig, runs the number of distinct runs among them.
run, seg, polls are those of the first one (polls is 0 for segment 0).
first_frame and last_frame are the frames of its first and last non-key row.
next_frame is the first frame of the next kept segment of the same run. calls is
name:count sorted by name. texts are the s values of its text rows, joined by
" | ". slots are the args of its rows whose spec kind is slot, joined by "; ".
A row's kind is the spec kind of its call; text rows (call text) and select rows
(call select) are not spec rows and have no spec kind.

segment prints the header and the rows of one segment of a decoded file, with
its key row first (SEG 0 has no key row). Exit 2 if SEG is out of range.

Output is deterministic: no time stamps and no paths.
"""

import argparse
import collections
import hashlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kb  # noqa: E402

DECODED_HEADER = ['polls', 'frame', 'cycles', 'depth', 'call', 'args']
SCENES_HEADER = ['sig', 'screen', 'screens', 'count', 'runs', 'run', 'seg', 'polls',
                 'first_frame', 'last_frame', 'next_frame', 'ncalls', 'calls', 'texts',
                 'slots']
SPEC_HEADER = ['op', 'name', 'kind', 'args', 'confidence', 'evidence', 'comment']
KINDS = {'draw', 'text', 'number', 'sound', 'screen', 'slot', 'control'}
# type: (size, byte order, shown as hex)
TYPES = {
    'u8': (1, 'big', False),
    'x8': (1, 'big', True),
    'u16': (2, 'little', False),
    'a16': (2, 'little', True),
    'u16be': (2, 'big', False),
    'u32be': (4, 'big', False),
}
MAX_OPERANDS = 9  # HEX20 is 10 bytes: the op byte and 9 more
TEXT_SHOWN = 40


def die(message, status=1):
    print(f'scenelog: {message}', file=sys.stderr)
    sys.exit(status)


class Op:
    def __init__(self, op, name, kind, args):
        self.op = op
        self.name = name
        self.kind = kind
        self.args = args  # list of (name, type)


def parse_hex(text, what):
    try:
        return int(text, 16)
    except ValueError:
        die(f'{what} is not hex: {text!r}')


def parse_dec(text, what):
    try:
        return int(text, 10)
    except ValueError:
        die(f'{what} is not decimal: {text!r}')


def load_spec(path):
    header, rows = kb.read_tsv(path)
    if header != SPEC_HEADER:
        die(f'{path}: header must be {" ".join(SPEC_HEADER)}')
    ops = {}
    names = {}
    for row in rows:
        if len(row) != len(SPEC_HEADER):
            die(f'{path}: row with {len(row)} fields, expected {len(SPEC_HEADER)}')
        op = row[0]
        if len(op) != 2:
            die(f'{path}: op must be two hex digits: {op!r}')
        op = f'{parse_hex(op, "op"):02X}'
        if op in ops:
            die(f'{path}: op {op} listed twice')
        if row[2] not in KINDS:
            die(f'{path}: op {op} has kind {row[2]!r}')
        args = []
        if row[3] != '-':
            for part in row[3].split(','):
                name, _, typ = part.partition(':')
                if typ not in TYPES:
                    die(f'{path}: op {op} has type {typ!r}')
                args.append((name, typ))
        size = sum(TYPES[t][0] for _, t in args)
        if size > MAX_OPERANDS:
            die(f'{path}: op {op} has {size} operand bytes, more than {MAX_OPERANDS}')
        if row[1] in names:
            die(f'{path}: name {row[1]} listed twice')
        ops[op] = Op(op, row[1], row[2], args)
        names[row[1]] = ops[op]
    return ops, names


def format_operand(typ, chunk):
    size, order, hexa = TYPES[typ]
    value = int.from_bytes(chunk, order)
    if hexa:
        return f'{value:0{size * 2}X}'
    return str(value)


def operand_value(typ, text):
    """The integer of a formatted operand (decimal or hex by its type)."""
    return int(text, 16) if TYPES[typ][2] else int(text, 10)


def quote_text(data, total):
    out = []
    for b in data:
        m = b & 0x7F
        if 0x20 <= m <= 0x7E:
            c = chr(m)
            out.append('\\' + c if c in '"\\' else c)
        else:
            out.append(f'\\x{b:02X}')
    text = '"' + ''.join(out) + '"'
    if total > TEXT_SHOWN:
        text += '...'
    return text


def read_bytes(text, what):
    if text == '-':
        return b''
    if len(text) % 2:
        die(f'{what} has an odd number of hex digits')
    try:
        return bytes.fromhex(text)
    except ValueError:
        die(f'{what} is not hex')


def decode_log(spec_ops, lines):
    """Return (rows, dropped, ignored); a row is a list of six strings."""
    rows = []
    dropped = 0
    ignored = 0
    for lineno, line in enumerate(lines, 1):
        parts = line.rstrip('\n').split(' ')
        tag = parts[0]
        if tag == 'O':
            if len(parts) != 7:
                die(f'line {lineno}: O needs 6 fields')
            polls = parse_dec(parts[1], 'polls')
            frame = parse_dec(parts[2], 'frame')
            cycles = parse_dec(parts[3], 'cycles')
            depth = parse_dec(parts[4], 'depth')
            parse_hex(parts[5], 'ip')
            data = read_bytes(parts[6], 'HEX20')
            if not data:
                die(f'line {lineno}: O has no op byte')
            op = f'{data[0]:02X}'
            if op not in spec_ops:
                dropped += 1
                continue
            spec_op = spec_ops[op]
            pos = 1
            operands = []
            for name, typ in spec_op.args:
                size = TYPES[typ][0]
                chunk = data[pos:pos + size]
                if len(chunk) != size:
                    die(f'line {lineno}: op {op} needs {size} operand bytes')
                operands.append(f'{name}={format_operand(typ, chunk)}')
                pos += size
            rows.append([str(polls), str(frame), str(cycles), str(depth), spec_op.name,
                         ' '.join(operands) or '-'])
        elif tag == 'T':
            if len(parts) != 8:
                die(f'line {lineno}: T needs 7 fields')
            polls = parse_dec(parts[1], 'polls')
            frame = parse_dec(parts[2], 'frame')
            cycles = parse_dec(parts[3], 'cycles')
            x = parse_dec(parts[4], 'x')
            y = parse_dec(parts[5], 'y')
            length = parse_dec(parts[6], 'len')
            data = read_bytes(parts[7], 'HEX80')
            shown = min(length, TEXT_SHOWN)
            if len(data) < shown:
                die(f'line {lineno}: HEX80 has {len(data)} bytes, need {shown}')
            args = f'x={x} y={y} s={quote_text(data[:shown], length)}'
            rows.append([str(polls), str(frame), str(cycles), '-', 'text', args])
        elif tag == 'S':
            if len(parts) != 7:
                die(f'line {lineno}: S needs 6 fields')
            polls = parse_dec(parts[1], 'polls')
            frame = parse_dec(parts[2], 'frame')
            cycles = parse_dec(parts[3], 'cycles')
            slot = parse_dec(parts[4], 'slot')
            cell = f'{parse_hex(parts[5], "cell"):02X}'
            op = f'{parse_hex(parts[6], "op"):02X}'
            rows.append([str(polls), str(frame), str(cycles), '-', 'select',
                         f'slot={slot} cell={cell} op={op}'])
        elif tag == 'H':
            if len(parts) < 5:
                die(f'line {lineno}: H needs a name')
            polls = parse_dec(parts[1], 'polls')
            frame = parse_dec(parts[2], 'frame')
            cycles = parse_dec(parts[3], 'cycles')
            rest = ' '.join(parts[5:]) or '-'
            rows.append([str(polls), str(frame), str(cycles), '-', parts[4], rest])
        elif tag == 'C':
            if len(parts) != 4:
                die(f'line {lineno}: C needs 3 fields')
            n = parse_dec(parts[1], 'n')
            polls = parse_dec(parts[2], 'polls')
            pc = parse_hex(parts[3], 'pc')
            rows.append([str(polls), '-', '-', '-', 'key', f'n={n} pc={pc:04X}'])
        else:
            ignored += 1
    return rows, dropped, ignored


def write_tsv(header, rows):
    out = ['\t'.join(header)]
    out.extend('\t'.join(row) for row in rows)
    sys.stdout.write('\n'.join(out) + '\n')


def cmd_decode(args):
    ops, _ = load_spec(args.spec)
    with open(args.log, encoding='utf-8') as f:
        lines = f.read().split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    rows, dropped, ignored = decode_log(ops, lines)
    write_tsv(DECODED_HEADER, rows)
    if dropped:
        print(f'scenelog: dropped {dropped} O lines for ops not in the spec', file=sys.stderr)
    if ignored:
        print(f'scenelog: ignored {ignored} other lines', file=sys.stderr)
    return 0


def read_decoded(path):
    header, rows = kb.read_tsv(path)
    if header != DECODED_HEADER:
        die(f'{path}: header must be {" ".join(DECODED_HEADER)}')
    for row in rows:
        if len(row) != len(DECODED_HEADER):
            die(f'{path}: row with {len(row)} fields, expected {len(DECODED_HEADER)}')
    return rows


def split_segments(rows):
    """Segments as dicts: key (a row or None) and rows (the non-key rows)."""
    segs = [{'key': None, 'rows': []}]
    for row in rows:
        if row[4] == 'key':
            segs.append({'key': row, 'rows': []})
        else:
            segs[-1]['rows'].append(row)
    return segs


def row_kind(name, names):
    if name == 'text':
        return 'text'
    op = names.get(name)
    return op.kind if op else '-'


def screen_text(row, names):
    """(op, first argument value as hex or -, first argument is 0) for a screen row."""
    op = names[row[4]]
    if row[5] == '-':
        return op.op, '-', False
    first = row[5].split(' ')[0].split('=', 1)[1]
    typ = op.args[0][1]
    value = operand_value(typ, first)
    return op.op, f'{value:02X}', value == 0


def scene_record(run, index, seg, names):
    rows = seg['rows']
    screens = []
    for row in rows:
        if row_kind(row[4], names) == 'screen':
            op, arg, zero = screen_text(row, names)
            screens.append((f'{op} {arg}', zero))
    if not screens:
        screen = '-'
    else:
        chosen = next((s for s, zero in screens if zero), screens[0][0])
        screen = chosen
    merged = []
    for text, _ in screens:
        if not merged or merged[-1] != text:
            merged.append(text)
    counts = collections.Counter(row[4] for row in rows)
    texts = [row[5].split(' s=', 1)[1] for row in rows if row[4] == 'text']
    slots = [row[5] for row in rows if row_kind(row[4], names) == 'slot']
    text = '\n'.join(f'{row[4]} {row[5]}' for row in rows)
    return {
        'sig': hashlib.sha1(text.encode('utf-8')).hexdigest()[:12],
        'screen': screen,
        'screens': ','.join(merged) or '-',
        'run': run,
        'seg': str(index),
        'polls': seg['key'][0] if seg['key'] else '0',
        'first_frame': rows[0][1],
        'last_frame': rows[-1][1],
        'ncalls': str(len(rows)),
        'calls': ','.join(f'{n}:{counts[n]}' for n in sorted(counts)),
        'texts': ' | '.join(texts) or '-',
        'slots': '; '.join(slots) or '-',
    }


def cmd_scenes(args):
    _, names = load_spec(args.spec)
    records = []
    for item in args.runs:
        run, sep, path = item.partition('=')
        if not sep or not run or not path:
            die(f'expected RUN=DECODED, got {item!r}', 2)
        segs = split_segments(read_decoded(path))
        kept = [(k, s) for k, s in enumerate(segs) if s['rows']]
        for pos, (k, seg) in enumerate(kept):
            rec = scene_record(run, k, seg, names)
            if pos + 1 < len(kept):
                rec['next_frame'] = kept[pos + 1][1]['rows'][0][1]
            else:
                rec['next_frame'] = '-'
            records.append(rec)
    by_sig = collections.OrderedDict()
    for rec in records:
        if rec['sig'] not in by_sig:
            first = dict(rec)
            first['runs_set'] = set()
            first['count'] = 0
            by_sig[rec['sig']] = first
        entry = by_sig[rec['sig']]
        entry['count'] += 1
        entry['runs_set'].add(rec['run'])
    out = []
    for entry in by_sig.values():
        out.append([
            entry['sig'], entry['screen'], entry['screens'], str(entry['count']),
            str(len(entry['runs_set'])), entry['run'], entry['seg'], entry['polls'],
            entry['first_frame'], entry['last_frame'], entry['next_frame'],
            entry['ncalls'], entry['calls'], entry['texts'], entry['slots'],
        ])
    write_tsv(SCENES_HEADER, out)
    return 0


def cmd_segment(args):
    rows = read_decoded(args.decoded)
    segs = split_segments(rows)
    if not 0 <= args.seg < len(segs):
        die(f'segment {args.seg} is out of range (0 to {len(segs) - 1})', 2)
    seg = segs[args.seg]
    out = ([seg['key']] if seg['key'] else []) + seg['rows']
    write_tsv(DECODED_HEADER, out)
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(
        description='Decode probe scene logs against drawops.tsv, and cut them into scenes.')
    sub = parser.add_subparsers(dest='command', required=True)

    p = sub.add_parser('decode', help='decode a probe log to TSV rows')
    p.add_argument('--spec', required=True, metavar='FILE', help='drawops.tsv')
    p.add_argument('log', metavar='LOG', help='the probe log')
    p.set_defaults(func=cmd_decode)

    p = sub.add_parser('scenes', help='cut decoded files at the key rows; one row per scene')
    p.add_argument('--spec', required=True, metavar='FILE', help='drawops.tsv')
    p.add_argument('runs', nargs='+', metavar='RUN=DECODED',
                   help='a run name and a decode output file')
    p.set_defaults(func=cmd_scenes)

    p = sub.add_parser('segment', help='print the rows of one segment of a decoded file')
    p.add_argument('decoded', metavar='DECODED', help='a decode output file')
    p.add_argument('seg', metavar='SEG', type=int, help='segment number (0 before the first key)')
    p.set_defaults(func=cmd_segment)

    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
