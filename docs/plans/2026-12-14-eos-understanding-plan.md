# Earth Orbit Stations: from disk images to readable C++

Status (2026-12-14): not started. Proposal.

## 1. Goal

Turn the three Earth Orbit Stations disks (Electronic Arts, 1987, Karl Buiter)
into C++ that a person can read to learn the game's rules: economy, events,
computer opponents, turn structure. The C++ is a reference for a later modern
recreation in a 2D engine. It is not a port of the Apple II program.

What this means in practice:

* **Running the whole game is not the main output.** The current pipeline
  (`a2run --collect`, then `apple2tc`) produces C that runs, which is why
  unrecorded code is fatal and why coverage depends on key files. That
  pipeline stays as the **oracle**: it checks the work. The main output is a
  **knowledge base**: every byte on the disks classified and, where it matters,
  named and explained. The C++ is written from the knowledge base.
* **The boot sequence, loader, RWTS, overlay swapping and disk swapping are
  dropped.** They are mapped (P1) so that we know what they load, and then
  replaced by constant data and ordinary C++ code.
* **Apple II graphics, sound and input are not translated.** The game's own
  drawing and text routines are hooked at their entry points (P8). The result
  is a stream of high-level draw calls that a 2D engine can use directly.

## 2. Tools are general; EOS is the first user

EOS is the first target, not the only one. All tooling and all lessons from this
plan must work for any Apple II disk or binary.

* **The split.** General tools go in `lib/a2host`, `tools/` and a new
  `tools/re/` for scripts. Per-game findings (labels, the load map, notes) go
  under `decoded/<game>/kb/`. Nothing about EOS is written into a tool: an
  address, slot, track or table location reaches a tool through its arguments
  or a knowledge-base file. A task that needs an EOS fact in code is not done
  until that fact has moved out of the code.
* **New options stay options.** Earlier plans added flags that later became
  the default behaviour. The options this plan adds to `a2run`, `a2mcp` and
  `apple2tc` (`--restore`, `--labels`, the reachability report and so on) are
  meant to stay optional. Each one:
  * leaves the default output byte-identical when it is not given (checked by
    the existing tests);
  * is documented in `--help` and in the tool's doc;
  * has its own test in `tests/`.
* **Lessons go in two places.** Facts about EOS go in `decoded/eos/kb/notes/`.
  Techniques and pitfalls that apply to any game (sections 7 and 8, and
  whatever we learn later) go in a general guide,
  `docs/decompiling/reverse-engineering.md`, next to the existing
  `playbook.md`. A lesson found on EOS is written down in general form when it
  is found, not afterwards.
* **Check generality with a second game.** When each tool is finished, run it
  once on a game that is already understood: Robotron, Snake Byte, Bolo, or a
  disk in `dsk/`. A tool that only works on EOS is not finished.

## 3. Fixed inputs and cumulative findings

The disk images never change. Every finding is tied to them and stays true, so
the work adds up and no experiment has to be repeated to be trusted. Do be aware
of cases where guesses are confirmed or refuted based on further information, though.

| Image | SHA-256 |
| --- | --- |
| `d1_boot.dsk` | `df9b58ea21adb2c4c20ec5445bed92b0a1ce3e16cc7c968ce03bbbf7f0a83a4b` |
| `d2_archive.dsk` | `e8715dbcc0d687a49fe29600be19d82f1d310511d9d2bfe7cb5f3d7ec76b6134` |
| `d3_mission.dsk` | `2a5941b1e051aed1490ae2602a294d0e4a2510d24e64c1e02c953ec1c1de0696` |

These are the 4am/san inc crack (Passport, 2017-03-08). Disk 1 uses EA's boot
loader and its own RWTS. Passport changed three bytes on T01 (S06+$07,
S08+$5B, S0C+$CC) to remove the protection check. Disks 2 and 3 were never
protected. All three are standard 16-sector, 6-and-2 encoded images: 3 × 35 ×
16 = **1,680 sectors**. That is a finite list, and the inventory is finished
when every sector on it has a class.

Related material in `/home/ubuntu/eos`:

* `earth-orbit-stations/`: the original nibble images (`Eos_game.nib`,
  `Eos_arch.nib`, `Eos_miss.nib`) and the **manual (`eos.pdf`)**, used in P3.4 and P7.4.
  The protected originals are not needed for anything in this plan.
* The `.b33` that `apple2tc` currently takes for EOS
  (`trace_3_no_boring_gen2_gen01_block01_0000_0001.b33`) is a 6-byte stub that
  `trace_to_asm_listing.py` produced (section 11). With `--from-rom`, the real
  program comes from the disks.

Rules for the knowledge base:

1. **Bytes loaded from disk are keyed by disk coordinate**, as
   `(disk, track, sector, offset)`. A RAM address is worked out from the load
   map (P1). The same RAM range holds different overlays at different times,
   but a disk coordinate always means the same byte. Bytes created at run time
   (unpacked, relocated or self-modified) are keyed by
   `(overlay content hash, offset)`.
2. **Every entry has provenance.** It records the command, recording or probe
   that reproduces it, as `docs/neptune.md` does. Each entry also has a
   confidence level: `observed` (executed or read in a recording), `static`
   (reached by disassembly), `inferred` (from a heuristic or a pattern) or
   `hypothesis` (a name or meaning not yet confirmed).
3. **Tools add to the knowledge base; they do not overwrite it.** When a new
   finding contradicts an existing entry, the tool reports the conflict for a
   person to resolve. When later evidence confirms or refutes an entry, its
   confidence is raised or the entry is marked `refuted`, and the new evidence
   is added. The old claim stays in the history, so it is clear what was
   believed, and why it changed. Text formats (TSV, or one record per line)
   keep `git diff` readable.
   **Exception (2026-12-15): derived files may be rebuilt.** A file that a
   tool writes entirely from reproducible inputs, and that nobody edits by
   hand (`claims.tsv`, `access.tsv`, `sigs.tsv`, `ops.tsv`), may be rewritten
   from empty when its old content is shown to be wrong. The old rows stay in
   git history, and the commit message says what refuted them. Files with
   hand-made content still follow the rule above. A correct knowledge base
   matters more than keeping these rules unchanged: when a rule stands in the
   way of a correct result, change the rule and write down why.
4. **The original images are read-only inputs.** If the game writes to a disk
   (saved games on the mission disk, for example), it writes to a copy. Each
   write is recorded as an observation of the save format, and the hashes
   above never change.

Proposed layout, `decoded/eos/kb/` (the same layout is used for every game):

| File | Contents |
| --- | --- |
| `disks.tsv` | Image name and hash (the table above) |
| `sectors.tsv` | `disk T S class overlay evidence`. Classes: `boot`, `loader`, `rwts`, `code`, `data`, `text`, `gfx`, `font`, `save`, `empty`, `unread` |
| `loads.tsv` | The load map: `recording cycle disk T S -> ram_lo ram_hi bank` |
| `overlays.tsv` | `overlay_id content_hash ram_range source_sectors` |
| `labels.tsv` | `key kind name confidence evidence comment`, where `key` is a disk coordinate or an overlay offset |
| `vars.tsv` | Game-state variables: address, width, name, meaning, evidence |
| `notes/*.md` | Writing about each subsystem ("how the economy tick works") |

## 4. Validation in two parts: cycle-accurate first, then timing removed

Timing matters in a few places and nowhere else. The plan takes timing out
only after it has been shown to make no difference.

**Part 1: cycle-accurate baseline.** This already exists: `a2run` with
cycle-stamped key files, `--hash-frames`, and generated C with the same frame
hashes (`decoded/eos/README.md`). Every later change is checked against it
first.

**Part 2: factor timing out.** Define a **game-state checkpoint** as a hash of
RAM taken when the game is waiting for a command. The hash leaves out the
screen pages ($0400-$0BFF and $2000-$5FFF), the stack, disk buffers, and the
counters that only animation and sound use. P7 refines the exclusions as the
variables become known. Then repeat each recording with timing changed:
`--fast`, instant disk reads, and skipped delay loops. If the sequence of
checkpoints does not change, the timing in that stretch has no effect on the
game. Each routine ends up tagged `timing: critical | irrelevant | unknown`.

Two traps:

* **Cycle-stamped keys arrive at the wrong point once timing changes.** Use
  probe-stamped keys (`--record-keys`, `docs/plans/2026-08-14-probe-stamped-keys-plan.md`),
  which deliver a key when the game reaches its input-wait loop, not at a cycle
  count. Without this, part 2 cannot be measured.
* **The random number generator may depend on timing.** Many Apple II games
  advance a counter while they wait for a key and use it as a seed. If EOS
  does, the game state really does depend on when a key is pressed. In that
  case the RNG and its seed path are tagged `critical`. The C++ gets an RNG
  that the caller supplies, and the oracle passes in the seed it observed.

Expected `critical` routines: the RWTS (nibble timing), the speaker, delays in
animation, and possibly the RNG seed. These stay cycle-accurate in the oracle
and are re-implemented by intent in C++.

## 5. Phases

Each phase has an exit criterion. Section 6 shows which phases can overlap.

### P0. Knowledge-base skeleton

Done (2026-12-14): see 2026-12-14-eos-p0-knowledge-base-plan.md

* P0.1 Create `decoded/eos/kb/` with `disks.tsv`, and with `sectors.tsv` listing
  all 1,680 sectors as `unread`. The generator script is general: it takes any
  `.dsk` image.
* P0.2 Write a script that checks the hashes before any tool runs.
* P0.3 Write `kb/README.md` covering the rules in section 3, and start
  `docs/decompiling/reverse-engineering.md` with sections 2, 7 and 8.

Exit: the files exist, and the hash check runs in `tests/` or as a separate script.

### P1. Load map: disk to RAM

The disks use standard 6-and-2 encoding, and a `.dsk` image already contains
the decoded 256-byte sectors. So the load map does **not** depend on
understanding EA's RWTS or its nibble decoding. The approach is to watch what
the loader does from outside it.

* **What was done instead.** The disk log (`a2run --disk-log`) records each
  sector's entry into its data field by frame, so the loader's code did not
  have to be found first. RAM snapshots at chosen frames (`--snapshot-frames`)
  are searched for the bytes of each sector read (`tools/re/loadmap.py locate`).
  The result is `loads.tsv`, `overlays.tsv` and `sectors.tsv` for all nine
  recordings, and `notes/boot.md` says which stages load what, and why some
  sectors could not be located. Coverage did not need the loader's code, and
  the search per read sector replaced the page-by-page match. The notes say
  what is still open.

Done (2026-12-14): see 2026-12-14-eos-p1-load-map-plan.md

Decoding nibbles (`decodeSector.py`, `decode_lookup_table.py`) is only for
the boot stages that run before any `.dsk` content is in RAM, and for checking
results. It is not part of the main approach.

Exit: every sector in the existing recordings is attributed to an overlay, and
the `unread` list is known and sized.

### P2. Overlay images and static analysis

* **What was done.** `--access-map` records what ran, was read and was
  written in each snapshot interval. `tools/re/images.py` keys the memory images
  by content (main RAM and the language-card banks), so an overlay is an image,
  not a RAM range (P2.1). `reach.py` claims code from the executed bytes, with
  known-flag analysis for branch direction. `dispatch.py` finds indirect jump
  targets and pointer tables; `gaps.py` and `datafind.py` score the unclaimed
  bytes and find text and tables. `coverage.py` projects it all onto disk bytes
  (`claims.tsv`, `access.tsv`) and reports the unclaimed ranges. The run covers
  seven EOS recordings. The key alphabets (P2.3) were not found: no keyboard
  compare is in the code, probably because the compares are arguments of
  bytecode operations. The `BRK` handler is a bytecode dispatcher, so its tables
  were read by a separate script, not by `dispatch.py`. The `ptrtab` claims were
  mostly wrong and were not merged. The notes are in
  `decoded/eos/kb/notes/code-map.md`, with a hand check of 25 claims.

Done (2026-12-14): see 2026-12-14-eos-p2-images-and-static-analysis-plan.md

Exit: the coverage report exists, and most bytes in each overlay are claimed.
The unclaimed remainder is listed for P4 or for a person to look at.

### P3. Data, text and tables

Added on 2026-12-15, before the timing work, because P2 suggested that the game
logic is bytecode (section 5, P2; P3 T20 then found that it is not, see P4) and planning probes showed that the data is
easy to see on the disks once its formats are known: the text is plain low
ASCII, mostly length-prefixed or in `*`-terminated menu lists; the game-state
record (d3 T00-T03, and seven copies on d2) is an array of 64-byte records
whose module fields match the manual's Appendix A, stored big-endian and scaled
by 10; the hi-res row tables are on d1 T0D. Section 12 gives the techniques in
general form.

What was done (measured unless marked): the claims and access flags were
rebuilt from empty, with the `ptrtab` and `datafind.py strings` claims gone and
`$9600-$9FFF` projected onto d1 T07 (P3.1). Text was found by `textfind.py` in
the common encodings with a word test; a hand check of 30 rows found 12 wrong,
and the stricter second version 2 wrong in a second 30 (P3.2). Hi-res and
nibble tables are in `sigs.tsv` (P3.3). The module record matches the manual's
mass in 39 of 39 modules, power in 38 and cost in 37; the disk is the authority
where they differ (`decoded/eos/kb/notes/manual-differences.md`). The state
record's arrays are in `tables.tsv`, with the layouts in `structs.tsv`, and
`strings.tsv`, `ops.tsv` and `refs.tsv` exist (P3.4, P3.6). Pointer tables were
searched only against known targets; none pointed to the text (P3.6). Zero-page
use and fingerprints were measured (P3.5, P3.7). The `BRK` interpreter was
traced at its dispatcher: 84 ops, each with one fixed length, and none moves the
bytecode pointer, so control flow is 6502 code between lists (inferred from the
trace; `notes/bytecode.md`) (P3.8). The sectors still unexplained are listed in
`notes/data.md`, section 3.

Done (2026-12-15): see 2026-12-15-eos-p3-data-text-tables-plan.md

Exit: `claims.tsv` rebuilt without the refuted claims; `strings.tsv`,
`structs.tsv` (the module record checked against the manual), `tables.tsv`,
`sigs.tsv` and `ops.tsv` exist; every read sector without claims is listed with
a reason.

### P4. Bytecode

Done (2026-12-15): see 2026-12-15-eos-p4-op-lists-plan.md. Op lists are decoded from the disks and images (`oplists.tsv`, 757 rows), with classes for all ops, `keys.tsv` for the screens and their keys, and the disk and store ops; the names of the routines are in `notes/oplists.md`.

* P4.0 **Re-run `eos_menu_0`.** Its key file was corrected on 2026-12-15 (an
  extra `M` removed); before, it was a copy of `eos_menu_1.keys`, so the
  P1-P3 results made under the name `eos_menu_0` were `eos_menu_1`'s run. They
  were relabelled `eos_menu_1` on 2026-12-15 (`notes/boot.md`), so nothing in
  the knowledge base is named `eos_menu_0` now, and the first menu choice has
  never been recorded. Run it as P3 T1 and T16 step 8 did (disk log,
  images, interpreter trace) and regenerate `decoded/eos/eos_menu_0.json`. Then
  compare with the other recordings: sectors read, loads, images and `X` flags
  that no other recording has. If there are none, say so in `recordings.tsv`
  and go on. If there are, list them and re-run what depends on them (P1
  `loads.tsv` rows and `sectors.tsv` classes, P2/P3 images and reach,
  `coverage.py collect --rebuild` and `classify --rebuild`, `interp.py
  summary`), and note which earlier findings change. Any later phase that
  re-records or re-runs the key files (P5.2, P6) includes `eos_menu_0`.
Revised 2026-12-15 after P3 T20 (`decoded/eos/kb/notes/bytecode.md`). The
`BRK` ops are **not a virtual machine that holds the game logic**. They are a
library of service calls: an op list (`BRK op args ... FF`) is a straight run of
calls with fixed-length arguments; no op changes the bytecode pointer (0 of
36.6 M ops), and no op can steer the 6502 code that follows. Every decision,
loop and rule is 6502 code between `BRK`s, reading what the ops leave in
memory. The ops draw (rectangles, text by address, list items by number,
numbers), set up menus and their selectable areas (op 09, op 08 the main loop),
read keys, and do disk and paged-store I/O. (They may have been a portability
layer across 6502 machines; that does not matter here, because P9 replaces
them.) So P4 is about **reading the op lists as inline data inside 6502 code**,
and about using the ops as names for the code around them.

* P4.1 **Op catalogue.** For each op: its routine, its length (all 84 traced
  ops are fixed; `ops.tsv`), what it reads and writes, a name, and its
  **class**: draw, text, number, menu/input, disk/store, other. Names are
  `hypothesis` until a probe confirms them. Include the ops never traced (the
  overlay ops `$40-$7F` whose routines are not in the analysed images).
* P4.2 **Op lists as inline data in the 6502 code.** A general description of
  "`BRK` (or a `JSR`) followed by a list of fixed-length records ended by a
  terminator", table-driven from `ops.tsv`, that `reach.py` and `apple2tc`
  use to step over the list and continue at the byte after the terminator
  (`code-map.md` section 3: `--inline-call` cannot describe this today). An
  option, general (section 2). Claims `oplist-obs` and `oplist-static`, and a
  listing of every op list with its ops decoded. Mark the arguments that 6502
  code patches before the list runs (`bytecode.md` section 9: `$98F4`,
  `$93A1`, ...), since those are variables, not constants.
* P4.3 **Key alphabets**: the key table at `$9766` that op 08 compares with
  (`CMP $9766,X` at `$97C7`), the selectable areas each screen sets with op 09,
  the handlers that read `$03` themselves, and the `C`/`B` television key.
  Write `keys.tsv`: per screen, the keys and the handler each selects.
* P4.4 **References in arguments**: which strings, records and tables each op
  list uses (op 18 by address, ops 14/15/1F by list and item through the table
  at `$9F18`). Name each op list, and the 6502 routine that runs it, by the
  strings it prints and the class of its ops. This starts P7.1 and P7.3.

Exit: every executed op list decodes with no unknown op and is claimed as
inline data; `reach.py` continues past op lists; the main screens have key
alphabets in `keys.tsv`; each 6502 routine that runs an op list has the list's
class and strings recorded.

### P5. Timing: baseline and factoring out (section 4)

Done (2026-12-16): see 2026-12-16-eos-p5-timing-plan.md.

* Keys are stamped by the count of key-poll reads (`.pkeys`); all 8 keyed
  recordings replay with the frame hashes of the cycle-stamped run.
* `--fast` and three `--disk-phase` values change no checkpoint in the 8
  recordings (`differ 0`).
* The RNG (op 2F) steps once per call; a key delay shifts its state. Its
  initial state and writers are known (`notes/rng.md`).
* All 104 I/O sites carry a `timing` tag; 7 stepper-phase sites stay `unknown`.
* With `ckpt-exclude.tsv`, a delay of the second key (`delay:37@2`) leaves only
  state bytes; a delay of the first key (`delay:37`) also leaves four scratch
  pages (`00 43 47 4F`) at its first 6-11 checkpoints (`notes/timing.md`,
  section 4).

* P5.1 Write the game-state checkpoint probe (fires at the command-wait loop
  and hashes RAM without the excluded ranges).
* P5.2 Re-record the existing key files as probe-stamped keys.
* P5.3 Run each one cycle-accurate and fast, and compare the checkpoint
  sequences. Tag routines `critical`, `irrelevant` or `unknown`. The way the
  old comparison scripts worked (stream both runs, skip ranges known not to
  matter, report the first difference; section 11) carries over, but it
  compares checkpoint streams, not instruction streams.
* P5.4 Find the RNG and its seed path, and record whether the seed depends on
  timing.

Exit: poll-stamped keys reproduce every recording, and `--fast` and three disk
phases change no checkpoint. From this point, recordings and exploration use
poll-stamped keys (`.pkeys`); `--fast` is not needed (headless runs are about
470 times real time).

### P6. Directed exploration: snapshot, restore, fork

Done (2026-12-16): see 2026-12-16-eos-p6-exploration-plan.md.

* Restore is exact: on `dos33.dsk` the restored frame hashes equal the
  reference at save frames 30, 200, 700 and 1000; on EOS every root's
  checkpoints match (`differ 0`: 22 for main, 514-630 for each mission root).
* `explore.py` gives the same files with `-j 1` and `-j 2` on DOS 3.3 (the test
  uses `-j 2`) and with `-j 1` and `-j 4` on EOS (50 runs from main); a `path`
  replay of node 8 reproduces its state hash.
* Exploration of EOS: 25,025 runs over 8 roots in 5 rounds (12,684 nodes, 8,748
  code keys; round 5 added 0.44 %), and 10,010 forced runs over 39 roots that
  added 5 code keys. Screen ops: 36 and 38 are drawn for the first time; 33, 34
  and 61 run only as handlers. P6 T13 added roots before 44, 6B and 6E and 3
  rounds: 44, 6A, 6B and 6E are now drawn. Exit criterion 5(a) (every screen op
  of `keys.tsv` drawn) is still not met: 33, 34, 61 and 5B are not drawn as
  `D OP 00`.
* Knowledge base: d1 executed bytes 4,986 -> 5,344 and d3 1,512 -> 2,146; the
  `report` code counts are unchanged (24,333 and 14,393), as they come from
  claims. The 9 forced rows in `forces.tsv` are `observed`, and no forced run
  reached `apple2tc`. `coverage.py collect -j` takes 0.075 s an image (was 0.35 s),
  and all 32,974 images in 3 min 12 s at `-j 16`.

Exploration searches game states; it does not try every key sequence.

* P6.1 **Machine-state save and restore** in `lib/a2host`: CPU, main RAM,
  language card, soft switches, disk state (head position, motor, which image
  is in which drive, the nibble position), key latch and cycle count.
  `--snapshot-at` saves part of this, and there is no restore. Add
  `--restore=path` to `a2run` and `save`/`load` tools to `a2mcp`. These are
  options and stay options (section 2).
* P6.2 **Fork explorer** (`tools/re/`). From a snapshot at a command-wait
  point, start one child for each key in the screen's alphabet (P4.3). Run
  each child to the next wait point with poll-stamped keys. Record the new
  blocks it reached and the checkpoint hash. Skip states already seen, and
  expand children that reached new code first. Breadth-first with a depth limit,
  saving coverage after each round. The wait points and the key alphabet are
  inputs, so the explorer works on any game.
* P6.3 **Force states by poking variables.** Where a branch the explorer never
  takes tests a known variable, poke that variable to a value that satisfies
  it (a large balance, the last turn, an event flag) and continue from there.
  This keeps the game state consistent, unlike setting the PC by hand. Use it
  to reach late-game and rare-event code. The state record's layout (P3.4)
  says where most of these variables are.
* P6.4 Write exploration coverage to the knowledge base as `observed` with
  provenance `explore:<snapshot>:<key path>`. **Do not** pass forced-state runs
  to `apple2tc` as `--run-data` for the runnable build: their states are not
  ones the game can reach on its own.

Exit: coverage of the main game overlays and op lists reaches a stated target
(set it after P4.2), and new rounds of exploration find little new code.

### P7. What the code does

Done (2026-12-17): see 2026-12-16-eos-p7-routines-plan.md.

* Every routine in the overlays has a subsystem: `routines.tsv` has 396 rows and
  none is `-` (T17). The subsystem map (`notes/subsystems.md`) cites 205 keys,
  all in `routines.tsv` (T18). The turn, construction, activities, finance,
  setup/storage and services readers each wrote a note.
* Game logic: 132 routines. 36 have no name at `inferred` or better; their notes
  list them as hypotheses. Labels went from 172 to 330, and `vars.tsv` from 52
  to 190 (observed 50). Criterion 4 is not met: the hand check gave 3 of 25
  wrong (limit 2), accepted by the user.
* Results from the readers: quarter end is op 30 and op 60 settles at `$E100`
  (14 steps; tech values match run 8713); HT8, HT10 and HT11 are refuted (T11);
  Space Colony needs 100 cargo modules and at least 40 ore
  (HC27 settled, HC17 refuted); op 5C creates the mission disk, and the mission
  end test is at `$B74B`; loan limit is max(500, profit/5) (HF3).
* Errors fixed: `notes/bytecode.md` section 6 had op 11 kinds 7 and 8 swapped
  (T19). 146 `oplists.tsv` rows have no `list` edge; they are counted and reported.

The rest of this section is the plan as written.

* P7.1 **Label routines from their I/O.** For each routine, record which
  addresses it reads and writes, and propagate the tags up the call graph:
  `$C0Ex` disk, `$C030` sound, `$C000`/`$C010` input, writes to $2000-$5FFF
  graphics, `$C050-$C057` display mode, reads of the signature tables (P3.3).
  The routines with no I/O tag are the game-logic candidates. The `BRK` ops are
  tags too: a routine that runs draw, text or menu ops is presentation, one that
  runs disk or store ops is save/load (P4.1 classes, P4.4). Because the game
  logic is 6502 code (P4), these tags propagate through the 6502 call graph
  like the I/O tags.
* P7.2 **Find variables by diffing RAM.** Compare checkpoint RAM before and
  after single actions (buy a module, launch, end turn). Match changing bytes
  to values on screen, which the font from P2.5 lets us read exactly, and to
  the fields of the state record (P3.4). Record the results in `vars.tsv`.
  Then refine the checkpoint exclusions from P5.1.
* P7.3 **Find routines through strings.** Each message string names the
  routine or op list that prints it, and usually the check before it (for
  example, "insufficient funds" leads to the purchase check). Started in P4.4:
  the op arguments give the string, by address or by list and item, so the link
  from text to the 6502 routine around the `BRK` needs no pointer search
  (P3 found no pointer tables to text).
* P7.4 **Use the manual** (`earth-orbit-stations/eos.pdf`). The rules,
  prices and events it describes are hypotheses to confirm against the code.
  Note any differences. (Appendix A was already used in P3.4.)
* P7.5 **Feed names back into `apple2tc`** with a new `--labels=kb/labels.tsv`
  option (an option; section 2). It could share a parser with `--known-data`
  and `--code-at`. Generated C and listings then use the knowledge-base names,
  and the work becomes a loop: label, regenerate, read, label again. An LLM
  pass can propose names for each routine; each proposed name is a
  `hypothesis` until a probe or a diff confirms it.
* P7.6 Write a subsystem map in `notes/`: input and menus, turn structure,
  economy, construction, events, opponents, scoring, save/load.

Exit: every routine and op list in the game overlays has a subsystem tag, and
the game-logic ones have names that are at least `inferred`.

### P8. High-level hooks

* P8.1 Find the game's own drawing entry points (draw sprite or shape, print
  string, print number, clear or fill area) and put a probe on each that logs
  the call with its arguments, plus the cycle stamp for animation. This log is
  the scene description, and the presentation layer of the C++ version is
  built from it. Largely answered by P3/P4: the `BRK` ops are the game's
  drawing, text and number entry points, and `analysis/interp-read.probe`
  already logs text draws with their arguments. What remains: (a) extend that
  probe to log every draw-class op (P4.1) with its arguments and the cycle
  stamp; (b) find the drawing that does **not** go through `BRK` (the hi-res
  title picture, the sprite sheets and bitmaps of `notes/data.md` section 3,
  and any 6502 routine that writes `$2000-$3FFF` directly; P7.1's graphics tag
  finds them) and hook those entry points the same way.
* P8.2 Do the same for sound: log the routine and its arguments, not speaker
  toggles.
* P8.3 Catalogue each screen: what it draws, which keys it accepts (P4.3),
  where each key goes.

Exit: each screen in the game can be described from its draw-call log without
looking at pixels.

### P9. C++ translation

P9 is a reimplementation of the documented game in C++17, not a translation of
generated C or IR-C. The generated builds stay as differential oracles.
`docs/decompiling/playbook.md` supplies general verification techniques, but
`--extern-routines` and the generated machine model are not retained in the
target. The implementation reads the data definitions and the actual 6502 flow
from P7, then gives the game ordinary domain types and normal C++ control
flow.

The result is a playable `eos-modern` executable linked to the same
`a2host`/`a2io` frame, keyboard and window framework as `a2emu`. The GUI and
console forms use `add_a2_program`, so they link different front ends to the
same C++ engine. A later renderer or game framework replaces the host adapter,
not the rules or `Game` object. The old `eos` and `eos-irc1` targets remain
until P9 exits and are only test oracles after that.

**Inputs and gates.** P9 starts after P8 has a complete `screens.tsv` and a
scene catalogue. The implementation sources are:

* `notes/data.md` and `structs.tsv`/`tables.tsv` for record layouts; the 16 KiB
  saved-state envelope is a 512-byte mission header, 9 x 512-byte planet
  records, 40 x 64-byte modules, 16 x 64-byte technologies, 32 x 16-byte
  shuttle records and 4 x 640-byte player records;
* `notes/setup.md` and `notes/storage.md` for new game, archive, mission,
  player setup, save/load and make-mission-disk flow;
* `notes/turn.md`, `notes/construction.md`, `notes/activities.md`,
  `notes/finance.md` and `notes/services.md` for rules and subsystem flow;
* `notes/rng.md` for the five-byte RNG, seed and transitions;
* `vars.tsv`, `routines.tsv`, `keys.tsv`, `drawops.tsv`, `screens.tsv` and
  `scenes.tsv` for state, entry points, accepted input and presentation;
* `notes/manual-differences.md` for places where the disk is authoritative.

Opaque bytes that P7 has not named stay explicit byte arrays with provenance.
P9 must not invent meanings for planet map cells or unknown module, shuttle and
technology fields. A confidence or evidence problem blocks the one rule that
uses it, not the rest of the port.

#### P9.1: Oracle vectors and a domain-test boundary

* **Artifacts.** `decoded/eos/port/checks/vectors/` (normalized input/output
  fixtures), `decoded/eos/port/checks/state_trace.cpp`, and a short
  `notes/port-gaps.md` in the knowledge base for every required route without
  a usable vector.
* Extend the existing probes to capture the P7 logical inputs and outputs, not
  whole RAM, at stable game boundaries: new game, accepted action, service
  transaction, station edit, computer turn and settlement. Associate each
  vector with a `routines.tsv` key, `confidence`, evidence and the recording or
  exploration path that produced it.
* Capture random state before and after the operation. Capture UI commands
  separately so presentation changes cannot hide a state error.
* Begin with 40 module rows, 16 technology rows, construction classification,
  finance, purchase/research, shuttle/probe, one settlement, and one
  end-of-game case. Add one vector for each branch in a later subsystem before
  that subsystem is accepted.
* Add a normalized checkpoint encoder in the C++ model. It hashes named fields
  in sorted order and deliberately excludes scene, animation and UI-wait state.

Checks:

1. Every fixture records its source path and is byte-stable on a second probe
   run.
2. The same vectors feed the standalone rule checks and the integrated game.
3. Missing or contradictory evidence stops that branch and is written to
   `port-gaps.md`; it is not filled from the generated C or by guesswork.

#### P9.2: C++ engine and embedded-data build

* **Artifacts.**
  * `decoded/eos/port/CMakeLists.txt`;
  * `decoded/eos/port/engine/EosEngine.cpp` implementing the C ABI in
    `apple2tc/a2engine.h`;
  * `decoded/eos/port/data/embed_data.py`;
  * checked-in generated `decoded/eos/port/data/generated/*.hpp`;
  * `decoded/eos/port/checks/data_parity.cpp`.
* The embedder is EOS-specific and lives under `decoded/eos/`, never in
  `tools/`, `lib/`, `include/` or repository-level `tests/`. It uses Python 3.10
  and the standard library only. It reads the fixed disk images through the
  coordinates in `disks.tsv`, `tables.tsv`, `sectors.tsv`, `transforms.tsv`,
  `sigs.tsv` and `strings.tsv`; it emits ordinary `constexpr` C++ arrays and
  records.
* Add one hand-owned KB map, `assets.tsv`, if the final P8 data inventory cannot
  express a graphic, font or raw range. Its columns are
  `asset kind disk track sector offset length transform meaning confidence evidence`.
  It is sorted by asset and is never rewritten by the embedder. The embedder
  fails on an overlap, a hash mismatch or an unsupported transform.
* Include every runtime data set: the three mission sets/archive templates,
  player defaults, module and technology records, planets, shuttle records,
  strings, menus, title/lo-res/hi-res assets, fonts, palette tables and
  unexplained-but-preserved opaque byte ranges. Source coordinates and fixed
  input hashes are comments in the generated files.
* Decode data into semantic C++ types at build time. Numeric fields use
  `std::int32_t` or `std::uint32_t` and ordinary C++ operators. In particular,
  values described as a pair of 16-bit fields in the KB become one normal
  32-bit value in the model. No generated `_imm` type, split-immediate API,
  emulated register or 6502 address survives in game code.
* Add an embedded-data manifest with source hash, generated hash, count and
  decoded round-trip size. The executable has no file open for a `.dsk`, and
  its startup does not depend on the current directory or a disk argument.

Checks:

1. Generate twice with a fixed locale; the second run changes no file.
2. The parity check decodes every generated record and returns every covered
   source byte byte-for-byte. Counts are 9 planets, 40 modules, 16
   technologies, 32 shuttles and 4 players per game state.
3. A mission archive decoded from generated data and one decoded from a disk
   have identical semantic values and the same canonical checkpoint.
4. Build and start `eos-modern-run` with no disk files available. Copy
   protection, RWTS, boot, overlay swapping and disk-swap delay code are
   absent.

#### P9.3: Domain model and shared services

* **Artifacts.** `state/State.hpp`, `state/State.cpp`,
  `state/serialization.cpp`, `model/RecordTypes.hpp`, `model/Money.hpp`,
  `model/Rng.hpp`, and `services/Rules.hpp`.
* `GameState` owns the mission, players, stations, modules, technologies,
  shuttles, probes, accounts, market values, research progress, event state,
  news, score and quarter. Members have names from `vars.tsv`; raw Apple II
  addresses are permitted only in a source-evidence comment.
* Model IDs and indexes are strong C++ enums or small value types. Station
  grids retain the documented 12 x 12 cells and `$64`-style empty state at the
  decoder boundary, then expose named cell states to game code.
* The five-byte RNG is a normal injectable object behind a small `Random`
  interface. The default implementation reproduces P5/P7's state transition.
  Tests and the oracle adapter may supply it; the loop must never advance it
  merely because wall time passed.
* Serialization is explicit and versioned for the normal save interface. It
  does not read or write an emulated disk sector at runtime.
* Shared rule helpers perform bounds, permission, prerequisite, affordability,
  ownership and station-class checks. UI handlers and computer-player code call
  those helpers rather than duplicating rules.

Checks:

1. `static_assert` checks every source record decoder's documented width.
2. Fixed RNG vectors reproduce the observed output and post-call state.
3. A save/load round trip preserves the canonical checkpoint, including all
   opaque arrays.
4. Poisoning one module count, prerequisite or account field is caught by the
   corresponding focused check.

#### P9.4: Rules in dependency order

Implement and accept one vertical subsystem at a time. Each commit contains
the production code, its vector cases and no unrelated UI.

1. **Finance and economy.** Banks, loans, cash, trade/gifts, profit, module and
   service prices, charges and the observed loan limit. This is first because
   it is the purest P7 slice and other slices consume it.
2. **Construction.** Select station, inspect/modify a cell, rotate and place a
   module, maintain active-module counts, classify a station, and account for
   cargo delivery. Preserve the "count an anchor once", inactive-module and
   Shuttle Port weighting rules from `construction.md`.
3. **Activities.** Commerce and charging, research, probes, shuttle construction
   and launch, mission loading, delivery and loss. These services call the
   finance and construction helpers.
4. **Settlement and services.** Implement the ordered settlement steps: account
   updates, station effects, score and technology progress, research, upkeep,
   price changes, deliveries and news. This is a single `settleQuarter` call
   whose substeps are named methods.
5. **Computer players and events.** Reimplement the decision policy separately
   from legal-action helpers. Computer turns use the same purchase, build,
   launch and settlement paths as the human. Event resolution takes the
   injected RNG and returns state changes plus news.
6. **Scoring and mission end.** Space-colony and other mission conditions,
   limited-quarter ends, bankruptcy/elimination and winner/news results use
   constants from the embedded mission records.

* **Artifacts.** One directory per subsystem under `decoded/eos/port/game/`:
  `finance/`, `construction/`, `activities/`, `settlement/`, `opponents/`,
  `events/` and `scoring/`. A subsystem does not read another subsystem's
  private fields; only `GameState` accessors and service calls cross a
  boundary.

Checks:

1. Each accepted vector names the original routine and the C++ test.
2. Every input branch changes the canonical state or rejected action exactly
   as the oracle vector. A changed screen is not accepted as the explanation
   for a state mismatch.
3. A complete settlement has 14 ordered, named effects matching the observed
   quarter and updates at the same final checkpoint.
4. The AI path and the human path have the same legal-action preconditions.
   Differential tests cover each mission's AI entry at least once.

#### P9.5: Game controller, setup and persistence flow

* **Artifacts.** `game/Game.hpp`, `game/Game.cpp`, `game/Controller.hpp`,
  `game/Setup.cpp`, `game/Turn.cpp` and `checks/flow.cpp`.
* `Game` is the only owner of mutable `GameState`. Its public commands are
  domain actions, not Apple II op numbers. Screens submit commands; computer
  players call the same commands through a controller.
* Reproduce the actual flow:
  1. title/color choice and Start/New Game;
  2. choose an embedded mission/archive record;
  3. initialize mission and player state and present player setup;
  4. run the initial quarter setup chain;
  5. wait for a player command;
  6. process legal human actions;
  7. Next Quarter runs each computer player, writes the completed player
     results, invokes settlement, checks mission end, and returns to Players or
     to the end/news screen.
* Load, save and restart are controller operations using embedded defaults and
  the versioned serializer. Archive selection and mission creation never
  become disk-controller calls.
* Keep phase transitions explicit (`Title`, `MissionChoice`, `PlayerSetup`,
  `PlayerTurn`, `ComputerTurn`, `Settlement`, `MissionEnd`). Hidden fall-through
  control flow from a BRK list is not carried into C++.

Checks:

1. A flow replay of all eight `.pkeys` recordings reaches the same logical
   screen/action sequence, allowing only normalized UI redraws.
2. Every one of the 12 P8 forced screen routes reaches its target from a
   legal state or is documented as an oracle-only path.
3. New game from the same mission, player choices and RNG seed produces the
   same canonical checkpoint on two runs.
4. Next Quarter produces the same post-settlement checkpoint as the per-module
   vectors; it does not rely on an input wait or a wall-clock delay to order
   computation.

#### P9.6: narrow host/ops interface and presentation

* **Artifacts.** `host/Host.hpp`, `host/Scene.hpp`, `host/Key.hpp`,
  `host/A2Host.cpp`, `host/A2HostRenderer.cpp`, and `checks/scenes.cpp`.
* `Host` is the only replaceable boundary. It is small: poll a named key or
  command, send a sequence of typed scene calls, present a completed scene,
  request a UI timer, play a named sound, and save/load a state blob. It has no
  CPU, disk, RAM address, overlay ID or Apple II register.
* Scene calls are normalized from `drawops.tsv` and the final screen catalogue:
  clear/fill rectangle, draw embedded shape, text, number, select/menu slot,
  tone or tune, and switch screen. Their data arguments use IDs and C++ values.
  Original op bytes are used only in the P8-to-C++ comparison adapter.
* The first implementation, `A2Host`, adapts scene calls to text/hi-res buffers
  owned by the C++ engine and reads keyboard state through `a2io`. It supplies
  the `get_text_page` and `get_hires_page` pages that the existing a2host
  renderer expects. A future native host implements the same interface without
  changing a rule or controller class.
* `EosEngine::run_emulated` performs event-driven C++ work and advances only UI
  timers. It does not burn a 6502 cycle budget on game computation, loader
  work, disk reads, animation delay loops or key-poll loops. Pauses and title,
  tone and screen-animation timing remain where visible presentation requires
  them and are measured in a dedicated UI clock.

Checks:

1. A capture host records the same semantic scenes and slot choices as
   `scenes.tsv` for the 8 recordings and 12 forced routes. Frame and cycle
   counts are absent from equality.
2. An immediate/no-animation host completes the same actions and produces the
   same game-state checkpoints as a normal timing host.
3. Holding `run_emulated` long enough never advances RNG, research, events or a
   quarter unless an accepted game command occurs.
4. The `A2Host` adapter is the only file below `decoded/eos/port/` that includes
   Apple II/a2io presentation types. No host code is included by rule classes.

#### P9.7: CMake integration, end-to-end checks and retirement

* Add `eos-modern` (window) and `eos-modern-run` (console) through
  `add_a2_program`; both link `a2host`/`a2io`, but not `engine6502`. The original
  generated targets stay unchanged and build alongside them.
* Focused CMake check targets are `eos-data-check`, `eos-rules-check`,
  `eos-flow-check` and `eos-scene-check`. They live under
  `decoded/eos/port/checks/`, contain the game-specific fixtures, and run from
  the repository build directory without source-tree disk paths.
* Run the original game and the C++ game from identical mission state, key
  actions and RNG state. Compare canonical checkpoints at every command wait.
  At a mismatch, first report the subsystem and field, then its original
  routine/vector evidence; do not fall back to matching a whole frame.
* Compare scene command streams independently. Exact Apple II frame hashes and
  6502 cycle stamps are not acceptance criteria. UI content and transitions
  are; game-state transitions and action legality are.
* Run the data, rule, flow and scene checks separately, plus one end-to-end
  console replay. The repository suite remains green, and the old generated
  oracle's focused EOS replay remains byte-stable.
* Update `decoded/eos/README.md` only after the new target works: the C++ game
  starts without `.dsk` arguments; generated/oracle regeneration instructions
  move into a clearly labelled verification section.

Exit:

1. `eos-modern` and `eos-modern-run` build from C++17 and link to
   `a2host`/`a2io` without `engine6502`.
2. No runtime file access opens a `.dsk`; all mission, table, text and graphic
   data used by the game is checked-in C++ generated from the fixed inputs.
3. Every embedded row passes byte round-trip and manifest checks; a second
   generation run is clean.
4. The eight recordings, the 12 P8 forced scene routes and every focused rule
   vector have matching canonical state and semantic scene results.
5. The complete new-game, setup, human turn, computer turn, settlement,
   mission-end, save/load and restart flows run with no 6502 computation or
   CPU-speed wait loops.
6. Copy protection, boot, RWTS and disk/overlay swapping have no implementation
   in the port. Only visible UI timing remains, and removing that timing does
   not change the canonical state sequence.

## 6. Order and dependencies

```
P0 -> P1 -> P2 -> P3 -> P4 ---------+----> P7 -> P8 -> P9
             |                      v      ^
             +-------> P5 -------> P6 -----+
```

P1 comes first because it is cheap, it removes the boot sequence from scope,
and every later step works in overlays. P3 and P4 come before exploration
because the explorer needs each screen's key alphabet (P4.3: a key table
compared by the menu op, plus each screen's selectable areas), and P4 needs the
op lengths, strings and records of P3. P5
(timing) depends on nothing after P2 and can run in parallel with P3 and P4.
P6.1 (save and restore) is the largest piece of new tooling and can also start
in parallel, because it does not depend on any EOS findings.

Phase numbers changed on 2026-12-15, when P3 and P4 were added: the old P3-P7
are now P5-P9 (old P3.x is P5.x, P4.x is P6.x, P5.x is P7.x, P6.x is P8.x, P7.x
is P9.x). The plans of P0-P2 use the old numbers.

## 7. Static tracing: when "both arms" and "fall through" are wrong

The 6502 has no branch-always instruction (the 65C02 added `BRA`), and `JMP`
takes three bytes against a branch's two. Programmers therefore wrote
unconditional jumps as conditional branches whose flag was already known. When
static tracing follows the "not taken" arm of such a branch, it decodes data
as code, and the result looks plausible because most bytes are legal opcodes.
Code that was executed is not affected: these cases only matter for the
reachable-but-never-executed blocks in P2.2 and P2.4.

The reachability report in P2.2 needs a small **known-flags analysis**: within
a block, carry each flag's known value forward from the instructions that set
it. A branch whose condition is already decided has one successor.

| Pattern | Flag known | Branch that always goes |
| --- | --- | --- |
| `CLC` / `SEC` then `BCC` / `BCS` | C | The matching one |
| `CLV` then `BVC` | V | `BVC` (a common `BRA` substitute) |
| `LDA/LDX/LDY #imm`, then `BNE`/`BEQ`/`BPL`/`BMI` | Z, N from the immediate value | Decided by the value |
| `INX`/`DEX`/`INY`/`DEY`/`TAX`/`TXA` etc. where the register value is known | Z, N | Decided by the value |
| `ORA #$80` then `BMI`; `AND #$00` then `BEQ` | N or Z | Decided |
| `BIT` of a byte with a known constant | N, V | Decided |
| `CMP #imm` with a known register value | C, Z, N | Decided |

Related cases where "the next byte is the next instruction" is also wrong:

* **A flag set by the callee.** `JSR sub` then `BCS err`, where `sub` always
  returns with carry set or clear. The analysis needs a per-routine summary of
  the flag values it returns. Without one, mark the arm `unknown`; do not
  claim it.
* **Skip-byte tricks.** `$2C` (`BIT abs`) or `$24` (`BIT zp`) used as a
  one-byte prefix that hides the next two bytes (or one byte), so that several
  entry points share one tail. This makes overlapping instruction streams,
  which `Disas` already handles for executed code (`Disas.cpp`, the
  overlapping fall-through comment).
* **Inline data after `JSR`.** The callee pops its return address, reads the
  data after the call and returns past it. `--inline-str` covers
  NUL-terminated strings. EOS needs `--ret-addr`, which suggests it uses
  return-address tricks, so other inline data formats are likely. P2.2 should
  detect callees that pull and push the return address (`PLA`/`PLA` ...
  `PHA`/`PHA`, or `TSX` then indexed stack reads) and stop at the call site.
* **`RTS` and `RTI` used as jumps** (push an address, then `RTS`). This is a
  dispatch, not a return (P2.3).
* **Self-modifying code.** An operand changed at run time (`STA` into the
  instruction stream). The static target is only what the bytes held when the
  snapshot was taken. Check with `memoryWritability` and the recorded
  generations.
* **Routines that never return**, such as a fatal-error or restart routine.
  The bytes after the `JSR` are not code.

In each case the report's rule is the same: **if the tracer cannot prove a
successor, it marks the bytes `unknown` and does not claim them as code.** A
wrong code claim is worse than an unclaimed byte, because it hides data from
the P2.5 detectors.

## 8. Pitfalls already known (general)

* A key delivered as type-ahead never reaches a program that polls `$C000`
  without clearing the strobe (`docs/neptune.md`). Exploration must use
  key-press delivery.
* `CYCLES` is emitted once per basic block in generated code. A probe at an
  address that is not a block head fires in `a2run` but not in generated C
  (`docs/probes.md`). Use `@file` install sets for comparisons between the two.
* Programs that read return addresses off the stack need `--ret-addr` at
  `-O2`/`-O3`.

## 9. Open questions

* Does EOS pack or compress its overlays or text? Partly answered: the text
  is not packed (it is plain ASCII on the disks, P3 planning probes), and
  `$9600-$9FFF` is stored with a counter-XOR on its even bytes (P2). P3.7 sorts
  the sectors still unexplained, which is where any packed data would be.
* Saved games: where are they stored, and in what format? A saved-game file
  that we decode and edit would be another way into late-game states,
  alongside P6.3. The d2 archive holds seven records in the format of the
  game-state record (P3.4), so the save format is probably that record.
* Where to set the P6 coverage target: decide after P4.2 shows how much code
  and bytecode static analysis alone reaches.

## 10. Not decided here

* Whether `tools/re/` scripts are Python (like the audited scripts) or C++
  inside `a2host`. Python fits analysis of snapshots and probe output; anything
  that runs inside the emulator loop (P6.1, the probes) is C.

## 11. Audit of the scripts in `/home/ubuntu/eos`

These scripts were written before `a2run`, probes and run-data recordings
existed. They read two trace formats that this plan no longer produces:

* **CSV traces from gssquared** (`/home/ubuntu/eos/gssquared`, an external
  emulator), one row per instruction with the header
  `cycle,opcode,operand,a,x,y,sp,pc,status,effective_address,data,disassembly`.
  Examples: `trace_3.csv` (818 MB) and `trace_4.csv`.
* **Text traces from instrumented `a2emu`/`apple2tc`.** The register lines
  (`FA62: A=00 X=00 ... PC=FA62`) still match what `--trace` prints when
  emulator debug output is on. The other records do not: `read_nibble : ...
  byte 0x..` (the `printf` in `lib/a2io/disk2.c` is commented out), and the
  store records `STA at $XXXX: ..`, `addr=..., data=..` and `s_a:` come from
  instrumentation that has been removed. Scripts that depend on these records
  cannot run on current output.

The addresses `$C65E-$C6F8` and `$C6E6` that several scripts use appear to be
in the slot 6 Disk II boot ROM (`$C600` page). So that work checked the
**first** boot stage, not the EA RWTS.

| Script | What it does | Input | Verdict |
| --- | --- | --- | --- |
| `find_store_range.py` | Lists stores into an address range. Rebuilds sector identity from the `$C0EC` nibble stream (4-and-4 address field, 6-and-2 data) and tags each store with the sector being read. Renders large groups of stores into `$2000-$3FFF` as HGR PNGs. | CSV, or text with the removed store and nibble records | **Port the ideas.** The PNG rendering goes to the P2.5 viewer, reading snapshots. The sector tagging is the P1.2 algorithm, reading probe output. Its 6-and-2 decoder is the reference for checks. |
| `compare_loaded_memory.py` | Builds the final memory image written by each outer call of the sector loader, and compares two traces. | CSV and text (removed store records) | **Port the idea.** "Final image per loader call" is P1.2. |
| `decode_lookup_table.py` | Rebuilds the table read by one PC from the effective addresses and values in a trace (for example, the denibble table at `$0A80` read by `$0951`). | CSV | **Port as a general probe** (P2.5): record `(EA, value)` at a PC. |
| `decodeSector.py` | Standalone 6-and-2 decode of hard-coded sample sectors (DOS 3.3 T0S0 and one EOS sector). | None (data inside the script) | **Keep as reference.** Its sample sectors could become test vectors for the P1 checks. `.dsk` images are already decoded, so the main approach does not need it. |
| `trace_to_asm_listing.py` | CSV to assembly listing with branch labels. Splits the run into code "generations" where code is overwritten, writes a `.b33` per generation, and tracks language-card switch events. It produced the current EOS stub `.b33`. | CSV | **Retire.** `apple2tc` generation planning and P2.1 snapshots replace it. Keep its generation-boundary rule as a reference for P2.1. |
| `compare_traces.py`, `compare_pc_first_mismatch.py`, `compare_pc_trace_runs.py`, `compare_c6e6_stores.py`, `check_effective_address_data_consistency.py`, `filter_boring_ranges.py` | Compare gssquared and a2emu runs: register streams, first PC difference, sparse block-entry lists against full streams with cycle differences, disk-decode stores and `$C080-$C08F` data consistency. `filter_boring_ranges.py` removes ROM wait loops (`$FCA8-$FCB3`, `$FD0C-$FD3C`) from CSVs. | CSV and text | **Retire.** They checked the boot and disk emulation against another emulator, and that work is done: EOS boots. Their method (stream both, skip ranges that do not matter, report the first difference) carries over to P5.3 as a comparison of checkpoint streams. |
| `trace_parsing.py` | Shared streaming parsers for the formats above. | Both | **Retire with its users.** Write new parsers for probe output, in `tools/re/`. |
| `test_*.py` | Unit tests for the four scripts above. | Built-in data | Retire with the scripts they test. Copy the test layout (small CSV-style data built in the test) for the new `tools/re/` scripts. |

Other files there: the `scratch_*` files, `trace_*.lst`, `a2emu_9.txt` (1.3 GB)
and the generation `.b33` blocks are output of the scripts above or of earlier
sessions, and nothing in this plan needs them. `track_test.cpp` and `dsk2nib`
were not audited.

Nothing is deleted as part of this plan. "Retire" means the plan does not
build on the script.

## 12. Finding data without reading the code (general)

Techniques for finding text, tables and records directly in the bytes, before
the code that uses them is understood. They apply to any Apple II program; the
EOS results in brackets are from the P3 planning probes (2026-12-15) and say
which assumptions held.

* **Scan the disk images, not only RAM.** Knowledge is keyed by disk
  coordinate anyway, and a `.dsk` holds the decoded sectors, so text, records
  and known tables can be found with no load map. RAM addresses are needed only
  to find references to them.
* **Text comes in several encodings; try all of them.** High-bit ASCII
  (`$C1` for `A`, `$8D` for return) is the Apple II default, but programs also
  use plain ASCII, the last character with bit 7 set, a length byte in front,
  a `$00` terminator, or delimited lists. Masking with `& $7F` and looking for
  runs finds the first kind only. [EOS: game text is plain low ASCII,
  length-prefixed or in `*`-terminated menu lists; only the boot messages are
  high-bit.] A letter count is not enough to call bytes text: runs of one
  letter (`dddd`) and code bytes pass it. Use a word test (distinct letters,
  repeats, vowel share).
* **Search for values you already know.** A manual, a screen or a strategy
  guide gives numbers (prices, stats, names). Search them as a sequence, in
  several encodings (byte, signed byte, 16-bit little- and **big-endian**, BCD),
  scales (×1, ×10, ×100) and strides (consecutive, or one field per fixed-size
  record). The distance between two hits is the record size, and the record
  around them shows the other fields. [EOS: the module costs of the manual
  appear as big-endian ×10 values at offset `$1E` of 64-byte records.]
* **Pointer tables, and why to distrust them.** 6502 programs often split a
  table of addresses into a low-byte array and a high-byte array
  (`LDA lo,X` / `LDA hi,X`), usually adjacent, rather than storing words. A
  scanner that accepts any pair of arrays whose values look like addresses
  finds "tables" in zero page, the stack, the screen and fill bytes [EOS, P2:
  every `ptrtab` claim in the hand check was wrong]. Accept a table only if its
  entries hit **known targets** (string starts, record starts, code starts), or
  if code indexes both halves with the same register. Also expect no pointers
  at all: lists and record arrays are often addressed by an item number.
* **Signature tables.** Some tables are the same in every program: the hi-res
  row addresses (high bytes cycling `$20 $24 ... $3C`, low bytes `$00`×8,
  `$80`×8, ...), the text-screen row addresses, divide and modulo by 7 (for 7
  pixels per byte), pixel masks, the 6-and-2 nibble tables, powers of ten for
  number printing. Accept partial runs: a program may store only the rows it
  needs [EOS: a 128-entry high-byte table, and a `floor(2x/7)` table for
  double-width pixels]. The code that reads a signature table is the graphics,
  disk or number-printing layer, which separates it from the game logic.
* **Zero-page pointers.** Indirect addressing (`(zp),Y`, `(zp,X)`) works only
  through zero page, so a histogram of the zero-page addresses used that way by
  executed code names the program's main pointers in a few lines: an
  interpreter's instruction pointer, the current record, the string pointer,
  the screen row. Where those pointers are written shows how the program moves
  through memory. [EOS: `$E0/$E1` is the bytecode pointer of the `BRK`
  interpreter.]
* **Packed data.** Sectors that nothing explains: measure them (entropy, the
  longest run, separate statistics for even and odd bytes) before reading them.
  High entropy suggests packing; look for an escape byte followed by a count
  and a value (run-length), bytes `$80-$FF` standing for words inside text
  with a word table nearby (tokens), or a small table of common letters
  (bit-packed text). Hi-res pictures are 8 KB with many `$00`, `$7F`, `$80`,
  `$FF` bytes; render them. Different statistics for even and odd bytes point
  at a transform applied to every other byte [EOS: `$9600-$9FFF` has its even
  bytes XORed with a counter].
* **Interpreters: measure at the dispatcher.** If the program runs bytecode,
  a probe where the dispatcher returns from each op (logging the op, its
  address and how far the pointer moved) gives every op's length and shows
  which ops change the flow, before any op routine is read.
