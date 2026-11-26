# Generation-aware Simple C: block-oriented dispatch implementation plan

Status: **Iteration 3 approved at Review Gate 3; Iteration 4 Tasks 1-5
implemented and validated; Review Gate 4 is pending.** Broader state and
layout combinations remain unproved.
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

## After review

Update the living design, this plan and
[`2026-11-23-context.md`](../../2026-11-23-context.md) after each accepted
iteration with the exact implementation, measured output and limitations.
Do not mark later steps complete without their tests and human review.
Broader state coverage, independently changing regions, shared blocks,
language-card mappings, IR/IRC1 and realistic game measurements remain
separate follow-up work.
