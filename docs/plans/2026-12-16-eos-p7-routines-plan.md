# P7: routines, variables and subsystems (detailed steps)

Status (2026-12-16): proposal.

This expands phase P7 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) and follows
[P6](2026-12-16-eos-p6-exploration-plan.md).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent the rules of section 2, its own task
section, the parts of section 3 that the task names (for example "as 3.1
says") and the files its task lists under *Reads*, and nothing else.

## 0. What the previous phases found that shapes P7

Measured while writing this plan (2026-12-16) unless a note is named.

* **There is no list of routines.** `reach.py` claims code bytes; it does not
  say where a routine starts or what it calls. `oplists.tsv` column `routine`
  (P4 T9) is a rule of thumb: "the highest JSR target below the `BRK`", and
  `notes/oplists.md` says some of its 150 addresses are one routine off. No
  tool prints a disassembly; earlier tasks wrote throw-away scripts.
* **The program is small.** In 1,023 images (the 436 recording images and 600
  sampled explored ones) there are 279 executed `JSR` sites, 141 `JSR` target
  addresses (182 with distinct first 8 bytes), 53 executed `STA (zp),Y` sites
  and 11 executed `JMP (ind)` sites. `access.tsv` has 5,410 executed opcode
  bytes on d1 and 2,210 on d3, none on d2 (`notes/explore.md` section 2).
  So a full routine list is a few hundred rows.
* **Op dispatch is fixed per op.** `analysis/brk_ops.py` on the 436 recording
  images gives rows for 105 ops, and every op has one address (`where` main,
  lc1, lc2 or hi). The ops without a `routine` in `ops.tsv` have one there:
  5E (quarter end) `$E5C4`, 5B `$E932`, 5C `$E9D2`, 60 `$E100`, 62 and 7A
  `$EF46`, 6F `$E600`, 42 `$E34D`, 5A `$EC3E`. High-RAM parts share addresses,
  so an op's address is only valid when the right part is loaded: the dispatch
  file carries the first 4 code bytes as a check (3.5).
* **Disk coordinates need the derived chunks.** In image Icf9ed653, 1,223 of
  1,941 executed opcodes have a disk location from plain sector hits; the rest
  are the encoded pages `$9600-$9FFF` (d1 T07, `transforms.tsv`) and patched
  bytes. `coverage.py collect` maps them; a new tool must use the same map.
* **Images and explored states exist.** `/home/ubuntu/eos/p6-work/work` holds
  37,729 images, 36,472 with a `.acc` (5.3 GB). `x`, `xf` and `xs` hold the
  explored nodes: one `.a2st` per node (12,684 in `x`), `runs.tsv` (`run round
  parent key status node ...`; each run is one key from `parent`), and
  `out/<run>.txt` with `S SLOT CELL OP` for each op-08 selection. A
  parent/child state pair is a "single action" (P7.2). `statefile.py diff`
  compares byte by byte in Python; 25,000 pairs need a page-wise compare.
* **Screens and their ops are mapped** (`notes/screens.md` section 2); T10
  splits the reading by screen op from that tree. `vars.tsv` has 52 rows
  (interpreter, RNG, quarter `$0004`, cash at `$7214 + $280*n` and `$F014`);
  the manual (`eos.pdf`, 15 pages) was used only for Appendix A (P3).
* P6 exit criterion 5(a) stays unmet (33, 34, 61 and 5B are not drawn as
  `D OP 00`); P7 does not need it. `notes/explore.md` section 5 still says 6A
  is not reached by exploration, which T13 refuted (T19 fixes the line).

**Scope changes against the parent plan** (for review):

* **P7.5 (`apple2tc --labels`) moves to P9.** The readers of this phase work
  from memory images, not from `apple2tc` output, and a name on an overlay
  address needs a content check that the generation states of `apple2tc`
  would have to carry. P7 builds the same loop on the images instead:
  `kbquery.py syms` turns the knowledge base into a symbol file for one image,
  and `view.py dis` prints a listing with those names (T2, T3).
* **The graphics tag is static only.** Absolute writes to `$2000-$5FFF` give
  `hgr`; an indirect store gives `ind`, a candidate. Which indirect stores hit
  the hi-res pages is a probe question for P8.1(b), which needs it anyway.
* **Labels for code without a disk location** get the key
  `ram:ADDR:BANK:HASH` (3.5). The labels rule of P0 allows only disk
  coordinates; parent rule 1 already keys run-time bytes by content hash and
  offset, and this key is that rule for routines.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Preparation (build, `$WORK`, worktrees) | coordinator | - | 1 |
| T1 | `routines.py`: routines, call graph, tags | sonnet | T0 | 1 |
| T1b | Patched pages in `routines.py` and `kbquery.py` (added after review) | sonnet | T1, T6 run 1 | 2b |
| T1c | Code set merged over images in `routines.py` (added after review) | sonnet | T1b, T8 run 1 | 3b |
| T1d | Orphans inside another body in `routines.py` (added after review) | sonnet | T1c, T8 run 2 | 3c |
| T1e | X flags that do not fit; static calls from data, in `routines.py` (added after review) | sonnet | T1d, T8 run 3 | 3d |
| T2 | `view.py dis`: listing with symbols and op lists | haiku | T0 | 1 |
| T3 | `kbquery.py`: symbol files and routine dossiers | haiku | T0 | 1 |
| T4 | `vardiff.py`: RAM changes per action over explored runs | haiku | T0 | 1 |
| T5 | Manual rules as hypotheses (`notes/manual-rules.md`) | sonnet | T0 | 1 |
| T6 | EOS: `dispatch.tsv`, `routines.tsv`, `calls.tsv` | haiku | T1 | 2 |
| T7 | EOS: `vardiff.py` on `x`, `xf`, `xs` | haiku | T4 | 2 |
| T8 | Hand check of routines; `oplists.tsv` `routine` column | sonnet | T2, T3, T6 | 3 |
| T9 | Variables from the diffs (`vars.tsv`, `notes/vars.md`) | sonnet | T6, T7 | 3 |
| T10 | Groups, symbol files and dossiers for the readers | haiku | T8, T9 | 4 |
| T11 | Reader: turn (quarter end, economy tick, events, opponents, scoring) | opus | T10, T5 | 5 |
| T12 | Reader: construction | sonnet | T10, T5 | 5 |
| T13 | Reader: activities (commerce, research, probes, shuttles) | sonnet | T10, T5 | 5 |
| T14 | Reader: finance (bank, loans, trade) | sonnet | T10, T5 | 5 |
| T15 | Reader: setup and storage | sonnet | T10, T5 | 5 |
| T16 | Reader: shared and rest | sonnet | T10 | 5 |
| T17 | Merge the readers' rows; counts | haiku | T11-T16 | 6 |
| T18 | Subsystem map (`notes/subsystems.md`) | sonnet | T11-T16 | 6 |
| T19 | Close P7 | haiku | all | 7 |

Each task runs in its own worktree (`$WT/tN`, branch `p7-tN`). The coordinator
cherry-picks the commits onto the working branch and runs the whole suite once
per wave. T1-T4 each add one line to `tests/run-tests.sh` and one bullet to
`docs/decompiling/reverse-engineering.md`; the coordinator resolves those
conflicts. T11-T16 write only their own files.

Why these models: T2, T3, T4, T6, T7, T10, T17 and T19 are fixed by this plan
(formats, commands, checks): haiku. T1 is a flow analysis with several cases
(banks, op lists, static code, coordinate mapping) inside a fixed interface;
T5 reads a manual and decides what is a testable rule; T8 and T9 judge code
and data; T12-T16 read 6502 code and name it: sonnet. **T11 is opus**: the
quarter end is where the rules of the game are, and how it splits into steps
(income, upkeep, events, computer players, scoring, where the RNG enters)
decides the rule functions and test vectors of P9. Its reading is open-ended;
the others follow a screen and its handlers. If the review prefers, T11 can be
sonnet split into two tasks at T10 (see T10 step 5).

## 2. Rules (given to every subagent)

The coordinator pastes this section into every prompt, with the task section.

1. Work only in your worktree. Stage only the files your task names; never
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Nothing about EOS goes into `tools/`, `tests/`, `lib/` or `include/`: no
   addresses, op numbers, names or disk files of the game. EOS facts live in
   `decoded/eos/kb/` (EOS-only scripts in `decoded/eos/kb/analysis/`). Tests
   build their data inside the test or use `dsk/dos33.dsk`.
3. Python 3.10, standard library only. A new tool: `#!/usr/bin/env python3`,
   executable, `argparse`, a module docstring; reuse the helpers named in your
   task. Output is deterministic: sorted as stated, no time stamps, no absolute
   paths. With `-j N` the output equals that of `-j 1`.
4. A new tool or option leaves every default output byte-identical when it is
   not used, is in `--help` and in `docs/decompiling/reverse-engineering.md`
   ("Instrumentation options and tools"), and has its own test.
5. A wrong claim is worse than none. Every hand-written row has `confidence`
   (`observed`: a run, a probe or a state diff shows it; `inferred`: read from
   code or data; `hypothesis`: a guess with a reason) and `evidence` that says
   how to see it again (a command, an image and address range, a state pair).
6. Read only the files your task lists, and only the sections named. Use
   `--help` of a tool instead of its source unless you are changing it. Do
   not read the plan files.
7. If a step does not work as described, or a number is outside what the task
   expects, stop and report; do not invent a different design. If a test
   fails, fix the code, not the test, unless the test contradicts your task;
   then stop and report.
8. Run only the test files your task names, as `bash tests/<file> $B`.
   Knowledge-base tasks run `decoded/eos/kb/check-disks.sh` (three `OK` lines).
9. Paths. `$B=/home/ubuntu/eos/apple2tc/cmake-build-debug`.
   `$A2=/home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2run/a2run`.
   `$WORK=/home/ubuntu/eos/p7-work` (your scratch is `$WORK/tN`).
   `$IMGDIR=/home/ubuntu/eos/p6-work/work` (memory images; read only).
   `$XP=/home/ubuntu/eos/p6-work` (explored sets `$XP/x`, `$XP/xf`, `$XP/xs`;
   read only). `KB=decoded/eos/kb`. `$IMG=d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk
   d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`.
   `$MAN=/home/ubuntu/eos/earth-orbit-stations/eos.pdf`.
10. A command over all images runs inside `systemd-run --user --scope -p
    MemoryMax=32G -p MemorySwapMax=0` (a P6 collect once exhausted the 48 GB
    machine).
11. Commit message: the first line the task gives; end with the attribution
    line the coordinator gives.
12. Report back: what you changed, the numbers your task asks for, the commit
    hashes, and anything that did not work as described. Keep it short.

## 3. Formats

All TSV files: header row, tab-separated, `-` for an empty field, hex upper
case without prefix, file ends with `\n` (the knowledge-base rules of
`KB/README.md`).

### 3.1 `routines.py` (T1)

```
routines.py scan --image PREFIX [--oplists OPS.tsv] [--dispatch FILE] [--entries FILE] [--static]
routines.py collect --work DIR --kb KB [--images FILE] [--static-images FILE]
                    [--oplists OPS.tsv] [--dispatch FILE] [--entries FILE] [-j N] ID=IMAGE...
```

Per image (`PREFIX.ram`, `.lc`, `.acc`, read as `zpuse.read_image` does):

* **Code set.** Opcodes with the X flag (legal ones). With `--static` (or the
  image in `--static-images`), also the `obs` and `static` claims of
  `reach.run_reach` on that image, seeded with the X flags and the entries.
* **Entries**, each with a kind: `jsr` (target of an executed or static `JSR`
  in the code set), `dispatch` (an address of `--dispatch` whose first 4 bytes
  equal its `check` and that is in the code set), `vector` (the words at
  `$FFFA`, `$FFFC`, `$FFFE` if the target is in the code set), `given`
  (`--entries`: one `ADDR[:BANK]` a line), then `orphan`: while code-set
  opcodes are in no body, the lowest one becomes an entry.
* **Bank.** `$D000-$DFFF` is bank 1 or 2: the bank of the instruction for
  flow inside a routine; for a `JSR` target there, each bank whose opcode is in
  the code set (none: the caller's bank if it is in `$D000-$DFFF`, else 2).
* **Body** of an entry: flood over the code set by fall-through, both branch
  arms and `JMP abs`. A transfer (fall-through, branch, `JMP`) to another entry
  ends the path with a `jmp` edge. `JSR` gives a `jsr` edge and continues
  after it. `RTS`, `RTI`, `JMP (ind)` and `BRK` end the path. With
  `--oplists`, a `BRK` whose list decodes (`oplist.walk`, trigger 00, end FF)
  gives a `list` edge, an `op` edge `op:XX` for each op, an `opr` edge to the
  dispatch entry of the op when `--dispatch` resolves it in this image, and
  the path continues after the `FF`.
* **Own tags** of a routine, from its body: the `iosites.kind_of` kind of
  every absolute operand in `$C000-$C0FF` (`kbd`, `speaker`, `slot6`, ...),
  `hgr` for a write with base in `$2000-$5FFF`, `txt` for a write in
  `$0400-$07FF`, `ind` for a store through `(zp),Y` or `(zp,X)`, and `op:CLASS`
  for each op of its lists when the `--oplists` file has a `class` column.
* **Memory edges**: `r`, `w`, `rw` (`iosites.access_of`) to the base address of
  each absolute or zero-page operand outside `$C000-$CFFF`; `io` to `C0XX`;
  `ind` to `zp:XX` for indirect operands.

`scan` prints, sorted, no header: `R ram bank seen entry bytes hash own` and
`E ram bank kind to` (to: `ADDR:BANK` for routines and lists, `op:XX`, an
address). `bytes` counts the instruction bytes of the body; `hash` is the first
8 hex digits of SHA-256 of those bytes in address order. `seen` is `obs` if the
entry opcode has the X flag, else `static`.

`collect` scans every image of `--images` (default: every `.acc` in DIR) in
`-j N` workers, maps each RAM address to a disk coordinate **as `coverage.py
collect` does** (sector hits and the derived chunks of `transforms.tsv`), and
writes `KB/routines.tsv` and `KB/calls.tsv` (3.5). A routine's key is the
coordinate of its entry byte, else `ram:ADDR:BANK:HASH`. Tags are the closure:
own tags plus the tags of every routine reachable over `jsr`, `jmp` and `opr`
edges. The hand columns of an existing row are kept; a row with hand content
whose key is no longer produced is kept and counted as `stale` on stderr. A
second run with the same inputs changes nothing.

### 3.2 `view.py dis` (T2)

```
view.py dis --image PREFIX [--bank 1|2] --from HEX --to HEX [--symbols FILE] [--ops OPS.tsv]
```

One line per instruction from `--from` while the address is at most `--to`:
`AAAA F BYTES TEXT`, where `F` is `X` if the opcode has the X flag in
`PREFIX.acc`, `.` if not, ` ` with no `.acc`; `BYTES` is the hex bytes, space
separated, padded to 8 characters; `TEXT` is mnemonic and operand
(`#$12`, `$12`, `$12,X`, `$12,Y`, `$1234`, `$1234,X`, `$1234,Y`, `($1234)`,
`($12,X)`, `($12),Y`, branch target `$1234`, `A`). An illegal opcode is
`.byte $XX`. With `--symbols`, a line `NAME:` comes before an address that has a
symbol, and an operand address that has one is printed as its name. With
`--ops`, a `BRK` is followed by one line per op, `AAAA F BYTES .op XX NAME`
(`name` column of OPS), and `.end` for the `FF`; a list that does not decode
prints `; list not decoded` and the listing goes on at the byte after the `BRK`.

**Symbol file:** `ADDR[:BANK]<tab>NAME` a line, `#` comments; no bank means
every bank. Several names at one address: the first in file order is used.

### 3.3 `kbquery.py` (T3)

```
kbquery.py syms --kb KB --image PREFIX ID=IMAGE...      > symbols
kbquery.py routine --kb KB KEY                          > dossier
```

`syms`: every `labels.tsv` row whose key maps to a unique RAM address in this
image (the `coverage.py collect` map, inverted; a disk key with no or two
places is skipped), every `ram:` key of `labels.tsv` at its address, every
`vars.tsv` row (`NAME`, and `NAME+i` for byte `i` of a wider one). Sorted by
address, bank, name.

`routine`: a dossier in this order, one item a line: `routine KEY NAME
CONFIDENCE` (name from `labels.tsv`, else `-`); the `routines.tsv` row as
`field=value` pairs; `calls`: each `jsr`/`jmp`/`opr` edge with the target's
name; `ops`: each `op:XX` with its `ops.tsv` name and class; `lists`: each
`list` edge with the `oplists.tsv` columns `ops refs name`; `mem`: each
`r`/`w`/`rw`/`io`/`ind` edge with the `vars.tsv` name whose range holds the
address; `callers`: each edge into KEY with the caller's name. Unknown KEY:
exit 2.

### 3.4 `vardiff.py` (T4)

```
vardiff.py --explore DIR [--exclude FILE]... [--label REGEX] [--min-changed N]
           --out FILE [--by-label FILE] [--frac 0.5] [--scratch-frac 0.9]
```

For each row of `DIR/runs.tsv` (by column name) with `status` not `timeout`
and `node` not equal to `parent`, compare the memory spaces (`statefile.py`:
`main`, `bank1`, `bank2`, `high`) of `DIR/states/<parent>.a2st` and
`DIR/states/<node>.a2st`, minus the excluded ranges. Compare 256-byte slices
first and only look at bytes inside slices that differ. The run's label is the
last line of `DIR/out/<run>.txt` that matches REGEX, its fields joined by `:`;
else `key:<key>`.

`--out`: `space addr changed runs labels top values`, one row per byte that
changed in at least N runs (default 1), in space order then address. `changed`
runs where it differs; `runs` runs compared; `labels` distinct labels of those
runs; `top` up to 5 `label=count` (count down, then label); `values` up to 4
`BB>AA@run` from the lowest run numbers.

`--by-label`: `label runs addrs`: for each label, the bytes that changed in at
least `--frac` of its runs and in less than `--scratch-frac` of all runs,
written as `space:LO-HI` ranges joined by `,`. Sorted by label.

### 3.5 Knowledge-base files

* **`dispatch.tsv`** (T6, from `analysis/brk_ops.py`): `op addr bank check
  evidence`. `bank` 1, 2 or `-`; `check` the first 4 bytes at `addr` (8 hex
  digits). Several rows of one op are alternatives.
* **`routines.tsv`** (T6, `routines.py collect`): `key ram bank seen entry
  bytes variants images image own tags subsys confidence evidence comment`.
  `key` is `disk:track:sector:offset` or `ram:ADDR:BANK:HASH` (BANK `1`, `2`
  or `-`). `entry` the sorted entry kinds. `variants` distinct body hashes;
  `images` count; `image` the smallest image id of the most common variant
  (for disassembly). `own`, `tags` sorted, `,`-joined. Hand columns: `subsys`,
  `confidence`, `evidence`, `comment` (kept by `collect`). Sorted: coordinate
  keys in `disks.tsv` order, track, sector, offset; then `ram:` keys.
* **`calls.tsv`** (T6): `from kind to images`. Kinds in this order: `jsr`,
  `jmp`, `opr`, `op`, `list`, `r`, `w`, `rw`, `io`, `ind`. `to` is a routine
  key; `op:XX`; a list key (the `oplists.tsv` coordinate of the first op, else
  `ram:` and its `ram` column); `ADDR`; `C0XX`; `zp:XX`. Sorted by `from` in
  `routines.tsv` order, kind, `to`. Derived; may be rebuilt.
* **`labels.tsv`**: unchanged columns; keys may also be `ram:ADDR:BANK:HASH`
  (T17 documents it in `README.md`).
* **`subsys`** values: `boot`, `interp`, `ui`, `storage`, `util` (service
  code) and `setup`, `turn`, `economy`, `construction`, `activities`,
  `events`, `opponents`, `scoring` (**game logic**).

### 3.6 Reader outputs (T11-T16)

Each reader writes only: `KB/notes/<note>.md` (its own) and in `$WORK/tN`:
`labels.add.tsv` (`labels.tsv` columns, kind `code` or `data`),
`subsys.add.tsv` (`key subsys confidence evidence comment`, one row per routine
of its dossier), `vars.add.tsv` (`vars.tsv` columns), `manual.add.tsv`
(`id status evidence`, status `confirmed`, `refuted`, `open`).

The note has these sections: 1 Summary; 2 Routines (`key name subsys
confidence what`); 3 Variables; 4 Rules (each with the `H` ids it settles);
5 Differences from the manual (rows in the form of
`notes/manual-differences.md` section 1); 6 Open.

## 4. Tasks

### T0 (coordinator): preparation

1. `mkdir -p $WORK $WT`. Build `cmake-build-release` and `cmake-build-debug`;
   run `tests/run-tests.sh` once (`Success!`) as the baseline.
2. `ls $IMGDIR/*.acc | wc -l` is 36,472; `ls $XP/x/states | wc -l` is 12,684.
3. Create the worktrees for wave 1.

### T1 (sonnet): `routines.py`

**Reads:** `tools/re/reach.py` (`View`, `run_reach`, `Tracer` docstrings),
`tools/re/iosites.py` (`kind_of`, `access_of`, `read_sites`),
`tools/re/zpuse.py` (`read_image`), `tools/re/images.py` (`Layout`, `CpuView`,
`opcode_location`), `tools/re/oplist.py` (`walk`, `read_ops`, `region_of`,
`hit_index`, `locate`), `tools/re/coverage.py` (`project_image`, `offset_map`,
`offset_map_for`, `cmd_collect` for `-j` and the derived chunks),
`tools/re/op6502.py` (`decode`); `tests/re-iosites-test.sh` as the model test.

1. Write `tools/re/routines.py` as 3.1 says.
2. Write `tests/re-routines-test.sh`, add it to `tests/run-tests.sh`. Build
   images in the test (as `re-iosites-test.sh` does) with: a routine called by
   `JSR` from two places; a tail `JMP` into another entry; a branch whose arms
   are both executed; code reached only by `JMP (ind)` (orphan); a `BRK` list
   with a dispatch file whose check matches for one op and not for another; a
   `$D000` routine in bank 1 and another in bank 2; a write to `$2000`, a read of
   `$C000` and a `STA ($06),Y`. Check: entries and kinds, edges, own tags,
   closure tags, `--static` adding a routine that never ran, `-j 1` equals
   `-j 2`, a second `collect` changes nothing, a hand column survives.
3. Second game: build images of `dsk/dos33.dsk` (300 frames, as the test does),
   run `collect` on a scratch knowledge base, and report the counts of
   routines, edges and tags.
4. Add the bullet to `reverse-engineering.md`.

Checks: `bash tests/re-routines-test.sh $B`; `bash tests/re-iosites-test.sh $B`.

**Commit:** `tools/re/routines.py`, the test, `run-tests.sh`, the doc;
`re: routines.py, routines and call graph from memory images (P7 T1)`.

### T1b (sonnet): patched pages (added after review)

Added after T6's first run (78c4045, not merged): 914 of 1,394 routines got
`ram:` keys, 551 of them at `$E000-$FFFF`, and 70 % of the `list` edges missed
`oplists.tsv`. Cause: many code pages are disk sectors with a few bytes changed
at run time, spread over all four quarters (image I00040196, `$E600-$E6FF` is
d3 T10 S6 with 6 bytes changed), and the map of `coverage.py` (full sector or
64-byte quarter hits) does not place them. `oplist.py collect` places a list
from any image where a quarter around it matches and keeps the `patched`
offsets; `routines.py` decides per image, so one routine got a coordinate in
some images and `ram:` keys (one per body hash) in others. Of the 377 distinct
`ram:` list targets, 370 have an `oplists.tsv` row at that address.

**Reads:** `tools/re/routines.py`, `tools/re/kbquery.py` (`syms`),
`tools/re/provenance.py` (`find_sectors`, `disk_sectors`, `derived_sectors`),
`tools/re/coverage.py` (`offset_map`), `tools/re/oplist.py` (`locate`,
`cmd_collect`, `read_patch_rows`), `KB/README.md` (section `oplists.tsv`),
`tests/re-routines-test.sh`, `tests/re-kbquery-test.sh`.

1. **Near placement**, a new function shared by `routines.py` and
   `kbquery.py` (in `provenance.py` or a new module; `coverage.py` output does
   not change). For a page of an image region that holds code-set bytes and that
   the full/quarter map does not place: take 16-byte runs of code-set bytes in
   address order and find each on the disks and derived chunks; at the first
   run with a unique place, compare the 256
   bytes of the sector with the RAM bytes at the same alignment (clipped to the
   region); with at most 16 bytes different, the page is placed there and the
   differing offsets are its patched bytes. Two places, or more than 16
   differences: not placed. Cache by the bytes of the page, so 36k images cost
   one search per distinct page.
2. `routines.py collect` keys routines through full, quarter and then near
   placement. `routines.tsv` gets no new column; the README notes that a key
   may come from a near placement.
3. `list` edges: the key is the coordinate of the `oplists.tsv` row whose `ram`
   (and bank) is the list's address and whose `ops` equal the decoded ops; else
   the near-placed coordinate; else `ram:` as before.
4. `kbquery.py syms` uses the same placement when it inverts the map, so a
   disk key on a patched page resolves.
5. Tests: `re-routines-test.sh` and `re-kbquery-test.sh` get a page that is a
   sector with bytes changed in every quarter (placed; same key in two images
   with different changes) and one with 17 changes (not placed). The existing
   cases keep their expected output.

Checks: `bash tests/re-routines-test.sh $B`; `bash tests/re-kbquery-test.sh
$B`; `bash tests/re-iosites-test.sh $B`.

**Commit:** `routines.py`, `kbquery.py`, the helper's file, the two tests, the
doc bullets if the options or behaviour they describe change;
`re: routines.py and kbquery.py place patched pages (P7 T1b)`.

Then T6 reruns steps 2-5 from the current tip (keep its `dispatch.tsv`).

### T1c (sonnet): code set merged over images (added after review)

Added after T8's first sample: 14 of 25 routines failed, 12 of them `orphan`
entries in the middle of another routine. Cause: the X flags of an image cover
only the code that ran in that image's window. A routine that was already
running when the window began (typically waiting in a menu or screen op) shows
only its tail, after the op list, and `routines.py` makes that tail an orphan
entry. Other images show other pieces of the same code (`$ACE3`, `$ACEB` and
`$ACFB` are separate rows; 525 of 781 orphan-only routines are in at most 10
images). Also: a `JSR` target with no code in one image gives a 0-byte variant
next to the variant with code (`$00F0`).

**Reads:** `tools/re/routines.py`; `tools/re/provenance.py` (`NearPlacer`);
`tests/re-routines-test.sh`.

1. `routines.py collect` makes two passes. Pass 1: for each image, each page
   of each region (`main`, `lc1`, `lc2`, `hi`) that holds X flags gets a page
   identity: the disk placement of the page (full, quarter or near, as the
   keys use) when there is one, else the SHA-256 of its 256 bytes. The union
   of the X flags (legal opcodes only) over all images with the same identity
   is kept. Pass 2: each image is scanned with its own X flags plus the union
   of each of its pages' identities, where the union's opcode is a legal
   opcode in this image's bytes. Everything else is as before (`--static`,
   entries, keys, closure).
2. A routine row with `bytes` 0 whose `ram` and `bank` also have a row with
   bytes is dropped, and its edges into it go to that row (if exactly one).
3. `scan` (one image) does not change; `collect` documents the merge in its
   docstring and `--help`.
4. Test: two images of the same page, each with the X flags of one half of a
   routine split by a `BRK` op list (first half up to the `BRK`, second half
   after the `FF`): `collect` gives one routine with both halves and no orphan;
   a page whose bytes differ (no placement) does not take the other's flags;
   a 0-byte variant is dropped. `-j 1` equals `-j 2`.

Checks: `bash tests/re-routines-test.sh $B`; `bash tests/re-kbquery-test.sh
$B`.

**Commit:** `routines.py`, the test, the doc bullet if it changes;
`re: routines.py collect merges the code set over images (P7 T1c)`.

Then T6 reruns steps 2-5 and T8 reruns steps 1-4 with a new sample (seed 8).

### T1d (sonnet): orphans inside another body (added after review)

Added after T8's second sample (seed 8, after T1c): 8 of 25 failed, all
`orphan` entries whose code another routine's body already holds: 4 tails after
an op list's `FF` (`ram:D71E` inside `D6E5`, `ram:EC94` a lone `RTS` of `EC91`)
and 4 loop heads or branch targets (`ram:DF09` inside `DEF6`, `ram:E951` inside
`E939`). Most are pages with no disk placement, keyed by their bytes; their data
bytes differ between images, so T1c's merge does not join them.

**Reads:** `tools/re/routines.py`; `tests/re-routines-test.sh`.

1. After pass 2 of `collect`, record for every body the instruction starts it
   holds, as (key of the page identity or address and bank, address,
   instruction bytes). An entry whose kinds are only `orphan` is dropped when
   another routine's body, in any image, holds an instruction start at the same
   address and bank with the same instruction bytes. Its images and edges go to
   that routine (the one with the lowest key if several); edges into the
   dropped row go there too.
2. Entries of other kinds (`jsr`, `dispatch`, `vector`, `given`) are kept even
   when inside another body (shared tails stay routines).
3. Test: an orphan tail after a `BRK` list held by another image's body, and an
   orphan loop head inside a body, each in a page whose other bytes differ
   between the two images; both dropped and merged. A `jsr` entry inside
   another body is kept. `-j 1` equals `-j 2`.

Checks: `bash tests/re-routines-test.sh $B`; `bash tests/re-kbquery-test.sh
$B`.

**Commit:** `routines.py`, the test, the doc bullet if it changes;
`re: routines.py collect drops orphans inside another body (P7 T1d)`.

Then T6 reruns steps 2-5 and T8 reruns steps 1-4 with a new sample (seed 9).

### T1e (sonnet): marks that do not fit the bytes; static calls from data (added after review)

Added after T8's third sample (seed 9, after T1d): 6 of 25 failed. One is code
(`ram:E90B`, a `BRK` after a list whose routine start never ran); five are data
read as code. Three `static` routines are ASCII text at `$E400` (pages loaded
from d2), reached by a static `JSR` from code that never ran. Two `obs`
routines (`ram:EF56`, `ram:EF60`, image I588159a2) sit on bytes that do not
decode as the code that ran there: the page was overwritten after the code ran,
so the image's X flags do not fit its bytes. Of the sampled `obs` routines 3 of
20 failed; of the `static` ones 3 of 5.

**Reads:** `tools/re/routines.py`; `tests/re-routines-test.sh`.

1. **X flags that do not fit.** In both passes of `collect`, a page of an
   image whose own X flags conflict with its bytes (an X-flagged opcode lies
   inside the operand bytes of another X-flagged instruction, decoded from
   this image's bytes) contributes no X flags of its own: not to the pass-1
   union and not to its pass-2 code set. The merged flags of its identity
   still apply where their opcodes are legal in this image's bytes. Count such
   pages on stderr.
2. **Static calls.** A `jsr` entry found only by static tracing (its target's
   opcode is in no code set as `obs`) is kept only when the `JSR` instruction
   itself has the X flag (own or merged) in that image. Static flow inside a
   routine does not change.
3. Test: an image whose page has conflicting X flags (its own flags dropped,
   no routine there; a second image with the same page and fitting flags still
   gives the routine); a static `JSR` from unexecuted code into a data page
   (no routine) next to a static `JSR` from executed code (routine kept).
   `-j 1` equals `-j 2`; the existing cases keep their output unless they are
   one of these two cases (say which in the report).

Checks: `bash tests/re-routines-test.sh $B`; `bash tests/re-kbquery-test.sh
$B`.

**Commit:** `routines.py`, the test, the doc bullet if it changes;
`re: routines.py collect drops X flags that do not fit and static calls from data (P7 T1e)`.

Then T6 reruns steps 2-5 and T8 reruns steps 1-4 with a new sample (seed 10).

### T2 (haiku): `view.py dis`

**Reads:** `tools/re/view.py`; `tools/re/op6502.py` (`decode`, the mode
names); `tools/re/images.py` (`Layout`, `CpuView`); `tools/re/oplist.py`
(`read_ops`, `walk`).

1. Add the subcommand `dis` to `view.py` as 3.2 says. The other subcommands
   do not change.
2. Write `tests/re-view-dis-test.sh` (add it to `run-tests.sh`): build a
   `.ram`/`.lc`/`.acc` in the test with every addressing mode, an illegal
   opcode, a `BRK` list that decodes and one that does not, a bank-1 and a
   bank-2 routine at `$D000`; a symbol file; compare against an expected
   listing written in the test.
3. Add the bullet to `reverse-engineering.md`.

Checks: the new test; `bash tests/re-analysis-test.sh $B` (the old `view.py`
cases).

**Commit:** `view.py`, the test, `run-tests.sh`, the doc;
`re: view.py dis, listing with symbols and op lists (P7 T2)`.

### T3 (haiku): `kbquery.py`

**Reads:** `KB/README.md` (sections `labels.tsv`, `oplists.tsv`, `ops.tsv`),
`tools/re/coverage.py` (`project_image`, `offset_map`, `offset_map_for`),
`tools/re/provenance.py` (`disk_sectors`, `derived_sectors`, `read_regions`,
`find_sectors`), `tools/re/kb.py` (`read_tsv`).

1. Write `tools/re/kbquery.py` as 3.3 says, for the `routines.tsv` and
   `calls.tsv` formats of 3.5 (paste them into the docstring).
2. Write `tests/re-kbquery-test.sh` (add it to `run-tests.sh`): a scratch
   knowledge base built in the test (a small `.dsk`, an image that holds one of
   its sectors at a known address, `labels.tsv`, `vars.tsv` with a 2-byte row,
   `routines.tsv`, `calls.tsv`, `oplists.tsv`, `ops.tsv`); check both outputs
   against expected text, and exit 2 for an unknown key.
3. Add the bullet to `reverse-engineering.md`.

Checks: the new test.

**Commit:** `kbquery.py`, the test, `run-tests.sh`, the doc;
`re: kbquery.py, symbol files and routine dossiers (P7 T3)`.

### T4 (haiku): `vardiff.py`

**Reads:** `tools/re/statefile.py` (`read_state`, `memory_spaces`,
`load_excludes`, `SPACES`, `SPACE_ORDER`); `tests/re-statefile-test.sh` (how
it makes a state file); `explore.py --help`.

1. Write `tools/re/vardiff.py` as 3.4 says.
2. Write `tests/re-vardiff-test.sh` (add it to `run-tests.sh`): save one state
   of `dos33.dsk` with `$A2 --save-state`, make child states with
   `statefile.py poke` (one byte changed by two labels, one by all runs, one
   inside an exclude range, one in `bank2`), write `runs.tsv` (with a `timeout`
   row and a `dup` row) and `out/<run>.txt` files; compare both outputs with
   expected text.
3. Time it on `$XP/xs` (15,015 runs) with `--label '^S '`; report the time.
4. Add the bullet to `reverse-engineering.md`.

Checks: the new test; `bash tests/re-statefile-test.sh $B`.

**Commit:** `vardiff.py`, the test, `run-tests.sh`, the doc;
`re: vardiff.py, memory changes per action over explored runs (P7 T4)`.

### T5 (sonnet): manual rules as hypotheses

**Reads:** `$MAN` (every page); `KB/notes/manual-differences.md`;
`KB/notes/screens.md` section 2.

1. Write `KB/notes/manual-rules.md`. One section per reader group, in this
   order: turn (quarter sequence, income, upkeep, events, computer players,
   scoring and winning), construction, activities (commerce and charging,
   research, probes, shuttles), finance (bank, loans, trade), setup and
   storage (missions, players, saving). Under each, numbered hypotheses
   `H<group letter><n>` (T1, C1, A1, F1, S1, ...): one testable statement each,
   with its numbers, the PDF page, and `status open`.
2. Leave out what Appendix A already gave (module values; P3) and what
   `manual-differences.md` lists; refer to them.
3. A last section: words of the manual for screens and values, mapped to the
   screen ops of `screens.md` section 2 where the match is clear.

Checks: every hypothesis has a page; no hypothesis repeats a
`manual-differences.md` row.

**Commit:** `notes/manual-rules.md`; `eos: manual rules as hypotheses (P7 T5)`.

### T6 (haiku): EOS routines and call graph

**Reads:** `KB/analysis/brk-ops.txt` (header), `routines.py --help`,
`brk_ops.py` docstring (`head -30`), `KB/README.md` (section `labels.tsv`).

1. `awk -F'\t' 'NR>1 && $4!="-"{print $1}' $KB/images.tsv > $WORK/t6/rec.txt`
   (436 recording images). Run `python3 $KB/analysis/brk_ops.py $IMGDIR
   Icf9ed653 $(cat $WORK/t6/rec.txt)`. For each distinct `op addr where`, the
   check is the 4 bytes at `addr` in the first image that has the row:
   `view.py hex --image $IMGDIR/<image> --region <where> --range LO-HI`, where
   the offsets are `addr` for main, `addr - D000` for lc1/lc2, `addr - E000`
   for hi (op 00 `94EB` main gives `B1E029F0` in Icf9ed653). Bank `1` for
   lc1, `2` for lc2, else `-`; evidence
   `brk_ops.py: <image>,+N`. Write `$KB/dispatch.tsv` (3.5). Expect 105 ops (104 before T6 counted them);
   if an op has two addresses, keep both rows and report it.
2. Run, inside the memory limit, `routines.py collect --work $IMGDIR --kb $KB
   --static-images $WORK/t6/rec.txt --oplists $KB/ops.tsv --dispatch
   $KB/dispatch.tsv -j 16 $IMG`. Record the time. If it runs longer than 90
   minutes, stop it, rerun with `--images $WORK/t6/rec.txt` and report.
3. Run it a second time: `git diff --stat` of the two files must be empty.
   Run it with `-j 4` into a copy of the knowledge base; the files must be
   equal.
4. Counts for the report: routines by `seen` and by `entry`; `ram:` keys;
   edges by kind; routines with no edge in or out; `list` edges whose `to` is
   not a row of `oplists.tsv`; `oplists.tsv` rows that no `list` edge reaches.
   **If more than 5 % of the `list` edges miss `oplists.tsv`, commit and stop.**
5. Add `dispatch.tsv`, `routines.tsv` and `calls.tsv` to `KB/README.md` (text
   of 3.5).

Checks: `check-disks.sh`; steps 3 and 4.

**Commit:** `dispatch.tsv`, `routines.tsv`, `calls.tsv`, `README.md`;
`eos: routines and call graph (P7 T6)`.

### T7 (haiku): EOS memory changes per action

**Reads:** `vardiff.py --help`; `KB/ckpt-exclude.tsv`, `KB/explore-exclude.tsv`
(header and row count only).

1. For each set S in `x`, `xf`, `xs`: `vardiff.py --explore $XP/S --exclude
   $KB/ckpt-exclude.tsv --exclude $KB/explore-exclude.tsv --label '^S ' --out
   $WORK/t7/S.tsv --by-label $WORK/t7/S.labels.tsv`.
2. Run the `xs` command again; the outputs must be byte-identical.
3. Report per set: runs compared, rows, labels, rows with `changed` under 10 %
   of `runs`.

No commit (the outputs stay in `$WORK/t7`; T9 reads them).

### T8 (sonnet): hand check of routines; `oplists.tsv` routines

**Reads:** `view.py dis --help`, `kbquery.py --help`, `routines.py --help`;
`KB/routines.tsv`, `KB/calls.tsv`, `KB/oplists.tsv` (by `grep`/`awk`); `KB/notes/oplists.md`
(Limits); `KB/README.md` (sections `routines.tsv`, `calls.tsv`, `oplists.tsv`).

1. Sample: `python3 -c "import random; random.seed(7); ..."` takes 20 keys
   from the sorted `seen=obs` keys and 5 from `seen=static`. For each: make
   the symbol file of its `image` (`kbquery.py syms`), list the body with
   `view.py dis --ops $KB/ops.tsv`, read the dossier (`kbquery.py routine`).
2. Judge each: (a) the entry is where the routine starts; (b) the body has no
   code of another routine and misses none of its own; (c) the edges and own
   tags match the code. Write the table (key, a, b, c, note) to
   `$WORK/t8/sample.tsv`.
3. **If more than 2 of the 25 fail any of (a)-(c), commit nothing and stop**;
   report the failures as cases for a T1 fix.
4. `oplists.tsv` column `routine`: for every row reached by a `list` edge,
   compare with the `from` routine's `ram`. Count agreements. Read 10 of the
   disagreements (seed 7); where `routines.tsv` is right, set `routine` to the
   new address for all disagreeing rows of the same kind (say which kinds in
   the commit message); where it is not, report.

Checks: `check-disks.sh`; the counts of step 4 before and after.

**Commit:** `oplists.tsv` (if changed); `eos: routine column of oplists.tsv from routines.tsv (P7 T8)`.

**Decision after review (T8 run 4, seed 10).** Samples: seed 7 14/25 failed,
seed 8 8/25, seed 9 6/25, seed 10 3/25 (after T1b-T1e). The table is accepted
with run 4: of the 20 `obs` routines 1 failed (`d1:01:05:FA` runs on into
`AB12`, an entry only in other images); of the 5 `static` ones 2 failed
(`ram:ED58` resumes after a list; `ram:E561:-:e3b0c442` is a 0-byte variant of
an observed routine). From here on, `seen=static` rows are `hypothesis` for
the readers and do not count toward exit criteria 5 and 6. Known losses, for
T17 and T19: the `d3:12` overlay has no routines (its 4 images have X flags
that do not fit; 11 `oplists.tsv` rows lost their `list` edge), and 4 static
routines whose `JSR` never ran were dropped by T1e (`d3:10:02:77`,
`d3:10:02:8C` `store_E28C`, `d1:07:04:1C`, `d1:07:04:5F`). Duplicate rows
remain where one run-time byte changes a `ram:` hash (`ram:96DF`, `ram:D6E5`).
T8 continues with step 4.

### T9 (sonnet): variables from the diffs

**Reads:** `$WORK/t7/*.labels.tsv`, `$WORK/t7/*.tsv` (by `awk`/`grep`, not in
full); `KB/vars.tsv`, `KB/structs.tsv`, `KB/notes/data.md` section 1,
`KB/notes/screens.md` section 2, `KB/keys.tsv`; `statefile.py --help`,
`explore.py path --help`, `kbquery.py --help`; `KB/calls.tsv` (by `grep` for
the writers of an address).

1. For each label of `x.labels.tsv` that selects a game action (an op of
   `screens.md` section 2 other than 31, 33, 34, 39), list the bytes it
   changes. Group the bytes into variables (adjacent bytes that change
   together; record fields of `structs.tsv` at the live copies `$7200 +
   $280*n`, `$F000`, `$4000`).
2. For each variable: confirm with one state pair (`statefile.py peek` on
   parent and node of a run with that label: the value moves as the action
   says) and name the writers (`calls.tsv` `w`/`rw` edges to it). Add a
   `vars.tsv` row: `observed` when the state pair shows the meaning,
   `inferred` when only the writers' code does.
3. Write `KB/notes/vars.md`: method, a table per screen action (label, bytes,
   variables), the bytes that change in more than 90 % of runs (scratch; not
   added to any exclude file), the candidates left unnamed and why.
4. Count: candidate bytes (changed by a game-action label in less than 90 % of
   all runs), bytes now inside a `vars.tsv` row, bytes left.

Checks: `check-disks.sh`; every new row's evidence names a state pair or an
image range.

**Commit:** `vars.tsv`, `notes/vars.md`; `eos: variables from explored actions (P7 T9)`.

### T10 (haiku): groups, symbol files and dossiers

**Reads:** `kbquery.py --help`; `KB/routines.tsv`, `KB/calls.tsv` (by `awk`).

1. Group of each screen op:
   `setup` 3A 3B 5B 5C 60; `turn` 30 57 5E 61 69; `construction` 35 37 40 41
   42 44 45 47 48 49 6D; `activities` 36 38 50 51 52 53 64 65 66 68; `finance`
   56 6A 6B 6C 6E; `storage` 0E 0F 27 3E 3F 5D; `ui` 05 07 08 09 0A 0B 31 33
   34 39 6F 70 71 72 73 76 77; `interp`: every other op of `ops.tsv`.
2. Handlers: a routine whose `entry` has `dispatch` and whose `ram` and
   `bank` equal a `dispatch.tsv` row of op XX is a handler of XX and gets its
   group (a routine that handles ops of two groups: the first in the order of
   step 1). For each group, follow `jsr` and `jmp` edges (not `opr`) from its
   handlers. A routine reached from one group gets
   it; from several, `shared`; from none and not a handler, `rest`. Write
   `$WORK/t10/groups.tsv` (`key group`) and report the counts per group.
3. For every `image` named by a routine of the groups, write
   `$WORK/t10/syms/<image>.txt` with `kbquery.py syms`.
4. For each group G except `ui` and `interp`, write `$WORK/t10/G.txt`: the
   dossiers (`kbquery.py routine`) of its routines, largest `bytes` first.
   `shared` and `rest` go into one file `$WORK/t10/shared.txt`.
5. **If a group other than `shared` has more than 80 routines, or `shared`
   has more than 120, stop and report the counts**: the coordinator splits
   that reader by screen op before wave 5.

No commit (the outputs stay in `$WORK/t10`).

### T11-T16: readers

| Task | Model | Group file | Note | Manual section |
| --- | --- | --- | --- | --- |
| T11 | opus | `turn.txt` | `notes/turn.md` | turn |
| T12 | sonnet | `construction.txt` | `notes/construction.md` | construction |
| T13 | sonnet | `activities.txt` | `notes/activities.md` | activities |
| T14 | sonnet | `finance.txt` | `notes/finance.md` | finance |
| T15 | sonnet | `setup.txt`, `storage.txt` | `notes/setup.md` | setup and storage |
| T16 | sonnet | `shared.txt` | `notes/services.md` | - |

The coordinator gives each reader this section and its row.

**Reads:** your group file in `$WORK/t10`; `$WORK/t10/syms/`; your section of
`KB/notes/manual-rules.md`; `KB/notes/screens.md` section 2;
`KB/notes/vars.md` (the table of your screens); `KB/structs.tsv`; the rows of
`KB/oplists.tsv`, `KB/keys.tsv`, `KB/strings.tsv` that your dossiers name (by
`grep`); `view.py dis --help`, `kbquery.py --help`, `statefile.py --help`,
`explore.py path --help`, `vardiff.py --help`. T15 also `KB/notes/storage.md`;
T16 also `KB/notes/code-map.md` section 3, `KB/notes/boot.md` section 1,
`KB/notes/bytecode.md` sections 1-2.

1. For each routine of your file, list its body: `view.py dis --image
   $IMGDIR/<image> [--bank B] --from <ram> --to <end> --symbols
   $WORK/t10/syms/<image>.txt --ops $KB/ops.tsv`. The strings its lists print
   (`refs` of `oplists.tsv`) say what the screen shows; the check before a
   message says what the rule is (an error text names its test).
2. Give it a `subsys` (3.5) and, for game logic, a name: lower case,
   `verb_object` (`pay_upkeep`, `check_cash_for_module`). `inferred` from the
   code; `observed` when a state pair or a probe shows it (a `vardiff` label
   whose run changes what the name says counts). Routines of `ui`, `interp`
   and `util` need a `subsys` only.
3. Variables the code reads or writes that `vars.tsv` does not name: rows in
   `vars.add.tsv`.
4. Each manual hypothesis of your section: confirmed, refuted (with the value
   the code uses) or open, in `manual.add.tsv`. A difference goes into note
   section 5.
5. A probe or a state replay is allowed when it settles a claim in under 10
   runs of `$A2` (`explore.py path` gives the key file and probe of a node).
6. Write the note (3.6). Section 4 states each rule as the code does it: the
   condition, the variables, the constants, the order of steps.

Checks: every key of your file has a row in `subsys.add.tsv`; every game-logic
row has a `labels.add.tsv` row with `inferred` or `observed`, or a line in note
section 6 that says why not; `check-disks.sh`.

**Commit:** your note; `eos: <group> routines read (P7 Tn)`. The `.add.tsv`
files stay in `$WORK/tN`.

### T17 (haiku): merge

**Reads:** `$WORK/t11`-`$WORK/t16` `*.add.tsv`; `$WORK/t10/groups.tsv`;
`KB/README.md` (sections `labels.tsv`, `routines.tsv`);
`KB/notes/manual-rules.md`, `KB/notes/manual-differences.md` (headings);
section 5 of each reader note.

1. `labels.add.tsv` into `labels.tsv`: a new key is added; an existing key
   with the same name gets the higher confidence and the new evidence added
   after `; `; an existing key with another name is not changed and is
   listed in the report as a conflict.
2. `vars.add.tsv` into `vars.tsv` by the same rule (key `addr`).
3. `routines.tsv` hand columns: from `subsys.add.tsv`; routines of the
   T10 groups `ui` and `interp` that no reader named get `ui` or `interp`,
   `inferred`, evidence `P7 T10 group rule`.
4. `manual-rules.md`: set each `status` from `manual.add.tsv` (evidence after
   it). `manual-differences.md`: a new section `## 5. P7` with the rows of the
   readers' section 5.
5. `README.md` section `labels.tsv`: add "Code with no disk location is keyed
   `ram:ADDR:BANK:HASH`, the key of `routines.tsv` (P7)."
6. Run the T6 `collect` command again: only hand columns may differ from
   step 3 (none should).
7. Counts: routines with `subsys` `-`; game-logic routines without a
   `labels.tsv` name at `inferred` or better; `oplists.tsv` rows whose
   `list` edge comes from a routine with no `subsys`, and rows with no `list`
   edge; labels and vars rows before and after, by confidence; hypotheses by
   status.

Checks: `check-disks.sh`; `kb.py check` if it covers the files.

**Commit:** `labels.tsv`, `vars.tsv`, `routines.tsv`, `notes/manual-rules.md`,
`notes/manual-differences.md`, `README.md`; `eos: merge the P7 readers (P7 T17)`.

### T18 (sonnet): subsystem map

**Reads:** sections 1 and 4 of `notes/turn.md`, `construction.md`,
`activities.md`, `finance.md`, `setup.md`, `services.md`; `notes/vars.md`
section 1; `notes/screens.md` section 2.

1. Write `KB/notes/subsystems.md`: one section per `subsys` value: what it
   does, its entry routines (keys and names), its variables, the screens that
   reach it. Then a section "A quarter, step by step" from `turn.md`, and a
   section "For P8 and P9": the presentation entry points (P8.1) and the rule
   routines with their inputs and outputs (P9.1).

Checks: every routine named in the map is a key of `routines.tsv`.

**Commit:** `notes/subsystems.md`; `eos: subsystem map (P7 T18)`.

### T19 (haiku): close P7

**Reads:** the reports of T1-T18 (from the coordinator); this plan's section
5; the P7 section of the parent plan.

1. Check each exit criterion and write section 7 (Results) of this plan:
   met or not, with the numbers; commits by task; what differed from the plan.
2. Parent plan: under "### P7", a "Done (date)" line and 3-5 bullets of
   results, as P6 has.
3. `notes/explore.md` section 5: replace the line that says 6A is not reached
   by exploration with "6A is drawn in `xs` (P6 T13)".

**Commit:** the two plans, `notes/explore.md`; `docs: close P7 (P7 T19)`.

## 5. Exit criteria

1. `run-tests.sh` prints `Success!` after every wave; `re-routines-test.sh`,
   `re-view-dis-test.sh`, `re-kbquery-test.sh` and `re-vardiff-test.sh` pass.
2. `check-disks.sh` prints three `OK` lines.
3. `routines.py collect` is deterministic (`-j 4` equals `-j 16`) and a second
   run changes nothing (T6, T17); `vardiff.py` gives the same output twice
   (T7); T1 ran `routines.py` on DOS 3.3.
4. Hand check: at most 2 of 25 sampled routines wrong (T8).
5. Every row of `routines.tsv` has a `subsys`; every `oplists.tsv` row reached
   by a `list` edge belongs to a routine with a `subsys`; the rows with no
   `list` edge are counted (T17) and reported.
6. Every game-logic routine (3.5) has a `labels.tsv` name at `inferred` or
   better, or its reader's note says why not (count reported).
7. `vars.tsv` rows before (52) and after, by confidence; every new
   `observed` row names a state pair.
8. Every hypothesis of `manual-rules.md` has a status; differences are in
   `manual-differences.md` section 5.
9. `git diff <base>..HEAD -- tools tests lib include | grep '^+' | grep -niE
   'eos|d1_boot|archive|mission'` prints nothing.

## 6. Not in P7

* **`apple2tc --labels` (P7.5)**: moved to P9 (section 0). P9.2 needs names in
  generated C; P7's readers need them in listings, which T2 and T3 give.
* **Dynamic graphics tags.** Which `ind` stores hit `$2000-$5FFF` is a probe
  over the store sites; P8.1(b) does it.
* **Changing `ckpt-exclude.tsv`.** T9 lists scratch bytes; changing the
  exclusions would change P5's and P6's results, so it waits for a reason.
* **Reading screen values by font.** T9 compares values in state files with
  what the actions should change; reading the hi-res screen as text (P2.5's
  font) is left until a variable cannot be settled without it.
* **Re-running the op-list pipeline** (`oplist.py scan`, `collect`) on explored
  images. Op lists only in explored images stay out of `oplists.tsv`; T6
  counts the `list` edges that miss it.
* **P6 criterion 5(a)** (33, 34, 61, 5B drawn as `D OP 00`): not needed here.
* **Saved-game format.** T15 reads the save and load routines; decoding a
  saved disk stays an open question of the parent plan.

## 7. Results

Closed 2026-12-17 (T19). Criteria are numbered as in section 5. Numbers are from
the task reports (T1-T18), not recounted.

**Exit criteria**

1. **Met.** `run-tests.sh` logs for waves 0, 1, 2, 3, 5 and 6 all end in
   `Success!`. Wave 4 (T10) committed nothing, so it had no suite run. The four
   `re-*-test.sh` tests are in the suite and pass.
2. **Met.** `check-disks.sh` (run by T19): `OK d1 d1_boot.dsk`, `OK d2
   d2_archive.dsk`, `OK d3 d3_mission.dsk`.
3. **Met for `routines.py`.** `-j 4` equals `-j 16`, and a second run changes
   nothing (T6). T17 reran the collect: `routines.tsv` and `calls.tsv` are
   byte-identical (526 s). The reports do not record a second `vardiff.py` run
   (T7) or a `routines.py` run on DOS 3.3 (T1), so this result does not claim them.
4. **Not met.** Hand check: seeds 7, 8, 9 and 10 gave 14/25, 8/25, 6/25 and 3/25
   wrong. The limit is 2 of 25. The user accepted the table at seed 10, which has
   3 of 25 wrong (1 of 20 observed and 2 of 5 static). The number does not meet
   the criterion.
5. **Met.** `routines.tsv` has 396 rows and none has subsys `-` (396 before T17:
   281 set from the readers, 115 from the T10 UI/interp group rule).
   `oplists.tsv` has 757 rows. 146 have no `list` edge (counted and reported).
   None has a list edge from a routine with no subsys. Known loss (T8 decision):
   the d3:12 overlay has no routines, so 11 oplists rows lost their list edge.
6. **Met under the reader-note clause.** 36 of the 132 game-logic routines have no
   name at `inferred` or better: 8 have no `labels.tsv` row and 28 have a
   hypothesis only. The readers' section 6 lists these names as hypotheses. The
   T17 report does not quote the notes' reasons, so this rests on that report.
7. **Partly met.** `vars.tsv` had 52 rows before P7, 81 after T9 and 190 after T17
   (hypothesis 9, inferred 131, observed 50). The check that every new `observed`
   row names a state pair is not in the reports and is not claimed here.
8. **Met.** `manual-rules.md` has 97 hypotheses, each with a status: confirmed 44,
   refuted 4, open 49 (T5 first counted 97: 13 HT, 39 HC, 27 HA, 9 HF, 9 HS).
   `manual-differences.md` section 5 has 12 rows.
9. **Met.** `git diff e8f57ea..HEAD -- tools tests lib include | grep '^+' | grep
   -niE 'eos|d1_boot|archive|mission'` prints nothing (run by T19).

**Commits by task**

* T1 `1e72ba0` (routines.py); T1b `47fc5d3`, `1a69e82`; T1c `53015be`; T1d `0fdf3cc`,
  `a0aaa03` (memory); T1e `57268bd`.
* T2 `9dc9599` (view.py dis); T3 `3cad9a6` (kbquery.py); T4 `1f271ca` (vardiff.py);
  T5 `a6db723` (manual rules).
* T6 `4177514` (run 1), `e1aa9fe` (after T1c), `15b10d6` (after T1d), `1d3a0d6`
  (after T1e, final). T7 and T10 committed nothing (outputs in the scratch folder).
* T8 `1ab3fe8` (oplists.tsv routine column; 30 values changed). T9 `022f0bd`
  (vars.tsv 52 to 81, `notes/vars.md`).
* T11 `ff93c05` (turn). T12 `1fb38fe` (construction). T13 `d4e6d95` (activities).
  T14 `fa14084` (finance). T15 `13dba22` (setup/storage). T16 `19a88f1` (services).
* T17 `974c2aa` (merge). T18 `286d18d` (subsystem map).
* Plan changes: `a05d5b2` (104 to 105 ops), `dec149d` (T1b), `e335532` (T1c),
  `4002040` (T1d), `3fce9ab` (T1e), `539cb00` (T8 decision).
* T19: this commit (`docs: close P7 (P7 T19)`).

**What differed from the plan**

* `dispatch.tsv` has 105 ops, not 104 (a miscount, fixed in `a05d5b2`).
* T1b, T1c, T1d and T1e were added after review: orphans and misplaced code from
  image time windows, patched pages, and data read as code.
* T6 ran four times and T8 ran four samples. Criterion 4 is met only by the user's
  acceptance at 3 of 25.
* T1d's first run exceeded the 32 GB cap, because `pool.map` held every result. It
  now merges as results arrive (`a0aaa03`), with a peak of 5 to 5.5 GB. The
  `routines.py` collect takes 678 s at `-j 16`. One image (I68cd04b8) has no
  `.acc`, so T6 uses 435 images, not 436.
* T3's test named the game; it was sent back and fixed. T5 needed poppler-utils.
* T11 read 59 routines outside its group. Its subsys conflicts with T15 were
  settled by the coordinator's rule in T17.
* T17's first step 6 failed: the coordinator gave `rec.txt` where `rec-acc.txt`
  was needed.
* `notes/bytecode.md` section 6 had op 11 kinds 7 and 8 swapped, fixed at close.
  Kind 7 is 20 bytes from `$7BEC+20(i+1)` to `$F460`, index `$06`. Kind 8 is `$140`
  bytes from `$84C0+$140(i+1)` to `$F280`, index `$07` (inferred; dispatch at
  `$9CD4`, rule R8 in `notes/setup.md` section 4). Both the kind cells and the
  index list were swapped.
* `notes/explore.md` section 5: "`6A` is never drawn in the recordings and is not
  reached by exploration either" is replaced by "`6A` is drawn in `xs` (P6 T13)".
