# Generation-aware Simple C: block-oriented dispatch implementation plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and motivation; it is not an active plan and has no outstanding work. The
> generation-aware output it describes (`--generation-local-validity`) evolved
> into the default `--simple-c`, `--ir` and `--irc1` output; the option itself was
> removed. Details that newer plans contradict are out of date. For the current
> design see the [replacement-regions](2026-12-12-replacement-regions-plan.md),
> [language-card](2026-12-12-language-card-generation-plan.md) and
> [IR and IR-C](2026-12-13-ir-generation-plan.md) plans; open work is in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

Status: **Iterations through the shared dispatcher in Iteration 7 have been
implemented and focused-test validated; Review Gate 7 is pending.** Bolo
replay and broader state and layout combinations remain unproved. The new
[local-validity revamp](2026-11-26-code-generation-local-validity-implementation.md)
is the proposed next implementation direction; this document retains the
earlier iterations and their findings as history.
This plan follows the [living design](2026-11-17-code-generation-switching.md)
and the [first implementation plan](2026-11-20-code-generation-switching-implementation.md).
The current emitter uses maintained validity metadata and block-oriented
dispatch; the follow-ups below refine its safety, selection and repeated-state
costs.

## Goal

Generate large, readable, contiguous sequences of fixed 6502 operations in
Simple C. Decide whether to use a code version at a block entry or a necessary
safe continuation, rather than emitting generation checks between every
instruction. Use write-driven metadata so normal dispatch does not repeatedly
read opcode bytes from simulated memory. Preserve the existing opt-in behavior
and fail closed when no safe generated code can be selected.

This is an iterative plan, not permission to implement all steps at once. Each
numbered iteration below ends in a **human review gate**. Stop at that gate,
present generated C and test evidence, and wait for feedback before starting
the next iteration. Record feedback and adjust this plan and the living design
before proceeding. A reviewer may request another iteration instead of the
proposed next one.

## Baseline and scope

The original `--generation-aware` emitter materialized complete low-memory
switches, computed signatures and called a matcher when its global dirty flag
was set. Its generated code had a guard between instructions, plus duplicated
resume suffixes. Iterations 1-3 replaced that approach with write-maintained
validity metadata and block-entry or targeted continuation checks. The selected example
[`tests/1.c`](../../tests/1.c) illustrates the resulting shape; it is a
local generated inspection artifact, **not** a required fixture, input or
checked-in baseline. Regenerate an example from repository fixtures instead
of relying on that file or its accompanying local JSON.

Run-data contains partial generation byte segments and `FirstInstructions`,
not complete memory snapshots or a per-write event log. Materialized
candidates therefore do not prove every runtime combination or transition.
The metadata may validate only the static constraints actually represented;
unseen executable code and unsupported combinations still require explicit
failure.

The implementation has useful directed replay, ambiguity, timing and yield
tests. Retain them as regression evidence, not proof of complete correctness
or a prescription for continuing the current placement of checks. Keep
ordinary Simple C and unsupported-option diagnostics unchanged. Static ROM
code in `$C100-$FFFF` may be emitted without generation checks; writes to that
range remain unsupported and must fail explicitly. `$C000-$C0FF` is soft-switch
I/O and is not executable code. Language-card changes, IR and arbitrary host
mutations remain out of scope. Independent region combinations and partial
overlays are the immediate follow-up below.

## Proposed mechanism

The first candidate is a **write-maintained validity index**:

1. Assign stable IDs to materialized candidate generations and their emitted
   blocks or safe continuation segments. IDs are local to the generated
   program. The same address can have different layouts, lengths and block
   memberships in different candidates; do not identify a block solely by
   its PC.
2. Record each static byte on which each candidate or executable segment
   depends: opcodes and any operands embedded as literals. Dynamic operands
   need not constrain a version for that instruction, but the same address
   must still be tracked if it is static elsewhere, including an opcode in an
   overlapping instruction stream. Deduplicate identical address/expected
   byte constraints within each validity unit.
3. Use a generation-by-block/segment validity structure, or an equivalent
   compact representation, with mismatch counts and an address-to-constraint
   reverse index. A candidate is valid exactly when all of its represented
   static constraints match. Keep whole-candidate validity distinct from
   block/continuation validity; a valid segment does not establish that a
   partially written whole state is valid.
4. Initialize the index from the actual generated startup RAM *after*
   initialization, then update affected constraints from each tracked write's
   actual address, old value and new value. The index must represent unknown
   values and restoration, not merely set a sticky dirty bit. Avoid simulated
   I/O reads. Initialization and deliberate reset/reinitialization may
   inspect known low-memory RAM; normal dispatch reads metadata, not RAM
   opcode bytes.
5. At an entry or safe continuation, use the index to determine whether the
   current generated code remains safe or whether an unambiguous supported
   candidate can be selected. A complete globally matching state and a unique
   current-segment match are different results. A partial write elsewhere must
   remain unresolved even if the current segment can safely run. Reject
   unknown and ambiguous code before the affected instruction executes.
   Never assume that the next chronological recording entry is the correct
   runtime generation.

This is a reviewable starting design, not a requirement to use a dense
two-dimensional array. Size, cost and readability must be measured before
settling on its layout. A counter must never overflow or underflow; use a type
whose range is checked against the number of constraints. An ordinary write
that cannot affect any static constraint changes no validity state, and
writing the already present byte must not invalidate a matching candidate.

### Writes and safe boundaries

Generation-time analysis may elide tracking at a store only if it proves
that *every possible effective address* of that write cannot affect any
static constraint. Dynamic indexed and indirect addresses, read-modify-write
operations, and stack writes need conservative handling unless equivalently
proved safe. Update metadata in or through the common low-memory write path,
including public `ram_poke` and generated stack pushes; do not assume a
recorded store PC lists all possible writes. ROM at `$C100-$FFFF` is treated
as immutable: generated generation-aware code must report any attempted write
there. `$C000-$C0FF` remains soft-switch I/O, not executable code. Preserve
existing memory and I/O semantics, and keep ordinary non-generation-aware
builds unaffected. Direct host mutation outside the supported helpers and
language-card mapping changes remain excluded unless separately designed.

An original basic-block entry alone cannot protect a store that changes a
later instruction in the same block. For example, the existing
[`generation-same-block.s`](../../tests/generation-same-block.s) writes
`$0305` at `$0302`, immediately before executing `$0305`. Conservatively
identify stores that can invalidate the unexecuted suffix. End a contiguous
segment after such a store or insert a targeted continuation check there,
before any affected instruction. Do not insert checks after stores proven
irrelevant, or between non-writing instructions. Runtime-computed stores
may require such a boundary even when a particular execution writes data.
Do not split every instruction merely to simplify metadata.

The same-block fixture proves this behavior is possible, not how common it is
in real programs. The working assumption—an educated guess, not an established
fact—is that stores which modify a later instruction in their own original
block are exceptional. Bias the normal generated path toward one block-entry
decision and intact fixed-code blocks; use targeted post-store boundaries as
an exceptional path when static analysis or conservative effective-address
handling says a write may hit the remaining suffix. Do not let the fixture
justify a guard after every instruction or every store. Keep runtime-computed
targets conservative, and revisit this assumption if broader recordings or
human review show such cases are common.

Keep the original block's `CYCLES`, branch-target/debug and probe semantics
when selecting a continuation. A synthetic continuation is not automatically
a new observable block entry. Account for the unexecuted suffix if a selected
version changes its cycles or instruction layout, including changed lengths.
If the emitter cannot establish a compatible continuation and correct cycle
accounting, retain a safe existing fallback or report an explicit unsupported
case; never silently execute the old suffix.

## Required invariants and acceptance evidence

- **Static output:** for the directed switch fixture, show a representative
  original block containing multiple translated instructions with no
  generation checks between consecutive non-writing instructions. Apart from
  a block-entry guard and justified post-store continuations, the normal
  execution path must not scan simulated code bytes or call the old
  per-instruction matcher. Report guard counts and generated source size
  relative to the baseline; do not claim a runtime speedup without measuring.
- **Writes:** direct, indexed, indirect, read-modify-write, stack and public
  low-memory write paths must either update all affected constraints or be
  explicitly rejected/excluded before affected code executes. Check writes
  outside code, unchanged writes, writes to static operands, writes to dynamic
  operands, restoration, and one address belonging to overlapping streams.
  Initialization, reset and `set_regs` must not leave stale metadata.
- **Selection:** preserve known, unchanged, delayed, replaced and restored
  execution; do not accept partial or unknown code at an affected entry.
  Exercise both complete-state and current-segment ambiguity, as well as an
  intermediate partial overlay while executing an unaffected segment. A
  matching current segment is not permission to clear unresolved global
  validity. Handle an independently changed, unrecorded combination by a
  tested explicit diagnostic unless support is deliberately designed.
- **Boundaries:** preserve the same-block fixture and add a case where an
  indirect/indexed store writes a later opcode in its own block, and a
  control case where it writes ordinary data. Cover changed instruction
  length and targets/entries inside or overlapping an old block. No transition
  may jump into a byte that is merely an operand in the chosen version.
- **Observability:** compare interpreter and generated PC, registers, flags,
  stack and relevant memory at equivalent stop points; also compare cycle
  totals, debug/probe events and one-cycle repeated calls versus a larger
  budget. Preserve the existing test's normalization for generated block
  precharging and the interpreter's ROM-entry offset. Explicitly document
  which bytes and registers were compared; do not claim full-machine or I/O
  equivalence from selected snapshots.
- **Compatibility:** run the existing focused generation-switch tests and
  ordinary Simple C regressions, including generation without the option.
  Run the existing suite when practical and report unrelated baseline failures
  accurately. The legacy output must not gain this instrumentation.

## Iteration 0: baseline and review the design

**Files:** this plan and the living design; existing fixtures and generated
output inspected but not checked in.

1. Generate the directed fixture using the existing test's assembled binary
   and freshly collected run-data. Save the example outside tracked files.
2. Record the generated source size, number of whole-state and instruction
   checks, representative `$0300` and `$0900` blocks, and any resume-case
   duplication. Identify where actual write helpers are used. Do not estimate
   runtime improvement from source size alone.
3. Run the existing focused fixture once and record the precise result and
   known constraints. Note compiler/build environment and unrelated failures.
4. Map the existing materialized candidates, block entries, instruction
   starts, static operands and dynamic operands into a small example table.
   Work through `$0302`/`$0305` and one overlapping-byte example on paper.
5. Present the proposed metadata, candidate-selection rules, boundary and
   fallback choices, sample current output and measurements to the human.

### Iteration 0 findings

The baseline was freshly assembled and collected from
[`generation-switch.s`](../../tests/generation-switch.s), then emitted with
`--generation-aware`. The focused command `bash
tests/generation-switch-test.sh build` passed, including the directed
interpreter/replay, ambiguity, same-block, yield/event, and ordinary
no-option checks. The capture used the existing `build/` binaries; no build
was performed. Environment: CMake 3.28.3, Ninja 1.11.1, GNU C++ 15.2.0,
repository revision `6b57760`.

| Baseline measure | Observed |
| --- | ---: |
| Generated C size | 343,264 bytes; 7,368 lines |
| Run-data generations / `FirstInstructions` entries | 4 / 31 |
| Distinct emitted state functions | 2 |
| Basic-block switch entries | 6 per state |
| Dirty-guard sites | 282 |
| Whole-state matcher call sites | 282 |
| Current-PC fallback matcher call sites | 282 |
| Embedded whole-state RAM-byte comparisons | 144 |
| Duplicated resume cases | 50 |

The four run-data generations have PCs `$0300`, `$031E`, `$0330`, and `$0380`.
Their recorded code segments at `$0900` are respectively absent,
`A9 11 60`, `A2 22`, and `A9 11`. Applied cumulatively to the initial
`FirstInstructions` bytes, these represent `A9 11 60`, `A9 11 60`,
`A2 22 60`, and `A9 11 60`; the unchanged first install and final restoration
coalesce, leaving two distinct emitted code candidates. At `$0900`, the first
candidate is `LDA #imm; RTS`, the second is `LDX #imm; RTS`. `$0901` is the
observed dynamic immediate operand and is read at runtime; `$0900` and `$0902`
are the static opcodes.

The generated state functions each contain these six original entries:

| PC | Emitted block range | Size |
| --- | --- | ---: |
| `$0300` | `$0300-$0318` | 25 bytes |
| `$0319` | `$0319-$032A` | 18 bytes |
| `$032B` | `$032B-$033C` | 18 bytes |
| `$033D` | `$033D-$0342` | 6 bytes |
| `$0380` | `$0380-$0382` | 3 bytes |
| `$0900` | `$0900-$0902` | 3 bytes |

In the `$0300` block, the first generated instruction follows the block-entry
guard, and another complete dirty guard is emitted before each subsequent
instruction—even instructions which do not write memory. The block at `$0900`
has the same placement. The `$0309` store to `$0900` can affect that other
block; the current output nevertheless emits guards after every instruction,
not only after this meaningful write.

The existing [`generation-same-block.s`](../../tests/generation-same-block.s)
provides the key boundary counterexample: `STA $0305` at `$0302` changes the
opcode of the very next instruction in its original block. The independent
ambiguous fixture also illustrates overlapping roles: a candidate `JMP`
starting at `$0300` embeds byte `$0302` as its high operand, while another
candidate decodes `$0302` as an instruction start. A write index must retain
both constraints at that address.

A representative excerpt from the fresh `$0300` block (selection details
elided):

```c
case 0x0300: // [$0300..$0318]   25 bytes
  if (s_generation_dirty) {
    int selected = generation_match();
    /* ambiguity and fallback selection */
  }
  CYCLES(0x0300, 34);
  /* $0300 LDX */ s_x = update_nz(0xff);
  if (s_generation_dirty) {
    int selected = generation_match();
    /* same selector repeated before the next instruction */
  }
  /* $0302 TXS */ s_sp = s_x;
```

These are source-shape measurements, not runtime performance measurements.
The exact generated file was temporary and was not checked in. The focused
suite passed; this does not establish full architectural-state or general
program equivalence.

**Review gate 0:** agree on the first implementation slice and output shape
before changing the generator. The reviewer approved Iteration 1 as drafted
and requested the same-block rarity assumption above. Continue with Iteration
1; update this plan and the living design with further feedback at each later
gate. Keep subsequent iterations provisional.

## Iteration 1: maintain write-driven validity alongside existing dispatch

**Files:** primarily [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp),
[`Disas.h`](../../tools/apple2tc/Disas.h) if needed,
[`system-inc.h`](../../include/apple2tc/system-inc.h), and focused tests.

1. Derive and deduplicate candidate/segment static constraints using the same
   decoded layouts and operand rules the emitter uses. Detect and report
   inconsistent metadata rather than silently dropping a constraint.
2. Emit a bounded address-to-constraint index and validity storage. Keep
   whole-state and executable-segment counts independently addressable.
   Choose representation and counter types based on actual generated sizes;
   reject a representation whose bounds cannot be satisfied.
3. Initialize counts after memory initialization using direct low-memory
   bytes. Ensure reset, reinitialization and public `set_regs` paths maintain
   a valid invariant even when RAM has changed. Explicitly test that startup
   data synthesized from recorded first observations is not treated as proof
   of unobserved runtime memory.
4. Update counts on the common write path using the old and new byte values.
   Cover stores, read-modify-write, stack pushes and public `ram_poke`. Avoid
   dirtying or changing counts for unrelated and unchanged writes.
5. Add focused tests for matching, mismatching, unknown and restored bytes,
   overlapping constraints, dynamic versus static operands, repeated writes,
   initialization/reset, and computed-address/stack writes. During this
   iteration keep the existing dispatch as the authority; the new bookkeeping
   must not change its behavior. Test the metadata directly or compare it
   against independently calculated expectations, not against itself.
6. Produce representative emitted declarations and write sites; report their
   size and the work done per affected and unaffected write.

### Iteration 1 findings

The emitter now builds a sparse address-to-constraint index for the
representative materialized states and each candidate's original blocks.
Whole-state validity and block validity are separate units. Initialization
reads `s_ram` directly after generated memory setup; `ram_poke_impl` supplies
old/new values to the tracker, which binary-searches the address table and
updates only affected mismatch counts. Identical writes skip the lookup.
`reset_regs` rebuilds the counts after clearing RAM; `set_regs` leaves them
valid because it changes registers, not memory. Existing dispatch remains the
authority: its dirty checks, matchers and resume cases are still emitted and
run exactly as before.

On the freshly captured switch fixture, the validity metadata has 14 units
(2 whole states plus 12 candidate blocks), 288 constraint entries and 72
indexed addresses. The maximum address fan-out is 4 units. A write to a
constrained byte therefore performs a binary search over at most 72 addresses
(at most 7 loop iterations), then checks at most 4 constraints; an unindexed
write returns after that search, and an unchanged write returns before it.
Initialization compares all 288 constraints with direct RAM bytes. Generated
output is 351,582 bytes / 7,813 lines, 8,318 bytes larger than the Iteration 0
baseline. A decrement that would violate the mismatch-count invariant reports
the address and aborts even in release builds; the generator also checks
aggregate constraint-count overflow. These are source/storage and
operation-count observations, not runtime measurements.

Added direct metadata checks recompute every unit's mismatch count from RAM
after writes, initialization, reset and generated replays. Coverage includes
unchanged and restored bytes, dynamic immediate operands, computed-address
`ram_poke`, stack pushes, `set_regs`, and the `$0302` byte that is an RTS
opcode in one state but part of an overlaid JMP operand in others. A focused
[`generation-validity-rmw.s`](../../tests/generation-validity-rmw.s) replay
checks the generated `INC` path. The metadata invariant also passed after
switch, delayed, preloaded and same-block generated replays. Command
`ninja -C build tools/apple2tc/apple2tc` and
`bash tests/generation-switch-test.sh build` passed; `bash -n
tests/generation-switch-test.sh` and `git diff --check` passed.

The same-block frequency assumption from Review Gate 0 is recorded above:
the fixture proves possibility, not prevalence, so the common path should
favor block-entry dispatch while conservatively isolating possible suffix
hazards.

**Review gate 1:** review the write-maintained representation, initialization
and update costs, generated declarations/helper, and test evidence above.
Record feedback and adjust both the living design and this plan. Do not remove
the existing per-instruction guards merely because metadata tests pass.

Review gate 1 was approved; the user directed work to continue to Iteration 2.

## Iteration 2: contiguous blocks and targeted write boundaries

**Files:** emitter, runtime metadata, and generation-switch fixtures/drivers.

1. Use the existing block and candidate layouts to determine, for each
   instruction that can write, whether its possible targets intersect the
   remaining static bytes of the current block or an overlapping stream.
   Treat unknown effective addresses conservatively. Show the proof used for
   any store for which a boundary or tracking is omitted.
2. Replace unconditional instruction-by-instruction checks with a block-entry
   metadata check and checks only at necessary post-write continuations. A
   simple initial slice may still call the existing selector at those
   boundaries; keep it as a clearly marked transitional fallback, not the
   final no-scan design. Do not remove checks on a path until every earlier
   write on that path is accounted for.
3. Reuse an existing resume mechanism only where necessary. Preserve original
   event boundaries and adjust only the cycles of the unexecuted suffix.
   Verify new and old versions can resume at the same actual instruction
   start; otherwise keep a safe fallback or explicitly reject.
4. Test entry selection, a store modifying the next instruction, a computed
   store hitting and missing the current suffix, partial code in another
   region, changed lengths, unknown bytes and ambiguity. Compare interpreter
   timing, register/memory effects, probes, debug events and repeated calls
   under the existing normalization.
5. Regenerate the directed example and show complete representative blocks,
   not only grep counts. Confirm no checks between ordinary non-writing
   instructions and no artificial probe/debug events at continuations.
   Record guard counts, source size and remaining selector scans.

**Review gate 2:** human reviews contiguous output and exceptional boundaries.
Update both plans based on feedback before attempting to remove the fallback.

### Iteration 2 findings

The emitter now keeps ordinary instructions contiguous and emits a dirty
selector site at each original block entry. Within a block, a selector site is
emitted only at the instruction following a write whose possible destination
can intersect static bytes in that block's remaining suffix. Absolute and
zero-page targets are compared exactly; indexed stores use their full address
range; indirect stores are conservative. Stack pushes are considered only
when the remaining bytes intersect page `$0100-$01FF`. Stores with dynamic or
changed target operands remain conservative. Suffix byte sets exclude known
dynamic operands unless they are static instruction bytes in another role.
Potential continuation PCs are unioned across candidate states so alternate
instruction layouts retain safe resume cases.

The common `$0300-$0318` block in the switch fixture now has only its entry
guard; its stores to `$0900-$0902` do not intersect its own static suffix.
Generated C shrank from 351,582 bytes / 7,813 lines after Iteration 1 to
41,294 bytes / 1,159 lines. The fixture has 12 dirty-guard and 12 selector
sites (two candidate states times six blocks), down from 282 sites; it has no
interior resume cases. This is a source-shape change, not a measured runtime
speedup. The same-block fixture emits 8 guards and 2 resume cases across its
states; the direct `$0302 STA $0305` and indirect `$030C STA ($10),Y` both
place the continuation check between the store and `$0305`/`$030E`. The
indirect fixture changes the next opcode and its generated result matches the
interpreter. The delayed fixture also exercises an indirect write to code
outside the current suffix.

The following Iteration 2 output, captured before Review Gate 2 and the
metadata-selector change, shows one complete same-block entry case (one of two
candidate states). It retains contiguous fixed C instructions and places the
only interior selector immediately after the hazardous store:

```c
    case 0x0300: // [$0300..$030C]   13 bytes
      if (s_generation_dirty) {
        int selected = generation_match();
        bool completeMatch = selected >= 0;
        if (selected == -2) { fprintf(stderr, "Ambiguous generation state at $%04X\n", s_pc); error_handler(s_pc); return; }
        if (selected < 0) {
          if (generation_instruction_matches(s_active_generation, s_pc)) {
            selected = (int)s_active_generation;
          } else {
            selected = generation_match_at_pc(s_pc);
            if (selected == -2) { fprintf(stderr, "Ambiguous generation instruction at $%04X\n", s_pc); error_handler(s_pc); return; }
            if (selected < 0) { fprintf(stderr, "Unknown generation instruction at $%04X\n", s_pc); error_handler(s_pc); return; }
          }
        }
        if (completeMatch) s_generation_dirty = false;
        if ((unsigned)selected != s_active_generation) {
          s_pc = 0x0300;
          s_active_generation = (unsigned)selected;
          *branchTargetRef = branchTarget;
          return;
        }
      }
      CYCLES(0x0300, 15);
      /* $0300 LDA */ s_a = update_nz(0xa2);
      // WARNING: performs self modification.
      /* $0302 STA */ poke(0x0305, s_a);
      if (s_generation_dirty) {
        int selected = generation_match();
        bool completeMatch = selected >= 0;
        if (selected == -2) { fprintf(stderr, "Ambiguous generation state at $%04X\n", s_pc); error_handler(s_pc); return; }
        if (selected < 0) {
          if (generation_instruction_matches(s_active_generation, s_pc)) {
            selected = (int)s_active_generation;
          } else {
            selected = generation_match_at_pc(s_pc);
            if (selected == -2) { fprintf(stderr, "Ambiguous generation instruction at $%04X\n", s_pc); error_handler(s_pc); return; }
            if (selected < 0) { fprintf(stderr, "Unknown generation instruction at $%04X\n", s_pc); error_handler(s_pc); return; }
          }
        }
        if (completeMatch) s_generation_dirty = false;
        if ((unsigned)selected != s_active_generation) {
          s_cycles -= 9;
          s_remaining_cycles += 9;
          s_pc = 0x0305;
          s_active_generation = (unsigned)selected;
          *branchTargetRef = branchTarget;
          return;
        }
      }
      // WARNING: opcode self modification.
      /* $0305 LDA */ s_a = update_nz(0x11);
      /* $0307 STA */ poke(0x0200, s_a);
      /* $030A JMP */ s_pc = 0x0380;
      branchTarget = true;
      break;
```

At the end of Iteration 2, the existing selector remained the transitional
fallback: each emitted site called `generation_match()` and could call
`generation_match_at_pc()`, which scanned simulated bytes. The Iteration 1
mismatch counters were maintained but were not yet the selector authority.
The `$0305` continuation's cycle
restoration and original block-level probes/debug events are covered by the
existing direct same-block repeated-call tests; the new indirect-hit fixture
checks generated versus interpreter RAM. The focused command
`bash tests/generation-switch-test.sh build`, `bash -n
tests/generation-switch-test.sh`, `ninja -C build tools/apple2tc/apple2tc`,
and `git diff --check` pass.

The static boundary analysis and tests are still a constrained first slice:
the indirect-hit fixture verifies conservative post-store selection, while
delayed indirect writes exercise a destination outside the current suffix.
At this point the selector still used full memory matching and the metadata
was not authoritative; broader state/overlap/layout combinations were also
unproved. These limits motivated Iteration 3.

Review gate 2 was approved. The user confirmed that block-oriented output is
the right direction and that line/character counts are useful evidence of
improvement, not the optimization target.

## Iteration 3: select from maintained metadata, not memory scans

**Files:** emitter and focused generated-C tests; runtime helpers if needed.

1. Replace boundary-time whole-memory/signature scans with candidate and
   block-validity mismatch counters. Index candidate block units by dispatch
   PC, prefer the active generation when its unit remains valid, and use
   complete-state counters to retain global ambiguity/fail-closed behavior.
   Do not just move the existing scans from every instruction to every block.
2. Define and test exact precedence: detect incompatible complete matches;
   accept a complete unique match when safe; while no complete match exists,
   permit an unchanged current segment without clearing unresolved state, or
   select a uniquely matching safe continuation. Reject zero or incompatible
   multiple segment matches before execution. Preserve the initial path's
   fail-closed ambiguity cases; do not treat equivalent-looking PCs as
   equivalent bodies without checking their layout and static semantics.
3. Verify caches after writes in either direction, repeated writes and
   restoration; a write in one region must not validate unrelated unknown
   bytes. Check independently changing regions with both known and unrecorded
   combinations, and explicitly reject combinations the selected
   representation cannot safely support.
4. Remove now-unused per-instruction matching and duplicated continuation
   cases only after proving no entry, overlap or alternate candidate needs
   them. Ensure unsupported entries fail with a specific PC and reason.
5. Run the acceptance evidence above. Inspect generated C to verify that
   dispatch uses maintained metadata rather than simulated opcode reads;
   dynamic operand reads remain allowed. Report code size, guard counts,
   storage cost and, separately, any measured runtime and build costs.

### First post-gate correctness slice: partial overlays and independent regions

**Status: focused fixture implemented and passing; broader combinations remain
unproved.**

Use a small synthetic recording with two independently changed executable
regions. Each recorded candidate changes only one region, so their combination
does not match any complete candidate. Exercise:

1. Each known single-region candidate at its affected dispatch PC; verify the
   expected generated body is selected and a unique complete match clears the
   dirty state.
2. A write that leaves one region in an intermediate, unrecorded byte state,
   followed by dispatch through an unaffected region. It may continue only
   through a uniquely valid current segment, and must leave global validity
   unresolved.
3. Dispatch into that partially overlaid region. It must either select a
   uniquely valid represented body or fail closed before executing an
   unsupported instruction, with a specific PC diagnostic.
4. The unrecorded composition of the two known regional changes. Establish
   whether block-local metadata safely supports each independently validated
   segment while the whole state remains unresolved, or whether the current
   representation correctly rejects the composition. Do not clear the dirty
   state without a unique complete-state match.

Record which behavior is observed and retain the tests as the safety
precondition for narrowing the selector. Do not infer support for arbitrary
combinations from a single successful path.

#### Findings

The focused fixture in
[`generation-switch-independent.s`](../../tests/generation-switch-independent.s)
and
[`generation-switch-independent-driver.c`](../../tests/generation-switch-independent-driver.c)
passes all five driver scenarios. Each known single-region version selects its
complete candidate and clears the dirty flag. With only the opcode at `$0400`
changed, the unaffected `$0500` block executes under the active generation and
leaves the dirty flag set; dispatch into the partial `$0400` block fails closed
with `Unknown generation instruction at $0400`.

The composition of region A from generation 1 and region B from generation 2
has no complete-state match, but its tested entries each have one matching
block candidate. The selector executes each region under its respective
candidate and retains the dirty flag. This establishes support for this
specific composition of independently validated blocks, not arbitrary or
interleaved overlays. The synthetic recording explicitly restores region A
to its baseline in generation 2 because recording generation segments are
applied cumulatively.

### Second post-gate slice: active generation and remaining suffix

**Status: implemented and passing the focused generation-switch suite.**

Validity units are now emitted for each candidate at each generated dispatch
PC. A block-entry unit covers the whole block; a targeted continuation unit
covers only the instructions beginning at that continuation PC through the end
of its containing block. The selector still checks the preferred generation
first, then uses unique-candidate fallback when no complete state matches.
Whole-state validity remains separate and unresolved partial states keep the
dirty flag set.

[`generation-switch-suffix-driver.c`](../../tests/generation-switch-suffix-driver.c)
changes the already-executed `$0300` opcode, leaving no complete candidate,
then resumes at `$0305`. The active generation's remaining suffix still
matches, so it safely executes the `LDA` and store at `$0200`; the dirty flag
remains set. This case would fail with whole-block validity because the
already-executed prefix no longer matches. Existing ambiguous-state,
ambiguous-block and partial-region cases continue to pass.

The focused suite reports the main switch fixture unchanged at 29,833 bytes /
874 lines. The same-block fixture grows from 17,446 bytes / 431 lines to
17,654 bytes / 447 lines as suffix validity metadata is emitted; dirty guard,
selector and full-state-check counts are unchanged. This is structural
evidence only, not a runtime measurement. The additional suffix constraints
increase metadata size when a block has multiple targeted continuations.

### Third post-gate slice: write-targeted continuation selection

**Status: implemented and passing the focused generation-switch suite.**

For a single-write instruction with a targeted continuation, generated code
records the instruction PC and the common RAM-write hook captures the actual
effective address and old/new values when that write changes indexed
constraints. The continuation first checks whether that exact write changed
any validity constraint in the remaining suffix at its PC. If not, it skips
selection and leaves global dirty state for a later block entry. If so, it
uses the existing complete-state and unique block-selection checks, preserving
ambiguity and unknown-code failures. The helper is emitted only when a
single-write continuation exists.

Writes by `JSR` and `BRK`, which can write multiple stack bytes, keep the
general continuation check. Indexed and indirect single-byte stores use their
actual effective address; all candidate suffix units at that address are
considered, so overlapping constraints remain conservative. Changes to
dynamic operands do not trigger this path unless they affect another static
constraint.

The same-block and indirect-hit fixtures verify the specialized continuation
still switches before executing changed code and preserves interpreter output.
The suffix driver also checks that a write to unrelated data and an unchanged
write do not affect the current suffix. Existing ambiguity and unknown-code
tests continue to pass.

The generated main switch fixture is 29,913 bytes / 876 lines, up 80 bytes
from the suffix-only version. The same-block fixture is 19,610 bytes / 485
lines, up 1,956 bytes from the suffix-only version. These are structural
measurements, not runtime results.

### Iteration 3 findings

The generated selector no longer reads simulated RAM. A complete-state check
reads the whole-state mismatch counters; the PC selector considers only
candidate block-validity units containing that dispatch PC, prefers the
caller-specified generation when its unit remains valid, and otherwise
requires a unique matching candidate. A unique complete state takes
precedence and clears the dirty flag; partial states keep it set. Ambiguous
complete states and ambiguous block matches fail closed with specific
diagnostics. Per-instruction RAM matching and the whole-memory signature
matcher have been removed.

The write tracker now reports whether a changed byte affected any indexed
constraint. Writes to unindexed data and dynamic-only operands leave the
dirty flag clear; writes that change static-code validity set it. Direct
metadata tests verify both behaviors, and the existing repeated-write,
restoration, reset and `set_regs` cases continue to verify counter invariants.
For the switch fixture, this retains 14 validity counters, 288 byte
constraints and 72 indexed addresses from Iteration 1; the selector uses
per-dispatch-PC candidate-unit expressions rather than a dense
generation-by-block table.

The focused command `ninja -C build tools/apple2tc/apple2tc` and
`bash tests/generation-switch-test.sh build` pass. The generated switch
fixture is 29,833 bytes / 874 lines, with 12 dirty guards, 12 block-selector
sites and 12 complete-state counter checks; it contains no interior resume
cases. The same-block fixture is 17,446 bytes / 431 lines, with 8 guards,
8 block-selector sites and 2 resume cases. These counts describe output
structure, not a runtime-performance target or measurement. Tests also
assert that generated selector helper bodies contain no `s_ram[...]` reads.
These directed tests do not establish correctness for independently changing
unrecorded regions beyond the focused composition above, every partial-overlay
ordering, or realistic game-sized recordings.

The generated `generation_validity_unit_t` descriptor table was not read by
runtime code; only test drivers used it to label counters. It has been removed
from generated output. Tests now iterate the mismatch-counter array directly
and use the whole-state index array where candidate identity is required. An
output-shape assertion prevents the unused table from returning.

### Generated validity metadata layout

The generated C documents the two remaining validity structs inline:

| Type | Fields | Meaning and invariant |
| --- | --- | --- |
| `generation_validity_constraint_t` | `unit`, `expected` | For the RAM address whose index entry references it, validity unit `unit` expects byte `expected`. The unit is an index into `s_generation_validity_mismatches`. |
| `generation_validity_address_t` | `address`, `first`, `count` | `address` is a low-memory address; `[first, first + count)` selects the constraints for that address in the sorted `s_generation_validity_constraints` array. |

Each mismatch counter is the number of that unit's expected bytes that
currently differ from RAM. Initialization computes the counts from RAM; a write
updates only constraints in that address's slice, using the old and new
values. `s_generation_whole_state_units[candidate]` maps a candidate state to
its whole-state counter. Candidate block-unit indexes are embedded in the
generated dispatch-PC selector, so no emitted descriptor table is needed.

Representative generated metadata selector and same-block case:

```c
static int generation_complete_match(void) {
  int matched = -1;
  if (s_generation_validity_mismatches[0] == 0) {
    if (matched >= 0) return -2;
    matched = 0;
  }
  if (s_generation_validity_mismatches[1] == 0) {
    if (matched >= 0) return -2;
    matched = 1;
  }
  return matched;
}

    case 0x0300: // [$0300..$030C]   13 bytes
      if (s_generation_dirty) {
        int complete = generation_complete_match();
        if (complete == -2) { fprintf(stderr, "Ambiguous generation state at $%04X\n", 0x0300); error_handler(0x0300); return; }
        int selected = generation_match_at_pc(complete >= 0 ? (unsigned)complete : s_active_generation, 0x0300, complete >= 0);
        if (selected == -2) { fprintf(stderr, "Ambiguous generation block at $%04X\n", 0x0300); error_handler(0x0300); return; }
        if (selected < 0) { fprintf(stderr, "Unknown generation instruction at $%04X\n", 0x0300); error_handler(0x0300); return; }
        if (complete >= 0) s_generation_dirty = false;
        if ((unsigned)selected != s_active_generation) {
          s_pc = 0x0300;
          s_active_generation = (unsigned)selected;
          *branchTargetRef = branchTarget;
          return;
        }
      }
      CYCLES(0x0300, 15);
      /* $0300 LDA */ s_a = update_nz(0xa2);
      // WARNING: performs self modification.
      /* $0302 STA */ poke(0x0305, s_a);
      if (s_generation_dirty) {
        int complete = generation_complete_match();
        if (complete == -2) { fprintf(stderr, "Ambiguous generation state at $%04X\n", 0x0305); error_handler(0x0305); return; }
        int selected = generation_match_at_pc(complete >= 0 ? (unsigned)complete : s_active_generation, 0x0305, complete >= 0);
        if (selected == -2) { fprintf(stderr, "Ambiguous generation block at $%04X\n", 0x0305); error_handler(0x0305); return; }
        if (selected < 0) { fprintf(stderr, "Unknown generation instruction at $%04X\n", 0x0305); error_handler(0x0305); return; }
        if (complete >= 0) s_generation_dirty = false;
        if ((unsigned)selected != s_active_generation) {
          s_cycles -= 9;
          s_remaining_cycles += 9;
          s_pc = 0x0305;
          s_active_generation = (unsigned)selected;
          *branchTargetRef = branchTarget;
          return;
        }
      }
      // WARNING: opcode self modification.
      /* $0305 LDA */ s_a = update_nz(0x11);
      /* $0307 STA */ poke(0x0200, s_a);
      /* $030A JMP */ s_pc = 0x0380;
      branchTarget = true;
      break;
```

The generated selector bodies contain no opcode-memory reads; runtime reads
remain in generated instruction expressions for dynamic operands.

**Review gate 3:** show final representative generated blocks, metadata and
results. The human decides whether the design satisfies the intended style
and whether another refinement iteration is needed.

Review Gate 3 was approved by the user. The post-gate correctness and selector
refinements above are implemented; broader state and layout coverage remains
open, as listed below.

## Proposed Iteration 4: canonicalize repeated code states before disassembly

### Evidence from the Bolo recording

Analysis of
[`decoded/bolo/bolo-1.json`](../../decoded/bolo/bolo-1.json), recorded from
[`decoded/bolo/bolo-patched.b33`](../../decoded/bolo/bolo-patched.b33), found
7,614 generation entries, 10,724 segments and 18,082 payload bytes. Of the
segments, 7,604 contain one byte and 3,108 contain three bytes.

Applying the segments cumulatively over the input binary produces 34 distinct
images over the segment-managed code bytes. Of the payload-bearing generation
entries, 3,110 add no byte changes to the cumulative image. From generation
117 through 7612, the code-image sequence repeats with a period of 88 entries.
This is a cycle in the recorded generated-code bytes, not proof that the full
emulator state repeats.

The recording trigger in
[`DebugState6502.cpp`](../../lib/cpuemu/DebugState6502.cpp) checks whether a
store targets an instruction start that was previously generated/executed;
it does not first compare the old and new byte values. Thus some entries
represent stores that produce no new recorded code image. The changed bytes,
however, show genuine recurring code variants: for example, `$0D7B` toggles
between `RTS` and `STA abs,X` forms. Most entries have writer PC `$961A`, whose
first-observed instruction is `STA ($E3),Y`.

The current code-generation path materializes and disassembles every recorded
generation in
[`apple2tc.cpp`](../../tools/apple2tc/apple2tc.cpp) before the emitter's
later candidate-signature deduplication in
[`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp). That ordering
preserves output candidates but performs avoidable work for repeated states.

### Goal and scope

Reduce generation-aware conversion work by identifying equivalent
code-analysis inputs before constructing and disassembling full candidate
`Disas` objects. One scratch materializer may be used to enumerate snapshots,
but only unique candidates should undergo full disassembly. Preserve
fail-closed dispatch, block contiguity and the current runtime validity rules.
This iteration changes candidate materialization only; it does not change
runtime dispatch or what the emulator records.

Do not treat a hash match alone as proof of equivalence. The canonical
signature and equality check must include every state-specific input that can
affect decoding, executable coverage, generated block layout, static operands,
or candidate validity. Inputs shared by every candidate in one invocation
need not be repeated in each candidate key, but must remain fixed for the
entire deduplication pass. If equivalence cannot be proved from the run-data
representation, keep the states separate.

### Small implementation tasks

1. **Trace candidate inputs — complete.** The source trace and its implications
   are recorded below. This task made no code or test changes.
2. **Define exact state equivalence — complete.** The conservative
   within-invocation relation and canonical contents are specified below.
   This task made no code or test changes.
3. **Test canonicalization in isolation — complete.** The helper-level
   regression and its current scope are recorded below. This task made no
   changes to generation-aware candidate selection.
4. **Deduplicate before expensive work — complete.** The CLI scans
   materialized snapshots before constructing and fully disassembling each
   candidate; implementation and scope are recorded below.
5. **Compare behavior and costs — complete.** Focused behavior, Bolo counts,
   output shape, syntax and timing have been measured below. The earlier
   projection-only count has been reconciled against actual materialization.
6. **Stop for review.** Present the equivalence definition, focused test
   results, Bolo measurements and representative generated C. Do not begin
   recording-side suppression or block-body sharing until the user reviews
   this iteration.

### Task 1 findings: candidate inputs and equivalence

#### Candidate construction

The CLI loads the input binary once and uses the same binary, run-data path,
start configuration and supported options for all candidates. The current
generation-aware path uses one scratch materializer to scan the
`RuntimeData::generations` entries and retain representative source indices.
It then runs a full candidate `Disas` only for each representative. Each full
candidate materializes its selected cumulative generation before
`identifyAsmBlocks()`.

The state-specific process in `Disas::materializeGenerationState()` is:

1. Initialize candidate provenance/observation maps from scratch while
   retaining the input binary's loaded memory and ranges.
2. Process every `FirstInstructions` entry. Instructions observed in
   `$C100-$CFFF` are kept in `observedCode_`; `$D000-$FFFF` observations are
   not used to seed code because that area is supplied by mapped ROM. For
   low-memory instructions, decode the observed bytes to determine instruction
   size and mark their bytes observed. Bytes outside the input binary may seed
   memory, but a mapped/unmapped instruction whose mapped bytes conflict with
   the observation leaves its unmapped tail unseeded. This avoids replacing
   the original binary byte with a mixed-time observation.
3. Apply code segments cumulatively from generations `0` through candidate
   index `i`, in order. Later segments overwrite earlier bytes. Each segment
   marks its bytes as observed/provided; previously unmapped provided bytes
   also extend the candidate's memory ranges. Segments crossing `$C000` or
   entering `$C100-$FFFF` are rejected by this mode.
4. Call `identifyAsmBlocks()` against the resulting candidate memory and
   decoding state.

Thus the primary per-candidate difference is not just generation `i`'s
payload: it is the result of applying the full prefix `0..i` over the common
input binary and common first-observation data. Equal payload lists or equal
latest-generation segments do not by themselves establish equal candidate
states.

#### Other inputs and shared data

- `RuntimeData::getStartRegs()` chooses `BaseStats.startRegs` when present,
  otherwise `generations[0].regs`. That same result sets the starting PC for
  every candidate and initializes generated C registers. The registers stored
  in later generation entries are parsed but are not used to materialize
  candidate code.
- `BranchTargets` are added as disassembly work only when
  `generationState_` is unset, so that list does not affect this mode.
  `Branches`/`allBranches` can add observed targets when
  `observedCode_` is nonempty; the map is common to all candidates but can
  affect block discovery. Observed-code overlap handling also adds block
  entries before final disassembly.
- `FirstInstructions` includes the shared `operandChanged` flag as well as
  bytes. `printSimpleCGenerations()` uses that flag, and operand-byte
  differences across candidate disassemblies, to determine dynamic operands.
  Deduplicating identical candidates should not change that union, but a
  canonicalization key used across invocations would need to account for the
  flag.
- `BaseStats`, `Branches`, the input binary and its initial memory-range
  configuration, and the accepted command-line configuration are shared
  during one candidate pass. `--generation-aware` supports `--code-at`:
  asserted targets are seeded into every candidate state's disassembly while
  the recording remains unchanged. Recorded destinations are also seeded for
  indirect JMPs and absolute JSR/JMP instructions whose operands differ from
  the candidate's first-observed bytes or are marked as changed. `--rom`,
  `--language-card` and `--inline-str` remain unsupported.

#### Existing late equivalence check and key implications

After disassembly, `printSimpleCGenerations()` records each state's decoded
instruction map and block-start/size map. Its byte signature covers decoded
low-memory instruction bytes, omitting operand bytes classified as dynamic.
States with the same signature are merged only if their instruction PCs,
instruction kinds, addressing modes, sizes and block layouts also agree;
otherwise code generation fails with a diagnostic. This is the current
output-oriented equivalence check, but it runs too late to save disassembly
work.

Before disassembly, use a conservative signature of the *materialized
candidate*, not merely the generation segments. It must distinguish memory
bytes and executable/mapped-range semantics that can change decoding or code
eligibility, along with any candidate-specific observed-code inputs. Within
one invocation, binary bytes, `FirstInstructions`, start configuration and
branch metadata are shared; they can be held as common inputs rather than
duplicated in each key. A whole materialized memory/range comparison may keep
some output-equivalent states separate, which is safe; an unsafe merge is not.

Do not include the numeric generation provenance labels as identity: current
materialization uses them to determine whether bytes have provenance when
extending ranges, not to choose code behavior by the historical generation
number. Compare the resulting range/coverage semantics instead. The
`generationObservedBytes_` array is currently assigned during materialization
but has no reader in this path, so do not treat it as a semantic dependency
unless a consumer is added. Revisit this finding if its use changes.

### Task 2 definition: canonical state equivalence

Equivalence is defined only among candidates in the same generation-aware
invocation. Let `C` be the shared compilation context: input binary bytes and
initial range mapping, start registers/start PC, `FirstInstructions` (including
the `operandChanged` flags), `BaseStats`, `Branches`/`allBranches`, and the
accepted command-line options. The context must remain identical throughout
one deduplication pass. `BranchTargets` is not part of this context for this
mode because `Disas::run()` does not add those targets when
`generationState_` is set.

For each candidate `i`, define its canonical materialized state `S_i` as:

1. **Memory image `M_i`:** every byte in the complete 64-KiB `memory_` array
   after loading the common input binary, applying `FirstInstructions`
   materialization rules, and cumulatively applying generations `0..i`.
2. **Range semantics `R_i`:** the effective mapping and writability of every
   address after materialization. Canonicalize this as per-address states
   (unmapped, mapped writable, or mapped read-only), or an equivalent
   normalized representation. Do not compare raw `MemRange` partitioning if
   adjacent ranges have identical semantics.
3. **Observed-code map `O_i`:** the sorted address-to-three-byte mapping in
   `observedCode_`, including any observed code used by `decodeCode()` or
   `canDecodeCode()`.
4. **Other candidate-specific decode eligibility inputs:** include any
   additional per-candidate value found to affect decoding, block discovery,
   or code eligibility. `recordedOnly_` and the `generationState_` mode flag
   are common to this invocation; `generationByteProvenance_`'s numeric
   generation labels are not semantic once `R_i` is represented. The current
   `generationObservedBytes_` field has no reader and is excluded unless that
   changes.

With shared context fixed, candidates `i` and `j` are equivalent exactly when
`M_i == M_j`, `R_i == R_j`, `O_i == O_j`, and all other candidate-specific
decode-eligibility inputs are equal. Their generation indices and
generation-specific register snapshots do not independently distinguish
states: the index controls which cumulative overlay is materialized, and
later generation registers are not used in candidate decoding or generated
startup state.

Hash the canonical representation to find candidate matches, but merge only
after exact equality of every component. Hashing is an accelerator, never
evidence of equivalence. Keep the first candidate as the canonical
representative and map each original generation index to that representative
where later consumers or diagnostics need the original index. Do not use
segment-list equality, generation-delta equality, or the later
output-oriented signature by itself as a pre-disassembly key.

This relation is intentionally conservative: equal materialized memory,
mapping and observed-code inputs under the same context guarantee equivalent
inputs to deterministic disassembly. It can retain candidates that the
post-disassembly emitter could prove output-equivalent, such as states that
differ only in bytes outside decoded code. That under-deduplication is
acceptable for this iteration; merging states that disassemble differently
is not. Keep the existing post-disassembly signature and block-layout check
as a validation backstop until the new path has focused regression coverage.

### Task 3 result: isolated canonicalization regression

[`GenerationState.h`](../../tools/apple2tc/GenerationState.h) now defines the
snapshot shape used by the planned pre-disassembly canonicalizer: all memory
bytes, per-address mapping/writability, and the observed-code map. Its
canonicalizer hashes snapshots to find candidates and then compares every
snapshot field exactly before reusing a representative. The same header
provides a partial-segment overlay helper; a newly covered unmapped address
becomes writable.

[`generation-state-canonicalization-test.cpp`](../../tests/apple2tc/generation-state-canonicalization-test.cpp)
starts from a small input-memory image and applies generation segments
cumulatively. Generation 1 adds a partial segment whose byte already matches
the input, so it must share generation 0's representative while retaining
earlier overlays and bytes outside the segment. A later one-byte change must
produce a new representative. Separate cases verify that equal memory bytes
do not merge when range semantics or the observed-code map differ.
The test also forces all snapshots into one hash bucket and verifies that
exactly equal snapshots merge while different range or observed-code contents
remain separate.

The test target is included in the focused
[`generation-switch-test.sh`](../../tests/generation-switch-test.sh) suite.
Validation passed: `ninja -C build
tests/apple2tc/generation-state-canonicalization-test`, `bash -n
tests/generation-switch-test.sh`, `bash tests/generation-switch-test.sh
build`, and `git diff --check`. The generation-switch fixture output remains
29,913 bytes / 876 lines with 12 dirty guards, 12 block selectors and 12
whole-state counter checks.

At this point the test exercised the helper in isolation. Task 4 below
integrates it with real materialized candidates; the focused regression
continues to cover both layers.

### Task 4 result: intern states before full disassembly

`Disas::findGenerationStateRepresentatives()` now uses one scratch
materializer to construct the first materialized snapshot, then applies each
subsequent generation's segments incrementally. It hashes and exactly compares
the resulting full memory/range/observed-code snapshots. This avoids
re-parsing run-data and reapplying every earlier generation for each
candidate. Only representative generation indices are returned to the CLI;
the CLI constructs and fully disassembles one candidate per representative.
The single scratch `Disas` does not identify blocks or emit a candidate.

The existing full-state materialization path and the incremental scan share
segment validation and the same byte-overlay helper. The scanner derives
normalized address-range semantics from the materialized ranges; generation
provenance labels remain excluded. `--generation-state` continues to use the
original single-state path.

The focused regression appends an empty generation to the switch recording.
Its full materialized state duplicates the preceding candidate, and the
generated C is byte-identical with or without that appended generation. This
checks the CLI integration, in addition to the isolated canonicalizer tests.
The full `generation-switch-test.sh` suite and the canonicalizer target pass.
The main switch fixture is now 29,609 bytes / 868 lines, with the same 12
dirty guards, 12 block selectors and 12 whole-state counter checks as before
deduplication.

### Task 5 result: behavior and cost comparison

The duplicate-state regression appends a generation with no code segments to
the switch recording. Its registers are copied from the preceding generation.
The generated C is byte-identical with and without that appended entry, so the
no-op candidate does not change emitted code or dispatch IDs. The existing
focused suite also compares generated execution with interpreter results for
the switch, preloaded, delayed, same-block, validity and partial-overlay
fixtures. It passes with deduplication enabled.

The canonicalizer test forces collisions by supplying a constant hash
function. Distinct snapshots that collide remain separate, while an identical
snapshot reuses its representative; this verifies exact equality rather than
hash-only merging.

For the 1,500-frame Bolo recording:

| Measure | Result |
| --- | ---: |
| Raw generation entries | 7,614 |
| Full candidate snapshots retained | 31 |
| Full candidate disassemblies | 31 |
| `Disas` objects total | 32 (one scratch materializer plus 31 candidates) |
| Generated C | 3,535,748 bytes / 85,398 lines |
| Conversion time | 9.17 seconds (one measured run) |
| Generated C syntax check | Passed with `cc -std=gnu11 -pthread -Iinclude -fsyntax-only` |

The prior count of 34 used a segment-managed byte projection initialized
with input-binary bytes and `$FF` for unbacked memory. The actual
generation-state materializer first seeds eligible unmapped bytes from
`FirstInstructions`, so those projection differences are not always state
differences. An independent reconstruction using the opcode instruction
sizes and the materializer's mapped/unmapped seeding rule produced 31 full
snapshots and the same first-representative generation indices as the C++
scanner. Specifically, segment projections for generations 0, 1 and 2
collapse to one materialized state; projections for generations 3, 4 and 5
collapse to another. For example, at `$0CEE` and `$0ECE`, the projection
treated an omitted segment byte as `$FF`, while `FirstInstructions` supplies
the same byte as the corresponding explicit segment. Effective range and
observed-code comparison produced no additional Bolo distinctions.

This reconciles 34 projection images to 31 actual materialized snapshots
without weakening equality: all snapshot components are compared after hash
lookup, and collision behavior is tested directly. The 9.17-second result is
a single-run measurement; no same-machine full 7,614-candidate baseline was
completed, so it is not presented as a before/after speedup. The switch
fixture is 29,609 bytes / 868 lines, with 12 dirty guards, 12 block selectors
and 12 whole-state counter checks.

Validation passed: `ninja -C build tools/apple2tc/apple2tc
tests/apple2tc/generation-state-canonicalization-test`, `bash -n
tests/generation-switch-test.sh`, `bash tests/generation-switch-test.sh
build`, the Bolo generated-C syntax check above, and `git diff --check`.

### Deferred follow-ups

- **Compare cumulative state payloads with delta segments:** generation
  entries currently contain sparse code segments that are applied in order
  over earlier entries. Investigate whether serializing each entry as its
  cumulative code image improves random access or downstream processing enough
  to justify repeated bytes and larger recordings. Measure storage, read time
  and materialization time on Bolo and a recording with different code-change
  patterns; enumerate all run-data consumers and preserve the meaning of
  generation boundaries.

  Cumulative payloads could make each state independently available and make
  comparisons straightforward, but repeated unchanged code may greatly
  increase recording size. Repeated-state and cycle detection do not inherently
  require cumulative payloads: a consumer can apply deltas incrementally,
  hash the resulting canonical state, and compare exact states. Include a
  hybrid option in the investigation: retain delta segments as the source of
  truth while storing each distinct cumulative image once with generation
  entries referencing it. Do not change the run-data format in Iteration 4.
- **Suppress redundant recorder snapshots:** separately consider avoiding a
  new generation record when a capture adds no code-byte changes. Preserve
  the recorder's execution/write tracking reset semantics, and prove that
  dropping a snapshot does not discard information required by another
  consumer of run-data.
- **Share block bodies across distinct states:** after exact state
  canonicalization is reviewed, consider interning generated basic-block
  bodies by their complete static code/layout signature so recurring block
  variants can reuse emitted C across different global candidates. Keep
  validity metadata and dispatch selection distinct from body storage.

These are separate iterations, not part of Iteration 4. The observed 88-entry
cycle is evidence about this Bolo recording only; do not assume other programs
or recordings have the same period or number of unique states.

## Proposed Iteration 5: inventory and share opcode-site variants

**Prerequisite:** Review Gate 4 approves the canonicalization work above.
This iteration first verifies an evidence-backed site model, then shares
identical code bodies across existing whole-state candidates. It must not
silently change runtime state selection or compose independently observed
variants. Keep the existing whole-state validity mechanism as the correctness
backstop.

### Bolo evidence motivating this iteration

The newer
[`bolo-1.json`](../../decoded/bolo/bolo-1.json) recording has 10,676
generation entries. Applying its segments cumulatively using the materializer's
input-binary and `FirstInstructions` rules produces 3,625 exact snapshots and
3,623 distinct low-memory opcode vectors. This is a different recording from
the 7,614-entry, 31-snapshot recording measured for Iteration 4; do not
combine their measurements. The newer recording continued through gameplay;
the earlier recording ended earlier in program execution, so the counts are
not like-for-like samples of the same run duration or behavior.

Across the low-memory instruction starts, 378 sites have two byte values in
saved generation segments: `$60` (`RTS`) and `$9D` (`STA abs,X`). The `$9D`
operand pair is fixed at each site in the saved segments. These sites form two
dense ranges, each containing 189 addresses spaced three bytes apart:
`$0CF4-$0F28` and `$9DB4-$9FE8`.

The sites do not change in lockstep. Their saved-segment transition schedules
are distinct per site; the recorded sequence contains 5,890 `$60 -> $9D`
transitions and 5,884 `$9D -> $60` transitions. The 378 independent binary
choices have a theoretical product of `2^378`, while the recording contains
3,604 fully evidenced joint configurations. The product is not a claim that
all combinations are reachable.

Some early materialized candidates treat original input-binary bytes at
later-observed instruction starts as additional opcode choices. In 187 of
the toggling sites, that creates an extra value not present in the first
observation or saved code segments. Two other candidate-only variations are
at `$9DAE` (`$26` vs. observed `$9D`) and `$9DB1` (`$2A` vs. observed `$9D`);
neither has a saved alternative. Treat initial-image bytes with no execution
evidence as unknown initial contents, not as observed executable variants.
Do not discard them from memory semantics if a supported execution could
reach them before being overwritten.

The generation-level `Branches` map is aggregated across the run, not indexed
by generation. Static reachability over that union cannot prove which
combination was executable at a particular save point. Saved segments prove
that their represented modified code ran, but do not alone prove that every
cumulative combination is a complete simultaneous image or should select a
separate generated program.

### Small implementation tasks

1. **Extract evidence-backed opcode sites — complete.** The internal
   `collectOpcodeSiteEvidence` helper reports only addresses in the
   first-observed instruction map, keeping original input-image bytes,
   first-observed bytes and saved-segment observations separate. Saved
   observations retain their generation index and are read relative to the
   instruction address, including when a segment starts earlier. Missing
   segment observations remain absent rather than being inferred as unchanged;
   segment bytes at other addresses do not create sites. Focused regression
   coverage verifies mapped versus unmapped input bytes, source separation,
   generation ordering, and segment-relative extraction. The helper target,
   `apple2tc`, and `bash tests/generation-switch-test.sh build` all build/pass.
2. **Define site and variant identity — complete.** An opcode site is a
   first-observed instruction start with more than one execution-backed opcode
   byte. `OpcodeSiteVariant` identifies the opcode, decoded instruction kind,
   addressing mode and size. It includes operand bytes only when the generated
   operation embeds them as constants; runtime-selected operands do not split
   variants. Partial saved operands stay explicitly incomplete, and unknown or
   unobserved variants fail rather than matching approximately.
3. **Test extraction and evidence classification — complete.** Focused
   synthetic coverage verifies an opcode changing and restoring, an
   operand-only change under both static and runtime-selected operand rules,
   an input-image byte without execution evidence, incomplete segment
   evidence, and explicit failure for invalid or valid-but-unobserved opcodes.
   An independent audit of the full Bolo recording confirms 378 sites in the
   two 189-slot ranges, only `$60`/`$9D` saved opcode variants, fixed `$9D`
   operands at every site, and 187 input-image opcode mismatches. The recording
   is not added as a test fixture.
4. **Measure region signatures before choosing a sharing boundary — complete.**
   Materialize each generation prefix over the original Bolo binary, seed
   `FirstInstructions` only where the image is unmapped, and exclude signatures
   containing opcode bytes absent from first-observation/saved-segment evidence.
   This yields 979 and 976 fully evidenced configurations for the two regions,
   and 3,604 joint configurations. Seeding first observations over mapped input
   bytes instead yields 981/981/3,617 and is incorrect: it erases the
   initial-image distinction. These counts motivate sharing but do not prove
   that the address ranges are suitable abstractions elsewhere. Prefer CFG-
   and evidence-based boundaries; do not hardcode Bolo addresses.
5. **Intern identical block or region bodies across candidates — complete.**
   Generation-aware blocks are rendered to an in-memory C string and interned
   by exact emitted-body equality. This conservatively includes instruction
   layout, operands, cycles, generation checks, resume entries and emitted
   side-effect behavior. Each unique body is emitted once as a
   `run_generation_block_N` helper; every candidate retains its own
   block-address switch and calls the interned helper. Generation IDs,
   validity units and selection behavior are unchanged. No Bolo address or
   region is hardcoded.
6. **Validate sharing without claiming runtime improvement — complete.**
   The focused generation-switch suite passes and now asserts that shared body
   helpers are reused while block-address dispatch remains. Its switch fixture
   changed from 29,609 to 25,139 generated bytes (12 dispatch labels share 7
   bodies); the same-block fixture changed from 19,610 to 19,472 bytes and
   emits 3 shared bodies. Both continue to match interpreter RAM, cycles and
   debug/probe events.

   For Bolo cost comparison, a 96-checkpoint sample was built from the full
   recording by coalescing each interval's segment writes into an equivalent
   cumulative overlay. The reduced prefixes were verified byte-for-byte at
   every selected checkpoint; they canonicalize to 83 states. Before sharing,
   generated C was 360,832,717 bytes with 289,969 inline block/resume bodies;
   conversion took 15.32 s and peaked at 438,328 KB RSS. After sharing, C was
   107,119,246 bytes (70.3% smaller), with 3,940 unique body helpers and the
   same 289,969 state/block dispatch labels; conversion took 19.51 s and
   peaked at 462,628 KB RSS. The shared output compiles as GNU C11; the focused
   suite compiles and runs its generated C fixtures. The helper adds modest
   conversion-time and memory overhead in this sample, so the result is a
   source-size improvement with measurable conversion-time and memory overhead,
   not a runtime-performance claim.

   A full-recording generation-cost baseline was stopped after 12 minutes at
   about 4.8 GB RSS before output was complete. Do not treat that partial run
   as a full-recording measurement. The full recording was used for the
   evidence and region-signature audits above; only cost measurements use the
   verified reduced sample. The existing Bolo `$0D06` replay failure remains
   separate and is not claimed to be fixed by body interning.
7. **Review Gate 5 — approved.** The user approved the evidence model and
   block-body sharing results. Iteration 6 remains a separate task; no runtime
   state representation change or unobserved variant composition is included
   in this approval.

## Proposed Iteration 6: compose local opcode-site state

**Prerequisite:** Review Gate 5 approves the evidence model and body-sharing
results. This is a separate, higher-risk runtime change. It replaces the
assumption that one whole-program candidate identifies all code with local
variant metadata only after the small tests establish how independent sites
can be composed safely.

### Iteration 6 implementation status

The initial local-composition implementation is in progress. Opcode-site
variants are resolved from cached opcode/static-operand bytes updated by the
shared memory-write path; generated instruction bodies select the local
variant without enumerating whole-program combinations. Site-opcode bytes are
excluded from whole-state validity constraints and write-transition boundary
checks, allowing same-size variants to remain inline in a basic block.

Only instruction starts and byte values corroborated by `FirstInstructions`
or saved generation segments are eligible local variants. This prevents a
valid-looking opcode found only in the input image from being treated as an
observed executable variant. Overlapping disassembly resumes share a dispatch
only when their emitted continuation code is identical; otherwise generation
fails closed.

The focused `apple2tc` build and `bash tests/generation-switch-test.sh build`
pass. Coverage includes an unrecorded composition of two evidence-backed sites
in one block, fail-closed behavior for mismatched static operands and unknown
local opcodes, and an `RTS`/`STA abs,X` size/control-flow transition. The
existing same-block fixture also verifies that an input-image-only opcode
continues to use a targeted transition check rather than local composition.

A Bolo sample was derived from the current `decoded/bolo/bolo-1.json` by
selecting one first-RTS checkpoint for each of the 378 traced patch sites plus
the final checkpoint. The generated C has 378 local sites (189 in each
189-slot range), each with exactly the evidenced `$60` and `$9D` variants and
its fixed operands. Generation took 2m51s and peaked at 2,172,088 KB RSS; the
output is 476,528,706 bytes. This is a coverage-focused sample, not the full
10,676-generation recording.

An evenly sampled 96-checkpoint recording generated 107,075,094 bytes of C in
21.08s at 465,992 KB peak RSS. The output contains 204 evidenced Bolo sites
(93 in the first range and 111 in the second); each inspected site has RTS and
STA variants with fixed operands. GNU C11 syntax-only validation passed in
8.42s at 1,355,860 KB peak RSS. Generation printed nonfatal invalid-instruction
warnings at `$0090` and `$2017`.

This verifies emitted Bolo dispatch shape, not Bolo runtime support. Exact
cycle/debug/probe parity for the size/control-flow-changing fixture, broader
write/restore sequences, full-recording generation, Bolo replay, and runtime
measurements remain open. The figures above are the Iteration 6 baseline;
Iteration 7 below records the response to review feedback.

1. **Add an independent-site fixture — initial scope complete.** The fixture
   has two same-block sites whose opcode changes are deliberately out of sync.
   It composes a combination absent from the whole-generation recording
   without emitting four copies of the surrounding program. Unknown local
   opcodes remain an explicit failure.
2. **Track local state from writes — initial implementation complete.** Stable
   site and variant IDs are resolved from cached opcode/static-operand bytes.
   The shared low-memory write path updates affected sites; unchanged and
   unrelated writes do not introduce a local variant. Runtime-selected
   operands remain separate from the local static signature.
3. **Emit variant bodies once — initial implementation complete.** Site
   variants are emitted as local switches inside generated block bodies;
   independent sites are not combined into whole-program cases. Existing exact
   block-body interning continues to share identical generated bodies across
   candidates. Iteration 7 measures Bolo-scale output and dispatcher costs.
4. **Preserve basic-block shape where possible — partial.** Same-size
   fall-through variants dispatch inline, with no whole-generation check
   between the modifying store and the site. Different-size/control-flow
   variants are explicit boundaries; the `RTS`/`STA abs,X` fixture verifies
   return versus fall-through memory behavior. Exact cycle/debug/probe parity
   for that fixture and Bolo runtime behavior remain pending.
5. **Test mutation and composition boundaries — partial.** Independent-site
   composition, mismatched static operands, unknown local opcodes, and the
   size/control-flow boundary are covered. Restore/multi-site write sequences,
   writes to later operands, and full register/flag/stack/cycle comparisons at
   equivalent stop points remain to be tested.
6. **Validate Bolo incrementally — partial.** A trace-derived 380-checkpoint
   sample confirms 378 local sites across both 189-slot regions, with only
   evidenced RTS/STA variants and fixed operands. Its 476,528,706-byte output
   took 2m51s and 2,172,088 KB peak RSS to generate. The 96-checkpoint sample's
   107,075,094-byte output passed GNU C11 syntax checking after 21.08s
   generation; full-recording generation, recorded input replay, and runtime
   measurements remain necessary before drawing support or performance
   conclusions.
7. **Review Gate 6 — feedback addressed by Iteration 7.** The user identified
   repeated per-generation PC dispatchers and suggested one dispatcher with
   generation sub-dispatch only where a PC has distinct bodies.

## Iteration 7: one PC dispatcher

### User feedback and implementation

Review found that most `run_generation_N()` functions repeated the same
PC-to-block mapping. The emitter now creates one `run_generation()` and one
PC switch. At PCs where every supported generation emits the same body, the
instruction case is inlined directly; if that PC is supported by only some
candidate generations, an explicit active-generation guard preserves the
old fail-closed behavior. Only PCs with multiple distinct generated bodies
switch on `s_active_generation` and call small `run_generation_block_N()`
helpers. Invalid active-generation IDs are still rejected.

Block cases are interned individually, including resume cases, so distinct
generation bodies can share identical per-PC code without keeping the former
per-generation top-level switches. The existing cycle, branch-target, dirty
state, and targeted-continuation handling remains in each emitted case body.

### Validation and measured effect

The `apple2tc` target builds, and
`bash tests/generation-switch-test.sh build` passes. It verifies both inline
shared code and generation-specific dispatch for differing same-block code;
the existing replay, register, RAM, cycle, debug, and probe assertions also
pass.

For the same 96-checkpoint Bolo sample, output fell from 107,075,094 bytes /
3,353,646 lines to 88,440,862 bytes / 3,065,550 lines (17.4% fewer bytes).
The prior output had 83 `run_generation_N()` functions, 3,928 block helpers,
and 290,047 helper calls. The new output has one `run_generation()`, 677
helpers/calls, and generation sub-dispatch at 288 PCs. Generation took 20.59s
at 472,100 KB peak RSS; GNU C11 syntax-only validation passed in 7.05s at
1,325,592 KB peak RSS. The generator printed a nonfatal invalid-instruction
warning at `$2017`.

The reduction in dispatcher duplication is substantial, but total C shrank
by 17.4% only, and generation/compile memory remains high. This points to
remaining output beyond the old per-generation dispatch tables; do not infer
that Bolo is runnable from syntax validation. Full-trace generation and Bolo
replay remain open.

### Remaining generated-C size analysis

The 88,440,862-byte sample is dominated by validity metadata and candidate
selection, not the new block dispatch:

- `s_generation_validity_constraints`: 39,518,113 bytes (44.7%), with
  2,514,727 emitted entries.
- `generation_match_at_pc`: 42,970,803 bytes (48.6%) and 410,760 lines. It
  emits 2,564 PC cases, 202,812 preferred-candidate branches, 202,812
  non-strict candidate branches, and 405,628 mismatch-counter references.
- Shared variant helpers plus the unified PC dispatcher account for roughly
  4.8 MB (5.4%) combined.

The next strongest size target is replacing the generated per-PC/per-candidate
conditional ladder in `generation_match_at_pc` with compact PC/candidate/unit
tables and a shared lookup loop. Any such change must preserve the preferred
active-generation rule, strict versus non-strict behavior, unique-match
requirement, and ambiguity failures. The 39.5 MB constraint table is the
subsequent target; table compression should be considered only after measuring
the selector refactor. No selector representation change has been made yet.

1. **Use one dispatcher and inline common PC bodies — complete.** Generate one
   outer PC switch, with direct instruction code for a single body and
   generation dispatch only for distinct per-PC bodies.
2. **Preserve unsupported-PC and invalid-generation failures — complete.**
   Candidate-specific PC support remains guarded, and invalid active
   generations retain an explicit diagnostic.
3. **Cover both dispatch shapes — complete.** The focused test exercises
   directly emitted common code and a differing-body same-block PC.
4. **Measure Bolo output — partial.** The 96-checkpoint sample is syntax-valid
   and 17.4% smaller than the prior emitter output; runtime replay and larger
   recordings remain unverified.
5. **Review Gate 7 — size analysis requested.** The largest remaining sources
   are the per-PC candidate selector and validity constraint table; the
   table-driven selector is the recommended next target.

## Next evaluation: directed fixtures and Bolo block alternatives

Before replacing the validity representation, evaluate whether emitted code
matches the intended dispatch granularity. Treat Bolo's RTS/STA patching as the
first measured workload, not as the general model for all self-modifying
programs.

### Directed fixture evaluation

1. **One common body:** provide duplicate and distinct run-data generations
   that all decode a block identically. Confirm the PC body is emitted once,
   with no per-generation body dispatch, and that unrelated writes do not
   cause a body selection.
2. **One changed block:** use a single write to change one block's static code
   from one known body to another. Confirm the change is dispatched only at
   the affected PC (or required continuation), and unaffected blocks stay
   common. Compare registers, flags, stack, RAM, cycles, and debug/probe events
   against the interpreter.
3. **Known alternatives and fail-closed behavior:** verify both alternatives,
   write/restore, unknown opcode and mismatched operand cases. For a block with
   only one known body, an unobserved code mutation must still fail before
   executing stale code.
4. **Separate code sites:** retain the independent-site fixture to ensure
   independently changing opcode sites do not become a whole-program or
   whole-block Cartesian product.
5. **Block continuity:** distinguish a true basic-block entry from resume and
   targeted-continuation PCs. Count dispatches per original block so a block
   is not reported as several independent generation switches just because it
   has multiple safe continuation points.

### Bolo source-shape evaluation

Regenerate both the evenly sampled 96-checkpoint recording and the
378-site/380-checkpoint coverage sample with the same emitter revision.
Classify every emitted PC by original block-entry versus resume/continuation,
then report:

- total translated PCs and original basic blocks;
- PCs/blocks with one common body versus multiple distinct bodies;
- body alternative count per changed block, separating local opcode-site
  switches from generation-specific body dispatch;
- the addresses and runtime values that discriminate each body alternative;
- which writes cause those values, including the writer PCs/instructions from
  the longer [Bolo write trace](../../../gssquared/build/bolo.csv);
- for blocks with multiple mutable opcode sites, whether one write reliably
  acts as a final/commit write or whether all discriminator bytes must be
  validated before selecting the new body;
- generated source bytes, validity-selector/table bytes, helper/call counts,
  generation time, and peak memory.

**Expected shape to test, not assume:** most Bolo code should have one body
independent of generation. Roughly 200 changed blocks are expected to have
exactly two alternatives, RTS (`$60`) and `STA` (`$9D`), selected by the
single opcode-byte write from other code. Existing counts are not yet block
counts: the evenly sampled recording contains 204 evidenced opcode sites, the
coverage sample contains 378 sites, and the current 96-checkpoint output has
288 PCs with generation-specific bodies. Resolve how these numbers relate
after separating block entries, resume PCs and local opcode sites; do not
equate one opcode site with one basic block.

#### Initial 96-checkpoint findings

The current output has 2,564 translated PCs selected by the validity matcher,
3,539 unique original block starts, and 77 resume PCs. All 288
generation-specific body-dispatch PCs are original block starts; none are
resume PCs. The per-PC body alternatives are 187 two-body cases and 101
three-body cases.

All 204 evidenced local opcode sites are among those dispatch PCs. At each,
the helper bodies contain the same instruction sequence after removing
block-cycle placement: the local RTS/STA site switch is repeated inside
multiple generated block helpers. For example, `$9DB4` has three emitted
bodies with the same RTS/STA operations but `CYCLES` base charges of 0, 5,
and 6, with compensating instruction-cycle deltas. This normalization is only
a source-shape observation, not proof those bodies can be merged: `CYCLES`
dispatches debug/probe events before the deltas are applied.

Of the other 84 dispatch PCs, four have the same instruction sequence with
different block/cycle placement, one has a prefix-versus-extended block
(`$1100`), and 79 have different instruction sequences, mostly in `$9Dxx`-
`$9Fxx`. At `$9DAE`, for example, the input image decodes as the original
`ROL`/`DEC`/`ROR` code, while `FirstInstructions` records `STA $4000,X` and a
saved segment installs that STA sequence. `--generation-state=0` retains the
input-image instructions.

The source provenance changes how traces may be compared. Per
[`decoded/bolo/README.md`](../../decoded/bolo/README.md), `bolo.b33` relocates
its second image part out of the HGR page; `bolo-relocated.b33` is a manually
saved post-copy image, and `bolo-patched.b33` adds a preamble. The user
clarified that `bolo-1.json` is from a run of `bolo-relocated.b33`, while
`bolo.csv` likely records the base `bolo.b33` startup. Do not align their
startup chronology. Compare them only after the code overlay is installed.

The base relocation itself can be validated independently. `bolo.b33` loads
at `$1100` through `$80FF`; the relocated image's destination bytes exactly
match copying `$4000`-`$7FE2` to `$6000`-`$9FE2` (16,355 bytes, offset
`+$2000`). In the CSV, `$1127` (`STA ($92),Y`) writes every destination byte
exactly once in strictly descending order, from `$9FE2` at cycle `0000B3F638`
to `$6000` at `0000C03527`; every value matches `bolo-relocated.b33`. The
first instruction fetch anywhere in the destination range is `$9233` at cycle
`0000C0355E`, 55 cycles after the last copy store. No instruction fetch in
that range occurs during the copy in this trace. After the final store, the
copy loop completes and calls `$9233` at cycle `0000C03558`; this is the
control-flow boundary immediately before execution of the relocated code. The
final write at `$6000` changes the base byte `$BD` to `$00`, but `$6000` is not
a `FirstInstructions` PC; an explicit write sentinel there would require
tracking a non-code write. For this trace, dispatch at `$9233` is stronger
evidence that the copy completed; neither boundary should be assumed for other
paths without validation.

The copy is a code-and-data relocation, not merely a data move. In the base
CSV, 3,381 distinct instruction PCs execute in the mapped destination portion
`$6000`-`$80FF` and 1,962 in the added extension `$8100`-`$9FE2`. Separately,
the relocated JSON has 4,409 `FirstInstructions` PCs in the full destination
range; 4,372 have an opcode different from the base image at that address
(2,469 in the mapped portion, 1,903 in the extension).

The relocated JSON does not contain the base relocation as saved code
segments. Its code segments touch only 565 distinct bytes in the destination
range, all `$9DAE`-`$9FE2`, and none in `$6000`-`$80FF`; those are later
RTS/STA patches. This follows from the materializer: it does not overwrite
mapped bytes with `FirstInstructions` ([`Disas.cpp`](../../tools/apple2tc/Disas.cpp#L496))
and only applies saved code segments afterwards
([`Disas.cpp`](../../tools/apple2tc/Disas.cpp#L522)). The generated
[`generation_track_write`](../../tools/apple2tc/PrintSimpleC.cpp#L944) hook
tracks addresses represented in the candidate validity table, not arbitrary
memory ranges. Therefore, pairing this relocated-image JSON with base
`bolo.b33` cannot create a valid post-copy candidate for the 2,469 changed
instruction starts in mapped `$6000`-`$80FF`. Writes may invalidate any
emitted base-code constraints there, but the relocated opcode bodies are not
available to select; a base-image run-data capture or explicit relocation
state is required before claiming base-Bolo support. The `FirstInstructions`
data can seed observed bytes in the unmapped extension, but it does not encode
the complete 16,355-byte copy.

A fresh base-image collection is feasible without gameplay input:

```sh
build/tools/a2run/a2run --collect --frames=800 \
  --out=/tmp/bolo-base-capture.json decoded/bolo/bolo.b33
```

It reached `$9233` and recorded 3,690 `FirstInstructions` entries, 2,032
generations, and 3,075 instruction PCs in the relocation destination. Of the
1,981 mapped destination PCs, 1,945 first opcodes differ from the base image.
The first saved generation is at `$961A`; its 48 segments contain 3,136 bytes
and cover only 923 of those 1,945 changed mapped opcode sites. Across all
generations, segments intersect 9,188 destination bytes. This shows that a
base run captures useful relocated code evidence, but the collector saves it
incrementally when already-executed code is modified; it does not emit a
coherent relocation state at the earlier `$9233` entry.

No new collector option is needed for the atomic capture: the existing
`a2run --snapshot-at=<PC> --snapshot-out=<path>` takes a one-shot 64 KB RAM
snapshot and a `.regs` sidecar at the first arrival, and fails if the PC is
never reached. The directed self-modifying fixtures in
[`generation-switch-test.sh`](../../tests/generation-switch-test.sh) already
exercise this facility. A Bolo capture at the trace-supported boundary is:

```sh
build/tools/a2run/a2run decoded/bolo/bolo.b33 --collect --frames=800 \
  --snapshot-at=9233 --snapshot-out=/tmp/bolo-postcopy.ram \
  --out=/tmp/bolo-postcopy.json
```

This was run with no key replay. The sidecar reports `pc 9233`, and all 16,355
bytes at `$6000`-`$9FE2` exactly match the source bytes `$4000`-`$7FE2` copied
by Bolo. This is a coherent, atomic capture distinct from the ordinary JSON
generation segments. However, the snapshot is not necessary to recover every
opcode that the base run actually executes. In this same 800-frame capture,
all 1,945 mapped destination PCs whose copied opcode differs from the base
eventually have that copied opcode in `generations[].code`; cumulative states
2026-2031 all match the copied opcode at those sites. The first generation at
`$961A` had only 923 because the collector records code incrementally as it is
executed and saved.

There is a precise exception: 189 PCs in `$9DAE`-`$9FE2` have copied opcodes
that never appear in any generation segment. Their first observed opcodes are
the patched `$9D`/`$60` forms (184/5 in this capture), so the copied bytes were
overwritten before their first fetch. The long CSV independently shows writes
to these sites before the first fetch in its trace. If those copied bytes are
never executed, generation-aware code needs the observed `$9D`/`$60` bodies,
not the pre-patch bytes. If another path executes them before patching, a
recording must exercise that path or the snapshot can supply the missing
evidence.

Thus `$9233` snapshot capture is a useful exact-memory cross-check and a
fallback for code overwritten before first fetch, but it is not required for
the currently observed Bolo instruction bodies. Do not integrate the full RAM
dump as executable code; first validate that the base run-data alone supplies
the alternatives needed by generation-aware dispatch. The `$9233` checkpoint
is specific to the observed Bolo startup path, not a generic relocation
completion rule.

For that steady-state comparison, 189 instruction addresses in
`$9D00`-`$A000` have different opcodes in `bolo-relocated.b33` and
`FirstInstructions`. After each address's first saved `$9D`/`$60` write in
the JSON, its observed values are only `$9D` and/or `$60`: 187 addresses have
both values and two have only `$9D`. The CSV fetches all 189 addresses. At 170
addresses the fetched-opcode set exactly matches the post-overlay JSON set
(168 have both RTS and STA; two have only STA). At the remaining 19, CSV sees
only STA while JSON also records RTS. Thus every CSV steady-state opcode is
represented by the JSON, but the gameplay trace covers fewer RTS variants.
This is address-by-address steady-state evidence, not proof the two startup
paths are equivalent.

Separately, the CSV's own base-binary startup shows that all 189 addresses had
been written before its first fetch in the range (`$9DAE` at cycle
`00017DF42F`); their latest values were 188 `$9D` opcodes and one `$60`. The
last write before that fetch is at cycle `00017DF41D`, from `$960F`
(`STA ($E3),Y`), writing RTS. This is evidence about the base trace only and
must not be used to infer the relocated JSON run's startup order.

#### Representative unpatched gameplay run: body inventory

The user-provided
[`bolo_unpatched.json`](../../decoded/bolo/bolo_unpatched.json) records
gameplay from the base image. It contains 5,995 `FirstInstructions` PCs, 30,703
generation entries, 45,173 code segments and 85,959 saved code bytes.
Materializing `FirstInstructions` plus generation segments cumulatively finds
375 instruction PCs with two observed opcodes, all `$60` (`RTS`) and `$9D`
(`STA abs,X`). Their operands are fixed at each PC. The first observation is
`$9D` at 371 sites and `$60` at four:

- 189 sites are `$0CF4-$0F28`, every three bytes.
- 186 extension sites are `$9DB4-$9DDE` (15), `$9DE4-$9E50` (37),
  `$9E56-$9EC2` (37), and `$9EC8-$9FE8` (97). The holes are `$9DE1`,
  `$9E53`, and `$9EC5`.

All 375 sites occur in `BranchTargets` and as origins in `Branches`; every
recorded outgoing target is `$9618`, the return continuation for the RTS form.
The branch map also associates `$9615` with 380 observed destinations. Its
first-observed bytes are `JSR $0E44` with `operandChanged=true`; those
destinations include 373 mutable sites. The two mutable sites not in that
destination set are `$9DDE` and `$9E50`; the other seven destinations are the
fixed-opcode PCs `$0CEE`, `$0CF1`, `$9DAE`, `$9DB1`, `$9DE1`, `$9E53`, and
`$9EC5`. This is evidence for one self-modifying call site that can enter many
locations in the screen-write sequences, not for 375 independent
generation-selected bodies. At a mutable site, `RTS` returns to `$9618`, while
the fixed-operand `STA abs,X` falls through. The stores at representative
sites target `$2800` (`$0CF4`) and `$3BD0` (`$0F28`) in HGR page 1, and
`$4800` (`$9DB4`) and `$5BD0` (`$9FE8`) in page 2. This supports the
interpretation that RTS temporarily suppresses screen writes rather than
selecting unrelated code.

Across the cumulative JSON segments there are 29,138 observed site-value
changes, evenly split between `$60 -> $9D` and `$9D -> $60`. These are changes
seen in saved code snapshots, not a direct count or timestamp of stores. Of the
generation entries, 30,701 have writer PC `$961A` with `A=$9D` and `Y=$00`;
the instruction is `STA ($E3),Y`. The remaining two entries are the empty
initial record at `$1100` and the final empty record at `$7074`. The collector
saves a generation only when a store targets an already-executed instruction,
so its saved PC is not a complete list of all stores or a per-site write log.

The longer CSV supplies that missing writer evidence, but not a chronology to
align with this JSON run. In that trace `$9584` (`STA ($82),Y`) and `$9586`
(`STA ($84),Y`) each initialize their respective 189- and 186-site ranges with
`$9D`. The steady-state writers `$960F` and `$961A` are both `STA ($E3),Y`:
the former writes `$60`, the latter `$9D`; each was recorded 14,011 times over
355 sites. The CSV's `$1127` relocation is a separate startup operation:
184 of the high-range sites lie inside its `$6000-$9FE2` copy extent, while
`$9FE5` and `$9FE8` are beyond it. The CSV and JSON therefore agree on the
two-opcode writer pattern, but differ in coverage; do not use their event
counts or startup order as interchangeable evidence. The 20 sites not toggled
by the two steady-state writers in this CSV still have both opcode variants in
the gameplay JSON.

The state-specific disassembly probe is useful only when its scope is explicit.
The cumulative state at index 15,653 has all 375 mutable sites in `$9D` form,
and `--generation-state=15653 --asm` lists all 375 as `STA abs,X` instructions.
At index 30,702, the final cumulative state has 371 `$9D` sites and four `$60`
sites. State 0 retains the original input-image instructions and is not a
post-relocation body inventory. Also, neither the `--generation-state` nor
all-generations `--asm` `Code range` heading count is a basic-block count:
state mode does not add `BranchTargets` as work, and the assembly printer
suppresses a heading when one `AsmBlock` begins exactly where the preceding
block ends. Count actual block entries and their targets, not these headings.

The 380 destinations from `$9615` provide a concrete entry inventory for the
two sequences: 373 mutable PCs plus seven fixed-opcode PCs. In the all-`STA`
state the mutable instructions are laid out as two near-contiguous runs, with
the three fixed high-range PCs `$9DE1`, `$9E53`, and `$9EC5` between them.
Two mutable sites, `$9DDE` and `$9E50`, are not direct destinations from
`$9615`; the recording has no incoming `Branches` target for either, so treat
them as fall-through candidates unless another entry is established. The next
body inventory should trace each dynamic-call entry through its fall-through
suffix to the first RTS/return, and compare those suffixes across observed
opcode vectors. This distinguishes shared contiguous code from the many valid
entry PCs without assuming that each site is an independent generated body.

One separate complication is operand self-modification. `FirstInstructions`
marks 21 PCs with `operandChanged`; six also show operand-byte alternatives in
saved segments: `$699A`, `$834B`, `$89C4`, `$8A33`, `$9362`, and `$93E6`.
These do not add opcode variants to the 375-site inventory. The current emitter
already treats recorded operand changes as dynamic operands, distinct from
opcode selection, but those PCs still need to be accounted for in source-shape
and replay validation. Do not infer that the remaining blocks are all static
until those dynamic operands are classified.

#### Source-shape implication: local choices, global candidates

The current emitter recognizes the 375 PCs as local opcode sites, emits a
per-site state and a two-case body switch, and treats each RTS/STA site as a
boundary with a continuation at `$PC+3` for STA. That matches the observed
one-instruction alternatives and avoids a whole-program code body per opcode
site.

The run-data control flow adds an important qualification: the modified JSR at
`$9615` can target 373 of those sites, and the STA alternative then falls
through through the surrounding sequence. A body inventory must therefore
compare the code suffix reached from each target and identify its first RTS,
not count each local opcode choice as a separate whole body. The two
fall-through candidate sites and the seven fixed-opcode call destinations
must remain in that analysis.

It does not, by itself, collapse whole-state candidates. The 30,703 recorded
states contain 5,361 distinct joint vectors across just these 375 opcode bytes.
Each distinct vector is a different full-memory snapshot, so the existing
pre-disassembly snapshot canonicalizer must retain at least 5,361
representatives. The later `sameCode()` comparison also requires equal
instruction sizes at local opcode sites; `$60` RTS has size one and `$9D` STA
has size three, so candidates with different site vectors cannot merge there
either. Other code differences may raise the representative count further.
This is a source-and-run-data lower bound, not a measured generated-C size or
an exact count of emitted helpers.

Do not run full C generation on this 30,703-entry recording yet. The next
source-shape step is to measure candidate and body counts without emitting the
full file, then design any candidate factoring so it preserves the currently
supported joint-state set and still rejects unknown combinations. A local
site switch is not evidence that arbitrary products of site alternatives are
safe.

A source-level comparison of the generated 96-checkpoint C also separates
the startup candidates from steady-state body shape. Among 288
generation-specific block-entry PCs, 80 have multiple instruction sequences
after ignoring `CYCLES` placement: 70 have a unique candidate-0 body, and the
other ten differ between candidate 1 and candidates 2-82 (including the
prefix/extended case at `$1100` and partially overlaid `$9Fxx` code). Once
candidates 0 and 1 are excluded for this *analysis only*, all 288 PCs have one
instruction sequence across candidates 2-82. This does not justify discarding
startup states: the base binary has its own relocation path, and the JSON
recording begins from a different image. It does show the 288 current switches
are not 288 independent steady-state body alternatives; investigate startup
replacement separately from post-overlay RTS/STA site selection. Preserve
cycle/probe timing and fail-closed behavior while doing so.

Source-shape and syntax-only validation have passed for the reduced sample.
The next evaluation should keep the base binary's relocation transition
separate from the relocated run-data's startup overlay and steady-state
RTS/STA changes. Crosswalk candidate-0/1 body differences to those transitions
before deciding whether any startup candidate can be pruned. Then validate
cycle/probe timing and compare generated output with `a2run` at equivalent
PCs, recording RAM/register/cycle/probe differences. Sparse sample syntax
validity alone is not Bolo runtime validation. Do not start a full-recording
build until source and compiler resource costs are understood.

### One-write trigger versus complete block signature

For each block whose emitted body can change at multiple opcode addresses,
evaluate two distinct policies:

1. **Sentinel/commit-write policy:** one selected opcode write, perhaps the
   last write in a patch sequence, triggers selection of the new block body.
   This is compact, but is safe only if all other required bytes are already
   in the expected state before the sentinel can cause execution of that body.
   Test whether the writer order is invariant across recorded transitions and
   whether control flow can reach the block between the first patch write and
   the sentinel.
2. **Complete-discriminator policy:** track the current values of every
   mutable opcode byte used to distinguish the block's known alternatives.
   Select only when the complete discriminator tuple matches a known body;
   an incomplete or unknown tuple must not execute a guessed alternative.
   This costs more per write or at block dispatch, but does not infer unwritten
   bytes from a sentinel event.

The base Bolo relocation is a useful, separate test case: `$1127` copies the
overlapping range in descending order, no destination instruction executes
during the copy, and control flow calls `$9233` only after the last store.
This supports a control-flow completion boundary for this trace, not a generic
last-opcode-write rule. The final store is to `$6000`, which is not an observed
instruction PC, so it is not itself an opcode discriminator; any use as a
sentinel would need explicit tracking of the non-code write. Compare this
trace-specific boundary with complete-signature validation before adopting a
commit-write policy.

Use the directed multi-site fixture to write the sentinel first, last, and
not at all; execute the block between writes; then restore bytes in different
orders. Compare observed behavior with each policy. For Bolo, reconstruct
per-address write order and byte values from the long trace, group sites by
original block, identify any candidate sentinel, and look for executions of
the affected block during partial updates. Treat trace-consistent ordering as
evidence for the recorded run only, not proof for all gameplay paths.

The safer default is to let any write to a relevant byte mark only its
dependent block dirty, then validate the complete small discriminator tuple
at the next dispatch. This avoids selecting an alternative on every write
while still observing all relevant mutations. A sentinel can be an additional
hint or eager-resolution trigger, but cannot replace invalidation for other
relevant writes unless the ordering/control-flow invariant is established.
Compare generated metadata size, write-path cost, block-entry cost, and
fail-closed coverage for both policies. Do not implement the sentinel policy
merely because its current trace ordering looks convenient.

### Broader replacement pattern (future, not the current driver)

The EOS example may replace a long contiguous range with one new code block,
unlike Bolo's repeated RTS/STA patches. Keep the representation capable of
grouping a coherent multi-instruction body change into one block alternative;
do not create a generation switch for each changed byte or instruction merely
because it is individually tracked. Still, do not treat a sequence of writes
as atomic: select or resume only at a boundary supported by execution and
write evidence, and fail closed if partially written code can execute. Add a
directed contiguous-range replacement fixture when that workload is taken up;
it is not a primary implementation driver until such a case is encountered.

## After review

Update the living design, this plan and
[`2026-11-23-context.md`](../../2026-11-23-context.md) after each accepted
iteration with the exact implementation, measured output and limitations.
Do not mark later steps complete without their tests and human review.
Broader state coverage, independently changing regions, shared blocks,
language-card mappings, IR/IRC1 and realistic game measurements remain
separate follow-up work.
