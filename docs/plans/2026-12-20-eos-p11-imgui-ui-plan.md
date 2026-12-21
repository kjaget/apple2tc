# P11: the EOS port on Dear ImGui (off a2io, onto the UI.md layout, standalone)

Status (2026-12-20): revised with the user's answers to D1-D8 and Q1-Q12
(section 7), then with the user's review of the Commerce, Research, tech level
and Shuttles screens (D9-D12), then with the answers to Q13, Q14 and the new
Stations requirements (use scopes, station location, advanced stations and
Cargoliners: D13, D14, T22-T24), then with the answer to Q15 (D14: follow
the original now, revisit after T22). No question is open.

The port in `decoded/eos/port/` draws through an Apple II host: a 40x24 text
page, two hi-res pages, the keyboard latch and the speaker of `a2host`/`a2io`.
Its navigation is the original menu tree (`ui/Application`, 42
`GameplayScreen`s, 300 route rows), driven by I/J/K/M, Return and Escape.
This phase replaces that front end with a native Dear ImGui window laid out as
`decoded/eos/port/UI.md` describes, fed by a read-only query layer over the
game, and deletes the Apple II host.

**Goal: `decoded/eos/port/` becomes a standalone project.** The user will move
the subtree out of apple2tc. At the end of this phase it configures, builds and
passes its checks with `cmake -S decoded/eos/port`, needs nothing from
apple2tc's `lib/`, `include/`, `external/`, `tools/` or the KB, and the
apple2tc root only `add_subdirectory()`s it. Third-party code lives under
`decoded/eos/port/external/`.

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent section 2, its own task section and the
format sections its **Reads:** line names. No task reads `UI.md`: section 3.6
carries its content, already changed to match the game.

## 0. What the previous phases found that shapes this one

* **The host boundary is clean.** Only `a2/` and `engine/` include
  `apple2tc/` headers; `model/`, `state/`, `game/`, `ui/`, `app/` include none
  (`README.md`, layer rules; grep count 0 on 2026-12-20). So the a2io
  inventory (section 3.1) is 6 source files, 2 checks and the CMake lines.
* **What the port pulls from outside its subtree** (measured 2026-12-20,
  section 3.8): `apple2tc/` headers and the `a2host`/`a2io` libraries (a2
  host, 2 checks); the root `add_a2_program` function and the root's
  `CMAKE_CXX_STANDARD`; `../../../../include` in two CMake files; the KB
  tables `ui-routes.tsv`, `ui-titles.tsv` (read by `data/embed_data.py` and
  `checks/data_parity.cpp`); the disk images at the absolute path
  `/home/ubuntu/eos/EOS_Crack` (read by `embed_data.py`); the whole KB (read by
  `checks/gate.py`); `run-checks.sh` changes to the repository root. Nothing
  uses `support/` or `PANIC_ASSERT`. Generated data is checked in, so the build
  itself needs no KB or disk.
* **The game already takes commands and bytes.** `game::Controller::process`
  takes a `game::Command`; `LegalAction` covers place module, change use (one
  or all of a type on a station), bank, trade cash/module/technology, launch
  probe, load shuttle, set charge, set research goal (`game/Turn.cpp:225-393`).
  `Controller::save()` returns a byte blob and `load(blob)` takes one; only
  `ports/FileSaveStorage` touches files (`EOS_SAVE_DIR`, one slot). What is
  missing is a read side: many numbers the screens need are opaque record
  bytes (`model/RecordTypes.hpp`). There is no command to open a new station:
  setup creates one station per player (`game/Setup.cpp:32-46`).
* **The original can shift a station in its grid.** Goodies items "Station
  Up/Down/Left/Right" (`kb/ui-routes.tsv` `route-33-7-9..12`, commands
  `station-up` ...; shown only in one Goodies form, so well hidden) run op 6D
  `n` (0 up, 1 down, 2 left, 3 right): copy all 144 cells one step, only if
  the edge row or column that would be lost holds no module
  (`kb/notes/construction.md` section 4 R9, hypothesis id HC10). It moves the
  whole grid, so "connected structure" and "all modules of the station" are
  the same. The port has no shift (grep `shift|scroll` in `game/`: 0).
  Connection bits are checked against neighbours only when placing
  (`construction.md` routines `get_cell_connection_bits`,
  `check_module_joins_station`), so a translation keeps every relation. The
  user rules it free and a UI convenience: no cost, no turn, no rule effect.
* **Most settlement rules are not ported.** Only `kAccounts` (interest) is
  implemented; 4 steps only draw random numbers; 9 do nothing
  (`game/settlement/Settlement.hpp:72-93`, `kb/notes/port-gaps.md`). Use %,
  earnings, upkeep, research rolls, tech points and mission points never move.
  Screens show `--` for these; section 8 lists every one.
* **The UI.md mock-up is close to the original's data, not to its words**
  (`scenes-start.md`, `scenes-activities.md`, `activities.md`, `turn.md`):
  * UI.md's "16 commerce categories" and "16 tech areas" are both the 16
    activities (technology records: Energy ... Construction). The original
    Demand screen (51) has the same four buckets: "Up over 10%", "Up or Even",
    "Down", "Down over 10%" (`strings.tsv` d1 T0B S0E; `activities.md` R6).
  * Commerce and research work per module type: charge per type per player
    (`Player::charges_1/_2`), research goal per type (`flags_opaque`). The
    Commerce and Research lists start with 10 types and grow with the
    player's technology levels (D9): at the start ids 9 Solar
    Collector, 11 Chemical Lab, 12 Space Telescope, 13 Weather Center, 14
    Computer Lab, 15 Communications, 17 Resource Platform, 21 Pharmaceutic
    Lab, 22 ShuttlePort, 26 Building Platform. Measured 2026-12-20: these
    are exactly the types 9-28 whose module record has no technology need
    (`tech_index` FF; `data/generated/records.hpp` module records,
    `structs.tsv` module `tech_index`), so they are the types the original's
    module list (op 37, from module 9 on the charging and research screens)
    shows at the start of a game (`construction.md` R3; every player's level
    number `+$34` is 0 at start). The income rule covers m = 9..27
    (`turn.md` 4.3 step 8; use kind 2 for 9-26, `construction.md` section 3
    `$DA8A`), so other types join the list as levels rise (Q13 answered).
  * Advertising (op 68, `activities.md` R10, HA7-HA10): reached from the
    Activities menu of the commerce view only (not from the research view),
    offered only when the Ads flag `$1A` is on. Seven kinds; the game's
    strings are "Pamphlet, NwsPapr, Magazine, Radio, Televsn, Holovsn,
    Orbital" (`strings.tsv` d3 T11 S01 offset 9C, the list after "Type of
    Ad?"); prices 10.0 to 70.0 (100 x (k+1) tenths, table `$E010` in high
    RAM; drawn on screen 68, `scenes-start.md` section 68, observed). A
    purchase takes the price from cash and moves the technology record's
    per-player byte `+$38+p` (cap 200, others floor 0). The port has no
    advertising (grep `advert` in `game/`: 0).
  * Technology letters have no cap at D in the original's update: the
    settlement step `$EB64` adds `P / 100` to the letter at `+$30+p` and
    stores it with no compare (`EC24-EC2C`: `LDA $F430,X; ADC $90; STA
    $F430,X`; `view.py dis --image /home/ubuntu/eos/p6-work/work/I0144a082
    --from EB64 --to EC94`, read 2026-12-20; `turn.md` 4.3 step 10), and the trade gift copies the donor's level
    (`finance.md` 4.8-4.9). The level number (progress) is `+$34+p`
    (`services.md` 4.6; the port reads `pad_34`, `Turn.cpp:219`); `+$38+p`
    is the ad byte (named `level_number_opaque` in the port), not progress.
  * Shuttles depend on the mission only through the Shuttles flag `$16`:
    the Tools menu shows Shuttles only when `$16` is set (`scenes-start.md`
    section 31, keys); the flag's start value comes from the mission header
    `$401B` (bit 4 Shuttles, bit 1 Sponsors, bit 0 Ads; `setup.md` section
    3 row `401A`, section 4 R4), and Goodies can flip it at any time with no
    mission test (HS6). Measured in `records.hpp` `flags_1a`: Research `CC`
    (all off), Shuttle! `DF` (all on), the other five `EF` (Shuttles off,
    Sponsors and Ads on). D12.
  * Module use (op 47, `construction.md` R4): Research / Commerce / Inactive
    (support modules: Support / Inactive) for one module, and key G for every
    module of the type on the station; nothing spans stations. The port has
    both (`kChangeModuleUse`, `flag`). D13.
  * Station location (`construction.md` R1, R6-R8, section 6; HC20-HC35):
    a new station always opens in Low Earth orbit; advanced classes and
    delivery are code-read; where advanced stations go, class-change limits
    and the Cargoliner flight, arrival and refuelling are open. The port has
    class recomputation and a `deliver` service but no class choice,
    delivery command or Cargoliner. D14, T22-T24.
  * Probes: the original table is Probe / Dir / Planet / Orbit / ETA; "Dir" is
    the Director (owner). Launch costs 40.0.
  * Money is megacredits with one decimal (ticks of 0.1); the date is "It is
    now Spring 1996" (quarter 1).
  * The briefing letter ("MESSAGE FROM EOS CENTRAL.. I welcome you to the
    Federation ...") and the seven mission texts are in `kb/strings.tsv`
    (d3 T14 S01; d2 T03, T08, T0D, T12, T17, T1C, T21 S0C).
  * The game has, UI.md lacks: trading, shuttle flights and "ready on
    shuttles" stock, EOS News, station classes, saving.
  * UI.md has, the game lacks: Scrap Module, profit/power overlays, mission
    weights, inbound probes, "max 10 commerce types" (the 10 are only the
    starting list of D9).
* **Playtest (2026-12-20, `docs/plans/2026-12-20-eos-port-playtest.md`):**
  `eos-modern` cannot get from the Players menu into the turn screens; empty
  slots stay "New Player", humans become "Player N", computers "Apple N" by
  slot; the mission briefing and profile must be shown; "Make M-Disk" has no
  place in the port.
* **Setup needs all four slots configured** (`Game::completeSetup`,
  `game/Setup.cpp:167`); `PlayerKind` has no empty value, the record has
  (`model/PlayerType.hpp`, `kEmpty = 0`). UI.md's "Off" needs T5.
* **Libraries (checked 2026-12-20).** Latest releases: SDL `release-3.4.22`
  (2026-12-01), Dear ImGui `v1.93.1` (2026-11-26). ImGui ships
  `imgui_impl_sdl3` and `imgui_impl_opengl3` backends. ImGui runs without any
  backend (NewFrame/Render only), which the headless checks use. On this
  machine `libasound2-dev`, `libgl-dev`, `libxcursor-dev`, `libxext-dev`,
  `libxi-dev` are installed; `libdbus-1-dev`, `libxkbcommon-dev`,
  `libwayland-dev` are not.
* **Memory.** Parallel worktree builds crashed WSL before; builds run in capped
  scopes with `ninja -j8` (rule 9).

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline: build, all checks, inventory and outside-dependency counts | haiku | - | 1 |
| T1 | Standalone port CMake project; vendor ImGui v1.93.1; headless harness, widgets | sonnet | - | 1 |
| T4 | `kb/game-texts.tsv` (briefing, profiles, library texts, seasons) and `texts.hpp` | sonnet | - | 1 |
| T4a | `library-location:` rows (Earth's locations, moons) in `game-texts.tsv`; added after the wave-1 review (Q1) | sonnet | T4 | 2 |
| T5 | Game: `SetupGame`, empty slots, fixed rule flags with mission defaults, save version 3 | sonnet | - | 1 |
| T22 | KB note: new-station location, advanced classes, delivery, Cargoliner flight (code reading, S1-S10) | sonnet | - | 1 |
| T2 | Queries A: calendar, top bar, finance, trading, probes, shuttles, standings, news | sonnet | T1, T4, T5 | 2 |
| T3 | Queries B: stations, grid, module catalogue, commerce and research lists by tech level, activities | sonnet | T1, T4, T5 | 2 |
| T6 | Front-end core: `UiState`, intents, `GameSession` (bytes in, bytes out), format helpers | sonnet | T1, T5 | 2 |
| T19 | Game: `NewStation` (licence, permit, location), `ShiftStation` and `Advertise` commands and their queries | sonnet | T1, T5 | 2 |
| T19a | Save major 4: ad byte `+$38` per technology, stored permit counter reset at settlement; added after the wave-2 review (Q3) | sonnet | T19 | 3 (first batch) |
| T3a | New kind 1/2 modules stored Inactive (use state 2) per construction.md R2; added after the wave-2 review (Q4) | sonnet | T3 | 3 (first batch) |
| T8 | Title, New Game Setup, briefing and options modals | sonnet | wave 2 | 3 |
| T9 | Top bar, tab bar, Station Builder with New Station (location), Shift, use scopes, basic station panel | sonnet | wave 2 | 3 |
| T10 | Balance Sheet (income, bank, trading) | haiku | wave 2 | 3 |
| T11 | Commerce with Advertise | haiku | wave 2 | 3 |
| T12 | Research | haiku | wave 2 | 3 |
| T13 | Probes and launch modal; Shuttles tab | haiku | wave 2 | 3 |
| T14 | Standings, News and Mission End modals | haiku | wave 2 | 3 |
| T15 | Encyclopedia modal | haiku | wave 2 | 3 |
| T23 | Game: `ChooseClass`, `Deliver`, `LaunchCargoliner` (as far as T22 settles), `Advanced` query | sonnet | wave 2, T22 | 3 |
| T16 | Native app: SDL3 + ImGui backends, file dialogs, hotkeys; scripted UI playthrough check | sonnet | wave 3 | 4 |
| T24 | Station panel: class info, New Class, Deliver, Cargoliner launch | sonnet | T9, T23 | 4 |
| T17 | Delete the Apple II front end, old UI, `ports/`, old checks | haiku | T16, T24 | 5 |
| T20 | Cut the KB and disk inputs out of the port (generator, gate, data check) | sonnet | T17 | 6 |
| T18 | Close: standalone configure, Debug and Release checks, README, playtest list | haiku | T20 | 7 |

T7 (sound) is dropped: the user moves graphics and sound to a later phase
(Q8), and nothing in this phase needs sound. The app plays none.

Waves run in parallel, one worktree per task, **at most 3 tasks at once**
(memory, rule 9); waves 1, 2 and 3 run in batches. In wave 2, T19 is in the
first batch and T6 in a later one (T6 builds T19's command shapes; see
section 7). The coordinator merges each
wave, then runs one debug build of all port targets, `run-checks.sh` (all
names), the section 8 merge (rule 12) and `tests/run-tests.sh` once.

Why these models. T0, T17 and T18 are commands and file lists fixed here:
haiku. T10-T15 draw one screen each from a fixed content table (3.6), query
headers (3.4) and widgets (3.3): haiku. T1, T6, T16 and T20 are build and
design work inside sections 3.2-3.5 and 3.8 that needs judgement; T2, T3, T4,
T5, T19 and T23 read KB notes and give bytes and rules meaning with
evidence; T8, T9 and T24 are the screens with real interaction design:
sonnet. T22 reads 6502 code against ten fixed questions (S1-S10) and leaves
what it cannot settle open: sonnet. No task needs opus: the questions are
fixed here, an open answer only removes a feature from T23 and T24 (it does
not change the plan), and the choices are the user's (section 7).

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Change files only under `decoded/eos/`. Do not change `tools/`, `tests/`,
   `lib/`, `include/` or the repository's top-level `external/`, and put no EOS
   fact there. Third-party code goes only under `$PORT/external/<name>/`,
   unmodified, with a `README.md` naming the version, URL and licence.
3. Standalone port: no file under `$PORT` (code, CMake, scripts, checks)
   may use a path outside `$PORT` or an apple2tc header or library. KB
   references in evidence comments are allowed (they are text). Tasks before
   T17 leave the existing `a2/`, `engine/` and their CMake lines alone.
4. Every check your task names must pass after your change. Never delete or
   weaken an assertion to make a check pass. An expected value may change only
   where your task says so; give one line of reason per changed value.
5. C++17. Follow `.clang-format` (2-space indent, 100 columns, attached braces,
   `const Game &game`); run `git clang-format` on your staged files only. No
   `assert(` in port code: checks use `EOS_REQUIRE` (`checks/Require.hpp`);
   production code returns a typed error.
6. Layers: `model/`, `state/`, `game/` (with `game/queries/`) include no
   `frontend/`, `app/` or third-party header and do no file I/O; `app/`
   includes no `frontend/` or ImGui header; only `frontend/` includes ImGui and
   only `frontend/host/` includes SDL. `frontend/` holds no game rule: every
   number it shows comes from a `game::queries` function, every change goes
   through a `game::Command`.
7. Every EOS fact you put in code or in a KB row has evidence (KB note and
   section, `strings.tsv` row, or `file:line`) and a confidence (`observed`,
   `inferred`, `hypothesis`). A value without evidence is shown as not ported
   (`std::nullopt`), never guessed. Captions from section 3.6 are design text
   and may be literals in `frontend/`; game names and texts come from
   generated data. Python is 3.10 standard library; a generator run twice
   changes no tracked file.
8. Read only the files and sections in your **Reads:** line. Never read
   `docs/plans/` or `decoded/eos/port/UI.md`. Facts from elsewhere are copied
   into your task.
9. Build and test inside a capped scope: `systemd-run --user --scope -q -p
   MemoryMax=10G -p MemorySwapMax=0 <command>`. Once `cmake -G Ninja -B
   cmake-build-debug -DCMAKE_BUILD_TYPE=Debug`, then `ninja -j8 -C
   cmake-build-debug <targets>` (never bare `ninja`). Run only the checks your
   task names: `decoded/eos/port/checks/run-checks.sh cmake-build-debug
   <names>`, then `git diff --check`. Never run `tests/run-tests.sh`. A command
   that dies with no output has probably hit the cap: report it, never raise
   the cap.
10. Stop and report instead of improvising when: evidence is missing or
    conflicts; a design choice is not fixed by your task or a format section;
    you need to edit a file your task does not list; a named check fails for
    a reason outside your files.
11. Paths: `$ROOT=/home/ubuntu/eos/apple2tc`; `$PORT=$ROOT/decoded/eos/port`;
    `$KB=$ROOT/decoded/eos/kb`; build directories `cmake-build-debug` and
    `cmake-build-release` inside your worktree. In a worktree, use the same
    paths relative to the worktree root.
12. Report (under 40 lines): files changed, checks run with their result
    lines, the counts your task asks for, changed expected values with
    reasons, the commit hash, anything blocked, and one line per value you
    show as `--` or rule you could not port, as `screen | field | missing rule
    | KB references`.

## 3. Formats

### 3.1 a2io inventory and what replaces each touch point

| Touch point | Where (2026-12-20) | Replacement | Task |
| --- | --- | --- | --- |
| Text page drawing, soft switches `LOWSCR`/`LORES`/`TXTSET` | `a2/A2Presenter.cpp:69-123` | ImGui screens in `frontend/screens/` | T8-T15 |
| Hi-res splash and title picture, switches `HIRES`/`MIXCLR`/`TXTCLR` | `a2/A2Presenter.cpp:80-150` | none; Title is text (Q8); `data/StartupAssets.hpp` stays for the graphics phase | T17 |
| Keyboard latch `$C000`/`$C010` poll, `originalApple2Key` | `a2/A2Host.cpp:41-50`, `a2/A2HostInput.cpp` | SDL3 events -> `ImGui_ImplSDL3_ProcessEvent`; F-keys and Esc per 3.5 | T16 |
| Speaker `$C030` clicks, `advanceAdapterCycles` | `a2/A2HostAudio.cpp:16-35`, `engine/EosEngine.cpp:22` | none this phase (sound later, Q8); `ports/Audio.hpp` deleted | T17 |
| Frame clock from `get_cycles()` | `a2/A2FrameClock.hpp` | none: no timed holds remain | T17 |
| Engine adapter (`a2engine.h`: regs, RAM, page getters, state save/load) | `engine/EosEngine.cpp` | deleted | T17 |
| Save file `EOS_SAVE_DIR`, one slot | `ports/FileSaveStorage.cpp` | native file dialog + file I/O in `frontend/host/`; bytes into `GameSession` | T6, T16 |
| Host singleton, `Session` wiring | `a2/A2Host.cpp`, `a2/A2HostInternal.hpp` | `app/GameSession` + `frontend/host/Main.cpp` | T6, T16 |
| `add_a2_program(eos-modern ...)`, links `a2host a2io` | `CMakeLists.txt:29-41` | `eos-modern` linking SDL3, `eos-frontend`, `eos-port-core`; `eos-modern-run` removed | T16, T17 |
| Checks on the Apple II host | `checks/eos_host_check.cpp`, `visual_state_check.cpp`, `checks/CMakeLists.txt:30-55`, names `host`, `visual`, `startup` | deleted; `ui` checks (3.3) | T17 |
| Text-menu model: `ports/*`, `ui/*`, `app/Session.*`, generated `ui_routes.hpp`, `ui_titles.hpp` | as named | deleted; `kb/ui-routes.tsv`, `kb/ui-titles.tsv` stay as KB facts | T17 |

### 3.2 Directories after this phase

* `CMakeLists.txt` (top level, `project(eos_port ...)`), `external/imgui/`,
  `external/SDL/` or a pinned fetch (D8).
* `model/`, `state/`, `game/`, `services/`, `data/`: as now, plus
  `game/queries/` (3.4), `SetupGame` and `missionRuleDefaults` (T5),
  `NewStation`, `ShiftStation` and `Advertise` (T19), `ChooseClass`,
  `Deliver`, `LaunchCargoliner` (T23).
* `app/GameSession.{hpp,cpp}`: owns `game::Controller`; applies intents;
  `save() -> state::SaveResult` (bytes), `load(const state::Blob &)`. No
  file I/O, no ImGui, no SDL.
* `frontend/`: `UiState`, `Intents`, `Format` (no ImGui);
  `frontend/imgui/` (headless harness, widgets, `eos_imconfig.h`);
  `frontend/screens/<Name>.{hpp,cpp}`; `frontend/host/` (`Main.cpp`,
  `FileDialogs.{hpp,cpp}`, the only SDL users).
* Gone after T17: `a2/`, `engine/`, `ui/`, `ports/`, `app/Session.*`.
* Gone from the port after T20: `data/embed_data.py`, `checks/gate.py`
  (moved to the KB side, 3.8).

### 3.3 Build, widgets and checks (T1 writes; others only add files)

* `$PORT/CMakeLists.txt` starts with `cmake_minimum_required(VERSION 3.20)`
  and `project(eos_port LANGUAGES C CXX)`; sets `CMAKE_CXX_STANDARD 17`
  (required, no extensions) when not already set; works with `cmake -S
  decoded/eos/port` and as `add_subdirectory` of apple2tc.
  `checks/CMakeLists.txt` has no `project()`. Option `EOS_BUILD_APP` (default
  ON) guards the SDL3 app (T16); everything else builds without SDL.
* `$PORT/external/imgui/`: Dear ImGui tag `v1.93.1`: `imgui.cpp imgui.h
  imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp imgui_internal.h imconfig.h
  imstb_rectpack.h imstb_textedit.h imstb_truetype.h LICENSE.txt`, and
  `backends/imgui_impl_sdl3.{h,cpp}`, `backends/imgui_impl_opengl3.{h,cpp}`,
  `backends/imgui_impl_opengl3_loader.h` (used only by T16), plus `README.md`.
* Libraries: `eos-imgui` (ImGui core only, compile definition
  `IMGUI_USER_CONFIG="frontend/imgui/eos_imconfig.h"`); `eos-frontend` =
  `file(GLOB CONFIGURE_DEPENDS frontend/*.cpp frontend/imgui/*.cpp
  frontend/screens/*.cpp)` linking `eos-imgui` and `eos-port-core`;
  `eos-port-core` also takes `file(GLOB CONFIGURE_DEPENDS game/queries/*.cpp
  app/GameSession.cpp)`.
* `eos_imconfig.h`: `IM_ASSERT(x)` calls `eos::imgui::assertFailed(#x,
  __FILE__, __LINE__)`, which throws `std::logic_error`.
* `frontend/imgui/Headless.{hpp,cpp}`: `class Headless` makes a context with
  no platform or renderer backend, builds the font atlas, sets `DisplaySize`
  (default 1280x720) and runs `frame(std::function<void()>)` = `NewFrame`,
  body, `Render`, no GPU. `click(label)` queues a left click on the rectangle
  that `eos::imgui::button` or `selectable` with that label drew in the last
  frame (pressed on the next two frames); `drawn(label)` tells whether a
  labelled widget or `text` line was submitted in the last frame.
* `frontend/imgui/Widgets.{hpp,cpp}`, namespace `eos::imgui`: `button(label,
  enabled=true)`, `selectable(label, selected)`, `text(label)` (records the
  label), `valueRow(label, value)`, `notPorted(label)` (draws `--` with the
  tooltip "not ported"), `splitColumns(leftFraction)`, `matrix4x4(cells,
  selected)` returning the clicked index (cell = name, value line, `ImU32`
  colour), `moneyInput(label, int64_t &ticks)` (mcr, one decimal). Screens use
  these instead of raw `ImGui::Button`.
* Checks: every `checks/q_<name>.cpp` becomes `eos-q_<name>` and every
  `checks/ui_<name>.cpp` becomes `eos-ui_<name>` (glob in
  `checks/CMakeLists.txt`); none links SDL. `run-checks.sh` gets names
  `queries` (every `eos-q_*`, fails if none) and `ui` (every `eos-ui_*`,
  fails if none).

### 3.4 Game read side: `game/queries/` (namespace `eos::game::queries`)

Pure functions `f(const Game &game, std::size_t player, ...)`, no state.
Money is `model::Megacredits` or `MegacreditDelta`; a value whose rule is not
ported is `std::optional<>` and empty. One file per group; fields below are
the minimum, a task may add fields with evidence.

| File (task) | Function -> struct: fields |
| --- | --- |
| `Calendar` (T2) | `dateOf(quarter)` -> `Date{season, year}` (quarter 1 = Spring 1996; season names from `texts.hpp`); `missionEnd(game)` -> `Date` |
| `TopBar` (T2) | `topBar` -> `{cash, cashDelta (cash - last_quarter_cash), date, quarter, quarterLimit, phase, humanPlayers[], rules{shuttles, sponsors, ads}}` (`rules` = the flags `SetupGame` stored) |
| `Finance` (T2) | `incomeStatement` -> the 10 Income Summary rows `{label key, optional value}` (Last Qtr Cash On Hand, Expected Earnings, Actual Earnings, Operating Expenses, Profit/Loss Last Qtr, This Qtr Cash, Cash Now, Savings, Cash To Loan, Total Cash Available); `bank` -> `{cash, savings, loans, savingsRate, loanRate, savingsInterestNext, loanInterestNext, loanLimit, loanRoom}` |
| `Trading` (T2) | `tradePartners` (other non-empty players), `tradableModules` (ready stock > 0), `tradableTechnologies` (offered level > partner level) |
| `Probes` (T2) | `probes` -> rows `{number, owner, planet, body, quartersLeft}`; `launchTargets` -> `{planet, body, name, eta}`; `probePrice` |
| `Shuttles` (T2) | `flights` -> `{index, vehicleName, flight, launchDate, freeTons, ownCargo}`; `readyStock` -> `{module, count}` |
| `Standings` (T2) | `standings` -> per non-empty player `{name, colour, kind, tech, mission, total, winner}`; `missionGoal` -> `{name, techGoal, missionGoal, endDate}`; `news` -> lines of the last quarter (same source as `ui/Application.cpp:583-587` today) |
| `Stations` (T3) | `stations(player)` -> `{index, className, planet, location, complete, life{have,use}, galleyGym{have,use}, power{have,use}, crew}`; `grid(station)` -> 144 cells `{module or none, anchor, use}`; `stationsByClass(player)`; `stationsHolding(player, module)` -> `{station, anchor}` per station of the player with at least one placed module of that type (anchor = the first such anchor cell), in slot order (for the all-stations use scope, D13) |
| `Modules` (T3) | `catalogue(player)` -> 40 `{id, name, group, available, price, opCost, baseCharge, crew, life, galleyGym, power, tons, readyStock}`; groups from `construction::kModuleRoleTable` (Command, Logistics, Support, Energy, Comm, Resource, Shuttle, Fabrication, Cargo, Other); `placedModule(station, cell)` -> `{anchor, id, use, allowedUses[]}` |
| `Commerce` (T3) | `commerceModuleTypes(player)` -> the ids m in 9..27 whose technology need the player meets (the module list rule R3, through `ConstructionService::technology_available`), plus any id in 9..27 of which the player has a placed module, in id order; at the start exactly `{9, 11, 12, 13, 14, 15, 17, 21, 22, 26}` (D9); used by `Research` too. `commerceRows(player)` -> exactly one row per id of `commerceModuleTypes(player)`, in that order, also when the player has none `{id, name, count (in commerce, may be 0), usePercent opt, charge, chargedLast, opCostEach, totalOp, expect opt, receive opt, profit opt}` |
| `Research` (T3) | `researchRows(player)` -> exactly one row per id of `commerceModuleTypes(player)`, in that order `{id, name, count (in research, may be 0), opCostEach, totalOp, enhancements opt, breakthroughs opt, goal, sponsored opt}` |
| `Activities` (T3) | `activities(player)` -> 16 `{index, name, demand, change, bucket (UpOver10, UpOrEven, Down, DownOver10), levelLetter, levelProgress, techPointsPerLevel opt, modules[]}`; `levelLetter` is the stored byte as a `char`, not clamped (E and above are possible, D11); `levelProgress` is `+$34+p` |
| `Texts` (T3) | `missionProfile(mission)`, `missionBriefing(mission)`, `briefingLetter()`, `libraryText(kind, index)` |
| `Advertising` (T19) | `adOffers(player)` -> `{enabled (Ads flag on and a player turn), cash, offers[7] {kind 0-6, price (kind+1) x 10.0, affordable}}`; no names (the screen's names are design text, 3.6) |
| `NewStation` (T19) | `newStationOffer(player)` -> `{licence, slotsUsed, slotsMax, permits, loansClear, canOpen, reason, locations[] {planet, body, name, allowed, reason}}` (every planet and body of the planet records; `allowed` per D14: only Earth / Low Earth until T23 widens it); `canShift(station, direction)` -> bool (the edge row or column in that direction is empty) |
| `Advanced` (T23) | `classInfo(station)` -> `{classCode, className, complete, startDate, location{planet, body, name}, fuel opt, fuelCost opt, cargo[4] {module, delivered, needed}, ore opt, classChoices[] {code, name, allowed, reason}, deliverable[] {module, readyStock, price}, cargoliner opt {state (docked, in flight), destinations[] {planet, body, name, allowed, reason, eta opt}, arrival opt}}`; a part that T22 leaves unsettled is an empty optional or `allowed = false` with reason "not ported" |

### 3.5 Front end: state, intents, transitions, keys (T6 writes)

* `frontend/UiState.hpp`: `enum class Screen {Title, NewGameSetup, Gameplay}`;
  `enum class Tab {Stations, Balance, Commerce, Research, Probes, Standings,
  Shuttles}` (F1-F7 in this order); `enum class Modal {None, Options,
  Briefing, NewStation, LaunchProbe, News, MissionEnd, Encyclopedia}`;
  `struct UiState {Screen screen; Tab tab; Modal modal; std::size_t player;
  SetupForm setup; selections (station, cell, module, rotation, activity,
  flight, partner, new-station location, encyclopedia topic and entry); amount
  fields (deposit, withdraw, pay, borrow, trade cash, ticks); std::string
  status; bool gridFocused;}`. All widget state lives here, so checks set it directly.
* `frontend/Intents.hpp`: `using Intent = std::variant<game::Command,
  game::SetupGame, SaveRequested, LoadRequested, RestartMission, BackToTitle,
  Quit>`; `struct Intents { std::vector<Intent> list; }`. Helpers:
  `bankPreset(op, fraction, bank)` (25%, 50%, max of the operation's limit),
  `place`, `changeUse(player, station, cell, use, scope)`, `newStation`,
  `shiftStation`, `advertise`, `launchProbe`, `setCharge`, `setGoal`, `trade`
  build the commands. `changeUse` scope (D13): `kModule` -> one
  `kChangeModuleUse` with `flag` false; `kStation` -> one with `flag` true
  (the original's key G); `kAllStations` -> one `flag`-true command per
  `{station, anchor}` pair the caller passes (the screen passes
  `queries::stationsHolding(player, module)`), so `Intents` needs no query. T24 adds `chooseClass`,
  `deliver`, `launchCargoliner` for the T23 commands. `GameSession` applies
  every intent of the list in order and keeps going after a refusal; the
  status line names the stations that refused ("Not changed on E 102:
  <reason>").
* Saves (D4). Suffix `.eos`; dialog filter "Earth Orbit Stations saved game
  (*.eos)". `SaveRequested`/`LoadRequested` are handled by the host
  (`frontend/host/FileDialogs`): it opens the native dialog, then writes
  `GameSession::save().blob` to the chosen file or reads the file and calls
  `GameSession::load(bytes)`. The game core never sees a path. Checks
  round-trip bytes in memory. A failed load leaves the state unchanged and
  sets `status`.
* `app/GameSession`: `apply(const Intent &) -> Outcome{accepted, std::string
  reason}` (save/load intents return "host"), `save()`, `load(blob)`,
  `game()`. No sound. `frontend::afterOutcome(UiState&, Outcome, const Game&)`
  applies the transition table:

| Event | Before (baked in) | After |
| --- | --- | --- |
| Start | EA splash 3 s, shuttle picture 16 s, Space skips, TV question C/B | Title at once |
| New Game | Missions menu, "Loading.. / Wait..", flashing EOS Central header, Players and Player Type menus | Title -> NewGameSetup -> `SetupGame` accepted -> Gameplay with modal Briefing |
| Old Game | key on Start menu, one save slot | Title Load Game -> file dialog -> `load(bytes)` -> Gameplay |
| Turn entry | Income Summary shown ~80 frames, then Tools menu | Gameplay tab Stations; Balance tab always available |
| Menus | Tools / Goodies / View cycled with W, paged lists (More.., Advanced.., List Forward) | tabs, scrolling tables, Encyclopedia |
| Save | Goodies -> Save Game, one slot | top bar Save Game -> file dialog |
| Next Quarter | Players menu item, "Wait.." ~2400 frames, automatic News | top-bar button; settlement runs in the call; modal News |
| Mission end | Wait.., Who Winning VICTORY!, Restart/Title | tab Standings + modal MissionEnd (Restart mission, Title) |
| Rejected command | "REJECTED <route>" line | `status` line in the bottom bar, from `Outcome.reason` |

* Keys: F1-F7 select tabs in the order above (F7 only when
  `topBar.rules.shuttles` is on; otherwise the Shuttles tab is not drawn and
  F7 does nothing, D12); Esc closes the top modal; arrow keys shift the station while the grid is
  hovered or focused (`gridFocused`); ImGui keyboard navigation on. Removed:
  I/J/K/M and arrow menu moves, Return/Escape menu semantics, Space/G skip,
  B/C, W.
* `frontend/screens/<Name>.hpp`: `void draw<Name>(const game::Game &game,
  UiState &ui, Intents &out);` for Name in `Title`, `NewGameSetup`,
  `TopBar`, `StationBuilder`, `BalanceSheet`, `Commerce`, `Research`,
  `Probes`, `Shuttles`, `Standings`, `Encyclopedia`; modals are drawn by the
  screen task that owns them.
* `frontend/Format.hpp`: `money(Megacredits)` -> `"1,234.5"`;
  `delta(MegacreditDelta)` -> `"+12.0"`/`"-3.5"`; `date(Date)` ->
  `"Spring 1996"`; `percent`.

### 3.6 Screen contents (UI.md element -> game data; changes recorded)

Changes against UI.md are marked **chg**. Every `--` is drawn with
`notPorted` and gets a section 8 row.

* **Title.** New Game; Load Game (**chg** opens the native file dialog for
  `.eos`); Options (modal "Options — Placeholder", Close); Quit. Name "Earth
  Orbit Stations" as text, version line (**chg** no picture, Q8).
* **New Game Setup.** Slots 1-4: Name (max 18 printable ASCII; default
  "Player N" for Human, "Apple N" for Computer, by slot number), Type [Human |
  Computer | Off] (Off shown as "New Player", greyed), Colour [Amber | Green |
  Violet | Cyan] (**chg** added; default by slot). Rules: Shuttles, Sponsors,
  Ads, fixed for the whole game (**chg** text says so); choosing a mission
  sets the three boxes to `missionRuleDefaults(mission)` (D12: Shuttles on
  only for Shuttle!, Sponsors and Ads off only for Research); the player may
  change them until Start; after Start they are fixed (D12, no in-game
  toggle). Mission combo: the 7
  missions in menu order Research, Dry Dock, Shuttle!, Mars Rescue, Lunar Base,
  Space Colony, Search Life = records 0-6 (`ui-routes.tsv`
  `choose-mission:0..6`); under it the mission profile text (**chg** replaces
  the scenario blurb; record 7 is not offered - this is a duplicate from
  the saved mission disk). Start enabled iff at least one
  Human. **chg** no "Make M-Disk". After Start: modal Briefing "Message from
  EOS Central" = letter + mission briefing, button Begin. Players cannot be
  added later.
* **Top bar (all tabs).** Cash `<cash> mcr (<delta>)`; "It is now <season
  year>", "Quarter n of N" (**chg** game calendar); player selector over the
  human players only; buttons News, Encyclopedia, Save Game (**chg** added,
  file dialog), Next Quarter (**chg** name; enabled only in a player turn).
  Bottom bar: status line.
* **F1 Stations.** Left: a scrollable list of the active player's stations,
  with a **New Station** button at the top of the list (**chg** replaces
  "Launch New Station"); per station: class name, "<location> / <planet>",
  complete, Life / Galley-Gym / Power have and using, crew (**chg** no
  Net/qtr); under the list, stations by class. New Station modal: location tree
  planet -> bodies from `newStationOffer.locations` (the player picks one;
  disallowed ones greyed with the reason; D14: the original opens every new
  station in Low Earth orbit, so only Earth / Low Earth is allowed until
  T23 widens it from T22's S1; Q15 is revisited after T22), Licence cost,
  slots used n of 32, permits, "loans must be 0", Open (disabled with the
  reason when `canOpen` is false).
  **Station panel** (above the grid, from `classInfo`, T24): the original's
  class information (op 42): name, class, start date, "Orbiting: <body> /
  <planet>", crew, and the progress line of an advanced class (cargo
  delivered of needed per cargo module, ore, fuel); **New Class** combo from
  `classChoices` (Free Form, Class 2, the earned classes, the advanced
  classes, Cargoliner when offered; disallowed greyed with the reason);
  **Deliver** for a selected cargo module of `deliverable` (price or ready
  stock shown); for a Cargoliner: fuel, a destination tree planet -> bodies
  with fuel cost and ETA, **Launch** (disabled with the reason), and "In
  flight, arrives <date>" while flying. Every part T22 leaves unsettled is
  drawn disabled with `notPorted` (**chg** added screen part, D14). Centre: 12x12 grid drawn with the draw
  list; cell colour by use (Research, Commerce, Inactive, Support), module
  short name in the cell; left click places the selected palette module at the
  cell with the current rotation, or selects a placed module; right click or R
  rotates (**chg** no connection triangles yet). Under the grid: four buttons
  Shift Up / Down / Left / Right (arrow keys while the grid has focus), each
  disabled when `canShift` is false for that direction (**chg** added; the
  original's hidden Goodies "Station Up/Down/Left/Right"; free, no turn).
  Right: palette of the 40
  modules grouped by role (**chg** game groups: Command, Logistics, Support,
  Energy, Comm, Resource, Shuttle, Fabrication, Cargo), unavailable ones
  greyed with the prerequisite; inspector: name, crew, Life/GGym/Pwr, tons,
  Buy, To Operate, Base Charge, Ready on shuttles, "Place from shuttle stock";
  for a placed module: Use [Research | Commerce | Inactive] (or the uses the
  game allows) and a scope choice [This module | All <name> on this station |
  All <name> on all my stations] (D13; the second is the original's key G,
  the third is **chg** added), then Apply. **chg** no Scrap Module, no Power/Profit overlays.
* **F2 Balance Sheet.** Part 1 Income Summary: the 10 rows of `Finance`, `--`
  where not ported. Part 2 EOS Bank: Cash On Hand, Savings (7% per quarter)
  with next-quarter interest, Loans (10% per quarter) with interest, Loan Limit
  max(50.0, profit / 5) and room; Deposit, Withdraw, Pay Loan, Make Loan, each
  an amount field, [25%] [50%] [Max] and the action button (**chg** per
  quarter, mcr). Part 3 Trading (**chg** added): partner combo; Trade Cash,
  Trade Module (ready-stock module), Trade Technology (activity with a higher
  level than the partner's).
* **F3 Commerce.** Part 1: header "Commerce module types: n" (D9). One row
  per id of `commerceModuleTypes(player)` in id order, also when In Commerce
  is 0: at the start the 10 rows Solar Collector, Chemical Lab, Space
  Telescope, Weather Center, Computer Lab, Communications, Resource
  Platform, Pharmaceutic Lab, ShuttlePort, Building Platform (names from the
  query, i.e. the game's records); a type joins the list when the player's
  technology level allows it (the original's module list rule). The table
  scrolls vertically with a frozen header row when it is taller than its
  region (`ImGuiTableFlags_ScrollY`, a fixed outer height, rows through
  `ImGuiListClipper` so rows out of view are not submitted). Columns Module, In Commerce, % Use (last qtr),
  Charging with [-1.0] [-0.1] [+0.1] [+1.0], Charged (last qtr), To Operate,
  Total Op, Expect, Receive, Profit. Part 2: 16 activities in a 4x4 grid
  with Demand (one decimal) and change; colours: Up over 10% green, Up or
  Even teal, Down amber, Down over 10% red (**chg** original bucket names).
  Detail: activity name, Demand, Index (change), Modules In Activity; then
  **Advertise** (**chg** added, D10; drawn only when `adOffers.enabled`):
  label "Type of Ad", a list of seven entries "<name>  <price> MCr" with the
  names Pamphlet, Newspaper, Magazine, Radio, Television, Holovision,
  Orbital for kinds 0-6 (design text: the game's strings are Pamphlet,
  NwsPapr, Magazine, Radio, Televsn, Holovsn, Orbital) and the price from
  `adOffers` (10.0 ... 70.0); entries not `affordable` greyed; button
  "Advertise" buys the selected kind for the selected activity. Not in F4.
* **F4 Research.** Part 1: header "Modules in research: n" (**chg** no VP
  estimate, no % Use). The same rows as F3 (`commerceModuleTypes`, D9),
  also when In Research is 0, in the same vertically scrolling table with a
  frozen header. Columns Module, In Research, To Operate, Total Op,
  Enhancements and Breakthroughs last quarter, Goal [Enhncmnts | Breakthrus],
  Sponsored. Part 2: 16 activities in a 4x4 grid with the active player's
  level as letter and progress, e.g. "B 37" with a bar; the letter is shown
  as stored, E and above included (D11); colour by letter A-D, E and above
  in D's colour (**chg**); detail: Tech Level, Tech Points per Level,
  Modules In Activity.
* **F5 Probes.** Header "Probes (n)", "To launch a probe you need 40.0 Cash
  On Hand"; table Probe #, Director, Planet, Body, ETA ("n Q" or "In orbit")
  (**chg** Dir = Director; no Inbound; no names). Launch Probe modal: tree
  planet -> bodies, right side Cost 40.0, ETA, Cash after, Launch.
* **F6 Standings.** Part 1: 16 activity rows x non-empty players (header =
  name in the player colour); cell = letter (as stored, D11) + progress with a
  bar; legend A-D, "E+ as D" (**chg**). Part 2: Mission name; goal "Tech >= a and Mission >= b" (omitted
  when 0), "Mission ends <date>"; per player Tech, Mission, Total, ranked by
  total, VICTORY! for winners (**chg** no weights or score target). Modal
  MissionEnd: winners or "No Winner", Restart mission, Title. Modal News: "EOS
  News, <date>", the news lines, Close (**chg** added).
* **F7 Shuttles** (**chg** added; only when `topBar.rules.shuttles` is on,
  which by default is only the Shuttle! mission, D12; otherwise no tab and no
  F7). Flights
  table: Shuttle and flight, Launch date, Free tons, Your cargo; Load: module
  combo (available modules), tons and price, Load Module; Ready on shuttles
  list.
* **Encyclopedia.** 70% x 75% centred modal; search field; topics: Planets and
  Orbits (9 planets, bodies, Orbit Library text; each body shows its
  `library-location:` text, `--` where none), Station Classes (Class
  Library), Modules (40, stats and Module Library text), Activities (16,
  Activity Library text, Modules In Activity), Missions (7, profile and
  briefing). **chg** "16 Tech Areas" and "16 Commerce Categories" are one
  topic; "Rules" becomes Missions; no port diagrams yet.

### 3.7 `kb/game-texts.tsv` and `data/generated/texts.hpp` (T4)

Columns `key line text confidence evidence`, tab separated, sorted by `key`
then `line` (integer). Keys: `briefing-letter`, `mission-briefing:<0-6>`,
`mission-profile:<0-6>` (or `mission-profile:*` with `<name>`), `season:<1-4>`,
`library-orbit:<planet 0-8>`, `library-location:<planet 0-8>:<body>` (added after
the wave-1 review, Q1: one row group per location or moon; `<body>` is the
body's index within its planet in the original's order, 0-based),
`library-class:<class>`,
`library-module:<0-39>`, `library-activity:<0-15>`. `text` is one display
line (the original's `*` breaks become new lines; no tab). Evidence is a
`strings.tsv` row (`disk track sector offset`) or a KB note section. All
columns are hand-made rows the generator keeps. The generator writes
`texts.hpp`: `struct GameText { std::string_view key; std::uint16_t line;
std::string_view text; }` and `inline constexpr std::array<GameText, N>
kGameTexts` in file order.

### 3.8 Outside dependencies and how each is cut

| Dependency (2026-12-20) | Where | Cut | Task |
| --- | --- | --- | --- |
| `apple2tc/` headers, `a2host`, `a2io`, `../../../../include` | `a2/`, `engine/`, `checks/eos_host_check.cpp`, `visual_state_check.cpp`, `CMakeLists.txt:37-46`, `checks/CMakeLists.txt:39,54` | deleted | T17 |
| Root `add_a2_program`, root C++ standard settings | `$ROOT/CMakeLists.txt:16-34` | port's own `project()` and settings | T1 |
| `checks/CMakeLists.txt` `project(eos_vector_checks)` | line 2 | removed; part of the port project | T1 |
| `run-checks.sh` cds to the repository root | `checks/run-checks.sh:22-23` | paths relative to `$PORT`; the build directory is an argument | T1 |
| Disk images at `/home/ubuntu/eos/EOS_Crack`, `kb/ui-routes.tsv`, `kb/ui-titles.tsv`, `kb/game-texts.tsv` | `data/embed_data.py:12-19` | generator moves to `$KB/port-data/embed_data.py`, writes into `$PORT/data/generated/` (checked in); the port keeps only the output and `manifest.tsv` | T20 |
| `embed` check (reruns the generator) | `run-checks.sh` | moves with the generator to `$KB/port-data/check-embed.sh` | T20 |
| KB gate `checks/gate.py` | `checks/gate.py:9-10` | moves to `$KB/port-data/gate.py` | T20 |
| `kb/ui-routes.tsv` read by the data check | `checks/data_parity.cpp:286` | the route part goes with `ui_routes.hpp` (T17); any other KB read is replaced by the manifest | T17, T20 |
| SDL3 (new) | T16 | `$PORT/external/SDL/` or pinned fetch (D8), built static | T16 |
| KB references in evidence comments | many files | stay as text; see Q12 | - |

### 3.9 `kb/notes/stations-advanced.md` (T22 writes; T23 reads)

A KB note in the form of `kb/notes/construction.md`: a status line; `## 1.
Summary`; `## 2. Answers`, a table `| id | question | answer | confidence |
evidence |` with one row per question S1-S10 of T22 (confidence `observed`,
`inferred` or `open`; evidence a `view.py dis --image <image> [--bank n]
--from A --to B` command, a scene or a `file:line`); `## 3. Rules`, numbered
`R1`, `R2`, ... in the style of `construction.md` section 4, each naming the
command it would become in the port (`ChooseClass`, `Deliver`,
`LaunchCargoliner`, `NewStation` location) and its refusal cases with the
original's message; `## 4. Manual rows`, one line per HC id it settles, as
`HCnn | new status | evidence` (a later task copies them into
`manual-rules.md`); `## 5. Open`. No other KB file changes.

## 4. Tasks

### T0 (haiku): baseline

**Reads:** sections 3.1, 3.8; `$PORT/README.md`; `$PORT/checks/run-checks.sh`.

1. `git status --short` must show nothing under `decoded/eos/`; otherwise stop.
2. Build the targets from `$PORT/README.md` in Debug; run `run-checks.sh
   cmake-build-debug` (all names). Expected `14 passed, 0 failed`.
3. Record: `grep -rln 'apple2tc/' $PORT --include=*.cpp --include=*.hpp`
   (expect 7 files); `grep -rn '\.\./\.\./\|/home/ubuntu\|parents\[' $PORT
   --include=*.py --include=*.sh --include=*.txt --include=*.cpp` lines;
   compare with the 3.8 rows and list any not in the table.

**Checks:** step 2 result line. **Commit:** none; the report is the baseline.

### T1 (sonnet): standalone CMake project, ImGui, headless harness, widgets

**Reads:** sections 3.2, 3.3, 3.8; `$ROOT/CMakeLists.txt` lines 1-60;
`$ROOT/decoded/CMakeLists.txt`; `$PORT/CMakeLists.txt`;
`$PORT/checks/CMakeLists.txt`; `$PORT/checks/run-checks.sh`;
`$PORT/checks/Require.hpp`.

1. Make `$PORT` a project per 3.3: top-level `project()`, its own C++17
   settings, `checks/` without `project()`. Keep the existing
   `add_a2_program` targets working when built inside apple2tc (guard them
   with `if(COMMAND add_a2_program)`; T17 deletes them).
2. `run-checks.sh`: resolve every path from the script's own directory and the
   build-directory argument; no `cd` to the repository root. Add the names
   `queries` and `ui` (3.3).
3. Vendor ImGui `v1.93.1` files of 3.3 into `$PORT/external/imgui/` (`curl`
   from GitHub), unmodified, with `README.md`.
4. Write `eos-imgui`, `eos-frontend` (globs), `eos_imconfig.h`, `Headless`,
   `Widgets`. With ImGui 1.92+ the font atlas is a texture the renderer
   backend normally creates; with no backend, build it in `Headless` as the
   ImGui docs for backend-less use say. If that is not possible with v1.93.1,
   stop and report.
5. Check `checks/ui_harness.cpp`: two `button`s; `click("B")` makes the second
   report pressed on the next frame and the first not; `drawn("A")` is true; a
   forced `IM_ASSERT` failure is caught as `std::logic_error`; 100 frames run.

**Checks:** inside apple2tc: `ninja -j8 eos-imgui eos-frontend eos-ui_harness`
and `run-checks.sh cmake-build-debug` (all names; 14 + `ui` pass, `queries`
fails with "none" until wave 2: report it). Standalone: `cmake -G Ninja -S
decoded/eos/port -B /tmp/eos-standalone-t1` then `ninja -j8 -C
/tmp/eos-standalone-t1 eos-port-core eos-frontend eos-ui_harness` succeeds.
**Commit:** `$PORT/external/imgui/`, the CMake files, `run-checks.sh`,
`frontend/imgui/*`, `checks/ui_harness.cpp`; `eos: standalone port project and
Dear ImGui (P11 T1)`.

### T4 (sonnet): game texts

**Reads:** section 3.7; `$KB/strings.tsv` rows of d2 T03, T08, T0D, T12,
T17, T1C, T21 S0C and d3 T14 S01, and rows your step 2 search finds;
`$KB/notes/scenes-start.md` sections 6F, 70-73 and 3A;
`$KB/notes/manual-differences.md` rows 8, 10; `$KB/README.md` (TSV rules);
`$PORT/data/embed_data.py`.

1. Write `kb/game-texts.tsv` per 3.7: the letter of d3 T14 S01 after
   "MESSAGE FROM EOS CENTRAL..", the seven briefings (map each sector to its
   mission by the mission name in the text), the mission profile ("You have
   started the <name> Mission. ..."; one template if the name is inserted),
   the four season words in order (list 0 from item $51 "Spring").
2. Library texts: find the Orbit, Class, Module and Activity Library
   descriptions in `strings.tsv`. Write rows only where the owner of a text is
   evidenced; report counts per key kind. Do not guess an owner.
3. Generate `texts.hpp` with `embed_data.py`; add a row-count check to
   `checks/data_parity.cpp` that reads only `$PORT` files.

**Checks:** `run-checks.sh cmake-build-debug data embed`; generator twice, no
diff. Counts: rows per key kind; briefing-letter lines; missions 7/7.
**Commit:** `kb/game-texts.tsv`, `data/embed_data.py`,
`data/generated/texts.hpp`, `data/generated/manifest.tsv`,
`checks/data_parity.cpp`; `eos: game texts for the briefing, profiles and
libraries (P11 T4)`.

### T4a (sonnet): location and moon texts (added after the wave-1 review, Q1)

**Reads:** section 3.7; `$KB/game-texts.tsv` (T4's rows); `$KB/strings.tsv`
rows of d3 T18 S01 (offsets 00 and 4E and the rows that follow in that
sector run); `$KB/notes/scenes-start.md` section 71; `$KB/README.md` (TSV
rules); `$PORT/data/embed_data.py`; `$PORT/checks/data_parity.cpp`.

1. Find the Orbit Library descriptions of Earth's four locations (Low Earth,
   Lagrange 1, Lagrange 2, the Moon) and of the moons of the other planets.
   Map each text to its planet and body by the name in the text or by the
   order evidenced in `scenes-start.md` 71. Write `library-location:<planet>:<body>`
   rows per 3.7. Do not guess an owner: a text whose owner is not evidenced
   is left out and reported.
2. Regenerate `texts.hpp` with `embed_data.py`; update the row-count check in
   `checks/data_parity.cpp` (one line of reason per changed expected value).

**Checks:** `run-checks.sh cmake-build-debug data embed`; generator twice, no
diff. Counts: `library-location` rows and bodies per planet; texts left out.
**Commit:** `kb/game-texts.tsv`, `data/generated/texts.hpp`,
`data/generated/manifest.tsv`, `checks/data_parity.cpp`; `eos: Orbit Library
texts for locations and moons (P11 T4a)`.

### T5 (sonnet): one-step setup, empty slots, fixed rule flags

**Reads:** `$PORT/game/Game.hpp`, `Controller.*`, `Setup.cpp`, `Turn.cpp`
lines 395-526; `state/State.hpp`, `state/serialization.cpp`;
`model/PlayerType.hpp`; `checks/eos_flow_check.cpp`,
`checks/playable_rules_check.cpp`; `$KB/notes/subsystems.md` section 2.6;
`$KB/notes/setup.md` sections 2, 3 (row `401A`) and 4 (R4);
`$KB/notes/scenes-start.md` section 33; `$KB/notes/turn.md` section 4.3 step
11; `data/generated/records.hpp` lines 1-40 (`MissionRecord`).

1. Add `PlayerKind::kEmpty`. A game may start with empty slots: they get
   player type 0, take no turn, are skipped by computer moves, settlement
   accounts and scoring, and cannot be trade partners. No command fills a slot
   later.
2. Add `struct SetupGame { std::size_t mission; std::array<PlayerSetup, 4>
   players; bool shuttles, sponsors, ads; }` to `game::Command`; it runs
   title, mission, colours and players in one step and fails (state unchanged)
   unless mission < 7, at least one Human, names valid for non-empty slots.
   Keep the old commands.
3. Store the three flags in `GameState::PlayMetadata` (evidence: flags `$16`,
   `$19`, `$1A`, `scenes-start.md` section 33, `turn.md` 4.3 step 11). They are
   set only by `SetupGame`; no command changes them. Effects: `shuttles` false
   makes `kLoadMission` fail; `sponsors` false skips the sponsors step (its
   draws too: report the vector or checkpoint that changes). `ads` gates
   the `Advertise` command that T19 adds; T5 only stores it.
4. Add `struct RuleFlags { bool shuttles, sponsors, ads; }` and
   `RuleFlags missionRuleDefaults(std::size_t mission)` (in `Game.hpp` /
   `Setup.cpp`): from the mission record's `flags_1a` low byte, bit 4
   Shuttles, bit 1 Sponsors, bit 0 Ads (`setup.md` 3 row `401A`, 4 R4,
   inferred). Expected: mission 0 Research all off; 2 Shuttle! all on; 1, 3,
   4, 5, 6 Shuttles off, Sponsors and Ads on. If the records give other
   values, stop and report. `SetupGame` still takes the flags from the
   command (the front end fills them from this function).
5. Saves: major version 3 (version 2 rejected); update vector files only where
   the version byte changes.

**Checks:** `run-checks.sh cmake-build-debug model rules flow playable-rules
vector`; new `checks/q_setup.cpp`: SetupGame with Human, Off, Computer, Off
starts; NextQuarter runs 3 times; slot 1 has type 0; all-Off and all-Computer
are rejected; a save/load round trip in memory keeps flags and kinds;
`missionRuleDefaults` for missions 0-6 gives the 7 expected triples of step 4.
**Commit:** the files above; `eos: one-step setup with empty slots and rule
flags (P11 T5)`.

### T22 (sonnet): station location, advanced classes and Cargoliners (KB note)

**Reads:** section 3.9; `$KB/README.md`; `$KB/notes/construction.md`
sections 1, 4 (R1, R5-R8) and 6; `$KB/notes/scenes-construction.md`
sections 35, 40, 42; `$KB/notes/scenes-activities.md` section 36;
`$KB/notes/scenes-start.md` sections 31, 76; `$KB/notes/activities.md`
section 4 (the probe launch and world menu rules); `$KB/notes/turn.md`
section 4.3 steps 2, 3, 14; `$KB/notes/manual-rules.md` rows HC20-HC36,
HA22, HA23; `--help` of `tools/re/view.py`, `scenelog.py`, `records.py`.
Images: `ls /home/ubuntu/eos/p*-work/work/<image>.ram` (the image names in
`construction.md` section 1 and its routine rows); symbols
`/home/ubuntu/eos/p7-work/t10/syms/<image>.txt` where present; decoded scene
logs `/home/ubuntu/eos/p8-work/t9/dec/*.tsv`.

Answer each question by reading code (and scene logs where they exist). Do
not run the emulator; a question that needs a run stays `open` with the run
it needs.

* S1. New station location: what `$D29C-$D2E5` (op 40) writes to `$F46F`
  and `$F470`; is there any path that opens a station elsewhere?
* S2. Class choice (op 35 `$AE30`, `$AFFF`): the items of both pages (the
  "Advanced.." page included), the condition for each, the class codes
  through `$9220`, and what `$AFFF` writes (`$AE16[class]` to `$F470`, 2 to
  `$F46F`?). Read `$AE16` in every image that holds it and give the values.
* S3. Does an advanced station get a destination chosen by the player (op
  36 after 35? which `$60`)? Where do settlement classes go (HC30)?
* S4. When is a class change refused (after a delivery, when complete:
  HC29)?
* S5. Delivery target and place (R7, HC28): the location test at
  `$E1FB-$E209`; is Low Earth special?
* S6. Cargoliner (HC20): the offer condition and what choosing it writes.
* S7. Cargoliner flight: which menu item or op starts it; how the
  destination is chosen; the fuel cost (`$E054`, `$E056`, 2 for a moon),
  the gravity-well test, what `$E62D` does, the flight time and `$F46E`.
* S8. Arrival and return (HC33-HC35): which quarter code moves a
  Cargoliner, what happens to its cargo, and whether it becomes Class 2 at
  Earth.
* S9. Refuelling (HC31, HC32; `turn.md` 4.3 step 3).
* S10. What op 42 shows for each class (the progress line fields), for the
  screen.

1. Write `$KB/notes/stations-advanced.md` per 3.9, one answer row per
   question, `open` where the code read does not settle it.
2. Check: every `inferred` or `observed` row has a `view.py dis` command or
   scene reference that you ran; rerun two of them, chosen with
   `python3 -c "import random; random.seed(22); print(random.sample(range(1, 11), 2))"`,
   and confirm the cited addresses.

**Checks:** `git diff --check`. Counts: questions answered `observed` /
`inferred` / `open`; rules R written; HC rows settled. The report also says
whether the KB shows any creation path other than Low Earth (S1), so the user
can revisit Q15 (b). **Commit:**
`$KB/notes/stations-advanced.md`; `eos: KB note on station location,
advanced classes and Cargoliners (P11 T22)`.

### T2 (sonnet): queries A

**Reads:** section 3.4; `$PORT/game/Game.hpp`, `GameConstants.hpp`,
`finance/Finance.hpp`, `activities/Activities.hpp`, `Turn.cpp` lines
225-393, 400-460; `model/RecordTypes.hpp`; `state/State.hpp`;
`ui/Application.cpp` lines 575-600; `data/generated/texts.hpp`;
`$KB/notes/scenes-start.md` sections 3A, 57, 61, 69;
`$KB/notes/finance.md` section 3; `$KB/notes/activities.md` R1-R3, R7;
`$KB/notes/turn.md` sections 4.4, 4.5.

1. Write `Calendar`, `TopBar`, `Finance`, `Trading`, `Probes`, `Shuttles`,
   `Standings` of 3.4 in `game/queries/`. Use existing services
   (`loan_limit_for`, `available_loan_room`) rather than new formulas.
2. Income Summary: a row gets a value only from a stored field or from a
   formula in `scenes-start.md` 57 / `turn.md` T4 whose inputs the port
   updates; report each empty row as a not-ported line (rule 12).
3. Probe ETA: the rule of `activities.md` (difference of orbit numbers, 1 when
   that is 0); the launch query gives the `option` that `kLaunchProbe`
   accepts for the same target.
4. Check `checks/q_finance.cpp`: a game from SetupGame (mission 0, Human,
   Computer, Off, Off); a deposit of 10.0 shows savings 10.0 and cash down
   10.0; after NextQuarter savings 10.7; quarter 1 = Spring 1996, quarter 5 =
   Spring 1997; standings has 2 rows; launch targets include Earth / The Moon,
   and a launch with the query's ETA succeeds and appears in `probes`;
   `topBar.rules` equals the flags given to SetupGame (one game with all
   three on, one with all off).

**Checks:** `run-checks.sh cmake-build-debug queries model flow`.
**Commit:** `game/queries/{Calendar,TopBar,Finance,Trading,Probes,Shuttles,Standings}.*`,
`checks/q_finance.cpp`; `eos: query layer for finance, probes and standings
(P11 T2)`.

### T3 (sonnet): queries B

**Reads:** section 3.4; `$PORT/game/construction/Construction.hpp`,
`Turn.cpp` lines 1-224; `model/RecordTypes.hpp`; `state/State.hpp`;
`data/generated/texts.hpp`; `$KB/notes/construction.md` sections 3-4;
`$KB/notes/scenes-construction.md` sections 41-47;
`$KB/notes/activities.md` sections 1, 3, R4-R6; `$KB/notes/turn.md` steps
9-10; `$KB/notes/scenes-activities.md` sections 50-52;
`$KB/notes/scenes-start.md` section 76; `$KB/notes/services.md` section 4.6;
`data/generated/records.hpp` (`ModuleRecord` and the module records).

1. Name with evidence the opaque fields the queries need, as accessors in
   `model/RecordTypes.hpp` (no layout change): research goal per type, use
   percent per type, technology demand now/previous, level letter and progress
   per player, modules per activity, station location. A field without
   evidence stays opaque, its query value empty, and it is a not-ported line.
   Facts for the technology record (per player p): level letter `+$30+p`
   (`level_letter_opaque`); level number, i.e. progress, `+$34+p` (`pad_34`,
   already read so by `Turn.cpp:219`; `services.md` 4.6); `+$38+p`
   (`level_number_opaque`) is the ad byte of op 68 that feeds use percent,
   not progress: do not show it. The letter is not clamped: the settlement
   step `$EB64` adds to it with no compare against D (`EC24-EC2C`), so return
   the stored byte.
2. Write `Stations`, `Modules`, `Commerce`, `Research`, `Activities`, `Texts`
   of 3.4. `commerceModuleTypes(player)` = ids 9..27 for which
   `ConstructionService::technology_available` holds with the player's
   letter (`+$30+p`) and number (`+$34+p`) of the module's technology
   (tech index FF: always), plus any id 9..27 the player has placed (a
   traded or delivered module whose level the player lacks), in id order
   (`construction.md` R3, the op 37
   list; ids 28-38 are left out: Dry Dock and the cargo modules have no
   commerce or research tables, `activities.md` section 3). At the start
   this is ids 9, 11, 12, 13, 14, 15, 17, 21, 22, 26. Rows for both screens
   come from this function only; no fixed list in code. Allowed uses for a placed module: from `construction.md`; if the
   notes do not say, allow all three and report it.
3. Check `checks/q_stations.cpp`: from SetupGame, run the placements of
   `checks/flows/02-use.pkeys` through `Controller`; `grid` shows the anchors
   at the same cells; demand of all 16 activities is 200.0 at start (HA1)
   with bucket UpOrEven; module 0 is available. At the start
   `commerceModuleTypes` is exactly {9, 11, 12, 13, 14, 15, 17, 21, 22, 26}
   and `commerceRows`, `researchRows` have those 10 rows in order; in a
   state where player 0's Energy number (`+$34+0` of technology 0) is set to
   50 by the check, player 0 gets 11 rows with Energy Platform (10) second
   and player 1 still 10; with player 0's Transport letter set to `B`,
   SpaceTug (23) joins. After placing a Solar Collector (9) and setting it
   to Commerce through `Controller`, row 9 has count 1 and the others 0;
   `stationsHolding(0, 9)` has that station and anchor; every `levelLetter`
   at start is `A`.

**Checks:** `run-checks.sh cmake-build-debug queries model rules flow vector`.
**Commit:** `model/RecordTypes.hpp`, `game/queries/{Stations,Modules,Commerce,Research,Activities,Texts}.*`,
`checks/q_stations.cpp`; `eos: query layer for stations, commerce and
research (P11 T3)`.

### T6 (sonnet): front-end core and GameSession

**Reads:** sections 3.2, 3.5, 3.6 (New Game Setup); `$PORT/app/Session.*` (save, load and restart
behaviour); `game/Controller.hpp`, `game/Game.hpp`; `state/State.hpp`
(`Blob`, `SaveResult`, `LoadResult`); `frontend/imgui/Widgets.hpp`.

1. Write `frontend/UiState.*`, `Intents.*`, `Format.*`, `app/GameSession.*`
   and the 11 screen headers of 3.5 (declarations only). `GameSession` does no
   file I/O and plays no sound.
2. Implement the transition table of 3.5 in `afterOutcome` and the Title /
   Setup / Gameplay moves; the setup form defaults of 3.6. The three rule
   boxes of the form take `game::missionRuleDefaults(mission)` (T5) when the
   form opens and whenever its mission changes (a UiState helper
   `setMission(ui, mission)`); the player may change them afterwards and
   until Start. After Start nothing in `UiState` or `Intents` can change
   them (no toggle intent exists).
3. `GameSession::apply(const Intents &)` applies every intent in order and
   continues after a refusal; it returns one `Outcome` per intent, and the
   status line names each refused station (3.5).
4. Check `checks/q_session.cpp` (no ImGui): Title -> NewGameSetup -> SetupGame
   -> Gameplay with modal Briefing; a deposit accepted; a withdraw larger than
   savings rejected with a non-empty status; Next Quarter opens News;
   `save()` bytes loaded into a fresh session give the same checkpoint bytes;
   loading 10 garbage bytes fails and leaves the state unchanged;
   `bankPreset` 25% of 100.0 cash is 25.0; a new form has mission 0 and all
   three rule boxes off; `setMission(ui, 2)` turns all three on;
   `setMission(ui, 1)` gives Shuttles off, Sponsors and Ads on;
   `changeUse` gives 1 command with `flag` false for `kModule`, 1 with
   `flag` true for `kStation`, and one per pair for `kAllStations`; a list
   of two commands whose first is refused still applies the second.

**Checks:** `run-checks.sh cmake-build-debug queries ui`.
**Commit:** the files above and `checks/q_session.cpp`; `eos: front-end state,
intents and game session (P11 T6)`.

### T19 (sonnet): NewStation, ShiftStation and Advertise commands

**Reads:** section 3.4 (`NewStation` and `Advertising` rows); `$PORT/game/Game.hpp`, `Game.cpp`,
`Controller.*`, `Setup.cpp` lines 25-60, `Turn.cpp` lines 1-224 and 283-317;
`game/construction/Construction.hpp` (`SelectionRequest`, `select_station`),
`construction/Construction.cpp`; `game/GameConstants.hpp`;
`game/settlement/Settlement.hpp` (`station_quotas`,
`outer_planet_permission`); `model/RecordTypes.hpp` (`Station`, `Planet`);
`$KB/notes/construction.md` sections 2-4 (R1, R5, R6, R9);
`$KB/notes/scenes-construction.md` sections 35, 40, 42; `$KB/notes/turn.md`
section 4.3 steps 2, 6, 7; `$KB/notes/data.md` (planet location slots);
`$KB/notes/activities.md` section 4 R10 and section 5 row 1;
`$KB/notes/manual-rules.md` rows HA7-HA10; `model/RecordTypes.hpp`
(`Technology`); `state/State.hpp` (`PlayMetadata`, the rule flags of T5).

1. Find the evidence for each rule before coding it: licence 250.0
   (`kStationLicenceTicks`) with the first slot free; loans must be 0; permit
   count `$920C` (starts at 1, +1 per TransBase); at most 32 stations per
   player (slot base 0/32/64/96). If any of these has no evidence, stop and
   report what is missing; do not guess. Location: the original opens every
   new station at planet 2 (Earth), body 0 (Low Earth): `$F46F = 2` at
   `$D29C-$D2E5` (`construction.md` R1) and op 42 shows "Orbiting: Low Earth
   / Earth Sys" for a new station (`scenes-construction.md` 42, observed).
   So the command takes a planet and body but accepts only Earth / Low Earth
   now (reason for the others: "New stations open in Low Earth orbit");
   keep the test in one function `newStationLocationAllowed` that T23 may
   widen. Do not look for other location rules (T22 does).
2. Add `struct NewStation { std::size_t player, planet, body; }` to
   `game::Command` (this shape is fixed: T6 builds it); it creates the station record in the next free slot
   of the player as `initializeStations` does, sets owner, planet and
   location, takes the licence and a permit, and fails with the state
   unchanged otherwise. Use `ConstructionService::select_station` if it fits.
3. Add `struct ShiftStation { std::size_t player, station; enum class
   Direction {kUp, kDown, kLeft, kRight} direction; }` to `game::Command`
   (rule R9, op 6D). It moves every cell of the station's two 144-byte cell
   arrays (module and state) one step and fixes each placed tile's anchor
   index, and nothing else. It is refused, with the state unchanged, when the
   edge row or column in that direction holds a module, when the station is not
   the player's, or outside a player turn. The user rules it free: no cost, no
   turn, no other effect; do not look for cost rules. If you find KB evidence of
   per-module state that depends on the absolute cell (not the relative
   neighbours), stop and report it.
4. Write `game/queries/NewStation.{hpp,cpp}` per 3.4 (offer and `canShift`),
   with the reason text for each blocked case.
5. Add `struct Advertise { std::size_t player, activity, kind; }` to
   `game::Command` (op 68, `activities.md` R10, inferred). Price = (kind + 1)
   x 100 tenths (10.0 ... 70.0; one constant `kAdPriceStepTicks = 100` with
   that evidence); strength n = kind + 1. Refused, state unchanged, when the
   Ads flag stored by `SetupGame` is off (HA10), outside the player's turn,
   kind > 6, activity > 15, or cash < price (the original shows "Did not
   Advertise.."; reason text "Not enough cash"). Else: cash -= price; in the
   technology record `activity`, the byte `+$38+player`
   (`level_number_opaque[player]`, which is the ad byte, not a level) += n,
   capped at 200; for every other player q, `+$38+q` -= n, and 0 if that
   would go below 0. Nothing else changes (no turn, no news, no record of the
   ad). Do not rename the field: T3 owns `RecordTypes.hpp` in this wave. If
   R10 and the code you read disagree (cap, floor, who is "other"), stop and
   report.
6. Write `game/queries/Advertising.{hpp,cpp}` per 3.4 (`adOffers`).
7. Check `checks/q_new_station.cpp`: first new station with cash 300.0 and no
   loans succeeds and costs what the rule says; with a loan it fails; with no
   permit it fails; the 33rd fails; the new station accepts a module placement;
   it is at Earth / Low Earth; the same command for Mars / Phobos is refused
   with the state unchanged; `newStationOffer.locations` lists every body of
   the 9 planet records with only Earth / Low Earth allowed.
8. Check `checks/q_shift_station.cpp`: from the placements of
   `checks/flows/02-use.pkeys`, shift right succeeds and every anchor moves by
   one column; `canShift` agrees with the command in all four directions;
   shifting toward an edge whose row or column holds a module is refused and
   the checkpoint bytes are unchanged; shift left then right restores the
   original checkpoint bytes; a shifted station round-trips through
   `save`/`load` bytes; settlement does not change: two copies of the game, one
   shifted, after 3 x NextQuarter have equal players, accounts, technologies,
   probes, vehicles, score and quarter (only station cells differ).
9. Check `checks/q_advertise.cpp`: SetupGame (mission 0, Human, Computer,
   Off, Off) with Ads on: `adOffers` has 7 prices 10.0, 20.0, ..., 70.0, all
   affordable with 200.0 cash; Advertise kind 4 (Television) on activity 0
   takes 50.0 and moves player 0's byte from 50 to 55 and player 1's from 50
   to 45; from a state with player 0's byte at 198 and player 1's at 3 (set
   in the check), kind 6 gives 200 and 0; with
   cash below the price it is refused and the checkpoint bytes are
   unchanged; with Ads off `adOffers.enabled` is false and Advertise is
   refused. Report the start value of the byte if it is not 50.

**Checks:** `run-checks.sh cmake-build-debug queries model rules flow vector
playable-rules`. **Commit:** the files above and
`game/queries/Advertising.*`, `checks/q_advertise.cpp`; `eos: new station,
station shift and advertise commands (P11 T19)`.

### T19a (sonnet): save the ad byte and the permit counter (added after the wave-2 review, Q3)

**Reads:** `$PORT/state/State.hpp`, `state/serialization.cpp`; `model/RecordTypes.hpp`
(`Technology`); `game/Game.hpp`, `Game.cpp`, `Turn.cpp` (`newStationPermits`, `NewStation`,
`Advertise`), `Setup.cpp`; `game/GameConstants.hpp`; `game/settlement/Settlement.hpp`, `.cpp`
(`station_quotas`); `$KB/notes/turn.md` section 4.3; `$KB/notes/construction.md` R1;
`$KB/notes/activities.md` R10; `checks/q_advertise.cpp`, `q_new_station.cpp`, `q_setup.cpp`,
`eos_model_check.cpp`.

1. Save major 4 (`kMajor` 3 -> 4). Write and read the technology byte `+$38+p`
   (`level_number_opaque`, the ad byte of op 68) for every technology and player, after
   `pad_34`; load no longer rebuilds it from the mission record. A blob of major 3 is refused
   as today (`kIncompatibleMajorVersion`); no migration.
2. Permit counter `$920C`: add a per-player field to the saved state (in `PlayMetadata` or the
   player record, your choice; give the evidence in a comment), saved in the same blob.
   SetupGame sets it to 1 (`kBasePermits`); `NewStation` takes one (refused at 0, as now);
   the settlement step that the original uses sets it to 1 + the player's TransBases (class
   >= `$20`, bit 3), as `newStationPermits` counts them now. Find that step in `turn.md` 4.3
   (or the settlement code) first; if the notes do not say when and how `$920C` is set (reset
   or added to), stop and report what you found. `Game::newStationPermits` then returns the
   stored value; the metadata 0x0C start quarter stays as it is.
3. Update the version checks: `q_setup.cpp:101` and `eos_model_check.cpp` (lines that test
   `blob[4] == 3`) to 4; one line of reason each.
4. `checks/q_advertise.cpp`: add the planned case: set player 0's ad byte of activity 0 to 198
   and player 1's to 3 in a state, save it and load the bytes into a fresh game (or set it
   directly if `Game` allows), Advertise kind 6 gives 200 and 0. Add: after one Advertise,
   `save` then `load` gives the same ad bytes (the byte survives a save). Keep the existing
   21-times case.
5. `checks/q_new_station.cpp`: add: the permit count survives `save`/`load`; after a
   NewStation the count is 0 and a second NewStation in the same quarter is refused; after
   NextQuarter (settlement) it is 1 + TransBases again.
6. Do not save technology demand (`+$10`/`+$14`), use percent or charge-last (not asked).

**Checks:** `run-checks.sh cmake-build-debug queries model rules flow vector playable-rules
app-flow playthrough`. **Commit:** `state/State.hpp`, `state/serialization.cpp`, the
`game/` files you changed from the Reads list, `checks/q_advertise.cpp`,
`checks/q_new_station.cpp`, `checks/q_setup.cpp`, `checks/eos_model_check.cpp`; `eos: save
ad bytes and station permits, save major 4 (P11 T19a)`.

### T3a (sonnet): new modules start Inactive (added after the wave-2 review, Q4)

**Reads:** `$KB/notes/construction.md` R2 (the `$F330` state at placement: 2 for kind 1/2
modules, 0 otherwise) and section 3 (module kinds); `$PORT/game/construction/Construction.hpp`,
`Construction.cpp` (placement, `set_use_state`, the `state_byte` writes); `game/Game.cpp`,
`Turn.cpp` (where a placement reaches the model station); `model/RecordTypes.hpp`
(`Station`, `state_cell`); `game/queries/Stations.cpp` (`useOf`); `checks/q_stations.cpp`.

1. Today placement writes `state_byte = rotation` (use nibble 0 = Research) while the
   service's anchor gets `UseState::kInactive`. Per R2, write use 2 (Inactive) in the high
   nibble at placement for kind 1/2 modules and 0 for the others. Find which port field is
   the R2 "kind" (evidence in a comment); if the notes do not tie kind 1/2 to a field the
   port has, stop and report.
2. Make the anchor's `use` and the stored nibble agree after placement for every module.
3. Update expected values this changes (`q_stations.cpp` and any other named check), one line
   of reason each in your report. A vector or flow check that fails for any reason other than
   this nibble: stop and report (do not change vectors without saying which bytes and why).
4. `q_stations.cpp`: add: a fresh Solar Collector (9) counts as research 0, commerce 0 in the
   Research and Commerce rows, and its cell's use is Inactive.

**Checks:** `run-checks.sh cmake-build-debug queries model rules flow vector playable-rules
app-flow playthrough`. **Commit:** the `game/` files you changed, `checks/q_stations.cpp` and any
check whose expected value you changed (named in the report); `eos: new modules start
Inactive (P11 T3a)`.

### T8 (sonnet): Title, New Game Setup, briefing and options

**Reads:** sections 3.3, 3.5, 3.6 (Title, New Game Setup);
`frontend/UiState.hpp`, `Intents.hpp`, `Format.hpp`,
`frontend/imgui/Widgets.hpp`, `Headless.hpp`; `game/queries/Texts.hpp`,
`Calendar.hpp`; `app/GameSession.hpp`; `checks/q_session.cpp`.

1. `frontend/screens/Title.cpp`, `NewGameSetup.cpp`: layouts of 3.6, modals
   Options and Briefing. Load Game emits `LoadRequested`.
2. Check `checks/ui_setup.cpp`: Headless; click New Game; set slot 2 to
   Computer in `UiState`; Start enabled; click Start; the session accepts
   SetupGame; next frame shows Briefing with the first line of the letter
   (`drawn`); with all slots Off, Start is disabled; on Title, clicking Load
   Game emits `LoadRequested`; choosing Shuttle! in the mission combo ticks
   all three rule boxes and choosing Research clears them, and a box the
   player then ticks reaches `SetupGame`.

**Checks:** `run-checks.sh cmake-build-debug ui queries`. **Commit:** the
screen files and the check; `eos: title and new-game setup screens (P11 T8)`.

### T9 (sonnet): top bar, tab bar, Station Builder

**Reads:** sections 3.3, 3.5, 3.6 (Top bar, F1 Stations); `frontend/*.hpp`;
`frontend/imgui/*.hpp`;
`game/queries/{TopBar,Stations,Modules,NewStation,Calendar}.hpp`;
`app/GameSession.hpp`; `checks/q_stations.cpp`, `checks/q_new_station.cpp`,
`checks/q_shift_station.cpp`; `game/queries/Commerce.hpp`, `Research.hpp`.

1. `frontend/screens/TopBar.cpp` (top bar, tab bar with the Shuttles tab only
   when `topBar.rules.shuttles`, bottom status line; Save Game emits
   `SaveRequested`) and `StationBuilder.cpp` per 3.6, with the New
   Station modal and the four Shift buttons (labels `Shift Up`, `Shift Down`,
   `Shift Left`, `Shift Right`; disabled by `canShift`; arrow keys do the same
   while `ui.gridFocused`). Grid cells are `eos::imgui::selectable`s labelled
   `cell:<index>`. The inspector's use control: buttons `Use: Research`,
   `Use: Commerce`, `Use: Inactive` (only the uses the module allows), scope
   selectables `Scope: module`, `Scope: station`, `Scope: all stations`
   (labels with the module name are drawn as text), button `Apply`, built
   with `Intents::changeUse` (3.5; for all stations pass
   `stationsHolding`). Also `screens/StationPanel.{hpp,cpp}`:
   `drawStationPanel(game, ui, out)` above the grid, for now name, class,
   start date, "Orbiting: <body> / <planet>" and crew from `stations`; T24
   replaces its body.
2. Check `checks/ui_stations.cpp`: select module 0, click `cell:52`; the grid
   query shows module 0 there; select it and click Commerce for a commerce
   module placed the same way; the use changes; New Station: Mars / Phobos
   is drawn greyed and a click on it changes nothing; pick Earth / Low
   Earth, Open: `stations` has one more row, at Low Earth. Use scopes, on a
   station A with three Solar Collectors and a station B with one, all
   Inactive and with enough support (place Command, Logistics, Station
   Power first): `Scope: module` + `Use: Commerce` changes 1 in A;
   `Scope: station` the other 2 in A and none in B; `Scope: all stations`
   with `Use: Research` changes all 4 (counts from `commerceRows`,
   `researchRows`); click Shift Right: the module
   is at `cell:53`; with a module in the right-hand column, Shift Right is
   disabled and a click changes nothing; Next Quarter opens News. With the
   Research defaults (Shuttles off) no "Shuttles" tab is drawn and F7 leaves
   the tab unchanged; in a game set up with Shuttles on the tab is drawn.

**Checks:** `run-checks.sh cmake-build-debug ui queries`. **Commit:** the
screen files (with `StationPanel.*`) and the check; `eos: top bar and
station builder (P11 T9)`.

### T10-T15 (haiku): gameplay screens

**Reads:** sections 3.3, 3.5, 3.6 (your screen); `frontend/*.hpp`;
`frontend/imgui/*.hpp`; the query headers in your row; `app/GameSession.hpp`;
`checks/ui_harness.cpp` (pattern of a Headless check).

| Task | Files | 3.6 part | Queries | Check clicks (each must change the named query) |
| --- | --- | --- | --- | --- |
| T10 | `screens/BalanceSheet.cpp`, `checks/ui_balance.cpp` | F2 | Finance, Trading | 50% deposit then Deposit -> `bank.savings`; Borrow 10.0 -> `bank.loans` |
| T11 | `screens/Commerce.cpp`, `checks/ui_commerce.cpp` | F3 | Commerce, Activities, Advertising, TopBar | game with Ads on; 10 rows drawn (Solar Collector .. Building Platform); with player 0's Energy number set to 50 in the state, 11 rows, Energy Platform drawn; with 11 rows and a display height at which the table region holds fewer rows (report the height) the last row is not `drawn` and is `drawn` after the check scrolls the table to its end (`ImGui::SetScrollY` inside the table, or a `UiState` scroll request); `+1.0` on a commerce row -> `charge` +10 ticks; a grid tile -> detail shows its name; select Television, click Advertise -> `topBar.cash` 50.0 lower; in a game with Ads off "Advertise" is not drawn |
| T12 | `screens/Research.cpp`, `checks/ui_research.cpp` | F4 | Research, Activities | 10 rows drawn, 11 with Energy number 50 as in T11; `Breakthrus` on a research row -> `goal` |
| T13 | `screens/Probes.cpp`, `screens/Shuttles.cpp`, `checks/ui_probes.cpp` | F5, F7 | Probes, Shuttles, Calendar | game with Shuttles on; Launch Probe, Earth / The Moon, Launch -> one more `probes` row; Load Module on the first flight -> `ownCargo` |
| T14 | `screens/Standings.cpp`, `checks/ui_standings.cpp` | F6, modals News and MissionEnd | Standings, Activities, Calendar | 16 rows drawn; MissionEnd drawn when the phase is mission end (Research mission: Next Quarter until then, at most 12 times) |
| T15 | `screens/Encyclopedia.cpp`, `checks/ui_encyclopedia.cpp` | Encyclopedia | Texts, Modules, Activities | each of the 5 topics opens; search "Mars" keeps the Planets topic with Mars |

Steps for each task:

1. Implement `draw<Name>` as 3.6 lists the content, with the `eos::imgui`
   widgets; numbers only from the queries; `notPorted` for an empty optional;
   actions only through the `Intents` helpers.
2. Write the check of your row with a game from SetupGame (mission 0, slot 1
   Human, slot 2 Computer; rule flags off unless your row names one); each click is followed by `GameSession::apply` of
   the produced intents and a query read.
3. If 3.6 names content your queries do not provide, draw `--` and report it
   as a not-ported line; do not compute it in the screen.
4. (T15 only; added after the wave-3 review, Q6 answer b).) Add to
   `frontend/UiState.hpp`: `std::string encyclopediaSearch;` (the search field
   of 3.6; the filter keeps a topic when an entry name contains the text) and
   dedicated station-panel fields `cargoPlanet`, `cargoBody`, `moveLocation`.
   Switch `frontend/screens/StationPanel.cpp` from `probePlanet`/`probeBody`
   (Cargoliner destination) and `newStationPlanet`/`newStationBody` (Move
   target) to the new fields, so choosing a Cargoliner destination or a move
   no longer changes the Launch Probe or New Station selection. Adjust
   `checks/ui_advanced.cpp` only if it sets those fields. All existing `ui`
   checks must keep passing.

**Checks:** `run-checks.sh cmake-build-debug ui`. **Commit:** the files of
your row (T15 also `frontend/UiState.hpp`, `frontend/screens/StationPanel.cpp`
and, if changed, `checks/ui_advanced.cpp`); `eos: <screen> screen (P11 T<n>)`.

### T23 (sonnet): advanced station, delivery and Cargoliner commands

**Reads:** sections 3.4 (`Advanced`, `NewStation` rows), 3.9;
`$KB/notes/stations-advanced.md`; `$KB/notes/construction.md` section 4
(R5-R8); `$PORT/game/Game.hpp`, `Controller.*`, `Turn.cpp`;
`game/construction/Construction.{hpp,cpp}` (`deliver`,
`DeliverCargoCommand`, `calculate_class`); `game/queries/NewStation.*`,
`Stations.hpp`; `model/RecordTypes.hpp` (`Station`); `state/State.hpp`;
`game/settlement/Settlement.hpp`.

1. Port only the rules of `stations-advanced.md` and `construction.md` R6-R8
   whose confidence is `observed` or `inferred`. A rule that is `open` is not
   ported: its query part is empty or `allowed = false` with reason "not
   ported", and it is a not-ported line (rule 12). If the note contradicts
   the port's `calculate_class`, stop and report (`deliver`: step 1a).
1a. (Added after the wave-3 review, Q5 answer a).) Known contradictions, settled:
   - Rewrite `ConstructionService::deliver` (`game/construction/Construction.cpp`,
     about lines 336-369) to R7: completion by class (Hospital T >= 12, Dry Dock 20,
     Catcher 8, Materials Plant 32, Fabrication Plant 40, Explorer 15, Settlement 12,
     Fuel Depot 20, Ore Mine 36, Colony 100 cargo + 40 ore; T = sum of the four
     counters `$F290-$F293`); payment from ready stock or cash (R7 message 12); any
     module the class accepts (27/28 included). Update the expectations in
     `checks/eos_rules_check.cpp` (about lines 327-331) to R7, with a one-line
     comment giving the reason for each changed expectation.
   - Store fuel (`$F28E`), ore (`$F28F`), the four counters (`$F290-$F293`) and
     arrival (`$F46E`) in `model::Station::metadata` bytes 0x14-0x19 (in this order:
     0x14 fuel, 0x15 ore, 0x16-0x19 counters; arrival in 0x1A if it needs a byte of its
     own, else report where it went). These offsets are port-chosen, not evidenced:
     mark each accessor with a comment "port-chosen offset, not from the original".
     Metadata is saved already: the save format stays major 4 (no version change).
     `Turn.cpp` station ore may read the new accessor only if R7/R8 say so; otherwise
     leave it and report.
   - Refusal texts go through the query layer: for each command (`ChooseClass`,
     `Deliver`, `MoveStation`, `LaunchCargoliner` if added) a `can<Command>` query in
     `game/queries/Advanced.hpp` returns `{bool allowed; std::string reason;}` with the
     original's text. Commands keep returning `bool` (as T19 did); `Controller::process`
     is not changed in signature.
2. Commands, shapes fixed (T24 builds them): `struct ChooseClass {
   std::size_t player, station; std::uint8_t classCode; }` (R6, S2-S4);
   `struct Deliver { std::size_t player, station, module; bool
   fromReadyStock; }` (R7, S5; through `ConstructionService::deliver`; the
   target station search of R7); `struct LaunchCargoliner { std::size_t
   player, station, planet, body; }` (S7), added only when S7 is not
   `open`. Each is refused with the state unchanged and the original's
   message as the reason ("Bad Cargo for <class>", "Couldn't find that
   station in orbit", "Trapped in Gravity Well", ...).
2a. (Added after the wave-1 review, Q2.) The Tools item "Planet" move
   (op 43 -> 36 -> 4A; `stations-advanced.md` S1-S3, R1-R3): `struct
   MoveStation { std::size_t player, station; std::uint8_t location; }`,
   with the location rules and refusals the note gives; the move by class
   choice (`$AE16` table) is part of `ChooseClass`. Add the case to
   `q_advanced.cpp`: a valid move changes the station's location, a refused
   one leaves the checkpoint bytes unchanged.
3. Quarter-end movement of a Cargoliner (S8) only when S8 is not `open`,
   as a separate function called from the settlement step that T22 names;
   do not port the colony supply chain (settlement step 3 stays blocked).
4. `newStationLocationAllowed` (T19): widen it only if S1 shows another
   creation location; Q15 (b) is not done here (D14).
5. `game/queries/Advanced.{hpp,cpp}` per 3.4.
6. Check `checks/q_advanced.cpp`: a station with Command and Logistics has
   Class 2 among `classChoices`; Space Hospital is offered or refused as
   R6/S2 say; with Space Hospital chosen, Deliver of module 27 from cash
   adds 1 to the counter and takes its price; the 12th completes the station
   (R7, HC21) and the 13th is refused; a Settlement Life module is refused
   with "Bad Cargo"; Cargoliner is offered only with a Propulsion Unit placed
   and a completed Dry Dock (R6); if `LaunchCargoliner` exists: a launch
   with too little fuel is refused, a valid one takes the fuel cost of the
   `$E056` table and arrives as S8 says after NextQuarter. Every refusal
   leaves the checkpoint bytes unchanged.

**Checks:** `run-checks.sh cmake-build-debug queries model rules flow vector
playable-rules`. Counts: rules ported, rules left open. **Commit:** the files
above, `game/queries/Advanced.*`, `checks/q_advanced.cpp`,
`checks/eos_rules_check.cpp` (step 1a); `eos: advanced
stations, delivery and Cargoliner commands (P11 T23)`.

### T16 (sonnet): the native app (SDL3)

**Reads:** sections 3.1, 3.3, 3.5, 3.8; `frontend/**/*.hpp`; `app/GameSession.hpp`;
`$PORT/CMakeLists.txt`; `$PORT/external/imgui/backends/imgui_impl_sdl3.h`,
`imgui_impl_opengl3.h`; SDL3 headers `SDL_dialog.h`, `SDL_video.h`,
`SDL_events.h` of the pinned version.

1. Bring in SDL3 `release-3.4.22`: first `find_package(SDL3 3.4 CONFIG
   QUIET)`, else `FetchContent` of the release tarball pinned with `URL_HASH
   SHA256=` (compute the hash once and write it in the CMake), static
   (`SDL_STATIC ON`, `SDL_SHARED OFF`), only when `EOS_BUILD_APP` is on.
   Renderer: `imgui_impl_opengl3`, OpenGL 3.3 core. (If the user picks
   another D8/Q11 option, the coordinator rewrites this step before the
   wave.) If
   the configure fails for a missing system package, stop and report the
   package list.
2. `frontend/host/Main.cpp`: SDL3 window 1280x720, resizable, title "Earth
   Orbit Stations", OpenGL 3.3 core context; `ImGui_ImplSDL3_InitForOpenGL`,
   `ImGui_ImplOpenGL3_Init`; loop: events (F1-F7, Esc per 3.5, then
   `ImGui_ImplSDL3_ProcessEvent`; quit), new frame, draw the screen for
   `UiState`, apply intents, `afterOutcome`, render.
3. `frontend/host/FileDialogs.{hpp,cpp}`: `SDL_ShowSaveFileDialog` /
   `SDL_ShowOpenFileDialog` with the `.eos` filter of 3.5; the callback only
   stores the chosen path in a queue that the main loop drains (it may run on
   another thread); the loop does the file read or write and calls
   `GameSession::save`/`load`. Add `.eos` to a saved name without a suffix.
   Keep it thin: no own dialog UI.
4. Target `eos-modern` becomes this executable; the old target moves to
   `eos-modern-a2` until T17.
5. Check `checks/ui_playthrough.cpp` (no SDL): Title, setup (Human, Computer,
   Off, Off) on Research with the Shuttles box ticked, Briefing, every tab
   F1-F7 via `UiState`, an ad bought (Ads box ticked too), place a module, shift the
   station, open a new station, deposit, launch a probe, save to bytes and load them back,
   Next Quarter on the Research mission until MissionEnd, Restart, Title.
   Every frame without an ImGui assert.
6. Start `eos-modern` once under `timeout 5` with `DISPLAY` set if present;
   report whether a window opened.

**Checks:** `ninja -j8 eos-modern`; `run-checks.sh cmake-build-debug ui
queries`. **Commit:** `frontend/host/*`, `$PORT/CMakeLists.txt`, SDL files if
vendored, `checks/ui_playthrough.cpp`; `eos: native SDL3 Dear ImGui app (P11
T16)`.

### T24 (sonnet): station panel for advanced stations and Cargoliners

**Reads:** sections 3.3, 3.5, 3.6 (F1 Stations); `frontend/*.hpp`;
`frontend/imgui/*.hpp`; `frontend/screens/StationPanel.*`,
`StationBuilder.cpp` (the call of `drawStationPanel` only);
`game/queries/Advanced.hpp`, `Stations.hpp`, `Modules.hpp`;
`app/GameSession.hpp`; `checks/q_advanced.cpp`, `checks/ui_stations.cpp`.

1. Add `chooseClass`, `deliver`, `moveStation` (a `Move` button with a
   location combo; added after the wave-1 review, Q2), `launchCargoliner`
   (the last only if T23 added the command) to `frontend/Intents.*`.
2. Replace the body of `drawStationPanel` with the Station panel of 3.6
   (labels `New Class`, `Deliver`, `Launch`; destination entries
   `dest:<planet>:<body>`); every empty optional through `notPorted`.
3. Check `checks/ui_advanced.cpp`: the New Class combo lists
   `classChoices`; choose Space Hospital (if offered) -> `classInfo.className`
   changes; select a Space Hospital module, click `Deliver` -> the progress
   line shows 1 of 12; the Cargoliner part is drawn, or `--` when T23 left
   it out.

**Checks:** `run-checks.sh cmake-build-debug ui queries`. **Commit:**
`frontend/Intents.*`, `frontend/screens/StationPanel.cpp`,
`checks/ui_advanced.cpp`; `eos: station panel for advanced stations (P11
T24)`.

### T17 (haiku): delete the Apple II front end

**Reads:** section 3.1, 3.8; `$PORT/CMakeLists.txt`; `checks/CMakeLists.txt`;
`checks/run-checks.sh`; `data/embed_data.py` (the functions that write
`ui_routes.hpp` and `ui_titles.hpp`); `checks/data_parity.cpp` lines 250-300.

1. `git rm`: `a2/`, `engine/`, `ui/`, `ports/`, `app/Session.*`,
   `checks/eos_host_check.cpp`, `visual_state_check.cpp`,
   `app_flow_check.cpp`, `gameplay_scene_check.cpp`, `playthrough_check.cpp`,
   `playthrough.tsv`, `data/generated/ui_routes.hpp`, `ui_titles.hpp`; drop
   their CMake lines, `eos-modern-a2`, `eos-modern-run`, the generator
   functions for the two headers, the route part of `data_parity.cpp`, and the
   run-checks names `host visual startup app-flow gameplay-scene playthrough`.
2. Before each deletion, `grep -rn '<file name>' $PORT` outside the files
   being deleted; if a remaining file uses it, stop and report.

**Checks:** full Debug build; `run-checks.sh cmake-build-debug` (all
names); `grep -rn 'apple2tc/\|io_poke\|a2host\|a2io' $PORT --include=*.cpp
--include=*.hpp --include=*.txt` = 0 lines. **Commit:** the deletions and
edits; `eos: remove the Apple II front end (P11 T17)`.

### T20 (sonnet): cut the KB and disk inputs out of the port

**Reads:** section 3.8; `$PORT/data/embed_data.py`; `$PORT/checks/gate.py`;
`$PORT/checks/run-checks.sh`; `$PORT/checks/data_parity.cpp`;
`$PORT/data/generated/manifest.tsv`; `$KB/README.md`.

1. Move `embed_data.py` to `$KB/port-data/embed_data.py` and `gate.py` to
   `$KB/port-data/gate.py` with `git mv`; the generator keeps writing
   `$PORT/data/generated/` (output path an argument with that default). The
   disk-image directory becomes an argument (default the current path).
2. Add `$KB/port-data/check-embed.sh` (reruns the generator, `cmp` on the
   outputs, as the old `embed` check) and drop the names `gate` and `embed`
   from `$PORT/checks/run-checks.sh`.
3. `data_parity.cpp` reads only `$PORT` files (manifest hashes).
4. Grep: `grep -rn '\.\./\.\./\|/home/ubuntu\|decoded/eos/kb' $PORT
   --include=*.py --include=*.sh --include=*.txt --include=*.cpp
   --include=*.hpp --include=CMakeLists.txt` finds only evidence comments;
   report the count of comment lines.

**Checks:** `run-checks.sh cmake-build-debug` (all names);
`$KB/port-data/check-embed.sh`; `python3 $KB/port-data/gate.py`.
**Commit:** the moved and edited files; `eos: move the port's data generator
and gate to the KB (P11 T20)`.

### T18 (haiku): close

**Reads:** sections 3.2, 3.8; `$PORT/README.md`; `checks/run-checks.sh`.

1. Debug and Release inside apple2tc: build all port targets,
   `run-checks.sh` all names; both pass.
1a. (Added after the T18 stop, Q8 answer a).) In `checks/eos_rules_check.cpp` add a
   `--vectors <dir>` argument; its default is the `vectors` directory next to the source file,
   found from `__FILE__` the same way `checks/data_parity.cpp` finds its manifest. Replace the
   literal `"decoded/eos/port/checks/vectors/core.tsv"` (line 64) with `<dir>/core.tsv`. In
   `checks/run-checks.sh` (the `rules)` line) pass `--vectors "$port/checks/vectors"`.
2. Standalone: copy `$PORT` to `/tmp/eos-port-copy` (`cp -r`), `cmake -G
   Ninja -S /tmp/eos-port-copy -B /tmp/eos-port-copy/build
   -DCMAKE_BUILD_TYPE=Debug`, `ninja -j8`, `run-checks.sh build`; all pass.
3. Rewrite `$PORT/README.md`: standalone build, directories (3.2), layer
   rules (rule 6), the `.eos` saves, the check names, where the generator now
   lives. Layer greps of rule 6 = 0.
4. Write `$PORT/PLAYTEST.md`: one line per screen of 3.6 to try by hand
   (window, mouse, F-keys, save and load through the dialog, a full Research
   mission).

**Checks:** steps 1-2 result lines (step 2: 8 of 8); layer grep counts. **Commit:**
`README.md`, `PLAYTEST.md`, `checks/eos_rules_check.cpp`, `checks/run-checks.sh` (step 1a); `eos: close P11 (README, playtest list)`.

## 5. Exit criteria

* A copy of `decoded/eos/port/` alone configures, builds and passes
  `run-checks.sh` (T18 step 2); the apple2tc root only `add_subdirectory()`s
  it.
* No file under `$PORT` includes `apple2tc/`, links `a2host`, `a2io` or
  `sokol`, or names a path outside `$PORT` except in evidence comments.
* `eos-modern` is an SDL3 + Dear ImGui executable; saves are `.eos` files
  chosen in the native dialog; the core takes and returns bytes only.
* Every screen of 3.6 has a draw function and a `ui_*` check that clicks at
  least one action and sees the game change through a query; the `ui` checks
  link no SDL.
* `ui_playthrough` reaches MissionEnd from Title with no ImGui assert.
* F3 and F4 list `commerceModuleTypes`: the 10 starting types, more as
  technology levels allow, in a vertically scrolling table (T3, T11, T12
  checks); Advertise is drawn and charges 10.0-70.0 only with the Ads
  flag on (T19, T11); the Shuttles tab and F7 exist only with the Shuttles
  flag on, whose default comes from the mission (T5, T6, T9); a level letter
  is shown as stored, not clamped (T3).
* A module's use can be set for the module, its station, or all the
  player's stations (T6, T9 checks); New Station offers a location tree
  with only the evidenced locations enabled (T19, T9).
* `stations-advanced.md` answers S1-S10 or marks them open (T22); every
  advanced-station or Cargoliner action it settles is a command with a check
  (T23) and a panel control (T24); every one it leaves open is drawn
  disabled with `--` and has a section 8 row.
* `frontend/` contains no game rule (T10-T15 reports: no computed values).
* Section 8 lists every `--` shown and every rule a task could not port.
* `tests/run-tests.sh` passes at each wave end.

## 6. Not in this phase

* **Graphics and sound.** Module pictures, class icons, connection triangles,
  the title picture, and all sound (the old T7) come in a later phase (Q8).
* **Viewing computer players' stations** (follow-up from Q7). A read-only
  screen of a computer player's stations, as the original showed them being
  built. Later phase.
* **Porting the blocked settlement rules** (section 8). Screens show `--`.
* **Adding players after setup.**
* **Advanced-station and Cargoliner rules that T22 leaves open**, and the
  colony supply chain (settlement step 3, blocked): drawn disabled, listed in
  section 8, for a later phase with a run of the original.
* **What an ad does to the market.** T19 ports the purchase (cash and the
  `+$38` bytes); the use-percent step that reads those bytes is blocked
  (section 8), so an ad changes nothing else yet.
* **Changing the rule flags during a game** (the original's Goodies toggles,
  HS6): flags stay fixed for the whole game once it starts (Q3, Q14
  answered).
* **The `imgui_impl_sdlgpu3` renderer**: OpenGL 3 first (D8).
* **A headless replay of the native window.** `ui_playthrough` drives the same
  screens without a GPU; pixel hashes are not checked.

## 7. Decisions and open questions

User answers of 2026-12-20:

* **D1.** No change to the top-level `external/`. Every third-party library is
  vendored (or fetched) under `decoded/eos/port/external/` (rule 2).
* **D2.** As written: the P9-P10 review rule D12 (no screen-title literal in `ui/`)
  does not apply to `frontend/`; game names and texts still come from
  generated data. `ui_routes.hpp` and `ui_titles.hpp` stop being generated
  (T17); the KB tables stay.
* **D3.** Delete the Apple II front end, `eos-modern-run` and the checks
  `host`, `visual`, `startup`, `app-flow`, `gameplay-scene`, `playthrough`.
* **D4.** Multiple saves through the native open/save dialog, suffix `.eos`.
  The game core takes and returns bytes; the host does the file I/O; checks
  round-trip in memory. The single-slot `FileSaveStorage` and `EOS_SAVE_DIR`
  go (T17).
* **D5.** Save major version 3.
* **D6.** Start needs at least one Human.
* **D7.** As written: a News modal after each Next Quarter.
* Q2: players are fixed at setup. Q3: rule flags fixed at setup. Q4: F7
  Shuttles. Q5: Trading is Part 3 of the Balance Sheet. Q6: letter + progress.
  Q7: selector over humans only (computer stations view: section 6). Q8: no
  pictures, no sound this phase (T7 dropped). Station shift (added
  2026-12-20): free UI convenience, `ShiftStation` in T19, buttons in T9. Q9: `NewStation` command (T19)
  with the button at the top of the station list. Q10: `--` with a "not
  ported" tooltip, all listed in section 8.

* **D8 (Q1, confirmed by the user 2026-12-20).** SDL3 `release-3.4.22` + Dear ImGui
  `v1.93.1` with the official `imgui_impl_sdl3` platform backend and
  `imgui_impl_opengl3` renderer, C++17 (neither library needs C++20, so the
  port keeps its standard; UI.md's C++20 is not adopted). Reasons: the port
  is standalone and owes apple2tc's sokol nothing; SDL3 gives window, input,
  GL context and, through `SDL_ShowOpenFileDialog`/`SDL_ShowSaveFileDialog`,
  the D4 dialogs with no extra library, and audio for the later sound phase;
  both backends are maintained in ImGui itself. OpenGL 3 rather than
  `imgui_impl_sdlgpu3`: it runs on WSL and older drivers, and GPU-API choice
  can wait for the graphics phase. Against: current sokol + sokol_imgui needs a
  separate dialog library (nativefiledialog-extended needs GTK3 or a portal;
  tinyfiledialogs shells out to zenity/kdialog) and sokol_imgui lags ImGui
  releases; GLFW + OpenGL 3 also needs a dialog library and has no audio.
  SDL3 comes in by `FetchContent` pinned by URL and SHA-256 (first
  `find_package(SDL3 3.4 CONFIG)`), built static; vendoring the SDL source
  (~tens of MB) is the alternative if the build must work offline (Q11). The
  headless `ui_*` checks use no backend, so a later backend change touches
  only T16. Linux packages to build SDL3 with X11, GL and dialogs:
  `build-essential cmake ninja-build pkg-config libx11-dev libxext-dev
  libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxfixes-dev
  libxkbcommon-dev libgl-dev libegl-dev libdbus-1-dev libasound2-dev
  libpulse-dev`; add `libwayland-dev wayland-protocols libdecor-0-dev` for
  Wayland. At run time the dialogs need `xdg-desktop-portal` with a backend
  (e.g. `xdg-desktop-portal-gtk`) or `zenity`. Missing here today:
  `libdbus-1-dev`, `libxkbcommon-dev`, `libwayland-dev` (and the X11 ones are
  not confirmed).

* **Q11. SDL3 source: fetch or vendor. Answered: (a).** (a) `FetchContent` pinned by URL and
  hash (needs network at the first configure; small repository); (b) vendor
  the SDL3 release source under `$PORT/external/SDL/` (offline builds, a large
  commit); (c) require an installed SDL3 (`find_package` only). Recommend (a)
  with `find_package` first.
* **Q12. Evidence comments after the split. Answered: (a) now.** Port code cites
  `kb/notes/...` sections for its rules. Once the port leaves apple2tc these
  point to another project. (a) Leave them as references to the apple2tc KB;
  (b) copy the cited note sections into `$PORT/docs/evidence/` (a later
  task); (c) strip them. Recommend (a) now, (b) when the split happens.

User review of 2026-12-20 (Commerce, Research, tech level, Shuttles):

* **D9 (Q13 answered: the original's rule).** F3 and F4 show one row per
  id of `commerceModuleTypes(player)`: the types 9..27 whose technology need
  the player meets (the op 37 module-list rule, `construction.md` R3), plus
  any type 9..27 the player has placed, in id order, every row also at count
  0. At the start that is ids 9 Solar Collector, 11 Chemical Lab, 12 Space
  Telescope, 13 Weather Center, 14 Computer Lab, 15 Communications, 17
  Resource Platform, 21 Pharmaceutic Lab, 22 ShuttlePort, 26 Building
  Platform (verified: the types 9-28 with `tech_index` FF in `records.hpp`;
  every level number `+$34` is 0 at start). Then, e.g., Energy Platform,
  Deep Space Relay, Forestry Lab, Agriculture Lab, Biology Lab join at A 50
  in their technology; SpaceTug, Space Alloys Lab, Fabrication Lab at B;
  Space Hospital at B 50. Why 9..27: the income step runs for m = 9..27
  (`turn.md` 4.3 step 8) and all of them have a base charge; the original's
  op 37 list on these screens also shows 28-38 (Dry Dock and cargo modules,
  no commerce or research tables): left out (**chg**). The tables scroll
  vertically with a frozen header (3.6).
* **D10. Advertise on F3.** In the activity detail of F3 only (the original
  offers it from the commerce Activities view, not from research: op 38
  `$60 != $53`, HA10), and only with the Ads flag. Seven entries with full
  names Pamphlet, Newspaper, Magazine, Radio, Television, Holovision,
  Orbital (design text) and costs 10, 20, ..., 70 MCr (game data: list after
  "Type of Ad?" in `strings.tsv` d3 T11 S01 offset 9C, spelled Pamphlet,
  NwsPapr, Magazine, Radio, Televsn, Holovsn, Orbital; prices 100 x (k+1)
  tenths, table `$E010`, `activities.md` R10; both drawn on screen 68,
  `scenes-start.md` section 68, observed). The purchase is ported as
  `Advertise` (T19); its market effect is not (section 6, section 8).
* **D11. Tech letters are shown as stored.** The original's level update
  (`$EB64`, `EC24-EC2C`) adds to the letter with no cap at D, and the trade
  gift copies the donor's level (`finance.md` 4.8-4.9), so E and above are
  possible; screens show the letter as stored. Colour of E and above = D's
  (design choice: the original's colour lookup `$9204 + ($44 - letter)`,
  `activities.md` R11, has no entry for them). Verified by reading the code
  (inferred); no recording has reached E (not observed). In this phase the
  port's settlement does not raise letters (`kTechnologyLevels` placeholder),
  so only a technology gift can change them.
* **D12 (Q14 answered). Rule flags: mission defaults, the player's choice at
  setup, then fixed.** The original gates the Shuttles menu entry on `$16`,
  whose start value is the mission header bit (`flags_1a`: Research all off,
  Shuttle! all on, the other five Shuttles off with Sponsors and Ads on);
  its Goodies can flip the flags at any time (HS6), which the port does not
  copy. `missionRuleDefaults` (T5) gives the defaults; the setup form sets
  the three boxes from it whenever a mission is chosen and the player may
  change them until Start (T6, T8); after Start no intent or command changes
  them (T5 stores them only in `SetupGame`, T6 has no toggle intent). The
  tab bar and F7 show Shuttles only when the flag is on (T9); the F-key order
  is unchanged (Shuttles is last).
* **D13. Use scopes on the Stations screen.** The inspector sets Research,
  Commerce or Inactive for (a) the selected module, (b) every module of its
  type on this station, (c) every module of its type on all the player's
  stations. The original offers (a) and (b): op 47 "Use for:" and key G,
  which repeats the change for every cell of the type in the current
  station until one fails (`construction.md` R4, HC9). (c) is **chg**, a UI
  convenience with no command of its own: the front end sends one (b)
  command per station from `stationsHolding` (3.4, 3.5), so the game rules
  (Command and Logistics placed, support supply >= demand, R4) apply per
  station; a station that refuses is named in the status line and the others
  keep their change. Note: the port's (b) is all-or-nothing per station
  (`Turn.cpp:308-316` writes the station back only on success), where the
  original's key G keeps the changes made before the first failure; this
  plan does not change that (section 8 row).
* **D14. New Station location, advanced stations and Cargoliners.** The
  original opens every new station in Low Earth orbit (`$F46F = 2`,
  `construction.md` R1; op 42 shows "Orbiting: Low Earth / Earth Sys",
  observed). Other places come from an advanced class (HC30: `$AFFF` stores
  `$AE16[class]` and 2, values 0 in the image read) or from a Cargoliner
  flight (fuel table `$E056`, `$E62D`; HC31-HC35 open). The class choice
  (R6) and delivery (R7) are code-read; the location rules, class-change
  limits and the whole Cargoliner flight are not (`construction.md`
  section 6). So: the New Station modal has the location chooser, with only
  Earth / Low Earth enabled (T19); T22 answers S1-S10 in a KB note; T23 ports
  what T22 settles (class choice, delivery, launch, arrival) and leaves the
  rest disabled and listed; T24 draws the panel.
  **Q15 answered (c):** the port follows the original now: the chooser shows
  every body, only Earth / Low Earth enabled, the others disabled with the
  reason "New stations open in Low Earth orbit". Whether to allow other
  creation locations as a port convenience (Q15 (b)) is revisited after T22
  reports; (b) would skip the Cargoliner trips the missions are built around
  (Lunar Base, Mars Rescue, Space Colony) and make them easier.

Answered in this revision: Q13 (D9, the original's rule), Q14 (D12,
defaults then free choice at setup, fixed after Start), Q15 (D14, follow the
original now, revisit after T22). No question is open.

Not settled:

* Whether ImGui v1.93.1 builds its font atlas without a renderer backend in
  the way `Headless` needs (T1 step 4 stops if not).
* Whether the KB has evidence for every `NewStation` rule (permit growth,
  allowed locations, outer planets); T19 stops if not, and the New Station
  button then waits.
* Library description texts: which `strings.tsv` rows belong to which planet,
  class, module or activity (T4 writes only evidenced rows).
* The data generator and the gate stay in apple2tc's KB side (T20); the
  standalone port then cannot regenerate `data/generated/` by itself. Moving
  the disk images and KB into the port is not planned (they are the source
  project's material).
* R9's wording ("the edge row or column that is vacated holds no module") is
  read as the edge in the direction of the move, which is the user's rule and
  the only reading that keeps modules on the grid; HC10 is still a hypothesis
  id in the KB, not observed in a run.
* Turning the Sponsors flag off skips random draws, so some expected
  checkpoints change (T5 reports which).
* T6 (wave 2) writes the `Intents` helpers `newStation`, `shiftStation` and
  `advertise` for commands that T19 adds in the same wave. The shapes are
  fixed in T19 steps 2, 3 and 5; the coordinator puts T19 in the first batch
  of wave 2 and T6 in a later one, after merging T19. The T23 commands get
  their helpers from T24 (wave 4), so no other wave has this problem.
* How much of S1-S10 T22 can settle by reading code; T23 and T24 shrink to
  what it settles.

## 8. Not-ported values (results; tasks add rows)

One row per displayed value or rule that shows `--` or does nothing. Tasks
report rows (rule 12); the coordinator adds them here at each merge. Seed rows
from the research for this plan:

| Screen | Field | Missing rule | KB references | Found by |
| --- | --- | --- | --- | --- |
| Balance Sheet | Expected Earnings, Actual Earnings, Operating Expenses, Profit/Loss Last Qtr | settlement `kIncome`, `kUpkeep` (blocked) | `scenes-start.md` 57; `turn.md` 4.3 steps 8, 12 | plan |
| Commerce | % Use, Expect, Receive, Profit | `kUsePercent`, `kIncome`, `kChargeRanking` (blocked) | `activities.md` R4; `turn.md` 4.3 steps 6-8 | plan |
| Commerce | Demand change | `kTechnologies`, `kPriceRises` (placeholder, blocked) | `activities.md` R6; `manual-rules.md` HA1, HA6 | plan |
| Research | Enhancements, Breakthroughs last quarter | `kResearchRolls` (blocked) | `turn.md` 4.3 step 9 | plan |
| Research, Standings | level progress, Tech points | `kTechnologyLevels` (placeholder) | `turn.md` 4.3 step 10 | plan |
| Standings | Mission points | `kMissionPoints`, `kStationBonuses` (blocked) | `turn.md` 4.4 | plan |
| Research | Sponsored | `kSponsors` (placeholder) | `manual-rules.md` HA18; `turn.md` 4.3 step 11 | plan |
| Stations | use change for a whole station keeps no partial result | the original's key G keeps the changes made before the first failure (R4); the port's `kChangeModuleUse` with `flag` is all-or-nothing | `construction.md` R4; `Turn.cpp:308-316` | plan |
| Stations | colony supply, ore, Cargoliner refuelling at a Fuel Depot | settlement step 3 (blocked) | `turn.md` 4.3 step 3; `port-gaps.md` | plan |
| Commerce | effect of an ad | the `+$38` ad bytes feed use percent (`kUsePercent`, blocked); the purchase itself is ported (T19) | `activities.md` R10; `turn.md` 4.3 steps 6-7; `manual-rules.md` HA7-HA9 | plan |
| Encyclopedia, Orbit Lib | descriptions of about 40 moons and Earth's four locations | 3.7 keys orbit texts by planet only (no key for a location; Q1) | `strings.tsv` d3 18 01 00, d3 18 01 4E; `scenes-start.md` 71 | T4 |
| Encyclopedia, Class Lib | descriptions and requirements of classes 1-15 | d3 T17 description order not anchored to the class-name order (d1 `0F 06 EA`) | `strings.tsv` d3 17 01 75, d3 17 08 9D; `scenes-start.md` 70 | T4 |
| Encyclopedia, Activity Lib | descriptions of activities 1-15 | activity-name order not evidenced | `strings.tsv` d3 17 01 00, 01 75; `scenes-start.md` 73 | T4 |
| Station panel (op 42) | list-2 item texts for Cargoliner and advanced lines | needs a run opening op 42 on each class | `stations-advanced.md` 5; `strings.tsv` d1:0A:0D:46, d1:0A:0F:86 | T22 |
| Station panel (op 35) | `$08` as a copy of `$F46A` for advanced stations | op 4C (`$D358`, d3 track `$1F` `$E140`) not read | `stations-advanced.md` 5 | T22 |
| Cargoliner launch | ROM-id check `$E6B8` against `$9219` | not a game rule; always pass | `stations-advanced.md` S7, R7 | T22 |
| Station panel | HC20 open docking ports | no such test in the code | `stations-advanced.md` S6, R6 | T22 |
| Station panel | HA23 Com Base part | not read | `stations-advanced.md` 4 | T22 |
| Planet move (op 36) | orbit numbers (`$13` of the world records) | read from d2 mission file record 0 only | `stations-advanced.md` 5 | T22 |

## Run state (coordinator)

Updated 2026-12-21, after T18 stopped (Q8).

Memory rules (user, stricter than rule 9): at most 3 tasks at once (raised from 2 by the user
2026-12-21; app.slice 40G backstop set); no task starts while
another build runs; subagent prompts use MemoryMax=8G and `ninja -j6` (the coordinator seds
`MemoryMax=10G`->`8G`, `-j8`->`-j6` in each generated prompt and appends
`/home/ubuntu/eos/p11b-work/memory-rules.md`); coordinator merges and suite only with no
subagent running, MemoryMax=16G, `ninja -j8`; check `free -g` >= 30 GB available before each
batch; never raise a cap. Added 2026-12-21 after a WSL crash (T23 ran a bare `ninja -j6` in a fresh build folder): never run `ninja` without explicit targets (the coordinator builds the `eos-*` phony targets in `$WORK/eos-targets.txt`); before each batch the Windows host must have >= 30 GB free (`powershell.exe -NoProfile -c "(Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory/1MB"`) and app.slice `memory.max` must be 30G (32212254720); if either fails, stop and ask, do not set it. Worktrees `/home/ubuntu/eos/p11b-wt/t<n>`, branches `p11b-t<n>`;
`$WORK=/home/ubuntu/eos/p11b-work`. Old `/home/ubuntu/eos/p11-wt/*` worktrees are gone.

Waves: wave 1 (T0, T1, T22, T4, T5) merged at e3f6279; suite Success!, run-checks 16 passed,
0 failed (log `$WORK/wave1-suite.log`). Wave 2 batch A (T19, T2) merged at 6f0ea61; build,
run-checks 16 passed 0 failed, suite Success! (`$WORK/wave2a-suite.log`). Batch B (T3, T4a) merged at b918651; run-checks 16/0, suite
Success! (`$WORK/wave2b-suite.log`).
T6 merged at a66264a; run-checks 16/0, suite Success! (`$WORK/wave2c-suite.log`). Wave 2 done.
Wave 3 batch A (T19a, T3a) merged at 06fe80e; run-checks 16/0, suite Success!
(`$WORK/wave3a-suite.log`).
Batch B: T8, T9 merged at bfaa04e; run-checks 16/0, suite Success! (`$WORK/wave3b-suite.log`).
Batch C: T10, T11 merged at ca70ad2; eos-* targets, run-checks 16/0, suite Success!
(`$WORK/wave3c-suite.log`). T23 (Q5 folded as step 1a) was cut off by a rate limit, then the
machine crashed during its bare ninja; relaunched in its worktree to continue from its
uncommitted work.
Batch C2: T23, T12, T13 merged at f2bd248; 37 eos-* targets, run-checks 16/0, suite Success!
(`$WORK/wave3d-suite.log`).
Batch D: T14, T24 merged at 37ddade (T24 moved up from wave 4; it needed only T23); 39 eos-*
targets, run-checks 16/0, suite Success! (`$WORK/wave3e-suite.log`). T15 stopped (Q6).
T15 merged at 4279bc8 (Q6 b)); 40 eos-* targets, run-checks 16/0, suite Success!
(`$WORK/wave3f-suite.log`). Wave 3 done.
Wave 4: T16 merged at 2eecd55 unchanged (Q7 a), `libxtst-dev` installed); follow-up 356a6de
(startup check calls `eos-modern-a2-run`; `libxtst-dev` added to README.md and CLAUDE.md).
Root build reconfigured from an empty cache (cmake 3.22 has no `--fresh`; old cache in
`$WORK/CMakeCache.before.txt`): SDL3 configured with XTest ON. Built tool + 43 eos-* targets
(330 steps), run-checks 16/0, suite Success! (`$WORK/wave4-suite.log`).
T17 merged at 929b24b; 35 eos-* targets, run-checks 10/0 (names now data vector model rules flow
playable-rules gate embed queries ui), suite Success! (`$WORK/wave5-suite.log`).
T20 merged at 18e3f81, follow-up 0fab13a (`decoded/eos/README.md` paths); 35 eos-* targets,
run-checks 8/0, check-embed unchanged, gate OK, suite Success! (`$WORK/wave6-suite.log`).
Next: answer Q8, fold it into T18, relaunch T18 in its worktree (steps 1 and 2 already ran; it
reruns step 2 after the fix, then steps 3-4), merge, suite, close the phase.
T20 edit the same files. Build rule for T17/T18: "full build" means the explicit `eos-*` target
list, never bare ninja (facts files say so).

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | baseline 14 passed; `apple2tc/` includes in 6 files (plan said 7; `visual_state_check.cpp` has none directly); path lines all in 3.8 rows |
| T1 | merged | 71baa47 | `Headless::click(label)`: pointer moves next frame, button down the frame after, reports pressed on the 3rd frame; run 3 frames before checking a click (3.3 said "next two frames"). `splitColumns` has `nextColumn()`/`endColumns()`. `moneyInput`: 1 tick = 0.1 mcr, commits on Enter. Font atlas built with `RendererHasTextures` unset. Glob builds `checks/q_*.cpp` as `eos-q_*`, `ui_*.cpp` as `eos-ui_*` |
| T22 | merged | 56a0e8a | S1 observed, S2-S10 inferred, 0 open; R1-R10. New stations only in Low Earth (op 40 writes `$F46F`=2). Stations move after creation by class choice (`$AE16` table, indexed by item) or Tools item "Planet" (op 43->36->4A). Class change hidden once cargo delivered. Cargoliner needs non-Inactive Propulsion Unit + own completed Dry Dock |
| T4 | merged | dd120ff | `kb/game-texts.tsv` 85 rows; `data/generated/texts.hpp` `kGameTexts`; keys sorted as plain strings (`library-module:10` before `:2`); letter 8 lines with trailing spaces; library: modules 0-38, orbit line 0 for planets 0,1,3-8, class 0, activity 0 only |
| T5 | merged | e3f6279 | `PlayerKind::kEmpty`=2; `SetupGame` command accepted in Title, MissionChoice, PlayerSetup; `RuleFlags`, `missionRuleDefaults` in `Game.hpp`/`Setup.cpp`; `PlayMetadata.shuttles/sponsors/ads` (default true; `ads` stored only); save major 3, flags 3 bytes after `winners`. Also edited (outside its list, rule 10): `Settlement.hpp/.cpp` (`sponsors_enabled`, `empty`, defaults keep checks), `eos_model_check.cpp` version 2->3 |
| T19 | merged | e374b0b | Commands `NewStation`, `ShiftStation`, `Advertise` appended after `NextQuarter`; `newStationLocationAllowed` (Earth/Low Earth only); queries `newStationOffer` (45 locations, 9 planets), `canShift`, `adOffers`; `Game::{isPlayerTurn,nextFreeStationSlot,newStationPermits}`; new station = lowest free slot, id 32*player+slot, appended to `state.stations`; writes start quarter at metadata 0x0C. Ad byte (+$38) not saved (Q3); permits derived, not stored (Q3) |
| T2 | merged | 6f0ea61 | Queries Calendar (`Date`, `nameText()`, `missionEnd` optional), TopBar, Finance (rates in percent), Trading, Probes, Shuttles, Standings. Probe ETA = abs(orbit index target - Earth), min 1: hypothesis (activities.md R3 table `$B05A` undecoded). Not ported: Expected/Actual Earnings, Operating Expenses, Profit/Loss, Total Cash Available; Standings news always empty |
| T3 | merged | e6babc8 | Queries Stations, Modules (40), Commerce, Research, Activities (16; `demandBucket(now,prev)` exposed), Texts (lines). Accessors in `RecordTypes.hpp`. Class names a literal table in `Stations.cpp`. Demand, use percent, charge-last not saved (rebuilt from start records; see Q3). Port quirk: a new module is stored with use state 0, construction.md R2 says Inactive (Q4). Not ported: Commerce expect/receive/profit, Research enhancements/breakthroughs/sponsored, techPointsPerLevel |
| T4a | merged | b918651 | 37 `library-location` rows (Earth 4 slots 0-3; other planets moons from slot 1, slot 0 = planet itself); bodies per planet 0,0,4,2,13,10,5,2,1; game-texts 122 rows; original spellings kept ("Almatheo", "Pasphae") |
| T19a | merged | 9e70804 | save major 4: `level_number_opaque` (ad byte) saved per technology; `PlayMetadata::station_permits` (array of 4, default 1) saved after the rule flags, reset in `Game::runSettlement` to 1 + TransBases; `newStationPermits` returns it; NewStation slot 0 takes no permit |
| T3a | merged | 06fe80e | `construction::use_kind(module)` ($DA8A) in `Construction.hpp`; placement stores use 2 (Inactive) for use kind 1/2, 0 otherwise, anchor and nibble agree; no vector bytes changed |
| T8 | merged | 4c9c6b2 | `drawBriefingModal(game, ui)` in `NewGameSetup.hpp`, `drawOptionsModal(ui)` in `Title.hpp`; the Gameplay dispatcher (T16) must call `drawBriefingModal` when `ui.modal == Modal::Briefing`. Lists and rule boxes are `imgui::selectable` rows ("[x] Shuttles"); modals are plain windows that disable the main window. Mission names read from `records.hpp` `kGameStates[i].mission.name_text` (no query). Version line "Version 0.1 (port)" placeholder; Options title "Options - Placeholder" |
| T9 | merged | bfaa04e | `TopBar.cpp` handles F1-F7, Esc (`selectTab`, `closeTopModal`); planet names for New Station from `queries::launchTargets`. Placement uses shuttle stock automatically when `readyStock > 0` (no UiState field for the choice). Scope check uses 3+1 Weather Centers (13), not Solar Collectors (no valid 3-collector layout found). Support modules start Inactive (T3a); inspector names state 0 "Use: Support" for support-only modules. Only one Headless context alive at a time. Not ported: station start date (`StationInfo` lacks it), palette "Needs" row (`ModuleInfo` lacks technology/letter/number) |
| T10 | merged | 75c2c61 | Balance sheet F2. Not ported: Expected/Actual Earnings, Operating Expenses, Profit/Loss, This Quarter Cash, Total Cash Available (finance.md 4.5). Trade combos reuse `ui.module`/`ui.activity`; buttons use `##id` suffixes for unique Headless labels |
| T11 | merged | ca70ad2 | Commerce F3. Check sets cash 200.0 before Advertise; scroll by ImGui wheel events (no UiState field); layout table left, detail+ads right, grid below (fits 720 px). Not ported: Expect, Receive, Profit (activities.md R4) |
| T23 | merged | 2cac7dc | Commands `ChooseClass`, `Deliver`, `MoveStation`, `LaunchCargoliner` after `Advertise`; `Game::check*` used by the command; queries `Advanced.hpp` `Check{allowed,reason}`, `can<Command>`, `classInfo`. `deliver` rewritten to R7; eos_rules_check 3 expectations changed (class-14 Colony, ore 40, `kStationBuilt`). Metadata: arrival 0x0E (= `$F46E-$F460`, inferred), fuel 0x14, ore 0x15, counters 0x16-0x19 (port-chosen). `kStationFuelMax`=20 (GameConstants, outside list), Setup gives new stations fuel 20; Turn.cpp reads ore from `saved.ore()` (was `planet_byte()`). `advanceCargoliners` called in `runSettlement`. Rules ported 8, open 0. Not ported: op 4C picture, `$08` refresh, ore source (Colony cannot complete), Cargoliner/Explorer ETA and fuel cost observed values |
| T12 | merged | 6cce339 | Research F4. Goal choice as two buttons (selectables side by side mis-click in Headless). Header counts sum of `ResearchRow.count` (unconfirmed). Not ported: enhancements/breakthroughs last quarter, Sponsored, Tech Points per Level, progress bar |
| T13 | merged | f2bd248 | Probes F5, Shuttles F7. No Intents helper for kLoadMission: `Shuttles.cpp` has a local `loadModule` (should move to `frontend/Intents.hpp` in a later task). Launch Probe modal closes on Esc/Launch. Not ported: none |
| T14 | merged | 4695dff | Standings F6 + News, MissionEnd modals, drawn by `drawStandings` on every call whatever the tab (T16: call it every frame, not only on F6); MissionEnd set when phase is kMissionEnd and reopens until Restart/Title. `levelColour` copied from Research.cpp. Not ported: activity progress bar (techPointsPerLevel), news lines |
| T15 | merged | 4279bc8 | Encyclopedia modal; `UiState::encyclopediaSearch` (case-sensitive substring filter); new UiState fields `cargoPlanet/cargoBody` (liner destination), `movePlanet/moveLocation` (Move target; movePlanet added beyond Q6's list since a move is planet+body); StationPanel switched to them. Not ported: Class Library text, missing library texts |
| T16 | merged | 2eecd55 | `eos-modern` = SDL3 app; `frontend/host/Frame.hpp` is the screen dispatcher (Main.cpp and `ui_playthrough`); Apple II target renamed `eos-modern-a2` (`-obj`, `-run`). SDL3 release-3.4.22 static, needs `libxtst-dev`. `timeout 5 eos-modern` ran 5 s, window not confirmed. `$PORT/README.md` still names `eos-modern-run` (T18 rewrites it) |
| T17 | merged | 929b24b | 37 files, -4961 lines: `a2/`, `engine/`, `ui/`, `ports/`, `app/Session.*`, 5 old checks, `ui_routes.hpp`/`ui_titles.hpp` and their generator parts. `checks/vectors/save-before-t18.bin`, `checks/flows/*.pkeys` left (not in list). Apple II grep 0 lines |
| T20 | merged | 18e3f81 | `embed_data.py` (`--image-dir`, `--output-dir`), `gate.py`, new `check-embed.sh` in `decoded/eos/kb/port-data/`; run-checks names 8; `data_parity.cpp` finds the manifest from `__FILE__`; 74 comment-only path lines in `$PORT` |
| T18 | stopped: Q8 | - | worktree `/home/ubuntu/eos/p11b-wt/t18` clean. Step 1 Debug and Release: explicit targets built, run-checks 8/0 each. Step 2 standalone: 7/1 (`rules`). Layer greps G1, G2, G4, G5 = 0; G3 = 12, all `checks/ui_*.cpp` including `frontend/imgui/Headless.hpp` (rule 6 does not cover checks/). Facts for README: save kMajor 4 (`state/serialization.cpp:12`), `.eos` suffix `frontend/host/FileDialogs.cpp:30`, `EOS_SAVE_DIR` no longer read; logs `$WORK/t18-*-build.log` |
| T24 | merged | 37ddade | Intents `chooseClass`, `deliver`, `moveStation(player, station, planet, body)`, `launchCargoliner`. StationPanel: `New Class` button + popup (`<name>##class<code>`), Deliver (ready stock if > 0 else cash), Move (advanced classes only), Cargoliner destinations `##dest:<planet>:<body>`. Reuses UiState fields: `probePlanet/probeBody` (liner destination), `newStationPlanet/Body` (move target), `module` (deliver). Launch click not checked headless. Not ported: in-flight arrival date |
| T6 | merged | a66264a | `Intent`, `Intents`, `Outcome{accepted,reason,kind}`, `SaveRequested`, `LoadRequested`, `RestartMission`, `BackToTitle`, `Quit` defined in `app/GameSession.hpp` (rule 6), re-exported by `frontend/Intents.hpp`; frontend `UiState`/`Intents`/`Format` header-only (q_* checks link only `eos-port-core`); `apply(const Intents&)` -> one Outcome per intent; `afterOutcome(s)`; `bankPreset(op, percent, Bank)`; `trade(TradeKind, player, partner, value)`; setup defaults slot 1 Human, 2-4 Off, colours Amber/Green/Violet/Cyan; UiState extras `useScope,use,adKind,probePlanet,probeBody,quit`. Station label `E <100+id%32>` is a hypothesis (vars.md `$F460`); refusal texts are design text |

Worktrees and scratch: `/home/ubuntu/eos/p11b-wt/t18` (clean; `/tmp/eos-port-copy` deleted). Facts in `$WORK/facts/`; target lists `$WORK/eos-targets.txt`, `$WORK/tool-targets.txt`.
Q1 answered a): `library-location:<planet>:<body>` key (3.7), task T4a (wave 2), 3.6 Encyclopedia.
Q2 answered a): Low Earth only at creation; T23 step 2a ports the "Planet" move (`MoveStation`),
T24 step 1 adds `moveStation`.
Q3 answered a): task T19a (save major 4, ad byte, stored permit counter). Q4 answered a):
task T3a (new kind 1/2 modules Inactive). Q5 answered a): T23 step 1a (deliver to R7,
metadata 0x14-0x19 port-chosen, `can<Command>` queries). Q6 answered b): T10-T15 step 4 (T15: `encyclopediaSearch`,
dedicated station-panel fields). Q7 answered a): `libxtst-dev` installed, T16 merged unchanged.

### Q8: the `rules` check reads its vectors by a repository-relative path, so it fails standalone
What happened: T18 (haiku) step 1 passed (Debug and Release inside apple2tc, run-checks 8/0 each).
Step 2 (copy of `$PORT` at `/tmp/eos-port-copy`, standalone configure, explicit targets, `-j6`)
built, then run-checks gave 7 passed, 1 failed: `rules` exits 1 with "no selected vectors".
`checks/eos_rules_check.cpp:64` opens `"decoded/eos/port/checks/vectors/core.tsv"` relative to the
working directory, which exists only when run from the apple2tc root (rule 3: no path outside
`$PORT`). The file is not in T18's list (rule 10), so it stopped before steps 3-4 (README,
PLAYTEST.md); nothing committed. The coordinator checked line 64 and found no other
`"decoded/eos...` literal in the port's .cpp/.hpp.
Evidence: `decoded/eos/port/checks/eos_rules_check.cpp:63-64`; `checks/run-checks.sh:46` (rules
invocation, no path argument); the vector check already takes `--check "$port/checks/vectors"`;
T20 made `data_parity.cpp` find its manifest from `__FILE__`; logs
`/home/ubuntu/eos/p11b-work/t18-standalone-build.log`.
Options:
a) T18 also edits `eos_rules_check.cpp`: a `--vectors <dir>` argument, default the directory of
   `__FILE__` + `/vectors` (as `data_parity.cpp`), and `run-checks.sh:46` passes
   `--vectors "$port/checks/vectors"`; then it reruns step 2 and does steps 3-4. One commit.
b) As a), but in a separate small task T18a (haiku) before T18 resumes; two commits.
c) Accept the standalone failure: README states `rules` runs only inside apple2tc; Exit
   criterion "standalone checks pass" is relaxed.
Recommendation: a): a two-line change of the same kind T20 made, and the standalone check then
proves it.
Answer: a) (user, 2026-12-21). Folded into T18 step 1a.

