# Balance review: where the work stands

For the next session. State of 2026-12-23: the review, the tool and the answers to the questions of
that day are finished. What the user decided was built as phases P14 and P15, and the finished game was
measured again. The user has answered the review at the end of P15, and the fifth computer level,
Advanced, was built after it. `FINDINGS.md` lists all of it at its top; its section 10 says what changed
with P14 and its section 11 what the finished game does. Sections 1-9 are older: their numbers for the
rules of P15 were made with the tool's own models, which are gone.

**P14 has built:** the delivery, building and shuttle rules for people; the "Rebalanced" option
(values, 16 quarters for Mars Rescue); the floor of the price spread; the Hospital count of Mars
Rescue; the limit of the technology scale at letter 255; the Expert's code in
`game/opponents/expert`; four computer levels, today called Novice, Average, Skilled and Expert, with
Average and Skilled working towards a mission's goal; Experts that plan their shuttle loads; computers
that obey the shuttle rule in a Rebalanced game; and this tool, which plays all of it.

**P15 has built**, as rules of the game with "Rebalanced" on (`BalanceRules`, `state/State.hpp`):
equal research goals; the harder technology scale and its end at Z 99; upkeep and prices that can
fall; ads added without overflow; all players move at the same time (ads and gifts at the end of the
quarter, everybody's own cargo space, probe numbers per player). Also the difficulty of the mission
and the display of the ore chain. With Shuttles, computers reach the goal of Mars Rescue too (they
plan to be ready 8 quarters before the end), Experts research longer, and Average and Skilled leave
some cargo space empty. The game and the tool share one set of rules: the tool has no model of them any
more; the `game.` keys switch them (`README.md`).

**After P15** came the level **Advanced** (the Expert's turn with 75 % of its money per quarter and,
with Shuttles, 95 % of its cargo space) and the names Novice, Average, Skilled, Advanced and Expert. Easy,
Normal and Hard now only mean the difficulty of the mission. Older plans use the old names: Easy was
Novice, Normal was Average, Hard was Skilled.

**Decided, not built yet:** the two boxes on New Game ("Rebalanced rules and modules" and the own price
spread) go away once the user has tried the new rules (`../PLAYTEST.md`). A start option such as
`eos-modern --original` then plays the original's rules for comparison. `FINDINGS.md` 11.6 says what
to change. Do not start this before the user says that the playtest is done. The other questions of the
review are answered too: those rules stay as they are (last table at the top of `FINDINGS.md`).
`scenarios/open.txt` holds single games behind 11.6.

**Next use of "all move at the same time": a network game.** Each player works on a copy of the state
at the start of the quarter and sends its commands, and the host plays them all and settles once. The
three things that section 9.1 named are settled in a Rebalanced game: everybody has the whole cargo
space, gifts arrive with the next quarter, and the flights are made once when a quarter begins. Probe
numbers are per player too, and `eos-q_same_time` checks that the order of the players changes nothing.
The network part itself is not designed.

## What was asked

1. Review the balance: module costs, support needs, use against size.
2. Tools that show whether a change of the values moves the balance the right way, without an AI.
3. Good strategies for computer players; game-breaking ones with plans to fix them.
4. The New Game checkbox for commodity prices: is the original "bug" a deliberate balance fix?
5. Would a modern random generator be better than the Apple II one?
6. Include the win conditions that need advanced stations.
7. Include the mission goals and hints of the manual (`eos.pdf` in `~/eos/earth-orbit-stations`,
   printed pages 11-13, PDF pages 12-14).
8. On 2026-12-23: moves at the same time, Breakthroughs against Enhancements, a harder technology
   scale, falling prices, 16-bit ad strengths, mission difficulty, what the game tells about the ore
   chain (`FINDINGS.md`, section 9).

## What there is

| File | What it is |
| --- | --- |
| `FINDINGS.md` | The results: "In short", what is decided, then the details. Read this first. |
| `README.md` | How to use the tool: commands, all keys for changes and players |
| `balance.py`, `*.cpp`, `*.hpp` | The tool. It plays the port's own rules (`eos-port-core`) without a screen. |
| `proposals/rules.txt` | A change that is not decided (`rule.rotate`). The module values and the floor are in the game (`state/Rebalanced.cpp`) |
| `scenarios/*.txt` | The games behind single numbers in `FINDINGS.md`; `same.txt` tests a cleanup of the simulator |
| `measure-all.sh` | Measures every table of `FINDINGS.md` again, 10 minutes |
| `../../../../docs/plans/2026-12-23-eos-p14-rebalanced-plan.md` | Phase P14: tasks, rules, and at its end the run state |

## To start again

```sh
cd decoded/eos/port/balance
python3 balance.py build && build/balance/eos-balance-sim verify   # must say PASS
python3 balance.py compare rebalanced=0                            # about 8 seconds
```

## Next steps, in this order

1. **P14** is done. Its plan's "Run state" section has the record.
2. **P15** (`docs/plans/2026-12-23-eos-p15-balance-rules-plan.md`) is done, and so is the review with
   the user.
3. **The user's playtest** (`../PLAYTEST.md`), and after it the start option in place of the two boxes.
4. **After each step:** `verify`, and `compare` with what is still a proposal.

## Good to know

* Only one person at the screen, or several over a network, matters. Hotseat with several people is
  no aim (decided on 2026-12-23).
* All tables start from New Game's defaults (own price spread). `--base growth=original` measures
  from the original rule instead.
* The best policies are `GOOD` and `GOALS` in `balance.py`; with `shuttles=1`, `GOOD_SHUTTLES`, which
  the commands use by themselves. For 40 quarters `SEARCH` (research=16) is no longer the best known
  policy: research=12 is. It was kept so that the tables compare.
* With `shuttles=1` the simulated person plays the same shuttle turn as the game's Expert
  (`Strategist::loadShuttles`) and reaches the goals of all four missions; Mars Rescue is out of reach
  in 16 quarters, so a Rebalanced game gives it 32 with Shuttles (on Normal), and the tool's persons
  play it so.
* When a result looks odd, suspect the simulated player before the game. It was the cause five
  times: it valued sales during its research phase, did not know the end of the technology scale,
  hoarded money it could not use, bought the colony's modules 40 quarters too early, and, rebuilt
  from a saved state, built stations a second time. `trace=1` in a scenario shows every quarter.
* After a change of the simulated player, all tables in `FINDINGS.md` need new numbers:
  `./measure-all.sh OUT_DIR`, then `diff -r` against a run from before.
* Among equal players the seat decides where not all move at the same time (`game.same_time=0`),
  unless `rule.rotate=1` is set.

## Open questions

* What the original does with a debt that outgrows its 32 bits was not looked up.
* Not tested: a Life Sciences Cargoliner that hops between Jupiter's moons, advanced cargo modules
  as life support, people who trade technology levels, scrapping modules (6.6), a limit on the
  levels a technology gains per quarter (6.4).
