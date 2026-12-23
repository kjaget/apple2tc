# P15: the balance rules behind "Rebalanced", mission difficulty, the ore chain on screen

Status (2026-12-23): written from the user's decisions of 2026-12-23 and the measurements in `decoded/eos/port/balance/FINDINGS.md`
section 9. P14 is closed (code 08d5e2d, documents 8c04bf2), and this plan was corrected to what it left. The user agreed on 2026-12-23
that the phase starts without another question. It ends with a review of the open decisions with the user (section 6, T12).

The balance review found that ads and moves favour the last seat, that Breakthroughs always beat Enhancements, that the technology scale
has no end, that costs only rise, and that ad strengths overflow. This phase changes these rules behind the "Rebalanced" check box, so
that an unticked game still plays the original. It adds a difficulty for the mission to New Game, and shows how the ore chain of Space
Colony works.

**This plan is for the coordinator and for review. Subagents do not read it.** The coordinator gives each subagent section 2, its own task
section and the format sections its **Reads:** line names.

## 0. What shapes this phase

* **The rules are measured.** The balance tool has a working model of each one (`rule.*` keys, off by default; `balance/Sim.cpp`,
  `game/opponents/expert/Rules.cpp` and `Board.cpp`), and FINDINGS 9.1-9.7 has the numbers. A task builds the rule in the game and shows
  that the game gives the numbers of the model.
* **The levels keep their steps.** Measured on 2026-12-23 with all rules together, on the values of P14: section 3.9. T9 must find these
  numbers again.
* **"Hard" as first proposed changes Mars Rescue only** (14 quarters). So the difficulty was measured with less starting money too. Three
  quarters of it cost a person about as much as one level of the computers; half of it leaves a good player 10 % of the short games
  (section 3.6).
* **What players share during a quarter** (read in the code): the ad strengths, the cargo space of the flights, the random draws at the
  first look at the Shuttles page, gifts, and the 256 probe records. Everything else belongs to one player: site claims, station slots and
  permits are separate, the settlement goes through stations by record number and favours no seat (FINDINGS 9.1), and the original's
  computers never look at another player.
* **The class texts are on the original's disk**, not only in the manual: 18 descriptions and 18 requirements, and the texts of the 15
  activities the port shows as "--" (section 3.8). FINDINGS 9.7 named the manual's appendices; the disk is the better source.
* **The box is ticked by default.** 17 checks start their game through the New Game form and so play with the option on: `ui_*` except
  `ui_harness`, and `q_session`, `q_winner`. A rule can change what they see; the other checks and the replay play without it.
* **Replay.** `13 cases, 212 pairs, 210 match, 55 known, 0 skip, 0 mismatch` stays unchanged through the whole phase.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline after P14: names, checks, checksums, the numbers of the tool's models | haiku | P14 closed | 1, alone |
| T1 | One set of rules in the state, the check box, switches for the tool | sonnet | T0 | 1 |
| T2 | The ore chain on screen, class and activity texts | sonnet | T0 | 1 |
| T2b | A Space Colony that waits says so; added after wave 2 (Q1) | sonnet | T2 | 3, when a place is free |
| T3 | Research: equal goals, harder levels, an end at Z 99 | sonnet | T1 | 2 |
| T4 | Costs that also fall, with news | sonnet | T1 | 2 |
| T5 | Ads: added up at the end of the quarter, in 16 bits | sonnet | T1 | 2 |
| T6 | Cargo space of each player's own, flights made at the start of the quarter | sonnet | T5 | 3 |
| T7 | Gifts that arrive next quarter, probe numbers, the check that no seat matters | sonnet | T5 | 3 |
| T8 | Difficulty of the mission on New Game, Mars Rescue with Shuttles | sonnet | T1 | 3 |
| T8b | Computers are ready in time in Mars Rescue with Shuttles; added after wave 3 (Q2) | sonnet | T6, T8 | 4 |
| T6b | How long Experts research with Shuttles; added after wave 4 | sonnet | T6, T9 | 4 |
| T6c | Normal and Hard leave cargo space empty, for steps between the levels with Shuttles; added after wave 4 | sonnet | T6b, T8b | 4 |
| T9 | One set of rules for the game, its computers and the tool | sonnet | T3-T8 | 4 |
| T10 | The finished game measured: levels, seats, difficulty, variety | sonnet | T9, T6c | 5 |
| T11 | Close: README, PLAYTEST, KB rows, exit counts | haiku | T10 | 6 |
| T12 | The open decisions measured, for the review with the user | sonnet | T10 | 6 |

Why these models. T0 and T11 run fixed commands and make listed edits: haiku. The formats fix every rule, number and text, so the others
need judgement only about code and about which old check a rule touches: sonnet. Nothing is open-ended, so there is no opus task.

For the coordinator:

* **Ready before T0** (the main session, 2026-12-23): `$WORK` = `/home/ubuntu/eos/p15-work` with
  `ram.sh launch.sh merge.sh keep-both.sh suite.sh gate.sh` and `facts/common.md`. `suite.sh` uses P14's clean worktree
  `/home/ubuntu/eos/p14-wt/suite`, which is already built. Write what a task needs from an earlier one into `facts/t<n>.extra.md`, then
  `launch.sh <n>..`. Every name of sections 3 and 4 was compared with the code of 8c04bf2 (`t0/names.py`): what is missing there is what
  this phase adds.
* **Memory.** Parallel worktrees have crashed this machine three times; the Windows host's free RAM is the real limit. At most 3 subagents
  at once. T0 runs alone. Before each batch and each suite run `$WORK/ram.sh`; under 30 (GB), remove finished worktrees, wait and measure
  again; if it stays below, do not start: ask the user. The suite runs alone.
* **The balance gate.** After each merged wave build the tool in the main tree, run `verify`, and run lines a-h of
  `$PORT/balance/scenarios/same.txt` one at a time with every rule of this phase switched off: add to each line ` set=game.equal_goals:0
  set=game.level_growth:0 set=game.last_level:0 set=game.fall_chance:0 set=game.wide_ad_sum:0 set=game.same_time:0` (from T1 on; before,
  the lines as they are). Each checksum must equal T0's: a rule that is off changes nothing. A difference is a stop. Line g uses
  `rule.level_cap`, which T9 removes: from then on compare lines a-f and h.
* **Answers of the user** that come while the phase runs reach you as a message of the main session.
* Files shared inside a wave, different functions or lines: T1, T2 `port-gaps.md`; T3, T4, T5 `state/Rebalanced.cpp` (each switches its
  own fields on), `model/RecordTypes.hpp`, `state/serialization.cpp`, `frontend/screens/NewGameSetup.cpp` (one tooltip line each),
  `checks/q_save_roundtrip.cpp`, `port-gaps.md`; T6, T7, T8 `state/State.hpp`, `state/serialization.cpp`, `game/Quarter.cpp`,
  `game/Setup.cpp`, `checks/q_save_roundtrip.cpp`, `port-gaps.md`; T6, T8 also `game/opponents/Opponents.cpp`,
  `game/opponents/expert/Strategist.cpp`, `checks/q_expert_player.cpp`; T8b, T9
  `game/opponents/expert/Strategist.cpp` (T8b only `expertPolicy`). Keep both sides of a conflict there; any other is a stop. T2b
  shares no file with T6, T7 and T8. After wave 3 the end of `Game::nextQuarter` must have the order of section 3.4.
* **Waves 5 and 6.** Wave 5 changes only documents, so the suite runs once for both, after wave 6. T11 and T12 share no file.
* **The review.** The table T12 writes goes to the main session with your last report, and from there to the user. Build nothing of it.
* **Measuring.** Split a measurement into runs of one or two minutes, except where a table needs more games; one simulator at a time.
* If a result differs from section 3.9 by more than its margin, do not tune a value: write the numbers into Run state as a question.
* The user may play the game while the phase runs. Commits of another session are legitimate and never rewritten.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use `git add -A`, `git add .` or `git commit -a`. Run
   `git status --short` before committing.
2. Change files only under `decoded/eos/port/` and `decoded/eos/kb/notes/`; T2 also `decoded/eos/kb/game-texts.tsv`. Do not change
   `tools/`, `tests/`, `lib/` or `include/`. If a general tool lacks something you need, stop and report.
3. The port stays standalone: no file under `$PORT` may use a path outside `$PORT` at build or check time. KB references in comments are
   text and allowed. Port code is C++17, `.clang-format` (run `git clang-format` on your staged files only), no `assert(`: checks use
   `EOS_REQUIRE`.
4. Layers: `model/`, `state/` and `game/` include nothing of `frontend/`, `app/`, `balance/`, ImGui or SDL and do no file I/O; `app/`
   includes nothing of `frontend/` or ImGui; only `frontend/host/` includes SDL. `frontend/` holds no game rule. `balance/` may use
   everything in `game/`.
5. Python is 3.10 standard library. A script that writes a file writes the same bytes when run twice.
6. Every EOS fact you write in code, a KB row or a note has evidence (a command, a run with its command line, a KB note and section, or
   `file:line`) and a confidence (`observed`, `static`, `inferred`, `hypothesis`). A rule this phase adds on purpose is a "deliberate
   difference (user decision, 2026-12-23)" in `$KB/notes/port-gaps.md`, in the wording of the rows there. With "Rebalanced" off the game
   plays the original.
7. Every check your task names must pass after your change. Checks that start through the New Game form (`ui_*`, `q_session`, `q_winner`)
   play with "Rebalanced" on: when one tests a rule of the original that your rule replaces, start its game with the option off and keep
   the case. Never delete or weaken an assertion. An expected value may change only in the checks your task names and for the reason it
   gives; give one line of reason per changed value. Rewriting a check to call a renamed function is not a changed value.
8. Read only the files and sections in your **Reads:** line, the files you edit, and what `grep` shows of the uses of a name you change.
   Never read `docs/plans/`.
9. Memory: every cmake, ninja, compiler, check and simulator command runs inside
   `systemd-run --user --scope -q -p MemoryMax=8G -p MemorySwapMax=0 <command>`, one at a time. Configure once with
   `cmake -G Ninja -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug -DEOS_BUILD_APP=OFF`, then `ninja -j6 -C cmake-build-debug <targets>`
   with explicit targets only (`ninja -C cmake-build-debug -t targets all | grep -o '^eos-[^:]*'`). Never bare `ninja`. Only when your
   task says to build the application: `cmake -G Ninja -B cmake-build-app -DCMAKE_BUILD_TYPE=Debug
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src` (read-only there), then
   `ninja -j6 -C cmake-build-app eos-modern`. The balance tool: `python3 $PORT/balance/balance.py build` (Release, into
   `$PORT/balance/build`). A command that dies with no output has hit the cap: report it, never raise the cap.
10. Run only the checks your task names: `$PORT/checks/run-checks.sh cmake-build-debug <names>`, the simulator's `verify` and lines of
    `same.txt` where your task says so, and `git diff --check`. Never run `tests/run-tests.sh`. Do not launch subagents. A check that
    plays whole games plays them side by side with `checks/Parallel.hpp` and takes a few seconds.
11. Port model, not memory image: records use named, typed fields; never add an offset constant into an opaque byte array. Saves may
    change freely: no version bump, no migration.
12. Stop and report instead of improvising when: evidence is missing or conflicts; a choice is not fixed by your task or a format section;
    you need to edit a file your task does not cover; a named check fails for a reason outside your change; a measured result is not what
    your task expects.
13. Paths: `$ROOT` = your worktree root; `$PORT=$ROOT/decoded/eos/port`; `$KB=$ROOT/decoded/eos/kb`; `$WORK=/home/ubuntu/eos/p15-work`
    (scratch, never committed; use `$WORK/t<n>/`). In your report give the check result lines, the counts asked for, each changed expected
    value, and a line for the playtest list (`$PORT/PLAYTEST.md`) describing what a person should see.

## 3. Formats

### 3.1 The rules in the state

`struct BalanceRules` in `$PORT/state/State.hpp`, member `rules` of `PlayMetadata`:

| Field | Type and unit | Original | Rebalanced | Built by |
| --- | --- | --- | --- | --- |
| `equalGoals` | bool | false | true | T3 |
| `levelGrowth` | u8, percent per letter from D on | 0 | 10 | T3 |
| `lastLevel` | u16, 0 = no end | 0 | 2599 (Z 99) | T3 |
| `fallChance` | u8, percent per quarter | 0 | 5 | T4 |
| `leastCost` | u8, percent of the value at New Game | 0 | 50 | T4 |
| `wideAdSum` | bool | false | true | T5 |
| `sameTime` | bool | false | true | T5, T6, T7 |

* The fields are not saved. `applyRebalanced` (`state/Rebalanced.cpp`) sets them, at New Game and in `read_state`, which calls it after
  `play` is read. T1 leaves every field at the original's value; the task that builds a rule sets its fields there.
* The rules of this phase read the fields, never `play.rebalanced`: a field is what a rule needs, the option is only one way to set it.
* `expert::Rules` holds only what no state says (T9): the factors and caps of the tool's trials, `levelFree`, and `seesOthers` (a simulated
  person without `sameTime` sees the others' moves of the quarter; the game's computers never do). The strategist reads the rules of this
  phase from `play.rules`. From T1 to T8 `expert::rulesOf(state)` translated the fields, and the tool had models of these rules of its own.
* The tool's keys `game.equal_goals`, `game.level_growth`, `game.last_level`, `game.fall_chance`, `game.least_cost`, `game.wide_ad_sum`,
  `game.same_time` set a field after `applyRebalanced` and before the first settlement. The keys of its old models (`rule.fair_goals`,
  `rule.level_cap`, ...) are refused with the name of the `game.` key. `rule.level_free` changes only what the simulated person plans with:
  the game's settlement begins at D 00, and a trial with another start would need a field in the game.
* Check box on New Game: "Rebalanced rules and modules". Its tooltip has one line for each part that is built, in this order: "New values
  for 19 modules." / "Enhancements find as much as Breakthroughs." / "Technology levels get harder from D on and end at Z 99." / "Upkeep
  and prices can fall as well as rise." / "All players move at the same time: ads and gifts take effect at the end of the quarter, and
  everybody has the whole cargo space." / "Mars Rescue lasts 16 quarters, with Shuttles 32." (its second half from T8 on)

### 3.2 Research

* **Equal goals** (`settlement/ResearchRolls.cpp`, with `equalGoals`): a module whose goal byte is not 2 has four chances. Each makes up
  to `tries` + 1 rolls `rand(100) < 20`; the first success finds one Enhancement and ends that chance (`tries` as today). Then one roll
  `rand(100) < 2` finds one Breakthrough. A module with goal 2 draws as today. Means per module and quarter for 0, 1, 2 and 3 tries: 0.8,
  1.44, 1.952, 2.3616 Enhancements and 0.02 Breakthroughs; that is 4.4, 7.6, 10.2, 12.2 points, against 4.4, 7.5, 10.0, 12.0 with goal 2.
* **Harder levels** (`settlement/TechnologyLevels.cpp`): `levelCost(rules, level)`, declared in `Settlement.hpp`, gives the cost of the
  step up from `level` in thousandths of a point: 1000 below level 300 (A 00 to C 99); from D on the letter before times (100 +
  `levelGrowth`) / 100 in integers: D 1100, E 1210, F 1331, G 1464, H 1610, ... Z 8936. All 2,599 steps from A 00 to Z 99 cost 9,027,964
  together.
* P = ceil(points / linked), as today. `Technology::level_part[p]` (u32, saved) gains 1000 · P; as long as it holds the cost of the next
  step, that is paid and the level rises by one. At `lastLevel` the part is set to 0, and what is found there later is lost. `lastLevel` 0
  means no end; then letter 255, progress 99 stays the limit (P14). With `levelGrowth` 0 and `lastLevel` 0 the step runs as today.
* A technology gift that raises a level sets the receiver's part to 0. Nothing else changes levels.
* **On screen**, Research page, detail of the activity, with the rule on: from D on "Each level takes 1.21 times the research of a level
  below D." (the cost / 1000, two decimals); at the last level "This is the highest level. More research brings nothing." Tooltips of the
  two goal buttons with `equalGoals`: "Four chances per module and quarter for 5 points each. Science Labs raise them." and "One chance
  per module and quarter for 20 points. Science Labs raise it."

### 3.3 Costs

`settlement/PriceRises.cpp`, for the upkeep of each type and then its price, one draw r = `rand(100)` as today:

* r < 5: it rises, as today. r ≥ 100 − `fallChance`: it falls, upkeep to cost · 10000 / (12000 + `rand(1000)`), price to cost · 10000 /
  (11000 + `rand(1000)`), in 64 bits, rounded down, and never below `leastCost` % of its value at New Game. When the result is not below
  the cost now, nothing changes and there is no news. With `fallChance` 0 the draws are today's.
* The settlement that New Game runs counts too: a cost can fall there, as it can rise there today, and its first value is the one before
  that settlement (added on 2026-12-23).
* `ModuleDefinition::first_operating_cost` and `first_purchase_price` hold the values at New Game. `game_state_from_record` and the end of
  `applyRebalanced` set them; they are not saved, because a load runs both before it reads the saved costs.
* **News**: types 5 (upkeep) and 6 (price) as today, with the sentence number c = 4 + `rand(4)` for a fall. The original has only rises
  (list 6, items 84-91), so these are port texts in `queries/News.cpp`, each followed as today by the module's name, " module to " and the
  cost:
  type 5: "EOS Central lowered the operating cost for the ", "better logistics have lowered the operating cost for the ", "lower supply
  charges brought down the operating cost for the ", "simpler maintenance reduced the cost of the ";
  type 6: "EOS Central announced a price cut for the ", "TMasters Inc, builders of station modules, lowered the price for the ", "lower
  raw material costs from Clipper Mill Alloys reduced the price for the ", "Hopkins Construction announced a price cut for the ".

### 3.4 Moves at the same time: the principle, and ads

With `sameTime`, what a player can do in a quarter, what it costs and what it brings do not depend on what the others do in that quarter,
except through the settlement. Then the order of the moves cannot matter, and a game over the network can later work this way: each player
plays on a private copy of the state, the host plays all commands and settles once.

* **Order at Next Quarter**: computers 0-3, ads, settlement, `quarterEndTopic`, gifts, flights. New Game makes the flights after its
  settlement and before the habits of the computers are drawn, so that they do not depend on the computers' levels.
* **Ads.** `Game::advertise` takes the money and notes the points in `Technology::ads_bought[player]` (u16, saved). The strengths do not
  move until `settleAds` runs, before settlement step 1: for every technology and player p, strength = strength + points of p − points of
  all others, held between 0 and `kAdByteCap` (200, which no strength exceeds); then the notes are cleared. Without the rule an ad works
  at once, as in the original.
* **The sum** (`settlement/UsePercent.cpp`): with `wideAdSum` the strengths of a type's technologies are added in an `unsigned`, not in
  one byte.
* The Commerce page, pane Advertising, with the rule on: "Ordered this quarter: 3" (points for the chosen activity) and "Ads take effect
  when the quarter ends."
* `Board::advertise` (the strategist's hand) does the same as the command: with the state's rule on it notes the points in the state and
  records the `Advertise` command. The strategist's own ledger `Board::ads_` and `Board::settleAds` serve only the tool's
  `rule.together=1`, which records nothing.

### 3.5 Moves at the same time: cargo, flights, gifts, probes

With `sameTime`:

* **Cargo.** Every player has the whole cargo space of a flight, less what an outside user took. `VehicleState::loads` is a list of
  {player, module}, saved, kept sorted by player (a player's own loads in the order made); the slot bytes `cargo` and `cargo_owner` keep
  the outside users only. Free tons for p = slots free of outside users − tons of p's loads. One function counts them, for the four places
  that count today: `load_mission`, `queries/Shuttles.cpp`, `tightestFlight` in `game/opponents/Opponents.cpp`, `Board::freeTonsOf` in
  `game/opponents/expert/Board.cpp`. What arrives is read in `settlement/Deliveries.cpp` and in its copy `Board::unloadShuttles`. The
  Shuttles page shows a player only what that player loaded and may still load.
* **Flights** are made once when a quarter begins (`scheduleShuttleFlights` at the end of New Game and of Next Quarter, with Shuttles on).
  Without the rule each person's first look in a quarter makes flights, and each computer's too; with it no look makes flights or draws
  random numbers, and the command `OpenShuttles` only marks the look. Three places make them today: `Game::openShuttles`
  (`game/commands/Activities.cpp`), `loadPlan` in `Opponents.cpp`, `Board::openShuttles`. A player then has the cargo space of one look,
  as a person alone has today.
* **Gifts.** `tradeCash`, `tradeModule` and `tradeTechnology` take the gift at once and note it in `GameState::gifts` (saved, sorted by
  giver). They arrive after the settlement and before the flights: cash is added and held at its largest value; a module joins the ready
  stock of the new quarter; a technology raises the receiver's level to the giver's at the time of the gift, if it is still lower. The
  gift part of the Balance Sheet says "A gift arrives at the start of next quarter."
* **Probes.** The original shares 256 records and never frees one. With the rule each player has a range of 256 numbers, 256 · p + n, and
  takes the lowest free n; the list is kept sorted by number, and the Probes page shows n + 1. (There are 126 bodies.)
* **The check** `checks/q_same_time.cpp`: for several seeds, four people play three quarters. Each makes about 30 random commands on a
  private copy of the state (all kinds: stations, modules, uses, charges, goals, ads, bank, gifts, probes, loads); then the accepted ones
  are played on the common state, once in the order of players 0-3 and once 3-0, then Next Quarter. Every command must be accepted, and
  both orders must give the same state (stations compared by id). Commands name a station by its index in the list, which differs between
  copies: the check translates it through the station's id. The same for computers of every level, called in both orders, each with its
  own random source.

Two people at one screen still see each other's stations during the quarter. That is not part of this phase.

### 3.6 Difficulty of the mission

`enum class MissionDifficulty { kEasy, kNormal, kHard }`; `SetupGame.difficulty` and `PlayMetadata.difficulty` (saved), default `kNormal`.
It does not depend on "Rebalanced" or on the levels of the computers, and changes two things:

| | Easy | Normal | Hard |
| --- | --- | --- | --- |
| Money of a person at the start, missions 0, 1, 2, 4, 5, 6 | 400.0 | 200.0, the mission's | 150.0 |
| Money of a person at the start, mission 3 (Mars Rescue) | 2000.0 | 1000.0, the mission's | 1000.0 |
| Time limit of mission 3, quarters | 18 | 16 with Rebalanced, else 14 | 14 |
| The same with Rebalanced and Shuttles | 36 | 32 | 28 |

With Shuttles the goal of mission 3 takes nearly twice as long, because the flights of a quarter carry only 8 to 16 tons in the first two
years; in 16 quarters nobody reached it (user decision, 2026-12-23: the last row). Computers work towards it there too, and
`computersSeekGoal` loses its exception. The last modules wait for the flights, so a plan that ends in the last quarter often misses it:
there the strategist plans to be ready 8 quarters before the end (T8b). With the code of wave 4 one of three equal computers then reaches
the goal in 95, 95 and 92 % of 240 games of 32 quarters (Normal, Hard, Expert), in 58, 50 and 48 % of 720 games of 28 and in 98 to 99 % of
240 games of 36; without this margin in 90, 88 and 83 % of 32 and in 25, 28 and 21 % of 28. The trial before the decision had 98 to 100 %
and 80, 72 and 68 % and was too good for two reasons: its mission record still said 16 quarters, so every computer believed it was late and
hurried, and each computer's look added flights that all could use.

A computer always starts with the mission's money. `setupGame` sets the money before the first settlement, which leaves it alone: in
quarter 1 a person has exactly the amount of the table. The time limit comes from one function of the mission, the difficulty, Rebalanced
and Shuttles: `setupGame` and `read_state` set it after `applyRebalanced`, the briefing and the line on New Game read it.

* **New Game**: below the list of missions a row "Difficulty" with the buttons Easy, Normal and Hard, and one line from a query: "People
  start with 150.0, computers with 200.0." or "Everybody starts with 200.0."; for mission 3 also "The mission lasts 14 quarters."
  `Restart mission` keeps the difficulty. The briefing names the real end date.
* **Computers and the shuttles**, New Game, below the slots, where the note on the mission's goal stands (user decision, 2026-12-23): with
  a computer in a slot, Shuttles ticked and Rebalanced unticked, "Computers ignore the shuttles and build at once, as in the original."
  The text "With Shuttles on, computers do not work towards this mission's goal." goes, because no game is left for it.
* **Standings**, part Mission: "Difficulty: Hard".
* The tool: scenario key `difficulty=easy|normal|hard`, for the simulated persons.

Measured with all rules of this phase, wins of a person against three computers, %, a good player / one with random modules (2026-12-23;
240, 140, 120 and, for Space Colony, 60 games):

| Money at the start | 8 quarters | 16 quarters | Dry Dock | Lunar Base | Space Colony | Mars Rescue, 16 q. |
| --- | --- | --- | --- | --- | --- | --- |
| three quarters, against Normal | 61 / 18 | 86 / 21 | 80 / 52 | 92 / 48 | 88 / 52 | 32 / 14 |
| the mission's, against Normal | 92 / 39 | 96 / 46 | 94 / 75 | 96 / 71 | 82 / 77 | 62 / 20 |
| twice, against Normal | 100 / 95 | - | 100 / 98 | 96 / 97 | 82 / 88 | 92 / 80 |
| three quarters, against Hard | 40 / 6 | 69 / 12 | 39 / 18 | 53 / 15 | 60 / 18 | 27 / 9 |
| the mission's, against Hard | 80 / 15 | 91 / 29 | 82 / 42 | 90 / 40 | 83 / 43 | 62 / 18 |

Half of the money leaves 10 / 1 % in 8 quarters and 11 / 8 % in Dry Dock against Normal: too little for a level.

### 3.7 The ore chain on screen

Always on; it shows what the game does and changes no rule. The rule is `settlement/ColonySupply.cpp`: for each player and planet (the
body is not tested), complete stations only, each Ore Mine (class $14) digs 1 unit per quarter, each Catcher ($0B) passes on 1, each
Materials Plant ($0C) up to 4, each Fabrication Plant ($0D) up to 4. All of it goes to the player's first incomplete Space Colony ($0E)
there, in slot order; without one it is lost. A colony needs 40 units and 100 modules and collects ore from the day it is founded.

* **Query** `oreChain(game, player, planet)` in `game/queries/Advanced.{hpp,cpp}`: the number of complete stations of the four classes,
  what each class can pass on per quarter, `perQuarter` = the least of the four, `bottleneck` = the classes with that least amount (none
  when all four are equal), and for the colony its ore, the 40, and the quarters left (rounded up; none when `perQuarter` is 0 or there is
  no colony).
* **Station panel** (`frontend/screens/StationPanel.cpp`, `drawProgress`, today "Ore: n"):
  * Ore Mine "Digs 1 unit of ore per quarter.", Catcher "Catches 1 unit per quarter.", the two plants "Works up to 4 units per quarter.",
    then "Last quarter: n".
  * Space Colony, not complete: "Ore 12 of 40. It collects ore while it is being built."
  * Space Colony with its 40 units but not all modules: "Ore 40 of 40. It still needs modules." The state counts on, the panel does not.
  * Space Colony that is not the player's first unfinished one at the planet: "Ore 0 of 40. Another Space Colony here gets all the ore
    until it is complete."
  * These two leave out the line "The colony ..." of the next point.
  * All five: "Ore chain at Earth: 2 Ore Mines (2), 1 Catcher (1), 1 Materials Plant (4), 1 Fabrication Plant (4)", then "The colony gets
    1 unit per quarter; 28 more quarters to 40." or "No Space Colony is being built here: the ore is lost.", then "Held up by: Catcher".
* **Check** `checks/q_ore_chain.cpp`: 200 random fleets of the five classes on two planets, complete and not; `perQuarter` equals what one
  run of the settlement step `kColonySupply` adds to the colony, and the quarters left are those until it holds 40.

### 3.8 Class and activity texts

Op 70 (EOS Library) on `/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`, track $17 (offset 0x17000), loaded at `$E000`. The text list starts at
`$E100`, bit 7 off, items separated by `*`, 58 items (0-57). Found on 2026-12-23 in the code (static):

* `$EF44-$EF53`: `LDA $08; STA $EF6E; ADC #$10; STA $EF80; ADC #$15; STA $EF93`. So with n the number of the entry, item n is the activity
  text, item 16 + n the description of class n, item 37 + n its requirements. `$EFC3-$EFEC`: Next and Previous skip 16 to 18 and wrap
  after 20.
* The numbers n of the classes: 0 Free Form (class byte 0), 1 the basic modular class ($20), 2-6 the classes $21, $22, $24, $28, $30, 7-15
  the class bytes $07-$0F, 19 the Fuel Depot ($13), 20 the Ore Mine ($14). Items 32-34 and 53-55 are blank.
* Rows for `$KB/game-texts.tsv`: `library-class:<n>` line 0 (description) and line 1 (requirements) for the 18 classes,
  `library-activity:<n>` for n 0-15, confidence `static`. Today it has class 0 and activity 0 only. Leading blanks of an item go. Then
  `$KB/port-data/embed_data.py` makes `$PORT/data/generated/`, and `check-embed.sh` shows that it is unchanged after a second run.
* `strings.tsv` reads the first item as a string with a length byte ($74): it is the "t" of "the generation". Correct the evidence of row
  `library-activity:0`, not `strings.tsv` (generated).
* Encyclopedia: the Class page shows both texts instead of "--". The Activity page shows the text as a sentence: "Pharmaceutics activities
  involve the development and production of new pharmaceutic products in space.", with the activity's own name.

### 3.9 Numbers to meet

Wins of a person against three computers of one level, %: a good player / the same without loans / one with random useful modules;
Shuttles off. Measured on 2026-12-23 with the tool's models of all rules and Experts that know them: the mean of `balance.py --seed 1` to
`--seed 4` `levels`, together 960, 560 and 160 games for 8, 16 and 40 quarters, 480 for the missions with a goal, 240 for Space Colony.
Allow 8 points, for Space Colony 12, for the mean of the same four seeds; one seed alone was up to 14 points off. One seed takes about 80
s. `python3 /home/ubuntu/eos/p15-work/levels_table.py FILE...` makes this table from the four outputs and marks what is outside. The code
of wave 2, where the game has the rules of T3 to T5 itself, gives the same within 8 points. Without the rules of this phase the game of
P14 gives 96, 93 and 22 % for the good player in 16 quarters against Normal, Hard and Expert.

| | Easy | Normal | Hard | Expert |
| --- | --- | --- | --- | --- |
| 8 quarters | 96 / 76 / 55 | 93 / 66 / 46 | 80 / 44 / 18 | 37 / 4 / 2 |
| 16 quarters | 100 / 95 / 76 | 98 / 84 / 50 | 92 / 71 / 27 | 14 / 2 / 1 |
| 40 quarters | 100 / 100 / 98 | 100 / 99 / 91 | 99 / 98 / 86 | 15 / 2 / 1 |
| Dry Dock | 99 / 96 / 98 | 93 / 87 / 73 | 77 / 53 / 37 | 42 / 19 / 10 |
| Mars Rescue, 16 quarters | 76 / 76 / 43 | 59 / 59 / 25 | 57 / 52 / 23 | 14 / 14 / 8 |
| Lunar Base | 98 / 98 / 97 | 91 / 89 / 72 | 82 / 60 / 40 | 34 / 10 / 9 |
| Space Colony | 93 / 94 / 96 | 86 / 86 / 72 | 82 / 58 / 38 | 22 / 6 / 4 |

The same with Shuttles on, in the missions with a goal, once T6c is built (`balance.py --base shuttles=1 levels`, the same four seeds and
margins, measured with the tool of T6c's trial):

| | Easy | Normal | Hard | Expert |
| --- | --- | --- | --- | --- |
| Dry Dock | 100 / 98 / 100 | 92 / 80 / 87 | 70 / 43 / 54 | 36 / 21 / 32 |
| Mars Rescue, 32 quarters | 72 / 75 / 76 | 63 / 60 / 50 | 35 / 42 / 24 | 24 / 29 / 16 |
| Lunar Base | 96 / 92 / 95 | 84 / 68 / 75 | 55 / 31 / 42 | 24 / 17 / 22 |
| Space Colony | 96 / 98 / 98 | 92 / 85 / 94 | 58 / 44 / 45 | 34 / 22 / 20 |

A good player's score after 8 / 16 / 24 quarters: 222 / 3,079 / 6,228 (± 5 %; 222 is an estimate, 212 · 1.046, since costs can also fall
in the settlement of New Game: if T10 measures something outside, it looks for the cause and does not move the number); module types in
use 6.3 / 10.4 / 10.9 (± 0.5; FINDINGS 9.9). Four equal good players who all advertise: each wins 25 % (± 5) in 16 quarters.

## 4. Tasks

### T0 (haiku): baseline

**Reads:** `$PORT/README.md` (the checks); `$PORT/balance/README.md` (commands); section 3.4; section 3.9.

1. In the main tree build `eos-balance-sim` (`python3 $PORT/balance/balance.py build`, in an 8G scope) and run
   `$WORK/gate.sh t0 /home/ubuntu/eos/apple2tc asis`: `verify` and lines a-h of `$PORT/balance/scenarios/same.txt`. They must equal
   `/home/ubuntu/eos/p14-work/wave6-gate.txt`; the code has not changed since. The 8 checks passed on this code at the end of P14: take
   their lines from `/home/ubuntu/eos/p14-wt/suite/cmake-build-debug/eos-check-logs/`.
2. Line i, for T5: `name=i mission=2 games=60 quarters=16 ads=1 set=rule.together:1 set=rule.ad_sum:65535` with
   `p0=research=4,plan=0/8,ads=1`, and the same for p1, p2 and p3. Its checksum, and those of lines a-h with the same two `set=` words
   added.
3. The tool's models: `python3 balance.py compare @proposals/questions.txt rule.together=1`,
   `python3 balance.py levels @proposals/questions.txt rule.together=1`, and `play @scenarios/questions.txt`, each into a file of its own.
   Copy the simulator to `$WORK/t0/eos-balance-sim-p14`.
4. `$WORK/t0/baseline.md`: the 8 check lines, the replay line, the `verify` line, all checksums, the `levels` table beside section 3.9,
   and the number of lines of `*.cpp` and `*.hpp` in `game model state app frontend` and in `balance`.

**Checks:** all 8 pass; replay `13 cases, 212 pairs, 210 match, 55 known, 0 skip, 0 mismatch`; the numbers are within the margins of 3.9,
else stop. **Commit:** none.

### T1 (sonnet): one set of rules

**Reads:** section 3.1; `$PORT/state/{State.hpp,Rebalanced.hpp,Rebalanced.cpp,serialization.cpp}`;
`$PORT/game/opponents/expert/Rules.{hpp,cpp}` and, with `grep`, every place that makes an `expert::Rules`;
`$PORT/balance/{Sim.hpp,Sim.cpp,Main.cpp,README.md}`; `$PORT/frontend/screens/NewGameSetup.cpp`;
`$PORT/checks/{q_setup,q_save_roundtrip,ui_setup}.cpp`.

1. `BalanceRules` with every field at the original's value, also in a Rebalanced game: this task changes no rule.
2. `expert::rulesOf(state)`; the computers of the game that play as the strategist use it, and the tool starts from it.
3. The seven `game.` keys of the tool, and the condition under which its own models run. README: the keys, in the table of changes.
4. The check box's new label and its tooltip with the lines that are true today (the modules and Mars Rescue).
5. Checks: `q_setup` and `q_save_roundtrip` compare the fields after New Game and after a load, with the option on and off, against one
   table of expected values that T3-T7 extend; `ui_setup` clicks the new label (changed value, reason: the label).

**Checks:** all 8 names; `verify`; lines a-i of T0 give the same checksums (with the tool's rules as T0 set them). **Files:** those of the
Reads line.
**Commit:** `eos port: the rules of "Rebalanced" as fields of the state (P15 T1)`.

### T2 (sonnet): the ore chain on screen, library texts

**Reads:** section 3.7; section 3.8; `$PORT/game/settlement/ColonySupply.cpp`; `$PORT/game/queries/{Advanced,Stations,Texts}.{hpp,cpp}`;
`$PORT/frontend/screens/StationPanel.cpp` (`drawProgress`) and `Encyclopedia.cpp`;
`$PORT/checks/{q_stations,ui_encyclopedia,ui_stations}.cpp`; `$KB/game-texts.tsv` (the rows `library-`);
`$KB/port-data/{embed_data.py,check-embed.sh}`; `$KB/notes/scenes-start.md` ("70 Class Lib"); `$KB/notes/settlement-detail.md` 3.2.

1. The query, the Station panel and the check of 3.7. The query calls no settlement code; the check compares the two.
2. Extract the texts of 3.8 with a scratch script, confirm the item numbers against the code at the addresses given (disassemble them),
   add the rows and the generated data. The rule of the item numbers goes into the note on op 70.
3. The Class and Activity pages of the Encyclopedia.
4. Checks: `q_stations.cpp` expects no text for activity 5: now it has one (changed value, reason: the text was found). `ui_encyclopedia`
   opens every class and every activity and finds its text.
5. Comments that say these texts are missing go (`grep -rn "not ported" $PORT/frontend $PORT/game`, and `port-gaps.md` if it has a row).

**Checks:** all 8 names; `check-embed.sh`; replay line unchanged. **Files:** those of the Reads line, `$PORT/data/generated/**`, the new
check with its CMake line, `port-gaps.md`; added on 2026-12-23: `checks/data_parity.cpp`, the exact count of text rows from 122 to 171
(changed value, reason: step 2 adds 49 rows). **Commit:** `eos port: how the ore chain works, class and activity texts (P15 T2)`.

### T2b (sonnet): a Space Colony that waits (added after wave 2, Q1)

**Reads:** section 3.7; `$PORT/game/queries/Advanced.{hpp,cpp}` (`oreChain`, `classInfo`); `$PORT/frontend/screens/StationPanel.cpp`
(`drawOre`); `$PORT/game/settlement/ColonySupply.cpp`; `$PORT/checks/{ui_stations,q_ore_chain}.cpp`.

All ore of a planet goes to the player's first unfinished Space Colony there until that one is complete, with its modules. Today the panel
of a second one says that it collects ore, and shows the supply of the first; and a colony with 52 units says "Ore 52 of 40".

1. `OreColony` names its station (the id), and the panel of an unfinished Space Colony picks its text of 3.7 by it.
2. Checks: in `q_ore_chain` the named station is the one that the settlement step fills. In `ui_stations` two unfinished colonies at one
   planet, the panel of each, then the first one complete; and a colony with 52 units and no module.

**Checks:** all 8 names; replay line unchanged. **Files:** those of the Reads line, without `ColonySupply.cpp`. **Commit:**
`eos port: a Space Colony that waits says so (P15 T2b)`.

### T3 (sonnet): research

**Reads:** section 3.1; section 3.2; `$PORT/game/settlement/{ResearchRolls,TechnologyLevels}.cpp` and `Settlement.hpp`;
`$PORT/model/RecordTypes.hpp` (`Technology`); `$PORT/state/{Rebalanced,serialization}.cpp`; `$PORT/game/commands/Money.cpp`
(`tradeTechnology`); `$PORT/game/queries/{Activities,Research}.{hpp,cpp}`; `$PORT/frontend/screens/{Research,ActivityPanel}.cpp`;
`$PORT/checks/{ui_limits,ui_research,q_mission_points}.cpp`; `$KB/notes/turn.md` 4.3 steps 9 and 10.

1. Equal goals and harder levels as in 3.2, each read from its field; the fields switched on in `applyRebalanced`; the tooltip line of
   3.1.
2. The Research page of 3.2. The query gives the cost of the next step and whether the scale ends there; the page only prints it.
3. Checks, in a new `q_research_rules`: the sum of all steps (9,027,964) and the costs of C 99, D 00, E 00 and Z 98; a level rises over a
   letter in one quarter with the part kept; at Z 99 nothing rises and nothing wraps; the means of 3.2 within 2 % over 20,000 modules for
   each number of tries; with the fields off the same draws and levels as the old code, draw for draw.
4. `ui_limits` tests a level at letter 255: start that case without Rebalanced (reason: the scale ends at Z 99 now).
5. Gate, with the tool of this worktree, base without the rule,
   `B="--base game.equal_goals=0 --base game.level_growth=0 --base game.last_level=0"`:
   `balance.py --games 4 $B compare rule.fair_goals=1 rule.level_growth=0.1 rule.level_cap=2599` against
   `balance.py --games 4 $B compare game.equal_goals=1 game.level_growth=10 game.last_level=2599`. Scores within 3 %, module types within
   0.3.
6. A row in `port-gaps.md` for each of the two rules.

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off (all six words, see your facts) as T0's. **Files:**
those of the Reads line, `NewGameSetup.cpp` (one line), the checks, `port-gaps.md`; added on 2026-12-23:
`game/opponents/expert/Strategist.cpp` (its probe of the research yield runs the levels step, and `Rules` counts `levelGrowth` and
`lastLevel` where the yield is used: without the change both count twice; and without Shuttles too a computer that takes no loans repays
before it buys, a gap of P14 that the merged wave showed), `checks/q_computer_player.cpp` (changed value, reason: that order is now the
same with and without Shuttles, so the exact debt is too), `checks/q_expert_player.cpp` (20 games in the first two rows instead of 6 and
10, same threshold: with 6 games it fails by chance about one time in eight at 31 of 40). **Commit:**
`eos port: equal research goals, harder technology levels (P15 T3)`.

### T4 (sonnet): costs that also fall

**Reads:** section 3.1; section 3.3; `$PORT/game/settlement/PriceRises.cpp`; `$PORT/game/events/Events.{hpp,cpp}`;
`$PORT/game/queries/News.cpp`; `$PORT/model/RecordTypes.hpp` (`ModuleDefinition`); `$PORT/state/{State,Rebalanced,serialization}.cpp`;
`$PORT/checks/{q_news,q_save_roundtrip}.cpp`; `$KB/notes/turn.md` 4.3 step 13; `$KB/notes/news.md` 2.3 rows 5-7.

1. The rule of 3.3, its field switched on, the values at New Game, the tooltip line of 3.1. The tool's `module.NAME.cost` and `.op`
   changes are values at New Game too: `applyChange` sets both.
2. The news texts. A saved game keeps the sentence number as any other news.
3. Checks, in a new `q_costs`: over 4,000 quarters the shares of rises and falls are 5 % each (± 0.5); no cost goes below half of its
   first value, and one at that limit stays without news; every sentence of both types is printed once, with module and cost; with the
   field off the same draws and costs as the old code, draw for draw; a save and a load between two quarters change nothing.
4. Gate: `balance.py --games 4 --base game.fall_chance=0 compare rule.price_falls=0.05 rule.price_least=0.5` against
   `... compare game.fall_chance=5 game.least_cost=50`: scores within 3 %, module types within 0.3. The share of computers without money
   after 60 quarters (scenario `price.60`) with the game's rule within 8 points of the tool's model. Measured on 2026-12-23: 16 and 24
   quarters +1.8 and +1.0 %, module types equal, `price.60` 15.7 against 17.6 %. The score after 8 quarters misses its margin: 219.0
   against 209.3, +4.6 %. Accepted: the tool's model does not lower costs in the settlement of New Game, the game does (3.3); without
   those falls the game gives 210.0, +0.3 %.
5. A row in `port-gaps.md`; `turn.md` 4.3 step 13 stays as it is (the original).

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off as T0's. **Files:** those of the Reads line,
`NewGameSetup.cpp` (one line), `balance/Sim.cpp`, the checks, `port-gaps.md`; added on 2026-12-23: `checks/q_setup.cpp` (changed value,
reason: with "Rebalanced" a price can also have fallen in the settlement of New Game; `first_purchase_price` is compared exactly).
**Commit:** `eos port: upkeep and prices can fall too (P15 T4)`.

### T5 (sonnet): ads at the end of the quarter

**Reads:** section 3.1; section 3.4; `$PORT/game/Quarter.cpp`; `$PORT/game/commands/Activities.cpp` (`advertise`);
`$PORT/game/settlement/UsePercent.cpp`; `$PORT/model/RecordTypes.hpp` (`Technology`); `$PORT/state/{Rebalanced,serialization}.cpp`;
`$PORT/game/opponents/expert/Board.{hpp,cpp}` (`advertise`, `settleAds`) and, with `grep`, the strategist's uses of ad strengths;
`$PORT/game/queries/Advertising.{hpp,cpp}`; `$PORT/frontend/screens/Commerce.cpp` (`drawAdvertising`); `$PORT/balance/{Main,Sim}.cpp`;
`$PORT/checks/{q_advertise,ui_commerce,q_projection}.cpp`; `$KB/notes/activities.md` R10.

1. The rule of 3.4, `settleAds` in its place in Next Quarter, both fields switched on, the pane, the tooltip line of 3.1 (without "and
   gifts" and the cargo until T6 and T7 add theirs).
2. The strategist's hand as in 3.4. What the strategist sees of its own ads within its turn must stay as with `rule.together=1`.
3. The tool's Next Quarter settles the state's notes where the game does. The game's Experts advertise by habit since P14, not with
   Shuttles on, where it costs them wins; that stays. The comment in `playExpert` (`Opponents.cpp`) that the ad strengths are an exception
   "until P15 settles how ads work" holds only without the rule now: say so there.
4. Checks, in `q_advertise` and `ui_commerce`: four players' ads on two technologies give the same strengths in all 24 orders of the
   purchases, also where the strengths meet 0 and 200; the strengths do not move before Next Quarter; the notes are saved and cleared; a
   sum of 600 gives the use percent of 600, not of 88; without the rule everything as today.
5. Gate, exact: lines a-i of T0 with ` set=game.same_time:1 set=game.wide_ad_sum:1` instead of the words `rule.together:1` and
   `rule.ad_sum:65535` (all other rules of this phase off) give the checksums T0 measured with the tool's models.
6. A row in `port-gaps.md` for each of the two rules.

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off as T0's. **Files:** those of the Reads line,
`NewGameSetup.cpp` (one line), the checks, `port-gaps.md`; added on 2026-12-23: `game/settlement/Settlement.hpp` (declares `settleAds`),
`checks/q_expert_player.cpp` (one line: its own settlement calls `settleAds` first, as Next Quarter does).
**Commit:** `eos port: ads take effect at the end of the quarter (P15 T5)`.

### T6 (sonnet): cargo and flights of each player's own

**Reads:** section 3.4; section 3.5; `$PORT/model/RecordTypes.hpp` (`VehicleState`);
`$PORT/game/activities/{Activities,ShuttleSchedule}.{hpp,cpp}`; `$PORT/game/commands/Activities.cpp` (`openShuttles`, `loadShuttle`);
`$PORT/game/settlement/Deliveries.cpp`; `$PORT/game/queries/Shuttles.{hpp,cpp}`; `$PORT/game/{Quarter,Setup}.cpp`;
`$PORT/state/{State.hpp,State.cpp,serialization.cpp}`; `$PORT/game/opponents/Opponents.cpp` (`tightestFlight`, `loadPlan`,
`buildFromShuttles`); `$PORT/game/opponents/expert/Board.{hpp,cpp}` (the part "Shuttles") and, in that directory, `loadShuttles` and
`receive` (`Strategist.cpp`) and `shipCargo` (`MissionGoals.cpp`); `$PORT/frontend/screens/Shuttles.cpp`;
`$PORT/checks/{q_shuttle_schedule,q_flight_launch,q_computer_shuttles,q_expert_player,ui_shuttles}.cpp`; `$KB/notes/activities.md` R7-R9.

1. Cargo and flights as in 3.5, with the field `sameTime`; without it every byte as today.
2. One function gives a player's free tons; the command, the query, the computers' plan and the strategist's board use it. The tool's
   simulated persons play on that board too, so the tool needs nothing of its own.
3. Checks: four players fill the same flight with the tons it has free, and each gets what that player loaded next quarter; a flight with
   an outside user has the same free tons for everybody; looking at the Shuttles page changes nothing but the mark of the look; a game
   saved before and after the load plays on the same; the total of a player's loads never passes the free tons (also in `validate`);
   without the rule the captured schedule still matches.
4. Report, for 200 games of `mission=2 quarters=16 shuttles=1`, before and after: the mean tons that a computer of each level loads per
   quarter, and the wins of `p0=research=5` against three computers of one level (before: 99, 97, 94 and 48 % against Easy, Normal, Hard
   and Expert). The computers must not get weaker by more than 5 points. And the seats of four equal computers there, 400 games: before
   the rule they win 59, 25, 8 and 9 % at Hard and 34, 26, 20 and 22 % at Expert (2026-12-23), because the first to load takes the space;
   with it each wins 25 % (± 5).
   Result: seats 24 to 29 % at every level. The person won 98.5 -> 100, 97.5 -> 98, 95 -> 94 and 47 -> 52 % of 200 games. With 2,400 games
   it is 47.1 -> 55.1 % against three Experts: they lost 8.0 points (± 1.4), more than the 5 of this step. The cause is not the cargo rule:
   their research length was found when the flights of all looks were shared, and is too short now that everybody has the same space (T6b).
5. A row in `port-gaps.md`; the tooltip line of 3.1 gets its part on the cargo.

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off as T0's. **Files:** those of the Reads line,
`NewGameSetup.cpp`, the checks, `port-gaps.md`. **Commit:** `eos port: every player has the whole cargo space (P15 T6)`.

### T6b (sonnet): how long Experts research with Shuttles (added after wave 4)

**Reads:** `$PORT/game/opponents/expert/Strategist.{hpp,cpp}` (`habitsFor`, `expertPolicy`, `Policy::researchLast`);
`$PORT/balance/balance.py` (`GOOD`, `SEARCH`, `levels`, `goal_case`, `with_word`) and `$PORT/balance/README.md` (where it names these
persons); `$PORT/checks/q_expert_player.cpp`; `$KB/notes/port-gaps.md`, the row on the Expert computer player.

With Shuttles on and no goal in the mission the Expert researches in the last quarter of the game's length plus one quarter, at least 4
quarters: 4, 4 and 6 of 8, 16 and 24. That was found when the players shared the flights. Now that everybody has the whole space it is too
short. Wins of one player with its own length against three with another, %, no habits, 25 is even (400 games, for 24 quarters 200):

| Own length | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 8 quarters, others 4 | 31 | 23 | 21 | 28 | | | | |
| 16 quarters, others 4 | 4 | 28 | 75 | 71 | 56 | | | |
| 16 quarters, others 6 | 8 | 26 | 28 | 23 | 36 | | | |
| 24 quarters, others 6 | | | 6 | 25 | 90 | 86 | 78 | 68 |
| 24 quarters, others 9 | | | 8 | 18 | 30 | 38 | 30 | 36 |

1. `expertPolicy`: with Shuttles on and no goal `policy.researchLast = max(lastQuarter * 3 / 8, 4)`, so 4, 6 and 9. Mission 6 keeps its own
   length, which is set after it. Nothing changes without Shuttles, so nothing changes for a computer in a game that is not Rebalanced.
   The comment gets the reason and the numbers of the rows with 16 and 24 quarters in two lines.
2. The habits "researches later" and "researches earlier" go one quarter down and up from the new length, as they do now. The comment in
   `habitsFor` says what one Expert with each habit wins against three computers at Hard in 16 quarters with Shuttles: measure it again
   (400 games for each habit and for none) and write the new numbers there. If a habit of the list wins less than 90 %, report it and
   change nothing.
3. `balance.py`: with `shuttles=1` in the base the good person of `levels` plays the lengths found with Shuttles, `research=4` in 8
   quarters and `research=6` in 16, without a station plan (and `research=9` wherever the tool plays 24 quarters with `GOOD`), in the way
   `goal_case` changes the person of Mars Rescue. 40 quarters (`SEARCH`) stay. Without Shuttles nothing changes.
4. A case in `q_expert_player`: the policy's `researchLast` in 8, 16 and 24 quarters with Shuttles; without them as before; mission 6 and
   the missions with a goal are not touched.
5. Gate, with Shuttles: in 8, 16 and 24 quarters no other length (from two less to two more) wins more than 40 % of 400 games against three
   Experts without habits (`expert+`); a person with `research=5` wins less than 47 % of 800 games of 16 quarters against three
   `computer:expert` (before T6 it was 47, now 55). Without Shuttles nothing moves: `balance.py --seed 1 levels` is byte for byte
   `/home/ubuntu/eos/p15-work/wave2/levels.repay.txt`.
6. The row on the Expert in `port-gaps.md`, if it names the research length.

**Checks:** all 8 names; replay line unchanged; `verify`; every line of `/home/ubuntu/eos/p15-work/wave4-gate.txt` as it is there, also the
checksum of the whole file (no Expert plays in it). **Files:** `Strategist.cpp`, `balance.py`, `balance/README.md`, `q_expert_player.cpp`,
`port-gaps.md`. **Commit:** `eos port: Experts research longer with Shuttles (P15 T6b)`.

Result: the gate is met. The best other length wins 31 % after 8 quarters, 36 % after 16 and 38 % after 24; before it was 75 % after 16 and
90 % after 24. A person with `research=5` wins 21.1 % of 800 games of 16 quarters against three real Experts (47 before T6, 55 before T6b).
One Expert against three Hard computers in 16 quarters wins 93.8 % without a habit and 91.8 to 94.2 % with one, except "researches earlier"
with 88.5 %: the habit stays, because a habit may cost something and 88 % is still an Expert. Without Shuttles nothing changed (levels of
seed 1 byte for byte), and there no length wins more than 18 % of 16 quarters against three Experts.
Search For Life (40 quarters) keeps 16 with Shuttles too. A person that researches 18 wins 45 % there against three real Experts, but 18 is
no better length: one Expert with 16 wins 48 % against three with 18. Whoever differs from the others has the markets alone, and the
habits move the length by one quarter only, which is little in 40. T10 puts this into FINDINGS.

### T6c (sonnet): steps between the levels with Shuttles (added after wave 4)

**Reads:** section 3.9 (the second table); `$PORT/game/opponents/Opponents.{hpp,cpp}` (`kLevelSpend`, `playExpert`, the comment on the
levels); `$PORT/game/opponents/expert/Board.{hpp,cpp}` (Shuttles); `$PORT/game/opponents/expert/Strategist.{hpp,cpp}` (`Policy::spend`,
`applyPolicy`, `loadShuttles`); `$PORT/checks/q_computer_player.cpp` (`workTowardsTheGoal`); `$PORT/README.md` and
`$PORT/balance/README.md` (the levels, the policy keys); `$KB/notes/port-gaps.md`, the row on the levels of the computer players.

In the missions with a goal Normal and Hard play as the Expert does with half of its money. With Shuttles on the cargo space limits
everybody more than the money, so that hardly holds them back: a good player wins 62 / 46 / 24 % in Lunar Base against Normal / Hard /
Expert (91 / 82 / 34 without Shuttles) and 22 / 27 / 22 % in Mars Rescue. Less money is no way out: with .35, .25 and .15 of it instead of
half, Normal and Hard stay about equal in Mars Rescue (35 / 37, 43 / 37, 58 / 65 %). A share of the cargo space gives even steps in all
four missions.

1. A policy key `cargo` (1): with Shuttles on, the player loads at most this share of its space on the flights of a quarter, rounded up to
   a ton; what it has loaded there already counts. `Board::setCargoShare` sets it on the board that plans the loads, and `berthsFor` and
   `freeTons` keep to it.
2. `playExpert`: Normal .85, Hard .95. The Expert, the turn that replaces a failed one, the missions without a goal, games without
   Shuttles and games that are not Rebalanced do not change.
3. `q_computer_player`, in the whole games of `workTowardsTheGoal` with Shuttles: after every turn the computer's loads on the flights of
   each coming quarter are within its share, and in some turns they stop there with space left.
4. The texts: the comment on the levels in `Opponents.hpp`, both README files (the levels; the key `cargo`), the row in `port-gaps.md`
   ("user decision, 2026-12-23": steps between the levels in the missions with a goal; the two shares are measured).
5. Gate: one of three equal computers reaches the goal of Mars Rescue with Shuttles (`mission=3 shuttles=1 p0=passive`, 240 games, seeds 1
   to 4) with `difficulty=normal` in 80 % or more (Normal) and 88 % or more (Hard), with `easy` in 95 % or more. With `hard` it is no gate
   for these two any more. The trial had 84 and 93, 98 and 99, 20 and 38 %. The Expert stays as T8b left it. `balance.py --seed 1 levels`
   is byte for byte `/home/ubuntu/eos/p15-work/wave2/levels.repay.txt`.

**Checks:** all 8 names; replay line unchanged; `verify` (its games in the missions with a goal with Shuttles change: 1894 quarters, 85144
commands); every checksum of `/home/ubuntu/eos/p15-work/wave4final-gate.txt` as it is there, also that of the whole file (no computer
works towards a goal with Shuttles in it). **Files:** `Opponents.{hpp,cpp}`, `expert/{Board,Strategist}.{hpp,cpp}`,
`q_computer_player.cpp`, `$PORT/README.md`, `balance/README.md`, `port-gaps.md`. **Commit:**
`eos port: Normal and Hard leave cargo space empty (P15 T6c)`.

### T7 (sonnet): gifts, probes, no seat matters

**Reads:** section 3.4; section 3.5; `$PORT/game/commands/Money.cpp`, `Activities.cpp` (`launchProbe`) and `Common.hpp`;
`$PORT/game/finance/{Finance,ThisQuarter,LastQuarter}.{hpp,cpp}`; `$PORT/game/activities/Activities.{hpp,cpp}` (`launch_probe`);
`$PORT/game/settlement/MissionPoints.cpp` (the probes); `$PORT/game/Quarter.cpp`; `$PORT/state/{State.hpp,State.cpp,serialization.cpp}`;
`$PORT/game/queries/{Probes,Trading}.{hpp,cpp}`; `$PORT/frontend/screens/BalanceSheet.cpp` (the gifts);
`$PORT/game/opponents/Opponents.hpp`; `$PORT/checks/{q_finance,q_probe_eta,q_turn_economy,ui_balance,ui_probes}.cpp`.

1. Gifts and probes as in 3.5, with the field `sameTime`; without it as today.
2. The Balance Sheet stays right: a gift of cash leaves the giver's cash this quarter and is in the receiver's cash next quarter; the
   figures of this and of last quarter count it as they count a gift today. Say in the report where they do.
3. The check `q_same_time` of 3.5, with Shuttles off (T6 runs beside you; T9 adds Shuttles). If an order matters, find the place and
   settle it by the principle of 3.4; when that needs a rule 3.4 and 3.5 do not name, stop and report.
4. Checks for each kind of gift: it arrives once, also after a save and a load; a second gift in the same quarter; a technology gift that
   comes too late does nothing; giver and receiver give each other a gift in one quarter.
5. A row in `port-gaps.md` for the gifts and one for the probe numbers; the tooltip line of 3.1 gets "and gifts".

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off as T0's. **Files:** those of the Reads line,
`NewGameSetup.cpp`, the checks with their CMake lines, `port-gaps.md`. **Commit:**
`eos port: gifts arrive next quarter, no seat matters (P15 T7)`.

### T8 (sonnet): difficulty of the mission

**Reads:** section 3.6; `$PORT/game/{Game.hpp,Setup.cpp}`; `$PORT/state/{State.hpp,Rebalanced.cpp,serialization.cpp}`;
`$PORT/game/queries/{Texts,Calendar,Standings}.{hpp,cpp}`; `$PORT/frontend/{UiState.hpp,UiState.cpp}` (the setup form) and
`screens/{NewGameSetup,Standings}.cpp`; `$PORT/app/` (`grep` for `SetupGame` and the restart); `$PORT/balance/{Main,Sim}.{hpp,cpp}` and
`README.md`; `$PORT/checks/{q_setup,q_save_roundtrip,ui_setup,ui_standings,q_computer_player,q_expert_player}.cpp`;
`$PORT/game/opponents/Opponents.hpp` and, with `grep`, every use of `computersSeekGoal`.

1. The difficulty as in 3.6, with one table of its values in `state/`; the screens get their numbers from a query.
2. New Game, Standings and the briefing. The levels of the computers and the note on the mission's goal below them keep their place.
3. The tool's key, and one line in its README.
4. Mars Rescue with Shuttles on, as in 3.6: the time limits, and `computersSeekGoal(mission)` without its second parameter and its
   exception, with every use of it (the comments too) and what the tool's README says about it. No policy of the strategist changes (T8b
   changes one, after wave 3). And the new note on New Game.
5. Checks that change, reason: the user's decision. `q_computer_player`: Normal and Hard get habits in mission 3 with Shuttles too.
   `q_expert_player`: `marsRescueForPoints` becomes a case in which the Expert, with Shuttles on, builds the Space Hospital in more than
   half of a few games of 32 quarters. `ui_setup`: the notes below the slots, in the four combinations of the two boxes.
6. Checks: for each mission and difficulty, with the option and Shuttles on and off, the money of people and computers in quarter 1 and
   the time limit, also after a load; the briefing's date for Mars Rescue in all of these cases; Restart mission keeps the difficulty;
   `ui_setup` picks each difficulty and reads the line.
7. Gate: 8 quarters, `p0=research=2` against three `computer:normal`, 240 games: the person wins 61 % (± 8) with `difficulty=hard`, 92 %
   (± 5) with `normal`, 97 % or more with `easy`. And `mission=3 shuttles=1 p0=passive` with three computers of a level, 60 games each:
   one of them reaches the goal in 90 % or more with `difficulty=normal`, in 45 % or more with `hard` over seeds 1 to 12, 720 games. (The
   first number for `hard`, 55 % of 60 games, came from the trial of 3.6 with the wrong record. T8 alone gave 97 to 99 % and 45 to 56 %;
   merged with T6 it missed both, and T8b settles it.)
8. A row in `port-gaps.md` for the difficulty; the row on Mars Rescue in 16 quarters gets the other numbers.

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off as T0's. **Files:** those of the Reads line and the
files that use `computersSeekGoal`, the checks, `port-gaps.md`.
**Commit:** `eos port: a difficulty for the mission, Mars Rescue with Shuttles (P15 T8)`.

### T8b (sonnet): ready in time in Mars Rescue with Shuttles (added after wave 3, Q2)

**Reads:** `$PORT/game/opponents/expert/Strategist.{hpp,cpp}` (`Policy::slack`, `expertPolicy`);
`$PORT/game/opponents/expert/MissionGoals.cpp` (`assignForGoal`, the deadline); `$PORT/game/opponents/Opponents.cpp` (`asPlayed`,
`usesShuttles`); `$PORT/checks/q_expert_player.cpp` (`marsRescueWithShuttles`).

With Shuttles the last modules of the Space Hospital wait for the flights. The strategist plans to be ready in the last quarter of the
mission, so it often misses it: on the merged code one of three equal computers reaches the goal in 90, 88 and 83 % of the games of 32
quarters (Normal, Hard, Expert) and in 25, 28 and 21 % of 28. A plan that ends 8 quarters earlier gave 96, 94 and 95 %, and 56, 51 and 50 %.

1. `policy.slack = 8` in the branch for mission 3 of `expertPolicy`, only with Shuttles on in the state it is given: a computer in a game
   that is not Rebalanced is given one without (`asPlayed`), so nothing changes there. A comment says why, with the numbers.
2. A case in `q_expert_player`: the policy's `slack` in mission 3 with and without Shuttles, and for a computer in a game with Shuttles
   that is not Rebalanced; in the other missions with a goal it keeps its default.
3. Gate, 240 games each (seeds 1 to 4), `mission=3 shuttles=1 p0=passive` against three computers of a level, each of Normal, Hard and
   Expert: one of them reaches the goal in 90 % or more with `difficulty=normal`, 45 % or more with `hard`, 95 % or more with `easy`.
   Result: 95 / 95 / 92 %, 59 / 45 / 48 % and 98 / 99 / 98 %. Hard computers had 107 of 240 games with `hard`, one too few; accepted,
   because over seeds 1 to 12 it is 417, 358 and 348 of 720 games (58, 50 and 48 %). From now on the gate for `hard` is 45 % or more over
   seeds 1 to 12, 720 games. Since T6c all of this holds for the Expert only; T6c has the numbers of Normal and Hard.
4. Nothing else moves: `balance.py --seed 1 levels` is byte for byte `/home/ubuntu/eos/p15-work/wave2/levels.repay.txt`.
5. The row "difficulty of the mission; Mars Rescue with Shuttles" of `port-gaps.md` says it.

**Checks:** all 8 names; replay line unchanged; `verify`; lines a-h with the rules off as T0's. **Files:** `Strategist.cpp`,
`q_expert_player.cpp`, `port-gaps.md`. **Commit:** `eos port: computers are ready in time in Mars Rescue with Shuttles (P15 T8b)`.

### T9 (sonnet): one set of rules for the game and the tool

**Reads:** sections 3.1, 3.4, 3.5; section 3.9; `$PORT/balance/**`; `$PORT/game/opponents/expert/{Rules,Board}.{hpp,cpp}` and, with
`grep`, the strategist's uses of `Rules`; `$PORT/checks/q_same_time.cpp`.

1. The tool's own models of the rules that are in the game go: `fairGoals`, `limitLevels`, `priceFalls`, the sum in `usePercentStep`,
   `Board::ads_` and `Board::settleAds`, and the keys `rule.fair_goals`, `rule.level_growth`, `rule.level_cap`, `rule.price_falls`,
   `rule.price_least`, `rule.ad_sum`, `rule.together`. Each key is refused with a message that names the `game.` key. The trial keys stay
   and work in a game with the rules on (`rule.level_free`, `rule.debt_score`, `rule.ad_cost`, `rule.ad_cap`, `rule.ad_decay`,
   `rule.life_cap`, `rule.tries_cap`, `rule.rotate`).
2. `expert::Rules` keeps only what the state does not say. With `sameTime` the simulated person plans from the figures of last quarter as
   the game's computers do; without it, it sees the others' moves as a person at the screen does.
3. Files: `proposals/questions.txt` goes; `scenarios/*.txt`, `measure-all.sh` and the commands `scale`, `race`, `levels`, `habits` of
   `balance.py` use the new keys; a table that compared "now" with a proposal compares the rule off with the rule on. `same.txt`: line g
   gets `set=game.last_level:2599`, line i of T0 joins it, new checksum.
   In `balance.py` the persons play Mars Rescue with Shuttles on (`--base shuttles=1`) as the computers do: they plan to be ready 8
   quarters before the end (`slack=8`), in `goal_levels` and wherever else the tool plays that case, and the mission has its own length
   there (32 quarters), not the tool's 16. Without Shuttles nothing changes (added after wave 3).
4. `q_same_time` also with Shuttles on (loads), for people and computers.
5. README and RESUME of the tool say what is a rule of the game now. FINDINGS stays for T10.
6. Gate: `balance.py levels` with the four seeds of 3.9, and the scores and module types of `compare`, against the numbers of 3.9 with
   their margins.

**Checks:** all 8 names; `verify` (0 refusals); lines a-f and h with the rules off as T0's; `clang-format --dry-run -Werror` on
`balance/`. **Files:** those of the Reads line.
**Commit:** `eos port: one set of rules for the game and the balance tool (P15 T9)`.

### T10 (sonnet): the finished game measured

**Reads:** section 3.6; section 3.9; `$PORT/balance/{README,FINDINGS,RESUME}.md`; `$PORT/balance/{balance.py,measure-all.sh}`;
`$PORT/balance/scenarios/questions.txt`.

Measure, with 8G scopes and one simulator at a time:

1. `measure-all.sh` once in full (about 10 minutes, in parts or in the background) into `$WORK/t10/`. T9 changed it and ran only parts of
   it: repair what fails.
2. The levels in all seven games of 3.9, with its four seeds; the difficulty table of 3.6 with the game's own keys; the seats of four
   equal good players in 8, 16 and 24 quarters, with and without ads, and of four `computer:hard` and four `computer:expert` with Shuttles
   on; the score of a good player and the module types in use; Mars Rescue and the other missions with a goal; Mars Rescue with Shuttles
   on in the three difficulties, a good player and one with random modules against three computers of each level (with T6c's trial,
   `$WORK/cargo/persons.*.txt`, 120 games each, a good player won 99 / 82 / 53 / 32 % of 36 quarters, 69 / 65 / 38 / 25 % of 32 and 29 /
   23 / 19 / 17 % of 28 against Easy / Normal / Hard / Expert), and the gates of T8b for the Expert, with `hard` over seeds 1 to 12, and
   of T6c for Normal and Hard. The levels with Shuttles on (`balance.py --base shuttles=1 levels`): the missions with a goal beside the
   second table of 3.9, all seven games beside those of P14 in `/home/ubuntu/eos/p14-work/wave6/levels-shuttles.txt`.
3. A new last section of FINDINGS, "After P15", with these tables beside 3.9 and what changed in the conclusions (also why Normal and Hard
   leave cargo space empty, T6c, and that the ore count of an unfinished Space Colony starts again from 0 at 256 as in the original, which
   no game of 240 reached: highest count 43, `$WORK/ore/README.md`); the note at the top of FINDINGS says which sections describe which
   state of the game. The older tables stay as they are. The tables of decisions at the top: P15 is built.
4. RESUME: what P15 built; what is still open (the last table at the top of FINDINGS); the network game as the next use of "all move at
   the same time".

A cell of 3.9 that is more than 10 points off with the four seeds (Space Colony 15) or a seat that wins more than 33 % is a stop: report
the table, change nothing.

**Checks:** `verify`; `git diff --check`. **Files:** `$PORT/balance/{FINDINGS,RESUME,README}.md`; `measure-all.sh` and the files of
`scenarios/` only for a repair, not `same.txt`. **Commit:** `eos port: the finished rules measured (P15 T10)`.

### T11 (haiku): close

**Reads:** `$PORT/README.md`; `$PORT/PLAYTEST.md`; `$KB/notes/port-gaps.md`; section 3.1; section 3.6; your facts (the playtest lines and
counts of the tasks).

1. README: what "Rebalanced" changes now (one line per rule), the difficulty, the ore chain on the Station panel, the library texts, the
   check table and count.
2. PLAYTEST: one item per playtest line in your facts, in the words of the file; renumber nothing old. An old item that says what the game
   no longer does is corrected in place (29 the label of the box, 32 the note on the goal, 34 the flights, 36 the new note).
3. `port-gaps.md` has one row for each deliberate difference of this phase, and no row says something the code no longer does.
4. Run each exit criterion of your facts and give one line per criterion.

**Checks:** all 8 names; `git diff --check`. **Files:** those of the Reads line. **Commit:** `eos port: P15 close (P15 T11)`.

### T12 (sonnet): the open decisions measured

**Reads:** section 3.9; `$PORT/balance/{README,RESUME}.md`; `$PORT/balance/FINDINGS.md`: the top up to "Still open", 6.3, 9.3, 9.10 and
"After P15" (T10); `$PORT/balance/{balance.py,Sim.hpp,Sim.cpp}`.

At the end of the phase the user wants a recommendation for each decision that is open or that the plan made alone (D1, D5-D9). Measure
what follows on the finished game. A person is one of the three of 3.9.

1. **A level of the computers between Hard and Expert** (open). Three computers `expert:spend=.75` in the seven games of 3.9 with its four
   seeds, beside Hard and Expert; with `.6` and `.9` also in 8 and 16 quarters, Dry Dock and Lunar Base. Recommend the level if in most of
   the games at least one person's wins lie between Hard's and Expert's with 10 points or more to each. Name the share of the money that
   fits best. With Shuttles on in the missions with a goal the cargo space counts more than the money (T6c), and Hard already fills 95 %
   of it: with seeds 1 and 2 say whether `expert:spend=.75` differs from the Expert there at all.
2. **Unpaid loans in the score** (open). `rule.debt_score=10` in 8, 16, 24 and 40 quarters: the wins against Normal, Hard and Expert; the
   score, the loans at the end and the module types of a good player. Hard takes loans and does not know this rule: say what it loses, and
   whether it stays between Normal and Expert.
3. **D1: all rules go with the one check box "Rebalanced"**, and the box itself goes away later (user, 2026-12-23: it stays only as a way
   to compare with the original game). No measurement. Say what it takes to take it off New Game: where the comparison could live (an
   option on the command line, the balance tool's `rebalanced=0`), which checks start a game with the box unticked through the form, and
   whether the other box, "Technology growth uses each technology's own spread", should go with it (section 4 of FINDINGS has its
   numbers).
4. **D5: what is left over after a full level counts for the next one.** A trial key `rule.lose_part=1` in the tool, which clears
   `Technology::level_part` after each settlement: the levels and the score of a good player after 8, 16, 24 and 40 quarters, with and
   without it.
5. **D6: a cost rises or falls in a quarter, never both**, because one draw decides. No measurement: calculate how often one cost would do
   both with two draws.
6. **D7: the class and activity texts come from the original's disk. D8: the ore chain is shown with and without "Rebalanced".** No
   measurement: name the screens the user should look at.
7. **D9: the difficulty depends neither on "Rebalanced" nor on the computers' levels; its default is Normal.** From T10's table: which
   pairs of difficulty and level give a good player, and which one with random modules, a chance of 40 to 60 %; whether Normal is the
   right default. With Shuttles on also for the missions with a goal (the second table of 3.9 and T10's three difficulties of Mars
   Rescue).
8. FINDINGS: a subsection "The open decisions" at the end of "After P15" with, for each of these points, the numbers, a recommendation
   with its reason, and what it would take to build. "Still open" at the top names each point with its recommendation. RESUME points
   there. The scenarios go into `scenarios/open.txt`.

Build nothing of it in the game.

**Checks:** `verify`; the lines of `same.txt` unchanged; `clang-format --dry-run -Werror` on `balance/`; `git diff --check`. **Files:**
`$PORT/balance/{FINDINGS,RESUME,README}.md`, `Sim.hpp`, `Sim.cpp`, `balance.py`, `scenarios/open.txt`. **Commit:**
`eos port: the open decisions measured (P15 T12)`.

## 5. Exit criteria

* The 8 checks pass; the replay line is unchanged; the suite ends in `Success!` once per wave; `eos-modern` builds.
* With "Rebalanced" off a game plays as before the phase: the balance gate gives T0's checksums, and `q_*` checks compare draw for draw.
  One exception (user decision, 2026-12-23): Normal, and the tool's players without loans, repay a debt before they buy in every game, a
  gap of P14 corrected in wave 2. Of 200 games with three Normal computers and the option off, 30 end differently, 3 with another winner.
* With it on, the seven fields of 3.1 have their values in a new game and after a load, and no rule reads the option itself.
* The order in which the players move changes nothing: `q_same_time` passes for people and computers, with and without Shuttles.
* `balance.py levels`, also with Shuttles in the missions with a goal, the seats and the scores are those of 3.9 within the margins; the
  tool has no model of a rule that is in the game.
* New Game offers Easy, Normal and Hard for the mission, says what it means, and the game keeps it through a save, a load and a restart.
* With Rebalanced and Shuttles on, Mars Rescue lasts 36, 32 or 28 quarters and computers reach its goal; New Game says it when computers
  ignore the shuttles.
* The Station panel says what each part of the ore chain makes, what the colony gets and what holds it up; `q_ore_chain` passes.
* Every class and every activity in the Encyclopedia has its text; no "--" is left on these two pages.
* `verify` passes with 0 refused commands; `same.txt` names the current checksum.
* FINDINGS has numbers and a recommendation for each open decision of section 6.

## 6. Not in this phase

* The network game itself. This phase makes the rules fit it: private copies of the state, all commands played by the host, one
  settlement. How players could trade there is in `2026-12-23-eos-network-play-notes.md`; it builds on the gifts of 3.5.
* Hiding the moves of a second person at the same screen (the user plays alone against computers, or later over a network).
* Sound; the UI skin; the art of the modules and stations (P16).

Added by the user on 2026-12-23, after P14 (T8):

* **Mars Rescue with Shuttles and Rebalanced on** lasts 32 quarters, 36 with Easy and 28 with Hard; in 16 nobody could win it. Computers
  work towards its goal there too.
* **A note on New Game** when computers ignore the shuttles, which they do in a game that is not Rebalanced, as in the original.
* **The "Rebalanced" box will go away later** and stay only as a way to compare with the original game. So the rebalanced game is the
  game; the unticked one stays equal to the original and gets nothing new.

Confirmed by the user on 2026-12-23:

* **D2.** Each player has the whole cargo space of every flight. Sharing the space out between the players would make loading depend on
  the others, and one person against three computers would have a quarter of today's space.
* **D3.** A gift leaves at once and arrives at the start of next quarter.
* **D4.** Hard also gives people three quarters of the starting money, outside Mars Rescue. As first proposed (14 quarters for Mars
  Rescue, nothing else) it would have changed nothing in six of the seven missions.

Made by the plan and built as they stand. The user looks at them again at the end of the phase, with a recommendation for each (T12):

* **D1.** All rules go with the one check box "Rebalanced"; none gets a box of its own, because the box itself will go away. The review
  asks when, where the comparison with the original stays, and whether the growth box goes too.
* **D5.** What is left over after a full level counts for the next one. (The tool's model decided it by chance.)
* **D6.** A cost rises or falls in a quarter, never both: one draw decides.
* **D7.** The class texts come from the original's disk, not from the manual, and the 15 missing activity texts come with them.
* **D8.** The ore chain is always shown, with and without "Rebalanced": it changes no rule.
* **D9.** The difficulty does not depend on "Rebalanced" or on the computers' levels. The default is Normal, so an unticked game with
  Normal is the original.

Open, not built in this phase, for the same review:

* A fifth level of the computers, between Hard and Expert: it spends three quarters of its money per quarter (FINDINGS 9.10).
* Unpaid loans in the score: 1 point less per 10 mcr (FINDINGS 6.3).

## Run state (coordinator)

Updated 2026-12-23, after wave 5 (T10).

Waves: T0 done. Wave 1 (T1, T2) merged at 14f6067, wave 2 (T3, T4, T5) at b405048, wave 3 (T6, T7, T8, T2b) at 957be88, wave 4 (T9, T8b)
at 33aae2f, T6b at ced0719 and T6c at 840efbf; all six suites `Success!` (`$WORK/wave<k>-suite.log`, `wave4final-suite.log`,
`t6c-suite.log`). On 840efbf: `verify` PASS with 90 games, 1894 quarters, 85144 commands; lines a-f and h with the rules off = T0's
(`$WORK/t6c-merged-gate.txt`, g and i are new since T9; against `wave4final-gate.txt` only the verify line differs, as planned); replay line
unchanged; `balance.py --seed 1 levels` byte for byte `$WORK/wave2/levels.repay.txt`, so nothing after wave 2 moved a game without Shuttles.


Next: `$WORK/ram.sh`, then wave 6, `$WORK/launch.sh 11 12`: T11 (haiku) and T12 (sonnet) side by side, their facts are complete; merge, gate,
suite, section 5, then the review for the user. No question is open.

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | `$WORK/t0/baseline.md`; checksums `t0-gate.txt`, with the tool's models `t0/together-checksums.txt` |
| T1 | merged | 5c9418c | `play.rules`; the expected values are one table, `checks/ExpectedRules.hpp`; the tool's `toolModels` drops a model whose field is on |
| T2 | merged | 14f6067 | 49 new text rows (171); `q::oreChain`, `q_ore_chain` |
| T3 | merged | 19957f9, be6a30a, 2fe1cac, b405048 | game = the tool's model within 0.2 %; `settlement::levelCost`, `Technology::level_part` |
| T4 | merged | 5bedc0e | gate missed after 8 quarters, accepted (see T4 step 4); `first_operating_cost`, `first_purchase_price` |
| T5 | merged | a3c9e54 | lines a-i exactly the tool's models, also after the merge; `settleAds`, `Technology::ads_bought` |
| T6 | merged | 4f5cc7b, b3df186 | seats 24-29 % each at every level; also changed `balance/Sim.cpp` (3 lines: the tool's own New Game and Next Quarter make the flights); `freeTons`, `cargoOf`, `missionLoad`, `startShuttleQuarter` |
| T6b | merged | ced0719 | `researchLast` 4 / 6 / 9 of 8 / 16 / 24 quarters with Shuttles, `GOOD_SHUTTLES` in `balance.py`; every number is in its section |
| T6c | merged | 840efbf | plays the same games as the trial's `sim-clean`; one computer of three reaches the goal of Mars Rescue in 84 / 93 / 92 % (Normal / Hard / Expert), 98 / 99 / 98 % with `easy`, 20 / 38 / 48 % with `hard`; no expected value changed; also one sentence in the difficulty row of `port-gaps.md`; the tool of the merged code is `$WORK/t6c/sim-merged` |
| T7 | merged | 85e9320 | no order of the moves mattered, no extra rule needed; also changed `checks/q_research_rules.cpp` (one case plays with the option off) and one argument in `expert/Board.cpp`; `GameState::gifts`, `q_gifts`, `q_same_time` |
| T8 | merged | aca279c | money gate 100 / 92.5 / 64.6 % met; Mars Rescue misses its gate after the merge with T6, settled by T8b (section 3.6); also changed the port's `README.md`, `PLAYTEST.md` (items 32, 37), `Encyclopedia.cpp`, `balance.py` (one key); `state/Difficulty.hpp` |
| T2b | merged | 3507ab7 | `OreColony::station` |
| T8b | merged | 33aae2f | one gate number missed by one game of 240, accepted (T8b step 3); `policy.slack` 8 in Mars Rescue with Shuttles |
| T9 | merged | babf6ff, acf87f6 | levels with four seeds inside every margin (`$WORK/t9/levels-table.txt`); score 223.7 / 3140 / 6267, module types 6.3 / 10.4 / 10.7; `rulesOf` and `toolModels` are gone (3.1); also changed the use sites in `Strategist.{hpp,cpp}` and one line of `Opponents.cpp`; `measure-all.sh` changed and not yet run whole |
| T10 | merged | 29f1af0, 9070aa8 | FINDINGS section 11; `measure-all.sh` ran whole, no repair; no cell more than 5 points from 3.9, with Shuttles 1 point; seats 23.3 to 28.3 %, with 12,000 more games 25.2 to 26.4: chance; 9070aa8 is the coordinator's corrections (the persons of P14's table, the last seat, and the Experts' research length in 40 quarters, which stays: `$WORK/check/r40.*.txt`); raw output `$WORK/t10/` |
| T11, T12 | not started | - | their facts are written: `$WORK/facts/{common,t11.extra,t12.extra}.md` |

Worktrees and scratch: `../p14-wt/suite` (suite.sh). `$WORK/wave4/sim-final` is the balance tool of ced0719, `sim-merged` there that of
33aae2f, `wave3/sim-merged` that of 957be88; `sim-t6`, `sim-t7`, `sim-t8` there are the tasks' own. The scripts of the Mars Rescue gate and
of a person's wins there are `$WORK/wave3/{goal,person}.py`, of the seats `$WORK/wave4/seats.py`, of research lengths
`$WORK/wave4/research.py`; `$WORK/wave4/balance-p14-persons.py` is the balance tool's script with P14's persons, for the comparison of the
levels with Shuttles. `$WORK/keep-sides.py` resolves the conflicts of the shared places. `$WORK/t0/expert-knows/` may go after T10.
Subagents write scratch files only into `$WORK/t<n>/`: in the session's scratchpad two of them ran each other's scripts.

**The numbers of 3.9** are since wave 2 those of `$WORK/t0/expert-knows/table.txt`. T0's tool had played the models of the rules while the
game's Experts still planned with the old rules, so a good player won 34 % against them in 16 quarters; with Experts that know the rules,
as in the finished game, it is 14 %. The code of b405048 with the four seeds: `$WORK/wave2/levels-table.txt`, no cell more than 8 points
off; seed 1 is unchanged after wave 3.

**Normal repays before it buys** in every game, also without Shuttles and with "Rebalanced" off (user decision, 2026-12-23; section 5). It
moves the columns without loans and Normal's by about 1 point against numbers measured before b405048.

**Seats of four equal good players** in 16 quarters, 2,400 games: with ads 25.3 / 28.3 / 25.8 / 23.3 %, without 26.4 / 26.6 / 25.9 / 25.0 %
(ties count for each). Inside 25 ± 5, but with ads the last seat was low in all four seeds: T10 measures more games (its facts say how).

**The levels with Shuttles** on ced0719, seed 1, a good player against Normal / Hard / Expert, % (P14's table in brackets; there the
person sat in the first seat and took the room on the flights): 8 quarters 92 / 83 / 23 (84 / 69 / 25), 16 quarters 96 / 94 / 27 (93 / 84
/ 8), 40 quarters 100 / 100 / 40 (100 / 100 / 10), Dry Dock 81 / 64 / 39 (89 / 71 / 42), Lunar Base 62 / 46 / 24 (88 / 63 / 31), Space
Colony 60 / 44 / 36 (84 / 78 / 62), Mars Rescue in 32 quarters 22 / 27 / 22. P14's person, who researches 4 of 16 quarters, wins only 57 /
44 / 1 there now. So Lunar Base and Space Colony were harder with Shuttles than without against Normal and Hard (3.9: 91 / 82 and 86 /
82), and in Mars Rescue with Shuttles Normal computers were as hard to beat as Experts. T6c settles both. Files:
`$WORK/wave4/levels-shuttles.{final,p14-persons}.seed1.txt`.

**The playtest lines** of T6 to T9, T2b, T6b and T8b are in `$WORK/facts/t11.extra.md`; those of T1 to T5 are only in the report of the
session of waves 1 and 2 and must be added there before T11.

**The Expert check** (`q_expert_player`) takes 31 s since it plays 20 games in every row. On the code of wave 2 the Expert reaches its goals
in 35, 35, 38, 34, 39 and 40 of 40 games (rows in the order of the file): compare with these when a later rule makes it fail.
