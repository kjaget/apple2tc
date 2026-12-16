# P5: timing, poll-stamped keys and the RNG (detailed steps)

Status (2026-12-16): proposed.

This expands phase P5 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) (section 4 and
P5) and follows [P4](2026-12-15-eos-p4-op-lists-plan.md).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent the rules of section 2, its own task section
and the files its task lists under *Reads*, and nothing else.

## 0. What is already known that shapes P5

Measured while writing this plan (2026-12-16) unless a note is named.

* **A program on this machine can see time only through I/O reads.** The
  emulated Apple II+ has no clock card, no interrupts and no VBL register, and
  unmapped `$C0xx` reads return 0 (`lib/a2io/a2io.c`: no floating bus). So the
  only timing inputs are the keyboard (`$C000`), the disk data latch (it advances
  one nibble every 32 cycles, `lib/a2io/disk2.c` `read_nibble`) and the paddle
  timers (`$C064-$C067`, which depend on the paddle value and not on when they
  are read). Everything else the program computes is a function of its inputs,
  whatever the cycle count.
* **`--fast` changes nothing the program can see, except when keys arrive.** It
  multiplies the cycles per frame by 5 (`a2host.c`, `clock_freq_`). Cycle-stamped
  keys are delivered at frame boundaries (`drain_key_presses`, called once per
  frame), so with `--fast` each key arrives up to 85,000 cycles later. Measured
  on `eos_menu_1`: the frame hashes at equal cycle counts agree until cycle 39.98 M
  and then differ in 1,483 of 2,131 aligned frames. The divergence starts right
  after the second key (stamp 39,948,152).
* **Headless runs are already fast.** 36,000 frames of `eos_menu_1` take 1.3 s
  (about 470 times real time) without `--fast`. A "fast mode" for exploration
  is not needed (section 6).
* **The RNG is stepped once per key poll.** Op 2F (`ops.tsv`; routine `$A9C5`)
  is a generator whose state is the 5 bytes `$A9B9-$A9BD` (scratch at
  `$A9BE-$A9C0`). `$93F7` is `BRK 2F 00 00 00 10 FF`, run at the top of every
  pass of op 08, just before the key poll `LDA $C000` at `$93FE`. So the RNG
  state depends on **how many polls** happen before each key, which is set by
  when the player presses it (`notes/bytecode.md` section 4). 57 op lists in
  `oplists.tsv` use op 2F, most of them in the `number_*` routines at
  `$E62D-$EF32`, so random numbers feed the game logic.
* **Key-wait sites known so far:** `$93FE` (`LDA $C000` in op 08's pass; a key
  is accepted at `$9405`, `STA $03`), and `$4677` (`LDA $C000` in the TV
  question loop at `$4652`; a key goes to `$462A`, image `I17ea75be`;
  `notes/screens.md`).
* **The access map does not record I/O, ROM or stack accesses** (`docs/decompiling/reverse-engineering.md`,
  "`--access-map`"). I/O sites must be found statically from instructions with
  an `X` flag.
* **Probe-stamped keys exist** (`record` / `key`, `--record-keys`;
  `docs/probes.md`). A probe cannot change machine state. `hash(lo, hi)` is
  FNV-1a 32-bit over RAM as `ram_peek` sees it. A `printf` takes at most 32
  arguments, and a script may have at most 256 format strings.
* **`--record-keys` loses disk swaps.** Host actions 256/257 (F8/F9) from a
  key file are carried out at once by `deliver_key_event` and are never
  written to the recording, because `pending_keys_` holds only bytes. Every EOS
  key file has one swap (257, for example `71047350 257` in `eos_menu_1.keys`,
  about 1.3 M cycles before the Return that follows it). Replaying (`key`) already handles
  256/257. T2 fixes recording.
* The Apple II ROM's `KEYIN` (`$FD1B-$FD2E`: `INC $4E`, ..., `BIT $C000` at
  `$FD21`, `LDA $C000` at `$FD28`) also counts polls into `$4E/$4F`. DOS 3.3
  waits there at its prompt (reached at cycle 11.2 M on `dsk/dos33.dsk`). This is
  the second-game check for every tool in this phase.

So P5 does not need to measure "fast against slow". It needs to (1) move the
recordings to a program-defined key coordinate (polls), (2) show that the
remaining timing input (the disk) does not change the game state, and (3) show
what the poll count changes (the RNG, and anything else).

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Preparation (build, images, worktrees) | coordinator | - | 1 |
| T1 | `--disk-phase` option | haiku | T0 | 1 |
| T2 | `--record-keys` records disk swaps | sonnet | T0 | 1 |
| T3 | `checkpoint.py`, `rerun.py --keys` | haiku | T0 | 1 |
| T4 | `iosites.py` | haiku | T0 | 1 |
| T5 | The RNG: model, state, callers | sonnet | T0 | 1 |
| T6 | Wait sites, I/O timing tags, probes | sonnet | T3, T4 | 2 |
| T7 | Poll-stamped keys; identity, fast, disk phase | haiku | T1, T2, T3, T6 | 3 |
| T8 | Key delay runs and byte dumps | haiku | T7 | 4 |
| T9 | What the delays change; timing note | sonnet | T5, T8 | 5 |
| T10 | Close P5 | haiku | all | 6 |

Each task runs in its own git worktree (`$WT/tN`, branch `p5-tN`). The
coordinator cherry-picks the commits onto the working branch, resolves
conflicts (T1 and T2 both touch `a2host.c` and `run-tests.sh`, in different
places; T3 and T4 both add a line to `run-tests.sh`), and runs the whole suite
once per wave. After wave 1 it rebuilds `cmake-build-release` in the main
repository, so `$A2` has `--disk-phase` and swap recording for T6-T8.

Why these models: T1, T3, T4, T7, T8 and T10 are fixed by this plan (option
semantics, formats, commands, expected numbers): haiku. T2 changes subtle
key-recording code in `lib/a2host` whose comments carry its rules; T5, T6
and T9 read 6502 code or judge what bytes mean: sonnet. No task is open-ended
enough for opus. If T7 finds that the identity check fails for a reason that is not
a missed key site, the coordinator stops and asks the user.

## 2. Rules (given to every subagent)

The coordinator pastes this section into every prompt, with the task section.

1. Work only in your worktree. Stage only the files your task names; never
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Nothing about EOS goes into `tools/`, `tests/`, `lib/` or `include/`: no
   addresses, sites, names or disk files of the game. EOS facts live in
   `decoded/eos/kb/` (EOS-only scripts and probes in `decoded/eos/kb/analysis/`).
   Tests use `dsk/dos33.dsk`, `dsk/Bolo.dsk` or data built inside the test.
3. Python 3.10, standard library only. A new tool: `#!/usr/bin/env python3`,
   executable, `argparse`, a module docstring; reuse helpers of `tools/re/kb.py`,
   `op6502.py`, `oplist.py`, `zpuse.py`. Output is deterministic (sorted as
   stated, no time stamps, no absolute paths).
4. A new command-line option leaves the default output byte-identical when it is
   not given, is in `--help` and in `docs/decompiling/reverse-engineering.md`
   ("Instrumentation options and tools"), and has its own test.
5. A wrong claim is worse than none. Every hand-written row has `confidence`
   (`observed`: a probe, a run or an image shows it; `inferred`: read from code
   or data; `hypothesis`: a guess with a reason) and `evidence` that says how
   to see it again.
6. Read only the files your task lists, and only the sections named. Use
   `--help` of a tool instead of reading its source unless you are changing it.
   Do not read the plan files.
7. If a step does not work as described, or a number is outside what the task
   expects, stop and report; do not invent a different design. If a test fails,
   fix the code, not the test, unless the test contradicts your task; then stop
   and report.
8. Run only the test files your task names, with the build directory
   `$B=/home/ubuntu/eos/apple2tc/cmake-build-debug`, as `bash tests/<file> $B`.
   Knowledge-base tasks run `decoded/eos/kb/check-disks.sh` (three `OK` lines).
   A task that changes C code rebuilds `ninja -C $B` and
   `ninja -C /home/ubuntu/eos/apple2tc/cmake-build-release` in its worktree's own
   build directories (`cmake -G Ninja -B cmake-build-debug` there first).
9. Paths: `$WORK=/home/ubuntu/eos/p5-work` (images in `$WORK/work`, your
   scratch in `$WORK/tN`). `KB=decoded/eos/kb`.
   `$A2=/home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2run/a2run`
   (after wave 1: built with T1 and T2).
   `$IMG=d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`.
   Runs of EOS go through `tools/re/rerun.py --kb $KB --a2run $A2 $IMG <recording> -- <extra args>`.
   Independent runs may go in parallel (`xargs -P 4`).
10. Commit message: the first line the task gives; end with the attribution
    line the coordinator gives.
11. Report back: what you changed, the numbers your task asks for, the commit
    hashes, and anything that did not work as described. Keep it short.

## 3. Formats

### 3.1 `waits.tsv` (knowledge base, by hand, T6)

```
site	role	guard	image	comment	confidence	evidence
```

| Column | Meaning |
| --- | --- |
| `site` | RAM address, 4 hex digits, of an instruction |
| `role` | `poll`: an instruction that reads the keyboard while waiting; the probe counts polls and delivers or records keys here, before it runs. `ckpt`: the program has accepted a key; the probe writes a checkpoint here |
| `guard` | The instruction's bytes, hex, no spaces (`AD00C0`); the probe acts only when RAM holds them. `-` for none |
| `image` | An image id in which the site was seen |

Sorted by `site`. `checkpoint.py probe` reads `site`, `role` and `guard` only.

### 3.2 Probe output of a checkpoint probe (`checkpoint.py probe`, T3)

```
C <n> <polls> <site>
H <n> <pp> <h0> <h1> ... <h29>
D <n> <aaaa> <b0><b1>...<b15>
```

* `C`: checkpoint `n` (from 1) at `ckpt` site `site` (4 hex), with the poll
  count `polls` (decimal) at that moment.
* `H`: page hashes. 240 pages, `$00-$BF` and `$D0-$FF`, in 8 lines of 30;
  `pp` is the first page of the line (2 hex) and each `hK` is
  `hash($ppK00, $ppKFF)` as 8 hex digits.
* `D`: only with `--dump-pages`: 16 bytes from `aaaa`, as 32 hex digits; 16
  lines per dumped page. At most 15 dumped pages (the format-string limit).

All `H` and `D` lines of checkpoint `n` follow its `C` line.

### 3.3 Poll-stamped key files (`decoded/eos/<recording>.pkeys`, T7)

What `--record-keys` writes: a `#` line naming the probe that defines the
coordinate, then `<polls> <key>` lines, where the key is 0-255 or a host action
(256 = swap drive 1, 257 = swap drive 2, after T2). The probe named on the `#`
line must be the one used to replay; `checkpoint.py probe` output is
deterministic, so regenerating it from the same `waits.tsv` gives the same file.

### 3.4 `iosites.tsv` (knowledge base; `iosites.py collect` writes, T6 runs it; hand columns T6)

```
disk	track	sector	offset	ram	insn	io	kind	access	images	timing	comment	confidence	evidence
```

| Column | Meaning |
| --- | --- |
| `disk track sector offset` | The instruction's first byte as a disk coordinate, as in `oplists.tsv`; `-` four times if not loaded from disk |
| `ram` | 4 hex digits, with `:1`/`:2` for a language-card bank |
| `insn` | Mnemonic and operand, `LDA $C000`, `LDA $C08C,X` |
| `io` | The operand address, 4 hex digits |
| `kind` | From the address alone: `kbd` `$C000-$C00F`, `kbdstrb` `$C010-$C01F`, `speaker` `$C030-$C03F`, `video` `$C050-$C057`, `annunc` `$C058-$C05F`, `button` `$C061-$C063`, `paddle` `$C064-$C067`, `ptrig` `$C070-$C07F`, `lc` `$C080-$C08F`, `slotN` `$C090-$C0FF` with N the slot (`(io >> 4) & 7`), `other`. An indexed operand in `$C080-$C08F` (`$C08C,X`) is `slot-indexed`: X holds slot × 16, so it is a card access, not the language card |
| `access` | `r`, `w` or `rw`, from the opcode (loads, `BIT`, compares, `ADC`/`SBC`/`AND`/`ORA`/`EOR`: `r`; stores: `w`; `INC`/`DEC`/shifts: `rw`) |
| `images` | Number of images in which the instruction has an `X` flag |
| `timing` | Hand (T6): `critical` (its result depends on cycles), `seed` (its result depends on how many times it runs before an input), `irrelevant`, `unknown`; `-` until filled |
| `comment` | Hand: a few words |
| `confidence`, `evidence` | `observed` and `iosites:<first image>,+N` from the tool; the hand columns may raise or lower confidence with their own evidence |

Sorted as `oplists.tsv`. `collect` keeps `timing`, `comment`, `confidence` and
`evidence` of existing rows (key: the coordinate, or `ram` for `-` rows), and
rewrites the rest. Indexed operands (`$C08C,X`) give the base address in `io`;
`kind` is from the base.

### 3.5 `ckpt-exclude.tsv` (knowledge base, by hand, T6 and T9)

```
lo	hi	reason	confidence	evidence
```

Inclusive RAM ranges (4 hex) that a checkpoint comparison leaves out, sorted by
`lo`. `reason`: `stack`, `screen`, `disk-buffer`, `counter` (animation or
sound only), `rng`, or a few words.

### 3.6 `timing-runs.tsv` (knowledge base; T7 and T8 write rows)

```
recording	variant	a	b	same	differ	polls_differ	first	pages	frames
```

One row per run compared with the `observe` run of the same recording:
`variant` is `poll`, `fast`, `phase:N`, `delay:D` or `delay:D@K` (T8b: keys
K and later shifted); `a`, `b` the checkpoint
counts; `same`, `differ`, `polls_differ` counts of checkpoint pairs; `first` the
first differing `n` or `-`; `pages` the differing pages with counts
(`00:12,A9:800`) or `-`; `frames` `equal`, `differ` or `-` (frame hash files
compared with `cmp`). `checkpoint.py diff --row REC VARIANT` prints the first
nine columns. Sorted by recording (order of `recordings.tsv`), then variant as
listed here.

## 4. Tasks

### T0. Preparation — coordinator

1. `ninja -C cmake-build-debug && (cd tests && ./run-tests.sh ../cmake-build-debug)`
   prints `Success!`; `ninja -C cmake-build-release`.
2. `$WORK=/home/ubuntu/eos/p5-work`. If a P4 work directory with images exists,
   `cp -al` its `work` into `$WORK/work`; otherwise
   `decoded/eos/kb/analysis/make-images.sh $WORK` (note the time it takes).
   Check: `ls $WORK/work/*.acc | wc -l` is at least 400.
3. One worktree per wave-1 task under `$WT=/home/ubuntu/eos/p5-wt`.

### T1. `--disk-phase` option — haiku

**Reads:** `lib/a2io/disk2.c` (the mount function around `drv->position = 0`,
and `read_nibble`); `lib/a2io/disk2_tables.h` (`DISK2_NIB_TRACK_SIZE`);
`lib/a2host/a2host.c` (`--fast` parsing and `--help` text, where disks are
mounted); `tests/disk-log-test.sh` (as a model); the "Instrumentation
options and tools" section of `docs/decompiling/reverse-engineering.md`.

`--disk-phase=N` (0 to 6655) starts every drive's rotational position at nibble
`N` instead of 0, at every mount, including swaps. It shifts when each sector
passes under the head, so every disk read takes a different number of cycles.
The bytes read stay the same.

1. Add the value to the disk state in `lib/a2io` (a setter, applied where the
   position is reset at mount). Default 0: no change.
2. Parse `--disk-phase=N` in `a2host.c` (reject values outside 0-6655 with a
   message and exit 2), add it to `--help` after `--disk-log`, and document it
   in the guide's option list in two sentences.
3. `tests/disk-phase-test.sh` (wired into `run-tests.sh` after
   `disk-log-test.sh`), on `../dsk/dos33.dsk`, 900 frames (the DOS prompt is
   reached near frame 660):
   (a) `--disk-phase=0` gives the same `--hash-frames` file as no option;
   (b) `--disk-phase=3331` gives a `--disk-log` whose `cycle` column differs
   from the default in at least one row, and whose sorted set of distinct
   `track sector` pairs is the same as the default's (changed after review:
   the order and the re-reads depend on rotation; measured 493 rows by
   default, 485 with phase 3331, 160 distinct pairs in both);
   (c) frame 899's hash is the same in both runs (the DOS prompt is drawn);
   if it is not, raise the frame count to 1,200 and say so in the report;
   (d) `--disk-phase=6656` exits with status 2.
4. Run `bash tests/disk-phase-test.sh $B` and `bash tests/disk-log-test.sh $B`.

Report: the cycle of the last disk-log row with and without `--disk-phase=3331`.

**Commit:** the four files; `a2host: --disk-phase (P5 T1)`.

### T2. `--record-keys` records disk swaps — sonnet

**Reads:** `lib/a2host/a2host.c`: `a2host_toggle_disk_image`,
`key_arrives`, `deliver_key_event`, `press_key_live`, `drain_key_presses`,
`probe_deliver_keys`, `probe_record_keys`, `load_key_file` and the
declarations of `pending_keys_`; `docs/probes.md` sections "`key` and
`record`" and the `--record-keys` row of the options table;
`tests/disk-log-test.sh` (as a model).

Today a host action (256/257) from `--key-file` or F8/F9 swaps the disk at
once, even while recording, and is never written to the `--record-keys` file.
A replay of that file therefore never swaps. Replay (`probe_deliver_keys`)
already delivers 256/257 through `deliver_key_event`.

1. While recording (`record_keys_file_` set), hold a host action in the pending
   list like a key, in order with the keys, and at the next `record` carry it
   out (swap) and write `<stamp> <256|257>`. Widen `pending_keys_` as needed.
   A live key must not replace a pending host action (`press_key_live`'s "latest
   wins" applies to keys only). Without `--record-keys` nothing changes.
2. Update the comments you touch and the two `docs/probes.md` places: host
   actions are recorded and replayed at the probe's coordinate.
3. `tests/record-actions-test.sh`, wired into `run-tests.sh` after the other
   record tests. Drive 1 `../dsk/dos33.dsk`; drive 2 `../dsk/dos33.dsk` with
   `--disk2-alt=../dsk/Bolo.dsk`; 2,000 frames. A probe written in the test:
   `counter polls`, a probe at `$FD21` (the ROM `KEYIN` poll, no guard) doing
   `inc polls` and `record polls` (record script) or `key polls` (play script).
   A cycle-stamped key file: `12000000 257`, then the characters of
   `CATALOG,D2` and Return, at `13000000 + 300000*i`.
   (a) Record: `--key-file=` that file, `--probe=rec`, `--record-keys=out`. The
   output has 12 lines after `#`: the swap (` 257`) and the 11 keys.
   (b) Play: `--key-file=out --probe=play --hash-frames=p.hash --disk-log=p.log`.
   `p.log` has a drive-2 row with image `Bolo.dsk`.
   (c) The cycle-stamped run with no probe (`--hash-frames=c.hash`) and the play
   run have identical frame hash files. If they differ only before the swap
   or only after it, report the first differing frame and stop.
4. Run `bash tests/record-actions-test.sh $B`. Also run the existing
   `--record-keys` checks: copy the lines of `run-tests.sh` that mention
   `record-keys` into a scratch script, run it from `tests/`, and report the
   result. Do not run the whole suite.

**Commit:** `lib/a2host/a2host.c`, `docs/probes.md`,
`tests/record-actions-test.sh`, `tests/run-tests.sh`;
`a2host: --record-keys records disk swaps (P5 T2)`.

### T2b. `--record-keys` keeps the latch rule — sonnet (added after review)

Added after T7 stopped: converting a cycle-stamped key file with
`--record-keys` held every key until the next `record` and released them all
as type-ahead, while the plain run presses them into the one-key latch, where
an unread key is overwritten. On `eos_menu_1` (801 keys, 635 accepted) the
recording fed the game the lost repeats and filled the 32-key queue (`FATAL:
key queue full at record`) on 7 of 8 recordings; `eos` recorded 24 keys for
23 checkpoints. Runs after T7: wave 3 becomes T2b, then T7.

**Reads:** `lib/a2host/a2host.c`: `key_arrives`, `pending_add`,
`press_key_live`, `press_key`, `deliver_key_event`, `probe_record_keys`,
`a2host_toggle_disk_image` and the comments of `pending_keys_`;
`docs/probes.md` sections "`key` and `record`" and the `--record-keys` row;
`tests/record-actions-test.sh` (as a model).

1. While recording, a pressed key (`pressed` true: a cycle-stamped key file
   or a live key) that arrives while the last pending entry is a pressed key
   not yet released replaces it (latest wins, as the latch does). It does not
   replace a pending host action (it is added after it). At `record`, a
   pressed key is released as a press into the latch (`a2_io_press_key`
   semantics), not as type-ahead. Typed text (`pressed` false) keeps its
   current behaviour (staged, all kept). Host actions keep their order.
   Without `--record-keys` nothing changes.
2. Update the comments you touch and the two `docs/probes.md` places.
3. `tests/record-latch-test.sh`, wired into `run-tests.sh` after
   `record-actions-test.sh`. Drive 1 `../dsk/dos33.dsk`, 1,500 frames, the
   probe of `record-actions-test.sh` (`$FD21`, `inc polls`, `record` or
   `key`). Key file: `CATALOG` and Return at `12000000 + 300000*i`, with a
   second key 100 cycles after each of `C`, `A` and `L` (a burst inside one
   frame: `X` after `C`, `Y` after `A`, `Z` after `L`).
   (a) Record: no error; the output has as many key lines as there are keys
   the plain run takes (8: the latest of each burst wins).
   (b) The plain cycle-stamped run, the record run and the play run have
   identical `--hash-frames` files.
4. Run `bash tests/record-latch-test.sh $B`, `bash tests/record-actions-test.sh
   $B` and the existing `--record-keys` checks of `run-tests.sh` (copied into a
   scratch script, run from `tests/`). If an existing check relies on a burst
   of pressed keys being kept, stop and report it.

**Commit:** `lib/a2host/a2host.c`, `docs/probes.md`,
`tests/record-latch-test.sh`, `tests/run-tests.sh`;
`a2host: --record-keys keeps the latch rule (P5 T2b)`.

### T3. `checkpoint.py` and `rerun.py --keys` — haiku

**Reads:** `docs/probes.md` sections "Statements", "Expressions" (atoms) and
the `printf` paragraph (conversions); `tools/re/rerun.py`; this task's formats,
which the coordinator pastes: section 3.1, 3.2, 3.5 and 3.6.

1. `tools/re/rerun.py --keys PATH`: use `PATH` instead of the row's key file
   (resolved against the current directory). Without it, no change.
2. `tools/re/checkpoint.py probe --waits FILE --mode observe|record|play
   [--dump-pages PP,PP,...]` writes a probe script to stdout:
   * `counter polls`, `counter n`;
   * for each `poll` row: `probe poll_SITE(g0 = peek8($SITE), ...)` with one
     parameter per guard byte; body: if all guard bytes match (no `if` when the
     guard is `-`): `inc polls`, then `key polls` (play) or `record polls`
     (record), nothing more (observe); `install poll_SITE at $SITE`;
   * one probe `ckpt`, installed at every `ckpt` site, guarded by an
     expression on `pc` (`(pc == $AAAA && peek8($AAAA) == $85 && ...) || ...`),
     that does `inc n` and prints the `C` line (site = `pc`), the 8 `H` lines
     and the `D` lines of 3.2. One probe, so the format strings are not
     repeated per site (limit 256: 1 + 8 + 16 per dumped page);
   * a header comment naming the waits file's basename and the mode.
   It fails (exit 2) on a `site` that is not 4 hex digits, a guard of odd
   length or longer than 3 bytes, more than 15 dump pages, or no `ckpt` row.
3. `checkpoint.py diff A B [--exclude FILE] [--row REC VARIANT]`: pairs
   checkpoints by `n`; a pair is `same` if every compared page hash is equal.
   A page wholly inside an excluded range is not compared; a page partly
   inside one is compared byte by byte from `D` lines if both files have them,
   and otherwise compared by hash. It prints `checkpoints A=<a> B=<b>`, `same
   <k>`, `differ <l>`, `polls_differ <m>`, `first <n> pages=<pp,...>` (or `first
   -`), then `page <pp> <count>` per differing page, then `byte <aaaa>
   <count>` per differing byte found in `D` lines, both sorted. With `--row`
   it prints only the 9-column row of 3.6. Exit status 0 if `a == b` and
   `differ == 0`, else 1.
4. `checkpoint.py shift KEYS --by D`: copies `#` lines, adds `D` (may be
   negative; a result below 0 is an error) to every stamp.
5. `checkpoint.py summary A`: `checkpoints N`, `polls <first> <last>`,
   `sites <site>:<count> ...`.
6. `tests/re-timing-test.sh` (wired into `run-tests.sh` after
   `re-oplist-test.sh`):
   (a) synthetic: two output files built in the test with 3 checkpoints and
   one changed hash in page `$41` of checkpoint 2: `diff` prints `differ 1`,
   `first 2 pages=41`, exit 1; with an exclude of `$4100-$41FF`, `differ 0`,
   exit 0; with `D` lines and an exclude of `$4110-$4110` where only that byte
   differs, `differ 0`;
   (b) `probe` output for a waits file with one `poll` and one `ckpt` row
   compiles: `a2run --probe=<it> --probe-dump` exits 0, in all three modes;
   (c) end to end on `../dsk/dos33.dsk`, drive 1 only, 1,500 frames, waits
   `FD21 poll -` and `FD28 ckpt -`, key file `CATALOG` and Return at
   `12000000 + 300000*i`: observe (cycle keys), record, play (the recorded
   file). `diff observe play` gives `differ 0` and `checkpoints A=8 B=8`;
   the `--hash-frames` files of the plain cycle run and of play are
   identical; `shift --by 5` and play again: `diff` gives pages `00` only;
   with `--dump-pages 00` on both, the differing bytes are `004E` and `004F`
   only. If other pages or bytes differ, stop and report them.
7. Run `bash tests/re-timing-test.sh $B` and `bash tests/re-pipeline-test.sh $B`
   (it uses `rerun.py`).

**Commit:** `tools/re/checkpoint.py`, `tools/re/rerun.py`,
`tests/re-timing-test.sh`, `tests/run-tests.sh`;
`tools/re: checkpoint.py, rerun.py --keys (P5 T3)`.

### T4. `iosites.py` — haiku

**Reads:** `--help` of `tools/re/zpuse.py` and its source (the model: same
inputs); `tools/re/oplist.py`, the function `collect` uses to map RAM to a disk
coordinate; `op6502.py` (`decode`); the `.acc` part of
`docs/decompiling/reverse-engineering.md` ("`--access-map` and the `.acc`
file"); format 3.4 (pasted).

1. `tools/re/iosites.py scan --work DIR [--images FILE]`: for every image with a
   `.acc`, every byte with an `X` flag whose instruction has an absolute or
   absolute-indexed operand in `$C000-$C0FF`: print `image ram insn io kind
   access`, tab-separated, sorted by image then `ram`. Main RAM and both
   language-card banks, as `zpuse.py` reads them.
2. `iosites.py collect --work DIR --kb KB ID=IMAGE...`: merge the scan over all
   images into `KB/iosites.tsv` (format 3.4), keeping the hand columns.
   Idempotent: a second run changes nothing.
3. `tests/re-iosites-test.sh` (wired into `run-tests.sh` after
   `re-timing-test.sh`): (a) a synthetic image built in the test (RAM with
   `LDA $C000`, `STA $C030`, `LDA $C08C,X`, `INC $C010`, and an `LDA $C000` whose
   byte has no `X` flag): `scan` prints exactly the four flagged rows with the
   right `kind` and `access`; (b) on `../dsk/dos33.dsk`: run `a2run
   --disk1=../dsk/dos33.dsk --frames=700 --snapshot-frames=<file with 699>
   --snapshot-dir=D --access-map`, then `scan --work D`: there is at least
   one row with `LDA $C08C,X` or another `$C08x,X` read (DOS's RWTS),
   with `slot-indexed` as `kind`).
4. Run `bash tests/re-iosites-test.sh $B`.

**Commit:** `tools/re/iosites.py`, `tests/re-iosites-test.sh`,
`tests/run-tests.sh`; `tools/re: iosites.py (P5 T4)`.

### T5. The RNG: model, state, callers — sonnet

**Reads:** `decoded/eos/kb/ops.tsv` row `2F`; `notes/bytecode.md` sections 3
and 4 ("Reading the input"); `oplists.tsv` rows whose `ops` contain `2F`
(columns `ram`, `ops`, `routine`, `name`); `vars.tsv`; images in `$WORK/work`
(as bytes); `docs/probes.md` "Statements" and "Expressions".

The generator is at `$A9C5` (op 2F's routine; length 5: `2F c32`). It starts
`INC $A9BD`, copies `$A9BA-$A9BC` to `$A9BE-$A9C0`, then mixes with `ROL`,
`EOR`, `SBC` and `ADC` into `$A9B9-$A9BC`. The result in A is
`rnd mod 10000 * c / 10000` (`ops.tsv` comment).

1. Read `$A9B9-$AA40` in an image that has it (`--snapshot-at=A9C5` with
   `rerun.py ... eos_menu_1` is a quick way). Write the generator and the
   scaling exactly, as Python (`decoded/eos/kb/analysis/rng.py`: a function
   that takes the 5 state bytes and `c` and returns the new state and the
   result).
2. Write `analysis/rng.probe`: at `$A9C5`, guarded by its bytes, print the 5
   state bytes and the 4 bytes of `c` (find where op 2F's argument is read)
   and, at the routine's return, the result. Run it on `eos_menu_1` (first
   2,000 calls are enough: `stop` after that), and a second run that logs only
   the first 200 calls whose op list is not at `$93F8` (`$E0/$E1`). `rng.py`
   must reproduce every logged call. If it does not, stop and report the first mismatch.
3. Find the initial state: the bytes of `$A9B9-$A9BD` at the first call, and
   their disk coordinate (`provenance.py`). Find every other writer: static
   scan of the images for stores, `INC`, `DEC` and shifts with operand
   `$A9B9-$A9C0` in `X`-flagged instructions. Say whether anything other than
   the generator writes the state (a reseed), and whether the state is part of
   any saved data (`notes/storage.md` is not in your reads: answer from the
   writers you find).
4. Count the calls per caller in the same run, by the op list that ran 2F
   (`$E0/$E1` at the call; `oplists.tsv` `ram`). Expected: almost all from
   `$93F8`. List the others with their routine names.
5. Write `notes/rng.md`: the generator, the state bytes, the initial value
   and its coordinate, the writers, the callers with counts, and what this
   means for the C++ (the RNG is an input of the rule functions; its state at
   each checkpoint is recorded). Add `vars.tsv` rows for `$A9B9` (5 bytes,
   `rng_state`) and any scratch bytes, with confidence and evidence.
6. `check-disks.sh`.

**Commit:** `notes/rng.md`, `analysis/rng.py`, `analysis/rng.probe`,
`vars.tsv`; `eos: the RNG (P5 T5)`.

### T6. Wait sites, I/O timing tags, probes — sonnet

**Reads:** `notes/bytecode.md` section 4; `notes/screens.md` (the TV question
rows); `--help` of `iosites.py`, `checkpoint.py`, `rerun.py`; formats 3.1,
3.4 and 3.5 (pasted); `iosites.tsv` once written; images in `$WORK/work`.

1. `iosites.py collect --work $WORK/work --kb $KB $IMG`. Report the row count
   and the counts per `kind`.
2. Fill `timing` and `comment` for every row. Rules: disk latch reads in the
   RWTS (`slot-indexed` or `slot6` reads of the data latch) `critical`; speaker
   `critical` (sound only, not state); keyboard reads in a wait loop `seed`;
   paddle and button reads `seed` (read once per poll pass); soft-switch
   accesses whose value is not used (`video`, `lc`, `kbdstrb`, stores)
   `irrelevant`. Any site that does not fit: `unknown`, with a comment.
3. Write `waits.tsv`: every `kbd` read that is a wait loop, as `poll`, and the
   instruction where a key has been accepted, as `ckpt`. Start from `$93FE`
   / `$9405` and `$4677` / `$462A` (check both against the images) and add
   any other wait loop that `iosites.tsv` shows. A `kbd` read that is not in a
   loop (a single check for a key during other work) goes in `comment` of its
   `iosites.tsv` row and not in `waits.tsv`. Say for each such read whether a
   key held there could be consumed outside a `poll` site.
4. Write `ckpt-exclude.tsv` with what is certain now: the stack
   `$0100-$01FF`; the hi-res page the game shows (`$2000-$3FFF` if
   `iosites.tsv` has no `$C055` access, otherwise both pages). Nothing else
   yet.
5. Generate `analysis/ckpt-observe.probe`, `ckpt-record.probe`,
   `ckpt-play.probe` with `checkpoint.py probe --waits $KB/waits.tsv`.
6. Smoke test: `rerun.py ... eos_menu_1 -- --probe=$KB/analysis/ckpt-observe.probe
   --probe-out=$WORK/t6/obs.txt`; `checkpoint.py summary`. Expected:
   checkpoints close to the number of key lines in `eos_menu_1.keys`, less the
   host action (803). Report both numbers. If the difference is more than a
   few, find the keys that make no checkpoint (consumed at another site) and
   fix `waits.tsv`, or stop and report.
7. `check-disks.sh`.

**Commit:** `iosites.tsv`, `waits.tsv`, `ckpt-exclude.tsv`, the three probes;
`eos: wait sites and I/O timing tags (P5 T6)`.

### T7. Poll-stamped keys; identity, fast, disk phase — haiku

**Reads:** `recordings.tsv`; `--help` of `rerun.py`, `checkpoint.py`; formats
3.3 and 3.6 (pasted).

Recordings: the 8 rows of `recordings.tsv` with a key file (all but
`eos_no_color_bw_select`). Probes: `P=$KB/analysis/ckpt-<mode>.probe`. Each run
writes `--probe-out` and `--hash-frames` into `$WORK/t7/<rec>.<variant>.*`.

1. For each recording:
   * `observe`: `rerun.py ... REC -- --probe=$P(observe) --probe-out=... --hash-frames=...`;
   * `plain`: the same without a probe, `--hash-frames` only;
   * `record`: `-- --probe=$P(record) --record-keys=decoded/eos/REC.pkeys --probe-out=...`;
   * `poll`: `rerun.py --keys decoded/eos/REC.pkeys ... REC -- --probe=$P(play) --probe-out=... --hash-frames=...`;
   * `fast`: as `poll`, plus `--fast`;
   * `phase:1`, `phase:1000`, `phase:3331`: as `poll`, plus `--disk-phase=N`.
2. Checks per recording, stop at the first failure and report it:
   (a) the `.pkeys` file has as many key lines (0-255) as the `observe` run
   has checkpoints (`summary`), and as many host actions (256/257) as the key
   file; report per recording the key-file lines, the `.pkeys` key lines and
   the difference (keys overwritten before a poll read them) (changed after
   review: T6 measured 635 checkpoints for 801 keys in `eos_menu_1`, the rest
   repeats of the previous key, most less than a frame apart);
   (b) `plain` and `observe` frame hash files are identical (a probe does not
   change the run);
   (c) `plain` and `poll` frame hash files are identical, and `diff observe
   poll` exits 0. If (c) fails, report the first differing frame and checkpoint
   and the `summary` of both, and stop: the coordinator asks the user.
3. Rows of `timing-runs.tsv` for `poll`, `fast` and the three phases: `diff
   --row REC VARIANT observe.txt VARIANT.txt`, plus the `frames` column
   (`cmp` against `plain`). No exclusions.
4. Expected: `fast` and every `phase` have `differ 0`. Do not stop on a
   difference here; report the rows.
5. Add one note to each recording's `notes` cell in `recordings.tsv`:
   `poll-stamped keys: ../REC.pkeys (P5 T7)`.
6. `check-disks.sh`.

**Commit:** the 8 `.pkeys` files, `timing-runs.tsv`, `recordings.tsv`;
`eos: poll-stamped keys, identity, fast and disk phase (P5 T7)`.

### T8. Key delay runs and byte dumps — haiku

**Reads:** `--help` of `checkpoint.py`, `rerun.py`; `timing-runs.tsv`; format
3.6 (pasted).

1. For each of the 8 recordings and `D` in 1 and 37: `checkpoint.py shift
   decoded/eos/REC.pkeys --by D > $WORK/t8/REC.dD.pkeys`; run as `poll` with
   that key file; add a `delay:D` row (compared with `observe`).
2. Pages: the union of `pages` over all `delay` rows. If more than 15, keep the
   15 with the highest counts and list the others in the report.
3. For `eos_menu_1` and the recording with the most differing checkpoints at
   `delay:37`: generate `ckpt-play` with `--dump-pages` of step 2 into
   `$WORK/t8/dump.probe`, run `poll` and `delay:37` with it, and save `diff`
   (full output, not `--row`) of the two as `$WORK/t8/REC.bytes.txt`.
4. Report: the `delay` rows, the page list, and for each `bytes.txt` the
   `byte` lines (all of them if fewer than 200, else the first 200 and the
   count).
5. `check-disks.sh`.

**Commit:** `timing-runs.tsv`; `eos: key delay runs (P5 T8)`. (The dump
outputs stay in `$WORK`; T9 reads them there.)

### T8b. Delays at the RNG's poll — haiku (added after review)

Added after T8: `shift --by D` moves every stamp, so only the first key
arrives later, and in every recording that key is taken at `$4677` (the TV
question loop), which does not step the RNG. T8 measured page `$A9` equal at
every checkpoint, and `delay:1` converging after checkpoint 6 in
`eos_menu_1`. T8b delays the keys from the first one accepted at op 08's
poll, where the RNG is stepped on every pass.

**Reads:** `--help` of `checkpoint.py`, `rerun.py`; `tools/re/checkpoint.py`
(the `shift` command); `tests/re-timing-test.sh`; the `checkpoint.py` bullet
of `docs/decompiling/reverse-engineering.md`; `timing-runs.tsv`; format 3.6.

1. `checkpoint.py shift KEYS --by D --from K`: shifts only the stamps of the
   `K`-th and later non-`#` lines (from 1; host actions count as lines);
   earlier lines are copied. Without `--from`, no change. Add a case to
   `tests/re-timing-test.sh` (synthetic, three lines, `--from 2`: line 1
   unchanged, lines 2-3 shifted) and a sentence to the guide's bullet.
2. For each of the 8 recordings: `K` = the `.pkeys` line of the key accepted
   at the first `observe` checkpoint whose site is `9405` (checkpoint `n` is
   the `n`-th key line, 0-255; count the host action line too when giving
   `K`). For `D` in 1 and 37: shift with `--from K`, run as `poll`, add a
   `delay:D@K` row after the recording's `delay:37` row.
3. Check: in each `delay:1@K` run, page `A9` differs at every checkpoint
   from the one of key `K` on, up to the first one where it no longer does;
   report that range per recording. If page `A9` never differs, stop and
   report.
4. Pages: the union of `pages` over the `delay:D@K` rows, `A9` always kept;
   at most 15 by count as in T8. Dump as T8 step 3 for `eos_menu_1` and the
   recording with the most differing checkpoints at `delay:37@K` (another one
   if that is `eos_menu_1`), comparing `poll` with `delay:37@K`, into
   `$WORK/t8b/REC.bytes.txt`.
5. Report: the rows, the `A9` ranges, the page list, the `byte` lines (all if
   fewer than 200, else the first 200 and the count).
6. `bash tests/re-timing-test.sh $B`; `check-disks.sh`.

**Commit:** `tools/re/checkpoint.py`, `tests/re-timing-test.sh`, the guide,
`timing-runs.tsv`; `eos: key delays at the RNG's poll (P5 T8b)`.

### T9. What the delays change; timing note — sonnet

**Reads:** `timing-runs.tsv`; `$WORK/t8/*.bytes.txt` and
`$WORK/t8b/*.bytes.txt` (added after review); `notes/rng.md`;
`vars.tsv`; `ckpt-exclude.tsv`; `iosites.tsv` (`timing` and `comment` only);
`notes/bytecode.md` section 4; images in `$WORK/work` as needed to read the code
that writes a byte.

1. For every byte in the `bytes.txt` files, decide what it is: `rng` (the RNG
   state, T5), `counter` (advanced per poll pass for animation, blink or
   sound, and read only for that), or `state` (game state that took a
   different value because a random number differed). Find the writer of each
   non-RNG byte (static scan of the images for stores to it), and read enough
   code to decide. A byte you cannot place: `unknown` with what you saw.
2. Add rows to `ckpt-exclude.tsv` for `rng` and `counter` ranges only (not
   `state`), and `vars.tsv` rows for every placed byte that is not there yet.
3. If T7 step 4 found differences under `fast` or a `phase`, do the same for
   those pages from the T7 rows (dump them as T8 step 3 did, into `$WORK/t9`).
   Expected: none.
4. Re-run `checkpoint.py diff --exclude $KB/ckpt-exclude.tsv` for the
   `delay` pairs of T8 step 3 and T8b step 4 and report what remains: it should be `state`
   only.
4b. (Added after review.) T8b found that with `delay:1@2` page `A9` becomes
   equal again partway through some recordings (`eos_menu_1` after checkpoint
   6, which ends a gap of about 337,000 polls). Find what sets `$A9B9-$A9BD`
   there (a disk load of its sector, a store, a restart) and correct
   `notes/rng.md` (initial state, writers, reseed) to match.
5. Write `notes/timing.md`: the argument of section 0 (the only time sources),
   the measured results (a table from `timing-runs.tsv`), the I/O sites by
   `timing` tag with counts, the RNG's dependence on poll counts, what the
   delays change, and what follows for P6 (explore with poll-stamped keys; a
   key's poll index is an input, like the key) and P9 (the RNG state at each
   checkpoint is part of the oracle's input). End with a section "General
   lessons" of 3 to 6 bullets in general form (no EOS addresses), ready to copy
   into the guide.
6. `check-disks.sh`.

**Commit:** `notes/timing.md`, `notes/rng.md` (added after review),
`ckpt-exclude.tsv`, `vars.tsv`; `eos: what timing changes (P5 T9)`.

### T10. Close P5 — haiku

**Reads:** this plan's sections 5 and 7 (the coordinator pastes them);
`notes/timing.md` section "General lessons"; `timing-runs.tsv`;
`docs/decompiling/reverse-engineering.md` (headings only, then the section
you add to); the parent plan's P5 section and section 6.

1. Copy the general lessons into the guide as a new section "Timing" after
   "Static tracing pitfalls", with a pointer to `notes/timing.md` as the EOS
   example.
2. In the parent plan: under P5, `Done (<date>): see
   2026-12-16-eos-p5-timing-plan.md` and a five-line summary; replace the
   exit sentence "From this point, exploration runs in fast mode." with
   "From this point, recordings and exploration use poll-stamped keys
   (`.pkeys`); `--fast` is not needed (headless runs are about 470 times real
   time)." In P6.2, replace "in fast mode" with "with poll-stamped keys".
   Make these edits only if the coordinator says the user approved them.
3. Check each exit criterion of section 5 and write section 7 (Results):
   commits, numbers, criteria met or not, what differed from the plan.
4. `grep -rniE 'eos|d1_boot|archive|mission|93FE|A9B9' tools/re tests/re-timing-test.sh tests/re-iosites-test.sh tests/disk-phase-test.sh tests/record-actions-test.sh`
   finds nothing new in P5.
5. `bash tests/re-timing-test.sh $B`, `bash tests/re-iosites-test.sh $B`,
   `check-disks.sh`. The coordinator runs the whole suite.

**Commit:** the guide, the parent plan, this plan;
`docs: close P5 (P5 T10)`.

## 5. Exit criteria

* `run-tests.sh` prints `Success!`; the four new test files pass.
* `check-disks.sh` prints three `OK` lines.
* Every recording with keys has a `.pkeys` file whose replay gives the same
  frame hashes as the cycle-stamped run (T7 check c).
* `fast` and the three `phase` variants give `differ 0` for every recording, or
  each difference is explained in `notes/timing.md`.
* Every byte that a key delay changes is classified `rng`, `counter` or `state`
  (or `unknown` with a reason), and the comparison with `ckpt-exclude.tsv`
  leaves only `state`.
* `rng.py` reproduces 2,000 logged calls of op 2F, and 200 from callers other
  than the key poll; the initial state and every writer are known.
* Every `iosites.tsv` row has a `timing` tag.
* `iosites.py`, `checkpoint.py`, `--disk-phase` and the swap recording are
  tested on `dsk/dos33.dsk`, and the grep of T10 step 4 finds nothing new.

This replaces the parent plan's P5 exit ("fast mode reproduces the
cycle-accurate checkpoint sequence"): section 0 shows that `--fast` only
moves cycle-stamped keys, so that test would measure the key coordinate and
not the game. **The user should approve this change** before T10 edits the
parent plan.

## 6. Not in P5

* **Skipping delay loops.** It would change only the cycle count. With
  poll-stamped keys, no state depends on the cycle count except through the
  disk latch, which `--disk-phase` already shifts. It would also need an
  option that changes machine state (probes cannot), and P6.1 is the place
  for that.
* **Instant disk reads.** Not needed for speed (section 0), and
  `--disk-phase` tests the same question (does disk timing change the state?)
  without changing how the controller behaves.
* **Using `--fast` for exploration.** Headless speed is already high, and
  with poll-stamped keys `--fast` changes nothing but the frame count.
* **Both language-card banks in the checkpoint.** `hash` sees the bank the CPU
  sees. Both runs of a pair are at the same program point, so they see the same
  bank. A difference in the hidden bank would show at a later checkpoint.
* **ROM I/O sites.** The access map does not flag ROM, so `iosites.py` cannot
  see them. T7's identity check would catch a key consumed in ROM (it would
  have no `poll` site, and the replay would diverge).
* **Generated C with poll-stamped keys.** Snake Byte already shows that
  probe-stamped keys work across engines (`docs/probes.md`). For EOS this is
  needed when P9 uses the generated build as the oracle, not before.

## 7. Results

Checked on 2026-12-16 by T10 (branch `p5-t10` merged with the P5 commits).
Measured values are in `decoded/eos/kb/timing-runs.tsv`, `iosites.tsv`,
`ckpt-exclude.tsv` and `notes/timing.md`, `notes/rng.md`.

### Commits (P5, in order)

b94d998 T4 iosites.py; 611460f plan: T1 check (b) compares the set of sectors
read; 5424e09 T3 checkpoint.py, rerun.py --keys; 786c131 T2 --record-keys
records disk swaps; 588ba5c T5 the RNG; 1a4100b T4 follow-up (guide bullet);
d7d2e64 T1 --disk-phase; 33c9bee T6 wait sites and I/O timing tags; a18e040
T6 follow-up (rng.md: the menu_loading calls are per-cell tests); bce0f29
plan: T7 check (a) counts keys against checkpoints; 66611f6 plan: T2b added;
e74204c T2b --record-keys keeps the latch rule; b46ab2a T7 poll-stamped keys;
338ccc4 T8 key delay runs; ecceb2a plan: T8b added; c81f147 T8b key delays at
the RNG's poll; b0e2372 plan: T9 step 4b added; f645d6d T9 what timing
changes. T10 adds the guide's "Timing" section, the parent plan's P5 entry
and this section.

### Exit criteria

1. **Met.** `Success!` at the end of the suite after every wave (`wave5-suite.log`).
   Five new test files, not four (T2b added `record-latch-test.sh`):
   `disk-phase-test.sh`, `record-actions-test.sh`, `record-latch-test.sh`,
   `re-timing-test.sh`, `re-iosites-test.sh`. T10 ran the last two: both `ok`.
2. **Met.** `check-disks.sh`: three `OK` lines (d1, d2, d3).
3. **Met** (T7 check c, not re-run in T10). The eight keyed recordings (`eos`,
   `eos_menu_0` to `eos_menu_6`) each have a `.pkeys`; the replay frame hashes
   equal the plain run for all eight. `eos_no_color_bw_select` has no keys.
4. **Met.** `fast`, `phase:1`, `phase:1000`, `phase:3331`: `differ 0` and
   `polls_differ 0` for all eight recordings (`timing-runs.tsv`). Their frame
   hash files differ from the plain run because frame boundaries move; the
   checkpoint state does not.
5. **Partly met.** Classified, with `unknown` where no class was found: the
   differing bytes of `delay:1`, `delay:37`, `delay:1@2` and `delay:37@2` are in
   `notes/timing.md`, section 4. Unplaced (`unknown`): hash-only pages
   (`eos_menu_1`: `$55 $5A $F3`; `eos_menu_6`: `$05 $42-$52 $5B $5C $72 $A1
   $F0 $F3`) and `$57E3 $585F $58E3 $5923`. With `ckpt-exclude.tsv`:
   `delay:37@2` leaves state bytes only (T9). `delay:37` (first key) leaves
   pages `$00 $43 $47 $4F` at its first 6-11 checkpoints; re-checked in T10 on
   `eos_menu_1` (6 differing checkpoints) and `eos_menu_6` (11). Those pages hold
   other data later, so they cannot be excluded. The `delay:37` rows of
   `timing-runs.tsv` count `$A7DE-$A7DF` (excluded since T9): an upper bound.
6. **Met.** `rng.py --check` reproduces 2,020 logged op 2F calls (the first
   2,000 and the first 200 not made from the key poll `$93F8`), from the
   initial state `19 82 37 64 19`. Writers: three, all before the first key poll
   (two through pointers, which T5's static scan missed; T9).
7. **Met.** `iosites.tsv`: 104 rows, all tagged: `critical` 52, `seed` 11,
   `irrelevant` 34, `unknown` 7 (the stepper-phase switches; the delay between
   phases is not examined).
8. **Met with one variant.** `iosites.py` (46 slot-indexed reads on
   `dos33.dsk`), `checkpoint.py` (`re-timing-test.sh`), `--disk-phase`
   (`disk-phase-test.sh`) and the `--record-keys` latch rule
   (`record-latch-test.sh`) run on `dos33.dsk`. The swap recording test (`record-actions-test.sh`) uses
   `Bolo.dsk`, which rule 2 allows. The step 4 grep finds no line added in P5:
   the matches are in older lines (plan names in the headers of `tools/re`
   files from P2), and `git diff a64a4bc` shows no added match.

### What differed from the plan

* T1: at `--disk-phase=3331` DOS 3.3 reads the same 160 track/sector pairs in
  another order with other re-reads (493 vs 485 disk-log rows). Check (b)
  compares the set of sectors read (user decision).
* T2b: `--record-keys` overflowed its key queue on 7 of 8 recordings in T7 (it
  released pending keys as type-ahead). T2b added a latch rule (user
  decision); an older `run-tests.sh` check that sent three keys in one cycle
  changed to send them on separate frames.
* T5: op 2F is called mostly from the loading-screen routine (`$EB03` 249,055
  and `$EB17` 147,153 calls, 62%), not from the key poll `$93F8` (239,605, 38%),
  over 500,000 frames of `eos_menu_1`. T6 showed the first two are per-cell
  probability tests, not a key wait.
* T6: a third wait site, `$EC8F` (poll) and `$ECA5` (checkpoint). The smoke
  test gave 635 checkpoints for 801 keys: the rest are repeats overwritten in
  the latch before a poll read them.
* T8: `shift --by D` delays only the first key, which does not step the RNG
  (page `$A9` never differed). Added T8b, `shift --from K` (K = 2): from
  checkpoint 2 on, every checkpoint differs at D = 1 and 37 (user decision).
* T9: nothing reseeds the RNG; its state is a function of the call count. The
  counts meet again under `delay:1@2` in some recordings, because a routine
  near `$EDE7` draws a variable number of times.
* `ckpt-exclude.tsv` excludes `$00FC-$00FF` as `rng`, but T9 describes these
  bytes as the high word of the multiply and divide. If other arithmetic uses
  them, the exclusion hides state. Not resolved; check before P9 relies on the
  file.
* T9's commit was made by the coordinator after a permission check blocked the
  agent's git command (user decision); it includes `analysis/store_writers.py`,
  which the task did not list.
* Several commits carry a Haiku co-author line where the prompts asked for Opus.
