# P0: knowledge-base skeleton (detailed steps)

Status (2026-12-14): done.

This expands phase P0 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md). Read sections 2
and 3 of that plan first. This document is written so that each task can be
done exactly as described, in order, without design decisions. If a step does
not work as described, stop and report; do not improvise a different design.

## 1. What P0 produces

| Path | What it is |
| --- | --- |
| `tools/re/kb.py` | A general script (any game) with two subcommands: `init` creates a knowledge base from `.dsk` images, `check` verifies the images against it |
| `tests/re-kb-test.sh` | Test of `kb.py` on synthetic disk images. Needs no EOS files and no build |
| `tests/run-tests.sh` | One added line that runs the test above |
| `decoded/eos/kb/*.tsv` | The EOS knowledge base, created by `kb.py init` |
| `decoded/eos/kb/check-disks.sh` | Runs `kb.py check` on the EOS disks |
| `decoded/eos/kb/README.md` | The knowledge-base rules and file formats |
| `docs/decompiling/reverse-engineering.md` | The start of the general guide |

P0 does **not** read any code on the disks, run the emulator, or classify any
sector beyond `unread`.

## 2. Rules for whoever does this work

1. **Stage only the files each task names.** The working tree has many
   unrelated changes. Never use `git add -A`, `git add .` or `git commit -a`.
   Run `git status --short` before each commit, and check that only the
   task's files are staged.
2. **Nothing about EOS goes into `tools/re/kb.py`.** No disk names, paths or
   hashes. EOS-specific values live only under `decoded/eos/kb/`.
3. Python 3.10 standard library only. No `pip install`.
4. Do not change the parent plan except where task T6 says so.
5. Each commit message ends with the attribution line given in the session
   (for example `Co-Authored-By: ...`). The first line follows the repository
   style, for example `KB: add kb.py init for disk inventories (P0)`.
6. If a test fails, fix the code, not the test, unless the test contradicts
   this document. In that case stop and report.

## 3. File formats (fixed by P0, used by every later phase)

All knowledge-base files are tab-separated text:

* The first line is the header row: the column names below, separated by tabs.
* After the header, a line that starts with `#` is a comment and is ignored.
* An empty field is written as `-`, never left blank.
* Lines end with `\n`. The file ends with `\n`.
* Hex values are upper case, with no `$` or `0x` prefix, and zero-padded to
  the width given.

### 3.1 `disks.tsv`

Header:

```
disk	file	bytes	sha256	format
```

| Column | Meaning | Example |
| --- | --- | --- |
| `disk` | A short id chosen by whoever runs `init` (letters, digits, `_`, `-`) | `d1` |
| `file` | The image's file name, without its directory | `d1_boot.dsk` |
| `bytes` | File size in decimal | `143360` |
| `sha256` | Full SHA-256 of the file, 64 lower-case hex digits (as `sha256sum` prints it) | `df9b…3a4b` |
| `format` | Always `dsk-dos33` in P0 | `dsk-dos33` |

### 3.2 `sectors.tsv`

Header:

```
disk	track	sector	phys	offset	hash	fill	class	overlay	confidence	evidence
```

One row per sector, 560 rows per disk (35 tracks × 16 sectors). Rows are
ordered by disk (in the order of the `init` arguments), then track, then
`sector`.

| Column | Meaning | Format | Example |
| --- | --- | --- | --- |
| `disk` | Id from `disks.tsv` | text | `d1` |
| `track` | Track | 2 hex digits, `00`-`22` | `01` |
| `sector` | DOS 3.3 **logical** sector: its index within the track in the `.dsk` file | 2 hex digits, `00`-`0F` | `06` |
| `phys` | Physical sector (the number in the sector's address field on the real disk) | 2 hex digits | `03` |
| `offset` | Byte offset of the sector in the `.dsk` file: `(track*16 + sector) * 256` | 5 hex digits | `01600` |
| `hash` | First 16 hex digits (lower case) of the SHA-256 of the sector's 256 bytes | 16 hex digits | `3f2a…` |
| `fill` | If all 256 bytes are equal, that byte value; otherwise `-` | 2 hex digits or `-` | `00` |
| `class` | `unread` for every row in P0 | text | `unread` |
| `overlay` | `-` in P0 | | `-` |
| `confidence` | `-` in P0 | | `-` |
| `evidence` | `-` in P0 | | `-` |

`fill` is a plain fact about the bytes, not a classification. A sector of
zeros can still be loaded and used as a buffer, so P0 does not call it
`empty`.

The physical sector comes from the DOS 3.3 logical-to-physical table, the same
one as `dos33_logical_to_phys` in `lib/a2io/disk2_tables.h` and in
`docs/disk/disk-formats.md`:

```python
DOS33_LOGICAL_TO_PHYS = [0x0, 0xD, 0xB, 0x9, 0x7, 0x5, 0x3, 0x1,
                         0xE, 0xC, 0xA, 0x8, 0x6, 0x4, 0x2, 0xF]
```

Example: logical sector `01` is physical sector `0D`.

### 3.3 Files that start with only a header

`init` creates these with just their header line. Later phases fill them in.
Their columns are fixed now so that later phases do not need to agree on them
again.

| File | Header |
| --- | --- |
| `loads.tsv` | `recording	cycle	disk	track	sector	ram_lo	ram_hi	bank	evidence` |
| `overlays.tsv` | `overlay	content_hash	ram_lo	ram_hi	bank	source_sectors	evidence` |
| `labels.tsv` | `key	kind	name	confidence	evidence	comment` |
| `vars.tsv` | `addr	width	name	meaning	confidence	evidence` |

(The separators shown above are tab characters.)

## 4. Tasks

### T1. `kb.py init` and its test

**Create `tools/re/kb.py`.** It starts with `#!/usr/bin/env python3` and is
executable (`chmod +x`). The module docstring says what the script is for and
names the parent plan. Use `argparse` with two subcommands, `init` and `check`.
T1 writes `init`. Add `check` as a subcommand that prints `not implemented`
and exits with status 2; T2 replaces it.

Command line:

```
tools/re/kb.py init --kb DIR ID=PATH [ID=PATH ...]
```

What `init` does, in this order:

1. Parse each `ID=PATH`. The id must match `^[A-Za-z0-9_-]+$`, and ids must be
   unique. Otherwise print an error to stderr and exit with status 2.
2. For each `PATH`: the file must exist and be exactly 143,360 bytes long.
   Otherwise print `error: PATH: not a 143360-byte .dsk image` and exit with
   status 1. Read the whole file into memory.
3. If `DIR/disks.tsv` or `DIR/sectors.tsv` already exists, print
   `error: DIR/<file> exists; refusing to overwrite` and exit with status 1,
   **before writing anything**. (Rule 3 of the parent plan: tools add to the
   knowledge base and do not overwrite it.)
4. Create `DIR` if it does not exist (`os.makedirs(DIR, exist_ok=True)`).
5. Write `disks.tsv` (section 3.1) with one row per image, in argument order.
6. Write `sectors.tsv` (section 3.2).
7. For each file in section 3.3: if it does **not** exist, write it with
   just its header line. If it exists, leave it alone.
8. Print one summary line to stdout, for example
   `kb init: 3 disks, 1680 sectors -> decoded/eos/kb`, and exit with status 0.

Write each file to `NAME.tmp` first, then rename it with `os.replace`, so an
interrupted run does not leave half a file.

Suggested structure (functions in `kb.py`):

* `parse_disk_args(args) -> list[(id, path)]`
* `read_dsk(path) -> bytes`
* `sector_rows(disk_id, data) -> list[list[str]]`: loops `track` 0..34, then
  `sector` 0..15, slices `data[offset:offset+256]`, and builds the columns of
  section 3.2.
* `write_tsv(path, header, rows)`: writes the header row, then the rows, with
  tabs and `\n`, through the `.tmp` file and `os.replace`.
* `read_tsv(path) -> (header, rows)`: skips `#` comment lines. T2 uses it.
* `cmd_init(args)`, `cmd_check(args)`, `main()`.

**Create `tests/re-kb-test.sh`.** It starts with `#!/bin/bash` and
`set -euo pipefail`, takes no arguments, and works from any directory. Use
`here=$(cd "$(dirname "$0")" && pwd)` and `kb="$here/../tools/re/kb.py"`. Make
a temporary directory with `mktemp -d` and remove it on exit with
`trap 'rm -rf "$tmp"' EXIT`. Each failed check prints a line starting with
`FAIL:` to stderr and exits with status 1. At the end, print
`re-kb-test: ok`.

Build the synthetic images with an inline `python3 - <<'PY'` block that writes
two files into `$tmp`:

* `a.dsk`: 143,360 bytes where byte `i` of the file is
  `(i // 256 * 7 + i) & 0xFF`, except that the sector at track `01`, logical
  sector `01` (file offset `0x1100`) is all `0x00`, and track `02`, logical
  sector `0F` (offset `0x2F00`) is all `0xA5`.
* `b.dsk`: 143,360 bytes, all `0x00`.

Checks for T1:

1. `kb.py init --kb "$tmp/kb" x=$tmp/a.dsk y=$tmp/b.dsk` exits with status 0.
2. `sectors.tsv` has exactly 1,121 lines (1 header + 1,120 rows).
3. Its first line is exactly the header of section 3.2.
4. The row for `x`, track `01`, sector `01` has `phys` `0D`, `offset` `01100`
   and `fill` `00`. Find it with
   `awk -F'\t' '$1=="x" && $2=="01" && $3=="01"'`.
5. The row for `x`, track `02`, sector `0F` has `fill` `A5`.
6. The row for `x`, track `00`, sector `00` has `fill` `-`.
7. Every `y` row has `fill` `00` (count them: 560).
8. The `hash` of `x` track `00` sector `00` equals the first 16 hex digits of
   `head -c 256 a.dsk | sha256sum`.
9. `disks.tsv` has 3 lines, and the `sha256` of `x` equals
   `sha256sum a.dsk | cut -c1-64`.
10. `loads.tsv`, `overlays.tsv`, `labels.tsv` and `vars.tsv` each exist and
    have exactly one line, equal to the header in section 3.3.
11. Running the same `init` again exits with status 1, prints `refusing to
    overwrite`, and leaves `sectors.tsv` unchanged (compare `sha256sum`
    before and after).
12. `init` with a 1,000-byte file exits with status 1 and creates no files in
    a fresh `--kb` directory.
13. `init` with the same id twice (`x=… x=…`) exits with status 2.

To check an exit status under `set -e`, use this pattern:

```bash
set +e; "$kb" init --kb "$tmp/kb" x="$tmp/a.dsk" >"$tmp/out" 2>&1; rc=$?; set -e
[ "$rc" -eq 1 ] || { echo "FAIL: second init exited $rc, expected 1" >&2; exit 1; }
```

**Add the test to `tests/run-tests.sh`** as one line, just before the final
`echo "Success!"`:

```bash
bash re-kb-test.sh
```

(`run-tests.sh` runs from the `tests/` directory, as the other `bash …-test.sh`
lines there do.)

**Verify:** `bash tests/re-kb-test.sh` prints `re-kb-test: ok`.

**Commit:** `tools/re/kb.py`, `tests/re-kb-test.sh`, `tests/run-tests.sh`.

### T2. `kb.py check`

Command line:

```
tools/re/kb.py check --kb DIR ID=PATH [ID=PATH ...]
```

What `check` does:

1. Read `DIR/disks.tsv` and `DIR/sectors.tsv` with `read_tsv`. If either is
   missing, or its header is not exactly the header in section 3, print an
   error and exit with status 2.
2. The `ID=PATH` arguments must name **every** disk in `disks.tsv`, and only
   those. A missing id or an unknown id prints an error and exits with status
   2. (A check that skips a disk must not report success.)
3. For each disk, in `disks.tsv` order:
   * If the file does not exist, or its size or SHA-256 differs from
     `disks.tsv`, print `MISMATCH <id> <path>: <what differs>` and record a
     failure.
   * Otherwise compare each of its 560 rows in `sectors.tsv`: `phys`,
     `offset`, `hash` and `fill` must equal what `sector_rows` computes now.
     For each wrong row print `MISMATCH <id> T<track> S<sector>: <column>` and
     record a failure. Also fail if the number of rows for the disk is not 560.
     Do **not** compare `class`, `overlay`, `confidence` or `evidence`, which
     later phases change.
   * If nothing failed, print `OK <id> <file>`.
4. Exit with status 0 if nothing failed, otherwise status 1.

`check` never writes any file.

Add these checks to `tests/re-kb-test.sh`, after the T1 checks, using the
knowledge base T1 made in `$tmp/kb`:

14. `check --kb "$tmp/kb" x=a.dsk y=b.dsk` exits with status 0 and prints two
    `OK` lines.
15. Copy `a.dsk` to `a2.dsk` and change one byte at offset 5000 (use
    `printf '\x01' | dd of=a2.dsk bs=1 seek=5000 conv=notrunc status=none`).
    `check … x=a2.dsk y=b.dsk` exits with status 1 and prints `MISMATCH x`.
16. `check … x=a.dsk` (missing `y`) exits with status 2.
17. Copy the knowledge base, change the `class` of one row to `code` with
    `sed`, and run `check`: it still exits with status 0 (that column is not
    checked).
18. Copy the knowledge base, change the `hash` of one row, keep the images
    correct, and run `check`: it exits with status 1 and prints
    `MISMATCH x T`.

**Verify:** `bash tests/re-kb-test.sh` prints `re-kb-test: ok`.

**Commit:** `tools/re/kb.py`, `tests/re-kb-test.sh`.

### T3. Generality check on a second disk

Run `init` and `check` on one non-EOS 143,360-byte image from `dsk/` into a
temporary directory, **not** into the repository:

```bash
ls -l dsk/*.dsk          # pick one that is exactly 143360 bytes
tools/re/kb.py init  --kb /tmp/…/kb-other g=dsk/<file>.dsk
tools/re/kb.py check --kb /tmp/…/kb-other g=dsk/<file>.dsk
```

Use the session's scratch directory in place of `/tmp/…`. Both commands must
succeed, and `sectors.tsv` must have 561 lines. Write the image name used and
the result in your report. Nothing is committed in T3.

### T4. Create the EOS knowledge base

The EOS images are outside the repository, in `/home/ubuntu/eos/EOS_Crack/`.

1. Before running anything, check the images by hand:

   ```bash
   sha256sum /home/ubuntu/eos/EOS_Crack/d{1_boot,2_archive,3_mission}.dsk
   ```

   The hashes must equal the table in section 3 of the parent plan. If they do
   not, stop and report.
2. Create the knowledge base, with the ids `d1`, `d2`, `d3` in this order:

   ```bash
   tools/re/kb.py init --kb decoded/eos/kb \
     d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
     d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
     d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk
   ```

   Expected: `kb init: 3 disks, 1680 sectors -> decoded/eos/kb`.
3. Create `decoded/eos/kb/check-disks.sh`, executable:

   ```bash
   #!/bin/bash
   # Verify the EOS disk images against this knowledge base.
   # Set EOS_DISK_DIR if the images are somewhere else.
   set -euo pipefail
   here=$(cd "$(dirname "$0")" && pwd)
   dir=${EOS_DISK_DIR:-/home/ubuntu/eos/EOS_Crack}
   exec python3 "$here/../../../tools/re/kb.py" check --kb "$here" \
     d1="$dir/d1_boot.dsk" d2="$dir/d2_archive.dsk" d3="$dir/d3_mission.dsk"
   ```

4. Run `decoded/eos/kb/check-disks.sh`. Expected: three `OK` lines, exit
   status 0.
5. Look at the result and note it in the report (not in the files):
   * `grep -c` the `fill` values that are not `-`: how many sectors on each
     disk have every byte the same.
   * Check that the `disks.tsv` hashes equal the parent plan's table.

**Commit:** `decoded/eos/kb/disks.tsv`, `sectors.tsv`, `loads.tsv`,
`overlays.tsv`, `labels.tsv`, `vars.tsv`, `check-disks.sh`. Do not commit the
disk images.

### T5. Write the two documents

**`decoded/eos/kb/README.md`**, with these sections in this order:

1. *What this is*: one paragraph. The EOS knowledge base, started by P0 of the
   parent plan (link it with a relative path). The main record of what is
   known about the three disks.
2. *The disks*: the three image names, where they are expected
   (`EOS_DISK_DIR`, default `/home/ubuntu/eos/EOS_Crack`), and how to verify
   them (`./check-disks.sh`). Say that the images are not in the repository,
   and that `disks.tsv` holds their hashes.
3. *Rules*: copy the four knowledge-base rules from section 3 of the parent
   plan, keeping their wording, and the sentence about guesses being
   confirmed or refuted.
4. *File formats*: copy section 3 of this document (3.1 to 3.3, including the
   interleave table).
5. *How files change*: `kb.py init` creates the files once. Later phases add
   tools that append rows or change the `class`, `overlay`, `confidence` and
   `evidence` columns. `check` verifies only the columns that come from the
   images. Until those tools exist, edits by hand are allowed, but each
   changed row must have `evidence` filled in, and the change is committed on
   its own with a message that says what it is based on.

**`docs/decompiling/reverse-engineering.md`**, the start of the general guide:

1. A title, *Reverse engineering an Apple II program: general guide*, and one
   paragraph saying that this guide is for understanding a program (as
   opposed to `playbook.md`, which is for turning `apple2tc` output into
   maintainable C), and that it grows as lessons are found. Link
   `playbook.md` and the parent plan.
2. *Tools are general*: section 2 of the parent plan, rewritten so that it
   does not mention EOS except as the first example.
3. *The knowledge base*: a short summary of the rules (link
   `decoded/eos/kb/README.md` as the first example). Say that every game uses
   the same layout under `decoded/<game>/kb/`, created with `tools/re/kb.py
   init`.
4. *Static tracing pitfalls*: section 7 of the parent plan, unchanged except
   for its first line, which loses the reference to P2.2.
5. *Known pitfalls*: section 8 of the parent plan.

Do not add anything that is not in the parent plan or in this document.

**Commit:** `decoded/eos/kb/README.md`,
`docs/decompiling/reverse-engineering.md`.

### T6. Close P0

1. Run the whole test suite if a build exists:
   `cd tests && ./run-tests.sh ../cmake-build-debug` (or the build directory
   that exists). If it fails in a test this work did not touch, note which one
   and that it also fails without these changes (check with `git stash` only
   if the tree is otherwise clean; otherwise just report it). `re-kb-test.sh`
   itself must pass.
2. In the parent plan, change only the P0 section: add one line under its
   heading, `Done (YYYY-MM-DD): see 2026-12-14-eos-p0-knowledge-base-plan.md`,
   with the actual date.
3. In this document, change the status line to
   `Status (YYYY-MM-DD): done.` and add a short *Results* section at the end:
   the commits (short hashes), the second disk used in T3, and the `fill`
   counts from T4.

**Commit:** the two plan files.

## 5. Exit criteria

* `bash tests/re-kb-test.sh` passes, and `run-tests.sh` runs it.
* `decoded/eos/kb/check-disks.sh` prints three `OK` lines.
* `decoded/eos/kb/sectors.tsv` has 1,681 lines, every `class` is `unread`.
* `tools/re/kb.py` contains no EOS names, paths or hashes:
  `grep -niE 'eos|d1_boot|archive|mission' tools/re/kb.py` prints nothing
  (apart from the parent plan's file name in the docstring, which is allowed).
* Both documents of T5 exist and are committed.

## Results

Commits:

* `952e064` T1: `kb.py init`, `tests/re-kb-test.sh`, the `run-tests.sh` line
* `601b170` T2: `kb.py check` and its tests
* `661769f` T4: the EOS knowledge base (`disks.tsv`, `sectors.tsv`, header-only files, `check-disks.sh`)
* `60cdf3a` T5: `decoded/eos/kb/README.md` and `docs/decompiling/reverse-engineering.md`
* `f04fc16` Fix: the `kb.py` docstring named EOS, which section 2 forbids; now it names only the parent plan

Other results:

* T3, second disk: `dsk/dos33.dsk`, init and check both succeed, `sectors.tsv` has 561 lines (nothing committed).
* T4, `fill` counts (sectors where all 256 bytes are equal): d1 253 (all `00`); d2 87 (69 `00`, 18 `FF`); d3 21 (13 `00`, 8 `FF`).
* T4: `check-disks.sh` prints three `OK` lines, exit 0. The `disks.tsv` hashes equal the table in section 3 of the parent plan.
* T6: `cd tests && ./run-tests.sh ../cmake-build-debug` exits 0 and prints `Success!`.
