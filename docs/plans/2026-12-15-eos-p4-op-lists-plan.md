# P4: op lists, screens and keys (detailed steps)

Status (2026-12-15): closed; see section 7, Results.

This expands phase P4 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) (P4 as revised
after P3 T20) and follows [P3](2026-12-15-eos-p3-data-text-tables-plan.md).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent the rules of section 2, its own task section
and the files its task lists under *Reads*, and nothing else. Each task names
the smallest model that fits it. The P3 plan was about 1,500 lines and every
subagent read most of it; most of a subagent's tokens went on that.

## 0. What P3 found that shapes P4

* The `BRK` ops are a library of service calls, not a VM that holds the game
  logic. A list is `BRK op args op args ... FF`; every op has a fixed length
  (84 traced ops, `ops.tsv`); no op moves the bytecode pointer; every decision
  is 6502 code between lists (`notes/bytecode.md` sections 1-3).
* `reach.py` stops at every `BRK` today. The code after a list is claimed only
  where it ran (`notes/code-map.md` section 3). `--inline-call` cannot describe
  a list: it is not a JSR and its length is not fixed.
* 6502 code often stores into a list's arguments just before it runs.
* The keys are fixed (a 12-byte table at `$9766`, compared in op 08); a
  screen's choices are its slots (op 09) and the handler op each slot runs.
* `eos_menu_0.keys` now selects the first mission and has never been run; the
  old results under that name were relabelled `eos_menu_1`.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Preparation (work directory, worktrees) | coordinator | - | 1 |
| T1 | Re-run `eos_menu_0` (P4.0) | haiku | T0 | 1 |
| T2 | `oplist.py decode` and `scan` | haiku | T0 | 1 |
| T5 | Op catalogue: classes, untraced ops | sonnet | T0 | 1 |
| T6 | Screens, slots and keys | sonnet | T0 | 1 |
| T7 | Disk and store ops | sonnet | T0 | 1 |
| T3 | `reach.py --oplists`, `coverage.py` kinds | haiku | T2 | 2 |
| T4 | `oplist.py patches` | haiku | T2 | 2 |
| T8 | Run on EOS, `oplists.tsv` | haiku | T1, T3, T4, T5, T6, T7 | 3 |
| T9 | Op lists name their routines (P4.4) | sonnet | T8 | 4 |
| T10 | Close P4 | haiku | all | 5 |

Waves run in parallel, each task in its own git worktree
(`/home/kjaget/eos/p4-wt/tN`, branch `p4-tN`). The coordinator cherry-picks the
commits onto the working branch, resolves conflicts, and runs the whole suite
once per wave. No task runs the whole suite itself.

Why these models: T1-T4, T8 and T10 are fixed by this plan (commands, formats,
tests): haiku. T5-T7 and T9 read 6502 code and decide what it does: sonnet.
Nothing in P4 is open-ended enough for opus; if a sonnet task finds that it is,
it stops and reports.

## 2. Rules (given to every subagent)

The coordinator pastes this section into every prompt, with the task section.

1. Work only in your worktree. Stage only the files your task names; never
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Nothing about EOS goes into `tools/`, `tests/`, `lib/` or `include/`. EOS
   facts and EOS-only scripts live in `decoded/eos/kb/` (scripts in `analysis/`).
3. Python 3.10, standard library only. A new tool: `#!/usr/bin/env python3`,
   executable, `argparse`, a module docstring; reuse `tools/re/kb.py`,
   `op6502.py`, `provenance.py`, `images.py` helpers. Output is deterministic
   (sorted as stated, no time stamps).
4. A wrong claim is worse than none. Every hand-written row has `confidence`
   (`observed`: a probe, trace or image shows it; `inferred`: read from code or
   data; `hypothesis`: a guess with a reason) and `evidence` that says how to see
   it again.
5. Read only the files your task lists, and only the sections named. Use
   `--help` of a tool instead of reading its source, unless you are changing it.
   Do not read the plan files.
6. If a step does not work as described, stop and report; do not invent a
   different design. If a test fails, fix the code, not the test, unless the
   test contradicts your task; then stop and report.
7. Tool tasks run `bash tests/re-oplist-test.sh /home/kjaget/eos/apple2tc/cmake-build-debug`
   (and any other test file the task names) before committing. Knowledge-base
   tasks run `decoded/eos/kb/check-disks.sh` (three `OK` lines).
8. Commit message: the first line the task gives; end with the attribution line
   the coordinator gives.
9. Paths: `$WORK=/home/kjaget/eos/p4-work` (images in `$WORK/work`; your
   scratch in `$WORK/tN`). `KB=decoded/eos/kb`. `$A2=/home/kjaget/eos/apple2tc/cmake-build-release/tools/a2run/a2run`.
   `$IMG=d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`.
   Binaries: the main repository's `cmake-build-debug`/`-release`; do not
   rebuild them.
10. Report back: what you changed, the numbers your task asks for, the commit
    hashes, and anything that did not work as described. Keep it short.

## 3. Formats

### 3.1 `oplists.tsv` (knowledge base; `oplist.py collect` writes, T8; hand columns T9)

```
disk	track	sector	offset	ram	length	ops	class	patched	refs	routine	name	confidence	evidence
```

| Column | Meaning |
| --- | --- |
| `disk track sector offset` | The byte after the `BRK` (the first op), as a disk coordinate (`provenance.py ram`); `-` four times if the list is not loaded from disk |
| `ram` | Its RAM address, 4 hex digits, with `:1`/`:2` for a language-card bank |
| `length` | Bytes from the first op to the `$FF`, inclusive, decimal |
| `ops` | The op bytes in order, comma-separated hex (`18,16,15`) |
| `class` | The classes of its ops (`ops.tsv` `class`), sorted, comma-separated |
| `patched` | Offsets (hex, from the first op) of bytes that code writes (T4), comma-separated, or `-` |
| `refs`, `routine`, `name` | Hand (T9): strings and records the arguments name; the 6502 routine that runs the list; a name. `-` until filled |
| `confidence` | `observed` if the `BRK` byte has an `X` flag in some image, else `inferred` (found by `reach.py` only) |
| `evidence` | `oplist:<first image>` plus `,+N` for N more images |

Sorted by disk (order of `disks.tsv`), track, sector, offset; rows with `-`
last, by `ram`. `collect` keeps the hand columns of existing rows (key: the
coordinate, or `ram` for `-` rows).

### 3.2 `keys.tsv` (knowledge base, by hand, T6; replaces the unused P2 format)

```
screen	slot	cells	handler	keys	action	confidence	evidence
```

| Column | Meaning |
| --- | --- |
| `screen` | The screen op (2 hex digits) whose `xx 00` draws the screen |
| `slot` | Slot number 0-11 set by op 09 on that screen, or `-` for a key read by 6502 code of the screen |
| `cells` | `colsxrows` of the slot's grid, or `-` |
| `handler` | The op that `BRK <handler> 01 FF` runs on select |
| `keys` | `nav` (the fixed table at `$9766`: arrows/IJKM, Return/G, Space/W), or the extra keys a handler tests, as characters |
| `action` | What selecting does, a few words (`buy module`, `next quarter`) |

### 3.3 `ops.tsv` gains a hand column `class` (T5)

`draw`, `text`, `number`, `menu`, `input`, `disk`, `store`, `control`, `other`.
Inserted after `flow`. `interp.py` keeps it, like the other hand columns.

### 3.4 Claim kinds (T3)

`oplist-obs` (a list after a `BRK` that has an `X` flag in that image) and
`oplist-static` (a list after a `BRK` that `reach.py` reached statically).
`classify` counts both as `code`; `report` adds `oplist=N` after `code=`.

## 4. Tasks

### T0. Preparation — coordinator

1. `ninja -C cmake-build-debug && (cd tests && ./run-tests.sh ../cmake-build-debug)`
   prints `Success!`; `ninja -C cmake-build-release`.
2. `$WORK=/home/kjaget/eos/p4-work`: `cp -al` of `/home/kjaget/eos/p3-work/work`
   and `/home/kjaget/eos/p3-work/traces` into it (hard links; P3's directory is
   left as it was).
3. `coverage.py report --kb decoded/eos/kb > $WORK/coverage-before.txt`.
4. One worktree per wave-1 task.

### T1. Re-run `eos_menu_0` (P4.0) — haiku

**Reads:** `decoded/eos/kb/recordings.tsv`; `analysis/make-images.sh`;
`--help` of `rerun.py`, `loadmap.py`, `images.py`, `interp.py`.

1. Disk log and loads, as P1 did: `rerun.py --kb $KB --a2run $A2 $IMG eos_menu_0
   -- --disk-log=$WORK/t1/eos_menu_0.log --hash-frames=$WORK/t1/a.hash`; run it
   twice and `cmp` (identical). `loadmap.py snapframes` into
   `$WORK/t1/eos_menu_0.lframes`; snapshots into `$WORK/t1/lsnap`; `loadmap.py
   locate ... --out $WORK/t1/eos_menu_0.loads`; `loadmap.py apply --kb $KB` with
   that file.
2. Images, as `make-images.sh` steps 1-4 do for one recording, into `$WORK/work`
   (do not change the script).
3. Interpreter trace: `rerun.py ... eos_menu_0 -- --probe=$KB/analysis/interp-trace.probe
   --probe-out=$WORK/traces/eos_menu_0.trace`.
4. Regenerate the run data as `decoded/eos/README.md` does for the menu files:
   `a2run --collect --from-rom --frames=500000 --out=decoded/eos/eos_menu_0.json
   --key-file=decoded/eos/eos_menu_0.keys` with the three disks as there.
5. Compare with the other recordings and report: sectors read only by
   `eos_menu_0` (`loads.tsv`), new images (`images.tsv` rows whose
   `first_recording` is `eos_menu_0`), op numbers in its trace not in `ops.tsv`.
   Set its `recordings.tsv` notes to say what was found.
6. If any of these is not empty, **stop after committing** and report the lists:
   the coordinator decides what to re-run.

**Commit:** `loads.tsv`, `overlays.tsv`, `sectors.tsv`, `images.tsv`,
`recordings.tsv`, `decoded/eos/eos_menu_0.json`
(`eos: eos_menu_0 run with the corrected keys (P4 T1)`).

### T2. `oplist.py decode` and `scan` — haiku

**Reads:** `tools/re/reach.py` (how it opens an image and a bank, and reads
`.acc` flags), `tools/re/images.py` docstring (the `.acc` format),
`tests/re-data-test.sh` (the test frame only: the first 40 lines and the end).

Create `tools/re/oplist.py`. A general reader for "a trigger byte followed by a
list of fixed-length records ended by a terminator byte where a record would
start".

```
oplist.py decode --image IMG [--bank 1|2] --ops OPS.tsv --addr HEX [--end FF]
oplist.py scan   --image IMG [--bank 1|2] --ops OPS.tsv [--end FF] [--trigger 00] --out FILE
```

* `--ops`: a TSV with columns `op` (2 hex digits) and `len_min` (decimal,
  the op byte included). Other columns are ignored.
* `decode`: from `--addr` (the first op), read op, take `len_min` bytes, repeat
  until the byte where an op would start equals `--end`. Print one line per op:
  `ADDR  OP  ARGS` (hex), then `end ADDR`. An op not in `--ops` prints
  `unknown ADDR OP` and stops with exit status 2. A list running past `$FFFF`
  or 256 ops is `overrun`, exit status 2.
* `scan`: every byte equal to `--trigger` that has the `X` flag in the image's
  `.acc` (for that bank) starts a list at the next byte. Write a TSV:
  `brk ram length ops status` (`status`: `ok`, `unknown:<op>`, `overrun`),
  sorted by `brk`. `ram` as in section 3.1.
* No game knowledge: the trigger, the end byte and the lengths are arguments.

**Tests** (`tests/re-oplist-test.sh`, created here as a copy of the frame of
`tests/re-data-test.sh`; section `# --- T2: oplist ---`; add `bash
re-oplist-test.sh "$bin"` to `tests/run-tests.sh`): a synthetic image with
three lists after executed `00` bytes: one plain; one whose argument bytes
contain `FF`; one with an unknown op; and a `00` without an `X` flag (not
listed). Check the exact `scan` rows and `decode` lines, exit statuses, and
idempotence (`cmp`).

**Commit:** `tools/re/oplist.py`, `tests/re-oplist-test.sh`, `tests/run-tests.sh`
(`tools/re/oplist: lists of fixed-length records after a trigger (P4 T2)`).

### T3. `reach.py --oplists`, claim kinds — haiku

**Reads:** `tools/re/reach.py`, `tools/re/oplist.py` (T2), `tools/re/coverage.py`
(the part that reads reach output and the `report` line), section 3.4 above
(the coordinator pastes it), `tests/re-oplist-test.sh`.

1. `reach.py --oplists OPS.tsv [--oplist-end FF]`: at a `BRK`, decode the list
   after it with `oplist.py`'s function (import it, do not copy it). If it
   decodes, add a row `oplist START END` and continue tracing at `END+1`
   (`START` is the byte after the `BRK`). If not (unknown op, overrun), keep
   today's behaviour (`brk-return` row, stop) and add `oplist-bad ADDR reason`.
   Without `--oplists`, nothing changes.
2. `coverage.py collect`: reach `oplist` rows become claims `oplist-obs` if the
   `BRK` byte has an `X` flag in that image, else `oplist-static`. `classify`
   counts them as `code`; `report` adds `oplist=N` after `code=` (and the
   tests that check the old line are updated).

**Tests** (section `# --- T3: reach --oplists ---`): a synthetic image where a
routine is `JSR`, `BRK`, a list, then code that is not executed; with
`--oplists` the code after the list is `static` and the list is an `oplist`
row; without it, unchanged; an unknown op gives `oplist-bad` and stops; the
`coverage.py` claim kinds and the `report` line.

**Commit:** `tools/re/reach.py`, `tools/re/coverage.py`, `tests/re-oplist-test.sh`,
and the test file whose `report` line changed
(`tools/re/reach: continue after op lists (P4 T3)`).

### T4. `oplist.py patches` — haiku

**Reads:** `tools/re/oplist.py`, `tools/re/op6502.py` (`--help`/docstring),
`tools/re/images.py` docstring (`.acc`: the `W` flag), `tests/re-oplist-test.sh`.

```
oplist.py patches --image IMG [--bank 1|2] --ops OPS.tsv --scan SCAN.tsv [--reach REACH.tsv] --out FILE
```

(Added after review, 2026-12-15: `--ops`, as `scan` takes it. The `role` column
needs each record's length, which `SCAN.tsv` does not hold.)

For each list of `SCAN.tsv` with status `ok`, the bytes that something writes:

* `written`: a byte of the list (op or argument; not the `BRK`) with the `W`
  flag in `.acc`.
* `static`: a `STA`/`STX`/`STY` absolute, or `STA abs,X`/`abs,Y`, in code that
  `REACH.tsv` claims (`obs` or `static` rows), whose operand address is a byte
  of the list (for indexed stores: the base address).

Output TSV: `list byte offset role how writer`, where `role` is `op` or `arg`,
`how` is `written`, `static` or `written,static`, and `writer` the store's
address or `-`. Sorted by `list`, `offset`.

**Tests** (section `# --- T4: patches ---`): a synthetic list with one argument
written at run time (a `W` flag), one stored by an `STA abs` in reached code,
one by `STA abs,X` whose base is the list's first argument, and an unwritten
list (no rows).

**Commit:** `tools/re/oplist.py`, `tests/re-oplist-test.sh`
(`tools/re/oplist: patched list bytes (P4 T4)`).

### T5. Op catalogue: classes and untraced ops — sonnet

**Reads:** `decoded/eos/kb/ops.tsv`; `notes/bytecode.md` sections 2, 5, 6, 7;
`analysis/brk-ops.txt` (routine addresses per image); `tools/re/interp.py` (the
merge into `ops.tsv` only); section 3.3 above (pasted).

1. Add the `class` column to `ops.tsv` (section 3.3) and make `interp.py
   summary --kb` keep it, and keep existing rows for ops not in the traces
   (test in `tests/re-oplist-test.sh`, section `# --- T5: interp class ---`).
2. Give every op in `ops.tsv` a class, from its routine (what it reads and
   writes: the screen, `$C0xx` switches, the disk, zero page), with
   `confidence`. Fill `name` where it is `-`.
3. Add rows (`count` 0, lengths from the routine's `LDY #n`/`CPY #n`,
   `evidence` `code:<routine>`) for ops that never ran: 04, 05, 07, 34, and the
   overlay ops whose routines are in some image or on disk (d3 T10-T15 hold the
   high-RAM parts loaded at `$E000`; `brk-ops.txt` and `notes/bytecode.md`
   section 2 say where each overlay table is). List the ops whose routine you
   could not find.
4. Replace the table of `notes/bytecode.md` section 7 by a short pointer to
   `ops.tsv` plus the counts per class.

**Commit:** `tools/re/interp.py`, `tests/re-oplist-test.sh`, `ops.tsv`,
`notes/bytecode.md` (`eos: op classes and untraced ops (P4 T5)`).

### T6. Screens, slots and keys — sonnet

**Reads:** `notes/bytecode.md` section 4; `analysis/interp-read.probe` and its
outputs `/home/kjaget/eos/p3-work/t20/read-*.txt` (grep, do not read whole);
`ops.tsv` (names); `strings.tsv` (grep for screen text); section 3.2 above
(pasted). Images in `$WORK/work`; image `Icf9ed653` has most of the resident
code.

1. For each screen op seen (`31 33 35 37 3A 3B 40-42 44 45 47 48 50 56 5B 5C
   64-66 6B 6E`, and others you find): its `xx 00` slots (the op 09 calls: slot,
   grid, handler) and what its `xx 01` code does for each slot and cell (read
   the 6502 code; name the action from the text it draws).
2. Find the reader of the `C`/`B` (colour or black-and-white) key in
   `$4200-$43FF` and any other 6502 test of `$03`.
3. Write `keys.tsv` (section 3.2): every slot of every screen found, and every
   extra key. Write `notes/screens.md`: the screen tree (which handler leads to
   which screen), and a table `op | name | class | confidence | evidence` of the
   screen ops for T8 to copy into `ops.tsv`. Update the `keys.tsv` paragraph of
   `decoded/eos/kb/README.md` to the new format.
4. Report the screens you could not read and why.

**Commit:** `keys.tsv`, `notes/screens.md`, `README.md`
(`eos: screens, slots and keys (P4 T6)`).

### T7. Disk and store ops — sonnet

**Reads:** `notes/bytecode.md` sections 2 and 10 (item 6); `notes/data.md`
section 4 (the mission disk and saving); `analysis/disk-write.probe`;
`notes/boot.md` (the bursts table only); `ops.tsv` rows 0E, 0F, 27, 3E, 3F.

1. Ops `0E`, `0F`, `27`, `3E`, `3F`: what each reads and writes, its
   arguments, and how a part or a data block is named on disk (part numbers
   `$0F-$18`, block numbers like `$3C`): write a table block/part → disk
   sectors → RAM.
2. The checksum of `$4000`/`$9000` stored at `$920B`: what it covers and what
   reads it.
3. The page XOR of `$EF00`/`$BA00` (op `3E`/`3F`): the rule, and whether it is a
   transform of disk bytes that `transforms.tsv` should describe (if yes, add
   the row with a decoding check).
4. Write `notes/storage.md` with the results and a table `op | name | class |
   confidence | evidence` for T8 to copy into `ops.tsv`; `labels.tsv` rows for
   the routines and tables found.

**Commit:** `notes/storage.md`, `labels.tsv`, and `transforms.tsv` if changed
(`eos: disk and store ops (P4 T7)`).

### T8. Run on EOS — haiku

**Reads:** `--help` of `oplist.py`, `reach.py`, `coverage.py`, `provenance.py`;
section 3.1 above (pasted); the two op tables of `notes/screens.md` and
`notes/storage.md`.

0. (Added after review, 2026-12-15: T5 added `ops.tsv` rows with `len_min`
   `-` (op 08 never returns; 5D's length is unknown), and `oplist.read_ops`
   exits 2 on them.) `read_ops` skips a row whose `len_min` is `-`: an op with
   no known length cannot be stepped over, so a list that reaches it decodes as
   `unknown:<op>` (and `reach.py --oplists` gives `oplist-bad`). Document it in
   the `--ops` help and test it in section `# --- T8: collect ---`; it goes in
   the tool commit.
1. Copy the names and classes of those two tables into `ops.tsv` (only where
   `ops.tsv` has `-` or `hypothesis`; `evidence` `notes/screens.md` or
   `notes/storage.md`).
2. For every image with `X` flags (and bank 2 where the `.acc` has `X` flags in
   `$C000-$DFFF`): `oplist.py scan --ops $KB/ops.tsv`. Report the counts of
   `ok`, `unknown:<op>` (per op) and `overrun`. If any `unknown` remains, list
   the ops and go on.
3. Re-run reach as P3 T16 step 3 did (same seeds, same dispatch rounds), now
   with `--oplists $KB/ops.tsv`, then `oplist.py patches` per image.
4. Add `oplist.py collect --kb KB --work WORK $IMG` (writes `oplists.tsv`,
   section 3.1, from the scan, reach and patches outputs; idempotent; keeps hand
   columns). This is a tool change: add it with a test (section `# --- T8:
   collect ---`) and commit it first.
4a. (Added after review, 2026-12-15: one RAM address holds different lists in
   different images: patched op bytes such as `$98F4` `BRK xx FF` with 13
   screen ops, lists built in zero page, different high-RAM parts.) `collect`
   rows:
   1. Location = disk coordinate: a unique full hit, or quarter hits that agree
      on one sector placement covering the address. Otherwise `ram`, with the
      `:1`/`:2` suffix only in `$D000-$DFFF` (a main-RAM list scanned in both
      banks is one list).
   2. Variants at one location with the same length and op offsets are one
      row. Offsets whose bytes differ between images are added to `patched`; a
      differing op byte is written `?` in `ops`.
   3. A different length or different op offsets is its own row.
   4. Hand columns are keyed by location and length; sort ties by length.
   5. The zero-page lists (`$00F0-$00FD`, built at run time) are not rows; the
      report lists them with that reason. In the tool this is general: lists
      that start in page zero are skipped and counted on stderr.
5. `coverage.py collect --kb $KB --work $WORK/work --rebuild $IMG`, `classify
   --rebuild`, `report`; then both again without `--rebuild`: no change.
6. Report: lists found (observed, static), unknown ops, patched lists, the
   `report` lines before (`$WORK/coverage-before.txt`) and after, and the
   `reach` summary line of `Icf9ed653` before and after.

**Commits:** (1) `tools/re/oplist.py`, `tests/re-oplist-test.sh`
(`tools/re/oplist: collect into oplists.tsv (P4 T8)`); (2) `ops.tsv`,
`oplists.tsv`, `claims.tsv`, `access.tsv`, `sectors.tsv`
(`eos: op lists on the disks (P4 T8)`; the message says `claims.tsv` was rebuilt).

### T9. Op lists name their routines (P4.4) — sonnet

**Reads:** `oplists.tsv`; `notes/bytecode.md` section 5 (text ops); the list
table at `$9F18` (`tables.tsv`, `labels.tsv` rows `list*`); `strings.tsv` (grep);
`notes/screens.md`; `--help` of `provenance.py`.

1. Write `decoded/eos/kb/analysis/oplist_refs.py` (EOS-only, so it lives here):
   for each row of `oplists.tsv`, `refs` = the strings its arguments name (op 18
   and the other by-address text ops: the address, through `provenance.py ram`,
   to a `strings.tsv` row; ops 14/15/1F: list and item through `$9F18`, as
   `list2:5`), and the records op 11 names. Patched arguments (`patched`) are
   written as `?`.
   (Added after review, 2026-12-15, after T8 step 4a.) A row can stand for
   several variants: an op byte that differs between images is `?` in `ops`,
   and its offset is in `patched`. An argument at a patched offset gives `?`
   in `refs`; an op written `?` gives `?` for that whole record (its arguments
   are not decoded); the unpatched records of the row are decoded as usual.
2. `routine`: the start of the 6502 routine that contains the `BRK` (the
   nearest `JSR` target or reach seed at or below it that reaches it; say how
   you decided).
3. Name the routines that run lists, from their strings and op classes
   (`name` in `oplists.tsv`, and `labels.tsv` rows with `confidence`). Do all
   routines with a text reference; the rest by class (`draw_*`, `menu_*`).
4. Write `notes/oplists.md`: how many lists and routines, the named ones, the
   routines that run several screens, and what is left.

**Commit:** `analysis/oplist_refs.py`, `oplists.tsv`, `labels.tsv`,
`notes/oplists.md` (`eos: op lists name their routines (P4 T9)`).

### T10. Close P4 — haiku

**Reads:** the commit messages of P4 (`git log --format=%B` from T1's commit);
`notes/oplists.md`, `notes/screens.md`, `notes/storage.md` (summaries only);
`decoded/eos/kb/README.md`; `docs/decompiling/reverse-engineering.md` (headings
only); this plan's sections 1, 3 and 5 (pasted by the coordinator); for step 5,
`notes/bytecode.md` section 2, `notes/data.md` section 4.3, `notes/screens.md`
section 3 and `notes/storage.md` section 3.

1. `docs/decompiling/reverse-engineering.md`: a section "Inline argument
   lists" in general form: a call followed by fixed-length records and a
   terminator; measuring lengths at the dispatcher; stepping over lists in
   static tracing; patched arguments. One paragraph on `oplist.py` with its
   command lines.
2. `decoded/eos/kb/README.md`: `oplists.tsv`, the new `keys.tsv`, the `class`
   column of `ops.tsv`, the claim kinds `oplist-obs`/`oplist-static`.
3. The parent plan: under P4, `Done (YYYY-MM-DD): see
   2026-12-15-eos-p4-op-lists-plan.md` and a short description; nothing else.
4. This plan: the status line, and a *Results* section: commits, the T8
   numbers, the exit criteria one by one (met or not, with the number), and
   what differed from the plan.

5. (Added after review, 2026-12-15.) Settle three note conflicts that T6 and
   T7 raised, from the evidence in `notes/screens.md` and `notes/storage.md`
   (check each against an image before editing):
   * `notes/bytecode.md`, the overlay bank numbering: T6 found overlay 0C
     (ops 40-48, table `$D080`) in the first 4 KB of the `.lc` file and
     overlay 0D (ops 50-5F) in the bank mapped at `$D000` in the `.ram` file,
     the reverse of `bytecode.md`.
   * `notes/bytecode.md` on `$920B` ("part number of op 05"): it is the
     checksum byte (`notes/storage.md` section 3).
   * `notes/data.md` 4.3 writes `27 $3C 02` as if `$3C` were a block number:
     it is the value of zero-page `$3C`.

**Commit:** the docs and plan files above, and `notes/bytecode.md`,
`notes/data.md` (`docs: close P4 (P4 T10)`).

## 5. Exit criteria

* `tests/re-oplist-test.sh` passes and `run-tests.sh` prints `Success!`.
* `check-disks.sh` prints three `OK` lines.
* `eos_menu_0` has loads, images and a trace with the corrected keys, and what
  it adds is reported.
* Every op in `ops.tsv` has a `class`; the ops with no known routine are listed.
* Every executed op list (`oplist.py scan` over all images) decodes: no
  `unknown`, no `overrun` (or each is listed with a reason).
* `reach.py --oplists` continues after lists; the `oplist-obs` and
  `oplist-static` claims are in `claims.tsv`.
* `keys.tsv` has every slot of the main menu, the mission list and the
  in-game top menu, at least.
* Every `oplists.tsv` row with a text op has `refs`, and every row has a
  `routine`.
* `grep -rniE 'eos|d1_boot|archive|mission' tools/re tests/re-oplist-test.sh`
  finds nothing new in P4.

## 6. Not in P4

* `apple2tc` support for op lists (step over a list in its disassembler). The
  runnable build already covers lists through runtime data; static coverage in
  `apple2tc` is needed only when labels are fed back (P7.5). It is a C++ change
  in `Disas.cpp`, next to `--inline-str`, and goes with P7.5.
* Probes for the draw calls of P8.1 (the op classes of T5 are the input).

## 7. Results

Closed by T10 on 2026-12-15. Coordinator facts and the T10 checks.

### 7.1 Commits

* T1 `4009743` (`eos_menu_0` re-run); T2 `1a2b93b` (`oplist.py` decode, scan,
  first); T3 `41ae0e3` (`reach.py --oplists`); T4 `a0687f4` (`oplist.py
  patches`); T5 `7f1f64a` (op classes) and `1165dc2` (header tests); T6
  `5a19dde` (screens, slots, keys); T7 `d3d3139` (disk and store ops).
* T8: `ecb312f` and `418a19e` (`oplist.py collect`), `d3d404d` and `e6c0c21`
  (run, reach fix), `1a0834f` (bad paths), `0f2f24e` and `b4dfedb` (T9 names
  and refs; the T9 commit is `b4dfedb`).
* Amendments added after review: `9fa9273` (T4 takes `--ops`), `cd84d40`
  (T8 step 0), `07a7815` (T8 step 4a, T9 `?`/patched rule, T10 step 5).
* T10: `docs: close P4 (P4 T10)` (this commit; its hash is in `git log`).

### 7.2 T8 numbers

* Scan over 431 images (552 scan files): 9441 `ok`, 38 `unknown` (D0 16,
  80 10, 13 8, 08 4), 0 `overrun`. All 38 are lists at `$00F1-$00FD` built in
  zero page at run time and caught part-built; `collect` skips lists in page
  zero (5 addresses).
* `oplists.tsv`: 757 rows; 436 with a disk location, 321 RAM-only; 451
  `observed`, 306 `inferred`; 12 rows with a `?` op; 197 with `patched`.
* `claims.tsv`: 343 `oplist-obs` and 879 `oplist-static` rows.
* Coverage, before to after: d1 claimed 42358 to 44929 of 74752 (code 13675 to
  24333, of which oplist 7448; data 24637 to 16550); d2 105216 of 105216 both
  (code 7 to 29); d3 claimed 79009 to 83894 of 111104 (code 5362 to 14393, of
  which oplist 5853).
* Reach static bytes on `Icf9ed653` with `--oplists`: bank 1 4963 to 7371,
  bank 2 3822 to 5894.
* A wrong 210-byte list on a reach bad path (`$AE31`) was found by the
  coordinator; `reach.py` now emits no op list rows for bad paths (`e6c0c21`).

### 7.3 Exit criteria

1. `tests/re-oplist-test.sh` passes and `run-tests.sh` prints `Success!`: met.
   `re-oplist-test` printed `ok` on the debug build at T10. The full
   `run-tests.sh` result is in section 7.5.
2. `check-disks.sh` prints three `OK` lines: met (`OK d1`, `OK d2`, `OK d3`).
3. `eos_menu_0` has loads, images and a trace with the corrected keys, and
   what it adds is reported: met (T1: 0 sectors read only by `eos_menu_0`
   out of 776 read; 58 new images; 0 trace ops missing from `ops.tsv`, 75
   ops; nothing needed re-running).
4. Every op in `ops.tsv` has a `class`; the ops with no known routine are
   listed: met for the class (112 ops, 0 without a class; T5 classes: menu 49,
   number 15, text 13, draw 12, store 11, other 5, control 3, disk 3, input 1;
   28 with count 0). The list of ops with no known routine: 4A, 4C, 5D, 5E, 7A
   (routine not found or not read to the end); 4B and most of 70-7F have no
   row.
5. Every executed op list decodes: no `unknown`, no `overrun` (or each is
   listed with a reason): met with a reason. 0 `overrun`; the 38 `unknown` are
   the zero-page lists in 7.2, skipped by `collect`.
6. `reach.py --oplists` continues after lists; `oplist-obs` and
   `oplist-static` are in `claims.tsv`: met (343 and 879 rows).
7. `keys.tsv` has every slot of the main menu, the mission list and the in-game
   top menu: partly met. 41 rows over 26 screens, with 5B (main menu), 5C
   (mission list) and 31, 33, 34 (top bar and Tools menu) present. T10 did not
   check the slot lists against each menu one by one. Not read (T6): screens
   36, 38, 43, 69, 6C, 6D, 5D, 6F-77, and which cells of 41 lead to 47 or 48.
8. Every `oplists.tsv` row with a text op has `refs`, and every row has a
   `routine`: met. 233 text rows, 0 without `refs` (after the `15:@0FC0`,
   `58:own`/`63:own` and `none` follow-up); 0 rows without `routine`. By-address
   text ops did not resolve to `strings.tsv` and are written `@ADDR`.
9. `grep -rniE 'eos|d1_boot|archive|mission' tools/re tests/re-oplist-test.sh`
   finds nothing new in P4: met. The added lines of `git diff 1a2b93b~1..HEAD
   -- tools/re tests` contain none of the words. (The grep finds 10 older lines
   in `tools/re`, which predate P4.)

### 7.4 What differed from the plan

* T1 needed no re-run: the new images were picked up by T8 directly.
* T4 `patches` takes `--ops` (`9fa9273`): the role column needs record lengths.
* T5 also changed the `ops.tsv` header in `tools/re/kb.py` and in two tests
  (`1165dc2`).
* T7: no `transforms.tsv` row. Op 3E masks `$EF00` and restores it; net
  effect nil.
* T8 step 0: `read_ops` skips a `len_min` of `-` (ops 08 and 5D), so a list
  that reaches them decodes as `unknown:OP`.
* T8 step 4a: variants at one location with the same length and op offsets are
  one row (`418a19e`), not one row per image. Differing bytes go to `patched`,
  and a differing op byte is `?`.
* T8 reach fix (`e6c0c21`): op list rows on bad paths are no longer emitted.
* The dispatch rounds added almost no seeds.
* T6 did not read the screens listed in 7.3 item 7.
* T10 step 5, the overlay bank numbering: see 7.6.

### 7.5 Tests and checks at T10

* `tests/re-oplist-test.sh`: `ok`.
* `decoded/eos/kb/check-disks.sh`: three `OK` lines.
* `run-tests.sh` on the debug build: `Success!`.

### 7.6 Note conflicts (T10 step 5)

* `notes/bytecode.md` section 2, `$920B`: fixed. It is the checksum byte, not
  the part number of op 05. The reader is `$EB8C` (`storage.md` section 5).
* `notes/data.md` 4.3: fixed. `27 $3C 02` is op 27 with the value of
  zero-page `$3C`, written `27 n 02` with `n` = zero-page `$3C`.
* The overlay bank numbering (`bytecode.md` section 2, `screens.md` line 27):
  NOT changed. The image check does not support the reversal. In the
  `.lc` file, lc1 (first 4 KB) holds the `$D080` table of overlay `$0C`, and
  in 352 of 400 images checked, `.ram` `$D000-$DFFF` equals lc1. The code of
  op 47 (`$DCA4`, overlay `$0C`) and op 50 (`$D5A4`, overlay `$0D`) lies in the
  same bank in every image checked (lc1 in 352, lc2 in 40). So 0C and 0D are
  not separated by bank in these images, and neither the old numbering nor the
  T6 reversal is confirmed. Left open for a person to decide.

### 7.7 Open after P4

* The overlay bank question (7.6), and the slots of 7.3 item 7.
* The `?` ops (12 rows) and the 210-byte bad-path case need a reader of the
  code, not more tooling.

