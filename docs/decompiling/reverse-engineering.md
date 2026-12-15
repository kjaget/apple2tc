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
* **`--snapshot-frames=FILE --snapshot-dir=DIR`** writes machine state after
  each frame listed in `FILE` (one decimal frame per line). For frame `N` it
  writes `DIR/NNNNNNNN.ram` (64 KiB of RAM), `NNNNNNNN.lc` (language-card RAM:
  bank 1, bank 2, then the high half) and `NNNNNNNN.regs` (the registers, the
  soft switches, and the language-card state). It writes these whether or not
  `--hash-frames` is given. A listed frame that the run never reaches is
  reported on stderr.
* **`tools/re/rerun.py`** replays a recording from the knowledge base's
  `recordings.tsv`, with the disk images given on the command line and any
  extra `a2run` options after `--`. `--dry-run` prints the command.
* **`tools/re/loadmap.py`** works on disk logs and snapshots. Its subcommands
  are `bursts`, `snapframes`, `locate`, `apply` and `report`.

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
   nothing.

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
  `data-obs`, `table` or `text`) and its evidence, so a reader can tell what was
  measured from what was guessed, and so a test can check the executed claims on
  their own.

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

## Known pitfalls

* A key delivered as type-ahead never reaches a program that polls `$C000`
  without clearing the strobe (`docs/neptune.md`). Exploration must use
  key-press delivery.
* `CYCLES` is emitted once per basic block in generated code. A probe at an
  address that is not a block head fires in `a2run` but not in generated C
  (`docs/probes.md`). Use `@file` install sets for comparisons between the two.
* Programs that read return addresses off the stack need `--ret-addr` at
  `-O2`/`-O3`.
