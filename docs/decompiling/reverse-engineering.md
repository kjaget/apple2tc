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
