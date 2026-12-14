# Generation follow-up implementation plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and decisions; it is not an active plan. Open work from it is tracked in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

## Status (2026-12-13)

Phases 2, 3 and 4 and items 1.5 and 1.7 are done (see each section). Items
1.1-1.4 and 1.6, Phase 5 and the open items of the phase plans are collected,
with their dependencies, in the
[generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

## Purpose

This plan starts after the generation-code simplification and
generation-performance work. It deliberately does not repeat their completed
variant-table or performance tasks.

The historical derivation is in
[Generation-aware Simple C: implementation history](2026-11-26-code-generation-local-validity-implementation.md).
Measured performance and its accepted stop points are in
[Generation-aware generation performance plan](2026-12-11-generation-performance-plan.md).

## Ordering

Phase 1 contains bounded follow-ups and may be executed in any convenient
order. Phase 2 is the first of three major implementation steps, Phase 3 is
the second, and Phase 4 is the third:

1. Small integration and evidence improvements.
2. Large replacement views and whole-dispatch transitions.
3. IR and IR-C support.
4. Language-card support in generation-aware output.
5. Final compatibility validation and cleanup.

Do not begin Phase 2 by maintaining another parallel production emitter. Do not
begin Phase 3 without the backend-independent `VariantPlan` contract. Do not
begin Phase 4 until large replacement views can represent a bank or mapping
change.

## Standing requirements

All phases must preserve:

* exact decoding, fall-through, invalid and misaligned semantics;
* deterministic output independent of run-data argument order;
* source-local recording provenance and no inferred transition between files;
* fail-closed handling for unseen opcode/site tuples;
* the recording-coverage assumption for unobserved PC changes;
* cycle, RAM, register, probe and yield ordering;
* bounded parsing or planning structures, with explicit budgets;
* generic behavior derived from measured 6502/Apple II behavior, not addresses
  or layouts belonging to one program.

## Phase 1: bounded carry-over work

### 1.1 Reconcile multi-recording startup metadata

Recent code rejects different startup registers, Disk II state and
language-card startup images, but it is not yet documented as a complete
merge policy. Audit `BaseStats`, `generations[0].regs`, `LanguageCardStart`,
`Disk2Mounted`, decimal-mode flags and any fields added later.

For every field, classify it as:

* required to be equal across sources;
* source-local and never merged;
* safe to derive from one selected source;
* or unsupported for multi-source generation.

Add path-specific diagnostics and focused tests for each conflicting
cross-source field. Decide whether equal `BaseStats` may be represented by
the first sorted source or whether a first-class merged startup object is
needed. Do not concatenate source histories and do not synthesize a startup
state from conflicting fragments. If the existing equality checks already
cover the complete consumed contract, close this task with tests and
documentation rather than adding new data structures.

### 1.2 Discover dynamic control-flow targets

Manual `--code-at` assertions currently cover runtime-computed JMP/JSR edges
that a recording may not expose. Reproduce a bounded dynamic-target case
without a program-specific address dependency and inventory:

* observed `Branches` and `BranchTargets`;
* instruction and operand variation;
* caller/source/generation provenance;
* data-flow or table candidates;
* mutable and ambiguous target data;
* targets observed but not materialized.

Choose a bounded evidence policy. Prefer actually taken targets, carry their
byte and generation provenance, and retain `--code-at` as an explicit
override. If static table analysis is added, define what makes a candidate
complete, how mutable tables invalidate it, and why an inferred target is not
reported as an observed execution.

Implement and test:

* self-modified absolute JMP;
* indirect JMP;
* table-selected JSR/JMP;
* observed and unobserved alternatives;
* an unknown or mutable target that must fail closed.

The result must add real CFG edges without inventing a chronology or silently
filling a missing target from another run-data file.

### 1.3 Add a command-line generation consumption limit

Add an `apple2tc` option for processing a leading generation count directly
from a run-data file, provisionally
`--run-data-generations=N`.

Define one clear count contract:

* N is positive and includes generation zero;
* omitted means consume all;
* N above the available count is either rejected or diagnosed and capped, but
  never silently renamed as an exact prefix;
* multiple files receive the same limit if only N is provided
* --run-data-generations=N,M,O,P can be used to specify different limits
  for different --run-data input files (N, M, O, P, ... map to data files
  in the order --run-data files are provided on the command line)
   * does this motivate a change to multiple --run-data file syntax - e.g.
     move to --run-data=1.json,2.json,3.json so the mapping is more obvious
     (and there's less typing for the end user)
* generation-indexed evidence and aliases remain aligned;
* global `FirstInstructions`, `Branches` and `BranchTargets` retain the
  recording-wide semantics of `runtrim.py`;
* invalid retained and discarded data follow one explicitly documented
  validation policy.

Apply the limit before representative discovery, materialization and planner
work. Measure separately from file I/O and full JSON parsing; do not claim to
terminate input early while `nlohmann::json` still parses the complete file.

Compare N=1, an intermediate N and the full count against `runtrim.py`.
Validate output semantics, startup checks, error paths, multi-file handling,
selected state bounds and malformed evidence. Document the distinction between
a CLI-limited prefix of a full recording and a recording collected with N as
the collection limit.

### 1.4 Add a repeatable decoded-example workflow

Create a small script or documented command layer for collecting and generating
a named `decoded/` workload. It must accept an explicit build directory,
input/image, replay input, frame/instruction limits, ROM/disk options,
`--code-at` data and output directory.

Capture provenance rather than guessing it: hashes and paths for tools,
images, recordings, keys, disks and code-at files; exact commands; requested
and actual generation counts; exit status; and backend selection. Outputs must
be collision-safe and disposable by default. Refuse to overwrite committed or
user-owned files unless overwrite is explicit.

Use the Phase 1.3 prefix option when available and `runtrim.py --compact`
or `--generations` only as a clearly labeled fallback. Verify two independent
runs, record the strongest reproducibility actually achieved, and document
missing EOS/external inputs without copying private data into the repository.

### 1.5 Handle Ctrl characters in windowed keyboard input - done

Trace `a2emu` keyboard events through the shared host input path. Translate
Ctrl+A through Ctrl+Z to ASCII `0x01` through `0x1A`, with special attention to
Ctrl+S (`0x13`), while preserving printable and modified-key behavior.

Determine the frontend's supported representation for Ctrl+Space, Ctrl+digit
and punctuation controls. Test:

* Ctrl+S and unmodified S remain distinct;
* values reach the emulated keyboard latch unchanged;
* no other frontend's input behavior changes;
* repeat, focus and modifier edge cases do not enqueue stale bytes.

### 1.6 Explore keyboard-dependent paths

Investigate an opt-in emulator-side exploration mode that forks from a pending
`$C000` keyboard read. Bound forks, instructions, frames and queued candidates.
Include printable 7-bit ASCII and control characters.

Keep synthetic exploration evidence distinct from an ordinary observed run:

* define its serialization and provenance;
* prevent it from being described as real user input;
* define how disassembly and IR may consume it;
* do not let it silently invent cross-history transitions.

Validate it with a deterministic keyboard-dispatch fixture. Ordinary collection
must remain unchanged when this mode is absent.

### 1.7 Make generation-aware Simple C the default

**Done (2026-12-13)** for all three back ends in Stage I10 of the [IR and IR-C generation plan](2026-12-13-ir-generation-plan.md);
the workflow matrix is `tests/apple2tc-workflow-matrix.sh`.

Build and preserve a CLI workflow matrix for:

* no run-data and empty or old recordings;
* `--no-gen`;
* ROM input;
* `--code-at`;
* `--inline-str`;
* repeated `--run-data`;
* language-card rejection until Phase 4;
* option ordering and unknown-option behavior.

Route ordinary one-body and multi-body inputs through the shared planner.
Keep `--generation-local-validity` as a compatibility alias during the
transition. Make the absence of the flag select the same generation path, and
retain the pre-generation disassembly/output path only for explicitly unsupported
workflows that have a reviewed no-run-data contract.

Compare generated output, compile cost, runtime, diagnostics and replay. Remove
obsolete emitters and comparison branches only after the workflow matrix
passes.

## Phase 2: large replacement views

**Status (2026-12-12): implemented** as per-region version dispatch, not
whole-program views; see the
[replacement regions plan](2026-12-12-replacement-regions-plan.md) (design,
Section 9 results, and the Gate 2 items). Inference, per-region units and
signatures, and emission are in `apple2tc` and on by default for generation
output (`--no-replacement-regions` disables them). Unpatched Bolo generates with
1 unsupported entry instead of 420. Open items: frame-hash parity with the
interpreter for unpatched Bolo is not established, and EOS/pinball generation
still stops at the language-card write (Phase 4).

### 2.1 Establish replacement-view evidence

Collect bounded examples of Bolo relocation and EOS disk-loaded code or small
extractions that preserve their control-flow properties. Inventory changed
extents, gaps, incoming/outgoing entries, writer chronology, code execution
during installation, and the mapping context.

Compare compatible recordings separately. Report overlap, disagreement and
provenance. Saved-segment order is evidence, not proof of an atomic commit.

### 2.2 Define view discovery and promotion

Specify a deterministic, measured policy for promoting many changes into one
replacement view. Compare:

* changed bytes and executable bodies;
* local dispatch count and site count;
* generated cases and object size;
* planning/runtime cost;
* uncertainty at boundaries and gaps.

Distinguish a coherent replacement from many independent patches. A threshold
may be used for performance only after correctness and evidence support a view.
Partial or conflicting evidence must remain local or fail closed.

### 2.3 Construct and validate successor views

Build a complete successor from its predecessor:

* retain unaffected code and local alternatives;
* replace the evidenced region;
* preserve mapping, entry/edge and provenance;
* support witnessed restoration or a later successor;
* share immutable data without aliasing mutable updates.

Define exact invalidation after writes and mapping changes. A one-write sentinel
is not proof that a replacement is complete. Common unaffected code may execute
during installation, but execution must not commit to an unsupported partial
view.

### 2.4 Emit whole-view dispatch

Emit one self-contained PC dispatch shape per supported view. A function per
view is one implementation option; shared emitted bodies are allowed if the
selected view remains complete.

Specify transfers for:

* calls and returns across views;
* dynamic targets;
* same-block writes;
* reset and host mutation;
* cycle/yield/probe boundaries;
* restoration to a prior view.

Prevent stale cached choices, recursive dispatcher growth and unbounded
view proliferation.

### 2.5 Test and measure

Add focused partial-installation, ambiguous-signature, restoration, unrelated
writer and old-option leakage fixtures. Validate a representative large
replacement against `a2run`, and measure view/body/case counts, source and
object size, generation time, peak RSS and replay cost for bounded and long
recordings.

Gate 2 requires proven transition semantics and representative parity. A
program compiling successfully is not sufficient.

## Phase 3: IR and IR-C

**Implemented (2026-12-13):** see the [IR and IR-C generation plan](2026-12-13-ir-generation-plan.md) (Stages I0-I12, results in its
Section 10). Section 1.7 is done there (Stage I10), and Phase 5.3 can now delete
the `--generation-local-validity` remnants in old plans only; the single-state
path and the legacy language-card mapping remain for old-format recordings
(decision D1).

### 3.1 Map the variant contract into IR

Audit `GenIR`, CFG construction, SSA, DCE, simplification, register liveness
and IRC1 lowering. Map:

* each virtual block/body to an IR identity;
* per-entry plain/table selection;
* dynamic operands;
* failure rows;
* successor and fall-through identity;
* writes and view transitions.

Use `VariantPlan` outputs directly. Factor common analysis only where both
Simple C and IR-C require it; keep Simple C formatting in its writer.

### 3.2 Preserve side effects and ordering

Define IR effects for memory writes, code validation, mapping changes, probes,
cycle charging and yield. Add an optimization regression proving a tracked
write remains before body selection. Audit transformations that may hoist,
eliminate or duplicate a validation or mapping operation.

### 3.3 Add focused IR-C fixtures

Start with:

* one shared body;
* a distinct alternate body;
* a dynamic operand;
* an independent site;
* an unknown-tuple rejection;
* a same-block write and overlay;
* a large replacement view with surviving code;
* partial installation rejection.

Compare registers, RAM, cycle events and stop/PC checkpoints with the
interpreter at relevant optimization levels.

### 3.4 Validate a decoded program

Generate an available `decoded/` example as soon as its required subset works.
Report the first unsupported operation instead of weakening assertions. Compare
bounded execution checkpoints and measure generation, compilation and replay
cost. Gate 3 is shared-analysis reuse plus interpreter parity, not merely an
IR dump.

## Phase 4: language-card generation

**Implemented (2026-12-13)** as language-card store units; see the
[language-card plan](2026-12-12-language-card-generation-plan.md) (Stages L0-L9;
L10, regions inside card RAM, waits for evidence).

Language-card generation is currently a separate experimental Simple C path.
It overlaps the `$D000-$FFFF` ROM/input region, and Phase 2's replacement views
are a prerequisite for representing read-bank and mapping transitions.

### 4.1 Inventory current mappings

Audit `a2io`'s `a2_language_card_t`, soft-switch decode state, visible RAM
blocks, ROM data, startup restoration and generated `io_*` wrappers. Map all
existing consumers in:

* interpreter memory reads and writes;
* collector snapshots;
* `Disas` peeking, writability and ROM restrictions;
* Simple C initialization and memory definitions;
* `GenIR` and IR-C, once available.

### 4.2 Define physical and visible memory

Stop treating the address range `$D000-$FFFF` as uniformly ROM. Define separate
physical stores and a visible mapping for the language-card bank-1, bank-2,
high-RAM and ROM choices. Include the prefetch/soft-switch effects already
modeled by `a2_language_card_decode_peek`.

Specify how:

* byte and instruction reads follow the currently visible mapping;
* writes target the selected writable physical bank and honor protection;
* a mapping switch invalidates or selects a large replacement view;
* code crossing a mapping boundary is identified;
* startup `LanguageCardStart` initializes every required store;
* host pokes and generated writes use the same mapping helpers.

### 4.3 Integrate language-card access with generation

Replace generation-specific `$D000-$FFFF` special cases with a narrow
memory-mapping abstraction shared by planner and runtime access. Do not expose
the language-card implementation as repeated ad-hoc conditionals in
`PrintSimpleC.cpp`. As much as possible, reuse the existing a2io language_card
code rather than reimplmeneting that support for apple2tc use.

Route generated peeks, pokes and instruction-body selection through the same
state transition semantics as `a2io`:

* reads from the visible ROM or RAM view;
* writes to the selected bank when allowed;
* soft-switch state changes;
* view selection at safe code boundaries;
* explicit failure for an unrepresented mapping or partial transition.

Decide whether a mapping-sensitive region emits independent view bodies or
reuses Phase 2's whole-dispatch mechanism. The likely default is the latter,
but measure the effect before retaining duplicated dispatch.

### 4.4 Add language-card acceptance coverage

Build focused tests for both 4 KiB banks, the 8 KiB high region, ROM selection,
read/write protection, odd/even soft-switch prefetch semantics, same-bank writes
to code, execution after a mapping switch, restoration and unknown-state
rejection. Add an interpreter-versus-generated replay for a recording with
`LanguageCardStart` and at least one evidenced runtime mapping change.

Then run a real ROM/language-card workload where available. Compare memory,
registers, cycles and stop PCs. Gate 4 requires mapped memory fidelity, not
only successful compilation.

## Phase 5: final validation and cleanup

### 5.1 Run compatibility and replay matrices

Run the full test suite and the workflow matrix for no run-data, one and
multiple recordings, ROM, language card, large views and IR-C. Separately report
known pre-existing or evidence-limited failures.

Replay bounded Bolo startup/gameplay and at least one non-Bolo example. Record
the frame, PC, RAM/register oracle, output hash and unsupported count.

### 5.2 Review performance and ownership

Repeat the relevant performance benchmark matrix. Performance target changes
must be approved; semantic failures cannot be waived for speed. Reopen deferred
parallel disassembly only if measured work remains a bottleneck and the
cache/state synchronization design is safe.

### 5.3 Remove obsolete paths and finish documentation

Delete replaced emitters, temporary compatibility code and dead structures
only after their consumers and tests are gone. Update CLI help, probe/run-data
documentation, decompilation guidance and decoded-example workflows. Preserve
historical plans as records rather than rewriting their evidence into a
claim of completion.

The final gate is a review of correctness, measured costs, evidence
limitations and retained compatibility decisions.
