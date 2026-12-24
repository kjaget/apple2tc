# Balance tools

`balance.py` plays thousands of games of EOS with simulated players, on the port's own rules, and
prints what each module, strategy and computer player is worth. To try a change, name it on the
command line: no game file is edited, and the tables show whether it helps.

`FINDINGS.md` is the review made with it. `RESUME.md` says where the work stands.

## Quick start

From this directory:

```sh
python3 balance.py build                             # once, and after changes of the port's rules
python3 balance.py values                            # what each module costs, earns and finds
python3 balance.py compare module.solar.power=45     # is the game better with this?
python3 balance.py compare @proposals/rules.txt      # the same for a file of changes
```

It needs Python 3 and what the port needs to build, without SDL. The build goes to `balance/build`.

## Commands

| Command | What it answers | Time (30 threads) |
| --- | --- | ---: |
| `values [--mission N]` | What does a module cost with the support it needs, what does it earn, how much does it find: per money, per cell, per ton of cargo? From the tables, no game is played. | at once |
| `compare CHANGE ...` | Does the change help? The standard measurements without and with it. | 8 s |
| `modules` | What is each type worth to a good player: its share of the money, the score without it, with it as the first purchase, and with its technology researched early | 40 s |
| `prices` | At which price does a type start to be bought, and stop? | 30 s |
| `sizes` | The same for the station cells it covers | 20 s |
| `strategies` | How good are the known strategies, against computers and against good players? | 25 s |
| `computers` | How much do improvements of the computer players bring? | 7 s |
| `levels` | How often does a person win against three computers of each level, from Novice to Expert? Also in the missions with a goal. | 1-2 min |
| `habits` | How strong is an expert with each habit, and does it still reach the goals? | 24 s |
| `race` | When to start researching, depending on when the others do | 14 s |
| `scale` | What does a technology scale do that gets harder, or ends? | 19 s |
| `missions` | How often and when are the missions with advanced stations won? | 2 s |
| `market` | How do the demand indices move over 40 quarters? | 1 s |
| `random` | Does the original random generator play differently from a modern one? | 5 s |
| `search 8` (`16`, `24`, or mission `1`, `3`, `4`, `5`) | Is there a stronger policy? Tries variations by chance. | 1-3 min |
| `play "SCENARIO"`, `play @FILE` | Any games you describe, see below | |

Every command except `play` takes changes: `balance.py modules @proposals/rules.txt` shows what
the modules are worth *with* the proposal.

The tool plays the game as New Game offers it, with "Rebalanced" and the own price spread ticked.
The values that "Rebalanced" changes are in `../state/Rebalanced.cpp`; a `module.` change replaces
the rebalanced value. `rebalanced=0` measures the original's values and rules.

Since P15 these are rules of the game, on with "Rebalanced", and not proposals of the tool: Enhancements
are found as often as Breakthroughs, technology levels get harder from D on and end at Z 99, upkeep and
prices also fall, the ad strengths are added without overflow, and all players move at the same time
(ads and gifts act at the end of the quarter, everybody has the whole cargo space). The tool has no
model of its own of them: it plays the game's, and the `game.` keys below switch or set them. To
measure one, compare the rule off with the rule on:
`balance.py --base game.equal_goals=0 compare game.equal_goals=1`.

With `shuttles=1` in a Rebalanced game the persons play Mars Rescue as the computers do: the mission
has its own length there (32 quarters on Normal) instead of 16, and they plan to be ready 8 quarters
before the end (`slack=8`). With Shuttles the good player of 8, 16 and 24 quarters is `research=4`, `6`
and `9` without a station plan (`GOOD_SHUTTLES`).

`./measure-all.sh OUT_DIR` repeats every table of `FINDINGS.md`, each into a file of its own (10
minutes, or 45 seconds for a quick look with `--games 0.05` at the end). Two such folders, compared
with `diff -r`, show what a change did.

Options go before the command:

* `--games 0.2` for a quick look, `--games 4` for half the noise; `--seed 2` for other luck.
* `--base CHANGE` (may repeat): a change that everything starts from, also the "now" of `compare`.
  Example: `--base growth=original compare module.solar.power=45`.
* `--threads N`, `--sim PATH` (or the variable `EOS_BALANCE_SIM`).

## Reading `compare`

Both sides play the same games with the same luck, so small differences show. "Within the noise"
means that no effect is proven; try `--games 4`.

| Line | Better is |
| --- | --- |
| score of a good player | neither. It only shows how rich the game has become. |
| worth of choosing modules well: the good player's score divided by that of a player who buys random useful modules | higher: decisions matter |
| module types in use | higher: more real choices |
| the five most bought types | no type far ahead of the others |
| share of the winner among four good players (0.25 = all equal) | near 0.3: a lead can be caught |
| wins of the last to move | 25 % |
| missions: share of games won in time, and in which quarter | as hard as you want the mission |

For a module you change, also look at its row in `modules`. "Bought first" and "researched early"
near 0 mean that it is as good as the player's own choice; far below 0, nobody should do it.

## Changes

`KEY=VALUE`, or `@FILE` with one per line and `#` for comments. A name is written with letters and
digits only (`spacealloyslab`), or its beginning when only one name fits, or its number. Money is in
mcr. `values` and `eos-balance-sim tables` print today's values.

| Key | Meaning |
| --- | --- |
| `module.NAME.cost`, `.op`, `.charge` | price, upkeep per quarter, base charge |
| `module.NAME.life`, `.gym`, `.power` | support; negative = it needs that much |
| `module.NAME.shape=OTHER` | covers the same cells as module OTHER (1 `weathercenter`, 2 `chemicallab`, 4 `computerlab`, 8 `agriculturelab`, 14 `shuttleport`) |
| `module.NAME.need` | level its technology must reach: 0 = A00, 150 = B50 |
| `module.NAME.mass` | tons on a shuttle |
| `technology.NAME.market` | size of the market: how many customers it has |
| `technology.NAME.price` | how strongly a high charge drives customers away |
| `technology.NAME.spread` | how far the demand can move in a quarter |
| `technology.NAME.weight` | score points per 100 levels |
| `technology.NAME.demand` | demand index at the start (200 = normal) |
| `mission.cash`, `.quarters`, `.goal` | money at the start, time limit, mission points to win |
| `growth=own`, `growth=original` | the checkbox on New Game; `own` is the default, and with it falling markets have a floor at index 100 |
| `rebalanced=1` (or 0) | the "Rebalanced" box on New Game; 1 is the default |
| `difficulty=easy` (or `normal`, `hard`) | the difficulty on New Game: the money of the simulated persons and the time limit of Mars Rescue (`state/Difficulty.hpp`); `normal` is the default |
| `game.equal_goals=0` (or 1) | the game's own rule fields (`BalanceRules`, `state/State.hpp`), set after what `rebalanced` sets and before the first settlement: Enhancements are found as often as Breakthroughs |
| `game.level_growth=10`, `game.last_level=2599` | percent that each letter from D on is harder than the one before; the last level (0 = no end) |
| `game.fall_chance=5`, `game.least_cost=50` | percent chance per quarter that upkeep or price falls, and the least percent of the value at New Game |
| `game.wide_ad_sum=0` (or 1), `game.same_time=0` (or 1) | the ad strengths of a module's technologies are summed without overflow; all players move at the same time (without it the simulated person sees the others' moves of the quarter) |
| `shuttles=1` (or 0) | the Shuttles rule; 0 is the default in every mission |
| `ads=1`, `sponsors=1` (or 0) | the other rules on New Game; default as the mission sets them |

These changes are here to be tried; without them nothing changes. They work with the game's rules on
or off.

| Key | Meaning |
| --- | --- |
| `rule.rotate=1` | another player begins each quarter |
| `rule.lose_part=1` | research beyond the last full level is lost after each settlement, so it does not count for the next one |
| `rule.level_free=300` | the level from which the simulated person counts letters as harder (`game.level_growth`) when it plans; the game's settlement begins at D 00 (300) whatever this says |
| `rule.debt_score=10` | score points lost per 100 mcr of loans at the end |
| `rule.ad_cost=2`, `rule.ad_cap=128`, `rule.ad_decay=0.1` | factor on the price of ads, highest strength, share of the strength lost per quarter |
| `rule.life_cap=128`, `rule.tries_cap=2` | highest strength from Life Sciences stations, most Science Labs that help |

The keys `rule.fair_goals`, `rule.level_growth`, `rule.level_cap`, `rule.price_falls`,
`rule.price_least`, `rule.ad_sum` and `rule.together` are refused: the message names the `game.` key.

## Scenarios

`play` takes `key=value` words, or `@FILE` with one scenario per line. In a file, the line `$NAME =
TEXT` makes `$NAME` stand for the text in the lines below it. The files in `scenarios/` hold the
games behind the single numbers in `FINDINGS.md`.

```sh
python3 balance.py play "mission=2 quarters=16 games=200 p0=research=4,plan=0/8"
python3 balance.py play @scenarios/shuttles.txt
```

The words are `mission` (0 Research, 1 Dry Dock, 2 Shuttle!, 3 Mars Rescue, 4 Lunar Base, 5 Space
Colony, 6 Search For Life), `quarters`, `games`, `seed`, `name`, `growth`, `rebalanced`, `difficulty`, `shuttles`, `ads`, `sponsors`,
`set=KEY:VALUE` for every other change, and the players `p0` to `p3`. A player is

* `computer:novice`, `computer:average`, `computer:skilled`, `computer:advanced`, `computer:expert`: the
  game's levels. `computer` (the default of `p1` to `p3`) is Novice. With `quarters=` the levels take it
  as the time limit. Advanced plays as the Expert does, with 75 % of its money per quarter. In the missions
  with a goal Average and Skilled do so too, with 50 %, Average without loans. With
  `shuttles=1` in a Rebalanced game they also leave cargo space empty (`cargo`): Average fills at most
  85 % of its space in a quarter, Skilled and Advanced 95 %;
* an improved computer, for trials: `computer+loans+last=5` takes every loan and researches only
  in the last 5 quarters; `+plan` picks the station plan with the best return;
* `expert`: the best known play for the mission and its length, with one or two habits drawn by chance. `expert+` has none, `expert+3+7` has these
  two (the names are `HABITS` in `balance.py`);
* `expert:KEY=VALUE,...`: that player with a changed policy, e.g. `expert:spend=.5,borrow=0`
  (also after `expert+...`);
* `empty`, `passive` (does nothing), or `investor` (the simulated player as it is);
* a policy of the simulated player: `key=value,key=value`.

| Policy key | Meaning (default) |
| --- | --- |
| `research=N` | sells with everything, then researches with everything in the last N quarters (decides by value) |
| `plan=0/8` | what to complete first on the 1st, 2nd, ... station: 0 nothing, 1 Science Lab, 2 Communications Base, 4 Life Sciences, 8 Transportation Base, 16 Construction Base, or a sum. A `*` at the end repeats the last one. |
| `open=9+17` | modules to buy first, by number |
| `unlock=20,from=4` | researches the technology of module 20 early, from quarter 4 on |
| `ban=22`, `only=26+25`, `bias.17=1.3` | never buys it, buys nothing else, values it 1.3 times |
| `spend=0.5` | from quarter 2 on (3 with Shuttles) uses this share of its cash and leaves the rest in savings until the next quarter (1) |
| `cargo=0.85` | with Shuttles: fills at most this share of its space on the flights of a quarter, rounded up to a ton (1) |
| `borrow=0`, `bank=0`, `labs=0`, `ads=1`, `hospital=1` | no loans, no savings account, no Science Labs for the research, advertises, uses Hospital modules |
| `pricing=fair`, `trend=0` | takes the fair charge, ignores the trend of the demand |
| `random=1` | buys a random useful module |
| `finds=1`, `finds=2` | all research looks for Enhancements, or for Breakthroughs (the better one) |
| `cash=100` | begins with so many mcr more |
| `forget=1` | is built again from the state each quarter, with three numbers and the count of its opening purchases kept (2 = with that count only) |
| `share=0.5` | at least this share of the modules is always in research |
| `ahead=1` | with Shuttles: loads the flights of so many coming quarters, 1 to 3 (3) |
| `goal=mission` | works towards the stations that win the mission, or those you list by class code and place: `goal=9+20@2.3` is a Dry Dock and an Ore Mine at the Moon. With it: `grow=6` quarters of growth first, `margin=1.25` times the levels it needs, `horizon`, `slack` |
| `stations=5`, `space=1`, `patience=1` | most stations, weight of cells against money, trust in future income |

In the table that `play` prints, `wins` is the share of games that the player won, `broke` how often
it ended without money, `goal` how often it reached the mission's goal, and `quarter` when (median).

The best known policy for each length is `GOOD` (`GOOD_SHUTTLES` with Shuttles) and `GOALS` at the
top of `balance.py`. If `search` finds a better one, put it there.

## When the game's rules change

```sh
python3 balance.py build && build/balance/eos-balance-sim verify
```

`verify` plays 99 games in the simulator and sends every move to the game's own `Controller`. After
each quarter both must have the same saved state. If it prints FAIL, the simulator (`Sim.cpp`) no
longer plays the port's rules and its results mean nothing until it is corrected.

After a change of the simulator that should change no result, `scenarios/same.txt` is the sharper
test: its games must give the same checksum as before. The file says how.

## Shuttles

With `shuttles=1` a module is loaded onto a flight a quarter or more before it is placed. The
simulated player plans its loads by playing ahead (`Strategist::loadShuttles`): it plays its next turn
on a copy of the game, where it can buy only what the flights of that quarter have room for, and loads
what that copy bought; then the turns two and three quarters ahead, while it has money left. A turn
begins with placing what has arrived. The places are found again then, because a saved game holds what
was loaded but not what for.

* A module that finds no place when it arrives is lost, as in the game. The Expert loses about 1 in 200,
  and 1 in 80 where freighters carry them on (Space Colony).
* In a Rebalanced game everybody has the whole room on the flights, so the seat does not matter. With
  `rebalanced=0` or `game.same_time=0` whoever loads first gets the room: measure one player against
  three in all four seats there.
* The goals take longer with Shuttles. With three `computer:skilled` and a player who does nothing, the
  median of the first quarter in which any of the three reaches the goal is 18 instead of 11 for Dry
  Dock, 30 instead of 17 for Lunar Base and 53 instead of 31 for Space Colony (60 games each). In Mars
  Rescue nobody reaches the goal in 16 quarters, so a Rebalanced game gives it 32 with Shuttles (on
  Normal).

In a Rebalanced game, the default, all computer players of the game obey the rule. With `rebalanced=0`
they all ignore it and build at once, as the original's do; the Expert, and whoever plays as it does, takes
the turn of the same game with `shuttles=0`. The simulated persons (`expert`, a policy) obey it in both.

## Files

* `balance.py`: the commands and all statistics.
* `Sim.*`: a game without a screen: New Game, Next Quarter, the computer players, the changes above.
* `../game/opponents/expert/`: the simulated player, which is the game's Expert computer player
  (namespace `eos::game::opponents::expert`); the tool has no copy of its own. `Strategist.*` asks
  the game's settlement what a module would earn or find and buys what adds most to the score at
  the end. `MissionGoals.cpp`: how it works towards advanced stations. `Layout.*`: how it packs
  modules on a station. `Board.*`: a player's moves. `Rules.*`: what it plans with that no
  state says (those of the changes above that it plans with).
* `Main.cpp`: the program `eos-balance-sim`. `play` reads scenarios from the standard input and
  prints one row per game and player, tab-separated (`G`, with a header); with `trace=1` also one
  per quarter (`Q`), the demand indices (`D`) and the progress towards a goal (`T`). `tables` prints
  the game's tables, `verify` is described above.
* `proposals/`: changes worth trying. `scenarios/`: games for `play`. `measure-all.sh`: every table
  of `FINDINGS.md`.
