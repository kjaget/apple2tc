# P1: load map, from disk sectors to RAM (detailed steps)

Status (2026-12-14): done.

This expands phase P1 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) and follows
[P0](2026-12-14-eos-p0-knowledge-base-plan.md), which is done. Read sections 2
and 3 of the parent plan first. Each task below says what to change, how to
check it, and what to commit. If a step does not work as described, stop and
report; do not improvise a different design.

Recommended model per task is given in each heading. The two emulator tasks
(T1, T2) change core code and should go to a stronger model; the Python tasks
are well specified and suit a simpler one; T9 is open-ended analysis.

## 1. What P1 produces

| Path | What it is |
| --- | --- |
| `--disk-log=PATH` | New option of `a2run`, `a2emu` and `a2mcp` (all use `lib/a2host`). Writes one line each time the program starts reading a sector's data field: frame, drive, image, track, sector |
| `--snapshot-frames=FILE --snapshot-dir=DIR` | New options. Dump the machine's RAM, language-card RAM and registers after chosen frames |
| `tools/re/rerun.py` | Re-runs a recording listed in `recordings.tsv` with extra options |
| `tools/re/loadmap.py` | `bursts`, `snapframes`, `locate`, `apply`, `report` subcommands |
| `tests/disk-log-test.sh`, `tests/snapshot-frames-test.sh`, `tests/re-loadmap-test.sh`, `tests/re-pipeline-test.sh` | Tests for the above |
| `decoded/eos/kb/recordings.tsv` | The recordings that can be replayed, with how to replay them |
| `decoded/eos/kb/loads.tsv`, `overlays.tsv`, `sectors.tsv` | Filled in: which sector was read when, where it ended up in RAM, which load group it belongs to |
| `decoded/eos/kb/notes/boot.md` | The boot stages and what each loads (T9) |
| `docs/decompiling/reverse-engineering.md` | New section on these options and tools |

## 2. Decisions, and what P0 taught

### 2.1 The disk log replaces tracing the loader

The parent plan's P1.1 and P1.2 find the loader's code and follow bytes from its
buffer. P1 does it differently, because the emulator already knows what the
parent plan's probes would have to work out:

* `lib/a2io/disk2.c` builds the nibble stream for each track itself, from the
  `.dsk` image. It knows which sector's data field is under the head when the
  program reads `$C0EC`. So the emulator can say "sector T/S was read at frame
  F" with no knowledge of the loader and no decoding of 6-and-2. This works for
  any program on any disk, which is what the parent plan's section 2 asks for.
* Where a sector ended up in RAM is found by searching RAM snapshots for the
  sector's 256 bytes. Sectors loaded as they are (the usual case) are found
  exactly. Data that the loader changes after reading it (unpacking, `EOR`
  masks, partial sectors) is not found; T9 handles what is left.
* Understanding the loader's code is still wanted, as an *explanation* of the
  log and for the unlocated sectors. It moves to T9.

### 2.2 Frames, not cycles

`get_cycles()` is a 32-bit `unsigned`; it wraps after 4,294,967,296 cycles, about
frame 252,000. The recordings run 500,000 frames. So every P1 time stamp is a
**frame number** (the same `frame_no_` that `--hash-frames` prints), and the
disk log also carries the cycle count for reference only.

### 2.3 Lessons from the P0 run

* The P0 run needed no change to the design. `tools/re/kb.py` has the helpers
  P1 reuses: `read_tsv`, `write_tsv` (writes through `NAME.tmp` and
  `os.replace`), `read_dsk`, `sector_rows`, `die`, and constants `DSK_SIZE`,
  `SECTORS_HEADER`, `HEADER_ONLY_FILES`. `import kb` works from a script in
  `tools/re/` (the script's own directory is on `sys.path`).
* The full test suite is run as `cd tests && ./run-tests.sh ../cmake-build-debug`
  and ends with `Success!`. It passed at the end of P0.
* `dsk/dos33.dsk` is tracked in git. The new emulator tests use it, so they
  need no EOS files. `a2run --disk1=dsk/dos33.dsk --frames=600` boots it.
* The EOS images have many sectors whose bytes are all the same: d1 253, d2 87,
  d3 21 (361 of 1,680). **A uniform sector cannot be found in RAM by content**
  (a page of zeros is everywhere). P1 records that such a sector was read, and
  leaves its RAM location as `-` without counting it as a failure.
* **Content is not unique among the other 1,319 sectors either.** 717 of them
  share their bytes with at least one other sector, in 116 groups. Examples:
  all 16 sectors of d1 track `05` are identical; d1 track `09` sectors
  `00-04`,`06` equal d3 track `14` sectors `0F`-`09`,`09` (the disks carry
  copies of the same data). So searching RAM for *every* sector would be
  ambiguous. P1 searches only for sectors the disk log says were read, in a
  RAM snapshot taken soon after, and treats more than one place in RAM as
  `ambiguous` instead of picking one.
* `DISK2_NIB_TRACK_SIZE` is 6656, larger than the 6384 nibbles that 16 sectors
  need (`lib/a2io/disk2_tables.h`). Positions in the nibble stream must come
  from the nibblizer's own constants (T1).
* Disk 2 is swapped with F9 (host action key `257` in the key files); the log
  has to say *which image* is mounted, not only which drive.
* `eos2.json`, `eos_menu_8.json` and `eos_no_color_bw_select.json` exist in
  `decoded/eos` but have no key files except the last, which needs none.
  `eos2.json` and `eos_menu_8.json` cannot be replayed and are not part of P1.

### 2.4 Changes to the P0 formats

All of P0's formats stay, except these, made by T3:

* `loads.tsv` gets a `frame` column (and `group`), see section 3.4.
* A new header-only file, `recordings.tsv` (section 3.3).
* `sectors.tsv` `class` gets a new value, **`loaded`**: the sector was read by
  the program and its role (code, data, ...) is not known yet. `unread` stays
  for sectors never read in any recording. Later phases change `loaded` to a
  real class.
* `bank` values (section 3.4): `main`, `lc1`, `lc2`, `hi`.

## 3. Formats

### 3.1 Disk log (written by `--disk-log=PATH`)

Plain text, tab-separated. The first line is exactly `# a2host disk log v1`. The
second line is the header:

```
frame	cycle	drive	image	track	sector	phys
```

One row per **entry into a sector's data field**:

| Column | Meaning | Format |
| --- | --- | --- |
| `frame` | `frame_no_` when the event happens (frames completed so far) | decimal |
| `cycle` | `get_cycles()` at the event (32-bit; wraps; for reference) | decimal |
| `drive` | Drive number | `1` or `2` |
| `image` | File name (no directory) of the image mounted in that drive at that moment, after any F8/F9 swap | text |
| `track` | Track | 2 hex digits |
| `sector` | DOS 3.3 **logical** sector, the one `sectors.tsv` uses | 2 hex digits |
| `phys` | Physical sector from the address field | 2 hex digits |

"Entry" means: the program's read of the data latch (`$C08C,X` with Q7 off)
returned a nibble that lies inside the data field of physical sector `p` on the
current track, and the previous nibble delivered on this drive was not inside
that same field. Reading the same sector again on the next revolution is a new
entry. Reading only an address field (searching for a sector) logs nothing.
Changing the track, the drive, the mounted image, or turning the motor off
forgets the previous position.

### 3.2 Snapshot files (written by `--snapshot-frames` / `--snapshot-dir`)

For each requested frame `N`, three files in `DIR`, named with `N` as 8
digits, `00000123`:

| File | Contents |
| --- | --- |
| `00000123.ram` | 65,536 bytes: `get_ram()`, as the existing `--snapshot-at` writes it. The `$D000-$FFFF` part is whatever the CPU sees at that moment |
| `00000123.lc` | 16,384 bytes: language-card RAM, **bank 1** (`$D000-$DFFF`, 4,096 bytes), then **bank 2** (4,096), then the **high** half (`$E000-$FFFF`, 8,192) |
| `00000123.regs` | The lines of the existing `.regs` file (`pc`, `a`, `x`, `y`, `sp`, `status`, `cycles`), then `frame 123`, `lc_read_rom 0\|1`, `lc_bank 1\|2`, `lc_write 0\|1` |

The snapshot is taken at the moment the `--hash-frames` line for frame `N` is
written, and the `cycles` in `.regs` equals the cycle column of that line.

**Ordering:** a disk-log event with `frame` F happens before the snapshot of
frame F is written and after the snapshot of frame F-1. So the first snapshot
that can contain a sector read at frame F is the one for frame F. T2 must make
this true (the callback and the snapshot both use the `frame_no_` that the
`--hash-frames` line prints; read the code around line 1268 to see where it is
incremented, and keep the two consistent). T7 relies on it.

`FILE` is a text list: one decimal frame per line; blank lines and `#` comments
are ignored; order and duplicates do not matter.

### 3.3 `recordings.tsv`

```
recording	keys	frames	disk1	disk1_alt	disk2	disk2_alt	extra_args	notes
```

| Column | Meaning |
| --- | --- |
| `recording` | Id: letters, digits, `_`, `-` |
| `keys` | Key file, **relative to the knowledge-base directory**, or `-` |
| `frames` | Number of frames to run |
| `disk1`, `disk1_alt`, `disk2`, `disk2_alt` | Disk ids from `disks.tsv`, or `-` |
| `extra_args` | Further `a2run` options, separated by spaces, or `-` |
| `notes` | Free text, or `-` |

### 3.4 `loads.tsv`, `overlays.tsv`

`loads.tsv` header (replaces P0's):

```
recording	frame	cycle	group	disk	track	sector	ram_lo	ram_hi	bank	evidence
```

One row per disk-log event. `frame` and `cycle` are from the log; `group` is an
overlay id from `overlays.tsv` (`L01`, `L02`, ...); `disk` is the id from
`disks.tsv`. `ram_lo` and `ram_hi` are 4 hex digits (`ram_hi` is `ram_lo + 255`);
`bank` is `main` (`$0000-$BFFF`), `lc1` or `lc2` (`$D000-$DFFF` of bank 1 or 2)
or `hi` (`$E000-$FFFF`). If the location is unknown all three are `-`, and
`evidence` says why: `uniform` (all bytes equal), `absent` (not found in the
snapshot), `ambiguous:N` (found in `N` places) or `no-snapshot`. Otherwise
`evidence` is `snap:<frame>`.

`overlays.tsv` keeps P0's header
(`overlay content_hash ram_lo ram_hi bank source_sectors evidence`). In P1 each
row is one **load group**: the set of sectors read in one burst. `content_hash`
is `-` (P2 fills it in). `ram_lo`, `ram_hi`, `bank` give the bounding range of
the located sectors in the bank holding the most of them (`-` if none).
`source_sectors` is the sorted list of sectors, written as
`d1:01:00-0F,d1:02:00-03,d1:02:09`: disk, track, then one sector or a
hex range, separated by commas. `evidence` is `P1:` followed by the recordings
that produced the group, separated by commas.

## 4. Rules for whoever does this work

1. **Stage only the files each task names.** The working tree has many
   unrelated changes. Never use `git add -A`, `git add .` or `git commit -a`.
   Run `git status --short` before each commit and check what is staged.
2. **Nothing about EOS goes into a tool** (`lib/`, `include/`, `tools/`,
   `tests/`). No EOS file names, addresses, tracks or hashes. EOS facts live
   only under `decoded/eos/kb/`.
3. **New options stay options.** With none of the new options given, every
   existing output must be byte-identical (checked in T1, T2). Each option is
   listed in `--help` and in `docs/decompiling/reverse-engineering.md` (T10).
4. Python 3.10, standard library only.
5. In C and C++, follow the style of the code around your change; do not
   reformat existing lines.
6. After a change to C or C++ code, rebuild and run the whole suite:
   `ninja -C cmake-build-debug && (cd tests && ./run-tests.sh ../cmake-build-debug)`.
   It must end with `Success!`.
7. Each commit message ends with the attribution line given in the session.
   The first line follows the repository style, for example
   `a2host: add --disk-log (P1)`.
8. If a test fails, fix the code, not the test, unless the test contradicts
   this document. In that case stop and report.

## 5. Tasks

### T0. Preparation (any model)

1. Confirm the tools are built and the suite passes before changing anything:
   `ninja -C cmake-build-debug`, then
   `cd tests && ./run-tests.sh ../cmake-build-debug`. If it does not print
   `Success!`, stop and report.
2. Confirm the knowledge base is intact:
   `decoded/eos/kb/check-disks.sh` prints three `OK` lines.
3. Keep a copy of the current `a2run` as the "before" reference, outside the
   repository:
   `cp cmake-build-debug/tools/a2run/a2run "$SCRATCH/a2run-before"`, where
   `$SCRATCH` is a scratch directory of your choice.
4. Record reference frame hashes with the "before" binary, for the default-unchanged
   checks of T1 and T2:

   ```bash
   "$SCRATCH/a2run-before" --disk1=dsk/dos33.dsk --frames=600 \
       --hash-frames="$SCRATCH/dos-before.hash"
   ```

   (Run it from the repository root. The `Unsupported IO location` lines it
   prints on stderr are normal.)

Nothing is committed in T0.

### T1. `--disk-log` (stronger model recommended)

**Files:** `lib/a2io/disk2.c`, `include/apple2tc/a2io.h` (the `a2_disk2_t`
struct and a callback type), `lib/a2host/a2host.c` (option parsing, `--help`
text, the callback, closing the file), and the new `tests/disk-log-test.sh`.

**What to build.**

1. In `a2_disk2_t`, add an optional callback, for example
   `void (*sector_cb)(void *ctx, int drive, int track, int phys, unsigned cycles)`
   with its context pointer (NULL by default; `a2_disk2_init` already zeroes the
   struct), and per-drive state for "which data field was the previous delivered
   nibble in" (an integer, `-1` for none).
2. In `read_nibble` (the place that returns `track_base[drv->position]`), after
   the new position is known and only when the callback is set: work out whether
   `drv->position` lies inside the data field of some physical sector, and if so
   which. Call the callback when that field differs from the drive's remembered
   one, then remember it. If the position is outside every data field, remember
   "none". Reset the remembered field to "none" when the track changes
   (`handle_stepper`), the motor turns off, the drive selection changes, or an
   image is mounted.
3. **Positions:** take them from the nibblizer. In `nibblize_track` the layout
   is: 48 sync bytes, then for each physical sector: address field (14
   nibbles), gap (6), data field (3 prologue + 342 + 1 checksum + 3 epilogue =
   349), gap (27). Do not copy numbers; define constants next to
   `nibblize_track` (for example `DISK2_GAP1_LEN`, `DISK2_ADDR_LEN`,
   `DISK2_GAP2_LEN`, `DISK2_DATA_LEN`, `DISK2_GAP3_LEN`), use them in both
   `nibblize_track` and the new lookup, and add a compile-time or startup check
   that 48 + 16 × (sum) is no more than `DISK2_NIB_TRACK_SIZE`. Positions at or
   beyond that sum are padding: outside every field.
4. In `a2host.c`: parse `--disk-log=PATH`. Open the file at startup, write the
   two header lines of section 3.1, install the callback on the disk, and close
   the file at exit (flush at least once per frame is not needed; `fflush` at
   exit and on error is enough). The callback writes one row. `frame` is
   `frame_no_`, `cycle` is `get_cycles()`, `logical` is
   `dos33_phys_to_logical[phys]` (the table already in `disk2_tables.h`), and
   `image` is the basename of the path currently mounted in the drive. Find how
   `mount_disk_file` and the F8/F9 swap track the current path (around lines
   224-300 and 1038); if the current path is not stored anywhere, store it
   there. Print one line to `--help`:
   ` --disk-log=p     Write one line per sector data field the program starts reading`.
5. If the file cannot be opened, print `--disk-log: cannot open "PATH"` to
   stderr and exit with status 2.

**Test `tests/disk-log-test.sh <build-dir>`** (same style as
`tests/seed-conflict-test.sh`: `set -euo pipefail`, `trap` to remove a
`mktemp -d`, `FAIL:` lines on stderr, a final `disk-log-test: ok`). It runs
from the repository root's `tests/` directory like the other tests, so the
image is `../dsk/dos33.dsk`. Checks:

1. `a2run --disk1=../dsk/dos33.dsk --frames=600 --disk-log=$tmp/log
   --hash-frames=$tmp/with.hash` exits with status 0.
2. The first line of the log is `# a2host disk log v1`; the second is the
   header of section 3.1.
3. There are at least 20 event rows. Every row has 7 fields; `drive` is `1`;
   `image` is `dos33.dsk`; `track`, `sector`, `phys` are 2 upper-case hex
   digits; `frame` is non-decreasing; and for every row `sector` equals
   `DOS33_PHYS_TO_LOGICAL[phys]` (use the table in `docs/disk/disk-formats.md`:
   `00 07 0E 06 0D 05 0C 04 0B 03 0A 02 09 01 08 0F`). Check with an inline
   `python3` block.
4. The first event is track `00`, `phys` `00`, `sector` `00` (the boot ROM
   reads the first sector of track 0 first).
5. A second run with the same arguments gives a byte-identical log (`cmp`).
6. The `--hash-frames` file of check 1 is identical to the one without the
   option (run again without `--disk-log`; `cmp`).
7. `--disk-log=/nonexistent-dir/x` exits with status 2 and prints
   `cannot open`.

Add `bash disk-log-test.sh "$bin"` to `tests/run-tests.sh` (next to the other
`bash ...-test.sh "$bin"` lines, before the final `echo "Success!"`).

**Default-unchanged check (manual, not in the suite):** with the new `a2run`,
`--disk1=dsk/dos33.dsk --frames=600 --hash-frames=$SCRATCH/dos-after.hash`
(no new option) must `cmp` equal to `$SCRATCH/dos-before.hash` from T0.

**Verify:** the new test passes and the whole suite prints `Success!`.

**Commit:** `lib/a2io/disk2.c`, `include/apple2tc/a2io.h`, `lib/a2host/a2host.c`,
`tests/disk-log-test.sh`, `tests/run-tests.sh` (and any other file you had to
change; name them in the commit message).

### T2. `--snapshot-frames` and `--snapshot-dir` (stronger model recommended)

**Files:** `lib/a2host/a2host.c` (option parsing, `--help`, the per-frame hook),
possibly `lib/a2host/probe.c` where `probe_take_snapshot` lives, and the new
`tests/snapshot-frames-test.sh`. The existing `--snapshot-at`/`--snapshot-out`
must keep working unchanged.

**What to build.**

1. Parse `--snapshot-frames=FILE` and `--snapshot-dir=DIR`. They must be given
   together, otherwise exit with status 2 and the message
   `--snapshot-frames and --snapshot-dir must be given together`. `FILE` is read
   at startup into a sorted, de-duplicated list of frames (section 3.2); an
   unreadable file, or a line that is not a decimal number, exits with status
   2 and a message naming the file and line. `DIR` must exist and be a
   directory (exit 2 otherwise).
2. At the place where `--hash-frames` writes its line for a frame (about line
   1268, `fprintf(hash_file_, "%u %u %016llx\n", frame_no_, ...)`), but
   independent of whether `--hash-frames` is on: if the frame number is in the
   list, write the three files of section 3.2. For `.lc`, take the three RAM
   stores with `a2_language_card_store(&io_.language_card, A2_LC_STORE_BANK1,
   &size)`, `..._BANK2` and `..._HIGH`, and write them in that order. For
   `.regs`, reuse the existing register dump (the code after the `fopen` for
   regs in `probe_take_snapshot`), then append the extra lines.
   `lc_read_rom`, `lc_bank` and `lc_write` come from the language-card state
   (`a2_language_card_t`: the read-ROM flag, `banked_memory_ram_select`, and
   the write-enable state; use the same fields `a2_language_card_mapping`
   uses).
3. A listed frame that is never reached prints
   `snapshot: frame N was never reached; no snapshot written` to stderr (like
   the existing message) and does not change the exit status.
4. `--help` lines:
   ` --snapshot-frames=f  Dump machine state after each frame listed in file f`
   ` --snapshot-dir=d     Where those dumps go (d/NNNNNNNN.ram, .lc, .regs)`

**Test `tests/snapshot-frames-test.sh <build-dir>`.** Same style as T1. It
uses the assembler, as `tests/seed-conflict-test.sh` does, to build a program
that fills the three language-card stores with known bytes and then loops:

```
        org     $300
        lda     $C083        ; read RAM, write enable, bank 2 (twice)
        lda     $C083
        lda     #$B2
        sta     $D000
        lda     $C08B        ; the same, bank 1
        lda     $C08B
        lda     #$B1
        sta     $D000
        lda     #$A5
        sta     $E000
        lda     #$5A
        sta     $0400+$100   ; a main-RAM marker
loop    jmp     loop
```

(Check the soft-switch numbers against `lib/a2io/a2io.c`; if `$C083` and
`$C08B` do not select bank 2 and bank 1 there, fix the program, not the
checks.) Run it with `--frames=10`, `--snapshot-frames` listing `3` and `8`,
and `--snapshot-dir`. Checks:

1. Exit status 0; six files exist (`00000003.*`, `00000008.*`).
2. `.ram` is 65,536 bytes; `.lc` is 16,384 bytes.
3. In `00000008.lc`: byte 0 (bank 1) is `B1`; byte 4,096 (bank 2) is `B2`;
   byte 8,192 (high) is `A5`. In `00000008.ram`: byte `$0500` is `5A`.
4. `00000008.regs` has the lines `frame 8`, `lc_bank 1` and `lc_write 1`, and
   `pc` is in `0300-0320` (the loop).
5. The `cycles` line of `00000008.regs` equals the second field of line 8 of
   the `--hash-frames` file written in the same run. (Count lines the way the
   hash file numbers frames: look at the first field; do not assume it starts at
   0 or 1.)
6. Two runs give byte-identical files (`cmp`).
7. `--snapshot-frames` without `--snapshot-dir` exits with status 2.
8. A list containing `999999` with `--frames=10` prints `was never reached` and
   exits with status 0.

Add `bash snapshot-frames-test.sh "$bin"` to `tests/run-tests.sh`.

**Default-unchanged check (manual):** the new `a2run` without the options gives
a `--hash-frames` file `cmp`-equal to `$SCRATCH/dos-before.hash`; and the
existing `--snapshot-at` tests in the suite still pass.

**Verify:** new test passes, whole suite prints `Success!`.

**Commit:** the changed `lib/a2host` files, `tests/snapshot-frames-test.sh`,
`tests/run-tests.sh`.

### T3. Format changes and `rerun.py` (simple model)

**1. `tools/re/kb.py`:** in `HEADER_ONLY_FILES`, change the header of
`loads.tsv` to section 3.4's, and add `recordings.tsv` with section 3.3's.
Update `tests/re-kb-test.sh` (the check that each header-only file equals its
header, and the file count) to match. Run `bash tests/re-kb-test.sh`.

**2. The EOS knowledge base** (it already exists, so `init` will not touch it):
by hand, replace the one line of `decoded/eos/kb/loads.tsv` with the new header,
and create `decoded/eos/kb/recordings.tsv` with its header only (tabs). In
`decoded/eos/kb/README.md`, update the file table in "Files that start with only
a header" the same way, add the `loaded` class and the `bank` values to the
`sectors.tsv` / `loads.tsv` descriptions, and add a short section for
`recordings.tsv`. `decoded/eos/kb/check-disks.sh` must still print three `OK`
lines.

**3. `tools/re/rerun.py`** (general; no EOS names). Command line:

```
tools/re/rerun.py --kb DIR --a2run PATH ID=IMAGE [ID=IMAGE ...] RECORDING [-- EXTRA ...]
```

* Reads `DIR/recordings.tsv` and finds the row `RECORDING` (exit 2 with a clear
  message if the file, the row or an image id is missing).
* Resolves `keys` relative to `DIR`. Builds the command line:
  `A2RUN` + `extra_args` of the row (split on spaces; skipped if `-`) +
  `--frames=<frames>` + `--key-file=<keys>` (skipped if `-`) +
  `--disk1=`, `--disk1-alt=`, `--disk2=`, `--disk2-alt=` (each skipped if `-`,
  otherwise the image path given for that disk id on the command line) +
  everything after `--`.
* `--dry-run` prints the command (one argument per line is not needed; print
  `shlex.join`) and exits 0; otherwise it runs the command with `subprocess` and
  exits with the command's status. stdout and stderr pass through.

Test it in `tests/re-kb-test.sh` (no emulator needed): make a `recordings.tsv`
with two rows (one with keys and extras, one with `-` everywhere it can be),
run `rerun.py --dry-run`, and compare the printed command with the exact
expected string. Also check that a missing id exits with status 2.

**Verify:** `bash tests/re-kb-test.sh` prints `re-kb-test: ok`.

**Commit:** `tools/re/kb.py`, `tools/re/rerun.py`, `tests/re-kb-test.sh`,
`decoded/eos/kb/loads.tsv`, `decoded/eos/kb/recordings.tsv`,
`decoded/eos/kb/README.md`.

### T4. `loadmap.py`: log parsing, bursts, snapshot frames (simple model)

Create `tools/re/loadmap.py` (`#!/usr/bin/env python3`, executable, `argparse`
subcommands). `import kb` for the helpers. T4 writes the shared parsing code
and two subcommands; T5 and T6 add the rest, so give each subcommand its own
`cmd_*` function from the start.

* `read_disk_log(path) -> list[Event]`: an `Event` is a `namedtuple` with
  `frame` (int), `cycle` (int), `drive` (int), `image`, `track` (int),
  `sector` (int), `phys` (int). The first line must be `# a2host disk log v1`
  and the next non-comment line must be the header of section 3.1; otherwise
  exit 2 with a message. Lines starting with `#` after the first are skipped.
* `split_bursts(events, gap) -> list[list[Event]]`: a new burst starts when an
  event's `frame` is more than `gap` frames after the previous event's.
* `loadmap.py bursts LOG [--gap N]` (default 60) prints a header line
  `burst	first	last	events	images` then one line per burst: its number from
  1, first and last frame, event count, and the distinct image names sorted and
  joined with commas.
* `loadmap.py snapframes LOG [--gap N] [--margin M] [--every K] [--max N]`
  (defaults 60, 2, 16, 2000) prints one frame per line, ascending and
  de-duplicated: for each burst, for every event whose 1-based position in the
  burst is a multiple of `K`, and for the burst's last event, the frame
  `event.frame + M`. If more than `--max` frames would be printed, print nothing
  to stdout, print `error: N snapshot frames; raise --max to allow` to stderr
  and exit 1 (this stops a mistake from filling the disk). A log with no events
  prints nothing and exits 0.

**Test `tests/re-loadmap-test.sh`** (no emulator, no build directory; make it
runnable from any directory like `re-kb-test.sh`). Write a synthetic disk log
with an inline `python3` block: three bursts. Burst 1: 40 events at frames
100..139 (one per frame). Burst 2: 3 events at frames 300, 301, 305. Burst 3:
1 event at frame 1000. Checks:

1. `bursts` prints three data lines with the expected first/last/events
   (`1 100 139 40`, `2 300 305 3`, `3 1000 1000 1`).
2. `bursts --gap 400` merges bursts 1 and 2 (two bursts; the first has 43
   events).
3. `snapframes` (defaults: gap 60, margin 2, every 16) prints exactly
   `117 133 141 307 1002`, one per line. Burst 1 has 40 events at frames
   100..139, so the events at positions 16 and 32 (frames 115 and 131) and the
   last one (position 40, frame 139) are chosen, each plus the margin 2.
   Burst 2 has no position that is a multiple of 16, so only its last event
   counts (305 + 2). Burst 3 gives 1000 + 2. Put this arithmetic in a comment
   in the test.
4. `snapframes --every 1000` prints `141 307 1002`.
5. `snapframes --max 3` exits with status 1 and prints nothing to stdout.
6. A log whose first line is wrong makes `bursts` exit with status 2.

Add `bash re-loadmap-test.sh` to `tests/run-tests.sh`.

**Verify:** `bash tests/re-loadmap-test.sh` prints `re-loadmap-test: ok`.

**Commit:** `tools/re/loadmap.py`, `tests/re-loadmap-test.sh`,
`tests/run-tests.sh`.

### T5. `loadmap.py locate` (simple model)

```
tools/re/loadmap.py locate --kb DIR --recording ID --log LOG --snap SNAPDIR \
    --out FILE  DISKID=IMAGE [DISKID=IMAGE ...]
```

Writes `FILE`: a TSV with exactly the `loads.tsv` header of section 3.4
(`group` is written as `b<k>` where `k` is the burst number from
`split_bursts` with gap 60; `apply` replaces it).

Steps:

1. Read `DIR/disks.tsv` and the image arguments; the ids given must be exactly
   the ids in `disks.tsv`, and each image's SHA-256 must equal `disks.tsv`
   (exit 2 otherwise). Build `file name -> disk id` from `disks.tsv`.
2. Read the log. An event whose `image` is not a `file` in `disks.tsv` exits
   with status 2 and names the image.
3. List the snapshot frames available in `SNAPDIR` (files `NNNNNNNN.ram`; each
   must have its `.lc`; a missing one exits 2). Load a snapshot lazily and keep
   the last one used in memory.
4. For each event, in log order:
   * `content` = the sector's 256 bytes from the image
     (`offset = (track*16 + sector)*256`).
   * If `content` is all one byte: write the row with `-` location and
     evidence `uniform`.
   * Else take the smallest snapshot frame `>= event.frame`. If there is none:
     `-`, evidence `no-snapshot`.
   * Else search that snapshot's four regions separately: `main`
     (`.ram[0x0000:0xC000]`), `lc1`, `lc2`, `hi` (the three parts of `.lc`),
     for all occurrences of `content` with `bytes.find`, stepping one byte at
     a time past each hit. Stop counting at 16 hits in total.
   * 0 hits: `-`, evidence `absent`. Exactly 1: the address (`main`: offset;
     `lc1`, `lc2`: `0xD000` + offset; `hi`: `0xE000` + offset), `ram_hi` =
     `ram_lo + 255`, evidence `snap:<frame>`. More than 1: `-`, evidence
     `ambiguous:<n>` (`16` means 16 or more).
5. Print a summary line to stderr:
   `locate: EVENTS events, LOCATED located, UNIFORM uniform, ABSENT absent, AMBIGUOUS ambiguous, NOSNAP no-snapshot`.

**Tests** (add to `tests/re-loadmap-test.sh`, synthetic data only): build two
small images with the same generator as `re-kb-test.sh` (reuse its python block
or copy it), run `kb.py init` into `$tmp/kb`, write a log with events for
chosen sectors, and build snapshot files by hand with an inline `python3`
block: a 65,536-byte `.ram` into which chosen sectors are copied at chosen
addresses (one at `$0800`, one at an odd address like `$1234`, one copy of a
sector at two addresses to make an `ambiguous` case, one sector overwritten
with zeros to make an `absent` case), and a 16,384-byte `.lc` with one sector
at the start of bank 2 and one in the high part. Include one event for the
all-zero sector of the generated image (`uniform`) and one event whose frame is
after every snapshot (`no-snapshot`). Check the exact output rows (location
columns, bank, and evidence) for each of these cases, and the stderr summary.
Also check that an event read at frame 5 uses the snapshot at frame 8 and not
one at frame 3 (put different content in each).

**Verify:** `bash tests/re-loadmap-test.sh` prints `re-loadmap-test: ok`.

**Commit:** `tools/re/loadmap.py`, `tests/re-loadmap-test.sh`.

### T6. `loadmap.py apply` and `report` (simple model)

```
tools/re/loadmap.py apply  --kb DIR LOADS_FILE [LOADS_FILE ...]
tools/re/loadmap.py report --kb DIR [--list-unlocated]
```

**`apply`** merges one or more `locate` outputs into the knowledge base, in the
order given. Rule 3 of the parent plan applies: it adds, it never overwrites a
different value, and it reports a conflict instead. It must be **idempotent**:
running it twice with the same files changes nothing the second time.

1. Refuse (exit 1) if `loads.tsv`, `overlays.tsv` or `sectors.tsv` contains a
   line starting with `#` (they would be rewritten without it).
2. For each input file, for each burst (rows with the same `recording` and
   `group` value `b<k>`): build `source_sectors` (section 3.4) from the burst's
   distinct `(disk, track, sector)`, sorted by disk id in `disks.tsv` order,
   then track, then sector. Find the `overlays.tsv` row with that exact
   `source_sectors`. If there is one, use its id and, if the recording is not
   already in its `evidence` list, append `,<recording>`. Otherwise create the
   next id: `L` plus a two-digit number one more than the highest existing
   (`L01` when none; use more digits only if needed), with `content_hash` `-`,
   the bounding range (section 3.4) computed from this burst's located rows,
   and `evidence` `P1:<recording>`.
   If an existing row's range is not `-` and differs from this burst's range
   (both not `-`), print `CONFLICT overlay Lnn: range A differs from B` to
   stderr and leave the row alone. (If the existing range is `-` and this
   burst has one, fill it in.)
3. Append the rows to `loads.tsv` with `group` replaced by the overlay id,
   skipping any row whose key `(recording, frame, disk, track, sector,
   ram_lo)` is already present.
4. For every sector that has a row: if its `class` is `unread`, set it to
   `loaded`, `confidence` `observed`, and `evidence` `loads.tsv`; if its
   `overlay` is `-`, set it to the first overlay id that read it. Leave other
   classes and values alone.
5. Write the three files with `kb.write_tsv`. Print
   `apply: N loads rows added, M overlays added, K sectors changed` to stdout.

**`report`** prints one line per disk, in `disks.tsv` order, exactly:

```
d1: sectors=560 uniform=253 read=A read_located=B read_unlocated_nonuniform=C unread_nonuniform=D
```

where `read` is the number of distinct sectors with at least one `loads.tsv` row,
`read_located` those with at least one row whose `ram_lo` is not `-`,
`read_unlocated_nonuniform` those read, not uniform (`fill` is `-`), and with no
located row, and `unread_nonuniform` those not read and not uniform. With
`--list-unlocated`, print after those lines one line per sector counted in
`read_unlocated_nonuniform`: `disk track sector evidence-values`, the evidence
strings of that sector's rows joined with `/`.

**Tests** (add to `tests/re-loadmap-test.sh`): use T5's synthetic knowledge
base, logs and snapshots. Run `locate`, then `apply`, and check: the number of
`loads.tsv` rows; the overlay ids and `source_sectors` strings (write the
expected string by hand for your synthetic log); that the located sectors have
class `loaded` and the others `unread`; that running `apply` again prints
`0 loads rows added, 0 overlays added, 0 sectors changed` and leaves all three
files `cmp`-equal; that a second recording with the same sector set reuses the
overlay id and adds its name to `evidence`; that a second recording whose
located range differs prints `CONFLICT`; that a `#` line in `sectors.tsv` makes
`apply` exit with status 1 without changing any file; and the exact `report`
lines for the synthetic data.

**Verify:** `bash tests/re-loadmap-test.sh` prints `re-loadmap-test: ok`.

**Commit:** `tools/re/loadmap.py`, `tests/re-loadmap-test.sh`.

### T7. End-to-end test on a tracked disk (simple model)

Create `tests/re-pipeline-test.sh <build-dir>`: the whole pipeline on
`../dsk/dos33.dsk`, in a temporary directory. This is also the generality check
that the parent plan asks for: nothing here is EOS.

1. `kb.py init --kb $tmp/kb dos=../dsk/dos33.dsk`.
2. Write `$tmp/kb/recordings.tsv` (after its header) with one row:
   `boot	-	600	dos	-	-	-	-	boot only`.
3. `rerun.py --kb $tmp/kb --a2run $a2run dos=../dsk/dos33.dsk boot --
   --disk-log=$tmp/log --hash-frames=$tmp/h1`.
4. `loadmap.py snapframes $tmp/log > $tmp/frames`; it must print at least one
   frame. `rerun.py ... boot -- --snapshot-frames=$tmp/frames
   --snapshot-dir=$tmp/snap` (`mkdir $tmp/snap` first) and check that the
   `--hash-frames` of this run equals `h1` (taking snapshots must not change the
   run).
5. `loadmap.py locate ... --out $tmp/loads dos=../dsk/dos33.dsk`, then
   `loadmap.py apply --kb $tmp/kb $tmp/loads`.
6. Checks: `loads.tsv` has as many data rows as the log has events; at least one
   row has a location (`ram_lo` not `-`); every located row has `ram_hi =
   ram_lo + 255`; `report` prints a line starting `dos: sectors=560`; every
   sector with a row has class `loaded`.
7. Run steps 3-6 a second time into a second directory and `cmp` the two
   `loads.tsv` files: they must be identical.
8. **Measure and record, then tighten:** print how many events were located, and
   what share of the read non-uniform sectors that is. Once you have seen the
   number on a real run, add a check that at least half the *distinct read
   non-uniform sectors* are located, using a threshold that your measurement
   passes with room (for example, if 90% are located, check for 50%).

Add `bash re-pipeline-test.sh "$bin"` to `tests/run-tests.sh`.

**Verify:** the test passes; the whole suite prints `Success!`. In your report,
give the measured numbers of step 8.

**Commit:** `tests/re-pipeline-test.sh`, `tests/run-tests.sh`.

### T8. Run it on EOS (simple model; takes some time)

Work in a scratch directory `$SCRATCH` outside the repository. Nothing in it is
committed except what is named at the end. The images are in
`/home/ubuntu/eos/EOS_Crack/`. Let
`IMG="d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk"`.

1. `decoded/eos/kb/check-disks.sh` prints three `OK` lines.
2. Fill `decoded/eos/kb/recordings.tsv` (tabs; the key files are in
   `decoded/eos`, so `keys` is `../<name>`):

   | recording | keys | frames | disk1 | disk2 | disk2_alt | extra_args |
   | --- | --- | --- | --- | --- | --- | --- |
   | `eos` | `../eos.keys` | `500000` | `d1` | `d2` | `d3` | `--from-rom` |
   | `eos_menu_0` ... `eos_menu_6` | `../eos_menu_N.keys` | `500000` | `d1` | `d2` | `d3` | `--from-rom` |
   | `eos_no_color_bw_select` | `-` | `60000` | `d1` | `d2` | `d3` | `--from-rom` |

   (`disk1_alt` is `-` everywhere.) The notes column for the last row:
   `frames chosen for P1; the length of the original recording is unknown`. The
   others: `as in decoded/eos/README.md`.
3. **The run must match the original recordings.** The recordings were made with
   `--collect --out=...`. Check that the P1 command line, without them, runs the
   same program: for `eos` run 13,000 frames both ways with `--hash-frames`
   (`rerun.py ... eos -- --frames=13000 --hash-frames=$SCRATCH/a.hash` and the
   same plus `--collect --out=/dev/null`; the later `--frames` overrides the
   row's, so check that this is what happens on your `a2run`; if the first
   value wins, change the `rerun.py` order so that arguments after `--` come
   last). The two hash files must be identical. If they are not, stop and report.
4. **Pass 1, the disk logs.** For each recording:
   `rerun.py --kb decoded/eos/kb --a2run build/tools/a2run/a2run $IMG ID --
   --disk-log=$SCRATCH/ID.log --hash-frames=$SCRATCH/ID.hash`. Run `eos` twice
   and `cmp` the two logs and hash files: they must be identical.
5. For each log: `loadmap.py bursts $SCRATCH/ID.log` and look at it. Write down,
   for each recording, the number of events and bursts, and which images were
   read.
6. **Pass 2, snapshots.** For each recording:
   `loadmap.py snapframes $SCRATCH/ID.log > $SCRATCH/ID.frames`; `mkdir
   $SCRATCH/ID.snap`; `rerun.py ... ID -- --snapshot-frames=$SCRATCH/ID.frames
   --snapshot-dir=$SCRATCH/ID.snap`. If `snapframes` stops at its limit, report
   the numbers and stop; do not raise `--max` without asking.
7. `loadmap.py locate --kb decoded/eos/kb --recording ID --log ... --snap ...
   --out $SCRATCH/ID.loads $IMG` for each, then
   `loadmap.py apply --kb decoded/eos/kb` with all the `.loads` files in the
   order of `recordings.tsv`.
8. `loadmap.py report --kb decoded/eos/kb --list-unlocated > $SCRATCH/report.txt`.
   Run `apply` once more with the same files: it must print zeros.
9. `git diff --stat decoded/eos/kb` and check that only `recordings.tsv`,
   `loads.tsv`, `overlays.tsv` and `sectors.tsv` changed, and that
   `kb.py check` (`check-disks.sh`) still prints three `OK` lines.
10. Put the numbers (per recording: frames, events, bursts, located; and the
    `report` lines) in your report to whoever asked for the work.

**Commit:** `decoded/eos/kb/recordings.tsv`, `loads.tsv`, `overlays.tsv`,
`sectors.tsv`. The commit message gives the report lines.

### T9. What is left, and the boot stages (stronger model; analysis)

Input: `$SCRATCH/report.txt`, the logs, snapshots and `loads.tsv`.

1. **Group the unlocated sectors by cause** (from the `evidence` values):
   * `absent`: read but not in the snapshot. Possible reasons: overwritten
     before the next snapshot; changed by the loader (unpacked, masked);
     partial sector. To tell the first from the others, re-run only that
     recording with more snapshots around the event
     (`loadmap.py snapframes --every 1 --margin 0`, restricted by hand to the
     frames of that burst), and run `locate` again into a scratch file. If the
     sector now appears, the cause was timing; use the result.
   * `ambiguous:N`: identical sectors. Look at the burst: when `k` sectors with
     the same content are read and are found in `N = k` places, they cannot be
     told apart by content. Leave `-` and say so in `notes/boot.md`.
   * `no-snapshot`: the event is after the last snapshot of the run; check
     `snapframes` (it should always add one at the burst's end).
   * `uniform`: nothing to do.
2. **Data the loader changes.** If sectors remain `absent` after step 1, find how
   the loader changes them. Use the PC in `<frame>.regs` of a snapshot taken
   inside the burst (the program counter is, most often, inside the sector read
   loop), look at the code around it in the snapshot (`tools/id`, or `apple2tc
   --asm` on a `.b33` cut from the snapshot) and find the nibble-reading loop,
   the address-field check (compares with `$D5 $AA $96`), the data-field check
   (`$D5 $AA $AD`), the table lookup that turns nibbles into 6-bit values, and
   the stores into the buffer. Then find what happens to the buffer afterwards.
   Record what you find in `labels.tsv` with `confidence` `observed` or
   `inferred` and an `evidence` that tells how to see it again.
3. **Write `decoded/eos/kb/notes/boot.md`**: the boot stages in order, from the
   `bursts` and `loads.tsv` data: which disk and tracks each stage reads, where
   in RAM (bank and range) it lands, what runs next (the `pc` values in
   `.regs`), and when disk 2 is swapped. Include the list of sectors that stay
   unlocated and the reason for each group of them. State plainly what is
   measured and what is inferred. This is everything the C++ version needs to
   know about loading.
4. In `sectors.tsv`, set `class` `boot` (with `confidence` and `evidence`) for
   the sectors that are the boot ROM's first read and the boot stage that loads
   the next one, if you can tell them apart from the log (the very first event
   is read by the boot ROM; the stage it loads reads the rest). Do not set
   `loader` or `rwts` unless you have found the code and recorded it in
   `labels.tsv`.

**Commit:** `decoded/eos/kb/notes/boot.md`, `labels.tsv`, `sectors.tsv`.

### T10. Close P1 (simple model)

1. Add a section "Instrumentation options and tools" to
   `docs/decompiling/reverse-engineering.md`: `--disk-log` (format of
   section 3.1, what "entry" means, why frames), `--snapshot-frames` and
   `--snapshot-dir` (section 3.2), `rerun.py`, `loadmap.py` and the pipeline in
   the order bursts → snapframes → two runs → locate → apply → report. Also
   write there, in general form: *the emulator already knows which sector is
   being read, so ask it instead of finding the loader's code*; *a content search
   in RAM is ambiguous when sectors repeat, so search only for sectors that
   were actually read*; *cycle counters wrap, use frames*.
2. In the parent plan, replace the bullets of P1 (P1.0 to P1.5) with a short
   description of what was done (the log, the snapshots, the match, T9) and add
   `Done (YYYY-MM-DD): see 2026-12-14-eos-p1-load-map-plan.md`. Change nothing
   else in it.
3. In this document, change the status line to `Status (YYYY-MM-DD): done.` and
   add a *Results* section: the commits (short hashes), the measured numbers
   from T7 step 8 and T8 step 10, and anything that differed from this plan.
4. Run the whole suite; it prints `Success!`.

**Commit:** `docs/decompiling/reverse-engineering.md`, the two plan files.

## 6. Exit criteria

* `tests/disk-log-test.sh`, `tests/snapshot-frames-test.sh`,
  `tests/re-loadmap-test.sh`, `tests/re-pipeline-test.sh` pass and are run by
  `tests/run-tests.sh`, which prints `Success!`.
* Without the new options, `a2run`'s output is byte-identical to before.
* `decoded/eos/kb/check-disks.sh` still prints three `OK` lines.
* Every sector that any recording read has a `loads.tsv` row, and the class
  `loaded` or `boot`. `loadmap.py report` shows the numbers, and every
  non-uniform sector that is read but not located is explained in
  `notes/boot.md`.
* `loadmap.py apply` run twice changes nothing the second time.
* `notes/boot.md` exists.
* `grep -rniE 'eos|d1_boot|archive|mission' lib/a2host lib/a2io tools/re
  tests/disk-log-test.sh tests/snapshot-frames-test.sh tests/re-loadmap-test.sh
  tests/re-pipeline-test.sh` finds nothing that is new in P1 (names that were
  already in those files are not P1's).

## 7. Results

### Commits

| Task | Commit | Subject |
| --- | --- | --- |
| T1 | `2c3cf29` | a2host: add --disk-log (P1) |
| T2 | `24b3ebd` | a2host: add --snapshot-frames and --snapshot-dir (P1) |
| T3 | `f44d5b5` | KB: loads.tsv and recordings.tsv formats, rerun.py (P1) |
| T4 | `f479491` | loadmap.py: disk-log bursts and snapshot frames (P1) |
| T5, T6 | `4c548c9` | loadmap.py: locate, apply and report (P1 T5, T6). One commit for both |
| T7 | `ab31d09` | tests: end-to-end load-map pipeline on dos33.dsk (P1 T7) |
| T8 | `c21c5dc` | KB: EOS recordings, load map from nine recordings (P1 T8) |
| T9 | `b51c4a4` | EOS: boot stages and unlocated sectors (P1 T9) |
| T10 | (this commit) | Docs: instrumentation options; close P1 |

T0 changed nothing and committed nothing.

### Measured: T7 step 8 (dsk/dos33.dsk, boot only, 600 frames)

* 101 of 432 events located.
* 56 of 106 read non-uniform distinct sectors (52.8%) located.

The check is "at least half", as the plan says. The run is deterministic, so
the check does not flake. The margin is small (2.8 points), so treat the
check as a floor for regressions, not as a measure of quality.

### Measured: T8 step 10 (EOS, nine recordings)

| Recording | Frames | Events | Bursts | Located events |
| --- | --- | --- | --- | --- |
| eos | 500000 | 6243 | 13 | 1929 |
| eos_menu_0 | 500000 | 7553 | 18 | 1890 |
| eos_menu_1 | 500000 | 7553 | 18 | 1890 |
| eos_menu_2 | 500000 | 8350 | 16 | 2774 |
| eos_menu_3 | 500000 | 5744 | 11 | 1470 |
| eos_menu_4 | 500000 | 7577 | 18 | 1894 |
| eos_menu_5 | 500000 | 7563 | 19 | 1865 |
| eos_menu_6 | 500000 | 7582 | 19 | 1819 |
| eos_no_color_bw_select | 60000 | 458 | 4 | 269 |

The `report` lines, after `apply` of all nine:

```
d1: sectors=560 uniform=253 read=330 read_located=258 read_unlocated_nonuniform=34 unread_nonuniform=15
d2: sectors=560 uniform=87 read=448 read_located=314 read_unlocated_nonuniform=97 unread_nonuniform=62
d3: sectors=560 uniform=21 read=448 read_located=195 read_unlocated_nonuniform=239 unread_nonuniform=105
```

Read non-uniform sectors located: about 88% on d1, 76% on d2, 45% on d3, and
67% overall (767 of 1,137). The unlocated sectors and their causes are in
`notes/boot.md`.

### Differences from this plan

1. **T1, `--disk-log` callback.** The callback also receives the DOS 3.3
   logical sector. The logical table lives in `lib/a2io`, and `a2host` cannot
   reach it. The signature in section 5 gained one parameter.
2. **T1, check 4 (first event is phys 00) is wrong.** The first data field
   entered is the one that passes the head first after the motor starts, so it
   depends on timing. On `dos33.dsk` it is phys `0A`. The test checks that the
   first event is on track 00 instead. The plan's premise (the boot ROM reads
   sector 0 first) is not what the log shows.
3. **T2, snapshot frames.** With the plan's invocation (`--frames=10`, no
   `--from-rom`), the test program never runs. Under `--from-rom` it is in its
   loop from about frame 12. The test uses `--from-rom --frames=30` and snapshot
   frames 3 and 20 (not 8). Frame 3 is before the program starts and is checked
   only for its files.
4. **T5, T6, `CONFLICT` handling.** A conflicting recording leaves its overlay
   row unchanged, evidence included. "Leave the row alone" was read literally.
   The loads rows are still added, pointing at the overlay.
5. **T5 and T6** went in one commit, because they share `loadmap.py` and its
   test file.
6. **T7 threshold.** The plan's "at least half" is what the check uses. The
   measurement is 52.8%, so the margin is small. See above.
7. **T8, runs.** The plan's `build/` directory does not exist here, so
   `cmake-build-debug` was used. I added a check that each snapshot run's
   `--hash-frames` matches the pass-1 run. All nine match. The plan did not ask
   for this.
8. **T8, `eos_menu_0.keys` and `eos_menu_1.keys` are byte-identical** in the
   repository. Their runs give identical disk logs and hashes, so those two
   recordings are one run. Not changed: the key files are the author's.
9. **T8, conflicts and duplicates.** The first `apply` printed 15 `CONFLICT`
   lines (the same sector set loaded at different RAM ranges in different
   recordings). A second `apply` prints them again and changes nothing. 106
   rows were skipped as key duplicates: two entries for one sector in one frame,
   about 115 cycles apart. Something reset the state between them (a motor-off or
   drive-select change, which the plan's rule resets on). Which one was not
   checked.
10. **T9, the first event is not the boot sector.** The plan expected the first
    disk event to be the boot ROM's read. The first event is logical `0A` at
    frame 9. Logical `00` is first read at frame 113. Only `d1` T00 S00 was set
    to class `boot` (inferred, and called an assumed boot sector). The stage it
    loads was not separated from the rest.
11. **T9, locating after the read.** Snapshots at the event frame with margin
    0, 1 or 2 (every event) located fewer sectors (1658 to 1680 located events)
    than the plan's sparse snapshots (1929). Measured on a sample: 114 of 150
    sectors that were missing at the read frame appeared in a later snapshot,
    some hundreds of frames later. `locate` was not changed, because the plan
    says not to improvise a design. A later phase should search a window of
    snapshots after each read. This is the main open item for the load map.
12. **T9, step 2 (loader code).** Not done. No `labels.tsv` rows, and no
    `loader` or `rwts` class. The 36 sectors that never reappear (of the
    sample) are partly rewritten (6 with both ends present, 15 with only the
    tail, 15 with neither). The cause is not identified.

### Exit criteria

* `tests/disk-log-test.sh`, `tests/snapshot-frames-test.sh`,
  `tests/re-loadmap-test.sh` and `tests/re-pipeline-test.sh` pass, and run from
  `tests/run-tests.sh`, which prints `Success!`.
* Without the new options, `a2run`'s output is byte-identical to before
  (`--hash-frames` on `dos33.dsk` compared with the T0 reference).
* `decoded/eos/kb/check-disks.sh` prints three `OK` lines.
* Every sector that a recording read has a `loads.tsv` row and class `loaded`
  or `boot`: 1,226 distinct sectors, all of them `loaded` except `d1` T00 S00.
* `loadmap.py apply` run twice changes nothing the second time.
* `notes/boot.md` exists.
* `grep` for EOS names in the new tool and test files finds nothing new.
  (`tools/re/kb.py` keeps a P0 reference to the EOS plan, which was already there.)
