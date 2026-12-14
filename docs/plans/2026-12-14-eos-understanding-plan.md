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
  drawing and text routines are hooked at their entry points (P6). The result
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
  `Eos_arch.nib`, `Eos_miss.nib`) and the **manual (`eos.pdf`)**, used in P5.4.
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
counters that only animation and sound use. P5 refines the exclusions as the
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

Each phase has an exit criterion. Phases P2-P4 can overlap once P1 is done.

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

* P1.0 **Match RAM against the disks (no tracing).** Take RAM snapshots after
  the loads finish (P2.1), cut them into 256-byte pages, and look each page up
  among the 1,680 sectors by content hash. Allow both sector orders
  (DOS-order logical and physical) and a byte offset within the page. This
  finds most of the map directly. It misses only data the loader changes
  after reading it (an `EOR` mask, a partial sector, unpacking), and those
  pages are left for P1.1.
* P1.1 **Find the loader by its access pattern.** A sector read looks the same
  in any Apple II program: a loop polling `$C08C,X` (X = slot × 16, so `$C0EC`
  for slot 6) until bit 7 is set, address-field markers (`D5 AA 96`), then
  data-field markers (`D5 AA AD`), then a denibble-table lookup and a store
  into a buffer. The track is moved through `$C080-$C087,X`. Write one general
  probe script that finds these in any program. It reports the seek routine,
  the read routine, the address of the buffer store, and the variables that
  hold the requested track and sector, and it makes no assumption about the
  slot or about EOS addresses.
* P1.2 **Then follow the bytes to their final place.** Log
  `(track, sector, buffer address, cycle)` at the buffer store. Then log every
  later move out of the buffer (the first store whose source is a buffer byte)
  until each byte reaches its final address. The *final* memory writes are the
  result. `compare_loaded_memory.py` and the sector attribution in
  `find_store_range.py` already prototype this on CSV traces (section 11); the
  general version reads probe output.
* P1.3 Run P1.0 to P1.2 over every existing recording (`eos.keys`,
  `eos_menu_*.keys`, `eos_no_color_bw_select`) and write `loads.tsv`. Use
  P1.0 and P1.2 to check each other: a page found both ways must agree.
* P1.4 Fill `sectors.tsv` from the load map. Name each load sequence as an
  overlay (the RAM range it fills, and when). Sectors that no recording reads
  stay `unread`.
* P1.5 Write `notes/boot.md`: the boot stages, which sectors each stage loads,
  where they go, and which disk swaps happen when. This is everything the C++
  needs about loading, which is to say almost nothing.

Decoding nibbles (`decodeSector.py`, `decode_lookup_table.py`) is only for
the boot stages that run before any `.dsk` content is in RAM, and for checking
results. It is not part of the main approach.

Exit: every sector in the existing recordings is attributed to an overlay, and
the `unread` list is known and sized.

### P2. Overlay images and static analysis

* P2.1 Dump an overlay image at the end of each load sequence (main RAM and
  the language-card banks), with `--snapshot-at` or a probe. Deduplicate by
  content hash into `overlays.tsv`. This replaces the generation-splitting in
  `trace_to_asm_listing.py`, which did the same thing from CSV traces.
* P2.2 **Static reachability**, as an `apple2tc` report option. For each
  overlay, start from every recorded entry point and follow both arms of every
  branch. Report the blocks that are reachable but never executed, sorted by
  size. Section 7 lists the cases where "follow both arms" is wrong; the
  report must handle them.
* P2.3 **Dispatch tables.** Detect `JMP (ind)` targets, the push-address-minus-1
  then `RTS` idiom, low/high address table pairs that point into code, and
  `CMP #imm / BEQ` chains after a `$C000` read. The last also gives the
  **key alphabet** of each screen, which P4 needs.
* P2.4 **Scan the gaps.** For bytes not yet claimed, try decoding at each
  offset and score candidates by cross-references (a `JSR`/`JMP` or a pointer
  table entry pointing at it, a pointer-minus-1, use of variables already
  known, calls to routines already known, ending in `RTS`/`JMP`). Do not score
  by run length alone: 151 of the 256 opcodes are legal, so data often decodes
  into long plausible runs. Results go in as `inferred`.
* P2.5 **Find the data.** Strings (high-bit ASCII, and any packed encoding the
  print routine shows), the font (bitmaps that the text routine indexes),
  sprites and shape tables, pointer tables, and music data. Make a viewer that
  renders a byte range as text, 7-bit HGR bitmaps at several widths, and a hex
  dump, so a person can confirm each one quickly. Start from the HGR-to-PNG
  code in `find_store_range.py` (`render_hires_page`, `write_png`), taking
  input from snapshots instead of CSV store streams. A general version of
  `decode_lookup_table.py` (rebuild a table from the reads one instruction
  makes, by recording `(effective address, value)` with a probe) finds tables
  that have no pointer to them.
* P2.6 Coverage report for each overlay: observed, static, inferred and
  unclaimed bytes.

Exit: the coverage report exists, and most bytes in each overlay are claimed.
The unclaimed remainder is listed for P4 or for a person to look at.

### P3. Timing: baseline and factoring out (section 4)

* P3.1 Write the game-state checkpoint probe (fires at the command-wait loop
  and hashes RAM without the excluded ranges).
* P3.2 Re-record the existing key files as probe-stamped keys.
* P3.3 Run each one cycle-accurate and fast, and compare the checkpoint
  sequences. Tag routines `critical`, `irrelevant` or `unknown`. The way the
  old comparison scripts worked (stream both runs, skip ranges known not to
  matter, report the first difference; section 11) carries over, but it
  compares checkpoint streams, not instruction streams.
* P3.4 Find the RNG and its seed path, and record whether the seed depends on
  timing.

Exit: fast mode reproduces the cycle-accurate checkpoint sequence for every
recording, with any exceptions explained. From this point, exploration runs in
fast mode.

### P4. Directed exploration: snapshot, restore, fork

Exploration searches game states; it does not try every key sequence.

* P4.1 **Machine-state save and restore** in `lib/a2host`: CPU, main RAM,
  language card, soft switches, disk state (head position, motor, which image
  is in which drive, the nibble position), key latch and cycle count.
  `--snapshot-at` saves part of this, and there is no restore. Add
  `--restore=path` to `a2run` and `save`/`load` tools to `a2mcp`. These are
  options and stay options (section 2).
* P4.2 **Fork explorer** (`tools/re/`). From a snapshot at a command-wait
  point, start one child for each key in the screen's alphabet (P2.3). Run
  each child to the next wait point in fast mode. Record the new blocks it
  reached and the checkpoint hash. Skip states already seen, and expand
  children that reached new code first. Breadth-first with a depth limit,
  saving coverage after each round. The wait points and the key alphabet are
  inputs, so the explorer works on any game.
* P4.3 **Force states by poking variables.** Where a branch the explorer never
  takes tests a known variable, poke that variable to a value that satisfies
  it (a large balance, the last turn, an event flag) and continue from there.
  This keeps the game state consistent, unlike setting the PC by hand. Use it
  to reach late-game and rare-event code.
* P4.4 Write exploration coverage to the knowledge base as `observed` with
  provenance `explore:<snapshot>:<key path>`. **Do not** pass forced-state runs
  to `apple2tc` as `--run-data` for the runnable build: their states are not
  ones the game can reach on its own.

Exit: coverage of the main game overlays reaches a stated target (set it after
P2.6), and new rounds of exploration find little new code.

### P5. What the code does

* P5.1 **Label routines from their I/O.** For each routine, record which
  addresses it reads and writes, and propagate the tags up the call graph:
  `$C0Ex` disk, `$C030` sound, `$C000`/`$C010` input, writes to $2000-$5FFF
  graphics, `$C050-$C057` display mode. The routines with no I/O tag are the
  game-logic candidates.
* P5.2 **Find variables by diffing RAM.** Compare checkpoint RAM before and
  after single actions (buy a module, launch, end turn). Match changing bytes
  to values on screen, which the font from P2.5 lets us read exactly. Record
  the results in `vars.tsv`. Then refine the checkpoint exclusions from P3.1.
* P5.3 **Find routines through strings.** Each message string names the
  routine that prints it, and usually the check before it (for example,
  "insufficient funds" leads to the purchase check).
* P5.4 **Use the manual** (`earth-orbit-stations/eos.pdf`). The rules,
  prices and events it describes are hypotheses to confirm against the code.
  Note any differences.
* P5.5 **Feed names back into `apple2tc`** with a new `--labels=kb/labels.tsv`
  option (an option; section 2). It could share a parser with `--known-data`
  and `--code-at`. Generated C and listings then use the knowledge-base names,
  and the work becomes a loop: label, regenerate, read, label again. An LLM
  pass can propose names for each routine; each proposed name is a
  `hypothesis` until a probe or a diff confirms it.
* P5.6 Write a subsystem map in `notes/`: input and menus, turn structure,
  economy, construction, events, opponents, scoring, save/load.

Exit: every routine in the game overlays has a subsystem tag, and the
game-logic routines have names that are at least `inferred`.

### P6. High-level hooks

* P6.1 Find the game's own drawing entry points (draw sprite or shape, print
  string, print number, clear or fill area) and put a probe on each that logs
  the call with its arguments, plus the cycle stamp for animation. This log is
  the scene description, and the presentation layer of the C++ version is
  built from it.
* P6.2 Do the same for sound: log the routine and its arguments, not speaker
  toggles.
* P6.3 Catalogue each screen: what it draws, which keys it accepts (P2.3),
  where each key goes.

Exit: each screen in the game can be described from its draw-call log without
looking at pixels.

### P7. C++ translation

* P7.1 **Collect test vectors.** For a game-logic routine, put probes at entry
  and exit. At entry, save the RAM bytes the routine reads (from P5.1). At
  exit, save what it changed. Collect from recordings and from exploration
  (P4). Each pair is a unit test for the C++ version.
* P7.2 **Translate one routine at a time.** Follow
  `docs/decompiling/playbook.md`, sections 4-6, only for the game-logic core.
  Swap routines for C++ with `--extern-routines`, so the game keeps running in
  its original shell while the logic moves out. Start with the economy, which
  is pure computation and easy to test with P7.1 vectors, then events, then
  the opponents.
* P7.3 **Target structure:**
  * a `GameState` struct with fields from `vars.tsv` (no raw addresses);
  * pure rule functions (`economyTick`, `resolveEvents`, `opponentTurn`, and so
    on) that take a caller-supplied RNG (section 4);
  * screens and UI built on a small platform interface: input, the draw calls
    from P6, sound, and saving;
  * data tables (prices, module definitions, text, graphics) **generated as
    headers by a tool that reads the disk images and the knowledge base**,
    never copied by hand. When a table's meaning changes in the knowledge
    base, its header is regenerated.
* P7.4 **Check at the game-state level.** Exact frames are not required. The
  C++ rules, given the same starting state, actions and RNG seed, must produce
  the same checkpoint sequence as the oracle.

Exit: a turn-by-turn C++ game model that matches the oracle's checkpoints over
the recorded and explored games, with no Apple II code in its game logic.

## 6. Order and dependencies

```
P0 -> P1 -> P2 ----------> P5 -> P6 -> P7
            |               ^
            +-> P3 -> P4 ---+
```

P1 comes first because it is cheap, it removes the boot sequence from scope,
and every later step works in overlays. Of P1, P1.0 (matching RAM against the
disks) needs only snapshots and should be tried first. P4.1 (save and restore)
is the largest piece of new tooling and can start in parallel with P2, because
it does not depend on any EOS findings.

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

* Does EOS pack or compress its overlays or text? P1.0 answers this: pages that
  do not match any sector are either packed or changed after loading. If it
  does, P1.2 needs a probe at the unpacking step, and those bytes are keyed by
  overlay content hash (section 3, rule 1).
* Saved games: where are they stored, and in what format? A saved-game file
  that we decode and edit would be another way into late-game states,
  alongside P4.3.
* Where to set the P4 coverage target: decide after P2.6 shows how much code
  static analysis alone reaches.

## 10. Not decided here

* Whether `tools/re/` scripts are Python (like the audited scripts) or C++
  inside `a2host`. Python fits analysis of snapshots and probe output; anything
  that runs inside the emulator loop (P4.1, the probes) is C.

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
| `compare_traces.py`, `compare_pc_first_mismatch.py`, `compare_pc_trace_runs.py`, `compare_c6e6_stores.py`, `check_effective_address_data_consistency.py`, `filter_boring_ranges.py` | Compare gssquared and a2emu runs: register streams, first PC difference, sparse block-entry lists against full streams with cycle differences, disk-decode stores and `$C080-$C08F` data consistency. `filter_boring_ranges.py` removes ROM wait loops (`$FCA8-$FCB3`, `$FD0C-$FD3C`) from CSVs. | CSV and text | **Retire.** They checked the boot and disk emulation against another emulator, and that work is done: EOS boots. Their method (stream both, skip ranges that do not matter, report the first difference) carries over to P3.3 as a comparison of checkpoint streams. |
| `trace_parsing.py` | Shared streaming parsers for the formats above. | Both | **Retire with its users.** Write new parsers for probe output, in `tools/re/`. |
| `test_*.py` | Unit tests for the four scripts above. | Built-in data | Retire with the scripts they test. Copy the test layout (small CSV-style data built in the test) for the new `tools/re/` scripts. |

Other files there: the `scratch_*` files, `trace_*.lst`, `a2emu_9.txt` (1.3 GB)
and the generation `.b33` blocks are output of the scripts above or of earlier
sessions, and nothing in this plan needs them. `track_test.cpp` and `dsk2nib`
were not audited.

Nothing is deleted as part of this plan. "Retire" means the plan does not
build on the script.
