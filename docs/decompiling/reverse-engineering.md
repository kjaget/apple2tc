# Reverse engineering an Apple II program: general guide

This guide is for understanding a program. It is not the same as
[`playbook.md`](playbook.md), which is for turning `apple2tc` output into
maintainable C. It grows as lessons are found: a lesson is written here in
general form when it is found, not afterwards. The plan that started it is the
[EOS understanding plan](../plans/2026-12-14-eos-understanding-plan.md).

## Tools are general

Every tool and every lesson must work for any Apple II disk or binary. EOS is
the first example, not the only one.

* **The split.** General tools go in `lib/a2host`, `tools/` and `tools/re/`
  for scripts. Per-game findings (labels, the load map, notes) go under
  `decoded/<game>/kb/`. Nothing game-specific is written into a tool: an
  address, slot, track or table location reaches a tool through its arguments
  or a knowledge-base file. A task that needs a game fact in code is not done
  until that fact has moved out of the code.
* **New options stay options.** Options added for reverse engineering to
  `a2run`, `a2mcp` and `apple2tc` (`--restore`, `--labels`, the reachability
  report and so on) stay optional. Each one:
  * leaves the default output byte-identical when it is not given (checked by
    the existing tests);
  * is documented in `--help` and in the tool's doc;
  * has its own test in `tests/`.
* **Lessons go in two places.** Facts about one game go in
  `decoded/<game>/kb/notes/`. Techniques and pitfalls that apply to any game
  go in this guide. A lesson is written down in general form when it is found,
  not afterwards.
* **Check generality with a second game.** When each tool is finished, run it
  once on a game that is already understood: Robotron, Snake Byte, Bolo, or a
  disk in `dsk/`. A tool that only works on one game is not finished.

## The knowledge base

Each game has a knowledge base under `decoded/<game>/kb/`, and every game uses
the same layout, created with `tools/re/kb.py init` and verified with
`tools/re/kb.py check`. The first example is
[`decoded/eos/kb/README.md`](../../decoded/eos/kb/README.md), which has the
file formats and the full rules. In short:

* A byte loaded from disk is identified by its disk coordinate (disk, track,
  sector, offset). A byte created at run time is identified by the content
  hash of its overlay and its offset.
* Every entry records where it came from (the command, recording or probe that
  reproduces it) and a confidence: `observed`, `static`, `inferred` or
  `hypothesis`.
* Tools add to the knowledge base and never overwrite it. A contradiction is
  reported for a person to resolve. A confirmed or refuted entry keeps its old
  claim in the history.
* The disk images are read-only. If a game writes to a disk, it writes to a
  copy, and each write is recorded as an observation.

## Instrumentation options and tools

Some facts are easier to ask the emulator for than to work out from the code.
These options are in `a2run`, and `a2emu` and `a2mcp` share their parser. Each
is optional: without it the output is unchanged.

* **`--disk-log=PATH`** writes one line each time the program starts reading a
  sector's data field. The first line is `# a2host disk log v1`, the second is
  the header `frame cycle drive image track sector phys` (tab-separated). `frame`
  is the frame number (the same one `--hash-frames` prints), `cycle` is for
  reference, `sector` is the DOS 3.3 logical sector and `phys` the physical one,
  and `image` is the file name of the image mounted in that drive at that moment
  (it changes with a swap key such as F8 or F9). An entry is counted when the
  head moves from outside a data field into it. Reading the same sector on the
  next revolution is a new entry. An address field read alone is not. Changing
  track, drive or image, or turning the motor off, forgets the previous
  position, so the same sector read after such a change counts again.
* **`--disk-phase=N`** (0 to 6655) starts each drive's rotation at nibble `N`
  instead of 0, at every mount, swaps included. It moves when each sector passes
  under the head, so a disk read takes a different number of cycles, but the
  bytes read are the same.
* **`--snapshot-frames=FILE --snapshot-dir=DIR`** writes machine state after
  each frame listed in `FILE` (one decimal frame per line). For frame `N` it
  writes `DIR/NNNNNNNN.ram` (64 KiB of RAM), `NNNNNNNN.lc` (language-card RAM:
  bank 1, bank 2, then the high half) and `NNNNNNNN.regs` (the registers, the
  soft switches, and the language-card state). It writes these whether or not
  `--hash-frames` is given. A listed frame that the run never reaches is
  reported on stderr.
* **`--snapshot-final`** (with `--snapshot-frames` and `--snapshot-dir`) also
  writes the snapshot files of the last frame of the run, unless that frame is
  listed. With `--access-map` its `.acc` covers the frames since the previous
  snapshot.
* **`--save-state=PATH`** writes the whole machine to `PATH` (the `.a2st` format,
  described at the top of `lib/a2host/state.c`) after the last frame of the run:
  the frame limit, a probe's `stop`, or the engine stopping. It holds RAM, the
  language card, the CPU, the IO state, both drives with their nibble data, and
  the probe counters; the sound state and the access map are not saved. It exits
  2 if a key held back by `--record-keys` is still pending, and with an engine
  that cannot save (the decompiled programs). Two runs that save at the same
  frame write identical files.
* **`--restore=PATH`** starts from such a file instead of power-on. Give the
  same disk options: it exits 2 when a drive's image hash differs, when a drive
  has a disk in one run and not the other, when the file is not a state file, and
  with `--collect`. Frame numbers start at 0 again: `--frames=N` runs N frames,
  and `--hash-frames`, `--snapshot-frames` and the disk log count from 0, so
  frame `j` after a restore at save frame `k` is frame `k+j` of the original run.
  The cycle count, disks, keyboard and probe counters continue from the file (a
  counter the script does not declare is ignored; a declared one the file lacks
  keeps its initial value and is named on stderr). Keys from `--key-file` that the
  saved run had already delivered are skipped (those stamped at or before the
  cycle count of its last delivery, which is the start of the last frame); keys
  delivered by a probe's `key` are not filtered, so give only the keys still to
  come.
* **Probe atoms `frame` and `cycles`** (`docs/probes.md`, Atoms): `frame` is the
  frame being simulated, in the numbering of `--frames` and `--snapshot-frames`,
  so a store a probe prints with `frame` F is in the snapshot after frame F;
  `cycles` is the low 32 bits of the CPU cycle counter. After `--restore`, `frame`
  counts from 0 again and `cycles` continues. Tested by `tests/probe-atoms-test.sh`.
* **`tools/re/rerun.py`** replays a recording from the knowledge base's
  `recordings.tsv`, with the disk images given on the command line and any
  extra `a2run` options after `--`. `--dry-run` prints the command. `--keys PATH`
  uses the key file at `PATH` (resolved against the current directory) in place
  of the row's key file.
* **`tools/re/checkpoint.py`** compares runs at checkpoints, the points where the
  program has accepted a key. `probe --waits FILE --mode observe|record|play
  [--dump-pages PP,...]` writes the probe script for a waits file (`poll` rows
  count or record or deliver keys, `ckpt` rows write a `C` line, eight `H` lines
  of page hashes and, with `--dump-pages`, `D` lines). `diff A B [--exclude FILE]
  [--row REC VARIANT]` compares two outputs (exit 0 when equal; `--exclude` takes
  the byte ranges a comparison leaves out). `shift KEYS --by D [--from K]` moves every stamp
  of a key file, or with `--from K` only the K-th and later key lines (counted from 1,
  host actions included), so a delay can start at one checkpoint. `summary A` counts the checkpoints of one output.
* **`tools/re/statefile.py`** reads and edits state files (`.a2st`: the magic
  `A2STATE1`, then tagged sections `INFO`, `RAM `, `LC  `, `PROB` and others, which
  are kept). `info STATE` prints the `INFO` lines, one `section TAG LENGTH` per
  section (tags without their padding spaces) and one `counter NAME VALUE` per
  probe counter. `hash STATE [--exclude FILE]...` prints 16 hex digits of SHA-256
  over the memory spaces `main` (`$0000-$BFFF`), `bank1` and `bank2` (`$D000-$DFFF`)
  and `high` (`$E000-$FFFF`), with excluded bytes zeroed. `diff A B [--exclude FILE]...`
  prints `SPACE LO HI` per run of differing bytes, then `differ N`, and exits 0 in
  both cases. `peek STATE ADDR [LEN] [--bank 1|2]` prints the bytes 16 per line.
  `poke STATE OUT ADDR=HEX... [--bank 1|2]` writes a copy with those bytes changed.
  `$C000-$CFFF` is an error, and `$D000-$DFFF` needs `--bank` (`--bank` is ignored
  elsewhere). Exclude files are the `lo hi reason confidence evidence` TSV of
  `checkpoint.py`. Memory reads come from the section copies, not from what the
  CPU would see through the language-card switches. Bad input exits 2.
* **`tools/re/explore.py`** is a fork explorer over saved states. A **root** is
  a node at depth 0: `root OUT ID --pkeys FILE --count K` runs from power-on with
  the first K key lines of a probe-stamped key file and stops at the first poll
  after the last one; `root OUT ID --state FILE` copies a state file. A **node**
  is a saved state (`OUT/states/NODE.a2st`) with its poll count. A **run** restores
  a node, delivers one key at its first poll, stops at the next poll and saves the
  state: `new` (a new node one level deeper), `dup` (a node with the same state
  hash exists), `timeout` (the stop was not reached) or `fail`. The state hash
  ignores every byte the `--exclude` files list (the `lo hi reason confidence
  evidence` TSV of `checkpoint.py`), so exclude counters and clocks or every run
  looks new. A **round** is one `run OUT --keys K,K,... --runs N` call: it expands
  unexpanded nodes below `--max-depth`, best first (the `new_code` of the run
  that made the node, then depth, then node id), until N runs are done; the keys
  of a node run in parallel (`-j`) and the output does not depend on `-j`. A
  run's `new_code` counts the code keys (`ADDR:3 bytes` of every executed
  address in its snapshots, taken every 20 frames) not seen in earlier runs.
  `OUT` holds `roots.tsv`, `nodes.tsv`, `runs.tsv`, `code.tsv`, `states/`,
  `out/RUN.txt` and, for runs with new code, `snaps/RUN/`. `path OUT NODE --dir
  DIR` writes `NODE.pkeys` and `NODE.probe` for a run from power-on that ends in
  the node's state (for a state root it says on stderr which state to restore).
  `export OUT` lists the runs with new code, `summary OUT` counts runs, nodes,
  code and rounds, `probe --waits FILE --stop-at S` prints the probe. Arguments
  after `--` go to `a2run`.
* **`explore.py keys OUT.pkeys --path K.K.K (--pkeys FILE --count K | --polls P)`** writes a probe-stamped key file for a path of decimal keys (0-257, joined by `.`; `-` for none) with no run, and prints `stop S`. With `--pkeys`, the header and the first K lines of FILE are copied and P0 is the stamp of line K plus 1 (1 when K is 0); with `--polls P`, the header is the explore header and P0 is P. Key i (from 0) gets stamp P0 + 1 + 2i, and S = P0 + 2n for n keys. For a node, the key lines and stop equal those of `explore.py path` (`tests/re-explore-test.sh`). Exit 2 for bad input.
* **`tools/re/vardiff.py --explore DIR [--exclude FILE]... [--label REGEX] [--min-changed N] --out FILE [--by-label FILE] [--frac 0.5] [--scratch-frac 0.9] [-j N]`** compares the memory spaces of each explored run's parent and node state (`runs.tsv`, skipping `timeout` rows and rows whose node is their parent, minus the excludes). `--out` writes one row per byte that changed in at least `--min-changed` runs: `space addr changed runs labels top values`, where `top` is the labels of the changed runs (count, then label) and `values` the first four `old>new@run`. A run's label is the last line of `out/RUN.txt` that matches `--label`, its fields joined by `:`, else `key:KEY`. `--by-label` writes `label runs addrs`: the bytes changed in at least `--frac` of each label's runs and in less than `--scratch-frac` of all runs, as `space:LO-HI` ranges. Sorted and deterministic; `-j` gives the same output. The labels are only as good as the regex. Exit 2 for bad input.
* **`tools/re/iosites.py`** lists the I/O accesses (`$C000-$C0FF`) of executed
  instructions. `scan --work DIR [--images FILE]` prints one row per image and
  instruction (RAM address, instruction, I/O address, kind, `r`/`w`/`rw`), from
  the `X` flags of the `.acc` files. `collect --work DIR --kb KB ID=IMAGE...`
  merges them into `KB/iosites.tsv` by disk coordinate and keeps its hand
  columns (`timing`, `comment`).
* **`tools/re/storewatch.py`** writes probes on the store instructions that can reach given RAM ranges. `probe --work DIR --out ODIR --range LO-HI [--range ...] [--let NAME=EXPR]... [--when EXPR] [--show NAME]...` reads the images in DIR (an image without `.acc` is skipped) and writes `sites-FAMILY.txt` (one address per line, for each family with sites) and `storewatch.probe`, which prints `W PC EA [shown values]` for each store into a range. A site is an address with the `X` flag that is a store opcode of a family that can reach a range: `abs` when its operand is in a range, `absx`/`absy` when operand..operand+255 meets one, `indx`/`indy` always, `zp`/`zpx`/`zpy` when a range starts below `$0100`. `summary [--show NAME]... LOG...` reads the `W` lines of probe logs and prints TSV: one row per distinct (pc, shown values) with `count`, `ea_min`, `ea_max` and `logs` (the number of logs it occurs in). Exit 2 when there are more than 8192 sites. Output is sorted and deterministic.
* **`tools/re/view.py dis`** disassembles a range of an image: `view.py dis --image
  PREFIX [--bank 1|2] --from HEX --to HEX [--symbols FILE] [--ops OPS.tsv]` prints
  one line per instruction, `AAAA F BYTES TEXT`, with `F` the `X` flag from the
  `.acc` file. `--symbols` takes `ADDR[:BANK]` and a name per line, and prints the
  name as a label and in operands. `--ops` (the `oplist.py` format) expands each
  `BRK` that holds an op list after it, with `.end` for the `$FF`; a list that does
  not decode is shown as `; list not decoded`.
* **`tools/re/routines.py`** finds the routines and the call graph of the
  images. `scan --image PREFIX [--oplists OPS.tsv] [--dispatch FILE] [--entries
  FILE] [--static]` prints, per image, the routines (`R`: entry, kinds `jsr`,
  `dispatch`, `vector`, `given`, `orphan`; bytes, hash, own tags) and their
  edges (`E`: `jsr`, `jmp`, `opr`, `op`, `list`, `r`, `w`, `rw`, `io`, `ind`),
  from the `X` flags (`--static` adds the code `reach.py` traces).
  `collect --work DIR --kb KB [-j N] ID=IMAGE...` keys each routine by the disk
  coordinate of its entry byte (a page that is a sector with at most 16 bytes
  changed at run time is placed near, by a 16-byte run of code bytes) and writes `KB/routines.tsv` (with tags closed
  over `jsr`, `jmp` and `opr` edges) and `KB/calls.tsv`; the hand columns
  (`subsys`, `confidence`, `evidence`, `comment`) are kept. `collect` first
  merges the `X` flags of pages with one identity (disk placement, else the
  SHA-256 of the page) over all images, so a routine seen in pieces in several
  images is one routine; an orphan-only entry inside another routine's body (same address, bank and instruction bytes, in any image) is merged into it; a 0-byte row beside a row with bytes is dropped. A page whose own `X` flags do not fit its bytes (an `X` opcode inside the operand of another) gives no flags of its own (counted on stderr); with `--static`, a target found only by tracing is a routine only if the `JSR` that calls it has the `X` flag, and traced code that no kept entry reaches is dropped.
* **`tools/re/loadmap.py`** works on disk logs and snapshots. Its subcommands
  are `bursts`, `snapframes`, `locate`, `apply` and `report`.
* **`tools/re/scenelog.py`** decodes a probe log (`O`, `T`, `S`, `H` and `C`
  lines) against a spec of drawing ops (`drawops.tsv`: `op name kind args`, the
  operand types `u8`, `x8`, `u16`, `a16`, `u16be`, `u32be`). `decode --spec FILE
  LOG` writes one row per call (`polls frame cycles depth call args`); `scenes --spec
  FILE RUN=DECODED ...` cuts each decoded file at its `key` rows and prints one row
  per distinct scene (its sig, screen, count, runs, frames, calls, texts, slots);
  `segment DECODED SEG` prints one segment with its key row. Unknown lines are
  counted on stderr. Output is in a fixed order and has no time stamps.

The pipeline, in order:

1. `loadmap.py bursts LOG` shows how the reads group into bursts (gaps of more
   than 60 frames).
2. `loadmap.py snapframes LOG > FRAMES` lists the frames to snapshot: two
   frames after each burst's last event, and after every 16th event of a burst.
   It refuses to print more than 2,000 frames unless `--max` is raised.
3. Run the recording twice: once with `--disk-log`, once with
   `--snapshot-frames`. Compare their `--hash-frames` outputs. They must match,
   which shows the options do not change the run.
4. `loadmap.py locate --kb DIR --recording ID --log LOG --snap SNAPDIR --out FILE
   DISK=IMAGE ...` finds, for each event, the sector's 256 bytes in the first
   snapshot at or after the event's frame: in main RAM, in language-card bank
   1 or 2, or in the high half. The output is `loads.tsv`-format rows. A
   sector found once has a location. Otherwise the row says why not (below).
5. `loadmap.py apply --kb DIR FILE ...` merges the rows into the knowledge
   base. Overlays are keyed by the set of source sectors. A conflict between two
   recordings is printed and the row is left alone. Running `apply` again with
   the same files changes nothing.
6. `loadmap.py report --kb DIR [--list-unlocated]` says, for each disk, how many
   read sectors have a location and which do not.
* **`tools/re/kbquery.py`** reads a knowledge base and writes two things. `syms
  --kb KB --image PREFIX ID=IMAGE...` writes a symbol file (`ADDR[:BANK]<tab>NAME`,
  sorted) for one memory image: the labels whose disk key has exactly one place in
  the image (a page that is a sector with at most 16 bytes changed counts), the `ram:` labels, and the `vars.tsv` names. `routine --kb KB KEY`
  writes the dossier of one routine: its `routines.tsv` row, its calls, ops, lists,
  memory accesses and callers, one item a line, tab-separated. An unknown key exits
  2. Its test is `tests/re-kbquery-test.sh`.

Lessons, in general form:

* **Ask the emulator which sector is being read; do not start by finding the
  loader's code.** The emulator builds the nibble stream from the image, so it
  knows which sector is under the head. That needs no decoding of the 6-and-2
  encoding and no knowledge of the loader. The loader's code is still wanted,
  to explain the log and the sectors it cannot locate.
* **Search RAM only for sectors that were actually read.** Many sectors repeat:
  a page of one byte value is everywhere, and disks often carry copies of the
  same data. A content search over every sector finds more than one place for
  many of them. `locate` records those as `ambiguous` instead of picking one.
* **Cycle counters wrap; use frames.** The 32-bit cycle count wraps after about
  4.3 billion cycles, roughly 250,000 frames. A long recording needs frames for
  its time stamps.
* **The data can land after the read.** A loader may copy a sector to its
  final place some frames after the disk read, or unpack it. A snapshot taken
  at the read frame can then miss the sector, and a snapshot taken much later
  can have overwritten it. Measured on one game: most sectors that were missing
  at the read frame appeared in a later snapshot, some hundreds of frames later.
  Search a window of snapshots after each read, and record the first frame
  where the bytes are found.

A sector can have no location for these reasons, and each gets its own
`evidence` value in `loads.tsv`: `uniform` (all bytes equal, so content cannot
say where it went), `absent` (not in the snapshot), `ambiguous:N` (the bytes
are in `N` places), and `no-snapshot` (no snapshot follows the read). The
knowledge base's notes say which of these each game's sectors fall into, and
why, as far as it is known.

## Exploration

Some questions need a state the program reaches only after a long sequence of
keys: a late screen, a rare event, a large balance. Exploration saves a machine
state, restores it, and runs keys from there, so each prefix of a key sequence
is run once. The tools are `a2run --save-state`, `a2run --restore`,
`statefile.py` (`hash`, `diff`, `peek`, `poke`) and `explore.py` (`root`,
`run`, `path`, `export`, `summary`). `a2mcp` has `save_state` and `load_state`
for an interactive session.

* **Save at frame boundaries.** `--save-state=PATH` writes the machine state
  after the last frame of the run. A restored run starts at that boundary:
  `--restore=PATH` starts from the saved state instead of power-on, the frame
  count starts again at 0, and the cycle count, disk state (head, motor, which
  image is in which drive) and probe counters continue. A state saved in the
  middle of a frame would not line up with the frames of the run that saved it,
  so saves are only taken at the end of a frame.
* **The probe counters are saved.** The input keys of a recording are stamped
  by the count of key-poll reads, not by cycles (see the parent plan, P5). The
  poll count is part of the machine state a key depends on, so a restored state
  without it would deliver the next key at a different point. The explorer
  keeps each node's poll count with its state file, and the key it delivers
  next is stamped at least 20 polls after that count (the rule of the P6 root
  step, `explore.py root`).
* **Deduplicate states with exclusions.** `explore.py run` hashes each new state
  (`statefile.py hash`) and treats an equal hash as a duplicate node. Before
  hashing, the bytes of each range in the exclude files are zeroed
  (`--exclude FILE`, repeatable). Use exclusions only for bytes the program
  rewrites before it reads them, such as a dispatch pointer or a drawing scratch
  byte, and write the reason and the evidence in the file. A wrong exclusion
  (a byte that the program does read) merges two different states, so the
  explorer stops at one of them and loses the coverage behind the other. It
  cannot make a result wrong; it can only lose code and screens that would
  have been found.
* **Force by poking a saved state.** A state the game cannot reach by play is
  made with `statefile.py poke STATE OUT ADDR=HEX ...`, which writes a changed
  copy of a state; `--restore` of that copy then runs as any restored state.
  Give each forced state its name, its bytes and its `observed` evidence (a run
  that shows the poke has its effect), as in the knowledge base's `forces.tsv`.
  Check each poke with `statefile.py peek` before the run.
* **Keep forced runs out of `--run-data`.** A forced run starts from a state
  that power-on play cannot reach, so `apple2tc --run-data` must get only runs
  from power-on. Forced coverage goes into the knowledge base as its own
  provenance (`explore:` rows, with the forced root's name) and is never
  written to a recording that `apple2tc` reads.

## Images, access flags and static analysis

Once the load map says where each sector went, the next questions are what the
code and data are, and what has actually run. `--access-map` records the second
and the tools in `tools/re/` answer the rest from snapshots. They are Python
3.10 with the standard library only, and the whole pipeline runs in
`tests/re-analysis-pipeline-test.sh` on a DOS 3.3 disk in `dsk/`, so the tools
can be checked without a game that is not yet understood.

### `--access-map` and the `.acc` file

`--access-map`, given with `--snapshot-frames`, writes `NNNNNNNN.acc` beside the
`.ram`, `.lc` and `.regs` files of each snapshot. It is 65,536 bytes, one flag
byte for each byte of memory. Bytes `0x0000-0xBFFF` are main RAM `$0000-$BFFF`;
bytes `0xC000-0xFFFF` are the language-card RAM bytes, in the order of the `.lc`
file (bank 1, bank 2, then the high half). The flag bits are:

| Bit | Letter | Set when |
| --- | --- | --- |
| 1 | `X` | an instruction's opcode was fetched from this byte |
| 2 | `R` | the byte was read as data by an instruction |
| 4 | `W` | the byte was written by an instruction |
| 8 | `B` | the byte is the base address of an indexed instruction (`abs,X`, `abs,Y`) that ran |

The flags cover the interval since the previous snapshot of the same run (since
power-on for the first), and are cleared after each snapshot is written.
Accesses to ROM, to the I/O range `$C000-$CFFF` and to the stack are not
recorded. The operand bytes of an instruction are not flagged; they follow from
the `X` flag and the opcode table. The option does not change the run: its frame
hashes are the same as without it.

### The pipeline, in order

1. `images.py frames LOG --frames N` chooses the snapshot frames from a disk log:
   the start, the frame before each burst of reads, points after each burst
   where memory has settled, a steady point after the last burst, periodic
   frames and the end. `--kinds` prints why each frame was chosen.
2. Run the recording twice: once with `--disk-log` and once with
   `--snapshot-frames` and `--access-map`. Their `--hash-frames` output must
   match.
3. `images.py build` turns the snapshots of one run into memory images. An image
   is keyed by a hash of its main RAM and language-card RAM, and records the
   recordings and frames that show it. A snapshot's flags are kept only where
   the byte did not change since the previous snapshot (see the lessons below).
   A second build changes nothing.
4. `reach.py` claims the bytes of the code in one image, starting from the `X`
   flags and any seeds, and follows jumps, branches and calls. `dispatch.py`
   (`indirect`, `rts`, `ptrtab`, `keys`) finds further seeds: targets of
   indirect jumps, return-address dispatch, and tables of addresses. `reach.py
   --seeds` is run again with them, up to a few rounds, until no new seed
   appears.
5. `gaps.py` scores the decodings of the unclaimed bytes by their
   cross-references. `datafind.py` finds text (`strings`) and data tables
   (`tables`).
6. `coverage.py collect` projects the image knowledge onto disk bytes, writing
   `access.tsv` and `claims.tsv` to the knowledge base. `classify` gives each
   sector a class from its claims, and `report` prints the counts per disk and
   the largest unclaimed ranges. Running `collect` and `classify` again changes
   nothing. `collect -j N` projects the images in N processes (default 1) and
   merges the results in `images.tsv` order, so the output is byte-identical to
   `-j 1`; about 0.3 s per image, so use it for the thousands of explored images.

`op6502.py` (the opcode table, checked against the assembler) confirms that
every executed opcode is legal, which tests the table against the emulator.
`provenance.py` finds where each disk sector sits in an image, by content.
`flagtrack.py` is the known-flag analysis of the next section, used by
`reach.py`.

### Lessons, in general form

* **Key memory by content when overlays move.** The same RAM range holds
  different code at different times, so a RAM address does not say which code is
  there. Identify an image by a hash of its bytes, and attach flags and claims to
  that image or to a disk byte, never to a RAM address alone.
* **A flag is valid for an image only if the bytes did not change over the
  interval.** A snapshot's flags cover everything that ran since the last
  snapshot. If a byte changed in that interval, the program may have run or read
  the earlier contents. `images.py build` keeps a flag only where the byte is
  unchanged, and drops an `X` flag, and counts it, when any byte of its
  instruction changed.
* **Handle `BRK` and inline data before tracing.** A tracer that continues past
  a `BRK`, or past a call whose following bytes are arguments, reads data as code.
  A `BRK` can be a dispatcher: the bytes after it are a list of operations ended
  by a marker, with a length that depends on the list. A fixed inline-byte count
  cannot describe such a list. `reach.py` stops at a `BRK` and records it as a
  separate row, which is the safe default. The code that the handler calls is
  then reached through its own executed flags, or through seeds written by hand
  for that handler.
* **Prefer executed bytes as seeds, and mark static claims apart.** Bytes that
  ran are code. Tracing from them is reliable while the path stays in bytes that
  ran in the same image. Tracing from table entries, or from a guess, is much less
  reliable. Give each claim its kind (`code-obs` for executed bytes, `code-static`
  for traced ones, `code-inferred` for a gap candidate with a cross-reference,
  `data-obs`, `record`, `sig` or `text`) and its evidence, so a reader can tell what was
  measured from what was guessed, and so a test can check the executed claims on
  their own.

## Finding data

Data is often easier to find than code. Text, tables and records can be found in
the bytes before the code that uses them is understood. The tools are in
`tools/re/`. Each one says in its docstring what it is for, and takes `--kb DIR`
when it reads a knowledge base. The examples in brackets are from EOS (P3, 2026-12-15).
Their measured results are in `decoded/eos/kb/notes/data.md` and
`decoded/eos/kb/notes/bytecode.md`.

* **Scan the disk first, not only RAM.** Knowledge is keyed by disk coordinate,
  and a `.dsk` image already holds the decoded sectors. Text, records and known
  tables can be found with no load map. RAM addresses are needed only to find
  references to them. `provenance.py ram --kb DIR --image PREFIX --keys FILE
  ID=IMAGE ...` turns disk coordinates into RAM addresses for one memory image,
  through any transform.

* **Text: try every encoding, then a word test.** `textfind.py scan --kb DIR
  [--min N] [--loads] ID=IMAGE ...` prints the strings it finds, in the forms
  `hi` (high-bit ASCII), `lo` (plain ASCII), `hiend` (last character high),
  `pascal` (a length byte in front), `cstr` (a `$00` terminator) and `list`
  (items with a delimiter). `textfind.py write` merges them into `strings.tsv`.
  The word test rejects characters that text does not use (`{ } | \ ^ ~ @ [ ] _ < >`
  and similar), and requires a run of three letters with a vowel, and letters in
  one case style (all upper, all lower, Capitalized or CamelCase). Short `hi`,
  `hiend` and `lo` runs also need eight characters and a space. `--loads` scans
  tracks that load downward in descending sector order, so the text is not cut at
  the wrong end. [EOS: the game text is plain low ASCII, length-prefixed or in
  `*`-terminated lists. High-bit text is only in the boot messages. The first
  word test let 12 wrong rows through in a hand check of 30; the second version
  let 2 through in a second check of 30.]

* **Search for values you know, in several encodings and scales.**
  `valsearch.py --values V1,V2,... [--enc LIST] [--scale LIST] [--max-stride N]
  [--min-match K] --kb DIR ID=IMAGE ...` searches a sequence of known values in
  `u8`, `s8`, `le16`, `be16`, `bcd` and split (low and high byte) tables, at each
  scale given, and prints the places with the stride between the first two
  values. `--min-match` allows values that are missing. [EOS: the manual's module
  costs 60.0, 30.0 and 26.0 were searched as 600, 300 and 260: big-endian 16-bit
  values at scale 1, with a stride of 64, first at `d3:01:06:5E`.]

* **Records as columns.** `records.py show --at DISK:TRACK:SECTOR:OFFSET --kb DIR
  --stride N --count M [--struct NAME] ID=IMAGE ...` prints an array of fixed-size
  records as columns, with a column profile. With `--struct` it prints one row per
  record, decoded with the layout in `structs.tsv`. `--image PREFIX --addr HHHH`
  reads a RAM snapshot instead of a disk. The stride must be from 1 to 256 bytes.
  The layouts are written by hand: `structs.tsv` (types `u8`, `s8`, `u16le`,
  `s16le`, `u16be`, `s16be`, `pstr`, `bytes`, `bits`; there is no 32-bit type, so
  a 32-bit value is two fields) and `tables.tsv` (where each array is). [EOS: the
  module records are 64 bytes. Their fields match the manual's Appendix A in
  most places; the places where they do not are in `notes/manual-differences.md`.]

* **Signature tables, with partial runs.** `sigscan.py disks --kb DIR [--out FILE]
  ID=IMAGE ...` looks for tables that are the same in many programs: the hi-res
  row addresses (high bytes `$20 $24 $28 ...`, low bytes in runs of eight), text
  row addresses, division and modulo by 7 (seven pixels to a byte), pixel masks,
  the 6-and-2 nibble tables and powers of ten. `sigscan.py image` does the same
  for one memory image. A program may store only the rows it uses, so accept a
  partial run and record its length. [EOS: the hi-res row tables are on d1 track
  `0D`: 128 high bytes, 192 low bytes, and 64 more high bytes. A search for the
  whole 192-entry high table fails.]

* **Pointer tables, only against known targets.** `tabfind.py --image PREFIX
  --reach FILE --targets FILE` looks for word and split (low and high byte) tables
  whose entries hit known targets: string starts, record starts and code starts.
  `--targets` is a TSV of address, length, kind and name. A table is accepted only
  if its entries hit targets, or if code indexes both halves with the same
  register. Two arrays that look like addresses are not enough: such a scan finds
  "tables" in zero page, on the stack and in fill bytes. Some data has no pointer
  table at all: lists are often addressed by a number. `xref.py image --image PREFIX
  --reach FILE --targets FILE` finds operands and immediate pairs that reach a
  target, and `xref.py collect --kb DIR --work DIR ID=IMAGE ...` merges them into
  `refs.tsv` with disk coordinates. [EOS: no pointer table to the text was found.
  The text is indexed by list number.]

* **Zero-page pointers.** `zpuse.py --work DIR [--images FILE] [--sites ZZ]`
  counts which zero-page bytes the executed code uses, and how, over the memory
  images that have access flags. `--sites ZZ` lists the code that uses one byte.
  The program's main pointers are the most used bytes. [EOS: `$E0` is the most
  counted byte (8,049 counts, in 367 images). It is the bytecode pointer of the
  `BRK` interpreter.]

* **Fingerprints for the sectors nothing explains.**
  `fingerprint.py --kb DIR [--only-unexplained] ID=IMAGE ...` writes one row per
  sector: its class, its claimed bytes, the entropy of the whole sector and of its
  even and odd offsets, the number of distinct values, the top byte, the share of
  each byte range, the share of legal opcodes and the longest run. Sort the
  sectors this way before reading them. Packed data has high entropy. A transform
  on every other byte shows as a gap between the even and odd entropies. A hi-res
  picture has many `$00`, `$7F`, `$80` and `$FF` bytes. `view.py hgr --addr HHHH
  --image PREFIX --out FILE.png` (or `--kb DIR --at DISK:TRACK:SECTOR` for disk
  sectors) draws 8,192 bytes as a hi-res screen, so a picture can be seen. [EOS: no
  sector had entropy above 7.5, and no packing scheme was found. Sorting by
  fingerprint and then by eye gave 20 groups (`notes/data.md`, section 3).]

* **Interpreters: measure at the dispatcher.** If the program runs bytecode through
  an interpreter, a probe where the dispatcher takes control back logs each op: its
  address, the bytes it used, and the nesting depth. The trace is a text file: the
  first line is `# interp trace v1`, then one line per op, `IP OP USED DEPTH BYTES`.
  `interp.py summary TRACE ... [--routines FILE] [--kb DIR | --instances OUT]`
  counts each op, its lengths and its flow (`next` when the next op at the same depth
  always follows, `flow` when not), and merges the result into `ops.tsv`. The
  probe is specific to the program, so it lives in the knowledge base. [EOS: 84 ops
  in seven recordings, each with one fixed length. No op moved the bytecode
  pointer, so control flow is 6502 code between the lists (`notes/bytecode.md`).]

* **Check a tool by hand.** A tool that guesses is wrong somewhere. Draw a fixed
  random sample (30 rows, with a stated seed), look at each one in the bytes, and
  write down how many are wrong and why. Keep the count with the result. Then fix the
  rule that let the wrong rows through, and draw a new sample. [EOS: the first text
  sample had 12 wrong rows in 30, and the second had 2.]

## Inline argument lists

Some programs call a dispatcher and follow the call with its arguments inline:
a trigger byte or call, then fixed-length records, then a terminator. Each
record starts with an op byte that selects a routine, and the routine's length
for that op says where the next record starts. The list is data to the
dispatcher and code to a person reading the trace, so the same bytes can look
like instructions in a static disassembly.

* **Measure the lengths at the dispatcher.** Read the routine of each op and
  note the length it leaves in a register (or the fixed count it skips), then
  check each measured length against the routines that run. A length found
  only from one recording is `observed`; a length read from code is
  `inferred`.
* **Step over lists in static tracing.** A tracer that does not know the lists
  follows record bytes as instructions and reports garbage, or stops. Step over
  a list by decoding its records with the measured lengths until the terminator,
  and continue the trace after the terminator. A list that does not decode
  (an op of unknown length, or a record that runs past the end of the data) is
  reported as such, not as code.
* **Patched arguments.** Code may store into a list just before running it (a
  selection written into an argument byte, for example). The bytes on disk are
  then not the bytes that run. Find the stores that write into the list
  (static: stores to the list's addresses; dynamic: differing bytes between
  snapshots) and record those offsets with the list, so the argument is not
  taken as a constant.
* **Keys.** A list has no single address in RAM: the same address can hold
  different lists in different snapshots. Key rows by where the bytes come from
  (the disk coordinate when there is one), and merge variants with the same
  length and op offsets into one row.

`tools/re/oplist.py` does this for a dispatcher with a trigger byte. It needs a
TSV of `op` and `len_min` (the measured lengths; `-` for an op of unknown length)
and an image (`PREFIX.ram`, `.lc`, `.acc`):

```
python3 tools/re/oplist.py scan --image PREFIX --bank 1 --ops OPS --out SCAN.tsv
python3 tools/re/oplist.py patches --image PREFIX --bank 1 --ops OPS --scan SCAN.tsv --reach REACH.tsv --out PATCH.tsv
python3 tools/re/oplist.py collect --kb KB --work WORKDIR DISK=IMAGE ...
```

`scan` finds and decodes every list after the trigger; `patches` lists the bytes
of decoded lists that a store writes; `collect` writes the rows of the knowledge
base (`oplists.tsv`) from the outputs of the earlier steps. `decode --addr`
decodes one list. `reach.py --oplists` continues static tracing after each
list. `--help` of each subcommand gives the options.

## Static tracing pitfalls

The 6502 has no branch-always instruction (the 65C02 added `BRA`), and `JMP`
takes three bytes against a branch's two. Programmers therefore wrote
unconditional jumps as conditional branches whose flag was already known. When
static tracing follows the "not taken" arm of such a branch, it decodes data
as code, and the result looks plausible because most bytes are legal opcodes.
Code that was executed is not affected: these cases only matter for the
reachable-but-never-executed blocks.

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

## Timing

A program that runs on a machine with no clock sees time only through its
input reads, and a recording that replays keys by cycle or frame can deliver
a key at a different point of the program on each run. The EOS work
(`decoded/eos/kb/notes/timing.md`) is the worked example; these are its
general lessons:

* An emulated machine with no clock source can show a program time only
  through reads of input devices; list those reads first, and then speed and
  disk rotation phase can be varied freely, if the state at the observation
  points does not change.
* Replay keys by the count of polls of the wait loop, not by cycles or
  frames: frame-aligned delivery moves a key by up to a frame, and a latch
  that holds one key loses repeats.
* A random generator that steps once per key poll makes the poll index of each
  key an input of the program; record it with the key, and record the
  generator state at each checkpoint.
* To find what writes a byte, hook every executed address and print the
  address that preceded the change; a static scan misses stores through
  pointers and copy ops.
* Classify a byte that differs between runs as generator state, a counter
  (animation, sound, display scratch) or game state before excluding it from
  a comparison; exclude only the first two, and only where the same address
  never holds other data.
* Two runs whose generator state is equal at a later checkpoint do not
  prove a reseed: look at the call counts; routines that draw a variable
  number of times let the counts meet again.

## Known pitfalls

* A key delivered as type-ahead never reaches a program that polls `$C000`
  without clearing the strobe (`docs/neptune.md`). Exploration must use
  key-press delivery.
* `CYCLES` is emitted once per basic block in generated code. A probe at an
  address that is not a block head fires in `a2run` but not in generated C
  (`docs/probes.md`). Use `@file` install sets for comparisons between the two.
* Programs that read return addresses off the stack need `--ret-addr` at
  `-O2`/`-O3`.
