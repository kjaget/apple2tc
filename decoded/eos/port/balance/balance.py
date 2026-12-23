#!/usr/bin/env python3
"""Measures the balance of EOS: plays thousands of games on the port's own rules.

  balance.py build                     compile the simulator (Release, into balance/build)
  balance.py values [CHANGE ...]       what each module costs, earns and finds, from the tables
  balance.py compare CHANGE ...        the standard measurements without and with the changes
  balance.py modules [CHANGE ...]      what each module type is worth to a good player
  balance.py prices [CHANGE ...]       the price at which a good player starts to buy a module
  balance.py sizes [CHANGE ...]        the same for the station cells a module covers
  balance.py strategies [CHANGE ...]   the known strategies against computers and each other
  balance.py computers [CHANGE ...]    improvements of the computer players, one by one
  balance.py levels [CHANGE ...]       the five levels of computer players against several people
  balance.py habits [CHANGE ...]       what makes one expert different from the next
  balance.py race [CHANGE ...]         when to start researching, by when the others do
  balance.py scale [CHANGE ...]        a technology scale that gets harder, or ends
  balance.py missions [CHANGE ...]     the missions that are won with advanced stations
  balance.py market [CHANGE ...]       how the demand indices move
  balance.py random [CHANGE ...]       the original random numbers against a modern generator
  balance.py search LENGTH [CHANGE ...] random search for a stronger policy
  balance.py play SCENARIO ...         any games: "mission=2 games=200 p0=research=4 p1=computer"
                                       or @FILE, as in scenarios/

A CHANGE is KEY=VALUE or @FILE with one per line (# starts a comment), for example
  module.solar.cost=50   module.9.power=80   technology.forestry.market=8   mission.cash=300
  rule.ad_cost=2   rule.tries_cap=2   growth=original (the New Game checkbox cleared)
  rebalanced=0 (the "Rebalanced" box cleared)   shuttles=1 (the Shuttles rule, off by default)
Everything else is as New Game offers it. README.md lists all keys, the policies and how to read
the results.
"""

import argparse
import bisect
import collections
import math
import os
import random
import statistics
import string
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SIM = HERE / 'build' / 'balance' / 'eos-balance-sim'

FIRST, LAST = 9, 26  # the module types that sell and research
SCENARIO_KEYS = ('growth', 'rebalanced', 'difficulty', 'shuttles', 'ads', 'sponsors')
COMPUTERS = ('computer',) * 3

# The strongest known policy for each length of a score mission: quarters -> (mission, policy).
# `search` looks for better ones.
GOOD = {
    8: (0, 'research=2'),
    16: (2, 'research=4,plan=0/8'),
    24: (2, 'research=8,plan=0/8'),
}
# With Shuttles the room on the flights is scarce, not the money: the good player researches longer
# and keeps no station plan. quarters -> policy.
GOOD_SHUTTLES = {8: 'research=4', 16: 'research=6', 24: 'research=9'}
# The same for the missions won with advanced stations: mission -> (name, quarters, policy).
GOALS = {
    1: ('Dry Dock', 40, 'goal=mission,grow=6'),
    3: ('Mars Rescue', 16, 'goal=mission,grow=3,plan=1,margin=1.25,patience=0.95,hospital=1,'
                           'bias.9=1.3,bias.16=0,bias.18=1.3,bias.21=1.6,slack=2,ads=1,'
                           'bias.26=0.5,bias.17=1.3'),
    4: ('Lunar Base', 40, 'goal=mission,grow=6'),
    5: ('Space Colony', 100, 'goal=mission,grow=7'),
}

# The missions with a goal, with three computers that all work towards it:
# mission -> (quarters, games, the good person's policy). 0 quarters: the mission's own limit.
GOAL_LEVELS = {
    1: (100, 120, 'goal=mission,grow=6'),
    3: (0, 120, 'goal=mission,grow=4,plan=1,margin=1.25,patience=0.95,hospital=1,'
                'bias.9=1.3,bias.16=0,bias.18=1.3,bias.20=2,bias.21=1.6'),
    4: (100, 120, 'goal=mission,grow=6'),
    5: (100, 50, 'goal=mission,grow=7'),
}

# Mars Rescue with Shuttles in a Rebalanced game has its own length, which depends on the
# difficulty (state/Difficulty.hpp), and there the persons, as the computers, plan to be ready 8
# quarters before the end. A good person alone then reaches the goal in 75 % of the games of 32
# quarters, with the default of 1 in 68 %.
MARS_RESCUE = 3
MARS_SHUTTLE_QUARTERS = {'easy': 36, 'normal': 32, 'hard': 28}
MARS_SHUTTLE_SLACK = 'slack=8'

# The levels of the computer players.
LEVELS = {'Novice': 'computer:novice', 'Average': 'computer:average', 'Skilled': 'computer:skilled',
          'Advanced': 'computer:advanced', 'Expert': 'computer:expert'}
# The quarters of research at the end that `computers` tries, by the length of the game.
SELL_UNTIL = {8: 2, 16: 5, 24: 7, 40: 14}
# The habits of the experts, in the order of `Habit` in Strategist.hpp.
HABITS = ('advertises', 'ignores the trend', 'researches later', 'researches earlier',
          'Life Sciences second', 'no station plan', 'Biology Lab early', 'Resource Platforms',
          'ShuttlePorts', 'Communications', 'Pharmaceutics first', 'fills its stations')
SEARCH = 'research=16,plan=0/8,unlock=20,from=8'  # Search For Life, 40 quarters
# Nobody sees the others' moves of the quarter: a fair test for equal players, and what an expert
# in the game should do.
TOGETHER = ('game.same_time', 1)

Game = collections.namedtuple('Game', 'score tech mission won money loans assets stations ads'
                              ' counts reached milestones levels lost')
Z99 = 2599  # the highest technology level with a letter; 0 = A00


# --- Running the simulator ------------------------------------------------------------------


class Simulator:
    def __init__(self, options):
        self.path = Path(options.sim or os.environ.get('EOS_BALANCE_SIM') or SIM)
        self.threads = options.threads
        self.seed = options.seed
        self.scale = options.games
        self.base = parse_changes(options.base)
        if not self.path.exists():
            sys.exit(f'{self.path} does not exist: run "balance.py build" first')

    def games(self, count):
        return max(int(count * self.scale), 10)

    def line(self, name, mission, players, games, quarters=0, changes=(), extra=''):
        words = [f'name={name}', f'mission={mission}', f'games={self.games(games)}',
                 f'seed={self.seed}']
        if quarters:
            words.append(f'quarters={quarters}')
        words += self.rules(changes) + [f'p{i}={player}' for i, player in enumerate(players)]
        return ' '.join(words + ([extra] if extra else []))

    def rules(self, changes=()):
        """The words of a scenario that change its values."""
        return [f'{key}={value}' if key in SCENARIO_KEYS else f'set={key}:{value}'
                for key, value in (*self.base, *changes)]

    def play(self, lines):
        """Yields every row of the simulator's output as a list of fields."""
        run = subprocess.run([str(self.path), 'play', str(self.threads)], input='\n'.join(lines),
                             text=True, capture_output=True)
        if run.returncode != 0:
            sys.exit('the simulator failed: ' + run.stderr.strip())
        for line in run.stdout.splitlines():
            row = line.split('\t')
            if row[1] != 'scenario':
                yield row

    def results(self, lines):
        """{scenario: {player: [Game, ...]}}; the n-th games of two scenarios have the same luck."""
        table = collections.defaultdict(lambda: collections.defaultdict(list))
        for row in self.play(lines):
            if row[0] == 'G':
                table[row[1]][int(row[3])].append(Game(
                    *(float(x) for x in row[5:14]), [int(n) for n in row[14].split(',')],
                    int(row[15]), row[16].split(), [int(n) for n in row[17].split(',')],
                    int(row[18])))
        return table

    def tables(self, mission, changes):
        words = [f'{k}={v}' for k, v in (*self.base, *changes)
                 if k == 'rebalanced' or k not in SCENARIO_KEYS]
        run = subprocess.run([str(self.path), 'tables', str(mission), *words], text=True,
                             capture_output=True)
        if run.returncode != 0:
            sys.exit('the simulator failed: ' + run.stderr.strip())
        rows = [line.split('\t') for line in run.stdout.splitlines()]
        return {kind: [r[1:] for r in rows if r[0] == kind]
                for kind in ('mission', 'module', 'technology', 'research')}


# --- Statistics -----------------------------------------------------------------------------


def mean(values):
    return statistics.fmean(values) if values else 0.0


def spread(values):
    """Two standard errors of the mean."""
    return 2 * statistics.stdev(values) / math.sqrt(len(values)) if len(values) > 1 else 0.0


def scores(games):
    return [g.score for g in games]


def wins(games):
    """The share of the games won, in percent."""
    return 100 * mean([g.won for g in games])


def quantile(values, part):
    values = sorted(values)
    return values[min(len(values) - 1, int(part * len(values)))]


def paired(base, other):
    """The difference of two lists of the same games: relative to the first, and its noise."""
    level = mean(base) or 1.0
    differences = [b - a for a, b in zip(base, other)]
    return mean(differences) / level, spread(differences) / level


def blocks(games, measure, count=10):
    """A measure of all games and its noise, from the measure of each tenth of them."""
    parts = [measure(games[i::count]) for i in range(count) if games[i::count]]
    return measure(games), spread(parts)


def shares(games, costs):
    """The share of the money that went into each commerce module type."""
    money = [0.0] * len(costs)
    for game in games:
        for m in range(FIRST, LAST + 1):
            money[m] += game.counts[m] * costs[m]
    whole = sum(money) or 1.0
    return [x / whole for x in money]


def variety(games, costs):
    """How many module types are in use, counted by their shares (exp of the entropy)."""
    return math.exp(-sum(s * math.log(s) for s in shares(games, costs) if s > 0))


def shuttles_rebalanced(sim, changes):
    """Whether these changes play with Shuttles in a Rebalanced game."""
    words = {key: str(value) for key, value in (*sim.base, *changes)}
    return words.get('shuttles', '0') != '0' and words.get('rebalanced', '1') != '0'


def good(sim, changes):
    """GOOD under these changes: with Shuttles the lengths of GOOD_SHUTTLES."""
    if not shuttles_rebalanced(sim, changes):
        return GOOD
    return {q: (mission, GOOD_SHUTTLES[q]) for q, (mission, _) in GOOD.items()}


def goal_case(sim, changes, mission, quarters):
    """The time limit (0: the mission's own) and the word to add to a person's policy for a
    mission with a goal under these changes."""
    if mission != MARS_RESCUE or not shuttles_rebalanced(sim, changes):
        return quarters, ''
    words = {key: str(value) for key, value in (*sim.base, *changes)}
    own = MARS_SHUTTLE_QUARTERS[words.get('difficulty', 'normal')]
    return (own if quarters else 0), MARS_SHUTTLE_SLACK


def with_word(policy, word):
    return f'{policy},{word}' if word else policy


# --- Commands -------------------------------------------------------------------------------


def names(sim, changes=()):
    return [row[1] for row in sim.tables(0, changes)['module']]


def costs_of(sim, mission, changes):
    return [float(row[2]) for row in sim.tables(mission, changes)['module']]


def values(sim, options, changes):
    """The tables alone: no game is played."""
    tables = sim.tables(options.mission, changes)
    modules = [(row[1], *(float(x) for x in row[2:9]), int(row[9]), int(row[10]), int(row[11]))
               for row in tables['module']]
    research = {int(r[0]): (float(r[1]), float(r[2])) for r in tables['research']}
    # The cheapest supply of power, life and gym that needs no technology: price, upkeep, cells,
    # tons.
    unit = {'power': (0, 0, 0, 0)}
    for kind, column in (('power', 6), ('life', 4), ('gym', 5)):
        found = []
        for m in (2, 3, 4, 6):
            supply = modules[m][column]
            drawn = 0 if kind == 'power' else -modules[m][6]
            if supply > 0:
                found.append(tuple((x + drawn * p) / supply for x, p in zip(
                    (modules[m][1], modules[m][2], modules[m][7], modules[m][10]), unit['power'])))
        unit[kind] = min(found)
    print(f'{"":32}with its support:{"":21}| sells, at index 200:{"":18}| in research, points:')
    print(f'{"":3}{"module":19}{"cost":>6}{"charge":>8}{"cost":>9}{"upkeep":>8}{"cells":>7}'
          f'{"tons":>6} |{"earns":>7}{"pays back in":>14}{"per 10 cells":>14}    |{"a quarter":>10}'
          f'{"per 100 mcr":>13}{"per 10 cells":>14}{"per 10 tons":>13}  needs')
    rows = []
    for m in range(FIRST, LAST + 1):
        name, cost, upkeep, charge, life, gym, power, cells, technology, level, mass = modules[m]
        need = [(-life, 'life'), (-gym, 'gym'), (-power, 'power')]
        price, extra, room, tons = (sum(n * unit[k][i] for n, k in need) for i in range(4))
        tons += mass
        total, all_upkeep = cost + price, upkeep + extra
        earned = charge - all_upkeep
        back = f'{total / earned:.1f}' if earned > 0 else 'never'
        points = research[m][0]
        size = (cells + room) / 10
        needs = '' if technology >= 16 else \
            f'{tables["technology"][technology][1]} {chr(65 + level // 100)}{level % 100:02}'
        rows.append((total / earned if earned > 0 else 999,
                     f'{m:2} {name:19}{cost:6.1f}{charge:8.1f}{total:9.1f}{all_upkeep:8.1f}'
                     f'{cells + room:7.1f}{tons:6.1f} |{earned:7.1f}{back:>14}{earned / size:14.1f}'
                     f'    |{points:10.2f}{100 * points / total:13.1f}{points / size:14.2f}'
                     f'{10 * points / tons:13.2f}  {needs}'))
    for _, text in sorted(rows):
        print(text)
    print('\nSupport: its share of the cheapest support modules that need no technology; the power'
          '\nof the Solar Collector counts as what those would have cost. Earnings: all customers'
          '\nserved at the fair charge, advertising strength 50, before the market is full; the'
          '\nindices start near 200. Research: no Science Lab. Tons: cargo space on shuttles; the'
          '\nconnectors are not in it.')


def good_lines(sim, prefix, changes, games=300, policy_extra='', lengths=GOOD):
    return [sim.line(f'{prefix}{q}', mission, (policy + policy_extra, *COMPUTERS), games, q,
                     changes) for q, (mission, policy) in good(sim, changes).items()
            if q in lengths]


def compare(sim, _options, changes):
    """The measurements that a change of the balance should move, with paired luck."""
    if not changes:
        sys.exit('compare needs at least one change')
    lines = []
    for tag, set_ in (('a', ()), ('b', changes)):
        lines += good_lines(sim, f'{tag}.good', set_, 400)
        lines += [sim.line(f'{tag}.equal{q}', mission, (policy,) * 4, 200, q, set_)
                  for q, (mission, policy) in good(sim, set_).items() if q != 24]
        lines += [sim.line(f'{tag}.random{q}', mission, (policy + ',random=1', *COMPUTERS), 300, q,
                           set_) for q, (mission, policy) in good(sim, set_).items() if q != 24]
        for m, (_, q, policy) in GOALS.items():
            q, word = goal_case(sim, set_, m, q)
            lines.append(sim.line(f'{tag}.goal{m}', m, (with_word(policy, word), *COMPUTERS), 200,
                                  q, set_))
    results = sim.results(lines)
    print(f'{"":52}{"now":>10}{"changed":>10}   difference (noise)')

    def show(text, now, new, difference, noise, percent=True, form='.1f'):
        mark = '' if abs(difference) > noise else '   within the noise'
        change = f'{100 * difference:+7.1f} % (±{100 * noise:.1f})' if percent else \
            f'{difference:+7.2f}   (±{noise:.2f})'
        print(f'{text:52}{now:10{form}}{new:10{form}}   {change}{mark}')

    def both(scenario, player=0):
        return results[f'a.{scenario}'][player], results[f'b.{scenario}'][player]

    print('A good player against three computers')
    for q in GOOD:
        a, b = both(f'good{q}')
        show(f'  score, {q} quarters', mean(scores(a)), mean(scores(b)),
             *paired(scores(a), scores(b)))
    for q in (8, 16):
        a, b = both(f'good{q}')
        c, d = both(f'random{q}')
        ratio = [mean(scores(y)) / (mean(scores(x)) or 1) for x, y in ((c, a), (d, b))]
        noise = [2 * r * math.hypot(spread(scores(x)) / 2 / (mean(scores(x)) or 1),
                                    spread(scores(y)) / 2 / (mean(scores(y)) or 1))
                 for r, (x, y) in zip(ratio, ((c, a), (d, b)))]
        show(f'  worth of choosing modules well, {q} quarters', *ratio, ratio[1] - ratio[0],
             math.hypot(*noise), False, '.2f')
    print('The choice of modules (more types in use is better)')
    lists = [costs_of(sim, 0, ()), costs_of(sim, 0, changes)]
    for q in GOOD:
        measured = [blocks(games, lambda part, c=c: variety(part, c))
                    for games, c in zip(both(f'good{q}'), lists)]
        show(f'  module types in use, {q} quarters', measured[0][0], measured[1][0],
             measured[1][0] - measured[0][0], math.hypot(measured[0][1], measured[1][1]), False)
    title = names(sim)
    for tag, cost, word in (('a', lists[0], 'now'), ('b', lists[1], 'changed')):
        for q in GOOD:
            part = shares(results[f'{tag}.good{q}'][0], cost)
            top = sorted(range(len(part)), key=lambda m: -part[m])[:5]
            print(f'    {word:8}{q:2} quarters: ' +
                  ', '.join(f'{title[m]} {100 * part[m]:.0f} %' for m in top if part[m] >= 0.01))
    print('Four good players')
    for q in (8, 16):
        for text, measure in (
                ('share of the winner (0.25 = all equal)', lambda s: max(s) / (sum(s) or 1)),):
            series = []
            for tag in 'ab':
                four = results[f'{tag}.equal{q}']
                series.append([measure([four[p][i].score for p in range(4)])
                               for i in range(len(four[0]))])
            a, b = series
            difference = [y - x for x, y in zip(a, b)]
            show(f'  {text}, {q} quarters', mean(a), mean(b), mean(difference), spread(difference),
                 False, '.2f')
        a, b = ([g.won for g in games] for games in both(f'equal{q}', 3))
        difference = [y - x for x, y in zip(a, b)]
        show(f'  wins of the last to move (25 = fair), {q} quarters', 100 * mean(a), 100 * mean(b),
             mean(difference), spread(difference), True, '.0f')
    print('Missions won with advanced stations')
    for m, (name, q, _) in GOALS.items():
        a, b = both(f'goal{m}')
        limits = [goal_case(sim, set_, m, q)[0] for set_ in ((), changes)]
        limit = ' / '.join(str(n) for n in dict.fromkeys(limits))
        done = [[1.0 if g.reached else 0.0 for g in games] for games in (a, b)]
        difference = [y - x for x, y in zip(*done)]
        show(f'  {name}: reached within {limit} quarters, %', 100 * mean(done[0]),
             100 * mean(done[1]), mean(difference), spread(difference), True, '.0f')
        when = [[g.reached or n + 1 for g in games] for games, n in zip((a, b), limits)]
        difference = [y - x for x, y in zip(*when)]
        show(f'  {name}: quarters', mean(when[0]), mean(when[1]), mean(difference),
             spread(difference), False)


def modules(sim, _options, changes):
    """Leave one type out; open with it, or research early what it needs."""
    title = names(sim)
    known = {int(row[0]) for row in sim.tables(0, changes)['module'] if int(row[9]) >= 16}
    lines = good_lines(sim, 'all', changes, 400)
    for m in range(FIRST, LAST + 1):
        lines += good_lines(sim, f'no{m}.', changes, 400, f',ban={m}')
        if m in known:
            one = f'{good(sim, changes)[8][1]},open={m}'
            lines.append(sim.line(f'open{m}', 0, (one, *COMPUTERS), 400, 8, changes))
        else:
            lines += good_lines(sim, f'early{m}.', changes, 400, f',unlock={m},from=4', (16, 24))
    results = sim.results(lines)
    costs = costs_of(sim, 0, changes)
    part = {q: shares(results[f'all{q}'][0], costs) for q in GOOD}
    base = {q: scores(results[f'all{q}'][0]) for q in GOOD}
    print(f'{"":22}{"share of the money, %":^24}{"score without the type, %":^36}   '
          f'{"bought first, %":15}{"researched early, %":^24}')
    print(f'{"quarters":22}' + ''.join(f'{q:8}' for q in GOOD) + ''.join(f'{q:12}' for q in GOOD) +
          ''.join(f'{q:14}' for q in GOOD))
    order = sorted(range(FIRST, LAST + 1), key=lambda m: -sum(part[q][m] for q in GOOD))
    for m in order:
        text = f'{m:2} {title[m]:19}' + ''.join(f'{100 * part[q][m]:8.1f}' for q in GOOD)
        for q in GOOD:
            loss, noise = paired(base[q], scores(results[f'no{m}.{q}'][0]))
            text += f'{100 * loss:+7.1f} ±{100 * noise:<3.0f}'
        tests = [(f'open{m}', 8)] if m in known else [(f'early{m}.{q}', q) for q in (16, 24)]
        for name, q in tests:
            other = scores(results[name][0])
            better = mean([b > a for a, b in zip(base[q], other)])
            text += ('' if q != 16 else ' ' * 14) + \
                f'{100 * paired(base[q], other)[0]:+7.0f} ({100 * better:2.0f} %)'
        print(text)
    print('\nIn brackets: the share of the games in which that was better than the player\'s own'
          ' choice.')
    print('score: ' + ', '.join(f'{mean(base[q]):.0f} in {q} quarters' for q in GOOD))
    print('module types in use: ' +
          ', '.join(f'{variety(results[f"all{q}"][0], costs):.1f} in {q} quarters' for q in GOOD))


def vary(sim, changes, field, choices, lengths):
    """One type at a time with other values of a field: the share of all the money, by today's
    prices, that a good player spends on the type. {(type, choice, quarters): percent}"""
    costs = costs_of(sim, 0, changes)
    lines = []
    for m in range(FIRST, LAST + 1):
        for i, value in enumerate(choices(m)):
            other = [*changes, (f'module.{m}.{field}', value)]
            lines += good_lines(sim, f'{m}*{i}.', other, 150, lengths=lengths)
    results = sim.results(lines)
    return {(m, i, q): 100 * shares(results[f'{m}*{i}.{q}'][0], costs)[m]
            for m in range(FIRST, LAST + 1) for i in range(len(choices(m))) for q in lengths}


def prices(sim, _options, changes):
    """The price at which a type starts to be bought, and at which it stops."""
    title = names(sim)
    costs = costs_of(sim, 0, changes)
    factors = (0.5, 0.7, 0.85, 1.0, 1.2, 1.5, 2.0)
    part = vary(sim, changes, 'cost', lambda m: [costs[m] * f for f in factors], (8, 16))
    width = 6 * len(factors)
    print(f'{"":28}share of all modules, by today\'s prices, when its price is multiplied by')
    print(f'{"":28}{"in 8 quarters":^{width}}   {"in 16 quarters":^{width}}')
    print(f'{"":3}{"module":19}{"cost":>6}' +
          '   '.join(''.join(f'{f:6}' for f in factors) for _ in (8, 16)))
    for m in range(FIRST, LAST + 1):
        print(f'{m:2} {title[m]:19}{costs[m]:6.1f}' + '   '.join(
            ''.join(f'{part[m, i, q]:6.1f}' for i in range(len(factors))) for q in (8, 16)))
    print('\nEvery other price stays as it is.')


def sizes(sim, _options, changes):
    """The same for the station cells a type covers."""
    shapes = {1: 13, 2: 11, 4: 14, 8: 19, 14: 22}  # cells: a module of that size
    title = names(sim)
    cells = [int(row[8]) for row in sim.tables(0, changes)['module']]
    part = vary(sim, changes, 'shape', lambda m: list(shapes.values()), (8, 16))
    width = 7 * len(shapes)
    print(f'{"":28}share of all modules, by today\'s prices, when it covers so many cells')
    print(f'{"":28}{"in 8 quarters":^{width}}   {"in 16 quarters":^{width}}')
    print(f'{"":3}{"module":19}{"cells":>6}' +
          '   '.join(''.join(f'{n:7}' for n in shapes) for _ in (8, 16)))
    for m in range(FIRST, LAST + 1):
        print(f'{m:2} {title[m]:19}{cells[m]:6}' + '   '.join(
            ''.join(f'{part[m, i, q]:6.1f}{"*" if n == cells[m] else " "}'
                    for i, n in enumerate(shapes)) for q in (8, 16)))
    print('\n* its size now. Every other size stays as it is.')


# Known strategies: name -> policy added to the good one of the length.
STRATEGIES = {
    'good': '',
    'no loans': ',borrow=0',
    'no Science Labs': ',labs=0',
    'no Transportation Base': ',plan=0',
    'charges the fair price': ',pricing=fair',
    'ignores the trend': ',trend=0',
    'random modules': ',random=1',
    'advertises': ',ads=1',
    'Life Sciences stations': ',plan=0/4*',
    'Science Labs first': ',plan=1*',
    'Hospital modules': ',hospital=1',
    'half in research always': ',share=0.5',
}


def strategies(sim, _options, changes):
    lines = [sim.line(f'computer.{q}', mission, ('computer',) * 4, 300, q, (*changes, ('ads', 1)))
             for q, (mission, _) in GOOD.items()]
    allowed = (*changes, ('ads', 1))
    fair = (*allowed, ('rule.rotate', 1))  # among equal players the last to move has an advantage
    for i, extra in enumerate(STRATEGIES.values()):
        for q, (mission, policy) in good(sim, allowed).items():
            one = policy + extra
            lines.append(sim.line(f'{i}.{q}', mission, (one, *COMPUTERS), 300, q, allowed))
            if q != 24:
                lines.append(sim.line(f'{i}.{q}.good', mission, (one, *(policy,) * 3), 300, q,
                                      fair))
    results = sim.results(lines)
    print(f'{"":26}{"score against three computers":^48}{"wins, %":^24}'
          f'{"wins against 3 good, %":>24}')
    print(f'{"quarters":26}' + ''.join(f'{q:16}' for q in GOOD) + ''.join(f'{q:8}' for q in GOOD) +
          ''.join(f'{q:12}' for q in (8, 16)))
    base = {q: scores(results[f'0.{q}'][0]) for q in GOOD}
    row = f'{"a computer player":26}'
    for q in GOOD:
        row += f'{mean(scores(results[f"computer.{q}"][0])):16.0f}'
    print(row + ''.join(f'{wins(results[f"computer.{q}"][0]):8.0f}'
                        for q in GOOD))
    for i, name in enumerate(STRATEGIES):
        row = f'{name:26}'
        for q in GOOD:
            score = scores(results[f'{i}.{q}'][0])
            change = f'({100 * paired(base[q], score)[0]:+.0f} %)' if i else ''
            row += f'{mean(score):7.0f} {change:>8}'
        row += ''.join(f'{wins(results[f"{i}.{q}"][0]):8.0f}' for q in GOOD)
        row += ''.join(f'{wins(results[f"{i}.{q}.good"][0]):12.0f}'
                       for q in (8, 16))
        print(row)
    print('\nAgainst 3 good players another one begins each quarter, so that 25 % is a draw.')


def computers(sim, _options, changes):
    """The simulator's improvements of the computer players (ComputerTweaks in Sim.hpp)."""
    kinds = [('as today', ''), ('takes loans', '+loans'), ('research at the end', '+last={}'),
             ('chooses its plan', '+plan'), ('loans, research at the end', '+loans+last={}')]
    people = [('good player', ''), ('no loans', ',borrow=0'), ('random modules', ',random=1'),
              ('random modules, no loans', ',random=1,borrow=0')]
    lines = []
    for q, (mission, policy) in good(sim, changes).items():
        for i, (_, text) in enumerate(kinds):
            one = 'computer' + text.format(SELL_UNTIL[q])
            lines.append(sim.line(f'{i}.{q}', mission, (one, *COMPUTERS), 600, q, changes))
            for j, (_, extra) in enumerate(people):
                if i in (0, 4):
                    lines.append(sim.line(f'{i}.{q}.{j}', mission, (policy + extra, one, one, one),
                                          300, q, changes))
    results = sim.results(lines)
    print(f'{"":28}{"score of one among three of today":^36}{"wins, %":^24}')
    print(f'{"quarters":28}' + ''.join(f'{q:12}' for q in GOOD) + ''.join(f'{q:8}' for q in GOOD))
    for i, (name, _) in enumerate(kinds):
        print(f'{name:28}' +
              ''.join(f'{mean(scores(results[f"{i}.{q}"][0])):12.0f}' for q in GOOD) +
              ''.join(f'{wins(results[f"{i}.{q}"][0]):8.0f}' for q in GOOD))
    print(f'\n{"wins of a player, %":28}{"against three of today":^36}'
          f'{"against three improved ones":^36}')
    for j, (name, _) in enumerate(people):
        print(f'{name:28}' + ''.join(f'{wins(results[f"{i}.{q}.{j}"][0]):12.0f}'
                                     for i in (0, 4) for q in GOOD))


def levels(sim, _options, changes):
    """Three computers of one level against a person who plays better or worse."""
    people = {'good player': '', 'no loans': ',borrow=0', 'random modules': ',random=1',
              'random modules, no loans': ',random=1,borrow=0', 'an expert': None}
    changes = (*changes, TOGETHER)
    people_at = good(sim, changes)
    lengths = {8: (*people_at[8], 300), 16: (*people_at[16], 160), 40: (6, SEARCH, 30)}
    lines = [sim.line(f'{q}.{i}.{level}', mission,
                      ('expert' if extra is None else policy + extra,
                       *(text,) * 3), games, q, changes)
             for q, (mission, policy, games) in lengths.items()
             for i, extra in enumerate(people.values()) for level, text in LEVELS.items()]
    results = sim.results(lines)
    for q in lengths:
        print(f'{f"{q} quarters: wins of the person, %":36}' + ''.join(f'{x:>9}' for x in LEVELS) +
              '    score of the best computer')
        for i, name in enumerate(people):
            row, best = f'  {name:34}', ''
            for level in LEVELS:
                person, *three = (results[f'{q}.{i}.{level}'][p] for p in range(4))
                row += f'{wins(person):9.0f}'
                best += f'{mean([max(scores(games)) for games in zip(*three)]):9.0f}'
            print(row + '    ' + best)
    goal_levels(sim, changes)


def goal_levels(sim, changes):
    """The same in the missions with a goal. `changes` has TOGETHER from levels()."""
    people = {'good player': '', 'good player without loans': ',borrow=0',
              'random useful modules': ',random=1', 'random, no loans': ',random=1,borrow=0'}
    lines = [sim.line(f'{m}.{i}.{level}', m,
                      (with_word(policy + extra + ',forget=1', goal_case(sim, changes, m, 0)[1]),
                       *(text,) * 3), games, quarters, changes)
             for m, (quarters, games, policy) in GOAL_LEVELS.items()
             for i, extra in enumerate(people.values()) for level, text in LEVELS.items()]
    results = sim.results(lines)
    print(f'\n{"missions with a goal: wins of the person, %":44}' +
          ''.join(f'{x:>9}' for x in LEVELS))
    for m in GOAL_LEVELS:
        print(GOALS[m][0])
        for i, name in enumerate(people):
            print(f'  {name:42}' +
                  ''.join(f'{wins(results[f"{m}.{i}.{level}"][0]):9.0f}' for level in LEVELS))


def habits(sim, _options, changes):
    """Each habit alone: against three experts without one, and in the missions with a goal."""
    changes = (*changes, TOGETHER)
    lengths = {8: (0, 240), 16: (2, 160), 24: (2, 80)}
    goals = {m: (name, q) for m, (name, q, _) in GOALS.items()}
    lines = []
    for i, _ in enumerate(('none', *HABITS)):
        one = f'expert+{i - 1}' if i else 'expert+'
        lines += [sim.line(f'{i}.{q}', mission, (one, *('expert+',) * 3), games, q, changes,
                           'ads=1') for q, (mission, games) in lengths.items()]
        for m, (_, q) in goals.items():
            q, word = goal_case(sim, changes, m, q)
            person = f'{one}:{word}' if word else one
            lines.append(sim.line(f'{i}.goal{m}', m, (person, *COMPUTERS), 40 if m == 5 else 100, q,
                                  changes))
    results = sim.results(lines)
    print(f'{"":24}{"wins against three without, %":^36}'
          f'{"goal reached, %, and in which quarter (median)":^72}')
    print(f'{"habit":24}' + ''.join(f'{q:12}' for q in lengths) +
          ''.join(f'{name:>18}' for name, _ in goals.values()))
    for i, name in enumerate(('none', *HABITS)):
        row = f'{name:24}' + ''.join(f'{wins(results[f"{i}.{q}"][0]):12.0f}' for q in lengths)
        for m in goals:
            when = [g.reached or 999 for g in results[f'{i}.goal{m}'][0]]
            row += f'{100 * mean([w < 999 for w in when]):13.0f}{quantile(when, .5):5}'
        print(row)
    print('\nAds only show when three do not advertise, as here. In a mission with a goal the drawn'
          '\nhabits are only: the trend, three favourite modules, Pharmaceutics, full stations.')


def race(sim, _options, changes):
    """One player starts researching at another time than three equal ones."""
    lengths = {8: ((1, 2, 3), (1, 2, 3), 160), 16: ((2, 3, 4, 5), (1, 2, 3, 4, 5), 90),
               24: ((5, 6, 7, 8), (4, 5, 6, 7, 8), 40), 40: ((12, 16, 20), (8, 12, 16, 20), 16)}
    changes = (*changes, TOGETHER)
    policy = {8: '', 16: ',plan=0/8', 24: ',plan=0/8', 40: SEARCH[len('research=16'):]}
    lines = [sim.line(f'{q}.{o}.{r}', {8: 0, 40: 6}.get(q, 2),
                      (f'research={r}{policy[q]}', *(f'research={o}{policy[q]}',) * 3), games, q,
                      changes)
             for q, (others, own, games) in lengths.items() for o in others for r in own]
    results = sim.results(lines)
    for q, (others, own, _) in lengths.items():
        print(f'{q} quarters: wins, %, of one who researches in the last'
              + ''.join(f'{r:6}' for r in own))
        for o in others:
            print(f'{f"while the three others do so in the last {o:2}":>52}' +
                  ''.join(f'{wins(results[f"{q}.{o}.{r}"][0]):6.0f}' for r in own))


def scale(sim, _options, changes):
    """What a harder technology scale does, each at its best time to research."""
    def scaled(part, end):
        return ('game.level_growth', part), ('game.last_level', Z99 if end else 0)

    kinds = [('neither', scaled(0, False))]
    kinds += [(f'+{part} % per letter', scaled(part, False)) for part in (5, 10, 15, 20, 30, 50)]
    kinds += [('end at Z 99', scaled(0, True))]
    kinds += [(f'+{part} % and the end', scaled(part, True)) for part in (5, 10, 20)]
    lengths = {8: (0, (2,), '', 400), 16: (2, (4, 5), ',plan=0/8', 200),
               24: (2, (6, 8, 9), ',plan=0/8', 80),
               40: (6, (10, 14, 18, 22), SEARCH[len('research=16'):], 30)}
    lines = [sim.line(f'{i}.{q}.{r}', mission, (f'research={r}{policy}', *COMPUTERS), games, q,
                      (*changes, *kind))
             for i, (_, kind) in enumerate(kinds)
             for q, (mission, times, policy, games) in lengths.items() for r in times]
    results = sim.results(lines)
    cost = costs_of(sim, 0, changes)
    for q, (_, times, _, _) in lengths.items():
        print(f'{f"{q} quarters":24}{"score":>8}{"research":>10}{"types in use":>14}'
              f'{"highest level":>15}{"beyond Z 99":>13}')
        for i, (name, _) in enumerate(kinds):
            best = max(times, key=lambda r: mean(scores(results[f'{i}.{q}.{r}'][0])))
            games = results[f'{i}.{q}.{best}'][0]
            print(f'  {name:22}{mean(scores(games)):8.0f}{best:10}{variety(games, cost):14.1f}'
                  f'{quantile([max(g.levels) for g in games], .5):15}'
                  f'{mean([sum(n > Z99 for n in g.levels) for g in games]):13.1f}')


def missions(sim, _options, changes):
    cases = {m: (name, *goal_case(sim, changes, m, q), policy)
             for m, (name, q, policy) in GOALS.items()}
    lines = [sim.line(f'goal{m}', m, (with_word(policy, word), *COMPUTERS), 300, q, changes)
             for m, (_, q, word, policy) in cases.items()]
    results = sim.results(lines)
    print(f'{"":14}{"reached, %":>11}{"quarter: 10 %":>15}{"25 %":>6}{"50 %":>6}{"75 %":>6}'
          f'{"90 %":>6}   stations of the goal (complete in, median quarter)')
    for m, (name, limit, _, _) in cases.items():
        games = results[f'goal{m}'][0]
        when = [g.reached or 999 for g in games]
        row = f'{name:14}{100 * mean([w < 999 for w in when]):11.0f}'
        for part, width in ((.1, 15), (.25, 6), (.5, 6), (.75, 6), (.9, 6)):
            q = quantile(when, part)
            row += f'{"-" if q == 999 else q:>{width}}'
        stones = collections.defaultdict(list)
        for game in games:
            for stone in game.milestones:
                key, quarter = stone.rsplit(':', 1)
                stones[key].append(int(quarter))
        row += '   ' + ', '.join(
            f'{station(key)} {100 * mean([q > 0 for q in quarters]):.0f} % '
            f'{quantile([q for q in quarters if q] or [0], .5)}'
            for key, quarters in stones.items())
        print(row + f'   (limit {limit})')


def station(key):
    code, place = key.split('@')
    kinds = {8: 'Hospital', 9: 'Dry Dock', 10: 'Settlement', 11: 'Catcher', 12: 'Materials Plant',
             13: 'Fabrication Plant', 14: 'Colony', 15: 'Explorer', 19: 'Fuel Depot',
             20: 'Ore Mine', 33: 'Science Lab', 34: 'Com Base', 36: 'Life Sciences',
             40: 'Trans Base', 48: 'Construction Base'}
    places = {'2.0': '', '2.1': ' at Lagrange 1', '2.2': ' at Lagrange 2', '2.3': ' at the Moon',
              '3.0': ' at Mars'}
    return kinds.get(int(code), code) + places.get(place, ' at ' + place)


def market(sim, _options, changes):
    """The indices without any player: they do not depend on what players do."""
    quarters = 40
    passive = ('passive', 'empty', 'empty', 'empty')
    lines = [sim.line('m', 6, passive, 1000, quarters, changes, 'trace=1')]
    table = sim.tables(0, changes)['technology']
    demand = collections.defaultdict(dict)
    for row in sim.play(lines):
        if row[0] == 'D':
            demand[int(row[2])][int(row[3])] = [int(x) for x in row[4].split(',')]
    print(f'{"":19}{"spread":>7}{"index at the start":>20}   median and 10 %..90 % as a'
          ' multiple of the start after\n' + ' ' * 50 +
          ''.join(f'{q:>16}' for q in (8, 16, 24, 40)) + '   median change per quarter')
    for t, row in enumerate(table):
        start = mean([g[1][t] for g in demand.values()]) / 10
        text = f'{t:2} {row[1]:16}{row[4]:>7}{start:20.0f}  '
        for q in (8, 16, 24, 40):
            ratio = [g[q + 1][t] / max(g[1][t], 1) for g in demand.values() if q + 1 in g]
            text += f'{quantile(ratio, .5):6.2f} {quantile(ratio, .1):4.2f}..' \
                    f'{quantile(ratio, .9):<5.2f}'
        steps = [abs(g[q + 1][t] / max(g[q][t], 1) - 1) for g in demand.values()
                 for q in range(1, quarters) if q + 1 in g]
        print(f'{text} {100 * quantile(steps, .5):10.0f} %')


def random_numbers(sim, _options, changes):
    """Whole games with the game's own generator and with a modern one."""
    lines = [sim.line(f'{rng}.{q}', mission, (policy, *COMPUTERS), 1500, q, changes, f'rng={rng}')
             for q, (mission, policy) in good(sim, changes).items() if q != 24
             for rng in ('original', 'streams')]
    results = sim.results(lines)
    print(f'{"":32}{"original":>10}{"modern":>10}{"largest gap of the distributions, limit":>42}')
    for q in (8, 16):
        for player, who in ((0, 'good player'), (1, 'computer')):
            a, b = (sorted(g.score for g in results[f'{rng}.{q}'][player])
                    for rng in ('original', 'streams'))
            # Kolmogorov-Smirnov: a larger gap than the limit has a chance of 5 %.
            gap = max(abs(bisect.bisect_right(a, x) / len(a) - bisect.bisect_right(b, x) / len(b))
                      for x in {*a, *b})
            limit = 1.358 * math.sqrt((len(a) + len(b)) / (len(a) * len(b)))
            print(f'{f"score, {q} quarters, {who}":32}{mean(a):10.1f}{mean(b):10.1f}{gap:33.3f} '
                  f'{"<" if gap < limit else ">"} {limit:.3f}')


def search(sim, options, changes):
    """Keeps the best policies of each round and tries neighbours of them."""
    length = options.length
    if length in GOOD:
        mission, start = good(sim, changes)[length]
        quarters, goal = length, False
    elif length in GOALS:
        _, quarters, start = GOALS[length]
        quarters, word = goal_case(sim, changes, length, quarters)
        start = with_word(start, word)
        mission, goal = length, True
    else:
        sys.exit(f'search needs 8, 16 or 24 quarters, or mission {", ".join(map(str, GOALS))}')
    chance = random.Random(sim.seed)

    def parse(policy):
        return dict(word.split('=', 1) for word in policy.split(','))

    def text(policy):
        return ','.join(f'{k}={v}' for k, v in policy.items())

    def neighbour(policy):
        new = dict(policy)
        for _ in range(chance.choice((1, 1, 2, 3))):
            kind = chance.choice(('time', 'plan', 'bias', 'bias', 'number', 'flag'))
            if kind == 'time':
                key = 'grow' if goal else 'research'
                value = int(new.get(key, 4)) + chance.choice((-2, -1, 1, 2))
                new[key] = max(value, 0 if goal else 1)
            elif kind == 'plan':
                classes = (0, 0, 1, 2, 4, 8, 9, 16)
                plan = [chance.choice(classes) for _ in range(chance.randint(1, 3))]
                new['plan'] = '/'.join(map(str, plan))
            elif kind == 'bias':
                key = f'bias.{chance.randint(FIRST, LAST)}'
                new[key] = chance.choice((0, 0.5, 0.7, 1.0, 1.3, 1.6, 2.0))
                if new[key] == 1.0:
                    del new[key]
            elif kind == 'number':
                key, choices = chance.choice((
                    ('patience', (0.85, 0.9, 0.95, 1.0)), ('space', (0, 0.5, 1.0, 2.0)),
                    *((('horizon', (3, 4, 6, 8, 12)), ('margin', (1.0, 1.1, 1.25, 1.5)),
                       ('slack', (0, 1, 2))) if goal else ())))
                new[key] = chance.choice(choices)
            else:
                key = chance.choice(('ads', 'hospital', 'labs'))
                new[key] = 1 - int(new.get(key, 1 if key == 'labs' else 0))
        return new

    def rate(policies, games, seed):
        saved, sim.seed = sim.seed, seed
        found = sim.results([sim.line(str(i), mission, (text(p), *COMPUTERS), games, quarters,
                                      (*changes, ('ads', 1))) for i, p in enumerate(policies)])
        sim.seed = saved

        def worth(game):
            if goal:
                return quarters + 1 - (game.reached or quarters + 1)
            return math.log(max(game.score, 0) + 20)  # one lucky game must not decide

        return [mean([worth(g) for g in found[str(i)][0]]) for i in range(len(policies))]

    pool = [parse(start)]
    for turn in range(options.rounds):
        tried = pool + [neighbour(chance.choice(pool)) for _ in range(60 - len(pool))]
        seed = sim.seed + 1000 * (turn + 1)
        rated = sorted(zip(rate(tried, 60, seed), range(len(tried))), reverse=True)
        best = [tried[i] for _, i in rated[:12]]
        rated = sorted(zip(rate(best, 200, seed + 500), range(len(best))), reverse=True)
        pool = [best[i] for _, i in rated[:6]]
        print(f'round {turn + 1}: {rated[0][0]:.3f}  {text(pool[0])}', flush=True)
    final = [parse(start), *pool]
    fresh = sim.seed + 999_999
    print('\nwith new luck, 600 games each' + (', quarters won before the limit' if goal
                                              else ', mean of log(score + 20)'))
    for worth, i in sorted(zip(rate(final, 600, fresh), range(len(final))), reverse=True):
        print(f'{worth:8.3f}  {text(final[i])}' + ('   <- the start' if i == 0 else ''))


def scenarios(words):
    """The scenarios given, and those of each @FILE: one per line, # starts a comment, and a line
    "$NAME = TEXT" makes $NAME stand for the text in the lines below it."""
    for word in words:
        if not word.startswith('@'):
            yield word
            continue
        short = {}
        for line in Path(word[1:]).read_text().splitlines():
            line = line.split('#')[0].strip()
            name, equals, meaning = line.partition(' = ')
            try:
                full = string.Template(meaning if equals else line).substitute(short)
            except (KeyError, ValueError) as error:
                sys.exit(f'{word[1:]}: {error} is not defined above "{line}"')
            if equals:
                short[name.strip().lstrip('$')] = full
            elif full:
                yield full


def play(sim, options, _changes):
    lines = []
    for i, text in enumerate(scenarios(options.scenario)):
        # A later word of a scenario beats an earlier one.
        words = [f'name={i}', f'seed={sim.seed}', *sim.rules()]
        for word in text.split():
            if word.startswith('games='):
                word = f'games={max(round(int(word[6:]) * sim.scale), 1)}'
            words.append(word)
        lines.append(' '.join(words))
    results = sim.results(lines)
    print(f'{"scenario":26} p{"games":>7}{"score":>9}{"median":>9}{"wins, %":>9}{"money":>9}'
          f'{"broke, %":>9}{"loans":>9}{"stations":>10}{"above Z99":>11}{"lost, %":>9}'
          f'{"goal, %":>9}{"quarter":>9}')
    for name, players in results.items():
        for p, games in players.items():
            when = [g.reached or 999 for g in games]
            middle = quantile(when, .5)
            print(f'{name:26} {p}{len(games):7}{mean(scores(games)):9.1f}'
                  f'{quantile(scores(games), .5):9.1f}'
                  f'{wins(games):9.1f}{mean([g.money for g in games]):9.0f}'
                  f'{100 * mean([g.money == 0 for g in games]):9.1f}'
                  f'{mean([g.loans for g in games]):9.0f}{mean([g.stations for g in games]):10.1f}'
                  f'{mean([sum(n > Z99 for n in g.levels) for g in games]):11.1f}'
                  f'{100 * mean([g.lost > 0 for g in games]):9.1f}'
                  f'{100 * mean([w < 999 for w in when]):9.1f}'
                  f'{"-" if middle == 999 else middle:>9}')
    print('\nbroke: games that ended without money. above Z99: technologies with a level that has'
          ' no\nletter. lost: games in which a technology passed the end of its scale (level'
          ' 19,099) and\nstarted again below A.')


def build():
    port = HERE.parent
    for command in (
            ['cmake', '-G', 'Ninja', '-S', str(port), '-B', str(HERE / 'build'),
             '-DCMAKE_BUILD_TYPE=Release', '-DEOS_BUILD_APP=OFF'],
            ['ninja', '-C', str(HERE / 'build'), '-j6', 'eos-balance-sim']):
        if subprocess.run(command).returncode != 0:
            sys.exit(1)


def parse_changes(words):
    changes = []
    for word in words:
        lines = Path(word[1:]).read_text().splitlines() if word.startswith('@') else [word]
        for line in lines:
            line = line.split('#')[0].strip()
            if not line:
                continue
            key, equals, value = line.partition('=')
            if not equals:
                sys.exit(f'not KEY=VALUE: {line}')
            changes.append((key.strip(), value.strip()))
    return changes


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--sim', help='the simulator (default: balance/build, or EOS_BALANCE_SIM)')
    parser.add_argument('--threads', type=int, default=max((os.cpu_count() or 2) - 2, 1))
    parser.add_argument('--seed', type=int, default=1, help='other luck for every game')
    parser.add_argument('--games', type=float, default=1.0, help='factor on the number of games')
    parser.add_argument('--base', action='append', default=[], metavar='CHANGE',
                        help='a change of the game that everything starts from, also the "now" of'
                             ' compare (may repeat)')
    commands = parser.add_subparsers(dest='command', required=True, metavar='COMMAND')
    commands.add_parser('build')
    for function in (values, compare, modules, prices, sizes, strategies, computers, levels,
                     habits, race, scale, missions, market, random_numbers, search):
        command = commands.add_parser(function.__name__.split('_')[0])
        if function is search:
            command.add_argument('length', type=int, help='8, 16, 24 quarters, or mission 1, 3, 4')
            command.add_argument('--rounds', type=int, default=6)
        if function is values:
            command.add_argument('--mission', type=int, default=0)
        command.add_argument('change', nargs='*')
        command.set_defaults(run=function)
    command = commands.add_parser('play')
    command.add_argument('scenario', nargs='+', help='key=value words, or @FILE with one per line')
    command.set_defaults(run=play)
    options = parser.parse_args()
    if options.command == 'build':
        return build()
    changes = parse_changes(getattr(options, 'change', []))
    return options.run(Simulator(options), options, changes)


if __name__ == '__main__':
    main()
