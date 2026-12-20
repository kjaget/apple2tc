# P9-P10 review: the modern C++ port (findings, then fixes)

Status (2026-12-20): proposed.

This reviews the C++ that P9 ([plan](2026-12-18-eos-p9-modern-cpp-plan.md))
and P10 ([plan](2026-12-18-eos-p10-playable-game-plan.md)) produced under
`decoded/eos/port/`, against the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) sections 1-2 and
P9/P10, and carries forward the open items of the earlier
[port review](2026-12-18-eos-port-review-fixes.md) (RF-01..RF-08).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent section 2, its own task section and the
format sections its **Reads:** line names, and nothing else.

Waves 1-2 find and write findings (plus T11, a mechanical check fix). The
coordinator then **stops** so the user can review the findings and the
decisions in section 7. Waves 3-9 fix.

## 0. What the previous phases found that shapes this one

* **The tree is dirty.** 15 files under `decoded/eos/` have uncommitted edits
  (844+/714-): the hi-res EA splash (`kBootHires`), 3 s / 16 s startup holds in
  `ui/Application.cpp`, `advanceAdapterCycles(run_cycles)` in
  `engine/EosEngine.cpp`, regenerated `assets.hpp`/`manifest.tsv`, and a
  `kb/notes/presentation.md` correction: the lo-res picture at frames 392-630
  is loader data, not the splash. Worktrees branch from a commit and would not
  see these edits. The branch is `language_card_banks`, not `master`.
* **P10 is not closed.** `kb/notes/playability.md` (P10 T8, 2026-12-19): a real
  GUI launch showed only an `OPENING` frame, then black; no route was
  completed. Neither plan has a *Results* section.
* **The shipped app is not the tested app.** `eos-modern` uses
  `ui/Application` only. `ui/StartupPresenter` and `ui/GamePresenter` are linked
  only into checks (`grep` of `GamePresenter`/`StartupPresenter` outside
  `ui/`). `A2HostRenderer.cpp` draws three startup screens; every other screen
  is one centred title line. In `PlayerTurn`, `Application` offers only Next
  Quarter (`Application.cpp:487`). `eos-playthrough-check` passes by driving
  the two presenters, not the shipped path.
* **Headless runs never leave the boot screen.** Measured:
  `eos-modern-run --headless --frames=20000 --hash-frames=F` takes 0.3 s and
  writes one distinct hash. The holds use `ports::NormalClock`, which is wall
  time (`A2Host.cpp:70`), so a replay is neither deterministic nor able to reach
  the display question.
* **The production RNG is not the EOS RNG.** `Turn.cpp:64` `StateRng` hashes
  the 5 state bytes with FNV and xorshift; `Setup.cpp:22` `seedRandom` fills
  them with xorshift. `model::Rng::step` (the measured algorithm) is used only
  by `eos-model-check`. `kb/notes/rng.md` sections 2 and 4: the initial state is
  the constant `19 82 37 64 19`, there is no reseed, and the key poll draws
  once per pass.
* **Four checks are not built.** `app_flow_check.cpp`,
  `playable_rules_check.cpp`, `startup_scene_check.cpp` and
  `gameplay_scene_check.cpp` are not in `checks/CMakeLists.txt`. No check
  is in `tests/run-tests.sh`. The checks contain 140 `assert(` calls, which do
  nothing in a Release build. `eos-scene-check` asserts hard-coded
  `SceneCase` values against themselves (`eos_scene_check.cpp:140`).
* **Baseline (debug build, 2026-12-20):** data, model, flow, scene, playthrough
  and visual-state checks pass; `eos-vector-check --check checks/vectors`
  passes 17 vectors; `eos-rules-check` needs `--filter`; `gate.py` passes;
  `embed_data.py` is idempotent (it also runs on `--help`). clang-format is not
  installed.
* **RF items (2026-12-18 review): all still open in substance.**

  | RF | State in the code |
  | --- | --- |
  | RF-01 constants | `kMinimum`, `kLicence` are local; module-id ranges in `Turn.cpp:92`; interest 107/100, 110/100 in `Settlement.hpp:97`; no `GameConstants.hpp` |
  | RF-02 readable strings | `records.hpp` still byte arrays |
  | RF-03 state ownership | `GameState` keeps `source_opaque[16384]` and three source gaps, saved in every blob |
  | RF-04 zero money | 26 `from_ticks_unchecked(0)` in 7 files |
  | RF-05 settlement placeholders | 15 `runMarker` steps; 9 do nothing, 4 only draw |
  | RF-06 one RNG | `DeterministicRng` is gone (commit 0ec4e93); replaced by the invented `StateRng`; `RuleRng` still in `Settlement.hpp` |
  | RF-07 semantic fields | `Id<>` wrappers, `pad_1a[12]`, `value_18` (P10 T3 asked to rename it `last_quarter_cash`), `pad_3a` read as mission goals |
  | RF-08 bodies in headers | `Activities`, `Settlement`, `Opponents`, `Scoring`, `Events` are header-only |

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline, `run-checks.sh`, build the 4 unbuilt checks | haiku | - | 1 |
| T1 | Acceptance audit: P9/P10 goals and exit criteria | sonnet | - | 1 |
| T2 | Conformance: plan structure and interfaces vs code | sonnet | - | 1 |
| T3 | Host boundary audit against section 3.2 | sonnet | - | 1 |
| T4 | Code review: `model/`, `state/`, `game/`, `services/` | sonnet | - | 1 |
| T5 | Code review: `ports/`, `ui/`, `a2/`, `engine/` | sonnet | - | 1 |
| T6 | Code review: `checks/`, `data/`, CMake, README | sonnet | - | 1 |
| T7 | Mechanical inventories (literals, zero money, header bodies, style, dead code) | haiku | - | 1 |
| T8 | Merge findings, index, RF table; then the coordinator stops | haiku | T0-T7 | 2 |
| T9 | One EOS RNG (RF-06) | sonnet | T8 | 3 |
| T10 | Host-independent `Session`, frame clock, ports cleanup | sonnet | T8 | 3 |
| T11 | Always-on check assertions | haiku | T0 | 2 |
| T12 | Generate `ui_routes.hpp` from `kb/ui-routes.tsv` | sonnet | T8 | 3 |
| T13 | One UI navigation model in `Application` | sonnet | T10, T12 | 4 |
| T14 | Game constants and zero money (RF-01, RF-04) | sonnet | T9 | 4 |
| T15 | Route labels (D8), A2 presenter draws `ScreenView` | sonnet | T13 | 5 |
| T16 | Settlement and AI status made explicit (RF-05) | sonnet | T14 | 5 |
| T17 | Readable generated strings (RF-02) | sonnet | T12 | 5 |
| T18 | Semantic record fields and ids (RF-07) | sonnet | T16, T17 | 6 |
| T19 | `GameState` ownership and save format (RF-03) | sonnet | T18 | 7 |
| T20 | Non-template bodies out of headers (RF-08) | haiku | T19 | 8 |
| T23 | Route rows for the uncovered menus (added after the review, Q1/D10) | sonnet | T15 | 7 |
| T24 | Screen titles and startup text from `kb/ui-titles.tsv` (added after the review, Q2/D12) | sonnet | T23 | 8 |
| T21 | Close: full checks, finding status, README, manual-launch list | haiku | all | 9 |
| T22 | Remove the leftover Scene types (added after the review, D9) | sonnet | all, after T21 | 10 |

Waves run in parallel, one worktree per task. The coordinator merges each wave
and runs one debug build plus one `tests/run-tests.sh` per wave.

T11 is a mechanical fix with no behaviour change, so it runs in wave 2 beside
T8; every other fix waits for the user (end of T8).

Why these models. T0, T7, T8, T11, T20 and T21 have every command, file and
format fixed here: haiku. T1-T6 judge code against criteria that this plan
copies in, and T9, T10 and T12-T19 change code inside the design fixed by
section 3, with evidence from KB notes: sonnet. No task is open-ended enough
for opus: the architecture is decided in section 3.2, and the decisions that
change later work are in section 7 for the user.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Change files only under `decoded/eos/` and
   `docs/reviews/2026-12-20-eos-port/`. Do not change `tools/`, `tests/`,
   `lib/` or `include/`, and put no EOS fact there. If a fix needs a general
   change (a new a2host callback, a tool flag), stop and report the API you
   need: general tools stay game-agnostic and new flags stay opt-in.
3. Keep behaviour. Every check your task names must pass after your change.
   An expected value (hash, count, checkpoint) may change only where your task
   says so; give one line of reason per changed value in your report. Never
   delete or weaken an assertion to make a check pass.
4. C++17. Follow `.clang-format`: 2-space indent, 100 columns, attached
   braces, `&` and `*` bound to the name (`const Game &game`). clang-format is
   installed (added after the review): format only the lines you change, with
   `git clang-format` on your staged files before committing; never run
   clang-format over whole files. No `assert(` in port code: checks use
   `EOS_REQUIRE` from `checks/Require.hpp` (after T11); production code returns
   a typed error. Do not reformat lines you do not otherwise change.
5. Python is 3.10 standard library. Output is deterministic and sorted as
   specified; a generator run twice changes no tracked file.
6. Every finding row and every EOS fact you put in code has evidence:
   `file:line`, or a command and the part of its output that shows it, or a KB
   note section. Confidence is `observed` (you ran it), `inferred` (you read
   it) or `hypothesis` (a stated gap, never acted on).
7. Read only the files and sections in your **Reads:** line. Never read
   `docs/plans/`. Facts from other files are copied into your task.
8. Stop and report instead of improvising when: evidence is missing or
   conflicts; a design choice is not fixed by your task or a format section;
   you need to edit a file your task does not list; a named check fails for a
   reason outside your files.
9. Build: in your worktree, once `cmake -G Ninja -B cmake-build-debug
   -DCMAKE_BUILD_TYPE=Debug`, then `ninja -j8 -C cmake-build-debug <targets your
   task names>` (inside the rule 13 scope). Test: run only the checks your task names, with
   `decoded/eos/port/checks/run-checks.sh cmake-build-debug <names>` once it
   exists (section 3.4), then `git diff --check`. Never run
   `tests/run-tests.sh`; the coordinator runs it once per wave.
10. Paths: `$ROOT=/home/ubuntu/eos/apple2tc`; `$PORT=$ROOT/decoded/eos/port`;
    `$KB=$ROOT/decoded/eos/kb`; `$REV=$ROOT/docs/reviews/2026-12-20-eos-port`;
    `$WORK=/home/ubuntu/eos/p9p10-review-work`; `$DBG=cmake-build-debug` and
    `$REL=cmake-build-release` inside your worktree. In a worktree, use the
    same paths relative to the worktree root.
11. Layers (section 3.2): `model/`, `state/`, `game/` include none of
    `ports/`, `ui/`, `app/`, `a2/`, `engine/` or `apple2tc/` headers; `ui/` and
    `app/` include none of `a2/`, `engine/` or `apple2tc/`; only `a2/` and
    `engine/` include `apple2tc/` headers.
13. Memory (added after the review, 2026-12-20, after an OOM crashed the
    machine). Run every build, check, emulator or decompiler run inside a
    capped scope: `systemd-run --user --scope -q -p MemoryMax=<cap>G -p
    MemorySwapMax=0 <command>`, with the cap your task's facts give (10G when
    3 tasks run at once, 14G with 2, 28G alone). Always `ninja -j8` (never bare
    `ninja`); `-j8` / `-P8` at most for any other parallel tool. A command
    that dies with no output has probably hit the cap: report it, never raise
    the cap. Peak memory: `bash -c 'CMD; echo $(( $(cat
    /sys/fs/cgroup$(cut -d: -f3 /proc/self/cgroup)/memory.peak) / 1048576 ))
    MB'` inside the scope.
12. Report (under 40 lines): files changed, the checks run with their result
    lines, the counts your task asks for, changed expected values with reasons,
    the commit hash, and anything blocked.

## 3. Formats

### 3.1 Findings files (`$REV/*.tsv`, one per review task)

```
id	area	severity	confidence	file	line	finding	evidence	proposed_fix	fix_task	status
```

* `id` is `<PREFIX>-NN` with the task's prefix (T1 `COV`, T2 `CNF`, T3 `BND`,
  T4 `GAM`, T5 `HST`, T6 `CHK`, T7 `INV`), two digits, sorted by `id`.
* `area`: `coverage`, `conformance`, `boundary`, `correctness`, `ub`,
  `errors`, `dead-code`, `duplication`, `tests`, `style`, or `rf-01`..`rf-08`.
* `severity`: `critical` (the shipped game misbehaves, or a check passes
  without testing what it claims), `high` (an exit criterion is not met, or a
  boundary leak blocks replacing the host), `medium`, `low`.
* `file` is repository-relative, or `-`; `line` is a number, or `-`.
* `finding` and `proposed_fix` are one sentence each, no tabs or newlines.
  `proposed_fix` names the function or file to change.
* `fix_task` is a task id of section 1 (T9-T20), `new` (needs a task this plan
  lacks), or `none` (note only).
* `status` is `open` when written. Only T21 changes it, to `fixed:<commit>`,
  `open` or `wontfix:<reason>`.
* A suspected issue listed in a task that turns out wrong gets a row with
  `severity` `low`, `finding` starting `not confirmed:`, and `fix_task` `none`.

### 3.2 Target host boundary (T3 audits against it; T10, T13, T15 build it)

Goal: a new host (native window, other audio, other storage) implements only
the four ports and the main loop. Nothing in `model/`, `state/`, `game/`,
`ui/` or `app/` changes.

```
data/generated --> model, state --> game (rules, Game, Controller)
                                       ^
ui (Application: navigation, ScreenView) +-- app (Session: orchestration)
                                                 |  uses ports only
ports (View, Presenter, Input, Audio, Clock, SaveStorage, FileSaveStorage)
                                                 ^
a2 (A2Presenter, A2 key map, A2Audio, A2FrameClock) + engine (C ABI wiring)
```

* `ports/View.hpp` (new; T10 moves them from `ui/ViewModel.hpp`): `ScreenId`,
  `DisplayMode`, `MenuItem`, `ScreenView`. `ScreenView` gains
  `std::optional<PictureId> picture` (`kBootSplash`, `kTitle`) and
  `std::optional<std::string> rejection`. `ui/ViewModel.hpp` includes it and
  keeps `makeScreenView`.
* `ports/Presenter.hpp`: `virtual void present(const ScreenView &view) = 0;`.
  The `SceneCommand`/`SceneState`/`SelectionInput` types stay only while a
  check still uses them (T13 decides, section 7 D2).
* `ports/Clock.hpp`: `now()` in milliseconds, supplied by the host. No sleeps
  in `ui/` or `app/`.
* `ports/Input.hpp`: `KeyEvent` carries `Key` and the character. Adapters send
  letters as `kCharacter`; only control codes become arrow keys.
  `Application` maps the original I/J/K/M letters to moves except while a name
  is being typed.
* `ports/SaveStorage.hpp` plus `ports/FileSaveStorage.cpp` (moved from
  `a2/A2HostSave.cpp`; standard library only).
* `app/Session.hpp/.cpp` (new) owns `game::Controller` and `ui::Application`
  and holds references to the four ports:

  ```cpp
  namespace eos::app {
  struct HostPorts {
    ports::Presenter &presenter;
    ports::Audio &audio;
    ports::SaveStorage &storage;
  };
  class Session {
   public:
    explicit Session(HostPorts ports);
    void reset();                               // cold start; presents boot
    void tick(ports::ClockNow now);             // UI time only
    void input(const ports::InputEvent &event);
    [[nodiscard]] bool save();
    [[nodiscard]] bool load();                  // Old Game
    [[nodiscard]] bool restart();
    [[nodiscard]] state::SaveResult checkpoint() const;
    [[nodiscard]] state::LoadResult restore(const state::Blob &blob);
    [[nodiscard]] const game::Controller &controller() const noexcept;
    [[nodiscard]] const ui::Application &application() const noexcept;
  };
  }  // namespace eos::app
  ```

  `Session` does what `A2HostState::handleApplication`, `runEvents`,
  `saveGame`, `loadGame` and `restartGame` do today: it sends each
  `GameUiCommand` to the controller and returns a rejection to
  `Application::commandRejected(...)`; it plays the opening and selection
  sounds; it presents `application.view()` after every change, after `load()`
  and after `restore()`.
* `a2/` keeps only Apple II specifics: `A2Presenter` (view to text and hi-res
  pages, soft switches), the `$C000` key map, `A2Audio` (speaker), and
  `A2FrameClock` (milliseconds from the engine cycle count at 1,020,484
  cycles per second). `engine/EosEngine.cpp` owns one `Session` and the
  adapters, implements the C ABI and calls `session.tick(clock.now())` and the
  key drain in `run_emulated`.

### 3.3 Generated `data/generated/ui_routes.hpp` (T12)

Starts with `// generated by embed_data.py; do not edit`. One
`constexpr std::array<UiRoute, N> kUiRoutes` in `ui-routes.tsv` order, where
`UiRoute` is `{std::string_view route, screen, slot, cell, input, from_scene,
to_scene, command, label;}` (`label` added by T15, D8), all fields copied verbatim (`-` stays `-`), and
`confidence` and `evidence` in a trailing comment per row. After T15 the TSV
header is `route screen slot cell input from_scene to_scene command label
confidence evidence`. `manifest.tsv` gets
one row `ui-routes` with the TSV's SHA-256 as `source_sha256` and `rows` = the
record count (274 today).

### 3.4 `checks/run-checks.sh` (T0 writes; T10 and T13 add lines)

`run-checks.sh <build-dir> [name ...]`, POSIX sh. It changes to the repository
root (four levels above the script), runs each named check (all when none is
named) and prints `PASS <name>` or `FAIL <name> (exit <n>)`, then
`<p> passed, <f> failed`; exit status 1 if any failed. Names and commands:

| name | command |
| --- | --- |
| data | `$B/eos-data-check` |
| vector | `$B/eos-vector-check --check decoded/eos/port/checks/vectors` |
| model | `$B/eos-model-check` |
| rules | `$B/eos-rules-check --filter finance-construction-activities-settlement-opponents-events-scoring` |
| flow | `$B/eos-flow-check` |
| scene | `$B/eos-scene-check` |
| playthrough | `$B/eos-playthrough-check` |
| visual | `$B/eos-visual-state-check` |
| app-flow, playable-rules, startup-scene, gameplay-scene | `$B/eos-<name>-check` (only those T0 could build) |
| gate | `python3 decoded/eos/port/checks/gate.py` |
| embed | SHA-256 of `decoded/eos/port/data/generated/*` before and after `python3 decoded/eos/port/data/embed_data.py`; fails if any differs |

`$B` is `<build-dir>/decoded/eos/port/checks`. Output of each check goes to
`<build-dir>/eos-check-logs/<name>.log`, not to the terminal.

### 3.5 `Application` after T13

* One class owns all navigation: startup stages, setup, and the gameplay
  screens and menus of today's `GamePresenter` (`GameplayScreen` and its menu
  tables move to `ui/GameplayMenus.hpp/.cpp`, which only build menus from
  `const game::Game &` and never call `Controller`).
* It returns `UiCommand`s and never mutates `Game`. Action operands
  (`setActionContext`, `setAmount`, `setOption`) become `Application` methods
  that a test or a future input screen calls; they emit
  `GameUiCommand{LegalAction}` on accept.
* Labels and blocked flags of every route come from `kUiRoutes`; no route id
  or label string literal remains in `ui/`.
* `StartupPresenter` is deleted; `startup_scene_check`, `gameplay_scene_check`
  and `playthrough_check` drive `Application` (through `Session` with
  in-memory ports where they need saves), so they test the shipped path.
* Kept public API: `reset`, `syncFromGame`, `tick`, `input`, `view`,
  `screen`, `stage`, `displayMode`, `commandRejected`.

## 4. Tasks

### T0 (haiku): baseline, check runner, unbuilt checks

**Reads:** section 3.4; `$PORT/checks/CMakeLists.txt`.

1. If `git status --short decoded/eos` prints anything, stop and report it.
2. Configure and build (rule 9) the targets `eos-modern eos-modern-run` and
   every `eos-*-check` in `checks/CMakeLists.txt`.
3. Write `checks/run-checks.sh` exactly as section 3.4; `chmod +x`.
4. Add four `add_executable` blocks to `checks/CMakeLists.txt`, named
   `eos-app-flow-check`, `eos-playable-rules-check`,
   `eos-startup-scene-check`, `eos-gameplay-scene-check`, each with its `.cpp`
   and the source list of `eos-playthrough-check` (add `a2host a2io` and the
   include line of `eos-scene-check` only if the link fails without them). Build each. Keep a block only if it builds
   and passes; for each one you drop, save the compiler or check output to
   `$WORK/T0-<name>.log`.
5. Run `run-checks.sh cmake-build-debug` and save its output as
   `$WORK/baseline.txt`.
6. Append to `$WORK/baseline.txt`: the number of distinct hashes in
   `EOS_SAVE_DIR=$WORK/save cmake-build-debug/decoded/eos/port/eos-modern-run
   --headless --frames=2000 --hash-frames=$WORK/h.txt` (column 3, `sort -u |
   wc -l`), and `wc -c` of one checkpoint blob if any check prints one.

**Checks:** 1. `run-checks.sh` prints a `PASS`/`FAIL` line per name.
2. Baseline today: every pre-existing check `PASS`; distinct hashes = 1.

**Commit:** `checks/run-checks.sh`, `checks/CMakeLists.txt`;
`eos: port check runner and unbuilt checks (review T0)`.

### T1 (sonnet): acceptance audit of P9 and P10

**Reads:** section 3.1; `$PORT/README.md`; `$KB/notes/playability.md`;
`$KB/notes/port-gaps.md`; `$PORT/CMakeLists.txt`; `$PORT/checks/CMakeLists.txt`;
the public headers under `$PORT/game`, `ui`, `ports`; any `.cpp` you need to
confirm one criterion (cite it).

Judge each criterion below as `met`, `partly` or `not met`, with evidence.
Write one finding per `partly`/`not met` (area `coverage`) to
`$REV/coverage.tsv`, and the full verdict table to `$REV/coverage.md`.

Overall plan, P9 goal: modular C++17 engine; generated C only an oracle; data
embedded; plain values and domain objects; no copy protection, boot, RWTS,
disk or overlay code; only a narrow a2emu/a2io boundary; no 6502-speed busy
waits but visible UI timing kept. P9 exit criteria:
(a) `eos-modern`/`eos-modern-run` built with `add_a2_program`, link
`a2host`/`a2io`, not `engine6502`; (b) every runtime table/string/graphic
generated, no `.dsk` needed; (c) counts, byte round trips and `manifest.tsv`
pass, second generation changes nothing; (d) all rule vectors, the 8
recordings and 12 P8 forced routes match canonical state and typed scene
results; (e) deliberate integer widths, money as `Megacredits`/
`MegacreditDelta`, no `_imm`/register/6502 address API; (f) no copy
protection/boot/RWTS/overlay/disk-swap code; (g) `Game` owns `GameState`,
rules include no host type, only the adapter includes Apple II types, sound,
input and presentation cross testable ports; (h) removing UI waits leaves the
state sequence unchanged; (i) every focused target and the repository suite
pass.

Overall plan, P10 goal: a launched game shows the measured boot picture,
opening animation and B/C choice; New/Old Game, seven missions and four
players initialize state; the in-game screens run real commands, settlement,
save/load and mission end. P10 exit criteria: (j) cold GUI launch shows splash,
opening animation, B/C; (k) B and C reach the same setup, presentation only;
(l) seven missions, four human/computer slots with valid names, validated
state; (m) every `ui-routes.tsv` route opens a screen or emits a command, no
inert selection; (n) every P9 action kind mutates state through its service,
rejections atomic; (o) Next Quarter runs computer actions and settlement,
shows news/summary, reaches Players/Main or mission end; (p) save, Old Game,
restart and engine save/load restore phase, mission, players, RNG and state;
(q) scripted and manual routes recorded; (r) all checks, `gate.py`,
idempotence and the repository suite pass.

Facts to confirm and cite (measured 2026-12-20: `eos-modern-run --headless
--frames=20000 --hash-frames=F` runs 0.3 s and writes one distinct hash):
`eos-modern` uses only `Application`; the renderer draws three startup screens
and a title line; `PlayerTurn` offers only Next Quarter; the playthrough check
drives the presenters; the opening is a static picture (README) instead of the
228-step animation; the AI is a coin flip (`opponents/Opponents.hpp:47`) with
module 0; settlement steps are markers; the RNG is not EOS's; action operands
(amount, row, column) have no input screen; colours (`ChooseColor`) are never
offered. Also list P9/P10 items that the plans deferred without a gap entry in
`port-gaps.md` or `playability.md`.

**Checks:** 1. 18 criteria (a)-(r), each with a verdict and evidence.
2. Every `not met` has a finding row with a `fix_task` or `new`.

**Commit:** `$REV/coverage.tsv`, `$REV/coverage.md`;
`docs: P9-P10 review, acceptance audit (T1)`.

### T2 (sonnet): conformance of structure and interfaces

**Reads:** section 3.1; all `.hpp` under `$PORT` except `data/generated/`;
`$PORT/CMakeLists.txt`; `$PORT/checks/CMakeLists.txt`; `.cpp` files only to
confirm a row.

The plans specified the following. For each, write a finding (area
`conformance`) where the code differs in a way that matters, to
`$REV/conformance.tsv`.

* Layers: `data/generated` -> model/state -> rules -> `Game`/`Controller` ->
  ports; inner layers include no host type. `Game` is the only owner of mutable
  `GameState`; services take only the state they need and return a typed
  result or rejection.
* Entry points `Game::execute(Command)` and `Game::advance(ClockEvent)`;
  commands describe intent, not op numbers.
* `Random` is the injected algorithm-facing interface; the concrete `Rng`
  owns the 5-byte state, which is in `GameState`. UI never draws randomness.
* Ports `Input`, `Presenter`, `Audio`, `Clock`, `SaveStorage`; `Controller`
  emits domain `Scene`/sound commands. Scene commands are typed `Clear`,
  `Rect`, `Text`, `Number`, `Shape`, `Select`, `Tone`, `Tune`, `Screen`; no raw
  BRK op in the host interface.
* Money: `Megacredits` (`std::uint32_t` tenths, checked add/subtract, typed
  rejection) and `MegacreditDelta` (`std::int64_t`); no implicit conversion;
  overflow is a typed error, never truncation.
* Save blob: `EOSP`, u16le major, u16le minor, length-prefixed canonical field
  stream; major mismatch returns an error without mutating state.
* P10 views: `ScreenView` has screen id, display mode, title, text rows,
  selectable items, active item, optional summary; `RejectedCommand` has an
  enum and a message, and is displayed; the presenter turns a view into pixels.
* P10 files: `ui/Application`, `ui/StartupPresenter` (splash, 228-step
  opening, setup screens), `ui/GamePresenter` (all in-game screens),
  `checks/app_flow_check`, `playable_rules_check`, `startup_scene_check`,
  `gameplay_scene_check` registered by the P10 integration task; `startup_assets.hpp` rows with
  `mode`, `width`, `height`, `confidence`, `evidence`; screen strings and
  geometry from `$KB` or generated files, not adapter literals.

Suspected (confirm or refute each): `Scene.hpp` has
`ShowScene/SetSlots/Select/...` instead of the typed draw commands; four
screen enums (`ports::Scene`, `ui::ScreenId`, `ui::GameplayScreen`,
`ui::StartupStage`) plus `game::Phase`; `Game` exposes `chooseTitle` etc., no
`execute`/`advance`; `services/Rules.hpp` unused; `Settlement::interest`
truncates `uint64` to `uint32` through `from_ticks_unchecked`
(`Settlement.hpp:166`); routes hand-coded in `Application.cpp:90-131`; sounds
`Tone{128,1,176}`, `Tune{73,76}` as literals in `a2/A2Host.cpp:26-31`; two
save headers (`EOSS` file wrapper and `EOSP` blob) with separate versions.

**Checks:** 1. Every bullet above has at least one row or an explicit
`not confirmed:` row. 2. Each row cites `file:line`.

**Commit:** `$REV/conformance.tsv`;
`docs: P9-P10 review, conformance (T2)`.

### T3 (sonnet): host boundary audit

**Reads:** sections 3.1, 3.2; every `#include` line under `$PORT` (use
`grep -rn '#include'`); `$PORT/a2/*`; `$PORT/engine/EosEngine.cpp`;
`$PORT/ui/Application.hpp`; `$PORT/ports/*.hpp`.

1. Build an include graph by directory; list each edge that breaks rule 11 or
   section 3.2.
2. List everything a new host would have to re-implement today that is not
   Apple II specific. Suspected: `A2HostState` is a singleton that owns
   `Controller` and `Application` (`A2HostInternal.hpp:65-66`); command
   dispatch, Old-Game load and sound choice live in
   `A2Host.cpp:handleApplication`; controller results are discarded
   (`A2Host.cpp:111,128`); `FileSaveStorage` (pure C++) lives in
   `a2/A2HostSave.cpp`; `defaultSaveDirectory` reads `EOS_SAVE_DIR`; the
   renderer reads `A2HostState::instance()` instead of its argument; the
   renderer switches on `ui::ScreenId` (`presentStartup`); `ram_` (64 KiB)
   exists only for `get_ram`; `engine_load_state` does not re-present the
   screen.
3. Map each item to the section 3.2 element that removes it and to T10, T13
   or T15.

**Checks:** 1. Every include edge from `a2/` or `engine/` into
`ui/`/`game/` is listed with the 3.2 replacement. 2. No row proposes a change
in `lib/` or `include/`.

**Commit:** `$REV/boundary.tsv`; `docs: P9-P10 review, host boundary (T3)`.

### T4 (sonnet): code review of model, state, game, services

**Reads:** section 3.1; `$PORT/model/*`, `state/*`, `game/**`, `services/*`;
`data/generated/records.hpp` type declarations only; `$KB/notes/rng.md`
sections 2 and 4.

Look for correctness bugs, undefined behaviour, unchecked narrowing, error
handling, duplication and dead code. Write `$REV/game.tsv`. Suspected:

* `Turn.cpp:64` `StateRng` is not `model::Rng::step`; `Setup.cpp:22`
  `seedRandom` replaces the constant initial state (rf-06).
* `Turn.cpp:519` AI always picks module 0 by coin flip; `nextQuarter` writes
  `play.winners` and `score` from tech+mission points read at raw offsets.
* `Turn.cpp:554` `quarter - 1` wraps to 255 when `quarter` is 0.
* `Settlement.hpp:97-98` interest 107/100 and 110/100 without evidence;
  `interest()` truncates.
* `Turn.cpp:92` `planFor` hard-codes module-id role ranges duplicated from
  construction rules.
* `Setup.cpp:12` name length 18 duplicates `NameRecord<18>`;
  `Setup.cpp:143,195` player type `1`/`3` literals at `pad_1a[12]`.
* `Game::restore` casts `play.kinds`/`colors` bytes to enums before
  validating; `restore` always lands in `PlayerTurn` or `MissionEnd`.
* `State.cpp:126` throws `std::out_of_range` where the rest returns errors.
* `nextQuarter` and `acceptAction` copy the whole `Game` (16 KiB+ state) per
  command.
* Confirm the RF table of section 0 row by row, one row per RF item (area
  `rf-0N`), with current `file:line`.

**Checks:** 1. Each suspected item has a row (confirmed or `not confirmed:`).
2. Each RF-01..RF-08 has a row.

**Commit:** `$REV/game.tsv`; `docs: P9-P10 review, game layer (T4)`.

### T5 (sonnet): code review of ports, ui, a2, engine

**Reads:** section 3.1; `$PORT/ports/*`, `ui/*`, `a2/*`,
`engine/EosEngine.cpp`; `include/apple2tc/a2engine.h` comments only.

Write `$REV/host.tsv`. Suspected:

* `A2HostInput.cpp:10-27` maps `J/K/I/M` to arrows, so names with those
  letters cannot be typed; `Application.cpp:344` appends any character with no
  backspace and no length limit, while `validSetup` rejects more than 18, and
  the rejection is discarded, so setup silently stalls.
* `Application::view()` erases the hidden Old Game item (`:403`) but
  `input`/`acceptMenuItem`/`clampSelection` use unerased indices.
* `Application.cpp:360` Escape always rejects; there is no back route.
* `A2Host.cpp:70` wall-clock `NormalClock`; headless replays never pass the
  3 s boot hold (measured: 20,000 headless frames run in 0.3 s and give one
  distinct frame hash).
* `A2HostAudio.cpp` treats tone delay counts as cycles and adds them to the
  frame's cycle count.
* `A2HostSave.cpp:67` `std::rename` does not replace an existing file on
  Windows; no flush of the directory.
* `A2Input` class (`A2HostInput.cpp:37`) and `SelectionInput` are unused in
  production; `StartupPresenter::runOpening` sleeps through `Clock::pause`.
* `A2HostState::saveGame` dereferences `storage_` without the null check that
  `savedBlob` has.
* `presentScene` clears both text pages and sets TEXT mode on every scene
  command, after `presentStartup` set HIRES.

**Checks:** 1. Each suspected item has a row. 2. Each `critical`/`high` row
names a reproducing input or line.

**Commit:** `$REV/host.tsv`; `docs: P9-P10 review, host and UI (T5)`.

### T6 (sonnet): code review of checks, data, build

**Reads:** section 3.1; `$PORT/checks/*` (not `vectors/` rows beyond the
header); `$PORT/data/embed_data.py`; `data/generated/manifest.tsv`;
`$PORT/CMakeLists.txt`; `decoded/eos/CMakeLists.txt`; `$PORT/README.md`.

Write `$REV/checks.tsv`. For each check: what it claims (its final message),
what it actually compares, and whether a wrong implementation could pass.
Suspected:

* `eos_scene_check.cpp:67-140` compares hard-coded cases with themselves, not
  with recordings or `screens.tsv`.
* 140 `assert(` calls in checks vanish under `NDEBUG` (Release).
* `checks/CMakeLists.txt` repeats the same 10-17 sources in 6 targets; one
  static library would do.
* `eos-rules-check` with no argument fails with "no selected vectors"; only
  17 vectors, 3 `observed`.
* `playthrough_check` drives `StartupPresenter`/`GamePresenter`, not the
  shipped `Application`; it reports 12/42 gameplay screens.
* `visual_state_check` hashes buffers but no text content of menus.
* `embed_data.py` ignores arguments (`--help` regenerates files).
* No check runs from `tests/run-tests.sh` or ctest.
* README "Startup displays ... static rather than ... animation", while P10
  required the measured 228-step opening animation.

**Checks:** 1. One row per check target saying `strong`, `weak` or
`tautological` in `finding`. 2. Each suspected item has a row.

**Commit:** `$REV/checks.tsv`; `docs: P9-P10 review, checks and data (T6)`.

### T7 (haiku): mechanical inventories

**Reads:** section 3.1; nothing else: use `grep`, `awk` and `wc` on `$PORT`
(excluding `data/generated/` and `checks/vectors/`).

Write `$REV/inventory.tsv`, one row per hit, area as given, severity `low`
unless stated, confidence `observed`, evidence = the grep command.

1. `rf-04`: every `from_ticks_unchecked(0)` (expect 26 in 7 files).
2. `rf-01`: every integer literal other than 0, 1, 2 in `game/**/*.cpp` and
   `game/**/*.hpp` outside `#include` lines, array sizes in declarations
   and `static_cast` targets: `grep -nE '[^A-Za-z_0-9][0-9]{2,}|0x[0-9a-fA-F]+'`.
   One row per line, not per literal.
3. `rf-08`: every function body in a `.hpp` under `game/`, `model/`,
   `state/`, `ui/`, `ports/` that is not a template and longer than 3 lines
   (lines between `{` on the signature line and its matching `}`).
4. `style`: lines with `[A-Za-z_>]& [a-z_]` or `[A-Za-z_>]\* [a-z_]`
   (pointer/reference bound to the type) — one row per file with the count;
   lines over 100 columns; every `assert(` per file (count).
5. `dead-code`: for each of `A2Input`, `SelectionInput`,
   `validate_rule_inputs`, `ChooseColor`, `RecordingPresenter`,
   `PlayabilityChanged`, `runOpening`, `g_debug`, the number of references
   outside the defining file; a row when it is 0 in production files.

**Checks:** 1. Item 1 count = 26 (report if not). 2. Every row has a line or
a count.

**Commit:** `$REV/inventory.tsv`; `docs: P9-P10 review, inventories (T7)`.

### T8 (haiku): merge the findings

**Reads:** section 3.1; `$REV/*.tsv`; `$REV/coverage.md`;
`$WORK/baseline.txt`.

1. Check that every file has the section 3.1 header and that every row has 11
   fields; list bad rows in your report and do not fix them.
2. Write `$REV/README.md`: the baseline lines; a table of counts by file and
   severity; a table of counts by `fix_task`; all `critical` and `high` rows
   (id, file:line, finding, fix_task); every row with `fix_task` `new`; and a
   table `RF | open rows | fix task` for RF-01..RF-08.
3. Do not edit the `.tsv` files.

**Checks:** 1. Row counts in README equal `wc -l` minus headers.

**Commit:** `$REV/README.md`; `docs: P9-P10 review, findings index (T8)`.

After T8 the coordinator stops and shows the user `$REV/README.md` and
section 7 of this plan. Waves 3-9 start only after the user answers.

### T9 (sonnet): one EOS RNG (RF-06)

**Reads:** `$KB/notes/rng.md` sections 1, 2 and 4; `$PORT/model/Rng.hpp`,
`Rng.cpp`, `Random.hpp`; `$PORT/game/Turn.cpp` lines 1-140 and 430-564;
`game/Setup.cpp`; `game/settlement/Settlement.hpp`;
`game/opponents/Opponents.hpp`; the rows with `rf-06` in `$REV/game.tsv`.

Facts: the EOS state is 5 bytes, initial `19 82 37 64 19`, never reseeded;
the key poll runs one draw per poll pass, so the only source of variety is how
many polls happen before a rule draws (rng.md 2, 4).

1. Move `RuleRng` out of `Settlement.hpp` into `model/RandomSource.hpp` as
   `class RandomSource { virtual std::uint32_t next(std::uint32_t ceiling,
   const char *label) = 0; }`. Settlement and opponents use it.
2. Replace `StateRng` with an adapter whose `next` calls
   `state.random.draw(ceiling)` (i.e. `Rng::step`). No other algorithm remains
   in production code.
3. Replace `seedRandom`: start from `kInitialRngState`, then make
   `seed % 65536` draws with the ceiling the key-poll draw uses in rng.md. If
   rng.md does not give that ceiling, stop and report.
4. Update checks that compare fixed checkpoint hashes; self-comparisons must
   still hold. Add one model-check case: a new game with seed 0 has state
   `19 82 37 64 19` before the initial settlement.
5. Add a `port-gaps.md` row: "port seed = number of idle key polls before New
   Game", confidence `inferred`, evidence rng.md 2 and 4.

**Checks:** `run-checks.sh cmake-build-debug model rules flow playthrough
playable-rules`; `grep -rn 'xorshift\|0x9e3779b97f4a7c15\|cbf29ce484222325'
$PORT/game $PORT/model` finds nothing.

**Commit:** the files above, `checks/eos_model_check.cpp`, any check with a
changed expected value, `$KB/notes/port-gaps.md`;
`eos: one EOS RNG for rules and setup (review T9)`.

### T10 (sonnet): host-independent Session and frame clock

**Reads:** section 3.2, 3.4; `$PORT/a2/*`; `engine/EosEngine.cpp`;
`ports/*.hpp`; `ui/Application.hpp`, `ui/Application.cpp`,
`ui/ViewModel.hpp`; `checks/eos_scene_check.cpp`,
`checks/visual_state_check.cpp`; `$PORT/CMakeLists.txt`,
`checks/CMakeLists.txt`; rows of `$REV/boundary.tsv` and `$REV/host.tsv` with
`fix_task` T10.

1. Add `ports/View.hpp` and `app/Session.hpp/.cpp` exactly as section 3.2.
   Move the logic of `handleApplication`, `runEvents` (except the `$C000`
   drain), `savedBlob`, `saveGame`, `loadGame`, `restartGame` into `Session`.
   Feed rejected controller results to a new
   `Application::commandRejected(RejectionReason, std::string route)`, shown
   in `ScreenView::rejection`.
2. Move the two sounds to named constants in `app/Session.cpp` with an
   evidence comment from `$KB/notes/presentation.md` section 4; if that
   section does not give these values, keep them, mark the comment
   `evidence: none`, and add a `port-gaps.md` row.
3. Move `FileSaveStorage` to `ports/FileSaveStorage.cpp`; replace
   `std::rename` with `std::filesystem::rename` and report any error.
4. Add `A2FrameClock` in `a2/` from `get_cycles()`; drop `NormalClock` from
   the adapter. Keep `ImmediateClock` for checks.
5. Key map: letters stay characters; `Application::input` maps I/J/K/M (both
   cases) to moves except while a name is typed; Backspace (`0x08` arrives as
   left arrow: treat `kLeft` while typing as delete). Limit names to 18.
6. `A2Presenter` implements `ports::Presenter` with today's drawing (title
   line, startup pictures); T15 extends it. Delete `A2Input`.
7. Add an `eos-port-core` static library in `$PORT/CMakeLists.txt` with all
   sources outside `a2/` and `engine/`; link the apps and every check to it
   instead of listing sources.
8. Add the line `startup | eos-modern-run --headless --frames=2000
   --hash-frames=...; at least 3 distinct hashes` to `run-checks.sh`.

**Checks:** `run-checks.sh cmake-build-debug` (all) passes; `startup` gives at
least 3 distinct hashes; `grep -rn 'apple2tc/\|a2/' $PORT/ui $PORT/app
$PORT/ports` finds nothing; a second identical headless run gives the same
hash file.

**Commit:** the files above; `eos: host-independent session and frame clock
(review T10)`.

### T11 (haiku): always-on check assertions

Runs in wave 2 beside T8: it changes no behaviour and needs no finding.

**Reads:** `$PORT/checks/*.cpp` (the `assert(` lines and the includes only).

1. Add `checks/Require.hpp`:
   `#define EOS_REQUIRE(cond) ((cond) ? (void)0 : ::eos::checks::fail(#cond,
   __FILE__, __LINE__))`, where `fail` is `[[noreturn]] inline`, prints
   `file:line: requirement failed: cond` to stderr and calls `std::exit(1)`.
2. In every `checks/*.cpp` that has `assert(` (today `app_flow_check`,
   `gameplay_scene_check`, `startup_scene_check`, `eos_model_check`,
   `eos_scene_check`, `visual_state_check`: 140 calls), replace each
   `assert(` by `EOS_REQUIRE(` and `<cassert>` by `"Require.hpp"`. Change
   nothing else.

**Checks:** `grep -c 'assert(' $PORT/checks/*.cpp` is 0 everywhere; build and
`run-checks.sh cmake-build-debug` (all) passes, in Debug and in a Release
configure of the same targets.

**Commit:** `checks/Require.hpp` and the changed check files;
`eos: always-on assertions in port checks (review T11)`.

### T12 (sonnet): generate the route table

**Reads:** section 3.3; `$KB/ui-routes.tsv` header and 10 rows;
`$PORT/data/embed_data.py`; `data/generated/manifest.tsv`;
`checks/data_parity.cpp`.

1. Extend `embed_data.py` to write `data/generated/ui_routes.hpp` as section
   3.3 and the manifest row. Add `argparse` with only `--help`; default
   behaviour unchanged.
2. In `data_parity.cpp`, check that `kUiRoutes.size()` equals the manifest
   `rows` value and that the first and last `route` match the TSV.

**Checks:** `run-checks.sh cmake-build-debug data embed`; `embed_data.py
--help` exits 0 without changing any file.

**Commit:** `embed_data.py`, `data/generated/ui_routes.hpp`, `manifest.tsv`,
`checks/data_parity.cpp`; `eos: generated UI route table (review T12)`.

### T13 (sonnet): one UI navigation model

**Reads:** sections 3.2, 3.3, 3.5; `$PORT/ui/*`; `app/Session.hpp`;
`data/generated/ui_routes.hpp` (struct and 20 rows);
`checks/app_flow_check.cpp`, `startup_scene_check.cpp`,
`gameplay_scene_check.cpp`, `playthrough_check.cpp`, `playthrough.tsv`;
`checks/CMakeLists.txt`; `checks/run-checks.sh`; rows of `$REV/*.tsv` with
`fix_task` T13.

1. Do section 3.5. Keep every startup route and every gameplay route that
   `GamePresenter` has today; `routeCount()` must not drop.
2. Fix the Old Game index mismatch and add Escape as `back` where
   `ui-routes.tsv` has a `back` row.
3. Port `app_flow_check` and `playthrough_check` to `Application`/`Session`;
   keep their case lists and `playthrough.tsv`. Delete `StartupPresenter.*`
   and `startup_scene_check.cpp` (it tests the deleted presenter) and remove
   both from CMake. Fix `gameplay_scene_check` against `Application` (today it
   fails: `newGame` fails at gameplay_scene_check.cpp:41) and add it to
   `run-checks.sh` as `gameplay-scene`. (Changed after the user review, Q2.)
4. Remove `SceneCommand`, `SceneState`, `SelectionInput` and `ports::Scene`
   if no check uses them after step 3; otherwise list the users in the report.

**Checks:** `run-checks.sh cmake-build-debug` (all) passes;
`grep -rn '"route-' $PORT/ui` finds nothing; the playthrough summary line
reports at least 19 startup routes and 12 gameplay screens.

**Commit:** the files above and `$PORT/CMakeLists.txt`;
`eos: one UI navigation model (review T13)`.

### T14 (sonnet): game constants and zero money (RF-01, RF-04)

**Reads:** `$PORT/game/**`; `model/Megacredits.hpp`; `checks/eos_model_check.cpp`;
rows of `$REV/inventory.tsv` and `$REV/game.tsv` with area `rf-01` or `rf-04`;
the KB note sections those rows cite.

1. Add `game/GameConstants.hpp`. Each game rule value gets one name, a unit
   (`Megacredits`, count, rate as numerator/denominator) and an evidence
   comment (KB note and section, or generated field). Values already in a
   generated record are read from it instead. A value without evidence keeps
   its literal with `// unexplained: <row id>`; never name it by guess.
2. Replace every `from_ticks_unchecked(0)` used as zero money by `{}`.
3. Add a `static_assert(Megacredits{}.ticks() == 0)` in the model check.
4. Make `interest` reject overflow with a typed result instead of truncation.

**Checks:** `run-checks.sh cmake-build-debug model rules flow playable-rules`;
`grep -c 'from_ticks_unchecked(0)'` over `$PORT` = 0.

**Commit:** the files above; `eos: named game constants and zero money
(review T14)`.

### T15 (sonnet): A2 presenter draws the view

**Reads:** sections 3.2, 3.3; `$PORT/a2/*`; `ports/View.hpp`; `ui/ViewModel.hpp`;
`checks/visual_state_check.cpp`; `$KB/notes/scenes-start.md` sections 0-1
(layout of the menus); added after the review (D8): `$KB/ui-routes.tsv`,
`data/embed_data.py` (the ui-routes part), `ui/GameplayMenus.cpp`,
`ui/Application.cpp`, and `grep -n` hits of each caption in
`$KB/notes/manual-rules.md` and `$KB/notes/scenes-*.md`.

0. (Added after the review, D8.) Route labels. Add a `label` column to
   `$KB/ui-routes.tsv` after `command`: the caption the screen shows for that
   route, taken from a KB note that quotes it (today's caption literals in
   `ui/GameplayMenus.cpp`, e.g. `namedItems({"Exit Library"})`, came from
   `manual-rules.md`); put the note and section in the row's `evidence`
   (append `; label: <note>#<section>`). Where no note quotes a caption, the
   label is `-` and the UI keeps showing what it shows today for that route.
   Extend `embed_data.py` (3.3) with the field, regenerate
   `ui_routes.hpp` and `manifest.tsv` (new SHA-256; rows unchanged). Replace
   every caption literal in `ui/` with the route's `label`; a menu item that
   no route row covers is a stop-and-report (list them), not a new literal.
   Do not remove `SceneCommand`, `SceneState`, `SelectionInput`,
   `ports::Scene` or `ports/Scene.hpp`, and keep their users compiling: T22
   removes them.
1. `A2Presenter::present(view)` draws the title, text rows, menu items with
   the active item in inverse, the rejection line and the summary into text
   page 1, or the picture into hi-res page 1, with the soft switches for that
   mode. Monochrome/colour only selects the hi-res render mode.
2. Layout follows scenes-start.md where it says; elsewhere use a plain
   left-aligned list and say so in a comment.
3. Extend `visual_state_check` to compare the text page (as ASCII rows) for
   title menu, mission choice, player setup and Players/Main against expected
   strings in the check; regenerate the existing sentinel hashes once.

**Checks:** `run-checks.sh cmake-build-debug` (all, including `embed`,
`gameplay-scene`, `playthrough`); `grep -c` of caption literals in `ui/`
reported before and after (after: 0, or each remaining one listed with why).

**Commit:** the files above, `$KB/ui-routes.tsv`, `data/embed_data.py`,
`data/generated/ui_routes.hpp`, `data/generated/manifest.tsv`, the `ui/`
files changed; `eos: route labels, A2 presenter draws screen views
(review T15)`.

### T16 (sonnet): settlement and AI status made explicit (RF-05)

**Reads:** `game/settlement/Settlement.hpp`; `game/opponents/Opponents.hpp`;
`game/Turn.cpp` 430-564; `checks/eos_flow_check.cpp`;
`$KB/notes/turn.md` quarter sections; `$KB/notes/services.md` computer-player
section; `$KB/notes/port-gaps.md`.

1. Give each settlement step a status `implemented`, `placeholder` (draws
   only) or `blocked`, returned by `settleQuarter` in a `SettlementReport`.
   Keep draw order and labels.
2. Mark the opponent policy `placeholder` the same way.
3. `eos-flow-check` prints the count per status and fails if a step is
   reported `implemented` while it changes no state in its unit case.
4. Add one `port-gaps.md` row per non-implemented step, with the KB section.
   Do not implement rules.
5. (Added after the user review, COV-18.) Add `port-gaps.md` rows, with
   evidence, for the deferred P9/P10 items not yet listed there: the 228-step
   opening animation, the computer player, operand input screens (amount, row,
   column, partner), and the route-count comparison against `ui-routes.tsv`
   if T13 did not add it.

**Checks:** `run-checks.sh cmake-build-debug flow rules playthrough`.

**Commit:** the files above; `eos: explicit settlement and AI status
(review T16)`.

### T17 (sonnet): readable generated strings (RF-02)

**Reads:** `$PORT/data/embed_data.py`; `data/generated/records.hpp` (the
struct declarations and the first record of each table);
`model/RecordTypes.hpp`; `state/State.cpp` (uses of name/text fields);
`checks/data_parity.cpp`; `$KB/notes/data.md` sections 1.1-1.5.

1. Classify each text field as length-prefixed, padded, mixed or opaque from
   data.md. Emit a `std::string_view` (escaped where needed) next to the raw
   bytes only for proven text fields; keep the rest as byte arrays.
2. `data_parity` checks that each string view equals its raw bytes.

**Checks:** `run-checks.sh cmake-build-debug data embed model`.

**Commit:** the files above; `eos: readable generated record strings
(review T17)`.

### T18 (sonnet): semantic record fields and ids (RF-07)

**Reads:** `model/RecordTypes.hpp`; `game/Setup.cpp`; `game/Turn.cpp`;
`state/State.cpp`, `serialization.cpp`; `$KB/notes/setup.md` sections 1-3;
`notes/construction.md` sections 3-4; `notes/activities.md` sections 3-4;
`notes/finance.md`; rows of `$REV/*.tsv` with area `rf-07`.

Facts approved in P10 T3: `Player` bytes `$F012` cash, `$F016`
last-quarter cash (today `value_18`), `$F01A` savings, `$F01E` loans; station
metadata `+0x0A` class, `+0x0D` owner, `+0x0F` planet, `+0x10` location,
module cells `0x20-0xAF`, state cells `0xB0-0x13F`; probe `opaque[0..2]` =
quarters to arrival, world, body; vehicle `opaque[0..2]` = type, flight,
launch quarter, `opaque[4..11]` cargo slots.

1. Name these fields in `RecordTypes.hpp` and use them everywhere instead of
   offsets. Name `pad_1a[12]` (player kind) and `pad_3a` (mission goals) only
   if a KB section says so; otherwise keep them opaque and add a row to
   `port-gaps.md`.
2. Replace `Id<>` with named enums only for closed domains (planets,
   missions) whose values the generated tables show; keep the rest.
3. The save blob bytes do not change.

**Checks:** `run-checks.sh cmake-build-debug` (all); a blob saved before the
change loads after it (add this as a model-check case with a checked-in blob
under `checks/vectors/`).

**Commit:** the files above; `eos: semantic record fields (review T18)`.

### T19 (sonnet): GameState ownership and save format (RF-03)

**Reads:** `state/*`; `game/Setup.cpp`; `data/generated/records.hpp`
declarations; `checks/eos_model_check.cpp`; every `grep` hit of
`source_opaque`, `source_gap_`, `source_tail_` under `$PORT`.

1. Write `$REV/state-ownership.md`: each `GameState` member as `mutable`,
   `definition` (resolve from generated data by mission), `provenance` or
   `obsolete`, with its readers.
2. Remove `definition`, `provenance` and `obsolete` members from the save
   stream; resolve definitions from `play.mission`. Bump the major version to
   2; a version-1 blob is rejected without mutating state (the user approved
   this).
3. Record the blob size before and after in the report.

**Checks:** `run-checks.sh cmake-build-debug` (all); the model check rejects
a version-1 blob and round-trips a version-2 blob.

**Commit:** the files above; `eos: canonical state only in saves (review T19)`.

### T20 (haiku): bodies out of headers (RF-08)

**Reads:** rows of `$REV/inventory.tsv` with area `rf-08`; the headers they
name; `$PORT/CMakeLists.txt`.

1. For each row, move the body to the matching `.cpp` (create it next to the
   header), leaving the declaration. Keep templates and accessors of 3 lines
   or fewer. Add new `.cpp` files to `eos-port-core`.
2. Change no logic, name or signature.
3. (Added at wave 7.) Skip the rows on `ports/Scene.hpp`: T22 deletes that
   header (D9). List them in the report as skipped.

**Checks:** before the change, copy `cmake-build-debug/eos-check-logs/*.log` from a fresh
`run-checks.sh cmake-build-debug` to `$WORK/T20-before/`; after it, run again;
every log equals its copy (`diff`).

**Commit:** the moved files and CMake; `eos: bodies out of headers
(review T20)`.

### T21 (haiku): close the review

**Reads:** section 3.1; `$REV/*`; the reports of T9-T20, T23 and T24 as the coordinator passes them;
`$PORT/README.md`; `$KB/notes/playability.md` section *Manual route*.

1. Run the debug and release builds (`cmake -G Ninja -B cmake-build-release
   -DCMAKE_BUILD_TYPE=Release`, `ninja` for the port targets) and
   `run-checks.sh` on both.
2. Set `status` in each `.tsv` from the task reports: `fixed:<commit>`,
   `open`, or `wontfix:<reason>` (only where the user said so).
3. Update `$REV/README.md` counts and `$PORT/README.md` (layers, `Session`,
   ports, how to run the checks).
4. Write in `$REV/README.md` the manual launch list for the user: launch
   `eos-modern`, keys from *Manual route*, and what each screen must show.
5. (Added after the review, D8, D9, D10.) Run `grep -nE
   'namedItems|items\.push_back\(\{"' $PORT/ui/*.cpp`: it must print
   nothing (T15 and T23 removed every menu-item caption literal; screen
   titles are not captions). Report the count (0); a non-zero count is a
   stop-and-report. (Added after Q2, D12.) Also run `grep -nE 'title =
   "[^"]+"|rows = \{"' $PORT/ui/*.cpp` and `grep -nE 'return "'
   $PORT/ui/GameplayMenus.cpp`: both must print nothing (T24 moved every
   screen title and startup text row to `kb/ui-titles.tsv`); report each
   count; non-zero is a stop-and-report. Rows about the
   leftover Scene types (HST-17, BND-20, CNF-01, CNF-02, CHK-11, INV-213, and
   any other row naming `SceneCommand`, `SceneState`, `SelectionInput` or
   `ports::Scene`) get `open` with reason `T22`; do not remove the types.

**Checks:** both builds' `run-checks.sh` print `0 failed`; no `critical` row
is `open` without a reason.

**Commit:** `$REV/*`, `$PORT/README.md`;
`docs: P9-P10 review closed (T21)`.

### T22 (sonnet): remove the leftover Scene types (added after the review, D9)

Runs alone in the last wave, after T21 is merged. Needs every other task.

**Reads:** section 3.2; `ports/Scene.hpp`, `ports/Input.hpp`,
`ports/Presenter.hpp`; `checks/eos_scene_check.cpp`,
`checks/visual_state_check.cpp`, `checks/gameplay_scene_check.cpp`,
`checks/app_flow_check.cpp` (only to find equivalent cases);
`checks/CMakeLists.txt`, `checks/run-checks.sh`; every `grep -rn` hit of
`SceneCommand`, `SceneState`, `SelectionInput`, `ports::Scene`, `Scene.hpp`
under `$PORT`; rows HST-17, BND-20, CNF-01, CNF-02, CHK-11, INV-213 (and any
other row naming these types) of `$REV/*.tsv`; `$REV/README.md`.

Facts: T13 left these types because only checks and `ports/Input.hpp` use
them; `Presenter::present` already takes `ScreenView`. CHK-11: the verdict of
`eos-scene-check` is tautological (it compares the scene model with itself).

1. List every use (file:line) in the report.
2. (Changed after Q3, decision D13.) Move `Selection`, `SlotId` and `CellId`
   unchanged into `ports/Input.hpp`; keep `PointerEvent.selection` (read by
   `ui/Application.cpp:540`). Delete `SceneCommand`, `SceneState`,
   `SelectionInput` (and its body in `ports/Input.cpp`; drop that file from
   CMake if it becomes empty), `ports::Scene` and `ports/Scene.hpp`.
3. `visual_state_check`: drive it through `Application`/`ScreenView` (as T15
   left it) instead of any Scene type; its expected text rows and hashes do
   not change.
4. (Changed after Q4, decision D14.) `eos-scene-check`: move the 4 cases no
   other check covers -- `checkIdleRun`, `checkHostInputReplay`,
   `checkSaveLoadRestart`, `checkFileSaveVersion` -- with their assertions
   and expected values unchanged into a new `checks/eos_host_check.cpp`,
   target `eos-host-check`, `run-checks.sh` name `host` (replacing `scene`,
   so still 14 names). Rewrite only what referred to Scene types; if a moved
   case needs one, stop and report. Delete `checkSceneCases`,
   `checkTimingParity`, `checkInputParity`, `checkAudioParity`, then
   `eos_scene_check.cpp` and its CMake target. Do not write new cases.
5. Set `status` of the rows above to `fixed:review-T22` and update the counts
   in `$REV/README.md`.

**Checks:** `run-checks.sh cmake-build-debug` (all, 14 names with `host`)
prints `0 failed`; `host` passes; `grep -rn 'SceneCommand\|SceneState\|SelectionInput\|ports::Scene\|Scene.hpp'
$PORT` prints nothing.

**Commit:** the files above; `eos: remove the leftover Scene types
(review T22)`.

### T23 (sonnet): route rows for the uncovered menus (added after the review, Q1)

Added 2026-12-20 after wave 5 (the user chose Q1 option a, decision D10).
Runs beside T19 (no shared files), before T20 and T21.

**Reads:** section 3.3; `$KB/ui-routes.tsv`; `data/embed_data.py` (the
ui-routes part); `ui/GameplayMenus.cpp`, `ui/GameplayMenus.hpp`,
`ui/Application.cpp`; `grep -n` hits of each caption below (and of the
captions the notes quote instead) in `$KB/notes/manual-rules.md` and
`$KB/notes/scenes-*.md`, with the note section around each hit;
`checks/gameplay_scene_check.cpp`, `checks/app_flow_check.cpp`,
`checks/playthrough_check.cpp`, `checks/visual_state_check.cpp` (only the
expected values a caption change moves).

Facts: T15 added the `label` column (`label: <note>#<section>` appended to
`evidence`) and made every route-driven menu item show its row's label; it
stopped on menu items that no row covers. These remain as literals in
`ui/GameplayMenus.cpp` (line numbers at ce6a8ac):

* Station Grid (:254): Station Class, Place Module, Life and Power, Tools
  Menu. Only `blocked:placement-outcome` cell rows leave `station-grid`.
* Commerce (:292): Trade Modules, Trade Technology, Trade Cash, Bank, Tools
  Menu. No row leaves `commerce`.
* World fallback (:308): World. No row leaves `world-choice`.
* Trade Cash (:335): Trade Now, Leave Trading.
* Trade Result (:341): Commerce.
* Mission Profile, Station Summary, Module Summary, Income Summary (:350):
  "Tools Menu"; the notes quote Exit Profile, Exit StnSum, Leave ModSum,
  Exit IncSum.
* The 4 library screens (:138, `library()`): "Exit Library"; the notes quote
  "Exit Lib".
* News (:361): Players. Settlement (:366): News. Mission End (:368):
  Restart, Title (with `MenuEffect::kRestart`, `kTitle`).

1. For each item above, add one row to `$KB/ui-routes.tsv` in the existing
   format: `from_scene` and `to_scene` are the scenes the UI uses today for
   that item (the same scene ids the other rows use); `command` follows the
   existing rows for the same kind of move (`submenu`, `back`, or an existing
   effect command; a new command word only for Restart/Title, named after the
   effect); `screen`, `slot`, `cell`, `input` from the note where it says,
   else `-`; `label` is the caption the note quotes (so "Exit Profile", not
   today's "Tools Menu"); `confidence` `inferred`; `evidence` the note and
   section, `; label: <note>#<section>` as T15 wrote it. Insert the rows
   where the generated order makes each menu list its items in today's order.
   News (`Exit News`) keeps `to_scene` `players` (the port's destination);
   its evidence adds `; note guesses Tools (scenes-start.md ### 69), revisit
   in playtest`.
2. (Changed after Q2, decision D11.) Captions the notes quote: Trade Cash
   ("Trade Now", "Leave Trading", scenes-activities.md ## 6C), Exit Profile,
   Exit IncSum, Exit StnSum, Leave ModSum, Exit Lib, Exit News
   (scenes-start.md). The 6 port-invented menus with no original menu
   (Station Grid :254, Commerce :292, World fallback :308, Trade Result :341,
   Settlement :366, Mission End :368) get rows whose `label` is the port's
   current caption (unchanged), `confidence` `hypothesis`, `evidence`
   `port: GameplayMenus.cpp:<line> (no original menu)`. Any other item no
   note quotes: stop and report it.
3. Extend nothing in `embed_data.py` unless a new row needs it; regenerate
   `data/generated/ui_routes.hpp` and `data/generated/manifest.tsv` (new
   SHA-256 and row count).
4. Change `ui/GameplayMenus.cpp` (and `Application.cpp` if needed) so these
   menus are built from their rows like the other route menus: remove
   `namedItems` and every literal menu-item caption. Each item leads to the
   same scene with the same effect as today. Screen titles (the `title`
   strings, e.g. `return "Commerce";` at :403) and the startup text rows are
   not menu items and stay.
5. Captions that change (e.g. "Tools Menu" to "Exit Profile", "Exit Library"
   to "Exit Lib"): list each in the report. An expected value (text-page
   hash, playthrough checkpoint, route count) may change only because of
   these captions or the new row count; one line of reason each.

**Checks:** `run-checks.sh cmake-build-debug` (all) prints `0 failed`;
`grep -nE 'namedItems|items\.push_back\(\{"' $PORT/ui/*.cpp` prints nothing;
the embed generator run twice changes no tracked file; report the number of
rows added and the row count of `ui-routes.tsv` before and after (274 before).

**Commit:** `$KB/ui-routes.tsv`, `data/generated/ui_routes.hpp`,
`data/generated/manifest.tsv`, `data/embed_data.py` if changed, the `ui/`
files changed, the check files whose expected values changed;
`eos: route rows for the uncovered menus (review T23)`.

### T24 (sonnet): screen titles from the KB (added after the review, Q2/D12)

Added 2026-12-20 after wave 6 (the user's answer to Q2, decision D12). Runs
alone after T23 is merged (both change `ui/GameplayMenus.cpp`), before T21.

**Reads:** section 3.3 (the model for the new table); `$KB/ui-routes.tsv`
(only the T23 rows with `confidence` `hypothesis`, as the model for port
evidence); `$KB/README.md` (its table list); `data/embed_data.py` (the
ui-routes part); `data/generated/manifest.tsv`; `ui/GameplayMenus.cpp`
(`gameplayTitle`, about :378-466), `ui/GameplayMenus.hpp`,
`ui/Application.cpp` (`makeScreenView`, about :245-300); `$PORT/CMakeLists.txt`
only if a generated header must be listed; `grep -n` hits of each title in
`$KB/strings.tsv`, `$KB/notes/manual-rules.md` and `$KB/notes/scenes-*.md`,
with the note section around each hit; `checks/*.cpp` only for expected
values a title change moves.

Facts: `gameplayTitle` returns about 43 literals (`return "Commerce";` ...,
default `"Gameplay"`); `makeScreenView` sets `title = "..."` for the startup
screens (`"EARTH ORBIT STATIONS"`, `"opening"`, `"television-question"`,
`"start"`, `"missions"`, `"loading"`, `"mission-profile"`, `"players"`,
`"news"`, `"mission-end"`, `"blocked"`) and `rows = {"COLOR OR BLACK AND
WHITE?", "PRESS C OR B"}`. The scene-id strings at `Application.cpp:53-67`
(`"title"`, `"mission-choice"`, ...) are lookup keys into `ui-routes.tsv`,
not text shown: they stay. Status strings built at run time
(`"Scoring complete"`, `"Winner bits: "`, `"Gameplay route rejected: "`,
`"Player " + n`) stay; list them in the report.

1. Create `$KB/ui-titles.tsv`, header `screen line text confidence
   evidence` (tab-separated): `screen` is the port's screen key, written
   `gameplay:<GameplayScreen enumerator>` or `app:<ScreenId enumerator>`
   (e.g. `gameplay:kCommerce`, `app:kDisplayMode`; one row with screen
   `gameplay:-` for the default); `line` 0 is the title, 1.. the text rows
   in order; `text` the string. Where a note or `strings.tsv` quotes the
   screen's title or text, `text` is the quoted string, `confidence`
   `inferred`, `evidence` `<file>#<section or row>`. Where none does,
   `text` is the port's current string (unchanged), `confidence`
   `hypothesis`, `evidence` `port: <file>:<line> (no quoted title)`. Add one
   line for the table to `$KB/README.md` where it lists tables.
2. Extend `data/embed_data.py` to generate `data/generated/ui_titles.hpp`
   the same way as `ui_routes.hpp` (section 3.3: banner line, one
   `constexpr std::array<UiTitle, N> kUiTitles` in file order with fields
   `screen, line, text` as `std::string_view`/integer, confidence and
   evidence in a trailing comment) and a `ui-titles` row in
   `manifest.tsv` (SHA-256, row count).
3. Change `gameplayTitle` and `makeScreenView` to look their strings up in
   `kUiTitles` by screen key; no string literal stays in either function.
   A missing key is a check failure, not an empty title.
4. Titles that change (a note quotes a different string): list each in the
   report. An expected value (text-page hash, checkpoint) may change only
   because of these; one line of reason each.

**Checks:** `run-checks.sh cmake-build-debug` (all) prints `0 failed`;
`grep -nE 'title = "[^"]+"|rows = \{"' $PORT/ui/*.cpp` and `grep -nE
'return "' $PORT/ui/GameplayMenus.cpp` print nothing; the embed generator
run twice changes no tracked file; `decoded/eos/kb/check-disks.sh` passes;
report the row count of `ui-titles.tsv` and how many rows are `inferred`
and `hypothesis`.

**Commit:** `$KB/ui-titles.tsv`, `$KB/README.md`, `data/embed_data.py`,
`data/generated/ui_titles.hpp`, `data/generated/manifest.tsv`, the `ui/`
files changed, CMake if changed, the check files whose expected values
changed; `eos: screen titles from the KB (review T24)`.

## 5. Exit criteria

* `$REV` has seven findings files, `coverage.md` and an index; every row has
  file:line or a command as evidence.
* Debug and Release `run-checks.sh` pass, including the four formerly unbuilt
  checks; no `assert(` remains in `$PORT`.
* `eos-modern-run --headless --frames=2000` shows at least 3 distinct frame
  hashes, the same on two runs.
* Production rules draw only through `model::Rng::step`; no other RNG
  algorithm under `$PORT/game` or `$PORT/model`.
* `grep` finds no `apple2tc/` or `a2/` include in `ui/`, `app/`, `ports/`,
  `game/`, `model/`, `state/`; `A2HostState` owns no `Controller` or
  `Application`.
* `eos-modern` and the playthrough check use the same `Application`; no
  `StartupPresenter` remains; no route literal, screen title or startup
  text literal in `ui/` (D12).
* Every RF-01..RF-08 row is `fixed` or has a reason; every settlement step
  reports its status.
* `tests/run-tests.sh` passes at each wave end.

## 6. Not in this phase

* **Closing P10.** It needs a human at a real keyboard (T8 of P10 could not
  focus the window) and input screens for action operands (amount, row,
  column, partner) that do not exist. T21 writes the manual list; the screens
  are a P10 follow-up task.
* **The 228-step opening animation.** The README now documents a static
  picture. Decoding the `ttl` steps is a data task (P10 T1 kind), not review.
* **Implementing settlement rules and a real computer player.** RF-05 asks for
  rule work against P7 notes; T16 only makes the status explicit.
* **Running the checks from `tests/run-tests.sh` or ctest.** That edits
  `tests/` (rule 2); propose it as a separate general task if wanted.
* **Native host.** Section 3.2 makes it possible; building one is later work.
* **Pixel-faithful Apple II menus.** T15 draws readable text menus, not the
  original fonts and icons.

## 7. Decisions for the user (asked after T8)

D2-D7 accepted as written by the user on 2026-12-20 (Q3).

* **D1.** (Done 2026-12-20: the user committed the 15 files as fdfb08f.) Commit or stash the 15 uncommitted files before wave 1 (T0 stops on
  a dirty tree). Suggested commit message: `eos: hi-res EA splash and timed
  startup holds`.
* **D2.** The presenter port takes a `ScreenView` (P10 3.5) instead of the
  P9 typed draw commands (`Clear`, `Rect`, `Text`, ...), which were never
  built; `SceneCommand` and friends are deleted if no check needs them.
* **D3.** RNG: the port seed becomes "number of idle key-poll draws from the
  constant initial state" (T9). Old saves keep loading (same bytes), but every
  new-game checkpoint changes.
* **D4.** `StartupPresenter` (with its lo-res splash, now known to be loader
  data, and its 228-step counter) is deleted in favour of `Application`.
* **D5.** RF-03 drops source copies from saves and bumps the save major
  version to 2: old saves are rejected.
* **D6.** Route labels come from a generated copy of `kb/ui-routes.tsv`
  (T12/T13) instead of hand tables in C++.
* **D7.** T15 draws plain text menus; the Apple II menu art stays a later task.
* **D8.** (User, 2026-12-20, after wave 4.) `kb/ui-routes.tsv` gets a
  `label` column; T15 fills it from KB notes, generates it into
  `ui_routes.hpp` and removes the caption literals from `ui/`; T21 checks
  that none remain.
* **D10.** (User, 2026-12-20, after wave 5, Q1 option a.) The 10 menus T15
  left with typed captions get rows in `kb/ui-routes.tsv`, labelled from the
  notes that quote them, by a new task T23 beside T19; T21 expects zero
  menu-item caption literals in `ui/`.
* **D11.** (User, 2026-12-20, after wave 6, Q2 option a.) T23 labels the
  menus the notes quote from the notes; the 6 port-invented menus (Station
  Grid, Commerce, World fallback, Trade Result, Settlement, Mission End) get
  rows with the port's current caption, `confidence` `hypothesis`, evidence
  `port: GameplayMenus.cpp:<line> (no original menu)`. News keeps the port's
  destination (Players); its row notes that the KB guesses Tools, to revisit
  in playtesting.
* **D12.** (User, 2026-12-20, after wave 6.) The screen titles in
  `ui/GameplayMenus.cpp` and the startup text in `ui/Application.cpp` move to
  a new `kb/ui-titles.tsv`, generated like the route labels, by a new task
  T24 after T23 and before T21; same labelling rule as D11. T21 counts any
  remaining screen-title literal in `ui/` as a finding, expected zero.
* **D13.** (User, 2026-12-20, after wave 10, Q3 a.) `Selection`, `SlotId`,
  `CellId` move into `ports/Input.hpp`; `PointerEvent.selection` stays.
* **D14.** (User, 2026-12-20, after wave 10, Q4 a.) The 4 uniquely covered
  cases of `eos-scene-check` move unchanged into `eos-host-check` (`host`);
  the rest of `eos-scene-check` is deleted.
* **D9.** (User, 2026-12-20, after wave 4.) The leftover Scene types
  (`SceneCommand`, `SceneState`, `SelectionInput`, `ports::Scene`) are
  removed by a new task, T22, in its own final wave after every other task;
  T15-T21 must not remove them.

## Run state (coordinator)

Updated 2026-12-20, after wave 10: T22 stopped (Q3, Q4).

Memory rules (from the user, mandatory, every resume): every build, check,
emulator run inside `systemd-run --user --scope -q -p MemoryMax=<N>G -p
MemorySwapMax=0`; at most 32 GB in all: 3 subagents at 10G each, 2 at 14G, 1
at 28G; the per-wave suite runs alone at 28G; `ninja -j8` always; at most 3
subagents at once; `free -g` before each wave (available >= 36 GB, else find
what holds it). Rule 13 in section 2 carries this into every prompt; each
task's facts file names its cap.

Waves: 1 (T0-T7), 2 (T8, T11), 3 (T9, T10, T12, T14) at d171967, 4 (T13,
T16, T17) at 54c226e, 5 (T15, T18) at cf047eb, 6 (T19) at aa9a167, 7 (T23,
T20) at 8d79769, 8 (T24) at ca6708e, 9 (T21) at the commit `docs: P9-P10 review closed
(T21)` (`$WORK/wave9-suite.log`): suite Success!; run-checks 14/14 Debug and
Release.
Remaining: 10 T22 (D9), stopped at steps 2 and 4, no files changed.
Next: Q3, Q4 answered (a, a; D13, D14); relaunch T22 in ../p9p10-r-wt/t22 (clean; reset it to the
working-branch tip first), 28G alone.

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | merged | 4292687 | run-checks.sh; 14 names now |
| T1-T8, T11 | merged | 3be9425..0d2a133 | findings in $REV (384 rows); COV-04, COV-08, COV-15, COV-16 out of phase (T21 list) |
| T9 | merged | 984c293 | seedRandom = seed%65536 draws from 19 82 37 64 19 |
| T10 | merged | 74ed5b4 | Session in app/; eos-port-core lib |
| T12 | merged | 9baea35 | ui_routes.hpp 274 rows |
| T13 | merged | c856da7 | Application owns startup+gameplay (ui/GameplayMenus.*); Scene types left for T22; stale comment in ports/Clock.hpp (StartupPresenter::runOpening) |
| T14 | merged | d171967 | GameConstants.hpp; 88 literals `unexplained: GAM-24` |
| T16 | merged | f05f123 | SettlementReport: 1 implemented, 4 placeholder, 9 blocked |
| T17 | merged | 54c226e | name_text on 6 record structs; mission text bytes left (mixed) |
| T15 | merged, partial (finished by T23) | bb87c4e | label column; text-page hashes boot/title/display-question/Players-Main regenerated |
| T18 | merged | cf047eb | named accessors; PlanetId enum class (9); vectors/save-before-t18.bin 39248 bytes (v1) |
| T19 | merged | 5e7854d, aa9a167 | save v2.0; v1 rejected; blob 38853 B v1 -> 2996 B v2; `$REV/state-ownership.md`; accessor_round_trip_check |
| T23 | merged | 3b6d1c4 | ui-routes.tsv 274 -> 299 (25 rows: 11 inferred from notes, 14 `hypothesis` port rows `route-port-<scene>-<n>`); new commands `restart`, `title`; exit rows use `submenu` not `back` (Esc stays rejected there, as before); captions changed: Exit Profile/StnSum/IncSum, Leave ModSum, Exit Lib, Exit News; no expected value changed; namedItems/library() removed |
| T20 | merged, partial | 8d79769 | 21 of 33 rf-08 rows moved (8 new .cpp incl. ports/Input.cpp holding SelectionInput::accept, which T22 deletes); not moved: Scene.hpp 3 (D9), model/Megacredits.hpp 8 (constexpr: moving changes the signature; T21 `wontfix: constexpr` needs the user, else `open`), Settlement row INV at old line 163 (no matching body now); not in inventory: SettlementReport::count, statusOf (constexpr), Construction.hpp:88 find_module_role; repo .clang-format does not match the code (T20 reverted a clang-format pass) |
| T24 | merged | 1e92b05, ca6708e | kb/ui-titles.tsv 59 rows -> 61 (TV question split into 4 quoted rows): 21 inferred, 40 hypothesis; ui_titles.hpp; uiTitleLines() throws std::logic_error on a missing key; no expected value changed (visual_state_check builds its own display-question view, so it does not see makeScreenView text rows); 'inferred' rows include exact matches of menu-bar/button captions (e.g. Commerce, Module), not only screen titles; coordinator sent it back once: TV question text from scenes-start.md:40 |
| T21 | merged | (review closed) | 384 rows: fixed 178, open 206 (GAM-24 133, T22 13, constexpr 8, recheck 1, out of phase 4, note-only 37); critical 1 open (CHK-11, T22); still open after merged tasks: BND-02 (EosEngine.cpp:47-55 A2HostState::instance()), CNF-11, COV-05, COV-11, CHK-24; checks/eos_scene_check.cpp:14 includes apple2tc (T22 deletes it if covered); fixed rows set by fix_task mapping plus overrides (script $WORK/T21/set_status.py) |
| T22 | stopped: Q3, Q4 | - | no files changed; rows open:T22: BND-10 BND-20 CHK-11 CNF-01 CNF-02 CNF-18 HST-15 HST-17 HST-22 INV-190..192 INV-213 |

Worktrees and scratch: ../p9p10-r-wt/t22 (clean) kept for the relaunch. `$WORK/facts/`, `$WORK/prompts/`,
`$WORK/baseline.txt`, `$WORK/T20-before/`.

### Q3: T22 step 2: production code reads `PointerEvent.selection`
What happened: T22 listed every use of the Scene types and stopped before
editing. `ui/Application.cpp:540` does `active_item_ =
value.selection.cell;`; `checks/playthrough_check.cpp:244` and
`checks/gameplay_scene_check.cpp:41` send `PointerEvent{{0, item}}`.
`Selection` (`SlotId slot`, `CellId cell`) and the `SlotId`/`CellId` aliases
are defined in `ports/Scene.hpp`, which T22 deletes. Step 2 says stop if
production code reads the field.
Evidence: `grep -n 'selection' decoded/eos/port/ui/Application.cpp
decoded/eos/port/ports/Input.hpp`.
Options:
a) Move `Selection`, `SlotId`, `CellId` into `ports/Input.hpp`; keep
   `PointerEvent.selection`; delete the rest of `Scene.hpp`. No behaviour or
   check change.
b) Change `PointerEvent` to carry only a cell index (`std::size_t item`);
   edit `Application.cpp:540` and the two checks. Drops the unused slot.
Recommendation: a) — smallest change, keeps the pointer port able to name a
slot later (the KB rows carry slot ids); b) is fine if the slot is never
wanted.
Answer: (a) (user, 2026-12-20). Folded in as D13, T22 step 2.

### Q4: T22 step 4: `eos-scene-check` asserts 4 things no other check does
What happened: of the 8 cases in `checks/eos_scene_check.cpp`,
`checkSceneCases` (:66, CHK-11 tautology), `checkTimingParity` (:153),
`checkInputParity` (:235) only exercise `SceneState`; `checkAudioParity`
(:253) compares `RecordingAudio` with `NoAudio` (weak). Not covered
elsewhere:
1. `checkIdleRun` (:182): boot HGR hashes 0x3b2d9358aa8fe0a3 (EA splash),
   0x847c6931b14d2cb0 (opening), boot->opening timing (3000 ms, 16000 ms),
   vidmode switches, pixel counts, 'G' during boot leaves the checkpoint
   unchanged (`startup` only counts >= 3 distinct hashes).
2. `checkHostInputReplay` (:297): two cold starts through `A2HostState`
   give identical summary and screen.
3. `checkSaveLoadRestart` (:318): engine C ABI `engine_save_state`,
   `engine_load_state(blob, 3)` rejects a truncated blob without change;
   after restart Old Game shows 2 items and `load()` restores.
4. `checkFileSaveVersion` (:361): `FileSaveStorage` rejects a bad version
   byte at offset 4, output unchanged. No other check uses
   `FileSaveStorage` or `engine_load_state`.
The check also includes an apple2tc header (:14, T21 finding).
Evidence: T22 report (this entry); `grep -n '^void check'
decoded/eos/port/checks/eos_scene_check.cpp`.
Options:
a) Keep the 4 cases: T22 moves them (unchanged assertions) into a renamed
   check without Scene types (e.g. `eos-host-check`, run-checks name
   `host`), deletes the 4 Scene-only cases and `Scene.hpp`. Needs step 4
   changed to allow moving existing cases (not writing new ones).
b) Accept dropping them: delete the whole check as planned; items 1-4 lose
   coverage (boot hashes and timing, replay determinism, C ABI load
   rejection, file save version).
c) Keep `eos-scene-check` minus the Scene-only cases (same name); remove only
   the Scene types.
Recommendation: a) — these are the only assertions on the C ABI, file save
format and exact boot frames; moving them costs one sonnet run and no new
logic. c) is the same with less churn but keeps a misleading name.
Answer: (a) (user, 2026-12-20). Folded in as D14, T22 step 4 (check `eos-host-check`, name `host`).
