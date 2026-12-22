#!/usr/bin/env python3
"""Capture the shuttle flights op 65 makes on a player's first look in a quarter (EOS P12 T23).

Each case pokes the root m02 (mission Shuttle!, the Shuttles rule on), replays a key route in
a2run and prints the RAM ranges of settle_capture.py when the n-th op 65 with argument 0 starts
($E4C7, point `before`) and when it reaches $E51C, where its three op 67 have returned or were
skipped (point `after`); writes shuttle-schedule.tsv. `before` holds every nonzero byte, `after`
only the bytes that changed.

  schedule_capture.py --a2 PATH --images DIR --states DIR --work DIR --out FILE [--case C]

Key routes (found with screenshots of replayed states; a2mcp cannot load these states because it
has no --disk2-alt). The keys are I up, M down, Return select. Root m02 is the Players screen:

  M I Return Return     select player 1, New Player; the Tools Menu opens, cursor on Stations
  M M M M Return        Shuttles: op 65 argument 0 (the item is there only when $16 is nonzero)
  M M M Return          (Shuttles screen, cursor on List Forward) Tools Menu, cursor on Stations
  M M M M Return        Shuttles again (case q1-again)
  I Return              (from the Tools Menu) the Players screen, cursor on Player 1
  M Return Return       select player 2, New Player; then M M M M Return (case q1-second)

Addresses: view.py dis --image I321771a4 --from E4C7 --to E520 (op 65) and --from E895 --to EA25
(op 67). $F026 is the current player's type in the work buffer $F000 (player index $05); the
player record $7200+$280*p is not rewritten by op 65.
"""

import argparse
from pathlib import Path

import settle_capture as sc

ROOT = 'm02'
SELECT = ['M', 'I', 'Return', 'Return']
SHUTTLES = ['M', 'M', 'M', 'M', 'Return']
TOOLS = ['M', 'M', 'M', 'Return']
FIRST = SELECT + SHUTTLES
AGAIN = FIRST + TOOLS + SHUTTLES
SECOND = FIRST + TOOLS + ['I', 'Return', 'M', 'Return', 'Return'] + SHUTTLES

FREE = 0x64
SLOTS = 128
SEED = bytes([0x5A, 0x11, 0xC3, 0x07, 0x9E])


def flight(kind, number, quarter, owner=4, cargo=()):
    """The 16 bytes of one kind-5 record; CARGO is what fills the first slots."""
    slots = list(cargo) + [FREE] * (8 - len(cargo))
    return bytes([kind, number, quarter, 0] + slots + [owner, FREE, FREE, FREE])


def outside(kind, number, quarter, owner):
    """A flight filled by an outside user: slots 0-3 hold owner + $24."""
    return flight(kind, number, quarter, owner, [owner + 0x24] * 4)


def table(records):
    return [(0x6800 + 20 * n, record) for n, record in enumerate(records)]


def quarter(q):
    return [(0x0004, bytes([q]))]


def leftover(q):
    """Flights left from earlier looks: one or two behind each of the three insertion points."""
    return table([flight(0, 90, q + 1, 0, [0x0B]), outside(7, 40, q + 1, 6),
                  flight(1, 140, q + 2, 1, [0x0C, 0x28]), flight(24, 9, q + 3),
                  outside(5, 70, q + 4, 8)])


def nearly_full(q, used):
    quarters = [q + 1] * 60 + [q + 2] * 40 + [q + 4] * (used - 100)
    return table([flight(n % 8, n + 1, when) for n, when in enumerate(quarters)])


def counters(kinds, value):
    return [(0x6600 + 16 * t + 0x0F, bytes([value])) for t in kinds]


# (name, pokes, keys, which arrival at $E4C7 is captured)
CASES = [
    ('q1', [], FIRST, 1),
    ('q1-again', [], AGAIN, 2),
    ('q1-second', [], SECOND, 2),
    ('q2', quarter(2) + leftover(2), FIRST, 1),
    ('q5', quarter(5) + leftover(5), FIRST, 1),
    ('q8', quarter(8) + leftover(8), FIRST, 1),
    ('q17', quarter(17) + leftover(17), FIRST, 1),
    ('table-full', quarter(5) + nearly_full(5, SLOTS - 5), FIRST, 1),
    ('counter-wrap', counters([*range(8), 24], 0xFA), FIRST, 1),
    ('other-seed', quarter(5) + leftover(5) + [(0xA9B9, SEED)], FIRST, 1),
]


def schedule_probe(occurrence):
    arg = 'peek8(peek16($00E0) + y) == 0'
    out = ['counter polls', 'counter seen', 'counter armed', 'counter generated', 'counter hit']
    out += ['probe point() {', '  hit = 0',
            f'  if (pc == $E4C7 && {sc.guard(0xE4C7, [0xB1, 0xE0, 0xF0, 0x03])} && {arg}) '
            f'{{ inc seen if (seen == {occurrence}) {{ armed = 1 hit = 1 }} }}',
            f'  if (pc == $E51C && armed == 1 && {sc.guard(0xE51C, [0x00, 0x39, 0x01])}) '
            '{ armed = 0 hit = 2 }',
            '  if (hit != 0) {', '    printf("P %04X %u\\n", pc, generated)']
    for start, length in sc.RANGES:
        out += sc.print_block('M', start, length, '    ')
    out += ['    printf("E\\n")', '  }', '  if (hit == 2) stop', '}',
            'install point at $E4C7, $E51C',
            'probe op67() {',
            f'  if (armed == 1 && {sc.guard(0xE895, [0xB1, 0xE0, 0x8D, 0x8F, 0xE8])}) '
            'inc generated',
            '}', 'install op67 at $E895']
    return '\n'.join(out + sc.poll_probes()) + '\n'


def capture(args, name, pokes, keys, occurrence):
    """Return (fixture rows, {point: memory}, op 67 count)."""
    text = ' '.join(f'{address:04X}={data.hex().upper()}' for address, data in pokes) or '-'
    case = sc.Case({'case': name, 'root': ROOT, 'pokes': text, 'keys': ','.join(keys)}, args)
    probe = case.dir / 'schedule.probe'
    probe.write_text(schedule_probe(occurrence))
    out = case.dir / 'schedule.out'
    out.unlink(missing_ok=True)
    command = case.command(probe, [f'--probe-out={out}'])
    result = sc.subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        sc.die(f'{name}: a2run: {result.stderr.strip()}')
    points, current, generated = {}, None, None
    for line in out.read_text().splitlines():
        kind, *fields = line.split()
        if kind == 'P':
            point = {0xE4C7: 'before', 0xE51C: 'after'}[int(fields[0], 16)]
            generated = int(fields[1])
            current = points[point] = {}
        elif kind == 'M':
            address = int(fields[0], 16)
            for word in fields[1:]:
                value = int(word, 16)
                current[address], current[address + 1] = value & 0xFF, value >> 8
                address += 2
    if sorted(points) != ['after', 'before']:
        sc.die(f'{name}: captured {sorted(points)}')
    for memory in points.values():
        for start, length in sc.RANGES:
            if length & 1:
                del memory[start + length]
    before, after = points['before'], points['after']
    evidence = case.evidence(command)
    rows = []
    changed = sorted(a for a in after if after[a] != before[a])
    for point, runs in (('before', sc.nq_runs(before)),
                        ('after', sc.runs_of(changed, after))):
        first = evidence
        for address, data in runs:
            for i in range(0, len(data), 64):
                rows.append([name, point, f'{address + i:04X}', data[i:i + 64].hex(),
                             'observed', first])
                first = '-'
    return rows, points, generated


def records(memory):
    return [bytes(memory[0x6800 + 20 * n + i] for i in range(16)) for n in range(SLOTS)]


def summary(points, generated):
    before, after = points['before'], points['after']
    old, new = records(before), records(after)
    count = [sum(r[0] != FREE for r in side) for side in (old, new)]
    made = [r for r in new if r[0] != FREE]
    for r in old:
        if r[0] != FREE:
            made.remove(r)
    text = ' '.join(f'{r[0]}:{r[1]}@{r[2]}' + (f'/{r[12]}' if r[12] != 4 else '') for r in made)
    return (f'op 67 x{generated}, player {after[0x0005]} type {before[0xF026]} -> '
            f'{after[0xF026]}, flights {count[0]} -> {count[1]}: {text or "-"}')


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    for option in ('a2', 'images', 'states', 'work', 'out'):
        parser.add_argument(f'--{option}', required=True, type=Path)
    parser.add_argument('--case', help='capture only this case')
    args = parser.parse_args()
    for option in ('a2', 'images', 'states', 'work'):
        setattr(args, option, getattr(args, option).resolve())
    cases = [c for c in CASES if args.case in (None, c[0])]
    if not cases:
        sc.die(f'no case {args.case!r}')
    table_rows = [['case', 'point', 'addr', 'hex', 'confidence', 'evidence']]
    for case in cases:
        rows, points, generated = capture(args, *case)
        table_rows += rows
        print(f'{case[0]}: {summary(points, generated)}')
    args.out.write_text(''.join('\t'.join(line) + '\n' for line in table_rows))
    print(f'schedule cases captured: {len(cases)}, fixture rows {len(table_rows) - 1}')


if __name__ == '__main__':
    main()
