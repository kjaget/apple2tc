# P8: high-level hooks, scenes and screens (detailed steps)

Status (2026-12-18): complete. T0-T15 done and merged; results in section 7.
Changes made to
this plan after the review are marked "(changed after the review, 2026-12-18)".

This expands phase P8 of the
[EOS understanding plan](2026-12-14-eos-understanding-plan.md) and follows
[P7](2026-12-16-eos-p7-routines-plan.md).

**This plan is for the coordinator and for review. Subagents do not read it.**
The coordinator gives each subagent the rules of section 2, its own task
section, the parts of section 3 that the task names (for example "as 3.4
says") and the files its task lists under *Reads*, and nothing else.

## 0. What the previous phases found that shapes P8

Measured while writing this plan (2026-12-17) unless a note is named.

* **The work directories are on two machines.** `p3-work` and `p4-work` were
  on the machine where this plan was written; `p6-work` (the 37,729 images,
  the explored states `x`, `xf`, `xs`) and `p7-work` are on the machine that
  runs P8 (the user said so on 2026-12-17). T0 copies `p3-work` and `p4-work`
  over; `p4-work/work` holds the 436 recording images, and
  `analysis/make-images.sh` rebuilds them if the copy is missing. P8 does not
  restore explored states (they may come from another build); every explored
  run with new code is in `explore.tsv` as a root and a key path (1,107 rows
  in sets `x` and `s`, 457 of them not a prefix of another).
* **An explored path can be replayed from power-on.** `explore.py root` stops
  at the last stamp + 1; `run` gives a child its key at parent polls + 1 and
  stops at parent polls + 2 (read in `explore.py`). So a path of n keys from a
  root of K key lines is the first K lines of the recording's `.pkeys`, then
  key i at stamp P0 + 1 + 2i, with P0 = stamp of line K + 1, and stop at
  P0 + 2n. Checked: `x-m06-761` (`13.13.74.74.13.13` from `eos_menu_6`, 12
  lines) built this way and run with `screens.probe` ends with `D 36 00`, as
  `notes/explore.md` section 3 says. 1.4 s per run.
* **The drawing is in the bytecode, and it is small.** In the full `eos`
  trace (`p3-work/eos-500k.trace`, 4.8 M ops) the calculator ops 2A-2F are
  4.8 M; the draw, text and menu ops are a few thousand. The interpreter
  calls each op at `$9337` (`JSR $937A`) with the op at `($E0)` and the depth
  in `$36`; the text core `$9FA4` draws the string at `($58)` at x
  `$5A*2+$5B`, y `$5C` (`analysis/interp-read.probe`,
  `analysis/interp-trace.probe`). Arguments are patched at run time, so they
  must be logged when the op runs, not read from disk.
* **Arguments are mostly documented.** `ops.tsv` `comment` gives the argument
  layout of most draw and text ops (for example `01 x1lo x1hi y1 x2lo x2hi
  y2`). Screen ops are `xx a` (a = 0 draws, 1 acts on slot `$66` cell `$67`).
* **The screen is hi-res page 1 only** (`notes/data.md` 4.6): the video
  switches are touched only at start-up; `$4000-$5FFF` is data. So "drawing"
  means writes to `$2000-$3FFF`, and to the text page `$0400-$07FF` during the
  television question. Op 20 uses `$0680-$07FF` as a buffer.
  (Changed after the review, 2026-12-18: T8 found that the television question
  is drawn on the hi-res page by an op list at `$4230`, after `LDA $C050` at
  `$4259`, so it shows as `O` and `T` lines. The text page is shown only at
  start-up: a lo-res clear and picture, frames about 390-630, and a text clear
  at about frame 1900; `presentation.md` section 3.)
* **Sound has two sources** (`routines.tsv` own tag `speaker`, `iosites.tsv`):
  op 06 `tone` (`$96B3`, arguments count, d1, d2) and the television-question
  tune at `$46FE-$4717` (wave tables built at `$4700-$4900`).
* **43 screen ops** (`ops.tsv` class `menu`, name `screen_*`), plus 39
  (`menu_bar`): 44 to catalogue. Drawn as `xx 00` in the recordings or in
  exploration: 31. Never drawn as `xx 00`: 33, 34, 49, 61, 68, 69, 70, 71, 72,
  73, 76, 77 (`notes/screens.md` 6, `notes/explore.md` 3). 33, 34 and 61 run as
  handlers (`xx 01`), so they may draw that way.
  (Changed after the review, 2026-12-18: T7 reached all 12, eleven by key paths
  of 5-15 keys from `eos_menu_6` key 12 with no poke, and 49 only with pokes;
  `scene-paths.tsv`, `notes/scene-paths.md`.)
* **Probes have no time stamp.** The probe language has registers, `peek8`,
  `peek16` and counters, but no frame or cycle number (`docs/probes.md`,
  Atoms). The parent plan asks for a cycle stamp; a frame number is also what
  `--snapshot-frames` needs to show a scene as a picture.
* `a2run --trace-mem` prints nothing in `a2run` (only generated C prints
  writes). Which code writes the screen must be found with probes on store
  instructions.

**Scope changes against the parent plan** (for review):

* **A new probe, not an extended `interp-read.probe`.** P8.1(a) says "extend
  that probe". `interp-read.probe` is P3's evidence and stays as it is; P8
  writes `analysis/scene.probe`.
* **A scene is what is drawn between two accepted keys.** P8.3 asks for "each
  screen". The log is cut at each accepted key (the `C` lines of the explore
  probe); a scene is named by the screen ops it runs. A screen's catalogue
  entry is built from its scenes.
* **Forced states are allowed for scene logs** (a poke at a root, as P6's
  `forces.tsv`), for screens that no key path reaches in 30 keys (the end of a
  mission for 61). As in P6, forced runs never go to `apple2tc --run-data`.
* **No renderer.** The check that a scene log describes the screen is a hand
  comparison with a picture of the screen (T13), not a redraw from the log.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Preparation (build, `$WORK`, images, worktrees) | coordinator | - | 1 |
| T1 | Probe atoms `frame` and `cycles` | sonnet | T0 | 1 |
| T2 | `explore.py keys`: key file for a root and a path | haiku | T0 | 1 |
| T3 | `storewatch.py`: probes on store instructions | haiku | T0 | 1 |
| T4 | `scenelog.py`: decode a scene log, cut it into scenes | haiku | T0 | 1 |
| T5 | EOS: `drawops.tsv`, `analysis/scene.probe` | sonnet | T1, T4 | 2 |
| T6 | EOS: who writes the screen outside the draw ops | haiku | T3 | 2 |
| T7 | EOS: routes to the screens never drawn | sonnet | T2 | 2 |
| T8 | EOS: drawing outside the bytecode; sound | sonnet | T5, T6 | 3 |
| T9 | EOS: scene runs, `scenes.tsv` | haiku | T2, T4, T7, T8 | 4 |
| T10 | Screens A: start, turn, top bar, View | sonnet | T9 | 5 |
| T11 | Screens B: construction | sonnet | T9 | 5 |
| T12 | Screens C: activities, finance | sonnet | T9 | 5 |
| T13 | Hand check: scenes against pictures | sonnet | T9 | 5 |
| T14 | Merge `screens.tsv`; counts | haiku | T10-T13 | 6 |
| T15 | Close P8 | haiku | all | 7 |

Each task runs in its own worktree (`$WT/tN`, branch `p8-tN`). The coordinator
cherry-picks the commits onto the working branch, runs the whole suite once per
wave, and **rebuilds `cmake-build-release` after wave 1** (T1 changes
`a2run`). T1-T4 each add one line to `tests/run-tests.sh` (T2 extends an
existing test instead) and one bullet to `docs/decompiling/reverse-engineering.md`;
the coordinator resolves those conflicts. T10-T13 write only their own notes.

Why these models: T2, T3, T4, T6, T9, T14 and T15 are fixed by this plan
(formats, commands, checks): haiku. T1 changes the probe compiler and VM in C
for every front end, with a timing rule to get right; T5 decides what each op's
arguments mean; T7 reads 6502 code to find routes; T8 judges which writes are
drawing; T10-T13 read scenes and pictures and describe them: sonnet. No task
needs opus: none of the results changes the order or design of P9; they fill
in a catalogue whose shape this plan fixes.

## 2. Rules (given to every subagent)

The coordinator pastes this section into every prompt, with the task section.

1. Work only in your worktree. Stage only the files your task names; never
   `git add -A`, `git add .` or `git commit -a`. Run `git status --short` before
   committing.
2. Nothing about EOS goes into `tools/`, `tests/`, `lib/` or `include/`: no
   addresses, op numbers, names or disk files of the game. EOS facts live in
   `decoded/eos/kb/` (EOS-only scripts and probes in `decoded/eos/kb/analysis/`).
   Tests build their data inside the test or use `dsk/dos33.dsk`.
3. Python 3.10, standard library only. A new tool: `#!/usr/bin/env python3`,
   executable, `argparse`, a module docstring. Output is deterministic: sorted
   as stated, no time stamps, no absolute paths.
4. A new tool, option or probe atom leaves every default output byte-identical
   when it is not used, is in `--help` (or `docs/probes.md` for the probe
   language) and in `docs/decompiling/reverse-engineering.md` ("Instrumentation
   options and tools"), and has its own test.
5. A wrong claim is worse than none. Every hand-written row has `confidence`
   (`observed`: a run or probe shows it; `inferred`: read from code or data;
   `hypothesis`: a guess with a reason) and `evidence` that says how to see it
   again (a command, an image and address range, a run id and scene).
6. Read only the files your task lists, and only the sections named. Use
   `--help` of a tool instead of its source unless you are changing it. Do
   not read the plan files.
7. If a step does not work as described, or a number is outside what the task
   expects, stop and report; do not invent a different design. If a test
   fails, fix the code, not the test, unless the test contradicts your task;
   then stop and report.
8. Run only the test files your task names, as `bash tests/<file> $B`.
   Knowledge-base tasks run `decoded/eos/kb/check-disks.sh` (three `OK` lines).
9. Paths. `$ROOT` is the directory that holds `apple2tc`, `EOS_Crack` and the
   work directories (the coordinator gives its value; it differs between
   machines and users, so never write a home directory into a file you
   commit). `$B=$ROOT/apple2tc/cmake-build-debug`.
   `$A2=$ROOT/apple2tc/cmake-build-release/tools/a2run/a2run`.
   `$WORK=$ROOT/p8-work` (your scratch is `$WORK/tN`).
   `$IMGDIR` (the 436 recording images; read only; T0 sets it and the coordinator gives its value).
   `KB=decoded/eos/kb`. `$PK=decoded/eos` (the `.pkeys` files).
   `$IMG=d1=$ROOT/EOS_Crack/d1_boot.dsk
   d2=$ROOT/EOS_Crack/d2_archive.dsk
   d3=$ROOT/EOS_Crack/d3_mission.dsk`.
10. Many runs at once: at most `-j 8`, inside `systemd-run --user --scope -p
    MemoryMax=32G -p MemorySwapMax=0`.
11. Commit message: the first line the task gives; end with the attribution
    line the coordinator gives.
12. Report back: what you changed, the numbers your task asks for, the commit
    hashes, and anything that did not work as described. Keep it short.

## 3. Formats

All TSV files: header row, tab-separated, `-` for an empty field, hex upper
case without prefix, file ends with `\n` (the rules of `KB/README.md`).

### 3.1 Probe atoms (T1)

Two new atoms, resolved like the registers (a parameter or counter of the same
name shadows them; assigning to them is the register error):

* `frame`: the number of the frame being simulated, in the numbering of
  `--frames` and `--snapshot-frames`: an effect printed with `frame` F is in
  the snapshot taken after frame F, and not in the one after frame F-1.
* `cycles`: the low 32 bits of the CPU cycle counter (`get_cycles()`). In a
  generated program it is the count at the start of the basic block.

`--probe-dump` names them like registers. After `--restore` both continue from
the restored machine if the state holds them; T1 documents which.

### 3.2 `explore.py keys` (T2)

```
explore.py keys OUT.pkeys --path K.K.K (--pkeys FILE --count K | --polls P)
```

* `--pkeys`: copy the header line and the first K key lines of FILE; P0 =
  (stamp of line K) + 1, or 1 when K is 0. `--polls`: P0 = P, header = the
  `HEADER` of `explore.py` (a root that is a state with P polls).
* `--path`: decimal keys (0-257) joined by `.`, or `-` for none. Key i (from 0)
  gets stamp P0 + 1 + 2i.
* Prints one line, `stop S`, with S = P0 + 2n (n path keys). Exit 2 for bad
  input (K above the number of lines, a key out of range).

### 3.3 `storewatch.py` (T3)

```
storewatch.py probe --work DIR --out ODIR --range LO-HI [--range ...]
                    [--let NAME=EXPR]... [--when EXPR] [--show NAME]...
storewatch.py summary [--show NAME]... LOG [LOG ...]
```

`probe` reads every image in DIR (`ID.ram`, `ID.lc`, `ID.acc`; an image with no
`.acc` is skipped and counted on stderr). A **site** is an address whose byte
has the `X` flag in some image and is a store opcode of a family below that can
reach a range: `abs` if its operand is in a range; `absx`, `absy` if
operand..operand+255 meets a range; `indy`, `indx` always; `zp`, `zpx`, `zpy`
only if a range starts below `$0100`. Language-card addresses use the bank
the image maps, as `KB/analysis/store_writers.py` does.

| family | opcodes | `ea` (probe expression) |
| --- | --- | --- |
| abs | 8D 8E 8C EE CE 0E 4E 2E 6E | `peek16(pc + 1)` |
| absx | 9D FE DE 1E 5E 3E 7E | `(peek16(pc + 1) + x) & $FFFF` |
| absy | 99 | `(peek16(pc + 1) + y) & $FFFF` |
| indy | 91 | `((peek8(peek8(pc + 1)) \| (peek8((peek8(pc + 1) + 1) & $FF) << 8)) + y) & $FFFF` |
| indx | 81 | `z = (peek8(pc + 1) + x) & $FF`, then `peek8(z) \| (peek8((z + 1) & $FF) << 8)` |
| zp | 85 86 84 E6 C6 06 46 26 66 | `peek8(pc + 1)` |
| zpx | 95 94 F6 D6 16 56 36 76 | `(peek8(pc + 1) + x) & $FF` |
| zpy | 96 | `(peek8(pc + 1) + y) & $FF` |

It writes `ODIR/sites-<family>.txt` (unique addresses, sorted, four hex digits,
one per line; no file for a family with no site) and `ODIR/storewatch.probe`:
a comment line `# storewatch: ranges ..., N sites`, then per family with sites

```
probe w_<family>(op = peek8(pc), [z = ...,] ea = <ea>, <lets in order>) {
  if ((op == $8D || ...) && ((ea >= $LO && ea <= $HI) || ...) && (<when>)) {
    printf("W %04X %04X[ %X per show]\n", pc, ea[, shows])
  }
}
install w_<family> at @"sites-<family>.txt"
```

`(<when>)` is left out when `--when` is not given. Exit 2 if there are more
than 8,192 sites (the probe limit). It prints `<family> <count>` per family to
stderr. `summary` reads `W` lines (other lines are ignored) and writes TSV to
stdout: `pc`, one column per `--show` name, `count`, `ea_min`, `ea_max`,
`logs` (number of LOG files with that key); one row per distinct (pc, shown
values), sorted by pc, then the shown values.

### 3.4 `scenelog.py` (T4)

**Input lines** (the probe writes them; the first word is the tag; numbers
decimal unless named hex):

| line | fields |
| --- | --- |
| `O polls frame cycles depth ip HEX20` | an op about to run: `ip` hex, HEX20 = 10 bytes from `ip` (the op byte first) |
| `T polls frame cycles x y len HEX80` | the text core is about to draw a string of `len` bytes; HEX80 = its first 40 bytes |
| `S polls frame cycles slot cell op` | a selection: cell and op hex |
| `H polls frame cycles name k=v ...` | a hook outside the bytecode (T8) |
| `C n polls pc` | a key was accepted (the explore probe's checkpoint line) |

Other lines are ignored and counted on stderr.

**The spec** is `drawops.tsv` (3.5). `decode --spec FILE LOG` writes TSV
`polls frame cycles depth call args`:

* `O` line of an op in the spec: `call` = the row's `name`; `args` = the
  fields in order as `name=value`, read from the bytes after the op byte.
  Types: `u8` (1 byte, decimal), `x8` (1 byte, hex), `u16` (2 bytes
  little-endian, decimal), `a16` (2 bytes little-endian, hex), `u16be` and
  `u32be` (big-endian, decimal). `O` lines of ops not in the spec are dropped
  and counted on stderr.
* `T`: `depth` `-`, `call` `text`, `args` `x=X y=Y s="..."`: the first
  min(len, 40) bytes, each `b & $7F` as a character if it is `$20-$7E`, else
  `\xNN` of the byte; `"` and `\` escaped with `\`; `...` after the quote if
  len > 40.
* `S`: `call` `select`, `args` `slot=S cell=CC op=OO`. `H`: `call` = name,
  `args` = the rest as it is. `C`: `frame` and `cycles` `-`, `call` `key`,
  `args` `n=N pc=PC`.

`scenes --spec FILE RUN=DECODED [RUN=DECODED ...]` cuts each decoded file at its
`key` rows: segment 0 is before the first key, segment k after key k. A
segment with no row other than `key` is skipped. Its signature `sig` is the
first 12 hex digits of the SHA-1 of its rows' `call args` (not `key`), joined
by `\n`. Output TSV, one row per distinct `sig`, in order of first occurrence
(files in command-line order, then segment):

`sig screen screens count runs run seg polls first_frame last_frame next_frame ncalls calls texts slots`

* `screen`: the first call of spec kind `screen` with its first argument 0,
  else the first call of kind `screen`, as `OP ARG` (hex); `-` if none.
  `screens`: all calls of kind `screen` as `OP ARG`, comma-separated,
  repeats in a row merged.
* `count`: segments with this sig; `runs`: distinct runs among them. `run`,
  `seg`: the first one. `polls`: of its `key` row (0 for segment 0).
* `first_frame`, `last_frame`: frames of its first and last row;
  `next_frame`: frame of the first row of the next segment of the same run
  (`-` if none).
* `ncalls`; `calls`: `name:count`, sorted by name, comma-separated.
  `texts`: the `s` values of its `text` rows, in order, joined by ` | `.
  `slots`: the `args` of its rows of kind `slot`, joined by `; `.

`segment DECODED SEG` prints the rows of one segment (with its `key` row).

### 3.5 Knowledge-base files

* **`drawops.tsv`** (hand-made, T5): `op name kind args confidence evidence
  comment`. One row per op that draws, prints, makes a sound, or chooses what
  is drawn. `kind`: `draw`, `text`, `number`, `sound`, `screen`, `slot`,
  `control`. `args`: `name:type` comma-separated (types of 3.4), `-` for none;
  their sizes sum to `ops.tsv` `len_min` - 1.
* **`scene-paths.tsv`** (hand-made, T7): `id target recording count pokes path
  confidence evidence comment`. `target`: the screen op it reaches; `recording`,
  `count`: the root (a prefix of that recording's `.pkeys`); `pokes`:
  `ADDR=HEX` comma-separated (bytes poked into the root state, as
  `forces.tsv`), or `-`; `path`: keys as 3.2.
* **`scenes.tsv`** (derived, T9; may be rebuilt): the output of `scenelog.py
  scenes` (3.4).
* **`screens.tsv`** (hand-made, T10-T14): `op name group scene reached draws
  slots keys sound confidence evidence comment`. One row per screen op (44).
  `scene`: a `sig` of `scenes.tsv`, or `-`; `reached`: `rec`, `path`,
  `forced` or `no`; `draws`: what the scene draws, in draw-call terms, at most
  300 characters; `slots`: `s<slot> <cols>x<rows> -> <handler>`, `; `-separated;
  `keys`: where each selection goes (`s7 c0-3 -> 3B`); `sound`: tone calls or `-`.
  (Added after the review, 2026-12-18, as given to T10: `reached` is `rec` if
  the op runs in a recording, else `path` if it runs in an explore path or a
  T7 route without pokes, `forced` if only in a route with pokes, `no` if
  never.)

### 3.6 A standard run

Used by T5-T9 and T13. EXTRA is the probe to add (`scene.probe`,
`screens.probe` or `storewatch.probe`); DIR holds the composed probe and any
site files it names.

```
python3 tools/re/explore.py probe --waits $KB/waits.tsv --stop-at S > DIR/run.probe
cat EXTRA >> DIR/run.probe
python3 tools/re/rerun.py --kb $KB --a2run $A2 --keys PKEYS $IMG REC -- \
  --probe=DIR/run.probe --probe-out=DIR/OUT.txt
```

For a recording REC: PKEYS = `$PK/REC.pkeys`, S = its last stamp + 1. For a
path: PKEYS and S from `explore.py keys` (3.2), REC = the root's recording. The
explore probe declares counters `polls` and `n`; EXTRA may read `polls` and
must not declare either.

## 4. Tasks

### T0 (coordinator): preparation

0. The user copies `p3-work` and `p4-work` to `$ROOT` on this machine before
   the run and pulls the branch that holds this plan. Set `$ROOT`; check that
   `$ROOT/p3-work`, `$ROOT/p4-work` and `$ROOT/EOS_Crack` exist and that
   `git log -1` shows the commit that has this plan. If not, stop and ask.
1. Build `cmake-build-debug` and `cmake-build-release`; `$WORK`, `$WT`.
   The build must be from the checked-out commit, not an older one.
1a. Absolute paths from the other user. The copied directories were written
   under another home directory. Find the paths:
   `grep -rIhoE '/home/[a-z]+/' $ROOT/p3-work $ROOT/p4-work | sort | uniq -c`
   (changed after the review, 2026-12-18: the first form,
   `grep -rIn /home/ ... | grep -v "$ROOT"`, prints nothing, because each hit
   line starts with its own file name, which is under `$ROOT`; list the files
   with `grep -rIl /home/OLDUSER ...`), and the same for `$ROOT/p6-work $ROOT/p7-work` (only to see; P8 reads
   neither). `p4-work/work` holds the images, so also run
   `grep -rIl /home/ $ROOT/p4-work/work | head` for text files among the
   images. Remove every hit that is not your own `$ROOT`: for
   a text file, `sed -i "s#/home/OLDUSER/eos#$ROOT#g" FILE` (OLDUSER is the name in the
   hit); if a hit is in a
   binary file (a state or an image), do not edit it, do step 2 instead for
   that directory. Run the grep again: the output must be empty of other
   users' paths. Report the files you changed.
2. If `$ROOT/p4-work/work` has 436 images and 435 `.acc` files, point
   `$IMGDIR` there (`ln -s $ROOT/p4-work/work $WORK/img-work`, `$IMGDIR=$WORK/img-work`). Otherwise
   `KB/analysis/make-images.sh $WORK/img` with `$IMGDIR=$WORK/img/work` (it reads `EOS_DISK_DIR`; set it to
   `$ROOT/EOS_Crack`); check 436 images, 435 with `.acc` (`I68cd04b8` has
   none, as in P7). Check one image: `a2run` runs it for 100 frames with the
   same screen hash as the one `make-images.sh` makes (build one in
   `$WORK/t0` and compare); if the hashes differ, use the rebuilt images.
   (Changed after the review, 2026-12-18: `make-images.sh` now stops with "a
   recording used by images.tsv is not in recordings.tsv", because P6 added
   explored runs (`f-`, `x-`, `s-`) to `images.tsv`. To check one image, run
   one recording to a frame of `images.tsv` with `--snapshot-frames` and
   `--access-map`, then `images.py build`, and compare the `.ram` and `.lc`
   files with `cmp`; that is how T0 checked `Ia9af33bf`.)
3. After wave 1: rebuild `cmake-build-release` with T1 merged.

### T1 (sonnet): probe atoms `frame` and `cycles`

**Reads:** `docs/probes.md` (Atoms, Name resolution, Dump format, Execution
status); `lib/a2host/probe_parse.c`, `probe_internal.h`, `probe_vm.c`; in
`lib/a2host/a2host.c` the frame counter and the snapshot code; `tests/probe/`
(two `.probe`/`.expected` pairs, to see the form); in `tests/run-tests.sh` the
`probe_dump_test` part.

1. Add the atoms as 3.1 says.
2. Write `tests/probe-atoms-test.sh` (add it to `run-tests.sh`): on
   `dsk/dos33.dsk`, a probe in the keyboard wait loop (it runs many times a
   frame) prints `frame` and `cycles`; check that `frame` never decreases and
   steps by 1, that `cycles` grows by the host's cycles per frame from one
   frame to the next, and the snapshot rule of 3.1 (a store the probe sees with
   frame F is in the snapshot after F, not in the one after F-1; choose the
   store and the address yourself and say which). A shadowing case
   (`counter frame`) and an assignment error case.
3. Document both atoms in `docs/probes.md` (Atoms, and the reserved/shadowing
   text), and in the guide's bullet list.

Checks: the new test; `bash tests/save-restore-test.sh $B`.

**Commit:** the C files, `docs/probes.md`, the test, `run-tests.sh`, the
guide; `a2host: probe atoms frame and cycles (P8 T1)`.

### T2 (haiku): `explore.py keys`

**Reads:** `tools/re/explore.py` (`HEADER`, `read_pkeys`, `write_keys`,
`cmd_root`, `cmd_path`, the `run` loop where `stop_at` is set);
`tests/re-explore-test.sh`.

1. Add the subcommand `keys` as 3.2 says; put the stamp rule of 3.2 in its
   help and the module docstring.
2. In `tests/re-explore-test.sh`: for the deepest node that the test already
   reaches, `explore.py keys` with the root's `.pkeys` and count and the
   node's key path gives the same header and first K lines as `explore.py
   path`, the same key values in the same order after them, stamps P0 + 1 + 2i
   and `stop` P0 + 2n. Also `--polls`, `-` and the two exit-2 cases.
   (Changed after the review, 2026-12-18: `path` stamps each key from the
   parent's recorded poll count, about 1,000 polls apart, so its key lines
   cannot equal the compact 2-per-key replay of 3.2.)
3. Add the bullet to the guide.

Checks: `bash tests/re-explore-test.sh $B`.

**Commit:** `explore.py`, the test, the guide;
`re: explore.py keys, key file for a root and a path (P8 T2)`.

### T3 (haiku): `storewatch.py`

**Reads:** section 3.3; `KB/analysis/store_writers.py` (how it walks images,
`X` flags and banks); `tools/re/op6502.py` and `tools/re/images.py` (only the
functions `store_writers.py` calls); `docs/probes.md` (`install`,
site-list files, Limits); `tests/re-iosites-test.sh` (how it makes images of
`dos33.dsk`).

1. Write `tools/re/storewatch.py` as 3.3 says.
2. Write `tests/re-storewatch-test.sh` (add it to `run-tests.sh`): (a) a
   synthetic image with one site of each family and one out-of-range `abs`
   store; compare the site files and the probe text with expected text;
   (b) images of `dos33.dsk` (frames 300) and range `0400-07FF`: the probe
   compiles (`--probe-dump`), a run prints `W` lines, every `ea` is in the
   range, and `summary` of two runs is identical; (c) exit 2 when sites exceed
   the limit (use a fake limit option only if the code has one; otherwise
   leave this case out and say so).
3. Add the bullet to the guide.

Checks: the new test.

**Commit:** `storewatch.py`, the test, `run-tests.sh`, the guide;
`re: storewatch.py, probes on store instructions (P8 T3)`.

### T4 (haiku): `scenelog.py`

**Reads:** section 3.4 and the `drawops.tsv` format in 3.5; `tools/re/kb.py`
(`read_tsv`).

1. Write `tools/re/scenelog.py` with `decode`, `scenes` and `segment` as 3.4
   says.
2. Write `tests/re-scenelog-test.sh` (add it to `run-tests.sh`): a spec with
   one row of each type and kind; a log with every line kind, an op not in the
   spec, a string with `"`, `\`, a high-bit byte and len 45, two runs that share
   a segment; compare `decode`, `scenes` and `segment` with expected text;
   `scenes` twice gives the same bytes.
3. Add the bullet to the guide.

Checks: the new test.

**Commit:** `scenelog.py`, the test, `run-tests.sh`, the guide;
`re: scenelog.py, scene logs and scenes (P8 T4)`.

### T5 (sonnet): `drawops.tsv` and `scene.probe`

**Reads:** sections 3.4, 3.5 (`drawops.tsv`), 3.6; `KB/ops.tsv`;
`KB/notes/bytecode.md` sections 1, 2, 4, 5, 7; `KB/notes/screens.md`
section 1; `KB/analysis/interp-read.probe`, `interp-trace.probe`;
`view.py dis --help`, `scenelog.py --help`.

Facts: the op call site is `$9337` (guard `20 7A 93` at `$9337`, `98` at
`$933A`), the op at `peek16($E0)`, depth `peek8($36)`; the text core is `$9FA4`
(guard `84 5E 88`), string at `peek16($58)`, x = `peek8($5A)*2 + peek8($5B)`, y
= `peek8($5C)`; the select site is `$98F3` as in `interp-read.probe`.

1. Write `KB/drawops.tsv`: every op of `ops.tsv` class `draw`, `text`, `menu`
   or `control`; the number ops that print (1A, 1B, 1D, 1E, 3D); 06 (`sound`);
   any other op that draws or chooses a screen, with the reason in `comment`.
   Not the calculator ops 28-2F. Arguments from the `ops.tsv` comment; where it
   does not give them, read the routine (`view.py dis`) and say so in
   `evidence`. Screen ops: `arg:x8` (49: two arguments).
2. Check: for every row, the sizes of `args` sum to `len_min` - 1 (count the
   rows that do not; 0 expected; op 08 has no length: `args` `-`).
3. Write `KB/analysis/scene.probe`: `O` lines (3.4) at `$9337` for the ops of
   `drawops.tsv` only; `T` lines at `$9FA4`; `S` lines at `$98F3`; all with the
   guards above, `polls`, `frame`, `cycles`.
4. Run it as 3.6 says on `eos_menu_2` with S = the stamp of key line 100 + 1,
   decode with `scenelog.py decode`; report the line counts by tag, the ops
   dropped (0 expected), and the first 30 decoded rows.
5. Run `eos` (S = last stamp + 1) twice, with and without `scene.probe`, both
   with `--hash-frames`; the two hash files must be identical.
6. Write `KB/notes/presentation.md` sections 1 (the scene log: lines, how to
   run, what a scene is) and 2 (the draw calls by kind, and the state they use:
   colours from 00 in `$54/$55`, the text position from 16/17). Add a
   `drawops.tsv` section to `KB/README.md`.

**Commit:** `drawops.tsv`, `scene.probe`, `presentation.md`, `README.md`;
`eos: draw calls and the scene probe (P8 T5)`.

### T6 (haiku): who writes the screen outside the draw ops

**Reads:** section 3.6; `storewatch.py --help`; `KB/ops.tsv` (columns `op`,
`class`).

1. Build the condition: `L` = the ops of `ops.tsv` with class `draw`, `text`
   or `number`; WHEN = `d == 0 || (o != $00 && o != $01 && ...)` over `L`.
2. `storewatch.py probe --work $IMGDIR --out $WORK/t6 --range 2000-3FFF
   --range 0400-07FF --let d=peek8($36) --let o=peek8(peek16($E0)) --show d
   --show o --when "WHEN"`. Report the site counts. Run it twice; the outputs
   must be identical.
3. Run the 8 recordings as 3.6 says with EXTRA = `$WORK/t6/storewatch.probe`
   and DIR = `$WORK/t6` (one probe file per recording, all in `$WORK/t6`).
   After the first, if its output is over 1 GB, stop and report.
4. `storewatch.py summary --show d --show o $WORK/t6/*.txt >
   $WORK/t6/writers.tsv`. Report: rows, total count, rows with `d` = 0, and the
   20 rows with the largest count.

**Commit:** nothing (outputs in `$WORK/t6`).

### T7 (sonnet): routes to the screens never drawn

**Reads:** sections 3.2, 3.5 (`scene-paths.tsv`), 3.6; `KB/notes/screens.md`
sections 1-3, 5; `KB/notes/explore.md` sections 3, 5; `KB/explore-roots.tsv`;
`KB/forces.tsv`; `KB/keys.tsv`; `KB/oplists.tsv` (rows whose `ops` holds a
target); `KB/analysis/screens.probe`; `view.py dis --help`,
`kbquery.py --help`, `explore.py keys --help`, `statefile.py poke --help`.

Targets: 33, 34, 49, 61, 68, 69, 70, 71, 72, 73, 76, 77.

1. For each target, find what runs it: a slot handler, a patched op byte
   (screens.md section 1: 34 patches from `$AD96`), or a list in
   `oplists.tsv`. Read that code in an image of `$IMGDIR`.
2. Find a route from a root of `explore-roots.tsv`: a key path (test it as 3.6
   says with EXTRA = `screens.probe`: the run's last screen line must be
   `D <target> 00`, or an `S` line with the target for 33, 34 and 61), or a
   poke at the root when the code shows the screen needs a state no short path
   reaches (as `forces.tsv` does for the last quarter). Use a state root only
   through `explore.py root` and `statefile.py poke`.
3. Write `KB/scene-paths.tsv` (3.5), one row per target reached, `observed`
   with the run command. Write `KB/notes/scene-paths.md`: per target, what runs
   it, the route or why none was found (`inferred` from code, or
   `hypothesis`).
4. Stop rule: give at most about a fifth of your effort to any one target. If
   the View items (69-77) share one cause that blocks them, write it down and
   stop on those.

**Commit:** `scene-paths.tsv`, `notes/scene-paths.md`;
`eos: routes to the screens never drawn (P8 T7)`.

### T8 (sonnet): drawing outside the bytecode; sound

**Reads:** `$WORK/t6/writers.tsv` and T6's report; `KB/notes/presentation.md`;
`KB/analysis/scene.probe`; `KB/routines.tsv` (rows whose `ram` matches a
writer); `KB/notes/data.md` sections 3.1, 3.2, 4.6; `KB/notes/screens.md`
section 4; `KB/iosites.tsv` (kind `speaker`); `KB/notes/subsystems.md`
section 2.3; `view.py dis --help`, `kbquery.py --help`.

1. Group the rows of `writers.tsv` by routine. For each group decide: drawing
   that the `O` and `T` lines do not show (title or start-up picture, the
   television question on the text page, a screen routine writing the screen
   itself), or not drawing (a buffer, a disk read into the screen area later
   shown by an op, data). Every row gets one of the two, with the reason.
2. For each drawing group, choose the entry point and its arguments, and add
   an `H` hook (3.4) to `scene.probe` with a guard of the code bytes.
3. Sound: add an `H` hook for the television-question tune (`$46FE-$4717`,
   the wave tables at `$4700-$4900`) with what selects the notes. Op 06 is
   already an `O` line.
4. Check: run 3.6 on `eos` (whole) and on `eos_menu_2` to key 100; every new
   hook prints at least once, or say why it cannot in these runs. Redo T5 step 5
   (hash files identical with the probe).
5. Write `presentation.md` sections 3 (drawing outside the bytecode: a table of
   the writer groups, decision, hook) and 4 (sound).

**Commit:** `scene.probe`, `presentation.md`;
`eos: hooks outside the bytecode, sound (P8 T8)`.

### T9 (haiku): scene runs and `scenes.tsv`

**Reads:** sections 3.2, 3.4, 3.5, 3.6; `KB/explore-roots.tsv`;
`KB/explore.tsv`; `KB/scene-paths.tsv`; `KB/recordings.tsv`;
`scenelog.py --help`, `explore.py keys --help`, `explore.py root --help`,
`statefile.py poke --help`.

1. Recordings: the 8 of `recordings.tsv` that have a `.pkeys` in `$PK`, as 3.6
   says, with EXTRA = `KB/analysis/scene.probe`; output `$WORK/t9/raw/REC.txt`.
2. Explore paths: the rows of `explore.tsv` with set `x` or `s` whose path is not
   a prefix (`path + "."`) of another row's path of the same set and root (457
   expected; stop if not). Id `<set>-<root>-<run>`. Root row from
   `explore-roots.tsv` (recording, count); key file from `explore.py keys`;
   `-j 8`. First run `x-m06-761` alone: its log must have an `O` line of op 36
   with argument 00 after its last `C` line; stop if not.
3. `scene-paths.tsv` rows: `pokes` `-` as step 2. With pokes: `explore.py root
   $WORK/t9/roots ID --pkeys ... --count ... -- <a2run args of rerun.py
   --dry-run, without --frames, --key-file and the probe options>`, then
   `statefile.py poke`, then the run with `--restore=STATE` and the key file of
   `explore.py keys --polls P0` (P0 from the root's `roots.tsv` `stop`).
   Check each row: its target appears in the run's last segment; count those
   that do not. (Changed after the review, 2026-12-18, from T7's results:
   33 and 34 are never drawn with argument 0: they appear as a `select` row
   with `op=33` or `op=34` and as the handler call `33 01` or `34 01`; 49 appears as `49 01` (op 49 with argument 1), never `49 00`;
   70-73 draw their sub-screen (35, 36, 37, 38) after the target in the same
   segment. Only `t7-49` has pokes: root `eos_menu_0` count 212, bytes in
   language-card bank 1 of `$D000`.)
4. Decode every raw log to `$WORK/t9/dec/<id>.tsv` (report the dropped-op
   counts). `scenelog.py scenes --spec KB/drawops.tsv` with the recordings in
   `recordings.tsv` order, then the paths sorted by id, then `scene-paths.tsv`
   ids: write `KB/scenes.tsv`. Run it again: identical. If the file is over
   20 MB, stop and report.
5. Report: runs by kind, failures, `scenes.tsv` rows, and for each of the 44
   screen ops (`ops.tsv` class `menu` named `screen_*`, and 39) the number of
   rows whose `screen` names it; list the ops with none.
6. Add `scenes.tsv` and `scene-paths.tsv` sections to `KB/README.md`.

**Commit:** `scenes.tsv`, `README.md`; `eos: scene runs (P8 T9)`.

### T10-T12 (sonnet): the screen catalogue

One task per group. Each writes `KB/notes/scenes-<group>.md` and nothing else.

| Task | Group | Screen ops |
| --- | --- | --- |
| T10 | `start` (start, turn, top bar, View) | 30 31 33 34 39 3A 3B 49 57 5B 5C 61 68 69 6F 70 71 72 73 76 77 |
| T11 | `construction` | 35 37 40 41 42 44 45 47 48 |
| T12 | `activities` (activities, finance) | 36 38 50 51 52 53 56 64 65 66 6A 6B 6C 6E |

(Added after the review, 2026-12-18, from T9: op 39 is kind `draw` in
`drawops.tsv` (`menu_bar`), so no `screen` column names it; choose its scene
from the `calls` column (`menu_bar`, 473 rows). Ops 38, 42, 44 and 49 are
never a row's `screen` either, because another screen comes first in their
segments; choose them from `screens` (10, 12, 2 and 1 rows).)

**Reads:** sections 3.4 and 3.5 (`screens.tsv`); the rows of `KB/scenes.tsv`
whose `screens` holds one of the group's ops; `scenelog.py segment` output for
the scenes chosen (from `$WORK/t9/dec`); `KB/drawops.tsv`;
`KB/notes/presentation.md`; `KB/keys.tsv` rows of the group;
`KB/notes/screens.md` sections 1, 2; `KB/notes/subsystems.md` section 5.1
rows of the group; `KB/notes/scene-paths.md` (T10 only); `KB/vars.tsv` (to
name the values shown); `view.py dis --help`.

1. Per screen op, choose a representative scene: the first row whose `screen`
   is `<op> 00`, else one whose `screens` holds the op. Read its segment, and
   the segments before it in the same run back to the last full-screen fill,
   when the screen keeps earlier drawing (the top bar, panels).
2. Write one section per screen: what it draws, in order and in draw-call
   terms (frames, fills, texts with positions, pictures, icons; which values
   are shown and from which variable); its slots and where each selection goes
   (from `keys.tsv`, the `select` rows and the next scene in the run); its
   sounds. Mark each statement `observed` (in a log) or `inferred` (from code).
   A screen not reached: describe it from its draw list in code, `inferred`,
   and say so.
3. End the note with a section "Rows for screens.tsv": a TSV block with the
   3.5 header and one row per screen op of the group.

**Commit:** the note; `eos: screens, <group> (P8 T1x)`.

### T13 (sonnet): hand check, scenes against pictures

**Reads:** sections 3.4, 3.6; `KB/scenes.tsv`; the decoded logs of the chosen
runs in `$WORK/t9/dec`; `KB/drawops.tsv`; `KB/notes/presentation.md`
sections 1, 2; `view.py hgr --help`.

1. Eligible: rows with `screen` not `-`, `next_frame` not `-` and `next_frame -
   last_frame >= 2`. Take 10 with `random.Random(11).sample` over the eligible
   rows sorted by `sig`.
2. For each: rerun its run as 3.6 does in T9, adding `--snapshot-frames` (one
   line, `next_frame - 1`) and `--snapshot-dir`; `view.py hgr --image
   <dir>/<frame 8 digits> --addr 2000 --out <sig>.png --scale 2`. Look at the
   picture.
3. A scene is **wrong** if a text of the segment is not on the picture at
   about its x, y; a call of the segment draws something the picture does not
   show; or something on the picture is drawn by no call of that run since the
   last full-screen fill. Note each finding.
4. Write `KB/notes/scenes-check.md`: the command, the 10 sigs, per scene
   right or wrong with the reason, the count. Limit: at most 1 of 10 wrong. If
   2 or more, say which calls or hooks are missing.

**Commit:** the note; `eos: hand check of scenes (P8 T13)`.

### T14 (haiku): merge `screens.tsv`

**Reads:** the "Rows for screens.tsv" sections of `scenes-start.md`,
`scenes-construction.md`, `scenes-activities.md`; `KB/ops.tsv`; section 3.5.

1. Write `KB/screens.tsv`: the three blocks, sorted by `op`. Check 44 rows,
   one per op of T9 step 5's list, no duplicates; every row has `confidence`
   and `evidence`; every `scene` that is not `-` is a `sig` of `scenes.tsv`.
   Stop and report any failure.
2. Report counts by `reached` and by `confidence`.
3. Add a `screens.tsv` section to `KB/README.md`.

**Commit:** `screens.tsv`, `README.md`; `eos: screen catalogue (P8 T14)`.

### T15 (haiku): close P8

**Reads:** the reports of T1-T14 (from the coordinator); this plan's section 5;
the P8 section of the parent plan.

1. Check each exit criterion and write section 7 (Results) of this plan: met
   or not, with the numbers; commits by task; what differed from the plan.
2. Parent plan: under "### P8", a "Done (date)" line and 3-5 bullets of
   results, as P7 has.

**Commit:** the two plans; `docs: close P8 (P8 T15)`.

## 5. Exit criteria

1. `run-tests.sh` prints `Success!` after every wave; `probe-atoms-test.sh`,
   `re-storewatch-test.sh`, `re-scenelog-test.sh` and `re-explore-test.sh` pass.
2. `check-disks.sh` prints three `OK` lines.
3. Deterministic: `storewatch.py probe` twice (T6) and `scenelog.py scenes`
   twice (T9) give identical files; `--hash-frames` of `eos` is the same with
   and without `scene.probe` (T5, T8).
4. `drawops.tsv`: every op of the T5 step 1 rule has a row; 0 rows whose
   argument sizes differ from `len_min` - 1.
5. Every row of `writers.tsv` (T6) is decided in `presentation.md` section 3
   (drawing, hooked; or not drawing); 0 undecided.
6. Sound: op 06 and the tune each appear in the scene logs (counts reported).
7. Each of the 44 screen ops has a `screens.tsv` row; the number with
   `reached` = `no` is reported, and each of those has its reason in
   `scene-paths.md`.
8. Hand check: at most 1 of 10 scenes wrong (T13).
9. `git diff 607cf01..HEAD -- tools tests lib include | grep '^+' | grep -niE
   'eos|d1_boot|archive|mission'` prints nothing.

## 6. Not in P8

* **A renderer from the log.** Redrawing a scene from its calls and comparing
  pixels would check every call, but needs the font, the icon and picture
  tables and the fill rules in code. P9 builds the presentation layer; the
  check here is T13.
* **The scene probe on generated C.** `cycles` differs there (per block) and
  the install sites are not block heads (`docs/probes.md`); P8 logs in
  `a2run` only.
* **Using the explored images** (36,000) in `p6-work` and `access.tsv`. They
  are on the run machine but may be from another build. The scene runs replay
  the paths from power-on; no task needs the images.
  `storewatch.py` sites come from the recording images only, so a store that
  runs only in explored states is not watched (T8 says if a hooked routine
  shows signs of one).
* **Text on the text page as a scene.** The television question is the only
  text-mode screen; T8 hooks it, it is not catalogued as a screen op.
  (Changed after the review, 2026-12-18: the television question is drawn on
  hi-res, see section 0; the only text-page drawing is at start-up, hooked by
  T8 as `lrclr`, `lrcopy` and `txtclr`.)
* **`apple2tc --labels`**: still P9 (moved there by P7).
* **The platform interface of P9.3.** The draw-call names of `drawops.tsv`
  are a start for it; designing the interface is P9's.

## 7. Results (2026-12-18: T0-T15)

P8 was completed on the second machine. Runs and waves used the coordinator's
reported results; T11-T14 were integrated separately, and T15 closes the
plans.

### Commits

| Task | Commit | Files |
| --- | --- | --- |
| T1 | `d00503e` | probe atoms in `lib/a2host`, `docs/probes.md`, `tests/probe-atoms-test.sh` |
| T3 | `c8fa868` | `tools/re/storewatch.py`, `tests/re-storewatch-test.sh` |
| plan | `6930e7f` | T2 step 2 changed (below) |
| T2 | `9ce5260` | `explore.py keys`, `tests/re-explore-test.sh` |
| T4 | `a8a5578` | `tools/re/scenelog.py`, `tests/re-scenelog-test.sh` |
| T5 | `daef927` | `drawops.tsv`, `analysis/scene.probe`, `notes/presentation.md` 1-2 |
| T8 | `a19d523` | `scene.probe` hooks, `presentation.md` 3-4 |
| T7 | `e0add3f` | `scene-paths.tsv`, `notes/scene-paths.md` |
| T9 | `44d9169` | `scenes.tsv`, `README.md` |
| T10 | `406f93d` | `notes/scenes-start.md` |
| T11 | `745117e` | `notes/scenes-construction.md` |
| T12 | `3ade76b` | `notes/scenes-activities.md` |
| T13 | `53b9367` | `notes/scenes-check.md` |
| T14 | `be9c1d2` | final `screens.tsv` and README section |
| T15 | closeout | this plan and the P8 parent entry |

T6 commits nothing; its outputs are in `$WORK/t6` (`writers.tsv`, the 8 run
logs, `storewatch.probe`).

### By task

* **T0.** 26 text files in `p3-work` and `p4-work` held the other machine's `$ROOT`;
  replaced with `$ROOT`, none left. No binary file and no file among the images
  held a home path. `p6-work` and `p7-work` still hold 64 and 56 (not read by
  P8). `p4-work/work`: 436 images, 435 `.acc`; `$IMGDIR` links there. Image
  `Ia9af33bf` (`eos` frame 39) rebuilt from a fresh run: `.ram` and `.lc`
  identical. Two steps did not work as written (step 1a's grep, and
  `make-images.sh`); both are noted in T0.
* **T1.** `frame` and `cycles` are two more register entries (read-only,
  shadowed like registers). Test on `dos33.dsk` at `$FD1B`: `frame` steps by 1;
  `cycles` steps by 17,050 per frame within the 15-cycle loop; the snapshot rule
  holds for frames 800-839 (`peek16($4E)`, stored by `INC $4E`). After
  `--restore`, `frame` restarts at 0 (it is not in the state) and `cycles`
  continues from the state.
* **T2.** As 3.2. Its first test failed by design: `explore.py path` stamps
  keys from recorded poll counts (about 1,000 apart), so its key lines cannot
  equal the 2-per-key replay. Step 2 was changed (with the user's agreement)
  to compare header, copied lines, key order and the stamp rule.
* **T3.** As 3.3. On the EOS images with ranges `2000-3FFF`, `0400-07FF`: 70
  sites (abs 5, absx 10, absy 2, indy 48, indx 5). The limit case is tested
  without a fake option (8,192 accepted, 8,193 exit 2).
* **T4.** As 3.4. Three fixes after review: the `C` line's pc is hex (the
  explore probe prints `%04X`); `select` rows are not in `slots`; the screen
  argument is 2-digit hex (`36 00`).
* **T5.** `drawops.tsv`: 85 rows (screen 44, draw 14, text 14, number 5,
  control 5, slot 2, sound 1); 0 rows whose argument sizes differ from
  `len_min` - 1; extra rows 43, 5A, 6D with reasons. Op 60 (`init_screens`,
  class control) was missing at first and was added after review.
  `eos_menu_2` to key 100: 3,456 `O`, 411 `T`, 69 `S`, 100 `C`; 0 ops dropped.
  `eos`: `--hash-frames` identical with and without the probe (14,801 lines).
* **T6.** 40 ops in the condition. Two `probe` runs identical. The 8
  recordings ran to their last key + 1 (logs 5-6 MB each; the explore probe
  prints one `C` line fewer than the key lines, the last key falls at the
  stop). `writers.tsv`: 40 rows, 2,692,080 stores, 22 rows with `d` = 0
  (1,612,288 stores).
* **T8.** The 40 writer rows form 10 groups, all decided (`presentation.md`
  section 3). Drawing, hooked: `tpic` (title picture read by RWTS straight to
  `$2000-$3FFF`, 64 sectors), `ttl` (title animation `$4188`, 228 lines),
  `lrclr`, `lrcopy` (start-up lo-res clear and picture), `txtclr` (text clear).
  Not drawing: the copy-protection check, the disk nibble buffer at `$0700`
  (`$08FC`, `$0966`), a table at `$0600`, op 10's copy into `$0400-$05FF`
  (hypothesis), stores through `($58),Y` at `$EE9D`/`$EEA3` (120 each, weak).
  Sound: `tune` at `$46FE` prints on each note change of the two voices (2
  lines on `eos`, 7 on `eos_menu_2`); op 06 is an `O` line. Every hook printed
  in `eos` or `eos_menu_2`; `eos` hash files identical with the probe. The
  premise that the television question is on the text page was wrong
  (section 0).
* **T7.** All 12 targets reached (`scene-paths.tsv`, 12 rows, `observed`).
  From `eos_menu_6` count 12, no pokes: 33 (`13.13.87.75.13`), 34
  (`...75.75.13`, the View menu, op byte from the table at `$AD96`), and the
  View cells 61, 69-73, 76, 77 (M n times, Return); 68 by an 11-key path
  through screen 38's "Advertise" row. 49 only with a state root
  (`eos_menu_0` count 212, three pokes in bank 1 of `$D000`, path `13.87.13`),
  where it runs as `49 01`; no recording runs op 49, and a natural route needs
  a cargo module in an advanced station (not tried). Coordinator check: the
  route to 77, replayed independently, ends `D 77 00`.

* **T9.** Runs: 8 recordings, 457 explore paths (321 `x`, 136 `s`, as
  expected), 12 `scene-paths.tsv` rows; 0 failures, 0 dropped ops. Gate
  `x-m06-761`: `screen_36 a=00` after its last key. `t7-49`: root built with
  `explore.py root --max-frames 500000` (the default 6,000 frames is too few
  for 212 keys of `eos_menu_0`), P0 = 417615. All 12 targets in the last
  segment (33 and 34 as `xx 01` and a selection, by design). `scenes.tsv`:
  945 rows from 76,213 segments, 613 KB; twice identical. Rows whose
  `screen` names each screen op: all but 38, 42, 44, 49 and 39 have at least
  one; 38, 42, 44, 49 appear in `screens` (10, 12, 2, 1 rows) and 39 is kind
  `draw` (473 rows call it). In the 478 decoded logs: `tone` (op 06) 10,017
  rows in 453 logs, `tune` 3,214 rows in all 477 runs; the start-up hooks
  print in every run (`tpic` 64, `ttl` 228, `lrclr` 1, `lrcopy` 3, `txtclr` 1
  per run).

* **T10.** `notes/scenes-start.md`: 21 screens, 21 rows for `screens.tsv`
  (12 columns each; every `scene` is a `sig` of `scenes.tsv`). `reached`: rec
  11, path 9 (34, 61, 68, 70-73, 76, 77), forced 1 (49); confidence observed
  20, inferred 1 (49). 69 counts as `rec` because it runs as `69 02` in six
  recordings, never `69 00`. Findings: op 49 draws nothing itself; it ends in
  message screen 48 or in 47 (code `$E10F-$E2D0` of `Ic15f17bb`); in `t7-49`
  it shows "Couldn't find that station in orbit". Op 3A: for a typed player
  the logs show `57 02` then `31 00` (163 times), not the "redraw 3A 00" of
  `keys.tsv`. Op 61's exit to `3A 00` is now observed (`x-m00-2798` seg 22;
  `keys.tsv` still says inferred). `6F 00` draws two different texts (the EOS
  Central letter at game start; "MISSION PROFILE" from the View menu); the
  flag that chooses is not found. Op 39 prints the title itself for `n` =
  02-05. The selection tone on 31 depends on the slot (d2 112, 128, 144 for
  slots 7, 8, 9). No `select` was observed on the slots of 68, 70-73, 76, 77.
  Scene choices off the literal rule: 39 (`ceec56ceea0c`, it holds both
  `n=00` and `n=01`) and 5C (its first `5C 00` scene draws only the archive
  disk prompt; the next segment, `3a957cdeca4f`, is described too).
* **T11.** Added 9 construction screen rows, all 12-column:
  35, 37, 40, 41, 42, 44, 45, 47 and 48.
* **T12.** Added 14 activities and finance screen rows, all 12-column:
  36, 38, 50, 51, 52, 53, 56, 64, 65, 66, 6A, 6B, 6C, 6E.
* **T13.** Checked a fixed 10-row sample of 455 eligible rows; the hand
  check found 1 wrong out of 10. The wrong row was the Wait scene, whose text
  was overwritten before the snapshot. This is within the stated limit.
* **T14.** Finalized `screens.tsv`: 44 rows, 44 unique ops, all 12 columns,
  and every non-dash scene valid. Reached was rec 28, path 15 and forced 1;
  confidence was observed 43 and inferred 1. A README section describes the
  screen catalogue.
* **T15.** Recorded the final exit-criterion status and closed P8 in the parent
  plan.

### Exit criteria

1. **Met.** `run-tests.sh` reports `Success!`; `probe-atoms-test.sh`,
   `re-storewatch-test.sh`, `re-scenelog-test.sh` and `re-explore-test.sh`
   pass. The final ninja build and run-tests check completed successfully.
2. **Met.** `check-disks.sh` prints `OK d1`, `OK d2` and `OK d3`.
3. **Met.** `storewatch.py probe` is identical across two runs (T6);
   `scenelog.py scenes` is identical across two runs (T9); and
   `--hash-frames` for `eos` is identical with and without `scene.probe`
   (T5, T8; 14,801 lines).
4. **Met.** `drawops.tsv` has 85 rows and every op of the T5 step 1 rule.
   Zero rows have argument sizes that differ from `len_min - 1`.
5. **Met.** Every row of `writers.tsv` is decided in `presentation.md`
   section 3: 40 of 40 rows, with no undecided rows.
6. **Met.** The scene logs contain `tone` (op 06) 10,017 times in 453 logs
   and `tune` 3,214 times in 477 runs.
7. **Met.** `screens.tsv` has 44 rows for all 44 unique screen ops. `reached`
   = `no` for 0 rows, so there are no missing-row reasons to report.
8. **Met.** T13's fixed 10-row hand check had 1 wrong row out of 10, within
   the limit of 1 wrong out of 10.
9. **Met.** The prohibited-additions grep over `tools tests lib include`
   since `607cf01` prints nothing.
