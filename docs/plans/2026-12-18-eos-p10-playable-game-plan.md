# P10: playable end-to-end game

Status (2026-12-18): open.

This expands P10 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md). It turns the
P9 model and rule services into an application a person can start, configure,
play, save and finish.

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent section 2, its own task section and the
files named by that task, and nothing else.

## 0. What the previous phases found that shapes this one

* P9 exists in the checkout but has no *Results* section in its plan. The P9
  commits through `a545bee` add embedded data, the model, finance,
  construction, setup/turn flow, the a2host adapter and focused checks. A cheap
  probe run of `build/.../eos-modern-run --headless --frames=1` exits 0.
* The P9 engine is not playable yet. `A2HostState::reset()` shows only a centred
  `EARTH ORBIT STATIONS` title; `A2HostRenderer` draws no screens besides that
  text; input is translated but not connected to game commands
  (`decoded/eos/port/a2/A2Host*.cpp`, `ports/Input.hpp`).
* The P9 `Game` reaches title, mission and player phases, but `acceptAction()`
  is a no-op, settlement copies only the quarter, old-game load is rejected,
  and the rule/state classes are not connected
  (`decoded/eos/port/game/Game.hpp`, `Setup.cpp`, `Turn.cpp`).
* The boot, title and selection sequence is measured. The lo-res boot picture
  is visible around frames 392-630; the hi-res title loads at frames 305-827;
  the title animation has 228 `ttl` steps around frames 916-1845; text mode
  and the television question follow around frames 1900-2030
  (`kb/notes/presentation.md` sections 3-4; `kb/notes/data.md` section 4.6).
* The first selectable screen is `(C) COLOR / (B) B & W`, followed by Start A..
  (New/Old Game), seven missions, the loading/profile screens, four player
  records and Player Type? (New Player/Computer)
  (`kb/notes/scenes-start.md` sections 0-1 and screens 3A/3B).
* The fixed assets are already embedded: `eos-logo-lores`, `title-hires`,
  `plain-ui-fonts-menus`, icons, raster data and strings
  (`decoded/eos/port/data/generated/assets.hpp`,
  `data/generated/manifest.tsv`). Runtime disk access is not needed.
* `screens.tsv`, `keys.tsv` and `scenes-start.md` provide the observed route
  graph and selection geometry. The eight P9 flow files cover the main rule
  actions, but headless green is not a playability result
  (`docs/decompiling/playbook.md`, playable-build check).

## 1. Tasks at a glance

| Task | What | Complexity | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Freeze the playable flow and route acceptance gate | low | - | 1 |
| T1 | Decode and package startup graphics, text, timing and sound | medium | T0 | 2 |
| T2 | Add the application scene state machine and deterministic view model | medium | T0 | 2 |
| T3 | Connect setup, actions, settlement and scoring to `GameState` | high | T0 | 2 |
| T4 | Render and run EA splash, opening animation and setup screens | medium | T1, T2, T3 | 3 |
| T5 | Render and connect the in-game menu and action screens | medium | T2, T3 | 3 |
| T6 | Connect host keyboard, clock, audio, save/load and restart | medium | T2, T3 | 3 |
| T7 | Integrate all routes, build the checks and run an automated playthrough | low | T1-T6 | 4 |
| T8 | Launch, play, document caveats and close P10 | low | T7 | 5 |

Waves run in parallel, one worktree per task. The coordinator merges each wave,
resolves conflicts and runs the P10 build plus one repository test run at the
end of every wave.

T0 and T7-T8 have fixed inputs and complete checks, so they are low. T1 needs
judgement when mapping original Apple II art/timing to semantic assets. T2,
T4-T6 need design judgement inside the existing P9 port boundary. T3 is high:
the P9 rule objects are not represented in `GameState` one-for-one, and the
choice of that bridge changes every later gameplay screen and save format.

## 2. Rules (given to every subagent)

1. Work only in the assigned worktree. Stage only the files named by your task.
   Never use `git add -A`, `git add .` or `git commit -a`. Run
   `git status --short` before committing.
2. Put EOS-only facts and code below `decoded/eos/`. Put no EOS address, rule,
   disk name, screen fact or fixture in `tools/`, `tests/`, `lib/` or `include/`.
   Screen strings, geometry and asset meanings must come from `$KB` or generated
   files, not unexplained literals in adapter code.
3. Keep P9's C++17 architecture. Do not translate generated C or add a 6502,
   emulated-register, disk, overlay or Apple II address dependency to the model,
   rules or application state.
4. Python is Python 3.10 standard-library only. Output is deterministic and
   sorted as specified. A generator is idempotent: a second run changes no
   tracked file.
5. Every hand-made TSV row has `confidence` and reproducible `evidence`.
   `observed` means a recording/probe/run, `inferred` means read code or data,
   and `hypothesis` is permitted only as a blocked gap reported to the
   coordinator.
6. Read only the files in your **Reads:** line and only the named sections.
   Never read a plan file. Use `--help` rather than a tool's source unless your
   task changes that tool. Facts needed from other files are copied into the
   task section.
7. If evidence conflicts, a route is not in `screens.tsv`/`keys.tsv`, a test
   command differs, or implementation needs a general `lib/`/`include/` change,
   stop and report. Do not fill the gap from generated C, the manual or a guess.
8. Run only the target or script named by your task, then `git diff --check`.
   The coordinator runs one `ninja -C $DBG` and one `tests/run-tests.sh $DBG` at
   the end of each wave; no worker runs the whole suite.
9. Paths: `$ROOT=/home/ubuntu/eos/apple2tc`; `$PORT=$ROOT/decoded/eos/port`;
   `$KB=$ROOT/decoded/eos/kb`; `$WORK=/home/ubuntu/eos/p10-work`;
   `$A2=$ROOT/cmake-build-release/tools/a2run/a2run`;
   `$IMG=d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`;
   `$DBG=$ROOT/cmake-build-debug`; `$REL=$ROOT/cmake-build-release`;
   `$BUILD=$ROOT/build`. The original disks are read-only.
10. Host buffers, input events, video mode and audio remain in the A2 adapter.
    Application/rule code uses semantic commands and view data. Visible UI time
    may use `Clock`; model state never advances because a wait or animation ran.
11. A playability claim requires a launched `eos-modern` and a scripted,
    interactive route through all startup choices into a changed quarter and
    save. Headless checks alone are not proof. Record the launch result and the
    exact input sequence in the task report.
12. Report changed files, the named check result, route/state counts, evidence
    used, the commit hash and any blocked gap. Keep it short.

## 3. Formats

### 3.1 `kb/notes/playability.md` (hand-written)

T0 owns this file. It has exactly these sections:

1. `Supported session`: startup, new-game setup, one human turn, next quarter,
   save/restart and mission end.
2. `Route coverage`: counts for `screens.tsv`, selectable `keys.tsv` rows and
   each implemented/blocked row.
3. `Gaps`: one bullet per blocked route with id, confidence and evidence.
4. `Manual route`: the shortest launch-to-game input sequence.

Every count must come from a checked command or C++ test, and every gap has
confidence and evidence. Do not put implementation code or plan text in it.

### 3.2 `kb/ui-routes.tsv` (hand-written, T0)

```
route	screen	slot	cell	input	from_scene	to_scene	command	confidence	evidence
```

* `route` is stable ASCII `route-<screen>-<slot>-<cell>`. `input` is a move,
  `return`, an original key or `automatic`. `command` is a semantic command,
  `submenu`, `back` or `blocked:<id>`.
* Sort by numeric screen, numeric slot, numeric cell, then `route`.
* A row exists for every startup and in-game selectable `keys.tsv` cell.
  Unknown rows are blocked, not omitted. T0 keeps all hand rows.

### 3.3 generated `data/generated/startup_assets.hpp`

T1 adds the file. It is generated and begins with
`// generated by embed_data.py; do not edit`. It contains `constexpr` aggregate
records for `eos-logo-lores`, `title-hires`, `plain-ui-fonts-menus` and the
measured startup sound data:

```
name	mode	width	height	bytes	source_coordinates	source_sha256	confidence	evidence
```

`mode` is `lores`, `hires`, `font`, `text` or `sound`. Byte data is source
order; mode conversion happens at render time. `startup_assets.hpp` must be
idempotent and `manifest.tsv` gains one row per generated startup asset.

### 3.4 `checks/playthrough.tsv` (hand-written, T0 format; T7 owns rows)

```
case	step	input	expected_screen	expected_phase	state_change
```

* `input` is a semantic event: `C`, `B`, `NEW`, `MISSION:n`, `PLAYER:n:human`,
  `PLAYER:n:computer`, `NEXT`, `SAVE`, `RESTART`, `ACTION:<name>` or an original
  key from `ui-routes.tsv`.
* `expected_phase` is the exact `game::Phase` name or `-`.
* `state_change` is `none`, `phase`, `setup`, `money`, `station`, `probe`,
  `quarter`, `save`, `restart` or `mission-end`.
* Sort by case, then numeric step. T7 owns all rows; C++ owns interpretation.
  Every row with a state claim comes from a rule check or a recorded P9 flow.

### 3.5 C++ scene and application view formats

Existing `SceneCommand`, `SceneState` and `Scene` are extended, not replaced.
Application-only data lives in new host-independent structs under
`$PORT/ui/`: `ScreenId`, `MenuItem`, `ScreenView`, `StartupStage`,
`PlayabilityEvent` and `RejectedCommand`.

`ScreenView` contains: `ScreenId`, display mode, title, text rows, selectable
items, active item and optional game-state summary. It contains no RAM address,
frame counter, disk value, a2io type or raw bytecode op. The presenter turns a
stable view into pixels or text. `RejectedCommand` contains a stable enum and
plain message; no exception escapes to the host.

## 4. Tasks

### T0 (low): freeze the playable route and acceptance gate

**Reads:** `$KB/screens.tsv` all rows; `$KB/keys.tsv` all rows;
`notes/scenes-start.md` sections 0-1 and the 3A/3B/31 rows;
`notes/presentation.md` sections 3-4; `$PORT/ports/Scene.hpp`;
`$PORT/game/Game.hpp`; `$PORT/checks/CMakeLists.txt` target list.

1. Count `screens.tsv` rows and selectable `keys.tsv` rows. Add
   `ui-routes.tsv` for every startup and in-game selectable cell. A
   `hypothesis` action is `blocked:<id>` and listed in `playability.md`.
2. Define the supported session from EA splash through display selection,
   opening animation, title, mission choice, four-player setup, first player
   turn, one rule action, Next Quarter, save/restart and mission end.
3. Mark each route's semantic command. Copy the command name and evidence from
   `keys.tsv`; do not invent a new game action.
4. Add the header and one smoke row to `checks/playthrough.tsv`. T7 will own all
   later rows.
5. Run `$BUILD/decoded/eos/port/checks/eos-flow-check
   decoded/eos/port/checks/flows`, then `eos-scene-check`. If either does not
   pass, commit only the inventory and stop.

**Checks:**
1. `ui-routes.tsv` has no duplicate `route`, and every keys row has one route.
2. Every route has `confidence` and reproducible `evidence`.
3. `playability.md` reports the exact counts and the list of blocked rows.
4. Both named existing checks pass.

**Commit:** `$KB/ui-routes.tsv`, `$KB/notes/playability.md`,
`$PORT/checks/playthrough.tsv`; message first line
`eos: freeze playable route contract (P10 T0)`.

### T1 (medium): package startup art, text, timing and sound

**Reads:** `$PORT/data/embed_data.py` asset selection and generation sections;
`$PORT/data/generated/assets.hpp` asset declarations only;
`manifest.tsv`; `notes/presentation.md` sections 3-4;
`notes/data.md` section 4.6; `notes/boot.md` section 1;
`notes/scenes-start.md` sections 0-1.

*Added after review (2026-12-18): before packaging an asset, extract its
  coordinates from `loads.tsv`/`sectors.tsv`/`labels.tsv` rather than infer
  them from the generated aggregate. `labels.tsv:sound_data_5c00` is currently
  only a hypothesis, so it is not evidence for the startup sound. If no TSV
  maps the observed television tune to disk bytes, stop after the non-sound
  assets and add a collection probe: hook `$46FE` (`tune`), record both note
  pointers and every byte they read, correlate each RAM address with
  `loads.tsv` for `d1`, and require the resulting track/sector/offset range to
  match a `sectors.tsv`/`labels.tsv` row in a C and a B recording. The probe
  must also record the rendered full-page dimensions: hi-res `280x192` for
  the two 8192-byte title pages, and lo-res `154xN` only for the observed logo
  region (`22` bytes per row) where `N` is measured from the non-dither logo
  row range. Do not assign dimensions to the mixed UI/font or sound payloads
  until the collected row range identifies a single format.*

1. Add a generated startup-asset group for the lo-res EA/EOS boot picture,
   hi-res title, UI font/text and measured startup sound data. Reuse existing
   embedded bytes; do not re-read `.dsk` files at runtime.
2. Record measured mode, dimensions, source coordinates, hashes and animation
   endpoints in comments and `manifest.tsv`. Preserve the original
   `eos-logo-lores` and `title-hires` provenance.
3. Add `$PORT/data/StartupAssets.hpp` conversion helpers for decoded immutable
   pixel/row views. The asset choice is generated data, not adapter code.
4. Derive the startup timeline as data: boot hold, title animation, blank text,
   display question and transition allowance. Use the measured frame facts
   from the task; the final wall-clock scale is T4's clock value.
5. Run the embedder twice, check `git diff`, then `eos-data-check`. If a source
   lacks observed/inferred evidence, commit the other assets and stop.

**Checks:**
1. Runtime build references no disk path and no generator.
2. Generated startup hashes match source hashes; second generation changes no
   file.
3. `startup_assets.hpp` contains no guessed coordinate or meaning.
4. `eos-data-check` passes and reports every startup asset.

**Commit:** `embed_data.py`, generated files and
`$PORT/data/StartupAssets.hpp`; message first line
`eos: package startup presentation assets (P10 T1)`.

### T2 (medium): application scene state machine and view model

**Reads:** `$KB/ui-routes.tsv`; `$PORT/game/Game.hpp`;
`Controller.hpp`; `ports/Scene.hpp`; `ports/Input.hpp`; `ports/Presenter.hpp`.

1. Add host-independent `ui/Application.hpp/.cpp`, `ViewModel.hpp` and
   semantic `UiCommand`/`UiEvent` types. The application owns startup stage,
   active screen, selection, display mode, pending name/type edits and
   rejection message. It does not own the rule state.
2. Give `Application` one presentation-only `tick(Clock)` and one
   `input(InputEvent)` returning typed game/UI commands.
3. Build `ScreenView` from `Game` plus the route table. Startup states are
   `Boot`, `Opening`, `DisplayMode`, `TitleMenu`, `MissionChoice`,
   `PlayerSetup`, then the P9 game phases.
4. Define automatic transitions for mission load/profile and settlement/news.
   Do not call sleeps. Timers are clock values and are excluded from save
   state.
5. Add `checks/app_flow_check.cpp` for every startup route. T7 registers it.
   Until then, build `eos-modern` and run existing `eos-flow-check`.

**Checks:**
1. The same event list produces the same `ScreenView` twice.
2. No model/rule include or Apple II type appears in `$PORT/ui/`.
3. Every observed startup route has a transition; blocked routes remain an
   explicit result, not an implicit no-op.
4. `eos-modern` builds and existing `eos-flow-check` passes.

**Commit:** `$PORT/ui/Application.*`, `$PORT/ui/ViewModel.hpp` and
`checks/app_flow_check.cpp`; message first line
`eos: add playable application state machine (P10 T2)`.

### T3 (high): connect playable rules to canonical game state

Why high: P9 has separate canonical `state::GameState` and rule-local state
(finance accounts, construction stations, probes and settlement players).
Choosing which state is authoritative affects actions, save compatibility and
every gameplay view. Stop if the bridge needs a new unknown P7 field meaning.

*Added after review (2026-12-18): the coordinator approved this canonical
  finance mapping: `Player.cash` is original current cash at `$F012`;
  `Player.last_quarter_cash` is the previous-quarter snapshot at `$F016`
  (rename the existing `value_18` field); `Player.savings` is `$F01A`; and
  `Player.loans` is `$F01E`. Shrink the old opaque padding accordingly.
  `BankAccount` is a transient adapter at each finance/settlement command
  boundary. `GameState::accounts` remains reserved and unused for these player
  records. This removes the duplicate mutable finance truth.*

*Added after review (2026-12-18): the 20 `Player.flags_opaque` bytes map to
  `F1B8 + module` research goals (`1` Enhancements, `2` Breakthroughs).
  Authoritative station records use header metadata `+0x0A` class, `+0x0D`
  owner, `+0x0F` planet and `+0x10` location; the 144 module cells are
  `Station.metadata[0x20..0xAF]` and the 144 state/rotation/use-state cells are
  `Station.metadata[0xB0..0x13F]`. `GameState::stations` is authoritative.
  Do not create synthetic `GameState::accounts` records. The module/anchor
  view is derived from those canonical cell arrays: module byte `$64` means
  empty; another byte is a module id, and contiguous footprint cells share that
  id; state low nibble is rotation and high nibble is use state (`0`
  Research, `1` Commerce, `2` Inactive). The canonical `Station.modules`
  vector is a cache-free summary only when needed for serialization checks,
  never a second construction truth. `GameState::probes` maps `owner` plus
  `opaque[0..2]` = quarters-to-arrival, world, body. Shuttle missions use
  `GameState::vehicles`: `owner` is the mission owner, and
  `opaque[0..2]` are shuttle type, flight number and launch quarter,
  `opaque[4..11]` are eight cargo/module slots, with `$64` free and `$28`
  continuation. T3 records only these documented fields; undocumented station
  role fields stay derived from `ModuleDefinition` evidence.*

**Reads:** `$PORT/state/State.hpp`, `State.cpp`;
`game/Game.hpp`, `Setup.cpp`, `Turn.cpp`, `Controller.cpp`;
`game/finance/Finance.hpp`, `construction/Construction.hpp`,
`activities/Activities.hpp`, `settlement/Settlement.hpp`,
`opponents/Opponents.hpp`, `scoring/Scoring.hpp`;
`data/generated/records.hpp` record types only; `$KB/notes/setup.md`
sections 1-3; `notes/turn.md` summary and quarter sections;
`notes/construction.md` sections 3-4; `notes/activities.md` sections 3-4.

*Added after review (2026-12-18): the construction sections authorize the
  role derivation needed by the bridge (`2-6,38` support, `9-26`
  commerce/research, with Command/Logistics identified by the module plan
  evidence in that section); the activities section authorizes shuttle capacity
  as the high byte of the 16-bit vehicle-definition value (`+0x0E`), i.e. 2 or
  4 cargo slots. The bridge must derive plans from these documented module
  indices and definitions, not add opaque role fields to canonical state.*

1. Extend `Game` with a versioned playable-state mapping that makes
   `state::GameState` authoritative. Convert rule-local values to/from it only
   at command boundaries; do not keep an unsaved second truth.
2. Initialize the selected mission and all four player names/types/colours.
   Create initial accounts, stations/progress records required by the observed
   first-quarter screens. Reject incomplete setup without partial state.
3. Replace `acceptAction()`'s success-only return. Dispatch bank, placement,
   module use, gifts/trades, probe, shuttle load, charges and research goals to
   their services. Commit only on success; rejected actions leave the checkpoint
   byte-identical.
4. Map settlement into the whole `GameState`, advance one quarter and preserve
   RNG state. Run computer turns only through the opponent service. Use the
   scoring service for mission end and winner output.
5. Save setup metadata with the canonical state. `restore()` restores phase,
   mission and player types coherently; old-game load uses this path.
6. Add `checks/playable_rules_check.cpp` with accepted/rejected cases and a
   quarter; T7 registers it. If a field lacks a documented mapping, stop after
   the preceding atomic changes and report it.

**Checks:**
1. Rejected command: canonical save blob is unchanged.
2. Accepted command: at least one specified state field changes.
3. Two identical playthroughs produce identical canonical blobs and RNG state.
4. New game, save, restart and one Next Quarter restore the same phase and
   view-relevant state.
5. Existing finance, construction, flow and model checks pass.

*Added after review (2026-12-18): the P9 flow fixtures predate T3's expanded
  semantic action operands. T3 may update `checks/eos_flow_check.cpp` and its
  flow fixtures to emit complete, state-changing commands. It must retain eight
  named semantic flows and assert acceptance through `Controller`; it must not
  restore the former no-op aggregate semantics. T3 may also amend
  `checks/CMakeLists.txt` only to link the now-referenced Finance and
  Construction service sources into `eos-flow-check`. This is a correction to
  the test contract, not a production compatibility path.*

**Commit:** `state/`, `game/` and `checks/playable_rules_check.cpp`; message
first line `eos: connect rules to playable game state (P10 T3)`.

### T4 (medium): splash, opening animation and setup screens

**Reads:** `$PORT/data/StartupAssets.hpp`;
`ui/Application.hpp` and `ViewModel.hpp`; `$KB/ui-routes.tsv` startup rows;
`notes/scenes-start.md` sections 0-1; `notes/presentation.md` section 3;
`ports/Audio.hpp`, `ports/Clock.hpp`, `ports/Presenter.hpp`.

1. Add `ui/StartupPresenter.hpp/.cpp`, owning the visible EA/EOS boot splash,
   title animation, text clear, display-mode question, Start A.. menu, mission
   list, loading/profile screens and four-player setup.
2. Show the embedded lo-res splash, then the 228-step semantic opening
   animation. A key may skip only after the current frame is presented.
3. Show the original main question with working `C`/`B` selection. The choice
   controls the adapter's colour/monochrome presentation only; it does not
   change game state.
4. Render New/Old Game, all seven missions and player slots with human/computer
   selection. Name entry and cancel use the same event model.
5. After the final player, initialize the selected mission through T3, show the
   mission profile, then enter Players/Main with no hidden disk prompt.
6. Add `checks/startup_scene_check.cpp`; T4 owns this file and T7 registers it.
   Build `eos-modern` and run existing `eos-scene-check`.

**Checks:**
1. The first rendered frame is the EA/EOS lo-res asset, not the old text title.
2. A fixed immediate clock reaches the same endpoint as the normal clock.
3. B and C both reach title without changing mission or player state.
4. All seven missions and all four player slots are selectable, including
   computer players.
5. Finishing setup produces the selected mission and valid canonical state.

**Commit:** `ui/StartupPresenter.*` and startup scene checks; message first
line `eos: present splash opening and setup flow (P10 T4)`.

### T5 (medium): in-game screen rendering and selectable actions

**Reads:** `$KB/ui-routes.tsv` in-game rows; `$KB/screens.tsv` observed rows;
`notes/scenes-start.md` 31, 3A and 3B; `notes/scenes-activities.md`;
`notes/scenes-construction.md`; `notes/scenes-check.md` sections for the main
menu and summaries; T3 public `Game` query/action headers.

1. Add `ui/GamePresenter.hpp/.cpp`. Render the Players/Main screen, player
   tools, stations/construction, commerce, research, probes, shuttle/mission
   screens, bank, trade, news, profiles, library and the three summary screens.
2. Every route with a row in `ui-routes.tsv` either opens another `ScreenView`
   or emits a T3 game command. A pointer/keyboard selection is never accepted
   and then discarded.
3. Display rejection and the unchanged summary. Successful actions redraw only
   from canonical `GameState`.
4. Implement selection/detail paging for list screens from generated data.
   Keep string extraction, item order and coordinates in view data; draw code
   performs layout only.
5. Connect Next Quarter to settlement/news and mission end. The end screen
   shows the scoring result and offers restart/title.
6. Add `checks/gameplay_scene_check.cpp` for the eight P9 flows and twelve P8
   routes; T7 registers it. T5 does not own host input or save storage.

**Checks:**
1. The main screen appears after setup without manual calls from a test.
2. All `ui-routes.tsv` in-game observed rows resolve to a screen or command.
3. Each P9 flow changes the expected canonical state field and can be seen on
   the next view.
4. Next Quarter changes the quarter, draws news or mission end, and returns to
   Players when the mission continues.
5. `eos-flow-check` and the existing scene semantics pass.

**Commit:** `ui/GamePresenter.*` and gameplay screen checks; message first line
`eos: connect and present gameplay screens (P10 T5)`.

### T6 (medium): host input, audio, save/load and restart

**Reads:** T2 `Application.hpp`; T3 `Controller` load/save headers;
`ports/Input.hpp`, `Audio.hpp`, `Clock.hpp`, `SaveStorage.hpp`;
`a2/A2Host.cpp`, `A2HostInput.cpp`, `A2HostAudio.cpp`, `A2HostInternal.hpp`;
`engine/EosEngine.cpp`; `include/apple2tc/a2host.h` keyboard/state API docs
only; `include/apple2tc/a2io.h` keyboard/video API docs only.

1. Make `run_emulated()` drain actual a2host keys into the application and
   application events into the controller. Keep the UI responsive when the
   budget is 0; idle time does not change rule state.
2. Route character, arrow, Return and Escape events through the semantic input
   port. Original keys C/B, I/J/K/M/G/Space/W and text entry work.
3. Implement a normal adapter clock for visible startup/menu holds and an
   immediate clock for tests. Audio sends the measured opening/selection tones;
   no-audio keeps the same state and route.
4. Implement `SaveStorage` for a single numbered save slot and a default save
   directory chosen by the host. File writes are atomic, version-checked and
   never use a `.dsk`. Old Game is visible only when a valid save loads.
5. Implement engine save/load through canonical controller save blobs so a2host
   state commands do not return "not supported".
6. Run `eos-scene-check` and a focused two-key launch. If a new general host
   callback is required, stop before changing
   `lib/`/`include/` and report the needed API.

**Checks:**
1. Replaying the same key list twice reaches the same scene/checkpoint.
2. Save, quit/reload and restart restore phase, screen and data exactly.
3. Invalid save is rejected with the application state unchanged.
4. No input, audio, frame or save type appears in the rule/model layer.
5. Idle `run_emulated(0x7fffffff)` does not advance game state.

**Commit:** adapter/engine files and save/input scene checks; message first
line `eos: connect playable host input audio and saves (P10 T6)`.

### T7 (low): integrate the automated end-to-end playthrough

**Reads:** T0-T6 changed files; `$PORT/CMakeLists.txt`;
`checks/CMakeLists.txt`; `checks/playthrough.tsv`; `decoded/eos/README.md`
Build and Run sections.

1. Wire startup presenter, gameplay presenter, application, rule bridge and
   host adapter into `eos-modern` and `eos-modern-run`. Keep one ordinary C++17
   object target and no `engine6502`.
2. Add `eos-playthrough-check` to `checks/CMakeLists.txt`. It consumes
   `checks/playthrough.tsv`, runs C and B startup cases, both human/computer
   player choices, at least two missions, every action in the eight flow files,
   one quarter, save/restart and mission end.
3. Add `eos-visual-state-check` for exact text/high-resolution buffer sentinel
   hashes at boot, title, display question and Players/Main. Generate expected
   hashes from the T1/T4/T5 code once, not by rerunning a mutable binary at
   assertion time.
4. Update the README Run section with launch, controls and save location. The
   legacy `eos` remains an oracle only.
5. Build all P10 targets and run all focused checks plus the gate. If any
   playthrough row is blocked, commit the integrated work and stop; do not
   weaken the row or convert it to a pass.

**Checks:**
1. `eos-modern` and `eos-modern-run` build without disk/image arguments.
2. `eos-playthrough-check` covers at least 2 display modes, 2 missions,
   4 players, 8 action kinds, 1 save/restart and 1 mission end.
3. Automated boot-to-main sequence has no inert selection and no no-op action.
4. P9 data/vector/model/rule/flow/scene checks and `gate.py` pass.
5. A second run creates the same checkpoint and visual sentinel hashes.

**Commit:** integration, check CMake, playthrough rows, README; message first
line `eos: integrate playable end-to-end game (P10 T7)`.

### T8 (low): launch, play and close the phase

**Reads:** `$KB/notes/playability.md`; `decoded/eos/README.md` Run/controls;
the T7 check output; the final `git diff --stat`.

1. Launch `$BUILD/decoded/eos/port/eos-modern` in a real GUI session. Watch the
   EA/EOS splash, opening animation and B/C screen. Complete one full new-game
   setup and a changed rule action with a real keyboard.
2. Save, exit, choose Old Game, and continue at least one quarter. Start a
   second visible session in the other display mode.
3. Record only measured results in `playability.md`: frames/surfaces seen,
   controls used, save path, changed state and any visual/input defect.
4. If a screen is visible but cannot be selected, an asset is wrong, or the
   first playable launch was never observed, mark P10 open and report. Do not
   close on the headless check alone.
5. Report the task commits and shortest successful route. The coordinator
   records the result in the plan; T8 does not read or edit a plan file.

**Checks:**
1. One real launch reaches the Players/Main screen after all required choices.
2. A real action changes canonical state and a real Next Quarter changes it
   again.
3. Save/Old Game returns to the same phase and game state.
4. Second display mode completes the same route.
5. Focused P10 checks and the current repository test command pass.

**Commit:** `playability.md` and README only if a measured correction is
needed; message first line
`eos: close playable game phase (P10 T8)`.

## 5. Exit criteria

* A cold GUI launch visibly shows the embedded EA/EOS boot splash, then the
  opening animation, then the B/C main display selection.
* B and C both continue to the same complete title/mission/player setup flow;
  they change presentation, not canonical game state.
* All seven missions are selectable. Four player slots accept human/computer
  choices and valid names; the chosen mission creates validated `GameState`.
* Every observed selectable route in `ui-routes.tsv` opens a screen or emits an
  implemented/rejected semantic command; no accepted selection is inert.
* At least one of every P9 action kind mutates canonical state through the
  corresponding service, and rejected actions are atomic.
* Next Quarter runs computer actions and settlement, displays news/summary and
  reaches Players/Main or mission end.
* Save, Old Game, restart and a2host engine save/load restore phase, mission,
  players, RNG and game state without disk images.
* A scripted and a manually launched route are both recorded. Headless success
  alone cannot satisfy P10.
* `eos-modern`/`eos-modern-run` build without `engine6502`; all P9/P10 focused
  checks, `gate.py`, generation idempotence and the repository test command
  pass.

## 6. Not in this phase

* Reversing or implementing an additional opaque rule not already supported by
  P7/P9 evidence. P10 stops and records it rather than guessing from the manual.
* Copy protection, RWTS, disk swapping, archive creation, mission-disk prompts
  or a loader. Fixed assets and records replace them.
* A faithful cycle/frame or byte-for-byte Apple II video reconstruction.
  P10 preserves measured content, route and visible timing, not emulator state.
* Replacing Sokol/a2host with a different UI framework or adding mouse hit
  testing. Keyboard/pointer semantics remain host-independent for later use.
* Full generalization of the presentation adapter into `lib/`. P10 is an EOS
  application on the P9 compatibility boundary.
* Claims that every historical rule edge case is complete. Playability is
  measured by the routes and end-to-end state transitions in section 5; blocked
  evidence is explicit and prevents an unsupported claim.
