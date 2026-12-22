# P12: close the EOS port gaps (`port-gaps.md`)

Status (2026-12-21): approved by the user (decisions D1-D5, end of section 6);
reviewed once. In progress: see Run state (last section).

P9-P11 left a table of gaps between the port and the original in
`decoded/eos/kb/notes/port-gaps.md` (22 rows). This phase closes every row that
is still a real gap: the blocked and placeholder settlement steps, the computer
player, the KB unknowns those need, a replay of the original's quarter end so
the `inferred` steps can become `observed`, and the UI rows. Rows that are not
worth doing, or that the user has ruled out, are marked out of scope with a
reason (section 6).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent section 2, its own task section and the
format sections its **Reads:** line names.

## 0. What the previous phases found that shapes this one

* The KB already holds most rules. `turn.md` 4.2 (op 5E), 4.3 (all 15 steps)
  and 4.4 (Mission points) are written from the code; what is missing is
  narrow: the 22-byte planet entry layout at `+$CC`, op 59's `JSR $DB52`,
  the exact kind-5 delivery, and the two `computer_station_plans` tables
  (`turn.md` section 6 "Open").
* Steps 6 and 12 are no longer blocked by missing state. Since commit
  57bef31 `SettlementState` has `charge`, `linked`, `sponsor`,
  `module_prices.op_cost_last` and `module_count` (`Settlement.hpp`). Only
  `module_count_prev` (+$78+2m, `setup.md` `F078`) is missing.
* The port's station record is still an opaque byte array that mixes two of
  the original's records. `model/RecordTypes.hpp` `Station::metadata` is one
  `$140`-byte array, with the kind-7 header fields (class `+$0A`, owner
  `+$0D`, arrival `+$0E`, planet `+$0F`, location `+$10`) at the same offsets
  as the kind-8 body bytes (the original's body `+$0E` fuel, `+$0F`
  ore/units, `+$10-$13` counters: `turn.md` 4.3 step 3, `storage.md` section
  3: kind 7 = 20 bytes at `$7C00+20n`, kind 8 = 320 bytes at
  `$8600+320(n&7)`, copied to `$F460` and `$F280`). T23 of P11 put fuel, ore
  and counters at port-chosen offsets `0x14-0x19` to avoid the clash. The
  original splits header and body only because 64K of RAM cannot hold all
  128 bodies (about 40 KB): the 20-byte headers stay resident, and bodies are
  paged in eight at a time by op `3F`. That is a hardware limit, not a
  separation of concerns, so T6 replaces `metadata` with one `Station` struct
  of named fields (section 3.8, principle 0.1). Step 3 cannot be ported
  faithfully until then.
* The kind-7 record index is already the port's station id: player p owns
  records 32p..32p+31 (`turn.md` intro) and P11 T19 gives a new station the id
  `32*player + slot` (lowest free slot). T1 confirms it for the news `d` byte.
* The original's state block layout is fully known (`data/generated/records.hpp`,
  generated from the disk: mission `$4000`, planets `$4200+$200i` with
  `map_opaque` = `+$CC..+$1FF`, modules `$5400+$40m`, probes kind 2
  `$5E00+4n`, technologies `$6200+$40t`, shuttle types kind 4 `$6600+16r`,
  shuttle missions kind 5 `$6800+20n`, players `$7200+$280p`, station headers
  `$7C00+20n`, bodies on disk and at `$8600+320(n&7)` when resident). So an
  importer from an original RAM image is a parse, not a reverse-engineering
  job (T12). Most of the port's records still follow that layout because
  they were first written as mirrors of it, but the port model is not
  required to keep it (principle 0.1): the importer maps each original
  address to a named port field, and that table is the one place in the
  port where original offsets live.
* Root states exist for every mission: `kb/explore-roots.tsv` roots m00-m06
  are nodes 2-8, `/home/ubuntu/eos/p6-work/x/states/<node>.a2st`, at the
  Players screen 3A after the mission loads (player types still 0, `$7226` =
  0, measured). `forces.tsv` rows `last_quarter_*` show that keys W, Return,
  Return from such a state run a whole quarter end (`D 5E 30 60 62 3F`).
  `x` run 8713 (states 271 -> 5087) is a natural quarter end with a computer
  player (`turn.md` section 1).
* Tools that make a replay possible without new tool code: `a2run --restore
  --save-state --probe` (a probe `stop` ends the run), `statefile.py peek` and
  `poke`, `--snapshot-at`. Step entry addresses are in `turn.md` section 2.
  Op 5E's overlay (d3 `$13`) and op 60's (d3 `$10`) both load at `$E000`, so a
  stop at a step address must test which part is loaded (T5).
* The port has no sound and no Apple II drawing since P11 (T17 deleted
  `app/Session.cpp`, `ui_routes.hpp`, the A2 front end). Rows that name them
  are stale.
* Port saves need no compatibility (user decision, 2026-12-21: the user is
  the only user and saves come from test runs). A task that changes the save
  layout just changes `state/serialization.cpp`: no major/minor bump, no
  migration or old-format load path, and any check fixture holding a save
  is regenerated. This holds until the port is released to others. Checks:
  `run-checks.sh` names `data vector model rules flow playable-rules queries
  ui`; `checks/q_*.cpp` and `ui_*.cpp` are globbed into targets.

### 0.1 Principle: port the behaviour, not the 1980s storage

The original's data layout is shaped by a 64K 6502 machine with two
floppy drives. Many of its choices exist only to fit that machine: records
split so a small part stays resident while the rest is paged from disk
(station header and body); overlays loaded over each other at `$E000`;
fixed-size arrays with free-slot sentinels; ids derived from storage
position (`32*player + slot`); tables that overlap by index range to save
bytes (the player's ready-stock and research tables); fields packed into
bit masks or nibbles (`P<<4 | L`); big-endian or BCD numbers; values kept in
scratch bytes shared by unrelated routines. The port does not carry these
forward unless they change what the player sees.

* **Port model records use named, typed fields.** No new offset constants
  into opaque byte arrays in game, query or UI code. A task that needs a
  field still inside a `pad_xx` / `*_opaque` array turns it into a named
  member, splitting the pad around it; bytes nobody names yet stay as
  `pad_xx` until they are, so imported state round-trips.
* **Original addresses and offsets live in three places only:** KB notes and
  rows (as evidence), the data generator (`embed_data.py`, `records.hpp`),
  and the replay importer/exporter (`checks/replay/OriginalState.cpp`, with
  its address-to-field table). Code comments may cite them as evidence.
* **Keep a storage-driven behaviour only when it is observable:** a limit the
  player can reach (61 news items, 32 stations per player), a value the
  player sees that depends on the encoding (32-bit wrap, integer division
  order), a random draw order, or an id the original's data or text uses
  (the news `d` byte names a station by its record index). Write it as a
  rule with its evidence, not as a layout. If a paging effect changes
  results (a write to a body that is not resident is lost, say), the KB
  records it as a quirk and the task stops and reports, so the user decides
  whether the port reproduces it.
* **When unsure whether a choice is behaviour or storage, stop and report**
  (rule 2.10). Do not copy the layout "to be safe".

Field order in the port's records does not matter. Where an existing port
record still mirrors the original layout, it may stay so until a task needs
one of its fields; P12 does not rewrite records it does not touch.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline: build, all checks, port-gaps row count, root states present | haiku | - | 1 |
| T1 | KB: Mission points (planet entries at `+$CC`, probe countdown, kind-7 index, quotas) | sonnet | - | 1 |
| T2 | KB: station header vs body; steps 3, 6, 12 (op 59), 14-15 exactly | sonnet | - | 1 |
| T3 | KB: computer player op 5E exactly; `computer-plans.tsv` | sonnet | - | 1 |
| T4 | KB: player record and mission `$3E-$3F` byte rows in `structs.tsv` | sonnet | - | 1 |
| T5 | Capture of the original's quarter end: `settle_capture.py`, base scenarios, fixture | sonnet | - | 1 |
| T6 | Port: `Station` as one struct of named fields (replaces `metadata`) | sonnet | T2 | 2 |
| T7 | Capture: station, Mission-point, delivery and computer-player scenarios | sonnet | T1, T2, T3, T5 | 2 |
| T20 | KB + port: Search Life re-rolls its planet entries at mission load (`$EE06`); added after the review (Q2) | sonnet | T1 | 2 |
| T8 | Port seed: `SetupGame` carries it, New Game form shows it, checked against the root states' generator | sonnet | T20 | 3b |
| T22 | Port + KB: technology growth spread as in the original, with a test option for the own spread; added after the review (D10) | sonnet | T8 | 3c |
| T9 | Remove the four unused setup commands; every remaining command operand has a widget | sonnet | - | 2 |
| T10 | Dropped (D2): the news modal stays; T18 closes the row | - | - | - |
| T11 | Port: settlement plumbing (step files, full `SettlementState`, mapping) | sonnet | T1, T2, T4, T6 | 3 |
| T12 | Port: `eos-settle-replay` (original state importer, step-by-step compare) | sonnet | T7, T11, T22 | 4 |
| T13 | Port: steps 6 and 12 with op 59 | sonnet | T12 | 5 (batch A) |
| T14 | Port: steps 3 and 14-15 (colony supply, kind-5 deliveries); flight values checked against T19 | sonnet | T12, T19 | 5 (batch A) |
| T15 | Port: step 4 Mission points, news types 3 and 4 | sonnet | T12 | 5 (batch A) |
| T16 | Port: computer player op 5E | sonnet | T3, T12 | 5 (batch B) |
| T17 | Port: replay the inferred steps (2, 5, 7-11, 13); fix or keep with reason | sonnet | T12 | 5 (batch B) |
| T23 | Capture + port: shuttle flights are created when a player first opens the Shuttles tab in a quarter (op 67); added after the review (Q6) | sonnet | T14, T16 | 5 (batch C) |
| T24 | Port: flight, probe and research-goal bytes as named fields; added after T18 step 3a | sonnet | T18 | 6 |
| T18 | Close: checks, row audit, pointers in `turn.md` | haiku | all | 6 |
| T19 | Capture: Cargoliner and Explorer flights (launch fuel and quarters, in-flight quarter ends, refuel) | sonnet | T2, T5 | 2 |

At most 3 tasks run at once (memory). Wave 1 runs as batch A (T0, T1, T2)
and batch B (T3, T4, T5); wave 2 as batch A (T5 again, T20, T9) and batch B
(T7, T19; T6 ran early with wave 1). T8 ran again after wave 3, then T22 alone, because both edit
`SetupGame`, `Setup.cpp` and the New Game form. After each batch the coordinator merges, builds the explicit `eos-*`
targets, runs `run-checks.sh` (all names) and `tests/run-tests.sh` once.

Shared files. Each task edits only its own rows of `port-gaps.md`, its own
lines of `statusOf` in `Settlement.hpp` and its own rows of
`checks/vectors/settlement-known.tsv`. These rows are adjacent, so git may
report a conflict: the coordinator resolves it by keeping both tasks' lines;
any other conflict is a stop.

Why these models. T0, T9 and T18 run fixed commands and fill fixed tables:
haiku. T1-T4 read 6502 code against fixed questions and judge what bytes
mean; T5, T7 and T19 design emulator runs inside a fixed format (3.2-3.4); T6,
T11 and T12 are port design inside fixed formats; T13-T17 port rules from
notes and fix them against the replay; T8 needs judgement on small
things: sonnet. No task needs opus: every question is fixed here, and an
open answer leaves one row `blocked` with a reason, which does not change
the plan.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Change files only under `decoded/eos/`. Do not change `tools/`, `tests/`,
   `lib/` or `include/`, and put no EOS fact there. If a general tool lacks
   something you need, stop and report; do not work around it in EOS files.
3. The port stays standalone: no file under `$PORT` may use a path outside
   `$PORT` at build or check time. KB references in comments are text and
   allowed. Port code is C++17, `.clang-format` (run `git clang-format` on
   your staged files only), no `assert(`: checks use `EOS_REQUIRE`.
4. Python is 3.10 standard library. A script that writes a file writes the
   same bytes when run twice; run it twice and check `git status` shows no
   change after the second run.
5. Every EOS fact you write in code, a KB row or a note has evidence (a
   `view.py dis` command, a run you made with its command line, a KB note and
   section, or `file:line`) and a confidence (`observed`, `static`,
   `inferred`, `hypothesis`). Do not guess a value: leave it out and say so.
6. Every check your task names must pass after your change. Never delete or
   weaken an assertion. An expected value may change only where your task
   says so; give one line of reason per changed value.
7. Read only the files and sections in your **Reads:** line. Never read
   `docs/plans/`, `$PORT/UI.md` or `$KB/notes/port-gaps.md` beyond the rows
   your task names. Facts from elsewhere are copied into your task.
8. Memory: every cmake, ninja, compiler, check, emulator and generator
   command runs inside `systemd-run --user --scope -q -p MemoryMax=8G -p
   MemorySwapMax=0 <command>`. Configure once with `cmake -G Ninja -B
   cmake-build-debug -DCMAKE_BUILD_TYPE=Debug`, then `ninja -j6 -C
   cmake-build-debug <targets>` with explicit targets only (list them with
   `ninja -C cmake-build-debug -t targets all | grep eos-`). Never bare
   `ninja`. A command that dies with no output has hit the cap: report it,
   never raise the cap.
9. Run only the checks your task names: `$PORT/checks/run-checks.sh
   cmake-build-debug <names>` and `git diff --check`. Never run
   `tests/run-tests.sh`.
10. Stop and report instead of improvising when: evidence is missing or
    conflicts; a choice is not fixed by your task or a format section; you
    need a file your task does not list; a named check fails for a reason
    outside your files; a measured result is not what your task expects.
11. Paths: `$ROOT=/home/ubuntu/eos/apple2tc` (in a worktree, the worktree
    root); `$PORT=$ROOT/decoded/eos/port`; `$KB=$ROOT/decoded/eos/kb`;
    `$WORK=/home/ubuntu/eos/p12-work` (scratch, never committed; use
    `$WORK/t<n>/`); `$A2=/home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2run/a2run`
    (read-only; do not rebuild it); `$A2MCP=/home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2mcp/a2mcp`
    (the same machine driven by JSON-RPC on stdin/stdout, `docs/a2mcp.md`;
    read-only, only for tasks that name it); `$IMG=/home/ubuntu/eos/EOS_Crack` (the
    three `.dsk` files); root states `/home/ubuntu/eos/p6-work/x/states/<node>.a2st`;
    memory images for `view.py` in `/home/ubuntu/eos/p*-work/work/<image>.ram`.
12. Port model, not memory image: records use named, typed fields; never add
    an offset constant into an opaque byte array in game, query or UI code.
    Need a field that is still inside a `pad_xx` / `*_opaque` array? Make it
    a named member and split the pad around it. Original addresses appear
    only in KB evidence, the data generator and the replay importer's
    address-to-field table. Keep a layout-driven behaviour (a limit, a wrap,
    a draw order, an id the original's text uses) only when the player can
    see it, and write it as a rule with evidence. Old saves need not load:
    change the save format freely, with no version bump or migration.
13. Report (under 40 lines): files changed, checks run with their result
    lines, the counts your task asks for, changed expected values with
    reasons, the commit hash, anything blocked, and the new text of every
    `port-gaps.md` row you changed.

## 3. Formats

### 3.1 `port-gaps.md` rows

The table keeps its five columns `route | routine | confidence | evidence |
gap`. `confidence` is one of `observed`, `inferred`, `hypothesis`,
`placeholder`, `blocked`, `out of scope`. A task replaces only the rows its
section names, in place, and keeps their order; a new row goes at the end.
`gap` says what is still different from the original, or `None.` when
nothing is. An `out of scope` row's gap starts with `Out of scope:` and
gives the reason. A row may be `observed` only when `eos-settle-replay`
(3.6) matches every case for that rule, or a run named in `evidence` shows
it.

### 3.2 `$KB/analysis/settle-scenarios.tsv` (T5 writes, T7 and T19 append)

Columns: `case	root	pokes	keys	purpose	confidence	evidence`.

* `case`: `[a-z0-9-]+`, unique. Rows in the order they were added.
* `root`: a root of `explore-roots.tsv` (`m00`..`m06`) or `x:<node>` (a
  state of `/home/ubuntu/eos/p6-work/x/states`).
* `pokes`: space-separated `ADDR=HEX` (main RAM, 4 hex digits, bytes in
  memory order), applied with `statefile.py poke` to the root; `-` for none.
* `keys`: the keys typed after the pokes, comma-separated names
  (`W,Return,Return`).
* `purpose`: which steps the case exercises and how (`steps 7-8: two players
  with Solar Collectors in commerce at charges 150.0 and 250.0`).

### 3.3 Capture points and ranges

A point is the machine state when the PC first reaches an address, after the
arming condition. Every step address is armed by the first arrival at
`$E100` while the part `$10` signature (a byte range chosen by T5, written in
the header comment of `settle-scenarios.tsv` with its evidence) is loaded.

Capture is by print (user decision Q1, 2026-12-21): a probe `stop` only takes
effect at the end of the frame, so a saved state is not at the address. The
probe itself prints the PC and the ranges below when the PC first reaches the
point (a first-arrival flag per point); several points may share one run once
T5 step 1 has proved that this equals `--snapshot-at` dumps.

| point | address | meaning |
| --- | --- | --- |
| `nq` | - | the root after the pokes, before the keys |
| `op30` | `$B7B8` | after the four `5E n` (computer turns) |
| `s1` .. `s13` | `$E133 $E1B0 $E2E2 $E561 $E5CE $E69F $E794 $E939 $EA84 $EB64 $EC95 $ED46 $EDE7` | entry of step k |
| `s14` | `$E12B` | `INC $0004` |
| `s15` | `$EE7A` | entry of step 15 |
| `end` | `$B74B` | after op 60 and op 30's topic news, before the winner test |
| `row:<n>` | `$9D3C` | station body n (320 bytes) as the run first read it: printed when op `3F`'s copy has finished, for every op `3F` from the start of the run |

Ranges captured at each point (main RAM, `$D000-$FFFF` as the
CPU reads it at that moment): `$0000-$00FF`, `$4000-$85FF`, `$8600-$8FFF`,
`$9200-$92FF`, `$A9B9-$A9BD`, `$E000-$E0FF`, `$F000-$F4FF`.

### 3.4 `$PORT/checks/vectors/settlement-replay.tsv` (written by `settle_capture.py`)

Columns: `case	point	addr	hex	confidence	evidence`.

* Order: cases as in `settle-scenarios.tsv`; points in the order of 3.3
  (`row:<n>` last, by n); `addr` ascending.
* `addr`: 4 hex digits, upper case (for `row:<n>`, the offset in the body,
  `0000-013F`). `hex`: lower case, at most 64 bytes per row.
* Point `nq`: every nonzero byte of the ranges of 3.3; a run of 16 or more
  zero bytes is left out, and a byte no row gives is 0.
* Every other point: only the bytes that differ from the previous point, zero
  bytes written out.
* `confidence` is `observed`. `evidence` is the `a2run` command line (with
  `$A2`, `$IMG` and `$WORK` written as such) on the first row of each
  (case, point), `-` on the others.

### 3.5 `$PORT/checks/vectors/settlement-known.tsv` (T12 writes; T13-T17 remove or keep rows)

Columns: `case	from	to	addr	name	port	original	reason	owner`. One row
per differing byte that is known and accepted for now. `owner` is the task
that must remove it (`T13`..`T17`), or `kept` when the difference stays (the
`reason` then says why and names the KB evidence). Sorted by case, from,
addr. At the end of the phase only `kept` rows remain.

### 3.6 `eos-settle-replay` (T12)

`eos-settle-replay --vectors DIR [--case C] [--verbose]`, source
`checks/settle_replay.cpp` with `checks/replay/OriginalState.{hpp,cpp}`;
run-checks name `replay` (`"$B/eos-settle-replay" --vectors
"$port/checks/vectors"`).

For each case it rebuilds the RAM of each point (nq, then each later point's
changes applied), imports each into a `state::GameState` plus the
settlement scratch (`$E05C-$E06F` into `SettlementState`), and checks these
pairs:

| from -> to | port code run |
| --- | --- |
| `nq -> op30` | the computer turns (skipped, status `skip`, until T16) |
| `op30 -> s1` | nothing (an importer check: no byte may differ) |
| `s<k> -> s<k+1>`, `s14 -> s15` | `SettlementService::runStep(step k)` |
| `s15 -> end` | step 15 and the op-30 topic news |

It exports the port's result to the RAM layout and compares the addresses
the importer reads (the "modelled" addresses: a table in
`OriginalState.cpp`, each with a name like `player1.cash`). A difference is
`known` if a `settlement-known.tsv` row matches (case, from, to, addr) with
the same two values, `skip` if the step's `statusOf` is not
`kImplemented`, else `mismatch`. Output: one line per difference `case from
to $ADDR name port original status` (with `--verbose`), then `replay: C
cases, P pairs, M match, K known, S skip, X mismatch`. Exit 1 if X > 0, or
if a known row matched nothing (a stale row).

### 3.7 Settlement files after T11

`game/settlement/Settlement.{hpp,cpp}` keep the types, `settleQuarter`,
`runStep` and `drawGrowth`. One file per step defines its
`SettlementService` member: `Accounts.cpp` (1), `StationBonuses.cpp` (2),
`ColonySupply.cpp` (3), `MissionPoints.cpp` (4), `Technologies.cpp` (5),
`ChargeRanking.cpp` (6), `UsePercent.cpp` (7), `Income.cpp` (8),
`ResearchRolls.cpp` (9), `TechnologyLevels.cpp` (10), `Sponsors.cpp` (11),
`Upkeep.cpp` (12), `PriceRises.cpp` (13), `Deliveries.cpp` (14-15).
`CMakeLists.txt` globs `game/settlement/*.cpp`. `game/SettlementMapping.{hpp,cpp}`
(namespace `eos::game`) hold `toSettlementState(const state::GameState &)`,
`applySettlement(state::GameState &, const settlement::SettlementState &)`
and `quarterEndTopic(state::GameState &, settlement::SettlementState &,
RandomSource &)` (op 30's topic news, moved from `Turn.cpp`).
`Game::runSettlement` is these three calls around `settleQuarter`.

`SettlementState` gains (all filled by `toSettlementState`, written back by
`applySettlement`): per player `module_count_prev[40]` (+$78+2m),
`ready_stock[40]` (+$C8+2m); `stations`, the `model::Station` records of
3.8 for every station with a name (replacing `StationBonusInput`);
`planet_sites[9]` (the planet entries at `+$CC` of the current state);
`probes` (the kind-2 probe records); `shuttle_missions` (the kind-5 records,
in record order); `station_permits[4]` (`$920C`). Each of these is a struct
with the named fields that `mission-points.md` (T1) and
`settlement-detail.md` (T2) give, plus `pad_xx` for bytes they leave
unnamed (principle 0.1). Step code reads fields by name and never by
offset; the KB evidence goes in a comment on the field.

### 3.8 `Station` as one struct of named fields (T6)

`model::Station` loses `metadata` and becomes one struct with a named,
typed member per field: `id`, `planet`, `name`, `station_class`, `complete`,
`owner`, `arrival`, `location` (from the original's kind-7 header), `fuel`,
`ore_units`, `delivery_counters[4]`, the module grid and grid states (from
the kind-8 body; the grid may stay the existing `modules` vector if it
already holds the same information), plus every other field T2 section 3.1
names. Every station value the port reads or writes today keeps a named
member, whether or not T2 names it: that includes the start quarter
(`constants::kStationStartQuarterOffset` = `0x0C` in `GameConstants.hpp`,
used by `Setup.cpp` and `queries/Advanced.cpp`), which moves out of
`GameConstants.hpp` with the other offsets. Header-versus-body is not a port concept (principle 0.1): the
original split them only because 64K cannot hold all bodies. Field order
is free.

* Bytes T2 leaves unnamed stay in `pad_xx` members so an imported station
  exports back to the same bytes; each pad's comment says which original
  record and offsets it holds (`header +$11..+$13`, say).
* If T2 finds a station can exist with a header and no body (planned or
  under construction), the struct says so explicitly (a named flag or a
  documented rule such as "body fields are 0 until `complete`"), not by an
  absent array.
* If T2 finds a paging side effect that changes results (a write to a body
  that is not resident, a body not written back), T6 stops and reports; the
  user decides whether the port reproduces it.
* The mapping to the original's addresses (`$7C00+20n` + offset for header
  fields, the body's `$F280`-relative offset for body fields) lives only in
  T12's importer table, which also names each field's record and offset in
  replay reports (`fuel (body +$0E)`).
* The port-chosen offsets `0x14-0x19` and every `k*Offset` constant go away.
  The save format changes with the struct; old saves are not loaded (section
  0) and any fixture holding a save is regenerated.

### 3.9 KB notes of wave 1

Each note has: `## 1. Summary`; `## 2. Answers`, a table `| Q | answer |
confidence | evidence |` with one row per question of the task (evidence is
a command that was run); `## 3. Rules`, numbered steps written for the
implementer, each step with its address; `## 4. Open`. Notes:
`$KB/notes/mission-points.md` (T1, questions M1-M7), `$KB/notes/settlement-detail.md`
(T2, D1-D7; its section 3 has subsections 3.1 station header and body, 3.2
step 3, 3.3 step 6, 3.4 step 12 and op 59, 3.5 steps 14-15),
`$KB/notes/opponents.md` (T3, C1-C8).

`$KB/port-data/computer-plans.tsv` (T3): columns `table	t	step	module
rotation	cell	disk	confidence	evidence`; `table` `a` (`d3:13:01:58`) or `b`
(`d3:13:01:68`), `t` 0-15, `step` 0.. in plan order, `module` 0-39,
`rotation` 0-3, `cell` 0-143, `disk` the `dN:TT:SS:OO` of the two bytes.
Sorted by table, t, step. The `$FF` end mark has no row.

## 4. Tasks

### T0 (haiku): baseline

**Reads:** `$PORT/checks/run-checks.sh`; `$KB/notes/port-gaps.md` (count only).

1. Configure, then build the `eos-*` targets listed by `ninja -C
   cmake-build-debug -t targets all | grep -o '^eos-[^:]*'`.
2. `run-checks.sh cmake-build-debug` (all names).
3. Counts: rows of `port-gaps.md` by `confidence` (`awk -F'|' 'NR>4{print
   $4}' | sort | uniq -c`); `ls -l` of `/home/ubuntu/eos/p6-work/x/states/{2..8,271,5087}.a2st`;
   `test -x $A2`; `free -g`.

**Checks:** step 2 result line (expect 8 passed). **Commit:** none.

### T1 (sonnet): KB note on Mission points

**Reads:** sections 3.1, 3.9; `$KB/README.md`; `$KB/notes/turn.md` sections 3, 4.3
steps 2 and 4, 4.4, 6; `$KB/notes/news.md` sections 2.3, 3.3.1;
`$KB/notes/setup.md` rows `d3:10:05:61`, `F47C`; `$KB/notes/storage.md`
section 3; `$KB/notes/construction.md` R1; `--help` of `tools/re/view.py`,
`records.py`, `xref.py`. Images: d3 `$10` overlay `I00847f99`; port data
`$PORT/data/generated/records.hpp` (`PlanetRecord` and `kGameStates`
only, for the decoded bytes).

Answer by reading `award_mission_points` (`$E465`) and
`score_stations_and_probes` (`$E561`):

* M1. The 22-byte entry per location at planet `+$CC`: every byte of entry
  0 (`+0..+2`) and entries 1-3 (`+3`, `+9`, `+15`), and bytes 21. How many
  locations per planet (308 / 22 = 14)? How the location index is chosen.
* M2. The claimed bits: which bits per player, and where they are set.
* M3. The station walk: order (127..0), "has a name" test, entry order
  (3, 2, 1), class tests (>= 7 equal and `+$E` = 0 and complete or class 7;
  < 7 bit (class-2) of a class >= `$20`), quotas `$E064`/`$E068`, `$E06C`
  for planets >= 5.
* M4. Probe records (kind 2, `$5E00+4n`): the countdown, when and where it
  decrements, the order of records (0, 255, ..., 1), what is written when
  it reaches 0 (freed `$64`?).
* M5. The news call: bytes `62 03|04 (P<<4|L) n d pts`; `d` is `$06` (kind-7
  index) for a station, the owner for a probe. Confirm the kind-7 index of
  player p's slot k is `32p + k`.
* M6. Points width (one byte?), `mission_points` add (u16, overflow).
* M7. Decode every entry with a nonzero type for the 8 game states of
  `kGameStates` (d3 and the 7 d2 missions) and compare with the points list
  of `turn.md` 4.4.

1. Write `$KB/notes/mission-points.md` per 3.9. Section 3 is the full paying
   rule in order (stations, then probes), with every random draw (expected:
   none). Add section 5, a table `| state | planet | location | entry |
   class | type | points |` of M7.
2. Check: rerun two of your `view.py dis` commands chosen with
   `python3 -c "import random; random.seed(121); print(random.sample(range(1, 8), 2))"`
   (question numbers) and confirm the addresses.
3. Update the `port-gaps.md` rows "settlement step 4" (evidence: add the note;
   gap: what is still not ported) and none other.

**Checks:** `git diff --check`; M7 table matches `turn.md` 4.4 for every
mission it names (count of matches / mismatches). **Commit:**
`$KB/notes/mission-points.md`, `$KB/notes/port-gaps.md`; `eos: KB note on
Mission points (P12 T1)`.

### T2 (sonnet): KB note on station records and settlement steps 3, 6, 12, 14-15

**Reads:** sections 3.1, 3.9; `$KB/README.md`; `$KB/notes/turn.md` sections 3,
4.3, 6; `$KB/notes/storage.md` section 3 and op `3F`; `$KB/notes/construction.md`
sections 3 and 4 (R1, R7, R8); `$KB/notes/stations-advanced.md` (rules R1-R10);
`$KB/notes/activities.md` section 3 and the Shuttles rules (R7-R9);
`$KB/notes/setup.md` rows `d3:10:02:34`, `ram:EE7A:-:335d7e75`, `F078`;
`--help` of `tools/re/view.py`, `records.py`, `xref.py`. Images: d3 `$10`
overlay `I00847f99`; op 59 in overlay `$0D` (find the image with
`grep -l` over `$KB/routines.tsv` for `DB52`).

* D1. Kind-7 header (20 bytes) and kind-8 body (320 bytes): every field of
  each that any settlement step, op 40, op 35/`$AFFF` or the Cargoliner code
  reads or writes, with its offset. Confirm body `+$0E` fuel, `+$0F`
  ore/units, `+$10-$13` delivery counters, `+$00` (cargo x crew). Say which
  port header fields clash with them. Also: (a) can a station have a header
  but no body (planned, under construction), and what do its body bytes hold
  then; (b) does any rule depend on which bodies are resident (`$3C`, op
  `3F`): an update to a body that is not resident, a body not written back,
  a read of stale data. Name each such effect as a quirk with its address,
  or say none was found and with which command.
* D2. Step 3 (`$E2E2`, `find_station_of_class` `$E234`): the loops (players,
  planets 8..0, stations), every class code, the unit transfers with their
  limits, "next to a Fuel Depot", the Low Earth refuel, the Space Colony
  completion and what it writes, the counter `+$E` of classes with low bits
  7.
* D3. Step 6 (`$E69F`, `$E679`): the m range (9..27 or 9..28), who counts,
  ties, level limits, `charge_prev`.
* D4. Step 12 (`$ED46`) and op 59 (`$DB52`): order of the upkeep and the
  refund (per m or after the loop), the sponsor test, which op_cost (+$20 or
  +$24), 32-bit sign handling, `module_count_prev`.
* D5. Steps 14-15 (`$E12B`, `$EE7A`): the kind-5 record layout (compare the
  port's `VehicleState`: type 0, flight 1, launch quarter 2, cargo 4-11,
  owner 12-19), what "+$C8 counts = 0" clears (the ready stock `$F0C8`?
  then unused ready stock is lost each quarter), the slot order, how used
  records are removed.
* D6. Is anything else in op 60 between the steps (`$E100-$E132`)?
* D7. Where the original decrements the probe countdown and moves a
  Cargoliner (step 3 or 4?), so the port can do it in the same step.

1. Write `$KB/notes/settlement-detail.md` per 3.9.
2. Check as in T1 step 2 with seed 122 over 1..7.
3. Update the `port-gaps.md` rows "settlement step 3", "settlement step 6",
   "settlement step 12", "settlement steps 14-15" (evidence and gap only).

**Checks:** `git diff --check`. Counts: D answered observed / static /
inferred / open; port header fields that clash with body fields; paging
quirks found.
**Commit:** `$KB/notes/settlement-detail.md`, `$KB/notes/port-gaps.md`;
`eos: KB note on station records and settlement steps 3, 6, 12, 15 (P12 T2)`.

### T3 (sonnet): KB note on the computer player (op 5E)

**Reads:** sections 3.1, 3.9; `$KB/README.md`; `$KB/notes/turn.md` sections 2,
4.2, 4.7, 6; `$KB/notes/construction.md` sections 3 and 4 (grid cell and
state encoding, rotation); `$KB/notes/storage.md` op `3F`; `--help` of
`tools/re/view.py`, `records.py`, `tabfind.py`. Images: d3 `$13` overlay
`I022a732b`; the disk `$IMG/d3_mission.dsk`.

* C1. Decode both `computer_station_plans` tables (`d3:13:01:58`,
  `d3:13:01:68`) and every `list_pointers_8` plan they point to.
* C2. `computer_research_odds` (`d3:13:01:78`): where the table ends; what
  a quarter past the end reads.
* C3. The new station: every header and body byte written (name "E <n+1>0<k>",
  planet 2, location, owner, build step `+9`, class not set), and how a plan
  continues in a later quarter.
* C4. Grid state byte `($10 if m >= 9) OR rotation`: compare with the
  port's state encoding (`construction.md`) and say if they agree.
* C5. Step 4 module switching: loop order (stations, cells 143..0), the
  research_count updates, what happens for m outside 9..26.
* C6. Step 5 charges: integer order of the operations, the (t, slot) pairs,
  c = 0, `research_goal`.
* C7. Cash: `+500` when `$0004` = 1, `x 107 / 100` at the end; widths and
  overflow.
* C8. Every `rand` of op 5E in order (for the port's draw order).

1. Write `$KB/notes/opponents.md` per 3.9 and `$KB/port-data/computer-plans.tsv`
   per 3.9. The screens of op 5E ("is building his station..", the Module
   Summary) go in section 1 as one paragraph; they are not ported (section 6).
2. Check: every plan's cells are inside 0-143 and no cell repeats in a plan
   (count); rerun two `view.py dis` commands chosen with seed 123 over 1..8.
3. Update the `port-gaps.md` row "computer player (op 5E)" (evidence only).

**Checks:** `git diff --check`; plan rows per table; C answered
observed/static/inferred/open. **Commit:** the two files and
`port-gaps.md`; `eos: KB note on the computer player (P12 T3)`.

### T4 (sonnet): KB rows for the player record and mission bytes `$3E-$3F`

**Reads:** section 3.1; `$KB/README.md` (structs.tsv format); `$KB/structs.tsv` rows
`player` and `mission`; `$KB/vars.tsv` rows `F0..`-`F2..` and `403A`-`403F`;
`$KB/notes/turn.md` section 3; `$KB/notes/setup.md` section 3;
`$KB/notes/construction.md` section 3; `$KB/notes/finance.md` section 3;
`$KB/notes/activities.md` section 3; `$PORT/model/RecordTypes.hpp` (the
`Player` and `Mission` structs only); `--help` of `tools/re/xref.py`,
`view.py`, `kbquery.py`.

1. Add a `structs.tsv` row for every player-record field that a note names
   (offset from the record start, width, type, meaning, confidence, the note
   and section as evidence). Replace the single `pad_1a` row by these rows
   and `pad_<off>` rows for the gaps between them; keep the old row's
   evidence in the gap rows.
2. Mission `$3E-$3F`: find every reader and writer of `$403E`, `$403F` with
   `xref.py` over the images (and of `+$3E` of the mission record through
   op 11, if the mission is copied). Write the answer as a `structs.tsv`
   mission row (`hypothesis` "no reader found" with the command, if none).
3. Update the `port-gaps.md` rows "Mission header bytes" and "Player record
   bytes": bytes named now (count) and what stays opaque. T4 changes no port
   code: the tasks that use a field turn it into a named `Player` member,
   splitting `pad_1a` around it (principle 0.1). Where two tables overlap by
   index range (ready stock and research), say whether the overlap is only
   byte-saving or whether a write to one is read as the other; only the
   second is a behaviour the port must keep, and the rows say which.

**Checks:** `python3 tools/re/kb.py check $KB` (or the check command its
`--help` names); counts: player bytes named / 414; mission readers found.
**Commit:** `$KB/structs.tsv`, `$KB/notes/port-gaps.md`; `eos: KB rows for
the player record and mission bytes 3E-3F (P12 T4)`.

### T5 (sonnet): capture the original's quarter end

**Reads:** sections 3.2, 3.3, 3.4; `docs/probes.md` sections "install",
"Statements" (`stop`, `key`), "Limits"; `--help` of `$A2`,
`tools/re/statefile.py`, `explore.py` (`keys`, `path`), `checkpoint.py`,
`view.py`; `$KB/explore-roots.tsv`; `$KB/forces.tsv` rows `last_quarter_*`;
`$KB/notes/turn.md` sections 1-3; `$KB/notes/rng.md` section 2;
`$KB/notes/storage.md` section 3 and op `3F`; `$KB/recordings.tsv`.

The capture script is EOS-specific and lives in the KB:
`$KB/analysis/settle_capture.py` (`--a2 PATH --images DIR --states DIR
--work DIR --scenarios FILE --out FILE [--case C]`).

1. Prove the method on root m00 (node 2) with keys W, Return, Return
   (`--restore`, `--frames 20000`). Known from an earlier attempt: a probe that
   prints the ranges at the first arrival at one address (`$E1B0`) equals the
   `--snapshot-at=E1B0` dump of the same run (22,534 bytes), and keys work after
   a restore. Not yet tested, and to be proved here first: one run that prints
   ALL points of 3.3, each with its own first-arrival flag. For every point of
   m00 make a separate `--snapshot-at=<address>` run without the capture probe
   (only what the keys need) and compare all ranges byte for byte; also check
   that the last point of the capture run comes at the same machine time
   as in the run without the print probe, or that every point's bytes are equal
   (prints must not change the machine). If any byte differs, fall back to one
   run per point if that is exact, and say so; if that is not exact either,
   stop and report. If a probe is too large for the engine's limits, split the
   ranges over runs in the same way and prove the result the same way.
2. Pick the signature: bytes in `$E100-$E1FF` that differ between the
   overlays `I00847f99` (part `$10`) and `I022a732b` (part `$13`). Write it
   with its evidence in the header comment of `settle-scenarios.tsv`.
3. Pokes: a stored player record (`$7200+$280p`) is also in the work buffer
   `$F000-$F27F` when it is the loaded one; poke both when the buffer's 640
   bytes equal the record's. Note how you tell (evidence).
4. Rows: for every op `3F` call the run makes, from its start, the probe at
   `$9D3C` (the copy has finished) prints n and `$F280`, 320 bytes; `row:<n>` is
   the first print of each n.
5. Write `settle-scenarios.tsv` with these cases (players typed by poking
   `+$26`: 1 human, 3 computer):
   * `plain-m00`: m00, four human players, no other poke.
   * `economy-m00`: m00, players 0 and 1 human with commerce modules of
     types 9 and 12 (`module_count`, `research_count`), charges far apart,
     research goals 1 and 2, cash 50.0 for player 1 so upkeep can make it
     negative; Sponsors on (`$0019`).
   * `sponsor-m00`: as `economy-m00` with player 0's letters high enough that
     step 11 makes a sponsor (pick the letters from the formula of
     `turn.md` 4.3 step 11 and say so).
   * `natural-x8713`: `x:271` with the key of run 8713 (`runs.tsv` in
     `/home/ubuntu/eos/p6-work/x`).
6. Run the capture for every case and point; write the fixture (3.4). Run it
   twice: no change.

**Checks:** both runs identical; counts per case: points captured, rows,
fixture bytes; the pc every point's print reports equals the point's address;
the byte compare of step 1 (points compared, bytes, differences: 0), repeated
for 3 points of each other case.
If any step point is missing in a case (the step was skipped), report which.
**Commit:** `$KB/analysis/settle_capture.py`, `$KB/analysis/settle-scenarios.tsv`,
`$PORT/checks/vectors/settlement-replay.tsv`; `eos: capture of the
original quarter end for replay (P12 T5)`.

### T6 (sonnet): `Station` as one struct of named fields

**Reads:** sections 0.1, 3.8; `$KB/notes/settlement-detail.md` sections 2 (D1)
and 3.1; `$PORT/model/RecordTypes.hpp`; `$PORT/state/State.{hpp,cpp}`,
`$PORT/state/serialization.cpp`; `$PORT/game/GameConstants.hpp`; the files
`grep -rln 'metadata' $PORT --include=*.cpp --include=*.hpp | grep -v
external` lists (`Setup.cpp`, `Turn.cpp`, `queries/{News,Advanced,Stations}.cpp`,
`checks/{q_advanced,eos_model_check,q_shift_station,q_stations}.cpp`).

1. Before changing anything, write `checks/vectors/station-fields.tsv` from
   the current code: a fixed-seed scripted game that builds stations of
   several classes for two players and uses `ChooseClass`, `Deliver`,
   `MoveStation` and `LaunchCargoliner` so that fuel, counters, arrival and
   location are not all zero, then one row per station with id, name, class,
   complete, start quarter, owner, arrival, planet, location, fuel, ore,
   counters and grid. The script runs no quarter end: the settlement's
   station rules change in wave 5, and this check must not depend on them.
   Add `q_station_fields.cpp`, which replays the same script and compares
   every row.
2. Change `model::Station` per 3.8: one struct, named typed members, no
   `metadata`, no `k*Offset` constants. Accessors whose only job was to read
   an offset become plain member access; callers change with them.
3. Update the users of `metadata` (`PlayMetadata` is not a station field;
   leave it) and the save code. Do not bump the save version or keep an old
   load path (section 0). Regenerate any fixture that holds a save, with one
   line of reason each.
4. If T2 reports a paging quirk or a header-only station, follow 3.8; if
   3.8 does not settle the case, stop and report.

**Checks:** `run-checks.sh cmake-build-debug model rules flow
playable-rules queries ui`; `q_station_fields` matches every row; `git grep
-n -E 'metadata\[|kStation[A-Za-z]*Offset|Station::k[A-Za-z]*(Offset|Base)' --
$PORT ':!$PORT/external'` gives no line except `PlayMetadata` uses (list
any other line in the report). **Commit:** the files changed and the vector; `eos port:
Station as one struct of named fields (P12 T6)`.

### T7 (sonnet): capture scenarios for stations, Mission points, deliveries and the computer

**Reads:** sections 3.2, 3.3, 3.4; `$KB/analysis/settle_capture.py`
(`--help` and its header comment); `$KB/analysis/settle-scenarios.tsv`;
`$KB/notes/mission-points.md` sections 3, 5; `$KB/notes/settlement-detail.md`
section 3; `$KB/notes/opponents.md` sections 2, 3;
`$KB/port-data/computer-plans.tsv` (the 69-module plan); `$KB/notes/turn.md` section 3;
`$KB/notes/storage.md` op `3F`; `--help` of `tools/re/statefile.py`.

Station bodies are poked through the resident block: at a root, poke `$3C`
= 0 and `$8600-$8FFF` with rows 0-7 (player 0's stations); every block was
written to the disk at New Game, so nothing is lost. Headers are at
`$7C00+20n`. Only block 0 (player 0's stations 0-7) can be poked this way.
For a station of another player poke the header only. If
`settlement-detail.md` says the step under test reads that station's body,
give the station to player 0 instead; if a case truly needs bodies of two
players, stop and report.

1. Append these cases (missions from `mission-points.md` section 5):
   * `bonus-m00`: stations of class `$20` + each bit 0-4 for players 0 and
     1, one at a planet >= 4 (steps 2, 4 quotas).
   * `colony-<m>`: in the Space Colony mission, player 0 with completed Ore
     Mine, Catcher, Mat Plant, Fab Plant and an unfinished Space Colony at
     the planets the rule needs; a Cargoliner next to a Fuel Depot and one
     in Low Earth (step 3).
   * `points-<m>`: a completed station matching a paying entry, a station
     matching an already claimed entry, a probe whose countdown is 1 (step 4,
     news types 3 and 4).
   * `delivery-m00`: two kind-5 records due at the next quarter with cargo for
     players 0 and 2, one not due; ready stock left over (steps 14-15).
   * `computer-q1-m00` and `computer-q6-m00`: player 1 a computer (type 3)
     with cash 200.0, `$0004` = 1 and 6 (op 5E with and without research
     switching).
   * Two cases for the original's storage quirks that the port deliberately
     fixes (D6), so that the replay shows the difference and nothing else.
     Player 0 is the computer here (type 3), because only its bodies can be
     poked; keep the grid, `module_count`, `research_count` and class of the
     poked station consistent. If the station buffers `$F460`/`$F280` hold the
     poked station's old record, poke them too (as T5 step 3 does for players).
     `computer-q65-m00`: `$0004` = 65, cash 0 (nothing can be bought), slot 0
     a finished station (step byte `$FF`) with at least 12 modules of 9-26,
     half in research and half in commerce.
     `computer-plan7-m00`: quarter 1 or later with cash for five more modules,
     slot 0 a station of the 69-module plan with its first 64 modules built
     (step byte `$80`; the modules from `$KB/port-data/computer-plans.tsv`),
     slots 1-31 step byte `$FF` so no new station starts.
2. Run the capture (all cases), twice. For the two quirk cases report whether
   the original behaved as `opponents.md` section 3 says: at quarter 65 the odds
   byte is `$C8`; the station keeps 64 modules.

**Checks:** as T5; every case reaches `end`; `computer-*` cases differ
between `nq` and `op30`. **Commit:** `settle-scenarios.tsv`,
`settlement-replay.tsv`; `eos: replay scenarios for stations, points,
deliveries and computer players (P12 T7)`.

### T20 (sonnet): Search Life re-rolls its planet entries at mission load

Added after the review (user decision Q2, 2026-12-21).

**Reads:** section 3.1; `$KB/notes/mission-points.md` sections 1, 4, 5;
`$KB/notes/setup.md` the two `ram:EE06` rows and line 174 (the order of the
mission load); `$KB/notes/rng.md` sections 1, 2, 4; `$KB/analysis/rng.py`
(`--help` and `step`); `$KB/explore-roots.tsv` rows m00-m06; `--help` of
`tools/re/view.py` and `tools/re/statefile.py`; `$PORT/game/Setup.cpp` (the New
Game path); `$PORT/model/{Random,RecordTypes}.hpp`; `$PORT/state/State.{hpp,cpp}`;
`$PORT/checks/q_setup.cpp` as a model for a check.

When bit 3 of `$401A` is set (only the Search Life mission) the mission load
runs `$EE06`, which re-rolls type and points of the planet entries whose type
is `$0F-$2C`. The port does not do it.

1. Read `$EE06-$EEA0` completely (`view.py dis --image
   /home/ubuntu/eos/p6-work/work/I0b784e8d ...`; say how the variants
   `b518d349` and `34386ea9` differ, if they do) with the subroutines and the
   table at `$E040` it uses. Settle: planet and entry loop order; the test on
   the type; bound and use of each `rand`; the new type; the exact points
   arithmetic (width, order, truncation); any other byte written; the number
   of draws; which draws of the mission load come before and after it.
2. Prove it on a run: take the root of `explore-roots.tsv` whose `$401A` has
   bit 3 set. Search the generator position from which your rule, applied to
   the disk's entries, gives exactly the root state's entries (all planets),
   and check that the load's remaining draws lead to the root's `$A9B9-$A9BD`.
   Report the position, entries compared and entries that differ from the
   disk. If no position matches, stop and report the nearest.
3. KB: add `## 6. Search Life re-roll` to `mission-points.md` (numbered steps
   with addresses, the draw order, evidence, confidence) and make its section 4
   bullet point there; correct the confidence and text of the two `setup.md`
   rows.
4. Port it as a rule in the New Game path, at the place in the draw order
   step 1 found, only for a mission with that flag; named fields only
   (principle: no offsets into opaque arrays; split a pad if needed).
5. `checks/q_search_life.cpp`: from the generator position of step 2 the port's
   rule gives the root's entries (expected values in the check, with their
   evidence) and the same generator state after it; a mission without the flag
   keeps the disk's entries and draws nothing for this rule.
6. Add a row at the end of `port-gaps.md` (3.1): route "Search Life mission load
   (planet entry re-roll)", routine `$EE06`.

**Checks:** `run-checks.sh cmake-build-debug rules flow playable-rules queries
data`. If an expected value of an existing check changes only because a Search
Life New Game now draws more, you may update it with one line of reason;
anything else that fails is a stop.
**Commit:** the port files changed, `checks/q_search_life.cpp`,
`mission-points.md`, `setup.md`, `port-gaps.md`; `eos port: Search Life
re-rolls its planet entries at mission load (P12 T20)`.

### T8 (sonnet): port seed against the root states' generator

(Changed after the review: user decision D9, 2026-12-21. A first run did steps
1-2 as far as a check could go without a seed in `SetupGame`; its numbers and
its untracked check are in the facts.)

**Reads:** section 3.1; `$KB/notes/rng.md` sections 1, 2, 4;
`$PORT/game/Setup.cpp`, `$PORT/game/Game.hpp` (`NewGame`, `SetupGame`, `Game`);
`$PORT/model/Random.hpp`; `$PORT/state/State.hpp` (`PlayMetadata`);
`$PORT/game/Controller.cpp`; `$PORT/app/GameSession.cpp`; `$PORT/frontend/UiState.hpp`,
`$PORT/frontend/screens/{NewGameSetup,Title}.cpp` (find the screen whose button opens the
New Game form); `$PORT/checks/{ui_setup,q_session,q_setup}.cpp`;
`$KB/explore-roots.tsv` rows m00-m06; the first run's files in `$WORK/t8/`.

1. `SetupGame` gets a field `seed` (16-bit, 0-65535, default 0). `Game::setupGame`
   passes it on as `NewGame::rng_seed` instead of the member `rng_seed_`.
   Saves and Restart must keep it: `state.play.seed` already holds it; prove it in a
   check.
2. The New Game form shows the seed as an editable whole number (0-65535; other
   input is refused or clamped) in the existing style, one line, small, with a
   short label ("Seed") in the left pane. Each time the player opens the form the
   seed is a new random one. `newSetupForm()` stays deterministic (seed 0): the
   random value is set where the form is opened, with `std::random_device` or
   what the port already uses, in one function; `game/` and `state/` draw
   nothing from the host. Two games started one after the other from the
   Title get separate seeds; Back and a new opening draws again.
3. Checks that open the form through the UI and then depend on dice set
   `ui.setup.seed` themselves (0 where they had 0 until now). No expected value
   changes.
4. Finish `checks/q_seed_roots.cpp`: for each root m00-m06 a game started by
   `setupGame` with the mission's own rule flags (`missionRuleDefaults`) and the seed
   from the facts gives the generator state that the original has before
   its last 2-3 key polls, for all 7 missions; from that state, the
   remaining 2-3 generator steps give the root's 5 bytes (m05 was saved inside the
   generator; keep the comment on it). Print one line per root. Write the 7
   rows with fixed seeds, not a search.
5. Add to a `q_` or `ui_` check that fits: the seed of the form reaches
   `game.rngSeed()`; two seeds give two generator states and the same seed the
   same whole state; save and load, and Restart, keep the seed and the state;
   the form's seed edit is limited to 0-65535.
6. Add the measured counts to `rng.md` as a new section 5 (root, count, port
   seed, position before the last key polls), moving "How to see it again" to
   section 6 (fix references to the old number: `grep -rn 'rng.md' decoded/eos`).
   Update the `port-gaps.md` row "port seed" (`observed` for the draws; say
   what a port seed stands for and that the app now picks a random one).
7. Operand audit: in the `port-gaps.md` rows "operand input screens" and
   "route-count comparison" change "36 fields, table in the commit message of
   P12 T9" to "37 fields, table in the commit message of P12 T9 plus
   `SetupGame.seed` (P12 T8)". Name the widget's file:line in your commit message.

**Checks:** build all `eos-*` targets; `run-checks.sh cmake-build-debug` (all
names); `git diff --check`. **Commit:** `checks/q_seed_roots.cpp`, the changed
files of `$PORT/{game,app,frontend,checks}`, `$KB/notes/rng.md` (and notes with
a changed reference), `port-gaps.md`; `eos port: seed on the New Game form,
checked against the root states' generator (P12 T8)`.

### T22 (sonnet): technology growth spread, original and own, as a test option

(Added after the review: user decision D10, 2026-12-21. Runs alone, after T8.)

**Reads:** section 3.1; `$KB/notes/turn.md` section 1 and 4.3 step 5;
`$KB/notes/setup.md` R1 step 6; `$KB/notes/news.md` section 2.3; `$KB/notes/rng.md`
sections 1, 2 (what `rand(n)` does, also for n = 0); `$PORT/game/settlement/{Settlement.hpp,
Settlement.cpp,Technologies.cpp}`; `$PORT/game/{Setup.cpp,Game.hpp,SettlementMapping.hpp,
SettlementMapping.cpp}`; `$PORT/state/{State.hpp,serialization.cpp}`;
`$PORT/frontend/UiState.hpp`, `$PORT/frontend/screens/NewGameSetup.cpp`;
`$PORT/checks/{q_news,q_setup,q_seed_roots,ui_setup,eos_model_check}.cpp`; `--help` of
`tools/re/view.py`; image `I00847f99` and the op 55 code `$D6E5-$D757` bank 2;
`$WORK/t8/b0.txt` to `b6.txt` (draw bounds of the original's New Game).

Op 55 draws a new growth factor f = 9970 + `$6F` +/- v with v = rand(X) + spread/3.
The original takes X from the technology record loaded before the redrawn one is loaded;
the port takes X from the redrawn technology itself. The user wants both,
to compare them (A/B): the original's rule is the default, the other is a test option.

1. Read the code. Confirm or correct, with `view.py dis` output: where
   `$F42E` is read for X, where op `11 03` loads the technology, where spread/3 and the
   trend `q` read their spread; which record is in the buffer at New Game
   (order of the technologies; X of the first one) and at each of the four events of a
   quarter end, also after an earlier event in the same quarter; what
   `rand(0)` does. Compare with the bounds in `b0..b6.txt`. A result that
   contradicts "X = 20, technology 0, in every quarter-end event" or "X at New Game
   differs only for t15, t11, t5 and t0 (0, 50, 250, 50)" is not a stop: use what the
   code and the runs show and report it. Explain the observed pair of `turn.md` section 1
   (2624 -> 3440, 1418 -> 1007) under the original's rule, or say it does not fit
   and stop.
2. Judge whether this is a mistake in the original: does the order of the code
   (for example, a load placed after the read that needs its value), its other
   uses of the same buffer, or the effect support it? Is another reading
   possible (X on purpose from the record in the buffer)? Write facts, reading and
   confidence apart, with the evidence, and do not claim more than the code
   shows. It goes into `turn.md` 4.3 step 5 (short, with the formula), one
   line each in `setup.md` R1 step 6 and `news.md` 2.3 that points there.
3. Port the original's rule as the default. `drawGrowth` takes both spreads;
   the state step 5 needs for X is a named value, not a copy of the
   original's buffer (which technology was loaded last is the rule; write it as such).
   New Game (`drawGrowthFactors` in `Setup.cpp`) uses the same function.
4. The option: `SetupGame` field `ownTechnologySpread` (false by default), stored in
   `PlayMetadata` next to the rule flags, saved, kept by Restart, passed to the
   settlement state, used at every op 55 draw (New Game and step 5). `NewGame`
   (the old entry point) gets the default. No save version bump.
   Both modes make the same number of generator steps in New Game and in step 5.
5. The form: one tick box as the others (`tickBox`), under a small heading or line
   that says it is for testing, unchecked by default, with a label such as "Technology
   growth uses each technology's own spread" (unchecked = as in the original).
   Choosing a mission does not change it.
6. New check `checks/q_technology_spread.cpp`: (a) default: at New Game of all 7 missions
   each technology's factor lies in the bounds of the original's rule, and
   equals the original's drawn bounds `b0..b6` as embedded constants; at a quarter
   end's events, with a scripted random source, the bound asked for is that of step
   1; (b) checked: the bound is the technology's own spread, at New Game and in step 5;
   (c) same seed, both modes: the same generator state after New Game and after
   one step 5, and at least one factor differs; (d) save, load and Restart keep the
   option. In `ui_setup.cpp`: the box is unchecked in a new form, a click sets
   `SetupGame::ownTechnologySpread`, choosing a mission keeps it.
7. Expected values that follow from a technology's growth factor or value may
   change because the default rule changed; one line of reason for each, or
   one for a group with the same cause. No other expected value changes;
   `q_seed_roots` passes unchanged.
8. `port-gaps.md`: row "settlement step 5 technologies and op 55": rewrite the
   part on the spread (stays `inferred`; T17 replays it) and name the option as a
   test option by user decision, not a gap. Rows "operand input screens" and
   "route-count comparison": 38 fields, adding `SetupGame.ownTechnologySpread`
   (P12 T22). Name the widget's file:line in your commit message.

**Checks:** build all `eos-*` targets; `run-checks.sh cmake-build-debug` (all names);
`git diff --check`. Report also: the finding of step 2 with its evidence and
confidence; v's range and the possible trends for a spread-250 and a spread-50 technology in
both modes. **Commit:** the changed files of `$PORT/{game,state,frontend,checks}`,
`$KB/notes/{turn,setup,news,port-gaps}.md`; `eos port: technology growth spread as
in the original, own spread as a test option (P12 T22)`.

### T9 (sonnet): remove the unused setup commands; every operand has a widget

(Changed after the review: user decision Q1 a, 2026-12-21.)

**Reads:** section 3.1; `$PORT/game/Game.hpp`, `$PORT/game/Controller.hpp`,
`$PORT/game/Controller.cpp`, `$PORT/game/Setup.cpp`; `$PORT/frontend/Intents.hpp`;
`/home/ubuntu/eos/p12-work/t9/operand-audit.md` (the audit of the first run: 40
fields, rows 1-4 have no widget); `grep` output over the rest of `$PORT`.

The first run found that nothing sends the commands `ChooseTitle`,
`ChooseMission`, `ChooseColor` and `ConfigurePlayer` (the original's stepped
setup): the New Game form sets the same values in one `SetupGame`. The user
decided to remove them.

1. Confirm it again before deleting: `grep -rnE
   'ChooseTitle|ChooseMission|ChooseColor|ConfigurePlayer|chooseTitle|chooseMission|chooseColor|configurePlayer|TitleChoice'
   decoded/eos tests tools lib include` (skip `docs/`). Expected: hits only in
   the four `$PORT/game` files above. Also look for a use that names no
   command: an index into the `Command` variant (`.index()`,
   `variant_alternative`, a number stored in a save, a replay or a check's
   data), and flow files under `$PORT/checks/flows`. If a screen, a check, a
   test, or save or replay code uses one of them, stop and report; delete
   nothing.
2. Remove the four structs, their `Game` methods, their entries in the
   `Command` variant and their branches in `Controller.cpp`. Then remove what
   only they used, each after a grep that shows no other use: candidates are
   `TitleChoice`, `Game::completeSetup`, `configured_`, and the phases
   `kMissionChoice` and `kPlayerSetup`. If `Phase` values are stored in a save or
   compared as numbers anywhere, stop and report. Keep `startNewGame` and
   `setupGame` with the same behaviour for every state that can still occur.
3. Check the audit against the code after the removal: list every field of
   every command struct and of `LegalAction` that is not `player`, and for each
   the widget (file:line) that sets it. Expected: 36 fields, all with a widget.
   A field without a widget, or another count, is a stop.
4. Replace the `port-gaps.md` rows "operand input screens" and "route-count
   comparison" by `out of scope` rows: "Out of scope: the original's stepped
   input and menu tree are replaced by the ImGui screens (P11); every operand
   has a widget: 36 fields, table in the commit message of P12 T9".

**Checks:** build all `eos-*` targets; `run-checks.sh cmake-build-debug` (all
names); the grep of step 1 gives no hit under `$PORT`; `git diff --check`. No
file under `$PORT/checks` changes. **Commit:** the changed files of
`$PORT/game`, `port-gaps.md`; `eos port: remove the unused stepped setup
commands; operand audit (P12 T9)`, with the table of the 36 fields in the
message body.

### Dropped: T10

D2 (user decision, 2026-12-21): the port keeps its EOS News modal with Exit
News after Next Quarter, as a deliberate difference. The original leaves the
news in the left panel with no Exit News (news.md 4.1-4.2); the port's modal
is kept because the player can reopen it from the top bar's News and go back
over the items. No code changes; T18 step 1b updates the row.

### T11 (sonnet): settlement plumbing

**Reads:** sections 0.1, 3.7; `$KB/notes/mission-points.md` section 3;
`$KB/notes/settlement-detail.md` sections 3.1-3.5; `$KB/structs.tsv` rows
`player`; `$PORT/game/settlement/Settlement.{hpp,cpp}`;
`$PORT/game/Turn.cpp` (`runSettlement`, `advanceCargoliners`);
`$PORT/game/Game.hpp`; `$PORT/model/RecordTypes.hpp`; `$PORT/CMakeLists.txt`;
`$PORT/checks/eos_rules_check.cpp`.

No rule changes in this task: every check gives the same values before and
after.

1. Split the steps into the files of 3.7; add the glob; add public
   `SettlementService::runStep(SettlementStep, SettlementState &,
   RandomSource &)`; `settleQuarter` calls it in order.
2. Add the `SettlementState` fields of 3.7 and the `Player` accessors they
   need (`module_count_prev`, ready stock exists).
3. Write `game/SettlementMapping.{hpp,cpp}`; move the GameState <->
   SettlementState code and op 30's topic news out of `runSettlement`. Move,
   unchanged, the code that belongs to a step by `settlement-detail.md` D7:
   the probe countdown, `advanceCargoliners`, the vehicle delivery and the
   permit count go into the step file that the note names (the port's
   placeholder behaviour stays). If a move changes any check value, stop
   and report.

**Checks:** `run-checks.sh cmake-build-debug rules flow playable-rules
queries ui vector model`, all unchanged. **Commit:** the settlement files,
`SettlementMapping.*`, `Turn.cpp`, `Game.hpp`, `RecordTypes.hpp`,
`CMakeLists.txt`; `eos port: settlement steps in their own files, full
settlement state (P12 T11)`.

### T12 (sonnet): `eos-settle-replay`

**Reads:** sections 0.1, 3.3, 3.4, 3.5, 3.6, 3.7; `$PORT/checks/vectors/settlement-replay.tsv`
(head and the point names only); `$KB/port-data/embed_data.py` (the
state-block layout it parses); `$PORT/data/generated/records.hpp` (struct
definitions only); `$PORT/state/State.{hpp,cpp}`; `$PORT/game/SettlementMapping.hpp`;
`$PORT/game/settlement/Settlement.hpp`; `$PORT/model/{RecordTypes,Random}.hpp`;
`$PORT/checks/{CMakeLists.txt,run-checks.sh}`; `$KB/notes/turn.md` section 3;
`$KB/notes/news.md` section 2.1; `$KB/notes/rng.md` section 2.

1. `checks/replay/OriginalState.{hpp,cpp}`: RAM ranges -> `state::GameState`
   (state block parsed as `embed_data.py` does; each `Station` built field
   by field from its header at `$7C00+20n` and its body, resident at
   `$8600+320(n&7)` or from the capture's `row:<n>`; kind-2, kind-5 records;
   news queue `$4050`; `$0004`, `$0016`, `$0019`, `$001A`, `$006F`,
   `$920C-$920F`, the generator `$A9B9-$A9BD`) and back, with the
   modelled-address table. The import is a field mapping, not a memory copy:
   the port's records need not follow the original's layout (principle
   0.1). Each table entry names the port field and the original record and
   offset (`station[n].fuel = body +$0E`), and replay reports use both. Add an overload
   `game_state_from_record(const data::GameState &)` in `State.cpp` if it
   saves code.
2. `checks/settle_replay.cpp` per 3.6; target `eos-settle-replay`;
   run-checks name `replay` (add it to `all_names`).
3. Run it. Every `op30 -> s1` pair must match (an importer error otherwise:
   fix it). Write each other difference into `settlement-known.tsv` with
   `owner` the task of its step: steps 3, 14, 15 T14; 4 T15; 6, 12 T13;
   2, 5, 7-11, 13 T17. Count rows per owner.
4. (D8) At point `end` of the cases `computer-plan7-m00` and `computer-q1-m00`, and only
   there, do not compare station bodies (`$8600-$8FFF`, `$F280`): the emulator
   lost the game's disk writes, so those bytes come from the pristine
   disk. Put the two cases and the reason in one named list in the code and
   print a line for each skip; station headers and all else are compared.
   The importer sets the test option `ownTechnologySpread` to false (T22): the original's
   rule is the one replayed.

**Checks:** `run-checks.sh cmake-build-debug replay rules`; the counts.
Stop and report if more than 20 % of the modelled addresses of an
implemented step differ in a case (the importer or the capture is probably
wrong). **Commit:** the check files, `settlement-known.tsv`,
`run-checks.sh`, `checks/CMakeLists.txt`, `State.*` if changed; `eos port:
replay the original quarter end step by step (P12 T12)`.

### T13 (sonnet): steps 6 and 12 with op 59

**Reads:** sections 3.1, 3.5, 3.6; `$KB/notes/settlement-detail.md`
sections 3.3, 3.4; `$KB/notes/turn.md` 4.3 steps 6 and 12; `$KB/notes/news.md`
2.3 row 6; `$PORT/game/settlement/{Settlement.hpp,ChargeRanking.cpp,Upkeep.cpp}`;
`settlement-known.tsv` rows with owner T13; `$PORT/checks/eos_rules_check.cpp`
(settlement part).

1. Port step 6 and step 12 (upkeep, op 59 refund, `module_count_prev`, the
   existing negative-cash tail) as the note says. Set both to
   `kImplemented` in `statusOf`.
2. Run `eos-settle-replay`; fix until no T13 row is needed, or keep a row
   as `kept` with its reason.
3. Update the `port-gaps.md` rows "settlement step 6" and "settlement step
   12": `observed` if every case matches. Also "settlement step 8": drop
   "upkeep is still blocked".

**Checks:** `run-checks.sh cmake-build-debug replay rules flow
playable-rules`. Expected values of `eos_rules_check` may change where the
upkeep now charges op costs; one line each. **Commit:** the two step files,
`Settlement.hpp`, `settlement-known.tsv`, `port-gaps.md`, the rules check
if changed; `eos port: settlement steps 6 and 12 (P12 T13)`.

### T14 (sonnet): steps 3 and 14-15

**Reads:** sections 3.1, 3.5, 3.6, 3.8; `$KB/notes/settlement-detail.md`
sections 3.1, 3.2, 3.5; `$KB/notes/stations-advanced.md` rules R7-R9;
`$PORT/game/settlement/{Settlement.hpp,ColonySupply.cpp,Deliveries.cpp}`;
`settlement-known.tsv` rows with owner T14; `$PORT/checks/eos_rules_check.cpp`;
`$PORT/checks/vectors/flight-launch.tsv` (T19); `$PORT/game/queries/Advanced.cpp`
and the `Game` members `launchQuarters`, `checkLaunchCargoliner` and the
Cargoliner launch command in `$PORT/game/{Game.hpp,Turn.cpp}`;
`$PORT/model/RecordTypes.hpp` (`Station`, `Player`).

1. Port step 3 (supply chain, counters, refuel, Space Colony completion) and
   steps 14-15 (quarter, kind-5 deliveries as the note says, including what
   is cleared, then the topic draws) in their files. Set both to
   `kImplemented`. The in-flight countdown, arrival and Cargoliner refuel
   belong to step 3 (`stations-advanced.md` S8, S9). T11 already moved
   the port's `advanceCargoliners` code into the step file unchanged; here
   make it follow the original's rule and order inside step 3.
2. Replay and fix as T13 step 2; T19's `flight-*` cases are among them.
3. Add `checks/q_flight_launch.cpp` (in the `queries` name): for every row
   of `flight-launch.tsv`, set up the same station, place and fuel in the
   port, and check the launch's quarters, fuel after and trapped result
   against the row. Fix the port where it differs; a difference you keep
   needs a reason in the row.
4. Update the rows "settlement step 3", "settlement steps 14-15" and
   "Cargoliner and Explorer flight".

**Checks:** `run-checks.sh cmake-build-debug replay rules flow
playable-rules queries`. Expected values of `eos_rules_check` and of
`q_*` checks may change where step 3 or the deliveries now follow the
original; one line each. **Commit:** the step files, `Settlement.hpp`,
`q_flight_launch.cpp`, launch code if fixed, `settlement-known.tsv`,
`port-gaps.md`, the checks whose values changed; `eos port:
settlement steps 3, 14 and 15; observed flight values (P12 T14)`.

### T15 (sonnet): step 4 Mission points and news types 3 and 4

**Reads:** sections 3.1, 3.5, 3.6; `$KB/notes/mission-points.md` sections
3, 5, 6 (Search Life's entries are re-rolled at mission load, T20);
`$KB/notes/news.md` sections 2.2, 2.3 rows 1-2, 3.3.1;
`$PORT/game/settlement/{Settlement.hpp,MissionPoints.cpp}`;
`$PORT/game/events/Events.hpp` (`queue_mission_points_news`);
`$PORT/game/queries/News.cpp` (type 3 station name);
`$PORT/model/RecordTypes.hpp` (`Station`, `Planet`, `Player`);
`settlement-known.tsv` rows with owner T15.

1. Port step 4 from `mission-points.md` section 3, reading the entries from
   `planet_sites`, calling `queue_mission_points_news`. Set it to
   `kImplemented`.
2. A type-3 item names the station whose id is the kind-7 index `d`
   (`mission-points.md` M5); fix `News.cpp` if it does otherwise.
3. Add `checks/q_mission_points.cpp`: for each mission of
   `mission-points.md` section 5 with a station entry, a state with a
   matching station pays the points once (a second quarter pays nothing).
4. Replay and fix as T13 step 2. Update the rows "settlement step 4" and
   "news queue" (types 3 and 4 now queued).

**Checks:** `run-checks.sh cmake-build-debug replay rules queries`.
**Commit:** the step file, `Settlement.hpp`, `News.cpp` if changed, the new
check, `settlement-known.tsv`, `port-gaps.md`; `eos port: Mission points at
the quarter end (P12 T15)`.

### T16 (sonnet): the computer player (op 5E)

**Reads:** sections 3.1, 3.5, 3.6; `$KB/notes/opponents.md` sections 2, 3;
`$KB/port-data/computer-plans.tsv`; `$KB/port-data/embed_data.py`,
`$KB/port-data/check-embed.sh`; `$PORT/game/opponents/Opponents.{hpp,cpp}`;
`$PORT/game/Turn.cpp` (`nextQuarter` and the opponent code near
`OpponentPolicy`); `$PORT/game/construction/Construction.hpp`;
`$PORT/model/RecordTypes.hpp` (`Station`, `Player`);
`$PORT/checks/settle_replay.cpp`; `settlement-known.tsv`.

1. Embed the two plan tables: `embed_data.py` reads them from the disk at
   the `disk` coordinates of `computer-plans.tsv` and checks every row
   (`data/generated/computer_plans.hpp`). Run `check-embed.sh`.
2. Replace `OpponentPolicy` with `playComputerTurn(GameState &, player,
   RandomSource &)` per `opponents.md` section 3 (steps 1-6, draws in the
   order of C8); `Turn.cpp` calls it for players 0-3 before the settlement.
   Remove `OpponentPolicy::kStatus`.
2a. Two deliberate differences from the original and one kept behaviour (user
   decision Q3, 2026-12-21; D6):
   * Finish long stations: a station is finished only when its step is the end
     mark (`$FF` in the original's byte), not when bit 7 is set, so a
     69-module station gets modules 64-68 in later quarters when they
     could not be paid earlier.
   * Odds after the table: the table has one entry per quarter 0-64; from
     quarter 65 on use the entry of quarter 64 (70). Never read past the table.
   * Kept: a computer station's grid holds each module at its anchor cell only,
     as in the original. Do not fill footprints. If a port query or screen
     reads such a grid wrongly, stop and report.
   Write both differences as comments at the rule, with the original's
   behaviour and `opponents.md` section 3 as evidence, and add to
   `opponents.md` section 3, at each quirk, one line saying that the port
   deliberately differs.
2b. `checks/q_computer_player.cpp`: (i) a 69-module station with 64 modules
   built and money is complete after the next turn, and is then marked
   finished and never extended; (ii) the same over several quarters with money
   for one module each; (iii) at quarters 64, 65 and 255 the odds are 70;
   (iv) the grid holds anchors only.
3. In `settle_replay.cpp`, run `playComputerTurn` for `nq -> op30`
   (no longer `skip`). Replay; fix or keep rows with owner T16. The two
   differences of 2a may show only in the cases `computer-plan7-m00` and
   `computer-q65-m00`, pair `nq -> op30`. There, list each differing byte as its own
   `settlement-known.tsv` row (exact port and original values, owner `kept`,
   reason starting `deliberate (D6): long station finished` or `deliberate (D6):
   odds held after quarter 64`), and check that each row follows from the
   quirk; a byte that does not is a bug to fix. No skip of a case, pair or
   address range. Every other case must match with no such row.
4. Update the row "computer player (op 5E)"; the screens stay out of scope
   (section 6). Its gap names the two
   deliberate differences of 2a (user decision, 2026-12-21) and the two replay
   cases that show them.

**Checks:** `run-checks.sh cmake-build-debug replay rules flow
playable-rules data queries`; `check-embed.sh` unchanged on a second run; counts of
`kept` rows per case and reason.
**Commit:** opponents files, `q_computer_player.cpp`, `opponents.md`, `Turn.cpp`, `embed_data.py`, the generated
header, `settle_replay.cpp`, `settlement-known.tsv`, `port-gaps.md`;
`eos port: computer player turn (op 5E) (P12 T16)`.

### T17 (sonnet): replay the inferred steps

**Reads:** sections 3.1, 3.5, 3.6; `$KB/notes/turn.md` section 4.3 steps 2,
5, 7-11, 13; `$KB/notes/news.md` section 2.3; the step files
`StationBonuses.cpp`, `Technologies.cpp`, `UsePercent.cpp`, `Income.cpp`,
`ResearchRolls.cpp`, `TechnologyLevels.cpp`, `Sponsors.cpp`,
`PriceRises.cpp`; `settlement-known.tsv` rows with owner T17; `--help` of
`tools/re/view.py` and the d3 `$10` overlay `I00847f99`.

1. For each row with owner T17: read the step's code at the address of the
   difference, fix the port (the "port choices" of the row in `port-gaps.md`
   are the first suspects), or keep the row with a reason and the
   `view.py dis` command.
2. Update the rows "settlement steps 2, 9 and 10", "settlement step 5",
   "settlement step 7", "settlement step 8", "settlement step 11",
   "settlement step 13" and "original operation replay": `observed` where
   every case matches, with the replay as evidence; else `inferred` and the
   kept difference. The rows of `settlement-known.tsv` whose reason starts with
   `deliberate (D6)` are decided differences of the computer player: leave
   them and the port code behind them alone, and name them (long station
   finished; odds held after quarter 64) in the row "original operation
   replay" as deliberate, not as mismatches.
3. Step 5 (D10): the default rule (`ownTechnologySpread` false) is the
   original's, so step 5 has no `kept` row: every case must match exactly, or
   stop and report. The option itself is a test option: name it in the row,
   not as a difference.

**Checks:** `run-checks.sh cmake-build-debug replay rules flow
playable-rules`; counts: rows fixed / kept. Stop and report if a fix needs
code outside these step files. **Commit:** the step files changed,
`settlement-known.tsv`, `port-gaps.md`, the rules check if values changed;
`eos port: inferred settlement steps checked against the original (P12 T17)`.

### T23 (sonnet): shuttle flights are created on the first look (op 67)

Added after the review (user decision Q6 a, 2026-12-22; D14).

**Reads:** sections 3.1, 3.3, 3.4; `$KB/notes/activities.md` rules R7, R9 and
the bullets on them near its end; `$KB/notes/settlement-detail.md` section
3.5; `$KB/analysis/launch_capture.py` (the model for the capture script) and
`settle_capture.py` (`--help`, header comment); `docs/probes.md` sections
"Statements" and "Limits"; `docs/a2mcp.md`; `--help` of `$A2`,
`tools/re/statefile.py`, `view.py`; `$PORT/game/Setup.cpp`
(`initializeFlights`, `startWithFlags`); `$PORT/game/{Game.hpp,
Controller.hpp,Controller.cpp}` and `Game::advertise` in `Turn.cpp` (the
model for a command); `$PORT/model/{PlayerType.hpp,RecordTypes.hpp}`
(`VehicleDefinition`, `VehicleState`); `$PORT/game/settlement/{Accounts.cpp,
Deliveries.cpp}`; `$PORT/game/queries/Shuttles.{hpp,cpp}`;
`$PORT/frontend/{Intents.hpp,UiState.hpp}`,
`$PORT/frontend/screens/{Shuttles.cpp,TopBar.cpp}`;
`$PORT/checks/replay/OriginalState.{hpp,cpp}`; `$PORT/checks/{q_advertise,
q_flight_launch,ui_probes}.cpp`.

The port makes 8 fixed flights at New Game and never another one. In the
original, op 65 with argument 0 (`$E4C7`) tests the current player's type byte
`$F026`: below 2, it stores 2 and runs op 67 (`$E895`) three times, for the
quarters q+1, q+2 and q+3; op 60 sets 2 back to 1 at every quarter end
(`$E169-$E174`; the port's `Accounts.cpp` already does). So each human
player's first look in a quarter adds flights. This was read from the
code only: capture first, port second. **If the capture disagrees with R7 or
R9, the capture wins: correct the note and say so in the report.**

1. Read op 67 to its end (`view.py dis --image
   /home/ubuntu/eos/p6-work/work/I321771a4 --from E895 --to EA30`; op 65 from
   `E4C7`). `BRK nn` with its operands is an inline op, the disassembler shows them as
   instructions. Settle, for the note: which records the first scan counts
   (R9 says "purged", which is wrong: they are counted), where new records are
   inserted (after flights of the same quarter?), what happens when fewer than
   `b` records of the 128 are free, the order and bound of every random draw
   (type, retry, owner, outside user), the quarter-1 special cases, and how the
   type's counter `$F44F` advances.
2. Capture: `$KB/analysis/schedule_capture.py`, beside `launch_capture.py`,
   reusing its helpers. Find the key route from a root to the
   Shuttles screen with `$A2MCP`, write it in the header comment, replay it with
   `$A2`. A probe prints the ranges of 3.3 when op 65 is entered (`$E4C7`,
   argument 0) and when its three op 67 have returned (`$E51C`; also
   reached when they are skipped). Write `$PORT/checks/vectors/shuttle-schedule.tsv`
   in the format of 3.4, points `before` (coded like `nq`) and `after` (only the
   changed bytes). Cases, at least:
   (i) `q1`: first quarter, first look; (ii) `q1-again`: the same player opens
   the screen a second time in the same quarter: no op 67, nothing changes;
   (iii) `q1-second`: a second human player opens it in the same quarter;
   (iv) `q2`, `q5`, `q8` and `q17`: later quarters (poke the quarter `$04` and
   wherever else it is kept, with flights left from before), so that all
   three counts and the 80/20 owner rule show; (v) `table-full`: fewer free
   records than new flights; (vi) `counter-wrap`: a type counter `$F44F` at the wrap
   value; (vii) `other-seed`: case `q1` or `q5` with another generator state.
   For (ii) and (iii), also say what the player type byte is before and after.
   Also find out whether any flight exists before the first look (point
   `before` of `q1`), and whether the original lets a player reach the
   screen when the Shuttles rule is off. If a case cannot be reached by keys and
   pokes, stop and report what you tried.
3. Port the rule, as captured, in a new file
   `$PORT/game/activities/ShuttleSchedule.{hpp,cpp}`: a function over the game state
   and the state's random source. The type's flight counter becomes a named field
   of the record that holds it, saved with the game (save layout may change
   freely). Records stay sorted by launch quarter: the delivery step reads only
   the head of the list.
4. New command `OpenShuttles { player }` through the normal command path
   (`game::Command`, `Controller`), so that saves and checks see it. The first
   one of a player in a quarter sets the player's type to
   `kHumanBeforeSettlement` and makes the flights; a second one, one outside
   the player's turn, for a player that is not human, or with the Shuttles rule off
   fails with the game unchanged. No other state records the visit.
5. Remove `initializeFlights` and the 8 fixed flights: a new game starts with
   the flights the capture shows (expected: none).
6. Front end: when the Shuttles tab is showing for the current human player and
   the player has not opened it this quarter (a const query, e.g.
   `queries::shuttlesOpened`), the screen sends `OpenShuttles` once
   through `Intents`. This must work for every way the tab can come up: click,
   F key, tab still selected when the next player's turn or the next quarter
   starts, and after loading a save. Redrawing, leaving and reopening
   the tab in the same quarter must send nothing more. The first frame may show an
   empty list; no other look or layout change.
7. Checks. `q_shuttle_schedule.cpp`: for every case of the fixture, import
   `before` with `OriginalState`, run the command, and compare every modelled
   address with `after` (flight records, counters, player type, generator);
   no skip and no accepted difference. Then in the port alone: second command
   refused and state equal; two players; next quarter allows it again; save after opening,
   load, no second creation; the same seed with and without opening gives different
   generator states, and with the same openings equal states; flights exist
   again in quarter 10 when the tab is opened every quarter. `ui_probes.cpp`
   (or a new `ui_shuttles.cpp`): click the tab, draw many frames, switch away and
   back: exactly one `OpenShuttles` is accepted and the flight count changes once;
   the same with the F key and with the tab left open over Next Quarter.
8. KB: in `activities.md` correct R7 and R9 to what was captured (confidence
   `observed` for captured parts), and add the rule in one place: **the
   number of flights and the random stream depend on who opens the Shuttles
   screen and when, so a comparison of two games with the same seed is valid only if
   the same players open the tab at the same points of the same quarters.** Add
   the same sentence as a comment at `OpenShuttles`. New last row of
   `port-gaps.md`: route "shuttle flight creation (first look in a quarter)",
   routine `$E4C7` op 65, `$E895` op 67.

**Checks:** `run-checks.sh cmake-build-debug` (all names); `schedule_capture.py`
twice, no change; `$KB/check-disks.sh` if you touch a `.tsv` in `$KB`. Expected values
of a check that used the 8 fixed flights may change (one line of
reason each); a check that needs flights opens the tab with the command.
The settlement replay must stay as it is (`replay` counts unchanged).
Report: cases captured, bytes compared, every place where capture
and R7/R9 disagree.
**Commit:** `schedule_capture.py`, `shuttle-schedule.tsv`,
`ShuttleSchedule.{hpp,cpp}`, `Game.hpp`, `Controller.{hpp,cpp}`, `Turn.cpp`,
`Setup.cpp`, `RecordTypes.hpp`, the state and serialization files, `OriginalState.{hpp,cpp}`,
`queries/Shuttles.{hpp,cpp}`, `Intents.hpp`, `screens/Shuttles.cpp`, the CMake
file that lists port sources, the checks named or whose values changed (including
`run-checks.sh` or `data_parity.cpp` if the new fixture or field needs it),
`activities.md`, `port-gaps.md`; `eos port: shuttle flights made on the first
look, as in the original (P12 T23)`.

### T18 (haiku): close

**Reads:** section 3.1; `$KB/notes/port-gaps.md`; `$PORT/checks/vectors/settlement-known.tsv`;
`$KB/notes/turn.md` sections 4.2, 4.3, 4.4, 6.

1. Build all `eos-*` targets; `run-checks.sh cmake-build-debug` (all names).
1a. Set three rows to `out of scope` (3.1): "228-step opening animation" and
   "host sound parameters" with "Out of scope: replaced after the port (user
   decision, 2026-12-21)."; "semantic scene capture" with "Out of scope: the
   port no longer draws Apple II scenes (P11); the operation replay
   (`eos-settle-replay`) checks the rules instead."
1b. In the row "news queue and EOS News text", replace the sentences on the
   modal and the wrap rule with: "Deliberate differences (user decision,
   2026-12-21): after Next Quarter the port shows the news in its modal
   with Exit News, where the original leaves it in the left panel of the
   Players screen; the player can reopen it from the top bar's News to
   review the items. The text wraps by ImGui, not by the pixel rule of
   `news.md` 3.4, which says the port's own layout can stand in." Keep the
   rest of the row as the earlier tasks left it.
2. Row audit (T23's new row included): every `port-gaps.md` row has a confidence from 3.1; no row is
   `blocked` or `placeholder`; every `out of scope` row starts its gap with
   "Out of scope:". Every `settlement-known.tsv` row has owner `kept`.
   Rows with the reason `deliberate (D6)` occur only in the cases
   `computer-plan7-m00` and `computer-q65-m00`, pair `nq -> op30`; both reasons
   occur.
3. `statusOf` returns `kImplemented` for all 15 steps.
3a. Offsets added in P12 (principle: named fields, no offsets into opaque
   arrays): `git diff 29d8877 HEAD -- $PORT/game $PORT/frontend $PORT/model
   | grep -E '^\+.*(k[A-Za-z]+Offset|_opaque\[|pad_[0-9a-f]+\[|metadata\[)'`.
   Expect no line; list every line in the report (do not fix them).
3b. T20 proved the Search Life re-roll by a run: in `$KB/routines.tsv` and
   `$KB/labels.tsv` set the confidence of the rows `ram:EE06` (two in each
   file, variants `34386ea9` and `b518d349`, which `mission-points.md` 6 says
   differ only in self-modified bytes) from `inferred` to `observed`, and
   append `; mission-points.md 6` to their evidence. Change no other row
   (`git diff --stat`: 2 lines in each file).
3c. (D8) The emulator fault goes into `$KB/notes/storage.md` as a short section at
   its end (reported by the coordinator, use the text of your facts file):
   what is lost, which files and captures it touches, and that it is not fixed.
4. In `turn.md`, add one line under 4.2, 4.3 and 4.4: "Detail and port
   rules: `opponents.md` / `settlement-detail.md` / `mission-points.md`." In
   section 6, mark the bullets those notes answer with "(answered: <note>
   <Q>)".

5. Comments only (added after T17 and T23): `$PORT/model/PlayerType.hpp`: type 2 means "a human
   player who has had this quarter's first look at the Shuttles screen" (`activities.md` R7),
   not "before the first settlement"; keep the enumerator's name. `$PORT/game/queries/Research.hpp`: the
   comment that sponsors are not ported is stale: write that settlement step 11 assigns
   the flag, but that this query does not read it yet, so the Research table shows "--". In `activities.md` R7, after the sentence on the work
   buffer, add: "The record gets the 2 when the player is left (observed: case `q1-second`,
   `$7226` = 2 at point `before`), so coming back in the same quarter makes no flights."

**Checks:** step 1 result line (9 names); the counts of steps 2-3a.
**Commit:** `$KB/notes/port-gaps.md`, `$KB/notes/turn.md`, `$KB/notes/storage.md`,
`$KB/notes/activities.md`, `$KB/routines.tsv`, `$KB/labels.tsv`, `PlayerType.hpp`,
`Research.hpp`; `eos: P12 close
(P12 T18)`.

### T24 (sonnet): flight, probe and research-goal bytes as named fields

Added after the review: T18 step 3a found 12 lines of P12 that still use
offsets into opaque arrays (exit criteria, principle 0.1).

**Reads:** `$PORT/model/RecordTypes.hpp` (`Player`, `VehicleState`, `Probe`, `detail`);
`$PORT/state/{State.cpp,serialization.cpp}`; `$PORT/game/{SettlementMapping.cpp,Turn.cpp}`;
`$PORT/game/activities/ShuttleSchedule.cpp`; `$PORT/game/opponents/Opponents.cpp`;
`$PORT/game/settlement/Settlement.hpp`; `$PORT/game/queries/{Probes,Shuttles}.cpp`;
`$PORT/checks/replay/OriginalState.cpp`; every other file under `$PORT` that
`grep -rnE 'VehicleState::k|Probe::k|flags_opaque|ModuleCountPrev'` names.

A pure refactoring: no behaviour, no random draw and no expected value changes.

1. `VehicleState`: replace `opaque` with named members: `type`, `flight_number`,
   `launch_quarter`, `pad_03` (byte +3, nobody names it), `cargo` (8), `cargo_owner` (8). Keep
   `definition` and `owner`. Remove the offset constants and `kOpaqueSize`; size tests on
   `opaque` go away with it. Keep or drop the accessors, but only one way to read a field.
2. `Probe`: the same: `quarters_to_arrival`, `world`, `body`; remove `opaque` and its constants (if
   saves or the importer carry more bytes than these three, stop and report).
3. `Player::flags_opaque` becomes `research_goal` (20 bytes, index m - 9), and
   `module_count_prev` a named member `std::array<std::uint16_t, 40>`: split `pad_1a` around it and
   adjust the constants of the accessors behind it. Leave the other accessors of `pad_1a` as they are.
4. Saves may change layout freely (no version bump); regenerate a check fixture that holds a save.

**Checks:** `run-checks.sh cmake-build-debug` (all names); the `replay:` line is unchanged
(13 cases, 212 pairs, 210 match, 55 known, 0 skip, 0 mismatch); `git diff 29d8877 -- $PORT/game $PORT/frontend
$PORT/model | grep -E '^\+.*(k[A-Za-z]+Offset|_opaque\[|pad_[0-9a-f]+\[|metadata\[)'` prints only accessors of
`pad_1a` inside `struct Player` whose constant had to be adjusted: list them.
**Commit:** the files above that changed, and the checks that name the old members;
`eos port: flight, probe and research goal as named fields (P12 T24)`.

### T19 (sonnet): capture Cargoliner and Explorer flights

**Reads:** sections 3.1, 3.2, 3.3, 3.4; `$KB/analysis/settle_capture.py`
(`--help` and its header comment); `$KB/analysis/settle-scenarios.tsv`;
`$KB/notes/stations-advanced.md` rows S3, S6-S9 and rules R7-R9;
`$KB/notes/settlement-detail.md` section 3.1; `$KB/notes/storage.md` op
`3F`; `docs/probes.md` sections "Statements" and "Limits"; `docs/a2mcp.md`,
`docs/a2mcp-playing.md`; `--help` of `$A2`, `tools/re/statefile.py`, `view.py`.

P11 ported the flight rules from a static reading (`stations-advanced.md`
S7-S9, all `inferred`). This task records the original's values so T14 can
check them. The fields: fuel body `+$0E` (`$F28E`), quarters left header
`+$0E` (`$F46E`), place header `+$0F/+$10` (`$F46F/$F470`), class header
`+$0A` (7 Cargoliner, `$0F` Explorer).

Poking a station: headers are at `$7C00+20n`. Bodies are poked through the
resident block: at a root, poke `$3C` = 0 and `$8600-$8FFF` with rows 0-7
(player 0's stations 0-7; every block was written to the disk at New Game,
so nothing is lost). Only block 0 can be poked this way, so every station
of this task belongs to player 0 and has an index 0-7.

Before the cases, rule out the ROM check. S7: op `4A` also shows "Trapped
in / Gravity Well" when the ROM-id check at `$E6B8` fails, whatever the
fuel. Launch one Cargoliner with fuel 20 from Earth orbit to Mars orbit. If
it is refused, read `$E6B8` (`view.py dis`), say what it tests and what the
emulated machine gives, and stop and report: no launch value can be
captured until that is settled.

1. Quarter-end cases (format 3.2, appended to `settle-scenarios.tsv` and
   captured by `settle_capture.py` like T7's): `flight-m00` from root m00,
   player 0 with a Cargoliner in flight with 2 quarters left, one with 1
   left (arrival), a complete Jupiter Explorer with 1 left, a Cargoliner
   bound for the place of a completed Fuel Depot with fuel 3, and one bound
   for Low Earth with fuel 3 (step 3: countdown, arrival, both refuels).
2. Launch cases. Op `4A` (`$E62D`) is not a quarter end, so these use their
   own run: from a root with the station poked in, drive Tools menu,
   Planet, then the world picker by keys (S3: slot 9 steps the world, slot 7
   body 0, slot 8 cell c body c+1; find the key route with `$A2MCP` and
   write it down in the script's header comment; the captures themselves
   replay that route with `$A2`). When op `4A` returns (find its exit with `view.py dis
   --from E62D --to E6B7`), a probe prints the fields above and then stops the
   run (`stop` acts only at the end of the frame, so do not peek a saved state). Cases: a Cargoliner
   Earth orbit -> Mars orbit; Earth orbit -> a Jupiter moon; from a moon
   (cost 2) to another world; same world, other body (0 quarters becomes 1);
   same body (0 quarters, fuel still paid); fuel below the cost ("Trapped
   in / Gravity Well", nothing changes); a complete Jupiter Explorer Earth
   -> Jupiter and Earth -> Mars (quarters halved unless 1, no fuel). Write
   `$KB/analysis/launch_capture.py` (EOS-specific, beside
   `settle_capture.py`, reusing its run helpers) and
   `$PORT/checks/vectors/flight-launch.tsv`, columns `case	vehicle	origin
   dest	fuel_before	fuel_after	quarters	trapped	confidence	evidence`
   (`origin`, `dest` as `world/body`; `confidence` `observed`; `evidence`
   the command line). Run it twice: no change.
3. If no key route reaches op `4A` from a root, stop and report with what
   you tried; do not poke the picker's internal state instead.
4. Add a row at the end of `port-gaps.md` (3.1): route "Cargoliner and
   Explorer flight (launch fuel and quarters, countdown, refuel)",
   routine `$E62D` op `4A`, `d3:10` `$E3D8`, `$E3F2`; confidence `inferred`;
   evidence `stations-advanced.md` S7-S9, the two new files; gap "Captured
   (P12 T19); the port is checked against it by T14."

**Checks:** both runs identical; counts: launch cases captured, quarter-end
points captured for `flight-m00`; every launch row agrees or disagrees
with S7's rule (list the disagreements: they are findings, not errors).
**Commit:** `launch_capture.py`, `settle-scenarios.tsv`,
`settlement-replay.tsv`, `flight-launch.tsv`, `port-gaps.md`; `eos: capture
of Cargoliner and Explorer flights (P12 T19)`.

## 5. Exit criteria

* `port-gaps.md`: no row `blocked` or `placeholder`; each row `observed`,
  `inferred` (with the kept difference named), `hypothesis` (with the run
  that would settle it) or `out of scope` (with a reason).
* `statusOf` returns `kImplemented` for all 15 settlement steps (14 and 15 were one until T14).
* `eos-settle-replay`: at least 10 cases, 0 mismatches, 0 stale known rows;
  every known row is `kept` with a reason; the two deliberate differences of D6
  show in their two cases only.
* `run-checks.sh` passes all 9 names in Debug; the suite passes once per
  batch.
* `Station` has no `metadata` array or offset constants; `q_station_fields`
  passes. No game, query or UI code added in P12 indexes an opaque array by
  offset (principle 0.1; T18 step 3a lists none).
* `settle_capture.py`, `launch_capture.py` and `embed_data.py` run twice change nothing.
* `q_flight_launch` passes: the port's launch quarters, fuel and trapped
  result match every `flight-launch.tsv` row or the row says why not.
* `q_shuttle_schedule` matches every case of `shuttle-schedule.tsv` (T23).
* `q_seed_roots` passes for all 7 missions; `q_technology_spread` covers both
  modes of the growth spread; the seed and the option have a widget.
* Three new KB notes and `computer-plans.tsv`, each answer with a command.

## 6. Not in this phase

| Row or item | Why |
| --- | --- |
| 228-step `ttl` opening animation | Out of scope: replaced after the port (user decision, 2026-12-21). Row set to `out of scope` by T18. |
| Host sound parameters | Out of scope: replaced after the port (user decision, 2026-12-21); the port plays no sound since P11. Row set to `out of scope` by T18. |
| Semantic scene capture | Out of scope: the port no longer draws Apple II scenes (P11 T17); the operation replay (T12) replaces the scene signature as the check of the rules. Row set by T18. |
| Pixel wrap of the news text | Out of scope: `news.md` 3.4 says the port's text layout can stand in; the strings match. T18 writes this. |
| News after Next Quarter in a modal with Exit News | Deliberate difference (D2): the port's modal can be reopened from the top bar's News to review the items. T18 writes this. |
| Route count against `ui-routes.tsv` | Out of scope: the table is the Apple II menu tree that P11 replaced; T9 checks the operands instead. |
| Stepped operand input | Out of scope: replaced by ImGui widgets; T9 checks each operand has one. |
| Op 5E's own screens ("is building his station..", Module Summary) | Presentation; the port shows the results in its tabs. Named in T16's row. |

T18 sets the first three rows (they belong to no other task); its row
audit runs after.

Decisions (all made by the user, 2026-12-21):

* **D1 (T6). Decided (user, 2026-12-21).** `Station` becomes one struct of
  named fields, not a header/body split: the original's split is a 64K
  paging limit, not a design separation (principle 0.1). Saves need no
  compatibility, so there is no version bump or migration.
* **D2. Decided (user, 2026-12-21).** Keep the news modal with Exit News
  after Next Quarter as a deliberate difference: the player can reopen it
  from the top bar's News and review it. T10 is dropped; T18 updates the
  row.
* **D3 (T14). Decided (user, 2026-12-21).** If T2 confirms that step 15
  clears every player's ready stock (`+$C8`), unused stock is lost each
  quarter in the port too, as in the original.
* **D4 (T12). Decided (user, 2026-12-21).** The suite passes with recorded
  differences (`settlement-known.tsv`) between T12 and T17; at the end only
  `kept` rows remain, each with a reason.
* **D5. Decided (user, 2026-12-21).** The rows of the table above are out of
  scope. Explorer and Cargoliner flight values are not: the port needs
  them, so T19 captures them and T14 checks the port against them.

* **D6 (T16). Decided (user, 2026-12-21, Q3 b).** The computer player's two
  storage quirks are fixed in the port: a 69-module station is finished, and
  the odds after quarter 64 stay at the table's last value (70) instead of
  reading plan bytes. Computer stations keep only anchor cells in the grid,
  as in the original.
* **D7 (T9). Decided (user, 2026-12-21).** The four unused setup commands
  (`ChooseTitle`, `ChooseMission`, `ChooseColor`, `ConfigurePlayer`) and what only
  they use are removed; T9 closes its rows with 36 fields.
* **D8 (T7's Q1, b). Decided (user, 2026-12-21).** The emulator's lost disk writes
  (`lib/a2io/disk2.c` stores only on a write to `$C08C`) are not fixed in P12. T12 skips
  the station bodies at `end` of two cases; T18 records the fault in the KB.
* **D9 (T8). Decided (user, 2026-12-21).** `SetupGame` has a seed; the app picks a
  random one (0-65535) per new game, checks send fixed ones, saves and Restart keep
  it. It is visible and editable on the form, so that one seed can be played in both modes of D10.
* **D10 (T22). Decided (user, 2026-12-21).** Both rules for op 55's spread are in the
  port, selected by a tick box on the New Game form for A/B tests. Unchecked (default):
  the original's rule; replay and seed checks use it. Checked: each technology's own
  spread.
* **D11 (T22's box). Decided (user, 2026-12-21).** The technology-spread box can be set
  only at game start: it stands on the New Game form with the Shuttle, Sponsors and Ads
  boxes, and like them it is fixed once the game has started (Restart and saves keep it).
  No later task adds it, or a command that changes it, to another screen.
* **D12 (Q4 a). Decided (user, 2026-12-21).** P12 goes on beside the user's port graphics
  work in the main tree. A P12 commit is merged only if it touches no file with
  uncommitted changes there (`$WORK/merge.sh` checks; otherwise stop). Full build, port
  checks and suite run in the clean worktree `../p12-wt/suite`, never in the main tree.
  Commits of the other session on this branch are legitimate: never rewritten; stop only
  if they conflict with a task or break a check.
* **D13 (Q5 a). Decided (user, 2026-12-22).** Wave 5 batch A is committed as one joined commit
  with the files its tasks did not list (`SettlementMapping.cpp`, `Settlement.cpp`) and the
  coordinator's two follow-ups (`eos_flow_check.cpp`, `Events.hpp`).
* **D14 (Q6 a). Decided (user, 2026-12-22).** The port creates shuttle flights as the
  original does (op 67), when a player first opens the Shuttles tab in a quarter, also in the first
  quarter instead of the fixed 8 (T23). Known consequence: flights and the random stream depend
  on who opens the tab; the KB says so.
* **Q1 a, Q2 a (user, 2026-12-21).** T5, T7 and T19 capture by probe print
  (3.3); T20 ports Search Life's re-roll before T8.

## Run state (coordinator)

Updated 2026-12-22, after T24: all tasks are merged and the phase is closed. One optional question for later (Q7).

Waves: wave 1 (T0-T4, plus T6 early) merged at 5c65b4e, suite `Success!`;
wave 2 batch A (T20, T5) merged at 38bde0e, `run-checks.sh` 8 passed, suite
`Success!`; batch B (T9, T7) and wave 3 (T19, T11) merged at 38d5d3e, `run-checks.sh`
8 passed, suite `Success!`.
T8 (78d7625) and T22 (63e7fbf) merged; in the clean worktree at 63e7fbf `run-checks.sh` 8 passed,
suite `Success!`. Wave 4 (T12) merged at 7f2beee, `run-checks.sh` 9 passed (new name `replay`), suite `Success!`.
The user's graphics commits 1b94934 (tested with wave 4) and d799604 (after it, not yet in a suite run) are legitimate (D12).
Wave 5 batch A merged at 2a51c3c (step 12) and 9e1f0a1 (the rest, D13), `run-checks.sh` 9 passed, suite `Success!`.
Batch B (T17, T16) merged at cda6afb, plus check fix d233a1a: 9 passed, suite `Success!`.
Batch C (T23) merged at 0f7f8e2: 9 passed, suite `Success!`.
Wave 6: T18 merged at c1ecca7 and 3323cd8, T24 at 4e830da: `run-checks.sh` 9 passed, suite `Success!`
(`$WORK/close-suite.log`).
Exit criteria, checked at 4e830da: `replay` 13 cases, 212 pairs, 210 match, 55 known (all `kept`, D6), 0 skip, 0 mismatch;
no `port-gaps.md` row blocked or placeholder (16 observed, 3 inferred, 1 hypothesis, 5 out of scope); 15 steps implemented; step 3a's
grep finds 0 lines in `game/` and `frontend/`; `settle_capture.py`, `launch_capture.py`, `schedule_capture.py`
and `check-embed.sh` rerun: output byte-identical.
Next: nothing in P12. Q7 can go into a later phase.

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | 8 checks passed; port-gaps 22 rows: 3 blocked, 6 hypothesis, 9 inferred, 3 placeholder, 1 static/observed; root states present |
| T1 | merged | 03d2ada | `mission-points.md`. An entry of class 0 or 1 never pays (`$E0A2` mask 0, checked by the coordinator). A probe at countdown 0 is not freed, claimed bits stop a second payment. Each payment's news draws `rand(4)`, plus `rand(16)` for station record 100 or `rand(8)` for 100 points, nothing if the queue is full. T15 keeps all of these |
| T2 | merged | f9e23d0 | `settlement-detail.md`. No paging quirk. Op 59 is at `$DA2D` bank 2 (not `$DB52`), m 9-27 only (28 never refunded). Upkeep charges `+$20`, refunds with `+$24`. Step 15 zeroes all four players' ready stock first (D3 confirmed, checked by the coordinator). Kind-5 records are 16 bytes; slots 4-7 have no owner byte (3.5). `activities.md` R9 is wrong that op 67 purges flights (it only counts): T18 fixes it |
| T3 | merged | 115344b | `opponents.md`, `computer-plans.tsv` (830 + 894 rows). 6 corrections to `turn.md` 4.2/4.7 (class byte is set by the op 41 redraw; `rand(100)` for research cells too): T18 applies them. A computer station's grid holds only anchor cells |
| T4 | merged | bcaad6d | `structs.tsv`: 413 of 414 player bytes named, only `+$27` open; `$3E-$3F` no reader or writer. Ready stock and research overlap only for m 0-8, never accessed: T11 may use separate tables. `module_count_prev` has no accessor in the port |
| T5 | merged | 38bde0e | 4 cases, 2,653 rows. One run prints all points, equal to separate `--snapshot-at` dumps (plain-m00: 17 points, 383,381 bytes, 0 differences). s11 absent in `plain-m00` and `natural-x8713` (Sponsors off, step not called). Only `row:0` so far (no stations). Technology 0 is also in `$F400`, written back: poke both. Coordinator reran the script: byte-identical |
| T20 | merged | afb36f0 | `mission-points.md` 6. `Planet::sites` = 14 `SiteEntries` (named fields), now saved. m06: 458 generator steps before `$EE06`, 120 in it, 740 in all. T15 rewrites the stale "not settled" text in the step 4 row |
| T6 | merged | 11d68ea, 5c65b4e | `Station` is named fields incl. `computer_plan`, `computer_build_step`, `crew`, `SupportTotals`; grid empty = `$64`. Port names go up to 9 characters, the original's field is 6 bytes at `+$00-$05`: T12's importer reads 6, exporter must not need more. The vector check now skips `station-fields`, `settlement-replay`, `settlement-known`, `flight-launch` `.tsv` (coordinator fix) |
| T9 | merged | 44f07d9 | Four commands, `TitleChoice`, `completeSetup`, `configured_` and two phases removed; 36 fields, all with a widget |
| T7 | merged | 24fae62, 55a71a3 | 8 cases, 6,088 rows. `computer-q1-m00` uses player 2 (index; slot 64), `computer-q6-m00` player 0 with q65's station (cells switch at quarter 6). Both D6 quirks seen (odds byte `$C8`; 64 modules). `end` of `computer-plan7-m00` and `computer-q1-m00` shows station bodies from the pristine disk (D8): T12 skips them |
| T19 | merged | 38d5d3e | 8 launch cases, all agree with S7; `flight-m00` 17 points, 621 rows; no block read back from disk |
| T11 | merged | a705657 | Step files, `runStep`, `SettlementMapping`; no check value changed. `stations` holds every port station, not only named ones (3.7 says named): port New Game stations have no name; an original slot without a name is an unused slot. Steps 3 and 4 hold moved placeholder code, status still `kBlocked` |
| T8 | merged | 78d7625 | `SetupGame.seed`, `SetupForm.seed`, random in `openNewGame`; 7 of 7 roots equal after the 2-3 last key polls. New Game makes a varying number of steps, so two seeds can end on one generator state (4000-4999: 311 states; reported by the task, not rerun) |
| T22 | merged | 63e7fbf | Checked by the coordinator: diff, disassembly (`$D6EA` reads `$F42E` before the load at `$D6F1`), `queries` and `rules` rerun. `own_technology_spread` in `PlayMetadata` and `SettlementState`; `drawNewGameFactors` replaces `drawGrowthFactor`; `rand(0)` is now drawn as in the original; step 5 grows t15 to t0. No expected value changed; the `fixed-order` fixture of `eos_rules_check.cpp` got spread 30 (was 0) |
| T12 | merged | 7f2beee | 13 cases, 212 pairs (143 without a difference), 1,601 known bytes, 456 skip (all computer turns), 0 mismatch; no `op30 -> s1` difference. Known by owner: T13 143, T14 186, T15 54, T17 1,218 (973 of them step 8, `use_percent` 1 for 0). Steps 1, 2, 5, 10, 13 match everywhere. The port has no separate step 15: T14 splits it. `bonus-m00` stations 32-36 have no captured body, not compared |
| T13 | merged | 2a51c3c, 9e1f0a1 | No `kept` row. Diff read against `settlement-detail.md` 3.3, 3.4 by the coordinator. Upkeep runs for every player slot |
| T14 | merged | 9e1f0a1 | 186 rows removed, none kept. Combined step split: 15 steps. `flight-launch.tsv` 8 of 8 matched without a change. The delivery reads only the head of the list, so flights must stay sorted by launch quarter |
| T15 | merged | 9e1f0a1 | 54 rows removed, none kept. `q_mission_points`: 139 entries paid once, 4 never pay (class 0 or 1). The plan did not make it run `flow`, which failed in the joined tree (its unit case had nothing for step 4): fixed there with one Earth entry |
| T16 | merged | cda6afb | Computer turn matches in all 13 cases; 55 `kept` rows, only D6: 38 `computer-plan7-m00`, 17 `computer-q65-m00`. `updateCounts` in `Turn.cpp` now counts at anchor cells (a human's build failed once a computer station held a large module). The replay applies 0, 2 or 3 key-poll steps of the generator per case before the turns (by case name). Unlisted file: `eos_flow_check.cpp` (use of the removed `kStatus`) |
| T17 | merged | 4bfc067, d233a1a | 1,218 rows fixed, 0 kept. Fixed: step 7 (empty slots, averages per technology, one-byte level sum), step 8 (percent drops at least once), step 9 (draw order players 3..0 outer), step 11 (empty slots draw). Two `q_*` checks it was not told to run failed after the merge; coordinator fix d233a1a (`usePercent` 1 -> 0 as captured; Breakthroughs check over 4 seeds; measured over 200 seeds: 624 of 640 expected) |
| T23 | merged | 0f7f8e2 | 10 cases, 83,308 bytes equal. R9 was wrong: nothing is purged. A new game has no flights. The player record keeps type 2 after the player is left (`$7226` in `q1-second`, checked by the coordinator). A shuttle type whose flight counter wraps at `$FB` never flies again, as in the original |
| T24 | merged | 4e830da | `VehicleState`, `Probe`, `research_goal`, `module_count_prev` are named; the other player accessors read `pad_1a` and `pad_c8` |
| T18 | merged | c1ecca7 | Row audit: 24 rows, none blocked or placeholder. 15 steps implemented. Step 3a listed 12 lines: T24. The coordinator applied T3's corrections and the "answered" marks in `turn.md` itself (the notes were not in T18's Reads) |

Worktrees: `../p12-wt/suite` (D12; can be removed now). Task worktrees are removed, branches `p12-t*` are kept.
Scratch: `$WORK/facts/common.md` (memory limits, goes into
every facts file), `$WORK/launch.sh <n>..` (worktree + prompt; task extras in
`$WORK/facts/t<n>.extra.md`), `$WORK/merge.sh <n>..` (cherry-pick, trailer),
`$WORK/gapmerge.py <branch>` (row-wise resolution of a `port-gaps.md`
conflict), `$WORK/suite.sh <name>` (full build, port checks, suite in the clean worktree
`../p12-wt/suite`, kept with its build directory; 8G, -j6),
`$WORK/t5/` (T5's test probes). At most 3 subagents at once.

Left over, no decision needed: `PlayerTurnService::act_computer` (`Opponents.hpp`) is used only by
`eos_rules_check.cpp`; both can go when someone next edits them.

### Q7: Should the Research table show sponsored module types?
What happened: the Research table has a column "Sponsored" that always shows "--". Settlement step 11 now assigns sponsors
(P12 T11, T17), but `game/queries/Research.cpp` never fills `ResearchRow::sponsored`. No game rule is affected, and the
player still gets the news item when a sponsor is found. Found by the coordinator when closing; not in `port-gaps.md`.
Evidence: `game/queries/Research.hpp` (comment at `enhancements`), `frontend/screens/Research.cpp` line 150. The original shows
"No costs / Sponsored!" on this screen (`activities.md` R12, R13: the rule, op 59).
Options: a) A small task: the query reads the sponsor of the technologies linked to the module type, the column shows Yes or No;
a check covers both. b) Leave it: the column stays "--" for the whole game. c) Remove the column: the player learns of sponsors only from the news.
Recommendation: a).
Answer: a). Done after the phase closed, outside a coordinator run.
