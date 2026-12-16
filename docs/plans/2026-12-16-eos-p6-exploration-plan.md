# P6: save, restore and directed exploration (detailed steps)

Status (2026-12-16): done.

This expands phase P6 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) and follows
[P5](2026-12-16-eos-p5-timing-plan.md).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent the rules of section 2, its own task section
and the files its task lists under *Reads*, and nothing else.

## 0. What the previous phases found that shapes P6

Measured while writing this plan (2026-12-16) unless a note is named.

* **Nothing can save or restore a machine today.** `--snapshot-at` and
  `--snapshot-frames` write RAM, the language card and the registers, but no
  disk, keyboard, probe or engine state, and nothing reads them back. The state
  is spread over: the engine (`lib/engine6502/engine6502.cpp`: `s_emu`, the
  registers, the 32-bit cycle count, `s_cycleDebt`), `a2_iostate_t`
  (`include/apple2tc/a2io.h`: keyboard latch and type-ahead, video switches, the
  64-bit clock, game port, Disk II controller and drives, language card), and
  the host (`lib/a2host/a2host.c`: frame number, key queues, mounted image paths
  and swaps). The drives hold pointers to nibble data built from the `.dsk` at
  mount; disk writes change only that memory (nothing writes a `.dsk` back), so
  a state must carry the nibble data.
* **A probe's `stop` ends the run at the end of the frame**, not at the
  instruction (`a2host_run_headless`: the flag is checked after
  `a2host_record_frame`). So every save in this plan is at a frame boundary.
  That is what makes a restored run frame-exact: the next frame starts at the
  same cycle as in the run that saved.
* **Generated engines implement the engine interface too**
  (`include/apple2tc/system-inc.h`, `system2-impl.inc`). A new engine function
  needs a stub there, or the decoded games stop linking.
* **Probe counters are a fixed table with names** (`counter_t`,
  `PROBE_MAX_COUNTERS` 64, `lib/a2host/probe_internal.h`). Poll-stamped keys
  (`.pkeys`, P5) are stamped with the counter `polls` of the probe made by
  `checkpoint.py probe --mode play`; the checkpoint counter is `n`. If a state
  keeps the counters, a restored run continues in the same key coordinate as a
  run from power-on, and a path found by exploration is a `.pkeys` file.
* **The key alphabet is fixed** (`notes/bytecode.md` section 4): op 08 compares
  the key with 12 bytes at `$9766`: `J`/←, `I`/↑, `K`/→, `M`/↓ move, Return/`G`
  select, `W`/Space next slot; Return and `G` differ in three handlers (step
  size). Every other key is ignored by op 08. The television question at boot
  reads `C`/`B` itself. So one key per action is enough: **J I K M Return G W**
  (decimal 74 73 75 77 13 71 87). Screens and their slots are in `keys.tsv`
  (41 rows, 26 screens); screens 36, 38, 43, 69, 6C, 6D, 5D, 6F-77 were never
  read (P4 results 7.3). The probe that logged screen draws in P4 (T6,
  `screens.probe`) was in scratch and is gone.
* **Wait points are known** (`waits.tsv`): polls `$4677`, `$93FE`, `$EC8F`,
  checkpoints `$462A`, `$9405`, `$ECA5`. The RNG is stepped once per op 08
  pass, so two visits of the same screen differ in `$A9B9-$A9C4`;
  `ckpt-exclude.tsv` lists those bytes and other scratch (P5 T9). Deduplicating
  states needs those exclusions and probably more (section 4, T7).
* **Game variables for forcing are mostly unknown.** `vars.tsv` has interpreter
  and RNG variables. The player record (640 bytes, cash at `+$14`, big-endian ×10)
  and the mission record (quarters at `+$39`) are known on disk
  (`structs.tsv`); `tables.tsv` says the records load to `$4000` and `$7200`,
  but whether the game keeps live state there is not measured.
* **Coverage now** (P4 results 7.2): d1 code 24,333 bytes of 74,752; d3 14,393 of
  111,104; `oplists.tsv` 757 rows, 451 `observed`, 436 with a disk location.
  `coverage.py collect` without `--rebuild` merges into `access.tsv` and
  `claims.tsv`.
* **Runs are cheap.** Process start and 300 frames of EOS take 50 ms. The EOS
  `a2run` arguments are `--from-rom --disk1=D1 --disk2=D2 --disk2-alt=D3`
  (`rerun.py --dry-run`).
* DOS 3.3 (`dsk/dos33.dsk`) waits in `KEYIN` with poll `$FD21` and checkpoint
  `$FD28` (`tests/re-timing-test.sh`), reached after about 11.2 M cycles. It is
  the second-game check for every tool here.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Preparation (build, work dir, worktrees, `$EOSARGS`) | coordinator | - | 1 |
| T1 | `--save-state`, `--restore`, `--snapshot-final` in `a2run` | sonnet | T0 | 1 |
| T2 | `statefile.py` (read, hash, diff, poke state files) | haiku | T0 | 1 |
| T3 | EOS screens probe; choose the exploration roots | sonnet | T0 | 1 |
| T4 | `a2mcp` tools `save_state` and `load_state` | haiku | T1 | 2 |
| T5 | `explore.py`, the fork explorer | sonnet | T1, T2 | 2 |
| T6 | EOS root states; restore identity on EOS | haiku | T3, T5 | 3 |
| T7 | Pilot: run time, duplicates, extra exclusions | sonnet | T6 | 4 |
| T8 | Exploration rounds from the roots | haiku | T7 | 5 |
| T9 | Live variables to force (cash, quarter) | sonnet | T7 | 5 |
| T10 | Forced roots and their rounds | haiku | T8, T9 | 6 |
| T11 | Coverage into the knowledge base; `notes/explore.md` | haiku | T10 | 7 |
| T12 | Close P6 | haiku | all | 8 |

Each task runs in its own git worktree (`$WT/tN`, branch `p6-tN`). The
coordinator cherry-picks the commits onto the working branch, resolves
conflicts (T1, T2 and T5 each add a line to `tests/run-tests.sh`; T1 and T4
both touch `docs/decompiling/reverse-engineering.md`), and runs the whole suite
once per wave. After wave 1 it rebuilds `cmake-build-release` in the main
repository, so `$A2` has T1's options for T5-T11.

Why these models: T2, T4, T6, T8, T10, T11 and T12 are fixed by this plan
(formats, commands, checks, expected outputs): haiku. T1 must find every piece
of machine state in C code whose comments carry its rules, and decide how to
stub the generated engines; T5 is an algorithm with several moving parts inside
a fixed interface; T3 writes a probe on the interpreter; T7 and T9 judge what
bytes mean: sonnet. No task is open-ended enough for opus: the explorer's design
is fixed here, and its results are measured, not interpreted.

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
   executable, `argparse`, a module docstring; reuse helpers of `tools/re/kb.py`
   and `checkpoint.py`. Output is deterministic (sorted as stated, no time
   stamps, no absolute paths).
4. A new command-line option or tool leaves every default output
   byte-identical when it is not used, is in `--help` and in
   `docs/decompiling/reverse-engineering.md` ("Instrumentation options and
   tools"), and has its own test.
5. A wrong claim is worse than none. Every hand-written row has `confidence`
   (`observed`: a probe, a run or a state file shows it; `inferred`: read from
   code or data; `hypothesis`: a guess with a reason) and `evidence` that says
   how to see it again.
6. Read only the files your task lists, and only the sections named. Use
   `--help` of a tool instead of reading its source unless you are changing it.
   Do not read the plan files.
7. If a step does not work as described, or a number is outside what the task
   expects, stop and report; do not invent a different design. If a test fails,
   fix the code, not the test, unless the test contradicts your task; then stop
   and report.
8. Run only the test files your task names, as `bash tests/<file> $B` with
   `$B=/home/ubuntu/eos/apple2tc/cmake-build-debug`. Knowledge-base tasks run
   `decoded/eos/kb/check-disks.sh` (three `OK` lines). A task that changes C code
   runs `cmake -G Ninja -B cmake-build-debug` and `-B cmake-build-release
   -DCMAKE_BUILD_TYPE=Release` in its worktree, builds both with `ninja -C`, and
   tests with its own debug build.
9. Paths: `$WORK=/home/ubuntu/eos/p6-work` (images in `$WORK/work`, your
   scratch in `$WORK/tN`). `KB=decoded/eos/kb`.
   `$A2=/home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2run/a2run`.
   `$IMG=d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`.
   `$EOSARGS=--from-rom --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk`
   (the `a2run` arguments of every EOS recording, without keys and frames).
   Recordings are replayed with `tools/re/rerun.py --kb $KB --a2run $A2 $IMG <recording> -- <extra args>`.
   Independent runs may go in parallel (`xargs -P 4`).
10. Commit message: the first line the task gives; end with the attribution
    line the coordinator gives.
11. Report back: what you changed, the numbers your task asks for, the commit
    hashes, and anything that did not work as described. Keep it short.

## 3. Formats

### 3.1 State file (`.a2st`)

Written by `a2run --save-state` and `a2mcp save_state` (T1, T4); read by
`--restore`, `load_state` and `statefile.py` (T2).

```
bytes 0-7   "A2STATE1"
then sections in the order below, to the end of the file:
  4 bytes   tag, ASCII
  4 bytes   payload length, unsigned 32-bit little-endian
  payload
```

| Tag | Payload | Used by tools |
| --- | --- | --- |
| `INFO` | text, `key value` lines ending in LF: `frames N` (frames run by the run that saved), `cycles N` (64-bit cycles since power-on, decimal), `pc XXXX`, `lc_read_rom 0\|1`, `lc_bank 1\|2`, `lc_write 0\|1` | read |
| `RAM ` | 65,536 bytes, as a `.ram` snapshot | read, written |
| `LC  ` | 16,384 bytes, as a `.lc` snapshot: bank 1, bank 2, high half | read, written |
| `PROB` | text, `name value` lines, one per probe counter in declaration order; empty without a probe | read |
| `CPU ` `IO  ` `DSK1` `DSK2` `HOST` | defined by T1 in a comment in the C source | copied unchanged |

Rules: a reader skips tags it does not know. On restore, `$0000-$BFFF` comes from
`RAM `; `$C000-$FFFF` of `RAM ` is ignored and the visible high memory is
rebuilt from `LC  ` and the switches in `IO  `, so a tool that edits high memory
edits `LC  ` only. `DSKn` holds the drive and controller state, the full nibble
data of the image in the drive, whether the primary or the alternate image was
in it, and the FNV-1a 32-bit hash of that `.dsk` file; `--restore` needs the
same disk options and exits 2 when a hash differs. Writes to an image that was
swapped out are lost, as they are today.

### 3.2 `a2run` options (T1)

* `--save-state=PATH`: after the last frame of the run (the frame limit, a
  probe's `stop`, or the engine stopping), write the state to `PATH`. Exit 2 with
  a message if a key held back by `--record-keys` is still pending.
* `--restore=PATH`: after initialisation, load `PATH` instead of starting at
  power-on. Frame numbers start again at 0: `--frames=N` runs N frames, and
  `--hash-frames`, `--snapshot-frames` and the disk log count from 0. The cycle
  count, disks, keyboard and probe counters continue from the file (a counter
  the script does not declare is ignored; a declared counter the file does not
  have keeps its initial value and is named in one line on stderr). Keys from
  `--key-file` that are delivered by cycle stamp and were already delivered in
  the run that saved (stamped at or before its last key delivery, the start of
  its last frame, kept in `HOST`; changed after review, T1: a key stamped inside
  the last frame was not delivered yet) are skipped; keys delivered by a probe's `key` are
  not filtered (the caller gives only the keys still to come). `--restore` with
  `--collect` exits 2.
* `--snapshot-final`: with `--snapshot-frames` and `--snapshot-dir`, also write
  the snapshot files of the last frame of the run, if it is not in the list.
  With `--access-map`, its `.acc` covers the frames since the previous snapshot.

### 3.3 `statefile.py` (T2)

```
statefile.py info STATE
statefile.py hash STATE [--exclude FILE]...
statefile.py diff A B [--exclude FILE]...
statefile.py peek STATE ADDR [LEN] [--bank 1|2]
statefile.py poke STATE OUT ADDR=HEX [ADDR=HEX]... [--bank 1|2]
```

* Address spaces: `main` (`$0000-$BFFF`, `RAM `), `bank1` and `bank2`
  (`$D000-$DFFF`, `LC  ` offsets 0 and `$1000`), `high` (`$E000-$FFFF`, offset
  `$2000`). Addresses are hex CPU addresses. `$D000-$DFFF` needs `--bank`;
  `$C000-$CFFF` is an error (exit 2).
* An exclude file is a TSV with the columns `lo hi reason confidence evidence`
  (`ckpt-exclude.tsv`). A row covers `main` below `$C000`, both banks for
  `$D000-$DFFF` and `high` for `$E000-$FFFF`.
* `info`: the `INFO` lines, then `section TAG LENGTH` per section, then
  `counter NAME VALUE` per `PROB` line.
* `hash`: one line, the first 16 lower-case hex digits of the SHA-256 of `main`,
  `bank1`, `bank2`, `high` in that order, with excluded bytes set to 0.
* `diff`: one line `SPACE LO HI` per run of differing bytes (not excluded),
  sorted by space in the order above, then address; then `differ N` (bytes).
* `peek`: the bytes as hex, 16 per line, each line starting `ADDR:`.
* `poke`: copies `STATE` to `OUT` with the bytes changed; every other byte of
  the file is the same. `HEX` is an even number of hex digits.

### 3.4 `explore.py` (T5)

```
explore.py probe --waits FILE --stop-at S
explore.py root OUT ID (--pkeys FILE --count K | --state FILE) --a2run A2 --waits FILE [--max-frames F] -- A2RUN_ARGS
explore.py run OUT --a2run A2 --waits FILE --keys K,K,... --runs N [--max-depth D]
               [--max-frames F] [--exclude FILE]... [--probe-extra FILE] [-j J] -- A2RUN_ARGS
explore.py path OUT NODE --dir DIR
explore.py export OUT
explore.py summary OUT
```

* **The probe** (`probe`): counters `polls` and `n` with the meaning of
  `checkpoint.py probe --mode play` (same guards): at each `poll` row, `inc
  polls`, `key polls`, then `if (polls >= S) stop`; at each `ckpt` row, `inc n`
  and `printf("C %u %u %04X\n", n, polls, pc)`. Probe and counter names must not
  clash with a `--probe-extra` script; `--probe-extra` text is appended as is.
* **A root** is a node at depth 0. `--pkeys FILE --count K`: a run from power-on
  with the header and first K key lines of FILE (swap lines count), stopping at
  `polls >= s + 1` where s is the stamp of the K-th line (`--count 0`: stop at
  `polls >= 1`). The keys used are kept as `OUT/roots/ID.pkeys`. `--state FILE`:
  the file is copied (a forced root; no key prefix).
* **A child run** of node P with key k: `A2 A2RUN_ARGS --restore=P.a2st
  --probe=... --probe-out=... --key-file=child.pkeys --frames=F --save-state=...
  --snapshot-frames=... --snapshot-dir=... --snapshot-final --access-map`.
  `child.pkeys` is the `.pkeys` header and one line `p+1 k`, where p is P's
  `polls`; the probe stops at `polls >= p + 2` (the first poll after the key was
  read). Snapshots every 20 frames. Default F is 6000.
* **Status**: `fail` (a2run exit status not 0), `timeout` (no stop: `polls` in the
  saved state is below the stop value), `dup` (the state hash with the exclude
  files equals a node's), `new` (a new node at depth P+1).
* **Code keys**: for every snapshot of the run and every `X` byte of its `.acc`
  at index i, the key `IIII:BBBBBB`, i as 4 hex digits and the 3 bytes at i in
  the same snapshot (`.ram` for i < `$C000`, `.lc` at i - `$C000`; fewer at the
  end). `new_code` is the number of keys not seen before this run, in run order.
* **Order**: a round (one `run` call) expands nodes that are not expanded and
  have depth below D (default 30), best first: `score` (the `new_code` of the run
  that made the node; roots are first) descending, then depth, then node id. A
  node's runs are its keys in the order given, run in parallel (`-j`) and
  recorded in key order, so the output does not depend on `-j`. The round stops
  after the node during which the number of runs reached N.
* **Kept files**: `OUT/states/NODE.a2st` for every node; `OUT/snaps/RUN/` only
  when `new_code > 0`; `OUT/out/RUN.txt` (probe output) always. Others deleted.
* **Files** (TSV with a header, written after each node so a stopped round
  loses at most one node):
  * `roots.tsv`: `root kind source count stop node` (kind `keys` or `state`).
  * `nodes.tsv`: `node root parent run depth hash polls score expanded`, by node.
  * `runs.tsv`: `run round parent key status node new_code frames ckpts`, by run
    (`node` is the new or matching node, `-` for timeout and fail; `ckpts` is
    the number of `C` lines).
  * `code.tsv`: `key run`, sorted by key (the run that first had it).
* `path OUT NODE --dir DIR` writes `DIR/NODE.pkeys` (the root's keys, then one
  key per step with the stamp used) and `DIR/NODE.probe` (stop at the last
  stop value). For a `keys` root, one run from power-on with these two files
  ends in the node's state (T5 tests it). For a `state` root it prints
  `restore ROOT.a2st` on stderr: the files are for a run from that state.
* `export OUT`: TSV `run root path status new_code` for runs with `new_code >
  0`, sorted by run; `path` is the keys from the root joined by `.`.
* `summary OUT`: lines `runs N`, `nodes N`, `expanded N`, `code N`,
  `status S N` for each status, and `round R runs N new_code N code_before N`
  per round.

### 3.5 Knowledge-base files

* `explore-roots.tsv` (T3 writes, T6 fills `node` and `frames`): `root
  recording count stamp screen node frames comment confidence evidence`.
  `count` is the number of key lines of the recording's `.pkeys` before the
  root; `stamp` is the last one's stamp; `screen` is the screen op drawn last.
* `explore-exclude.tsv` (T7, by hand): the columns of `ckpt-exclude.tsv`. Bytes
  that differ between states that are the same for exploration; used with
  `ckpt-exclude.tsv` for the state hash. A wrong row merges different states:
  coverage is lost, nothing false is claimed.
* `forces.tsv` (T9, by hand): `force root space addr bytes meaning confidence
  evidence`; `root` is a root id or `*`; `space` as in 3.3.
* `explore.tsv` (T11, from `explore.py export`): the columns of `export` plus a
  first column `set` (`x` for normal roots, `f` for forced roots). Its rows are
  the provenance of the exploration claims: `explore:<root>:<path>`.
* `explore-rounds.tsv` (T8, T10): `set round runs new_code code_before nodes
  timeouts`, from `summary`.

## 4. Tasks

### T0 (coordinator): preparation

1. `mkdir -p $WORK/work $WT`; copy the images of `/home/ubuntu/eos/p5-work/work`
   to `$WORK/work` (`cp -a`), so T11 projects new images next to the old ones.
2. Build `cmake-build-release` and `cmake-build-debug` in the main repository;
   run `tests/run-tests.sh` once (`Success!`) as the baseline.
3. Check `$EOSARGS` against `rerun.py --dry-run eos_menu_1` (rule 9).
4. Create the worktrees for wave 1.

### T1 (sonnet): `--save-state`, `--restore`, `--snapshot-final`

**Reads:** `include/apple2tc/a2engine.h`, `a2io.h` (the state structs),
`a2host_api.h`; `lib/a2host/a2host.c` (option parsing, `a2host_init_emulation`,
`a2host_simulate_frame`, `a2host_record_frame`, the key and disk-swap code, the
snapshot code); `lib/engine6502/engine6502.cpp`; `lib/a2io/disk2.c`,
`language_card.c` (state only); `lib/a2host/probe_vm.c` and `probe_internal.h`
(counters only); `include/apple2tc/system-inc.h` and `system2-impl.inc` (the
engine functions only); `tests/snapshot-frames-test.sh` and
`tests/disk-phase-test.sh` (as models); `docs/decompiling/reverse-engineering.md`,
"Instrumentation options and tools".

1. Add the three options of section 3.2, writing the format of section 3.1. Put
   the state code in `lib/a2host` (a new `state.c` is fine) with a public pair
   `a2host_save_state(path)` / `a2host_load_state(path)` in `a2host_api.h`
   returning an error string or NULL, so T4 can call them. Describe `CPU `,
   `IO  `, `DSKn` and `HOST` in a comment at the top of that file.
2. Engine state: add the functions the save needs to `a2engine.h`. The
   interpreter implements them; the two generated-engine headers get stubs that
   report "not supported by this engine", and `--save-state`/`--restore` then
   exit 2 with that message. Do not regenerate any `decoded/` C file; every
   decoded target must still build.
3. Store pointers as data, never as addresses (nibble data, callbacks). The
   sound state and the access map are not saved.
4. Add `tests/save-restore-test.sh` (and its line in `run-tests.sh`), on
   `dsk/dos33.dsk` with the key file of `tests/re-timing-test.sh` (CATALOG and
   Return at `12000000 + 300000*i`) and 1,500 frames:
   a. A run with `--hash-frames` is the reference. For each save frame k in
      {30, 200, 700, 1000} (30 and 200 are during boot reads, with the motor on;
      700 is at the prompt; 1000 is after the keys): run k frames with
      `--save-state`, then `--restore` with the same key file for 1500 - k
      frames. The restored hash lines, renumbered by +k, equal the reference
      lines after frame k.
   b. Two runs that save at the same frame write byte-identical files.
   c. With a probe that counts polls at `$FD21` and `printf`s at `$FD28`, the
      probe output after restore continues the counter values of the reference
      (lines after the save point are equal).
   d. `--snapshot-final`: the last frame's `.ram`, `.lc`, `.regs` and `.acc`
      exist; without the option the file set is unchanged.
   e. Errors exit 2: `--restore` of a file with a bad magic; a different
      `--disk1`; `--restore` with `--collect`.
   f. Without the new options, `run-tests.sh`'s existing hash checks pass
      unchanged (rule 4).
5. Document the options (rule 4), with the frame and key rules of 3.2.

Checks: `bash tests/save-restore-test.sh $B`, `bash tests/snapshot-frames-test.sh
$B`, `bash tests/disk-phase-test.sh $B`, `bash tests/run-tests.sh $B` (this task
changes the host for every test; the one full run is allowed here).

**Commit:** the C files, `a2engine.h`, `a2host_api.h`, the two engine headers,
the CMake file if changed, the test, `run-tests.sh`, the guide;
`a2host: --save-state, --restore, --snapshot-final (P6 T1)`.

### T2 (haiku): `statefile.py`

**Reads:** section 3.1 and 3.3 of this task (pasted); `tools/re/kb.py` (TSV
helpers); `tests/re-timing-test.sh` (as a model of a test).

1. Write `tools/re/statefile.py` exactly as in 3.3. Parse sections by tag and
   length; fail with exit 2 on a bad magic or a short section.
2. Add `tests/re-statefile-test.sh` (and its line in `run-tests.sh`). It builds
   state files in Python inside the test (magic, `INFO`, `RAM ` with a pattern,
   `LC  `, `PROB` with `polls 7`, an unknown tag `ZZZZ` of 3 bytes) and checks:
   `info` lists the sections and `counter polls 7`; `poke` of `0300=A9`, of
   `D000=11 --bank 2` and of `E000=22` changes exactly those bytes (compare
   with `cmp -l`: 3 lines) and keeps `ZZZZ`; `hash` changes after the poke and
   not after a poke of an excluded byte; `diff` prints `main 0300 0300`,
   `bank2 D000 D000`, `high E000 E000`, `differ 3`; `peek` shows the poked
   bytes; `$C123` and `$D000` without `--bank` exit 2. Run each command twice:
   same output.
3. Document the tool (rule 4).

Checks: `bash tests/re-statefile-test.sh $B`.

**Commit:** `tools/re/statefile.py`, the test, `run-tests.sh`, the guide;
`re: statefile.py (P6 T2)`.

### T3 (sonnet): screens probe and roots

**Reads:** `$KB/analysis/interp-read.probe` and `interp-trace.probe` (how they
hook the dispatcher); `$KB/notes/bytecode.md` sections 1 and 4;
`$KB/notes/screens.md` sections 1 and 2; `$KB/waits.tsv`; `$KB/keys.tsv`;
`docs/probes.md` (the language, `printf`); `tools/re/checkpoint.py --help`.

1. Write `$KB/analysis/screens.probe`: a line `D OP ARG` each time the
   dispatcher runs a screen op (`$30-$7F`) with argument `00`, and `S SLOT CELL
   OP` each time op 08 runs a handler (`$66`, `$67`, the handler op). Names of
   probes and counters start with `sc_` (they are appended to other scripts).
2. For each of the 8 keyed recordings: `checkpoint.py probe --waits $KB/waits.tsv
   --mode play` followed by `screens.probe` in one file, replayed with the
   recording's `.pkeys` (`rerun.py --keys decoded/eos/<rec>.pkeys -- --probe=...
   --probe-out=...`). Check that the `C` lines equal those of a run without
   `screens.probe` (`checkpoint.py diff`: `differ 0`); if not, stop and report.
3. From the `D`, `S` and `C` lines, choose the roots: `main` (the first wait at
   screen `5B`, from `eos`) and, for each mission chosen in some recording
   (`S 07 cell 5C`), `m<cell>` at the first wait where `3A 00` has been drawn
   after the mission loaded. `count` is the number of `.pkeys` key lines (swap
   lines count) delivered before that wait. The next key line must be stamped
   at least 20 polls after that wait (the root's state is saved at the end of
   the frame, and the next key must still be ahead of it); if it is not, take
   the next wait at the same screen that is. (Changed after review, from 1000:
   the recordings' gaps are 71-150 polls, and the main-menu wait polls about
   1.25 times per frame, so a frame-end save passes its stop by 1-2 polls; T6
   step 1 checks each root against its next key.) Write `$KB/explore-roots.tsv`
   (3.5), `node` and `frames` `-`. Missions that no recording chose: list them
   in your report.
4. Write the list of screen ops drawn in all 8 recordings (op, recordings) at
   the end of `$KB/notes/screens.md` as a new section "Screens drawn in the
   recordings (P6 T3)"; T11 compares exploration with it.

Checks: `check-disks.sh`; each root's `count` is below the number of key lines
of its file; the step 2 diffs.

**Commit:** `screens.probe`, `explore-roots.tsv`, `notes/screens.md`;
`eos: screens probe and exploration roots (P6 T3)`.

### T4 (haiku): `a2mcp` tools `save_state` and `load_state`

**Reads:** `lib/a2mcp/mcp_tools.cpp`, `mcp_machine.cpp`, `mcp_paths.h`;
`a2host_api.h` (T1's two functions); `docs/a2mcp.md` (tool list);
`tests/run-tests.sh`, section "a2mcp", and `tests/mcp/` (the transcript layout).

1. Add `save_state {path}` and `load_state {path}`; `path` goes through the same
   jail as `screen`'s `save_to` (`write_jailed_file` and its reader). They call
   `a2host_save_state` / `a2host_load_state`; an error string becomes a
   `ToolError`. After `load_state`, `status` shows the restored frame count 0
   and the state's cycle count.
2. Add a transcript case: boot `dos33.dsk`, run 800 frames, `save_state`, run
   100 frames, `screen` text; `load_state`, run 100 frames, `screen` text: the two
   screens are equal. A path outside the jail is an error.
3. Document the tools in `docs/a2mcp.md`.

0. (Added after review.) `boot {disk1}` fails on this branch: commit 366409a
   moved the `--diskN=` paths into `a2host`'s parser, and `a2mcp` still forwards
   them to `engine_parse_arg`. Add an `a2host` setter for a drive's primary
   path (in `a2host_api.h`), call it from `a2mcp`'s `boot` for `disk1`/`disk2`
   after the jail and image checks, and add a transcript case that boots
   `dos33.dsk` and shows text from the disk. `a2run`/`a2emu` output must not
   change.

If T1's functions do not fit (they need state `a2mcp` does not have), stop and
report.

Checks: the `a2mcp` part of `run-tests.sh` (run `bash tests/run-tests.sh $B`; the
coordinator allows the full run for this task).

**Commit:** the `lib/a2mcp` files, the transcript files, `run-tests.sh`,
`docs/a2mcp.md`; `a2mcp: save_state and load_state tools (P6 T4)`.

### T5 (sonnet): `explore.py`

**Reads:** section 3.4 (pasted); `tools/re/statefile.py` (import it);
`tools/re/checkpoint.py` (the waits reader and the play probe text);
`tests/re-timing-test.sh` part (c) (the DOS 3.3 setup); `docs/probes.md` (`key`,
`stop`, `counter`); `a2run --help` (T1's options).

1. Write `tools/re/explore.py` as in 3.4. Run children with `subprocess`, at
   most `-j` at once; give each its own temporary directory under `OUT/tmp`.
   Record nothing that depends on timing.
2. Add `tests/re-explore-test.sh` (and its line in `run-tests.sh`) on
   `dsk/dos33.dsk` (drive 1, `--from-rom` not needed), waits `FD21 poll`, `FD28
   ckpt` as in `re-timing-test.sh`:
   a. `root OUT r0 --pkeys EMPTY --count 0` (a `.pkeys` with only the header):
      the root stops at the first poll; `roots.tsv` has one row.
   b. `run OUT --keys 65,13 --runs 12 --max-depth 4 -j 2`: `runs.tsv` has 12
      rows (6 nodes, 2 keys each); a second fresh OUT with `-j 1` gives
      identical `nodes.tsv`, `runs.tsv` and `code.tsv`.
   c. Some run at depth 2 has `new_code > 0` (`A` then Return reaches DOS's
      command parser). Measure first, then assert the measured value.
   d. `path OUT NODE` for the deepest node (at least depth 2); one run from power-on with those
      files and `--save-state`; its `statefile.py hash` (no exclusions) equals
      the hash of `OUT/states/NODE.a2st`.
   e. With an exclude file of one row `0000 FFFF`, every run is `dup` and
      `nodes.tsv` keeps one row.
   f. `export` and `summary` print the same thing twice.
3. Document the tool (rule 4): what a root, a node, a run and a round are, and
   that the state hash ignores what the exclude files list.

Checks: `bash tests/re-explore-test.sh $B`.

**Commit:** `tools/re/explore.py`, the test, `run-tests.sh`, the guide;
`re: explore.py, a fork explorer over saved states (P6 T5)`.

### T6 (haiku): EOS roots and restore identity

**Reads:** `$KB/explore-roots.tsv`; `$KB/waits.tsv`; `explore.py --help`,
`statefile.py --help`, `checkpoint.py --help`.

1. For each root row: `explore.py root $WORK/x ROOT --pkeys
   decoded/eos/REC.pkeys --count COUNT --a2run $A2 --waits $KB/waits.tsv
   --max-frames 500000 -- $EOSARGS`. Fill `node` and `frames` (the `frames`
   line of `statefile.py info`). If the root's `polls` counter is at or above
   the stamp of key line COUNT + 1, stop and report: the root is past the next
   key.
2. Identity, for each root: (a) the uninterrupted replay: the play probe of
   `checkpoint.py` with the recording's full `.pkeys`, 500,000 frames, probe
   output A; (b) the rest of the `.pkeys` (header, then the lines after COUNT)
   with the same probe and `--restore=$WORK/x/states/NODE.a2st`, `500000 -
   frames` frames, output B. Keep the lines of A whose checkpoint number is
   above the root's `n` (`statefile.py info`), then `checkpoint.py diff A' B`:
   `differ 0`. If any root differs, stop and report the root and the first
   differing checkpoint.
3. Determinism: make root `main` a second time in another OUT: the two
   `.a2st` files are byte-identical.
4. Add to each row's `evidence`: `P6 T6: restore identity differ 0 over N
   checkpoints`.

Checks: `check-disks.sh`; step 2 for every root; step 3.

**Commit:** `explore-roots.tsv`; `eos: exploration root states (P6 T6)`.

### T7 (sonnet): pilot

**Reads:** `$KB/ckpt-exclude.tsv`, `vars.tsv`, `waits.tsv`, `keys.tsv` (screens
31, 3A, 5B, 5C rows), `explore-roots.tsv`; `$KB/notes/rng.md` section 1;
`explore.py --help`, `statefile.py --help`, `zpuse.py --help`.

Pilot command (P): `explore.py run $WORK/p --a2run $A2 --waits $KB/waits.tsv
--keys 74,73,75,77,13,71,87 --runs 300 --exclude $KB/ckpt-exclude.tsv
--probe-extra $KB/analysis/screens.probe -j 4 -- $EOSARGS`, on `$WORK/p`, which
you make with `explore.py root` for the roots `main` and the first mission root
of `explore-roots.tsv` (the commands of T6 step 1).

1. Run P. Report: seconds per run, the status counts, the largest `frames` of a
   `new` run, the number of nodes per screen (the last `D` line of each node's
   run).
2. Find states that should be one: nodes at the same screen with the same `$66`
   and `$67` (`statefile.py peek`) and different hashes. `statefile.py diff`
   them (with `ckpt-exclude.tsv`). For each differing range, decide from
   `vars.tsv`, `zpuse.py --sites` and the code whether it is scratch (rewritten
   before it is read: interpreter pointers and saved registers, draw scratch)
   or game state. Write the scratch ranges to `$KB/explore-exclude.tsv` (3.5)
   with evidence. Leave a range out when in doubt.
3. Run P again in a fresh copy with both exclude files. Report the node count
   and the duplicate share before and after.
4. Determinism on EOS: 50 runs from `main` with `-j 1` and with `-j 4` in two
   fresh copies give identical `runs.tsv`.
5. Stop and report (no commit of step 2) if: a run takes more than 2 s; more than
   5% of runs are `timeout`; a `new` run used more than half of `--max-frames`;
   or step 3 still has more than 3 nodes for one screen, slot and cell.
   (Changed after review, from the pilot's results: runs took 0.016 s, no
   timeout, `-j 1` = `-j 4`; nodes with the same screen, `$66` and `$67` differ
   in interpreter depth, `$E0`, cursor and screen contents, so they are
   different states and the 3-node condition is dropped; the scratch ranges
   that could be shown (`$34-$35`, draw scratch, `$C0-$C3`) merge 2 of 193
   nodes and are committed as `inferred`; the largest `new` run used 3103 of
   6000 frames, so T8 and T10 run with `--max-frames 12000`.)

Checks: steps 3-5.

**Commit:** `explore-exclude.tsv`; `eos: exploration exclusions (P6 T7)`.

### T8 (haiku): exploration rounds

**Reads:** `$KB/explore-roots.tsv`, `explore.py --help`.

1. Round command (R): the pilot command of T7 with `--runs 5000`,
   `--max-frames 12000` (changed after review, T7) and both exclude files, on
   `$WORK/x` (all roots).
2. Run R. After each round, `explore.py summary $WORK/x`; append a row `x R ...`
   to `$KB/explore-rounds.tsv` (3.5). Stop after the first round whose
   `new_code` is below 1% of its `code_before`, or after 10 rounds.
3. If a round has more than 5% `timeout` or any `fail`, stop and report.

Checks: the rows of `explore-rounds.tsv` match `summary`.

**Commit:** `explore-rounds.tsv`; `eos: exploration rounds (P6 T8)`.

### T9 (sonnet): live variables to force

**Reads:** `$KB/structs.tsv` (rows `player` and `mission`), `tables.tsv` (rows
`players-*`, `mission-*`), `vars.tsv`, `keys.tsv` (screens 3A, 40, 56);
`statefile.py --help`, `explore.py --help`; the T7 pilot directory `$WORK/p`
(or your own exploration from the roots, in `$WORK/t9`).

1. Find, in the live RAM of the explored states: the cash of each player (the
   value shown on the player or bank screens), the current quarter or date,
   and the number of quarters of the mission. Method: `statefile.py diff`
   between a node and its child for one action (Next Quarter on `3A` slot 8;
   buying a station licence, 250, on `40`; a loan on `56`), and `peek` at the
   record addresses of `tables.tsv`.
2. Confirm each by a poke: poke the value into a node's state, run that node's
   child that draws the value (`explore.py root --state` and one `run` with the
   key), and find the new value in the draw log or in the result (a loan refused
   or allowed, the end-of-mission screen reached). Confirmed rows are
   `observed`.
3. Write `vars.tsv` rows (address, width, name, meaning, confidence, evidence)
   and `forces.tsv` rows (3.5): at least `cash_large` (each player), `last_quarter`
   (one quarter before the mission ends), if confirmed. Report the ones you could
   not confirm; do not add them to `forces.tsv`.

Checks: each `forces.tsv` row is `observed`; `check-disks.sh`.

**Commit:** `vars.tsv`, `forces.tsv`; `eos: live variables to force (P6 T9)`.

### T10 (haiku): forced roots

**Reads:** `$KB/forces.tsv`, `explore-roots.tsv`; `explore.py --help`,
`statefile.py --help`.

1. For each `forces.tsv` row and each root it names (`*`: every mission root):
   `statefile.py poke $WORK/x/states/NODE.a2st $WORK/f/ROOT-FORCE.a2st ...`, then
   `explore.py root $WORK/xf ROOT-FORCE --state $WORK/f/ROOT-FORCE.a2st`.
2. Run the T8 round command on `$WORK/xf`, appending rows `f R ...` to
   `explore-rounds.tsv`; stop as in T8 step 2, or after 5 rounds.
3. Never pass a run of `$WORK/xf` to `apple2tc --run-data`.

Checks: as T8.

**Commit:** `explore-rounds.tsv`; `eos: forced exploration rounds (P6 T10)`.

### T11 (haiku): coverage into the knowledge base

**Reads:** `$KB/explore-roots.tsv`, `explore-rounds.tsv`, `oplists.tsv`
(columns), `notes/screens.md` (section "Screens drawn in the recordings");
`explore.py --help`, `images.py build --help`, `coverage.py --help`.

1. Before: `coverage.py report` (keep the d1 and d3 code numbers); count the
   `oplists.tsv` rows with a disk location whose `BRK` byte has `X` in
   `access.tsv`.
2. `explore.py export` of `$WORK/x` and `$WORK/xf` into `$KB/explore.tsv` (3.5).
3. Try `images.py build --kb $KB --recording x-ROOT-RUN --snap
   $WORK/x/snaps/RUN --out $WORK/work` on one run. If it refuses the recording
   id or the snapshot set, stop and report. Then do every run of `explore.tsv`
   (`f-ROOT-RUN` for `$WORK/xf`).
4. On a copy of the knowledge base first: `coverage.py collect --kb COPY --work
   $WORK/work $IMG` (no `--rebuild`). If a row of the old `access.tsv` or
   `claims.tsv` is gone, stop and report. Then run it on `$KB`, then
   `coverage.py classify --kb $KB`.
   (Changed after review, T11: one `collect` pass over the ~33,000 explored
   images takes about 3 hours, so it runs once, on the copy; after the copy
   check its `access.tsv` and `claims.tsv` are copied into `$KB`, which gives
   the same files, then `classify` runs on `$KB`.)
5. After: the numbers of step 1 again.
6. Screens: from `$WORK/x/out/*.txt` and `$WORK/xf/out/*.txt`, the screen ops
   drawn (`D` lines). Compare with the recordings' list (T3) and with the screen
   ops of `keys.tsv` and P4's unread list (36, 38, 43, 69, 6C, 6D, 5D, 6F-77).
7. Write `$KB/notes/explore.md`: 1. what was run (roots, rounds, budgets,
   exclusions, forces); 2. the before and after numbers; 3. screens drawn
   only by exploration, and screens never drawn, each with the deepest node
   that came closest if known; 4. what forced roots added; 5. open questions.

Checks: `check-disks.sh`; step 4's copy check; `explore.tsv` has one row per
`new_code > 0` run of both directories.

**Commit:** `explore.tsv`, `images.tsv`, `access.tsv`, `claims.tsv`,
`sectors.tsv`, `notes/explore.md`; `eos: exploration coverage (P6 T11)`.

### T11b (sonnet): `coverage.py collect` in parallel (added after review)

T11 measured 0.34 s per image, single-threaded: 3 hours for the explored
images. Every image is projected independently and merged by OR of flags and
union of image ids, so the work divides across processes.

**Reads:** `tools/re/coverage.py` (`cmd_collect` and the helpers it calls);
`tools/re/provenance.py` and `regions.py` only for what `cmd_collect` calls;
the four tests that run `coverage.py` (`re-analysis-test.sh`,
`re-analysis-pipeline-test.sh`, `re-data-test.sh`, `re-oplist-test.sh`).

1. Add `-j N` to `collect` (default 1: today's code path and output). With
   N > 1, project images in a `multiprocessing` pool and merge the per-image
   results in `images.tsv` order, so `access.tsv`, `claims.tsv` and the
   summary line are byte-identical to `-j 1`.
2. Test: in one of the existing tests that runs `collect`, run it again with
   `-j 4` into a second copy and `cmp` the outputs.
3. Measure on a copy of `$KB` with the explored images (`$WORK/work`): time
   for `-j 1` on 200 images and `-j 16` on all; outputs equal.
4. Document `-j` (rule 4).
5. (Added after review.) Images are already unique by content (`images.py`),
   and merging near-identical ones would change the image counts of
   `access.tsv`. A profile of 22 explored images showed `offset_map` takes
   0.285 s of about 0.4 s per image: it builds a map of every byte of every
   sector hit (about 1.07 M entries per image), and the merge looks up only
   bytes with flags. Replace it, in the worker and in the `-j 1` path, by a
   walk over the hits that visits only flagged bytes (and claimed places),
   giving byte-identical `access.tsv`, `claims.tsv` and summary line. Measure
   the time per image before and after with `-j 1`.

6. (Added after review.) The first full runs ran out of memory (48 GB, the
   session was killed): `collect` keeps, per disk byte, the set of ids of every
   image that touched it, and only its size is used. Keep counts instead (each
   image adds a key at most once), byte-identical. Measure peak memory
   (`/usr/bin/time -v`) at `-j 1` and `-j 16` on 2,000 images and extrapolate;
   run the full set only inside `systemd-run --user --scope -p MemoryMax=32G
   -p MemorySwapMax=0`.

Checks: the four tests.

**Commit:** `tools/re/coverage.py`, the test, the guide;
`re: coverage.py collect -j (P6 T11b)` (step 5 may be a second commit,
`re: coverage.py collect visits only flagged bytes (P6 T11b)`).

### T12 (haiku): close P6

**Reads:** `$KB/notes/explore.md`, `explore-rounds.tsv`; section 5 of this plan
(pasted); `git log --oneline` since T1.

1. Check each exit criterion; write the result.
2. Add a section "Exploration" to `docs/decompiling/reverse-engineering.md`:
   saving at frame boundaries, why probe counters are saved, deduplicating
   states with exclusions (and that a wrong exclusion only loses coverage),
   forcing by poking a saved state, and keeping forced runs out of `--run-data`.
3. Update the P6 entry of the parent plan (as P5's: done, the plan, five
   bullets of results), and add section 7 "Results" to this plan (commits, exit
   criteria, what differed from the plan).

**Commit:** the guide, the two plans; `docs: close P6 (P6 T12)`.

### T13 (sonnet): roots before the unreached screens (added after review)

T11 found that exploration never reached the `keys.tsv` screen ops 44, 6A, 6B
and 6E (exit criterion 5(a)). 44 and 6E are drawn in `eos_menu_2`, 6B in the
seven mission recordings; 6A in no recording. A root saved at a screen's wait
is after the draw, so the roots go at the wait before it.

**Reads:** `$KB/explore-roots.tsv`, `waits.tsv`, `notes/screens.md` section 6,
`notes/explore.md`; `explore.py --help`, `statefile.py --help`,
`checkpoint.py --help`, `images.py build --help`, `coverage.py --help`; T3's
probe outputs (`$WORK/t3/<rec>.both.out`).

1. For each of 44, 6E (from `eos_menu_2`) and 6B (from the first mission
   recording that draws it), the root `s<OP>`: the last wait before the first
   `D OP 00` whose next key is at least 20 polls ahead (T3's rule). Add the
   rows to `explore-roots.tsv` (comment: "wait before OP"), make them with
   `explore.py root` in `$WORK/xs`, fill `node` and `frames`, and check restore
   identity as T6 step 2 (`differ 0`).
2. Run the T8 round command on `$WORK/xs`, rows `s R ...` in
   `explore-rounds.tsv`; stop as in T8 or after 3 rounds. Report which of 44,
   6B, 6E are drawn (`D OP 00`) in `$WORK/xs/out`.
3. Coverage as T11 with set `s`: `explore.tsv` rows, `images.py build` for each
   run (`s-ROOT-RUN`), then `coverage.py collect -j 16` once on a knowledge-base
   copy inside `systemd-run --user --scope -p MemoryMax=32G -p
   MemorySwapMax=0`, the per-byte copy check (no flag lost), copy
   `access.tsv`/`claims.tsv` in, `classify`.
4. Update `notes/explore.md` (sections 1-3, 5: the new roots, rounds, numbers,
   screens) and the results: section 7 of this plan (criterion 5(a)) and the
   P6 bullet in the parent plan that mentions 5(a).

Checks: `check-disks.sh`; restore identity of the new roots; the copy check.

**Commit:** `explore-roots.tsv`, `explore-rounds.tsv`, `explore.tsv`,
`images.tsv`, `access.tsv`, `claims.tsv`, `sectors.tsv` if changed,
`notes/explore.md`, the two plans; `eos: roots before the unreached screens (P6 T13)`.

## 5. Exit criteria

1. `run-tests.sh` prints `Success!` after every wave; the new tests
   `save-restore-test.sh`, `re-statefile-test.sh`, `re-explore-test.sh` and the
   `a2mcp` case pass.
2. `check-disks.sh` prints three `OK` lines.
3. Restore is exact: on `dos33.dsk` (frame hashes, T1) and on EOS (checkpoints
   of every root, `differ 0`, T6).
4. `explore.py` gives the same files with `-j 1` and `-j 4` (T5 on DOS 3.3, T7 on
   EOS), and a `path` replay from power-on reproduces a node's state (T5).
5. Coverage target: (a) every screen op of `keys.tsv` is drawn in some explored
   run; (b) each of the P4 unread screens is drawn, or `notes/explore.md` says
   why not; (c) the last round of `$WORK/x` adds less than 1% new code keys, or
   10 rounds ran; (d) the d1 and d3 code bytes and the observed op lists are
   reported before and after.
6. `forces.tsv` rows are `observed`, and no forced run was given to `apple2tc`.
7. `grep -rniE 'eos|d1_boot|archive|mission' ` over the lines that P6 added to
   `tools/`, `tests/`, `lib/` and `include/` finds nothing.

## 6. Not in P6

* **Saving in the middle of a frame.** A stop at the exact instruction would
  give cleaner states for deduplication, but frames would no longer line up
  with the run that saved, and the generated engines cannot stop mid-block.
  Frame-boundary saves plus exclusions are tried first (T7 measures them).
* **Restore in generated engines.** Stubs only; the interpreter is the oracle.
* **`--run-data` from restored runs.** `apple2tc` needs runs from power-on.
  Explored runs from `keys` roots can be replayed from power-on with `path`
  files if P9 needs them.
* **Joystick, buttons and text entry.** The alphabet is the six keyboard
  actions plus `G`. Button 1 acts like `G` in the step-size handlers (keys.tsv);
  no screen found so far needs typed text.
* **Re-running the P4 op-list pipeline** (`oplist.py scan`, `reach.py
  --oplists`, `collect`) on the explored images. T11 counts known op lists that
  became executed; lists first seen in exploration are left for P7, which
  reads the routines around them.
* **Loading a saved game.** Old Game and Save Game are menu cells, so the
  explorer may select them; a save writes only into the in-memory disk of the
  state. Decoding the save format stays an open question of the parent plan.

## 7. Results

Exit criteria (section 5), checked by T12 from the knowledge base and the runs
of T1-T11b:

1. Met. `run-tests.sh` printed `Success!` at the baseline, after wave 1
   (T1-T3), after wave 2 (T4, T5, with T6 and T7 merged), after wave 5 (T8,
   T9) and after the T11/T11b merge (final). The four new tests passed in the
   final run: `save-restore-test: OK`, `re-statefile-test: ok`,
   `re-explore-test: ok`, and the `a2mcp` transcripts `boot-disk` and `state`.
2. Met. `check-disks.sh` printed three `OK` lines after every knowledge-base
   merge (`d1_boot.dsk`, `d2_archive.dsk`, `d3_mission.dsk`).
3. Met. T1: restored frame hashes equal the reference at save frames 30, 200,
   700 and 1000 on `dos33.dsk`. T6: `differ 0` for all 8 EOS roots (22
   checkpoints for main, 514-630 per mission root).
4. Met, with `-j 2` in place of `-j 4` on DOS 3.3. T5: `-j 1` and `-j 2` give
   the same files; a `path` replay of node 8 (depth 3) gives the same state
   hash. T7: 50 EOS runs from main, `-j 1` and `-j 4` give byte-identical
   `runs.tsv` and `nodes.tsv`.
5. (a) **Not met** (after T13: 22 of the 26 `keys.tsv` screen ops are drawn by
   exploration). After T11, 44, 6A, 6B and 6E were never reached. T13 added
   roots at the wait before each draw (`s44`, `s6E` from `eos_menu_2`, `s6B`
   from `eos_menu_0`; restore identity `differ 0`) and 3 rounds (15,015 runs):
   44 (10 run outputs), 6B (20), 6E (26) and 6A (58, drawn for the first time)
   are now drawn as `D OP 00`. Still never drawn: 33, 34 and 61 (op-08
   handlers only, `S` lines) and 5B (drawn only before the `main` root's save
   point). (b) Met: 36 and 38 are newly drawn; `notes/explore.md` section 3
   lists each op still not drawn; why the T6 roots missed 44, 6B and 6E is
   still not read (section 5 of that note, `hypothesis`). (c) Met: round 5 of
   `$WORK/x` added 38 new code keys over 8,710 (0.44 %); 5 rounds ran. (d) Met:
   `notes/explore.md` section 2 has the executed bytes before and after (d1
   4,986 -> 5,344 after T11 -> 5,410 after T13; d3 1,512 -> 2,146 -> 2,210) and
   the op lists with an executed BRK byte (152 -> 225 -> 235).
6. Met. All 9 `forces.tsv` rows are `observed`; no run of `$WORK/xf` was given
   to `apple2tc`.
7. Met. `git diff b998a6c..HEAD -- tools tests lib include | grep '^+' | grep
   -niE 'eos|d1_boot|archive|mission'` prints no line.

Commits (`git log --oneline b998a6c..HEAD`), by task:

* T1: `f0406a9` (`--save-state`, `--restore`, `--snapshot-final`), `d2abbdc`
  (doc: `--restore` skips keys the saving run delivered).
* T2: `73658e2` (`statefile.py`), `a457a8e` (docstring follow-up).
* T3: `18f4718` (exploration roots), `560ea12` (screens probe; roots not
  written, see its report), `4053c40` (doc: root rule, 20 polls).
* T4: `073c368` (doc: step 0, a2mcp disk boot), `710ce19` (`a2mcp` boot mounts
  disks through `a2host`), `0481d71` (`a2mcp` `save_state` and `load_state`).
* T5: `0f286f1` (`explore.py`).
* T6: `e7ced43` (EOS roots and restore identity).
* T7: `2c70980` (exploration exclusions), `53143a0` (doc: stop rules after the
  pilot; T8 `--max-frames 12000`).
* T8: `7e357a3` (exploration rounds).
* T9: `7fdc1f4` (live variables to force), `42a5a7a` (`last_quarter` forces for
  every limited mission).
* T10: `2139d46` (forced exploration rounds).
* T11: `a79f3ea` (exploration coverage), `e8a8cca` (doc: collects once),
  `e4cd412` (exploration note, executed bytes and selected screens).
* T11b: `bcb4049` (`coverage.py collect -j`, visits only flagged bytes, counts
  not id sets), `8b6671a` and `7a1aa5b` (docs).
* T12: this close-out commit (`docs: close P6 (P6 T12)`).
* T13 (added after review): `eos: roots before the unreached screens (P6 T13)`
  (hash: the commit that carries this line).

What differed from the plan (each recorded in the plan as "changed" or "added
after review"):

* T13 was added after review: roots at the wait before the screens 44, 6B and
  6E, 3 rounds, and a second collect (executed bytes d1 5,410, d3 2,210).

* T3: the root rule is 20 polls, not 1000 (recordings type fast; about 1.25
  polls a frame at the main-menu wait).
* `--restore` skips only the keys the saving run delivered (3.2).
* T4 step 0: `a2mcp` `boot` did not mount disks since `366409a`; fixed with
  `a2host_set_disk_path`.
* T7: the duplicate condition for 3-node sets was dropped. Same-screen nodes
  differ in interpreter depth, `$E0`, the cursor and screen contents; only six
  scratch ranges were justified, and they merge 2 of 193 nodes.
* T8 and T10 use `--max-frames 12000` (one run used 3,103 of 6,000 frames).
* T9 extended the `last_quarter` force to m02, m03 and m06 (live variables:
  quarter `$0004` (1-based), mission quarters `$4039` (0 = no limit), stored
  cash in the player records at `$7214 + $280*n` (big-endian tenths), working
  copy of the selected player at `$F000`, cash `$F014`).
* T11: `coverage.py collect` ran once, on a copy of the knowledge base, and the
  result was copied into it.
* T11b was added: `coverage.py collect -j`, a walk over flagged bytes only, and
  counts instead of image-id sets. The first full collects ran the 48 GB
  machine out of memory and it restarted.
