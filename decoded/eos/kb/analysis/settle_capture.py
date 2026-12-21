#!/usr/bin/env python3
"""Capture the original's quarter end for replay (EOS P12 T5).

Runs each case of settle-scenarios.tsv in a2run with a probe that prints the RAM ranges when the
PC first reaches each capture point, and writes settlement-replay.tsv.

  settle_capture.py --a2 PATH --images DIR --states DIR --work DIR --scenarios FILE --out FILE
                    [--case C]

Evidence for the addresses: notes/turn.md 4.1 and 4.3; the code bytes used as guards were read with
`view.py dis --image I00847f99` (E100-E132, EC95, EE7A), `--image I00549b52` (B74B, B7B8) and
`--image Icf9ed653` (9C03, 9D3C); the poll sites are those of the explored set's waits.tsv.
In the evidence column the --work directory is written as $WORK, so the bytes do not depend on it.
"""

import argparse
import csv
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
STATEFILE = HERE.parents[3] / 'tools' / 're' / 'statefile.py'
ROOTS = HERE.parent / 'explore-roots.tsv'

# (first address, length)
RANGES = [(0x0000, 0x100), (0x4000, 0x4600), (0x8600, 0xA00), (0x9200, 0x100), (0xA9B9, 5),
          (0xE000, 0x100), (0xF000, 0x500)]
STEPS = [0xE133, 0xE1B0, 0xE2E2, 0xE561, 0xE5CE, 0xE69F, 0xE794, 0xE939, 0xEA84, 0xEB64, 0xEC95,
         0xED46, 0xEDE7, 0xE12B, 0xEE7A]
ADDRS = dict([('op30', 0xB7B8)] + [(f's{i + 1}', a) for i, a in enumerate(STEPS)]
             + [('end', 0xB74B)])
ORDER = ['nq'] + list(ADDRS)
POLLS = [0x4677, 0x93FE, 0xEC8F]
POLL_GUARD = [0xAD, 0x00, 0xC0]
SIGNATURE = (0xE100, [0x20, 0x33, 0xE1])  # part $10 (part $13 has 69 73 20)
ROW_SIZE = 0x140
KEY_NAMES = {'Return': 13, 'Space': 32, 'Escape': 27}
FRAMES = 20000


def die(message):
    sys.exit(f'error: {message}')


def guard(address, data):
    return ' && '.join(f'peek8(${address + i:04X}) == ${b:02X}' for i, b in enumerate(data))


def print_block(tag, start, length, indent):
    """printf statements for LENGTH bytes at START, 31 words to a line (printf takes 32 arguments)."""
    out = []
    words = (length + 1) // 2
    for first in range(0, words, 31):
        count = min(31, words - first)
        address = start + 2 * first
        args = ', '.join(f'peek16(${address + 2 * i:04X})' for i in range(count))
        out.append(f'{indent}printf("{tag} %04X' + ' %04X' * count + f'\\n", ${address:04X}, {args})')
    return out


def poll_probes():
    out = []
    for site in POLLS:
        params = ', '.join(f'g{i} = peek8(${site + i:04X})' for i in range(3))
        cond = ' && '.join(f'g{i} == ${b:02X}' for i, b in enumerate(POLL_GUARD))
        out += [f'probe poll_{site:04X}({params}) {{ if ({cond}) {{ inc polls key polls }} }}',
                f'install poll_{site:04X} at ${site:04X}']
    return out


def capture_probe(root_pc):
    """The probe script; ROOT_PC is the pc of the restored state (point nq)."""
    flags = [f'f_{name.replace(":", "_")}' for name in ORDER]
    out = ['counter polls', 'counter armed', 'counter hit', 'counter cur', 'counter want']
    out += [f'counter {f}' for f in flags]
    signature = guard(*SIGNATURE)
    out += ['probe point() {', '  hit = 0',
            # The first instruction after the restore: the root, after the pokes, before the keys.
            f'  if (f_nq == 0 && pc == ${root_pc:04X}) {{ f_nq = 1 hit = 1 }}',
            f'  if (pc == $B7B8 && f_op30 == 0 && {guard(0xB7B8, [0, 0, 0x55, 0x0D])}) '
            '{ f_op30 = 1 hit = 1 }',
            f'  if (pc == $E100 && f_end == 0 && {signature}) armed = 1']
    for i, address in enumerate(STEPS):
        out.append(f'  if (pc == ${address:04X} && armed == 1 && f_s{i + 1} == 0 && {signature}) '
                   f'{{ f_s{i + 1} = 1 hit = 1 }}')
    out += [f'  if (pc == $B74B && armed == 1 && f_end == 0 && '
            f'{guard(0xB74B, [0xA9, 0x00, 0x85, 0x12])}) {{ f_end = 1 hit = 1 armed = 0 }}',
            '  if (hit == 1) {', '    printf("P %04X\\n", pc)']
    for start, length in RANGES:
        out += print_block('M', start, length, '    ')
    out += ['    printf("E\\n")', '  }', '}']
    sites = sorted({root_pc, 0xB7B8, 0xE100, 0xB74B, *STEPS})
    out.append('install point at ' + ', '.join(f'${s:04X}' for s in sites))
    # Op 3F n ($9C03): remember n; print the body once the op 11 kind 8 copy is done ($9D3C).
    out += ['probe op3f() {',
            f'  if ({guard(0x9C03, [0xB1, 0xE0, 0x8D, 0x29, 0x9C])}) '
            '{ cur = peek8(peek16($00E0) + y) want = 1 }',
            '}', 'install op3f at $9C03',
            'probe copied() {',
            f'  if (want == 1 && {guard(0x9D3C, [0x4C, 0x60, 0x9D])}) {{',
            '    want = 0', '    printf("R %02X %02X\\n", cur, peek8($0007))']
    out += print_block('B', 0xF280, ROW_SIZE, '    ')
    out += ['    printf("E\\n")', '  }', '}', 'install copied at $9D3C']
    return '\n'.join(out + poll_probes()) + '\n'


def statefile(*args):
    result = subprocess.run([sys.executable, str(STATEFILE), *map(str, args)],
                            capture_output=True, text=True)
    if result.returncode:
        die(f'statefile.py {args[0]}: {result.stderr.strip()}')
    return result.stdout


def read_scenarios(path):
    with open(path, newline='') as f:
        lines = [line for line in f if line.strip() and not line.startswith('#')]
    return list(csv.DictReader(lines, delimiter='\t', quoting=csv.QUOTE_NONE))


def root_state(root, states):
    if root.startswith('x:'):
        return states / f'{root[2:]}.a2st'
    with open(ROOTS, newline='') as f:
        for row in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
            if row['root'] == root:
                return states / f'{row["node"]}.a2st'
    die(f'root {root!r} is not in {ROOTS.name}')


class Case:
    """One scenario: its poked state, key file and a2run command lines."""

    def __init__(self, row, args):
        self.name = row['case']
        if not re.fullmatch(r'[a-z0-9-]+', self.name):
            die(f'bad case name {self.name!r}')
        self.args = args
        self.dir = args.work / self.name
        self.dir.mkdir(parents=True, exist_ok=True)
        self.state = root_state(row['root'], args.states)
        if row['pokes'] != '-':
            poked = self.dir / 'root.a2st'
            statefile('poke', self.state, poked, *row['pokes'].split())
            self.state = poked
        info = statefile('info', self.state)
        self.pc = int(re.search(r'^pc ([0-9A-Fa-f]+)$', info, re.M).group(1), 16)
        if self.pc in ADDRS.values():
            die(f'{self.name}: the root pc {self.pc:04X} is a capture point')
        counters = dict(re.findall(r'^counter (\w+) (\d+)$', info, re.M))
        polls = int(counters['polls'])
        self.keys = self.dir / 'keys.pkeys'
        text = '# probe-stamped keys; settle_capture.py\n'
        for i, name in enumerate(row['keys'].split(',')):
            code = KEY_NAMES.get(name, ord(name) if len(name) == 1 else None)
            if code is None:
                die(f'{self.name}: unknown key {name!r}')
            text += f'{polls + 1 + 2 * i} {code}\n'
        self.keys.write_text(text)

    def command(self, probe, extra=()):
        images = self.args.images
        return [str(self.args.a2), f'--restore={self.state}', f'--probe={probe}',
                f'--key-file={self.keys}', f'--disk1={images / "d1_boot.dsk"}',
                f'--disk2={images / "d2_archive.dsk"}',
                f'--disk2-alt={images / "d3_mission.dsk"}', f'--frames={FRAMES}', '--no-sound',
                *extra]

    def evidence(self, command):
        text = ' '.join(command)
        for path, name in ((self.args.a2, '$A2'), (self.args.work, '$WORK'),
                           (self.args.images, '$IMG')):
            text = text.replace(str(path), name)
        return text

    def capture(self):
        """Return ({point: {address: byte}}, {n: body}, command line)."""
        probe = self.dir / 'capture.probe'
        probe.write_text(capture_probe(self.pc))
        out = self.dir / 'capture.out'
        command = self.command(probe, [f'--probe-out={out}'])
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode:
            die(f'{self.name}: a2run: {result.stderr.strip()}')
        points, rows = {}, {}
        names = {address: name for name, address in ADDRS.items()}
        current, lengths = None, {}
        for line in out.read_text().splitlines():
            kind, *fields = line.split()
            if kind == 'P':
                pc = int(fields[0], 16)
                name = 'nq' if pc == self.pc and not points else names.get(pc)
                if name is None or name in points:
                    die(f'{self.name}: unexpected point at {pc:04X}')
                current = points[name] = {}
                lengths = dict(RANGES)
            elif kind == 'R':
                n, low = int(fields[0], 16), int(fields[1], 16)
                if n & 7 != low:
                    die(f'{self.name}: op 3F {n:02X} copied row {low}')
                current = {}
                rows.setdefault(n, current)
                lengths = {}
            elif kind in 'MB':
                address = int(fields[0], 16)
                for word in fields[1:]:
                    value = int(word, 16)
                    current[address], current[address + 1] = value & 0xFF, value >> 8
                    address += 2
            elif kind == 'E':
                for start, length in lengths.items():
                    for extra in range(start + length, start + length + (length & 1)):
                        del current[extra]
            else:
                die(f'{self.name}: unexpected probe line {line[:40]!r}')
        return points, {n: bytes(body[0xF280 + i] for i in range(ROW_SIZE))
                        for n, body in rows.items()}, command


def runs_of(addresses, data, gap=1):
    """Split sorted addresses into runs; addresses less than GAP apart stay in one run."""
    out = []
    for address in addresses:
        if out and address - out[-1][-1] <= gap:
            out[-1].extend(range(out[-1][-1] + 1, address + 1))
        else:
            out.append([address])
    return [(run[0], bytes(data[a] for a in run)) for run in out]


def nq_runs(memory):
    out = []
    for start, length in RANGES:
        nonzero = [a for a in range(start, start + length) if memory[a]]
        # A run of 16 or more zero bytes is left out: two nonzero bytes 17 or more apart.
        out += runs_of(nonzero, memory, gap=16)
    return out


def case_rows(case, points, rows, command):
    evidence = case.evidence(command)
    out = []

    def emit(point, runs):
        first = evidence
        for address, data in runs:
            for i in range(0, len(data), 64):
                out.append([case.name, point, f'{address + i:04X}', data[i:i + 64].hex(),
                            'observed', first])
                first = '-'

    previous = None
    for point in ORDER:
        if point not in points:
            continue
        memory = points[point]
        if previous is None:
            if point != 'nq':
                die(f'{case.name}: no point nq')
            emit(point, nq_runs(memory))
        else:
            emit(point, runs_of(sorted(a for a in memory if memory[a] != previous[a]), memory))
        previous = memory
    for n in sorted(rows):
        emit(f'row:{n}', [(0, rows[n])])
    return out


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    for name in ('a2', 'images', 'states', 'work', 'scenarios', 'out'):
        parser.add_argument(f'--{name}', required=True, type=Path)
    parser.add_argument('--case', help='capture only this case')
    args = parser.parse_args(argv)
    for name in ('a2', 'images', 'states', 'work'):
        setattr(args, name, getattr(args, name).resolve())
    return args


def main():
    args = parse_args()
    scenarios = read_scenarios(args.scenarios)
    if args.case:
        scenarios = [row for row in scenarios if row['case'] == args.case]
        if not scenarios:
            die(f'no case {args.case!r}')
    table = [['case', 'point', 'addr', 'hex', 'confidence', 'evidence']]
    for row in scenarios:
        case = Case(row, args)
        points, rows, command = case.capture()
        lines = case_rows(case, points, rows, command)
        table += lines
        size = sum(len('\t'.join(line)) + 1 for line in lines)
        missing = ','.join(p for p in ORDER if p not in points) or '-'
        print(f'{case.name}: points {len(points)}, station rows {len(rows)}, '
              f'fixture rows {len(lines)}, bytes {size}, missing {missing}')
    args.out.write_text(''.join('\t'.join(line) + '\n' for line in table))


if __name__ == '__main__':
    main()
