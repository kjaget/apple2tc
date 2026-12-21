#!/usr/bin/env python3
"""Capture what op 4A writes when the original launches a flight (EOS P12 T19).

Each case pokes one station of player 0 into the root m00, replays the key route below in a2run and
prints the station's fields when op 4A ($E62D) starts and when it returns; writes
flight-launch.tsv and prints how each row compares with rule S7 of notes/stations-advanced.md.

  launch_capture.py --a2 PATH --images DIR --states DIR --work DIR --out FILE [--case C]

Key route from root m00 (Players screen, cursor on Next Quarter; found with a2mcp and screenshots
of the replayed state). The keys are I up, M down, Return select:

  M I Return     select player 1 (player index 0); the Player Type screen opens
  Return         New Player; the Tools Menu opens, cursor on Stations
  Return         Stations (op 40): "What Space Station?"
  Return         the first station, E 100 (slot 0): grid and class info (ops 41, 42)
  M Return       Tools Menu, with E 100 as the current station
  M Return       Planet (op 43), which opens the world picker (op 36), cursor on New Planet
  Return x n     New Planet steps the world from the station's own: n = (world - origin) mod 9
                 (Earth -> Mars -> Jupiter seen)
  M x (body+1)   from New Planet the cursor wraps to the world itself (body 0), then its bodies
  Return         op 4A with the destination

Station bytes: header $7C00 and buffer $F460 (class +$0A, complete +$0B, quarters to arrival
+$0E, world +$0F, body +$10), fuel = body +$0E at $860E (block 0 resident, $3C = 0) and $F28E
(notes/settlement-detail.md 3.1). Exits of op 4A: $E68C (RTS after the stores) and $E6B7 (RTS
after "Trapped in / Gravity Well", reached from $E68D); view.py dis --image I09e8d57b --from E62D
--to E6B7. The exit taken gives the column `trapped`. The run stops there (stop takes effect at
the end of the frame). A station block paged in from disk would not show the pokes, so any op 3F
of a slot above 7 is an error. The ROM check $E6B8 passes on this machine: every Cargoliner case
with enough fuel launches.
"""

import argparse
from pathlib import Path

import settle_capture as sc

ROOT = 'm00'
ROUTE = ['M', 'I', 'Return', 'Return', 'Return', 'Return', 'M', 'Return', 'M', 'Return']
CARGOLINER, EXPLORER = 0x07, 0x0F
VEHICLES = {CARGOLINER: 'cargoliner', EXPLORER: 'explorer'}
EARTH, MARS, JUPITER = 2, 3, 4
# Fuel cost by departure world 0-8 and orbit position of the worlds (notes/stations-advanced.md S7).
COSTS = [5, 10, 10, 5, 15, 15, 10, 10, 5]
ORBITS = {EARTH: 5, MARS: 9, JUPITER: 11}

# (name, class, origin (world, body), destination (world, body), fuel)
CASES = [
    ('cargo-earth-mars', CARGOLINER, (EARTH, 0), (MARS, 0), 20),
    ('cargo-earth-jupiter-moon', CARGOLINER, (EARTH, 0), (JUPITER, 3), 20),
    ('cargo-moon-mars', CARGOLINER, (EARTH, 3), (MARS, 0), 20),
    ('cargo-other-body', CARGOLINER, (EARTH, 0), (EARTH, 1), 20),
    ('cargo-same-body', CARGOLINER, (EARTH, 0), (EARTH, 0), 20),
    ('cargo-low-fuel', CARGOLINER, (EARTH, 0), (MARS, 0), 9),
    ('explorer-earth-jupiter', EXPLORER, (EARTH, 0), (JUPITER, 0), 20),
    ('explorer-earth-mars', EXPLORER, (EARTH, 0), (MARS, 0), 20),
]


def pokes(cls, origin, fuel):
    """Station E 100 of player 0 in slot 0; the player is left to New Player."""
    name = b'E 100'
    header = bytes([len(name)]) + name + bytes(4) + bytes(
        [cls, int(cls == EXPLORER), 1, 0, 0, origin[0], origin[1], 0, 0, 0])
    body = bytearray(0x140)
    body[0x0E] = fuel
    body[0x20:0xB0] = [0x64] * 0x90  # empty grid; the buffer equals row 0
    memory = [(0x003C, bytes([0])), (0x7C00, header), (0x860E, bytes([fuel])),
              (0xF280, bytes(body)), (0xF460, header)]
    return ' '.join(f'{address:04X}={data.hex().upper()}' for address, data in memory)


def keys(origin, dest):
    steps = (dest[0] - origin[0]) % 9
    return ROUTE + ['Return'] * steps + ['M'] * (dest[1] + 1) + ['Return']


def launch_probe():
    fields = ('peek8($F46A), peek8($F46F), peek8($F470), peek8($F46E), peek8($F28E), '
              'peek8($09), peek8($0A)')
    line = 'printf("{} %02X %02X %02X %02X %02X %02X %02X\\n", ' + fields + ')'
    out = ['counter polls', 'counter entered',
           'probe entry() {',
           f'  if ({sc.guard(0xE62D, [0xB1, 0xE0, 0x8D, 0x62, 0xE0])}) '
           '{ entered = 1 ' + line.format('IN') + ' }',
           '}', 'install entry at $E62D']
    for tag, address in (('OUT', 0xE68C), ('TRAP', 0xE6B7)):
        out += [f'probe leave_{address:04X}() {{',
                f'  if (entered == 1 && {sc.guard(address - 2, [0xA0, 0x02, 0x60])}) '
                '{ ' + line.format(tag) + ' stop }',
                '}', f'install leave_{address:04X} at ${address:04X}']
    out += ['probe op3f() {',
            f'  if ({sc.guard(0x9C03, [0xB1, 0xE0, 0x8D, 0x29, 0x9C])}) '
            'printf("3F %02X\\n", peek8(peek16($00E0) + y))',
            '}', 'install op3f at $9C03']
    return '\n'.join(out + sc.poll_probes()) + '\n'


def rule(cls, origin, dest, fuel):
    """(fuel after, quarters, trapped) by S7."""
    quarters = abs(ORBITS[dest[0]] - ORBITS[origin[0]])
    if quarters == 0 and origin != dest:
        quarters = 1
    if cls == EXPLORER:
        return fuel, quarters if quarters == 1 else quarters // 2, 0
    cost = 2 if origin[1] else COSTS[origin[0]]
    if fuel < cost:
        return fuel, 0, 1
    return fuel - cost, quarters, 0


def capture(args, name, cls, origin, dest, fuel):
    """Return the fixture row of one case."""
    route = keys(origin, dest)
    case = sc.Case({'case': name, 'root': ROOT, 'pokes': pokes(cls, origin, fuel),
                    'keys': ','.join(route)}, args)
    probe = case.dir / 'launch.probe'
    probe.write_text(launch_probe())
    out = case.dir / 'launch.out'
    out.unlink(missing_ok=True)
    command = case.command(probe, [f'--probe-out={out}'])
    result = sc.subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        sc.die(f'{name}: a2run: {result.stderr.strip()}')
    seen = {}
    for line in out.read_text().splitlines():
        tag, *values = line.split()
        if tag == '3F':
            if int(values[0], 16) > 7:
                sc.die(f'{name}: op 3F {values[0]} pages a station block in from disk')
        elif tag in seen:
            sc.die(f'{name}: op 4A reached twice')
        else:
            seen[tag] = [int(v, 16) for v in values]
    left = [tag for tag in ('OUT', 'TRAP') if tag in seen]
    if 'IN' not in seen or len(left) != 1:
        sc.die(f'{name}: op 4A did not start and return: {sorted(seen)}')
    before, after = seen['IN'], seen[left[0]]
    want = [cls, *origin, 0, fuel, *dest]
    if before != want:
        sc.die(f'{name}: at $E62D got {before}, expected {want}')
    trapped = int(left[0] == 'TRAP')
    place = origin if trapped else dest
    if (after[1], after[2]) != place:
        sc.die(f'{name}: place after op 4A is {after[1]}/{after[2]}, expected {place}')
    return [name, VEHICLES[cls], f'{origin[0]}/{origin[1]}', f'{dest[0]}/{dest[1]}',
            str(before[4]), str(after[4]), str(after[3]), str(trapped), 'observed',
            case.evidence(command)]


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
    table = [['case', 'vehicle', 'origin', 'dest', 'fuel_before', 'fuel_after', 'quarters',
              'trapped', 'confidence', 'evidence']]
    for case in cases:
        row = capture(args, *case)
        table.append(row)
        got = (int(row[5]), int(row[6]), int(row[7]))
        want = rule(*case[1:])
        verdict = 'agrees with S7' if got == want else f'DISAGREES with S7 {want}'
        print(f'{case[0]}: fuel {row[4]} -> {got[0]}, quarters {got[1]}, trapped {got[2]}: '
              f'{verdict}')
    args.out.write_text(''.join('\t'.join(line) + '\n' for line in table))
    print(f'launch cases captured: {len(table) - 1}')


if __name__ == '__main__':
    main()
