# P13: port review fixes and cleanup

Status (2026-12-22): written from the review of the port commits P9-P12 (`decoded/eos/port`, up
to 6dc8551). Closed 2026-12-22 after wave 10; see Run state at the end. The defaults of the decisions D1-D9 (end of section 6) hold unless the
user changes them before the start.

The review found eight bugs, code that only made sense for the old a2io screens, several
structures that hold the same thing twice, and dead code. This phase fixes the bugs first
(waves 1-3), then simplifies without changing behaviour (waves 4-9). Stopping after wave 3
leaves every bug fixed; stopping after any later wave leaves a working port.

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent section 2, its own task section and the
format sections its **Reads:** line names.

## 0. What the review found that shapes this phase

* All 9 port checks pass at 6dc8551, and none of the bugs below makes one fail. So each bug
  task adds the check that would have caught it. `replay` prints 13 cases, 212 pairs, 210 match,
  55 known, 0 skip, 0 mismatch: this line is the gate for every later refactor.
* **Winner.** `Game::nextQuarter` (`game/Turn.cpp`) clears bit p for an empty slot p, but winners
  use two bits per player (`find_winner`: `3 << 2p`). With two players and player 2 leading, the
  mission never ends. Every other combination of 1-4 players is right. (Run.)
* **Loan limit.** The port uses `cash - last_quarter_cash`; withdrawing savings raises the limit
  (50.0 to 1000.0, run). The original uses last quarter's profit. One run of the original with
  poked modules confirms the KB's formula (profit 2284.0, limit 456.8; the port gives 60.0).
  The same routine gives the Commerce and Balance Sheet figures that now show "--" (3.1).
* **Saves.** `use_percent` (`Player::pad_1cc`) and the charge of last quarter (`charges_2`) are not
  saved, so Restart and Load change Commerce (run: 10 of 10 rows). The loan limit will depend on both.
* **Front end.** A typed bank or trade amount is lost unless Enter is pressed (run); opening Balance
  or Shuttles clears the module chosen in the Station Builder (run); an error from the file
  dialog is treated as Cancel (read, not run); the probe's travel time is taken from the
  screen's command without a check (run: a 16-quarter trip accepted as 1).
* **Checks that check nothing.** `eos-vector-check` links no port code, and `check_finance_row` applies
  the same deposit whatever the row says. The review table marks both as fixed (CHK-01, CHK-03, CHK-21).
* **ImGui trials** (`$WORK/plan/s2.cpp`): `BeginPopupModal` works in the headless harness (clicks
  behind it do nothing, clicks in it work). ImGui's own test hooks are not worth it (section 6).
* P12 decisions that still hold: the news modal stays (P12 D2); the computer player's two kept
  differences, 55 `kept` rows (D6); seed and growth option only on the New Game form (D9-D11);
  flights are made on the first look at Shuttles (D14); saves need no compatibility.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline: build, 9 checks, replay line, counts | haiku | - | 1, alone |
| T1 | Bugs: winner of a two-player game; the game computes the probe's travel time | sonnet | T0 | 1 |
| T2 | Dead code out; `eos-vector-check` out; `check_finance_row` reads its row | haiku | T0 | 1 |
| T3 | Bugs: saves keep use % and last charge; save format without minors; unused state out | sonnet | T0 | 1 |
| T4 | KB: capture the original's bank figures; `bank-figures.tsv` | sonnet | T2 | 2 |
| T5 | Bugs: money fields, file dialog errors, separate module selections | sonnet | T2 | 2 |
| T6 | Bug: loan limit and income figures from last quarter, as in the original | sonnet | T1, T3, T4 | 3 |
| T7 | Front end: one page layout helper, ImGui popup modals, check boxes | sonnet | T5 | 3 |
| T8 | Typed commands replace `LegalAction`; `Turn.cpp` split | sonnet | T6 | 4 |
| T9 | Front end: shared tables and grids, `ImGuiTextFilter`, `UiState.cpp` | sonnet | T7 | 4 |
| T10 | Every command returns `CommandCheck`; refusal texts live in the game | sonnet | T8 | 5 |
| T11 | One way to start a game; one form type; player identity stored once | sonnet | T9, T10 | 6 |
| T12 | One random adapter, shared name lookups, named size constants | sonnet | T10 | 6 |
| T17 | Money fields show a bad value: red outline, message, button off (added after T10) | sonnet | T11, T12 | 6b |
| T18 | The sponsor refund uses last quarter's research count, so expenses stay at 0 or above (added after wave 5) | sonnet | T11, T12 | 6b |
| T13 | Named fields for the rest of the player, technology, planet and module records | sonnet | T17 | 7 |
| T14 | One station, probe and flight record type | sonnet | T13 | 8 |
| T15 | The quarter end runs on `GameState`; mapping copies out | sonnet | T14 | 9 |
| T19 | Money fields reset on a new game, load, restart and change of player; News opens after the first briefing (added after wave 7) | sonnet | T14 | 9 |
| T20 | Technology growth ticked by default; station class names in full; single spaces in the news (added after wave 7) | sonnet | T14 | 9 |
| T21 | Commerce and Research tables: one highlight, an editable price, a "Last quarter" header (added after wave 7) | sonnet | T19, T20 | 9b |
| T16 | Close: README, stale comments, review table, exit counts | haiku | all | 10 |

Why these models. T0, T2 and T16 run fixed commands and make listed edits: haiku. T4 designs
emulator cases inside a fixed format. The rest change design inside a fixed frame and must judge
which check changes are allowed: sonnet. No task needs opus: each refactor has a
mechanical gate (unchanged checks and the replay line).

For the coordinator:

* **Memory.** Parallel worktrees have crashed this machine three times; the Windows host's free RAM is
  the real limit. At most 3 subagents at once. T0 runs alone. Before each batch and each suite
  run `$WORK/ram.sh`; under 30 (GB), do not start: ask the user. The suite runs alone.
* Scripts, copied from P12 and set to P13: `$WORK/launch.sh <n>..` (worktree, prompt; facts from
  `$WORK/facts/common.md` and `t<n>.extra.md`), `$WORK/merge.sh <n>..` (cherry-pick; stops when a
  commit touches a file with uncommitted changes in the main tree), `$WORK/suite.sh <name>` (full build,
  `run-checks.sh` and the suite in the clean worktree `../p13-wt/suite`).
* The user's graphics work goes on in the same tree, and every wave up to 6b edits something in
  `frontend/`: before each of them check `git status --short decoded/eos/port`, and ask the user to
  commit first if it lists a changed file. Commits of the other session are legitimate and never rewritten.
* Files shared inside a wave, different functions or sections: T1, T2, T3 `Turn.cpp`; T2, T3
  `eos_model_check.cpp` and `README.md`; T1, T3 `playable_rules_check.cpp`; T6, T7 `ui_balance.cpp` and
  `ui_commerce.cpp`; T11, T12 `Setup.cpp`; T15, T20 `q_news.cpp` (settlement cases, sentences); T19, T20 `UiState.cpp`,
  `ui_setup.cpp`, `news.md`, `port-gaps.md`. Keep both sides of a conflict there; any other is a stop.
* From T8 on, a report that changes an expected value is a stop unless the task allows it.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use `git add -A`,
   `git add .` or `git commit -a`. Run `git status --short` before committing.
2. Change files only under `decoded/eos/` (T16 also names one file under `docs/reviews/`). Do not
   change `tools/`, `tests/`, `lib/` or `include/`. If a general tool lacks something you need,
   stop and report.
3. The port stays standalone: no file under `$PORT` may use a path outside `$PORT` at build or
   check time. KB references in comments are text and allowed. Port code is C++17, `.clang-format`
   (run `git clang-format` on your staged files only), no `assert(`: checks use `EOS_REQUIRE`.
4. Layers: `model/`, `state/` and `game/` include nothing of `frontend/`, `app/`, ImGui or SDL and do no
   file I/O; `app/` includes nothing of `frontend/` or ImGui; only `frontend/host/` includes SDL.
   `frontend/` holds no game rule.
5. Python is 3.10 standard library. A script that writes a file writes the same bytes when run twice.
6. Every EOS fact you write in code, a KB row or a note has evidence (a command, a run with its
   command line, a KB note and section, or `file:line`) and a confidence (`observed`, `static`,
   `inferred`, `hypothesis`). Do not guess a value: leave it out and say so.
7. Every check your task names must pass after your change. Never delete or weaken an assertion. An
   expected value may change only where your task says so; give one line of reason per changed value.
   Rewriting a check to call a renamed function or type is not a changed value.
8. Read only the files and sections in your **Reads:** line, the files you edit, and what `grep` shows of
   the uses of a name you change. Never read `docs/plans/`.
9. Memory: every cmake, ninja, compiler, check, emulator and generator command runs inside
   `systemd-run --user --scope -q -p MemoryMax=8G -p MemorySwapMax=0 <command>`, one at a time.
   Configure once with `cmake -G Ninja -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug -DEOS_BUILD_APP=OFF`,
   then `ninja -j6 -C cmake-build-debug <targets>` with explicit targets only (`ninja -C
   cmake-build-debug -t targets all | grep -o '^eos-[^:]*'`). Never bare `ninja`. Only when your task
   says to build the application: `cmake -G Ninja -B cmake-build-app -DCMAKE_BUILD_TYPE=Debug
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src` (read-only
   there), then `ninja -j6 -C cmake-build-app eos-modern`. A command that dies with no output has hit
   the cap: report it, never raise the cap.
10. Run only the checks your task names: `$PORT/checks/run-checks.sh cmake-build-debug <names>` and
    `git diff --check`. Never run `tests/run-tests.sh`. Do not launch subagents.
11. Port model, not memory image: records use named, typed fields; never add an offset constant into an
    opaque byte array. Saves may change freely: no version bump, no migration.
12. Stop and report instead of improvising when: evidence is missing or conflicts; a choice is not fixed by
    your task or a format section; you need to edit a file your task does not cover; a named check fails for
    a reason outside your change; a measured result is not what your task expects.
13. Paths: `$ROOT` = your worktree root; `$PORT=$ROOT/decoded/eos/port`; `$KB=$ROOT/decoded/eos/kb`;
    `$WORK=/home/ubuntu/eos/p13-work` (scratch, never committed; use `$WORK/t<n>/`);
    `$A2=/home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2run/a2run` (read-only);
    `$IMG=/home/ubuntu/eos/EOS_Crack`; root states `/home/ubuntu/eos/p6-work/x/states/<node>.a2st`.
    In your report give the check result lines, the counts asked for, and each changed expected value.

## 3. Formats

### 3.1 Last quarter's figures and `$PORT/checks/vectors/bank-figures.tsv`

The rule (routines `$DEF6`, `$D374` and op 59 `$DA2D`/`$D75B` of image `I2fe4b65e`, bank 2). Amounts are
ticks (1 tick = 0.1 mcr). For player P and module type m, all counts u16 and money u32, big-endian:

* `n(m) = count_prev[m] - research_prev[m]` (`P+$78+2m`, `P+$12E+2m`): modules in commerce last quarter.
* For m = 9..27: `expect(m) = n(m) x charge_last(m)` (`P+$20C+4m`); `receive(m) = expect(m) x use%(m) / 100`
  (`P+$1C3+m`, integer division per module); `total_op(m) = n(m) x op_last(m)` (module record
  `$5400+$40m+$24`); `profit(m) = receive(m) - total_op(m)`. These are the four figures of Commerce.
* `expected` `$D0E0` = sum of `expect`; `actual` `$D0E4` = sum of `receive`.
* `expenses` `$D0E8` = sum over m = 0..39 of `count_prev[m] x op_last(m)`, minus, for each m = 9..27 of a
  technology P sponsors (op 59), `research_now[m] x op_last(m)` (`P+$106+2m`). The minus part is read
  from the code and was seen in runs on 2026-12-22, also with a result below 0 (no clamp).
  **The port differs on purpose from T18 on:** it subtracts `research_prev[m] x op_last(m)` (`P+$12E+2m`), so the refund never
  exceeds the cost. The file keeps the original's figures.
* `profit` `$D0EC` = actual - expenses (the original stores the absolute value and a Profit or Loss label).
* `this_quarter_cash` `$D0F0` = last_quarter_cash (`P+$16`) + profit, 0 when negative.
* `loan_limit` `$D0F4` = the larger of 500 and profit / 5; 500 on a loss.
* `loan_room` `$D0F8` = loan_limit - loans (`P+$1E`), 0 when negative.
* `total_cash` `$D0FC` = cash (`P+$12`) + savings (`P+$1A`) + loan_room.

The file, written by `$KB/analysis/bank_capture.py`: tab-separated, header `case kind name module value`,
sorted by case (script order), then `in` before `out`, then name, then module. `module` is `-` for a player
value. `value` is decimal; `profit` is signed. `in` names: `cash`, `last_quarter_cash`, `savings`,
`loans`, `count_prev`, `research_prev`, `research_now`, `charge_last`, `use_percent`, `op_last`, `sponsored`
(value 1; module = m). `out` names: `expected`, `actual`, `expenses`, `profit`, `this_quarter_cash`,
`loan_limit`, `loan_room`, `total_cash`, and for the case `last-module` also `expect`, `receive`, `total_op`,
`module_profit` with module 27 (`$D0C0`-`$D0CC` hold the last module of the loop). `in` rows name only
non-zero values; a reader takes 0 for the rest. No comment lines.

### 3.2 Page layout and modals

`$PORT/frontend/imgui/Layout.{hpp,cpp}`, namespace `eos::imgui`:

* `kTopBarHeight` 84, `kStatusBarHeight` 28 and the window flags, defined only here.
* `beginPage(name)` / `endPage()`: the fixed window between top bar and status bar. `beginFullWindow(name)`
  for Title and New Game.
* `beginModal(title, size, open)` / `endModal()` around `BeginPopupModal`: centred, no collapse, no
  move. `open` is `ui.modal == Modal::X`: the helper opens the popup when it is true and not open yet, and
  closes it when it is false. **`ui.modal` stays the only state**; ImGui never decides what is open.
* The transitions in `UiState` (`closeTopModal`, `requestQuit`, `modalBeforeQuit`, `beginSaveAndQuit`) stay.

### 3.3 Typed commands

In `game/Game.hpp`, replacing `LegalAction` and `LegalActionKind`. `player`, `station`, `recipient`,
`module`, `technology`, `planet`, `body`, `flight` are `std::size_t` indexes as today.

| Struct | Fields besides `player` |
| --- | --- |
| `PlaceModule` | station, row, column, module, rotation, use, fromReadyStock |
| `ChangeUse` | station, cell, use, allOfType |
| `Bank` | operation (deposit, withdraw, pay, borrow), amount |
| `TradeCash` | recipient, amount |
| `TradeModule` | recipient, module |
| `TradeTechnology` | recipient, technology |
| `LaunchProbe` | planet, body |
| `LoadShuttle` | flight (index in `state.vehicles`), module |
| `SetCharge` | module, increase, amount |
| `SetResearchGoal` | module, goal |

Amounts are `Megacredits`. The other commands (`NextQuarter`, `NewStation`, `ShiftStation`, `OpenShuttles`,
`Advertise`, `ChooseClass`, `Deliver`, `MoveStation`, `RenameStation`, `LaunchCargoliner`, `SetupGame`) keep
their form. Files after the split, all `Game` members or functions on `GameState`:
`game/commands/Stations.cpp` (new, shift, class, deliver, move, rename, cargoliner), `Placement.cpp`
(place, change use, counts), `Money.cpp` (bank, trades), `Activities.cpp` (charge, goal, advertise,
probe, shuttles), `game/Quarter.cpp` (settlement run, next quarter). `Turn.cpp` goes.

### 3.4 `CommandCheck`

`struct CommandCheck { bool allowed; std::string reason; }` is what every command returns. `allowed` false:
`reason` is the text for the status line. `allowed` true: `reason` is empty or a note ("Placed; ..."). A
screen that greys a button calls the matching `check<Command>(...) const`, which runs the same
test without changing the game. `app/GameSession.cpp` passes the reason on and holds only texts about
loading, restarting and the host.

The status line shows the specific reason where the game has one (user's decision, 2026-12-22). "Has one" means
a text that exists in the port already, such as the reason of a `check...` function or "It is not your turn.". Where
none exists the command returns "The game refused this action.", one constant in `game/`; no new wording is made up.

### 3.5 Record names

Members replace the raw arrays; an accessor that only read or wrote raw bytes goes, and its member takes its name.

| Record | Now | Becomes |
| --- | --- | --- |
| `Player` | `pad_1a` | `savings`, `loans`, `tech_points`, `mission_points`, `type`, `module_count` |
| | `pad_c8` | `ready_stock`, `research_count`, `research_count_prev`, `enhancements`, `breakthroughs` |
| | `pad_1cc`, `charges_1`, `charges_2` | `use_percent`, `charge`, `charge_last_quarter` |
| `Technology` | `value_a_opaque`, `value_b_opaque` | `demand`, `demand_previous` |
| | `pad_18` + `varying_opaque`, `const_64`, `byte_2e_opaque` | `growth_factor`, `sponsor`, `spread` |
| | `level_letter_opaque`, `pad_34`, `level_number_opaque` | `level_letter`, `level_progress`, `ad_strength` |
| | `ids_opaque` | `modules` |
| `Planet` | `index_opaque` | `orbit` |
| `ModuleDefinition` | `operating_cost_copy`, `opaque_2c`, `tiles_opaque` | `operating_cost_last`, `connections`, `tiles` |

The original overlaps ready stock and research bytes only for m 0-8, which nothing reads: separate arrays
are right. A byte with no name that no port code reads is dropped; one that is read gets its name
from `$KB/structs.tsv`.

## 4. Tasks

### T0 (haiku): baseline

**Reads:** `$PORT/checks/run-checks.sh`.

1. Configure, build all `eos-*` targets, run `run-checks.sh cmake-build-debug` (all names).
2. Print the last lines of `cmake-build-debug/eos-check-logs/replay.log`.
3. Counts over `*.cpp` and `*.hpp` in `$PORT/{game,model,state,app,frontend,services}`: lines with `GAM-24`,
   `LegalAction`, `SettlementState`, `pad_1a|pad_c8|pad_1cc|_opaque`, `SetNextWindowFocus`; and total lines
   (`wc -l`, without `external/`, `build/` and `data/generated/`).
4. `test -x $A2`; `ls $WORK/plan`; `free -g`.

**Checks:** 9 passed, 0 failed; replay 13 cases, 212 pairs, 210 match, 55 known, 0 mismatch. **Commit:** none.

### T1 (sonnet): winner of a two-player game; probe travel time

**Reads:** `$PORT/game/Turn.cpp` (`nextQuarter` and the case `kLaunchProbe` only); `game/scoring/Scoring.cpp`;
`game/queries/Probes.{hpp,cpp}`; `frontend/Intents.hpp` (`launchProbe`); `frontend/screens/Probes.cpp`;
`/home/ubuntu/eos/p13-work/plan/bugs.cpp` (reproductions: A1 and the probe case).

1. Write `checks/q_winner.cpp` first and see it fail. For 1-4 human players and each leader: start mission 1
   with seed 0, save, load the blob into a `GameState`, set the leader's tech and mission points to 60000,
   save and load it back, process `NextQuarter`. Expect the phase `kMissionEnd`, `winnerBits() == 3 << 2p`,
   and `q::standings` naming that player as the only winner. Print the number of cases (10).
2. In `nextQuarter` delete the loop that clears `1U << p` for empty slots. An empty slot scores 0 and the
   line `if (best == 0) winner.bits = 0` covers the rest. Add to the check: nobody has points, no winner.
3. Move the travel-time rule out of `launchTargets` into `game/activities/ProbeFlight.hpp`
   (`probeQuarters(planets, planet)`: difference of the orbit numbers to Earth's, at least 1, at most 255), with its
   evidence comment. `launchTargets` and the `kLaunchProbe` case both call it. The case ignores
   `action.option`; drop the parameter from `fe::launchProbe`, and `LaunchTarget::option`.
4. The `probe` line of `checks/flows/04-probe.pkeys` and its parser in `eos_flow_check.cpp` lose the operand.
   Adapt `q_finance`, `playable_rules_check` and `ui_playthrough`.
5. `checks/q_probe_eta.cpp`: for every launch target of missions 0-6, launch it and expect the stored
   `quarters_to_arrival` to equal the ETA the query shows.

**Checks:** `flow playable-rules replay queries ui`. No expected value changes. **Commit:** the files above;
`eos port: two-player winner, probe travel time from the game (P13 T1)`.

### T2 (haiku): dead code; checks that check nothing

**Reads:** `$PORT/checks/CMakeLists.txt`; `checks/run-checks.sh`; `checks/eos_rules_check.cpp`; `$KB/notes/finance.md`
4.3 and 4.4.

Before each deletion `grep -rnw <name> $PORT --include=*.cpp --include=*.hpp --exclude-dir=build
--exclude-dir=external`. If a use shows up that this task does not name, keep the item and report it.

1. Delete, declaration and definition: `ActivityService::purge_missions_before`, `construct_mission`,
   `deliver_and_remove`, `lose_mission` and `Delivery`; construction `calculate_class`, `ClassRule`, `can_afford`,
   `ModulePlan::definition_tail_opaque` (and its one line in `Turn.cpp`); `services/Rules.hpp`;
   `TradeCashCommand::recipient_is_donor` and its branch; `splitColumns`, `nextColumn`, `endColumns`;
   `Mission::set_goal_b`; `UiState::ticks`; the unused include `<functional>` in `Widgets.hpp`.
   Let callers of `FinanceService::purchase` call `apply_charge`, then delete `purchase`.
2. Delete with their only users in the checks: `Megacredits::divide_rate`, `MegacreditDelta::positive_amount`
   (tests in `eos_model_check.cpp`); `PlayerTurnService` and `LegalActionService` in `Opponents.hpp` (the
   case at `eos_rules_check.cpp:436-451`); `ActivityInfo::techPointsPerLevel` (the progress bar in
   `Standings.cpp`, the row in `Research.cpp`, the test in `q_stations.cpp:247`; that row always showed "--").
3. Delete `eos-vector-check`: `state_trace.*`, `vector_codec.*`, `eos_probe_adapter.*` in `checks/`, its target, and
   the name `vector` in `run-checks.sh` and in the README's check table. Keep `checks/vectors/core.tsv`.
4. `check_finance_row`: the row holds no amount, so take it from the row (cash in minus cash out) and
   choose the operation by the row's `operation`; an unknown operation fails. Then add a table of bank cases
   to `eos_rules_check.cpp` from `finance.md` 4.3 and 4.4: each of the four operations once
   accepted at its exact limit and once refused one tick above it (8 cases).

**Checks:** all names (now 8). Report the lines removed (`git diff --stat`). **Commit:** those files;
`eos port: dead code and empty checks out (P13 T2)`.

### T3 (sonnet): saves keep the whole player; unused state out

**Reads:** `$PORT/state/serialization.cpp`; `state/State.{hpp,cpp}`; `model/RecordTypes.hpp`; `game/Setup.cpp`;
`game/Turn.cpp` (`runSettlement` only); `checks/eos_model_check.cpp`; `checks/q_turn_economy.cpp`
(`check_demand_changes`); `README.md` section Saves.

1. `checks/q_save_roundtrip.cpp`, written first: play mission 1 for 3 quarters with some modules in commerce
   and changed charges; save, load; compare every member of `GameState` that play changes, by name, for all
   players; compare `commerceRows` and `researchRows` before and after; then `NextQuarter` on both and compare the
   two new saves byte for byte. It must fail now (use % and last charge). List any other member it finds.
2. Save and load `Player::pad_1cc` and `charges_2`, and anything else step 1 found.
3. One format: write the minor blocks always, in one place with the record they belong to; drop every
   `minor >=` branch. The header stays: major 5, minor 0; any other pair is refused (a file with
   minor 3 too). Delete the block in `runSettlement` that redraws missing growth factors, and
   the minor-0 part of `check_demand_changes`.
4. Delete `GameState::accounts`, `market_values`, `progress`, `events`, `Station::modules`, the types `Account`,
   `MarketValue`, `Progress`, `Event`, `ModuleInstance`, and `write_u32_array`/`read_u32_array`, with their uses in
   `Setup.cpp`, `State.cpp`, `eos_model_check` (the poisoned account case: poison a field that still
   exists and is validated) and `playable_rules_check.cpp:224`.
5. `validate()`: build the set of station ids once, before the loop; refuse a station owner above 3, a probe
   world or body outside the planet table, and a flight whose type has no definition. If a state that a
   check or the replay makes is refused, stop and report it.
6. Replace `checks/vectors/save-before-t18.bin` in `legacy_blob_check` by a blob built in memory: a saved state
   with major 1 in the header. Delete the file. Rewrite README's Saves section (one format, no older
   saves, no `EOS_SAVE_DIR`).

**Checks:** `model flow playable-rules replay queries ui`. Changed values allowed: the version bytes. **Commit:**
those files; `eos port: saves keep use % and last charge, one save format (P13 T3)`.

### T4 (sonnet): capture the original's bank figures

**Reads:** section 3.1; `$KB/analysis/settle_capture.py`; `$KB/analysis/settle-scenarios.tsv` (row `sponsor-m00`);
`/home/ubuntu/eos/p13-work/plan/bankrun.py` (a working run of one case); `$KB/notes/finance.md` 4.5;
`$KB/notes/activities.md` R4, R13; `$KB/vars.tsv` rows `D0C0`-`D0CC`, `D0E0`-`D0FC`.

1. `$KB/analysis/bank_capture.py --a2 --images --states --work --out [--case]`, built from `bankrun.py`: root
   `m00`, keys `Return,Return`, the poked bytes written at `$7200+off` and `$F000+off`, a saved state at the
   end, figures read from bank 2. It writes the file of 3.1 and prints, per case, original against rule.
2. Cases: `nothing` (no modules); `profit` (`bankrun.py`'s case); `rounding` (two modules whose products both
   end in .5 before the division, so per-module and total rounding differ); `loss`; `loss-below-zero`
   (last_quarter_cash smaller than the loss); `limit-floor` (profit 2499) and `limit-edge` (2505);
   `loans-over` (loans above the limit); `op-costs` (`+$24` poked to differ from `+$20`); `sponsored` (player 0
   sponsors a technology with module 9, `research_prev` 2, `research_now` 3); `last-module` (only module 27).
3. Where the original differs from 3.1, the original wins: write what the run shows, correct the rule in the note, and
   say so in the report. If `sponsored` differs and you cannot say why, leave the case out and report.
4. `finance.md` 4.5: replace "filled by routine D374, not read" by the exact rule, add the sponsor part and the
   formula of `$D0FC`. `activities.md` R4: `F3E4` is the last quarter's operating cost. `vars.tsv`: the rows
   the runs settle become `observed`, evidence `bank_capture.py`.

**Checks:** the script run twice gives the same bytes; `$KB/check-disks.sh`; `git diff --check`; cases and
differing figures (expected: 11 and 0). **Commit:** the script, the `.tsv`, the two notes, `vars.tsv`;
`eos: bank figures captured from the original (P13 T4)`.

### T5 (sonnet): money fields, dialog errors, module selections

**Reads:** `$PORT/frontend/imgui/Widgets.{hpp,cpp}` (`moneyInput`, `parseMoney`); `frontend/UiState.hpp`;
`frontend/screens/{BalanceSheet,Shuttles,StationPanel}.cpp`; `frontend/host/{FileDialogs.hpp,FileDialogs.cpp,Main.cpp}`;
`app/GameSession.{hpp,cpp}` (`apply`); `checks/{ui_balance,ui_shuttles,ui_advanced,ui_quit,q_session}.cpp`;
`/home/ubuntu/eos/p13-work/plan/s2.cpp` (trials of the money field).

1. `moneyInput`: without `EnterReturnsTrue`; the value follows every edit. While the field is being edited keep the
   text as typed ("12." must not become "12.0"); text that does not parse leaves the value alone (this last rule is replaced by T17). New
   case in `ui_balance.cpp`: click the field, send the characters `12.5` through `ImGuiIO`, click Borrow
   without Enter, expect loans of 125 ticks. The same for Trade Cash. (`InputText` without the flag gave 125 in a trial.)
2. Own selections in `UiState`: `tradeModule`, `tradeTechnology`, `loadModule`, `deliverModule`. Balance Sheet, Shuttles and
   the station panel's Deliver use only their own; `ui.module` belongs to the Station Builder, `ui.activity` to
   Commerce and Research. New case: choose a module in Stations, draw Balance and Shuttles, expect it still chosen.
3. File dialogs: a null file list is an error, an empty one is Cancel (SDL_dialog.h). Add `ChosenFile::Kind::Error`
   with `SDL_GetError()` as text; `Main.cpp` shows "The file dialog failed: <text>" in `ui.status` and ends a
   pending Save and Quit as `Failed`.
4. `GameSession::apply` returns an empty reason for Save and Load, and `afterOutcome` leaves on
   `kSave`/`kLoad` requests by kind, not by the text `"host"`. A finished load must still open the game screen: if the
   two cannot be told apart by kind, add `IntentKind::kLoadRequested`.

**Checks:** `queries ui`; build the application once (rule 9). The dialog error is not covered by a check: say so. **Commit:** those files;
`eos port: typed amounts, dialog errors, own module selections (P13 T5)`.

### T6 (sonnet): last quarter's figures as in the original

**Reads:** section 3.1; `$PORT/checks/vectors/bank-figures.tsv`; `game/finance/Finance.{hpp,cpp}`;
`game/queries/{Finance,Commerce,Research}.{hpp,cpp}`; `game/Turn.cpp` (the bank case); `app/GameSession.cpp`
(`bankReason`); `checks/{q_finance,q_stations}.cpp`; `$KB/notes/finance.md` 4.3-4.5.

1. `game/finance/LastQuarter.{hpp,cpp}` (add to `CMakeLists.txt`): `lastQuarter(const GameState &, player)` returns every
   figure of 3.1, and the four per module. Move `isSponsored` there from `queries/Research.cpp`.
2. The bank command, `q::bank`, `q::incomeStatement` (all ten rows) and `q::commerceRows` (`expect`, `receive`,
   `profit`, `totalOp`) use it. Total Op becomes last quarter's modules times last quarter's cost, so
   that Receive - Total Op = Profit as on the original screen. The fields stay `std::optional`; do not edit
   `frontend/`: the screens already show a value when there is one.
3. Delete `FinanceService::loan_limit(Income)`, `Income` and `profit(Income)` when nothing uses them. Remove the "not
   ported" comments in `Finance.hpp` and `Commerce.hpp`.
4. `checks/q_bank_figures.cpp`: for every case of the file build the state from the `in` rows and compare each
   `out` row through the queries; then borrow exactly `loan_room` (accepted) and one tick more (refused).
5. Add to `q_finance.cpp`: withdrawing savings does not change the loan limit.

**Checks:** all names. Changed values allowed: loan limits in `q_finance`, `totalOp` in `q_stations`, texts of the
Balance and Commerce screens in `ui_*`. **Commit:** those files; `eos port: loan limit and income from last
quarter (P13 T6)`.

### T7 (sonnet): one page layout, popup modals, check boxes

**Reads:** section 3.2; `/home/ubuntu/eos/p13-work/plan/s2.cpp`; `$PORT/frontend/imgui/{Widgets,Headless}.{hpp,cpp}`;
`frontend/screens/*.cpp`; `frontend/UiState.hpp` (modal functions); `checks/ui_*.cpp`.

1. Write `Layout.{hpp,cpp}` of 3.2. All screens use it; the numbers `84.0f`, `28.0f` and the window flags go from
   `frontend/screens/`.
2. Turn every modal into `beginModal`: Title Options, Briefing, New Station, Launch Probe, News, Mission End, Encyclopedia,
   End quarter, Quit. Remove `SetNextWindowFocus` and the `BeginDisabled(ui.modal ...)` of the pages (also
   `modalOpen` in `StationBuilder.cpp`): the popup blocks the page.
3. Esc and the function keys act as before (`ui_quit`, `ui_stations` cover them); Quit over an open modal returns to it on
   Cancel. The popups `##usemenu`, `##newclass` and Rename stay.
4. `imgui::checkbox(label, value)` in `Widgets`, recorded like the others; it replaces `tickBox` in `NewGameSetup.cpp`.
5. Remove the unused parameters `drawTitle(game)`, `drawNewGameSetup(game)`, `drawEncyclopedia(intents)`,
   and the `(void)game` of `drawClassChooser`.

A check that expected `click()` to return false for a page widget under a modal may instead click it and expect
that nothing changed: state and `ui` equal before and after. That is the only allowed change of an
assertion. Do not change colours, sizes or texts, except that ImGui now dims the page behind a modal.

**Checks:** `ui queries`; `grep -rn "SetNextWindowFocus\|84\.0f" $PORT/frontend/screens` prints nothing; build the application once
(rule 9). **Commit:** those files; `eos port: one page layout, popup modals (P13 T7)`.

### T8 (sonnet): typed commands, `Turn.cpp` split

**Reads:** section 3.3; `$PORT/game/{Game,Controller}.hpp`; `game/Controller.cpp`; `game/Turn.cpp`; `app/GameSession.cpp`;
`frontend/Intents.hpp`; the uses of `LegalAction` (`grep`).

Three commits, checks green after each.

1. `checks/q_refusals.cpp`: through `GameSession`, one refused case per command and per distinct reason, comparing the
   full status text, and the notes of an accepted placement. Print the count. This check must not change in
   steps 2-3 or later.
2. The commands of 3.3 replace `LegalAction`, its kinds, `applyAction` and `acceptAction`. Shared steps
   (player's turn, copy, `validate`, commit) sit in one function that every command uses. The command
   structs carry no unused field. `Intents.hpp` keeps its function names. Drop the unused `settle`
   parameter of `Controller::process`. In the checks only the construction of commands changes.
3. Split `Turn.cpp` into the files of 3.3: moves only (`git diff --color-moved` shows no edited line apart from
   includes and namespaces). Update `CMakeLists.txt`.

**Checks:** all names; `grep -rn LegalAction $PORT --include=*.?pp --exclude-dir=build` prints nothing. **Commit:**
`eos port: refusal texts checked (P13 T8)`, `eos port: typed commands (P13 T8)`, `eos port: Turn.cpp split
(P13 T8)`.

### T9 (sonnet): shared screen pieces

**Reads:** `$PORT/frontend/screens/{Commerce,Research,Standings,Encyclopedia,ActivityFocus}.*`; `frontend/Format.hpp`;
`frontend/imgui/Widgets.{hpp,cpp}`; `frontend/UiState.hpp`; `checks/ui_{commerce,research,standings,encyclopedia}.cpp`.

Do not edit `Intents.hpp`, `Shuttles.cpp`, `StationBuilder.cpp` or `StationPanel.cpp` (another task has them).

1. `screens/ActivityPanel.{hpp,cpp}`: the 4x4 activity grid, the detail block and the module-table frame (row
   highlight, focus clicks) that Commerce and Research both draw. Each screen keeps its own columns.
2. One `levelText` and `levelColour`, used by Research and Standings. Both print the level as "B 07".
3. One money formatter: `Format.hpp money` calls `Megacredits::format`, and `formatMoney` in `Widgets` goes or
   calls it. Same text for the same value, negative ones too.
4. Encyclopedia search: `ImGuiTextFilter`, so that case does not matter and `-word` excludes. The filter object lives in
   `UiState` only if it needs no ImGui header there; else keep the text in `ui` and build the filter per frame.
5. Move the function bodies of `UiState.hpp` to `frontend/UiState.cpp`. The header keeps types and declarations.

**Checks:** `ui queries`. Changed values allowed: "B 7" to "B 07" in Standings; one new search case with other
capitals. Report the line counts of the four screens before and after. **Commit:** those files; `eos port: shared
screen pieces (P13 T9)`.

### T10 (sonnet): commands say why they refuse

**Reads:** section 3.4; `$PORT/game/{Game,Controller}.hpp`; `game/Controller.cpp`; `game/commands/*.cpp`;
`app/GameSession.{hpp,cpp}`; `game/queries/{NewStation,Advanced}.{hpp,cpp}`; `checks/q_refusals.cpp`.

1. Every command and `Controller::process` return `CommandCheck`. The bank's reasons, "It is not your turn.", the
   placement note and the "Not changed on <station>:" prefix move from `GameSession.cpp` to the commands.
2. `queries/NewStation.cpp` gets its reasons from `checkNewStation`. `queries/Advanced.hpp`: `q::Check`, `fromCheck` and the five
   `can...` wrappers go; the screens call `game.check...`. `canShift` becomes `checkShiftStation`.
3. Texts (changed after the review, user's decision on Q1). A command that refused with "The game refused this action."
   returns the specific reason of 3.4 where the game has one. In `checks/q_refusals.cpp` only an expected value that is
   `kGeneric` may change, and only to a text the port already has; every other expected text stays, also the two
   turn texts (status "It is not your turn.", placement tooltip "Not your turn": the command tests the turn first).
   Accepting or refusing itself never changes. `CommandCheck` converts to `bool` explicitly, so checks need few edits.
4. The report lists each changed text: the command and its cause, old text, new text, and where the new text comes
   from (`file:line` before your change); and each case that stays generic.

**Checks:** all names; the diff of `q_refusals.cpp` changes only `kGeneric` values. `GameSession.cpp`: report lines before and
after (now 186).
**Files:** those of the Reads line, and where a call or a type name must follow: `frontend/screens/*.cpp`, `frontend/UiState.*`,
`checks/*.cpp`, `game/Quarter.cpp`, `game/Setup.cpp`, the CMake lists. **Commit:** those files; `eos port: commands return their reason (P13 T10)`.

### T11 (sonnet): one way to start a game

**Reads:** `$PORT/game/{Game,Controller}.hpp`; `game/Setup.cpp` (from `missionRuleDefaults` on; the functions above it belong
to another task); `frontend/UiState.{hpp,cpp}`; `frontend/screens/NewGameSetup.cpp`; the uses of `NewGame` (`grep`).

1. Delete `NewGame`, `Game::startNewGame`, `Controller::newGame`; `setupGame` takes over `startWithFlags`. The checks that used
   them send `SetupGame` with shuttles, sponsors and ads on, which starts the same state. If a check needs a
   game `SetupGame` refuses, stop and report.
2. `SetupForm`, `SetupSlot`, `SlotType` and `kNameLimit` go: `ui.setup` is a `game::SetupGame` (an Off slot is
   `PlayerKind::kEmpty`). `setupGameOf` stays as the last step that cleans the names and empties Off slots.
3. The seed is `std::uint16_t` everywhere. `Game::mission_` and `rng_seed_` go (read `state_.play`). Kind, colour and name of a
   player are stored once, in the state; `players()` builds its answer from it; `restore` loses the
   copies and keeps every refusal.
4. Rename `PlayerType::kHumanBeforeSettlement` to `kHumanOpenedShuttles` (it is set by the first look at Shuttles).

**Checks:** all names, no changed value. **Commit:** those files; `eos port: one way to start a game (P13 T11)`.

### T12 (sonnet): random source, names, constants

**Reads:** `$PORT/model/Rng.{hpp,cpp}`; `game/GameConstants.hpp`; `game/Setup.cpp` (above `missionRuleDefaults` only);
`game/queries/{Modules,Stations,NewStation,Probes}.{hpp,cpp}`; the lines `grep -rn "GAM-24\|GAM-08" $PORT/game` prints, and the
KB note section each names (`$KB/notes/turn.md` 4.3 for the quarter end).

Do not edit `Game.hpp`, `Controller.*`, `UiState.*` or `NewGameSetup.cpp` (another task has them).

1. `model::Random` implements `RandomSource`; the three identical adapters (`StateRng` in the commands, `StateRandom` in
   `Setup.cpp`, one in `checks/settle_replay.cpp`) go.
2. One `q::moduleName`, one `q::planetNames`, one `q::bodyName`. They replace `moduleNameOf` (StationPanel), `moduleName`
   (BalanceSheet), `findModule` (Shuttles, where only the name is needed), the name joins in the Commerce, Research and
   Encyclopedia queries, the maps built from `launchTargets` in StationBuilder and StationPanel, and the
   three body-name functions in `queries/`. Remove the unused parameters of `launchTargets` and `probePrice`.
3. Every `unexplained: GAM-24` and `GAM-08` line: a size or special value becomes a constant in `GameConstants.hpp` (module
   types 40, technologies 16, planets 9, bodies 14, commerce types 20, stations per player 32, flights 128,
   grid 12, connection mask `0x0F`, cargo `0x28` (the second and later tons of one load, not "empty"; activities.md R8), winner mask); a random range gets the KB step it comes
   from as its comment. The words `unexplained: GAM-..` go. A value with no source: keep it, write
   `unexplained: <what is unknown>`, and list it in the report.

**Checks:** all names, no changed value; `grep -rn "GAM-[0-9]" $PORT/game` prints nothing. **Commit:** those files;
`eos port: one random source, shared names, named sizes (P13 T12)`.

### T17 (sonnet): money fields show a bad value

Added after T10 (user's decision, 2026-12-22; steps 2 and 6, an amount of 0 is unfinished and no red after a successful
action, approved the same day). It runs in wave 6b beside T18, which shares no file with it, after T11 (`UiState`, `Game.hpp`) and T12
(`BalanceSheet.cpp`, `commands/`) and before T13, which renames across all of these files.

**Reads:** section 3.4; `$PORT/frontend/imgui/Widgets.{hpp,cpp}` (`moneyInput`, `parseMoney`, `button`); `frontend/UiState.{hpp,cpp}`;
`frontend/screens/BalanceSheet.cpp` (`drawBankRow`, Trade Cash); `game/commands/{Common.hpp,Money.cpp}`; `game/Game.hpp`;
`checks/{ui_balance,ui_harness,q_refusals}.cpp`; `checks/CMakeLists.txt`.

Replaces the rule of T5 that a field which does not parse keeps the last valid amount. The five money fields are the four
bank rows and Trade Cash.

1. The state logic is a plain type without ImGui in `frontend/MoneyEntry.{hpp,cpp}`: the typed text, the last good value, and
   whether the field is active and edited. From these and the game's answer it gives: valid or not, red or not, the message.
   `UiState` holds one per field instead of the `std::int64_t` amounts. The presets (25%, 50%, Max) set text and value.
2. Three states, tested again every frame:
   * *Good*: the text parses and the game would accept the amount. No outline; the button is enabled.
   * *Unfinished*: empty, 0, or ending in a point ("12."). The button is disabled. Not red while the field is active; red when
     it loses focus like that after an edit.
   * *Bad*: anything else, as "12.55", "1.2.3", a minus sign, or an amount over the limit. Red at once, button disabled.
3. A bad or unfinished text stays as typed, also when the field loses focus; it is never reset to the last good value and
   never reformatted. Esc in the field restores the last good value and its text, and only that (it must not also close or
   leave the page).
4. Red: an outline round the field for as long as the value is bad, and the message in red beside the field. Messages: for a form
   error "Use one decimal place, like 12.5"; for an amount the game's own reason ("Enter an amount first.", "The amount is
   more than your savings.", ...). For that add `checkBank` and `checkTradeCash` as `const` functions beside the commands (3.4);
   the commands and their texts do not change. No limit is computed in `frontend/`.
5. The last good value is used only by Esc. No button ever sends it while the text says something else.
6. A field the user has not edited, or whose amount was just sent by its button, is not red even when the amount no longer fits
   (after a deposit of Max the cash is 0); its button is disabled. The next edit makes it an edited field again.
7. Optional: a brief flash of the outline when Enter is pressed on a bad value. Leave it out if it needs a timer the harness
   cannot drive.

New check `checks/q_money_entry.cpp`, without a window or ImGui: each state of step 2, the change of "12." from neutral to red on
loss of focus, text kept after loss of focus, Esc, step 6, and each message. New cases in `ui_balance.cpp`: a bad amount
draws the message and its button does nothing (no intent, state unchanged); after correcting one digit the button sends the
corrected amount; "12.5" and the button without Enter still works. Where an old case expects "Enter an amount first." in the
status line after a click on a button that is now disabled, it may expect the disabled button instead: one line of reason each.

**Checks:** all names, no other changed value, `q_refusals.cpp` no diff; build the application once (rule 9). The colour itself is
seen by no check: say so. **Files:** those of the Reads line, the two new files with their CMake lists, `PLAYTEST.md` (a line on bad
amounts). **Commit:** those files; `eos port: money fields show a bad value (P13 T17)`.

### T18 (sonnet): the sponsor refund of last quarter

Added after wave 5 (user's decision, 2026-12-22; it settles open item O1). It runs in wave 6b beside T17, or directly after it,
and before T13 and T16.

**Reads:** section 3.1; `$PORT/game/finance/LastQuarter.{hpp,cpp}`; `checks/q_bank_figures.cpp`; the rows of case `sponsored` in
`checks/vectors/bank-figures.tsv`; `$KB/notes/finance.md` 4.5; `$KB/notes/port-gaps.md`; `$KB/notes/opponents.md` lines 80-100 (the
wording used for a deliberate difference); `$WORK/o1/run.py` and the `out` rows of `$WORK/o1/out.tsv`.

The original takes the sponsor part of last quarter's expenses from the modules in research *now*, with no clamp. Observed
(`$WORK/o1/run.py`, cases of `bank_capture.py`; module 9, operating cost 20 ticks, all its modules sponsored):

| Case | Owned last quarter | In research now | `$D0E8` | Profit | Loan limit |
| --- | --- | --- | --- | --- | --- |
| `refund-over` | 2 | 5 | 4294967236 (-60) | 60 | 500 |
| `refund-over-big` | 1 | 200 | 4294963316 (-3980) | 3980 | 796 instead of 500 |

The Income Summary then prints "Operating Expenses 1677715.6". The port shall not copy this.

1. `lastQuarter` subtracts `research_count_prev(m) x cost` for a sponsored module, not `research_count(m)`. The comments in
   `LastQuarter.{hpp,cpp}` say that the port differs here on purpose, why, and where the original's behaviour is recorded; the
   words "not captured" go. `expenses` keeps its signed type. `settlement/Upkeep.cpp` (cash at the quarter end) does not change.
2. `bank-figures.tsv` stays as the original gave it. In `q_bank_figures.cpp` the case `sponsored` is a named, commented difference
   with its own expected values: `expenses` 160 (original 140), `profit` 19040 (19060), `this_quarter_cash` 21040 (21060), `loan_limit`
   3808 (3812), `loan_room` 3608 (3612), `total_cash` 9608 (9612). `expected` and `actual` stay. If a figure comes out
   different, stop and report. Every other case still matches the file.
3. New case of the port's own in `q_bank_figures.cpp`: the values of `refund-over` (2 owned last quarter, 0 of them in research then,
   5 in research now); `expenses` is 40, not below 0, and the loan limit is 500.
4. KB: `finance.md` 4.5 gives the original's behaviour as observed, with the two rows above and the command, and the port's
   difference in the wording of `opponents.md`; one row or line in `port-gaps.md` points to it.
5. Optional: the case `refund-over` in `bank_capture.py`, with `$D0E8` read as signed. Then the file gains that case, no old row
   changes, a second run writes the same bytes, and `q_bank_figures.cpp` names it as the second difference. Leave it out if
   more than the script and the file would have to change.

**Checks:** all names; changed values only those of step 2; replay line unchanged. Write no task id in a code comment.
**Files:** those named in steps 1-5; none in `frontend/` or `game/commands/`. **Commit:** those files; `eos port: sponsor refund from
last quarter's research (P13 T18)`.

### T13 (sonnet): named record fields

**Reads:** section 3.5; `$PORT/model/RecordTypes.hpp`; `state/{State,serialization}.cpp`; `game/SettlementMapping.cpp`;
`checks/replay/OriginalState.cpp`; the uses of the old names (`grep`); `$KB/structs.tsv` (rows of the four records).

1. Rename and split the fields of 3.5, one record per commit (player, technology, planet and module). Bytes of the
   original are decoded once, in `State.cpp` (disk record) and `OriginalState.cpp` (memory).
2. The save writes named fields, each once: fold the late blocks (technology demand, module prices) into their record.
3. Delete the other `pad_..` and `.._opaque` fields of the mission, planet, technology, module and vehicle records that
   only `State.cpp` fills and nothing reads. Keep the `pad_..` fields of `Station` and `VehicleState`.
4. `data_parity.cpp` compares generated data, which keeps its raw names: leave `data/generated/` alone.

**Checks:** all names, replay line unchanged; a `grep -rnwE` for the names in the "Now" column of 3.5 in
`$PORT/{game,frontend,app,model}` prints nothing (`state/State.cpp` may name generated fields); list
the `pad_..` and `.._opaque` names that are left, with the reason. **Commit:** three commits;
`eos port: named <record> fields (P13 T13)`.

### T14 (sonnet): one station, probe and flight type

**Reads:** `$PORT/model/RecordTypes.hpp` (`Station`, `Probe`, `VehicleState`); `game/construction/Construction.{hpp,cpp}`;
`game/activities/Activities.{hpp,cpp}`; `game/commands/*.cpp`; `game/opponents/*`; `checks/eos_rules_check.cpp`.

1. `ConstructionService` works on `model::Station`; `construction::Station`, `stationFromState` and `stationToState` go. Keep
   placement order and refusals exactly.
2. `ActivityService` works on `model::Probe` and `model::VehicleState`; `activities::Probe` and `ShuttleMission` go. Loading a flight
   writes the continuation slots (`$28`) itself, so the command no longer patches them afterwards.
3. `eos_rules_check` builds model records; its expected values stay.
4. Move `count_anchors`, which only checks use, to `eos_rules_check.cpp`.

If step 1 needs a field `model::Station` lacks, stop and report. **Checks:** all names, replay line unchanged. Report
total port lines before and after. **Commit:** one per step; `eos port: one <type> type (P13 T14)`.

### T15 (sonnet): the quarter end on `GameState`

**Reads:** `$PORT/game/settlement/*.{hpp,cpp}`; `game/SettlementMapping.{hpp,cpp}`; `game/Quarter.cpp`;
`checks/{settle_replay,eos_flow_check,eos_rules_check,eos_model_check,q_news,q_technology_spread}.cpp` (uses of `SettlementState`).

1. `struct SettlementScratch`: only what lives during one quarter end: `research_tries`, `advanced_research_tries`,
   `station_quotas`, `probe_quotas`, `outer_planet_permission`. The news goes straight to the state's queue.
2. Each step takes `(GameState &, SettlementScratch &, RandomSource &)`. Convert one step file per commit or a few at a time;
   until the last one, the runner may map before and after the old steps. After each, the replay line must be the same.
3. `SettlementState`, its parallel structs and `SettlementMapping.*` go. `quarterEndTopic` moves to `Events` or `Quarter.cpp`.
4. `RuleStatus`, `statusOf`, `SettlementReport::status` and `count` go: all 15 steps are ported. The replay's `skip` count stays in its
   output line, from its own skip list.
5. Order matters where a step reads what an earlier one wrote. The mapping made one copy at the start: before converting a
   step, check that it does not read a field that an earlier step changes and the mapping did not carry
   over. If it does, stop and report the field.

**Checks:** all names after the last commit; `replay flow rules` after each: 212 pairs, 210 match, 55 known, 0 mismatch, and no
diff in `settlement-known.tsv`. `grep -rn SettlementState $PORT --include=*.?pp --exclude-dir=build` prints nothing.
**Commit:** `eos port: settlement <steps> on GameState (P13 T15)`.

### T19 (sonnet): money fields reset; News after the first briefing

Added after wave 7 (user's decisions, 2026-12-22; they settle the open items O2 and O3). Runs in wave 9 beside T15 and T20.

**Reads:** `$PORT/frontend/UiState.{hpp,cpp}`; `frontend/MoneyEntry.hpp`; `frontend/screens/TopBar.cpp`; `drawBriefingModal` in
`frontend/screens/NewGameSetup.cpp`; `drawNewsModal` in `frontend/screens/Standings.cpp`; `game/queries/News.hpp`; `checks/ui_balance.cpp`; in the
other checks only the uses of `closeTopModal`, `Modal::Briefing` and `"Begin"`; `$KB/notes/news.md` 4.1; `$KB/notes/port-gaps.md`; `$KB/notes/opponents.md`
lines 80-100 (the wording used for a deliberate difference).

Commit 1, money fields. Today a field left edited and bad stays red for the next player or game.

1. One function in `UiState` puts the five `MoneyEntry` (`deposit`, `withdraw`, `pay`, `borrow`, `tradeCash`) back to new ones. Call it in
   `enterGameplay` (new game, load, restart) and where `TopBar.cpp` changes `ui.player`. Not at Next Quarter, and not on a
   change of tab. T21 adds the price fields to the same function.
2. New case in `ui_balance.cpp`: a bad amount in a bank field and in Trade Cash; after each of new game, load, restart and change
   of player the text is "0.0", nothing is red and no message is drawn. After a change of tab and back the bad text is still there.

Commit 2, News on the first turn. The first settlement, run when the game starts, already has news; the original shows it only from
the View menu, and the port copies that.

3. When the player closes the mission briefing, the News modal opens at item 1 (`newsItem` 0), as after Next Quarter. Without news
   (`queries::newsPages` empty) nothing opens. The Begin button and Esc (`closeTopModal`) use the same function; `closeTopModal` may take
   the game as a parameter.
4. The briefing opens only for a new game and a restart (`afterOutcome`), never after a load, and no menu opens it again
   (the Encyclopedia shows its text as a page). So no flag is needed; if you find another way to open it, that way must not lead to
   the news.
5. Quit and then Cancel over the briefing goes back to the briefing (`modalBeforeQuit`), and closing it then opens the news. Save and
   Quit drops the open modal today, also when the save dialog is then cancelled: leave that.
6. New cases: new game with Begin; new game with Esc; restart; load (no briefing, no news modal); a game whose news queue is empty; Quit
   and Cancel over the briefing; the Encyclopedia's briefing page opens no news.
7. KB: `news.md` 4.1 keeps the original's behaviour and adds the port's deliberate difference; one line in `port-gaps.md`.

**Checks:** all names, `q_money_entry`; replay line unchanged; build the application once (rule 9). **Values that may change:** only the state
after a briefing is closed, from no modal to News. Expected: `q_session.cpp` 43, `ui_playthrough.cpp` 125, `ui_setup.cpp` 223, and
the fixture in `ui_quit.cpp` 52. The fixtures that close the briefing with `closeTopModal` need a second step for the news: `ui_module_art`,
`ui_commerce`, `ui_encyclopedia`, `ui_shuttles`, `ui_advanced`, `ui_probes`, `ui_standings`, `ui_research`, `ui_stations`, `ui_balance`. List each line changed; any other
changed value is a stop. **Files:** those above, `PLAYTEST.md` (one line). **Commit:** two; `eos port: money fields reset (P13 T19)` and `eos port: news on
the first turn (P13 T19)`.

### T20 (sonnet): growth default, class names, news spaces

Added after wave 7 (user's notes on the running program, 2026-12-22). Runs in wave 9 beside T15 and T19.

**Reads:** `$PORT/frontend/UiState.cpp` (`newSetupForm`, `openNewGame`); `frontend/screens/NewGameSetup.cpp`; `game/queries/Stations.cpp` (`kClassRows`);
`game/queries/News.{hpp,cpp}`; the uses of `stationClassName` and `className` (`grep`); `checks/{ui_setup,q_stations,q_advanced,q_news}.cpp`; `$KB/notes/news.md` sections 3 and 5;
`$KB/notes/port-gaps.md`; `$KB/notes/opponents.md` lines 80-100 (wording of a deliberate difference); for step 2 `grep` in `$KB/strings.tsv`,
`$KB/game-texts.tsv` and `$KB/notes/{data,construction,manual-rules,manual-differences}.md`.

1. **Technology growth.** `newSetupForm` ticks `ownTechnologySpread`; the default in `game::SetupGame` stays false, so checks and the replay that build it
   directly do not change. The heading "For testing (unticked is as in the original)" becomes "Changed from the original (untick to play as the
   original)". The box is still the player's choice and still reaches `SetupGame`.
   A check that starts a game through the form and then pins a figure that moves with the technology levels gets
   `ui.setup.ownTechnologySpread = false` in its fixture; its values stay.
2. **Station class names.** `kClassRows` holds the full names: Science Lab (`$21`), Communications Base (`$22`), Life Science (`$24`), Transportation Base (`$28`),
   Construction Base (`$30`), Space Hospital (`$08`), Settlement (`$0A`), Materials Plant (`$0C`), Fabrication Plant (`$0D`), Space Colony (`$0E`), Jupiter Explorer (`$0F`). The other
   names are already full. Report for each of the eleven its source (KB row or note) or that it is a reading of the short form; "Life Science" and "Jupiter
   Explorers" are in the briefing of mission 6 (`game-texts.tsv`). If a KB source gives another full name, use that one and say so.
   The comment above the table says that the original prints the short forms (keep them in it) and that the port differs on purpose; one
   line in `port-gaps.md`.
3. The name is also part of the refusal "Bad Cargo for <class>" (`commands/Stations.cpp`): it becomes long there too. Look for the same short forms
   in other texts the port builds (hints, refusals, the module and class pages) and list them; "You need more TransBases for new stations" is a
   disk text (`d1:0A:0F`): do not change it or any other disk text.
4. Check that the longest names fit where they are drawn: the station list row of the Station Builder, the station panel, the class choices, the Encyclopedia list.
   Measure with `CalcTextSize` against the width available in a check or a scratch probe and give the numbers. Widen a fixed width only if one does not fit.
5. **News.** `newsSentence` collapses a run of spaces to one, trims each line, and drops a space before "." and ")". So "(25.0  mission points)." becomes
   "(25.0 mission points).", "module to 3.0 ." becomes "module to 3.0.". The disk texts in `data/generated/` and their typos ("Buchanon") stay.
   The header, From and Topic are not touched. `news.md` section 5 item 5 told the implementer to keep the spaces: it now says that the original has them and
   that the port removes them on purpose; one line in `port-gaps.md`.

**Checks:** all names; replay line unchanged; build the application once (rule 9). **Values that may change**, one line of reason each:
`ui_setup.cpp` 336, 337 and the heading at 342, and the click case after it (the box starts ticked, a click unticks it, the unticked value reaches `SetupGame`);
`q_stations.cpp` 156, 157; `q_advanced.cpp` 165, 172-174, 221; in `q_news.cpp` the sentences from line 340 on, only their spaces: a diff that ignores spaces must be empty.
Any other changed value is a stop. **Files:** those above. T19 edits other functions of `UiState.cpp` and `ui_setup.cpp` at the same time, T15 the settlement
cases of `q_news.cpp`: keep to your parts. **Commit:** one per part; `eos port: <part> (P13 T20)`.

### T21 (sonnet): Commerce and Research tables

Added after wave 7 (user's notes on the running program, 2026-12-22). Runs alone in wave 9b, after T19 and T20.

**Reads:** `$PORT/frontend/screens/{ActivityPanel.hpp,Commerce.cpp,Research.cpp}`; `frontend/imgui/Widgets.{hpp,cpp}` (`selectable`, `markTableRow`, `moneyInput`, `markBadField`, `errorText`);
`frontend/MoneyEntry.{hpp,cpp}`; `frontend/Intents.hpp` (`setCharge`); `frontend/UiState.{hpp,cpp}`; `drawBankRow` in `frontend/screens/BalanceSheet.cpp`; `game/queries/{Commerce,Research}.hpp`; `Game::setCharge` in
`game/commands/Activities.cpp`; `checks/{ui_commerce,ui_research,q_money_entry,ui_harness}.cpp`.

1. **One highlight.** `drawModuleTable` passes `focus.hasModule(row.id)` to `imgui::selectable` (blue name) and to `markTableRow` (yellow row). Pass
   `false` to the first: only the yellow row stays, for a clicked activity and for a clicked module.
2. **Price.** In Commerce one column "Price" holds an editable money field and the buttons -1.0, -0.1, +0.1, +1.0; the column "Charging" goes. Labels of the buttons
   stay (`+1.0##charge9+10`); the field is `Price##<module id>`. Field and buttons work only on the player's turn.
   * No new command: `SetCharge` stays a direction and an amount. A helper in `Intents.hpp` turns a typed price into the difference to the charge
     now, and gives no intent when they are equal. The frontend tests no game limit.
   * One `MoneyEntry` per commerce module (ids 9-28) in `UiState`. While the user is not editing a field, it shows the charge now, so it follows the
     buttons, the quarter end and a load.
   * A good price is sent on Enter and when the field loses focus after an edit, never at each key. Clicking a button while editing first sends the
     typed price, then the step: the step counts from the typed price (charge 3.0, typed 5.0, click +1.0 gives 6.0; never 4.0, 5.0 or 8.0), and the field shows it.
     While the text is bad or unfinished the four buttons of that row are off, so no step works on a price the field does not show
     (added by the coordinator before the launch).
   * The rules of T17 hold: a bad or unfinished text stays as typed, is red with its message, and sends nothing; Esc restores the charge now. One
     difference: 0 is a good price, because the buttons can reach it. That is an option of `MoneyEntry` for these fields only; the
     five others keep 0 as unfinished. A price above the largest `Megacredits` is bad, not cut to the largest value.
   * The message must not widen the table: draw it under the field in the same cell. The function of T19 resets these fields too.
3. **Last quarter.** Both tables get two header rows. The upper one says "Last quarter" once, over the columns that hold last quarter's figures; the names below lose
   "(last qtr)". The order in Commerce: Module, In Commerce, Price, To Operate, then % Use, Charged, Total Op, Expect, Receive, Profit under "Last quarter". In
   Research: Module, In Research, To Operate, Total Op, then Enhancements, Breakthroughs under "Last quarter", then Goal, Sponsored. Research's Total Op stays outside: it is the cost now
   times the modules now (`queries/Research.cpp`); Commerce's is last quarter's (`queries/Commerce.hpp`). ImGui tables have no cell that spans columns: draw the
   upper text with the table's own draw list or clip rectangle over the group. Both rows stay in view when the table scrolls.
4. The table is 960 pixels wide and must stay beside the activity detail. Give the width of each column and of its header text; no header and no figure of
   seven characters ("1,234.5") may be cut. Make the buttons narrower before you widen the table.

**Checks:** all names, `q_money_entry`; replay line unchanged; build the application once (rule 9). New cases in `ui_commerce.cpp`: a typed price with Enter; with loss of focus; 0; a bad
text (red, message, charge unchanged) and its correction; Esc; a price followed by +1.0; not the player's turn; reset on a change of player; "Last quarter" is drawn once per table. In
`q_money_entry.cpp` the option for 0 and the too large price. **Values that may change:** in `ui_commerce.cpp` the test that each charge is drawn as text (`drawn(money(row.charge))`), which now reads the
field; column names and positions, if a check has them. Nothing else. The colours are seen by no check: say so.
**Files:** those above, `PLAYTEST.md` (one line). **Commit:** one per step 1-3; `eos port: <part> (P13 T21)`.

### T16 (haiku): close

**Reads:** `$PORT/README.md`; `$PORT/PLAYTEST.md`; `docs/reviews/2026-12-20-eos-port/checks.tsv` rows CHK-01, CHK-03, CHK-21.

1. README: the check table and count (`grep all_names run-checks.sh`; `replay` is missing in the table); the
   directory list (`services/` gone, `game/commands/`, `Layout`); the layer greps still print what they say.
2. Stale comments: `Game.hpp` (the `Advertise` comment above `OpenShuttles`), `queries/Stations.hpp` (Free Form slots:
   follow the code), `Headless.hpp` `clickStage_`. Then `grep -rniE "not ported|T18|minor [0-9]|LegalAction"` in
   `$PORT/{game,state,app,frontend}`: fix a comment that no longer holds, list the rest. "not ported" is also the
   tooltip of `imgui::notPorted`, which stays.
   Added after wave 9b: the option for the technology growth is ticked by default in the New Game form (T20), so it is no "testing option"
   any more. Call it the "technology growth option" in the comments of `game/Game.hpp` (`ownTechnologySpread`), `state/State.hpp`
   (`own_technology_spread`), `game/settlement/Settlement.hpp` (above op 55's rule), `game/settlement/Technologies.cpp` (above
   `technologies`) and the first line of `checks/q_technology_spread.cpp`. In `Game.hpp` say too that the form ticks it and a plain
   `SetupGame` does not. Comments only: the field names, the defaults and the original's rule for false stay.
3. `checks.tsv`: the three rows get the P13 commit that settled them. PLAYTEST: lines for a typed amount without
   Enter, the income figures, a modal over a page, a two-player win.
4. Run T0's counts again and print them beside T0's (in your facts). Run each grep and check of the exit criteria
   (in your facts) and give one line per criterion.

**Checks:** all names; `git diff --check`. **Commit:** those files; `eos port: P13 close (P13 T16)`.

## 5. Exit criteria

* `q_winner` (10 cases), `q_probe_eta`, `q_save_roundtrip`, `q_bank_figures` (every row of `bank-figures.tsv`, except the
  named differences of T18), `q_refusals`
  and the new cases in `ui_balance` pass.
* `q_money_entry` passes: a bad amount keeps its text, is marked with a message, disables its button, and is never replaced
  silently by the last good amount (T17).
* No money field keeps its text over a new game, a load, a restart or a change of player; closing the briefing of a new game or a restart
  opens the News when there is any, and a load opens none (T19).
* The New Game form ticks technology growth and `game::SetupGame` does not; `kClassRows` holds no short form; no news sentence has two spaces in a
  row, a space at either end, or one before "." or ")" (T20).
* Commerce sets a price by typing it, with the bad-value rules of T17; a step button clicked while a typed price is not sent yet counts from the
  typed price; "(last qtr)" is gone from `frontend/`, and both tables have the
  "Last quarter" header (T21).
* Last quarter's expenses are never below 0: the port's own case in `q_bank_figures` passes, and `finance.md` 4.5 records the
  original's behaviour and the port's difference (T18).
* No Balance Sheet row and no Commerce column shows "--" for a figure the original shows.
* `run-checks.sh`: 8 names, 0 failed. The suite ends in `Success!` once per wave.
* The replay line is unchanged: 13 cases, 212 pairs, 210 match, 55 known (all `kept`), 0 skip, 0 mismatch.
* `eos-modern` builds in the suite's full build.
* In `$PORT` (without `build/`, `external/`, `data/generated/`) these are gone: `LegalAction`, `SettlementState`,
  `pad_1a`, `pad_c8`, `pad_1cc`, `GAM-24`, `SetNextWindowFocus`, `eos-vector-check`, `NewGame` as a type. Allowed: the two reads of
  `player.pad_1a` and `player.pad_1cc` in `state/State.cpp` and the two in `checks/data_parity.cpp`; they are members of the generated records.
* No comment in `$PORT` calls the technology growth option a "testing option" (T16).
* `Turn.cpp` and `SettlementMapping.*` do not exist; the port has fewer lines than at T0 although it has more checks.
* `bank_capture.py` run twice changes nothing.

## 6. Not in this phase

| Item | Why |
| --- | --- |
| ImGui test hooks (`IMGUI_ENABLE_TEST_ENGINE`) instead of our recorder | Tried: the same rectangles for buttons and selectables, but no text lines, no rows scrolled out of view and no custom widgets (swatches, activity grid), which the checks use. |
| UI skin, backgrounds, pictures, sound | The user's own work (`GRAPHICS.md`). T7's layout helper gives the skin one place to change. |
| `data/StartupAssets.hpp`, `startup_assets.hpp`, `assets.hpp`, `art/round1`-`round3` | Unused by the game now, but the graphics work and `GRAPHICS.md` refer to them. |
| Splitting `StationBuilder.cpp` (878 lines) | One screen with one job; T7 and T12 shrink it. Look again after the skin. |
| Port checks in `tests/run-tests.sh`; the emulator's lost disk writes; the WSL OpenGL fault | Not part of the review; the last two are recorded in P12 and the README. |

Open items:

* **O1: can last quarter's expenses go below zero? Answered 2026-12-22: in the original, yes** (observed, `$WORK/o1/`; -60 shown as
  1677715.6). The user decided that the port shall not do this; T18 does it.
* **O2: should the money fields reset on a new game, a load or a change of player? Answered 2026-12-22: yes**, and on a restart; T19 does it.
* **O3: should News open on the first turn? Answered 2026-12-22: yes**, after the briefing of a new game or a restart; T19 does it. The original
  shows this news only from the View menu.

Decisions for the user. The default holds unless changed before the start.

* **D1 (T2).** Delete `eos-vector-check`. It compares a model of the checks with itself. Default: delete.
* **D2 (T6).** Commerce's Total Op shows last quarter's figure, as the original does, instead of what the next quarter will
  cost. Default: as the original; otherwise Receive - Total Op would not equal Profit.
* **D3 (T3).** Saves made before this phase no longer load (they are refused with a message). Default: yes.
* **D4 (T7).** Behind an open modal the page is dimmed by ImGui instead of greyed. Default: yes.
* **D5 (T9).** Encyclopedia search ignores case; levels read "B 07" on every screen. Default: yes.
* **D6 (T11).** Checks start games only through `SetupGame`, the way the app does. Default: yes.
* **D7 (T13-T15).** The three deepest refactors run in this phase. They fix no bug; they remove the double records behind
  several P12 slips. Default: run them, last. Leaving them out changes nothing before them; then T16 drops
  the exit lines on `SettlementState`, `SettlementMapping.*` and `pad_*`.
* **D8.** This phase runs beside the graphics work; the user commits open port changes before each wave up to 6b.
  Default: yes. Best is to do waves 1-4 before starting the UI skin: T7 and T9 change every screen.
* **D9.** The suite of `tests/` runs once per wave although only port files change. Default: keep, as in P12.

## Run state (coordinator)

Updated 2026-12-22, after wave 10 (T16). **The phase is closed: every exit criterion of section 5 is met.**

Waves: 1 (T0-T3) merged at 6a67d9b, suite Success!, 8 port checks.
Wave 2 (T4, T5) merged at d8d00c3, suite Success!, 8 port checks.
Wave 3 (T6, T7) merged at d516ad1, suite Success!, 8 port checks. All bugs of the review are fixed.
Wave 4 (T8, T9) merged at be13b97, suite Success!, 8 port checks, replay line unchanged.
Wave 5 (T10) merged at f937d42, suite Success! (`$WORK/wave5-suite.log`), 8 port checks, replay line unchanged.
Wave 6 (T11, T12) merged at a392f52. Its port tree is the one tested as `p13-w6-trial`: suite Success! (`$WORK/wave6-trial-suite.log`),
8 port checks, replay line unchanged, `eos-modern` built.
Wave 6b (T17, T18) merged at 30d048a, suite Success! (`$WORK/wave6b-suite.log`), 8 port checks, replay line unchanged, `eos-modern` built.
The user approved waves 7, 8, 9 and 10 (2026-12-22), one wave per session, each with a new coordinator.
Wave 7 (T13) merged at 8e07067, suite Success! (`$WORK/wave7-suite.log`), 8 port checks, replay line unchanged, `eos-modern` built.
Wave 8 (T14) merged at 15dc916, suite Success! (`$WORK/wave8-suite.log`), 8 port checks, replay line unchanged, `eos-modern` built.
Wave 9 (T15, T19, T20) merged at 1dc07b7, suite Success! (`$WORK/wave9-suite.log`), 8 port checks, replay line unchanged, `eos-modern` built.
The user settled the class names: the present names stay (Science Lab, Communications Base, Life Science, Transportation Base, Construction Base).
The user approved wave 9b (T21) with its details as written, and wave 10 (T16) after it, with a new coordinator.
Wave 9b (T21) merged at 1fbe666, suite Success! (`$WORK/wave9b-suite.log`), 8 port checks, replay line unchanged, `eos-modern` built.
Wave 10 (T16) merged at 0054cb2, suite Success! (`$WORK/wave10-suite.log`), 8 port checks, replay line unchanged, `eos-modern` built.
Next: nothing in this phase. The user looks at the window (below) and decides what to do with the leftovers.

Lines (`*.cpp`, `*.hpp` in `game model state app frontend services`): 16,018 at T0, 15,739 now. `checks/`: 11,882 then, 13,510 now
(42 to 45 `.cpp` files).

Answered 2026-12-22, no code change: in Commerce a typed price is applied first and a clicked step button then counts from it (keep);
the texts "Enter a price." and "The amount is too large." (keep).

Not verified: nobody has reported looking at the window since waves 9 and 9b, and no agent ran it. The checks test positions and texts, not looks:
the red colour, the look of the "Last quarter" header and of a row with a message, and a modal over a page are unseen. `PLAYTEST.md` has the
list to go through (items 6, 8, 9 and 19-23 are the ones this phase changed). The failed-dialog path (T5) has no check, and
closing a modal whose screen is gone (T7) was seen only by a scratch probe.

Seen in T16, decided (user, 2026-12-22: keep the port at 0, a deliberate difference): the original's Station Summary shows 32 Free Form with no station placed (observed, `kb/notes/scenes-start.md`,
screen 76); the port shows 0, because `stationsByClass` counts built stations only, and `q_stations` asserts that. T16 changed the comment, not the code.

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | 9 checks, replay 13/212/210/55/0/0. GAM-24 61, LegalAction 63, SettlementState 71, pad/opaque 120, SetNextWindowFocus 6, 16,018 lines (in `$WORK/facts/t16.extra.md`) |
| T1 | merged | aa25125 | `q_winner` 10 cases (red before the fix), `q_probe_eta` 315 launches. Coordinator fix: the no-points case set mission goals that a load discards, so it proved nothing; it now plays mission 0 (goals 0) and fails without the `best == 0` line |
| T2 | merged | 3682fad | 1,096 lines out, 120 in. `Research.cpp` and `Standings.cpp` lost the per-level points; Standings shows "--" there |
| T3 | merged | 9939a63 | Only `pad_1cc`, `charges_2` were missing. Save header 5.0 only. `validate` refuses bad owner, probe target, flight type. Unused `kInvalidModuleCount`, `kNotRepresentable` removed by the coordinator |
| T4 | merged | af37847 | 11 cases, 0 figures differ from 3.1, the sponsor term included (expenses 140 for 200). `bank-figures.tsv` 825 lines. Two stale notes fixed by the coordinator (d8d00c3) |
| T5 | merged | 245571d | `IntentKind::kLoadRequested` added; own selections, also reset in `TopBar.cpp`. `q_session`: reason `"host"` is now empty. The dialog error path is not covered by a check. A cleared or unparsable money field keeps the last amount that parsed (until T17) |
| T6 | merged | 530fbef | `game/finance/LastQuarter.{hpp,cpp}`. `q_bank_figures`: 11 cases, 92 figures (every `out` row), 0 differ. New game: limit 50.0, all figures 0. Expenses are signed (below 0 if the sponsor part exceeds the rest: not captured, hypothesis) |
| T7 | merged | d516ad1 | `frontend/imgui/Layout.{hpp,cpp}`. Pages also close a modal whose screen is gone (uses `imgui_internal.h`); only a scratch probe covers that (`$WORK/t7/probe.cpp`), no committed check. `eos-modern` built, window not run |
| T8 | merged | fa5ea76, dde084c, a4f9739 | `q_refusals` 83 texts. `Game::commit` now runs `validate` for every player command. `game/commands/Common.hpp` holds the shared parts. Coordinator follow-up be13b97: clang-format of the split files, two stale comments |
| T9 | merged | 1d1538f | Commerce 279 to 217, Research 226 to 131, Standings 273 to 251, Encyclopedia 283 to 273 lines. `Megacredits::format` (not in the task's file list) now writes thousands separators, so money input fields and the "To buy, you need" text show "1,234.5"; `parseMoney` skips commas. In the search a space means and, a comma means or. `q_session` and `q_winner` link `eos-frontend`. No check asserts "B 07" in Standings |
| T10 | merged | f937d42 | 21 expected values changed in `q_refusals`, all from the generic text to a text the port had; list with sources and the cases that stay generic in `$WORK/t10/texts.txt`. `GameSession.cpp` 186 to 76 lines. `kRefusedText`, `kNotYourTurnStatus` in `Game.hpp`; shared texts in `commands/Common.hpp`. `Game::bank` names a bad amount before the turn (`amountReason` in `Money.cpp`; there is no `checkBank` yet) |
| T11 | merged | 0733d69, a392f52 | The user allowed two changed seeds in checks (they did not fit 16 bits): `eos_model_check.cpp` `0x1122334455667788` to `0x7788`, input in `playable_rules_check.cpp` `0x12345678` to `0x5678`. `NewGame`, `startNewGame`, `Controller::newGame`, `SetupForm`, `SlotType` gone; `ui.setup` is a `game::SetupGame` with `players[]`. `playerSetups()` returns by value: never bind a reference to one element of it. Edited outside its list because steps 3 and 4 need it: `state/{State.hpp,serialization.cpp}`, `model/PlayerType.hpp`, `game/{Game,Quarter}.cpp`, `settlement/Accounts.cpp`, one line each in `commands/Activities.cpp`, `queries/Shuttles.cpp`. The follow-up makes `seedRandom` take u16 without the modulo |
| T12 | merged | 99a5591 | `model::Random` is a `RandomSource`; `q::moduleName` (`queries/Modules.hpp`), `q::bodyName` (`Stations.hpp`), `launchTargets(game)`, `probePrice()`. `$28` is `kContinuationCargo`. No value changed. Left: a fourth adapter `StateRandom` in `checks/q_computer_player.cpp`, own `moduleName`/`locationName` in `queries/News.cpp` (no trimming), literal sizes in `state/State.hpp` (`state/` includes no `game/`) |
| T17 | merged | ad3c421 | `frontend/MoneyEntry.{hpp,cpp}` holds the field state and `parseMoney`/`formatMoney` (moved from `imgui/Widgets`); `UiState` holds five `MoneyEntry`. `Game::checkBank`, `checkTradeCash` run the command on a copy of the game. No expected value changed; new `q_money_entry`. Fields 90 px, bank column 55% of the window (was 50%). Not seen by any check: the red colour and the layout; the window was not run. Step 7 (flash) left out |
| T18 | merged | 30d048a | Six expected figures of case `sponsored` changed, all as step 2 lists. Step 5 done: `refund-over` is in `bank_capture.py` and `bank-figures.tsv` (no old row changed), the second named difference (expenses 40, profit -40, this_quarter_cash 1960). `q_bank_figures`: 12 cases, 100 figures, 9 different on purpose, 0 differing. `refund-over-big` rests on `$WORK/o1/run.py` alone |
| T13 | merged | 75c1f00, 78ebab5, bc30e2e, 8e07067 | No expected value changed. `Player` members are plain arrays: `module_count`, `module_count_prev`, `ready_stock` have 40 entries (index m); `research_count`, `research_count_prev`, `enhancements`, `breakthroughs`, `research_goal`, `use_percent`, `charge`, `charge_last_quarter` have 20 (index `m - Player::kFirstCommerceType`, m 9-28 only; `has_commerce_tables(m)`). `PlayerSettlementState` still has 40 research entries, so `SettlementMapping.cpp` converts the index: T15 must keep that shift. The settlement's `level_number` is the record's `ad_strength`; its replay label is still `level_number`. `Mission` has `goal_a`, `goal_b`. The technology and module save blocks were already inside their record loops, only the order changed. Left: `pad_04`, `pad_15` of the site entries (saved and compared by the replay, no name in `structs.tsv`) and the pads of `Station` and `VehicleState`. |
| T14 | merged | 353bde1, 6ef2b99, 15dc916 | No expected value or refusal text changed. `ConstructionService` takes a `ModuleCatalogue` (`commands::catalogueOf(state)`) and works on `model::Station`; `construction::stationGrid()` derives tiles and modules (nullopt: bad record). `set_use_state` and `PlaceResult` name a cell, not an anchor index, so one check argument changed (1 to 2, the same module). `launch_probe` takes the probe vector, `load_mission` one `VehicleState` and writes `$28` itself (new case `activities/load-continuation`). New `kBadRecord` errors, shown as the generic refusal. Kept: a free slot whose stale owner is the loading player also gets `$28`. `ShuttleMissionSettlementState` is left for T15. Port lines, T0's count: 15,805 (16,018 at T0) |
| T15 | merged | b782d33, 1c51d7c, c05ce5a, dbeb3cd, e7eae85, 1f20114 | No expected value changed. Each step takes `(GameState &, SettlementScratch &, RandomSource &)`. `events::NewsQueue` is the state's news list; `quarterEndTopic` is in `game/events/`; `kGrowthBase`, `kColonyModule`, `kNoSponsor` are in `Settlement.hpp`. New `checks/BlankQuarter.hpp`. The replay now compares the whole state, without the mapping's filter, so it is stricter. Extra gate: 336 games, 9,504 quarters, saved state byte for byte the same as before the task (`$WORK/t15/{harness.cpp,build.sh,base.txt}`; the coordinator ran it again; the 144 early stops are missions that ended). 1f20114 puts back an assertion of `q_technology_spread` that the task had dropped. `drawGrowth` and other comments still say "testing option" |
| T19 | merged | 7d42100, c1703b7 | `resetMoneyEntries(ui)`: T21 adds the price fields there. `closeBriefing(ui, game)`; `closeTopModal` takes the game. A check that starts a game closes twice: briefing, then news. `ui_balance` picks the player with mouse events left of the News button (combos are not recorded), so it depends on the top bar's layout |
| T20 | merged | 45ddb73, 393b74c, 5c197ad, 1dc07b7 | `tidyNewsLine` in `queries/News`. Longest class name 133 px; every place it is drawn has room, no width changed. In `q_news` one length went 15 to 14 because a space went. `Game.hpp` still calls `ownTechnologySpread` a "Testing option": T16 may reword it. 1dc07b7 restores the check's own output spacing |
| T21 | merged | 2d07405, 1f7343f, 1fbe666 | One expected value changed in `ui_commerce`: the charge is read from the field, not from a text. `MoneyEntry::Kind::kPrice`, `PriceEntry`, `ui.price`, `chargeTo` (`Intents.hpp`), `imgui::groupedHeaders`. A typed price is sent on Enter or loss of focus, then a clicked step counts from it (two intents); bad or unfinished text turns the row's four buttons off. New texts "Enter a price." and "The amount is too large.". Table still 960 px, no name or figure cut. Not seen by any check: colours, the look of the "Last quarter" header and of a row with a message; the window was not run |
| T16 | merged | 8000c28, 0054cb2 | Text only. Coordinator follow-up 0054cb2: PLAYTEST 19 said the money field shows the new balance; it keeps the amount. Item 23 now states the winner rule |

Left on disk, for the user to keep or delete: the worktree `../p13-wt/suite` (1.6 GB, with a built `eos-modern`), `$WORK` (122 MB),
the branches `p13-t0` to `p13-t9`, `p13-t11`, `p13-t12`, `p13-t16`, `p13-t17`, `p13-t18` and `p13-w6-trial` (what they hold is merged by cherry-pick).
Nothing was pushed.
