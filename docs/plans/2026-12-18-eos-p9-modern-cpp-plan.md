# P9: staged modern C++ implementation

Status (2026-12-18): proposed. P8 is closed and is an input to this phase.

This expands P9 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md). It is read by
the coordinator and by the reviewer, not by task workers. The coordinator gives
each worker only section 3, the minimal relevant excerpts from section 2, that
worker's task and its exact **Reads**.

## 0. What the previous phases found that shapes this one

* P3 documented the runtime records. `decoded/eos/kb/notes/data.md` sections
  1.1-1.5 and `structs.tsv`/`tables.tsv` define 9 planets, 40 modules,
  16 technologies, 32 shuttle/SD-HLV vehicle records and 4 player records.
  The 32 is a fixed vehicle-table count, not the number of player-built
  stations. Some bytes are still opaque; the port must preserve them, not name
  them by guess.
* P5 proved that `--fast` and changed disk phase do not change the 4,368
  checkpoints of the recordings. It also proved that key-poll position
  advances the five-byte RNG (`notes/timing.md` sections 1-6 and `notes/rng.md`
  sections 1-4). The C++ port removes speed delays but preserves RNG state at
  command boundaries.
* P7 separated setup, storage, rules and UI. `notes/setup.md` section 1,
  `notes/storage.md` sections 1-2 and `notes/turn.md` sections 1-4 show that
  boot, RWTS, overlays and disk swapping can be replaced by embedded data and
  ordinary setup/save/load code.
* P7 found explicit rule groups: construction in `notes/construction.md`,
  finance in `notes/finance.md`, activities in `notes/activities.md`, quarter
  settlement in `notes/turn.md`, and computer play/events/scoring in
  `notes/services.md`, `notes/subsystems.md` and `notes/turn.md`.
* P8 is closed. `drawops.tsv` has 85 rows, `scenes.tsv` has 945 distinct
  signatures, and `screens.tsv` covers all 44 screen operations. All 12
  forced routes were reached, with no screen row left `reached = no`; the hand
  check found 1 wrong row in 10, within its gate. `notes/presentation.md`
  classifies direct graphics and both sound paths.
* The generated C is an oracle, not a source template. Game-derived values use
  fixed-width `<cstdint>` types whose signedness and width match their role in
  the original game: for example, a logical composite 32-bit arithmetic value
  is `std::uint32_t`, while an original byte is `std::uint8_t`. Ordinary C++
  quantities use idiomatic types such as `std::size_t`. No emulated register,
  split immediate, `_imm` type, 6502 address or copied control-flow shape enters
  the model.

## 1. Tasks at a glance

| Task | What | Complexity | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Verify the closed P8 gate and freeze the implementation contract | low | - | 1 |
| T1 | Oracle vectors and canonical state checks | medium | T0 | 2 |
| T2 | Embedded game data generator and parity | medium | T0 | 2 |
| T3 | Domain model, RNG and persistence | medium | T1, T2 | 3 |
| T4 | Finance and construction rules | medium | T3 | 4 |
| T5 | Activities, settlement, AI, events and scoring | medium | T3, T4 | 5 |
| T6 | OO `Game`/controller/setup/turn flow | medium | T3-T5 | 6 |
| T7 | Narrow host and a2emu/a2io adapter | medium | T2, T3, T6 | 7 |
| T8 | Integration, differential checks and retirement | low | T1-T7 | 8 |

T0 and T8 are low because every command, artifact and acceptance rule is fixed.
T1-T7 are medium because they require reading 6502 observations and assigning
meaning inside a fixed modern-C++ design. No task is high: none is allowed to
leave an open design decision that changes a later phase. A worker that finds
such a decision must stop.

## 2. Overall C++ design

P9 is a clean-sheet C++17 reimplementation. The 6502, generated C, IR-C and P8
logs are evidence about behavior and data, not templates for classes, methods,
data layout or control flow. The design separates domain behavior from
serialization, assets, presentation and the Apple II compatibility host.

### 2.1 Layers and dependencies

```
data/generated  --> model/state --> domain rules --> Game/Controller --> Host ports
                         ^              ^              |                 |
serialization ------------+              +-- shared     +--> Scene/Input/Audio
```

Dependencies point inward. The `data`, `model`, `state` and domain-rule layers
do not depend on a2host, a2io, renderer, Apple II memory, C types or platform
headers. The outer host adapter may depend on all inner layers; inner layers
may depend only on ordinary C++ interfaces and domain types.

| Layer | Main responsibilities | Public shape |
| --- | --- | --- |
| Embedded data | Decode fixed disk coordinates into immutable definitions and assets | generated `constexpr` records, arrays and manifests |
| Model/state | Strong ids, value objects, records, RNG state and complete mutable `GameState` | `RecordTypes`, `Megacredits`, `Random`, `State` |
| Domain rules | Legal commands, finance, construction, activities, settlement, AI, events, scoring | small services receiving state and explicit dependencies, returning typed results |
| Application | Setup, phase transitions, command orchestration, save/load/restart | `Game` owns `GameState`; `Controller` validates and dispatches domain commands |
| Ports | Persistence, presentation, audio, input and clock contracts | backend-independent abstract interfaces with in-memory/test implementations |
| Compatibility adapter | Translate the modern contracts to the a2host/a2io C ABI and Apple II shims | `A2Host`, renderer, audio/input adapters, `EosEngine` |

### 2.2 Interfaces and ownership

* `Game` is the only owner of mutable `GameState`. Domain services accept only
  the state portions they need, never a host, renderer, audio device or UI
  object. They return a typed `Result`/rejection so every rejection is explicit.
* `Game::execute(Command)` and `Game::advance(ClockEvent)` are the application
  entry points. Commands describe user or AI intent (`Build`, `Trade`,
  `Research`, `NextQuarter`, and so on), not a P4 op number or a P8 screen byte.
* `Random` is the injected algorithm-facing interface used by rules. The
  concrete `Rng` owns the five-byte EOS RNG state, which is part of
  `GameState`. UI animation never draws randomness.
* Host integration is split into focused ports rather than one catch-all
  interface: `Input`, `Presenter`, `Audio`, `Clock` and `SaveStorage`.
  `Controller` consumes typed input/clock events and emits domain
  `Scene`/sound commands; adapters map those to pixels, buffers, keyboard or
  pointer events, audio devices and persistence.
* `Scene` commands describe semantic presentation, while the application does
  not know how they are rendered. Presentation state is never part of a
  canonical gameplay checkpoint.
* The only translation of historical op/screen details lives in test oracles
  and the compatibility adapter. The domain layer speaks in EOS concepts, not
  BRK arguments, slots or Apple II coordinates.

### 2.3 Numeric and value-type policy

All C++ integer widths are deliberate; "32-bit by default" is not allowed.

* Values decoded from the original program use fixed-width types from
  `<cstdint>`: `std::uint8_t`, `std::int8_t`, `std::uint16_t`,
  `std::int16_t`, `std::uint32_t`, or `std::int32_t` as the original operation
  and valid range require. Prefer a named strong type or checked value object
  when a bare integer loses units or identity.
* A source field represented by four bytes and used as one logical 32-bit
  arithmetic value is decoded once into `std::uint32_t` or `std::int32_t`;
  generated model code does not expose its `_hi`/`_lo` disk split. A
  byte-sized flag, grid marker, level or record index remains an 8-bit type,
  even if arithmetic temporarily promotes it.
* Counts, capacities, array indexes, object sizes, loop indexes and buffer
  offsets introduced by C++ itself use `std::size_t` or another normal C++
  type appropriate to the container and API. They must not inherit a width
  merely because a historical field nearby is 8, 16 or 32 bits.
* Conversion at the disk/data boundary is checked and explicit. Narrowing
  conversions in the domain are forbidden; overflow/invalid-range behavior is
  represented in a typed error rather than by C-style truncation.
* Money is not a bare integer. Define `Megacredits` as the pervasive checked
  value object for cash, savings, loans, prices, charges, income and expenses.
  It stores original non-negative amounts as tenths of one mcr (for example,
  2000 ticks means 200.0 mcr) in a `std::uint32_t`, matching the game's
  four-byte money fields. It exposes named conversion, comparison and checked
  add/subtract operations; subtraction that cannot be afforded returns a typed
  rejection rather than wrapping or producing a negative balance.
* Profit/loss and other genuinely signed money results use a distinct
  `MegacreditDelta` value in the same tenth-mcr unit. Its underlying signed
  `std::int64_t` representation contains every difference of two
  `std::uint32_t` amounts, and arithmetic operations detect overflow. Rules
  convert an accepted positive delta into `Megacredits` explicitly. Neither
  value type permits implicit integer or floating-point conversion. This
  avoids using an unsigned wrap state plus a separate flag as modern C++
  domain state while preserving the original rules.

### 2.4 Clean implementation principles

Use composition and dependency inversion over a hierarchy of "game" classes.
Share legality, accounting and command validation rather than duplicating it
between human and AI paths. Keep disk decoding, game rules, persistence and
rendering independent and testable. Each task must define a narrow public
interface before adding behavior; a later task may not reach into another
module's internals. Object-oriented structure is useful only where it clarifies
ownership or a stable interface, not as an attempt to reconstruct 6502 routine
topology.

## 3. Rules (given to every subagent)

1. Work only in the assigned git worktree. Stage only files named by the task.
   Never use `git add -A`, `git add .` or `git commit -a`. Check
   `git status --short` before commit.
2. EOS facts and EOS-only code live below `decoded/eos/`. Put no EOS address,
   game rule, disk name, record meaning or test fixture in `tools/`, `tests/`,
   `lib/` or `include/`.
3. This is a staged C++17 reimplementation. Do not copy or translate generated
   C, IR-C or 6502 control flow. Generated builds are differential oracles only.
4. Use ordinary C++ domain types and control flow. Select fixed-width
   `<cstdint>` types by original value semantics, and use `std::size_t` or
   other idiomatic C++ types for implementation-only counts and indexes.
   Opaque unknown bytes stay arrays with provenance; do not guess their
   meaning.
5. Python used by P9 is Python 3.10 standard library only. Output is sorted and
   deterministic, with no absolute scratch path or timestamp. Generation is
   idempotent: a second run changes no tracked file.
6. Every hand-made TSV row has `confidence` and reproducible `evidence`.
   `observed` means a probe or run; `inferred` means read from code/data;
   `hypothesis` is permitted only as a clearly stated, blocked gap.
7. Read only files listed under **Reads**, and only the named sections. Use a
   tool's `--help`; do not read its source unless the task changes it. Never
   read plan files. Use the facts copied into this task.
8. If evidence is missing, two sources conflict, a command differs from the
   task, or a material design choice appears, stop and report. Do not fill the
   gap from generated C, the manual, or a guess.
9. Each worker runs only the test target or script named by its task, then its
   `git diff --check`. The coordinator runs `ninja -C
   $DBG` and one `tests/run-tests.sh $DBG` at each wave end.
10. Paths: repository root `$ROOT=/home/ubuntu/eos/apple2tc`;
    `$KB=$ROOT/decoded/eos/kb`; `$PORT=$ROOT/decoded/eos/port`;
    `$WORK=/home/ubuntu/eos/p9-work`; `$A2=$ROOT/cmake-build-release/tools/a2run/a2run`;
    `$IMG=d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`;
    `$DBG=$ROOT/cmake-build-debug`; `$REL=$ROOT/cmake-build-release`.
    The original disks are read-only.
11. Rules and the model must not include host, a2io, renderer, Apple II
    register, RAM-address or presentation types. The single adapter task owns
    those dependencies. UI timing is allowed; 6502-speed busy waits are not.
12. Report: files changed, checks and counts, source evidence used, the commit
    hash, and anything that failed or remained blocked. Keep it short.

## 4. Formats

### 4.1 `port-gaps.md` (hand-written)

Markdown with sections `Blocked rule`, `Blocked flow` and `Not ported`.
Each entry contains `id`, KB `routines.tsv` key or data coordinate, one-sentence
problem, confidence, evidence and the task that may unblock it. Sort entries by
id. A gap blocks only its branch. T1 owns this file.

### 4.2 `checks/vectors/*.tsv` (T1 writes, later rules consume)

```
vector	routine	operation	inputs	rng_before	outputs	rng_after	scenes	confidence	evidence
```

* `vector` is a stable id; `routine` is a `routines.tsv` key.
* `inputs`, `outputs`, `rng_before` and `rng_after` are canonical hex blobs
  encoded by the C++ checkpoint codec; `scenes` is a comma-separated list of
  `scenes.tsv` signatures or `-`.
* Sort by `vector`. T1's capture tool writes generated columns. A person may
  add only `confidence` and `evidence`; every other field must be reproducible.

### 4.3 `assets.tsv` (hand-written; add only if P8 needs it)

```
asset	kind	disk	track	sector	offset	length	transform	meaning	confidence	evidence
```

Sort by `asset`. `kind` is `graphic`, `font`, `text`, `table` or `opaque`;
`transform` is a `transforms.tsv` id or `-`. `meaning` is a short use name, not
an invented Apple II field. The embedder never rewrites hand columns.

### 4.4 generated embedded data

`data/generated/*.hpp` are generated, checked in, and never hand-edited. Each
file begins with `// generated by embed_data.py; do not edit` and contains only
`constexpr std::array`, enums and aggregate records. It records source
coordinates and fixed source hashes in comments. Endianness decoding happens in
the generator; no generated type is a 16-bit split of a logical 32-bit value.

`data/generated/manifest.tsv` columns are:

```
asset	file	source_sha256	generated_sha256	rows	round_trip_bytes
```

Sort by `asset`; the generator owns every column and writes lower-case hashes.
T2's round-trip reader must reproduce `round_trip_bytes` source bytes.

### 4.5 versioned save blob (C++)

The first 8 bytes are ASCII `EOSP`, then `u16le` major, `u16le` minor. The rest
is a length-prefixed canonical field stream in `State` field order. Unknown
byte arrays are included. A check never treats the blob as an Apple II disk
sector. Major incompatibility returns an error without mutating state.

### 4.6 canonical checkpoints and scene commands

The C++ checkpoint writer serializes named `GameState` fields in fixed field
order, then SHA-256. It excludes host buffers, animation, UI timers and input
wait state, and includes RNG state and opaque arrays. Its C++ fixtures use the
same deliberate-width domain types as production, never emulated registers.

Scene commands are strongly typed C++ values: `Clear`, `Rect`, `Text`, `Number`,
`Shape`, `Select`, `Tone`, `Tune` and `Screen`. Their coordinates and arguments
use semantic types and widths. No raw BRK op enters the host interface. The P8
comparison adapter alone may map a raw op to one command.

## 5. Tasks

### T0 (low): verify the closed P8 gate and freeze the contract

**Reads:** `decoded/eos/kb/README.md` sections "File formats",
"drawops.tsv"/"scenes.tsv"/"screens.tsv"; `notes/presentation.md` sections 1-4;
`screens.tsv`; final P8 Results section.

1. Stop if a closed-P8 artifact no longer matches the committed result:
   `screens.tsv` absent or incomplete, any P8 exit criterion unrecorded, or no
   stable scene hand check. Report the exact mismatch.
2. Inventory the rows needed by P9: recordings, vectors, embedded records,
   scene ids and source coordinates. Do not rewrite P8 files.
3. Create `$PORT/README.md` with the staged directories, build targets and this
   rule: generated C is oracle-only; no generated source is copied.
4. Add `$PORT/checks/gate.py`, standard library only, to assert: 8 recordings,
   12 forced routes, 85 draw ops, 44 screen rows, 945 scene signatures,
   9/40/16/32/4 record counts and no duplicate `scenes.tsv` signature. The 32
   count is labeled as shuttle/SD-HLV vehicle records, not stations. Use exit 2
   with the first mismatch.

**Checks:**
1. `python3 $PORT/checks/gate.py` exits 0 against the closed P8 baseline.
2. All `screens.tsv` rows have confidence/evidence, cover all 44 screen
   operations and have no `reached = no` row.
3. `git diff --check` is clean.

**Commit:** `$PORT/README.md`, `$PORT/checks/gate.py`;
`eos: P9 gate and port contract (P9 T0)`.

### T1 (medium): oracle vectors and canonical state checks

**Reads:** `recordings.tsv`; `routines.tsv` only the rows named by
`notes/{setup,construction,activities,finance,turn}.md`; `notes/timing.md`
section 6; `notes/rng.md` sections 1-4; `ckpt-exclude.tsv`; `scenes.tsv`.

1. Add `checks/state_trace.cpp`, `checks/vector_codec.*` and a small EOS probe
   adapter below `$PORT/checks/`. Capture operation inputs/outputs, RNG state
   and semantic scenes separately. The check codec uses model value types and
   canonical byte serialization rather than mirroring 6502 registers.
2. Start with one module, one technology, all construction accept/reject
   outcomes, one finance transaction, one activity, one settlement and one
   end-of-game branch. Add one vector per branch before the corresponding rule
   is accepted.
3. Write section 4.2 files and a `port-gaps.md` row for every required route
   that has no stable, evidence-backed vector. Do not substitute whole RAM.
4. Implement canonical checkpoint encode/hash. Exclude screen, animation,
   UI-wait and scratch from `ckpt-exclude.tsv`; include RNG and opaque state.

**Checks:**
1. Every vector captures twice byte-for-byte from the named probe route.
2. `eos-vector-check` runs all fixtures; malformed evidence and duplicate ids
   fail.
3. A screen-only mutation changes no canonical checkpoint.

**Commit:** T1 files under `$PORT/checks/`, `decoded/eos/kb/notes/port-gaps.md`;
`eos: oracle vectors and state checks (P9 T1)`.

### T2 (medium): embedded game data generator and parity

**Reads:** `disks.tsv`, `sectors.tsv`, `tables.tsv`, `structs.tsv`,
`transforms.tsv`, `sigs.tsv`, `strings.tsv`; `notes/data.md` sections 1 and 3-4;
`notes/storage.md` section 1.

1. Add `$PORT/data/embed_data.py` and generated C++ under section 4.4. The
   script reads only fixed image coordinates and verifies the three disk hashes.
2. Include mission/archive records, defaults, 9 planets, 40 modules,
   16 technologies, 32 shuttle/SD-HLV vehicle records, 4 players, strings,
   menus, title/lo-res/hi-res assets, fonts and unexplained preserved ranges.
   Add `assets.tsv` only for a range no existing KB format can identify.
3. Decode each named numeric field to the narrow deliberate-width C++ type
   selected by the section 2.3 policy. Logical 32-bit arithmetic values are
   decoded once from the source bytes; true 8/16-bit fields remain 8/16-bit.
   Preserve unknown bytes in named opaque arrays and cite their KB coordinates
   in comments.
4. Fail on overlap, unknown transform, missing source, hash mismatch, or count
   mismatch. Emit the manifest. No runtime path or `.dsk` argument is valid.
5. Add `checks/data_parity.cpp` for complete byte round trip and semantic
   record checks. A generated row records a round-trip result, never a guessed
   meaning.

**Checks:**
1. Two fixed-locale generation runs are identical (`git diff` empty after 2).
2. `eos-data-check` reports exact counts 9, 40, 16, 32 and 4.
3. Every `manifest.tsv` byte is round-tripped; archive and generated mission
   semantic values yield the same checkpoint.
4. Copy protection, boot, RWTS and overlay bytes are absent unless marked as
   preserved non-runtime opaque data.

**Commit:** T2 files below `$PORT/data/`, `$PORT/checks/data_parity.cpp`;
`eos: embed fixed game data (P9 T2)`.

### T3 (medium): domain model, RNG and persistence

**Reads:** T1 vector header and T2 generated public headers; `decoded/eos/port/checks/CMakeLists.txt` (added after review to register the required `eos-model-check` target); `vars.tsv`;
`notes/rng.md` sections 1-4; `notes/data.md` section 1; `notes/setup.md` section
1; `structs.tsv` widths used by `GameState`.

1. Add `model/RecordTypes.hpp`, `Megacredits.hpp`, `Random.hpp`, `Rng.hpp`;
   `state/State.hpp`, `State.cpp`, `serialization.cpp`; and `services/Rules.hpp`.
2. `GameState` owns mission, players, dynamically created stations, modules,
   technologies, shuttle/vehicle definitions and state, probes, accounts,
   market values, progress, events, news, score and quarter. Use named strong
   ids and no raw RAM address in a member name. Do not confuse the 32 static
   vehicle records with station instances.
3. Normalize decoded record fields once. Retain the 12x12 station-grid boundary,
   `$64` empty marker and four-cell footprint only in the decoder/codec.
4. Implement the five-byte RNG behind `Random`. The loop advances RNG only when
   a rule requests a draw; `Rng` reproduces the 2F transition. Use
   `std::uint32_t` only for the original composite 32-bit arithmetic required
   by that implementation and bytes for the byte-state.
5. Implement `Megacredits`/`MegacreditDelta` conversion, comparison, formatting,
   checked rate multiplication/division and overflow/underflow behavior before
   finance rules consume them.
6. Implement the versioned save format, bounds checks and shared legality
   helpers. Serialization writes each `Megacredits` value as its canonical
   32-bit tick count, never as a floating-point or formatted string, and
   includes every opaque array and the RNG state.

**Checks:**
1. `eos-model-check` includes `static_assert` width checks, fixed RNG vectors,
   tenth-mcr round trips, representable positive/negative deltas and
   overflow/underflow rejection.
2. Save/load preserves canonical checkpoint and leaves state unchanged on a
   bad major version.
3. Poisoned prerequisite, module count and account fields are rejected, and no
   checked money operation wraps.

**Commit:** T3 production and check files;
`eos: domain model, RNG and saves (P9 T3)`.

### T4 (medium): finance and construction in the model

**Reads:** T1 accepted vectors for finance/construction; `decoded/eos/port/checks/CMakeLists.txt` (added after review to register the required `eos-rules-check` target); `notes/finance.md`
sections 1-4; `notes/construction.md` sections 1-3; relevant `vars.tsv` rows;
`notes/manual-differences.md` entries named by those notes.

1. Add `game/finance/` and `game/construction/` classes/services. Public
   methods take domain commands and return typed success or rejection; none
   reads a screen or raw op.
2. Implement banks, loans, cash, trade/gifts, profit, prices, charges and
   affordability using `Megacredits` and `MegacreditDelta`. Shared
   affordability helpers own insufficient-funds decisions; screen code and AI
   must not compare raw ticks. Use disk values where the manual differs.
3. Implement station selection, 12x12 placement, rotation, joins, Command and
   Logistics support, active/inactive state, class calculation and cargo
   delivery. Anchor each module once even when its footprint fills many cells.
4. Preserve unknown connection/tile bytes at the data boundary, but use the
   now-documented core-cell connection rules and recorded cargo rules.
5. Add one focused check per vector branch and record the source routine in
   the check label.

**Checks:**
1. `eos-rules-check --filter finance,construction` passes every accepted
   vector and rejection branch.
2. A blocked prerequisite changes neither cash nor station state.
3. A complete station and a one-module multi-cell footprint have counted
   anchors exactly once.

**Commit:** T4 production and check files;
`eos: finance and construction rules (P9 T4)`.

### T5 (medium): vertical rule subsystems and settlement

**Reads:** accepted T1 vectors plus T4 public headers; `notes/activities.md`
sections 1-4; `notes/finance.md` sections 3-4; `notes/turn.md` sections 3-5;
`notes/services.md` sections 2-4; `notes/subsystems.md` section 2.

1. Add `game/activities/`, `game/settlement/`, `game/opponents/`,
   `game/events/` and `game/scoring/`.
2. Implement commerce/charging, research, probes, shuttle construction and
   launch, mission loading, delivery and loss through T4 shared helpers.
3. Implement settlement as one `settleQuarter` call with 14 named ordered
   methods matching `notes/turn.md`. It receives the injected RNG.
4. Implement AI policy separately from legal-action helpers. Human and AI call
   the same finance/construction/activity services.
5. Implement random events, mission goals, quarter limits, elimination and
   winner/news result. Put unresolved branches in `port-gaps.md`; do not mimic
   6502 fall-through.

**Checks:**
1. `eos-rules-check --filter activities,settlement,opponents,events,scoring`
   passes all accepted vectors.
2. A trace proves the 14 settlement effects run in fixed order and finish at
   the oracle checkpoint.
3. AI and human paths reject the same illegal command and draw RNG only from
   documented rule calls.

**Commit:** T5 production/check files and owned `port-gaps.md` additions;
`eos: activities, settlement and opponents (P9 T5)`.

### T6 (medium): OO game controller, setup and turn flow

**Reads:** `notes/setup.md` sections 1-2; `notes/turn.md` sections 1-2 and
4-5; T1 vectors; public `State`, rule and host-independent command headers.

1. Add `game/Game.hpp/.cpp`, `Controller.hpp/.cpp`, `Setup.cpp` and `Turn.cpp`.
   `Game` is the only owner of mutable `GameState`.
2. Define domain commands for title/color choice, mission, player setup, legal
   actions and Next Quarter. No command is an op number or screen byte.
3. Use explicit phases: `Title`, `MissionChoice`, `PlayerSetup`, `PlayerTurn`,
   `ComputerTurn`, `Settlement`, `MissionEnd`. Transitions are methods, not
   hidden list fall-through.
4. Select embedded mission defaults, initialize the state, run the initial
   settlement chain, process one accepted command, then settle if requested.
5. Save/load/restart are controller operations using the serializer. New game
   from identical mission, players and RNG seed is deterministic.

**Checks:**
1. `eos-flow-check` replays all 8 `.pkeys` semantic action sequences.
2. Every P8 forced route is reached from a legal state or listed in
   `port-gaps.md` as oracle-only.
3. Identical new-game inputs make the same checkpoint twice.
4. Next Quarter never waits on wall time, a poll loop or a 6502 cycle budget.

**Commit:** T6 game/controller/check files;
`eos: game controller and phase flow (P9 T6)`.

### T7 (medium): narrow host and a2emu/a2io presentation adapter

**Reads:** `drawops.tsv`; final `screens.tsv`; `notes/presentation.md` sections
1-4; T6 `Game`/`Controller` public headers; `include/apple2tc/a2engine.h`
engine callbacks; `include/apple2tc/a2host.h` keyboard/host section;
`include/apple2tc/a2io.h` keyboard and video accessor docs.

1. Add focused contracts below `ports/`: `Input.hpp`, `Presenter.hpp`,
   `Audio.hpp`, `Clock.hpp` and `SaveStorage.hpp`, plus `Scene.hpp` and typed
   `Key`/pointer events. Add `A2Host.cpp`, `A2HostRenderer.cpp`,
   `A2HostAudio.cpp`, `A2HostInput.cpp` and `engine/EosEngine.cpp`.
   `EosEngine.cpp` implements the C ABI in `a2engine.h`; adapters expose named
   commands, semantic scenes, sound events, UI timing and state blobs only.
2. Keep CPU, disk, RAM addresses, overlays, registers and a2io types out of
   the port interfaces. Only A2-named adapter files may include Apple II host
   types below `$PORT`.
3. Normalize P8 calls into section 4.6 typed scene commands. The adapter owns
   text/hi-res backing buffers and supplies the engine's `get_text_page` and
   `get_hires_page` pages expected by a2host.
4. Implement `run_emulated` as event-driven domain work. Interpret its budget
   only as a UI scheduling hint. Do not spend cycles on game, key polling,
   loader, disk, animation delay or 6502 busy loops.
5. Keep visible title, tone, screen animation and UI pauses on a dedicated
   clock. Provide immediate/no-animation implementations for state tests.
   Route both P8 sound paths (`Tone` and `Tune`) through `Audio`; no sound
   implementation is retained in the model.
6. Translate the original a2host keyboard input in the adapter. The `Input`
   port also carries semantic pointer and shortcut events, reserved for a later
   native frontend, so adding modern keyboard mappings, shortcuts and mouse
   support does not change rules or `Game`. The initial adapter preserves
   original controls.

**Checks:**
1. `eos-scene-check` matches semantic scenes/slots for 8 recordings and 12
   forced routes; frame/cycle values are absent.
2. Immediate and normal timing hosts produce identical canonical checkpoints.
3. A long `run_emulated` with no command advances neither RNG, research,
   events nor quarter.
4. Grep below `$PORT` finds a2io/a2host Apple II types only in
   `EosEngine.cpp`, the A2-named adapter files and the generated compatibility
   shim.
5. Input-port tests prove keyboard and pointer events become the same typed
   domain command where behavior overlaps. Audio events are the same with the
   normal and no-output audio ports.

**Commit:** T7 host files and scene checks;
`eos: narrow host and a2io adapter (P9 T7)`.

### T8 (low): integration, CMake checks and oracle retirement

**Reads:** all prior task public headers and README files; T1-T7 checks;
`decoded/eos/CMakeLists.txt`; `CMakeLists.txt` `add_a2_program`; existing
`decoded/eos/README.md` build section.

1. Add `decoded/eos/port/CMakeLists.txt` and include it from
   `decoded/eos/CMakeLists.txt`. Add `eos-modern` and `eos-modern-run` with
   `add_a2_program`.
2. Link the modern a2emu/a2host target to `a2host`/`a2io`, never `engine6502`.
   Keep `eos` and `eos-irc1` unchanged as oracles. The executable may be
   relinked later to a native renderer/audio/input implementation without
   changing the model, rules or controller.
3. Add focused targets `eos-data-check`, `eos-vector-check`,
   `eos-model-check`, `eos-rules-check`, `eos-flow-check` and
   `eos-scene-check`, each under `$PORT/checks` and independent of source-tree
   disk paths at runtime.
4. Run T1-T7 checks separately, one end-to-end console replay, and the old
   oracle replay. Compare state by named checkpoint and scene stream
   separately; never accept a frame hash as a rule result.
5. Update `decoded/eos/README.md` only after the run target starts without
   `.dsk` arguments. Move oracle regeneration into a labelled verification
   section and list generated data regeneration.

**Checks:**
1. `$REL/eos-modern-run` starts with disk files unavailable.
2. `nm`/link inspection shows no `engine6502` dependency.
3. All focused checks and the coordinator's full wave check pass.
4. Generator rerun is clean; old generated oracle replay is byte-stable.
5. No runtime `open` path below `$PORT` names a `.dsk`.

**Commit:** CMake, README and integration changes;
`eos: integrate and verify modern port (P9 T8)`.

## 6. Exit criteria

* `eos-modern` and `eos-modern-run` are C++17 targets using
  `add_a2_program`; they link `a2host`/`a2io` and not `engine6502`.
* Every runtime mission, table, string and graphic is generated and checked in;
  startup needs no `.dsk`, working-directory disk path or disk argument.
* Counts, byte round trips and `manifest.tsv` all pass; a second generation run
  changes no tracked file.
* All accepted rule vectors, 8 recordings and 12 P8 forced routes match
  canonical state and typed scene results.
* Every game number has a justified fixed-width C++ type; composite 32-bit
  operations use `std::uint32_t`/`std::int32_t`, while true byte/word values
  remain 8/16-bit and implementation counts/indexes use idiomatic C++ types.
  All monetary rule APIs use `Megacredits` or `MegacreditDelta`, not raw ticks.
  Source model/rule files contain no generated `_imm`, emulated register or
  6502-address API.
* Copy protection, boot, RWTS, overlay swapping and disk-swap logic have no
  runtime implementation in `$PORT`.
* `Game` owns `GameState`; rule classes do not include host/render/audio/input
  types; only the a2host/a2io adapter includes Apple II presentation and I/O
  types. Sound, input translation and presentation cross stable, testable
  ports.
* Removing UI animation waits leaves the canonical state sequence unchanged.
  No 6502-speed, input-poll or disk delay remains in controller/rule code.
* Each focused P9 target and the repository suite pass, and the old generated
  oracle replay remains byte-stable.

## 7. Not in this phase

* A literal generated-C or IR-C translation. It would preserve emulated
  registers, machine addresses and accidental flow rather than explain rules.
* Boot, copy protection, RWTS, nibble timing, overlay loading and mission-disk
  drive prompts. P1/P4 mapped them so the modern implementation can omit them.
* A completed native frontend. P9 supplies focused input, presenter, audio,
  clock and persistence ports plus the a2host adapter. A later frontend swaps
  renderer, audio and input implementations together at that boundary,
  including modern keyboard shortcuts and mouse interaction; domain code does
  not change.
* New manual-only rules or guessed meanings for opaque fields. Disk evidence
  remains authoritative, and unresolved fields are preserved or blocked.
* Cycle/frame-hash equality. It remains an oracle diagnostic, while acceptance
  is canonical state, legal actions and semantic scenes.
* Changes to general `tools/`, `tests/`, `lib/`, or `include/`. If P9 truly needs
  a general a2host change, stop and create a separate general-tool task.
