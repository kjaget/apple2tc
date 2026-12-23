# P14: missing rules, the "Rebalanced" option, stronger computer players

Status (2026-12-23): written from the balance review in `decoded/eos/port/balance` (up to
eea76b5) and the user's decisions of 2026-12-23. In progress: see Run state at the end.

The review played thousands of games on the port's own rules. It found three rules the port left
out, module values that make one opening best in 99 % of the games, and computer players that a
careful person beats every time. This phase adds the missing rules (always on), a "Rebalanced"
check box on the New Game form (ticked by default) with new module values, and a level for each
computer player: Easy, Normal, Hard and Expert.

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent section 2, its own task section and the format sections its
**Reads:** line names.

## 0. What the review found that shapes this phase

* **Missing rules** (`balance/FINDINGS.md` section 6.1, evidence in 3.1-3.3): the port delivers
  cargo and places modules in ways the original refuses: without the technology, on a station
  outside Low Earth Orbit, on a Cargoliner in flight. With Shuttles on, it lets a module be
  bought and placed in the same quarter, so Shuttles make no difference.
* **Module values.** The Solar Collector (power 100) is the first purchase in 99 % of games.
  Power 60 and the other values of section 3.4 bring most other openings within 15 % of the best.
* **Computer players** never research at the end and never borrow. Three small changes make them
  much stronger; the balance tool measured them as `computer+last=N` and `computer+loans+last=N`.
  A person playing the known best strategy beats them in 100 % of 16-quarter games today, 96 %
  against Normal, 93 % against Hard and 24 % against Expert, the tool's strategist.
* **Trial of the three rules** (in a scratch copy, 2026-12-23): the build and the checks data,
  model, rules and replay pass with the replay line unchanged. These fail, as they should:
  the delivery and building rules: `q_advanced` (:87), `q_station_fields` (:79), `ui_advanced` (:116);
  the shuttle rule: `flow` (`01-place.pkeys`, `05-mission.pkeys`), `playable-rules` (:423),
  `q_advanced` (:123), `q_refusals`, `q_save_roundtrip` (:325), `q_shift_station` (:65),
  `q_station_fields` (:69), `ui_playthrough` (:73). No other check failed. A task may change an
  expected value only in the checks its section names.
* **Replay.** `13 cases, 212 pairs, 210 match, 55 known, 0 skip, 0 mismatch` stays unchanged
  through the whole phase: every new rule is either behind an option the replay leaves off, or
  touches no replayed step. This line is the gate.
* The balance tool's own check `verify` (30 games, 604 quarters, 36,448 commands today) compares
  the simulator with the real `Game`; it stays green after every task.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline: build, 8 checks, replay line, balance tool, counts | haiku | - | 1, alone |
| T1 | Delivery and building rules; a completed Space Hospital counts as Hospital modules | sonnet | T0 | 1 |
| T2 | A debt or a technology level at its limit stops there instead of failing or wrapping | sonnet | T0 | 1 |
| T3 | "Rebalanced" option: module values, Mars Rescue 16 quarters, market floor | sonnet | T0 | 1 |
| T4 | Shuttles on: modules only from this quarter's shuttle load, with hints on screen | sonnet | T1 | 2 |
| T5 | Computer levels Easy, Normal, Hard; a level for each computer on New Game | sonnet | T3 | 2 |
| T6 | Move the strategist into `game/opponents/expert/`, shared with the tool | sonnet | T3 | 2 |
| T7 | Computers obey the shuttle rule (Rebalanced and Shuttles on) | sonnet | T4, T5 | 3 |
| T7b | Each computer looks at the shuttle schedule itself (added after wave 3) | sonnet | T7, T8 | 4 |
| T8 | The balance tool plays the new rules, options and levels | sonnet | T5, T6 | 3 |
| T9 | Expert computer players in the game | opus | T6, T8 | 4 |
| T12 | Normal and Hard work towards the goal in missions 1, 3, 4 and 5 (added after wave 2) | sonnet | T9 | 5 |
| T10 | Expert with Shuttles on | opus | T7b, T12 | 6 |
| T10b | Computers that take the Expert's turn build at once in a game that is not Rebalanced (D2; added after T10) | sonnet | T10 | 6 |
| T11 | Close: README, PLAYTEST, KB rows, tool docs, exit counts | haiku | all | 7 |

Why these models. T0 and T11 run fixed commands and make listed edits: haiku. T1-T8 and T12 change
rules and code inside a frame the format sections fix, but judge which check changes a rule
calls for: sonnet. T9 and T10 are open-ended: the strategist was written for a tool that
controls a whole game, and must become a player inside the game that is saved, repeatable and
never breaks a turn; T10 designs a cargo plan a quarter ahead. Nothing but play quality can
judge the design: opus.

For the coordinator:

* **Memory.** Parallel worktrees have crashed this machine three times; the Windows host's free
  RAM is the real limit. At most 3 subagents at once. T0 runs alone. Before each batch and each
  suite run `$WORK/ram.sh`; under 30 (GB), do not start: ask the user. The suite runs alone.
* Scripts in `$WORK` (copied from P13): `launch.sh <n>..` (worktree, prompt; facts from
  `facts/common.md` and `facts/t<n>.extra.md`), `merge.sh <n>..` (cherry-pick; stops when a
  commit touches a file with uncommitted changes in the main tree), `suite.sh <name>` (full build, `run-checks.sh`
  and the suite in the clean worktree `../p14-wt/suite`).
* **The balance gate.** After each merged wave, build the tool in the main tree
  (`python3 $PORT/balance/balance.py build`, in an 8G scope), run `verify`, and run the eight lines of
  `$PORT/balance/scenarios/same.txt` one at a time through `play 30 | md5sum`. Compare with the
  table of section 3.6 and explain every changed line by a rule of this phase. A change that no
  rule explains is a stop.
* `$PORT/balance/scenarios/same.txt` holds one checksum for the whole file. T8 writes the new
  one; if T7 merges after T8, recompute it once and commit that one line (`eos port: checksum
  after the computers' shuttles (P14 T8)`), saying in Run state which line of the file changed.
* Files shared inside a wave, different functions or sections: T1, T2, T3 `port-gaps.md` (one row
  each); T5, T6 `CMakeLists.txt` (source lists). Keep both sides of a conflict there; any other is a stop.
* The seven changes named in section 6 are phase P15. If a task's result bears on one of them, put it in
  Run state; do not build it.
* The user may play the game while the phase runs. Commits of another session are legitimate and
  never rewritten.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use `git add -A`,
   `git add .` or `git commit -a`. Run `git status --short` before committing.
2. Change files only under `decoded/eos/port/` and `decoded/eos/kb/notes/`. Do not change `tools/`,
   `tests/`, `lib/` or `include/`. If a general tool lacks something you need, stop and report.
3. The port stays standalone: no file under `$PORT` may use a path outside `$PORT` at build or
   check time. KB references in comments are text and allowed. Port code is C++17, `.clang-format`
   (run `git clang-format` on your staged files only), no `assert(`: checks use `EOS_REQUIRE`.
4. Layers: `model/`, `state/` and `game/` include nothing of `frontend/`, `app/`, `balance/`, ImGui or SDL
   and do no file I/O; `app/` includes nothing of `frontend/` or ImGui; only `frontend/host/`
   includes SDL. `frontend/` holds no game rule. `balance/` may use everything in `game/`.
5. Python is 3.10 standard library. A script that writes a file writes the same bytes when run twice.
6. Every EOS fact you write in code, a KB row or a note has evidence (a command, a run with its
   command line, a KB note and section, or `file:line`) and a confidence (`observed`, `static`,
   `inferred`, `hypothesis`). A rule this phase adds on purpose is a "deliberate difference (user
   decision, 2026-12-23)" in `$KB/notes/port-gaps.md`, in the wording of the rows there.
7. Every check your task names must pass after your change. Never delete or weaken an assertion. An
   expected value may change only in the checks your task names and for the reason it gives; give one
   line of reason per changed value. Rewriting a check to call a renamed function is not a changed value.
8. Read only the files and sections in your **Reads:** line, the files you edit, and what `grep` shows of
   the uses of a name you change. Never read `docs/plans/`.
9. Memory: every cmake, ninja, compiler, check and simulator command runs inside
   `systemd-run --user --scope -q -p MemoryMax=8G -p MemorySwapMax=0 <command>`, one at a time.
   Configure once with `cmake -G Ninja -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug -DEOS_BUILD_APP=OFF`,
   then `ninja -j6 -C cmake-build-debug <targets>` with explicit targets only (`ninja -C
   cmake-build-debug -t targets all | grep -o '^eos-[^:]*'`). Never bare `ninja`. Only when your task
   says to build the application: `cmake -G Ninja -B cmake-build-app -DCMAKE_BUILD_TYPE=Debug
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src` (read-only
   there), then `ninja -j6 -C cmake-build-app eos-modern`. The balance tool: `python3 $PORT/balance/balance.py build`
   (Release, into `$PORT/balance/build`). A command that dies with no output has hit the cap: report it, never raise the cap.
10. Run only the checks your task names: `$PORT/checks/run-checks.sh cmake-build-debug <names>`, the
    simulator's `verify` and lines of `same.txt` where your task says so, and `git diff --check`. Never run
    `tests/run-tests.sh`. Do not launch subagents.
11. Port model, not memory image: records use named, typed fields; never add an offset constant into an
    opaque byte array. Saves may change freely: no version bump, no migration.
12. Stop and report instead of improvising when: evidence is missing or conflicts; a choice is not fixed by
    your task or a format section; you need to edit a file your task does not cover; a named check fails for
    a reason outside your change; a measured result is not what your task expects.
13. Paths: `$ROOT` = your worktree root; `$PORT=$ROOT/decoded/eos/port`; `$KB=$ROOT/decoded/eos/kb`;
    `$WORK=/home/ubuntu/eos/p14-work` (scratch, never committed; use `$WORK/t<n>/`). In your report
    give the check result lines, the counts asked for, each changed expected value, and a line for the
    playtest list (`$PORT/PLAYTEST.md`) describing what a person should see.

## 3. Formats

### 3.1 Delivery and building rules

Always on, in every mission, with and without Rebalanced. Low Earth Orbit is planet
`constants::kNewStationPlanet`, body `constants::kNewStationBody`, where every new station starts.

* **`Deliver`** (from cash or ready stock, `planDelivery` in `game/commands/Stations.cpp`): the player
  needs the module's technology (the test of `checkPlaceModule`), text "Technology level not reached";
  the source station must be in Low Earth Orbit, text "Deliver from Low Earth Orbit; elsewhere cargo goes
  by Cargoliner or Explorer". `DeliverPlaced` is unchanged: a Cargoliner or Explorer at rest delivers anywhere.
* **`PlaceModule`**: only on a Free Form or modular station in Low Earth Orbit, not on a Cargoliner
  (class 7), not in flight. Texts: "Only stations in Low Earth Orbit can be built up", "No modules can be
  placed on a Cargoliner", "Cargoliner in flight" (exists as `kInFlight`).
* **`ChangeUse`**: refused in flight, text "Cargoliner in flight".

Evidence: `$KB/notes/stations-advanced.md` "Tools-menu station rows" (op 31 slot 9, `$AB2C-$AB88`: Place Mod
only in Low Earth, never for class 7; an incomplete advanced station's Place Mod is the direct delivery) and
S8 (in flight no grid cell can be selected); `$KB/notes/construction.md` R3 (the module list needs the
technology), R7. Each test is one function used by the check command and the command, so a greyed button
and the refusal say the same.

### 3.2 The shuttle rule

With Shuttles on (`state.play.shuttles`), a module can only be placed or delivered from ready stock: what a
shuttle brought this quarter (`Player::ready_stock`, filled by `settlement/Deliveries.cpp` from flights loaded a
quarter earlier, emptied at each quarter end). Refusal when none is ready: `kNoneReady` ("None ready on
shuttles"). Nothing can be placed in quarter 1 of a new game. A module left unplaced at the quarter end is lost,
as today. A computer that loads looks at the schedule once in its turn, and that look adds its own flights, as
each person's first look in a quarter does (`$KB/notes/activities.md` R7; T7b, added after wave 3).
For computers, at every level, the rule holds in a Rebalanced game only (D2). In any other game with Shuttles on they build at once, as the
original's do; so does a computer that takes the Expert's turn (T10b), although it otherwise plays by the rules for a person.
With Shuttles off nothing changes: buying places at once. Original: op 65 and 66 pay at loading time
(`$KB/notes/activities.md` R7, R8), and the module list shows "0 Ready on shuttles" (`$D8AE-$D8E8`, `$D902`,
images `I0039ceb5`, `I00980901`).

### 3.3 Levels of the computer players

`PlayerSetup.level` (`ComputerLevel`: `kEasy`, `kNormal`, `kHard`, later `kExpert`; default `kEasy`; ignored for a
person), saved per player in `PlayMetadata`. Independent of Rebalanced. `playComputerTurn(state, p, rng)` stays the
Easy turn, byte for byte as the replay tests it; a new function runs a turn at a level:

* L = `state.mission.quarter_limit`. When it is 0 (no time limit), Normal and Hard play as Easy.
* N = L * 35 / 100 in integer division (8 → 2, 14 → 4, 16 → 5, 40 → 14), and research = L < quarter + N.
* **Hard**, before the turn, while quarter + 2 < L: borrow the whole loan room (`finance::lastQuarter(state,
  p).loanRoom`, through the same finance rule as a person's loan).
* **Normal and Hard**: the Easy turn with the same random draws; then every module of types 9 to 26 on
  its stations is set to research when `research`, else to commerce, and each station is recounted
  (`commands::gridChanged`); then every research goal is Enhancement where fewer than 5 of the type are in
  research, else Breakthrough.

The exact reference is `playComputer` in `$PORT/balance/Sim.cpp` with the tweaks `loans` and `researchLast`: the level
must give the same state as that code, draw for draw.

**In the missions with a goal** (1, 3, 4 and 5: `expert::missionGoal(mission)` is not empty) Normal and Hard play
instead as the Expert does (3.5; added after wave 2, user's decision of 2026-12-23), with its policy, one or two
habits and its saved memory, and with two limits. From quarter 2 on, once it has taken its savings out, the
player puts half of its cash back into savings (`Policy::spend` 0.5) and leaves it there until the next quarter.
Normal also takes no loans (`Policy::borrow` false). A turn that fails is played as the level's turn above. Until
T12, and with Shuttles on until T10, they play the turn above in these missions too.

### 3.4 Rebalanced values

`$PORT/state/Rebalanced.{hpp,cpp}`: `void applyRebalanced(GameState &)`, called in `game::setupGame` right after the
record is loaded and in `read_state` (`state/serialization.cpp`) before the saved prices are read, when
`play.rebalanced`. Only these fields change; everything else of the record stays:

| No. | Module | Changes (`purchase_price`, `base_charge` in mcr; `life`, `galley_gym`, `power`; technology need) |
| --- | --- | --- |
| 5 | Life LH2 | need A30 |
| 9 | Solar Collector | power 60 |
| 10 | Energy Platform | price 26, charge 26, need A30 |
| 11 | Chemical Lab | price 22, life -2, gym -2 |
| 12 | Space Telescope | price 30, life -3, gym -3 |
| 13 | Weather Center | price 19 |
| 14 | Computer Lab | price 35, life -3, gym -3 |
| 15 | Communications | price 38, charge 18 |
| 16 | Deep Space Relay | price 36, charge 33, need A30 |
| 17 | Resource Platform | price 22 |
| 18 | Forestry Lab | charge 11, need A30 |
| 19 | Agriculture Lab | price 48, charge 44, life -3, gym -3, power -25, need A30 |
| 20 | Biology Lab | need A30 |
| 21 | Pharmaceutic Lab | price 34 |
| 22 | ShuttlePort | price 74 |
| 23 | SpaceTug | price 20, charge 21, need A50 |
| 24 | Space Alloys Lab | need A60 |
| 25 | Fabrication Lab | price 35, charge 33, life -3, gym -3, need A50 |
| 26 | Building Platform | price 30 |

A need of A30 means `prerequisite_letter` 'A', `prerequisite_number` 30 (the technology stays). Operating costs do
not change. Mission 3 (Mars Rescue): `mission.quarter_limit` 16 instead of 14; its briefing line then names the new
end date ("by Spring 2000" instead of "by Fall 1999"), computed with `queries::missionEnd`, not typed in.
**Floor**, with the technology growth option (`play.own_technology_spread`), not with Rebalanced: at the end of the
step in `settlement/Technologies.cpp`, for each technology with `demand` < 1000 and `growth_factor` < 10100:
`growth_factor = min(growth_factor + 260, 10100)`. It mirrors the original's brake above `$2B00` and makes a falling
technology turn upward again.

### 3.5 Expert players: state, limits, fallback

The strategist (`Strategist`, `Missions`, `Layout`, `Board`, today in `$PORT/balance`) is the only copy of the code,
in `$PORT/game/opponents/expert/`, namespace `eos::game::opponents::expert`; the balance tool uses it from there. A
struct `Rules` holds the rule switches it reads (`adCap, adCost, adSum, fairGoals, levelCap, levelGrowth,
levelFree, together, triesCap`; T10 removed `shuttles`, the board reads `state.play.shuttles`); the tool's `Experiment` extends it. In the game:

* Habits are drawn when a game with an Expert starts, after every draw New Game makes today, and are saved per
  player together with the three memory numbers (deadline, expected, reinvested; fixed-point integers).
* A turn: rebuild the strategist from the state with `recall`, plan from the figures of the last quarter end
  (`together = 2`), and play through the game's commands as a person would, on a copy of the game. No quarter-1
  bonus and no 7 % interest. Horizon: the mission's limit, else 100 quarters (measured 2026-12-23: Dry Dock the same
  as with 40, Lunar Settlement built in 98 % of games by quarter 49 against 95 % by quarter 37).
* An exception or an invalid state: that turn is played as Hard on the original state, and counted; the checks require
  the count to be 0.
* Next Quarter after a save and a load gives the same state as without them.
* As built by T9 (22b4d1c): `playExpert` in `Opponents.cpp` lets the strategist plan the turn on a copy of the state, then plays the noted
  commands through the game's own `Controller` on a second copy, in which the player is a person on turn (`Game::turnOf`). A refused command
  is a failed turn. The Hard turn that replaces it leaves the Expert's stations alone, so that the next turn can be the Expert's again.
  `GameState::ExpertMemory` (`state.play.experts`) holds the habits, the three numbers in millionths, the count of a habit's opening
  purchases and of the failed turns. `startExperts` draws the habits at New Game.
* With Shuttles on, as built by T10 (4ddb236): the turn looks at the schedule, places what the shuttles brought (`receive`), then plays the next one to
  three quarters ahead on copies of the game with the free room of their flights as the limit, and loads what those turns bought and could place
  (`loadShuttles`; policy key `ahead`). The state holds what was loaded, not what for: the places are found again when it arrives. In the missions with
  a goal freighters gather the cargo (`shipCargo`). `computersSeekGoal(mission, shuttles)` says where computers work towards the goal: not in
  Mars Rescue with Shuttles on. The tool's simulated persons play the same turn.

### 3.6 The balance gate

`$PORT/balance/build/balance/eos-balance-sim play 30 < FILE | md5sum`, where FILE holds one line of
`$PORT/balance/scenarios/same.txt`. Left: the port as at eea76b5. Right: with the values of 3.4, the floor
and 16 quarters for mission 3, as the tool's own rule changes gave them on 2026-12-23.

| Line | At eea76b5 | With the values of 3.4 | After wave 1 (6d6a752) |
| --- | --- | --- | --- |
| a | e58d7fc367289831ad8a95aff5d6f4c0 | 360700b7eed100388a53f1af9ddfea3f | 1f1971c0af41419b5e307afdab311303 |
| b | a71ff42d5266b9373fa618a9ad0a5d05 | 631bbc75e01bf0401735f86841525aed | 00ab459cd21b25bec40d6473da31696e |
| c | 0d0101ef073761e47323fa36c86d9ea8 | 1079d241ec1c566ba1da9064906ec848 | a1ba5c4a8c7dfeeaf24082a7bc76c1a8 |
| d | 0a1556f3c2621b9c02f222603e7d29c2 | 55cc695d3985efe76f7c6684132896de | 35d342cab620c8d56125cf1a9d9a7d78 |
| e | 200711f264683b0cbd104b50dc3a418e | 45cab874f76a914a12be46afd496740b | 7295e329e772f7c5e42a08cf517431f4 |
| f | dd1e77f608b0acc39ec5bb71cbce6e1a | a70f03420c251656f66e0d3a0383e9b2 | 588a50f8b3a1196ed537a85f0effd653 |
| g | c8621fafd6ce63e4e4b3c3157ce64d39 | 99dc78884a787211435036893aff8336 | a5ae281d2a12b4cbb6ee0486dbf907df |
| h | f17931564061d2c7875728d0a6786376 | d3702193b2249d245e44e5bc78a90630 | c719a99aeedcd420fe2523907ad51eb9 |

Expected changes by this phase: the floor of 3.4 any line (the tool plays with the growth option on), the Hospital count of T1 lines d and e
(Mars Rescue is won with a Space Hospital), the level limit of T2 only line h, the delivery and building rules of T1 any line whose simulated
player broke them. The tool sets every mission to Shuttles off, so T4 changes no line.

Measured after wave 1 with scratch builds (added after the review): the floor changes all eight lines; without it a, b, c, f, g, h have
the left column and d, e the values of T1 alone. With the values of 3.4 (and line h without `rule.market_floor:100`) a, b, c, f, g, h have
the right column, d 863d765ffa46931250bb461ea5eeb4d1 and e 6a9bca5e63e32e553851197541214adc;
without the Hospital count too, all eight have it. T2 and the delivery and building rules change no line. The whole file gives
487e86fd2ab155f3137ba2db799e0bfb. Wave 2 (91a8ffe) changed no line. After wave 3 (e22b41f) the tool plays with Rebalanced: a, b, c, g, h have
the right column, d and e the values just named, f (now `shuttles=1`) 62036a3bcb49c3c7e7bfe97ee6418bf8, the whole file
a4758b47c5e4c9dadd1e704e64717d01. Wave 4 (c2e8d16) changed f to b8baa32753d61c9d36038f6a8f6ed656 (T7b) and so the whole file to
81e868225336f2604627f67b0136a804, no other line. The values with the option are in
`/home/ubuntu/eos/p14-work/wave1-v2-rebalanced-gate.txt`; T8 meets them when `rebalanced=1` becomes the tool's default.

## 4. Tasks

### T0 (haiku): baseline

**Reads:** `$PORT/README.md` (the checks); `$PORT/balance/README.md` (commands); section 3.6.

1. In the main tree: configure and build the check targets and `eos-balance-sim` (`python3 balance.py build`), each in an 8G
   scope. Run the 8 checks, `verify`, and the eight lines of `same.txt` one at a time.
2. Write `$WORK/t0/baseline.md`: the 8 check lines, the replay line, the `verify` line, the eight checksums beside the
   left column of 3.6, the number of `*.cpp` and `*.hpp` lines in `game model state app frontend` and in `balance`.

**Checks:** all 8 pass; replay `13 cases, 212 pairs, 210 match, 55 known, 0 skip, 0 mismatch`; the checksums equal
the left column (stop if not). **Commit:** none.

### T1 (sonnet): delivery and building rules

**Reads:** section 3.1; `$PORT/game/commands/{Stations,Placement}.cpp` and `Common.hpp`; `$PORT/frontend/screens/StationPanel.cpp`
and `StationBuilder.cpp` (where they grey a button); `$PORT/checks/{q_advanced,q_station_fields,ui_advanced,q_winner}.cpp`;
`$KB/notes/stations-advanced.md` ("Tools-menu station rows", S8) and `$KB/notes/construction.md` (R3, R7).

1. The rules of 3.1, each test shared by `check...` and the command. The screens grey the button with the same text.
2. A completed Space Hospital (class 8) counts as 24 Hospital modules (type 27) in `updateCounts`
   (`Placement.cpp`), 12 of them in research, as op 49 does (`$E30D-$E336`, construction.md R7); recount after
   `Deliver` and `DeliverPlaced` complete a station. The Station panel shows nothing extra.
3. Checks: a case in `q_station_fields` or a new `q_building_rules` for each rule of 3.1 (allowed and refused, text)
   and for the Hospital count. Where an old case breaks a rule, set the technology levels or the place the way
   `q_winner.cpp` does (save, change the bytes, load), keep the case, and give the reason.
4. A row in `port-gaps.md` for the rules (evidence as in 3.1).

**Checks:** all 8 names; changed values only in `q_advanced`, `q_station_fields`, `ui_advanced` (reason: the rule);
`verify`; lines a-h of `same.txt`: the report names each changed line and, for a line other than e, the first command
of one game that the new rule refuses.
**Files:** those of the Reads line and the new check with its CMake line. **Commit:** `eos port: delivery and building rules of the
original (P14 T1)`.

### T2 (sonnet): limits instead of errors

**Reads:** `$PORT/game/settlement/{Accounts,TechnologyLevels}.cpp`; `$PORT/model/Megacredits.hpp`; `$PORT/game/finance/{Finance,LastQuarter}.cpp`;
`$PORT/frontend/screens/ActivityPanel.cpp` (`levelText`, `levelColour`) and its uses (`grep`); `$PORT/checks/q_finance.cpp`;
`$KB/notes/turn.md` 4.3 steps 1 and 10.

1. **Money.** `accounts` returns an error when a debt or savings outgrow `Megacredits`, and Next Quarter is then refused
   for good. Instead the amount is held at the largest value `Megacredits` can hold. The figures of last quarter,
   the loan limit and the score must still be computed without an error: check every place that adds these amounts, and
   hold it the same way.
2. **Levels.** The letter of a technology level is one byte and wraps after 255 (`TechnologyLevels.cpp`). A level that would
   pass letter 255 is held at letter 255, progress 99. The original does not stop it there (`$EC24-$EC57`); say so
   where the code is commented.
3. `levelText` writes a letter past 'Z' as "Z+3 45" (letters past Z, then the progress), never another sign.
4. Checks: a game with a debt at the largest amount plays four quarters (write the save's bytes as `q_winner.cpp` does); a level at letter 255
   progress 99 stays there after a quarter with Breakthroughs; `levelText` for 'A', 'Z', '[' and letter 255.

**Checks:** all 8 names, no other changed value; replay line unchanged; `verify`; lines a-h: only h may change (its
games reach high levels), else stop.
**Files:** those of the Reads line and the checks they need. **Commit:** `eos port: debts and levels stop at their limit (P14 T2)`.

### T3 (sonnet): the "Rebalanced" option

**Reads:** sections 3.4 and 3.6; `$PORT/state/{State.hpp,State.cpp,serialization.cpp}`; `$PORT/game/Setup.cpp` and `game/Game.hpp`
(`SetupGame`); `$PORT/game/settlement/Technologies.cpp`; `$PORT/game/queries/{Texts,Calendar}.{hpp,cpp}`; `$PORT/frontend/UiState.cpp`
(`newSetupForm`, `setupGameOf`) and `screens/NewGameSetup.cpp`; `$PORT/checks/{q_setup,q_save_roundtrip,q_technology_spread}.cpp`;
`$PORT/balance/Sim.{hpp,cpp}` (`newGame` and the module changes) for step 5 only.

1. `SetupGame.rebalanced` (at the end, default false), `PlayMetadata.rebalanced`, saved after `own_technology_spread`.
   `applyRebalanced` as in 3.4, with one table in `state/`; `game/` and `frontend/` do not know the values.
2. New Game form: a second check box "Rebalanced modules and Mars Rescue in 16 quarters" under "Changed from the original",
   ticked by default, with a tooltip of one line. It is independent of the growth check box.
3. The floor of 3.4 (growth option only). The replay plays without the option, so its line must not change.
4. Mars briefing: `missionBriefing` takes the game or the setup form's choice, and its line about the date uses the mission's
   real end. No other briefing names a changed date (check the texts of all missions).
5. Gate, in your worktree only and not committed: a scratch build of the balance tool whose `newGame` sets
   `rebalanced` and makes none of its own module, floor or Mars changes for lines a-h (line h also has
   `rule.market_floor:100`: drop it, the game does it now). All eight checksums must equal the right column of 3.6.
   A difference is a wrong value or a wrong place in the setup: find it, do not explain it away.
6. Checks: `q_setup` (both ways: with the option the 19 modules and the limit have the new values, without it the record's);
   `q_save_roundtrip` (a rebalanced game saves and loads equal, prices that rose since included);
   `q_technology_spread` (the floor: below 100.0 a falling technology turns upward; at 100.0 and above nothing changes; without the option
   nothing changes); the Mars briefing with and without the option.
7. Rows in `port-gaps.md`: Rebalanced and the floor.

**Checks:** all 8 names; the gate of step 5; replay line unchanged. No other changed value.
**Files:** those of the Reads line except `balance/`, and `CMakeLists.txt`. **Commit:** `eos port: "Rebalanced" option with new
module values (P14 T3)`.

### T4 (sonnet): the shuttle rule

**Reads:** section 3.2; `$PORT/game/commands/{Placement,Stations,Activities}.cpp` and `Common.hpp`; `$PORT/game/settlement/Deliveries.cpp`;
`$PORT/frontend/screens/StationBuilder.cpp` (lines 200-230, 750-790), `StationPanel.cpp` (`drawDeliver`), `Shuttles.cpp`;
`$PORT/checks/flows/{01-place,05-mission}.pkeys` and `eos_flow_check.cpp` (how a flow sets Shuttles); the failing
places of `playable_rules_check.cpp`, `q_advanced.cpp`, `q_refusals.cpp`, `q_save_roundtrip.cpp`, `q_shift_station.cpp`,
`q_station_fields.cpp`, `ui_playthrough.cpp`; `$KB/notes/manual-rules.md` rows HA24, HA26, HA27.

1. The rule of 3.2 in `checkPlaceModule`/`placeModule` and in the delivery test, so that a greyed button and the refusal agree. The
   Station Builder and the Station panel choose "from ready stock" when Shuttles is on.
2. Hints: with Shuttles on, the inspector and the Deliver row say where modules come from, in one line: "Load it on the
   Shuttles page this quarter; it arrives next quarter." The Shuttles page says that what it brings must be placed in
   the quarter it arrives. No other text changes.
3. Checks: where a check only needs a module on a station, start its game with Shuttles off (reason: the rule). `ui_playthrough`
   and `05-mission.pkeys` keep Shuttles on and play it: load, next quarter, place. A new case: a module
   bought and loaded in one quarter is placed the next and lost if it is not; nothing can be placed in quarter 1.
4. `manual-rules.md`: HA24, HA26, HA27 get the result for the port and their evidence (the original's side stays as it is
   known). A row in `port-gaps.md`.

**Checks:** all 8 names; changed values only in the checks of the Reads line, each with its reason; replay line and lines a-h of
`same.txt` unchanged. **Files:** those of the Reads line. **Commit:** `eos port: with Shuttles on, modules come by shuttle (P14 T4)`.

### T5 (sonnet): levels of the computer players

**Reads:** section 3.3; `$PORT/game/Game.hpp`, `game/Setup.cpp`, `game/Quarter.cpp`; `$PORT/game/opponents/Opponents.{hpp,cpp}`;
`$PORT/state/{State.hpp,serialization.cpp}` (`PlayMetadata`); `$PORT/game/finance/{Finance,LastQuarter}.hpp`; `$PORT/frontend/UiState.cpp`
and `screens/NewGameSetup.cpp` (`drawSlot`); `$PORT/checks/{q_setup,q_save_roundtrip,q_computer_player}.cpp`; `$PORT/balance/Sim.cpp`
(`playComputer`, `Board::bank`) for step 4 only.

1. `ComputerLevel`, `PlayerSetup.level`, `PlayMetadata` per player, saved; a level for a person is ignored and saved as
   `kEasy`. `nextQuarter` calls the turn at the player's level (3.3).
2. New Game: a slot that is a Computer shows its level (Easy, Normal, Hard); a new Computer slot is Normal. Below the
   slots, in missions 1, 3, 4 and 5: "Only Expert computers work towards this mission's goal." (T9 adds Expert; until
   then "Computers do not work towards this mission's goal."). In missions without a time limit: "Without a time limit,
   Normal and Hard play as Easy."
3. The checks call `playComputerTurn` as the replay does; it must not change.
4. Gate, in your worktree only and not committed: build the balance tool with `playComputer` calling the game's level turn for
   `computer+last=N` and `computer+loans+last=N`; `play 30 | md5sum` for each of these lines must give the value of
   the unchanged tool (in brackets, from 6d6a752, after wave 1):
   `name=n8 mission=0 games=60 p0=research=2 p1=computer+last=2 p2=computer+loans+last=2 p3=computer` (d51c4d7d3ff2e7410c9285da40512760),
   `name=n16 mission=2 games=60 quarters=16 p0=research=4,plan=0/8 p1=computer+loans+last=5 p2=computer+last=5 p3=computer+loans+last=5` (11cea2e09fc8b90c4052c220b47436b9),
   `name=mars mission=3 games=20 p0=goal=mission,grow=3 p1=computer+loans+last=4 p2=computer+last=4 p3=computer+last=4` (641dbfcc7e2ceb914dadd981b8cca5c7),
   `name=life mission=6 games=20 quarters=40 p0=research=22,plan=0/8 p1=computer+loans+last=14 p2=computer+last=14 p3=computer+loans+last=14` (93dadbfe5f044226d8e345cd7b5ead9e).
5. Checks: the level survives a save; New Game sets Normal for a Computer; a Hard computer takes the loan room before the last
   three quarters and not after; a game without a limit: Normal and Hard give the Easy state.

**Checks:** all 8 names, no other changed value; replay line unchanged; the gate of step 4 (give the four checksums).
**Files:** those of the Reads line except `balance/`, and a row in `port-gaps.md`. **Commit:** `eos port: computer players Easy, Normal and Hard (P14 T5)`.

### T6 (sonnet): one copy of the strategist

**Reads:** `$PORT/balance/README.md` (the players); `$PORT/balance/{Sim,Strategist,Layout}.hpp`; `$PORT/balance/{Main,Missions,Layout,Strategist,Sim}.cpp`;
`$PORT/balance/CMakeLists.txt`, `$PORT/CMakeLists.txt`; section 3.5 (first paragraph only).

1. Move `Strategist`, `Missions`, `Layout` and the `Board` with the helpers it needs from `Sim` (`technologyLevel`, `placeOf`,
   `flightQuarters`, `adStrengths`, `levelCost`, `climb`, `fairEnhancements`, `usePercentStep`, the random source for `measureFinds`)
   into `game/opponents/expert/`, namespace `eos::game::opponents::expert`; the core library builds them. Rename a file that would hide
   another (the strategist's `Missions` is about its mission goals). No behaviour changes.
2. The strategist reads its rule switches from `expert::Rules` (the fields of 3.5, with the values of today's rules as defaults); the
   tool's `Experiment` extends it. `game/` does not include `balance/`. The Board stays the tool's window onto a whole game:
   T9 decides how the game uses it, so change no more of its interface than the move needs.
3. Comments say what the code is for in the game ("the Expert computer player") and in the tool ("the simulated person").

**Checks:** all 8 names, no changed value; `verify`; `play 30 < same.txt` gives the checksum of the unchanged tool, 487e86fd2ab155f3137ba2db799e0bfb
(the comment in the file still names the one of eea76b5; T8 rewrites it);
`git diff --stat` shows moves (`git diff -M`).
**Files:** `game/opponents/expert/*`, `balance/*.{hpp,cpp}`, the two CMake files. **Commit:** `eos port: the strategist moves to game/opponents/expert (P14 T6)`.

### T7 (sonnet): computers obey the shuttle rule

**Reads:** section 3.2; `$PORT/game/opponents/Opponents.{hpp,cpp}`; `$PORT/game/activities/ShuttleSchedule.{hpp,cpp}`,
`game/settlement/Deliveries.cpp`; `$PORT/game/commands/Activities.cpp` (`openShuttles`, `loadShuttle`); `$PORT/checks/q_computer_player.cpp`;
`$KB/notes/opponents.md` section 3 and `$KB/notes/activities.md` R7-R9.

With Rebalanced and Shuttles on, a computer builds its plan with what the shuttles brought, and loads the next modules
a quarter ahead. In every other game it ignores the shuttles, as in the original (the replay tests that).

1. Before anything else in its building step, place the next modules of the plan of the station it is building from ready
   stock, without paying again; at the plan's end go on to the next slot. A station with nothing placed yet and no plan
   chosen gets its record and plan as today.
2. Schedule the flights of the coming quarter if nobody has looked at them yet (`scheduleShuttleFlights`, the first look as a
   person makes it). Then load the next modules of the plan, in order and never past its end, each on the flight launching next
   quarter with the least free space that still takes it, paying at loading time as a person does; stop at the first
   module that no flight takes or the cash cannot pay.
3. The levels of T5 keep their other parts. The random draws of a turn without the rule stay as they are; where the rule
   needs none, draw none.
4. Checks (`q_computer_player` or a new `q_computer_shuttles`): with the rule, in 20 games of 16 quarters of mission 2 with
   three computers, no computer ever places a module that was not ready that quarter, every plan is finished or still
   growing at the end, and no computer's ready stock is lost for the same reason twice in a row; without Rebalanced
   the state is byte for byte the one of the old code. Report the mean number of modules a computer placed per quarter
   with and without the rule.
5. A row in `port-gaps.md`; the `opponents.md` paragraph on the shuttles, if it has one, gains the port's difference.

**Checks:** all 8 names; replay line unchanged. **Files:** those of the Reads line and the new check. **Commit:** `eos port: with Rebalanced, computers
use the shuttles too (P14 T7)`.

### T7b (sonnet): each computer looks at the shuttle schedule (added after wave 3)

**Reads:** section 3.2; `$PORT/game/opponents/Opponents.{hpp,cpp}` (`loadPlan`, `buildFromShuttles`); `$PORT/game/activities/ShuttleSchedule.{hpp,cpp}`;
`$PORT/checks/q_computer_shuttles.cpp`; `$KB/notes/activities.md` R7; `$PORT/balance/FINDINGS.md` sections 6.1 and 10; `$PORT/balance/scenarios/same.txt`.

T7 lets a computer make flights only when nobody has looked at the schedule in the quarter. A person who opens Shuttles has
looked, so three computers share what one person's flights have left, and a person wins 96 to 100 % against every level. In the original
every person's first look in a quarter adds that person's own flights (R7, observed). A computer that loads now does the same.

1. `loadPlan` always calls `scheduleShuttleFlights` (it runs at most once in a turn); a computer with nothing left to build makes no
   flights. The comments there and in `Opponents.hpp` say so. Nothing else in a turn changes, and in a game without
   Rebalanced or without Shuttles no draw and no byte changes.
2. `q_computer_shuttles` also requires that each computer that loads adds flights while the list has room (`kMissionCapacity`). A trial on
   2026-12-23 printed 4.45 modules per computer and quarter, and loading stopped by cargo space 208, cash 695 and plan end 57 times.
3. The row "the computer players obey the shuttle rule" of `port-gaps.md` and T7's sentence in `opponents.md` section 3 say that each computer
   looks once in its turn.
4. New checksum of `same.txt` in its comment: line f changes, and with it the whole file, no other line. In `FINDINGS.md` section 10, first
   point, replace the part from "Measured before the computers" to "(600 games each)" with a new measurement, `balance.py play
   @$WORK/wave3/three-persons.txt`. The trial gave the good player 99, 95 and 91 % against Easy, Normal and Hard, without loans 94,
   81 and 69 %, with random modules 90, 66 and 50 %.

**Checks:** all 8 names; replay line unchanged; `verify` with 0 refusals; lines a-e, g and h of `same.txt` unchanged. **Files:** `game/opponents/Opponents.{hpp,cpp}`,
`checks/q_computer_shuttles.cpp`, `$KB/notes/{port-gaps,opponents}.md`, `balance/FINDINGS.md`, `balance/scenarios/same.txt`. **Commit:** `eos port: each computer
looks at the shuttle schedule (P14 T7b)`.

### T8 (sonnet): the balance tool follows the game

**Reads:** `$PORT/balance/{README,FINDINGS,RESUME}.md`; `$PORT/balance/balance.py`; `$PORT/balance/{Main,Sim}.{cpp,hpp}`; `$PORT/balance/scenarios/*`,
`proposals/*`; section 3.3; section 3.6.

1. Scenario keys `rebalanced=0|1` (default 1, as the form ticks it) and `shuttles=0|1` (default 0 in every mission; 1 sets the game's flag, and the
   simulated person plans its cargo a quarter ahead). The tool's own shuttle and floor rules go: `set=rule.shuttles:1` becomes
   `shuttles=1`, `rule.market_floor` is refused with a message naming the growth option. `proposals/modules.txt` and `market.txt` go; the
   README and FINDINGS name `state/Rebalanced.cpp` instead. A `module.` change now changes the rebalanced value unless `rebalanced=0`.
2. Mars Rescue's `GOALS` entry: 16 quarters, with the policy that does best there (`search 3` over the new length; the time limit of
   a search is 3 minutes).
3. Players `computer:easy`, `computer:normal`, `computer:hard` (the game's own levels); `computer+...` stays for the
   tool's trials, `expert+...` stays the simulated person. `computer:expert` is refused until T9.
4. The simulated person must never issue a refused command: `verify` counts refusals, and the count must be 0. If the new rules
   of T1 make a policy ask for something refused, teach the policy the rule and give the change of its mean score.
5. New checksum of `same.txt` (in its comment), FINDINGS section 8 or a new section 10: "The tables of sections 1-9 were measured at
   eea76b5; the game has since gained the rules of P14." Rerun `measure-all.sh` with `--games 0.2` once and list
   in the report which of its conclusions changed, if any; do not rewrite the tables.
6. `RESUME.md` says what P14 has built and what it still builds, that P15 comes next, and what is still open (the last
   table at the top of `FINDINGS.md`).

**Checks:** `verify` (0 refusals), the checksums of a-h at the end; `clang-format --dry-run -Werror` on `balance/`; all 8 names.
**Files:** `$PORT/balance/**`. **Commit:** `eos port: the balance tool plays the new rules and levels (P14 T8)`.

### T9 (opus): Expert computer players

**Reads:** section 3.5; section 3.3; `$PORT/game/opponents/expert/*.hpp` and what you need of its `.cpp` files; `$PORT/game/{Game.hpp,Quarter.cpp}`;
`$PORT/game/opponents/Opponents.cpp`; `$PORT/state/{State.hpp,serialization.cpp}`; `$PORT/frontend/screens/NewGameSetup.cpp`; `$PORT/balance/Sim.cpp`
(how the tool makes the strategist play) and `balance/Main.cpp` (`verify`); `$PORT/checks/{q_computer_player,q_save_roundtrip}.cpp`.

1. `ComputerLevel::kExpert`, offered on New Game (and T5's note reads "Only Expert computers work towards this mission's goal.", until T12); state, turn,
   horizon and fallback as in 3.5. Where 3.5 leaves a choice open (how a turn runs the commands of a player who is not on turn, how much
   of the memory must be saved), choose, and give the reason in the report.
2. The strategist reads ad strengths as they stand in the state, not of last quarter's end; leave that and say so in a comment
   (P15 settles it).
3. The time of a turn: report the longest one in a 16-quarter game with three Experts in a Debug build; a person waits for it at Next Quarter. If
   it is above 2 seconds, find the cost and cut it, without a change of play.
4. The tool gets `computer:expert`, the game's own Expert, and `verify` plays it. The strength: 200 games of `mission=2 quarters=16` with one
   `expert+` against three `computer:expert`, and the reverse; give the win shares by seat. They should be close; a clear
   difference means the game's player loses something in the move: find it.
5. Checks: a save and a load before each Next Quarter of a 12-quarter game with two Experts give the same final state; 20 games of
   mission 2 (16 quarters), 3 and 1 (40 quarters) with an Expert run with 0 fallbacks and `validate` after every quarter; the
   goal missions: the Expert builds the Hospital (mission 3) and the Dry Dock (mission 1) in most games (give the
   shares; the tool's `expert+` gives 77 % and 100 %).
6. With Shuttles on the Expert plays as Hard until T10, with a note on New Game.

**Checks:** all 8 names; replay line unchanged; `verify` with 0 refusals; lines a-h of `same.txt` unchanged. **Files:**
`game/opponents/**`, `game/{Game.hpp,Quarter.cpp,Setup.cpp}`, `state/{State.hpp,serialization.cpp}`, `frontend/screens/NewGameSetup.cpp`, `frontend/UiState.cpp`,
`balance/{Main,Sim}.{cpp,hpp}`, the checks. **Commit:** `eos port: Expert computer players (P14 T9)`.

### T10 (opus): Expert with Shuttles on

**Reads:** section 3.5; section 3.2; `$PORT/game/opponents/expert/*`; `$PORT/game/opponents/Opponents.cpp` (T7's loading); `$PORT/game/activities/ShuttleSchedule.hpp`;
`$PORT/balance/Sim.cpp` (the simulated person's cargo model); the check of T7.

The Expert must decide this quarter what it will place next quarter. Suggested design, yours to change with a reason: play the turn on a
copy with next quarter's cargo space as the only limit on purchases; what that copy bought is the load list; load it as T7 loads a plan. Next
quarter, place what is ready first, then buy with the real rule. The cargo space comes from the flights as scheduled
(`scheduleShuttleFlights`), not from an average.

1. The Expert with Shuttles on, under the rule of 3.2; no longer Hard, and the note of T9 goes. The same for Normal and
   Hard in the missions with a goal (3.3).
2. Ready stock is not lost more than the odd module: report the mean number of modules lost per game.
3. Strength: 200 games of `mission=2 quarters=16 shuttles=1`, one Expert against three `computer:hard`, against the tool's own
   `expert+` with shuttles; and the same without Shuttles. Give the win shares; say what the rule costs the Expert.
4. What is good enough (added after wave 4). The tool's `expert`, which loads as `playShuttleTurn` in `balance/Sim.cpp` does, wins against three
   `computer:hard`, mean of the four seats, `rule.together:2`, 400 games per seat: mission 2, 16 quarters 84 % with Shuttles (90 % without);
   mission 0, 8 quarters 65 % (74 %). The game's Expert must come within 8 points of both. If it does not, it goes on playing as Hard with
   Shuttles on in missions 0, 2 and 6, the note of T9 stays for them, and the report gives the numbers; that is no stop. Always measure in all
   four seats: with Shuttles on, four `computer:hard` win 59, 25, 8 and 9 %, because the first to load takes the cargo space. That is known and
   not yours to mend (P15 gives every player the whole space).
5. In the missions with a goal, make one attempt to plan the cargo of the goal's stations. Report for each mission and level in how many of 100
   games with Shuttles one of three such computers reaches the goal. Where a level reaches it in less than a quarter of the games, it plays the
   turn of its level there with Shuttles on, and New Game says for that mission that with Shuttles on computers do not work towards the goal.

**Checks:** all 8 names; `verify` with 0 refusals; the checks of T9 with Shuttles on too. **Files:** those of the Reads line; added after wave 5, because
steps 1 and 5 change what these say or test: `$PORT/game/opponents/Opponents.hpp`, `$PORT/frontend/screens/NewGameSetup.cpp`,
`$PORT/checks/{q_expert_player,q_computer_player,q_computer_shuttles,q_save_roundtrip,ui_setup}.cpp`, `$PORT/checks/CMakeLists.txt`,
`$PORT/balance/{Main.cpp,Sim.hpp,README.md,balance.py}`, the comment of `$PORT/balance/scenarios/same.txt`, `$KB/notes/port-gaps.md`. Expected values may
change in `ui_setup` (the notes) and in `q_expert_player` (`shuttlesAreHard`: Shuttles on is no longer Hard). **Commit:** `eos port: Experts plan their
shuttle loads (P14 T10)`.

### T10b (sonnet): no shuttle rule for computers in a game that is not Rebalanced

Added after T10 was merged. By D2 the shuttle rule holds for computers in a Rebalanced game only. T10 was told, by mistake of the coordinator, that it binds
the Expert in every game. There an Expert wins 3 % of the games against three Hard computers, who build at once, and 95 % when it builds at once too
(mission 2, 16 quarters, 400 games in each seat): the highest level would be the weakest player.

**Reads:** section 3.2; `$PORT/game/opponents/Opponents.{hpp,cpp}` (`usesShuttles`, `playsAsExpert`, `playExpert`, `computersSeekGoal`, `startExperts`);
`$PORT/game/opponents/expert/Strategist.cpp` only `habitsFor` and `expertPolicy`; `withLimit` in `$PORT/balance/Sim.cpp`; `$PORT/frontend/screens/NewGameSetup.cpp`;
`$PORT/checks/{q_expert_player,q_computer_player,ui_setup}.cpp`; `$PORT/balance/README.md` (the list of players, "Shuttles"); in `$KB/notes/port-gaps.md` the
rows on the levels, on the Expert and on computers and the shuttle rule.

1. A computer that takes the Expert's turn (Expert; Normal and Hard where computers work towards the goal) obeys the shuttle rule where `usesShuttles(state)`.
   In a game with Shuttles on that is not Rebalanced its turn is the turn of the same game with Shuttles off: it builds at once, does not look at
   the schedule and loads nothing. `state.play.shuttles` is the same before and after the turn. Suggested: `playExpert` clears the flag on the copies it
   plans and plays on and sets it again; no change in the strategist.
2. The same condition decides which habits New Game draws (`startExperts`), where computers work towards the goal (Mars Rescue: not with Shuttles in a
   Rebalanced game; yes in any other) and, in the tool, `withLimit`. The tool's simulated persons (`expert`, `research=5`) stay bound: they are persons.
3. New Game says "With Shuttles on, computers do not work towards this mission's goal." only with both boxes ticked, else "Normal, Hard and Expert
   computers work towards this mission's goal."
4. Checks. `q_expert_player`: the case "not Rebalanced" of `placesWhatShuttlesBring` goes, and a new case takes its place: in a game with Shuttles on that is not
   Rebalanced every turn gives the state of the same turn with the flag off, but for the flag, with nothing of the player's on any flight, over whole games,
   for an Expert in missions 2 and 3 and for Normal and Hard in missions 1 and 3; 0 failed turns; a game saved and loaded goes on the same.
   `wholeGames` with Shuttles plays half of its points games not Rebalanced again, as it does without. `ui_setup`: the note with either box
   ticked and with both. These are the only expected values that change, each because of steps 1 to 3.
5. Measure in all four seats with `$WORK/wave6/seats.sh <tool> 4242 400 "mission=2 quarters=16 shuttles=1 rebalanced=0" computer:expert`: about 95 % (it
   was 3 %). With `rebalanced=1`: exactly the numbers of `$WORK/wave6/seats-t10.txt`. `$WORK/wave6/goals.sh <tool> 4242 60 1 0` beside `... 60 0 0`: the same
   numbers for missions 1, 3, 4 and 5, for all three levels.
6. `Opponents.hpp`, the README of the tool and the rows of `port-gaps.md` say what holds now.

**Checks:** all 8 names; replay line unchanged; `verify` with 0 refusals; every line of `same.txt` unchanged. **Files:** those of the Reads line but
`Strategist.cpp`. **Commit:** `eos port: computers ignore the shuttles unless Rebalanced, the Expert too (P14 T10b)`.

### T12 (sonnet): Normal and Hard work towards the goal

Added after wave 2 (user's decision, 2026-12-23). It runs after T9, whose turn it uses, and before T10, which changes the same files.

**Reads:** section 3.3; section 3.5; `$PORT/game/opponents/Opponents.{hpp,cpp}`; `$PORT/game/opponents/expert/Strategist.{hpp,cpp}` (`Policy`,
`parsePolicy`, `expertPolicy`, `act`); `$PORT/game/{Quarter,Setup}.cpp`; `$PORT/frontend/screens/NewGameSetup.cpp`; `$PORT/balance/{Main.cpp,balance.py,README.md}`
and `FINDINGS.md` section 9.10; `/home/ubuntu/eos/p14-work/goal-levels/README.md` and, of `trial-dials.patch` there, the parts `spend` and
`expert:`; `$PORT/checks/{q_computer_player,q_save_roundtrip,ui_setup}.cpp`.

1. `Policy::spend` (default 1, policy key `spend`): the limit of 3.3. With 1 nothing changes: lines a-h of `same.txt` prove it.
2. Normal and Hard in the missions with a goal as in 3.3: habits drawn and memory saved as for the Expert, the turn of T9 with the changed
   policy, the fallback to the level's own turn. In missions 0, 2 and 6 the turn of T5 stays, draw for draw.
3. New Game, missions 1, 3, 4 and 5: "Normal, Hard and Expert computers work towards this mission's goal." The note "Without a time limit,
   Normal and Hard play as Easy." goes: every mission without a limit has a goal.
4. The tool: a player `expert:KEY=VALUE,...` (the Expert with drawn habits and a changed policy); `computer:normal`, `computer:hard` and
   `computer:expert` play the game's own turn in every mission. `balance.py levels` prints FINDINGS 9.10's first table too (missions 1, 3, 4, 5,
   people and games as there, `rule.together=2`), `measure-all.sh` runs it. README: the new player and key.
5. Gate: that table with the game's own levels, beside 9.10's. For Normal and for Hard, the mean difference over the 16 numbers is within
   5 points; one number more than 20 points off needs its cause.
6. Checks: in mission 1 a Normal and a Hard computer build the Dry Dock in most of 10 games of 40 quarters, with 0 fallbacks; Normal never
   has a loan there; after its turn from quarter 2 on a half-spending computer has at least half of its money before the turn in savings;
   Next Quarter after a save and a load gives the same state; missions 0, 2 and 6 as before the task.
7. The row on the levels in `port-gaps.md` says what Normal and Hard do in a mission with a goal.

**Checks:** all 8 names; replay line and lines a-h of `same.txt` unchanged; `verify` with 0 refusals. **Files:** those of the Reads line except the
folder `goal-levels`, `$PORT/balance/measure-all.sh`, `$KB/notes/port-gaps.md`. **Commit:** `eos port: Normal and Hard computers work towards the goal (P14 T12)`.

### T11 (haiku): close

**Reads:** `$PORT/README.md`; `$PORT/PLAYTEST.md`; `$PORT/balance/{README,RESUME}.md`; section 10 of `$PORT/balance/FINDINGS.md`; `$KB/notes/port-gaps.md`; `$KB/notes/manual-rules.md` rows
HA24, HA26, HA27; section 3.4; your facts (the playtest lines and counts of the tasks).

1. README: the New Game options (Rebalanced, technology growth with its floor, levels and what Normal and Hard do in a mission with a goal), the shuttle rule, `game/opponents/expert/` in the
   directory list, the check table and count.
2. PLAYTEST: one item per playtest line in your facts, in the words of the file; renumber nothing old.
3. `port-gaps.md` has one row for each deliberate difference of this phase; no row says something the code no longer does
   (`grep -n "Shuttles\|computer player" $KB/notes/port-gaps.md`).
4. `balance/RESUME.md` and section 10 of `balance/FINDINGS.md` say what your facts say about T12, T10 and T10b, and nothing that no longer holds (added
   after wave 6).
5. Run each exit criterion of your facts and give one line per criterion.

**Checks:** all 8 names; `git diff --check`. **Files:** those of the Reads line. **Commit:** `eos port: P14 close (P14 T11)`.

## 5. Exit criteria

* The 8 checks pass; the replay line is unchanged; the suite ends in `Success!` once per wave; `eos-modern` builds.
* Without the options, a game plays as before the phase except for the rules of 3.1 and 3.2 and the limits of T2: the port's own checks show it, and
  the balance gate explains every changed line of `same.txt`.
* With Rebalanced, the 19 modules and Mars Rescue have the values of 3.4 in a new game and after a load; the scratch gate of T3 gave the
  right column of 3.6.
* With Shuttles on, nothing is placed or delivered that a shuttle did not bring that quarter, by a person or, in a Rebalanced game, by a computer.
* New Game offers Easy, Normal, Hard and Expert for each computer; the level and the Expert's memory are saved; Next Quarter after a save and a
  load gives the same state.
* The Expert falls back to Hard in 0 of the checked games, Normal and Hard in the missions with a goal too.
* In missions 1, 3, 4 and 5 Normal, Hard and Expert computers work towards the goal, as strong as in `$PORT/balance/FINDINGS.md` 9.10 (T12).
* `verify` passes with 0 refused commands; `same.txt` names the current checksum.
* A debt or a technology level at its largest value no longer stops Next Quarter or wraps.

## 6. Not in this phase

Decided by the user on 2026-12-23, after this phase began, and planned as phase P15
(`docs/plans/2026-12-23-eos-p15-balance-rules-plan.md`; measurements in `$PORT/balance/FINDINGS.md` section 9). Do not build them here:
moves at the same time, a harder technology scale that ends at Z 99, costs that also fall, the ad sum in 16 bits, equal chances for
Enhancements and Breakthroughs, a difficulty for the mission, the production of the ore chain on screen.

Also not here: the Expert's look at the current ad strengths (goes with moves at the same time), Experts for missions with a time limit
beyond their search range, sound, the UI skin.

Decisions the plan makes; the user may change them before a wave starts:

* **D1.** The delivery and building rules have no switch: they are the original's rules, and a game with them off is a game of the port only.
* **D2.** The shuttle rule for people is always on when Shuttles is on; for computers only in a Rebalanced game, so that an
  unticked game plays the original's computers.
* **D3.** The floor goes with the technology growth option, not with Rebalanced (user's words: "tied into the fixed spread checkbox").
* **D4.** Levels are independent of Rebalanced. A new Computer slot is Normal; `SetupGame` alone means Easy, so the checks and the
  replay play the original's computers.
* **D5.** Normal and Hard work towards the goal in the four missions with a goal (user's decision, 2026-12-23, T12). They get
  habits like the Expert there, so that three of them do not play alike; measured with and without, the strength hardly differs.

## Run state (coordinator)

Updated 2026-12-23, after T10 and T10b (wave 6).

Waves: wave 1 (T1, T2, T3) merged at 6d6a752; wave 2 (T4, T5, T6) at 106c710, follow-up 91a8ffe; wave 3 (T7, T8) at da201b4, follow-ups fadba3b and
e22b41f; wave 4 (T7b, T9) at 22b4d1c, follow-up c2e8d16, a9a9d21 (the Expert's check on several threads); wave 5 (T12) at 62efc92, follow-up 3b3e6d7 (a
comment). The suite ended in Success! each time (last at 3b3e6d7), with 8 checks passed, the replay line unchanged and `eos-modern` built.
Wave 6 (T10, T10b) is merged at 08d5e2d, its gate is right; its suite runs together with wave 7's.
Next: wave 7, T11 (`launch.sh 11`, facts written), merge, `suite.sh wave7`, then check section 5 and close. No open question.

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done, no commit | - | baseline of eea76b5 in `$WORK/t0/baseline.md`; `verify` 30 games, 604 quarters, 36448 commands |
| T1 | merged | 1ba802c | `buildSite`, `useSite`, `countModules` in `Placement.cpp`, technology and Low Earth in `planDelivery`; new check `q_building_rules`; the Hospital count changes lines d and e of `same.txt` |
| T2 | merged | 3df80a0 | `Megacredits::max`, `add_held`, `multiply_rate_held`; a level stops at letter 255, progress 99; new check `ui_limits` |
| T3 | merged | 6d6a752 | `SetupGame.rebalanced`, `PlayMetadata.rebalanced`, `state/Rebalanced.cpp` |
| T4 | merged | e80863c, 91a8ffe | with Shuttles on, commands take from `ready_stock` whatever `fromReadyStock` says |
| T5 | merged | c7124e3 | `ComputerLevel`, `PlayerSetup.level`, `PlayMetadata.levels`, `opponents::playComputerLevel` |
| T6 | merged | 106c710 | `game/opponents/expert/`: `Strategist`, `MissionGoals`, `Layout`, `Board`, `Rules`, `StreamRandom`; `Experiment` derives from `Rules`; `Board::rules()` |
| T7 | merged | d22f659 | `buildFromShuttles`, `loadPlan` in `Opponents.cpp`; new check `q_computer_shuttles`; not Rebalanced: the same saves as before (20 games, 16 quarters, Shuttles off and on) |
| T7b | merged | cd017f1 | each computer that loads looks at the schedule once in its turn (Q1); 4.45 modules per computer and quarter (T7: 2.17, without the rule 12.05) |
| T8 | merged | da201b4 | keys `rebalanced=` (1), `shuttles=` (0), players `computer:easy`, `:normal`, `:hard`; `Strategist::setCargo`; `playShuttleTurn` in `balance/Sim.cpp`; Mars Rescue policy in `GOALS` (77.7 % against 76.6 %) |
| T9 | merged | 22b4d1c, c2e8d16 | `kExpert`, `playExpert`, `startExperts`, `Game::turnOf`, `GameState::ExpertMemory` (3.5); new check `q_expert_player` (27 s in Debug); `computer:expert` in the tool, `withLimit` in `balance/Sim.cpp` |
| T12 | merged | 62efc92, 3b3e6d7 | `playsAsExpert`, `playExpert(state, player, level)`, `Policy::spend` (key `spend`), `applyPolicy`; the player `expert:KEY=VALUE`; `balance.py levels` prints the missions with a goal; habits also for Normal and Hard there; `q_computer_player` 12 cases |
| T10 | merged | 4ddb236 | with Shuttles the Expert's turn loads up to 3 quarters ahead (`receive`, `loadShuttles`, `shipCargo`, key `ahead`); `computersSeekGoal(mission, shuttles)`; `Rules::shuttles` and `playShuttleTurn` are gone, the tool's persons take the same turn; 90 games in `verify` |
| T10b | merged | 08d5e2d | a coordinator's mistake put right (D2): in a game that is not Rebalanced a computer on the Expert's turn ignores the shuttles too (`asPlayed`) |
| T11 | started | - | facts in `facts/t11.extra.md` |

Balance gate after wave 5 (`$WORK/wave5-gate.txt`): `verify` PASS, 75 games, 1615 quarters, 86025 commands (85819 before), 0 refused, 0 failed turns. No
line of `same.txt` changed (the values in 3.6). The 206 commands come from one of the 25 scenarios of `verify`, mission 3 with Shuttles and a Normal
computer: New Game now draws its habits, which moves the game's own random numbers (`$WORK/wave5/verify-lines.txt`, each line played with
`rng=original` by the tools of waves 4 and 5: 24 the same). Missions 0, 2 and 6 and everything with Shuttles on play as before T12 (100 games a line).

What T12 measured, wins of a person against three computers of a level, %: good player / without loans / random modules / random, no loans, 120
games a number, 50 for Space Colony (`$WORK/t12/levels.txt`); in brackets `FINDINGS.md` 9.10:

| | Normal | Hard |
| --- | --- | --- |
| Dry Dock | 89 / 80 / 65 / 59 (92 / 80 / 62 / 52) | 76 / 47 / 29 / 22 (74 / 42 / 37 / 20) |
| Mars Rescue | 53 / 54 / 21 / 18 (60 / 53 / 19 / 15) | 52 / 52 / 18 / 21 (48 / 48 / 19 / 13) |
| Lunar Base | 94 / 88 / 63 / 49 (93 / 83 / 68 / 52) | 82 / 48 / 35 / 16 (82 / 49 / 30 / 20) |
| Space Colony | 82 / 90 / 70 / 46 (88 / 74 / 64 / 50) | 72 / 48 / 38 / 20 (68 / 60 / 38 / 20) |

Mean difference over the 16 numbers, without sign: Normal 4.5, Hard 3.8 points (with sign +1.0 and +0.5); the largest 16. Normal can owe a small loan
after Next Quarter: the settlement lends what the operating costs exceed the cash by, also when there is money in savings; its next turn repays it.

What T9 measured, mission 2, 16 quarters, wins by seat:
* One `expert+` (no habits) against three `computer:expert`, 200 games: 24.5, 19.5, 28.5, 28.5 %. The reverse: 20.5, 9.0, 18.0, 52.5 %, because the tool
  lets a later `expert+` see the moves of the same quarter; with `rule.together:2` 44.5, 19.0, 16.0, 21.0 %, because three players without
  habits play alike and crowd each other.
* Everybody with drawn habits and `rule.together:2`, 1000 games (coordinator, `$WORK/wave4/experts.tsv`): one `computer:expert` among three `expert` 26.3 %,
  one `expert` among three `computer:expert` 24.8 %; four `computer:expert` 25.3, 25.3, 25.6, 24.1 %. With the same habits both play the
  same games in missions 0 to 4 (100 or 200 games each), and in mission 6 86 of 100, because the saved numbers are rounded to millionths.
  Mission 5 was compared by result only: won in 86.7 % (game) and 88.3 % (tool) of 60 games.
* The good person wins 19 % against three Experts, 92.5 % against three Hard computers (600 games).
* 0 turns failed in the checks and in 742 games of a stress run (up to quarter 255). Hospital in 16 of 20 games, Dry Dock in 20 of 20; over 1000
  games 72 and 99.7 % (`expert+` 73 and 99.2 % in the same runs). Longest turn in Debug 0.51 s, longest Next Quarter 0.69 s (three Experts, 40 games
  of 16 quarters); in mission 6, 40 quarters, 0.73 and 0.77 s.

For later phases: the Expert plans with floating point, so two different builds could come to different turns from the same state. In network
play one machine should play the computers and send their moves (T9). The Expert takes the ad strengths as they stand in its turn (P15).

What T8 found (`FINDINGS.md` section 10): Mars Rescue in 16 quarters is easier than the trials said (random modules 38 %, was 10 %); smaller
spreads no longer spoil it; the Solar Collector is no longer the must-buy. For T10: with Shuttles the simulated person is weak in the missions
with a goal (Space Colony 100 -> 0 %, Lunar Base 94 -> 71 %, Dry Dock 94 -> 80 %, Mars Rescue 0 %) and weaker than a simple policy in mission 2;
numbers in `facts/t10.extra.md`.

Changed in the plan after the review: `python3 .../balance.py build` (the file is not executable); 3.6 names the floor and line d as
expected changes and has the values after waves 1, 3 and 4; T4 reads `checks/flows/`; T5 step 4 and T6 compare with checksums measured after
wave 1; T5 adds a row to `port-gaps.md` (rule 6); e12de26 (the user's decisions: T12, P15); T7b and its sentence in 3.2 (Q1); 3.5 says what T9 built.

Not seen by anybody yet, for the playtest: the New Game form with its second check box, the levels with Expert and the notes (only `ui_setup`
runs it), the hints of T4, the greyed use buttons of T1, computers on the Shuttles screen (T7, T7b). The playtest lines of T1-T9 and T12 are in
`facts/t11.extra.md`.

Left as they are, no decision needed now: an amount of cash of 214.7 million mcr or more (bit 31) reads as negative in the upkeep
step, as in the original (T2 covers debts and savings); Deposit and Make Loan refuse an amount that would overflow.

Memory: with three finished worktrees the host fell to 27.6 GB; it came back above 30 a few minutes after they were removed. Remove
merged worktrees before measuring.

Scratch in `$WORK` = `/home/ubuntu/eos/p14-work`: `ram.sh`, `launch.sh <n>..`, `merge.sh <n>..`, `keep-both.sh` (finishes a merge whose only
conflict is rows added to `port-gaps.md`), `suite.sh <name>`, `gate.sh <name> [tree]` (`verify` and the lines of `same.txt`, one at a
time, into `<name>-gate.txt`; build the tool first), `facts/common.md` (names the baseline of the current wave, now wave 5: update it after each
wave) and `facts/t<n>.extra.md` (facts; written for T10, T11, T12), `goal-levels/` (for T12), `t0/eos-balance-sim-eea76b5` and
`wave4/eos-balance-sim-wave4`, `wave5/eos-balance-sim-t12` (balance tools to compare with), `wave3/` (measurements of Q1), `wave4/`, `t9/results.txt` (T9's tables). Worktrees:
`/home/ubuntu/eos/p14-wt/suite` (suite only); those of merged tasks are removed, their branches `p14-t<n>` stay.

### Q1 (settled, built as T7b): With Shuttles on in a Rebalanced game, may each computer look at the shuttle schedule itself?

T7 built its step 2 as written: a computer made new flights only "if nobody has looked at them yet". A person who opens Shuttles has looked, so the
three computers got what the person left on one player's flights. Wins of one person against three computers of a level, mission 2, 16
quarters, `shuttles=1`, 600 games each:

| Person | T7: Easy, Normal, Hard | T7b, on the merged tree: Easy, Normal, Hard | The review (`FINDINGS.md` 6.1): computers as they were, improved |
| --- | --- | --- | --- |
| good player | 100, 100, 100 % | 99, 95, 91 % | 100, 98 % |
| no loans | 99, 97, 96 % | 94, 81, 69 % | 98, 82 % |
| random modules | 99, 97, 96 % | 90, 66, 50 % | 94, 55 % |
| score of the best computer | 9 to 37 | 77 to 239 | - |

Evidence: `$KB/notes/activities.md` R7 (observed, case `q1-second`): in the original every person's first look in a quarter adds that
person's own flights. The review's trial gave each computer the cargo of one person's look (`ComputerTweaks::shuttles` in `balance/Sim.hpp` at
91a8ffe). Tables: `$WORK/wave3/three-persons-da201b4.tsv`, `$WORK/wave4/three-persons-22b4d1c.tsv`.

Answer: each computer that loads looks once in its turn, as each person does. Decided by the main session on 2026-12-23, not by the user: step 2 of T7
was the main session's wording, and it did not do what the user decided on, computers that obey the rule with the cargo of one person's
look, as the review measured it. The main session tells the user in its next report; the user can still change it.
