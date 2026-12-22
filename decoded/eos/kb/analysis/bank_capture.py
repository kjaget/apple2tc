#!/usr/bin/env python3
"""Capture the original's EOS Bank figures (EOS P13 T4).

Each case pokes player 0 (and, where it needs it, a module or technology record) into root m00,
presses Return twice to draw the bank screen (op 56, which runs $DEF6), saves the state and reads
the figures from bank 2. It writes bank-figures.tsv and prints, per case, the original against the
rule of notes/finance.md 4.5.

  bank_capture.py --a2 PATH --images DIR --states DIR --work DIR --out FILE [--case C]

The `in` rows are read back from the saved state, so they include the values the root already
holds. A probe at $DF52 prints $0B and $8C after each op 59 of the operating expense loop.
"""

import argparse
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[3] / 'tools' / 're')]
sys.dont_write_bytecode = True

import settle_capture as sc  # noqa: E402
import statefile as sf  # noqa: E402

PLAYER = (0x7200, 0xF000)  # record of player 0 and its work buffer (player_index $05 = 0)
MODULES, TECHS, TECH_BUFFER = 0x5400, 0x6200, 0xF400
COMMERCE = range(9, 28)
OUT = ['expected', 'actual', 'expenses', 'profit', 'this_quarter_cash', 'loan_limit',
       'loan_room', 'total_cash']  # u32be from $D0E0 in this order
LAST = ['expect', 'receive', 'total_op', 'module_profit']  # u32be from $D0C0


def money(cash=5000, last=2000, savings=1000, loans=200):
    return {'cash': cash, 'last_quarter_cash': last, 'savings': savings, 'loans': loans}


def module(count_prev, research_prev=0, charge=0, use=0, research_now=0):
    return {'count_prev': count_prev, 'research_prev': research_prev, 'charge_last': charge,
            'use_percent': use, 'research_now': research_now}


PROFIT = {2: module(3), 9: module(10, 2, 3000, 80), 11: module(4, 0, 2000, 50)}
LOSS = {9: module(1, 0, 100, 50), 27: module(4)}


def one_module(charge):
    """One module 9 (op cost 20 in m00) at full use: profit is CHARGE - 20."""
    return {9: module(1, 0, charge, 100)}


# (name, player money, modules, {module: op_last poke}, {technology: sponsor poke})
CASES = [
    ('nothing', money(), {}, {}, {}),
    ('profit', money(), PROFIT, {}, {}),
    ('rounding', money(), {9: module(1, 0, 15, 50), 11: module(3, 0, 5, 30)}, {}, {}),
    ('loss', money(), LOSS, {}, {}),
    ('loss-below-zero', money(last=100), LOSS, {}, {}),
    ('limit-floor', money(), one_module(2519), {}, {}),
    ('limit-edge', money(), one_module(2525), {}, {}),
    ('loans-over', money(loans=9000), PROFIT, {}, {}),
    ('op-costs', money(), PROFIT, {9: 77, 11: 33}, {}),
    # Technology 0 lists modules 10 and 9 (+$3C-$3D of $6200 in m00).
    ('sponsored', money(), {9: module(10, 2, 3000, 80, 3)}, {}, {0: 0}),
    ('last-module', money(), {27: module(3, 1, 5000, 75)}, {}, {}),
    # More in research now than owned last quarter: the sponsor part passes the cost.
    ('refund-over', money(), {9: module(2, 0, 0, 0, 5)}, {}, {0: 0}),
]

# name -> (offset of module 0 in the player record, stride, width, modules)
FIELDS = {'count_prev': (0x78, 2, 2, range(40)), 'research_prev': (0x12E, 2, 2, COMMERCE),
          'research_now': (0x106, 2, 2, COMMERCE), 'charge_last': (0x20C, 4, 4, COMMERCE),
          'use_percent': (0x1C3, 1, 1, COMMERCE)}
MONEY = {'cash': 0x12, 'last_quarter_cash': 0x16, 'savings': 0x1A, 'loans': 0x1E}


def poke_list(player, modules, op_last, sponsors):
    edits = []
    fields = [(MONEY[name], 4, value) for name, value in player.items()]
    for m, values in sorted(modules.items()):
        for name, value in values.items():
            offset, stride, width, valid = FIELDS[name]
            if m in valid:
                fields.append((offset + stride * m, width, value))
    for offset, width, value in sorted(fields):
        data = value.to_bytes(width, 'big').hex().upper()
        edits += [f'{base + offset:04X}={data}' for base in PLAYER]
    for m, value in sorted(op_last.items()):
        edits.append(f'{MODULES + 0x40 * m + 0x24:04X}={value:08X}')
    for t, player_index in sorted(sponsors.items()):
        edits.append(f'{TECHS + 0x40 * t + 0x2D:04X}={player_index:02X}')
        if t == 0:
            edits.append(f'{TECH_BUFFER + 0x2D:04X}={player_index:02X}')
    return ' '.join(edits)


def capture(args, name, *pokes):
    """Run one case; return (peek(address, length) as an int, set of ($0B, $8C))."""
    case = sc.Case({'case': name, 'root': 'm00', 'pokes': poke_list(*pokes),
                    'keys': 'Return,Return'}, args)
    probe = case.dir / 'capture.probe'
    loop = ['probe sponsor() {',
            f'  if ({sc.guard(0xDF52, [0xA5, 0x8C, 0xF0])}) '
            '{ printf("S %02X %02X\\n", peek8($000B), peek8($008C)) }',
            '}', 'install sponsor at $DF52']
    probe.write_text('\n'.join(['counter polls'] + sc.poll_probes() + loop) + '\n')
    out, end = case.dir / 'capture.out', case.dir / 'end.a2st'
    command = case.command(probe, [f'--probe-out={out}', f'--save-state={end}'])
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        sc.die(f'{name}: a2run: {result.stderr.strip()}')
    state = sf.read_state(str(end))

    def peek(address, length):
        return int.from_bytes(sf.peek_bytes(state, str(end), address, length, 2), 'big')

    seen = {tuple(line.split()[1:]) for line in out.read_text().splitlines()
            if line.startswith('S ')}
    if not seen:
        sc.die(f'{name}: the bank figures were not computed')
    return peek, seen


def read_inputs(peek, sponsors):
    """Return {(name, module or None): value}, the non-zero inputs of the saved state."""
    base = PLAYER[1]
    found = {(name, None): peek(base + offset, 4) for name, offset in MONEY.items()}
    for name, (offset, stride, width, valid) in FIELDS.items():
        for m in valid:
            found[name, m] = peek(base + offset + stride * m, width)
    for m in range(40):
        found['op_last', m] = peek(MODULES + 0x40 * m + 0x24, 4)
    for t in sponsors:
        if peek(TECHS + 0x40 * t + 0x2D, 1) != 0:
            sc.die(f'technology {t} is not sponsored by player 0 at the end')
        for i in range(4):
            m = peek(TECHS + 0x40 * t + 0x3C + i, 1)
            if m in COMMERCE:
                found['sponsored', m] = 1
    return {key: value for key, value in found.items() if value}


def rule(inputs):
    """notes/finance.md 4.5: return the figures of OUT and LAST."""
    def get(name, m=None):
        return inputs.get((name, m), 0)

    per = {}
    for m in COMMERCE:
        n = (get('count_prev', m) - get('research_prev', m)) & 0xFFFF
        expect = n * get('charge_last', m)
        receive = expect * get('use_percent', m) // 100
        total_op = n * get('op_last', m)
        per[m] = (expect, receive, total_op, receive - total_op)
    expected = sum(v[0] for v in per.values())
    actual = sum(v[1] for v in per.values())
    expenses = sum(get('count_prev', m) * get('op_last', m) for m in range(40))
    expenses -= sum(get('research_now', m) * get('op_last', m)
                    for m in COMMERCE if get('sponsored', m))
    profit = actual - expenses
    limit = max(500, profit // 5) if profit >= 0 else 500
    room = max(0, limit - get('loans'))
    values = [expected, actual, expenses, profit, max(0, get('last_quarter_cash') + profit), limit,
              room, get('cash') + get('savings') + room]
    return dict(zip(OUT, values)), dict(zip(LAST, per[27]))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    for name in ('a2', 'images', 'states', 'work', 'out'):
        parser.add_argument(f'--{name}', required=True, type=Path)
    parser.add_argument('--case', help='capture only this case')
    args = parser.parse_args()
    for name in ('a2', 'images', 'states', 'work'):
        setattr(args, name, getattr(args, name).resolve())
    cases = [c for c in CASES if args.case in (None, c[0])]
    if not cases:
        sc.die(f'no case {args.case!r}')

    table = ['case\tkind\tname\tmodule\tvalue']
    differing = 0
    for name, *pokes in cases:
        peek, seen = capture(args, name, *pokes)
        inputs = read_inputs(peek, pokes[3])
        outputs = {(key, None): peek(0xD0E0 + 4 * i, 4) for i, key in enumerate(OUT)}
        # $D0E8 is signed: the sponsor part may pass the cost.
        if outputs['expenses', None] >= 1 << 31:
            outputs['expenses', None] -= 1 << 32
        # $D0EC holds the absolute value; $DE44 is the label item, $3B Profit or $3C Loss.
        label = peek(0xDE44, 1)
        if label not in (0x3B, 0x3C):
            sc.die(f'{name}: unknown profit label {label:02X}')
        if label == 0x3C:
            outputs['profit', None] = -outputs['profit', None]
        expected, last = rule(inputs)
        if name == 'last-module':
            found = {key: peek(0xD0C0 + 4 * i, 4) for i, key in enumerate(LAST)}
            # $D0CC holds the absolute value ($D40E-$D429).
            if found['receive'] < found['total_op']:
                found['module_profit'] = -found['module_profit']
            outputs.update({(key, 27): value for key, value in found.items()})
            expected.update(last)
        flagged = ','.join(sorted(m for m, flag in seen if flag != '00')) or '-'
        print(f'{name}: modules where op 59 set $8C (hex): {flagged}')
        for (key, m), value in outputs.items():
            differs = value != expected[key]
            differing += differs
            print(f'  {key:18} original {value:8} rule {expected[key]:8}'
                  f'{"  DIFFERS" if differs else ""}')
        for kind, rows in (('in', inputs), ('out', outputs)):
            for (key, m), value in sorted(rows.items(), key=lambda r: (r[0][0], r[0][1] or 0)):
                table.append(f'{name}\t{kind}\t{key}\t{"-" if m is None else m}\t{value}')
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(''.join(line + '\n' for line in table))
    print(f'cases {len(cases)}, differing figures {differing}')


if __name__ == '__main__':
    main()
