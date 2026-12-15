# P3: data, text and tables (detailed steps)

Status (2026-12-15): done (T0-T21). All exit criteria are met; two were met
only by a fix after T21 (section 7.4).

This expands phase P3 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) and follows
[P0](2026-12-14-eos-p0-knowledge-base-plan.md),
[P1](2026-12-14-eos-p1-load-map-plan.md) and
[P2](2026-12-14-eos-p2-images-and-static-analysis-plan.md), all done. Read
sections 2, 3, 7 and 12 of the parent plan, and `decoded/eos/kb/notes/code-map.md`
(the P2 findings), first. Each task says what to change, how to check it and
what to commit. If a step does not work as described, stop and report; do not
improvise a different design.

P3 is a new phase. It was put before the timing work (now P5) on 2026-12-15,
for the reasons in section 2.2.

## 0. Tasks and models at a glance

Each task heading gives its complexity and the model to run it:
**simple (haiku)**: the spec fixes every rule and the tests; **moderate (sonnet)**:
needs judgement inside a fixed design, or reading 6502 code; **complex (opus)**:
open-ended analysis. Most tasks are simple on purpose: a new tool is specified
in enough detail that the model only has to implement it and pass the tests.

| Task | What | Complexity, model | Needs |
| --- | --- | --- | --- |
| T0 | Preparation | simple (haiku) | - |
| T1 | `make-images.sh`: rebuild the P2 work directory | simple (haiku) | T0 |
| T2 | `reach.py` bad paths, `gaps.py` minimum length | simple (haiku) | T0 |
| T3 | `coverage.py --rebuild`, new claim sources | simple (haiku) | T0 |
| T4 | `transforms.tsv`, the counter-XOR transform | moderate (sonnet) | T3 |
| T5 | `textfind.py`: text in all encodings, on disk | simple (haiku) | T0 |
| T6 | `sigscan.py`: Apple II signature tables | simple (haiku) | T0 |
| T7 | `valsearch.py`: known values in many encodings | simple (haiku) | T0 |
| T8 | `records.py`, `structs.tsv`, `tables.tsv` | simple (haiku) | T0 |
| T9 | `zpuse.py`: zero-page use of executed code | simple (haiku) | T0 |
| T10 | `fingerprint.py`, `view.py hgr` | simple (haiku) | T0 |
| T11 | `interp.py`: interpreter-trace summary, `ops.tsv` | simple (haiku) | T0 |
| T12 | `provenance.py ram`, `tabfind.py` | moderate (sonnet) | T5, T8 |
| T13 | `xref.py` | moderate (sonnet) | T12 |
| T14 | End-to-end test on `dos33.dsk` | simple (haiku) | T2-T13 |
| T15 | The EOS dispatcher probe | moderate (sonnet) | T11 |
| T16 | Run on EOS | simple (haiku) | T1-T15 |
| T17 | The state record and the module table | moderate (sonnet) | T16 |
| T18 | Text, tables and references on EOS | moderate (sonnet) | T16, T17 |
| T19 | The unexplained sectors | moderate (sonnet) | T16 |
| T20 | The interpreter: first reading | complex (opus) | T16 |
| T17b | Manual differences, the d3 save, the coded block, HGR page 2 | moderate (sonnet) | T17, T19 |
| T18b | `textfind.py`: stricter short strings, load order | moderate (sonnet) | T18 |
| T21 | Close P3 | simple (haiku) | all |

T2 to T11 do not depend on each other and can run in any order or in parallel
(each adds its tests to its own section of `tests/re-data-test.sh`; see rule 9).
T17, T19 and T20 can run in parallel.

## 1. What P3 produces

| Path | What it is |
| --- | --- |
| `decoded/eos/kb/analysis/make-images.sh` | Rebuilds the P2 work directory (images and access flags) from the recordings |
| `tools/re/textfind.py` | Text in every common Apple II encoding, found on the disk images |
| `tools/re/sigscan.py` | Known Apple II tables (hi-res and text row addresses, divide by 7, pixel masks, nibble tables, powers of ten) |
| `tools/re/valsearch.py` | A sequence of known values, in many encodings, scales and strides |
| `tools/re/records.py` | Shows an array of fixed-size records as columns, with a field layout if one is known |
| `tools/re/zpuse.py` | Which zero-page bytes executed code uses, and how (pointers, counters) |
| `tools/re/fingerprint.py` | Statistics per sector, to sort unknown sectors (text, code, graphics, packed) |
| `tools/re/interp.py` | Summarises an interpreter trace into op lengths and control-flow ops |
| `tools/re/tabfind.py` | Word and split (lo/hi) pointer tables whose entries hit known targets |
| `tools/re/xref.py` | References to known targets from code and data |
| `tools/re/provenance.py` | New `ram` subcommand: where a disk coordinate sits in an image |
| `tools/re/reach.py`, `gaps.py`, `coverage.py`, `view.py` | Fixes from the P2 hand check, `--rebuild`, transforms, `view.py hgr` |
| `tests/re-data-test.sh` | Unit tests of the new tools (synthetic data; no EOS) |
| `tests/re-analysis-pipeline-test.sh` | Extended with the new tools on `dos33.dsk` |
| `decoded/eos/kb/strings.tsv`, `sigs.tsv`, `structs.tsv`, `tables.tsv`, `transforms.tsv`, `ops.tsv`, `refs.tsv` | New knowledge-base files (section 3) |
| `decoded/eos/kb/claims.tsv`, `access.tsv`, `sectors.tsv` | Rebuilt without the wrong P2 claims |
| `decoded/eos/kb/analysis/interp-trace.probe` | The probe that traces the `BRK` dispatcher (EOS-specific, so it lives here) |
| `decoded/eos/kb/notes/data.md` | The state record, the text, the tables, the unexplained sectors (T17-T19) |
| `decoded/eos/kb/notes/bytecode.md` | First reading of the interpreter (T20) |
| `docs/decompiling/reverse-engineering.md` | New section "Finding data" (T21) |

## 2. Decisions, and what P2 taught

### 2.1 What P2 found that shapes P3

From `notes/code-map.md` and the P2 results:

* **The program is a bytecode machine called through `BRK`.** The handler at
  `$9300` reads an op list after each `BRK`, ended by `$FF`; each op routine
  returns in Y the number of bytes it used. 6502 analysis alone cannot see the
  game logic, the key alphabets or which strings are printed where.
* **`code-obs` claims are right; `table` and `text` claims are mostly wrong**
  (hand check of 33 claims). Causes: `dispatch.py ptrtab` (tables in zero page,
  the stack, fill bytes), `datafind.py strings` (any 4 bytes with 3 letters,
  so `dddd` and code bytes pass), `reach.py` keeping the bytes before an illegal
  opcode, and `gaps.py` claiming one- and two-instruction candidates.
* **`reach.py` ran on 17 of 378 images**, so the d3 overlays (executed during
  loading) have almost no `code-obs` claims although `access.tsv` shows they ran.
* **`$9600-$9FFF` is stored on d1 T07 with every even byte XORed with a
  counter**, so it cannot be projected onto the disk by content.
* The P2 work directory (images, `.acc` files) was in a scratch directory and is
  gone. P3 rebuilds it once (T1) in a place that is kept.

### 2.2 What the planning probes found (measured, 2026-12-15)

Before writing this plan, the disk images were scanned with short ad-hoc
scripts (not committed; T5-T8 and T16 reproduce each result with the new
tools, and T16 checks the numbers):

* **Game text is plain low ASCII in mixed case**, not high-bit ASCII. High-bit
  text is only in the boot messages on d1 (`NO LANGUAGE CARD INSTALLED`,
  `BLOAD ASM.CODE.1,A$D000`). Two formats dominate:
  * **length-prefixed** strings (a count byte, then the characters): about 616
    on d3 (41,500 bytes), 1,450 on d2, 81 on d1 (for example `$B4` then
    `You have two years to build a space station in Earth orbit. ...` at d2
    offset `$2F8`);
  * **`*`-terminated lists** (menus): `Trade..*Trade With..*Up*Down*Trade
    Now*Leave Trading*...*Tons*` at d3 T0F S01; lists on d3 tracks `0F`-`1E`
    and on d1 (the counts of the planning scan, 23 and 40, used a cruder rule).
  d1 also holds leftover text from the authors' own disk (`The authors all
  receive a program called LOADER.O, ...`), which is not game data.
* **The game-state record.** d3 T00-T03 (and each of the seven 5-track records
  on d2) is an array of 64-byte records, each starting with a length-prefixed
  name: planets (`Neptune`, `Pluto` at d3 offset `$1000`-`$13FF`), **40 module
  slots at `$1400`-`$1DFF`** (`Command`, `Logistics`, `Station Power`, ...,
  `Propulsion Unit`, `Probe`), technologies at `$2200`-`$25FF` (`Energy`,
  `Sciences`, ...), shuttles at `$2600`-`$27FF` (`Enterprise`, `Atlantis`, ...)
  and players at `$3200`+ (`New Player`). These land at RAM `$4200`-`$6FFF`
  (d3 T01 S00 at `$5000`, `loads.tsv`).
* **Numbers are big-endian and scaled by 10.** The manual's Appendix A lists,
  for Solar Collector, Energy Platform and Chemical Lab, costs 60.0, 30.0, 26.0.
  The module records hold `02 58`, `01 2C`, `01 04` (600, 300, 260) at record
  offset `$1E`; power +100, -20, -10 as signed bytes `64`, `EC`, `F6`; crew and
  life -1, -3 as `FF`, `FD`. So the module table and its meaning can be read
  from the manual, and the general lesson is: **do not assume little-endian,
  and search for known values in several encodings and scales.**
* **Hi-res tables.** d1 T0D S0A holds the row high bytes (`20 24 28 2C 30 34 38
  3C 20 24 ...`, 128 entries, then a table of `floor(2x/7)`), and d1 T0D S0B the
  row low bytes (192 entries). A search for the 192-entry high-byte table fails:
  **signature searches must accept partial runs.**
* `dos33.dsk` (tracked) holds the 6-and-2 write table at file offset `$429` and
  the read table at `$496`; d1 holds them at `$C29` and `$DD68` (and the read
  table times 4 at `$E96`). These are the checks T6 and T14 use.

### 2.3 Why P3 comes before timing

The old P3 (timing; now P5) does not depend on P3 and can start any time. P3
goes first because: (1) exploration (P6) needs each screen's key alphabet, and
those are bytecode arguments (P4), which in turn need the op lengths (T11, T15,
T20) and the strings and records they refer to; (2) the C++ data tables (P9.3)
and the game-state variables (P7.2) come straight out of the state record found
here; (3) the claims P2 left are partly wrong and every later phase reads them;
(4) most of it is cheap, well-specified tooling.

### 2.4 Disk first, RAM second

Text and records are keyed by disk coordinate (parent plan, rule 1), and a
`.dsk` image already holds the decoded bytes. So `textfind`, `sigscan`,
`valsearch`, `records` and `fingerprint` scan the **disk images** directly and
need no load map. RAM addresses are needed only to find *references* (pointer
tables and operands, T12, T13); they come from the images through
`provenance.py ram`.

### 2.5 Derived files may be rebuilt

`claims.tsv` and `access.tsv` are **derived**: tools write them from the work
directory, and nobody edits them by hand. P2's wrong claims were refuted by the
hand check in `notes/code-map.md` section 5, so P3 rebuilds them from empty with
`coverage.py collect --rebuild` (T3). This is the exception to rule 3 that the
parent plan added on 2026-12-15 (approved): the old rows stay in git history,
the refutation is written down, and the commit message says so. The same holds for `sigs.tsv` and `ops.tsv`. Files with
hand-made content (`labels.tsv`, `structs.tsv`, `tables.tsv`, `vars.tsv`,
`transforms.tsv`, the `confidence` column of `strings.tsv`) are never rebuilt:
tools that write them keep what is there and add.

## 3. Formats

All files follow P0's TSV rules (`kb/README.md`): header row, `#` comments only
where a tool allows them, `-` for empty, upper-case hex without prefix.

A **disk coordinate** in one column is written `disk:track:sector:offset`, for
example `d3:01:06:1E` (as in `labels.tsv`).

### 3.1 `strings.tsv` (written by `textfind.py`, T5)

```
disk	track	sector	offset	length	format	text	confidence	evidence
```

| Column | Meaning |
| --- | --- |
| `disk track sector offset` | Where the string starts (its first byte, which for `pascal` is the length byte and for `list` the first delimiter) |
| `length` | Bytes it occupies on disk, decimal, including a length byte or terminator. May run into the next logical sector of the same track; then `evidence` ends in `+cross` |
| `format` | `hi`, `lo`, `hiend`, `pascal`, `cstr`, `list` (section 5, T5) |
| `text` | The characters as 7-bit ASCII. `\` is written `\\`, a tab `\t`, other bytes outside `$20-$7E` as `\xNN`. For `list`, the items with their delimiters, as on disk |
| `confidence` | `inferred` when the tool writes it. A person may change it to `observed` (seen on screen) or `refuted` |
| `evidence` | `textfind:<format>` (plus `,items=N` for a list) |

Rows are sorted by disk (order of `disks.tsv`), track, sector, offset.

### 3.2 `sigs.tsv` (written by `sigscan.py`, T6)

```
sig	disk	track	sector	offset	length	detail
```

`sig` is a signature name (T6), `length` the matched bytes (decimal), `detail`
the matched part (for example `y=00-7F`).

### 3.3 `structs.tsv` (by hand, T17)

```
struct	field	offset	width	type	scale	meaning	confidence	evidence
```

`offset` is 2 hex digits inside the record; `width` decimal bytes. `type`:
`u8`, `s8`, `u16le`, `s16le`, `u16be`, `s16be`, `pstr` (a length byte then up
to `width-1` characters), `bytes`, `bits`. `scale`: the number the stored value
is divided by for display (`10` for "600 means 60.0"), or `-`.

### 3.4 `tables.tsv` (by hand, T17, T18)

```
table	struct	disk	track	sector	offset	stride	count	ram	confidence	evidence
```

One row per array of records: where the first record starts on disk, the
record size (`stride`, decimal) and number (`count`, decimal), and where it is
seen in RAM (`ram`: 4 hex digits, or several separated by `,`, or `-`).
`struct` names the layout in `structs.tsv` (or `-`).

### 3.5 Interpreter trace (written by a probe, read by `interp.py`)

A text file. The first line is exactly `# interp trace v1`. Every other line is
one executed op, five fields separated by single spaces:

```
IP OP USED DEPTH BYTES
```

`IP` 4 hex digits, the address of the op byte; `OP` 2 hex digits; `USED` decimal,
the number of bytes the interpreter advanced past `IP` (op and arguments);
`DEPTH` decimal, the nesting level of the interpreter; `BYTES` 16 hex digits, the
8 bytes in memory from `IP` on (as the CPU sees them). Lines in the order the ops
finished. Other lines starting with `#` are ignored.

### 3.6 `ops.tsv` (written by `interp.py`, T11; hand columns kept)

```
op	count	len_min	len_max	lens	flow	routine	name	confidence	evidence	comment
```

`count` executions; `len_min`, `len_max` decimal; `lens` the distinct lengths
seen, ascending, comma-separated (at most 8, then `+`); `flow` `next` (the next
op at the same depth always started at `IP+USED`), `flow` (at least once it did
not) or `-` (never followed by an op at the same depth); `routine` from
`--routines` or `-`. `name`, `confidence`, `comment` are for people (P4): the
tool writes `-` for new rows and never changes these three columns. `evidence`:
`interp:` followed by the trace file names, comma-separated.

### 3.7 `transforms.tsv` (by hand, T4)

```
transform	kind	sources	ram_lo	params	evidence
```

`sources`: the source sectors **in stream order**, comma-separated,
`disk:track:sector` each. `ram_lo`: 4 hex digits, where the decoded stream is
seen (for checks). `kind` and `params`: see T4.

### 3.8 `refs.tsv` (written by `xref.py collect`, T13)

```
from	kind	to	evidence
```

`from` and `to` are disk coordinates. `kind`: `abs` (absolute operand),
`imm-pair` (an address built from two immediates), `word-le`, `word-be`,
`split`. `evidence`: `xref:<n images>`.

### 3.9 New claim sources (`claims.tsv`, T3)

`claims.tsv` keeps its P2 format. Its `kind` values gain `record` (bytes inside
a `tables.tsv` array) and `sig` (bytes of a `sigs.tsv` row). `text` claims now
come from `strings.tsv` rows that are not `refuted` (evidence
`textfind:<format>`), and no longer from `datafind.py strings`. `classify`
counts `record` and `sig` as `data`.

## 4. Rules for whoever does this work

1. **Stage only the files each task names.** Never use `git add -A`, `git add .`
   or `git commit -a`. Run `git status --short` before each commit.
2. **Nothing about EOS goes into a tool or a test** (`lib/`, `include/`,
   `tools/`, `tests/`). EOS facts live only in `decoded/eos/kb/`. EOS paths
   appear only in commands run by T1, T4, T15-T20 and in files under
   `decoded/eos/kb/`.
3. Python 3.10, standard library only. Every new tool: `#!/usr/bin/env python3`,
   executable, `argparse`, a module docstring that says what it is for; reuse
   `kb.py` (`read_tsv`, `write_tsv`, `read_dsk`, `die`), `op6502.py`,
   `provenance.py`, `images` helpers where they fit.
4. Tools that read `.dsk` images check them against `disks.tsv` first, as
   `loadmap.py locate` does (`ID=PATH` arguments, every id, matching SHA-256).
5. Output is deterministic: sorted as stated, no dependence on dict or set order,
   no time stamps.
6. After a change to a tool, run `bash tests/re-data-test.sh cmake-build-debug`
   and the test files it already had. Before each commit, the whole suite:
   `ninja -C cmake-build-debug && (cd tests && ./run-tests.sh ../cmake-build-debug)`
   ends with `Success!`.
7. Each commit message ends with the attribution line given in the session. The
   first line follows the repository style, for example
   `tools/re/textfind: text in all encodings (P3 T5)`.
8. If a test fails, fix the code, not the test, unless the test contradicts this
   document. Then stop and report.
9. **`tests/re-data-test.sh`** is created by whichever of T2-T11 runs first, as a
   copy of the frame of `tests/re-analysis-test.sh` (`set -euo pipefail`, `trap`,
   `mktemp -d`, `FAIL:` lines, a final `re-data-test: ok`, takes the build
   directory). Each task adds one section, starting with a comment line
   `# --- T<n>: <tool> ---`, and does not change other sections. The first task
   also adds `bash re-data-test.sh "$bin"` to `tests/run-tests.sh`.
10. **A wrong claim is worse than none** (P2 rule 9). Tools that guess say so in
    `confidence`; when a rule cannot prove something, the bytes stay unclaimed.
11. Work directory: `$WORK` is a directory **outside the repository that is
    kept between sessions** (not a session scratchpad). Write its path in each
    report. `$A2` is `cmake-build-release/tools/a2run/a2run`. `$IMG` is
    `d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`.

## 5. Tasks

### T0. Preparation — simple (haiku)

1. `ninja -C cmake-build-debug`, then `cd tests && ./run-tests.sh ../cmake-build-debug`:
   it must print `Success!`. Otherwise stop and report.
2. `cmake -G Ninja -B cmake-build-release -DCMAKE_BUILD_TYPE=Release && ninja -C cmake-build-release`.
3. `decoded/eos/kb/check-disks.sh` prints three `OK` lines.
4. `python3 tools/re/coverage.py report --kb decoded/eos/kb` prints the three
   lines of P2's results (d1 `read_nonuniform=74752 claimed=24039`, d2
   `105216 ... 47520`, d3 `111104 ... 31623`). Save the output as
   `$WORK/coverage-before.txt`.
5. Choose `$WORK` (rule 11) and create it.

Nothing is committed in T0.

### T1. `make-images.sh`: rebuild the P2 work directory — simple (haiku)

Create `decoded/eos/kb/analysis/make-images.sh` (executable). It reproduces P2
T13 steps 3-6 for every recording that `images.tsv` names, into a work directory.

```
make-images.sh WORK [A2RUN]
```

`A2RUN` defaults to `cmake-build-release/tools/a2run/a2run` relative to the
repository root; the script finds the root from its own path
(`$(cd "$(dirname "$0")/../../../.." && pwd)`). Disk directory: `EOS_DISK_DIR`,
default `/home/ubuntu/eos/EOS_Crack`, as in `check-disks.sh`.

Steps, for each recording `ID` in the order of `recordings.tsv`, but only those
that occur in `images.tsv` (the `first_recording` column, and the
`recording:frame` entries of `seen`; ignore a final `+N`):

1. `tools/re/rerun.py --kb KB --a2run A2RUN $IMG ID -- --disk-log=WORK/ID.log`
2. `tools/re/images.py frames WORK/ID.log --frames F --kinds > WORK/ID.kinds`
   and the same without `--kinds` into `WORK/ID.frames` (`F` is the `frames`
   column of the recording).
3. `mkdir -p WORK/ID.snap`; `rerun.py ... ID -- --snapshot-frames=WORK/ID.frames
   --snapshot-dir=WORK/ID.snap --access-map`.
4. `tools/re/images.py build --kb KB --recording ID --snap WORK/ID.snap --kinds
   WORK/ID.kinds --out WORK/work`, then `rm -rf WORK/ID.snap` (the images are
   kept in `WORK/work`; the raw snapshots are large).

The script starts with `set -euo pipefail` and `check-disks.sh`, and prints one
line per recording.

**Verify:** run it into `$WORK`. Afterwards `git diff --quiet
decoded/eos/kb/images.tsv` (the build is idempotent and the run reproduces P2:
no new images, no new `seen` entries) and `ls $WORK/work/*.acc | wc -l` is 377.
If `images.tsv` changed, stop and report the diff.

**Commit:** `decoded/eos/kb/analysis/make-images.sh`.

### T2. `reach.py` bad paths, `gaps.py` minimum length — simple (haiku)

From `notes/code-map.md` section 5, causes 3 and 4.

**`reach.py`:** a straight-line path that runs into an illegal opcode is evidence
that the path is not code. Define a *run* as the straight-line path decoded from
one worklist address: it follows `next`, and passes through a `call` to the
instruction after it (unless the target is in `--noreturn`, which ends the run;
an `--inline-call` target continues at `pc + 3 + N`). It ends, inclusive, at the
first `branch`, `jump`, `jump_ind`, `return` or `brk`, or at a bad op. If a run
ends in a `bad-op`, claim **only** the instructions of the run that have the
`X` flag (kind `obs`), and add one output row `bad-path START END` for each
maximal stretch of consecutive unclaimed instructions of that run (`note`: the
address of the bad op). Branch and call targets found inside such a run are
not added to the worklist. (Corrected 2026-12-15: the first version stopped a
run at a `JSR`, which contradicted test 3.) With
`--keep-bad-paths` the old behaviour is kept. The summary line gains
`BADPATH bad-path bytes`.

**`gaps.py`:** new option `--min-insns N`, default `3`. A candidate with fewer
than `N` instructions (counting the terminal) is listed but never claimed
(`claimed` `no`). `--min-insns 1` gives the old behaviour.

**Tests** (section `T2` of `tests/re-data-test.sh`; synthetic images with the
same python helpers as `tests/re-analysis-test.sh`, copied):

1. `$0300: A9 00 85 10 FF` with seed `$0300`, no `X` flags: nothing claimed; one
   `bad-path` row `0300 0303`; one `bad-op` row at `$0304`.
2. The same with an `X` flag on `$0300`: `$0300-$0301` claimed `obs`; `bad-path`
   `0302 0303`.
3. `$0310: 20 20 03 FF` and `$0320: 60`: the `JSR` target `$0320` is not traced
   (it was found inside a bad run): `$0320` not claimed.
4. With `--keep-bad-paths`, test 1 claims `$0300-$0303` `static` (old behaviour).
5. `gaps.py`: an unclaimed `60` (one `RTS`) referenced by a `JSR` is listed with
   `claimed no`; `A9 01 8D 00 03 60` referenced by a `JSR` is claimed; with
   `--min-insns 1` both are claimed.

**Commit:** `tools/re/reach.py`, `tools/re/gaps.py`, `tests/re-data-test.sh`,
`tests/run-tests.sh` (if this task created the test).

### T3. `coverage.py --rebuild` and the new claim sources — simple (haiku)

**`coverage.py collect`:**

1. `--rebuild`: ignore the existing `access.tsv` and `claims.tsv` and write them
   from this run's inputs only. Without it, behaviour is unchanged (union).
2. It no longer reads `WORK/<id>.strings.tsv` unless `--image-strings` is
   given.
3. New inputs, read from the knowledge base (absent file: none):
   * `strings.tsv`: each row whose `confidence` is not `refuted` gives a `text`
     claim over its `length` bytes from its start (continuing into the next
     logical sector of the same track if it crosses; stop at the end of the
     track). Evidence `textfind:<format>`.
   * `tables.tsv`: each row gives a `record` claim over `stride * count` bytes
     from its start, continuing through the following logical sectors and
     tracks (track `t`, sector 15 is followed by track `t+1`, sector 0). Evidence
     `tables:<table>`.
   * `sigs.tsv`: each row gives a `sig` claim over `length` bytes. Evidence
     `sigscan:<sig>`.
   These claims are on disk coordinates already; they are not projected.
4. Claims from `WORK/<id>.tables.tsv` whose note is `ptrtab` are skipped (the
   `dispatch.py ptrtab` output is not trusted; see `notes/code-map.md`).

**`coverage.py classify`:** `record` and `sig` count as `data`. New option
`--rebuild`: a row the tool owns (P2's rule: `evidence` `loads.tsv`,
`claims.tsv` or `fill=`, or class `unread`) whose sector now has fewer than 64
claimed bytes goes back to class `loaded`, `confidence` `observed`, `evidence`
`loads.tsv` (if it has a `loads.tsv` row; otherwise it is left alone). Without
`--rebuild`, unchanged.

**`coverage.py report`:** the line gains `record=R sig=S` after `text=T`, and
these bytes count in `data` too (so `claimed` is unchanged in meaning). Update
the P2 test that checks the old line.

**Tests** (section `T3`): a synthetic knowledge base as in
`tests/re-analysis-test.sh` T11, with a `strings.tsv` (one string crossing into
the next sector, one `refuted`), a `tables.tsv` (two records of 200 bytes
starting at offset `$80`, so the claim runs over three sectors), a `sigs.tsv`
row, and a `WORK/<id>.tables.tsv` with one `ptrtab` and one `rts-table` row.
Check the exact `claims.tsv` rows; that `--rebuild` drops a claim row that was
in the old `claims.tsv` but has no input now, and that without it the row stays;
that `classify --rebuild` returns a tool-owned `text` sector with no claims to
`loaded` and leaves a `boot` sector alone; the exact `report` line; idempotence
(run twice, `cmp`).

**Commit:** `tools/re/coverage.py`, `tests/re-data-test.sh`, and the P2 test file
whose expected line changed.

### T4. `transforms.tsv` and the counter-XOR transform — moderate (sonnet)

`notes/code-map.md` section 4 describes how d1 T07 S09-S00 become
`$9600-$9FFF`. This task makes that a general, parameterised transform that
`coverage.py collect` uses to project claims back to the source sectors.

**`provenance.py`:** add `derived_sectors(kb_dir, dsk_bytes_by_disk)` returning,
for each row of `DIR/transforms.tsv`, the decoded stream cut into 256-byte
chunks, each with a map from chunk offset to source `(disk, track, sector,
offset)`. Kind `xor-even-counter`, params `k=HH,L=HH` (hex):

* the stream is the source sectors concatenated in the order given;
* the byte at an even stream offset is XORed with the counter `k`; odd bytes are
  copied;
* `k` and `L` are the values for the first even byte; after each even byte,
  `k = k + 1`, and if then `k > L`: `k = 1`, `L = L + 1`;
* chunk `i` maps byte `o` to source sector `i`, offset `o`.

An unknown `kind` exits with status 2 and names it. Then `coverage.py collect`
searches these chunks in each image exactly like ordinary sectors (full and
quarter hits) and projects claims and flags through the map to the **source**
sector. The collect summary gains `TRANSFORMED transformed bytes`.

**Tests** (section `T4`, synthetic): a stream of 512 bytes encoded with `k=03,L=04`
by an independent helper in the test (write the first 12 values of `k` by hand in
a comment: 3, 4, 1, 2, 3, 4, 5, 1, ...); `derived_sectors` returns the plain
bytes; an image containing the plain bytes at `$2000` with an `X` flag at
`$2101` gives an `access.tsv` row on the **second** source sector, offset `01`
(stream offset `$101`; write the mapping in a comment); an unknown kind exits 2.

**EOS row.** Add `decoded/eos/kb/transforms.tsv` with one row:
`t9600	xor-even-counter	d1:07:09,d1:07:08,d1:07:07,d1:07:06,d1:07:05,d1:07:04,d1:07:03,d1:07:02,d1:07:01,d1:07:00	9600	k=1F,L=27	notes/code-map.md section 4`.
Check it against the image of `eos` frame 14894 (`Ie77921dd` in `$WORK/work`,
from T1): the decoded stream equals `$9600-$9FFF` of that image in 2,470 of
2,560 bytes (as P2 measured). If the count differs, stop and report: the rule
or the start values are not as P2 wrote them.

**Commit:** `tools/re/provenance.py`, `tools/re/coverage.py`,
`tests/re-data-test.sh`, `decoded/eos/kb/transforms.tsv`.

### T5. `textfind.py`: text in all encodings — simple (haiku)

```
textfind.py scan --kb DIR [--min 4] DISKID=IMAGE ...      # writes nothing; prints rows
textfind.py write --kb DIR [--min 4] DISKID=IMAGE ...     # merges into DIR/strings.tsv
```

Scan each disk one **track** at a time (4,096 bytes in logical sector order), so
that strings crossing a sector boundary are found. Find candidates of each format
in this order of priority; a byte belongs to at most one string (the first format
that takes it, then the earliest start):

| Format | Rule |
| --- | --- |
| `list` | Inside a maximal run of printable low ASCII (`$20-$7E`), for each delimiter `D` in `* | / \ ^ ~ @ #`: split the run at `D`; a list is a maximal sequence of at least 3 consecutive pieces, each 1-40 bytes long and each followed by `D`. The string runs from the first byte of the first piece to the last `D`. If several `D` give a list over the same bytes, keep the one with the most items |
| `pascal` | A byte `n` with `3 <= n <= 250`, followed by `n` bytes that are all printable low ASCII. **Not** if `n` is itself in `$20-$7E` and the byte before it is printable low ASCII (then `n` is a character inside a text run, not a length) |
| `hi` | A run of bytes in `$A0-$FE` or `$8D` |
| `hiend` | A run of printable low ASCII ending in one byte `$A1-$FE` (last character with bit 7 set) |
| `cstr` | A run of printable low ASCII followed by `$00` (the `$00` is counted in `length`) |
| `lo` | A run of printable low ASCII (`$09`, `$0D` also allowed inside) |

A candidate is **kept** only if its decoded text (7-bit; for `pascal` without the
length byte; for `list` the items only) passes the **word test**:

* at least `--min` characters, at least 3 letters, at least 3 distinct letters;
* no character repeated more than 4 times in a row, except space, `.`, `-`, `=`;
* if it has at least 8 letters: vowels (`AEIOUYaeiouy`) are between 15% and 70%
  of the letters;
* at least 50% of its characters are letters or spaces;
* none of the characters `` { } | \ ^ ~ ` @ [ ] _ < > `` (a list's own
  delimiter is removed first);
* at least one *word*: a maximal run of 3 or more letters containing a vowel;
* if it has fewer than 8 characters, letters and spaces are at least 75% of it;
* every run of 2 or more letters is all upper case, all lower case,
  Capitalized, or CamelCase (`^([A-Z]+|[a-z]+|([A-Z][a-z]+)+)$`); a string of 16
  or more characters may have one run that is not.

(The last four were added on 2026-12-15, after the first version kept short
fragments of code bytes such as `{I*Pr `, `jjNl` and `Px)U`: 892 "strings" on
`dos33.dsk`.)

A `pascal` string that fails the test is not kept, and its bytes are free for the
other formats. `lo` is tried last so that a `pascal` or `list` string is not
reported twice.

(Why `list` comes before `pascal`, and the exception for printable length bytes:
on a real disk the menu list `Trade..*Trade With..*Up*Down*...` has a `.` (`$2E`
= 46) right before `*Up`, followed by 46 printable bytes. Without the rule it
would be read as a 46-byte `pascal` string cut out of the middle of the list.)

**`write`**: reads `strings.tsv` if it exists (refuse if it has a `#` line), keeps
every existing row as it is (including a person's `confidence`), adds rows whose
`(disk, track, sector, offset, format)` is new, and writes the file sorted
(section 3.1). Prints `textfind: N strings found, A added, K kept`.

**Tests** (section `T5`; a synthetic 143,360-byte image written by an inline
python block, `kb.py init` into a temporary knowledge base): one string of each
format, placed by hand, each found with the exact row; a list `Ab..*Cd..*Ef*Gh*`
whose `.` before `Ef` could be a length byte is one `list` row starting at `A`,
and no `pascal` row; a `pascal` string that
crosses from sector 3 into sector 4 has `+cross` and the right `length`; `dddddd`
(fails the repeat rule), `$64 $00` pairs, the 6502 bytes `A9 00 8D 00 C0 60`
with bit 7 set in each byte, and a run of spaces are not reported; a high-bit
`"{I*Pr "` (from real code: `FB C9 AA D0 F2 A0`) is not reported (fewer than 50%
letters or spaces, or fewer than 3 distinct letters: check which, and write it
in a comment); a `pascal` length byte followed by text that fails the test leaves
the text to be found as `lo`; `write` twice is idempotent (`cmp`), and a row
whose `confidence` was changed to `refuted` by hand stays `refuted`.

**Commit:** `tools/re/textfind.py`, `tests/re-data-test.sh`.

### T6. `sigscan.py`: Apple II signature tables — simple (haiku)

```
sigscan.py disks --kb DIR DISKID=IMAGE ... [--out FILE]   # rows of section 3.2
sigscan.py image --image WORK/<id>                         # sig region addr length detail
```

The signatures are general Apple II facts, built in the tool. With
`hr(y) = base + (y & 7)*$400 + ((y >> 3) & 7)*$80 + (y >> 6)*$28` and
`tr(r) = $400 + (r & 7)*$80 + (r >> 3)*$28`:

| `sig` | Sequence | Minimum run |
| --- | --- | --- |
| `hgr-hi-p1`, `hgr-hi-p2`, `hgr-hi-rel` | `hr(y) >> 8` for `y = 0..191`, with base `$2000`, `$4000`, `$0000` | 32 |
| `hgr-lo` | `hr(y) & $FF`, `y = 0..191` | 32 |
| `text-hi`, `text-lo` | `tr(r) >> 8`, `tr(r) & $FF`, `r = 0..23` | 16 |
| `div7`, `mod7`, `div7x2` | `x // 7`, `x % 7`, `(2*x) // 7`, `x = 0..255` | 32 |
| `mask7`, `mask7-inv`, `mask7-hi` | `01 02 04 08 10 20 40`; `7E 7D 7B 77 6F 5F 3F`; `81 82 84 88 90 A0 C0` | 7 |
| `nib62-write` | The 64 bytes `96 97 9A 9B 9D 9E 9F A6 A7 AB AC AD AE AF B2 B3 B4 B5 B6 B7 B9 BA BB BC BD BE BF CB CD CE CF D3 D6 D7 D9 DA DB DC DD DE DF E5 E6 E7 E9 EA EB EC ED EE EF F2 F3 F4 F5 F6 F7 F9 FA FB FC FD FE FF` | 32 |
| `nib62-read`, `nib62-read-x4` | A window `w` of 106 bytes with `w[v - $96] = i` (or `4*i`) for each `i`, `v` of the write table; other bytes ignored | all 64 |
| `pow10-le`, `pow10-be` | The words 1, 10, 100, 1000, 10000 as 16-bit words, ascending or descending | 5 words |
| `pow10-split` | The low bytes of those 5 words, then (directly after, or after the other order) their high bytes, ascending or descending | 10 bytes |

Matching rule for the sequence signatures: a match is a **maximal run** of bytes
equal to consecutive entries `seq[j0], seq[j0+1], ...` of at least the minimum
length. Find them by searching for every 8-byte slice `seq[j:j+8]` with
`bytes.find` and extending each hit in both directions. If the same bytes match
several `j0` (the sequences are periodic), report the smallest `j0`. Report each
maximal run once. `detail`: `y=HH-HH` (hgr), `r=HH-HH` (text), `x=HH-HH` (div,
mod), `asc`/`desc` (pow10), `-` otherwise. Sort by disk, track, sector, offset,
`sig`.

`disks --out FILE` rewrites `FILE` (a derived file, section 2.5).

**Tests** (section `T6`): a synthetic disk with `hgr-hi-p1` for `y = 0..127` only
(found, `y=00-7F`), the full `hgr-lo`, `text-lo`, `div7x2` for `x = 0..100`,
`mask7`, the write table, the read table (with arbitrary bytes in the ignored
places), `pow10-be` descending; a run of 31 `hgr-hi-p1` entries is not reported;
random bytes give nothing; `image` reports the hit at the right address and
region for an image with the write table in LC bank 2.

**Check on a real disk** (in the test, using `../dsk/dos33.dsk`):
`nib62-write` at file offset `$429` (track `00`, sector `04`, offset `29`) and
`nib62-read` at `$496` (track `00`, sector `04`, offset `96`).

**Commit:** `tools/re/sigscan.py`, `tests/re-data-test.sh`.

### T7. `valsearch.py`: known values — simple (haiku)

```
valsearch.py (--kb DIR DISKID=IMAGE ... | --image WORK/<id>)
             --values V1,V2,... [--enc LIST] [--scale LIST] [--max-stride 256] [--min-match K]
```

Values are decimal integers, possibly negative (`--values 600,-20,260`).
`--enc` (default all): `u8`, `s8`, `le16`, `be16`, `bcd`, `split`. `--scale`
(default `1,10,100`): each value is multiplied by the scale first. Encoding of
`v`: `u8` one byte if `0 <= v <= 255`; `s8` one byte if `-128 <= v <= 127`
(two's complement); `le16`/`be16` two bytes if `-32768 <= v <= 65535`
(two's complement for negatives); `bcd` one byte for `0..99`, two bytes
big-endian for `100..9999`. A value that cannot be encoded makes that
(encoding, scale) pair skipped.

**Search** (each encoding and scale; over the whole disk image as one byte array,
or each image region separately): let `P1` be the positions of `enc(V1)`. For
each `p1` in `P1`, for each position `p2` of `enc(V2)` with
`p1 + width <= p2 <= p1 + max_stride`, the stride is `s = p2 - p1`; then check
`enc(Vk)` at `p1 + (k-1)*s` for `k = 3..`. A match needs `V1`, `V2` and at least
`--min-match` (default: all) values in total. For `split`: the low bytes of the
values must be at `p, p+1, ...` and the high bytes at `q, q+1, ...` with
`1 <= |q - p| <= max_stride` (encoding as in `le16`, values `0..65535`).

Output TSV, sorted by place then encoding:
`enc scale place stride matched` where `place` is a disk coordinate
(`d3:01:06:1E`) or `region:addr`, `stride` decimal (for `split`, `q - p`),
`matched` the number of values found. Print at most 200 rows, then
`... N more` on stderr.

**Tests** (section `T7`): synthetic records of 64 bytes with a `be16` field at
`$1E` holding 600, 300, 260 found with `--values 600,300,260` as `be16 scale 1
stride 64`, and with `--values 60,30,26` as `be16 scale 10`; a signed byte field
`64 EC F6` found with `--values 100,-20,-10 --enc s8`; a split table; `bcd`;
`--min-match 2` finds a record set where the third value is different; no false
match in random bytes with 3 values (fixed seed).

**Commit:** `tools/re/valsearch.py`, `tests/re-data-test.sh`.

### T8. `records.py`, `structs.tsv`, `tables.tsv` — simple (haiku)

```
records.py show (--kb DIR --at disk:track:sector:offset DISKID=IMAGE ... | --image WORK/<id> --addr HHHH)
                --stride N --count M [--struct NAME]
```

Reads `stride * count` bytes from the start (for disk coordinates, continuing
through logical sectors and tracks as in T3). Without `--struct`, prints:

1. the records as hex, one per line, prefixed by the record number and its
   disk coordinate or address;
2. a column profile, TSV `off u8_min u8_max distinct const be16_min be16_max le16_min le16_max pstr sample`
   for each offset `o` in the record: the byte statistics over the records, the
   16-bit statistics of the pair at `o, o+1` (`-` for the last offset),
   `const` `yes` if all equal, `pstr` `yes` if in every record the byte at `o` is
   a length `n <= stride - o - 1` followed by `n` printable bytes, and `sample`
   the first 6 values in hex separated by `,`.

With `--struct NAME`: reads `DIR/structs.tsv` (or `--structs FILE`) and prints
one TSV row per record with the named fields decoded by their `type` and divided
by `scale` (printed with one decimal if scale is 10, two if 100), header = the
field names.

Add `structs.tsv` and `tables.tsv` (sections 3.3, 3.4) to `kb.py`'s
`HEADER_ONLY_FILES` and update the P0 test (`tests/re-kb-test.sh`) for the new
file count. Create both files in `decoded/eos/kb/` with their header only.

**Tests** (section `T8`): a synthetic disk with 5 records of 64 bytes (a `pstr`
name at 0, a `be16` at `$1E`, a signed byte at `$14`, a constant byte at `$17`):
the profile rows for offsets `00`, `14`, `17`, `1E` exactly; `--struct` output
exactly, with a scale of 10; records that cross a sector boundary; `--image`
mode.

**Commit:** `tools/re/records.py`, `tools/re/kb.py`, `tests/re-kb-test.sh`,
`tests/re-data-test.sh`, `decoded/eos/kb/structs.tsv`, `decoded/eos/kb/tables.tsv`.

### T9. `zpuse.py`: zero-page use of executed code — simple (haiku)

```
zpuse.py --work WORK/work [--images FILE] [--sites ZZ]
```

For each image with a `.acc` (or those listed in `FILE`, one id per line), for
each address with the `X` flag in main RAM and the LC stores (decode with
`op6502` from the image; the `.acc` index layout is that of P2 section 3.1),
count **distinct instruction sites** (image id, address) by zero-page operand:

* `izy`: `(zz),Y`; `izx`: `(zz,X)`; also counted for `zz+1` as `ptr_hi`;
* `rd`: other reads of `zz` (`zp`, `zpx`, `zpy` loads, compares, `BIT`, `ADC`...);
* `wr`: writes (`STA`/`STX`/`STY`, and the write half of `INC`, `DEC`, `ASL`,
  `LSR`, `ROL`, `ROR` on zero page);
* `rmw`: `INC`, `DEC`, `ASL`, `LSR`, `ROL`, `ROR` (also counted in `rd`, `wr`).

`zpx` and `zpy` sites count for the base `zz` only.

Output TSV `zz izy izx ptr_hi rd wr rmw images`, one row per zero-page address
used, sorted by `izy + izx` descending, then `rd + wr` descending, then `zz`.
`images` is the number of images in which it is used. `--sites ZZ` prints instead
the list `image addr mnemonic mode` of every site using `ZZ`, sorted.

**Tests** (section `T9`): two synthetic images with `.acc` files: `LDA ($E0),Y`
at two places in image 1 and one in image 2, `STA $36`, `INC $36`, `LDX $10,Y`
(`zpy`), an instruction with an `X` flag in LC bank 2; the exact table; a byte
with `X` flag whose opcode is illegal is skipped and counted on stderr.

**Commit:** `tools/re/zpuse.py`, `tests/re-data-test.sh`.

### T10. `fingerprint.py` and `view.py hgr` — simple (haiku)

```
fingerprint.py --kb DIR DISKID=IMAGE ... [--only-unexplained]
```

One TSV row per sector:
`disk track sector class claimed entropy distinct top top_pct lo_pct hi_pct legal_pct longest_run even_entropy odd_entropy`

* `class` from `sectors.tsv`; `claimed` the number of bytes of the sector with any
  row in `claims.tsv`;
* `entropy`: Shannon entropy of the 256 bytes in bits per byte, 2 decimals;
  `even_entropy`, `odd_entropy` the same over the 128 even and 128 odd offsets;
* `distinct` the number of distinct byte values; `top` the most common byte
  (lowest value on a tie) and `top_pct` its share in percent (integer);
* `lo_pct`: share of bytes in `$20-$7E`; `hi_pct`: in `$A0-$FE`;
  `legal_pct`: share of bytes that are legal opcodes in `op6502`;
* `longest_run`: the longest run of one byte value.

`--only-unexplained`: only sectors that have a `loads.tsv` row, `fill` `-`, and
`claimed < 64`.

**`view.py hgr`:**
`view.py hgr (--image WORK/<id> --addr HHHH | --kb DIR --at disk:track:sector DISKID=IMAGE ...) --out FILE.png [--scale 2]`
renders 8,192 bytes as a 280 × 192 one-bit hi-res screen: row `y` is the 40
bytes at `start + (y & 7)*$400 + ((y >> 3) & 7)*$80 + (y >> 6)*$28`, 7 pixels per
byte, bit 0 leftmost, bit 7 ignored (as `view.py png` does). From a disk
coordinate, the 8,192 bytes are 32 logical sectors from that sector on
(continuing through tracks).

**Tests** (section `T10`): a sector of one byte value has entropy `0.00`; a sector
of 0..255 has `8.00`; a sector `00 FF 00 FF ...` has `even_entropy 0.00`,
`odd_entropy 0.00`, `entropy 1.00`; the exact row for a text sector;
`--only-unexplained` filters as stated; `view.py hgr` of an image where `$2000`
is `01` and `$2400` is `03` gives pixel (0,0) set, (0,1) and (1,1) set (read
back with the PNG decoder of `tests/re-analysis-test.sh`).

**Commit:** `tools/re/fingerprint.py`, `tools/re/view.py`, `tests/re-data-test.sh`.

### T11. `interp.py`: interpreter traces — simple (haiku)

```
interp.py summary TRACE ... [--routines FILE] [--kb DIR] [--instances OUT]
```

Reads interpreter traces (section 3.5; `-` reads stdin; a file that does not start
with `# interp trace v1` exits with status 2). Reads line by line and keeps only
aggregates, so that a trace of several GB is fine.

* **Per op:** count, the set of `USED` values, and `flow`. Flow rule: keep, per
  depth `d`, the expected next IP `e[d] = IP + USED` of the last op finished at
  depth `d`. When a line at depth `d` arrives: first forget `e[d']` for every
  `d' > d` (a deeper list has ended). Then, if `e[d]` is set and the line's `IP`
  is not `e[d]`, the op that set `e[d]` is marked `flow`; if it is equal, that op
  gets a `next` observation. Then set `e[d]` from this line. An op is `flow` if it
  was ever marked `flow`, `next` if it has `next` observations only, else `-`.
  (Ops finish in the order of the trace; a nested list at depth `d+1` finishes
  before the op at depth `d` that ran it.)
* **`--routines FILE`**: TSV with columns `op` and `addr` (others ignored; `#`
  lines ignored; if one op has several addresses, list them all, ascending,
  `,`-separated). `brk-ops.txt` of the EOS knowledge base has this form.
* **`--instances OUT`**: writes TSV `ip op used bytes count`: every distinct
  `(IP, OP, USED, BYTES)` with its count, sorted by `ip`, then `bytes`.
* **Output:** without `--kb`, prints the `ops.tsv` rows (section 3.6) to stdout.
  With `--kb DIR`, merges into `DIR/ops.tsv`: the rows are computed from the
  traces given (counts are **not** added to the existing counts: the file is
  derived from exactly the traces named in `evidence`), and the columns `name`,
  `confidence`, `comment` of an existing row are kept.

**Tests** (section `T11`): a synthetic trace with ops `01` (always 3 bytes,
`next`), `02` (2 or 4 bytes), `03` (a jump: the next op at the same depth starts
elsewhere), a nested list at depth 2 between two ops at depth 1 that does not
break the depth-1 `next` rule; the exact `ops.tsv` rows; `--instances` exact;
merging keeps a hand-written `name`; running twice gives the same file; a bad
first line exits 2.

**Commit:** `tools/re/interp.py`, `tests/re-data-test.sh`, and `kb.py` if you
add `ops.tsv` to `HEADER_ONLY_FILES` (do; update `tests/re-kb-test.sh`).

### T12. `provenance.py ram` and `tabfind.py` — moderate (sonnet)

**`provenance.py ram --kb DIR --image WORK/<id> --keys FILE DISKID=IMAGE ...`**:
`FILE` has one disk coordinate per line (optionally followed by a tab and a
length and a name, kept in the output). For each, find the RAM address in the
image: use `find_sectors` (and the transforms of T4) for the coordinate's
sector; if the sector has exactly one `full` hit, the address is the hit's
address plus the offset; otherwise the row says why not (`none`, `quarter`,
`ambiguous:N`). Output TSV `key addr region len name status`. This is how a
string or a record found on disk becomes a target address in an image.

**`tabfind.py --image WORK/<id> --reach FILE --targets FILE [--max-split-gap 0] [--allow-low]`**:
pointer tables whose entries hit **known targets**. This replaces
`dispatch.py ptrtab` (P2), which looked only for plausible addresses and found
tables in zero page, the stack and fill bytes.

`--targets` is TSV `addr len kind name` (hex address; decimal length; for code
targets `len` 1). A 16-bit value `v` *hits* if `v` is a target address, or
`v + 1` is a code target (for `RTS` dispatch).

1. **Word tables** (`word-le`, `word-be`): runs of at least 4 consecutive words at
   `a, a+2, ...` that hit, with at most one miss, never the first or the last.
2. **Adjacent split tables** (`split-adj`): `lo` bytes at `a..a+n-1` and `hi`
   bytes at `a+n+g..a+2n+g-1` for `0 <= g <= --max-split-gap`, `n >= 4`, every
   `hi[i]*256 + lo[i]` hits, with at most one miss, never the first or last.
   (Try the other order too: `hi` first, `lo` after.) Implementation: for each
   distance `d` from 4 to 136 and each `a`, test whether the pair
   `(b[a], b[a+d])` hits; then look for runs of consecutive `a` of length
   `n = d - g`.
3. **Code-paired split tables** (`split-code`): in claimed code (`obs`/`static`
   rows of the reach output), two instructions with modes `abx` (or both `aby`)
   within 8 instructions of each other on one straight-line path, bases `B1 !=
   B2` with `|B1 - B2| <= 256`. Entries `i = 0, 1, ...` while
   `b[Bh+i]*256 + b[Bl+i]` hits (try both assignments of `Bl`, `Bh`; keep the
   one with more entries), at most one miss, at least 2 entries.
4. Skip any table that lies in `$0000-$01FF` or `$0400-$07FF` (unless
   `--allow-low`), whose entries are all equal, or that overlaps claimed code.
5. `confidence`: `observed` for `split-code` when both bases have the `B` flag
   in the image's `.acc`; otherwise `inferred`.

Output TSV `kind addr count hits order confidence targets`: `addr` of the first
byte (for splits, `lo` then `hi` addresses as `LLLL/HHHH`), `order` `lo-hi` or
`hi-lo`, `targets` the names of the first 5 targets hit. Sorted by `addr`.

**Tests** (section `T12`, synthetic): a word table (LE) of 6 string addresses; a
BE word table; an adjacent split table of 5 entries; a split table with a gap of
3 bytes, found only with `--max-split-gap 3`; a code-paired split table
(`LDA $3400,X` ... `LDA $3410,X`; the same at `$0700/$0710` is found only
with `--allow-low`) with `B` flags (`observed`) and without
(`inferred`); a run of `$00` words in zero page is not reported; a table of 3
entries is not reported; `provenance.py ram` returns the address for a sector at
one place and `ambiguous:2` for a sector at two places.

**Commit:** `tools/re/provenance.py`, `tools/re/tabfind.py`, `tests/re-data-test.sh`.

### T13. `xref.py` — moderate (sonnet)

```
xref.py image --image WORK/<id> --reach FILE --targets FILE [--out FILE]
xref.py collect --kb DIR --work WORK/work DISKID=IMAGE ...
```

**`image`** finds, for each target `t` with length `L` (an address in `[t, t+L)`
counts as a reference to `t`):

* `abs`: a claimed instruction (`obs`/`static`) with mode `abs`, `abx`, `aby` or
  `ind` and an operand in `[t, t+L)`;
* `imm-pair`: in claimed code, an `LDA`/`LDX`/`LDY #lo` and an `LDA`/`LDX`/`LDY
  #hi` within 6 instructions on one straight-line path, with `hi*256 + lo = t`
  exactly (either order);
* `word-le`, `word-be`: a 16-bit word equal to `t` exactly, in bytes that are not
  claimed code, outside `$0000-$01FF` and `$0400-$07FF`;
* `split`: an entry of a `tabfind` table (read from `WORK/<id>.tabfind.tsv` if
  present).

Output (`--out`, default `WORK/<id>.xref.tsv`), TSV `from kind to name`, `from` the
address of the instruction or word, `to` the target address. Sorted.

**`collect`**: for every image with a `.xref.tsv`, maps `from` and `to` to disk
coordinates (through the sector hits of `provenance`, unique `full` hits and
transforms only; anything else is counted as unmapped) and merges the rows into
`DIR/refs.tsv` (section 3.8): union, `evidence` counts images, idempotent. Prints
`xref collect: N refs, M new, U unmapped`.

**Tests** (section `T13`): each kind once, on a synthetic image; a word inside
claimed code is not a `word-le` reference; a reference into the middle of a
40-byte record is found; `collect` maps both ends and is idempotent.

**Commit:** `tools/re/xref.py`, `tests/re-data-test.sh`.

### T14. End-to-end test on `dos33.dsk` — simple (haiku)

Extend `tests/re-analysis-pipeline-test.sh` (P2 T12) after its last step:

1. `reach.py` is now run without `--keep-bad-paths`; the P2 checks still pass
   (if the `code-obs` floor fails, stop and report the numbers).
2. `textfind.py write` on `dos33.dsk`; `sigscan.py disks --out $kb/sigs.tsv`;
   `coverage.py collect --rebuild`, `classify --rebuild`, `report`.
3. Checks: `sigs.tsv` has `nib62-write` at track `00` sector `04` offset `29`, and
   `nib62-read` at `00 04 96`; `strings.tsv` has at least one `hi` row (measure the
   number, then check a floor of half of it); `zpuse.py` on the work directory
   lists at least one `izy` zero-page address; `fingerprint.py --only-unexplained`
   runs and prints a header; the whole pipeline run twice gives identical
   `claims.tsv`, `strings.tsv`, `sigs.tsv`, `sectors.tsv`.
4. Measure and report: the `report` line before and after `--rebuild`.

**Commit:** `tests/re-analysis-pipeline-test.sh`.

### T15. The EOS dispatcher probe — moderate (sonnet)

Write `decoded/eos/kb/analysis/interp-trace.probe`, a probe script
(`docs/probes.md`) that writes the interpreter trace of section 3.5 for the `BRK`
interpreter of `notes/code-map.md` section 3.

1. Disassemble `$9300-$93FF` of the image `Icf9ed653` (`$WORK/work`, T1) with
   `tools/id` or `apple2tc --asm` on a `.b33` cut from it, and find the loop at
   `$932F`: the `JSR $937A`, the instruction right after it (the **return
   site**), and how `Y` and `$E0/$E1` are used there. Write the addresses in the
   probe's header comment, with how you found them.
2. The probe is installed at the return site. At that point `$E0/$E1` must still
   point at the op just run, and `Y` must hold the bytes used. Check both by
   reading the code; if the loop adds `Y` to `$E0` before the return site, or the
   op byte is not at `($E0)`, adapt the probe (for example install it at the
   `LDA ($E0),Y` instead and compute `USED` from the next line) and say so.
3. The probe prints one line in the format of section 3.5:
   `IP` = `peek16($E0)` (plus the `Y` offset at which the op was read, if not 0),
   `OP` = the byte there, `USED` = `y`, `DEPTH` = `peek8($36)`, `BYTES` = the
   8 bytes from `IP`. It prints `# interp trace v1` once (a counter set on the
   first call).
4. **Guard:** before the handler is loaded (`eos` before frame 592), other code
   sits at `$93xx`. The probe prints only if the bytes of the return site and of
   `$932F` equal the handler's (compare 3 bytes with `peek8`).
5. **Size:** run `eos` for 20,000 frames with the probe
   (`rerun.py ... eos -- --frames=20000 --probe=... --probe-out=$WORK/eos-20k.trace`)
   and give the number of lines and bytes. Extrapolate to 500,000 frames. If a
   full run would be more than 2 GB, run `interp.py` on a named pipe
   (`mkfifo`) instead of a file in T16 and write that in the report.
6. Check: `interp.py summary $WORK/eos-20k.trace --routines
   decoded/eos/kb/analysis/brk-ops.txt` runs; every op has `len_min >= 1`; the
   op list `$2F $00 $00 $00 $10` at `$93F7` (`notes/code-map.md` section 7)
   appears with the expected IPs if `eos` reaches the keyboard read within 20,000
   frames.

**Commit:** `decoded/eos/kb/analysis/interp-trace.probe`.

### T16. Run on EOS — simple (haiku)

All in `$WORK`; images from T1 in `$WORK/work`. `KB=decoded/eos/kb`.

1. `check-disks.sh` prints three `OK` lines.
2. **BRK seeds for every image.** `python3 $KB/analysis/brk_ops.py $WORK/work
   Icf9ed653 <every image id in images.tsv> > $WORK/brk-ops-all.tsv`. Split it
   into one seed file per image and bank (`$WORK/work/<id>.b<bank>.brkseeds`, the
   `addr` column).
3. **Reach on every image with `X` flags.** For each image id in `images.tsv`
   whose `.acc` has an `X` flag: `reach.py --image $WORK/work/<id> --bank 1` and
   `--bank 2` when the `.acc` has `X` flags in LC; seeds: the `.brkseeds` file if
   any. Then up to 3 rounds of `dispatch.py indirect` and `rts` (**not**
   `ptrtab`) with `reach.py --seeds` (the union of the seed files), then
   `gaps.py` (default `--min-insns 3`) and `datafind.py tables`. Combine the two
   banks into `<id>.reach.tsv` as P2 T13 did. Report the number of images and
   the `reach` summary line of `Icf9ed653`.
4. **Text, signatures:** `textfind.py write --kb $KB $IMG`;
   `sigscan.py disks --kb $KB $IMG --out $KB/sigs.tsv`. Checks (from section 2.2;
   if one fails, stop and report): `strings.tsv` has a `pascal` row at
   `d2:00:02:F8` whose text starts `You have two years`; a `list` row at
   `d3:0F:01:00` whose text starts `Trade..*Trade With..*Up*Down*`; a `hi` row on d1 with
   `NO LANGUAGE CARD INSTALLED`; `pascal` rows for `Solar Collector` at
   `d3:01:06:40` and for `Command` at `d3:01:04:00`; `sigs.tsv` has `hgr-lo` at
   `d1:0D:0B:00` and `hgr-hi-p1` at `d1:0D:0A:00` (`y=00-7F`), `div7x2` at
   `d1:0D:0A:80`, `nib62-write` at `d1:00:0C:29`.
5. **Known values:** `valsearch.py --kb $KB $IMG --values 600,300,260 --enc be16
   --scale 1` lists `d3:01:06:5E` with stride 64, and the same offset in each of
   the seven d2 records. Put the output in the report.
6. **Collect:** `coverage.py collect --kb $KB --work $WORK/work --rebuild $IMG`,
   `classify --kb $KB --rebuild`, `report --kb $KB --list-unclaimed --top 40 >
   $WORK/coverage.txt`. Run `collect` and `classify` again (without `--rebuild`):
   nothing changes (`git diff --stat` the same before and after). The collect
   summary must show `TRANSFORMED` > 0.
7. **Zero page, fingerprints:** `zpuse.py --work $WORK/work > $WORK/zpuse.tsv`;
   `fingerprint.py --kb $KB $IMG --only-unexplained > $WORK/unexplained.tsv`.
   Check: `$E0` is in the first 5 rows of `zpuse.tsv` (it is the bytecode
   pointer); if not, report the first 10 rows and go on.
8. **Interpreter traces.** For each recording that T1 ran: `rerun.py ... ID --
   --probe=$KB/analysis/interp-trace.probe --probe-out=...` (a file or a pipe, as
   T15 decided), then `interp.py summary <all traces> --routines
   $KB/analysis/brk-ops.txt --kb $KB --instances $WORK/interp-instances.tsv`.
   Check that the run's `--hash-frames` equals that of a run without the probe for
   `eos` (a probe must not change the run).
9. Fix the P2 left-over: the `notes` of `eos_menu_1` in `recordings.tsv` become
   `same keys as eos_menu_0; not re-run in P2 or P3`.
10. `git diff --stat decoded/eos/kb`: only `access.tsv`, `claims.tsv`,
    `sectors.tsv`, `strings.tsv`, `sigs.tsv`, `ops.tsv`, `recordings.tsv` changed.
    `check-disks.sh` prints three `OK` lines.
11. **Report:** the `coverage.py report` lines before (T0) and after; the classes
    changed by `classify` (counts per class before and after, from
    `sectors.tsv`); the number of strings per disk and format; the `sigs.tsv`
    rows; the first 10 rows of `zpuse.tsv`; the number of ops in `ops.tsv` and how
    many are `flow`; the trace sizes.

**Commit:** the files of step 10, with the report numbers in the message. The
message says that `claims.tsv` and `access.tsv` were rebuilt and why (section
2.5).

### T17. The state record and the module table — moderate (sonnet)

Input: the disk images, `strings.tsv`, the manual
(`/home/ubuntu/eos/earth-orbit-stations/eos.pdf`; `pdftotext -layout` gives
text; the OCR has errors such as `21 .O` for `21.0`), `records.py`, `valsearch.py`.

1. **Map the record.** With `records.py show` on d3 T00-T03 (stride 64; start at
   `d3:00:00:00`, 256 records), list the sub-arrays: for each, its first record,
   count, and what it holds (planets, modules, technologies, shuttles, players,
   others). Use the names (`strings.tsv`) and the column profiles. Check that each
   d2 record (tracks `00 05 0A 0F 14 19 1E`) has the same layout.
2. **The module layout.** For the 40 module slots: find the fields of Appendix A
   (cost, mass, power, the three resource columns, size, category and the
   technologies required) with `valsearch.py` (several modules at a time, in the
   order of the records) and the profile. Write `structs.tsv` rows for struct
   `module` with type, scale and meaning. A field is `observed` if it equals the
   manual in at least 10 modules (say how many in `evidence`), `inferred` if it
   is consistent but checked on fewer, `hypothesis` otherwise. Unknown bytes get
   a row with `meaning` `-` and `confidence` `hypothesis`, so the whole record is
   covered.
3. The byte at offset `$2C` of each 64-byte record changes after loading (P2,
   `notes/code-map.md` section 4): say what it probably is.
4. Do the same, as far as the manual allows, for technologies and shuttles (one
   struct each). Do not spend more than a third of the task on these.
5. Write `tables.tsv` rows for each sub-array on d3 and on each d2 record, with
   the RAM address from `loads.tsv`.
6. Write section 1 of `decoded/eos/kb/notes/data.md`, "The state record": the
   layout, a table of the module fields with the manual's column next to each,
   the differences from the manual, what is unknown. Mark measured and inferred
   as `notes/boot.md` does.
7. Run `coverage.py collect` (without `--rebuild`) and `classify`, so the
   `record` claims are in.

**Commit:** `structs.tsv`, `tables.tsv`, `claims.tsv`, `sectors.tsv`,
`notes/data.md`.

### T18. Text, tables and references on EOS — moderate (sonnet)

1. **Hand check of `strings.tsv`.** Draw 30 rows with `random.Random(18)`, at
   least 5 of each format that has 5 or more rows. For each, look at the bytes
   (`view.py hex`) and say whether it is text the game uses, leftover text (like
   the authors' notes on d1), or not text. Set `confidence` `refuted` on the
   wrong rows (by hand, in the file), and report the table. If more than 3 of the
   30 are wrong, find the rule that let them through, and report it (do not
   change the tool in this task).
2. **Text groups.** Summarise where the text is: per disk and track, the formats
   and what kind of text (menus, messages, help, names, leftovers), and where it
   lands in RAM (`loads.tsv`). Compare with the manual: pick 10 phrases that the
   game should display (menu items, messages) and say whether each is found on
   disk. A phrase not found anywhere is a hint of packed text; say so.
3. **Targets.** Build target files for the steady and final images: string starts
   (`provenance.py ram` with the `strings.tsv` coordinates, `len` = length,
   `kind` `text`), record starts and arrays (`tables.tsv`), and code starts (the
   `obs` rows of each reach output, `len` 1, `kind` `code`).
4. **Tables and references.** `tabfind.py` and `xref.py image` on those images,
   then `xref.py collect`. Report: the tables found (kind, place, entries,
   targets), and for the 10 most referenced strings, which code or table refers to
   them. Expect few pointers to text: the `*` lists and the length-prefixed
   records are probably indexed by number, not by address (an op argument, P4).
   Say which it is, from what you see.
5. Any table you can identify with confidence goes into `tables.tsv` and
   `labels.tsv` (with evidence that says how to see it again).
6. Write section 2 of `notes/data.md`, "Text and references".
7. (Added after T20.) The `strings.tsv` row at `d1:0F:07:1A` (`pascal`) is the
   byte before list 0 of the `*`-lists (`notes/bytecode.md`: it starts at
   `d1:0F:07:1B`, 91 items, RAM `$B81B`). Mark the row `refuted` and add the
   correct `list` row by hand if `textfind.py` did not find it.

**Commit:** `strings.tsv`, `tables.tsv`, `labels.tsv`, `refs.tsv`,
`notes/data.md`.

### T19. The unexplained sectors — moderate (sonnet)

Input: `$WORK/unexplained.tsv` (T16), `sigs.tsv`, `view.py`, `fingerprint.py`.

1. Sort the unexplained sectors into groups by their fingerprint, and look at a
   few of each group with `view.py hex`, `view.py png` (several widths) and
   `view.py hgr`. Groups to expect: hi-res pictures (whole 8 KB screens; d1
   T1F-T21 land at `$2000-$3FFF`, so try `view.py hgr` there first), shape or
   font tables, packed data (entropy above 7.5), grids or maps (the d3 T04-T0D
   runs of `$64` and `$00`), leftover text, code that never ran.
2. **Packed data.** For sectors with high entropy: look for a run-length scheme
   (an escape byte followed by a count and a value), a token dictionary (text in
   which bytes `$80-$FF` stand for words; look for a table of words nearby) or a
   bit-packed character set (a 32- or 64-byte table of the most common letters).
   Report what you find or that you found none; do not write a decoder in this
   task.
3. For d1 T14 (`$6000-$6FFF`), d1 T08-T0B, T18, T1F-T21, d3 T04-T0D, d3 T0E: say
   what each probably is and how you know.
4. Write `labels.tsv` rows for what you can identify, with `confidence` and
   `evidence`. Write section 3 of `notes/data.md`, "Sectors that are not yet
   explained", listing every sector of `unexplained.tsv` by group with a reason
   (this is the P2 exit criterion that was met only in part).

**Commit:** `labels.tsv`, `notes/data.md`.

### T20. The interpreter: first reading — complex (opus)

Input: `ops.tsv`, `$WORK/interp-instances.tsv`, the traces (or a short one
re-made for this task), `analysis/brk-ops.txt`, `zpuse.tsv`, `strings.tsv`,
`tables.tsv`, the images. This is the groundwork for P4; it does not have to read
every op.

1. **Lengths.** Which ops always use the same number of bytes, which vary, and
   for those, how the length is decided (read the routine: a count byte, a
   terminator, a sub-op). Write the rule in the `comment` column of `ops.tsv`.
2. **Control flow.** For each `flow` op: is it a jump, a conditional jump, a call
   or a return in the bytecode? Find how it computes the target (an absolute
   address in the arguments, a relative offset, a table). Name it in `ops.tsv`
   (`name`, `confidence` `inferred` or `observed` with a probe result as
   evidence).
3. **The keyboard.** From the trace around the keyboard read at `$93FE`
   (`notes/code-map.md` section 7): which op reads the key, and which op compares
   it with constants and chooses where to go. If you can, decode the key
   alphabet of one screen (the main menu) and write it in the note; `keys.tsv` is
   P4's.
4. **Text output.** Which op prints a string, and how the argument names the
   string (an address, a list and an item number, a record field). Check on one
   example by matching a string printed on screen with its op instance.
5. **Zero page.** From `zpuse.tsv`, name the interpreter's pointers and counters
   (`$E0/$E1` op pointer, `$36` depth, `$32/$34` dispatch); write `vars.tsv` rows
   with `confidence` and `evidence`.
6. Write `decoded/eos/kb/notes/bytecode.md`: the op list format, the table of ops
   found so far (op, length rule, name, how known), the control-flow ops, the key
   and text ops, and a list of open questions for P4. Mark measured and inferred.

**Commit:** `ops.tsv`, `vars.tsv`, `notes/bytecode.md`.

### T17b. Manual differences, the d3 save, the coded block, HGR page 2 — moderate (sonnet)

Added 2026-12-15 after T17, T19 and T20 (user review). Runs in parallel with
T18; it does not touch T18's files (`strings.tsv`, `refs.tsv`, `labels.tsv`,
section 2 of `notes/data.md`).

1. **The game files are the authority, not the manual.** Write
   `decoded/eos/kb/notes/manual-differences.md`: every place where the disks
   disagree with `eos.pdf` (the five module values of `notes/data.md` section 1,
   and any other difference T17 or T20 found, such as the T17 step 3 note that
   the `$2C` byte is in the technology records), each with the disk coordinate,
   the disk value, the manual value, the manual page, and how to see it again.
   State at the top that the disk value is what the game uses. Link it from the
   top of `decoded/eos/kb/README.md` (a short paragraph after the opening one,
   not buried in the format sections) and from `notes/data.md` section 1, which
   keeps its table but points to the new note. Later phases add to this note.
2. **Is d3 a saved game?** d3 is the "mission disk" that the game can write
   from its main menu, so its state record (d3 T00-T03) may be a saved game,
   not a clean new mission. Compare d3 T00-T03 byte by byte with the Research
   record of d2 (T00-T03) and list every difference with its field
   (`structs.tsv`, `tables.tsv`): quarter or turn counters, cash, player names,
   module or technology state, the `$2C` technology bytes, the tail at
   `3C00-3FFF`. Do the same for the other d3 tracks that hold data (T04-T0E, the
   `$00`/`$64` grid; T14 text): are they the same as d2 or d1 sectors, or only
   on d3? Say whether d3 looks freshly created or played (measured differences,
   inferred verdict). Then look for how a game is saved: the RWTS write routine
   (`nib62-write`, `sigs.tsv`), which code calls it and with what track and
   sector list and which RAM range (read the code in the images; a probe if
   needed), and whether any recording in `recordings.tsv` writes to a disk.
   Do not record new key files in this task; if a save recording is needed,
   describe it (menu path, expected sectors) for P4. Write the result as section
   4 of `notes/data.md`, "The mission disk and saving".
3. **The coded block.** T19 found the counter-XOR block covers 40 sectors,
   `$4000-$67FF` (d1 T07 S0F..S00, T08 S0F..S00, T09 S0F..S08), start state
   `k=1, L=3` at `$4000`; `transforms.tsv` has only `t9600`. Check the existing
   row against this (its `ram_lo` and sources), then add the rows needed so the
   whole block is described, with `params` checked by decoding (the decoded bytes
   must equal image `Id195c12b` where T19 found they do). Then `coverage.py
   collect --kb $KB --work $WORK/work $IMG` (without `--rebuild`) and `classify`,
   and report the `report` line before and after.
4. **HGR page 2.** `$4000-$5FFF` is the second hi-res page. The coded block and
   the state record (T17: `$4000` + offset) both live there, so the game
   probably never shows page 2, but check it: does any executed code touch
   `$C055` (or `$C054`), and does the display ever show page 2 while hi-res is
   on (a probe on the soft switches, or the `X` flags and the disassembly of the
   images)? Write the answer, measured, in `notes/code-map.md` section 8 ("What
   is not known") or a new short section, and a short note in
   `notes/data.md` section 4. If page 2 is shown, stop and report: the `$4000`
   regions above would then be screen memory at some times.

**Commit:** `notes/manual-differences.md`, `README.md`, `notes/data.md`,
`notes/code-map.md`, `transforms.tsv`, `claims.tsv`, `sectors.tsv`,
`access.tsv` (if changed), and any probe under `analysis/` that a measured
claim rests on.

### T18b. `textfind.py`: stricter short strings, load order — moderate (sonnet)

Added 2026-12-15 after T18, whose hand check found 12 wrong rows in 30 (limit 3):
all 5 `hi`, 3 `hiend`, 3 `lo`, 1 `pascal` (code, sound data, tile numbers, an
alphabet table). The word test lets a 4-5 character run through on one 3-letter
word, and 61 more short `hi`/`hiend`/`lo` rows are probably wrong the same way.
It also missed real text: d1 T0F loads downward (S07 at `$B800`, S06 above it),
so the track read in ascending sector order cuts its lists, and 4 of T18's 9
manual phrases (Place Mod, Rotate It, Tools Menu, Next Quarter) have no row. See
`notes/data.md` section 2. A wrong claim is worse than none (rule 10).

1. **Stricter short strings.** For `hi`, `hiend` and `lo` (not `pascal`, `list`,
   `cstr`), a candidate is kept only if it has at least 8 characters **and**
   either a space between two letters or at least two words (word test). Keep the
   other rules.
2. **Length bytes inside text.** T18's wrong `pascal` row (`d3:1D:02:59`, length
   `09` inside `*Methane `): extend the `pascal` exclusion so a length byte is
   rejected when the byte before it **and** the byte after its last character are
   both printable low ASCII (it sits inside a text run). Keep this rule only if it
   rejects that row and still keeps every `pascal` row named in T16 step 4 and the
   T17 names; otherwise drop it and say so.
3. **Load order.** New option `--loads`: read `loads.tsv` of the knowledge base;
   for each track whose sectors all load to RAM in descending sector order
   (higher logical sector at a lower `ram_lo`, consistently, in every row for that
   track), scan the track in **descending** logical sector order. A string that
   crosses then continues into the next lower sector; its `evidence` ends in
   `+crossdown`. `coverage.py collect` follows `+crossdown` (continue into the next
   lower logical sector of the same track; stop at sector 0); update its T3
   section of tests to cover it. Without `--loads`, unchanged.
4. **Coded sectors.** With `--loads`, also skip sectors that are a `sources` entry
   of a `transforms.tsv` row: their disk bytes are not what the game reads.
5. **`write` retires old rows.** A row of the existing file whose `confidence` is
   `inferred` and whose `evidence` starts `textfind:` but which this run does not
   produce gets `confidence` `refuted` and `,retired` appended to `evidence` (kept,
   not deleted; deterministic). Rows marked `observed` or `refuted` by a person are
   never touched. The summary line gains `, R retired`.
6. **Tests** (section `T5` of `tests/re-data-test.sh`; extend, do not weaken): a
   5-character high-bit word (`HELLO`) is not reported, an 8-character one with a
   space (`HI THERE`) is; a 2-word `lo` string is kept, a 6-letter `lo` one is not;
   the length-byte rule of step 2; a synthetic track with a `loads.tsv` that loads
   downward and a list crossing from sector 7 into sector 6 is one row with
   `+crossdown` and `coverage.py collect` claims both parts; a transform source
   sector is skipped; `write` retires a row and leaves a hand-`refuted` and an
   `observed` row alone; idempotence. `tests/re-analysis-pipeline-test.sh` (T14):
   re-measure the `hi` count on `dos33.dsk` and set its floor to half of the new
   count, saying both numbers in the commit message.
7. **Run on EOS.** `textfind.py write --kb $KB --loads $IMG`. Checks (stop and
   report if one fails): every T16 step 4 string is still there; T18's
   `d1:0F:07:1B` list row is still there; Tools Menu, Place Mod and Next Quarter
   are now inside a row (Rotate It too, or say why not). Report the rows added,
   retired, and the count per disk and format.
8. **Hand check again.** Draw 30 of the rows that are not `refuted`, with
   `random.Random(181)`, at least 5 of each format that has 5 or more, as T18 step
   1 did. At most 3 may be wrong; set those `refuted` by hand and report the table.
   If more than 3 are wrong, stop and report the rule that let them through.
9. Add a short paragraph to `notes/data.md` section 2 saying what changed and the
   new hand-check result.

**Commit 1:** `tools/re/textfind.py`, `tools/re/coverage.py`,
`tests/re-data-test.sh`, `tests/re-analysis-pipeline-test.sh`
(`tools/re/textfind: stricter short strings, load order (P3 T18b)`).
**Commit 2:** `decoded/eos/kb/strings.tsv`, `notes/data.md`
(`eos: strings.tsv with the stricter textfind (P3 T18b)`). The claims are rebuilt
by T21 step 6.

### T21. Close P3 — simple (haiku)

1. Add a section "Finding data" to `docs/decompiling/reverse-engineering.md`, in
   general form, from section 12 of the parent plan and what P3 measured: scan
   the disk first; text encodings (and that EOS used none of the high-bit
   ones); the word test; known values in several encodings and scales (EOS's
   big-endian numbers); records and strides; signature tables and partial runs;
   pointer tables only against known targets; zero-page histograms; fingerprints
   for packed data; tracing an interpreter at its dispatcher. Describe each new
   tool in one paragraph with its command line.
2. Update `decoded/eos/kb/README.md`: the new files and formats (section 3), the
   claim kinds, and the rule of section 2.5 (derived files may be rebuilt).
3. In the parent plan, under P3, add `Done (YYYY-MM-DD): see
   2026-12-15-eos-p3-data-text-tables-plan.md` and replace the P3 bullets with a
   short description of what was done. Change nothing else.
4. In this document, change the status line and add a *Results* section: commits,
   the numbers of T14 and T16, the hand-check tables of T18, and anything that
   differed from this plan.
5. (Added after T20.) Correct the key-compare statement: `notes/code-map.md`
   section 7 and the `keys.tsv` paragraph of `decoded/eos/kb/README.md` say that
   no 6502 code compares `$03` with constants. `notes/bytecode.md` (T20) found
   the compare: op 08 runs `CMP $9766,X` at `$97C7` over a 12-byte key table.
   Fix both places to say so and point to `notes/bytecode.md`; keep the rest.
6. (Added after T18.) Rebuild the derived files once more, so the rows T18 set
   to `refuted` and the T17b transforms are reflected exactly:
   `coverage.py collect --kb $KB --work $WORK/work --rebuild $IMG`,
   `classify --kb $KB --rebuild`, then the same two without `--rebuild` (no
   change). Put the `report` lines in the *Results* section, and commit
   `claims.tsv`, `access.tsv`, `sectors.tsv` with the docs.
7. In the *Results* section, list the tool limits found in P3 for a later
   phase: `records.py` rejects strides above 256; `structs.tsv` has no 32-bit
   type; `view.py hgr --kb --at` reads sectors in ascending order, wrong for
   disks that load downward; `dispatch.py keys` does not see table compares;
   T16's per-bank reach files (`<id>.bN.reach.tsv`) instead of one combined file.
8. In the *Results* section, note that `decoded/eos/eos_menu_0.keys` was
   corrected on 2026-12-15 (before, it was a copy of `eos_menu_1.keys`): every
   P3 result named `eos_menu_0` (T1 images, T16 traces) is `eos_menu_1`'s run;
   the re-run is P4.0 of the parent plan. Do not re-run it in P3.
9. Run the whole suite; it prints `Success!`.

**Commit:** the docs and plan files named above, and the files of step 6.

(T21 runs after T17b and T18b are merged.)

## 6. Exit criteria

* `tests/re-data-test.sh` passes, and `tests/run-tests.sh` runs it and prints
  `Success!`; the extended `tests/re-analysis-pipeline-test.sh` passes.
* `check-disks.sh` prints three `OK` lines.
* `claims.tsv` and `access.tsv` are rebuilt from every image with access flags,
  with no `ptrtab` claims, and with `$9600-$9FFF` projected onto d1 T07.
* `strings.tsv` exists; its hand check (T18) finds at most 3 wrong rows in 30, or
  the cause is reported.
* `structs.tsv` describes the module record with at least cost, mass and power
  `observed` against the manual; `tables.tsv` lists the sub-arrays of the state
  record on d3 and d2.
* `sigs.tsv` holds the hi-res and nibble tables of d1.
* `ops.tsv` lists every op seen in the traces with its lengths and flow.
* Every read non-uniform sector with fewer than 64 claimed bytes is listed in
  `notes/data.md` with a group and a reason.
* `notes/data.md` and `notes/bytecode.md` exist.
* `grep -rniE 'eos|d1_boot|archive|mission' tools/re tests/re-data-test.sh
  tests/re-analysis-pipeline-test.sh` finds nothing new in P3.

## 7. Results

Closed on 2026-12-15 by T21. Work directory: `/home/kjaget/eos/p3-work` (images
in `work/`; task outputs in `t14`, `t16`, `t17`, `t17b`, `t18`, `t18b`, `t19`,
`t20`, `t21`). Numbers are measured unless marked inferred.

### 7.1 Commits

`git log --oneline 0b81f74~5..HEAD` lists 33 commits, oldest first. T21 adds
the commit that closes P3.

`335209c` T7 `valsearch`; `ef05016` T10 `fingerprint`, `view.py hgr`; `b738210`
test header; `9075ce1` T11 `interp.py summary`; `0b81f74` plan T5 word test;
`3ffc13b` T6 `sigscan`; `7120910` T8 `records`, `structs.tsv`, `tables.tsv`;
`54111db` `kb.py` header-only `ops.tsv`; `23bf3e3` T5 `textfind`; `9ad7809` T1
`make-images.sh`; `8184921` T2 reach bad paths, `gaps --min-insns`; `5954c73`
test comment; `b05b6db` T3 `coverage --rebuild` and claim sources; `de305ed`
T4 transforms; `9f3258c` T15 trace probe; `5c909d5` T15 key-read list;
`ac0f851` T12 `provenance ram`, `tabfind`; `f244fc0` plan T12; `0480d9c` T13
`xref`; `4feb589` T14 pipeline test; `209e313` T16 run on EOS; `1f79d79` T17
state record and module table; `b8a1d24` T20 interpreter; `c241a7e` T19
unexplained sectors; `8cd533c` plan T17b, T18 step 7, T21 steps 5-7; `2b1cba1`
T18 text, tables, references; `8887c9e` `eos_menu_0.keys` corrected; `0416abf`
plan T18b and T21 step 8; `6df2c88` T17b manual differences, the d3 save, the
coded block; `7950447` mission header bytes `1A-1B`; `581905a`
`eos_menu_0.keys` selects the first mission; `b0d52d5` T18b `textfind`;
`eba2e0f` T18b `strings.tsv`.

### 7.2 Numbers

**T14, `dos33.dsk`** (`t14/pipeline-run1.log`, measured). Before `--rebuild`:
`claimed=6176 code=4109 data=2067 text=0 record=0 sig=0 unclaimed=20960`. After:
`claimed=7112 code=4109 data=1415 text=1588 record=0 sig=194 unclaimed=20024`.
The hi-string floor was 92 at T14 (185 hi strings, half). T18b measured 97 hi
rows, so the floor is 48.

**T16, EOS** (`WORK/coverage-before.txt`, `WORK/coverage.txt`, commit `209e313`,
measured). Before, from the P2 claims: d1 claimed 24039, text 13095, unclaimed
50713; d2 47520, 26234, 57696; d3 31623, 28436, 79481. After T16: d1 36190,
text 3151, unclaimed 38562; d2 96147, 13594, 9069; d3 78065, 10854, 33039.

**T21 rebuild** (step 6, measured; `t21/report-before.txt`,
`t21/report-after.txt`). The derived files were rebuilt from empty:

```
coverage.py collect --kb decoded/eos/kb --work WORK/work --rebuild d1=... d2=... d3=...
  collect: 377 images, 3558804 projected bytes, 1318537 unprojected claimed bytes, 1394286 transformed bytes
coverage.py classify --kb decoded/eos/kb --rebuild        -> classify: 33 sectors changed
coverage.py collect (no --rebuild), classify (no --rebuild) -> classify: 0 sectors changed
```

The second collect and classify changed nothing. `claims.tsv`, `access.tsv` and
`sectors.tsv` are byte-identical to the rebuilt files (`cmp`). `access.tsv` is
the same as before the rebuild.

Report lines, before the rebuild:

```
d1: read_nonuniform=74752 claimed=42841 code=13675 data=26034 text=3132 record=0 sig=1028 unclaimed=31911
d2: read_nonuniform=105216 claimed=105216 code=7 data=91615 text=13594 record=66527 sig=0 unclaimed=0
d3: read_nonuniform=111104 claimed=79025 code=5362 data=62809 text=10854 record=9299 sig=0 unclaimed=32079
```

After the rebuild (the same after the second run):

```
d1: read_nonuniform=74752 claimed=42358 code=13675 data=24637 text=4046 record=16 sig=1028 unclaimed=32394
d2: read_nonuniform=105216 claimed=105216 code=7 data=92701 text=12508 record=67613 sig=0 unclaimed=0
d3: read_nonuniform=111104 claimed=79009 code=5362 data=62968 text=10679 record=9451 sig=0 unclaimed=32095
```

The rebuild also changes the list of unexplained sectors: see criterion 8 in
section 7.4.

### 7.3 Hand checks

**T18, strings** (30 rows, `random.Random(18)`, script `WORK/t18/draw.py`;
table from `notes/data.md`, section 2.1, measured by hand with `xxd`): 12 of 30
wrong (hi 5, hiend 3, lo 3, pascal 1), 2 leftovers or fragments, 16 game text or
data. The cause: the word test let short `hi`, `hiend` and `lo` runs through
(3 letters with a vowel, 75% letters, no repeats), and sound data and code
bytes passed. T18b added the rule that stopped them (section 2.8 of
`notes/data.md`).

| Row (disk track sector offset) | Format | What it is | Verdict |
| --- | --- | --- | --- |
| d1 0B 0D 7A | cstr | bank and loan menu items (`Loan Limit..*Deposit*...*Technolog`) | game text |
| d1 0A 0B C0 | cstr | `Infinite Device*` between `$FF` fill | text (use not known) |
| d1 0F 07 7B | cstr | middle of list 0 (`k*Archive Disk*New Game*...`) | game text, starts mid-item |
| d3 14 01 55 | cstr | `Error!*VICTORY!*...MESSAGE FROM EOS CENTRAL..*` | game text |
| d2 21 0D F8 | cstr | ` Plant*F` then data | text fragment (cut off by the next record) |
| d1 10 07 B2 | hi | `F5 A5 F4 E5 F8` = `STA $F4 / LDA / SBC` | **wrong**: code |
| d2 15 06 74 | hi | `C4 C5 C6 C7` after `48 49 4A 4B`: module tile numbers | **wrong**: data |
| d3 0F 02 B6 | hi | `BD C9 F0 E9` = `LDA $F0C9,X / SBC` | **wrong**: code |
| d1 10 07 AC | hi | `F6 A5 F5 E5 F9`: code | **wrong**: code |
| d2 10 08 F4 | hi | `C8 C9 CA CB`: tile numbers | **wrong**: data |
| d1 01 05 E5 | hiend | `48 4C 45 AA` = `PHA / JMP $AA45` | **wrong**: code |
| d1 02 05 88 | hiend | `OFFSET  Y` in an assembler listing (`ISORG-ISOBJ`) | leftover (authors' source) |
| d3 18 01 4E | hiend | the library text on the planets and moons, 2,910 bytes | game text (starts 3 characters late, ends on a stray byte) |
| d1 01 05 D9 | hiend | `HLE*` again (`48 4C 45 AA`) | **wrong**: code |
| d1 01 04 A6 | hiend | `HLE*` again | **wrong**: code |
| d3 11 01 9C | list | `Shuttle Mission*Launch*Own*Ton*...Orbital*` | game text |
| d1 0A 0F 86 | list | `/Built * Sup Crew* Mis Crew*/Orbiting:*...` | game text |
| d3 13 01 00 | list | `is building his station..*is changing status on modules..*` | game text |
| d3 1E 04 00 | list | the 16 company names (`Valley Energy*Middle Fork Chemical*...`) | game text |
| d3 17 08 71 | list | ` * * *Mines ores used to refuel Cargoliners*` | game text |
| d1 18 03 00 | lo | `VIVVPVVIVVLUUIUULUUIUU` (sound data, group J of section 3) | **wrong**: data |
| d2 08 0C 2B | lo | `it wins!  *Focus research efforts in Construction ...` | game text, starts mid-sentence |
| d1 0E 0F D6 | lo | `tuvw`, the end of an alphabet table `abc..defg...` | **wrong**: data |
| d1 18 04 E4 | lo | `UUMVVIVVPVVIVVSRRsTISPS` (sound data) | **wrong**: data |
| d3 1A 02 64 | lo | ` protein crystal production in space*large quantities of pure hormones...` | game text |
| d3 1D 02 59 | pascal | `09 *Methane ` inside `...surface on` / `gases sublimed` | **wrong**: a piece of a longer text, `09` is not a length |
| d3 00 0E 00 | pascal | `Uranus` (planet record) | game data |
| d2 0C 06 30 | pascal | `Discovery` (shuttle record) | game data |
| d3 00 08 4A | pascal | `Phobos` (moon slot of a planet record) | game data |
| d2 0F 04 00 | pascal | `Venus` (planet record) | game data |

**T18b, strings** (30 rows, `random.Random(181)`, `WORK/t18b/draw.txt`):
2 of 30 wrong. Both are `hi` rows of graphics bytes in d1 T1F S09 (`d1:1F:09:3A`,
`d1:1F:09:5C`); they and the identical neighbour `d1:1F:09:4C` are `refuted`.
Two more rows are the authors' leftovers (`LISTING Y`, `Campus Drive`). The
table is in `WORK/t18b/draw.txt`; `notes/data.md`, section 2.8, gives the result
in prose only.

### 7.4 Exit criteria (section 6)

10 of 10 met. Criteria 8 and 10 were not met at T21 and were fixed after it
(the notes on each say how).

1. **Met.** `tests/re-data-test.sh` passes (`re-data-test: ok`), the pipeline
   test passes (`re-analysis-pipeline-test: ok`), and the suite prints `Success!`
   (section 7.6).
2. **Met.** `check-disks.sh` prints three `OK` lines.
3. **Met.** `claims.tsv` and `access.tsv` have no `ptrtab` rows. `collect
   --rebuild` printed 1,394,286 transformed bytes. The `t9600` source is d1 T07
   S00-S09, and those sectors carry `code-obs` claims. `access.tsv` came out
   unchanged.
4. **Met** (by the cause, and the fix). `strings.tsv` exists with 1,456 rows.
   The T18 check had 12 of 30 wrong; the cause is in 7.3. T18b's second check has
   2 of 30 wrong.
5. **Met.** `structs.tsv` has `cost` (37 of 39 modules equal the manual), `mass`
   (39 of 39) and `power` (38 of 39), all `observed`. `tables.tsv` has 57 rows:
   the six sub-arrays of d3 T00-T03, the six of each d2 record, the briefings and
   `star_list_table`.
6. **Met.** `sigs.tsv` has 19 rows for d1: `hgr-hi-p1`, `hgr-lo`, `div7x2`,
   `nib62-write`, `nib62-read`, `nib62-read-x4`, and the masks.
7. **Met.** `ops.tsv` has 84 ops. A fresh `interp.py summary` over the seven
   traces gives the same 84 ops with the same lengths and flow. It went to
   `WORK/t21/ops-from-traces.tsv`; `ops.tsv` was not changed.
8. **Not met.** After the rebuild, 198 read non-uniform sectors have fewer than
   64 claimed bytes (d1 100, d3 98, d2 none). 196 of them are in the list of
   `notes/data.md` section 3.1. Two are not: **d1 T02 S05** (53 claimed bytes)
   and **d1 T18 S04** (10). Neither is in the 264-sector list of T16
   (`unexplained.tsv`). Also, 68 of the 264 now have 64 or more: d1 T07-T09
   (30, the group A block), d2 (34) and d3 T02 S02-S05 (4, the technology
   records). Section 3.1 of `notes/data.md` is not changed in T21; the two
   sectors need a group and a reason.
   *Fixed after T21:* d1 T18 S04 joins group J (sound data, same form as S03),
   d1 T02 S05 is the new group U (the authors' leftover assembler source), and
   `notes/data.md` 3.6 gives the counts per group now. **Met.**
9. **Met.** `notes/data.md` and `notes/bytecode.md` exist.
10. **Not met.** The grep finds 14 lines. 10 are references to earlier plan
    documents in `tools/re`, and were there before P3. Four were added in P3 (the diff from
    `ede059d`): `tests/re-data-test.sh` lines 262, 268 and 524 (synthetic rows
    with `eos` as a recording id), and the comment on line 6 of
    `tests/re-analysis-pipeline-test.sh` ("Nothing in it is EOS"). Not changed
    in T21; the tests are outside its files.
    *Fixed after T21:* the synthetic recording id is `rec0` and the comment
    says "game-specific"; the grep now finds only the 10 older lines. **Met.**

The grep output, as run:

```
tools/re/reach.py:26:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tools/re/kb.py:8:docs/plans/2026-12-14-eos-understanding-plan.md (P0).
tools/re/provenance.py:25:kb.py. Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tools/re/images.py:18:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md.
tools/re/gaps.py:28:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tools/re/regions.py:17:Standard library only. Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md.
tools/re/datafind.py:28:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tools/re/coverage.py:39:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tools/re/dispatch.py:29:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tools/re/view.py:26:Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
tests/re-analysis-pipeline-test.sh:6:# fingerprint (P3 T14). Nothing in it is EOS: it checks that the pipeline is general.
tests/re-data-test.sh:262:    [['Itest', '0' * 16, '0' * 16, '-', 'eos', '1', '-']]))
tests/re-data-test.sh:268:    [['eos', '5', '100', 'L01', 'd1', '00', s, '-', '-', '-', 'loads.tsv']
tests/re-data-test.sh:524:    [['Itest', '0' * 16, '0' * 16, '-', 'eos', '1', '-']]))
```

### 7.5 Tool limits for a later phase

* `records.py show` rejects a stride above 256 (`--stride must be 1 to 256`;
  checked with stride 300).
* `structs.tsv` has no 32-bit type. A 32-bit value is two fields.
* `view.py hgr --kb --at` reads sectors in ascending order. That is wrong for a
  disk that loads downward: d1 T20-T21 show noise (`notes/data.md`, section 3).
* `textfind.py scan` and `write` read tracks in ascending order unless `--loads`
  is given. d1 needs `--loads` (`notes/data.md`, section 2.8).
* `dispatch.py keys` does not see compares against a table. Op 08 compares
  against the `$9766` table (`notes/bytecode.md`, section 4).
* T16 kept per-bank reach files, `<id>.bN.reach.tsv`, not one combined file.
  `coverage.py` reads the per-bank files.

### 7.6 Suite

`ninja -C cmake-build-debug && (cd tests && ./run-tests.sh ../cmake-build-debug)`
ran after the rebuild (step 9), with the log at `WORK/wave6-t21-suite.log`. It
ends with `Success!` and exit status 0. The docs were edited while it ran. No
test reads `docs/` or `decoded/eos/kb/` (checked with grep).

### 7.7 `eos_menu_0`

`decoded/eos/eos_menu_0.keys` was corrected on 2026-12-15 (commit `8887c9e`; the
file now selects the first mission, `581905a`). Before, it was a copy of
`eos_menu_1.keys`. So every P3 result named `eos_menu_0` (the T1 images, the
T16 traces) is `eos_menu_1`'s run. After T21 these results were relabelled
`eos_menu_1` in `loads.tsv`, `overlays.tsv`, `images.tsv`, `ops.tsv` and the
notes, and the work files in `$WORK` were renamed (`$WORK/RELABEL.txt`); see
`notes/boot.md`. The re-run is P4.0 of the parent plan. It is not done in P3.

### 7.8 Differences from this plan

1. The T14 and T16 numbers are in 7.2. The T21 rebuild changed the claims:
   d1 claimed 42841 to 42358, d1 text 3132 to 4046, d2 text 13594 to 12508 and
   d2 record 66527 to 67613 (the causes were not traced).
2. T18 exceeded 3 wrong (12 of 30). The cause was reported and fixed by T18b,
   which has 2 of 30 wrong.
3. T16 kept the per-bank reach files, because `coverage.py` needs them (7.5).
4. T17 step 3: the `$2C` byte is in the technology records (16 per mission,
   `d2:02:02:00 + 64n + $2C`), not in the module records (`notes/manual-differences.md`,
   section 4a).
5. T17b and T18b were added after review.
6. T20 found no bytecode control flow: no op moves `$E0/$E1`, and every `flow`
   mark is the end of a list. It also found the key compare the plan did not
   expect: op 08 compares `$03` with the 12-byte table at `$9766` (`CMP $9766,X`,
   `$97C7`). See `notes/bytecode.md`, section 4.
7. `tabfind` and `xref` found no pointer table to the text. The text is indexed
   by list number.
8. HGR page 2 was never shown in any recording (T17b, measured).
9. d3 is a freshly made mission disk, not a saved game (T17b, measured). The
   write paths are in `notes/data.md`, section 4.
10. The T19 list of 264 sectors is out of date after the rebuild (criterion 8).
    `notes/data.md`, section 3.1, still has the 264.
11. The T18b table is not in `notes/data.md`, section 2.8 (prose only). The
    table is `WORK/t18b/draw.txt`.
12. Step 5: `notes/code-map.md`, section 7, and the `keys.tsv` paragraph of the
    KB README now point to `notes/bytecode.md`. The sentence that said no key
    alphabet is known was also changed, because one is known now.
13. Step 3: the P3 bullets of the parent plan were replaced by a short
    description, and the `Done` line was added.

### 7.9 Not done

* The P4.0 re-run of `eos_menu_0` (7.7).
* Criteria 8 and 10 (7.4).
* `notes/data.md`, section 3.1 (the group list of the 264 sectors).
* The tests that use `eos` as a recording id (criterion 10).
