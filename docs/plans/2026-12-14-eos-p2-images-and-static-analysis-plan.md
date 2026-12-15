# P2: images, observed access, static reachability, data finding (detailed steps)

Status (2026-12-14): done.

This expands phase P2 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) and follows
[P0](2026-12-14-eos-p0-knowledge-base-plan.md) and
[P1](2026-12-14-eos-p1-load-map-plan.md), both done. Read sections 2, 3 and 7 of
the parent plan, and `decoded/eos/kb/notes/boot.md` (the P1 findings), first.
Each task says what to change, how to check it and what to commit. If a step
does not work as described, stop and report; do not improvise a different design.

Recommended model per task is in each heading. T2 changes the emulator core and
needs a stronger model. T14 is open-ended analysis. The Python tasks are
specified closely enough for a simpler model.

## 1. What P2 produces

| Path | What it is |
| --- | --- |
| `--access-map` | New option of `a2run`, `a2emu`, `a2mcp`. With `--snapshot-frames`, each snapshot also gets a `.acc` file: which memory was executed, read, written since the previous snapshot |
| `tools/re/op6502.py` | The 6502 opcode table and decoder, checked against the project's assembler |
| `tools/re/images.py` | Chooses snapshot frames, builds the set of distinct memory images with their access flags |
| `tools/re/provenance.py` | Finds where each disk sector sits in an image, by content |
| `tools/re/flagtrack.py` | Known-flag tracking: which conditional branches always go one way |
| `tools/re/reach.py` | Static reachability using it |
| `tools/re/dispatch.py` | Finds dispatch tables, indirect jumps and each screen's key alphabet |
| `tools/re/gaps.py` | Scores code candidates in unclaimed bytes |
| `tools/re/datafind.py`, `tools/re/view.py` | Finds strings and data tables; shows bytes as hex, text or a bitmap |
| `tools/re/coverage.py` | Projects everything onto disk bytes, writes `claims.tsv` and `access.tsv`, assigns sector classes, prints the coverage report |
| `tests/access-map-test.sh`, `tests/re-analysis-test.sh`, `tests/re-analysis-pipeline-test.sh` | Tests |
| `decoded/eos/kb/images.tsv`, `access.tsv`, `claims.tsv`, `keys.tsv` | New knowledge-base files |
| `decoded/eos/kb/sectors.tsv` | `class` moves from `loaded` to `code`, `data`, `text`, `mixed` or `empty` where there is evidence |
| `decoded/eos/kb/notes/code-map.md` | What the code and data regions are, and what is not known (T14) |

## 2. Decisions, and what P1 taught

### 2.1 What P1 found that shapes P2

All from `notes/boot.md` and the P1 results (measured unless marked):

* **All loading is early.** In `eos` the last disk event is at frame 14,744 and
  there are none up to frame 500,000. So each recording has a steady state after
  loading, and the code is in RAM by then. Images taken after the loads are the
  main material; intermediate images catch the boot stages.
* **A sector is copied to its final place some time after it is read** (up to
  about 1,000 frames, mostly under 150). An image taken at the end of a burst is
  too early for some data. P2 takes images at several settle times after each
  burst (T3), and T1 makes `locate` search a window of snapshots, which P1
  named as its main open item.
* **The same sectors land at different RAM addresses in different recordings**
  (15 `CONFLICT` lines in P1; e.g. d3 track 00 at `$4200` in one, `$4900` in
  another). So analysis cannot be keyed by RAM address. It runs on one image at a
  time, and the results are moved to **disk coordinates** by content (T5, T11).
* **36 of 150 sampled sectors never reappear unchanged** (partly rewritten:
  unpacked, masked, or part-copied). Content search misses those; P2 also tries
  quarter-sector matches (T5) and reports what is left.
* **Contents repeat** (717 of the 1,319 non-uniform sectors share bytes with
  another sector). Projection onto disk bytes therefore goes to *every* sector
  with that content, and the claim says so.
* **The program executes `BRK`** (10,603 times at `$E241` per the EOS README).
  A `BRK` is not a plain stop: the byte after it is skipped on return, and a
  handler may use it as an argument. `reach.py` must not treat the bytes after a
  `BRK` as code (T7), and T14 finds out what the handler does.
* **Cycle counters wrap; use frames** (P1). Snapshots and flags are keyed by
  frame.
* The first disk event is not the boot sector (P1 note 10). P2 does not rely on
  any boot ordering.
* `eos_menu_0.keys` and `eos_menu_1.keys` are identical, so those two recordings
  are one run. P2 runs only the distinct ones (T13).
* Runs are fast on a release build (about 35,000 frames per second, measured
  during P1 planning: 500,000 frames in about 15 s). Debug builds are much slower.
  Use `cmake-build-release` for the EOS runs and rebuild it first.
* P1's tools: `kb.py` (`read_tsv`, `write_tsv`, `read_dsk`, `sector_rows`, `die`),
  `loadmap.py` (`read_disk_log`, `split_bursts`), `rerun.py`. `import kb` works
  from `tools/re/`. Tests run as
  `cd tests && ./run-tests.sh ../cmake-build-debug` and end with `Success!`.

### 2.2 Python, not an `apple2tc` report

The parent plan's P2.2 says "as an `apple2tc` report option"; its section 10
left open whether `tools/re` scripts are Python or C++. P2 uses **Python**:
`Disas` is built to generate code from recordings, a change to it risks the
decompiler, and a standalone tracer is easy to test on small hand-made images.
Only what must run inside the emulator loop (`--access-map`) is C. The Python
decoder is checked against the assembler (T4) and against the instructions the
emulator really executed (T13 step 8), so a mistake in it shows up.

### 2.3 What the access flags are for

`FirstInstructions` in the run-data tells what code ran, but nothing tells what
bytes were read as data. The access map records both, per byte, per snapshot
interval. Executed opcodes are the seeds of static tracing and the proof that
bytes are code. Bytes read by `LDA tbl,X` and the like are proof of data, and the
base address of an indexed access marks where a table starts even if entry 0 is
never read. That answers the parent plan's question about using the emulator to
learn more than the key files reach.

### 2.4 Where P2 differs from the parent plan's P2.1-P2.6

| Parent | Here |
| --- | --- |
| P2.1 dump an image per load sequence | T3: images at pre-burst, burst end + settle, steady and periodic frames; identified by content hash |
| P2.2 static reachability | T7, with the known-flag analysis of section 7 of the parent plan, and the `BRK` and inline-data handling |
| P2.3 dispatch tables, key alphabet | T8 |
| P2.4 scan the gaps | T9 |
| P2.5 find the data, viewer | T10 |
| P2.6 coverage report | T11 |
| (new) | T1 locate window, T2 access map, T4 op table, T5 provenance, T6 known flags |

## 3. Formats

### 3.1 Snapshot files (extends P1 section 3.2)

With `--access-map`, each snapshot `NNNNNNNN` also gets `NNNNNNNN.acc`: **65,536
bytes**, one flag byte per memory byte, laid out like the other two files:
bytes `0x0000-0xBFFF` are main RAM `$0000-$BFFF`; bytes `0xC000-0xFFFF` are the
16,384 language-card RAM bytes in the order of the `.lc` file (bank 1, bank 2,
high). Flag bits: `1` = **X** an instruction's first byte (opcode) was fetched
there; `2` = **R** read as data by an instruction; `4` = **W** written by an
instruction; `8` = **B** the base address of an indexed instruction
(`abs,X`, `abs,Y`) that ran. The flags cover the interval since the previous
snapshot of the same run (since power-on for the first) and are cleared after
each snapshot is written. Accesses to ROM, to `$C000-$CFFF` and to the stack
(`PHA`, `PLA`, `JSR`, `RTS`, `PHP`, `PLP`, `RTI`, `BRK`) are not recorded. The
bytes of an instruction other than the opcode are *not* flagged (they are
derived from X and the opcode table).

### 3.2 `images.tsv`

```
image	main_hash	lc_hash	kind	first_recording	first_frame	seen
```

One row per distinct image. `image` is `I` followed by the first 8 hex digits of
the SHA-256 of `main` (the first 0xC000 bytes of the `.ram` file) followed by the
16,384 bytes of the `.lc` file. `main_hash` and `lc_hash` are the first 16 hex
digits of the SHA-256 of each part. `kind` is how the first sighting was chosen
(`start`, `pre`, `settle`, `steady`, `periodic`, `final`; see T3). `seen` is
`recording:frame` entries separated by commas (the first 20, then `+N`).

### 3.3 `access.tsv`

```
disk	track	sector	start	end	flags	evidence
```

Byte ranges inside one sector (`start`, `end`: 2 hex digits, inclusive,
`start <= end`), and the flags seen there, as letters in this order: `X` opcode,
`x` operand byte of an executed instruction, `R`, `B`, `W`. Adjacent offsets
with equal flags are one row; offsets with no flag have no row. `evidence` is
`P2:<n>` where `n` is the number of images that contributed.

### 3.4 `claims.tsv`

```
disk	track	sector	start	end	kind	evidence
```

`kind` is one of:

| kind | Meaning |
| --- | --- |
| `code-obs` | executed (X or x flags) |
| `code-static` | found by static tracing from executed code |
| `code-inferred` | a gap candidate with a cross-reference (T9) |
| `data-obs` | read as data (R or B flags) and not code |
| `table` | a pointer table or a table found by its accesses |
| `text` | a string |

A byte may have several rows (for example `code-obs` and `data-obs` for a byte
that is both executed and read). `evidence` is `<tool>:<n images>`, plus a note
where one exists (for example `ptrtab` or `rts-table`).

### 3.5 `keys.tsv`

```
disk	track	sector	offset	keys	evidence
```

One row per place where the program reads the keyboard (`$C000`) and then
compares with constants. `offset` is the offset of the keyboard read inside the
sector (2 hex digits; `-` in all of `disk track sector offset` if the code is
not from a disk sector). `keys` is the compared values as 2 hex digits, ascending,
separated by commas. `evidence` is `P2:<image>:pc=XXXX`.

### 3.6 Class values added to `sectors.tsv`

`mixed`: code and data both make up a real share of the claimed bytes.
`empty` is used (it is already in P0's list) for a sector that was read and has
every byte the same. All other values keep their P0/P1 meaning.

## 4. Rules for whoever does this work

1. **Stage only the files each task names.** Never use `git add -A`, `git add .`
   or `git commit -a`. Run `git status --short` before each commit.
2. **Nothing about EOS goes into a tool or a test** (`lib/`, `include/`,
   `tools/`, `tests/`). EOS facts live only in `decoded/eos/kb/`. EOS paths
   appear only in the T13 commands.
3. **New options stay options.** Without the new options, existing output is
   byte-identical (checked in T2). The option is in `--help` and in
   `docs/decompiling/reverse-engineering.md` (T15).
4. Python 3.10, standard library only.
5. In C and C++, follow the style around your change; do not reformat.
6. After a change to C or C++, rebuild and run the whole suite:
   `ninja -C cmake-build-debug && (cd tests && ./run-tests.sh ../cmake-build-debug)`.
   It must end with `Success!`.
7. Each commit message ends with the attribution line given in the session. The
   first line follows the repository style, for example `a2host: add --access-map (P2)`.
8. If a test fails, fix the code, not the test, unless the test contradicts this
   document. Then stop and report.
9. **A wrong code claim is worse than an unclaimed byte** (parent plan section
   7). When a tool cannot prove something, it leaves the bytes unclaimed and
   says why.
10. Every tool that writes a knowledge-base file reads the existing file first,
    keeps what is there, and adds. Running it twice with the same input changes
    nothing the second time.

## 5. Tasks

### T0. Preparation (any model)

1. `ninja -C cmake-build-debug`, then `cd tests && ./run-tests.sh ../cmake-build-debug`:
   it must print `Success!`. Otherwise stop and report.
2. `decoded/eos/kb/check-disks.sh` prints three `OK` lines; `python3
   tools/re/loadmap.py report --kb decoded/eos/kb` prints the three lines that
   P1 recorded (d1 `read=330`, d2 `read=448`, d3 `read=448`).
3. Choose a scratch directory `$SCRATCH` outside the repository.
4. Keep the current `a2run` as a reference and record hashes with it, for the
   default-unchanged check of T2:
   `cp cmake-build-debug/tools/a2run/a2run "$SCRATCH/a2run-before"`, then
   `"$SCRATCH/a2run-before" --disk1=dsk/dos33.dsk --frames=600
   --hash-frames="$SCRATCH/dos-before.hash"` (from the repository root).

Nothing is committed in T0.

### T1. `locate --window`, and `apply` upgrades unknown locations (simple model)

This is the P1 follow-up that `notes/boot.md` (section 2.1) asks for.

**`loadmap.py locate`:** add `--window W` (default `0`, which must behave exactly
as before). With `W > 0`, for each event the candidate snapshots are all those
with `event.frame <= frame <= event.frame + W`, in ascending order. Search each,
as before. The first snapshot with **exactly one** hit gives the location
(`snap:<that frame>`). If none has exactly one: if some snapshot had more than
one hit, the evidence is `ambiguous:<n>` from the first such snapshot;
otherwise `absent`. If there is no snapshot with `frame >= event.frame`, it is
`no-snapshot`, as before. Keep at most the last two snapshots loaded in memory.

**`loadmap.py apply`:** when a row to be added has the same key as an existing
row *without* `ram_lo` (that is, `(recording, frame, disk, track, sector)`) and
the existing row's `ram_lo` is `-` and the new row's is not, **replace** the
existing row (this is learning something, not overwriting a value). If both are
located and differ, print `CONFLICT loads <key>` to stderr and keep the existing
row. If the new row is `-` and the existing is located, keep the existing row.
The summary line becomes
`apply: N loads rows added, U loads rows upgraded, M overlays added, K sectors changed`.
Update the P1 test that checks the old wording.

**Tests** (in `tests/re-loadmap-test.sh`, synthetic data): a sector that appears
in the snapshot at event+5 only: `--window 0` and `--window 3` give `absent`;
`--window 10` gives the location. A sector found twice at event+1 and once at
event+4: `--window 10` gives the event+4 location. `apply` of the window-10
output over the window-0 output reports `1 loads rows upgraded`, and a second run
reports zeros. Two located rows that differ give `CONFLICT loads`.

**Verify:** `bash tests/re-loadmap-test.sh` prints `re-loadmap-test: ok`; the
whole suite prints `Success!`.

**Commit:** `tools/re/loadmap.py`, `tests/re-loadmap-test.sh`.

### T2. `--access-map` (stronger model recommended)

**Files:** `lib/engine6502/engine6502.cpp` (the per-instruction callback,
`debugCB`), `lib/a2host/a2host.c` (option, `--help`, writing and clearing the
flags with each snapshot), `include/apple2tc/a2host_api.h` or `a2engine.h` for
whatever API the two need to share, and the new `tests/access-map-test.sh`.

**What to build.**

1. Option `--access-map`. It is accepted only together with `--snapshot-frames`
   (otherwise exit 2 with `--access-map requires --snapshot-frames`). Help line:
   ` --access-map    With --snapshot-frames, also write d/NNNNNNNN.acc: which memory was
                    executed, read or written since the previous snapshot`.
2. A flag array of 65,536 bytes as in section 3.1 (main `0x0000-0xBFFF`, then
   bank 1, bank 2, high in the order of the `.lc` file). When the option is on,
   the per-instruction callback marks, **before the instruction executes**
   (registers are still those the instruction will use):
   * `X` at the opcode address;
   * for each instruction with a memory operand, `R` and/or `W` at the effective
     address (loads, `BIT`, `CMP`, `ADC` etc.: read; stores: write;
     read-modify-write `INC`, `DEC`, `ASL`, `LSR`, `ROL`, `ROR`: both);
   * `B` at the operand address of `abs,X` and `abs,Y` instructions (the base,
     before adding the index);
   * for `(zp),Y` and `(zp,X)`: `R` at the two zero-page pointer bytes (page-wrapped
     at `$FF`), and `R`/`W` at the final effective address;
   * for `JMP (abs)`: `R` at the two pointer bytes, with the 6502's page-wrap
     (when the low byte of the pointer address is `$FF`, the high byte comes
     from the start of the same page), the way the emulator executes it.
   Branches, `JMP abs`, `JSR` and the stack instructions mark only `X`.
3. **Which byte gets the flag.** An address below `$C000` is main RAM. An address
   in `$C000-$CFFF` is I/O: record nothing. An address `>= $D000` is recorded in
   the store the CPU reaches *with that kind of access under the current
   language-card mapping*: a read or an instruction fetch uses the read mapping
   (ROM reads are not recorded); a write uses the write mapping (a write that
   the write-protect drops is not recorded). Use the same selector functions the
   snapshot code uses for `.lc` (`a2_language_card_mapping`, `a2_lc_read_store`,
   `a2_lc_write_store`).
4. Decode with the project's own decoder (`decodeInst` or `decodeOpcode` in
   `include/apple2tc/d6502.h`) and its address-mode enum. Do not write a second
   opcode table in C.
5. At each snapshot (P1's T2), write the `.acc` file after the
   other three, and clear the array. The `.regs` file does not change.
6. The cost with the option off must be one `if` per instruction at most; with
   the callback already installed, none. Measure and report the slowdown with the
   option on (13,000 frames of any program).

**Test `tests/access-map-test.sh <build-dir>`** (style of
`tests/snapshot-frames-test.sh`; assemble with `a6502`; use `--from-rom` and
snapshot frames after the program is in its loop, as P1 found necessary). One
program, `org $300`, in this order:

```
        lda  $2000           ; R $2000
        sta  $2001           ; W $2001
        ldx  #3
        lda  $2100,x         ; R $2103, B $2100
        ldy  #5
        lda  ($80),y         ; R $0080,$0081 and $2205   ($80/$81 = 00 22, set below)
        jmp  ($0310)         ; R $0310,$0311
        ...                  ; the target of the jump is a loop: lp: jmp lp
```

Before the loads the program stores `$00` at `$80` and `$22` at `$81` (so the
pointer is `$2200`) and `<tgt`, `>tgt` at `$0310`/`$0311`. Then, **after** the
`jmp (...)` target runs once, it switches to bank 2 with write enable
(`lda $C083` twice), stores `$EA` at `$D100` and `$60` at `$D101`, `jsr $D100`,
and loops. Checks:

1. Exit status 0; the snapshot taken after the loop is reached has a `.acc` of
   exactly 65,536 bytes.
2. In that `.acc`: `$0300` has bit 1 (X); `$2000` bit 2; `$2001` bit 4;
   `$2103` bit 2; `$2100` bit 8; `$0080`, `$0081`, `$2205` bit 2; `$0310`,
   `$0311` bit 2. Operand bytes (for example `$0301`) have **no** flag. The
   bytes at index `0xC000 + 0x1000 + 0x100` and the next one (bank 2, offsets
   `$100` and `$101`) have both bit 1 (X) and bit 4 (W). Compute the indices by
   hand and write the arithmetic in comments.
3. A second snapshot later in the loop has only the loop's own X flag; the
   `$2000`-region flags of check 2 are gone (flags are per interval).
4. Two runs give byte-identical `.acc` files (`cmp`).
5. `--access-map` without `--snapshot-frames` exits with status 2.

Add `bash access-map-test.sh "$bin"` to `tests/run-tests.sh`.

**Default-unchanged check:** with the new `a2run`, no new options,
`--disk1=dsk/dos33.dsk --frames=600 --hash-frames=...` must `cmp` equal
`$SCRATCH/dos-before.hash`. With `--snapshot-frames` and `--access-map` on the
same run (and the matching `--snapshot-dir`), the hash file must also be
identical (observing does not change the run).

**Verify:** the new test passes; the suite prints `Success!`.

**Commit:** the changed `lib/` and `include/` files, `tests/access-map-test.sh`,
`tests/run-tests.sh`.

### T3. `images.py`: frames and build (simple model)

Create `tools/re/images.py` (`import kb`, `import loadmap` for `read_disk_log`
and `split_bursts`).

**`images.py frames LOG --frames N [--gap 60] [--settle 30,150,600] [--steady 2000] [--periodic 50000]`**
prints the frames at which to take images, one per line, ascending and
de-duplicated, all within `1..N`:

* frame `1` (kind `start`);
* for each burst: `first-1` (kind `pre`), and for each `s` in `--settle`,
  `last + s` (kind `settle`), but a settle frame is kept only if it is less than
  the next burst's `first`;
* for the last burst: `last + steady` (kind `steady`);
* every multiple of `--periodic` up to `N` (kind `periodic`); `0` turns it off;
* frame `N` (kind `final`).

With `--kinds` instead of the plain list, print `frame<TAB>kind` lines (if one
frame has two kinds, the first in the order start, pre, settle, steady, periodic,
final wins). A log with no events gives frames `1` and `N` only. If more than
`--max` (default 400) frames would be printed, print nothing to stdout, print
`error: N image frames; raise --max to allow` to stderr and exit 1.

**`images.py build --kb DIR --recording ID --snap SNAPDIR --kinds KINDSFILE --out WORK`**:

1. Read the snapshots in `SNAPDIR` in ascending frame order (each needs `.ram`,
   `.lc`, `.regs`; the `.acc` is optional: without it the image gets no flags).
2. For each snapshot compute the image id (section 3.2). If
   `WORK/<id>.ram` does not exist, write `<id>.ram` (65,536 bytes, as in the
   snapshot) and `<id>.lc`.
3. **Flags.** Let `prev` be the previous snapshot of this run (the first snapshot
   has none; its flags are discarded). Build the accepted flags `acc'` from
   `acc` of the current snapshot, byte by byte, over main and the three LC
   stores:
   * a flag at an address is kept only if the byte at that address is **equal in
     `prev` and in the current snapshot** (same store, same address);
   * an `X` flag is kept only if all `size` bytes of the instruction at that
     address (decoded with `op6502`, T4, from the current snapshot) are equal in
     both; otherwise it is dropped and counted as `smc_dropped`.
   OR `acc'` into `WORK/<id>.acc` (create it zero-filled if absent; 65,536 bytes).
4. Append to `DIR/images.tsv` (section 3.2): a new row for an image id not yet in
   the file (`kind` from `KINDSFILE` for that frame, or `-` if the frame is not
   listed), or, for a known id, add `recording:frame` to its `seen` (keep the first 20
   entries; further ones are counted in a final `+N`, and adding to a row that
   already ends in `+N` increments `N`). The file is
   rewritten with `kb.write_tsv`; refuse if it has a `#` line.
5. Print `build: N snapshots, M new images, K flag bytes kept, D smc_dropped`.

`T3` needs `T4`'s decoder. Do T4 first, or write T3's flag step last.

**Tests.** Create `tests/re-analysis-test.sh <build-dir>` (same style as
`tests/re-loadmap-test.sh`; it takes the build directory because T4's
cross-check needs `a6502`) and add `bash re-analysis-test.sh "$bin"` to
`tests/run-tests.sh`. The T3 checks use synthetic data and no emulator: write
snapshot sets with an inline python block. Checks for
`frames`: a log with two bursts at frames 100-139 and 300-305 and `--frames
1000` prints (with `--kinds`, defaults) the expected list; work it out by hand
from the rules and put the arithmetic in a comment. The answer, with `--kinds`:
`1 start`, `99 pre`, `169 settle`, `289 settle`, `299 pre`, `335 settle`,
`455 settle`, `905 settle`, `1000 final`. (Burst 1: pre `100-1`; settle `139+30`
and `139+150` are below 300 and kept; `139+600=739` is not below 300 and is
dropped. Burst 2: pre `300-1`; settle `305+30`, `305+150`, `305+600` have no next
burst and are kept; steady `305+2000` is beyond 1000 and dropped.) For `build`: three snapshots A, B, C of a run, where
B differs from A at one byte and has flags on that byte (dropped) and on a
stable byte (kept), and C equals B (flags on the previously dropped byte are now
kept); an `X` flag on an instruction whose operand differs between A and B is
dropped and counted; images with equal content in two runs share one id and one
`.acc` that is the OR of both.

**Verify:** `bash tests/re-analysis-test.sh cmake-build-debug` prints
`re-analysis-test: ok`.

**Commit:** `tools/re/images.py`, `tests/re-analysis-test.sh`, `tests/run-tests.sh`.

### T4. `op6502.py`: opcode table and decoder (simple model)

Create `tools/re/op6502.py`. A table of all 256 opcodes: `mnemonic`, `mode`,
`size` (1-3) and `flow`, with the 151 documented NMOS 6502 opcodes legal and
every other opcode `illegal` (`mnemonic` `???`, `size` 1).

Modes: `imp`, `acc`, `imm`, `zp`, `zpx`, `zpy`, `abs`, `abx`, `aby`, `ind`,
`izx`, `izy`, `rel`. Flow kinds: `next` (falls through), `branch` (conditional
relative), `jump` (`JMP abs`), `jump_ind` (`JMP (abs)`), `call` (`JSR`),
`return` (`RTS`, `RTI`), `brk` (`BRK`: size 1 as assembled; execution continues
at pc+2 after the handler returns), `illegal`.

Also, for each legal opcode, which of the flags `N V Z C` it **writes**
(the usual 6502 table) and which registers it writes (`a x y sp`); these feed the
known-flag analysis (T7).

API: `decode(mem, pc)` returns an object with `opcode`, `mnemonic`, `mode`,
`size`, `flow`, `operand` (value, 0 if none), `target` (for `branch`, `jump`,
`call`: the target address; the branch offset is relative to `pc + 2` and wraps
within 16 bits), `legal`. `mem` is any object supporting `mem[i]` for `0 <= i <
65536` (a `bytes` works). Reading beyond `0xFFFF` wraps to 0.

**Tests** (add to `tests/re-analysis-test.sh`):

1. Exactly 151 legal opcodes; every legal opcode's `size` agrees with its mode
   (imp/acc 1; imm/zp/zpx/zpy/izx/izy/rel 2; abs/abx/aby/ind 3).
2. Spot checks: `A9` LDA imm size 2; `4C` jump; `6C` jump_ind; `20` call; `60`
   and `40` return; `00` brk; `D0` branch with offset `$FE` at `$0300` has target
   `$0300`; offset `$80` at `$0300` has target `$0282`; offset `$7F` at `$FFF0` has
   target `$0071` (wraps).
3. **Cross-check against the assembler** (uses the build directory argument): for each legal opcode, assemble
   one line of the right mode with `a6502` (look at `tests/*.s` for the syntax it
   accepts; for `rel` use a label) and check that the first output byte equals
   the opcode and the length equals `size`. If `a6502` rejects a mnemonic, stop
   and report which; do not change the table to fit.

**Commit:** `tools/re/op6502.py`, `tests/re-analysis-test.sh`.

### T5. `provenance.py`: where is each sector in an image (simple model)

Create `tools/re/provenance.py` with a library function and a command.

`find_sectors(image, sectors) -> list[Hit]`: `image` is the four regions of one
image: `main` (`.ram[0:0xC000]`), `lc1`, `lc2`, `hi` (the parts of `.lc`).
`sectors` is a list of `(disk, track, sector, bytes)` for the non-uniform
sectors. For each sector, search each region for all occurrences of its 256
bytes with `bytes.find` (stepping one byte past each hit), at most 16 hits per
sector in total. A `Hit` has `region`, `offset` (inside the region), `disk`,
`track`, `sector`, `kind` `full`. For a sector with **no full hit** in any
region, search for each of its four 64-byte quarters (skip a quarter whose
bytes are all equal), at most 16 hits per quarter in total; a hit has `kind`
`quarter`, `q` (0-3) and the offset of the **sector's** start (the hit offset
minus `64*q`; skip it if that is negative or the sector would run past the
region's end).

Sectors with identical bytes appear as separate entries; the function returns a
hit for each of them at each location (they are indistinguishable). The hit has
`dups` = the number of sectors sharing that content among the sectors given.

`python3 tools/re/provenance.py --kb DIR --image WORK/<id> DISKID=IMAGE ...`
prints the hits as TSV: `region offset disk track sector kind q dups`. It checks
the images against `disks.tsv` first (as `locate` does).

**Tests:** a synthetic image with sector A at `main+$0800`, sector B in `hi` at
`$100`, sector C twice in `main`, sector D identical to E (both in the sector
list) at one place, a sector F half overwritten (quarters 0 and 1 intact), and a
sector G absent. Check the exact hits, including `dups=2` for D and E, two hits
for C, `quarter` hits for F (q 0 and 1) with the right sector start, and none
for G.

**Commit:** `tools/re/provenance.py`, `tests/re-analysis-test.sh`.

### T6. `flagtrack.py`: known-flag tracking (simple model)

The 6502 has no branch-always instruction, so unconditional jumps were often
written as a conditional branch whose flag is already known (parent plan section
7). Create `tools/re/flagtrack.py` (uses `op6502`).

`State()` starts with registers `a x y` and flags `C Z N V` all unknown (`None`).
`state.step(inst)` updates it after one decoded instruction:

* `CLC`, `SEC`, `CLV` set `C` or `V`.
* `LDA/LDX/LDY #imm` set the register and `Z`, `N`.
* `INX DEX INY DEY` on a known register give a known register and `Z`, `N`; on an
  unknown one, the register and `Z`, `N` become unknown.
* `TAX TAY TXA TYA` copy a known value and set `Z`, `N` from it (unknown if the
  source is unknown). `TSX` makes `X`, `Z`, `N` unknown.
* `AND #imm`, `ORA #imm`, `EOR #imm`: with a known `A` the result is known (and
  `Z`, `N`); with an unknown `A`, only `AND #$00` (A = 0, Z = 1, N = 0) and
  `ORA #$FF` (A = $FF, Z = 0, N = 1) give known values.
* `CMP #imm`, `CPX #imm`, `CPY #imm` with a known register: `C` = register >= imm,
  `Z` = register == imm, `N` = bit 7 of `(register - imm) & $FF`. With an unknown
  register: `C Z N` unknown.
* Any other instruction: every register and flag that `op6502` says it writes
  becomes unknown. Instructions that write nothing (stores, `NOP`, `JMP`,
  branches, `SEI`, `CLI`, `SED`, `CLD`) change nothing.
* `JSR` makes everything unknown.

`state.branch(inst)` for a `branch` instruction returns `True` (always taken),
`False` (never taken) or `None` (unknown): `BCC`/`BCS` look at `C`, `BEQ`/`BNE`
at `Z`, `BMI`/`BPL` at `N`, `BVC`/`BVS` at `V`.

**Tests** (`tests/re-analysis-test.sh`; decode raw bytes with `op6502`): `CLC` +
`BCC` is `True`; `SEC` + `BCC` is `False`; `LDA #0` + `BEQ` `True`; `LDA #1` +
`BEQ` `False`; `LDA #$80` + `BMI` `True`; `LDX #1`, `DEX`, `BEQ` `True`; `LDA #5`,
`CMP #5`: `BEQ` `True` and `BCS` `True`; `LDA #5`, `CMP #6`: `BCC` `True` and `BMI`
`True`; `LDA $2000` + `BEQ` `None`; `CLV` + `BVC` `True`; an unknown `A` then
`AND #0` then `BEQ` `True`; an unknown `A` then `ORA #$FF` then `BMI` `True`;
`LDA #3`, `TAX`, `DEX`, `DEX`, `DEX`, `BEQ` `True`; `LDA #0`, `ADC #1`, `BEQ`
`None` (`ADC` writes `C Z N V`); `LDA #0`, `JSR`, `BEQ` `None`; `LDA #0`, `NOP`,
`BEQ` `True`; `LDA #0`, `STA $10`, `BEQ` `True`.

**Commit:** `tools/re/flagtrack.py`, `tests/re-analysis-test.sh`.

### T7. `reach.py`: static reachability (simple model; read carefully)

Create `tools/re/reach.py` (uses `op6502`). Command:

```
reach.py --image WORK/<id> [--bank 1|2] [--seeds FILE] [--noreturn FILE]
         [--inline-call FILE] [--no-flags] --out FILE
```

**The view.** A flat 64K address space is built from the image: main
`$0000-$BFFF` from `.ram`; `$D000-$DFFF` from the LC bank given by `--bank`
(default 2); `$E000-$FFFF` from LC high; `$C000-$CFFF` is empty. Bytes there that
the tracer cannot read are "not in the view".

**Seeds.** (a) every address with the `X` flag in `WORK/<id>.acc` for main, the
chosen bank and high (the flags for the other bank are ignored: run again with
`--bank` for it); (b) each address in `--seeds FILE` (one hex address per line,
`#` comments). A seed whose first byte is not a legal opcode is reported and
skipped.

**Tracing.** A worklist of addresses. For each address not yet decoded as an
instruction start: decode with `op6502`. If the opcode is illegal, or any of its
bytes is outside the view, **claim nothing for it**, record it in the output as
`bad-op` (with the address that led here), and stop that path. Otherwise claim
its bytes (all `size` of them) with kind `obs` if its opcode address has the `X`
flag in the `.acc`, else `static`. Then follow by flow:

* `next`: the next instruction.
* `branch`: both the target and the next instruction, **unless** the known-flag
  analysis (below) decides it.
* `jump`: the target only (a target `>= $D000` follows the same rule as for
  `call`, below). `jump_ind`: no successor; record it in the output as
  `indirect` with the pointer address.
* `call`: the target **and** the next instruction, except: if the target is in
  `--noreturn FILE` (one hex address per line) only the target; if the target is
  in `--inline-call FILE` (lines `ADDR N`), the next instruction is `pc + 3 + N`
  and the `N` bytes after the `JSR` are not claimed (recorded as `inline`). **A
  target `>= $D000` is followed only if the call is itself in `>= $D000`, or the
  target has the `X` flag**; otherwise it is treated as a call into ROM (not
  followed, and the next instruction is followed).
* `return`: stop. `brk`: only the opcode byte is claimed; the byte `pc+1` (the
  signature byte) is recorded as `inline` and not claimed; the address `pc + 2`,
  where execution continues after the handler returns, is recorded as
  `brk-return` and is **not** traced and **not** claimed (an observed `X` flag
  there still seeds it).

**Known-flag analysis** (on by default; `--no-flags` turns it off), using
`flagtrack.py` (T6). Two phases:

1. Phase 1 traces without it (both arms of every branch). This gives the set `L`
   of every address that is a seed, a jump, branch or call target, or the
   instruction after a call or a branch.
2. Phase 2 traces again. At each address in `L` a fresh `State()` (all unknown) is
   started, and `step` is called after each instruction along the straight-line
   code. At a `branch`, `state.branch(inst)` decides: `True` follows only the
   target, `False` only the next instruction, `None` both. The arm that is not
   followed is recorded as `skipped` with its first address and the reason (for
   example `C=0 after CLC`). **Bytes reachable only through a skipped arm are not
   claimed.**

Everything is deterministic: process the worklist in ascending address order.

**Output.** A TSV `FILE` with header `kind	start	end	note`, ascending by `start`,
adjacent equal kinds merged, `start`/`end` in 4 hex digits inclusive. Kinds:
`obs`, `static` (claimed bytes), and `bad-op`, `indirect`, `inline`,
`brk-return`, `skipped` (not claims; one row each with the address in `start`
and `end`). The summary on stderr:
`reach: OBS obs bytes, STATIC static bytes, SEEDS seeds, SKIPPED skipped arms, BADOP bad ops, INDIRECT indirect jumps`.

**Tests** (`tests/re-analysis-test.sh`; synthetic images built with an inline
python block from the raw bytes below; the `.acc` marks `X` at the seed only
unless stated):

1. **CLC/BCC.** At `$0300`: `18 90 03 EA EA EA 60`. Seed `$0300`. Without
   `--no-flags`: claims `$0300-$0302` and `$0306`; `$0303-$0305` are *not*
   claimed; one `skipped` row at `$0303`. With `--no-flags`: `$0300-$0306` all
   claimed. Kind is `obs` for the seed instruction only if the `.acc` marks it;
   the others `static`.
2. **LDA #0/BEQ.** At `$0310`: `A9 00 F0 02 A9 05 60`. Seed `$0310`: claims
   `$0310-$0313` and `$0316`; `$0314-$0315` skipped.
3. **Unknown flag.** At `$0320`: `AD 00 20 F0 02 EA EA 60` (the flag comes from a
   memory load): both arms claimed.
4. **A label in the middle.** At `$0330`: `A9 00 EA F0 02 EA EA 60`, plus a seed
   at `$0332`. Tracking restarts at `$0332` with all unknown, so both arms of the
   `BEQ` are claimed, while without the extra seed the `NOP`s are skipped.
   (Work out the addresses by hand and write them in a comment.)
5. **Illegal opcode.** `$0340`: `EA FF 60`: claims `$0340` only; one `bad-op` row
   at `$0341`.
6. **Call and return.** `$0350`: `20 60 03 EA 60`, and `$0360`: `60`. Seed
   `$0350`: all claimed. With `--noreturn` listing `$0360`: `$0353-$0354` (the
   `NOP` and `RTS`) are not claimed.
7. **Inline call.** `$0370`: `20 00 04 11 22 EA 60` and `$0400`: `60`; with
   `--inline-call` containing `0400 2`: the bytes `$0373-$0374` are an `inline`
   row, and `$0375-$0376` (the `NOP` and `RTS`) are claimed.
8. **BRK.** `$0380`: `00 77 EA 60`: only `$0380` is claimed; one `inline` row for
   `$0381`; one `brk-return` row at `$0382`; the `NOP` at `$0382` and the `RTS`
   at `$0383` are not claimed.
9. **Indirect jump.** `$0390`: `6C 00 05`: one `indirect` row at `$0390` and the
   pointer address `$0500` in `note`.
10. **ROM call.** `$03A0`: `20 ED FD 60` with bytes at `$FDED` that look like
    code, no `X` flag there, and the call in main RAM: `$FDED` is not followed;
    `$03A3` is claimed.
11. **Determinism and bank.** Two runs give identical output (`cmp`). A seed in
    bank 1 with `X` flag is traced under `--bank 1` and ignored under
    `--bank 2`.

**Commit:** `tools/re/reach.py`, `tests/re-analysis-test.sh`.

### T8. `dispatch.py`: indirect jumps, tables, key alphabets (simple model)

Create `tools/re/dispatch.py` with three subcommands. Each reads an image
(`--image WORK/<id>`, with `--bank` as in T7) and the output of `reach.py`
(`--reach FILE`), and `--seeds-out FILE` is where new seed addresses are
written (one hex address per line, ascending; the file is *replaced*, but
`reach.py` is given the union of all earlier seed files).

**`indirect`.** For each `indirect` row of the reach output (the pointer address
`P`): the target is the 16-bit little-endian word in the image at `P`; if the
page-wrap rule applies (`P` low byte `$FF`), use it. Write it as a seed if the
target is in `$0200-$BFFF` or `$D000-$FFFF`, its first byte is a legal opcode,
and **the pointer's bytes were not written in the interval** (the `.acc` has no
`W` flag on `P` or `P+1`). Print `P target` per line; also print pointers that
were rejected, with the reason.

**`rts`.** The "push address minus one, then `RTS`" dispatch. Find, in claimed
code, five consecutive instructions: `LDA tbl1,X` (or `,Y`), `PHA`,
`LDA tbl2,X` (the same index register), `PHA`, `RTS`. `tbl1` and `tbl2` are the high-byte and low-byte tables, **in either
order** (decide with a rule: the table whose entries are on average larger is
the high-byte table). The number of entries `N` is found by walking `i = 0, 1,
...` while `hi[i]:lo[i] + 1` is *plausible*: in `$0200-$BFFF` or `$D000-$FFFF`,
and its first byte a legal opcode. Stop at the first implausible entry or at
`N = 64`. Require `N >= 2`. Each target is a seed. Write the table bytes to the
output as `table` claims (`start end` of `tbl1` and of `tbl2`) with note
`rts-table`.

**`ptrtab`.** Pointer tables with no instruction pattern. Scan every address `a`
in the view that is not claimed as code: find runs of **at least 4** consecutive
16-bit words `w_i` (little-endian, at `a, a+2, ...`) such that, for each word,
`w` or `w+1` is the address of a claimed instruction start (`obs`/`static`), with
at most 1 exception in the run (never as the first or last word). Also find
**split tables**: two runs of `N >= 4` consecutive bytes `lo[]` and `hi[]` at
distinct addresses (not overlapping) such that for every `i` the word
`hi[i]*256+lo[i]` (or `+1`) is a claimed instruction start, again with at most 1
exception. Each run is a `table` claim with note `ptrtab`; targets that are not
yet claimed code are seeds. Report each table as
`kind addr count seeds-added`.

**`keys`.** For every instruction in claimed code that reads `$C000` (`LDA`, `LDX`, `LDY`,
`BIT`, `CMP` with the absolute operand `$C000`; indexed forms are ignored),
collect the immediates of `CMP #`, `CPX #`, `CPY #` found in the next 48
instructions of claimed code from there (follow `next`; follow `branch` in both
directions; stop at `RTS`). If the walk reaches an `RTS` having found no
compare, let `E` be the start of the routine: any claimed `JSR E` with
`E <= site < E + 32`; for each such call, walk the same way from the instruction
after the call and collect compares there. Print `pc<TAB>keys` where `pc` is the
address of the `$C000` read and `keys` is the values as 2 hex digits, ascending,
unique, separated by commas.

All three print a summary line to stderr. Output formats:
`indirect`/`rts`/`ptrtab` write `--seeds-out` and print tables/targets to stdout
as TSV; `keys` prints `pc<TAB>keys` per line.

**Tests** (synthetic images, hex worked out by hand; comments in the test):

* `indirect`: `$0300: 6C 00 05` with `$0500: 00 04` and `$0400: 60`: seed `$0400`.
  The same with a `W` flag on `$0500`: rejected with a reason.
* `rts`: code at `$0300`: `BD 20 03 48 BD 30 03 48 60` (`LDA $0320,X; PHA; LDA
  $0330,X; PHA; RTS`) with the high table `03 04 04` at `$0320`, the low table
  `FF 0F 1F` at `$0330` and zeros after each table; code `60` at `$0400`, `$0410`,
  `$0420`. Seeds: `$0400`, `$0410`, `$0420`. `N` = 3. Also swap the two tables'
  places in the code and check the same result.
* `ptrtab`: at `$0600` the words `$0300 $0400 $0410 $0420 $0300` (all claimed
  starts) are found as a run of 5; a run of 3 is not; a run of 6 with one miss in
  the middle is found; a miss at the start is not. A split table of 4 `lo` and 4
  `hi` bytes at `$0700` and `$0710`.
* `keys`: `$0300: AD 00 C0 C9 C1 F0 04 C9 D0 D0 F6 60` gives keys `C1,D0` for
  the read at `$0300`. With `$0300: 20 00 04 C9 8D 60` and a routine
  `$0400: AD 00 C0 60`, the keys are `8D` for the read at `$0400`.

**Commit:** `tools/re/dispatch.py`, `tests/re-analysis-test.sh`.

### T9. `gaps.py`: score code candidates in unclaimed bytes (simple model)

Create `tools/re/gaps.py`. Input: an image, the combined reach output, and the
tables found so far (`--tables FILE`: the `table` claims). It finds the runs of
**unclaimed** bytes (not `obs`/`static` code, not `table`), at least 8 bytes
long, that are not all one byte. For each address `s` in such a run, decode
forward as one straight-line path, following `next` and not following branches
or calls, until a `return`, `jump`, `jump_ind` or `brk` (a *terminal*), an
illegal opcode, an address outside the unclaimed run, or 64 instructions.

A candidate (`s`, `length`) is **valid** only if it ends in a terminal and
contains no `BRK` (opcode `00`). Its score is the sum of: `+3` for each
*cross-reference* to `s` (a `JSR`, `JMP` or branch in claimed code whose target is
`s`, or a 16-bit word equal to `s` or `s-1` inside a `table` claim); `+1` if the
candidate's last byte is followed directly by claimed code, or starts directly
after claimed code (it joins existing code); `+1` if any instruction in it uses
an address with an `R` or `W` flag in the access flags, or a `$C0xx` address.
Nothing else adds or subtracts.

Report candidates sorted by score, then address. **Claim as `code-inferred` only
a candidate with at least one cross-reference** (score `>= 3`) that does not
overlap a better candidate (greedy, by score then length). Everything else is
only listed. Output TSV: `start end score refs claimed`, with `claimed` `yes` or
`no`.

**Tests:** a synthetic unclaimed run containing (a) a routine `A9 01 8D 00 03 60`
with a `JSR` to it in claimed code (claimed, score >= 3); (b) the same routine
with no reference (listed, not claimed); (c) 16 bytes of ASCII text (`48 45 4C
4C 4F ...`): no valid candidate with a cross-reference; (d) a run of `00` bytes
(never a candidate: `BRK` run).

**Commit:** `tools/re/gaps.py`, `tests/re-analysis-test.sh`.

### T10. `datafind.py` and `view.py` (simple model)

**`datafind.py strings --image WORK/<id> [--min 4]`** finds text among bytes not
claimed as code. Apple II text is usually high-bit ASCII (`$A0-$FE`; `$8D` for a
carriage return) or plain ASCII with the last character's high bit set. Report
runs of at least `--min` (default 4) bytes where every byte is in one of these
sets: printable ASCII `$20-$7E`, printable with the high bit `$A0-$FE`, `$8D`,
`$0D`, `$00` as a terminator. A run must contain at least 3 letters. Output TSV
`region start end style text`, where `style` is `high`, `low` or `mixed` and
`text` is the decoded string with non-printable bytes as `.`. It also reports
runs with R flags in the `.acc` as `read=yes` (a string the program reads is a
string).

**`datafind.py tables --image WORK/<id> --reach FILE`** reports **observed data
ranges**: maximal ranges of bytes with `R` or `B` flags that are not claimed as
code, merged when gaps are at most 2 bytes. Each is a `data-obs` claim. For a
`B` flag at `b` with `R` flags in `b..b+k`, report the table as starting at `b`
(the base) and extending to the highest `R` offset seen (the unseen tail is not
claimed).

**`view.py`**: `view.py hex --image WORK/<id> --range LO-HI [--region main|lc1|lc2|hi]`
(16 bytes per line, offset and ASCII at the right), `view.py text` (the same
range decoded as high-bit ASCII text), and `view.py png --image ... --range LO-HI
--bytes-per-row N --out FILE.png [--scale S]`. The PNG shows the range as a
1-bit bitmap of `N` bytes per row with **7 pixels per byte** (bit 0 is the
leftmost pixel, bit 7 the palette bit and is ignored), as the Apple II hi-res
screen does. Write the PNG with `zlib` and `struct` only (a small `write_png`;
`/home/ubuntu/eos/find_store_range.py` has one you may read for the idea, but do
not copy EOS-specific code). Default scale 2.

**Tests:** a synthetic image with a string `C8 C5 CC CC CF 8D` (high-bit "HELLO"
and CR) found as `high` with text `HELLO.`; a low-bit string; a run with fewer
than 3 letters not reported; code bytes excluded; `tables` finds a range with
`B`/`R` flags and reports the base and the highest read offset; `view.py hex`
output for a known range, exactly; `view.py png` of a bitmap whose bytes are
`01 00 03 00` at 2 bytes per row produces a PNG that, read back with a small
decoder in the test, has the expected pixels (row 0: pixel 0 set; row 1: pixels
0 and 1 set).

**Commit:** `tools/re/datafind.py`, `tools/re/view.py`, `tests/re-analysis-test.sh`.

### T11. `coverage.py`: onto disk bytes, classes, report (simple model)

Create `tools/re/coverage.py`.

**`coverage.py collect --kb DIR --work WORK DISKID=IMAGE ...`** does, for every
image id in `images.tsv` that has a `WORK/<id>.acc` or a `WORK/<id>.reach.tsv`:

1. Projects every claim and flag byte of the image onto disk bytes through the
   hits of `provenance.find_sectors`. A full hit at `base` maps image offset
   `base + o` to `(disk, track, sector, o)` for `o` in `0..255`. A `quarter` hit
   maps only that quarter's 64 bytes. A sector with `dups > 1` is projected to
   every sector with that content.
2. Per image, the inputs are: `WORK/<id>.acc` (flags), `WORK/<id>.reach.tsv`
   (obs and static claims, the combined output of `reach.py` for both banks if
   needed), `WORK/<id>.tables.tsv` (table claims), `WORK/<id>.gaps.tsv`
   (`code-inferred`), `WORK/<id>.strings.tsv` and `WORK/<id>.data.tsv`
   (data and text). A missing file means "none".
3. Derives the operand flags: for every `X` byte the decoded `size` gives
   `x` on the following `size-1` bytes.
4. Merges with the existing `access.tsv` and `claims.tsv` (never removes a flag or
   claim; unions; `evidence` counts images), and writes them with
   `kb.write_tsv`, ranges run-length encoded (sections 3.3, 3.4), sorted by disk
   (in `disks.tsv` order), track, sector, start, kind.
5. Prints `collect: IMAGES images, PROJECTED projected bytes, UNPROJECTED unprojected claimed bytes`
   (unprojected = claimed image bytes that matched no sector).

**`coverage.py classify --kb DIR`** sets `class`, `confidence` and `evidence` of
`sectors.tsv` rows (never of `boot`, `loader`, `rwts` or a class a person set):

* a sector that was read (has a `loads.tsv` row) and is uniform (`fill` not `-`)
  becomes `empty`, confidence `observed`, evidence `fill=<byte>`;
* otherwise, count the sector's bytes by claim: `code` = any of `code-obs`,
  `code-static`, `code-inferred`; `data` = `data-obs` or `table`; `text`. Each
  byte counts once with the priority code > text > data. `claimed` = the sum.
  If `claimed < 64`, change nothing. Else the class is the kind with at least
  75% of `claimed`, or `mixed`. Confidence is `observed` if at least 75% of that
  kind's bytes are `code-obs` or `data-obs`, else `inferred`. Evidence is
  `claims.tsv`.
* A row is the tool's to change if its `evidence` is `loads.tsv`, `claims.tsv`
  or starts with `fill=`, or its class is `unread`. Any other row (for example
  the `boot` row that a person set) is left alone. Print the number of sectors
  changed.

**`coverage.py report --kb DIR`** prints, for each disk, one line:
`d1: read_nonuniform=N claimed=C code=K data=D text=T unclaimed=U` (bytes, over
the non-uniform sectors that were read), then, with `--list-unclaimed`, the ranges
of read non-uniform sectors with no claim (`disk track sector start end`, adjacent
rows merged, only those of at least 16 bytes), sorted by size, largest first,
limited by `--top N`.

**Tests** (synthetic knowledge base, as in `tests/re-loadmap-test.sh`): an image
in which sector A (code) and sector B (a table) and sector C (text) sit at known
places with a reach output, a table claim and a strings file; `collect` projects
the flags and claims onto the right disk coordinates (check exact rows of
`access.tsv`, including `x` operand flags and run-length encoding); the same
sector found twice at two addresses gives the union; two identical sectors both
get the claims; `classify` gives `code`, `data`, `text`, `mixed` (a sector with
half code and half data), leaves a sector with 10 claimed bytes `loaded`, makes a
read uniform sector `empty`, and does not touch a sector set to `boot`; running
`collect` and `classify` twice leaves all files unchanged (`cmp`); `report`
prints the exact lines.

**Commit:** `tools/re/coverage.py`, `tests/re-analysis-test.sh`.

### T12. End-to-end test on a tracked disk (simple model)

`tests/re-analysis-pipeline-test.sh <build-dir>`: the whole P2 pipeline on
`../dsk/dos33.dsk`, in a temporary directory (the generality check of the parent
plan; nothing in the test is EOS). Steps:

1. `kb.py init`, a one-row `recordings.tsv` (boot, 600 frames), `rerun.py` with
   `--disk-log` (pass 1).
2. `images.py frames LOG --frames 600 --kinds > K`; `rerun.py` with
   `--snapshot-frames=<frames> --snapshot-dir=S --access-map` (pass 2);
   check that `--hash-frames` equals that of pass 1.
3. `images.py build`; `reach.py` on every image of kind `final` (both banks if
   the `.acc` has `X` flags in LC); `dispatch.py` (`indirect`, `rts`, `ptrtab`,
   `keys`), re-running `reach.py` with the new seeds up to 3 rounds or until no
   new seeds; `gaps.py`; `datafind.py strings` and `tables`;
   `coverage.py collect`, `classify`, `report`.
4. Checks: every `X` flag of every image is a legal opcode in `op6502` (this
   validates the table against the emulator); every claim row has
   `start <= end`; at least one `code-obs` row; the `obs` claims of `reach.py`
   are identical with and without `--no-flags` (the known-flag analysis never
   loses an executed instruction); every `code-obs` byte of `claims.tsv` has an
   `X` or `x` flag in `access.tsv`; the whole pipeline run twice gives identical
   `access.tsv`, `claims.tsv`, `images.tsv` and `sectors.tsv`.
5. **Measure and record**, then tighten the checks: print how many bytes are
   `code-obs`, `code-static` and `data-obs`, and how many are unclaimed among the
   read non-uniform bytes. Once you have seen the numbers on a real run, add a
   check that `code-obs` is at least half of what you measured (a floor with
   room).

Add `bash re-analysis-pipeline-test.sh "$bin"` to `tests/run-tests.sh`.

**Hold-out measurement (report only, not a test):** on the largest `final` image,
run `reach.py` with seeds from a random half of the `X` addresses (use a fixed
seed, `random.Random(1)`), and report: the share of the other half that
`reach.py` finds (recall), and the share of its `static` instruction starts that
are in the full `X` set (precision against what ran). Put the two numbers in
your report.

**Verify:** the test passes; the suite prints `Success!`.

**Commit:** `tests/re-analysis-pipeline-test.sh`, `tests/run-tests.sh`.

### T13. Run it on EOS (simple model; takes some time)

Use a **release** build: `cmake -G Ninja -B cmake-build-release
-DCMAKE_BUILD_TYPE=Release && ninja -C cmake-build-release`. Work in `$SCRATCH`.
Let `A2=cmake-build-release/tools/a2run/a2run` and
`IMG="d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk"`.

1. `decoded/eos/kb/check-disks.sh` prints three `OK` lines.
2. **Distinct recordings.** `cmp decoded/eos/eos_menu_0.keys
   decoded/eos/eos_menu_1.keys`: if identical, skip `eos_menu_1` below, and put
   `same keys as eos_menu_0; not re-run in P2` in its `notes` column of
   `recordings.tsv`.
3. **Pass 1** (disk logs), for each recording to run:
   `tools/re/rerun.py --kb decoded/eos/kb --a2run $A2 $IMG ID --
   --disk-log=$SCRATCH/ID.log`.
4. `images.py frames $SCRATCH/ID.log --frames <the recording's frames> --kinds >
   $SCRATCH/ID.kinds`, and the same without `--kinds` into `ID.frames`. If it
   stops at its limit, report the numbers and stop.
5. **Pass 2b** (images and flags): `mkdir $SCRATCH/ID.snap`; `rerun.py ... ID --
   --snapshot-frames=$SCRATCH/ID.frames --snapshot-dir=$SCRATCH/ID.snap
   --access-map --hash-frames=$SCRATCH/ID.hash2`. Check that `ID.hash2` equals the
   hash file of a plain run (do it for `eos`).
6. **Images:** `images.py build --kb decoded/eos/kb --recording ID --snap
   $SCRATCH/ID.snap --kinds $SCRATCH/ID.kinds --out $SCRATCH/work` for each
   recording, in the order of `recordings.tsv`.
7. **Refresh the load map** with the window of T1. **Pass 2a:** the snapshots for
   `locate` must be dense inside bursts (P1's `snapframes`) and include the settle
   points, so take the union:
   `( loadmap.py snapframes LOG ; images.py frames LOG --frames N ) | sort -un >
   $SCRATCH/ID.frames2`, run `rerun.py ... ID -- --snapshot-frames=$SCRATCH/ID.frames2
   --snapshot-dir=$SCRATCH/ID.snap2` (no `--access-map`), then
   `loadmap.py locate --kb decoded/eos/kb --recording ID --log LOG --snap
   $SCRATCH/ID.snap2 --window 700 --out $SCRATCH/ID.loads2 $IMG` for each
   recording, and `loadmap.py apply --kb decoded/eos/kb` with all of them in the
   order of `recordings.tsv`. Report the `loadmap.py report` lines before and after
   and how many rows were upgraded. If `snapframes` stops at its limit, report and
   stop. Delete the `.snap2` directories afterwards.
8. **Executed opcodes are legal:** over every `WORK/<id>.acc`, every address with
   the `X` flag must decode as legal in `op6502`. Report the count of
   instructions checked, and any illegal ones (there should be none; if there are
   some, stop and report: either the table or the emulator differs).
9. **Reach:** for each image of kind `steady` or `final` (and, as a check, a few
   `settle` images), `reach.py` (both banks if the `.acc` has `X` flags in LC;
   the output is `WORK/<id>.reach.tsv`), then up to 3 rounds of `dispatch.py`
   `indirect`, `rts`, `ptrtab` with `reach.py --seeds` (union of all seed
   files), then `keys`, `gaps.py`, `datafind.py`.
10. `coverage.py collect`, `classify`, `report --list-unclaimed --top 40` (give the
    disk images as arguments); put the report in `$SCRATCH/coverage.txt`.
    Run `collect` and `classify` again: nothing changes.
11. `git diff --stat decoded/eos/kb`: only `recordings.tsv`, `loads.tsv`,
    `overlays.tsv`, `images.tsv`, `access.tsv`, `claims.tsv`, `keys.tsv` and
    `sectors.tsv` changed. `check-disks.sh` still prints three `OK` lines.
12. In your report: per recording, the number of image frames and distinct
    images; the numbers of step 7 and 8; the `reach` summary lines for the
    largest image; the hold-out numbers of T12 for that image; the `report`
    lines; the sectors changed by `classify`.

**Commit:** the files named in step 11, with the report lines in the message.

### T14. What the numbers mean (stronger model; analysis)

Input: `$SCRATCH/coverage.txt`, the knowledge base, the images.

1. **Check a sample by hand.** Pick 20 claims, spread over `code-obs`,
   `code-static`, `code-inferred`, `table` and `text`, with at least 5
   `code-static` and 5 `code-inferred`. For each, disassemble the bytes in the
   image (`tools/id`, or `apple2tc --asm` on a `.b33` cut from the image) and say
   whether the claim is right. Report the results as a table. If a `code-static`
   or `code-inferred` claim is wrong, find which rule made it and say so (this
   is the measure of how much the static claims can be trusted).
2. **`BRK`.** Find what the `BRK` handler does (the vector at `$FFFE` as seen in
   an image, and the code it points to). Is the byte after `BRK` an argument? Is
   the return address adjusted? If the handler is a dispatcher (for example it
   reads that byte and jumps through a table), record it: write the handler's
   address and the number of inline bytes into a file for `reach.py`'s
   `--inline-call`, and its tables for `dispatch.py ptrtab`; re-run steps 9-10 of
   T13 and report what changed.
3. **The largest unclaimed ranges** (the top 40 of the report): for each, say what
   it probably is (a graphic, a table, packed or encoded data, code that no seed
   reaches, or empty space between things) and how you know, using `view.py` and
   the access flags. Anything you can identify with confidence goes into
   `labels.tsv` (key `disk:track:sector:offset`, a kind and a name, a confidence,
   and an evidence that says how to see it again).
4. **The sectors that did not project** (`UNPROJECTED` in the collect summary):
   why? (The 36-of-150 group of P1; code that is relocated or copied through a
   different transformation.) If one transformation explains many, describe it
   precisely and write it in `notes/code-map.md` as something P3 or later should
   handle.
5. **Write `decoded/eos/kb/notes/code-map.md`**: for each disk, which tracks hold
   code, data, text, graphics (as far as known), by evidence; the key alphabets
   found (`keys.tsv`) and which screens they probably belong to (inferred, say
   so); the dispatch tables; what remains unknown. State measured and inferred
   things separately, as `notes/boot.md` does.

**Commit:** `decoded/eos/kb/notes/code-map.md`, `labels.tsv`, and any
`--inline-call` or seed files you made, under `decoded/eos/kb/analysis/`
(a plain text file per kind, with a header comment saying how it was made).

### T15. Close P2 (simple model)

1. Add a section "Images, access flags and static analysis" to
   `docs/decompiling/reverse-engineering.md`: `--access-map` and the `.acc`
   format; the pipeline in order (frames, two runs, build, reach, dispatch,
   gaps, datafind, collect, classify, report); and, in general form, these
   lessons: *address-space analysis must be keyed by content, not by RAM address,
   when overlays land in different places*; *a flag is only valid for an image if
   the bytes did not change over the interval*; *BRK and inline data need
   handling before tracing*; *prefer executed bytes as seeds and mark static
   claims separately*.
2. Update `decoded/eos/kb/README.md` (new files, the `mixed` class, the formats
   of section 3).
3. In the parent plan, replace the bullets of P2 with a short description of what
   was done, and add `Done (YYYY-MM-DD): see
   2026-12-14-eos-p2-images-and-static-analysis-plan.md`. Change nothing else.
4. In this document, change the status line to `Status (YYYY-MM-DD): done.` and
   add a *Results* section: commits, the numbers of T12 and T13, the T14 sample
   table, and anything that differed from this plan.
5. Run the whole suite; it prints `Success!`.

**Commit:** the docs and plan files named above.

## 6. Exit criteria

* `tests/access-map-test.sh`, `tests/re-analysis-test.sh` and
  `tests/re-analysis-pipeline-test.sh` pass and are run by `tests/run-tests.sh`,
  which prints `Success!`.
* Without the new options, `a2run`'s output is byte-identical to before; with
  `--access-map`, the run's frame hashes are unchanged.
* `check-disks.sh` still prints three `OK` lines.
* Every executed opcode seen in the EOS runs decodes as legal in `op6502`
  (T13 step 8).
* `images.tsv`, `access.tsv`, `claims.tsv`, `keys.tsv` exist in the EOS knowledge
  base and the tools that write them are idempotent.
* `loadmap.py report` is re-run after T1's window and its numbers are recorded.
* Every read sector with at least 64 claimed bytes has a class other than
  `loaded`; the others are listed with a reason in `notes/code-map.md`.
* The coverage report lists the largest unclaimed ranges and T14 says what each
  one is, or says it does not know.
* `notes/code-map.md` exists.
* `grep -rniE 'eos|d1_boot|archive|mission' lib/a2host lib/a2io lib/engine6502
  tools/re tests/access-map-test.sh tests/re-analysis-test.sh
  tests/re-analysis-pipeline-test.sh` finds nothing that is new in P2.

## 7. Results

Commits, in order: `4d05784` (the detailed plan), `8ec87e7` (T2, `--access-map`), `78a0d01` (T1), `99d5276` and
`78cf37b` (T3 and its fix), `068f71f` (T4), `101f89e` (T5), `d2c5eef` (T6),
`1db2919` (T7), `4420c0d`, `92f50f2` and `8b554de` (T8), `8692b12` (T9),
`4066fec` (T10), `8c3fd15` (T11), `cf8a84b` (T12), `e83489d` (datafind and
images fixes, with no task label), `9b8f8b2` (T13), `8ad71f4` (T14), and the T15
commit that closes P2.

**T12 numbers** (the suite's run of `tests/re-analysis-pipeline-test.sh` on
`dos33.dsk`): measured bytes by claim kind `code-obs` 1331, `code-static` 4422,
`code-inferred` 688, `data-obs` 2714, `table` 1385, `text` 6141. The code-obs
floor is 665 (half of 1331). The coverage line: `read_nonuniform=27136
claimed=10170 code=4260 data=1441 text=4469 unclaimed=16966`. The second run gives
identical `access.tsv`, `claims.tsv`, `images.tsv` and `sectors.tsv`. The T12
hold-out measurement is not in any output I could find. The only hold-out numbers
are T13's, below, and they are for a steady image.

**T13 numbers** (commit `9b8f8b2`): the `loadmap.py report` lines went from
d1 read_located 258 to 270, d2 314 to 315, d3 195 to 196 (unlocated non-uniform
34 to 22, 97 to 96, 239 to 238). 326,969 executed opcodes were checked, 0
illegal. Coverage: d1 `read_nonuniform=74752 claimed=24039 unclaimed=50713`; d2
`105216 / 47520 / 57696`; d3 `111104 / 31623 / 79481`. Hold-out on
`Icf9ed653` (steady, not final; see differences): bank 1 recall 884/932 = 0.948,
precision 884/1335 = 0.662; bank 2 recall 907/962 = 0.943, precision 907/1326 =
0.684. `images.tsv` has 378 rows.

**T14 sample** (`notes/code-map.md`, section 5; 33 claims in 27 rows, since rows
25 and 27 each hold four claims):

| Kind | Claims | Right | Right bytes, wrong path | Wrong | Doubtful |
| --- | --- | --- | --- | --- | --- |
| `code-obs` | 3 | 3 | 0 | 0 | 0 |
| `code-static` | 10 | 3 | 1 | 6 | 0 |
| `code-inferred` | 11 | 7 (one "plausible") | 0 | 3 | 1 |
| `table` | 4 | 0 | 0 | 4 | 0 |
| `text` | 5 | 1 | 0 | 4 | 0 |

Wrong `code-static` claims come from `ptrtab` seeds, from following a call into
a region whose contents differ by phase, and from a path that runs into an
illegal opcode. Wrong `code-inferred` claims are short candidates on one
cross-reference, or bytes inside data. The `table` and `text` claims are the unreliable
kinds (the `ptrtab` tables and the letter test of `strings`).

**Differences from this plan**, each checked against the files:

1. `keys.tsv` was not written. `dispatch.py keys` found no keyboard compares in
   any image (all 34 outputs are empty), and no tool writes it (`kb.py` defines
   its header only). The reason is in `notes/code-map.md`, section 7. So the exit
   criterion for `keys.tsv` is not met.
2. T13 step 2's note on `eos_menu_1` was not added: its `recordings.tsv` row still
   reads `as in decoded/eos/README.md`. Not changed in T15.
3. T14 step 2 made no `--inline-call` file: the `BRK` list has variable length.
   Per-image seed files were made instead (`analysis/brk_ops.py`,
   `analysis/brk-ops.txt`).
4. T14's re-run of T13 steps 9-10 (scratch copies) was not merged into
   `claims.tsv`, because `ptrtab` gives mostly wrong claims. `claims.tsv` is T13's.
5. `reach.py` ran on the 17 steady and final images only. The scratch directories
   have 17 `.b1` and 17 `.b2` reach outputs each and none for a settle image, so
   T13 step 9's "as a check, a few settle images" was not done.
6. The hold-out measurement was on `Icf9ed653`, which is a steady image; T12 asked
   for the largest final image, and no final image was measured.
7. The `loaded`-sector criterion holds in part: no `loaded` sector has 64 or more
   claimed bytes. The other 590 `loaded` sectors are not listed one by one with a
   reason in `notes/code-map.md`; it lists them by group (sections 2, 4 and 6).
8. `notes/code-map.md` first said 377 images (the ones with access flags);
   `images.tsv` has 378 rows. Corrected in the note after T15.
9. The T14 commit message gives the `code-static` sample as 4 right, 1 right
   bytes by a wrong path, 5 wrong; that count is wrong. The table in section 5
   of `notes/code-map.md` gives 3, 1, 6, which is the count used above. The
   sample is 33 claims in 27 rows (the note first said 25).

**Suite.** `ninja -C cmake-build-debug && (cd tests && ./run-tests.sh
../cmake-build-debug)` ends with `Success!`.
