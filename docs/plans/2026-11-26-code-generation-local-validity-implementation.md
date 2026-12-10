# Generation-aware code: local validity implementation plan

## Purpose and status

This is a proposed revamp in progress, not a description of fully implemented
behavior. It supersedes the table-driven-selector recommendation in the
[block-dispatch plan](2026-11-25-code-generation-block-dispatch-implementation.md#remaining-generated-c-size-analysis)
as the primary direction. A compact version of the existing selector may be
useful as a temporary compatibility step, but retaining one validity unit per
whole-state candidate and block does not solve candidate multiplication.

The objectives apply to both Simple C and eventual IR-C:

1. Make code with one supported body as close as safely possible to ordinary
   fixed-instruction output.
2. Track local changes with metadata proportional to distinct relevant bytes,
   local alternatives and their dependencies, rather than duplicating tables
   for every whole-program combination.
3. Reduce collection and decompilation time and memory, recognizing repeated
   states and bodies without repeatedly copying or disassembling the whole
   address space.
4. Preserve correctness for local patches, independently changing regions,
   long overlays and restoration; do not encode game-specific addresses,
   writers, opcodes, write order or completion events.
5. Clean up the Simple C generator and minimize unnecessary changes to its
   original path. Remove temporary instrumentation or isolate it from
   production decompilation and generated code, without removing required
   validity tracking, diagnostics, debug or probe behavior.
6. Make generation-aware code generation the default and converge on one
   generator rather than maintaining separate enabled/disabled paths. A
   program with one supported body per entry should specialize to code close
   to today's ordinary output, subject to necessary validity checks.

The [living design](2026-11-17-code-generation-switching.md),
[first implementation plan](2026-11-20-code-generation-switching-implementation.md),
[block-dispatch plan](2026-11-25-code-generation-block-dispatch-implementation.md)
and [session context](../../2026-11-23-context.md) describe existing behavior
and evidence. In particular, `--generation-aware` currently supports Simple C
only. This plan retains the existing paths temporarily for comparison until the
local path can replace the older generation-aware path at the new early
replacement gate, then eventually makes the unified implementation the
default. It does not claim that IR-C already supports generations.

## Updated direction and priority

The following direction supersedes conflicting proposals and execution order
below; completed progress and measurements remain historical records. In
particular, the earlier Phase 6 decision to retain dense exact snapshots and
state-local CFG discovery is not a permanent constraint on the new model.
Any replacement still needs an explicit correctness and comparison gate.

1. **Make real programs run.** The primary outcome is useful generated code
   for programs in `decoded/`, ultimately through IR-C. Prioritize observed
   failures and achievable replay progress on compatible Bolo, EOS and other
   available examples over hypothetical 6502 programs. Design general
   mechanisms for the instruction patterns found there, applicable to
   reasonably similar future code; do not hard-code program addresses,
   instruction pairs or other example-specific exceptions. Preserve explicit
   unsupported-case diagnostics and the recording-coverage contract; this
   project is not trying to build a universal emulator.
2. **Improve iteration speed first.** Triage Phase 7e's measured costs and
   make the smallest justified memory/time improvements before expensive
   long-run experimentation. Then build the compact model below if it
   addresses the measured state-combination bottleneck. Measure rather than
   assuming that either snapshots or any one allocation is dominant.
3. **Finish the current replacement before starting another.** Close the
   existing local-validity replacement of the older generation-aware path
   through Phase 7r before integrating the compact-view model. Evolve that
   local path in place for subsequent work, retiring superseded pieces in the
   same reviewed slices. The old emitter was an incomplete learning exercise,
   not a behavioral or generated-source standard: favor the more useful
   generation-local-validity behavior. Remove comparison-only and
   legacy-only code and audit collection data that may have served only the
   old path. Do not retain a third production implementation for side-by-side
   comparison. Preserve the ordinary non-generation path until its separate
   unified-default compatibility gate.
4. **Factor small changes into local alternatives.** Within a mostly fixed
   full-address-space code view, retain fixed instruction sequences and
   sparse alternative ranges. Repeated changes between the same few local
   alternatives must not require a separate full `Disas` or full inventory
   for each joint vector. Preserve the existing compact emitted-block shape.
5. **Support large replacements separately.** A sufficiently large coherent
   replacement may create a new whole code view, with a self-contained PC
   dispatcher containing the replacement and all surviving code. Smaller
   alternatives in that view remain local. The threshold and the evidence
   establishing a coherent transition are decisions to measure, not a fixed
   byte count or an assumption that a saved generation is an atomic overlay.
6. **Generalize changed layouts and control flow.** Replace the existing
   opcode-specific RTS/STA eligibility exception with general instruction
   length, entry, continuation and control-flow handling. RTS/STA remains a
   regression example, not a special case.
7. **Finish the remaining goals.** Preserve collection, multi-recording,
   dynamic-target, IR-C, parity and unified-default work; remove superseded
   paths once their replacements pass the relevant gates. Revise and simplify
   existing code as each slice replaces it, rather than layering another
   permanent implementation on top. During IR-C work, identify and extract
   genuinely shared generation analysis from `PrintSimpleC.cpp` for both
   backends; leave Simple C formatting and emission there. This is part of
   Phase 8, not a separate prerequisite or an upfront framework.

Use an actual decoded program or recording as the primary reproduction and
acceptance workload. A small extracted or minimized fixture is useful for
fast iteration, and a synthetic test is justified for a specific observed
failure or necessary correctness/scaling invariant. Reuse existing tests;
do not make speculative scenarios into mandatory new features or a broad
matrix of hypothetical tests. Generalize from observed instruction semantics,
lengths, control flow and evidence, not the identity of a particular example:
the RTS/STA case, for example, must use general changed-length and changed-flow
handling. A small related non-RTS/STA test can verify that the implementation
isn't a disguised special case. When an example or its recording is unavailable,
record that limitation and select another real workload rather than reporting
a synthetic pass as equivalent program progress.

The current implementation is not yet this model: `apple2tc.cpp` creates a
`Disas` per exact snapshot representative, while `PrintSimpleC.cpp` builds
local inventories from materialized states. Its `isRTSAndSTA` explicitly
admits that opcode pair for otherwise incompatible layouts, both at entries
and in continuation fallback; the current local path also limits eligible
units to two signatures and the fallback to one continuation per block.
These are present limitations, not general rules to carry forward.

### Full views, local options and large transitions

A **code view** is a complete logical view of the supported address space and
its mapping/evidence context, not necessarily a physical 64 KiB copy. It
contains unconditional code and sparse local option sets; its original
run-data generations and their evidence remain provenance, not runtime view
IDs. For a small observed change, find the affected instruction/entry region
using decoded instruction boundaries and control flow, retain the previous
supported code as an option, and add or reuse each evidenced new option.
Options may have more than two alternatives. Repeated restorations reuse an
option rather than creating a view per observed joint state.

Ranges are an implementation aid, not a license to split an instruction.
When extents or entry layouts differ, split only at safe instruction/entry
boundaries and preserve correlated tuples and overlapping streams. A shorter
terminal body can leave a longer body's suffix unexecuted without splitting
only when its exit and all independent entries into that suffix are
represented and validated; otherwise split, retain a coupled region, or
reject it. A snapshot byte is not necessarily an executed opcode.

For a supported large replacement, derive a successor view from the preceding
view, share unaffected code where safe, and replace the old unconditional
code *and* old option sets in the overwritten region. Options surviving
outside the region remain available only under their established contracts;
new local options within it require evidence applicable after the replacement.
Retain an earlier view when restoration or another supported transition needs
it. Do not mix alternatives from different views merely because their
addresses coincide. Multiple independent recordings have separate histories:
do not infer a transition or temporal ordering across files. The working
hypothesis is that compatible recordings of the same program begin in the
same state, encounter corresponding large replacements under the same
store/overwrite conditions (not necessarily at the same cycle), and differ
mainly in the small local options they expose. Investigate and exploit this
when evidence supports it: align equivalent large views by actual code,
mapping and transition evidence and merge evidenced local options with
provenance. This is a hypothesis, not a completeness or equivalence proof:
the existing recording format may not record all writes. Diagnose missing
or conflicting evidence and retain separate views or reject unsupported
combinations rather than inventing transitions or assuming equal timing.

Each emitted view is a complete PC case set, potentially implemented as a
separate `run_emulated`-style function; shared helpers or bodies are allowed
when semantics and observability agree. Runtime dispatch must use actual
tracked memory/mapping and safe control-flow boundaries, not a generation
number, assumed write order or a guessed last write. A complete replacement
may be installed through many writes; execution during installation must
select a proven valid body/view or fail explicitly, while unaffected valid
code can continue. Determine how the discriminator, local validity and view
transition interact before emitting the new dispatcher; unknown or ambiguous
views must not execute stale code. The recording-coverage assumption below
still applies to code with no evidenced opcode change.

### Revised execution sequence

Use the reproducible-recording workflow in Phase 7s to support the bounded
Phase 7e triage and subsequent comparisons; start with Bolo and expand to
other decoded examples as their inputs permit. Investigate and, if approved,
implement the direct generation-prefix option in Phase 7t before finalizing
7s's reduced-input workflow. Existing trimmed files may still be used for
initial 7e triage; neither 7s nor 7t requires waiting for the schema audit.
After bounded 7e triage and quick wins, finish the currently underway
replacement and audit legacy-only run-data at Phase 7r. Then evolve the local
implementation through
Phases 7f, 7g and 7h in dependency order: compact view inventory; general
local layouts; then large-view discovery and dispatch. Phase 7d's unresolved
evidence/continuation investigation feeds 7f/7g rather than requiring a
separate opcode-specific fix first. Phase 7e's deeper profiling continues
when measurements justify it, including after each representation change.
Phase 7c and collector work remain independent investigations where noted;
their missing evidence must not be manufactured to unblock these phases.
Phase 8 follows the approved view and local semantics, and Phases 9 and 10
remain the representative-validation and ordinary-path default-transition
gates. Remove the older generation-aware emitter at Gate 7r, not Gate 9;
clean up within later slices and retain no parallel compact-view implementation.
Record decisions and update the living design after review.

## Current problems to remove

- Iteration 7 emits one PC dispatcher and inlines a PC with one identical
  generated body. It still checks generation validity on block entries and
  may guard whether that PC belongs to the active whole-state candidate.
- Whole-state snapshot interning in `GenerationState.h` stores a 64 KiB memory
  image plus range information per exact representative. `apple2tc.cpp` then
  constructs a `Disas` for every representative. Repeated identical snapshots
  are already deduplicated; different arrangements of independent local sites
  are not.
- The emitter builds whole-state and per-candidate block/suffix constraint
  units and emits an expanded per-PC candidate selector. The 96-checkpoint
  Bolo sample produced 88,440,862 bytes of C, of which 39,518,113 bytes were
  constraints and 42,970,803 bytes were `generation_match_at_pc`. These are
  sample source-size measurements, not compiled table sizes or runtime
  benchmarks.
- Evidence-backed opcode sites can already compose independently, but are
  still discovered through materialized candidates. Changing instruction
  size or control flow introduces boundaries and prevents some candidates
  from being merged; cycle and probe equivalence is not established by
  comparing instruction text alone.
- The collector stores partial executable segments on a particular
  write-after-execution trigger, not complete state or a full write/fetch
  history. Missing bytes are not proof that they were unchanged or executed.
  Generation sequence numbers are not a runtime clock.
- The collector does not check whether a store changes an opcode byte before
  saving a generation. Specifically, after an address is written and executed,
  a later normal memory-writing instruction targeting that instruction start
  triggers a save *before that later write*, even if it writes the same value.
  Repeated same-value writes can therefore create redundant saves. The final
  collection save is separate. This is a collection-time issue, distinct from
  generated-code write tracking already ignoring unchanged writes.
- Generation-specific planning, metadata emission, selection and write hooks
  have accumulated in `PrintSimpleC.cpp`, `Disas` and the generated runtime.
  Their necessary interfaces should be small; experimental accounting and
  comparison machinery should not become permanent production overhead.

## Correctness contract

**Revised recording-coverage assumption:** The user has superseded the
earlier requirement to validate all writable code. Treat a code byte with no
demonstrated opcode change in available run-data as stable for generated
execution, even in writable RAM. This is not a proof of immutability: a
missing recording can lead to stale translated instructions without a
diagnostic. Collection coverage is the responsibility of the run-data
workflow. Reconsider the assumption when generated Simple C or IR-C behavior
fails to match `a2run` or `a2emu` at equivalent execution boundaries. First
investigate whether the recording covers the behavior; then iteratively revise
the generation rules as needed to match the interpreter. Prefer the simplest
rules supported by observed Apple II software behavior over complexity for
cases that have not occurred in real programs. Focused synthetic fixtures may
reproduce and test a demonstrated mismatch; a hypothetical case alone does not
require a more complex generation rule. This direction applies to Simple C
and eventual IR-C. Historical phase
results and proposals below remain records of the previous contract; where
they conflict, this revised contract and the updated Phase 4 tasks take
precedence.

The following are acceptance requirements, including for code that has only
one observed body:

- Omit generation-specific guards and tracking for entries with no evidenced
  changing opcode and one supported body, even if their bytes are writable.
  Do not describe that decision as an immutability proof. An unrecorded
  mutation of such code is outside the recording-coverage assumption and
  need not be detected.
- When recorded evidence requires local body selection or validity, validate
  the current visible static bytes needed by the selected body,
  including static operands and overlapping instruction streams. Treat truly
  dynamic operands as runtime data, but track the same byte if it is an
  opcode or static operand in another stream. Unknown and ambiguous
  alternatives fail explicitly before use.
- Runtime selection depends on actual writes, current mapping and control
  flow, not on trace order, a guessed successor, or a presumed final write.
  Partially installed code elsewhere must not prevent execution of an
  independently valid block. Partially installed code at the entry being
  executed must be validated or rejected.
- Independently composed local choices may produce a joint configuration not
  in the recording **only when** each resulting instruction stream, entry,
  continuation, timing and side effect is represented and validated locally.
  A local supported value is not by itself proof that arbitrary overlapping or
  correlated bodies compose. Keep coupled alternatives as a complete local
  tuple, or explicitly reject unsupported combinations. Do not retain a
  whole-program-vector restriction merely because a recording omitted a safe
  independent combination.
- Preserve PC, registers, flags, stack, RAM, I/O effects, cycles, branch
  penalties, yield, debug and probe events. The `CYCLES` entry charge and
  observability are part of body identity; source text with cycle lines removed
  is not sufficient evidence for merging bodies.
- Cycle parity means agreement among `a2emu`, `a2run`, generated Simple C and
  IR-C at equivalent execution boundaries, under this project's simplified
  cycle model. The interpreter deliberately omits indexed-access
  page-crossing penalties; it does charge the existing taken-branch penalty.
  Do not add a page-cross penalty to generated code merely to match the
  external Bolo CSV. Its cycle counts come from a different emulator and are
  not expected to match these engines; use the CSV for appropriate behavioral
  and ordering evidence, not as the cycle-parity oracle.
- Preserve the reference mode's restrictions. Extend the experimental path
  only under separately reviewed ROM and mapping contracts. Do not fetch
  opcode bytes through side-effecting I/O.
- Preserve ordinary Simple C and existing debugging, probe and error-reporting
  behavior. Removing instrumentation means removing optional measurement or
  obsolete experimental machinery, not suppressing errors or eliminating
  write tracking required for correct execution.
- A unified generator must support inputs with no run-data or no recorded
  generations, not just recordings accepted by today's opt-in mode. Missing
  observations do not prove immutability or supply unrecorded alternatives.
  Preserve existing supported   workflows; document the recording-coverage assumption and any intentional
  behavior change.

## Proposed representation

### Executable regions and bodies

Build a backend-neutral inventory of **entry points**, **body alternatives**
and **safe continuations**. A body is an ordered, fixed-opcode instruction
sequence with explicit static or dynamic operands, successors, instruction
lengths, cycle accounting and observable entry/exit behavior. Include the
mapping/decoding context and the proof/evidence for its bytes. A continuation
has its own entry contract and is not automatically an observable original
block entry.

Intern structurally equivalent bodies, with equality checked after hashing.
Do not use a whole-memory state ID as a body ID or compare printed C strings as
the long-term semantic identity. Separate code identity from execution
provenance and from whether an entry is supported in a given context.

Classify each entry:

1. **One body, no evidenced opcode change:** emit ordinary fixed code with
   no generation-specific entry guard or dispatch, whether writable or not.
2. **One body requiring validity due to recorded change evidence:** emit
   that body directly; keep local invalidation and a cheap fail-closed check.
   No generation-choice switch is required.
3. **Multiple bodies:** resolve only the relevant local validity unit and
   dispatch on its body ID. Share each body across all supporting states.
4. **Locally composable site inside a body:** represent a small evidenced
   choice locally, only if size, control flow, suffix, cycles, overlapping
   entries and same-block writes are correctly handled. Otherwise retain a
   coupled block/region alternative.

This is a semantic classification, not a rule that every modified instruction
must become its own block. A large replacement can instead warrant a new
full code view as described above; copying its bytes must not itself trigger
execution or assume an atomic transition.

### Proposed staged unit identity and selection keys

Use the following as a guideline to evaluate during phases 2 and 3, not as a
requirement to implement a particular algorithm:

1. Inventory every evidenced instruction start and opcode alternative for
   each entry/body/continuation, including size-changing and overlapping
   streams. Preserve provenance, static operands, successors and cycle/probe
   semantics; missing evidence is unknown, not another opcode value.
2. Identify recorded opcode changes and the static dependencies of entries
   requiring validity. Distinguish absence of observed changes from a sound
   immutability proof; include bytes that are dynamic operands in one stream
   but static in another. Mere writability does not require invalidation.
3. Find a small set of address/value observations that distinguishes
   **different semantic bodies** at that entry. A single changing PC can be
   sufficient even when multiple opcodes differ; use a tuple when necessary.
   Multiple generations supporting the same body need not be distinguished.
   A static operand may be required if opcode values alone cannot distinguish
   bodies. If candidate evidence is incomplete or two distinct bodies have
   indistinguishable known values, do not guess: retain a safe representation
   or reject the unsupported ambiguity.

For fully evidenced candidate signatures, one way to search is to identify,
for each pair of distinct bodies, the addresses whose values differ, then
choose addresses covering all such pairs. Where a body has multiple supported
signatures, compare signatures of different bodies, not just one
representative each. Seek a compact deterministic key and measure its size;
exact minimization may be expensive, so compare a bounded exact method for
small cases with a deterministic heuristic/fallback for larger ones. The
decision gate should choose bounds and tie-breaking rather than assuming
global optimality.

The key only selects a *candidate* body. It does not prove that other static
bytes agree. With supported signatures `(P,Q)=(A,B)` and `(C,D)`, selecting
on `P` alone would incorrectly accept `(C,B)` unless `Q` is also accounted
for. Treat an inconsistent or unknown state as an error before its affected
entry executes; diagnostic guidance may suggest collecting more run-data or
examining a missing patch write. It is not necessarily a collector problem,
and new evidence must still establish safe code and entry semantics.
Track and validate all required static dependencies, or use a separately
reviewed sound proof of correlation; key-only tracking and a presumed commit
write are not such proofs. Full validation can be incremental or cached
after relevant writes rather than repeated on every unchanged entry. Allow
partial patches while other valid entries execute and preserve correctly
evidenced independent-site compositions.

### One generator, specialized output

The long-term implementation uses the same body inventory and emission path
for one or many alternatives. Specialization depends on the evidence and
mutability of each entry, not on whether `--generation-aware` was supplied.
One known body needs no generation-choice switch or whole-state candidate
table. If no recorded opcode change requires validity, it also needs no
generation guard, even in RAM. This is conditional on recording coverage,
not proof that writes are impossible.

No run-data, empty or older recordings, `--no-gen`, ROM and language-card
workflows must be evaluated against their existing semantics before the
default changes. In particular, today's opt-in mode requires run-data and
rejects several combinations that the ordinary path accepts; making that
restricted path the default would be a regression. The unified path must
support those existing workflows correctly or the default transition must
wait. `--no-gen` is a distinct instruction to ignore recorded generations,
not automatically an alias for selecting a different emitter.

For compatibility, the proposed CLI transition retains `--generation-aware`
as an accepted alias for unified Simple C generation, including its current
ability to select Simple C when used alone; flag presence must not select a
different implementation or silently change the chosen action. Confirm flag
ordering and compatibility at the transition gate, and document any later
deprecation separately. IR/IRC1 require their own completed support and gate;
do not silently reinterpret their options before then.

### Local write-driven validity

Initially use a sparse reverse index from each tracked address to all affected
local validity units. Include static bytes even when only one body is known;
exclude dynamic-only operands only when they have no other static use. The
write hook sees actual old/new values and invalidates affected units on a
changed write. Unchanged and unrelated writes do not invalidate anything.
Public writes, stack writes, read-modify-write instructions and host/probe
mutation paths must be routed through tracking or explicitly prohibited.

Each unit retains enough current byte information to validate its **complete**
static discriminator/signature when necessary. Prefer a compact local state ID
plus dirty/unknown state and sparse cached bytes. Initialization may inspect
ordinary RAM directly. A tracked unit containing a single known body still
needs an invalid state.

**Cache invariant:** once a unit has been resolved, repeated entries with no
relevant write or mapping change use its cached valid body or cached invalid
result. They must not revalidate the signature, scan code memory, or compare
the tuple on every execution. A tracked single-body entry may still need a
cheap cached-validity check; a multi-body entry uses the cached body ID. A
relevant mutation invalidates or updates every dependent entry/suffix,
including overlapping streams. Reset, initialization and supported mapping or
host changes must likewise update or invalidate the cache. An unknown or
ambiguous cached result must fail before execution, even if its dirty marker
has been cleared.

Investigate these policies with the same correctness contract:

1. **Lazy:** writes update cached bytes and mark affected units dirty. Resolve
   the complete local signature on the first subsequent safe entry, then cache
   the result. Multiple writes before entry can be coalesced.
2. **Eager:** a relevant write updates affected units' cached validity/body
   from the complete current signature, using incremental counters or
   equivalent metadata. Entry consumes the cached result without recomputing
   the signature. Partial or unknown states are recorded, not reported as an
   error merely because a write occurred.
3. **Hybrid:** cheaply update units on writes where worthwhile and leave
   others dirty for lazy resolution. Policy choice must not affect supported
   behavior or permit partial code to execute.

Choose by measuring write frequency, dependent-unit fan-out, entries per write,
tuple sizes, generated metadata bytes and actual runtime; do not assume one
policy wins for all programs. The preliminary default is lazy resolution,
because multiple writes may precede execution, but it is a proposal to test,
not a committed result. All policies must recognize restoration, handle
unchanged writes cheaply, and validate every required static byte rather than
assuming a particular write completes a patch. No selector may perform
side-effecting memory reads.

Coalesce identical byte signatures and dependency lists. Share local metadata
between identical semantic bodies, not between different PCs merely because
their opcode values happen to match. An address may have multiple dependents,
including overlapping streams; update them all. Use checked sizes and an
explicit wider representation when compact indices do not fit. Track metadata
in **bytes** as well as entry counts, including C struct padding.

A possible emitted shape, illustrative rather than prescribed:

```c
case 0x3000:                 /* one body, no evidenced opcode changes */
  CYCLES(0x3000, /* existing block cost */);
  /* fixed translated instructions */
  break;

case 0x4000:                 /* one known body requiring validity */
  if (unit_dirty[U])
    resolve_unit(U);        /* cache full-signature result and clear dirty */
  if (unit_invalid[U]) {
    report_invalid(U);
    return;
  }
  CYCLES(0x4000, /* existing block cost */);
  /* fixed translated instructions */
  break;

case 0x5000:                 /* genuinely different local bodies */
  if (unit_dirty[V])
    resolve_local_body(V);  /* cache result and clear dirty */
  switch (unit_body[V]) {
    /* known body cases and explicit unknown/ambiguous failure */
  }
  break;
```

In the real output an invalid unit must not fall through after an error even
if an error callback returns. The one-body fast path may be implemented by
another equivalent mechanism, but must not contain a whole-state lookup or a
body-choice switch. Optimize further only when proof justifies it.

### Safe boundaries

At original entries and externally reachable PCs, select/validate before
executing dependent instructions. Under the Phase 5 recording-coverage
decision, split at evidenced opcode changes even when they occur in a block;
do not add post-store checks merely because an unrecorded opcode change is
possible. The continuation must validate the *remaining* relevant bytes and
preserve the original cycle and debug/probe contract. Keep existing
restrictions for static dependencies and overlapping streams unless they
are explicitly supported. If a body cannot safely continue after a
changed-length or control-flow variant, leave it at a supported boundary
rather than guessing.

A large sequence of writes may temporarily have no valid body. It is safe to
defer resolution until execution reaches that region, not to assume the
sequence completes atomically. A sentinel is only an optional optimization
after a general proof of ordering and reachability; it never replaces
invalidation of other relevant writes without that proof.

## Implementation tasks and review gates

The numbered sections are phases and acceptance criteria, not single coding
tasks. Use the [small-task execution checklist](#small-task-execution-checklist)
below as the implementation sequence. Items marked **[DECISION]** require a
more capable model or human review before dependent coding proceeds; items
marked **[TASK]** are bounded implementation or verification steps.
The earlier migration kept `--generation-aware` as a reference during initial
local-validity work. Phase 7r now retires that incomplete path and comparison
machinery; do not make its generated output the replacement's parity target.
Document intentional option changes rather than silently changing them. At
each gate present actual generated snippets, behavioral
results and costs for human review, then update this plan and the living
design before the next gate. The temporary comparison mode is a development
aid, not a commitment to maintain two generation implementations indefinitely.
The planned endpoint is the same generator regardless of whether the
compatibility flag is present.

### 1. Establish reproducible baselines and observable contracts

1. Record the current revision, build configuration, compiler, host, command
   lines, input hashes and selected recording for every comparison. Use
   existing focused fixtures and the same 96-checkpoint Bolo sample if
   available; document how it was derived. Do not depend on untracked
   recordings in committed automated tests.
2. Measure source size by section, compiled metadata/object size, compile
   time and peak RSS, decompiler wall time/peak RSS, and replay wall time.
   Record write-hook, validation and body-selection counts separately from
   wall-clock measurements. State whether replay reaches comparable checkpoints.
3. Inventory the supported mutation APIs and initialization/reset ordering,
   including `get_ram`/I/O view refresh, public `ram_poke`, stack, host and
   probe operations. For each, record whether tracking sees it, it is
   impossible, or the experimental mode must reject it.
4. Save representative common-body, single-body-but-writable, local variant
   and same-block-store snippets. Distinguish a no-choice check from a body
   dispatch and from ordinary PC dispatch.
5. Identify and record the commit immediately before the generation-switching
   work, plus the current commit and relevant uncommitted changes. The history
   suggests `0a0040a` as a starting comparison point, before the initial
   switching fixtures; verify ancestry and scope before using it. Compare
   generator and shared-runtime changes by purpose, not by line count alone:
   later unrelated fixes and existing user changes must not be reverted.
6. Classify instrumentation as correctness-critical runtime tracking,
   required diagnostics/debug/probes, or optional development measurements.
   Record existing flags and data flows before deciding what can be removed or
   isolated. Any new counters from step 2 must be opt-in, test-only or
   removable; normal output must not pay for disabled measurements.

**Gate 1:** review the contracts and reproducible baseline; resolve any
unsupported mutation route before removing a guard.

### 1a. Isolate generation-specific logic and measurement

1. Inventory the actual pre-work-to-current changes in
   `PrintSimpleC.cpp`, `Disas.h`/`Disas.cpp`, `apple2tc.cpp` and
   `system-inc.h`. Classify each changed section as ordinary generation,
   shared instruction emission, generation-specific correctness, optional
   instrumentation, or an unrelated later fix. Record the comparison
   baseline and include uncommitted work; do not blindly restore old files.
2. **[DECISION]** Identify the smallest explicit interface between common Simple C
   instruction/block emission and generation-specific body analysis,
   metadata, dispatch and continuations. Move cohesive generation-only code
   behind that boundary as the new implementation replaces it. Reuse shared
   instruction emitters; avoid a second copy of the ordinary generator or a
   general framework whose only purpose is this experiment.
3. Keep the non-generation path structurally close to the verified pre-work
   path where it remains correct, while designing its replacement as a
   specialization of the shared generator rather than a permanent separate
   path. Retain necessary improvements and common fixes, and explain any
   remaining difference. Do not regress CLI behavior, dynamic operands,
   cycles, probes or error handling to reduce a diff.
4. Separate temporary profiling, shadow comparison and verbose analysis
   output from the production path. Remove it after its review gate or isolate
   it behind an explicit opt-in/test mechanism; no disabled instrumentation
   should add generated runtime tables, per-write work or code-case guards.
   Mandatory validity updates and explicit failure diagnostics are not
   optional instrumentation.
5. Compare ordinary Simple C generated before and after the refactor for
   representative no-generation fixtures; explain intentional source
   differences and compare behavior, cycles, debug and probes. Run focused
   generation regressions as well so extraction does not change semantics.

#### Phase 1a, Task 1 inventory

Inventory captured before the extraction decision. Comparison is the
approved pre-generation baseline `0a0040adf40c8b149d0e766f4a770d7f704e43f0`
against current `HEAD` `48d76dad2579a1c3d2fa6f558e8d597b78b2580f`. The five
production files below have no unstaged changes; the pre-existing worktree
changes are in `2026-11-23-context.md`, the two plans, and Bolo/EOS data and
local configuration files. Preserve them. The baseline delta is 1,711
insertions and 32 deletions across these five files.

| File / changed area | Classification | Ordinary-path impact and migration note |
| --- | --- | --- |
| `PrintSimpleC.cpp`: `SimpleCWriter`, its `FILE *`/string sinks, and use by the normal printer | Shared instruction/block emission | Lets the same C instruction emission write to a file or interned body text. Keep the shared sink and existing instruction formatting; it is not measurement instrumentation. |
| `PrintSimpleC.cpp`: state/body comparison, transition-boundary discovery, candidate/site/validity metadata, generated validity helpers, `printGenerationCheck`, generation dispatcher, resume cases and local opcode-site switches | Generation-specific correctness and dispatch | Currently concentrated in `printSimpleCGenerations`, but generation conditions are also interleaved into `printSimpleCRange` and `printSimpleCInst`. This is the main extraction boundary candidate. Preserve the reference output until a replacement is validated. |
| `PrintSimpleC.cpp`: existing `printSimpleC` and `printSimpleCInst` routed through `SimpleCWriter`; generation-only behavior is gated by `simpleCGenerationAware_` or by calling `printSimpleCGenerations` | Shared emission with generation-specific branches | The ordinary entry point does not enable generation mode. Retain the common opcode-to-C translation and verify no-generation output before/after any extraction rather than reverting the shared sink or duplicating the instruction emitter. |
| `Disas.h`: run-data generation structures, generation-state/provenance fields and accessors, generation-aware Simple C fields, and materialization/printing APIs | Generation-specific analysis and state | These are currently attached to `Disas`, which also owns disassembly and ordinary Simple C emission. The eventual boundary should make the data needed by generation planning explicit without copying all of `Disas` or forcing ordinary generation to construct generation state. |
| `Disas.cpp`: cumulative-state materialization, provenance and observed-byte tracking, canonical representative discovery, generation-state restrictions, and extra branch-target recovery for indirect/dynamically modified JMP/JSR | Generation-specific analysis; some support shared disassembly context | `--generation-state` and generation-aware state construction are separate from normal `run(false)` behavior. The dynamic-target recovery is scoped to materialized generation-state disassembly and must remain with that analysis unless a shared generalization is justified by tests. `loadBinary(..., announce)` is output suppression for internal representative materialization, not runtime instrumentation. |
| `apple2tc.cpp`: `--generation-aware`/`--generation-state` parsing, compatibility checks, candidate-state construction and generation-aware output selection | Generation-specific CLI/workflow | Ordinary action selection and invocation remain the non-generation path. Keep compatibility/error behavior; later unification must make flags choose compatibility semantics, not a second permanent emitter. |
| `system-inc.h`: conditional validity state, write attribution, changed-byte hook, initialization/reset, write routing and upper-memory rejection | Generation-specific correctness-critical runtime | This is not optional instrumentation: it prevents stale/unsupported code from executing and supports targeted continuations. Keep correctness diagnostics and existing debug/probe/cycle behavior. Any new invalidation/validity representation must preserve these write paths or explicitly reject unsupported mutation. |
| Production measurement/profile/shadow code in these five files | None identified | No opt-in runtime counters, timing probes or shadow-comparison output were found in the generated runtime or the named production files. `s_generation_validity_mismatches` is correctness-critical cached validity bookkeeping, not a performance counter. Static source-shape counts in `generation-switch-test.sh` are test-only. |
| Later commits in the compared files | Generation-related follow-up, not a safe revert list | `c9aadb2` adds representative-state canonicalization; `2d334bf` improves `--code-at` and dynamic JMP/JSR handling for generation-state disassembly; `48d76da` is the recorded pre-plan snapshot. These are part of the baseline-to-current diff and must be retained or explicitly replaced based on behavior, not removed merely to reduce the diff. No unrelated functional change was identified in the five-file diff. |

Task 1 is complete as an inventory only; no production code was changed.
The inventory confirms the large generator delta is mostly generation
analysis/dispatch and correctness state, while shared instruction formatting
is a smaller reusable seam. The current placement of generation conditionals
inside common block emission is the coupling to reduce. Optional performance
measurement is not currently present in those files, so there is nothing to
remove in this step.

#### Phase 1a execution record

**Task 2 — boundary decision and extraction.** The user approved a
`SimpleCGenerationPlan` boundary: generation candidate analysis and per-entry
decisions are kept separate from the shared fixed-instruction emitter, with
the old generation-aware output retained as the reference.
`Disas::printSimpleCGenerations` now forwards to this plan. The plan's
`buildCandidateInventory()` owns candidate instruction maps, block sizes,
code-byte inventory, dynamic operands, local opcode sites, signatures and
representative-state selection. The ordinary `printSimpleC` and
`printSimpleCInst` remain the common instruction translation path.

The follow-up extraction added `buildValidityMetadata()`, which constructs a
returned `ValidityMetadata` value containing validity constraints, per-PC
unit associations, tracked-address indexes, opcode-site dependencies, and
dispatch/resume/write-continuation PC sets. It no longer mutates candidate
`Disas` objects. `emitValidityTables()` separately serializes the plan's static validity and
opcode-site tables, and `emitRuntimeHelpers()` emits the generated validity
tracking and generation-matching helpers. The shared `Disas` emitter now
accepts an explicit `SimpleCGenerationContext` for generation-only settings;
generation state is no longer stored on candidate `Disas` objects. Ordinary
Simple C calls omit the context and continue through the same instruction
emitter. `buildBodyInventory()` separately generates and interns candidate
block/resume bodies, then records candidate-to-body mappings and the set of
PCs requiring generation dispatch. `emitDispatch()` serializes those shared
bodies and dispatch mappings. `emit()` now coordinates plan construction,
runtime support emission, body inventory, dispatch emission and the common
prologue/epilogue.

The generation-specific planning and serialization stages are now explicit.
The plan still uses friend access to read disassembly and candidate state
internals, but no longer stores generation-specific emission state on
candidate `Disas` objects. Gate 1a is ready for review before beginning Phase 2.

**Task 3 — ordinary-path preservation.** No generation conditions were added
to the ordinary entry point. After both extraction steps, assembled
`generation-switch`,
`generation-same-block` and `generation-site-composition` inputs, generated
ordinary Simple C was byte-identical before and after the extraction:

| Fixture | Source bytes / lines | SHA-256 (before and after) |
| --- | ---: | --- |
| `generation-switch` | 3,653 / 96 | `1b8b3e21f00633032666de19d03ebec07a446b16157d928cf57eb9c4f264d65d` |
| `generation-same-block` | 2,005 / 54 | `0626feebfaf951dffb21325aaf5edd7dae9ca7208ac50f6b108224d5d5f6a7a0` |
| `generation-site-composition` | 3,064 / 70 | `0eb4e98b382b2ecbd8530aa0d50c837036414c25c36300e6cab5abf02a541b37` |

No intentional ordinary-source difference was observed. The focused
generation-switch suite also passed before and after the extraction; it
compares interpreter/generated results and covers cycles, debug/probe events,
same-block transitions, ordinary Simple C, RMW writes, unknown alternatives
and continuation handling.

**Task 4 — measurement separation.** The inventory found no optional
production profiling, timing counters or shadow comparison in the named
generator/runtime files. Existing mismatch counters are required validity
state, and focused-harness source-shape counts are test-only. No optional
measurement code was added or removed.

**Task 5 — validation.** After the candidate/metadata extraction,
validity-table and runtime-helper serializer splits, explicit-context change,
shared-body inventory extraction and dispatch serializer split, ran
`cmake --build build --target apple2tc generation-state-canonicalization-test`
and `bash tests/generation-switch-test.sh build`; both passed. Regenerated the
three ordinary fixtures and confirmed their C output remained byte-identical
to the saved pre-extraction output. `git diff --check` passed. No source
differences were intentional.

**Gate 1a:** review the proposed boundaries, remaining baseline deltas and
instrumentation inventory before relying on them for later tasks. Complete
any necessary extraction incrementally; preserve the reference mode until
the replacement is validated.

### 2. Build a shared semantic body inventory

1. **[DECISION]** Define entry/body/continuation descriptors using existing disassembly
   types. Include static-byte dependencies, dynamic operands, outgoing edges,
   cycle/probe entry semantics and supported decoding context.
2. Construct descriptors from current materialized candidates without
   changing generated behavior. Intern descriptors with collision-checked
   equality. Keep candidate-to-body and entry-support relationships for the
   old emitter until replacement is validated.
3. Add focused tests: identical bodies from different candidates share one ID;
   changed instruction size, static operand, target, entry or cycle/probe
   contract does not incorrectly share; dynamic-only operand changes do not
   create an opcode body. Include overlapping and resume entries.
4. Report original block entries, targeted continuations, body counts and
   dependency counts. Use Bolo to inspect representative output shape, not
   to infer general rules from its addresses or trace.
5. Inventory instruction starts and opcode alternatives per entry, then
   classify their static bytes by supported mutability and evidence. Include
   overlapping uses and static operands. Report unknown mutability rather
   than treating unobserved writes as impossible.
6. Prototype compact selection keys over distinct body signatures. Report
   single-address, multi-address and indistinguishable cases separately,
   along with key bytes and complete validation-dependency bytes. Do not
   change emitted code or relax complete validity.

**Gate 2:** approve body identity, inventory and key-search direction. No
runtime changes yet.

### 3. Introduce local validity alongside the existing selector

1. Create compact validity units from body descriptors. Intern identical
   signatures and dependency lists; explicitly represent unknown and
   ambiguous matches. Single-body writable entries must have a unit.
2. Build the sparse address-to-unit reverse index, including static operands,
   suffixes and overlaps. Implement initialization and old/new write updates
   in shadow mode; compare local unit results against a straightforward
   reference matcher in focused tests without changing dispatch.
3. Cover direct, indexed, indirect, RMW, stack and public writes; unchanged
   writes; restore; reset, `set_regs` and initial loading; dynamic operand
   overlap; and multiple dependent units. Verify that every supported host
   mutation path follows the task 1 contract.
4. Measure unit/index memory and fan-out. Include a synthetic workload with
   increasing numbers of independent two-choice sites and recorded joint
   vectors: the local metadata must not grow as sites multiplied by recorded
   combinations when the local signatures and dependencies are unchanged.
   This is a structural scaling requirement, not a universal bound on all
   possible programs.
5. **[DECISION]** Compare lazy, eager and, if useful, hybrid resolution using the same
   fixture inputs. Separately count changed writes, affected-unit updates,
   full signature resolutions and block entries; measure runtime and metadata
   bytes. Include many entries per write, many writes per entry, independent
   sites and a multi-byte overlay, so the trade-off is visible rather than
   inferred from source size.
6. Add a cache regression: execute a valid writable block repeatedly with no
   intervening relevant writes and assert no additional full resolutions;
   unchanged and unrelated writes must not invalidate it. Then change,
   partially update, restore and re-enter it; verify the new result is
   resolved before execution and reused afterward. Repeat for invalid and
   ambiguous results and overlapping/suffix dependencies. Test counters are
   opt-in or test-only and are not permanent hot-path instrumentation.
7. Evaluate reduced keys against full-signature validation in shadow mode:
   a single distinguishing address with multiple changing opcodes, a tuple
   requiring multiple addresses, and an indistinguishable or unknown
   candidate. Enter a mixed partial state whose key matches a known body but
   another static byte does not; the result must be invalid, then become
   valid after completion or restoration. Compare metadata and write/entry
   costs and retain full dependencies independent of the key.

**Gate 3:** review local state invariants, resolution timing, write/entry
costs and shadow results.

### 4. Emit minimal one-body cases and local body dispatch

1. Under the experimental mode, emit the entry classifications above:
   guard-free for one body without evidenced opcode changes, direct
   single-body code with local validity where evidence requires it, and
   local body selection for alternatives.
2. Update affected units on actual writes; resolve dirty units at entry using
   the complete local signature if the selected policy is lazy, or use the
   already-resolved cached result if eager. Never repeat full validation on
   clean entries. Preserve unresolved units elsewhere. Do not maintain or
   consult a global active generation for ordinary body choice.
3. Add deterministic rejection before execution for unknown opcode,
   mismatched static operand, unsupported entry and ambiguous local body.
   Verify restore and partial-write behavior, including execution of an
   unaffected block during an incomplete overlay.
4. **[DECISION]** Establish the supported independent-site composition rules,
   then implement them, including a
   combination absent from the recording. Keep correlated/overlapping
   alternatives coupled unless their composition is established. Test both
   safe composition and explicit rejection of an unsupported combination.
5. Test generated source shape: no generation guard for a one-body entry
   without evidenced changes; no generation-choice switch or whole-state
   lookup on a tracked single-body case; body dispatch only where alternatives exist. Check
   semantic behavior, not only helper names or textual counts.
6. Route generation-specific case, validity and dispatch emission through
   the task 1a boundary. Avoid adding generation-mode branches throughout
   ordinary instruction translation when a small shared interface suffices.

**Gate 4:** review C snippets and interpreter comparisons. Do not remove the
old mode yet.

### 5. Preserve tight blocks and handle hazardous transitions

1. Split emitted sequences at instruction PCs with recorded opcode-change
   evidence, so a preceding store can reach the changed instruction through
   local selection. Do not add a special check after each potentially
   modifying store solely for unrecorded same-block opcode changes.
2. **[DECISION]** Establish correct changed-length/terminal continuation and
   entry contracts, then support variants with valid continuation and entry
   identities. Keep contiguous fixed operations where safe, rather than a
   memory read or opcode check between every instruction.
3. Test direct and indirect writes to later instructions, non-hitting writes,
   overlapping entries, same-size and changed-size variants, and local
   choices followed by additional instructions. Compare one-cycle repeated
   calls and a larger run budget, cycles, debug and probe sequences, all CPU
   registers and flags, stack, PC and relevant RAM at equivalent boundaries.
   Include indexed memory accesses with and without page crossings and
   taken/not-taken branches: compare against `a2run`'s existing simplified
   cycle model, not hardware-accurate or external-CSV totals. Normalize only
   documented start offsets and generated block precharging at equivalent
   boundaries; do not normalize away an actual cycle mismatch.
4. Add a general multi-instruction overlay fixture: write new bytes in
   different orders, enter before completion, enter after completion, restore,
   and execute unaffected code during installation. A partial body either
   matches a supported alternative or fails explicitly. Do not infer a
   last-write commit from the fixture.

**Gate 5:** inspect emitted contiguous sequences and targeted boundaries;
confirm that no timing or observability shortcuts were introduced.

### 6. Avoid repeated whole-state construction in apple2tc

1. Measure the existing `findGenerationStateRepresentatives` scan,
   snapshot storage, repeated cumulative materialization and `Disas::run`
   separately. Record time, peak RSS, exact state count, body count and
   input/output bytes; do not assume one cost dominates.
2. **[DECISION]** Choose and specify an incremental representation, then replace
   full-snapshot-per-representative storage with it:
   for example, collision-checked interned pages or immutable
   sparse deltas with bounded materialization. Preserve exact memory,
   mapped/unmapped/read-only range semantics and observed-code/decode
   context. Hashes are indexes only; equality must verify content.
3. **[DECISION]** Specify conservative incremental CFG invalidation, then
   incrementally identify affected entries and reuse cached body descriptors
   for unchanged dependencies. Recompute affected decoding and CFG work
   conservatively when instruction sizes, branch targets, mapping or
   overlapping streams change. A repeated local body should be decoded once
   per equivalent context, not once per joint vector.
4. Process generations incrementally and release temporary state when no
   longer needed. Repeated state and restore tests must prove reuse; a hash
   collision test must prove unequal states remain distinct.
5. Compare the inventory and replay against the old path on fixtures and a
   bounded Bolo sample. Run the full gameplay recording only when resource
   estimates are reasonable. If evidence is insufficient to reconstruct a
   body, report the missing address/context and proceed to task 7 rather than
   inventing bytes.

**Gate 6:** demonstrate reduced generator time and peak RSS, and establish
whether full-recording generation can proceed without materializing thousands
of full `Disas` instances.

### 7. Improve collection and avoid redundant generation saves

1. Test whether existing binary, `FirstInstructions` and partial segments
   establish each required executed body, including base-image relocation.
   Separate first-observed, saved-later and input-image provenance; do not
   interpret a partial saved segment as a complete snapshot.
2. **[DECISION]** If a needed body cannot be established, specify and review
   the minimum versioned evidence, then add it:
   capture at execution time PC, visible instruction bytes/length
   and mapping context, plus any required entry/edge association. Intern
   repeated observations and record only new facts or compact references;
   distinguish absence, unknown and inherited data. Save provenance for
   diagnostics and do not infer atomicity from event order.
3. Optimize collector storage and repeated-generation recognition without
   dropping unique instruction variants, branch evidence, operand-change
   information or final state. If changing the JSON schema, version it,
   retain existing-reader compatibility or give an explicit error, and add
   round-trip, old-recording and malformed-input tests. Recollect only when
   the old evidence is genuinely inadequate.
4. Compare old/new collection time, peak RSS and recording size on a bounded
   repeat/restore fixture and a representative gameplay capture. Test two
   different write orders yielding the same state and distinguish them if
   the missing ordering/edge evidence is semantically relevant.
5. Add a focused collector fixture that writes an opcode, executes it, and
   repeatedly writes the **same byte** to that instruction start, including
   executions between writes. Establish the current number of save events
   separately from initial/final records. Follow with a genuinely different
   opcode, execute it, and restore the old byte; both versions and the
   restoration must remain available for generation and replay. Measure
   generation saves, recorded bytes, collection time and peak memory rather
   than assuming duplicates are costly in every program.
6. **[DECISION]** Design value-aware suppression for same-value writes. The collector's
   callback runs **before** the instruction, so it does not currently have
   the actual completed write value. Use a trustworthy non-side-effecting
   source of the actual old/new values at the appropriate write boundary, or
   prove an instruction-specific calculation correct; do not guess for
   read-modify-write instructions, I/O, mapped memory or implicit writes.
   When the value or mapping cannot be established, retain a conservative
   save rather than silently discarding evidence. Keep a real changing write
   available for tracking even if that instruction has not yet executed;
   that write alone does not require a generation save.
7. **[DECISION]** Prove that suppressing a save does not lose evidence that the old save
   would have captured: other executed segments, changed operands, overlapping
   opcode/operand uses, instruction lengths, branch targets, mapping context
   and the final record. In particular, delaying a save may expose different
   operand bytes when that delayed snapshot is taken. If the existing partial
   segment format cannot preserve an executed version, capture the needed
   evidence at execution time using step 2 before suppressing the save.
   Preserve or explicitly version/document save-register and event semantics
   for consumers of existing recordings.
8. Test direct and computed stores, same-value and changing
   read-modify-write operations where supported, other code changing between
   redundant writes, operand-only changes, overlapping streams, actual
   change/restore, and finalization. Compare normalized observed executable
   evidence and interpreter-versus-generated behavior, not identical JSON
   save counts or incidental formatting. Run the same collection behavior
   through `a2run` and headless `a2emu`, checking their output parity.

**Gate 7:** review redundant-save measurements, evidence preservation and any
format change before enabling the collector optimization or making a new
recording format the default.

### 7a. Combine evidence from multiple run-data recordings

This is a later, general capability for runs that explore different input
paths, not a prerequisite for implementing single-recording local validity.
Investigation may start after phase 1; runtime integration depends on the
approved body and evidence model. Keep each recording's generation overlays
ordered and materialized independently from its own initial context. Do not
append generations into one chronological sequence or carry an overlay from
one recording into another.

1. Inventory all current run-data consumers and CLI behavior, including
   `BaseStats` and start registers, `FirstInstructions`, branch targets and
   edges, operand-change flags, generation segments, `LanguageCardStart`,
   `--generation-state`, `--no-gen`, Simple C and IR-C. Identify which
   inputs are evidence unions, per-run histories or startup configuration.
2. **[DECISION]** Specify repeated-file CLI syntax and deterministic startup
   selection; define when binaries, load/start state, mapping and format
   are compatible, and how conflicts or insufficient provenance are
   diagnosed. Existing recordings may not identify their source image, so
   explicitly specify how unverified provenance is handled; do not silently
   assert compatibility. Preserve one-file behavior and consider current
   last-option-wins behavior for repeated `--run-data`.
3. **[DECISION]** Specify evidence merging: union branch evidence without
   inventing per-generation edges; retain conflicting first observations as
   separate per-run alternatives; conservatively combine operand-change
   evidence; preserve source and generation provenance; deduplicate only
   collision-checked equivalent bodies/states in equivalent context. Resolve
   incompatible initial registers and `LanguageCardStart` by the approved
   startup policy or explicit rejection, never an arbitrary overwrite.
4. Implement loading and independent reconstruction in bounded slices with
   tests, then feed the merged evidence to the shared inventory. Keep
   `--generation-state` indexing semantics explicit and backward-compatible,
   or reject the combination until separately designed. Test reversed file
   order where the startup policy is unchanged.
5. Create two small recordings of a fixture whose input branches early and
   exposes different opcode bodies and branch edges. Test each recording alone
   and together; verify both interpreter-matched generated paths, unknown
   rejection, and no fabricated transition or cross-run overlay. Cover
   incompatible startup/image/mapping, conflicting first observations,
   duplicate and malformed inputs, older recordings, and single-file
   compatibility. Exercise both backends when IR-C support is ready.

**Gate 7a:** review merge semantics, compatibility diagnostics, generated
behavior and resource measurements before advertising multi-file support.

### 7b. Reuse run-data and account for variant parsing

The current generator can load the same recording repeatedly during startup
validation, representative discovery and per-state disassembly; semantic
inventory construction also separately reads instruction evidence from JSON.
Measure these costs, then design one reusable recording per input file without
sharing mutable per-disassembly state. Determine whether the validated
`ExecutedInstructionVariants` data is needed by current or planned consumers
before choosing how to retain or defer it. Preserve malformed-input
diagnostics and single- and multi-recording behavior.

**Gate 7b:** review load counts, time and memory measurements, ownership and
validation semantics, and the intended use of variant evidence.

### 7c. Discover dynamic control-flow targets

Investigate automatically discovering targets such as Bolo's self-modified
`JMP` at `$877C`, self-modified `JSR` at `$875E`, and self-modified `JMP` at
`$7A17`, currently supplemented by `--code-at`. The `$875E` call selected
`$8B13`, and the `$7A17` jump selected `$7A1A` during replay; neither target
appears in the full recording's observed variants/edges. Compare observed
edges from collection with targets that can be derived statically, and keep
their provenance and completeness distinct. Test generic collection and
analysis mechanisms rather than hard-coding the Bolo addresses.

**Gate 7c:** review recovered targets, evidence strength, unknown-target
behavior and interpreter parity before removing any manual assertions.

### 8. Bring the same design to IR-C

1. **[DECISION]** Specify a backend-neutral body/entry/validity interface from tasks 2-5;
   neither backend should depend on parsing generated C or on Bolo-specific
   sites. The initial prototype may use explicit IR blocks/edges and existing
   side-effecting operations; add IR operations only if required.
2. Extend `GenIR` to identify body alternatives and safe continuations
   without conflating different versions at the same PC. Preserve indirect
   targets, dynamic operands, cycle operations, return addresses and abort
   paths. Share common IR bodies only when their semantics and observable
   boundaries match.
3. **[DECISION]** Specify optimizer-safe effects and ordering, then model
   write tracking, validity checks and dispatch as side effects or
   control dependencies that SSA, DCE, CFG simplification, liveness and
   function/routine transformations cannot reorder across code writes or
   eliminate. Audit the optimizer and `IRC1` lowering; ensure all generated
   writes use the supported tracking contract.
4. Add IR/IRC1 output and interpreter-parity coverage for common,
   writable-single-body, independent-site, overlay, restore, unknown and
   same-block fixtures at relevant optimization levels. Validate registers,
   flags, RAM, cycles, probes and yield as for Simple C, including the same
   indexed page-crossing and taken-branch cycle cases. Leave the feature
   opt-in and fail explicitly for unsupported cases.
5. Measure IR body count, emitted C metadata, generation and compile costs,
   and runtime. Show that common blocks still expose fixed operations to the
   optimizer and do not acquire a per-instruction opcode interpreter.

**Gate 8:** review IR and generated C shape, optimizer safety and replay
before declaring IR-C generation switching supported.

### 9. Representative replay and transition from the old path

1. Run the directed suite first, then regenerate and replay the unmodified
   Bolo recording against the interpreter at equivalent checkpoints. Check
   startup relocation separately from gameplay patches; do not align startup
   with recordings captured from a different image. Report exact compared
   state and any coverage gaps. Compare cycle totals with `a2emu`/`a2run`,
   not the external CSV's cycle numbers.
2. Add a second non-Bolo example when usable, including a large replacement
   pattern such as EOS if its separate prerequisites permit. Treat incomplete
   evidence and unrelated failures explicitly; never add binary-specific
   logic to pass a replay.
3. Compare metadata/source/object sizes, compile cost, generation cost,
   write overhead and replay speed against task 1 using the same inputs and
   configurations. For the 96-checkpoint sample, target at least a 10x
   reduction in combined selector/validity generated-source bytes and a 4x
   reduction in total generated C compared with the recorded 88,440,862-byte
   baseline. These are review targets, not correctness shortcuts: if missed,
   profile and revise rather than claiming success. Also report actual
   compiled table bytes and runtime effects.
4. Run the focused generation suite, ordinary no-option regression and
   relevant broader tests; report pre-existing failures separately. Update
   user-facing option/support documentation. The old generation-aware mode
   is retired at Phase 7r; change ordinary defaults only after human review of
   compatibility and fail-closed behavior.
5. Once the replacement is approved, remove obsolete experimental
   whole-state emitter/selector machinery and temporary comparison or shadow
   instrumentation, unless an explicitly reviewed supported mode requires
   it. Keep required validation, diagnostics and debug/probe hooks. Report the
   remaining generator/runtime delta against the task 1 baseline, identifying
   changes retained for correctness or unrelated later features. Confirm that
   one-body output has no unnecessary generation-choice or disabled-profiling
   overhead; measure any validity overhead required for writable code.

**Gate 9:** review results, remaining unsupported cases, source and runtime
costs, and generator cleanup before default convergence.

### 10. Make the unified generator the default

1. Inventory existing option combinations and inputs, including no run-data,
   run-data with no usable generation alternatives, `--no-gen`, ROM,
   `--code-at`, `--inline-str`, language card and existing Simple C consumers.
   Record the current action-selection and argument-order behavior of
   `--generation-aware`. Identify unsupported combinations and their required
   work before changing the default; do not silently narrow existing support.
2. **[DECISION]** Resolve existing workflow and mapping compatibility, then
   extend the shared body inventory and emitter to handle one-body and
   multi-body inputs through the same path. Represent absent evidence
   explicitly and retain validity checks where recorded changes require them.
   Add any mapping-aware support required by existing workflows;
   postpone the default switch if it cannot be made safe.
3. Generate the same Simple C through the unified path with or without the
   compatibility flag. Keep the flag accepted as the proposed alias, not a
   backend toggle; preserve the standalone flag's action-selection behavior.
   Preserve `--no-gen` as an input/evidence policy unless a separately reviewed
   CLI change is made. Remove the old non-generation and generation-aware
   emitter/selector branches only after their behavior is covered.
4. Compare flag-present and flag-absent output and behavior for one-body and
   multi-body recordings. Exercise no run-data, empty/older recordings and
   supported option combinations. Assert unknown writes to tracked blocks are
   rejected before stale code runs; verify known dynamic operands,
   initialization, reset and public writes. Untracked blocks rely on recording
   coverage and are not required to detect an unrecorded write.
5. Compare ordinary one-body source shape, object size, runtime and write
   overhead with the task 1 baseline. Require no choice switch or candidate
   table solely because the unified generator is used; explain necessary
   fail-closed validity costs rather than dropping checks to match old output.
   Compare CPU state, memory, cycles, debug and probes, and run the existing
   ordinary Simple C suite plus focused generation regressions.
6. Update help and user documentation for the default and compatibility
   alias. Verify scripts and existing generated-code consumers. Apply the
   equivalent unified-default design to IR-C only after Gate 8 and its own
   compatibility and parity checks.

**Final gate:** review the unified implementation, legacy option/workflow
compatibility, remaining limitations and performance before removing any
temporary comparison path or declaring the default transition complete.

## Small-task execution checklist

This checklist breaks the phases above into individually reviewable slices.
The earlier sections define the behavior and acceptance criteria; this
checklist specifies an execution order and concrete outputs. Do not mark a
phase complete merely because one checklist item passes.

### Working rules

- **[TASK]** means one bounded change or measurement. Complete its stated
  check before starting the next dependent task. A test and the change it
  verifies belong in the same slice; do not leave a failing default suite.
- **[DECISION]** means stop for a higher-capability model or human review.
  Record the chosen approach, rejected alternatives, invariants and test
  cases in this plan before implementing dependent tasks. Do not turn a
  conjecture or a Bolo observation into a general proof.
- Follow the revised execution sequence above for remaining work; historical
  phase progress and gates still apply where not superseded. Phase 7's
  collector investigation and Phase 7a investigation may proceed independently
  after Phase 1, but recording-format changes and multi-file integration still
  require their own decisions and gates. Phase 8 depends on approved local
  and full-view semantics; Phase 9 requires applicable earlier gates, and
  Phase 10 requires Gate 9 and separate compatibility review. Gates remain
  human review stops.
- Preserve existing worktree changes. Baseline and benchmark files belong in
  temporary or session storage unless a durable fixture is explicitly needed.
  Do not commit generated Bolo recordings or large generated C files.
- For C++-only data-structure slices, build the affected target and run its
  focused test. For Simple C or shared-runtime slices, additionally run
  `bash tests/generation-switch-test.sh build` after building its required
  tools. The existing suite has no documented per-case selector; do not invent
  one. If a target or dependency is missing, report and resolve that failure
  before relying on the result. Use the actual build directory if not `build`.
- One existing focused build command is
  `cmake --build build --target apple2tc generation-state-canonicalization-test`.
  The generation-switch script also needs its other existing built tools.
  Record failures and their scope; do not silently replace a failed test with
  an output-shape assertion.
- Where a counter or comparable recording does not yet exist, mark that
  measurement unavailable. Add opt-in measurement only in a dedicated task;
  do not infer a runtime speedup from source size or fabricate a baseline.

### Phase 1: baseline and contracts

- **[TASK 1.1]** Record `git` revision, dirty files, compiler/build settings,
  fixture commands and input hashes. Verify the proposed pre-work baseline
  `0a0040a` and note any uncertainty. Output: baseline table in this plan.
- **[TASK 1.2]** Build and run the existing focused generation suite once.
  Output: command, result and any pre-existing failure; do not fix unrelated
  failures as part of this step.
- **[TASK 1.3]** Generate the existing directed switch fixture with the
  reference path. Record common, varying and same-block case snippets and
  source size. Check the snippets against the actual generated file.
- **[TASK 1.4]** If the exact 96-checkpoint recording is reproducible and
  available, record the phase 1 source and resource measurements. Otherwise
  state what is missing and retain the earlier numbers as historical only.
  Do not substitute a different sample without labeling it.
- **[TASK 1.5]** List mutation entry points and initialization/reset paths in
  `system-inc.h` and relevant host/probe code. For each, cite its actual path
  and whether existing tracking observes it. Do not infer safety from a trace.
- **[TASK 1.6]** Classify existing instrumentation and identify which desired
  measurements are unavailable. Output: a small keep/isolate/remove/unknown
  table, with no production edits.
- **[DECISION 1.D]** Approve the experimental CLI spelling, mutation contract,
  baseline and any required measurement approach. Resolve unknown mutation
  routes before a task relies on proving immutability. Stop at Gate 1.

#### Task 1.1 baseline record

Baseline facts were captured 2026-11-27 before the validation and fixture
work recorded below. No build, test, fixture generation or benchmark was run
as part of Task 1.1 itself.

| Item | Recorded value |
| --- | --- |
| Current revision | `48d76dad2579a1c3d2fa6f558e8d597b78b2580f` (`Snapshot before working on 2026-11-26-code-generation-local-validity-implementation`) |
| Proposed pre-work baseline | `0a0040adf40c8b149d0e766f4a770d7f704e43f0`; parent `1cef955494a43a305f62161e7549aa7e7d2b3e1e`; 2026-11-20; subject `Missed updates to EOS readme` |
| Baseline verification | The commit exists and is an ancestor of current `HEAD`. It has no `GenerationState` file, generation-aware emitter identifiers, or generation-aware CLI identifiers in `tools/apple2tc`. The initial generation-state and generation-aware implementation commits (`03dec7f`, `fe0717c`) are later in history. This verifies it as the pre-generation-switching code comparison point. |
| Baseline caveat | It is a historical source baseline, not a fully reproducible historical performance environment: the compiler/dependency versions and build settings used when it was made are not recorded here. Current `HEAD` is 16 commits later and includes unrelated work, so comparisons must isolate the relevant generator/runtime changes rather than treat every difference as generation switching. |
| Worktree at capture | Modified: `2026-11-23-context.md`, `decoded/bolo/CMakeLists.txt`, `decoded/eos/eos.json`. Untracked: `.vscode/`, `decoded/bolo/bolo-1-code-at.txt`, `decoded/bolo/bolo-1.c`, `decoded/bolo/bolo-1.json`, `decoded/bolo/bolo_unpatched.json`, `decoded/bolo/keys.txt`, `decoded/eos/empty.b33`. These pre-existing changes are out of scope; preserve them. |
| Host and tools | Linux `6.8.0-110-generic` x86_64; CMake `3.28.3`; Ninja `1.11.1`; `/usr/bin/c++` and `/usr/bin/cc`, GCC `15.2.0`. |
| Existing `build/` configuration | CMake generator Ninja; `CMAKE_BUILD_TYPE` empty; C and C++ flags empty; C++ target compile command uses `-std=gnu++17`. The generation-switch harness compiles generated C with `cc -std=c11`. |
| Focused suite commands | Build: `cmake --build build --target apple2tc generation-state-canonicalization-test`. Run: `bash tests/generation-switch-test.sh build`. Optional legacy-path reproduction supported by the harness: `bash tests/generation-switch-test.sh build --reproduce`. Task 1.2 below records the build/run result. |
| Directed fixture workflow | The harness assembles `tests/generation-switch.s` and other `tests/generation*.s` inputs with `build/tools/a6502/a6502`, collects runtime JSON with `build/tools/a2run/a2run`, then invokes `build/tools/apple2tc/apple2tc`. Its harness fingerprint and all current generation assembly fixture fingerprints are listed below. |
| Bolo comparison candidates | Available run-data: `decoded/bolo/bolo.json` (596 generations), `decoded/bolo/bolo-1.json` (10,676), `decoded/bolo/bolo_unpatched.json` (30,703), `decoded/bolo/bolo-1-even-96-iter6.json` (96 generations), and `decoded/bolo/bolo-1-first-96-iter6.json` (96 generations). Unmodified `bolo.b33` is not a valid pair for the even sample; the approved Task 1.4 measurement pair is `bolo-patched.b33` plus the even sample. No `bolo*.csv` was found under this repository at capture. |

Current harness and directed fixture SHA-256 values (at revision
`48d76dad2579a1c3d2fa6f558e8d597b78b2580f`):

| Input | SHA-256 |
| --- | --- |
| `tests/generation-switch-test.sh` | `ed5b6f106d1e22167eb5a5a7749066c67aa7f2b9a5ba7fe9c59a17cdbb443683` |
| `tests/generation-code-at.s` | `501d7dc493e2ab0a09112fe8502d456623d8dd4ea5be891399702b1e535ce41f` |
| `tests/generation-dynamic-jmp.s` | `e3995ec693fe6339d60025b8faf09412433cf98061f1d7b74f6f8fde570f3e3a` |
| `tests/generation-dynamic-jsr.s` | `82a975631ab4e6cf75c07c241b5f064454a88f735fda81d48f9685842ef4f376` |
| `tests/generation-preloaded.s` | `827464f13db9427c9f6218e8cc86d6ca1a4d3211bd8d3ac69968b0e15c04f578` |
| `tests/generation-same-block.s` | `01337d31dad7960ce80a153e1d3553f393bf59287d63fa98361958354be6e4a7` |
| `tests/generation-site-composition.s` | `411f3c0ff55d3b1e98aadc27d7391aec5ab81b31e9b7939f453c5d2e70d598a9` |
| `tests/generation-site-control-flow.s` | `42ae928f149b316ffb33904393786f7bdcbc5efba2ac3d330188c8437632ad21` |
| `tests/generation-stack-written-code.s` | `3d8961ce5d492138cfd17ffd79df5632c4a99634f09c0c195283e796ce67a06d` |
| `tests/generation-state.s` | `d39e9782d837ec23b1a54531d349a72e867df760cb8f2a67a7fd9e1fdbbb5894` |
| `tests/generation-switch-ambiguous.s` | `4dc54d1049fc983fbc1b9443466f9f586ef3b447704989ef19a5f363292aab3b` |
| `tests/generation-switch-delayed.s` | `9196c733b1edd2d4e1fc9dcd58a540f6af73b494b22833b65470d4e2fc35ce50` |
| `tests/generation-switch-independent.s` | `7f48ceb607d13235ee1a56da7368802be5a154f526cbb0a08719f1c6aff571dc` |
| `tests/generation-switch-no-transition.s` | `0b4d3bafd05db00d4d817d2b73634bf0c37abf530104137e44f6abcadf3b3565` |
| `tests/generation-switch.s` | `827923af592729868cf121c51ee85f456fd01c51629eb86087620307690b7bba` |
| `tests/generation-validity-indirect-hit.s` | `72a9d4694163c483edcee3f0cc9ef848b8d383eee8db5c125b9fefaaa3969bd8` |
| `tests/generation-validity-rmw.s` | `acdfafb2c8aed084f21cea9e55e328d6475a26fbe3416ec53f1a3ae76711fc8e` |

Available Bolo input SHA-256 values:

| Input | SHA-256 |
| --- | --- |
| `decoded/bolo/bolo.b33` | `5e7d7181adee99c48694a6548e710e792c21478a6aeaee74810f2b577ffb714e` |
| `decoded/bolo/bolo.json` | `24f1bb2352bc99ab5479e0a9e5ea9336a858f47437b158642c67427c501390cc` |
| `decoded/bolo/bolo-1.json` | `80335927209032e750a0f2ea4bc9ee2306521420fbeb4e5899c21c085a18057a` |
| `decoded/bolo/bolo_unpatched.json` (untracked at capture) | `ccd14f4c06e2bcf2ce7f70db50b6f70c17a0453af31d46619fc08d8b91e9b741` |
| `decoded/bolo/bolo-relocated.b33` | `21c6a3cfca4a62f1b7aea4acefca7b627b9742d19f9c42f4b40a63dfc8111658` |
| `decoded/bolo/bolo-patched.b33` | `7e69229b4fc6474a22abfa5cbc3d4c362c8622171fde81947af50264db0041f5` |
| `decoded/bolo/bolo-1-even-96-iter6.json` (untracked; supplied as the historical even sample) | `14dbab514105fcdaf36736131d6218f6cbb622d9bf25d5409c621db95302be55` |
| `decoded/bolo/bolo-1-first-96-iter6.json` (untracked; moved from `decoded/eos/`) | `5034c89a31905042a2366b3398e08475e58484aa7f6b19a0fb2c504f770383f6` |

#### Tasks 1.2–1.6 results

**Task 1.2 — focused suite.** Executed once:
`cmake --build build --target apple2tc generation-state-canonicalization-test`
followed by `bash tests/generation-switch-test.sh build`. The build reported
`ninja: no work to do`; the test script exited successfully. Interpreter and
recording checks, generation-aware output checks, same-block transitions,
write/restore cases, cycles, and debug/probe comparisons all passed. No
pre-existing failure was observed.

**Task 1.3 — directed Simple C reference output.** Recreated the two directed
fixtures using the existing `--generation-aware` reference path, writing all
generated files to temporary storage. From `tests/`, the commands were:

```sh
build/tools/a6502/a6502 generation-switch.s "$tmp/switch.b33"
build/tools/a2run/a2run "$tmp/switch.b33" --collect --limit=20 --frames=150 \
  --snapshot-at=0380 --snapshot-out="$tmp/switch.ram" --out="$tmp/switch.json"
build/tools/apple2tc/apple2tc "$tmp/switch.b33" --generation-aware \
  --run-data="$tmp/switch.json" >"$tmp/switch.c"
```

The same commands were run with `generation-same-block.s` and corresponding
`same-block` output names. The snippets below were checked against those
generated files. `$030C` is emitted inline as common fixed code:

```c
/* $030C LDA */ s_a = update_nz(0x11);
/* $030E STA */ poke(0x0901, s_a);
```

The varying `$0900` site selects between observed `LDX` and `LDA` bodies while
using the runtime operand at `$0901`:

```c
CYCLES(0x0900, 8);
switch (s_generation_opcode_site_states[0]) {
case 0:
  /* $0900 LDX */ s_x = update_nz(peek(0x0901));
  break;
case 1:
  /* $0900 LDA */ s_a = update_nz(peek(0x0901));
  break;
...
}
```

In the same-block fixture, the store at `$0302` has a targeted continuation
check before the modified instruction at `$0305`:

```c
/* $0302 STA */ poke(0x0305, s_a);
if (s_generation_dirty && s_generation_write_event_valid &&
    s_generation_last_write_origin == 0x0302 &&
    generation_write_affects_pc(0x0305, s_generation_last_write_address,
                                s_generation_last_write_old_value,
                                s_generation_last_write_new_value)) {
  ...
}
```

The resulting `$0305` PC dispatches to distinct generation bodies. The
test-only shape summary reports `switch`: 20,567 bytes / 601 lines, 6 dirty
guards, 6 block selectors and 6 full-state counter checks; `same-block`:
20,945 bytes / 548 lines, 4 shared block bodies, 7 dirty guards, 7 block
selectors, 7 full-state counter checks and 2 resume cases. These are source
shape and size observations, not runtime-cost measurements.

**Task 1.4 — Bolo baseline availability (source pairing unresolved).** The
historical [`bolo-1-even-96-iter6.json`](../../decoded/bolo/bolo-1-even-96-iter6.json)
is now available with 96 generations and SHA-256
`14dbab514105fcdaf36736131d6218f6cbb622d9bf25d5409c621db95302be55`. Its
`FirstInstructions` and non-generation metadata match full `bolo-1.json`, and
all 96 sampled register records occur in that recording. The separate
[`bolo-1-first-96-iter6.json`](../../decoded/bolo/bolo-1-first-96-iter6.json)
has also been moved from `decoded/eos/` into `decoded/bolo/`; it remains a
first-96 sample, not the historical even sample.

The requested check against unmodified `bolo.b33` found a material mismatch:
the B33 header loads `$7000` bytes at `$1100` (through `$80FF`), but sample
generation 0 has PC `$10DD`, outside that image. Of the 5,120
`FirstInstructions`, 206 addresses are below the image, 1,908 are above it,
and only 3,006 are within it; just 500 of those in-range three-byte
instructions match `bolo.b33` exactly. By comparison, 4,695 of 4,909
in-range instruction triples match `bolo-relocated.b33`, and 4,709 of 4,923
match `bolo-patched.b33`. The first recorded memory overlays also include
segments at `$0CEE`, `$0EC8`, `$9DAE`, and `$9F88`, outside the original
image's address range. These byte comparisons are evidence of a source-image
mismatch, not proof of the exact recording procedure: runtime relocation and
self-modification can naturally make observed bytes differ from an input
image.

As a direct pairing diagnostic, this command generated C with unmodified
`bolo.b33` and the even sample:

```sh
build/tools/apple2tc/apple2tc decoded/bolo/bolo.b33 --simple-c \
  --run-data=decoded/bolo/bolo-1-even-96-iter6.json --generation-aware \
  >/tmp/bolo-even96-base.c 2>/tmp/bolo-even96-base.stderr
```

Generation completed but warned that `$10DD` and numerous other PCs were
undefined or invalid. It emitted 23,761,560 bytes / 726,202 lines in 12.21
seconds at 174,140 KB peak RSS; stderr contained 199,781 bytes / 4,814 lines.
This is not a valid baseline for the sample and is not comparable to the
historical 88,440,862-byte result.

The user approved `bolo-patched.b33` as the measurement input instead. This is
explicitly a patched-image baseline, not a measurement of unmodified
`bolo.b33`. The approved generation and syntax-validation commands were:

```sh
/usr/bin/time -f 'elapsed=%e maxrss_kb=%M exit=%x' \
  -o /tmp/bolo-even96-patched-generate.time \
  build/tools/apple2tc/apple2tc decoded/bolo/bolo-patched.b33 --simple-c \
  --run-data=decoded/bolo/bolo-1-even-96-iter6.json --generation-aware \
  >/tmp/bolo-even96-patched.c 2>/tmp/bolo-even96-patched-generate.stderr
/usr/bin/time -f 'elapsed=%e maxrss_kb=%M exit=%x' \
  -o /tmp/bolo-even96-patched-syntax.time \
  cc -std=gnu11 -pthread -Iinclude -fsyntax-only \
  /tmp/bolo-even96-patched.c
```

Generation succeeded and emitted 88,415,146 bytes / 3,064,875 lines in 20.46
seconds at 472,572 KB peak RSS. The generated C SHA-256 is
`4051e339b7616eb3f8b5759ee61c5695c63013beec071636d7f8d6031dea74d9`. The
generator wrote 47,116 bytes / 1,190 stderr lines, including 1,107 warnings
(among them invalid-instruction warnings at `$0000`, `$0090`, `$00B1`,
`$00B7`, `$03E8`, `$2017`, and many addresses in `$9Dxx-$9Fxx`). GNU C11
syntax-only validation passed in 7.20 seconds at 1,325,400 KB peak RSS. The
historical output was 88,440,862 bytes / 3,065,550 lines; this run is 25,716
bytes smaller (about 0.03%), consistent in scale but not an exact
reproduction across generator revisions. No object-size or runtime replay
measurement was made. Syntax validation does not establish that the generated
Bolo program runs correctly.

The earlier exploratory results for the separate first-96 sample are not
reproducible comparisons to this even sample: with `bolo-relocated.b33`,
generation produced 22,627,996 bytes / 751,359 lines in 4.61 seconds at
124,976 KB peak RSS and warned that `$10DD` was undefined/invalid. With
`bolo-patched.b33`, it produced 22,654,692 bytes / 752,799 lines in 4.60
seconds at 125,508 KB peak RSS and 2,255 stderr lines, including a ROM notice
and warnings. The respective `s_generation_validity_constraints` sections
were 8,444,966 and 8,465,095 bytes; `generation_match_at_pc` was 9,897,600
and 9,901,394 bytes. No compile, object-size, or replay measurement was made
for those exploratory outputs.

Retain the previous results in the
[block-dispatch plan](2026-11-25-code-generation-block-dispatch-implementation.md#iteration-7-one-pc-dispatcher)
as historical only: 88,440,862 bytes / 3,065,550 lines, 20.59 seconds and
472,100 KB peak RSS to generate; syntax-only GNU C11 validation took 7.05
seconds and 1,325,592 KB peak RSS. The same historical analysis attributes
39,518,113 bytes to validity constraints and 42,970,803 bytes to
`generation_match_at_pc`. Exact sample data and reproduction procedure are
required before those values can serve as a reproducible Phase 1 benchmark.

**Task 1.5 — mutation and initialization inventory.** Existing behavior is
limited to the generated runtime and its supported low-memory code model:

| Entry point / operation | Existing tracking behavior and boundary |
| --- | --- |
| Generated CPU stores, read-modify-write stores, zero-page stores and stack pushes | `poke`, `poke_zpg` and `push8` route writes through `ram_poke_impl` in [`system-inc.h`](../../include/apple2tc/system-inc.h#L136), [`system-inc.h`](../../include/apple2tc/system-inc.h#L188), [`system-inc.h`](../../include/apple2tc/system-inc.h#L200) and [`system-inc.h`](../../include/apple2tc/system-inc.h#L220). For changed bytes below `$C000`, `generation_track_write` updates matching validity units and opcode-site bytes; only a write that changes a tracked signature marks generation state dirty. Unchanged and unrelated writes do not. The generator marks the originating store only for a targeted continuation in [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp#L1343). |
| Public `ram_poke(addr, value)` | Clears writer attribution, then calls the same implementation; changed signature-relevant low-RAM writes are observed but treated as un-attributed host writes. See [`system-inc.h`](../../include/apple2tc/system-inc.h#L163). Writes at or above `$C100` fail closed in generation-aware mode. The `$C000-$C0FF` backing area is not generation-tracked; executable code in the I/O range is rejected by [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp#L435). |
| `reset_regs()` and `set_regs()` | `reset_regs()` fills RAM with `$FF`, resets the active generation and initializes validity; the bulk fill itself bypasses per-write tracking, but validity is initialized against the resulting memory. `set_regs()` changes registers only and sets generation state dirty so a restored PC is checked. See [`system-inc.h`](../../include/apple2tc/system-inc.h#L84) and [`system-inc.h`](../../include/apple2tc/system-inc.h#L101). |
| Generated `init_emulated()` | The generated initializer copies initial RAM/language-card state before calling `generation_initialize_validity()`, so those startup writes bypass the runtime hook but are included in initial validation. See [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp#L262) and [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp#L284). `--generation-aware` currently rejects `--language-card` and `--rom` in [`apple2tc.cpp`](../../tools/apple2tc/apple2tc.cpp#L258). |
| Host initialization and reboot | `a2host_init_emulation()` resets state, installs a Disk II ROM at `$C600` through a cast of `get_ram()`, then calls `init_emulated()`. The user approved modeling fixed ROM contents in `$C100-$CFFF` as initialized, simulated read-only memory; the current generation-aware path does not yet provide that general model. See [`a2host.c`](../../lib/a2host/a2host.c#L976) and [`disk2.c`](../../lib/a2io/disk2.c#L361). `a2host_reboot()` loops over all addresses through public `ram_poke`, which would hit the `$C100+` rejection in a generation-aware generated runtime. Its comment says this reboot path is currently used only by the 6502 engine, not generated builds; keep that limitation explicit. See [`a2host.c`](../../lib/a2host/a2host.c#L1040) and [`a2host.c`](../../lib/a2host/a2host.c#L1067). |
| I/O, ROM and language-card host APIs | `io_load_rom`, `io_restore_language_card`, `io_refresh_main_ram_view` and `io_write_upper_visible` manipulate I/O or `$D000-$FFFF` mapped state outside `generation_track_write`; the current generation-aware CLI excludes `--rom` and language-card mode. The user approved fixed Apple II Plus ROM contents at `$D000-$FFFF` as a potential initialized, simulated read-only region. This is not approval for writable language-card RAM, dynamic bank mapping, or untracked runtime writes; those remain unsupported until their semantics are separately specified. See [`a2host.c`](../../lib/a2host/a2host.c#L398), [`a2host.c`](../../lib/a2host/a2host.c#L407), [`a2host.c`](../../lib/a2host/a2host.c#L425) and [`a2host.c`](../../lib/a2host/a2host.c#L429). |
| Probes and snapshots | Probe `peek8` is read-only; register assignment is rejected, and probe actions are counters/output/key delivery/stop. Snapshots write `get_ram()` and registers to files; they do not call `ram_poke`. See [`probes.md`](../probes.md#L188), [`probes.md`](../probes.md#L271), [`probe.c`](../../lib/a2host/probe.c#L107) and [`probe.c`](../../lib/a2host/probe.c#L643). `get_ram()` refreshes the high-memory view, which remains outside the supported generation-aware executable-code range. |
| Direct RAM writes found in repository search | The only direct element assignment to `s_ram` is the central `s_ram[addr] = value` in `ram_poke_impl`; generated startup also uses explicit bulk initialization. `a2_disk2_install_rom` is the known cast-based direct write and targets `$C600`. This source search does not constrain external code that casts away `get_ram()`'s `const`. |
| Trace collector | Separate from generated-code validity: [`DebugState6502.cpp`](../../lib/cpuemu/DebugState6502.cpp#L276) observes instructions during `Mode::Collect`; a normal memory-writing instruction targeting an already executed address calls `saveGeneration()` before the store, regardless of whether the value changes ([`DebugState6502.cpp`](../../lib/cpuemu/DebugState6502.cpp#L350)). It does not provide a complete write history or prove unobserved bytes immutable. |

No untracked low-RAM mutation route was found among the in-repository host,
probe and generated-runtime APIs. External callers that mutate through a
casted `get_ram()` pointer remain outside the tracking contract. The user
approved fixed peripheral ROM (`$C100-$CFFF`) and Apple II Plus ROM
(`$D000-$FFFF`) as initialized, simulated read-only regions; this is a design
constraint for future implementation, not behavior implemented by the current
generation-aware path. The model must distinguish immutable ROM from writable
language-card RAM and dynamic mapping, and must fail closed if writes or
mapping changes can alter the selected bytes.

**Task 1.6 — instrumentation and measurement inventory.**

| Item | Classification | Reason / present status |
| --- | --- | --- |
| Runtime validity counters, dirty state, write tracking, body selection and fail-closed diagnostics | **Keep** until superseded by an approved implementation | They prevent stale generated instructions and are part of correctness, not optional profiling. Their current implementation is in [`system-inc.h`](../../include/apple2tc/system-inc.h#L28) and [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp#L920). |
| Cycle charging, debug output and probe dispatch | **Keep** | `CYCLES()` and edge-cycle accounting affect timing and observable debug/probe behavior in [`system-inc.h`](../../include/apple2tc/system-inc.h#L54). |
| `a2run --collect` / `DebugState6502::collectData` and run-data output | **Isolate** as trace-collection tooling | Needed to produce evidence for decompilation, but distinct from production generated-code validity. Same-value write-triggered generation saves are a known collection behavior; changing them requires preserving all relevant evidence. |
| `--generation-aware` CLI, candidate materialization and generation-specific emitter/runtime blocks | **Isolate** behind the reference path during migration | Preserve as the behavior oracle until the new path passes review gates; eventually converge on one generator, not two permanent implementations. |
| Test-harness generated-source counts | **Keep test-only** | The Python checks in [`generation-switch-test.sh`](../../tests/generation-switch-test.sh#L858) parse source bytes, helper/case counts and emitted guard counts. They are static shape measurements, not runtime counters. |
| Optional production instrumentation to remove now | **None identified** | No correctness-critical tracking, diagnostics, debug or probe behavior is removed in Phase 1. |

The directed harness currently supplies total generated-source size and static
shape counts for the two fixtures. The following measurements are unavailable
for a reproducible Phase 1 baseline: generated-C section sizes for the directed
fixtures; compiled object/metadata size; current decompiler and C-compiler
wall-time/peak-RSS; replay wall-time; and runtime counts for write-hook calls,
dirty transitions, signature resolutions/cache hits, and body selections.
Existing tests compare behavior and cycle/probe results but do not collect
these performance counters. Add opt-in or test-only measurement only in a
dedicated task; normal generated output must not pay for disabled measurement.

**Gate 1 decisions received:**

| Decision | Approved direction |
| --- | --- |
| Experimental option | Use `--generation-local-validity`; retain `--generation-aware` as the reference during migration. |
| Source baseline | Approve `0a0040a`, with the historical toolchain caveat above. |
| Mutation contract | Track writable low RAM through the shared write path. Fixed ROM contents at `$C100-$CFFF` and `$D000-$FFFF` may be initialized as simulated read-only memory; this does not approve writable language-card RAM or dynamic mapping. |
| Measurement approach | Use opt-in/test-only counters and external timing, RSS, object-size and source measurements in dedicated tasks; do not burden normal output with disabled measurement. |
| Bolo sample | The historical even-96 file is available. The user approved `bolo-patched.b33` as its Task 1.4 measurement pairing after the unmodified `bolo.b33` pairing produced undefined/invalid PCs. Task 1.4 is complete as a patched-image baseline; do not describe it as an unmodified-Bolo result. |

**Gate 1 is closed.** Phase 1a has not started; wait for explicit approval
before beginning it. Preserve the existing upper-memory fail-closed
behavior until the approved read-only ROM model has a separately reviewed
initialization, write and mapping contract.

### Phase 1a: isolation and ordinary-path cleanup

- **[TASK 1a.1]** Compare the baseline with current `PrintSimpleC.cpp`,
  `Disas.h`/`Disas.cpp`, `apple2tc.cpp` and `system-inc.h`, including
  uncommitted changes. List generation-specific edits and later unrelated
  fixes separately; do not edit files in this task.
- **[DECISION 1a.D]** Choose the minimal generation-analysis/emission
  boundary and identify which existing shared functions remain common. State
  how the reference and experimental modes coexist temporarily.
- **[TASK 1a.2]** Extract one approved cohesive helper or type without
  changing emitted output. Build `apple2tc` and run the focused suite.
- **[TASK 1a.3]** Repeat the previous task for each remaining approved helper,
  one coherent extraction at a time; update build files only when needed.
  Compare ordinary generated output and run the focused suite after each.
- **[TASK 1a.4]** Remove or isolate one confirmed optional instrumentation
  path at a time; verify disabled instrumentation produces no runtime work.
  Keep mandatory errors, probes and validity tracking. Stop at Gate 1a.

### Phase 2: semantic body inventory

- **[DECISION 2.D]** Specify the exact body, entry and continuation fields,
  semantic equality, cycle/probe identity and evidence provenance. Include
  how two equivalent bodies at different PCs retain their own dependencies.
  **Direction approved 2026-11-27:** Intern opcode templates by their absolute
  instruction PCs and opcode/decode sequences; different addresses are
  different templates. Operand and ordinary data values do not split opcode
  templates. Keep per-entry bindings, execution/continuation contracts and
  evidence separately, so a constant-specialized emitted body is not confused
  with another specialization or a dynamic-operand body. Assume operands
  static unless run-data proves otherwise, using the first executed operand
  as the baseline; differences in partial saved segments alone are not proof
  of execution. A recording that omits an actual dynamic operand needs better
  collection. Preserve provenance and unknown evidence, and do not weaken the
  current reference emitter's existing fail-closed checks. First-instruction
  `operandChanged` compares later executions against first observed bytes,
  not write events, and must not be interpreted as a complete write history.
  Phase 2 inventories existing materialized candidates without changing
  emission; incremental reuse before disassembly remains Phase 6.
- **[TASK 2.1]** Add the approved descriptor types without connecting them
  to output. Add a focused equality test and build its target.
- **[TASK 2.2]** Test that different operand values share an opcode template
  but distinct static specializations remain distinguishable; instruction
  lengths, entry/exit targets and cycle/probe behavior must not be conflated.
  Dynamic-only operand values are excluded from specialized body identity.
  **Progress:** Preliminary descriptor/equality types and focused tests are in
  `SemanticBody.h` and `semantic-body-test.cpp`; they are not connected to the
  generator. They separate absolute-PC opcode templates, operand bindings
  (constant, dynamic or unknown), block/continuation entry contracts,
  outgoing edges, byte-mapping context and candidate byte provenance.
  Equality distinguishes specialization, cycle/probe and mapping contracts
  without splitting opcode templates on operands. The focused target builds
  and passes. These types still need to be populated from actual candidates
  and validated against directed entries, continuations and overlapping code.
- **Collection evidence diagnostic, approved 2026-11-27:** New recordings add
  `GenerationInstructionEvidence`, version 1, without changing legacy
  `FirstInstructions` or generation segments. For each generation/PC with a
  relevant execution, it counts (a) executions with an opcode different from
  that PC's first opcode, (b) executions of the first opcode with different
  operand bytes, and (c) different-opcode executions whose bytes differ within
  the first opcode's operand span and could set the legacy operand flag. The
  third count overlaps the first. Totals report both executions and distinct
  PC/generation pairs, not globally unique PCs.

  Each nonzero category retains its first sample's three raw bytes, registers,
  zero-based instruction index since collection started, and emulator cycle
  counter. It also retains the PC and the first-observed three bytes for
  correlating with an instruction trace. The cycle counter is the emulator's
  wrapping simplified counter, not the external Bolo CSV cycle domain. The
  sample is taken at execution, before any generation save caused by that
  instruction; generation numbers identify the collector's then-current
  interval, not proof that a particular segment contains that instruction.
  Sparse records do not imply unlisted code was unchanged or unexecuted.
  Same-opcode comparison is against the *first* opcode only; it does not prove
  or disprove operand variation within later opcode alternatives. A sample is
  not a complete execution or write trace. This diagnostic remains in
  collection until complex runs have been reviewed; it does not add generated
  runtime checks. Older recordings lack these diagnostics.
- **Phase 2 report interface:** The user selected an opt-in `apple2tc`
  report written separately from generated C. The preliminary report is
  enabled with `--semantic-inventory=<path>` together with
  `--generation-aware --simple-c --run-data=<path>`. It inventories the
  reference emitter's representative candidates and their block and targeted
  continuation entries. It associates each entry with interned opcode-template,
  preliminary semantic-body, and emitted-reference-body IDs. IDs are local to
  one report. Candidate state/generation indices identify materialized input;
  they do not prove the entire candidate was executed.

  `entryOpcodes` groups candidate opcode values and byte provenance by entry
  and instruction PC. `firstExecutedValue` only confirms that the opcode
  matches the first execution at that PC. `initial-image` and `saved-segment`
  are materialized-byte sources, not proof of execution; segment provenance
  records the most recent contributing saved generation. Each entry also
  lists per-instruction bytes, mapping, mutability, and known static operand
  dependencies. `knownDependencyCount` counts distinct opcode-start and
  known-constant-operand addresses, not unknown operands or a complete
  validation signature. All low RAM is classified writable even without an
  observed writer; upper memory remains uncertain until its runtime mapping
  and mutation contract is proved. No byte is yet classified proven immutable.

  **Reference versus semantic inventory, approved 2026-11-27:** Keep a reusable
  semantic candidate inventory separate from reference-emitter behavior.
  `SemanticInventoryBuilder` builds interned descriptors and byte evidence
  independently of Simple C; the report associates these with extracted
  reference bodies. `referenceInstructions` separately records each candidate
  instruction's reference dynamic-operand setting and any local opcode-site
  variants, including their sizes, cycles and static site constraints. These
  fields describe the reference's site plan, not proof that every listed
  instruction is reachable after a terminal variant.

  Candidate descriptors and their cycle/edge fields describe materialized
  suffixes, not every combination of locally composed variants. The report
  reads version-1 collection diagnostics to mark an operand byte dynamic when
  a same-first-opcode sample proves it changed. A diagnostic retains only the
  first sample per category and generation, so an unchanged byte in that sample
  is not proof that it never varied. Ambiguous legacy operand changes and
  absent/mismatched first observations remain unknown. Diagnostic loading is
  currently opt-in with the report and rereads the recording once; ordinary
  generation is unchanged. Do not use provisional descriptors, IDs or known
  dependency counts as complete dispatch validation signatures.
- **[TASK 2.3]** Build descriptors for one existing candidate from `Disas`
  blocks. Test block starts and resume entries against a directed fixture;
  emitted C remains unchanged.
- **[TASK 2.4]** Intern descriptors using a hash plus equality. Test duplicate
  reuse and a forced hash collision with unequal bodies.
- **[TASK 2.5]** Inventory all reference candidates, retaining candidate-to-
  body/entry associations. Compare counts and representative bodies with the
  existing emitter; run the focused suite.
- **[TASK 2.6]** For a directed fixture, report all evidenced opcode starts
  and values per entry, including overlapping streams; retain provenance and
  list static operand dependencies. Verify against the fixture's bodies.
- **[TASK 2.7]** Classify those dependencies as writable, proven immutable,
  or uncertain under supported mutation routes. Test an unobserved possible
  writer and a byte used as both operand and opcode.
- **Progress through 2.7:** The collision-checked interners have duplicate and
  forced-collision tests. The directed same-block fixture verifies block and
  continuation suffixes, cycle contracts, candidate associations, differing
  opcode alternatives, reference-body reuse and byte-identical generated C
  with/without the report. The overlap fixture asserts an unexecuted writer
  and an unexecuted entry whose opcode is another entry's operand; both uses
  are reported writable. A composed-site fixture verifies reference variants
  and reference operand reads separately, and a synthetic diagnostic checks
  proven dynamic operands and malformed evidence. `cmake --build build --target apple2tc
  semantic-body-test`, `build/tests/apple2tc/semantic-body-test`, and
  `bash tests/generation-switch-test.sh build` pass. The report is still
  preliminary for the reasons above. No generation dispatch or emitted C
  behavior has been changed.

  As a bounded shape check, the first two generations of
  `bolo-1-first-96-iter6.json` with `bolo-patched.b33` canonicalized to one
  representative: 3,603 entries (3,527 block, 76 continuation), 3,603 opcode
  templates, 3,603 semantic bodies and 3,603 reference bodies. The report was
  18,473,314 bytes, with 5,977 constant and 5,510 unknown operand-byte
  bindings and no reference opcode sites. Its key statuses were 1,786
  single-body and 1,817 incomplete. Under a 1 GiB virtual-memory cap the
  command took 1.43 seconds and 129,480 KiB peak RSS. The recording is a
  truncated sample, not a representative gameplay comparison or proof of
  completeness; the disassembler also emitted invalid-instruction warnings.
  The report's size warrants profiling before using it on a full recording.
- **[DECISION 2.D2]** Specify compact key search, bounds, deterministic
  tie-breaking, incomplete evidence handling, and body-versus-signature
  comparisons. Distinguish the selection key from complete validation.
  **Direction approved 2026-11-27:** For the analysis-only prototype, search
  one address before two, in ascending lexicographic order, with at most 128
  eligible addresses and 64 distinct bodies. Compare every candidate signature
  against signatures of other bodies; multiple signatures for one body do not
  need distinguishing. An eligible address must have a known dependency value
  in every candidate signature. Unknown or conflicting dependency evidence
  yields `incomplete`; exceeding a bound yields `search-limit`. Neither is a
  proof that no key exists. `no-key-within-bound` means no one- or two-address
  key was found among the common eligible addresses, not that no larger key
  exists. A single fully evidenced body needs no choice key. Key selection
  does not replace complete validation of opcodes and static operands.
- **[TASK 2.8]** Prototype and test a one-address key for bodies differing at
  multiple opcodes, a two-address key when no one address suffices, duplicate
  generations for the same body, and indistinguishable/incomplete bodies.
  Compare small-case results with an exhaustive reference, report key and
  validation sizes, and stop at Gate 2.
  **Progress:** `SemanticKey.h` implements the bounded search; the opt-in report
  adds a `selectionKey` per entry with status, addresses and distinct
  known/unknown dependency counts per body. These counts describe the
  inventoried candidate dependencies, not proven complete validation for
  locally composed reference variants. Tests cover one- and two-address keys,
  repeated bodies, unknown evidence, indistinguishable signatures, both
  search limits and 4,096 small cases compared with an independent pairwise
  exhaustive reference. Directed reports cover a one-address key, a
  single-body entry and an incomplete entry. Generated dispatch is unchanged.
  **Stop at Gate 2:** review these results and the remaining evidence and
  composed-variant limitations before Phase 3.

**Phase 2 follow-up — invalid-tail blocks (added 2026-11-30; pending before
Phase 8):** Some generated blocks may decode data as instructions until they
end at an invalid opcode. In the Bolo `foo.c` example, `$1827` is one such
terminal; `$1819` branches to `$184E` or `$1821`, which also lead to invalid
instructions, and no blocks lead to `$1819`. These are evidence that the
region may be data, not proof based on address or invalidity alone.

- **[TASK 2.9]** Inventory blocks ending in invalid instructions and trace
  their incoming/outgoing edges. For the `$1819` example, establish whether
  either successor has a valid reachable continuation and whether `$1819`
  has any valid predecessor or independent entry/execution evidence. Report
  connected invalid-tail regions separately from isolated invalid blocks;
  do not infer code/data boundaries solely from the example's addresses.
- **[TASK 2.10]** Propose and test a conservative filter for blocks supported
  by that evidence as accidental data-as-code. Compare retained blocks,
  semantic bodies, generated output size and processing cost before/after;
  check representative code flow and behavior against the interpreter. Keep
  ambiguous blocks and their diagnostics unless the evidence justifies
  exclusion. Record any simplifications in inventory or code generation, then
  stop for review before applying the filter more broadly.

**Progress 2026-12-04:** Local-validity candidate construction now filters an
invalid body only when each invalid opcode is absent from execution evidence
and that address has a positively observed supported opcode alternative.
Execution evidence combines `FirstInstructions` with changed-opcode
`GenerationInstructionEvidence`; missing evidence or an observed invalid
opcode retains the candidate and the existing fail-closed behavior. In
`bolo-patched-3.json`, `$9F10` starts as `$14`, but its first observed opcode is
`$9D`, with `$60` observed later. Generation from the first 512 states now
emits the `$9D` body; the first 4096 states emit both `$9D` and `$60`. The
4096-state output still rejects `$9F16`, so this does not establish that the
full Bolo run works. This is candidate-level filtering only; TASK 2.9's
invalid-tail graph inventory and TASK 2.10's broader size, cost and
interpreter comparisons remain open.

### Phase 3: local validity in shadow mode

- **[DECISION 3.D1]** Specify the signature, unit identity, dirty/invalid
  states and reverse-index invariants, including multiple dependents for an
  overlapping byte. Select a simple reference matcher for tests.
  **Direction approved 2026-11-27:** Use an opt-in shadow unit for each
  entry/continuation and compatible mapping context. Its signatures retain
  all static opcode and operand dependencies, including unknown evidence.
  Changed writes dirty every dependent unit, including overlapping entries
  and suffixes; unchanged and unrelated writes do not. Resolve a dirty unit
  with a straightforward full-signature matcher and cache a matching body,
  no known match, ambiguous match, or unknown result. An incomplete candidate
  whose known bytes match prevents a proven unique match. Do not read I/O or
  unmodeled upper mappings as ordinary RAM. The existing selector remains
  authoritative; a no-known-match result does not prove that an unrecorded
  composed alternative is invalid.
- **[TASK 3.1]** Add a unit test for one writable single-body signature:
  initial match, mismatch, restore and unknown. Implement the reference
  matcher without changing generated dispatch.
- **Progress 3.1–3.3:** A C-compatible full-signature matcher distinguishes
  unique, no-known-match, unknown and ambiguous results. It does not read
  `$C000+` as ordinary RAM. Entry units are grouped by entry PC, originating
  block PC, entry kind and language-card setting; unknown bytes remain
  dependencies. A sparse sorted reverse index deduplicates each address/unit
  pair while preserving multiple dependents. Initialization resolves against
  actual RAM and is repeated after reset and generated memory loading. The
  shadow resolver currently uses the same straightforward matcher as the test
  oracle; comparisons against it verify cache and update propagation, not an
  independent matching algorithm. Duplicate signatures within one unit are
  coalesced, and identical constraint lists and signature lists are interned
  across units in emitted shadow metadata.
- **[TASK 3.2]** Add and test the address-to-unit index for one address,
  unrelated addresses and two overlapping dependents.
- **[TASK 3.3]** Add shadow initialization from actual RAM and test reset
  and reload. Compare shadow results to the reference matcher.
- **[TASK 3.4]** Add shadow updates for changed and unchanged writes through
  the approved shared write path. Test direct and public writes; leave the
  old selector authoritative.
- **[TASK 3.5]** Extend focused tests to indirect, indexed, RMW and stack
  writes and a dynamic-operand/overlapping-opcode byte. Address any supported
  mutation route missing from phase 1's inventory before continuing.
- **Progress 3.4–3.5:** `--local-validity-shadow` requires
  `--generation-aware` and emits shadow metadata, initialization, changed-write
  tracking and entry resolution. It does not select or reject execution; the
  existing selector remains authoritative. Shadow hooks run through the
  existing low-RAM write path, including public writes. Directed fixtures
  check direct, indexed, indirect, RMW and stack writes, reset/reload, and a
  dynamic operand overlapping another entry's opcode. The overlap test uses
  synthetic diagnostic evidence to exercise the dynamic binding. Same-block
  shadow execution also matches interpreter debug/probe events and cycle
  accounting. Default generation does not emit shadow code.
- **[TASK 3.6]** Add a repeated-entry/cache test with test-only counters:
  after initial resolution, 1,000 unchanged entries add zero full resolutions;
  a relevant change forces at most one lazy resolution before subsequent
  unchanged entries. Check unknown, ambiguity and restoration separately.
- **Progress 3.6:** Test-only counters verify 1,000 repeated entries perform
  no additional resolution for matching, no-known-match, unknown and
  ambiguous results. A changed dependency causes one resolution on the next
  entry; unchanged/unrelated writes cause none, and multiple writes before
  entry coalesce. The counters are not present in normal generated output.
- **[TASK 3.7]** Measure synthetic independent-site scaling and write-heavy
  versus entry-heavy workloads. If eager or hybrid comparison needs a
  prototype, keep it isolated and temporary; record code, memory and time.
- **Progress 3.7:** `local-validity-benchmark` emits actual shadow source for
  4, 16, 64 and 128 independent two-body sites with both 2 and 64 recorded
  joint vectors. For each site count the emitted shadow source is
  byte-identical across the two vector counts. Respectively, source sizes
  were 2,527 / 8,190 / 31,074 / 62,031 bytes; metadata sizes including
  struct padding and shadow state were 608 / 2,336 / 9,248 / 18,464 bytes;
  address and dependent counts each equal the site count. These metadata
  totals exclude generated machine code and the program's RAM.

  One Debug-build run on 64 independent sites gave:

  | Workload | Prototype | Changed writes / affected updates | Full resolutions | Entries | Time |
  | --- | --- | ---: | ---: | ---: | ---: |
  | Entry-heavy | Lazy | 1,000 / 1,000 | 1,000 | 1,000,000 | 5,763 us |
  | Entry-heavy | Eager full match | 1,000 / 1,000 | 1,000 | 1,000,000 | 5,648 us |
  | Write-heavy | Lazy | 1,000,000 / 1,000,000 | 1,000 | 1,000 | 17,121 us |
  | Write-heavy | Eager full match | 1,000,000 / 1,000,000 | 1,000,000 | 1,000 | 31,358 us |
  | 16-byte overlay | Lazy | 16,000 / 16,000 | 1,000 | 1,000 | 297 us |
  | 16-byte overlay | Eager full match | 16,000 / 16,000 | 16,000 | 1,000 | 630 us |

  The overlay metadata was 776 bytes. Eager is a test-only prototype that
  immediately performs the same full match after each write, not an optimized
  incremental mismatch-counter implementation; no separate eager generated
  code or object-size measurement was made. These single-run synthetic
  timings do not establish a general performance winner.
- **[TASK 3.8]** Shadow-test a key that selects a known body while a non-key
  opcode or static operand still has the old value: reject on entry, allow
  unaffected blocks, then accept the completed or restored signature.
  Compare against the complete reference matcher; test cached rejection and
  no repeated resolution on unchanged entries.
- **Progress 3.8:** The test uses the Phase 2 key finder to select a body on
  one changed opcode while another static byte retains its old value. Full
  shadow matching rejects the partial signature, an unrelated unit remains
  valid, and completed and restored signatures select the expected bodies.
  Repeated rejected and valid entries reuse their cached results. This is a
  shadow test only; generated execution still uses the reference selector.
- **[DECISION 3.D2]** Choose lazy, eager or hybrid policy from the evidence.
  State how the selection key, all validation dependencies, invalid results
  and partial writes are handled and which fast-path work remains. Stop at
  Gate 3.
  **Direction approved 2026-11-27:** Use lazy resolution provisionally. A
  changed dependency dirties every affected unit; the first subsequent entry
  matches the complete static signature and caches the result. Unchanged and
  unrelated writes do not dirty it. A compact key may narrow candidate bodies
  but must never replace full validation; if no sound key is available, fall
  back to complete matching. Future authoritative dispatch must reject an
  unknown, ambiguous or no-match result before executing that affected entry,
  while allowing partial writes and unaffected entries. Repeated entries use
  the cached result with no signature scan. The synthetic comparison does not
  rule out a more efficient incremental eager or hybrid policy; revisit if
  representative measurements justify it.

  **Gate 3:** Stop before Phase 4. Shadow results are diagnostic, not yet
  authoritative: the inventory still does not establish all composed
  alternatives or supported upper-memory mapping semantics. No runtime
  decision relies on the prototype keys. Full matching in the current shadow
  also reuses the reference matcher, so the tests independently exercise
  invalidation and caching but do not compare two matching implementations.
  Focused validation passed with `cmake --build build --target apple2tc
  local-validity-test local-validity-index-test local-validity-benchmark`,
  both local validity tests, `build/tests/apple2tc/local-validity-benchmark`,
  `bash tests/generation-switch-test.sh build` and `git diff --check`.

### Phase 4: local dispatch

- **[TASK 4.1]** Add the approved experimental mode selection without changing
  the existing option's behavior. Test CLI parsing and unsupported options.
- **[TASK 4.2]** Emit a single-body case with no evidenced opcode change and
  no generation guard, including writable RAM. Test its source shape and
  recorded interpreter behavior. Apply the separately reviewed ROM contract.
- **[TASK 4.3]** Emit a single-body case which requires validity because of
  recorded change evidence, using cached validity and no body-choice switch.
  Test unchanged execution, unknown mutation and restore; invalid execution
  in that tracked case must stop before the body runs.
- **[TASK 4.4]** Emit a two-body local dispatch from the cached unit ID.
  Test both alternatives and unknown/ambiguous results.
- **[DECISION 4.D]** Define the precise evidence and CFG conditions for
  independently composing sites. Specify rejection for unsupported coupled
  or overlapping combinations.
- **[TASK 4.5]** Enable the approved independent-entry case. Test a
  previously unrecorded combination across entries and reject an unsupported
  mixed signature within an entry.
- **[TASK 4.6]** Verify source shape and run the complete focused suite;
  present one case of each kind at Gate 4. Keep the reference path.

**Progress 4.1:** The reserved `--generation-local-validity` option is parsed
separately from the reference mode. Until local dispatch is implemented it
fails explicitly rather than silently emitting reference code. CLI rejection
cases and the existing generation-switch regressions pass after rebuilding
`apple2tc`.

**Task 4.2 — revised recording assumption and historical fixed-ROM proposal.**
The user chose
to specify the contract now rather than defer this task, and requested
optional Disk II ROM support in addition to Apple II Plus ROM, matching
whether a disk was mounted during collection. The
user also noted that the reference implementation's rejection of `--rom`
is not a reason to exclude it from the new path. The inventory currently
classifies all low RAM as writable and upper memory as uncertain; no byte is
proven immutable. That classification no longer prevents a guard-free
single-body entry: the user has since selected the recording-coverage
assumption above. Keep the existing reference option behavior unchanged.

The original proposed scope covers the built-in Disk II ROM at `$C600-$C6FF` when a
disk was mounted, and a fully initialized Apple II Plus ROM image at
`$D000-$FFFF`. Preserve the emulator's current optional Disk II behavior:
`a2_io_peek` and `a2_io_inspect` expose the controller ROM when at least one
drive is mounted. When present, its bytes are fixed and immutable for
generated code; otherwise do not silently install it. Match the interpreter's
actual read, inspection and snapshot semantics rather than assuming all
memory-view APIs are identical. Other peripheral addresses remain uncertain.

**Disk-presence evidence decision:** Use a recording-wide flag captured from
the actual mounted state at collection start. The user selected this over
detecting a Disk II ROM region in the initial generation: the current initial
generation starts empty, and saved
segments describe generated/executed code, so absence of a ROM segment does
not show that the controller was absent. A program can also read ROM bytes as
data without executing them. One flag applies to all generations; changing
disk presence during collection is not represented by this initial design.
For older recordings without the flag, require an explicit disk-presence
choice or a new recording; do not silently assume either presence or absence.
Reject malformed or conflicting evidence explicitly. Preserve existing
reference-mode and ordinary workflows until their compatibility is separately
reviewed.

Also support `--rom` in the experimental mode for an input ROM that fits in
`$D000-$FFFF`, with the same bytes and initialization semantics used by the
interpreter; reject a larger or conflicting image explicitly until its
mapping is specified. `--language-card` and dynamic bank mapping remain
unsupported by this fixed-ROM proof.

The following contract is a historical proposal, not an implemented guarantee.
The user subsequently chose the simpler recording-based approach documented
under Progress 4.2b and 4.2c below. In particular, do not implement its
host-wide lifecycle restrictions or immutable-byte proof without new evidence
and review.

1. **Image and evidence.** Only a byte supplied by a known, non-writable,
   fully initialized Disk II or selected upper ROM range is eligible. The
   image used for decoding, generated initialization and runtime reads must
   be identical.
   Compare any recorded first-executed instruction bytes and other relevant
   recorded evidence against that image; reject conflicting or incomplete
   evidence rather than silently substituting a ROM. Do not infer immutability
   merely from a read-only disassembly range, an unobserved writer or a
   first-execution observation.
2. **Mapping.** While an experimental program relying on this proof is
   runnable, a present Disk II ROM and upper reads must continue to resolve
   to their exact ROM images. A read
   *or* write of `$C080-$C08F` can change the language-card mapping even when
   `--language-card` was not selected. Reject such accesses explicitly before
   they change mapping, including calls through the public host I/O API.
   Continue to reject CPU and `ram_poke` writes at `$C100-$FFFF`. Other
   supported I/O and low-RAM writes retain their existing behavior. This is
   an explicit temporary restriction, not an assertion that language-card
   accesses do not occur.
3. **Host mutations and lifecycle.** The host must enforce the fixed-ROM
   invariant for the whole runnable interval, not just for generated CPU
   stores. In particular, prevent `io_load_rom`, `io_restore_language_card`
   and `io_write_upper_visible` from changing the image or mapping after it
   becomes runnable. Establish the initial image and mapping before marking
   the engine ready; `run_emulated` must fail closed while uninitialized.
   `reset_regs` invalidates readiness until generated initialization restores
   the agreed state. Repeated initialization must restore the same image;
   reject host reinitialization or reboot before it can modify a runnable
   fixed-ROM machine, unless a separately defined safe shutdown/restart
   protocol is implemented. `set_regs`, `get_ram`/view refresh and probes
   must not invalidate the proof. External code that circumvents the API by
   casting away `get_ram()`'s constness remains outside the supported
   contract, as in Phase 1.
4. **Entry selection.** Under the recording-coverage assumption, omit a local
   generation guard for a single-body entry with no evidenced opcode change,
   including in RAM. This does not claim that its bytes are immutable.
   For entries requiring selection or validation, use their complete static
   dependencies, including overlapping streams; reject known conflicting or
   unsupported alternatives. A dynamic operand is runtime data only when
   established as such, and an overlapping opcode or static use remains a
   dependency. Do not add per-entry byte or mapping comparisons to the
   untracked case.
5. **Compatibility and observability.** Apply fixed-ROM restrictions only
   when experimental output actually relies on the proof. Preserve reference
   output and preserve the existing optional Disk II behavior. Preserve cycle counts, probes,
   register state and yields. Match the interpreter's simplified timing
   model, not the external cycle CSV. No rule may depend on Bolo or another
   specific game.

The proposal is motivated by existing behavior: generated initialization
copies ranges into `s_ram` and calls `io_load_rom`, while upper `peek` reads
the language-card I/O state, not necessarily that flat copy. Both reads and
writes of its soft switches alter mapping; `io_write_upper_visible` can
even change visible ROM bytes. `get_ram` refreshes a view and is not itself
an immutability guarantee. See
[`system-inc.h`](../../include/apple2tc/system-inc.h),
[`a2host.c`](../../lib/a2host/a2host.c),
[`a2io.c`](../../lib/a2io/a2io.c), and
[`language_card.c`](../../lib/a2io/language_card.c).

If approved, perform these bounded subtasks in order:

- **[TASK 4.2a]** Define and test how coherent initial bytes, first-execution
  observations and generation evidence identify an opcode change, including
  overlaps and continuations. Same-value snapshots are not change evidence;
  missing evidence is not an immutable proof. If recorded semantic
  alternatives cannot safely be handled under these rules, stop for a
  decision rather than silently discarding an alternative.
- **[TASK 4.2b]** Emit a guard-free one-body RAM entry with no evidenced
  opcode change. Check its source shape and interpreter parity for a recorded
  execution. A synthetic unrecorded mutation need not be rejected; document
  the coverage limitation rather than presenting it as proof of correctness.
- **[DECISION 4.2C — resolved]** Record initial disk presence as a global
  run-data flag. For older recordings require an explicit presence choice
  or a new recording. A single flag does not model changes in presence while
  collecting; do not claim otherwise.
- **[TASK 4.2c]** Capture and consume recording-wide disk-presence evidence
  using the approved compatibility policy, including an explicit presence
  choice for older recordings. Initialize and decode the Disk II ROM only
  when present; test mounted and unmounted recordings, including a data-only
  ROM read, and legacy/malformed/conflicting evidence. Presence of a ROM
  does not supply disk media or reproduce disk contents; retain the normal
  runtime media requirements. Preserve emulator and Disk II soft-switch
  behavior.
- **[TASK 4.2d — superseded]** Do not add a host-wide fixed-ROM lifecycle
  contract. Use recording coverage rather than an immutability proof, and
  address observed mapping-related divergences iteratively.
- **[TASK 4.2e]** Permit supported `--rom` inputs in the experimental path
  and carry the selected ROM image through representative-state construction
  and generated initialization. Reject unsupported ranges and conflicting
  recordings; keep reference option behavior unchanged.
- **[TASK 4.2f — revised]** Check applicable recorded ROM instruction bytes
  against the supplied image; reject recorded conflicts. Do not introduce an
  immutable-byte classification or a host-wide lifecycle contract.
- **[TASK 4.2g]** Emit guard-free entries for the covered ROMs under the new
  mode. Assert their generated source shapes and compare registers, memory,
  cycles, probes, and repeated execution with `a2run`, including both mounted
  and unmounted disk cases; retain applicable tests of mapping and mutations
  according to the reviewed contract.
- **[REVIEW 4.2]** Show the generated entry, enforcement behavior and test
  results before proceeding to Task 4.3. If the host integration requires a
  materially different lifecycle or additional restrictions, stop for review.

**Task 4.2a investigation:** The Phase 2 semantic inventory
only contains the reference emitter's representative states. Reference
representative selection deliberately ignores opcode sites handled locally,
so different recorded opcodes can be absent from the semantic candidates even
though they appear in `referenceInstructions` site variants. The existing
site-composition test demonstrates two such alternatives at both `$0400` and
`$0405`. Classifying an entry as unchanged from semantic candidates alone
would therefore lose known evidence. Additionally, newer
`GenerationInstructionEvidence` can record a changed opcode executed between
saved segments, but currently only same-opcode operand evidence is consumed
by the inventory; its opcode sample is not a complete body or write trace.
The historical 96-generation Bolo recording inspected here has no such
diagnostic field, and its initial generation has no code segments.

**Decision received:** Collect changes from all relevant materialized states
and recorded evidence, and explicitly reject an affected entry when a
recorded alternative lacks a complete emit-ready body. Do not equate a single
representative body with absence of recorded change, and do not infer missing
opcode alternatives from incomplete samples. Independent composition remains
subject to Decision 4.D.

**Progress 4.2a:** The semantic inventory now reports `changedOpcodes` from
known initial input bytes, first-execution opcodes, all materialized states,
saved segments and recorded opcode-change samples. Equal values are not
classified as a change. Opcode starts from overlapping streams are included.
The diagnostic's samples and candidate inventory are not complete execution
traces or complete emit-ready bodies; the report does not yet implement
dispatch or rejection. Focused generation-switch tests cover initial-image
differences, same-value segments, local sites omitted from representative
body choices, diagnostic-only samples, overlapping starts and continuations.
The `apple2tc` build and `bash tests/generation-switch-test.sh build` pass.

**Ordering question after the disk-presence decision:** Task 4.2b currently
precedes 4.2c, but enabling the experimental CLI for 4.2b without a disk
choice would contradict the approved policy for existing recordings, which
lack the new flag. Implementing disk-presence capture and compatibility first
would allow 4.2b to use that policy from its first executable output. The
alternative is to keep 4.2b internal/test-only until 4.2c supplies the CLI
contract.

**Ordering decision:** Implement disk-presence capture and compatibility
before Task 4.2b.

**Progress 4.2c:** `a2run`/`a2emu` collection records `Disk2Mounted` once at
collection start, and the run-data reader accepts an optional boolean and
rejects malformed values. The reserved experimental CLI accepts
`--disk2-rom=present|absent` for legacy recordings, requires that choice
when the field is missing, and rejects a conflicting choice. The experimental
emitter remains unavailable. Mounted and unmounted collection, legacy,
malformed and conflicting input, and existing generation regressions pass.
The host can expose the recorded ROM without media and rejects mounted media
when the recording says no disk; focused host checks pass. Disassembler
selection and generated initialization are not connected yet. The `a2io-test`
ROM checks pass, but its existing game-port silence check fails on unrelated
`$C060/$C070` diagnostics.

**Progress 4.2b and 4.2c:** Experimental output now emits a contiguous,
guard-free body for entries with one available body and no recorded opcode
change. Entries affected by recorded changes currently fail explicitly
before execution; Tasks 4.3 and 4.4 will implement their dispatch. The
no-transition fixture's source shape and modified RAM match, and its
registers, normalized cycles, debug events and probes match `a2run` for
both single-cycle and 1,000-cycle call budgets. This is a recording-coverage
assumption, not proof against an unrecorded mutation.

The disassembler and generated initialization now honor the recorded Disk II
presence choice. Generated-program tests read the ROM as data without
executing it: present without media returns the ROM byte, while absent returns
the unmounted I/O value. The tests also check that the ROM image is emitted
only when present. These cases originally used synthetic recording metadata;
subsequent mounted and unmounted
`a2run` recordings now exercise the data reads, register and RAM results,
normalized cycles and repeated execution; the disk test's stop probe also
matches. The complete generation regression script and `git diff --check`
pass.

**Pause before 4.2d:** The proposed fixed-ROM lifecycle enforcement and
immutable-byte proof were written before the recording-coverage assumption
was adopted. They add host-wide restrictions even though untracked RAM entries
already rely on recording coverage rather than immutability. Confirm whether
to implement those restrictions or simplify the remaining ROM tasks under the
same recording-based contract. `--rom` and language-card support remain
unimplemented in the experimental mode, and no fixed-ROM lifecycle guarantee
is currently claimed.

**Decision 4.2d:** Use the simpler recording-based contract. Preserve ROM
initialization and runtime reads, implement practical `--rom` support, and
handle observed unsupported behavior explicitly. Defer host-wide lifecycle
enforcement and the immutability proof. This does not claim that arbitrary
mapping changes are safe.

**Progress 4.2e–4.2g:** The experimental path accepts ROM inputs up to
`$3000` bytes and carries the selected image through representative-state
construction and initialization. Executed first-instruction bytes conflicting
with that image and oversized images are rejected. A shorter ROM's unfilled
upper region reads as `$FF`, as in the interpreter. A recorded upper-ROM
program executes a guard-free entry and matches `a2run` on modified RAM,
registers, normalized cycles, probes and debug events for single-cycle and
1,000-cycle call budgets. The Disk II comparisons cover ROM data reads, not
execution of the Disk II firmware; mounted collection uses a disk image,
whereas generated playback needs no media for the recorded-present ROM read.
Neither test establishes arbitrary language-card mapping or media changes.
The existing reference-mode `--rom` restriction is unchanged.

**Review 4.2:** Stop before Task 4.3. Guard-free entries are emitted as
contiguous translated instructions. Known changed entries are still explicit
unsupported stubs; local validation and dispatch have not yet been enabled.
Unrecorded opcode changes can execute stale code. The simpler ROM decision
does not enforce fixed mapping or host lifecycle. The generation regression
and local-validity tests pass. The unrelated pre-existing `a2io-test`
game-port diagnostic failure remains outside this task.

**Progress 4.3:** A tracked entry with exactly one complete available
signature now emits that body directly, with a cached validity check before
its cycle charge and instructions. Changed low-RAM writes invalidate every
dependent unit; same-value and unrelated writes do not. Unknown opcode or
static-operand values fail at that entry, while unaffected entries can run
and restoration makes the original body valid again. Unavailable alternative
opcodes are not silently selected. Multiple signatures, incomplete evidence,
upper-memory dependencies and possible writes into a later static part of the
same block remain explicit unsupported stubs, pending later tasks. Dynamic
store targets are conservatively included in this same-block restriction.

The generated write hook currently checks every low-RAM write when any
tracked unit exists; identifying store sites that cannot affect a unit remains
a later optimization. Output with no tracked units retains the guard-free
path. Focused tests cover public and generated writes, unchanged and unrelated
writes, cached repeated execution, invalid opcode and operand values,
restoration, reset/reinitialization, same-block restrictions and an `a2run`
RAM comparison. The reference shadow path shares the signature construction
logic but retains its existing behavior.

**Progress 4.4:** An eligible tracked entry with two complete recorded
signatures and distinct bodies resolves and caches its local body ID, then
dispatches to contiguous translated instructions for that body. A cached
unknown, no-match or ambiguous result fails before the body executes.
The experimental inventory considers all materialized states for tracked
entries, including states collapsed by the reference representative
selection. Known static operand bytes remain part of the complete signature;
established dynamic operands remain runtime data.

This first step accepts two bodies only when their instruction PC/size layout,
entry edges and context agree, their dependencies are supported low RAM, and
neither can write a later static part of its own block. Changed-length and
terminal-layout alternatives, incomplete evidence and other unsupported
cases remain stubs. At this stage, before Decision 4.D, at most one eligible
multi-body entry was enabled in a generated program. Two correlated opcode
changes within that entry were supported only as complete recorded signatures,
not as independently composed combinations; a partial combination failed.

The generation-switch fixture compares both alternatives with `a2run`,
including RAM, registers, normalized cycles, probes, debug events and small
and large call budgets. Focused tests also exercise caching, invalidation,
restoration, rejection of unknown and no-match signatures, injected cached
unknown and ambiguous results, a coupled two-opcode pair with different
cycle costs, partial-pair rejection and the multiple-entry restriction.
Actual ambiguous matching is separately covered by the local-validity tests.
The `apple2tc`, local-validity test and benchmark targets build; both local
validity tests, the benchmark and `tests/generation-switch-test.sh build`
pass. A Bolo generation run completes, but Bolo runtime parity has not been
established.

**Decision 4.D — approved:** Allow multiple entries to choose independently
from their own complete recorded signatures, even if the resulting pairing
was not recorded. Each entry must still meet the existing layout, control-flow,
dependency and same-block-write restrictions; unsupported entries remain
stubs. Shared static bytes are tracked by each affected entry, and the current
bytes must match that entry's complete signature before it executes. This
does not detect an incomplete update spanning multiple entries if each entry
individually matches a recorded signature. Keep changes within one entry as
complete recorded patterns: do not infer mixed instruction combinations from
individually observed opcodes. Any future within-block composition requires
separate review.

**Progress 4.5:** Removed the temporary one-multi-body-entry limit; each
eligible entry now uses its own cached resolver. A synthetic fixture records
two entries changing in sequence and executes the previously unrecorded
combination of the first entry's initial body and the second entry's
alternative body. Its registers and normalized cycles match `a2run`.
Additional checks cover cached repeated entry, restoring both bodies,
executing one unaffected entry while the other has invalid bytes, and
rejecting a partial two-opcode pattern or unknown opcode before that
entry's instructions or cycle charge. Existing reference independent-site
tests remain unchanged; their different terminal layouts are not eligible
for this step and remain a Phase 5 concern. The focused generation-switch
suite passes.

**Progress 4.6 / Gate 4:** The focused source-shape checks now verify
multi-instruction guard-free and tracked single-body cases each have one
cycle charge and contiguous translated instructions, with no body-choice
switch, whole-generation lookup or instruction-byte reads in those fixtures.
The two-body fixture has one cycle charge per alternative and executes its
complete selected body. The generation-state canonicalization, semantic-body,
local-validity, local-validity-index, generation-tracking and generation
switch tests pass; the reference generation-aware path remains in place.
The switch fixture compares RAM, registers, normalized cycles, probes and
debug events with `a2run` for one-cycle and 1,000-cycle budgets; the
independent-entry fixture also compares its unrecorded combination with
`a2run` as described above.

For review, the user's Bolo output generated with
`--simple-c --generation-local-validity --run-data=bolo-1-first-96-iter6.json
--disk2-rom=absent` is byte-identical to current output. It includes a
guard-free multi-instruction case at `$10DD`, a tracked single-body case at
`$9E7E`, and two-body dispatch at `$9DE7`. The latter reads dynamic operands
at runtime; those are not per-instruction opcode checks. Bolo runtime parity
has not been established. `$0D75` remains an unsupported `RTS`/`STA`
terminal/length alternative until Phase 5; same-block write hazards, upper
memory dependencies and incomplete or more-than-two-signature cases also
remain restricted. The recording-coverage assumption and the limitation
for partial updates spanning separately valid entries remain in force.

**Gate 4:** Stop for human review of these cases and the interpreter
comparisons before Phase 5.

### Phase 5: continuation, overlays and timing

- **[DECISION 5.D]** Specify continuation identity and cycle/probe accounting
  for same-block writes and changed-length/terminal alternatives.
- **[TASK 5.1]** Split at recorded changed-opcode PCs in the experimental
  direct-store same-block fixture; select the remaining recorded body at
  the split and do not add checks after unrelated stores. Preserve cycle,
  probe, debug and yield behavior. Break this into the bounded subtasks below.
- **[TASK 5.2]** Cover indirect/indexed stores reaching a recorded split and
  non-hitting stores. Compare state and normalized cycles/probes with `a2run`;
  do not infer new checks solely from a possible store destination.
- **[TASK 5.3]** Add changed-size/terminal continuation behavior using the
  existing site-control-flow fixture; test both branches and cycle accounting.
- **[TASK 5.4]** Add a small overlay fixture with complete install and restore;
  compare interpreter state and events.
- **[TASK 5.5]** Extend that fixture with alternate write order, execution
  during an incomplete install and unaffected code execution. Assert valid
  alternatives or explicit failure, never an assumed commit write.
- **[TASK 5.6]** Add page-cross/non-cross indexed access and taken/not-taken
  branch timing checks against the project's interpreter. Run repeated small
  and large cycle budgets; stop at Gate 5.

**Decision 5.D — direction approved:** Under the recording-coverage
assumption, do not add special post-store opcode checks for changes absent
from the recording. Instead, make recorded changed-opcode PCs into selectable
boundaries even when they were previously in the middle of a block. A
continuation validates the instructions still to run, not an already
executed prefix. Preserve original externally reachable entries and keep
internal continuation identity separate where needed. Unsupported or
incomplete alternatives fail before their instructions execute. Different
terminal/length alternatives select their own behavior: for Bolo `$0D75`,
`RTS` returns while `STA $3680,X` continues at `$0D78`.

The existing `generation-same-block` recording demonstrates why this still
requires implementation: it records a store at `$0302` changing the opcode
at `$0305`, but both disassembled states currently keep `$0305` inside the
block starting at `$0300`; experimental output rejects that block. Recording
a generation does not currently split it automatically. Do not treat
unrecorded writes as evidence that a split is required. Existing safeguards
for static operands and other unsupported cases are not implicitly relaxed.

An internal split must not by itself create a new externally observable
probe/debug event or an unintended yield. Preserve cycle charging at
equivalent observable boundaries and the actual cost of the selected
instructions, including terminal and changed-length alternatives. Compare
against the interpreter's simplified timing. If a valid execution cannot
meet that contract with the selected representation, stop for a decision
rather than silently changing the contract.

**Task 5.1 bounded sequence:**

1. Identify recorded changed-opcode instruction boundaries in each
   materialized state, including existing external entries and overlaps;
   distinguish an instruction boundary from an operand byte.
2. Construct and test local signatures for the remaining instruction
   sequence at each supported internal split. Exclude the executed prefix,
   retain full static dependencies, and reject incomplete or incompatible
   alternatives.
3. Emit the direct-store fixture's prefix and selected continuation without
   per-store opcode checks. Preserve separate external entry behavior, cycles,
   probes, debug events and yields; leave unsafe cases unsupported.
4. Compare the direct-store fixture with `a2run` under one-cycle and larger
   budgets, and verify an unrelated store adds no extra selection boundary.
   Run the focused suite before proceeding to Task 5.2.

**Task 5.1 investigation (initial state):** The shared inventory already
recorded changed opcode addresses and the reference path could describe
`$0305` as a continuation with its own suffix instructions and cycle count.
The experimental emitter did not yet request continuation entries and
rejected the containing block. Reuse instruction-start information rather
than treating every changed byte as an opcode or splitting an overlapping
stream at an operand. An ordinary block split would add a `CYCLES` probe/debug
event and scheduler boundary. This investigation predates the implementation
below; the direct-store fixture is now supported. The recording-coverage
assumption remains: do not infer splits from unrecorded writes.

**Task 5.1 progress — continuation identity:** Local validity units now retain
their originating block PC, entry kind and language-card context as well as
the entry PC. These values already determined grouping, but were previously
discarded after grouping, leaving callers unable to distinguish an internal
continuation from an external entry at the same address. A focused test builds
both identities, verifies two recorded suffix alternatives, excludes an
already-executed prefix from their signatures and rejects a changed static
operand. This was preparatory; internal continuation execution was added in
the later Phase 5 progress below. The local-validity index test and
generation-switch suite passed at this stage; the user's bounded Bolo C output
was byte-identical before the continuation emitter was enabled.

**Task 5.1 progress — experimental continuation inventory:** The opt-in
`--semantic-inventory=<path>` also accepts `--generation-local-validity`.
In this mode it writes a separate `local-continuations` JSON report, not the
reference-mode report. It considers every materialized state, finds recorded
changed-opcode PCs that are actual instruction starts inside a block, and
builds local signatures for the remaining instructions. An internal
continuation and an overlapping external entry remain distinct. The report
includes the parent and continuation PCs, instructions, cycle cost, signature
constraints, evidence completeness, RAM mapping, layout compatibility and
whether distinct bodies can be distinguished by their known constraints.
An observed opcode without a materialized body makes `complete` false; this
is conservative across overlapping contexts and does not claim the missing
opcode was executed from that particular parent. All IDs are report-local.

The inventory and eligibility checks are deliberately separate. The report
records a per-unit `emitted` field: completeness, distinguishability and
layout alone are not sufficient to make a unit executable. On the bounded
Bolo recording the earlier diagnostic-only version contained 142 continuation
units, none complete under its conservative cross-context rule. That result
was not evidence that no continuation could be emitted; the focused direct
fixture had complete evidence and is now executable.

**Progress 5.1 and 5.2 — same-block selection (complete):** The experimental
emitter supports one recorded internal split per parent when it has exactly
two complete, distinguishable low-RAM suffix signatures and a stable,
fall-through prefix. The continuation resolver validates the entire remaining
static signature, including operands. Writes from the already-executed prefix
to suffix bytes are allowed because the selection occurs after those writes;
writes that can corrupt a later prefix instruction or a later suffix
instruction remain unsupported. Direct, indirect and indexed stores are
covered, including a non-hitting indexed store which does not trigger a
resolver call. The entry is charged and probed once; the internal split adds
no probe/debug event or yield. A failed resolution rolls back the precharged
suffix cycles and reports the continuation PC before executing suffix code.

The direct, indirect and indexed fixtures compare registers, affected RAM,
normalized cycles, probes and debug events with `a2run` under one- and
1,000-cycle budgets. Other checks cover an unrelated store, same-value and
restoring writes, altered static operands, and overlapping external entries.
An external entry remains distinct from an internal continuation at the same
PC: its materialized body can run, while an unmaterialized alternative fails
closed. Multiple splits in one parent and incomplete evidence remain
unsupported.

**Progress 5.3 — changed layout and unequal suffix costs (complete):** The
site-control-flow fixture selects a terminal RTS or a longer STA body at the
same external entry. Both paths preserve their own return/fall-through
behavior and costs. The internal terminal-suffix fixture also exercises a
changed-length RTS versus STA after an in-block store. The original entry
charges its base-block cycles once. After resolving the suffix, generated
code silently adjusts `s_cycles` and `s_remaining_cycles` by the selected
cost difference, analogous to the existing taken-branch cycle adjustment.
The resolver-failure path first removes the baseline suffix charge, then
reports the continuation PC. These adjustments add no probe/debug event and
do not create a scheduler yield. The user approved this accounting approach.
Both external and internal RTS/STA paths are compared with `a2run` for
registers, affected memory, normalized cycles, probes and debug events with
one- and 1,000-cycle budgets. An incomplete recorded terminal alternative is
explicitly rejected. The bounded Bolo output now emits RTS/STA at `$0D75`,
with the STA path continuing at `$0D78`; this is source-shape evidence, not
Bolo runtime validation.

**Progress 5.4 and 5.5 — overlays (complete):** A compact fixture installs,
changes and restores code at two opcode sites. It exercises recorded
alternatives, an alternate write order, execution of unaffected code while
one overlay is being changed, and attempts to execute two incomplete
intermediate combinations. Supported states execute their complete recorded
body; incomplete states fail before the affected body changes registers or
RAM. Interpreter comparisons cover registers, code/data RAM, normalized
cycles, probes and debug events for one- and 1,000-cycle budgets.

**Progress 5.6 — timing and Gate 5 (complete):** The timing fixture covers
indexed reads both across and not across a page boundary, and taken and
not-taken conditional branches. Both call-budget sizes are compared to the
project interpreter, including register/RAM snapshots, normalized cycles,
probes and debug events. The focused generation-switch suite, local validity
unit/index tests and semantic-body test pass; `git diff --check` is clean.
The implementation remains conservative: it requires complete, distinguishable
recorded signatures, supports at most one split per parent and does not infer
unrecorded opcode alternatives or arbitrary intermediate overlays. Changed
layouts are supported only for the explicit RTS/STA terminal forms described
above. Bolo runtime parity has not been established.

### Phase 6: apple2tc state and disassembly costs

- **[TASK 6.1]** Measure reference materialization, representative count,
  disassembly count, wall time and peak RSS on a bounded fixture and sample.
  If individual timings are unavailable, label them unavailable.
- **[DECISION 6.D1]** Choose a bounded-memory state representation and exact
  collision-checked equality; specify range/mapping and provenance semantics.
- **[TASK 6.2]** Implement the approved state container in isolation. Extend
  the existing canonicalization test for duplicates, restores, partial
  overlays and forced collisions; compare with the current materializer.
- **[TASK 6.3]** Integrate the container into representative discovery.
  Verify identical representatives and run the focused suite.
- **[DECISION 6.D2]** Define conservative invalidation for changed opcode
  sizes, incoming/outgoing CFG edges, overlaps and mapping changes. Identify
  when reuse must stop and full rediscovery is required.
- **[TASK 6.4]** Add a disassembly-reuse test with one unchanged body and one
  changed body. Implement reuse only for the approved safe case.
- **[TASK 6.5]** Add changed-length and target/overlap invalidation tests;
  implement conservative recomputation. Compare the inventory with the
  reference path, then measure time and RSS. Stop at Gate 6.

**Progress 6.1 — baseline measurements:** Measured the generation-aware
Simple C command end to end with `/usr/bin/time` on the current `build`
configuration (`CMAKE_BUILD_TYPE` is empty). Individual state-materialization
and disassembly wall times are unavailable; `Disas::run(bool)` breakpoint
counts give the number of disassembly runs without adding code instrumentation.

| Input | Recorded states | Distinct materialized representatives / `Disas::run` calls | Semantic inventory candidates | Elapsed | Peak RSS |
|---|---:|---:|---:|---:|---:|
| `tests/generation-same-block.s` and its 2-generation recording | 2 | 2 | 2 | 0.35 s | 7,268 KiB |
| `decoded/bolo/bolo-patched.b33` with `bolo-1-first-96-iter6.json` | 96 | 20 | 18 | 10.97 s | 122,468 KiB |

The Bolo recording has 5,120 first-instruction observations, 352 saved
segments and 81,196 saved bytes. The semantic-candidate count is a later,
separate body/CFG deduplication stage; it is not the number of `Disas` runs.
The inventory report is optional and materially changes the measurement: a
separate run with `--semantic-inventory` took 50.23 s and peaked at
1,789,672 KiB. Do not attribute that optional report's cost to state
materialization.

`sizeof(generation_state::Snapshot)` is 131,120 bytes on this build. It
contains a full 64-KiB memory image, a per-address 64-KiB mapping-kind array
and the observed-code map. The 20 Bolo representatives therefore require
about 2.50 MiB of fixed snapshot storage (plus map allocations) while
representatives are being found; that canonicalizer is destroyed before the
20 disassemblies are constructed. The measured normal-path peak is about
119.6 MiB, so replacing dense snapshots alone has limited expected impact on
this sample. The current snapshot hash is only a bucket selector: equality
checks all memory bytes, all mapping kinds and the complete observed-code
map, so collisions cannot merge distinct snapshots.

**Decision 6.D1 — requested before Task 6.2:** The current state identity
does not include `generationByteProvenance_`; it compares materialized bytes,
mapping kinds and observed-code triples. Provenance still labels byte evidence
when each `Disas` is built. Choose whether to keep that provenance separate
from executable-state identity and retain/merge its evidence per original
generation, or include it in state identity and allow byte-identical mapped
states with different evidence histories to remain separate. Also choose
whether to retain the current dense snapshot representation or replace it
with shared-base/sparse overlays. Recommendations and tradeoffs are presented
for review before proceeding to Task 6.2.

**Decision 6.D1 — resolved:** Keep dense snapshots and the existing exact
identity key (all memory bytes, per-address mapping kinds, and observed-code
triples; hash collisions are checked by full equality). Keep write/evidence
provenance outside executable-state identity, but preserve the association
from each original generation to its canonical materialized state.

**Progress 6.2 — isolated canonicalization and restore coverage:** The chosen
dense `Snapshot` and `Canonicalizer` were already implemented in
`GenerationState.h`. Added a representative map that records the first
generation retained for each unique snapshot and maps every original
generation back to it. Unit coverage now includes cumulative partial overlays,
restoration to an earlier byte-identical state, no-op duplicates, mapping and
observed-code differences, and forced hash collisions with exact equality.

**Progress 6.3 — representative-discovery integration:** Representative
discovery now returns that generation-to-representative mapping. The CLI
attaches each original generation ID to its representative `Disas` as
sidecar metadata; the semantic inventory reports it under `materializedStates`
separately from later semantic candidate deduplication. An end-to-end recording
with install, restore and duplicate states confirms the mapping
`0 -> 0`, `1 -> 1`, `2 -> 0`, `3 -> 0`. Generated C behavior is unchanged.
The generation-state canonicalization and semantic-body tests and the focused
generation-switch suite pass.

**Decision 6.D2 — resolved:** Keep every generation's CFG state-local and
rediscover it from scratch. Reuse only immutable decoded instruction bodies
whose exact signature matches: start/end, bytes, mapping kinds, decode
availability, recorded-only status, observed-code entries, ordered outgoing
successors and invalid/misaligned status. A changed byte, size, mapping,
successor or boundary therefore misses. Do not cache blocks that overlap any
other block. An incoming edge to the block start does not affect its body;
an entry into its interior changes the block boundary or creates an overlap,
which prevents reuse. If a change cannot be localized, full `Disas::run`
rediscovery remains the fallback.

**Progress 6.4 — exact block-body reuse:** Added a shared immutable decoded
body cache for generation-aware disassembly. It is consulted only after each
representative has independently rebuilt and validated its CFG; a cache miss
decodes the current block and stores it, while an exact hit shares only the
decoded instruction vector. Successor links and all other CFG data remain
owned by the current `Disas`. A focused unit test verifies a hit for an
unchanged signature and misses for changed bytes, block length, successor,
mapping and overlap status.

**Progress 6.5 — invalidation, reference and measurements:** Changed-length,
target, mapping and misaligned/overlap signatures are covered by invalidation
tests; the implementation still performs complete CFG rediscovery for every
representative. The focused generation-switch suite and semantic-body test
pass. For the 96-generation Bolo sample, the cached report's complete
`candidates` section is byte-for-byte identical to the previously saved
reference section (10,077,157 lines); `bodyCount` remains 3,762,
`referenceBodyCount` 3,768 and `templateCount` 3,762. The report now also
contains the newer `changedOpcodes` and `materializedStates` root fields.

| Input and mode | Earlier measurement | Current cached measurement |
|---|---:|---:|
| Bolo, normal generation-aware Simple C | 10.97 s / 122,468 KiB | 8.21 s / 125,504 KiB |
| Bolo, optional semantic inventory | 50.23 s / 1,789,672 KiB | 35.11 s / 1,792,836 KiB |

These are sequential end-to-end measurements, not a controlled cache-on/cache-
off A/B, so they do not establish that the cache caused the time difference.
Peak RSS is essentially unchanged for the optional inventory and slightly
higher for the normal run.

**Gate 6 — resolved:** The user chose to keep the conservative exact-body
cache and proceed to Phase 7. Do not expand reuse beyond the approved
state-local CFG and exact-signature contract without another review.

### Phase 7: collector evidence and redundant saves

- **[TASK 7.1]** Add a fixture for write, execute, repeated same-value write,
  changed opcode and restoration. Record existing save count and normalized
  executed evidence, including initial/final records separately.
- **[TASK 7.2]** Add an operand-change and another-code-segment scenario that
  can reveal evidence lost by delaying a save. Verify the current recording
  and interpreter result before optimizing.
- **[DECISION 7.D1]** Decide how actual write values and mapping are observed
  without side effects, and prove how all execution/operand evidence survives
  suppression. If evidence or format is insufficient, specify the minimum
  compatible extension; otherwise keep the old format.
- **[TASK 7.3]** Add any approved execution-time evidence capture and loader
  tests before enabling suppression. Test old recordings and malformed new
  records if the format changes.
- **[TASK 7.4]** Suppress a confirmed same-value normal store only in the
  approved supported case; retain conservative saving when uncertain. Verify
  fewer saves and preserved normalized executed evidence on tasks 7.1-7.2.
- **[TASK 7.5]** Add computed-store, supported RMW, overlap, restore and
  final-save tests; expand suppression only where the approved proof applies.
  Compare `a2run` and headless `a2emu` collection output.
- **[TASK 7.6]** Compare recording size, saves, wall time and RSS against the
  reference fixture and a bounded representative capture. Stop at Gate 7.

**Progress 7.1 — repeated same-value baseline:** Added a real-emulator fixture
that writes an opcode, executes it, repeats same-value writes with execution
between them, writes a different opcode, executes it and restores the original.
The existing collector produces an initial record, four write-triggered saves
and a separate final record. The saved target snapshots are
`EA, EA, EA, 38, EA` (five recorded bytes); normalized evidence retains both
distinct executed opcodes. The fixture verifies the changed opcode's
execution-time sample before restoration.

**Progress 7.2 — operand changes across two segments:** Added a second
real-emulator fixture with executed `LDA immediate` bodies at `$0400` and
`$0500`. Each site sees two operand values between save boundaries, and a
same-value write at `$0400` causes the collector to save both code segments.
The initial record is empty, the two write-triggered saves each contain both
sites, and the final record is separate. The interpreter stops with `A=$88`;
the final operands are `$77` and `$88`. The saved snapshots preserve operands
`$11/$44`, then `$33/$66`, then `$77/$88` (12 saved code bytes total);
`GenerationInstructionEvidence` retains the first changed samples `$22/$55`
and execution counts.

This exposes the loss risk for suppression: without the second save boundary,
the current evidence model would group the later operand executions together
and retain only their first sample per site and generation. If more values were
executed before the eventual save, intermediate versions such as `$33/$66`
would no longer be present in either that first sample or the final snapshot.
At this point no collector optimization had been enabled; see Progress 7.4.

**Decision 7.D1 — resolved:** Observe completed explicit STA/STX/STY writes
only when they reach ordinary writable RAM. The event reports the executing
PC, actual address, and old/new byte values, including same-value writes.
Exclude I/O, ROM/language-card, read-modify-write, stack and other implicit
writes. Add a versioned `ExecutedInstructionVariants` extension because the
existing evidence's one sample plus count cannot retain every intermediate
operand or opcode version when saves are delayed.

**Progress 7.3 — execution variants and loader compatibility:** Added the
ordinary-RAM explicit-store observer and verified same-value old/new reporting
while RMW and I/O writes remain excluded. The collector now records each
distinct executed instruction byte sequence that differs from its first
observation, grouped by generation and PC, with mapping, execution count,
first registers/cycle/instruction-index sample, and associated branch targets.
The version-1 loader validates generation alignment, main-RAM bounds, decoded
instruction length, uniqueness, sample registers, and edge targets. Recordings
without the extension remain accepted; unsupported versions and malformed
records are rejected. Tests preserve intermediate operands `$22/$33/$55/$66`
and `$77/$88`, and verify that valid new evidence does not alter generated
output. Save suppression remained disabled at this point; see Progress 7.4.

**Progress 7.4 — same-value ordinary stores:** The collector now defers save
decisions for observable explicit stores in ordinary low RAM until the CPU
write callback reports actual old/new values. Same-value writes do not save.
For a changed write to an executed instruction start, the callback saves the
pre-write code snapshot by substituting the reported old byte into the saved
segment; it uses the still-pre-instruction registers, without mutating live
emulator memory. Changed and unsupported writes retain conservative behavior.
RMW, I/O, ROM/language-card and implicit writes remain outside the suppression
scope.

The repeated-opcode fixture now produces four records instead of six: the
initial state, two changed-write saves and the final record. Saved target bytes
fall from five to three (`EA, 38, EA`), while execution evidence still records
the changed opcode. The two-site operand fixture now produces only the initial
and final records and saves four code bytes instead of twelve. Its interpreter
result remains `A=$88`, and the versioned evidence retains every intermediate
operand variant (`$22/$33/$77` and `$55/$66/$88`) in the unsplit execution
generation. The collector test and generation-switch CLI suite pass. This
remains limited to the approved simple-store case; computed-store, RMW,
overlap, restore edge cases and emulator-front-end output comparison remain
for Task 7.5.

**Progress 7.5 — edge cases and frontend parity:** Added computed indexed and
indirect store coverage, conservative RMW behavior, overlapping instruction
starts, changed-write restoration, and final-save checks. RMW remains on the
existing save path; no RMW suppression was added. The collector test and
`bash tests/generation-switch-test.sh build` pass. The latter confirms
byte-identical `a2run` and headless `a2emu` recordings, RAM snapshots and
register sidecars. Its duplicate-generation fixture now appends empty entries
to both optional per-generation evidence extensions, keeping their indexes
aligned with the synthetic recording.

**Progress 7.6 — collector measurements:** On the reference
`generation-switch.s` fixture, one collection run took 0.03 s and peaked at
6,308 KiB RSS. Its JSON was 308,172 bytes with four generations, three saved
segments and seven saved code bytes. On a bounded Bolo capture
(`bolo-patched.b33`, 800 frames, snapshot at `$9233`), three runs each produced
the same 10,457,241-byte recording: 2,380 generations, 3,764 first-instruction
observations, 3,784 saved segments and 7,742 saved code bytes. Median wall time
was 11.31 s (11.30–11.33 s) and median peak RSS was 106,592 KiB
(106,480–106,776 KiB).

The comparable pre-optimization fixture evidence is the Task 7.1/7.2 save
count and code-byte baseline: the repeated-opcode case changes from six
generations and five target bytes to four generations and three target bytes;
the two-site operand case changes from four generations and twelve code bytes
to two generations and four code bytes. Pre-optimization recording sizes,
wall times and RSS were not captured for those exact runs, and the historical
Bolo recording is not the same capture. Therefore the new wall-time/RSS and
large-capture size figures are current measurements, not controlled before/
after claims.

### Phase 7a: multiple run-data files

- **[TASK 7a.1]** Inventory CLI and run-data fields/consumers; report which
  fields are startup state, per-run history or mergeable evidence. Record
  current repeated-option and single-file behavior.
- **[DECISION 7a.D1]** Specify file syntax, compatibility and startup policy,
  including unverified source images, start registers, memory mapping and
  per-file generation-state addressing. Define explicit incompatibility
  diagnostics and backward compatibility before changing the CLI.
- **[TASK 7a.2]** Test single-file compatibility and independently load two
  recordings; test malformed and incompatible inputs. Implement only the
  approved loading/validation behavior.
- **[TASK 7a.3]** Test and implement independent ordered reconstruction from
  each recording's initial context, including a partial overlay that would
  be wrong if inherited from another run. Preserve provenance.
- **[DECISION 7a.D2]** Specify the conservative merge of body, first
  observation, branch and operand evidence; decide deduplication and unknown
  handling without fabricating cross-run transitions.
- **[TASK 7a.4]** Test and implement evidence merge with conflicting first
  observations, duplicate bodies, branch union and order independence under
  the approved startup policy.
- **[TASK 7a.5]** Use an early-diverging input fixture to compare each run
  and merged generated behavior with the interpreter; test unknown rejection
  and verify no cross-run state leakage. Record time and memory, then stop at
  Gate 7a. Exercise IR-C separately once that backend supports the model.

**Progress 7a.1 — run-data inventory:** The collector emits these field groups:

| Fields | Meaning and current consumers | Multi-recording treatment candidate |
|---|---|---|
| `BaseStats.startRegs`, `generations[0].regs` | Startup registers; `getStartRegs()` prefers `BaseStats` and falls back to the first generation. `BaseStats` also includes a collection limit and run-wide decimal/stack flags. | Startup context must be checked; counters/flags remain attributable to their source run unless a merge rule is approved. |
| `Disk2Mounted`, `LanguageCardStart` | Optional machine and memory-mapping context. Language-card state can include the starting RAM and ROM images. | Require compatible mappings and settings; do not combine conflicting startup snapshots. |
| `generations[].regs`, `generations[].code` | Ordered per-run register checkpoints and code-segment overlays. `Disas` applies these cumulatively for a single recording. | Reconstruct independently from each file's own initial context; generation indices are file-local. |
| `FirstInstructions` | First-observed instruction bytes and operand-change flags, indexed by PC. Used for disassembly and semantic body analysis. | Preserve source provenance; conflicting first observations cannot be resolved by last-writer-wins. |
| `BranchTargets`, `Branches` | Runtime target set and origin-to-target observations, used to seed blocks and resolve dynamic edges. | Candidate for a provenance-preserving union, but do not infer transitions between recordings. |
| `GenerationInstructionEvidence` | Optional category samples/counts by generation and site; `SemanticBody` reads it for dynamic operands and opcode alternatives. | Keep per-file/generation provenance until an explicit merge rule is approved. |
| `ExecutedInstructionVariants` | Optional validated changed-instruction byte variants, samples and branch targets by generation/site. It is loaded but is not currently consumed by code generation. | Keep per-file; its generation indices and samples cannot be merged by simple array concatenation. |
| Input image identity | Not recorded. The input binary is supplied separately to `apple2tc`; sparse first-instruction observations do not prove that two recordings used the same original image. | Must be addressed explicitly for multi-file compatibility, especially for legacy recordings. |

`--run-data` currently accepts one path. Repeating the option silently
overwrites the prior path, so the last occurrence wins; no merge or diagnostic
occurs. A single path is loaded by the existing `RuntimeData::load` path and
continues to drive the current single-recording behavior. `--generation-state`
is a bare generation index for that one file. Existing focused CLI coverage
uses the one-file path and passed during Task 7.5; repeated-option behavior is
currently established by the parser assignment rather than a dedicated test.

**Decision 7a.D1 — proposal presented:** Use repeated `--run-data=PATH`
options, independently reconstruct each file, require equal startup registers
and machine mapping, and use `FILE_INDEX:GENERATION` for file-local state
selection. Source-image identity is absent, so the user also chose a policy
for accepting such legacy recordings.

**Decision 7a.D1 — resolved:** Use repeated `--run-data=PATH` options.
For multiple files, warn that their source-image identity is not recorded and
allow them under the caller's responsibility. Require matching startup
registers and machine-mapping metadata, and use
`--generation-state=FILE_INDEX:GENERATION`; retain the existing bare numeric
generation selector for a single file.

**Progress 7a.2–7a.3 — compatibility and independent reconstruction:** The
CLI now retains repeated paths instead of silently letting the last one win.
It validates each recording and rejects differing startup registers or
machine-mapping metadata with path-specific diagnostics. For a compatible
multi-file invocation it warns that source-image identity is unverified.
Until the merge contract is approved, multi-file use is limited to
`--asm --generation-state=FILE_INDEX:GENERATION`; generation-aware and other
multi-file code-generation modes fail clearly rather than treating separate
runs as one chronology.

The file-local selector constructs the selected `Disas` from the supplied
input image and only that file's ordered generations. Tests compare it with
the corresponding one-file output, including a partial recording that omits
an overlay present in another file. Single-file output remains unchanged.
Malformed variant metadata, incompatible startup registers/mappings, missing
file-local selection, and selector compatibility are covered by
`generation-switch-test.sh`. Combining observations from separate files is
intentionally not implemented before Decision 7a.D2.

**Decision 7a.D2 — proposal presented:** Keep each file's initial state and
ordered generations as a separate history; never infer a transition from the
last state of one file to the first state of another. De-duplicate bodies only
when their existing exact signatures match, while retaining source-file
provenance. Union observed branch edges as possible CFG edges, but retain their
source provenance and do not infer unobserved edges. Preserve conflicting
first-observed bytes as distinct alternatives rather than choosing a winner;
unknown or unmaterialized variants continue to fail closed. Infer dynamic
operands only from evidence within a recording, not merely because initial
operands differ between recordings. Require merged output to be independent of
input-file order.

This boundary is needed because `SimpleCGenerationPlan` currently treats its
state vector as one ordered sequence: candidate construction compares bodies
across states, while validity and transition planning use those state
signatures. Concatenating files directly would invent cross-run state
transitions. The proposal keeps static body reuse separate from the
per-recording chronology.

**Decision 7a.D2 — resolved:** The user approved isolated histories, exact
signature-only body deduplication with source provenance, branch-edge union
with source provenance and no inferred edges, distinct source-labeled first
observation alternatives, within-recording-only dynamic-operand evidence,
order-independent results, and fail-closed handling of unknown variants.

**Progress 7a.4 — provenance-preserving evidence merge:** Generation-aware
reconstruction remains per file and in sorted path order; no transition is
added between recordings. Exact duplicate materialized states share one
candidate, while the semantic inventory now lists every supporting
`sourceFile` for that candidate. Byte evidence and opcode observations retain
their source path. The report also exposes conflicting first-observed byte
alternatives and the union of recorded origin/target branch edges, each with
sorted source paths. These provenance fields are outside body/template
identity, so they do not prevent exact-signature body reuse. Operand-change
evidence continues to be loaded and applied per recording.

Focused synthetic coverage checks differing first observations at `$0900`,
an injected recorded branch edge and its source, exact duplicate-body reuse,
and byte-identical C and inventory output when the two input paths are
reversed. The duplicate case confirms that body and template counts match the
single-recording case while both source paths remain attached to candidates.
The branch fixture adds one edge to a copied recording specifically to test
union/provenance; it is not claimed as an independently observed runtime
branch.

**Progress 7a.5 — bounded behavior and resource check:** The early-diverging
`$0900` fixture's merged generated executable matches the interpreter's
recorded RAM result. An unknown `$0900` opcode is rejected before executing
the merged body. Reversed input order produces identical output, and separate
per-file histories are reconstructed without a synthetic cross-file
transition. A bounded Debug-build generation measurement on this tiny fixture
was:

| Inputs | Elapsed | Maximum RSS |
|---|---:|---:|
| One recording | 0.22 s | 8,148 KiB |
| Two recordings | 0.64 s | 8,972 KiB |

These are single measurements on a small synthetic fixture, not representative
performance claims. The isolated multi-recording checks passed with
`cd tests && sed -n '1,327p' generation-switch-test.sh | bash -s ../build`.
The first full-suite run exposed an incorrect `external-invalid` fixture in
the local-continuation driver: it changed `$0305` to `$A2`, which is a
recorded and supported opcode body, so the generated code correctly accepted
it. The fixture now uses unrecorded opcode `$02` to test rejection. After
that correction, `bash tests/generation-switch-test.sh build` passed,
including the existing interpreter, generation-aware, local-validity and
shadow checks.

**Gate 7a — review:** Tasks 7a.1–7a.5 are implemented and the focused
multi-recording evidence/behavior checks pass. Before advancing to Phase 8,
review whether the merged Simple C behavior, provenance report, unknown
rejection and bounded measurements satisfy the approved contract. The
full focused generation-switch suite passes. IR-C remains out of scope until
its backend supports this model.

### Phase 7b: run-data loading and variant consumption

This follow-up extends the Phase 6 generator-cost investigation. It can be
investigated independently of IR-C, after the current Gate 7a review; do not
reopen or rewrite completed Phase 6/7 results.

- **[TASK 7b.1]** Inventory and count JSON reads and `RuntimeData::load`
  calls per input file for ordinary, `--generation-state`,
  `--generation-aware`, local-validity and multi-file invocations. Include
  startup compatibility checks, representative discovery, each `Disas::run`
  and `SemanticInventoryBuilder`'s separate instruction-evidence read.
  Measure wall time and peak RSS on a small fixture and a bounded Bolo
  recording; report input size, generation/representative counts and
  load/parse counts. Separate full JSON parsing from typed variant validation
  and disassembly costs where measurable.
- **[TASK 7b.2]** Trace all consumers of `ExecutedInstructionVariants`,
  including its byte, mapping, execution, register and branch-target fields.
  Document what is validated or stored today, which data reaches code
  generation or diagnostics, and why any unconsumed evidence was collected.
  Compare with `GenerationInstructionEvidence`, first observations and saved
  segments; identify evidence that would otherwise be lost if variant
  payloads were discarded. Coordinate any branch-target use with Phase 7c.

  **Progress 7b.1–7b.2 (2026-12-04):** On the current build, traced
  `openat` calls to the recording as a proxy for complete JSON reads:

  | Invocation | Recording reads |
  | --- | ---: |
  | Ordinary Simple C or a single `--generation-state` | 1 |
  | Generation-aware, one file, two representative states | 3 |
  | Local validity, one file, two representative states | 7 |
  | Generation-aware, two distinct files, two representatives each | 4 per file |
  | Assembly state selection, two files | 1 per file for compatibility, plus 1 for the selected file |

  Generation-aware adds one read for representative discovery and one per
  representative; its optional semantic report and shadow mode each add
  another per-file semantic-inventory read. Local validity adds a startup
  read and, for the measured fixture, three semantic-inventory reads.
  Multi-file local validity is not currently supported. The small fixture was
  `generation-switch.s` assembled and collected with `--limit=20 --frames=150`:
  the JSON was 308,172 bytes with four generations and two representatives.
  Untraced runs took 0.07 s / 7,044 KiB (ordinary), 0.05 s / 7,020 KiB
  (state 0), 0.19 s / 7,960 KiB (generation-aware), and 0.37 s / 9,296 KiB
  (local validity). These are single measurements, not statistically stable.

  The Bolo command used `bolo-patched.b33`, `--simple-c`,
  `--generation-local-validity`, `--code-at=bolo-1-code-at.txt`, and
  `--run-data=bolo-patched-3-first512.json`. Its 5,201,986-byte recording
  contains 512 generations and produced 37 representative disassemblies.
  It read the recording 42 times: 39 `RuntimeData::load` calls (startup,
  representative discovery, and 37 states) and three semantic-inventory
  reads. An untraced run took 78.07 s and 407,356 KiB peak RSS. The same
  recording in a single `--asm --generation-state=0` run took 1.84–1.86 s
  and 55,648–55,808 KiB across three runs. An experimental copy with
  `ExecutedInstructionVariants` removed was 757,288 bytes and took
  0.27–0.28 s and 10,596–10,724 KiB. This comparison includes parsing the
  extra JSON as well as validation and storage; it does not isolate either
  cost or imply the metadata can be safely ignored.

  The loader validates and stores variant bytes, instruction length, RAM
  mapping, positive execution count, first instruction index/cycle/register
  sample and distinct branch targets per generation and site. No code
  generation or diagnostics currently consume the stored
  `executedInstructionVariants`. They preserve *all distinct changed byte
  sequences*, needed to avoid losing intermediate executions when save
  boundaries are suppressed (Progress 7.2–7.4). `FirstInstructions` keeps
  only the first observation per PC; `GenerationInstructionEvidence` keeps
  counts and one sample per category, not all variants; saved segments are
  memory snapshots, not proof of execution. `Branches` aggregates observed
  edges without associating them with particular instruction bytes or
  generation. Variant-specific branch targets remain relevant to Phase 7c.

  **Proposed 7b.D1 model:** Cache a fully validated, immutable typed recording
  for the invocation by exact supplied path string, retaining variant payloads
  for future consumers. Parse instruction evidence during the same JSON read;
  preserve its existing validation conditions and error behavior. Share the
  recording across representative disassemblies, keeping materialized memory,
  code-at branch additions and other state-specific changes separate. Use the
  current input order and file-local generation/provenance semantics for
  compatibility checks and selection; repeated identical path strings reuse
  the parse without collapsing their existing input positions. Different path
  spellings remain distinct, avoiding filesystem-canonicalization and
  diagnostic changes. Preserve malformed and unsupported-version failures.
  Review this model before implementation; in particular, retaining variants
  avoids throwing away evidence, while sharing removes per-state duplication.

- **[DECISION 7b.D1]** Choose an ownership and validation model. Prefer
  parsing each recording once per invocation and reusing immutable evidence;
  isolate per-state changes, including `--code-at`'s additions to branch
  collections. Specify recording lifetime, file-local provenance,
  per-generation reconstruction, multi-file compatibility and repeated-path
  handling. Decide whether variant data should be consumed, retained, or
  validated without retention/deferred; explicitly preserve malformed and
  unsupported-version errors rather than silently ignoring evidence.
  **Approved 2026-12-04:** Use the proposed exact-path cache and immutable
  shared recordings, retaining validated variant payloads.
- **[TASK 7b.3]** Implement the approved bounded change and add focused tests:
  prove one parse per distinct input under the chosen path identity policy;
  preserve outputs and diagnostics for one file and multiple files, restored
  states and partial overlays; verify `--code-at` cannot leak assertions
  between independently reconstructed states or recordings. Exercise absent,
  legacy, malformed, duplicate and unsupported variant metadata.
- **[TASK 7b.4]** Compare semantic inventory, generated output and interpreter
  replay before and after the change, then repeat Task 7b.1 measurements with
  the same commands and inputs. Report load counts, time and peak RSS without
  claiming an improvement unsupported by measurements. Stop at Gate 7b.

**Progress 7b.3–7b.4:** The CLI caches each supplied path string once per
invocation. Startup checks, representative discovery and all reconstructed
states share the validated recording; `--code-at` uses a per-disassembly
branch overlay rather than mutating it. Instruction evidence is parsed from
the same JSON when a semantic inventory is required. Its validation now occurs
at recording load rather than at later inventory construction; ordinary
non-inventory invocations still do not validate that optional section. Variant
payloads are still validated and retained, not consumed or discarded.

Traced reads fell from 3 to 1 for the single-file generation-aware fixture,
from 7 to 1 for local validity, and from 4 per file to 1 per file for
two-file generation-aware output. A repeated identical path is also read
once. Single-file ordinary and state-selection modes remain at one read.
Single-file output and diagnostics for all four modes, multi-file output and
diagnostics, and reference/shadow semantic reports were byte-identical to
the baseline. Focused integration tests exercise asserted edges and
recording-specific branch provenance; when `strace` is available they also
check single, distinct and repeated-path read counts. Existing tests cover
legacy, malformed and unsupported variant metadata, and a duplicate-variant
case was added. The generation-switch suite's interpreter comparisons pass.

On the identical 512-generation Bolo command, one untraced optimized run
took 2.02 s and 218,716 KiB peak RSS, versus 78.07 s and 407,356 KiB before;
recording reads fell from 42 to 1. Generated C and diagnostics were
byte-identical. These are individual runs, not a statistical benchmark.
On the small fixture, one optimized run took 0.01 s / 6,672 KiB for
generation-aware and 0.01 s / 6,220 KiB for local validity, versus
0.19 s / 7,960 KiB and 0.37 s / 9,296 KiB respectively before.

The affected targets and focused tests build and pass. A full `ninja -C build`
initially failed because the separately configured `bolo-foo` target used an
incomplete `bolo-patched-3.c`. With the user's approval, that file was
regenerated from the 512-generation Bolo recording and the full build passes.

**Gate 7b:** Review the intended variant-evidence lifecycle, parsing and
ownership model, compatibility tests and measured costs.

### Phase 7c: automatic dynamic control-flow targets

The Bolo `--code-at` example
[`bolo-1-code-at.txt`](../../decoded/bolo/bolo-1-code-at.txt) asserts eight
targets for `$877C`, whose operands are assembled from tables at `$8697` and
`$869F` using a selector masked to 0–7. These are manually derived possible
edges, not proof that each edge was executed. A prior generated run reached
`$8E4D` without a generated case; simply expanding a recording to its first
256 generations did not remove that failure. Treat this as a motivating
example, not as permission to special-case the program.

- **[TASK 7c.1]** Reproduce the `$877C` case with the relevant Bolo image and
  recordings, with and without the manual file. Inventory the actual
  `Branches`, `BranchTargets`, operand-change flags and variant-associated
  branch targets. Establish which of the eight asserted destinations were
  observed, which are missing, whether each destination is materializable,
  and why existing disassembly/code generation does or does not emit it.
  Compare against interpreter traces; distinguish an unobserved target from
  a code-generation bug or an incompatible recording.
- **[TASK 7c.2]** Investigate both collection and generator approaches:
  recording every actually taken dynamic JMP/JSR target with enough source,
  generation and mapping provenance, and deriving bounded possible targets
  from instruction/data flow and tables. Check what existing `Branches` and
  `ExecutedInstructionVariants` already capture before adding a schema.
  An observed-edge union cannot establish unexecuted targets; static
  candidates are not runtime observations. Identify invalidation needs for
  mutable tables and operands, ambiguity, overlapping instructions and
  unsupported mappings.
- **[DECISION 7c.D1]** Choose a generic, bounded discovery policy and its
  evidence/completeness contract. Define how to seed disassembly and CFG
  edges, retain source and generation provenance, handle old recordings and
  multiple histories, and diagnose or reject unresolved/unknown targets.
  Decide whether inferred candidates require user review or can be used
  automatically; never silently treat an incomplete observed set as complete.
  Preserve `--code-at` as an explicit override unless separately approved.
- **[TASK 7c.3]** Add small fixtures for a self-modified absolute JMP with
  paired tables and multiple selector values, an indirect JMP, and an
  unknown or mutable target. Test taken versus unobserved targets and
  provenance, plus changed table or mapping contexts. Implement the approved
  mechanism without hard-coded Bolo addresses; verify no fabricated edges
  and fail-closed behavior when evidence is insufficient.
- **[TASK 7c.4]** Compare discovered Bolo edges with the eight manual
  assertions and explain missing or additional candidates individually.
  Compare generated execution against `a2run` for bounded runs exercising
  available targets, including `$8E4D` where reproducible; separately report
  untested destinations and unrelated earlier failures. Measure collection
  and generation cost, then stop at Gate 7c.

**Progress 7c.1–7c.2 (2026-12-04):** Compared the legacy
`bolo-1-first-256.json` with `bolo-relocated.b33` and the newer
`bolo-patched-3-first512.json` / `bolo-patched-3-first8000.json` with
`bolo-patched.b33`. The legacy recording lacks `Disk2Mounted`, so generation
requires an explicit `--disk2-rom=absent`; it predates the two instruction
evidence sections. The two images are not interchangeable startup traces:
the relocated image is not directly executable, while the patched image adds
an executable preamble.

| Asserted target | Legacy `Branches[$877C]` | Patched recording `Branches[$877C]` | Variant evidence in first 8000 |
|---|---|---|---|
| `$8DE6` | yes | yes | yes, first at generation 6306 |
| `$8E11` | yes | yes | yes, first at generation 4068 |
| `$8E4D` | no | yes | yes, first at generation 3940 |
| `$8E76` | no | yes | first-observed instruction is `JMP $8E76` |
| `$8D18` | yes | yes | yes, first at generation 1452 |
| `$8D41` | yes | yes | no changed variant in first 8000 |
| `$8D7D` | yes | no | no |
| `$8DA8` | yes | yes | no changed variant in first 8000 |

Both `FirstInstructions` entries flag operand changes. The complete newer
recording also has changed variants for `$8D41` and `$8DA8`, first at
generations 10258 and 23597 respectively; `$8D7D` remains absent. Variant
records cover changed executions, not the first observed instruction.
`runtrim.py` trims generation snapshots and per-generation evidence, but
retains the original recording's global `Branches`, `BranchTargets` and
`FirstInstructions`. Consequently the seven patched-recording edges above
are evidence from the *full* collection, not necessarily from the first 512
or 8000 generations. `BranchTargets` is not an edge list: it also receives
saved-segment starts, so target membership alone does not establish a jump
from `$877C`.

With the patched image and first-512 recording, local-validity generation
emits the seven globally recorded targets without `--code-at`, but not
`$8D7D`; with the file it emits all eight. With the relocated image and
first-256 legacy recording, it emits the six globally recorded targets
without assertions, and all eight with assertions. Each emitted case begins
with a decoded `DEX` at the asserted address; this establishes a materialized
entry, not full execution or correctness of the destination body. The earlier
`$8E4D` failure is consistent with the legacy recording not containing that
edge, but the original failure's precise binary and output have not been
independently reproduced. Do not claim that adding generations to a trimmed
recording changes its global branch evidence.

An independent bounded interpreter replay used `bolo-patched.b33`,
`--key-file=decoded/bolo/keys.txt --frames=7500` and a probe at `$877C`
reporting `peek16($877D)`. It reached `$8D18` 143 times, `$8D41` 135,
`$8D7D` 129, `$8DA8` 88, `$8DE6` 23 and `$8E11` 29. It did not reach
`$8E4D` or `$8E76` in this replay. The key file is not established as the
input used to collect either JSON, so these observations are an independent
run, not evidence about the chronology or coverage of those recordings.
In particular, `$8D7D` was executed here despite being absent from the newer
JSON; recorded edges alone cannot discover every possible destination.

The collector currently adds the effective target to global `Branches` and
`BranchTargets` for branch instructions before executing them. For
unconditional JMP/JSR these are actual destinations; for conditional
branches the stored target is a potential branch destination, not proof the
condition was taken. Changed instruction variants additionally store their
target set by generation and instruction bytes, but unchanged first
executions are not represented there. Existing generation-state disassembly
already seeds recorded destinations for indirect JMP and modified absolute
JMP/JSR, and `--code-at` adds asserted edges through a separate per-state
overlay. It cannot infer an unobserved table entry. A new collector schema is
therefore not a prerequisite for using the existing global JMP observations;
it would need a separate justification if exact taken-edge chronology,
mapping or complete variant association is required.

The Bolo sequence masks a selector to 0–7, indexes two byte tables with the
same selector, writes the results into the JMP operand, then performs the
JMP. A generic analysis would need to preserve the shared selector
correlation instead of combining arbitrary low/high bytes; bound the value
set and work; and handle overwritten registers, intervening branches, table
and operand writes, overlapping code and mapping changes. These are possible
static candidates, not execution observations. A table initially present in
RAM is not automatically immutable; either prove the applicable values,
track relevant writes and mapping changes under an approved contract, or
report the result as incomplete. An unresolved jump must retain explicit
unknown-target behavior rather than claiming the inferred set is complete.

**Decision 7c.D1 remains open:** Review whether bounded static candidates
should initially be advisory and exported for explicit `--code-at` review,
or accepted automatically under a defined proof/invalidation contract. In
either case preserve observed, inferred and user-asserted provenance
separately and do not hard-code the Bolo addresses or table pattern.

**Gate 7c:** Review evidence quality, target coverage, failure behavior and
interpreter parity before relying on automatic discovery or omitting the
manual Bolo assertions.

### Phase 7d: multiple continuations and overlapping opcode evidence

The first-8000-generation Bolo recording reproduces an unsupported dispatch at
`$9DAE` with:

```sh
../../build/tools/apple2tc/apple2tc --simple-c \
  --run-data=bolo-patched-3-first8000.json \
  --generation-local-validity --code-at=bolo-1-code-at.txt \
  bolo-patched.b33
```

`$9DAE` itself is a supported `STA $4000,X` (`9D 00 40`), not an unsupported
6502 instruction. The generator reports
`Unsupported incomplete or unknown signature at $9DAE : multiple=1, signatures size = 2, baseMismatch=1`,
then `Unsupported continuation block at $9DAE`. The first rejection is in
the local-validity eligibility check; the fallback only accepts exactly one
continuation unit per block. The local-continuation inventory has multiple
units under block `$9DAE` (seven in this recording), and none is emitted.
Its `$9DB0` continuation is incomplete and lists `$40` as an unmaterialized
opcode. In generation 26's saved segment, however, `$9DB0` is the high
operand byte of the `STA` at `$9DAE`; `FirstInstructions` records starts at
`$9DAE` and `$9DB1`, but not `$9DB0`. The recording has no
`GenerationInstructionEvidence` or `ExecutedInstructionVariants` entry for
this region. Thus the available evidence does not establish whether `$40`
was executed as an opcode at `$9DB0` in another decode, or is only an operand
in the saved stream. `baseMismatch` means at least one compared disassembly
block is absent or has a different size from the reference; current
diagnostics do not identify which state causes it.

This is a general inventory/coverage limitation, not a Bolo-specific opcode
case. Do not special-case `$9DAE`, assume that an operand byte can never be an
opcode at another entry, or drop an alternative merely because the recording
does not show it. Preserve fail-closed behavior until both the block layout
and all relevant instruction alternatives are supported by sufficient
evidence.

- **[TASK 7d.1]** Improve diagnostics for a local-validity base mismatch.
  Identify the reference state and each missing or differently sized block,
  and report its body/layout and source generation where available. Confirm
  whether `$9DAE` differs because a block is absent, its decoded extent
  changes, or its entry/body association changes. Keep this diagnostic
  inventory-only; do not loosen eligibility.
- **[TASK 7d.2]** Before using the slow first-8000 input, generate and run
  the first-512 Bolo output with the same image, `--generation-local-validity`,
  code-at file and replay input. Capture the first failing PC and generator
  diagnostics, then compare them with first-4096/first-8000 outputs already
  available. If the short recording reaches the same rejection path, use it
  as the primary reproduction while investigating and fixing the general
  cause; defer full first-8000 generation/replay until the short fixture
  demonstrates the fix. If its failure differs, keep both cases separate and
  investigate the cheaper reproduction first without assuming a shared cause.
- **[TASK 7d.3]** Trace every continuation candidate under `$9DAE` across
  representative states for the shortest reproducing recording. For each
  candidate PC, distinguish instruction starts from operand bytes per body,
  list all materialized and unmaterialized opcode variants, and correlate
  snapshots with `FirstInstructions`, `GenerationInstructionEvidence` and
  `ExecutedInstructionVariants`. Establish whether the existing run data is
  incomplete or candidate construction is treating a byte as an opcode
  without execution evidence. Reuse this diagnosis for longer recordings
  unless evidence shows a distinct layout or candidate set.
- **[DECISION 7d.D1]** Choose a general representation for multiple
  continuation points within one parent block. Compare grouping compatible
  points into a complete local unit with selecting/splitting at the earliest
  safe continuation and representing the remaining suffix. Specify how the
  representation handles changed instruction size, overlapping starts,
  correlated alternatives, memory writes into the suffix, edges, cycle
  charges and probe/debug observability. Retain the contiguous fixed-code
  prefix wherever the evidence permits; do not add a per-instruction validity
  check as a shortcut.
- **[DECISION 7d.D2]** Define the evidence requirement for opcode alternatives
  at overlapping addresses. Use positive execution evidence and provenance
  to distinguish an executed opcode from a snapshot byte that is an operand
  in another stream. Unknown alternatives remain unsupported unless the
  recording or collector can establish a sound completeness condition; a
  missing entry in run-data alone is not proof that the alternative is
  impossible.
- **[TASK 7d.4]** Add focused non-Bolo fixtures for multiple changed
  continuation points in one block, an operand byte that is an instruction
  start in another body, a size-changing alternative, and missing execution
  evidence. Verify emitted fixed-code prefixes, local selection, cycles and
  memory-write safety; verify that ambiguous or incomplete cases fail
  explicitly without generating a success-shaped fallback.
- **[TASK 7d.5]** Implement only the approved generic representation and
  evidence policy. First regenerate and replay the shortest failing Bolo
  recording; only after it passes, run the exact first-8000 command, inspect
  the local-continuation inventory and generated source, then replay a bounded
  Bolo run against `a2run`. Report whether `$9DAE` is supported, any remaining
  unsupported PC with its evidence gap, and any behavior or performance
  change. Do not add a Bolo address exception.

**Gate 7d:** Review the identified state/layout mismatch, continuation
representation, execution-evidence completeness and focused fixture results.
Require explicit fail-closed behavior for unresolved overlap before proceeding
to Phase 8.

**Progress 7d.0 (2026-12-04):** The shorter first-512 recording reproduces
the first-8000 runtime failure. The built `bolo-foo` target, configured from
`bolo-patched-3-first512.c`, was replayed headlessly for 7500 frames with
`decoded/bolo/keys.txt`; it exits at `Unsupported local generation at
$9DAE`. Regenerating the same first-512 C with semantic inventory reports
`Unsupported incomplete or unknown signature at $9DAE : multiple=1,
signatures size = 2, baseMismatch=1`, followed by
`Unsupported continuation block at $9DAE`. It also rejects `$9DB1` through
the same eligibility/fallback path. The continuation inventory under block
`$9DAE` has seven entries (`$9DB0`, `$9DB2`, `$9DB5`, `$9DB8`, `$9DBB`,
`$9DBE`, `$9DC1`); all are incomplete, with `$40` unmaterialized at `$9DB0`
and `$00` at the other entries. This matches the already captured
first-4096/first-8000 `$9DAE` eligibility and continuation-fallback diagnostics,
so the first-512 input is now the primary reproduction. The exact
state-specific cause of `baseMismatch`, and whether the unmaterialized
opcodes represent executed overlapping streams or snapshot operands, remain
unresolved. The attempted extra state-listing command was denied; no conclusion
about the particular differing representative state is drawn from it. Follow
TASK 7d.1 and 7d.3 before changing dispatch eligibility; verify first-8000
only after the shorter case passes.

**Progress 7d.1:** The first-512 state trace identifies the base mismatch at
`$9DAE`: the initial image decodes an unexecuted old-code body there, while
`FirstInstructions` records the first executed opcode as `$9D`. The patched
body is a three-byte `STA $4000,X`; the initial-image body spans to `$9DC1`
and ends in invalid code. This uses positive entry-opcode evidence, not an
assumption that a missing execution record alone proves an alternative
impossible.

The local-validity inventory now filters a candidate body when its entry
opcode was not observed but a different supported opcode was positively
observed at that same PC. It continues to retain candidates when their own
opcode was observed, when evidence is missing, or when the only observed
opcode is invalid. The runtime signature remains fail-closed. Focused tests
cover those cases and runtime matching; `ninja -C build
local-validity-index-test apple2tc` and
`build/tests/apple2tc/local-validity-index-test` pass.

Regenerated first-512 C passes the previous `$9DAE` rejection, then reaches
`$9E17` during a 7500-frame replay. The full 31,462-generation recording
confirms that `$60` is eventually executed there: `GenerationInstructionEvidence`
records it beginning at generation 26885, `ExecutedInstructionVariants` records
the corresponding instruction, and saved snapshots contain `$60` from
generation 26886. Neither first-512 nor first-8000 contains this evidence, so
those truncated files must not synthesize the RTS body from the preceding
store.

Even with the full evidence, code generation initially rejected `$9E17`.
A compact reproduction made from the first 512 snapshots plus the full
recording's `$9E17` RTS snapshot and execution evidence reproduced the
rejection. The layout-completeness check was treating valid opcode bytes from
saved states as required layouts even when execution evidence showed that no
such opcode had executed. It previously tolerated only unexecuted invalid
opcodes. The generalized check now ignores an unexecuted alternative only
when execution evidence positively supports a valid opcode represented by
the candidate bodies at that address. Any observed third opcode remains
unsupported, and runtime matching still fails closed. The compact reproduction
now emits both the `$9D` STA and `$60` RTS bodies at `$9E17`; focused tests
cover missing, matching, unrelated, invalid, and positive alternative evidence.
Generating from first-512 alone still emits only the observed STA body, as
required; that truncated recording cannot safely replay the later RTS state.

The full-recording generation completed in about 4m38s, reached approximately
26.8 GB RSS near completion, and produced about 1.39 GB of diagnostics for a
roughly 3 MB C file. This reinforces the separate Phase 7e work on memory use
and diagnostic volume. Temporary generated source and run data were confined
to session storage and removed after analysis; the existing `decoded/bolo`
source was not replaced.

**Progress 7d.2 (`$9DB7`):** The first-2048 run-data records only
`$9D 00 4C` at `$9DB7`; it has no execution-evidence or executed-variant entry
there. The full recording does contain RTS executions beginning at generation
13459, with a saved `$60` snapshot at generation 13460, followed by a return to
`$9D`. Consequently, C generated from first-2048 (and first-256) has only the
STA body at this PC and cannot safely accept the later RTS state. A compact
reproduction that adds the full-recording evidence for `$9DB7` and `$9E17`
does emit both STA and RTS bodies at `$9DB7`, with no layout rejection.

The 256-generation trim/code-generation run took 1.71s (about 268 MB peak RSS),
versus 2.59s (about 264 MB) for 2048 in single runs. Both generated programs
replay with the current `keys.txt` fail earlier at `$9E17`; adding only the
verified `$9E17` RTS evidence advances that replay to `$9E89`, still before
`$9DB7`. Thus this does not reproduce the reported `$9DB7` runtime failure
with the current replay input. Keep first-256 as a faster code-generation
check, but use data containing the relevant execution evidence for coverage
tests. Confirm the exact replay command and input before attributing the
reported failure to an additional generator bug.

### Phase 7e: large-recording generation performance

Phase 7b eliminated redundant JSON reads, but larger recordings expose costs
after parsing. The supplied Bolo Callgrind capture is
[`callgrind.out.119440`](../../decoded/bolo/callgrind.out.119440). Its header
identifies the first **4096**, not first 8000, generations and the
`--simple-c --generation-local-validity --code-at=bolo-1-code-at.txt`
command. It records `Ir` (executed instructions), not elapsed time or
allocation counts. Build identity and whether it predates the Phase 7b cache
must be established before treating it as a current baseline.

`callgrind_annotate --inclusive=no --tree=none --auto=no` reports 183.92
billion total instructions. Among the exclusive rows are
`hashBodyDescriptor` at 17.39 billion (9.46%), tree operations attributed
to `buildCandidateInventory` at 16.25 billion (8.84%), and `_int_free` at
11.42 billion (6.21%). Other rows include allocator routines,
`hashOpcodeTemplate`, `hashSnapshot`, and operations attributed to
`SemanticInventoryBuilder::build`. These are function/source-attribution
rows, not isolated wall times or allocation counts. Inclusive costs overlap
with their callees and must not be added to exclusive or other inclusive
costs. Use this capture to prioritize investigation, not to assert an
improvement or assume these are still the hottest paths in the current build.
The full-recording `$9E17` check above provides a separate uninstrumented
observation: about 4m38s elapsed, RSS was approximately 26.8 GB near
completion, and stderr reached 1.39 GB. Reproduce these figures before using
them as a baseline; investigate the source of repeated diagnostics as well as
allocation and inventory costs.

Existing work already canonicalizes exact cumulative snapshots before
representative disassembly: equality includes memory, range kinds and
observed-code triples, and every original generation maps to a representative.
`buildCandidateInventory` later merges candidates using code, block and
signature comparisons; Phase 6 retains separate state-local CFG discovery and
shares only exact eligible decoded bodies. Semantic inventory construction
currently occurs in multiple passes, some over all materialized states rather
than only the later candidates. Investigate these distinct stages and their
actual counts before proposing additional merging. A saved generation is a
partial cumulative update, not an independent full snapshot: deleting repeated
segments or merging apparently similar generations during JSON parsing can
lose intervening updates, execution evidence, or generation provenance.

**Priority adjustment:** Start with a bounded 512-generation run and the
small fixture, using existing profiling evidence to select quick wins.
Measure individual stages and diagnostic volume before allocating time to
fresh full Callgrind captures or repeated 4096/8000 runs. Suppress or
aggregate only redundant informational diagnostics; preserve actionable
unsupported/ambiguous errors and their context, and test that they still
surface. Implement and measure each safe, high-value change without waiting
for an exhaustive investigation of every possible allocator or hash. Run
4096/8000 scaling comparisons after a promising slice with a resource budget;
reserve the full recording for a later gate. Phase 7r follows once the initial
triage and first useful optimization are reviewed, or once the triage shows
no safe quick win; 7f follows Gate 7r. The detailed 7e tasks remain a menu for
attributing the remaining costs, not a requirement to run every expensive
profiler before starting 7f.

- **[TASK 7e.1] Establish a reproducible baseline.** Record the executable
  revision/build configuration, input sizes and hashes, machine and exact
  commands. Use the same image, code-at file and flags for first-512,
  first-4096 and first-8000 recordings, plus a small existing fixture. Capture
  uninstrumented elapsed time and peak RSS across repeated runs; separately
  capture fresh Callgrind `Ir` and identify inclusive versus exclusive costs.
  Record output and diagnostic hashes, exit status, generation count, exact
  snapshot representatives, `Disas::run` count, later candidate count, body
  and template counts, and semantic-inventory build calls/input sizes. Use
  bounded temporary instrumentation or external tools where necessary; report
  unavailable measurements rather than inferring them. With `OUTPUT_C` set
  to a new disposable output path, the 8000 command is:

  ```sh
  cd decoded/bolo
  ../../build/tools/apple2tc/apple2tc --simple-c \
    --run-data=bolo-patched-3-first8000.json \
    --generation-local-validity --code-at=bolo-1-code-at.txt \
    bolo-patched.b33 > "$OUTPUT_C"
  ```

  Redirect generated output and diagnostics to disposable paths, not a
  user-owned generated file. Document whether the older profile is
  comparable; do not time the Callgrind run as the normal runtime.
- **[TASK 7e.2] Attribute the hot loops.** Inspect source-line and caller
  costs inside `buildCandidateInventory` and each invocation of
  `SemanticInventoryBuilder::build`, including tree searches/inserts, repeated
  per-PC/per-state work, body/continuation construction and hashing. In
  particular, check whether source-wide `FirstInstructions` and generation
  segments are repeatedly traversed for states sharing the same immutable
  recording; measure the effect before deduplicating that work. Inventory
  which passes need all states, candidate aliases or distinct evidence, and
  where input-independent or source-wide results could be shared. Preserve
  per-state overlays and provenance. Rank the proposed changes using measured
  counts and cost, not just the apparent complexity of a loop.
- **[TASK 7e.3] Measure body-hash alternatives.** Count descriptor and
  template hash calls, bytes/fields visited, bucket sizes, exact equality
  comparisons and collisions on the same fixtures and Bolo inputs. Compare
  the current hash with a cheaper stable subset or cached/reused hash, and
  consider avoiding a second traversal of the opcode template when computing
  the body hash. A hash is only a bucket selector: full descriptor equality
  must still decide identity, equal descriptors must always hash equally,
  and collisions must never merge distinct bodies. Measure collision-heavy
  cases as well as typical ones; a faster hash that greatly increases equality
  work or changes determinism may not be a win.
- **[TASK 7e.4] Attribute allocations and temporary containers.** Measure
  allocation/free counts, requested bytes and peak memory by call site using
  an appropriate allocation profiler or bounded instrumentation; Callgrind
  allocator instruction cost alone is not an allocation count. Examine
  per-state maps/sets, per-block instruction vectors, per-entry
  `BodyDescriptor`/byte-evidence vectors, strings and interner copies.
  Compare reserving known sizes, reusing loop-local scratch buffers, moving
  values and sharing immutable data where lifetimes permit. Ensure reused
  storage is cleared, no retained references outlive it, and candidate
  evidence remains independent. Avoid new allocators or arenas unless
  simpler changes are measured and insufficient.
- **[TASK 7e.4a] Reduce repeated-object memory.** Measure peak RSS and retained
  and transient heap bytes separately, attributing object counts, `sizeof`,
  alignment/padding, vector size/capacity distributions and string lengths to
  the hottest repeated structures. Include container backing allocations
  rather than comparing `sizeof` alone. Inspect bounded instruction-byte
  storage, repeated byte-evidence source paths, and descriptor, constraint
  and evidence vectors; use measured distributions to identify other
  candidates rather than assuming every string allocates. The detailed
  bounded-byte follow-up below reflects the current implementation.

  Compare a fixed byte array plus explicit length for bounded instruction
  signatures, compact indices into invocation-owned immutable source-path
  storage for repeated provenance, and right-sized or shared immutable
  representations for other short data. Consider field layout, tagged
  unions and narrower indices only where bounds and lifetime are explicit.
  Do not impose an arbitrary fixed limit on variable-length bodies, suffixes,
  edges or paths, truncate data, or remove information used by equality,
  diagnostics or reports. Account for small-string optimization, inline-array
  padding, larger containing objects and retained capacity: an allocation
  reduction is not necessarily a peak-memory reduction. Preserve meaningful
  ordering, full byte/length identity and source provenance; test boundary
  lengths, distinct paths, alias lifetimes and equality/collision cases for
  whichever representation is approved.
- **[TASK 7e.5] Characterize state repetition and safe reuse.** For each
  input, map recorded generations to exact snapshot representatives and then
  to later semantic candidates; report duplicate/restored counts, local body
  counts and where duplicates still incur work. Compare repeated whole
  snapshots with different combinations of locally unchanged bodies. Determine
  the earliest safe reuse point after cumulative updates and validation, and
  evaluate an intermediate state/body inventory usable by both Simple C and
  future IR without requiring IR generation now. Preserve original
  generation-to-representative aliases, byte and source provenance, mapping,
  observed-code/branch/operand evidence, code-at overlays, transitions and
  unknown/unsupported behavior. Do not equate generation order with runtime
  dispatch or merge independent histories solely because bytes match.
- **[DECISION 7e.D1]** Review the measurements and select incremental,
  independently measurable optimizations. Specify exact reuse/equality keys,
  ownership and lifetimes, deterministic ordering, cache bounds and fallback
  for unknown or changed CFG/mapping/overlap. Identify whether any proposal
  expands Phase 6's state-local CFG contract and obtain review before doing so.
  Decide whether earlier/shared deduplication pays for its memory and
  complexity; do not require a separate preprocessing tool if the existing
  pipeline can reuse the same analysis safely.
- **[TASK 7e.6] Implement and validate one approved optimization at a time.**
  Add focused tests only for changed behavior or invariants: forced hash
  collisions, equivalent and distinct descriptors, repeated/restored states,
  partial overlays, differing mappings and evidence/branch provenance, as
  applicable. Compare representatives, alias maps, semantic bodies,
  constraints, diagnostics and generated C with the baseline; if output
  ordering intentionally changes, explain it and compare semantics rather
  than claiming byte identity. Run focused generation and interpreter-parity
  tests, including no-run-data and multi-file/reference workflows affected by
  the change. Preserve explicit failures and the Phase 7d unresolved cases.
- **[TASK 7e.7] Re-measure and review.** Repeat the same uninstrumented and
  profiler measurements after each change, including 512/4096/8000 scaling,
  output size, peak RSS, retained/transient heap, repeated-object sizes,
  collision/equality and allocation counts. Report medians and individual
  runs, memory versus speed tradeoffs, correctness results and whether
  remaining costs moved elsewhere. Compare bounded generated execution with
  `a2run` where the recording supports it; report unrelated unsupported entries
  without treating successful generation as gameplay parity.

**Gate 7e:** Review the bounded triage and each quick win before 7r proceeds.
Review measured end-to-end improvements and scaling, unchanged or explicitly
explained output/diagnostics, preserved evidence and collision correctness,
and remaining bottlenecks before approving production use of broader state
or CFG reuse. Longer scaling measurements may follow the initial 7f work.

**Progress 7e.1–7e.7 — bounded triage and three optimizations (2026-12-07):**

- Baseline build: `HEAD` `4374456f8eeabc204e2db8cbe5ecf7afa7e53c00`,
  Linux 6.8.0-110-generic x86_64, Intel Core i7-12800HX, 24 logical CPUs,
  `RelWithDebInfo`, GCC 15.2. Before the changes below, the executable SHA-256 was
  `579154de9ce317e69876b5aa19b25b7a137a743e0303d9cceed4adf919d1ee8b`
  (ELF BuildID `55435e21994c8dd672d9611d4b8e058e0152c184`). The latest
  `callgrind.out.2267187` uses the exact planned first-8000 command and inputs,
  was captured after that executable was built, and the Phase 7b JSON cache
  commit predates it. Callgrind does not store the executable BuildID, so
  binary identity is strongly supported by its path/timestamps and unchanged
  C++ sources, not independently proved by the profile itself.
- Input hashes: `bolo-patched.b33` (36,618 bytes),
  `7e69229b4fc6474a22abfa5cbc3d4c362c8622171fde81947af50264db0041f5`;
  `bolo-1-code-at.txt` (329 bytes),
  `4a360f3d133104afd7822a5b4f2ec1cbb2a630ba5c4f2b6a350865238402c159`;
  first-512 JSON (5,201,986 bytes, 512 generations),
  `aa7cd77f4dd96fcab75828d483c2e5b863199653cf08daaa5a70bdd4d3fa63fa`;
  first-4096-named JSON (13,468,022 bytes, **4,906** generation entries),
  `f3f04ab9fb36ca1214f0f2549bdd05aa49b9b028245c4c0f2e17ea0c8e6049d3`;
  first-8000 JSON (20,126,461 bytes, 8,000 generations),
  `88e31d39a176e482db024d68279165af8a221ac10bf340aac28a748a9ba2fdf8`.
  Treat the 4096 filename as a label, not a generation count.
- Commands used from `decoded/bolo` were the planned command with the
  corresponding `--run-data=bolo-patched-3-first{512,4096,8000}.json`, with
  generated C and stderr redirected to disposable files. The 512 and small
  fixture baselines were established first. The small fixture was assembled
  from `tests/generation-local-unrelated-store.s`, collected with
  `a2run --collect --limit=20 --frames=150`, then generated with
  `--simple-c --generation-local-validity`.
- Exact snapshot/call counts from Callgrind: 512 input entries caused 37
  `Disas::run` calls (475 repeated snapshots); first-8000 caused 2,047
  `Disas::run` calls (5,953 repeated snapshots). `hashSnapshot` was called 512
  and 8,000 times respectively; `SemanticInventoryBuilder::build` was called
  three times for each input; `hashBodyDescriptor` was called 139,159 and
  8,173,069 times. Each builder call received 37/2,047 `Disas` states;
  `buildCandidateInventory` ran once. Post-inventory candidate counts, the
  full generation alias map, and distinct body/template counts were not
  instrumented.
- The old first-8000 profile totals 271,528,041,384 Ir; exclusive costs
  include `hashBodyDescriptor` 11.27%, allocator `malloc`/`free` 11.32%
  combined, tree work in `SemanticInventoryBuilder::build` 4.73%, and
  `buildCandidateInventory` 3.70%. The separately captured 512 profile totals
  6,698,853,066 Ir. Reusing the opcode-template hash across the template and
  body interners reduced this to 6,491,011,333 Ir (3.10%); sharing the
  source-wide opcode evidence across the three inventory passes reduced it
  further to 6,240,510,451 Ir (another 3.86%, 6.84% combined). These are
  same-input Callgrind instruction-count comparisons, not wall-time claims.
- The first change computes each opcode-template hash once and passes that
  value to both interners. Full `BodyDescriptor` equality remains the identity
  check; focused tests cover precomputed-hash equivalence and forced
  collisions. The second change computes changed/executed opcode evidence once
  for the `emitLocal` invocation. Candidate construction, per-state evidence,
  and state-local CFG discovery remain per pass; no Phase 6 reuse contract was
  expanded.
- Post-change uninstrumented runs: first-512 output was 1,349,179 bytes and
  stderr was 122,696 bytes / 2,954 lines (340 distinct lines); their hashes
  are respectively
  `2fe8f7c23bf20244c61c9bc98e83f2e550501047ea8ceda4c2e6e1f938bc24bd` and
  `640ac16e894ee69b8c0bbac8bf72dd842b0c88163b1ac79aa696589991d1d2ce`.
  The first-4096-named input (4,906 entries) completed in 30.53s at 5,267,260
  KiB peak RSS, with 1,775,167 output bytes and 666,660 diagnostic bytes /
  16,610 lines (output SHA-256
  `0643ab2eacef989e41888e3fb5af9e3d08ce5d810164d96447647a025afa50f1`,
  stderr SHA-256
  `c8d9ded77c4bf4fbb3c577560089a8004c80062f3966a72313f1a081c97f0047`).
  First-8000 completed in 55.58s at 9,189,100 KiB peak RSS, with 2,014,436
  output bytes and 1,083,476 diagnostic bytes / 27,074 lines (output SHA-256
  `49c55678692c7d9acbb908783aacd842a6d52252b2034bd0dc8b7811c408d7b0`,
  stderr SHA-256
  `515dcdd6a422d354dd7ed73d6a592b71a620f822c45f9e222ddd8f7301f2012e`).
  The 8000 output is byte-identical to the existing
  `decoded/bolo/bolo-patched-8000.c`; the older 4096 output is not a comparable
  same-command baseline. These are single-run scale observations.
- Focused semantic-body checks and `bash tests/generation-local-multi-test.sh
  build` pass; a no-run-data Simple C smoke test passes. The
  `generation-local-behavior-test.py` runtime-parity suite reports 12 fixture
  failures and 3 passes on both the changed build and a detached, unmodified
  `HEAD` build, so those failures predate these optimizations. No warning
  suppression or aggregation was made.
- Memory profiling: Valgrind Memcheck xtree on the bounded 512 input observed
  5,926,270 allocations and frees and 375,548,795 cumulative allocated bytes,
  with no Memcheck errors and zero live bytes at exit. Massif's peak was
  158,113,644 useful heap bytes plus 19,868,636 allocator-overhead bytes.
  Its largest peak allocation trees were `ByteEvidence` vector storage
  (66,783,360 bytes), source-path string allocations in
  `SemanticInventoryBuilder::build` (22,929,749 bytes), and
  `Disas::addWork` map nodes (23,076,728 bytes).
- A Massif-only first-8000 run completed in 8:32.64 with 14,804,540 KiB
  profiler-process peak RSS. At peak, Massif attributed 8,210,331,753 useful
  heap bytes plus 930,742,263 allocator-overhead bytes. The largest separate
  peak allocation trees were `ByteEvidence` vector storage (3,736,434,752
  bytes), source-path string allocations in `SemanticInventoryBuilder::build`
  (1,326,291,090 bytes), and `Disas::addWork` map nodes (1,259,821,688 bytes).
  Other large trees included generation-byte provenance vectors
  (536,608,768 bytes) and `EntryEvidence` vectors (416,625,920 bytes). A
  layout probe measured `sizeof(ByteEvidence) == 64`,
  `sizeof(EntryEvidence) == 40`, and `sizeof(std::string) == 32`; the peak
  `ByteEvidence` backing allocation is about 58.4 million slots. These peak
  trees are retained-heap attribution, not cumulative allocation totals, and
  nested call-tree rows must not be added together.
- The per-byte `sourceFile` was copied from the owning state path and was not
  read by current production consumers; the containing candidate already
  retains source-file provenance. With approval at 7e.D1, `ByteEvidence` now
  stores an index into `Inventory::evidenceSourcePaths`, which owns one string
  per distinct path for the inventory lifetime. Candidate-level provenance
  and deterministic candidate ordering are unchanged. The post-change layout
  probe measures `sizeof(ByteEvidence) == 40` (down from 64); the 8000 peak
  backing allocation fell from 3,736,434,752 to 2,338,024,120 bytes, a
  1,398,410,632-byte reduction (37.4%). The 1,326,291,090-byte repeated
  per-byte source-string peak tree disappeared.
- The same-input post-change 8000 Massif run peaked at 5,487,353,779 useful
  heap bytes plus 471,354,565 allocator-overhead bytes, versus 8,210,331,753
  plus 930,742,263 before the change. Total Massif heap at peak fell from
  9,141,074,016 to 5,958,708,344 bytes (34.8%); profiler-process peak RSS fell
  from 14,804,540 to 9,433,152 KiB. Instrumented elapsed time was 8:32.64
  before and 6:48.93 after. In single uninstrumented 8000 runs, elapsed time
  was 55.58s / peak RSS 9,189,100 KiB before and 49.55s / 5,746,132 KiB after;
  treat these timing values as observations, not repeated-run statistics.
- A temporary environment-gated trace captured the exact first-8000 mapping
  and was removed after collection. All 8,000 generations map to 2,047 exact
  snapshot representatives (5,953 duplicates); 1,094 representatives have
  aliases, with a largest alias group of 454 generations. New snapshot
  representatives continue throughout the recording: 37 in generations
  0–511, 1,046 in 512–4095 and 964 in 4096–7999 (24.7% of that final band).
  Thus, the first-8000 run has not reached a duplicate-only tail.
- The later Simple C code-signature/block-shape deduplication merges one
  additional snapshot representative: generation 17 maps to the candidate
  represented by generation 6. The primary body inventory consequently has
  2,046 candidates; the continuation and local-validity inventory passes
  preserve all 2,047 snapshot representatives. Across those three builds,
  candidate entry counts and globally interned bodies/templates were:
  primary: 6,843,404 entries, 3,867 bodies/templates; continuation:
  676,126 entries, 942 bodies and 888 templates; local-validity: 653,539
  entries, 766 bodies/templates. Median entry counts per candidate were
  3,344, 329 and 319 respectively. The trace confirmed repeated body
  descriptors are interned across candidates, while per-state evidence work
  remains in the all-state passes.
- `asmBlocks_` investigation: `sizeof(AsmBlock) == 144`,
  `sizeof(std::map<uint16_t, AsmBlock>::value_type) == 152`, and the libstdc++
  tree node is 184 bytes. The 1,259,821,688-byte `Disas::addWork` peak tree
  therefore represents 6,846,857 map nodes. Each block's `successors_`
  `ValueList` is 88 bytes: two inline 32-byte intrusive use nodes plus its
  24-byte container state. A specialized fixed two-successor representation
  could reduce that field to 72 bytes and save about 109.5 MB (104.5 MiB,
  1.8% of the post-index Massif peak) without moving blocks or changing map
  ordering. This requires preserving reverse-use links during `splitInto`,
  including null fall-throughs. The user chose to defer this modest,
  memory-only change; no map or successor-container change was made.
  Replacing the ordered map with a flat container is not a safe drop-in:
  iteration and predecessor lookup are address-ordered, and block pointers
  are retained by the work queue and CFG edges.
- Post-change 8000 generated C remains byte-identical to
  `decoded/bolo/bolo-patched-8000.c` (2,014,436 bytes,
  SHA-256 `49c55678692c7d9acbb908783aacd842a6d52252b2034bd0dc8b7811c408d7b0`);
  diagnostics also match the prior uninstrumented hash
  `515dcdd6a422d354dd7ed73d6a592b71a620f822c45f9e222ddd8f7301f2012e`.
  The updated semantic-body test, local-validity benchmark smoke test and
  `bash tests/generation-local-multi-test.sh build` pass.
- Exact per-vector size/capacity distributions and string-length
  distributions remain unmeasured. The 8000 profile used Massif only;
  allocation counts at that scale remain unmeasured. Exact
  aliases are now mapped; a fresh 8000 Callgrind profile remains deferred.
  `Disas::addWork` map-node allocation remains a large measured peak hotspot
  (1,259,821,688 bytes at 8000), and its ordered/stable-address requirements
  make a container change a separate design decision. The 4096-named file's
  actual generation count must be considered in any future comparison. These
  bounded optimizations do not approve broader state/CFG reuse; review the
  remaining hotspots at Gate 7e before proceeding to 7r.

### Phase 7e follow-ups: multi-recording sharing and compact variants

The user reports a single full `bolo-patched-3.json` run took about two minutes
(2026-12-07), but a subsequent run with two generation files used much more
memory (2026-12-08). The two-file observation has not yet been profiled.
Investigate the multi-recording problem rather than assuming it scales like
the single-file run. Compact instruction bytes are a separate optimization;
neither change should depend on the other. Investigate sharing the minimal
opcode content of blocks as part of multi-recording work; broader CFG/state
sharing remains a separate decision.

The reported two-file command, run from `decoded/bolo`, was:

```sh
../../build/tools/apple2tc/apple2tc --simple-c \
  --run-data=bolo-patched-3.json --run-data=bolo-patched-4.json \
  --generation-local-validity --code-at=bolo-1-code-at.txt bolo-patched.b33
```

The command is the user's observation, not a measured baseline: retain these
exact inputs and flags, record their current hashes and build identity, and
redirect outputs to disposable files when reproducing it.

**Current implementation and boundaries.** `RunDataCache` loads once per path,
but distinct files retain separate `RuntimeData` and generation segments.
`validateRunDataStartup` checks startup registers and machine mapping and
warns that recordings do not identify their source image; those checks alone
do not prove that first observations or initial generation contents match.
For local-validity output, `apple2tc.cpp` sorts unique source paths and calls
`Disas::findGenerationStateRepresentatives` separately for each. Its
canonicalizer compares complete materialized memory, range kinds and
observed-code triples within that file, after cumulatively applying segment
updates. Each representative is then disassembled with that source's run-data
and evidence. Later code-shape and semantic-body interning are separate
stages, not cross-file pre-disassembly canonicalization.

`RuntimeData::ExecutedInstructionVariant::bytes` already uses the four-byte
`SeenVariant` encoding in `tools/apple2tc/Disas.h`; the loader checks the
encoded length and uses it to detect duplicate variants at a site. In
contrast, the collector's `DebugState6502::Generation::ExecutedInstructionVariant`
in `include/apple2tc/DebugState6502.h` stores a byte vector per variant and
compares it in `lib/cpuemu/DebugState6502.cpp`. Its serializer writes the
byte array in the existing JSON format. `SimpleCGenerationPlan` currently
uses decoded-instruction maps and address/byte signatures, not
instruction-byte vector keys. Audit for other actual bounded-byte uses before
choosing targets; do not confuse variable-length generation segments with
individual instruction variants.

#### Multi-recording invariant sharing and variant merging

- **[TASK 7e.8] Baseline and attribute two-file growth.** Obtain the exact
  supplied two-file command, input paths and sizes, hashes, executable/build
  identity and generation counts; use disposable output paths. Record individual
  elapsed time, peak RSS, generated output, diagnostics and exit status for
  each file alone, both files together in both orders, and the same path
  repeated. Use bounded prefixes and the existing multi-file fixture before
  a resource-budgeted full pair. Attribute retained and transient memory by
  stage/call site: parsed JSON and `RuntimeData`, generation segment bytes,
  canonical snapshots, materialized `Disas`/CFG, and semantic inventories
  including byte evidence. Count source-local and cross-source exact
  snapshots, first-generation and invariant-byte overlap, representative
  disassemblies, instruction variants, body/template candidates and aliases.
  Compare the pair to the separate runs without assuming memory must equal
  their sum. Record insufficient evidence or profiler limits explicitly.
- **[TASK 7e.9] Define and measure a shared base.** Trace what constitutes
  the effective starting state: input binary/ROM and options, startup
  registers and machine mapping, first observations including overlap and
  unmapped-byte seeding, and each file's first generation segments. Compare
  actual materialized bytes, mapped/unmapped/read-only kinds and observed
  code, not just filenames, addresses, hashes, or matching startup registers.
  Distinguish an identical complete initial state from common byte ranges
  with source-specific differences. Prototype or calculate the savings of an
  immutable shared base plus independent per-source overlays, including
  index and lifetime overhead and transient parse/materialization peaks.
  If bases differ or identity is unknown, retain separate bases or share only
  proven identical immutable components; do not invent values for unknown
  bytes or weaken existing startup validation and diagnostics.
- **[TASK 7e.10] Preserve independent histories and evidence.** For each
  source, begin from its effective base and apply that source's segments in
  generation order, including partial writes, no-ops, changes and
  restorations. Never append one recording's updates to another's history,
  splice segments into one artificial timeline, or drop an update merely
  because its bytes occur elsewhere. Preserve every `(source path, generation)`
  alias and generation-specific byte provenance, registers, first-observation
  and operand-change evidence, execution counts/samples, branch targets,
  `--code-at` overlays and mapping/unknown distinctions. Retain the
  file-indexed `--generation-state` selection contract, source-specific
  reports and deterministic path ordering.
- **[TASK 7e.11] Evaluate safe cross-file reuse.** First compare sharing
  immutable base/segment storage with a shared exact-snapshot interner:
  bucket by hash and verify full equality, reset the working snapshot for
  each independent source, and retain source-qualified aliases. Exact
  snapshot equality alone does not establish equivalent disassembly: audit
  differing branch evidence, first-instruction metadata, operand flags,
  overlays and all other source-dependent inputs. Share a `Disas`/CFG only
  if its complete relevant context is proven equivalent and per-source
  evidence is still represented; otherwise reuse only immutable parts or
  retain source-local disassembly. Consider the memory cost of keeping a
  global interner alive across files and avoid creating more full copies
  than it saves. Keep Phase 6's state-local CFG contract unless an explicit
  reviewed extension proves a wider reuse safe.
- **[TASK 7e.12] Merge duplicate instruction variants at the right level.**
  Count repeated opcodes at each site separately from repeated complete
  opcode-plus-operand byte sequences across generations and files. Intern
  equal immutable instruction encodings or opcode templates where useful,
  while retaining associations to every source/generation and distinct
  operands, lengths, mapping, execution metadata and branch evidence.
  Same opcode alone may share opcode-level work but is not sufficient to
  collapse complete instruction variants, snapshots, blocks or CFGs.
  Measure whether sharing reduces the actual retained peak and repeated
  processing; preserve existing full-byte/length identity and avoid
  reconstructing per-generation evidence from a lossy union.
- **[TASK 7e.12a] Minimize block opcode identity.** Treat a variant's core as
  the ordered instruction opcode values at their instruction addresses,
  beginning at an entry address, rather than automatically including all
  tracking information in its identity. Audit `OpcodeTemplate`,
  `BodyDescriptor`, `EntryEvidence` and the per-state `AsmBlock`/CFG to
  identify which fields are intrinsic to opcode/decode identity, derivable
  from it, or contextual. For a fixed decoder, evaluate a compact exact key
  consisting of the entry and ordered opcode sequence with the necessary
  instruction boundaries/extent; do not assume matching raw opcode bytes at
  arbitrary offsets imply matching instruction starts. Check full equality
  after hashing. Measure distinct keys, reuse across sources/generations and
  retained bytes against today's templates, descriptors and per-state blocks;
  the previously measured 2,046 primary candidates versus 3,867 interned
  bodies/templates are a starting point, not proof of this key's savings.
- **[TASK 7e.12b] Separate shared content from state-local contracts.**
  Design and measure an immutable opcode-content layer with references from
  per-entry/per-state context, rather than duplicating source, generation,
  operands, mapping, evidence, validity constraints, edges or execution
  metadata inside each shared opcode object. Use references or shared
  immutable context where safe, but keep everything needed to reconstruct
  source-specific diagnostics, inventories and runtime behavior; filtering
  tracking information out of a *key* must not discard that information.
  Explore sharing common instruction sequences even when branch targets,
  entry points, continuations or overlap split blocks differently; use
  state-local boundaries and edges, or exact shared subranges, rather than
  forcing different CFGs to become one. Distinguish sharing opcode content
  from merging executable bodies: operands, mapping, decode context, entry
  behavior, cycle accounting, branch edges and validity constraints may
  require separate bindings or bodies. Compare the incremental costs of
  splitting, indexing, references and evidence against the saved block and
  inventory storage, including transient construction memory. If new
  interning merely duplicates existing `OpcodeTemplate` sharing, do not add
  it; target the actual remaining repeated storage instead.
- **[DECISION 7e.D2]** Review the two-file attribution, base equality and
  variant overlap. Choose the simplest independently measurable sharing
  slice, define exact keys, collision checks, ownership/lifetimes and
  source-qualified provenance, and approve any broader CFG reuse separately.
  If sharing is not material, record the evidence rather than adding a cache.
- **[TASK 7e.13] Implement and validate approved slices one at a time.** Add
  focused tests for identical and differing bases, partial/overlapping
  first-observation seeding, independent divergent and restored histories,
  same opcode with different operands or lengths, equal bytes with different
  branch/operand/provenance evidence, mappings and forced hash collisions.
  Include equal opcode sequences with different operands, branch targets,
  block boundaries, overlapping entries and cycle/entry contracts: verify
  that content can be shared without incorrectly merging contextual behavior
  or changing unknown/unsupported results.
  Include invalid segments and source-specific failure diagnostics,
  duplicate paths, reversed input order, `--code-at`, no-run-data and
  file-indexed generation selection. Extend
  `tests/generation-local-multi-test.sh` and
  `tests/apple2tc/generation-state-canonicalization-test.cpp` as appropriate;
  compare source/generation aliases, inventory evidence, generated C and
  diagnostics against the baseline. Run affected focused tests and bounded
  generated-code/interpreter parity for each recording. Re-measure both
  single-file regressions and two-file peak RSS, stage allocations, counts
  and elapsed time with the same commands; explain intentional output
  changes and report pre-existing parity failures separately.

#### Compact instruction-byte variant storage

- **[TASK 7e.14] Inventory and baseline.** Audit collector and decompiler
  storage, comparisons, serialization, parsing and conversions of
  opcode-plus-operand sequences limited to one instruction. Count variant
  objects, lengths, vector sizes/capacities and allocations/frees, retained
  bytes and hot comparisons on representative collection and decompilation
  workloads. Measure whole object layout and container overhead, not just
  the byte payload. Establish existing JSON and generated-output baselines;
  separately note that the decompiler's stored `SeenVariant` is already
  compact and measure whether any `vector()` conversions actually occur.
- **[TASK 7e.15] Select and implement a bounded representation.** Compare
  adapting/extracting `SeenVariant` for shared use with a fixed three-byte
  array plus explicit length, considering library dependencies, public
  headers, alignment, ordered lookup and copying. Keep variable-length
  segments, snapshots and whole instruction blocks as variable-length data.
  Preserve byte order, exact byte *and length* equality (including real
  `0xFF` bytes), deterministic comparison/iteration, and the existing
  one-to-three-byte validation. Keep the serialized JSON schema and byte
  array order unchanged; serialize only the significant bytes. Avoid
  materializing a temporary vector in hot paths unless measurement supports
  it. Implement only measured wins and preserve collector counts, first
  samples and branch targets.
- **[TASK 7e.16] Validate and re-measure.** Add focused cases for lengths
  one through three, differing lengths with shared prefixes and `0xFF`
  operands, distinct operands, duplicates, and invalid empty/oversize input
  at the relevant validation boundaries. Exercise repeated executions and
  branch-target/sample retention, collector JSON round-trip and loader
  rejection of malformed or duplicate variants. Run the affected
  generation-tracking and runtime-data tests plus the relevant multi-file
  test; compare JSON meaning, generated output and diagnostics. Repeat the
  collector and decompiler allocation, peak RSS and time measurements,
  including any size increase in containing objects, and report tradeoffs.

**Progress 7e.8 — bounded multi-recording baseline (2026-12-09):**

- Full inputs used for the supplied command: `bolo-patched-3.json` is
  70,144,506 bytes / 31,462 generations
  (SHA-256 `6083c5be17f478d08c21f0135eb3733bfd8d7003d15e38bd8030f02d66828727`);
  `bolo-patched-4.json` is 62,248,405 bytes / 24,911 generations
  (SHA-256 `430072b7c23cf8f1f572142a717c15e0f3de0b31552a9099202ce07a245c8044`).
  The input binary SHA-256 is
  `7e69229b4fc6474a22abfa5cbc3d4c362c8622171fde81947af50264db0041f5`;
  `bolo-1-code-at.txt` SHA-256 is
  `419d0bbfead143d0fb23da6fb64818cec5b7d5a72adc465cc2a4aa6f7ffc0cfd`.
  Build revision: `e145b2bea19eb1eca2c3d4e9a26d25609748efea`;
  executable SHA-256:
  `4fd5a7a95550a23589885c352baf3b0d4ab414d97773351afcbf42ec15bc5c42`.
- To avoid beginning with the unbounded 31,462/24,911-generation pair,
  both files were trimmed with `tools/runtrim.py` to independent 512- and
  2,048-generation prefixes. Each run used the supplied `--simple-c`,
  `--generation-local-validity`, `--code-at` and binary arguments; generated
  C and diagnostics were redirected to a disposable directory. Runs were
  sequential, uninstrumented, and timed with `/usr/bin/time`.
- At 512 generations, file 3 alone: 1.15s / 121,996 KiB peak RSS; file 4
  alone: 1.19s / 126,568 KiB. Repeating file 3 under two `--run-data`
  arguments preserved generated-C SHA-256 and used 1.55s / 122,036 KiB.
  The two distinct inputs used 2.39s / 241,116 KiB; reversed order used
  2.71s / 241,076 KiB. Generated-C hashes match between the two orders.
- At 2,048 generations, file 3 alone: 1.77s / 154,732 KiB peak RSS; file 4
  alone: 21.66s / 2,529,464 KiB. Repeating file 3 used 1.82s / 154,916 KiB
  and produced the same generated-C hash as file 3 alone. The distinct pair
  used 27.76s / 2,694,928 KiB; reversed order used 27.71s / 2,695,628 KiB.
  The pair's generated-C SHA-256 matched in both orders. These measurements
  show that the early bounded cost is dominated by file 4 rather than simply
  the number of files or duplicate-path handling. They do not establish peak
  scaling for the complete recordings or identify the internal allocation
  stage. At measurement time, system-wide available memory was about 23 GiB.
- The file-4-only 3,072-generation prefix completed in 28.81s at
  3,240,820 KiB peak RSS. At 4,096 generations it completed in 29.10s at
  3,348,220 KiB; the two-file pair completed in 66.54s at 6,529,672 KiB.
  Reversing the pair took 67.55s at 6,530,532 KiB and produced the same
  generated-C and diagnostic hashes. The 8,192-generation pair was run with
  a 12 GiB per-process RSS guard; it reached the guard and was terminated
  after 127.92s, at a sampled 12,590,572 KiB. Its partial output is not a
  valid result. This indicates strong growth between 4,096 and 8,192 for
  the pair; no full-recording run is authorized by this measurement.
- Valgrind Massif on the successful 4,096-generation pair completed in
  612.07s, with profiler-process peak RSS 10,596,948 KiB. At Massif snapshot
  47, retained useful heap was 6,248,319,343 bytes and allocator overhead
  was 533,268,281 bytes (6,781,587,624 bytes total). The largest retained
  allocation paths were `ByteEvidence` vector backing storage in
  `SemanticInventoryBuilder::build` (2,693,266,200 bytes: 2,533,678,080 in
  the primary inventory and 156,261,360 in the local inventory, 39.7% of
  useful heap); `Disas::addWork` ordered-map nodes (1,429,315,496 bytes,
  21.1%); per-state storage allocated by `materializeGenerationState`
  (589,037,568 bytes, 8.7%); `EntryEvidence` vector backing storage
  (460,697,600 bytes, 6.8%); and `Disas::run` set/map nodes
  (402,511,640 and 196,756,992 bytes). These are peak retained bytes, not
  cumulative allocation totals; call-tree parent/child rows overlap and must
  not be summed. The profile is saved under the session's
  `files/phase7e-multi/4096-pair.massif`.
- Full-pair RSS profiling and stage attribution remain pending. Do not
  extrapolate the bounded peaks linearly or start the full pair without an
  agreed memory budget and a profiling plan that can stop safely.

**Progress 7e.9 — effective generation-zero base comparison (2026-12-09):**

- Both recordings use the same input image (load range `$10DD-$9FE2`),
  matching startup registers, machine mapping and generation-zero registers.
  Their generation-zero saved-code segment lists are both empty.
- `BaseStats` differs. `FirstInstructions` is not identical: file 3 has
  6,086 entries, file 4 has 6,224; 5,800 PCs are common, 286 entries occur
  only in file 3, 424 only in file 4, and 24 shared PCs have different
  recorded instruction metadata/bytes. `BranchTargets` and `Branches` also
  differ.
- To test the actual materialized state rather than infer from JSON fields,
  a temporary trace serialized the generation-zero `Snapshot` produced by
  `findGenerationStateRepresentatives` on 512-generation prefixes. The
  snapshots are not equal: 18 memory bytes differ and 12 range-kind entries
  differ, all in three low-memory clusters around `$0D78`, `$0DEA` and
  `$0E5C`; both `observedCode` maps are empty. These bytes are below the
  input image's load range and are seeded from source-specific first
  observations. Thus the same binary/startup does not imply the same
  effective full base. A safe design may share the immutable input-image
  portion but must model first-observation-seeded bytes/mapping as
  source-qualified differences; it cannot merge them into one unqualified
  concrete snapshot. The temporary trace code was removed and `apple2tc`
  rebuilt.
- Next, measure exact snapshot overlap across sources after each independent
  cumulative history and assess source-qualified reuse. Keep first-observation
  metadata, branches, dynamic operands, generation provenance and diagnostics
  distinct even where materialized snapshots happen to compare equal.
- Exact cross-source snapshot comparison on the 4,096-generation prefixes
  found 1,083 snapshot representatives in file 3 and 1,164 in file 4, with
  only seven byte-for-byte matches (representative generations
  `32↔2024`, `73↔2025`, `78↔2027`, `85↔2036`, `51↔2039`, `34↔2041`,
  `41↔2053`). The temporary trace serialized each canonical snapshot's full
  memory, range kinds and observed-code map; matching was checked by exact
  serialized equality, not hash equality. This bounds the cross-file
  whole-snapshot dedup opportunity at this prefix; it does not establish that
  the matching states have interchangeable source-specific branch/evidence
  contexts. Trace code was removed, the normal build restored, and the
  generation-state and multi-recording tests pass.

**Progress 7e.10–7e.12 — independent evidence and reuse attribution (2026-12-10):**

- An exact variant inventory of the two 4,096-generation prefixes found
  50,035 records / 25,072 distinct `(PC, full instruction bytes)` keys in
  file 3, and 58,143 / 25,066 in file 4. The corresponding `(PC, opcode)`
  key counts are only 211 and 217, and every such key has multiple
  full-byte/length variants. Within each file, 753 and 1,077 full-byte keys
  recur across generations, accounting for 24,963 and 33,077 repeated
  records. Across files, 24,846 full-byte keys and 116 `(PC, opcode)` keys
  overlap; the union is 25,292 full-byte keys and 312 opcode keys. This
  confirms substantial repeated *records*, but does not permit dropping
  generation/source associations, execution samples/counts, branch targets,
  or operands: opcode-only equality is much too coarse, and even exact
  instruction bytes do not establish equal block/CFG/evidence context.
- The existing `DisassemblyBodyCache` is already shared across source files.
  A temporary counter trace on the two 4,096-generation prefixes completed
  successfully (68.47s; sampled peak RSS 6,530,196 KiB). File 3 had 1,083
  representatives and 3,717,506 cache hits / 3,825 misses; file 4 had 1,164
  representatives and 4,005,235 hits / 144 misses. The 7,722,741 hits out
  of 7,726,710 lookups (99.95%) show extensive reuse of exact decoded bodies,
  including across the files; only 144 additional cache keys were needed
  while processing file 4. The cache key includes memory, mapping, decode
  availability, recorded-only bytes, observed-code data, successors and
  validity flags, so this is not evidence that less-contextual opcode-only
  sharing is safe. Cache hits reuse decoded instruction vectors; they do not
  remove the retained per-state `AsmBlock` map nodes or semantic byte-evidence
  work, which dominate the measured peak. The temporary trace was removed,
  and no cache or CFG behavior was changed.
- `OpcodeTemplate` identity currently includes each instruction's address,
  opcode, decoded kind, addressing mode and size. `BodyDescriptor` additionally
  includes operand bindings, entry/edge contract and decode context; the
  decoded-body cache uses a still more state-specific signature. These
  mechanisms already share exact bodies/templates while keeping evidence
  and provenance in their owning inventories. The variant counts above
  motivate compact storage for the collector's bounded instruction-byte
  vectors, but do not by themselves justify another opcode/block interner.

**Decision 7e.D2 (2026-12-10):** The user chose to defer additional
cross-recording sharing and proceed to compact instruction-byte storage.
Keep the existing exact decoded-body cache and source-local state/evidence
contracts; do not add a new opcode-only, snapshot, or CFG interner based on
these measurements.

**Progress 7e.14–7e.16 — compact instruction-byte storage (2026-12-10):**

- An exact 4,096-generation-prefix inventory found 50,035 instruction-variant
  records in file 3 (2,328 one-byte and 47,707 three-byte encodings) and
  58,143 in file 4 (3,023 one-byte and 55,120 three-byte encodings). The
  bounded prefixes contain no two-byte variants; focused tests cover that
  length. Existing run-data parsing already stores these encodings in a
  four-byte value. The collector instead held a vector object for each
  variant; a layout probe matching its declared fields measured 120 bytes
  per variant, including the 24-byte vector object. On this libstdc++
  implementation, assigning one, two or three bytes to an empty vector
  produced capacity equal to size and one backing allocation per variant.
- Introduced the shared four-byte `InstructionBytes` value type and retained
  `RuntimeData::SeenVariant` as an alias. Collection now compares and stores
  encoded bytes without allocating a vector, and serialization appends only
  significant bytes directly to the JSON array. There are no production
  vector materializations for individual instruction variants. The compact
  collector variant layout is 104 bytes, a measured 16-byte reduction per
  object. For the 108,178 bounded records this represents 1,730,848 fewer
  inline bytes and removes 108,178 small backing allocations (313,832
  payload bytes, before allocator overhead). These are object/allocation
  deltas, not an end-to-end RSS claim.
- Focused encoding tests cover lengths one through three, shared prefixes
  with different lengths, distinct operands, `0xFF`, duplicate encodings and
  rejection beyond three bytes. `generation-tracking-test` covers collected
  evidence and JSON bytes; `generation-local-multi-test.sh` exercises the
  collector-to-loader-to-decompiler path. No run-data schema change is made.
  The collector's full-workload allocation count and peak RSS have not been
  separately profiled; the measured bounded object and allocation reductions
  establish the targeted storage improvement without changing generated
  output semantics.

### Phase 7e follow-ups: block sharing and state lifetimes

The opcode-content separation in 7e.12a–b is distinct from broader
state/CFG sharing.

- **IN PROGRESS: Prune repeated instruction blocks across states.** The
  compact-record implementation below releases each generation's mutable
  `AsmBlock` map after disassembly, stores 32-bit handles per state, and
  interns immutable block records in a shared store. The interning key
  includes every compact-record field and decoded-body identity, while
  evidence/provenance stays state-local. Continue validating scaling and
  whether more permissive instruction-content equality is worth its added
  hashing and comparison cost. Preserve address, instruction length/bytes,
  mapping, CFG/branch and evidence/provenance distinctions; do not treat
  matching content as permission to prune a state-local block.
- **TODO: Release or compact state as its consumers finish.** Trace the
  lifetime and peak overlap of parsed run-data, materialized snapshots,
  representative aliases, per-state `Disas`/`AsmBlock` structures, semantic
  inventories, byte evidence and shared caches. Measure which structures can
  be destroyed or cleared after their final consumer, and whether a full state
  can safely transition to a smaller immutable or indexed representation as
  analysis advances. Include cross-file processing and output/provenance
  requirements; do not free information needed by later generation selection,
  diagnostics, evidence reports or code generation. Compare measured peak
  memory and runtime, including any rematerialization cost, before adopting a
  lifetime or representation change.

**User-reported full-recording follow-up:** After the compact instruction-byte
change, the complete two-file `bolo-patched-3.json` /
`bolo-patched-4.json` command ran to completion; previously the OS killed it.
The user first observed `top` VIRT peaking around 34 GB, then reported about
29 GB after the compact state-local block records. These are virtual-address
observations, not RSS or physical-memory measurements, and are not directly
comparable to the bounded RSS figures below. The improvement is encouraging;
do not attribute the full difference to one optimization without a matched
measurement.

**Progress: repeated block-content experiment (2026-12-09):**

- An instrumented run of the same two independent 4,096-generation prefixes
  completed in 76.55s at a sampled peak RSS of 6,530,068 KiB. It disassembled
  1,083 and 1,164 exact snapshot representatives, respectively. Across the
  pair there were 7,768,019 non-empty `AsmBlock` instances but only 4,089
  distinct core signatures, so 7,763,930 instances (99.95%) repeated a
  signature. The core key was block entry address plus the ordered instruction
  addresses, sizes and opcode bytes; a second key retained all instruction
  bytes including operands.
- The full-byte signature set also had 4,089 keys. Adding block end address,
  invalid/misaligned flags and ordered successor addresses (fall-through then
  branch) still yielded 4,089 structural keys, with no core key observed under
  multiple such contexts. These are bounded facts, not a proof of
  interchangeability: source/generation evidence, mappings, predecessor
  user-lists, validity overlays and diagnostics were intentionally excluded.
  Different dynamic-operand evidence must remain available even where the
  materialized `AsmBlock` content is equal.
- The 7,768,019 instances correspond exactly to the prior Massif attribution
  of 1,429,315,496 bytes for `Disas::addWork` map nodes at this prefix pair
  (184 bytes per node). Repeated block storage is therefore a substantial
  remaining memory target, distinct from repeated instruction-vector storage.
  The shared `DisassemblyBodyCache` already has a 99.95% lookup hit rate; it
  shares decoded instruction vectors but leaves every state-local map node,
  successor list and reverse-use link resident. A new opcode/body cache alone
  would duplicate existing work. No block/CFG representation was changed.
- The temporary signature trace was removed. `ValueList` embeds intrusive
  links whose owners and reverse users are state-local, so sharing `AsmBlock`
  objects directly is unsafe without a redesigned handle/edge representation.
  Estimate that representation's memory and pointer-stability costs before
  production implementation.

**Progress: compact records and shared handles (2026-12-09):**

- Each state now keeps sorted 32-bit handles into a shared
  `CompactAsmBlockStore`. Its 40-byte records retain block address/end,
  successors, invalid/misaligned flags and a shared decoded-body pointer.
  Store interning requires exact metadata plus decoded-body pointer identity;
  state-local evidence/provenance and discovery links are not merged. The
  record store uses stable-address storage because lookup returns record
  pointers while other states may still be compacted.
- A bounded first-8000 run measured 7,069,980 state handles and 40,205 unique
  records (99.43% handle reuse). With 4-byte IDs, the state arrays use
  28,279,920 bytes and the unique records use 1,608,200 bytes: about 29.9 MB
  before hash-table/container overhead, versus 282,799,200 bytes for 40-byte
  per-state records. This is an estimated 252,911,080-byte reduction
  (about 241 MiB) in block-record storage. A 16-byte shared-pointer handle
  would use about 114.7 MB for these counts, so the 32-bit ID representation
  is substantially smaller.
- On the same bounded input and current `--code-at` file, peak RSS was
  4,844,256 KiB with per-state 40-byte records and 4,600,164 KiB with shared
  handles; generated C was byte-identical. These are single runs, so treat
  the 238 MiB RSS difference as a directional measurement rather than a
  variance-controlled benchmark. The final shared-handle run completed in
  39.08s; the earlier run was 48.06s, which is not evidence of a speedup.
- Local-validity generation and semantic inventory consume the compact
  records, and coverage can read either representation. Generation output
  compacts each state immediately after `run(false)`; the local-validity entry
  point also compacts unconverted callers idempotently. Ordinary disassembly
  and IR paths keep their existing `AsmBlock` representation.
- `bash tests/generation-local-multi-test.sh build` passes, including
  interpreter parity and reversed input ordering. The generation-state
  canonicalization, disassembly-reuse and semantic-body focused test
  executables pass. An earlier structural-signature experiment found fewer
  distinct full-content signatures than this pointer-identity store, so
  content-based body interning could reduce the unique pool further; its
  likely benefit is limited to shrinking the unique-record pool, while the
  4-byte per-state handles already capture the dominant saving. A matched
  full two-file RSS/VIRT run remains open.

### Phase 7t: direct run-data generation prefix

Investigate a decompiler option to consume only the first N recorded
generations from a full run-data file. Prefer this over maintaining multiple
derived JSON files if it preserves the intended evidence and improves the
iteration workflow. This is a processing limit, not a collector frame or
instruction limit and not a claim that the input was recorded for only N
generations. It does not alter runtime generation dispatch.

- **[TASK 7t.1] Trace current prefix semantics.** Inventory the `runtrim.py`
  slicing and its consumers in `RuntimeData`, `Disas`, `RunDataCache`,
  instruction-evidence parsing and semantic inventory. Document that N is a
  count of leading entries including generation 0, and that the script trims
  `generations` and both per-generation evidence sections, recomputes
  instruction-evidence totals, but retains full-recording global
  `FirstInstructions`, `Branches` and `BranchTargets`. Record any additional
  global fields and how they are used. Map when JSON parsing, semantic
  validation, snapshot construction and disassembly occur; identify which
  costs a prefix applied at each point would actually avoid.
- **[DECISION 7t.D] Specify the option and evidence contract.** Choose a
  clear CLI spelling (for example `--run-data-generations=N`) and define
  positive counts, omitted option, invalid/overflow values, empty recordings
  and counts exceeding the available generations. Specify the requested and
  actual count diagnostics, and how the limit interacts with `--no-gen`,
  `--generation-state`, action selection and flag ordering. For multiple
  run-data files, explicitly specify per-file limits and file-local
  generation indexing; do not concatenate histories. The default comparison
  target is existing `runtrim.py` prefix semantics on valid input, including
  global evidence and the evidence-section alignment, unless a difference is
  explicitly approved and documented. Decide how semantic validation of
  discarded generations works, including malformed JSON, unsupported
  evidence versions and invalid records beyond the limit; never silently
  accept malformed input by accident. Preserve no-option behavior.
- **[TASK 7t.2] Implement bounded loading and processing.** Apply the
  approved limit consistently before representative discovery,
  materialization, disassembly and inventory work; keep generation-indexed
  evidence and aliases aligned, and recompute or correctly scope any totals.
  Update the shared loader/cache and all relevant callers rather than adding
  a separate decompiler path. The current loader first parses the full JSON
  into a `nlohmann::json` tree, so limiting downstream generations alone
  does not stop file I/O or full JSON parsing and may not reduce parse peak
  RSS. Measure this separately; only consider streaming or another parsing
  change if measured costs justify it and the chosen validation contract
  can be preserved. Do not claim early file-reading termination without
  demonstrating it.
- **[TASK 7t.3] Verify equivalence and errors.** On an existing focused
  recording, compare direct prefix processing with `runtrim.py` at N=1,
  an intermediate N and the full count. Compare retained cumulative
  generations, evidence and totals, semantic bodies, constraints,
  diagnostics and generated behavior; allow documented provenance/path or
  ordering differences rather than demanding identical source text. Verify
  absent option, invalid counts, the approved too-large/empty behavior,
  malformed retained and discarded records and out-of-range generation-state
  selection. Exercise independent multi-file prefixes and startup checks
  when that mode supports them; preserve file-local provenance. Run existing
  focused tests and a bounded interpreter comparison.
- **[TASK 7t.4] Evaluate discovery and cost.** With the same full Bolo
  recording and image, generate using several increasing N values such as
  512, 4096 and 8000, bounded by available resources; report requested and
  actual counts, elapsed time, peak RSS, parsing versus downstream costs and
  generated results against equivalent trimmed-file runs. Compare
  distinct evidenced local options per entry/region, including signatures
  and provenance, and show which options first appear or remain missing at
  each prefix. Use existing inventory or a small opt-in summary if needed,
  not always-on instrumentation or a mandatory huge inventory dump. Report
  the smallest *tested* N covering the options seen in the chosen full
  recording, if established; a plateau is not proof of all possible
  gameplay options, and full-recording global evidence may include later
  observations. Do not assume option counts are monotonic without checking
  evidence filtering and body identity.
- **[TASK 7t.5] Document and integrate.** Document the option, count semantics,
  evidence limitations, output naming and interaction with multiple
  recordings in CLI help and relevant example documentation; use the full
  recording and limit in Phase 7s. Audit independent uses of `runtrim.py`
  before deciding whether to retain it for producing portable trimmed files
  or remove it. Do not delete the tool or existing user-owned recordings
  merely because the new option exists.

**Gate 7t:** Review prefix equivalence, error and multi-file semantics, actual
generation-count visibility, Bolo option discovery and measured time/RSS
before relying on the option in 7s. Explicitly report any full-file parsing
cost and evidence-coverage limitations.

### Phase 7s: repeatable decoded-example recordings and output

This workflow supports 7e and later replay gates; it may be implemented in
parallel with triage rather than waiting for the emitter or schema cleanup.
Start with Bolo and keep extension to other `decoded/` examples simple.
Do not overwrite committed or user-owned generated output or recordings.

- **[TASK 7s.1] Inventory the existing workflow.** Document the actual
  image, build tools, key/replay inputs, frame and instruction limits, ROM,
  disk/mapping and `--code-at` requirements for a reproducible Bolo run.
  Inspect `decoded/bolo/decompile.sh`, `tools/runtrim.py` and the existing
  EOS and Snake Byte instructions before choosing what to reuse. Distinguish
  `a2run --limit` from a generation count. Note missing or untracked inputs,
  image differences and whether the recording being compared actually came
  from the selected image and replay; never assume these are interchangeable.
- **[DECISION 7s.D] Choose the smallest reproducible interface.** Specify a
  script or equivalent using existing tools, with explicit build directory,
  image, replay input, collection limits, output directory and generator
  options. Support collecting a new full recording or deliberately reusing a
  supplied one, then generating C for requested leading-generation counts.
  Prefer the direct prefix option from 7t if approved; do not require a set of
  dependent trimmed JSON files. Use a collision-resistant naming convention
  identifying program, image/variant, scenario, full versus `first-N`, and
  backend. For example, `bolo-patched-gameplay-full.json` and
  `bolo-patched-gameplay-first-512-simple-c.c`; exact labels must come from
  explicit inputs, not guesses. Decide where outputs and a concise provenance
  record live; default to a disposable or user-selected directory, not the
  committed example sources.
- **[TASK 7s.2] Implement collection and provenance.** Reuse `a2run` for
  headless collection and expose the required parameters without a large
  configuration framework. Capture the precise commands, tool/build identity,
  image, replay, disk and code-at paths and hashes, relevant flags, frame and
  instruction limits, and exit status; distinguish collected versus supplied
  recordings. Do not copy private inputs into artifacts. Fail with an
  actionable message on missing or incompatible prerequisites, including
  external EOS disks where applicable. Write safely to new output paths and
  refuse existing destinations unless the user explicitly chooses overwrite;
  never implicitly replace committed recordings, handwritten C or replay
  baselines.
- **[TASK 7s.3] Select named prefixes.** Use the approved 7t CLI option to
  process requested Bolo prefixes, including 512, 4096 and 8000 where the
  full recording contains enough generations, without writing separate JSON
  files. If 7t is not approved or is unavailable, use `tools/runtrim.py` as
  an explicitly labeled fallback. Record the full source hash and requested
  and actual counts; do not name a shorter prefix `first-N`. Per-generation
  evidence must stay aligned. A trimmed or CLI-limited prefix that retains
  whole-recording `Branches`, `BranchTargets` and `FirstInstructions` is not
  a separately collected N-generation run and must not be described as having
  only prefix-time global evidence. Do not invent missing chronology.
- **[TASK 7s.4] Generate matching C.** Invoke the existing local-validity
  Simple C path using each matching image, full JSON and selected prefix
  (or the explicitly labeled trimmed-file fallback), code-at file and
  explicit options; derive the C name from the same run identity and backend.
  Propagate generation failures, keep diagnostics separate from C,
  and avoid leaving a failed or partial output with a success-shaped name.
  Capture exact command and status. Keep future IR-C support in the interface
  only where useful; do not imply IR-C generation switching already works.
- **[TASK 7s.5] Check repeatability and document use.** Run the workflow
  twice on the same bounded Bolo inputs in separate output directories and
  compare recording and C hashes, prefix counts, provenance and exit status. If
  outputs differ, identify the nondeterministic source and describe the
  strongest reproducibility actually achieved; compare semantic evidence and
  replay checkpoints where byte identity is not justified. Verify the
  unavailable-input and existing-output failures and the too-large prefix
  case. Document commands, naming, prefix limitations and cleanup in the
  relevant example README. Describe how to supply external inputs for EOS
  or add another example without changing existing canonical recordings;
  do not replace Snake Byte's historical oracle.

**Gate 7s:** Review the commands, attributable outputs, actual counts,
prefix-evidence caveat, overwrite safety and repeatability before relying on
the workflow for performance comparisons or replay claims.

### Phase 7r: finish the current generation-path replacement

After 7e triage, converge the existing opt-in generation paths before
integrating 7f. This is not the Phase 10 switch of ordinary Simple C to the
unified default. At the start of this phase, the CLI and emitter had separate
`--generation-aware` and `--generation-local-validity` paths, plus shadow
comparison machinery; the latter path still has known eligibility and
coverage gaps. The old generation-aware emitter was an incomplete learning
exercise, and its generated C is not a parity target. Favor the local path's
behavior and source shape; preserve useful lessons and shared functionality,
not legacy-only machinery or every experimental behavior. Do not silently
change CLI semantics or damage ordinary, collector or IR workflows.

**Removal priority (2026-12-05):** The legacy emitter will be removed; its
tests need not pass before removal. The local emitter is a work in progress:
require focused small regressions for the behavior retained or introduced,
including multiple recordings, but do not require successful Bolo or other
real-program replay. Record known real-program failures for follow-up after
legacy cleanup; do not make fixing them a removal or Gate 7r prerequisite.
Removing legacy code must not change the local path's existing failures:
preserve their failure stage, relevant diagnostics and failing PC or other
observable failure point, including for reproducible full-program examples.
Capture and compare baselines with identical inputs, flags and replay setup;
do not mask a changed failure by accepting any nonzero exit. Separately
identify and verify intentional local behavior changes required by the
multi-recording port, rather than attributing them to cleanup.

- **[TASK 7r.1] Inventory legacy-only and shared code.** Map actual
  option/action selection, inputs, output behavior and failures for both
  modes, including multi-recording support, ROM/mapping restrictions, `--code-at`, dynamic
  operands, continuation/overlap behavior and diagnostics. List emitters,
  helpers, write tracking, shadow instrumentation and tests as local/shared,
  legacy-only or comparison-only. Identify genuine independently used
  workflows and real-program evidence worth retaining, not a feature-parity
  checklist for the old emitter. Record current real-program replay failures
  and shortest reproducible inputs.
- **[DECISION 7r.D] Set the removal contract.** Select the minimal local-path
  fixes and focused regressions needed to remove legacy-only and comparison
  code. Use local-validity behavior and interpreter results as the primary
  reference, not byte-identical legacy output or legacy dispatch restrictions.
  Record intentional local behavior changes; removed development-only options
  need no special diagnostic and follow generic unknown-option handling.
  Separately protect ordinary and independently used workflows. Do not block
  removal merely to reproduce an inferior legacy
  source shape or unneeded experimental feature. Retain
  `--generation-local-validity` as the sole generation option; remove
  `--generation-aware` and the shadow option without compatibility aliases or
  special removed-option messages. Preserve standalone action selection and
  flag ordering where applicable. Keep the ordinary path and `--no-gen` semantics
  unchanged until Phase 10. Identify reference or shadow code to remove and
  a concrete exit criterion for anything temporarily retained. Multiple
  compatible `--run-data` recordings are a required supported workflow,
  not an optional legacy feature; their local-path port and verification
  below must pass before retiring the legacy implementation.
- **[TASK 7r.2] Address removal-critical local-path gaps.** In small slices,
  implement the independently required behavior and focused fixture coverage
  needed to remove the old emitter, using existing local machinery without a
  parallel view-model emitter. Apply relevant 7d continuation/evidence work
  only as needed for those requirements; defer real-program replay fixes until
  after removal. Solutions must generalize observed instruction patterns, not
  introduce opcode- or program-specific fixes. Compare focused generated
  behavior with `a2run` and report unsupported cases explicitly.
- **[TASK 7r.2a] Port multiple recordings to local generation.** Build on the
  resolved Phase 7a contract and shared loading, compatibility validation,
  independent per-file state reconstruction and provenance machinery. Accept
  repeated `--run-data` with `--generation-local-validity`; retain one-file
  behavior and the existing file-indexed `--generation-state` assembly
  workflow. Check startup registers and mapping for every input, warn that
  source-image identity is unverified, and report incompatible, malformed or
  insufficient inputs explicitly. Define and test how the local path's ROM
  and `--disk2-rom` options interact with multiple recordings, including
  old recordings with missing mapping metadata; do not silently assume a
  mapping or weaken compatibility checks.
- **[TASK 7r.2b] Preserve multi-run evidence in local dispatch.** Keep each
  file's ordered overlays and generation indices separate; never carry a
  state or invent a transition between recordings. Audit the local emitter's
  base-state, missing-block, continuation and body selection logic so
  compatible code and observed branch targets from every recording can
  contribute, including code absent from the first recording. Preserve
  source provenance, conflicting first observations, `--code-at` edges and
  exact-context deduplication. Retain the approved within-recording-only
  dynamic-operand evidence policy; do not infer runtime modification solely
  from differing initial operands across files. Ensure local validity does
  not fabricate unsupported combinations or accept unknown code, and
  diagnose cases that cannot be represented safely rather than dropping a
  recording's evidence or silently choosing the first.
- **[TASK 7r.2c] Verify the local multi-recording contract.** Adapt the
  meaningful Phase 7a regressions to the local path and add an independently
  collected, early-diverging fixture: compare each interpreter run with the
  corresponding execution of the merged generated program. Cover distinct
  observed code and branches, conflicting first observations, dynamic
  operands, partial overlays, `--code-at`, duplicated inputs, unknown
  variants, both file orders, one-file behavior and startup, mapping,
  malformed and legacy-recording failures. Check ROM/Disk II combinations
  and action ordering for the retained opt-in spelling; the legacy spelling
  is not retained. Confirm
  deterministic results for reversed inputs under the approved startup
  policy; record generation time/RSS and any explicitly unsupported cases.
  Do not use legacy generated C as the behavioral oracle.
- **[TASK 7r.3] Retire the older generation-aware implementation.** After
  the approved removal criteria and Tasks 7r.2a–7r.2c pass, route applicable
  opt-in invocations to the local implementation, remove obsolete emitter,
  selector, CLI branching and shadow/comparison code with no remaining
  supported consumer, and
  update help and directly affected documentation. Remove or adapt tests
  that exercise only the legacy emitter or old-versus-new comparison; port
  tests of required behavior to the local path. Separate focused local tests
  from legacy-only checks in `generation-switch-test.sh` and its test runner
  as needed, so legacy failures cannot prevent local validation. Preserve required write
  tracking, diagnostics, debug/probes and shared helpers. Historical output
  or a revision can be consulted for lessons without retaining a second
  production emitter.
- **[TASK 7r.4] Verify and review.** Exercise the approved CLI/workflow
  matrix, focused local regressions and ordinary no-option behavior. Report
  known real-program failures and generation time/RSS; successful real-program
  replay is not required for removal. Before removing shared legacy code,
  capture local-path failure baselines for failing focused fixtures and
  reproducible full-program examples, including exact commands, input
  identity, failure stage, diagnostics, failure point and relevant observable
  state or side effects where available. Repeat the same
  cases after removal and investigate any difference, including an earlier
  failure, changed error, or unexpected success; record unavailable inputs
  or resource limitations explicitly. Compare any intended multi-recording
  changes separately from removal-only changes. Confirm the retained
  `--generation-local-validity` option selects the local implementation and
  `--generation-aware` follows generic unknown-option handling. Inventory any remaining
  temporary machinery and its owner/removal condition.

- **[TASK 7r.5] Audit run-data producers and consumers.** Starting with
  `DebugState6502` collection/serialization and `RuntimeData` loading, trace
  every generation-related field and subfield through the emulator, loader,
  disassembly, local validity, IR/IR-C, diagnostics, trim tools, tests and
  example workflows. Make a field-level keep/remove/uncertain table with
  cited producers, consumers and purpose; include collection-time in-memory
  state and costs, not just serialized JSON size. Distinguish unused today
  from needed for future evidence: for example, the newer executed-variant
  records were introduced to preserve intermediate execution evidence when
  same-value saves are suppressed, so lack of a current code-generation
  consumer alone does not establish that they are disposable.
- **[DECISION 7r.D2] Choose safe schema cleanup.** For fields proven to
  serve only the removed legacy or comparison paths, decide whether to stop
  collecting/serializing them and remove corresponding loader/processing
  code. Preserve evidence needed for local dispatch, collector correctness,
  recorded variants, mapping, branches, dynamic operands, future IR-C and
  independently used tools. Specify treatment of existing committed and old
  recordings, optional/versioned fields, malformed or unsupported versions,
  missing information and diagnostics. Do not silently substitute defaults,
  discard useful evidence, or require users to recollect old inputs without
  an explicitly documented compatibility decision.
- **[TASK 7r.6] Remove proven legacy-only data end to end.** For each approved
  field or subfield, remove its collector bookkeeping and JSON serialization,
  then remove obsolete loading and processing, and update any affected
  `runtrim.py`, tests and documentation. If old recordings are still
  supported, either accept the legacy field under the approved compatibility
  policy or migrate it explicitly; ensure retained consumers still receive
  equivalent evidence. Make no schema removal for entries marked uncertain;
  document them and a concrete follow-up.
- **[TASK 7r.7] Verify collection and loading.** Collect a bounded real
  example and run focused collector/loader regressions on fresh and existing
  recordings, including missing/malformed versioned evidence as applicable.
  Compare the retained instruction, branch, operand and mapping evidence
  and local generated behavior against the pre-cleanup baseline; verify
  headless `a2emu`/`a2run` parity where supported. Report removed fields and
  before/after recording size and collection/generation costs. If no
  legacy-only data is proven removable, report that result rather than
  removing a field speculatively.
- **[TASK 7r.8] Prepare the history-based code review.** Verify that
  `0a0040adf40c8b149d0e766f4a770d7f704e43f0` is an ancestor of the review
  revision; record the revision, worktree status and baseline. Inventory
  repository-wide tracked changes since that commit, including staged and
  unstaged changes, and use commit history where a net diff hides moved,
  rewritten or subsequently repurposed additions. Identify relevant
  untracked task files separately without modifying unrelated user files.
  Include code, generated-runtime helpers, tests, data structures and
  run-data JSON fields, collection, serialization, loading and processing;
  do not restrict the review to the current cleanup diff or one source file.
- **[TASK 7r.9] Review retained generation-related additions.** Conduct a
  code review of the inventory, tracing each relevant addition to its
  current producers, consumers and purpose. Classify it as removed,
  necessary for local validity, necessary for an independently supported
  workflow, comparison/legacy-only, or unresolved. Specifically inspect
  whole-state selection, shadow/comparison hooks, candidate and validity
  data structures, and the 7r.5 run-data field audit. For each retained item
  cite the current use and explain why it is needed; mere presence in a
  legacy test or hypothetical future use is not sufficient. Record findings,
  their evidence and disposition in this plan. Do not remove shared
  functionality or unrelated changes simply because they were added after
  the baseline.
- **[TASK 7r.10] Resolve review findings and recheck.** Remove identified
  legacy-only or comparison-only code and data end to end; retain and
  document independently justified functionality. Re-run the affected local
  generation, collector/loader and ordinary-workflow checks; use focused
  interpreter comparisons, not successful real-program replay, as a gate.
  Re-review the resulting
  changes against the inventory and record resolved findings and any
  remaining blockers. Preserve old-recording compatibility according to
  7r.D2; do not treat legacy generated C as an oracle.

**Gate 7r:** Review focused local-path behavior, removal of
legacy/comparison code, schema audit, the completed baseline-to-current code
review and any explicit compatibility changes before 7f. Require verified
multi-recording support through the local implementation before removing the
legacy emitter or completing the gate. Neither passing legacy-emitter tests
nor successful real-program replay is required; track the latter for work
after removal. Require the documented before/after local failure comparisons,
including reproducible full-program examples, to show cleanup did not alter
their failures. Require dispositions
for review findings and reasons for retained generation-related additions;
unresolved legacy-only code or data blocks completion. Legacy output
equivalence is not a gate. If a genuinely required independent workflow is
blocked, report and resolve that specific blocker rather than carrying several
parallel generation emitters forward.

**Initial progress 7r (2026-12-05; incomplete):** At revision
`561e25a07f7a24e602bc8d1834ebfef5fcf890ae`, the review baseline
`0a0040adf40c8b149d0e766f4a770d7f704e43f0` is an ancestor. The committed
baseline-to-HEAD diff has 106 changed paths; five tracked files also had
unstaged changes before this work, including this plan. There are also
untracked Bolo recordings, generated C, profiling files and other user files.
The history-based review and field-level run-data audit remain outstanding.

The two CLI flags currently each select Simple C when encountered, and a
later output flag can override that action and provoke a diagnostic.
`--generation-aware` alone supports multiple recordings and rejects `--rom`;
`--generation-local-validity` supports ROM and explicit legacy Disk II
mapping, but rejects multiple recordings. Both use shared state materialization
and `SimpleCGenerationPlan::buildCandidateInventory`; the local emitter uses
`SemanticInventoryBuilder`, `LocalValidityUnits` and the local write hooks.
The legacy emitter and `LocalValidityShadow` remain in use by the legacy and
comparison paths respectively. Neither path has been retired, and no schema
field has been removed. The local path's dependence on legacy candidate
construction needs review before removal.

A ROM-only local recording previously failed in shared candidate construction
with `--generation-aware found no low-memory code to emit`, even though the
local emitter supports input ROM. Local generation now accepts materialized
ROM code without low-memory instructions; the legacy restriction remains
unchanged. A fresh ROM-only recording, generated program and interpreter
agree on the `$0200` result. A regression was added to the existing generation
suite, but that suite currently fails earlier: the same-block continuation at
`$0305` has only the observed `$A2` body after evidence filtering, whereas the
test expects both `$A9` and `$A2` and a complete emitted continuation. This
needs a sound continuation/evidence disposition for the focused local test,
not an assertion changed solely to make the suite pass. Legacy-only failures
are not a prerequisite for removal.
Local-validity index, semantic-body, disassembly reuse, state canonicalization
and local-validity reference tests pass; the ordinary `trees` optimized IR
baseline also matches.

For the existing untracked patched-Bolo first-512 recording, local generation
with the patched image and code-at file took 1.22 seconds and 218,880 KiB peak
RSS, emitting 1,326,366 bytes of C and 7,998,527 bytes of diagnostics (single
run). A 7500-frame generated replay with the available key file fails at
`Invalid local code at $9E17`, after 729 frame hashes, consistent with the
previously documented missing RTS evidence in this prefix. An interpreter
run completed 7500 frames, but its frame hashes differ from the first frame;
the recording's startup state and interpreter invocation have not been
established as equivalent, so this is not a valid parity comparison. Follow up
on the real-program replay and compatible comparison setup after legacy
removal. Before Gate 7r, complete the focused local regression disposition,
multi-recording support, and removal/schema/history reviews.

**Progress 7r — collector tracking cleanup (2026-12-05):** The
baseline-to-HEAD history introduced `GenerationMemoryTracking` in `b45d23d`.
Its append/copy and multi-entry operations have no production caller; only
the container's own test used them. Collection always used entry zero
(`DebugState6502::observeWrite`, `collectData`, and `saveGeneration` in
`lib/cpuemu/DebugState6502.cpp`). Removed the unused container and its
container-only test, retaining the same three bitsets and their reset,
write, execution and save behavior. The collector reset and generation
tracking tests remain. This removes no serialized field and is not a
completed field audit or approval to discard execution evidence.

The collector and instruction-variant tests pass. A bounded collection using
`build/tools/a2run/a2run decoded/bolo/bolo-patched.b33 --frames=150 --collect
--limit=20 --out=...` produced byte-identical 284,783-byte JSON before and
after; single-run measurements were 0.00 s / 6,220 KiB and 0.01 s / 6,220
KiB respectively. The post-change headless `a2emu` recording matched
`a2run` byte-for-byte. Focused local-validity index, semantic-body,
disassembly reuse, state canonicalization and local-validity reference tests
also pass.

For the first-512 Bolo local failure baseline, the patched image, recording,
code-at file and key file SHA-256 values were respectively
`7e69229b4fc6474a22abfa5cbc3d4c362c8622171fde81947af50264db0041f5`,
`aa7cd77f4dd96fcab75828d483c2e5b863199653cf08daaa5a70bdd4d3fa63fa`,
`4a360f3d133104afd7822a5b4f2ec1cbb2a630ba5c4f2b6a350865238402c159` and
`111b6334277b4d993600f6efabfa06a2c23f84d1c119e23a4bdc2b156f0dc9e2`.
Before and after this cleanup, the same local generation command produced
byte-identical C and diagnostics; replay after cleanup still exits with
`Invalid local code at $9E17` after 729 frame hashes. This comparison covers
only this cleanup slice, not the remaining emitter removal.

At this point multiple recordings were still rejected by the local CLI. The existing shared
per-source reconstruction is not sufficient by itself: local dispatch uses
the first representative as its base and currently rejects missing or
differently sized base blocks. Porting must address that behavior and its
evidence/validity consequences before routing multiple inputs to the local
emitter; do not simply remove the CLI rejection. Tasks 7r.2a–7r.2c and the
legacy-emitter, shadow and schema reviews remain open.

**Progress 7r.1 — generation-path inventory (2026-12-05):** The following
classifications describe the implementation before the multi-recording work
below, not a feature-parity
requirement for legacy output.

| Area | Current use and disposition |
|---|---|
| CLI/actions | [`apple2tc.cpp`](../../tools/apple2tc/apple2tc.cpp) makes either generation flag select Simple C at its position in the argument list. A later output action causes the corresponding generation-mode validation to fail. Both require run data and reject `--no-gen`, `--language-card`, `--generation-state`, and `--inline-str`; the local flag also rejects the legacy flag and shadow. Ordinary Simple C, `--no-gen`, IR and file-indexed assembly selection are separate workflows to retain. |
| Inputs and mapping | The legacy flag accepts multiple independently reconstructed recordings but rejects input ROM; local accepts one recording and ROM up to `$3000` bytes. Local requires recorded `Disk2Mounted` or `--disk2-rom=present|absent`, rejects a conflicting override, checks recorded ROM instructions against the input, and only supports the input ROM and selected Disk II ROM in upper memory. Legacy uses its existing low-memory restrictions and rejects upper-memory writes. Neither currently accepts the language card in these modes. |
| Multiple runs | `RunDataCache`, `validateRunDataStartup`, `Disas::findGenerationStateRepresentatives` and the shared state-building loop are shared infrastructure. Paths are sorted for code generation; startup registers and mapping must agree, and absent image identity produces a warning. The local CLI rejects multiple recordings before this loop; lifting that check alone is unsafe because its base-block and body selection assume one representative baseline. Preserve separate histories, source evidence and the Phase 7a compatibility policy while porting. |
| `--code-at` and branches | [`Disas::applyCodeAt`](../../tools/apple2tc/Disas.cpp) adds asserted edges to a per-disassembly branch overlay, seeds targets and validates origins/targets. The same edges are installed on each generated state. Preserve this shared facility, recorded branch targets and dynamic JMP/JSR behavior; do not rely on the legacy report alone as proof that local multi-run execution reaches all targets. |
| Candidate construction | `SimpleCGenerationPlan::buildCandidateInventory` in [`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp) is currently shared: it decodes states, gathers dynamic operands, constructs opcode-site data, signatures and representative states. The local path consumes its dynamic operands and representatives, even though several intermediate structures were designed for the legacy emitter. Audit each dependency before extracting or deleting it; merely removing legacy selector methods does not make the entire constructor disposable. |
| Local emitter | `emitLocal`, `SemanticInventoryBuilder`, `LocalValidityUnits`, `LocalValidityIndex` and [`local-validity.h`](../../include/apple2tc/local-validity.h) build local signatures and write-maintained cached resolution. The generated runtime hooks in [`system-inc.h`](../../include/apple2tc/system-inc.h) are required for writes, including stack writes. Local unsupported layouts emit a runtime `Unsupported local generation` case; nonmatching tracked code reports `Invalid local code`; unknown PCs report `Unknown code address`. Keep these fail-closed paths and single-recording failure baselines during cleanup. |
| Local eligibility | The current local emitter compares entries to its first representative, limits an eligible entry to one or two signatures, checks instruction layouts, overlap context and suffix writes, and only uses its restricted continuation fallback when the evidence and layout qualify. `--semantic-inventory` on the local path reports local continuation units. Keep behavior during removal; broaden it only in separately tested, intentional work, including what the multi-run port requires. |
| Legacy selection | `printSimpleCGenerations`, `ValidityMetadata`, the whole-state/per-PC mismatch tables, legacy write-event tracking, generation match helpers, generated `run_generation` dispatch and legacy semantic report serve the old emitter. Remove once local multi-run requirements pass; retain shared dynamic operand discovery, instruction printing, cycles, probes and other helpers that the local or ordinary paths actually use. |
| Comparison instrumentation | `LocalValidityShadow.cpp`, `--local-validity-shadow`, the `APPLE2TC_LOCAL_VALIDITY_SHADOW` hooks and shadow-only drivers exist for the old emitter's comparison. Remove without a special removed-option diagnostic; it follows generic unknown-option handling. The `local-validity-benchmark` currently combines shadow-source-size checks with independent local index/write workloads: adapt the independently useful measurements to the retained local path rather than keeping shadow production code for the benchmark. |
| Tests | [`generation-switch-test.sh`](../../tests/generation-switch-test.sh) mixes legacy, shadow, local, interpreter, loader and ordinary checks, so its early legacy or stale local failures currently hide later focused tests. Remove legacy/comparison-only assertions and drivers, retain or isolate tests for required local and independent workflows, and keep the collector, canonicalization, disassembly reuse, semantic-body, local validity and index tests. The retained opt-in spelling must exercise the local implementation. |

**Decision 7r.D — removal contract (updated 2026-12-05):** The initial
decision retained both generation spellings and requested a special
`--local-validity-shadow` diagnostic. The user later clarified these options
were iterative-development artifacts, not released interfaces.
`--generation-local-validity` is the sole supported generation option;
`--generation-aware` is removed from parsing and help, and
`--local-validity-shadow` follows generic unknown-option handling. No
compatibility alias or removed-feature message is required. Repeated run-data,
ROM and explicit Disk II mapping follow the local multi-recording contract;
`--no-gen` and ordinary output behavior remain unchanged. Do not preserve
legacy source shape or require legacy-only tests to pass. The benchmark's
shadow source-rendering dependency is temporary: migrate or remove that
comparison-only measurement when shadow is removed.

**Shortest focused failure:** Assemble `tests/generation-same-block.s` with
`a6502`, collect that binary using `a2run --collect --limit=20 --frames=150`,
then generate with `--generation-local-validity --run-data=...`. Compiling the
result with `generation-switch-driver.c` and running it currently exits 1
with `Unsupported local generation at $0300`; generation reports
`Unsupported memory write to suffix at $0300`. Its continuation inventory
contains the observed `$A2` body, but also reports unmaterialized `$A9`;
the current mixed suite expects the old two-body continuation and fails
before later tests execute. This is a local failure baseline, not a reason to
repair the continuation before removal. Preserve its failure unless a
separately justified change deliberately addresses it. The bounded first-512
Bolo failure and its input identities are recorded above.

**Progress 7r.2a–7r.2c — multi-recording port (paused, 2026-12-05):**
The local CLI now accepts repeated recordings, sorts paths for deterministic
state construction, deduplicates repeated identical paths, validates startup
registers and mapping across inputs, and checks ROM observations from every
file. Different recordings are reconstructed independently. Multiple-source
local inventory includes every materialized state; missing low-memory base
entries use guarded recorded bodies. Equivalent signatures are deduplicated
only when their opcode templates, contexts, entry contracts and constraints
match. An unmaterialized first observation is explicitly diagnosed and its
entry fails closed; representing that observation safely remains future work.
The existing strict mapping policy rejects mixed recordings with and without
`Disk2Mounted`, even with an override; two legacy recordings both missing it
require an explicit override. Source-image identity remains unverified and is
warned about.

Before the latest ROM work, `bash tests/generation-local-multi-test.sh build`
passed focused cases for independently collected diverging RAM paths and
opcode alternatives, reversed inputs, duplicate paths, interpreter RAM and
register comparisons, unknown code, `--code-at`, file-indexed assembly,
startup/mapping/version failures, legacy recordings, Disk II mapping, ROM-only
input, and within-recording dynamic operands. Synthetic first-observation and
partial-overlay cases verified distinct materialized operand contexts and
rejected mixed combinations; a conflicting observation without a matching
materialized state was rejected rather than silently discarded. These tests
are now included in `tests/run-tests.sh`. A single small two-recording
generation measurement was 0.01 s / 7,136 KiB peak RSS.

The prior keyboard-driven ROM fixture failed during collection because the
Apple II startup carriage return remained latched. That fixture was removed.
The replacement fixture consumes the initial key, waits for distinct scheduled
keys, and collects two compatible ROM recordings; the second-only `$F030`
entry is asserted absent from the first recording and present in generated
output. Both generated paths match their interpreter snapshots, and reversing
recording order produces byte-identical C.

Focused local-validity index, semantic-body, disassembly reuse, state
canonicalization, local-validity reference and collector tests passed before
the ROM slice. A fresh single-recording Bolo generation before that slice
produced 1,326,366 bytes of C (SHA-256
`4cc262fe2c098a2639b2ffa6a8b8a0aca7c22180637e4de7958b3ec79b9068ca`);
replay with the recorded first-512 inputs and 7500 frames still exited at
`Invalid local code at $9E17` after 729 frame hashes. This is not a
before/after comparison for eventual legacy removal. The same-block baseline
above also remains to be rechecked after cleanup.

**Progress 7r.2b–7r.2c — multi-recording verification:** The dedicated
`tests/generation-local-multi-test.sh` regression covers independently
collected RAM paths, distinct opcode bodies, unknown code, dynamic operands,
partial overlays, `--code-at`, duplicated inputs, input order, compatibility
errors, old recordings, ROM/Disk II settings, and file-indexed assembly. The
new ROM case additionally proves that code absent from the first recording is
contributed by the second and remains deterministic in either input order.
The focused suite passes. Multi-recording port tasks 7r.2a–7r.2c are complete;
known unsupported cases remain fail-closed and are retained in the test.

**Progress 7r.3–7r.4 — emitter retirement and failure comparison:** The
generation-aware emitter, its selector/report helpers and generation write
event tracking are removed. `--generation-local-validity` is the sole
generation option; `--generation-aware` is absent from help and parsing.
`--local-validity-shadow` has no special parser or removed-feature message and
uses generic unknown-option handling. Ordinary Simple C and `--no-gen` are
unchanged. The shadow module, generated hooks, shadow-only benchmark rendering
and mixed legacy test suite were removed. The benchmark retains local
index/write workloads, and `tests/run-tests.sh` runs focused local regressions.

`ninja -C build` and `bash tests/generation-local-multi-test.sh build` pass.
The focused benchmark passes. A full test invocation from `tests/` ran through
the other regressions but stopped at `FAIL: a2mcp transcript reboot differs
from its baseline`; this failure was not compared against the review baseline.
The same-block local failure still exits 1 with `Unsupported local generation
at $0300`. For the patched Bolo first-512 inputs, post-cleanup generated C
(`4cc262fe2c098a2639b2ffa6a8b8a0aca7c22180637e4de7958b3ec79b9068ca`) and
diagnostics (`aaa3757c3bb4e9994bbf6a504b834c0f3a93e2d74a078491b092c8bcf02eaead`)
match the stored pre-cleanup artifacts byte-for-byte. Replay still exits 1 at
`Invalid local code at $9E17` after 729 frame hashes; all 729 hashes match the
stored baseline exactly. Input identities are the patched image
`7e69229b4fc6474a22abfa5cbc3d4c362c8622171fde81947af50264db0041f5`,
first-512 recording
`aa7cd77f4dd96fcab75828d483c2e5b863199653cf08daaa5a70bdd4d3fa63fa`,
code-at file
`4a360f3d133104afd7822a5b4f2ec1cbb2a630ba5c4f2b6a350865238402c159`,
and key file
`111b6334277b4d993600f6efabfa06a2c23f84d1c119e23a4bdc2b156f0dc9e2`.

**Progress 7r.5 — run-data field audit:** The current collector writes the
following generation-related root fields. None is proven to exist only for
the removed emitter or shadow comparison:

| Field | Producer and in-memory state | Loader and consumers | Disposition |
|---|---|---|---|
| `generations[].regs`, `generations[].code[]` (`addr`, `bytes`) | `DebugState6502::Generation` stores each boundary's registers and saved executed-code segments; `saveGeneration` snapshots the tracked bytes. The serializer writes both. | `RuntimeData::load` requires the array and each entry; `Disas::materializeGenerationState` and `findGenerationStateRepresentatives` apply the segments. `getStartRegs` uses `generations[0].regs` only as a fallback when `BaseStats` is absent; later boundary registers currently have no production reader after emitter removal. | Keep the code history; keep register fields for recording compatibility and metadata. No schema change. |
| `BaseStats` (`limit`, `startRegs`, decimal and stack flags) | Collected globally for each recording and serialized with the run data. | `RuntimeData::load` reads every subfield. `getStartRegs` and the generated prologue use `startRegs`; `GenIR` uses `decimalSet` to select ADC/SBC lowering. `limit`, `decimalADC`, `decimalSBC`, `stackOverflow` and `stackUnderflow` have no current internal reader. | Keep: the object is shared with IR/runtime-data workflows, and unused statistics are not evidence of legacy-only purpose. |
| `FirstInstructions` (`pc`, three bytes, optional `operandChanged`) | `collectData` records the first bytes per executed PC and updates the operand-change flag; serialization preserves the stable positional form. | `RuntimeData::load` accepts old four-element entries and warns that operand-change evidence is absent; the fifth boolean is validated when present. `Disas`, `SemanticInventoryBuilder` and local emission use observations for seeding code, validating evidence, and discovering alternatives. | Keep. Four-element legacy entries remain accepted with the existing warning. |
| `GenerationInstructionEvidence` (`version`, `totals`, `generations[].{generation,sites[]}`, per-site opcode/operand categories and sample) | `collectData` retains counts and the first execution sample per changed PC/category in each generation. The maps are part of each in-memory `Generation`; serialization is version 1. | The local-generation loader parses this optional section. `parseInstructionEvidence` validates first bytes and records executed opcode alternatives and dynamic operand offsets consumed by `SemanticInventoryBuilder`. Sample registers, cycle/index details and `totals` are not needed by the current local builder; `runtrim.py` recomputes totals. | Keep; it directly supplies local-validity evidence. Optional when absent; malformed or unsupported versions fail explicitly. |
| `ExecutedInstructionVariants` (`version`, per-generation sites, bytes/count/index/cycles/registers/branch targets) | `collectData` records actual changed instruction variants when executed, with a sample and variant-specific branch targets; this preserves intermediate evidence even when a redundant save is suppressed. Serialization is version 1. | `RuntimeData::load` strictly validates and stores it, but no current production consumer reads the stored variants. `tests/cpuemu/generation-tracking-test.cpp` verifies the evidence, and `runtrim.py` trims it by generation. | Keep conservatively. Its richer execution evidence is not established as legacy-only; lack of a current reader alone is insufficient reason to discard it. |
| `BranchTargets`, `Branches` | The collector records executed branch/RTS destinations and branch-origin mappings; saved segment starts are also inserted into `BranchTargets`. Both are serialized. | `RuntimeData::load` reconstructs them; `Disas` seeds blocks and recovers dynamic destinations, and `GenIR` uses origin-indexed targets for IR control flow. | Keep. `BranchTargets` is not an edge list; use `Branches` for origin/target relationships. |
| `Disk2Mounted` | The emulator records whether either Disk II drive was mounted; serialized only when known. | `RuntimeData::load` validates it; multi-recording compatibility and local-generation mapping selection use it; generated Simple C sets the selected mapping. Old recordings without it remain supported only with an explicit `--disk2-rom` override. | Keep; required to preserve mapping and fail-closed compatibility. |
| `LanguageCardStart` | The emulator captures language-card banks/ROM, prior I/O address and a 48-KiB main-RAM snapshot at collection start. | Loader validates the snapshot; CLI compatibility checks compare mapping; `Disas` and Simple C use it to reconstruct and initialize language-card state. | Keep; independently supported language-card workflows use it. |

Primary references: [`DebugState6502.h`](../../include/apple2tc/DebugState6502.h#L185),
[`DebugState6502.cpp`](../../lib/cpuemu/DebugState6502.cpp#L304),
[`DebugState6502Serialize.cpp`](../../lib/cpuemu/DebugState6502Serialize.cpp#L37),
[`RuntimeData.cpp`](../../tools/apple2tc/RuntimeData.cpp#L84),
[`SemanticBody.cpp`](../../tools/apple2tc/SemanticBody.cpp#L20),
[`Disas.cpp`](../../tools/apple2tc/Disas.cpp#L555),
[`GenIR.cpp`](../../tools/apple2tc/GenIR.cpp#L220),
[`PrintSimpleC.cpp`](../../tools/apple2tc/PrintSimpleC.cpp#L180),
[`runtrim.py`](../../tools/runtrim.py#L15), and
[`generation-tracking-test.cpp`](../../tests/cpuemu/generation-tracking-test.cpp#L80).

Collection-time state is not limited to serialized JSON: each collector holds
three 65,536-bit write/execution bitsets (8 KiB each), a first-instruction map,
branch sets, saved segment byte vectors, and per-generation ordered maps for
instruction evidence and executed variants. The language-card snapshot adds
48 KiB of main RAM when enabled. Evidence stores one detailed sample per
category/variant plus execution counters and branch targets, rather than one
sample per execution. The bounded collector comparison already recorded above
produced byte-identical 284,783-byte JSON before/after collector bookkeeping
cleanup, at 0.01 s / 6,220 KiB after cleanup.

**Decision 7r.D2 — schema disposition:** No field or subfield is proven to
serve only the removed emitter or comparison hooks, so no collection,
serialization, loader or trim field is removed in 7r.6. Existing recordings
remain compatible: `generations` is required; `BaseStats`, mapping fields,
first-instruction and versioned execution-evidence sections retain their
current optional/strictness rules. `FirstInstructions` still accepts the old
four-value form with a warning; absent evidence sections remain valid; present
versioned evidence must be version 1 and malformed data fails. `Disk2Mounted`
absence continues to require the explicit local-generation override.
`runtrim.py` keeps all static root evidence, trims generation-indexed arrays
and recomputes evidence totals. No migration or recollection is required.

**Progress 7r.6–7r.7 — no schema removal; collection/loading verification:**
`generation-tracking-test` passes its fresh collection checks for versioned
evidence, per-generation variants, branch targets and redundant-save cases.
The multi-recording regression now checks rejection of malformed versions,
acceptance of old recordings without the optional evidence fields, and
`runtrim.py` preservation/trimming behavior. It also compares independently
collected generated executions to interpreter RAM/register state. Focused
canonicalization, disassembly reuse, semantic-body, local-validity reference
and index tests pass; headless `a2emu` and `a2run` produce matching hashes.
No run-data schema fields were removed, so there is no before/after recording
size delta to report. Post-cleanup first-512 Bolo generation took 1.16 s /
192,844 KiB peak RSS and emitted 1,326,366 bytes of C plus 7,998,497 bytes of
diagnostics; these outputs match the stored pre-cleanup artifacts byte for
byte. Bolo replay retains the same known failure and frame hashes.

**Next in order:** proceed to Tasks 7r.8–7r.10: verify the baseline ancestry
and worktree inventory, review retained additions across history, resolve
findings and recheck. The full suite's a2mcp transcript failure still needs
baseline disposition; do not mark Gate 7r complete until the history review
and this test-suite failure are resolved or documented.

**Progress 7r.8–7r.10 — baseline review and recheck (2026-12-05):** The
review baseline `0a0040adf40c8b149d0e766f4a770d7f704e43f0` is an ancestor of
review revision `561e25a07f7a24e602bc8d1834ebfef5fcf890ae`. The committed
baseline-to-revision inventory contains 106 changed paths across the
generation plans, emulator/collector, run-data processing, local validity,
tests and unrelated project work. At review, the worktree had no staged
paths, 49 unstaged tracked paths and 35 untracked paths, including unrelated
user recordings and generated artifacts; those files were not reverted or
included in the generation review. Commit history was checked in addition to
the net diff, including the original generation-state/emitter work,
canonicalization, dynamic-target handling and multi-run changes.

| Retained or removed item | Review finding and disposition |
|---|---|
| Old generation-aware emitter, whole-state/per-PC selectors, legacy validity metadata, write-event dispatch and semantic report | Removed. No `run_generation`, `ValidityMetadata`, old mismatch-selector or legacy write-event identifiers remain in production. `--generation-aware` is not retained as an alias; `--local-validity-shadow` has no special diagnostic. |
| Local candidate inventory, semantic bodies, local validity units/index and runtime write hooks | Retained for the local emitter. `printSimpleCLocalValidity` consumes `SemanticInventoryBuilder`, `buildLocalValidityUnits` and `buildLocalValidityIndex`; `system-inc.h` initializes tracking and calls the local write hook for RAM writes. Multi-recording, local index/reference, semantic-body, and unknown-code regressions exercise this path. |
| Generation-state materialization, source provenance and representative canonicalization | Retained for local multi-recording and the separate file-indexed `--generation-state` assembly workflow. The focused multi-recording script compares one-file assembly with each selected file/generation, and canonicalization tests cumulative overlays, restored aliases and collision-safe equality. |
| `GenerationMemoryTracking` and opcode-site evidence helpers | Removed after the production-call audit found no consumer beyond entry-zero collection and test-only opcode-site assertions. The collector retains its existing write/execution tracking behavior; `CodeByteObservation`, `OpcodeSiteEvidence`, `collectOpcodeSiteEvidence` and `OpcodeSite.h` have no remaining references. |
| Shadow comparison module, hooks, benchmark rendering, helper and shadow-state driver | Removed. Independent local index/write benchmark workloads and local write tracking remain. The `local-validity-shadow-check.h` and shadow-state assertions were retired; `generation-shadow-writes.s` was restored separately as a functional self-modifying-code fixture, not as a shadow-comparison test. |
| Run-data fields | No field is proven legacy-only. Keep/remove decisions and producers/consumers remain as recorded in 7r.5–7r.D2; in particular, retain `ExecutedInstructionVariants` conservatively despite the absence of a current production reader. |
| Historical generation assembly fixtures | Keep as source artifacts referenced by the historical design/implementation records; they do not build into production. The active suite uses the multi-recording fixtures, the same-block failure fixture, and selected local-validity behavior fixtures. |

The previously run focused regressions passed after the review cleanup:
`ninja -C build`,
`bash tests/generation-local-multi-test.sh build`, canonicalization,
disassembly reuse, local-validity index/reference, semantic-body, collector
and instruction-variant tests, and the local index/write benchmark. The
multi-recording script also verifies the unchanged same-block failure at
`$0300`. `cd tests && ./run-tests.sh ../build` reaches
the pre-existing `a2mcp transcript reboot differs from its baseline` failure.
To disposition it, the same reboot transcript command was run from a clean
worktree at the review baseline and from the current revision: both fail
against `tests/mcp/reboot.expected` at the same transcript stage (after
response 2). The baseline run produces 4,041 lines / 158,362 bytes and the
current run 4,040 lines / 158,359 bytes; their IO diagnostics differ, but
neither result is caused by the generation cleanup. The expected transcript
contains four JSON responses and no diagnostic stream. No a2mcp or unrelated
host changes were made to conceal this existing failure.

The review found no other retained production path serving only the retired
emitter or shadow comparator. The data-field audit remains intentionally
conservative: unconsumed execution variants are not removed speculatively.

**Progress 7r — ported local behavior comparisons (2026-12-05):** The legacy
`generation-switch-test.sh` had observable local-validity cases mixed with
legacy-emitter and implementation-shape assertions. The new
`tests/generation-local-behavior-test.py`, added to `tests/run-tests.sh`,
compares local generated execution against `a2run` RAM, registers, filtered
instruction traces, probes and cycle totals using the historical yield/probe
driver. The trace comparison starts at `$0300`, filters to emitted cycle
markers, and compensates generated cycles; terminal-suffix parity passes.
`tests/generation-local-multi-test.sh` continues to pass its multi-recording
interpreter comparisons.
The built CLI help lists only `--generation-local-validity`; probes of
`--generation-aware` and `--local-validity-shadow` return generic usage
output without a special removed-feature diagnostic.

The focused behavior test intentionally remains main-runner-failing while
these expected-success behaviors are broken. The exact command
`cd tests && python3 generation-local-behavior-test.py ../build` reports:

| Fixture | Observed mismatch |
|---|---|
| unrelated store | Generated replay fails with `Unsupported local generation at $0300`. |
| indirect store | Generated replay fails with `Unsupported local generation at $0300`. |
| indexed store | Generated replay fails with `Unsupported local generation at $0320`. |
| timing | Generated replay fails with `Unsupported local generation at $0320`. |
| overlay | Interpreter emits five probes; generated execution emits four and omits `$030A`, at cycle budgets 1 and 1000. RAM, registers and normalized instruction traces otherwise match. |
| site control flow | At both budgets, RAM `$0200..$0201` is `8c11` in the interpreter and `ff11` in generated execution; X is `9D` versus `F8`. The default RTS/STA driver assertion and the patched RTS driver assertion also fail. |
| terminal suffix | RAM, registers, normalized instruction trace, probes and compensated cycle totals match the interpreter. |

`ninja -C build` and `bash tests/generation-local-multi-test.sh build` pass.
`cd tests && ./run-tests.sh ../build` now reaches the new behavior test and
stops on the listed parity failures, before the previously documented
`a2mcp` transcript failure. No production behavior was changed to address
these findings. Add the following to future local-validity behavior work,
not as Phase 7r cleanup fixes:

- Make unrelated and indirect stores at `$0300` executable without the
  unsupported-generation failure.
- Make indexed-store and timing fixtures at `$0320` execute with interpreter
  parity.
- Preserve the `$030A` probe in overlay dispatch.
- Correct RTS/STA site-control-flow execution and compare RAM, registers,
  probes and cycles with the interpreter.

The new comparison suite ports the relevant observable behaviors; source
shape checks, legacy generation selectors and shadow-comparison assertions
remain intentionally retired.

The deleted `generation-shadow-writes.s` fixture was restored because it
exercises three useful 6502 self-modifying write forms against executable
bytes at `$0340`: read-modify-write (`INC`), indirect `STA`, and indexed
`STA`. It is now run by the existing local-validity behavior harness and
compared with interpreter RAM and registers; its case passes. The old
`local-validity-writes-driver.c` shadow-state checks and shadow helper were
not restored because they assert removed implementation internals. No new
assembly scenario or dedicated driver was added. The deleted unknown-opcode
driver was not restored because the active multi-recording regression
already exercises fail-closed handling for unknown code.

No other deleted driver was restored as part of this fixture port. The
behavior harness run after this port still reports the previously documented
failures for unrelated/indirect writes, indexed/timing cases, overlay probes,
and site-control-flow parity; the restored write-pattern case passes. These
failures remain future-work TODOs, not Phase 7r fixes.

The generation-specific Gate 7r removal, schema and history-review criteria
are complete, with the local behavior fixes above explicitly deferred to
future work. The current repository test command returns nonzero on the
ported behavior mismatches before reaching the separately reproduced a2mcp
baseline failure; that a2mcp issue remains documented for follow-up and the
full suite is not reported as passing.

### Phase 7f: compact code-view inventory for local alternatives

This phase targets the large number of small generation changes and the
processing cost of distinct joint vectors. It evolves the remaining local
path in bounded slices, rather than introducing another parallel emitter. A view
describes translated code and evidence; it does not replace the live RAM
used by the generated program. Start with one view and leave large-view
discovery and runtime view switching to Phase 7h. Limit integration here to
histories for which that single-view model is supported: do not fold a known
large replacement into the same option namespace and then treat its old and
new local choices as freely composable. Preserve or explicitly reject such
cases until 7h supplies a safe transition.

**Implementation direction (2026-12-07):** Replace the existing,
work-in-progress `--generation-local-validity` implementation in place with
the compact code-view and sparse-option model. Do not build a parallel
production implementation or retain the current emitter as a runtime fallback.
Use the existing focused tests and recorded output/replay results as the
behavioral baseline: preserve every currently passing case and its assertions,
and keep known failures distinct from regressions. A test that failed before
the replacement and still fails afterward is a known limitation/future-work
item, not automatically a regression or a requirement to stop and fix it
immediately. Fix such a failure when the new model naturally resolves it or
when it is necessary to reach feature parity; otherwise preserve its assertion
and document it for follow-up. Do not make a test pass by weakening or deleting
its assertion. Compare generated output with saved baselines where useful, but
use interpreter behavior—not the old generator—as the correctness oracle.

- **[TASK 7f.1] Bound the workload and model.** Using the 7e baseline, count
  unique exact states, observed local changes and repeated/restored local
  bodies, along with `Disas`/inventory counts and peak RSS. Include the
  first-512 sample and, within a stated memory/time budget, first-4096 and
  first-8000. Identify how cumulative segments, first observations, executed
  variants, dynamic operands, branch evidence, mappings and `--code-at`
  reach the current inventory. Distinguish an observed instruction from a
  saved byte and an exact snapshot representative from a semantic body.
  Record the focused-suite pass/failure baseline from the latest verified
  results before changing implementation; do not rerun already documented
  measurements without a specific gap to fill.
- **[DECISION 7f.D1] Define the view and update contract.** Specify the
  address/mapping representation, ownership and sharing, interval and entry
  identities, instruction boundaries, option signatures, provenance and
  unknown bytes. Define how an incremental cumulative segment updates the
  view without treating untouched bytes as new evidence, and how repeated
  bodies/options are interned with collision-checked equality. Specify CFG
  invalidation for size, incoming and outgoing edges, overlapping streams,
  mappings and dynamic operands; use full rediscovery or explicit rejection
  when a safe incremental result cannot be established. Decide which
  existing `SemanticBody`, `LocalValidityUnits`, `Disas` and cache interfaces
  to revise or remove. Use saved baselines, existing tests or a prior revision
  for bounded comparison; do not restore the retired emitter.
- **Decision recorded (2026-12-07):** Approved the following contract. A
  code view is immutable and scoped to a compatible source/mapping identity;
  it starts from the binary and first-observation baseline and receives
  cumulative saved segments as sparse updates. Live RAM remains authoritative
  at runtime. Options are keyed by source/view, entry identity,
  mapping/decode context, instruction boundaries and control-flow contract.
  Only execution-backed candidates may be marked as supported alternatives;
  saved-byte-only candidates may be retained as explicitly unverified, never
  as proof of execution. Options retain static constraints and provenance,
  with dynamic operands excluded from static validity checks. First
  observations and generation-indexed execution evidence establish
  alternatives, while richer variant evidence may be absent without
  invalidating existing supported inputs. Interning uses hash buckets plus
  exact equality, and per-file generation histories and aliases remain
  distinct. Reuse a body/CFG
  only when its complete signature matches; otherwise rediscover the affected
  region, use bounded full rediscovery, or explicitly reject when safe
  incremental closure cannot be established. Replace the existing
  `SemanticBody`, `LocalValidityUnits`, `Disas` and cache path in place; do not
  add a parallel emitter. General changed layouts and large-view transitions
  remain deferred to 7g and 7h, respectively.
- **[TASK 7f.2] Model local option insertion.** Add a focused model test and
  replace the existing local-validity model with a fixed view plus sparse
  options: extract the prior code as the first option, insert a distinct
  evidenced alternative, reuse it on repeated switches and restore, and
  support additional alternatives when real evidence warrants them. Preserve
  fixed code and exact entry/evidence identity. Base focused cases on observed
  changes and necessary invariants; cover overlapping extents when relevant
  to supported evidence. Never split through an instruction or infer an
  executed alternative from a segment alone.
- **[TASK 7f.3] Preserve dependencies and histories.** Integrate cumulative
  updates and evidence without retaining a full state per local combination.
  Keep per-file generation provenance and aliases, unknown and mapping
  distinctions, static operands, independently recorded branch targets and
  code-at assertions. Test separate recordings, restores, incomplete
  segments and forced hash collisions; do not merge unrelated histories or
  silently accept an unsupported composition.
- **[TASK 7f.4] Compare inventories before emission.** On small existing
  fixtures, compare entry/body/continuation semantics, complete static
  constraints, supported edges and explicit rejections with a saved baseline
  or prior revision of the materialized analysis. Explain intentional
  differences, including existing limitations; supplement the comparison
  with interpreter behavior rather than treating the old path as a
  correctness oracle. Include a local
  alternative not present in the initial image and a dynamic operand that
  overlaps a static byte in another stream.
- **[TASK 7f.5] Demonstrate scaling and integrate.** Use a synthetic
  recording with a fixed set of independent two-choice sites and increasing
  repeated and distinct joint vectors. Report retained/transient bytes,
  peak RSS, elapsed time, `Disas` runs, stored bodies and option sets; show
  that code-model storage and decoding do not scale as full program size
  times joint-vector count when local evidence is unchanged. Account
  separately for unavoidable input and provenance growth. Integrate the
  approved inventory directly into `--generation-local-validity`, replacing
  obsolete analysis as it is superseded; preserve ordinary fixed blocks,
  local validity and unknown rejection. Compare against saved baselines or
  prior revisions and keep all previously passing focused cases green.
  Recheck baseline failures: fix those naturally covered by this work, but
  retain unchanged failures as explicit follow-up rather than expanding scope
  solely to make them pass. Never drop or weaken their assertions. Run the
  focused suite and bounded Bolo measurements.
- **[TASK 7f.6] Simplify replaced code.** Remove or consolidate duplicate
  inventory construction, temporary adapters and obsolete data structures
  made unnecessary by this slice, after checking all callers. Identify any
  temporary test-only comparison helper and its removal condition; do not
  retain a parallel production emitter. Retain required tracking,
  diagnostics, debug and probe behavior. Record remaining legacy paths.

**Gate 7f:** Review exact invariants, evidence and output comparisons,
structural scaling and measured 512/4096/8000 costs. Confirm the replacement
is integrated in place and has feature parity with the starting
`--generation-local-validity` path: previously passing tests remain passing,
and failures that existed at the start are either fixed or explicitly recorded
as unchanged follow-up work. Fixing every pre-existing failure is not required
to pass this gate. If safe incremental CFG reuse is not established, retain a
bounded fallback or explicit rejection; do not claim the memory goal is met
merely because generated C is smaller.

**Decision 7f.D2 — use measured sparse implementation as the forward
baseline (2026-12-07):** The recorded current first-512, first-4096-prefix
and first-8000 generation runs, plus the synthetic retained/transient-memory
measurements, are the baseline for future performance comparisons. Compare
like-for-like inputs and settings; investigate memory use against this
baseline if a later change causes a significant performance regression.
There is no need to reconstruct an old same-length 4096 run or measure
cumulative temporary allocation volume solely to proceed. These data are
single-run reference points, not statistically stable performance claims or
evidence of an end-to-end memory reduction.

The comparable 8000-record run was faster once (61.41 s versus 78.20 s) with
similar peak RSS. The 512 run was slower once (1.52 s versus 1.30 s), but both
runs are quick; treat that single-run difference as a reference datapoint, not
a diagnostic or user-impacting slowdown. Run-to-run noise may explain it.
If 512 ever becomes unusably slow, expect the 4096 and 8000 workloads to be
worse as well and investigate the larger-workload behavior. The 4096-prefix
run has no same-length historical baseline, so do not characterize generation
as uniformly faster or use these single runs as hard thresholds. The focused
previously passing tests and interpreter-backed fixtures remain passing, but
whole-program Bolo runtime parity is not established: the saved 8000-record
output fails at `$0D57`, whose one-byte RTS and three-byte STA alternatives
are a changed-layout case assigned to 7g. Keep that replay result as
unresolved follow-up, not as a proven regression or an unchanged baseline.

**Gate 7f disposition (2026-12-07):** Accepted to proceed to Phase 7g. The
single-view sparse-option implementation, focused behavior coverage, prior
inventory comparison and bounded scaling measurements are complete for this
phase's scope. The missing historical 4096 comparison, cumulative allocation
volume and end-to-end Bolo parity are non-blocking evidence gaps under
Decision 7f.D2; retain them as caveats rather than extending 7f. Changed-layout
support and the `$0D57` replay are 7g work.

**Progress 7f.1 — bounded evidence and baseline (2026-12-07):** Reused the
documented 96-state and 512-state representative counts, then independently
counted exact snapshot representatives and generation-indexed instruction
evidence from the existing patched-Bolo recordings. The count uses the
`generation_state::Snapshot` identity (all memory bytes, mapping kinds and
observed-code triples) and collision-checked equality; it applies the image,
first-observation seeds and cumulative segments as the existing materializer
does. The first-512 result, 37 representatives, matches the earlier recorded
measurement.

| Prefix measured | Source file contains | Exact snapshot representatives / expected `Disas::run` calls | States aliasing an earlier snapshot | Immediate repeats | Non-adjacent returns | Distinct snapshots that return |
|---|---:|---:|---:|---:|---:|---:|
| first 512 | 512 | 37 | 475 | 163 | 312 | 22 |
| first 4096 | 4906 | 1083 | 3013 | 1344 | 1669 | 170 |
| first 8000 | 8000 | 2047 | 5953 | 2203 | 3750 | 647 |

The file named `bolo-patched-3-first4096.json` actually contains 4906
generation records. The row above counts its first 4096 records; the previous
timing run used the entire file and therefore measured 4906 records, not 4096.
The full 4906-record file has 1175 exact representatives. The 512 and 8000
rows use their complete named files. “Non-adjacent returns” are duplicate
generation entries whose representative differs from the immediately
preceding entry; these demonstrate restoration/repetition of an exact
materialized state, not proof that each restored byte sequence executed.

| Prefix | `ExecutedInstructionVariants` records | Sites with evidenced opcode alternatives | Sites with same-opcode operand variation |
|---|---:|---:|---:|
| first 512 | 27,383 | 10 | 5 |
| first 4096 | 50,035 | 199 | 12 |
| first 8000 | 78,887 | 234 | 15 |

These are execution-backed instruction-variant records and site counts, not
semantic-body counts: operand values can differ while sharing one translated
instruction body. The recordings contain 6086 `FirstInstructions` sites.
`BranchTargets` has 1354 entries, `Branches` has 1695 origins, and
`bolo-1-code-at.txt` supplies 11 asserted edges. The root-level
`FirstInstructions`, `BranchTargets` and `Branches` are shared across these
prefix files rather than restricted to the prefix; only the generation-indexed
evidence is prefix-filtered. The recording marks `Disk2Mounted` false.

Existing semantic inventory measurements are limited to smaller cases:
`bolo-1-first-96-iter6.json` has 20 exact representatives and 18 later
semantic candidates. Candidate/body/template counts were not measured for the
512/4096/8000 inputs; the optional inventory report materially increases cost,
so no such counts are inferred from representative or instruction-variant
counts.

The bounded generation-local baseline runs recorded in the 7f survey were:

| Input file | Actual generations processed | Elapsed | Peak RSS | Warnings | Generated C lines | `case` / `switch` lines |
|---|---:|---:|---:|---:|---:|---:|
| first512 | 512 | 1.30 s | 179,404 KiB | 2,737 | 29,098 | 3,647 / 185 |
| first4096-named file | 4906 | 39.03 s | 5,256,884 KiB | 15,255 | 39,355 | 3,926 / 280 |
| first8000 | 8000 | 78.20 s | 9,172,460 KiB | 24,847 | 45,487 | 3,986 / 310 |

These are single bounded measurements, not statistically stable comparisons.
The first-4096 prefix was not separately timed; report that cost as unavailable
rather than relabeling the 4906-record measurement.

The current analysis path materializes cumulative `generations[].code`
segments over the binary/first-observation base; an untouched byte is inherited,
not new evidence. `FirstInstructions` seeds executable observations and carries
the operand-change flag. `GenerationInstructionEvidence` contributes
generation-scoped opcode and dynamic-operand evidence. `ExecutedInstructionVariants`
contains richer generation/site/byte execution records and branch targets, but
the current production inventory loads and validates it without consuming it.
`Branches` and `BranchTargets` seed disassembly/control-flow discovery;
`--code-at` adds separately asserted edges to each disassembly. Mapping kinds
participate in exact snapshot identity and in each semantic body's decode
context; generation provenance labels byte evidence but is not part of exact
snapshot identity. The semantic inventory then interns opcode templates and
body descriptors containing instruction boundaries, operand bindings, entry
contracts, edges, mapping context and byte provenance. `LocalValidityUnits`
groups those bodies by entry identity and complete static-byte constraints.
Thus an observed executed instruction, a saved segment byte, an exact
snapshot representative and an interned semantic body remain distinct counts.

The baseline test disposition is also recorded: the focused
`generation-local-multi-test.sh` and canonicalization, disassembly-reuse,
semantic-body, local-index/reference, collector and variant tests pass. The
same-block `$0300` rejection is expected in the current multi-recording
regression. The expected-success behavior cases for unrelated/indirect writes
at `$0300`, indexed/timing cases at `$0320`, overlay probe `$030A`, and
site-control-flow/RTS parity fail in `generation-local-behavior-test.py`;
terminal-suffix and the multi-store-code-write case pass. The first-512 Bolo
replay fails at `$9E17` after 729 matching frame hashes. The full suite also
has the separately baseline-reproduced `a2mcp` reboot-transcript mismatch.
These failures remain parity/future-work markers, not automatic 7f blockers.

**Progress 7f.2 — sparse option model (2026-12-07):** Added
`LocalCodeView`/`LocalCodeOption` as a fixed constraint view with sparse
per-option changes. The model scopes views by source, entry and full decode
context; checks instruction boundaries; preserves unknown overrides; and
reuses options by exact materialized constraints and body identity. New
alternatives carry an explicit execution-backed flag; saved-byte-only options
remain unverified, and later execution evidence can promote the interned
option. Candidate provenance references are retained on each option, keeping
its source, generation and alias history reachable without copying the
inventory's per-byte evidence. `LocalValidityUnit` now stores only code views,
not duplicated full signatures. A transient materialization adapter preserves
the current emitter/runtime interface; it marks only the first view's initial
option as the baseline and requires execution evidence for other options to
be complete. Identical body/constraint signatures across views coalesce while
retaining the stronger evidence status. Existing multi-source signature
deduplication is preserved at the eligibility/emission boundary.

Focused tests cover the first option, sparse byte deltas, saved-byte-only
unverified alternatives, promotion by execution evidence, repeated
switch/restore, a third alternative, unknown evidence, separate recordings
and alias provenance, source/mapping separation and layout rejection. The
inventory test additionally verifies that an unverified option materializes
as incomplete and becomes complete when execution evidence is present.
`git diff --check` passes. CMake Tools still cannot configure the project and
reports no CMake diagnostics. The user confirmed the existing `build/` tree
was configured with Ninja and `ninja` completed successfully. The focused
`local-code-view-test`, `local-validity-index-test` and `semantic-body-test`
binaries all pass, as does `generation-local-multi-test.sh build` (including
the interpreter comparison). These checks validate the model and preserve a
key existing runtime path; broader generated-output parity and the runtime
integration gate remain open. The transient dense adapter is intended to be
removed or narrowed in 7f.5/7f.6 as the runtime path is replaced.

**Progress 7f.3 — provenance and evidence audit (2026-12-07):** The sparse
options retain candidate references, so per-file source, generation, alias
lists and byte-level source/generation evidence remain reachable without
copying those histories into every option. Mapping identity remains in
`DecodeContext`; static/dynamic/unknown operands remain distinguished in
`BodyDescriptor` and constraint construction; branch edges remain part of
the body contract. Added a focused assertion that options retain their
candidate generation and alias provenance. Existing tests cover exact
interner equality under forced hash collision and `--code-at`/branch-target
input handling. This is a source/test audit only: the tests could not be run
through CMake Tools because its configure action remains unavailable. The
user-provided Ninja build and focused test results above pass, but 7f.3 still
needs review of cumulative-update evidence and coverage beyond the current
multi-recording integration test.

**Progress 7f.4 — inventory comparison cases (2026-12-07):** Updated the
focused inventory fixture so its changed opcode exists only in a saved
generation segment, not the initial image, while retaining execution evidence.
Added overlapping streams where one stream treats a byte as a dynamic operand
and another treats that address as a static opcode; the expected materialized
constraints remain independent. Existing continuation tests compare
materialized option bodies, complete constraints, and runtime selection
against explicit fixture expectations.

Added a test-only projection of the dense materialized builder from pre-7f
revision `561e25a`. On the continuation fixture, the sparse inventory retains
the same body IDs and exact constraints as the prior analysis across separate
recordings. The dynamic/static overlapping-stream fixture also matches the
prior per-stream constraints. In the saved-byte-only fixture, the byte
constraints match but the prior builder marks the option complete while the
new evidence contract deliberately leaves it incomplete; this is the approved
fail-closed difference, not a parity regression. Existing semantic-body and
runtime tests continue to cover entry/edge contracts and explicit rejection.
The focused inventory test and multi-recording integration test pass. This
closes the bounded prior-revision comparison for 7f.4; no checked-in
serialized inventory golden was added.

**Progress 7f.5 — sparse generated runtime and bounded scaling (2026-12-07):**
Generated Simple C now stores each local unit as fixed constraints plus
per-option sparse changes and resolves it with the sparse runtime matcher.
Unknown overrides, completeness, ambiguity and write invalidation are
preserved; the generated dependency index is still built from the full
materialized constraints, so a changed byte cannot miss an option that
overrides or removes a fixed constraint. The production path no longer
constructs or retains dense signature arrays. The generated-C multi-recording
test asserts the sparse unit type, compiles the output, checks the interpreter
snapshots, and retains the unknown-code fail-closed case.
Focused local-validity, local-index, code-view, semantic-body and
multi-recording tests pass.

The bounded synthetic measurement uses 64 independent two-choice sites.
Body descriptors are preconstructed, so these rows measure candidate
construction and `buildLocalValidityUnits`, not disassembly (`Disas` runs:
zero). The model keeps each candidate's evidence and provenance; repeated
and distinct modes differ only in which of the two evidenced options each
candidate selects.

| Mode | Records / distinct joint vectors | Bodies / templates | Code views / options / sparse changes | Provenance refs | Estimated code-view bytes | Estimated retained bytes | Peak RSS | Elapsed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| repeated | 512 / 1 | 128 / 128 | 64 / 64 / 0 | 32,768 | 278,272 | 3,772,160 | 7,872 KiB | 0.01 s |
| repeated | 4096 / 1 | 128 / 128 | 64 / 64 / 0 | 262,144 | 2,113,280 | 29,921,024 | 36,864 KiB | 0.23 s |
| repeated | 8000 / 1 | 128 / 128 | 64 / 64 / 0 | 512,000 | 4,210,432 | 58,521,344 | 68,496 KiB | 0.94 s |
| distinct | 512 / 512 | 128 / 128 | 64 / 128 / 64 | 32,768 | 299,448 | 3,793,336 | 8,064 KiB | 0.02 s |
| distinct | 4096 / 4096 | 128 / 128 | 64 / 128 / 64 | 262,144 | 2,298,272 | 30,106,016 | 36,672 KiB | 0.26 s |
| distinct | 8000 / 8000 | 128 / 128 | 64 / 128 / 64 | 512,000 | 4,346,264 | 58,657,176 | 68,728 KiB | 0.79 s |

The payload estimate includes candidate evidence, body/template payload and
the sparse code-view vectors, but excludes allocator and hash-container
overhead; peak RSS includes those costs. Total retained bytes still grow with
the unavoidable candidate and provenance history. For 8000 records the
runtime option count remains 64 for repeated vectors and 128 for 8000
distinct vectors, rather than storing 64 complete instruction streams per
joint vector. The measurement supports bounded local-option storage, but it
does not quantify `Disas` cache reuse or establish end-to-end scaling for a
real Bolo recording. Reproduce a row with
`/usr/bin/time -f 'max_rss_kb=%M elapsed_s=%e' build/tests/apple2tc/local-validity-benchmark --code-view 64 <records> <repeated|distinct>`.

Added an opt-in Massif snapshot mode to the benchmark. A 4 MiB marker is
allocated after model construction while the inventory remains alive; 2,000
small allocation pulses make the settled state visible to Massif. The marker
is subtracted from the settled `mem_heap_B`. The table reports the highest
pre-marker useful-heap sample and its positive excess over the settled
sample; it does not count cumulative temporary allocation volume.

| Mode / records | Estimated retained bytes | Massif settled useful heap | Highest pre-marker sample | Transient live-heap excess |
|---|---:|---:|---:|---:|
| repeated / 512 | 3,772,160 | 3,868,432 | 3,869,456 | 1,024 |
| distinct / 512 | 3,793,336 | 3,889,608 | 3,890,632 | 1,024 |
| repeated / 4096 | 29,921,024 | 30,017,296 | 30,015,296 | 0 |
| distinct / 4096 | 30,106,016 | 30,202,288 | 30,216,672 | 14,384 |
| repeated / 8000 | 58,521,344 | 58,617,616 | 58,615,620 | 0 |
| distinct / 8000 | 58,657,176 | 58,753,448 | 58,753,448 | 0 |

These are live-heap samples from Valgrind Massif 3.22.0 with
`--time-unit=B --peak-inaccuracy=0.1 --detailed-freq=1 --max-snapshots=1000
--stacks=no`; the 4 MiB marker and pulses are excluded from the settled
estimate. The largest observed excess is below Massif's 0.1% peak-inaccuracy
threshold for its workload, so this shows no material transient live-heap
high-water above the retained model at this resolution. It does not estimate
total temporary bytes allocated over time. The settled useful heap exceeds
the benchmark's payload estimate by 96,272 bytes in each row; the estimate
omits runtime/container overhead, and Massif's extra-heap accounting is also
excluded.

Current first-512 Bolo generation completes in 1.52 s at 179,956 KiB peak
RSS. Its generated output has 29,662 lines, 3,647 `case` lines and 185
`switch` lines, and contains the sparse runtime representation. The prior
single baseline was 1.30 s / 179,404 KiB / 29,098 lines / 3,647 `case` lines
/ 185 `switch` lines. These are one-run measurements; emitted-source line
counts changed with the representation, not evidence of behavioral
regression. The baseline first-512 replay failure at `$9E17` after 729
matching frame hashes is not reclassified as fixed or newly introduced by
this source-generation measurement. The focused interpreter-backed
integration case passes; new first-4096-prefix and first-8000 measurements
follow below.

After the compact emitter cleanup, bounded current generation runs reported:

| Input | Generations | Elapsed | Peak RSS | Warning lines | Generated C lines | `case` / `switch` lines |
|---|---:|---:|---:|---:|---:|---:|
| first512 | 512 | 1.52 s | 179,956 KiB | not recounted | 29,662 | 3,647 / 185 |
| first4096 prefix | 4096 | 32.14 s | 4,852,528 KiB | 14,243 | 39,487 | 3,916 / 275 |
| first8000 | 8000 | 61.41 s | 9,188,376 KiB | 24,847 | 46,426 | 3,986 / 310 |

The named first4096 JSON contains 4,906 generations; the exact 4,096-prefix
measurement used a temporary copy with `generations`,
`ExecutedInstructionVariants.generations`, and
`GenerationInstructionEvidence.generations` all truncated to 4,096 entries.
The prior 39.03 s / 5,256,884 KiB measurement was for all 4,906 generations,
so it is not an apples-to-apples baseline for this prefix. The current
first8000 run is comparable to its 78.20 s / 9,172,460 KiB baseline: this
single run used similar peak memory, with the same case/switch counts but
more generated-source lines. Do not treat the elapsed-time difference from
one run as a performance conclusion. The larger real workload therefore
does not establish an end-to-end memory reduction; the synthetic option
counts establish only that local option storage does not multiply by the
number of joint vectors.

Compared the current first-512 output with the saved
`decoded/bolo/bolo-patched-512.c` artifact: its 29,098 lines, 3,647 `case`
lines and 185 `switch` lines match the recorded baseline. The current output
has 29,662 lines with the same case/switch counts; the textual diff contains
1,628 additions and 1,064 deletions, consistent with the generated-runtime
representation change. The similarly named
`decoded/bolo/bolo-patched-3-first512.c` has 27,119 lines and does not match
that baseline, so it was not used for this comparison. This is a saved
generated-source comparison, not the missing pre-emission inventory diff or
a runtime-equivalence oracle.

**Bounded 8000-record replay check (2026-12-07):** The user-configured
`bolo-foo-run` target (from `bolo-patched-8000.c`) was already up to date.
Running it headlessly for 7500 frames with `decoded/bolo/keys.txt` loaded 168
keys, then exited 1 with `Invalid local code at $9E17`; the frame-hash file
contains 728 lines. The generated dispatch at `$9E17` has only the `$9D 00 4E`
STA option. A conditional GDB breakpoint immediately before sparse resolution
confirmed that live RAM contains `$60 00 4E` at the failing dispatch. The
first-8000 run-data records the initial `$9D 00 4E` at generation 24, but has
no `$9E17` generation-opcode evidence or executed-variant evidence. The full
31,462-generation recording does contain RTS evidence there (first recorded at
generation 26,885, with `$60` snapshots beginning at 26,886). Thus the
first-8000 output's rejection is the intended fail-closed result for an
unrecorded runtime alternative, not a changed-layout matcher defect. To
support this replay path, generate from evidence that includes the `$9E17` RTS;
do not infer it from unobserved live code or the preceding store. This check
does not establish whole-program interpreter parity.

**Progress 7f.6 — emitter adapter cleanup (2026-12-07):** The emitted
dependency index is now built directly from sparse fixed constraints and
option changes, including addresses introduced or made unknown by an option.
`emitLocalValidity` no longer constructs temporary dense C signature/unit
descriptors. Production analysis and body-case emission now keep compact
`LocalCodeOptionRef`s; they materialize only the constraints needed for an
individual comparison or output record. The reference array is not copied
into another tracking vector, and accepted continuation options are reused
instead of materialized a second time. Restored the
`Unsupported unmaterialized first observation` diagnostic required by the
existing fail-closed regression. `materializeLocalValiditySignatures` is now
used only by focused tests as a dense compatibility oracle; remove it only
after all dense-reference consumers have moved to sparse assertions and the
prior-revision fixture comparisons no longer need it. The dense C matcher
and dense index builder remain test/benchmark reference paths, not production
runtime paths. The test-only `priorMaterializedUnit` comparison projection
is based on revision `561e25a`; remove it only after the recorded pre-7f
fixture outcomes are retained as independent golden expectations.

The sparse index fixture checks fixed, option-added and unknown-override
addresses, and the multi-recording integration test still compiles generated
C and matches interpreter snapshots while asserting that dense signature
arrays are absent. Runtime sparse integration and the synthetic workload are
complete. The bounded prior-revision inventory comparison for 7f.4 is
complete. Per Decision 7f.D2, Massif's transient live-heap result is retained
without a cumulative allocation-volume measurement, and current
real-recording measurements are not an end-to-end memory claim. The first-4096
measurement has no same-length prior baseline; this remains a documented
caveat rather than a blocker to Phase 7g.

### Phase 7g: general local layouts and continuations

Build on the 7f view and the unresolved Phase 7d evidence work. The current
`isRTSAndSTA` tests actual instruction kinds; it is not a generic
changed-length rule. Replace both its entry and continuation uses, not just
its name or diagnostic. Do not treat absence of an execution record as proof
that a snapshot byte is impossible.

- **[TASK 7g.1] Establish the cases.** Trace the existing entry and
  continuation eligibility, including the two-signature and one-continuation
  restrictions, suffix write checks and current cycle charging. Complete
  applicable 7d.1/7d.3 evidence investigation using the shortest
  reproducer; identify which outcomes are evidence gaps versus layout
  limitations. Retain the compact Bolo RTS/STA example only where positive
  execution evidence supports both bodies.
- **[DECISION 7g.D1] Define generic layout semantics.** Specify selection and
  complete static-byte validation for different lengths and successors,
  terminal versus fall-through alternatives, multiple continuations, external
  entries, overlapping instruction streams and same-block writes. Define
  when a shorter terminal alternative can omit its unreachable suffix, how
  independent suffix entries remain valid, and when choices must be coupled
  or rejected. Account for instruction and block cycles, return addresses,
  yield, debug and probes at every split. Do not broaden acceptance based on
  the two opcode names.

**Decision 7g.D1 — option-local layouts and conservative successors
(2026-12-07):** Keep code-view identity scoped by source history, entry PC and
block identity, entry kind, and decode/mapping context; instruction boundaries
belong to each body option rather than being fixed by the view. Every option
still needs a complete active-byte signature, and different layouts are
eligible only when both sides have execution evidence, their overlapping
mapping contexts agree, and all options remain pairwise distinguishable.
Unknown active bytes, invalid or misaligned decodes, missing changed-opcode
coverage, overlapping incompatible mappings, and suffix writes that can
modify the selected code remain fail-closed.

A shorter terminal option may mark bytes beyond its reachable body as ignored
for that option; this is distinct from unknown evidence. Bytes reachable as an
independent entry remain separately emitted. For a newly introduced low-RAM
successor with no base CFG block, emit it as a fixed block only if its decoded
body is valid and every instruction byte and mapping is unchanged across the
base and all recorded states. Otherwise the successor requires its own
supported local option or is explicitly rejected. For multiple continuation
points in one block, use the earliest unique split and treat its complete
suffix bodies as coupled choices; every later changed opcode must be covered
by those bodies and pass the same evidence, signature, prefix, and write-safety
checks, or the block remains unsupported.

- **[TASK 7g.2] Add focused layout regressions.** Exercise the existing
  RTS/STA example and extract further cases from real programs when available.
  A small non-RTS/STA case is justified to verify that the replacement is
  generic rather than a renamed opcode exception. Add overlap, multiple
  alternatives or partial-installation cases when observed or needed to
  verify the chosen invariant, not as a speculative feature matrix. Compare
  supported paths with the interpreter and verify explicit rejection where
  evidence is insufficient.
- **[TASK 7g.3] Implement generic region and continuation selection.** Use
  the approved shared body/option model and targeted safe boundaries; preserve
  contiguous fixed prefixes and full signature validation. Handle or
  explicitly reject same-block suffix mutations and coupled combinations.
  Remove `isRTSAndSTA` and its opcode-specific eligibility/diagnostics once
  equivalent evidenced cases work; do not add another opcode-pair exception.
- **[TASK 7g.4] Verify behavior and source shape.** Compare PC, registers,
  flags, stack, RAM, I/O, cycles, yield and debug/probe events against
  `a2run` at equivalent boundaries, using the project's simplified cycle
  model. Run the focused generation suite; inspect emitted fixed prefixes
  and local choices for unnecessary per-instruction guards. Regenerate and
  replay the shortest supported Bolo case before a longer recording; record
  missing execution evidence and first unsupported PC separately from defects.

**Bolo `$9DC9` case — split and reuse the `$9DCC` suffix:** The existing
[`bolo-patched-combined.c`](../../decoded/bolo/bolo-patched-combined.c) emits
an unsupported `$9DC9` case while `$9DCC` already has local STA/RTS
alternatives. A reduced reproduction from the existing recordings found three
`$9DC9` bodies: `STA $9DC9; STA $9DCC`, `RTS $9DC9`, and `STA $9DC9` ending
at the `$9DCC` boundary. The two STA bodies have identical constraints over
their shared bytes, so pairwise local distinguishability rejects the whole
unit. This is a body-layout partition issue, not missing RTS evidence.

1. **Directed regression:** Add a focused fixture for those three alternatives
   and an independent `$9DCC` entry. Assert the current rejection, then cover
   the intended split without an opcode- or address-specific rule.
2. **Normalize safe fall-through layouts:** Split the longer STA body at the
   common instruction boundary `$9DCC`, represent the `$9DC9` prefix once,
   and route fall-through through the `$9DCC` local dispatch. Keep the RTS
   alternative terminal. Reuse an existing `$9DCC` option when its instruction
   bytes, mapping/decode context and control-flow contract match; otherwise
   add its suffix option with source-state provenance.
3. **Preserve selection safety:** Require complete active-byte signatures,
   compatible overlapping contexts, valid instruction boundaries, and a
   fall-through prefix. Preserve prefix/suffix correlations rather than
   creating unsupported cross-products. Prove that prefix writes cannot
   corrupt the not-yet-executed suffix. Keep other ambiguous or unsafe layouts
   fail-closed, and preserve cycle accounting, probes, debug events and yields
   at both entry points.
4. **Directed validation first:** Compare each fixture path with the
   interpreter, including independent entry at `$9DCC`; check control flow,
   registers, affected RAM, cycles, probes and debug events. Add negative cases
   for unmatched suffixes, changed operands, incompatible contexts, and writes
   that can corrupt the suffix. Run the focused local-validity and
   multi-recording suites, then a bounded Bolo sample.
5. **Full-recording final validation:** Only after directed and bounded tests
   pass, rerun the user's full two-recording command from `decoded/bolo`:
   `../../build/tools/apple2tc/apple2tc --simple-c --run-data=bolo-patched-3.json --run-data=bolo-patched-4.json --generation-local-validity --code-at=bolo-1-code-at.txt bolo-patched.b33`.
   Emit to a temporary C file so the existing reference remains intact,
   compile it, and replay the supplied keys. Verify `$9DC9` dispatches both
   recorded paths and no longer reports `Unsupported local generation`.

**Gate 7g:** Review generality, removed special cases, overlap/evidence and
continuation safety, interpreter parity and generated shape before treating
changed-layout support as complete.

**Progress 7g.1–7g.3 (2026-12-07):** Removed the opcode-pair eligibility
special case and the fixed instruction-layout restriction from `LocalCodeView`.
The existing RTS/STA evidence at Bolo `$0D57` remains execution-backed on both
sides. Added `generation-local-generic-layout.s`: an executed two-byte LDA
alternative and three-byte JMP alternative have different successors, with
the second target introduced only by that changed layout. The code view now
retains both bodies; the new successor is emitted only after its bytes and
mapping compare equal across the base and every recorded state. The focused
fixture matches interpreter RAM, registers, PC sequence, probes, and elapsed
cycles at budgets 1 and 1000. Its generated source has one sparse dispatch at
the changed entry and body-level cycle charges, not per-instruction validity
guards.

The local-code-view unit test now covers distinct instruction boundaries, and
the terminal-suffix fixture still passes with ignored tombstones. The
multi-continuation path now chooses the earliest unique split and checks
additional changes through the complete coupled suffix options rather than
rejecting every block with multiple split candidates. The behavior harness
was corrected to compare PC sequences when one entry has multiple possible
cycle charges, retain exact timing comparison when charges are unambiguous,
and anchor total-cycle comparison at the interpreter's first entry event.

Focused build and sparse validity/index/code-view tests pass. The behavior
suite still reports its documented baseline failures: unrelated and indirect
cases reject at `$0300`; indexed and timing cases reject at `$0320`; overlay
misses probe `$030A`; and site-control-flow retains its RAM/register and
driver-assertion mismatches. The terminal-suffix and multi-store-code-write
fixtures pass, as does the new generic-layout fixture. These unchanged
failures remain follow-up evidence, not reasons to weaken their assertions.

The refreshed first-512 Bolo output now passes the earlier `$9DAE`
continuation rejection and stops at `$9E17` after 729 frame hashes, consistent
with the documented absence of RTS execution evidence at that address in this
prefix. A preloaded `a2run` run with the same key file completes 7,500 frames,
but its hashes differ from the generated replay at the first frame; startup
equivalence is therefore still unestablished, and this is not a full Bolo
parity comparison.

The first-512 semantic inventory still reports seven continuation candidates
under block `$9DAE` (`$9DB0`, `$9DB2`, `$9DB5`, `$9DB8`, `$9DBB`, `$9DBE`,
`$9DC1`); all remain incomplete and un-emitted. The first candidate has an
unmaterialized `$40` opcode at `$9DB0`, which is an operand byte in the saved
`STA` stream and has no supporting execution record. Keep these coupled
continuation choices rejected rather than inferring an opcode from the saved
byte. The parent `$9DAE` body is now handled by the ordinary local option path;
this replay does not demonstrate acceptance of an incomplete suffix.

**Bolo `$0D57` replay (2026-12-07):** Trimming the first-8000 recording to
2,459 saved states includes the generation-indexed RTS execution record at
generation 2,458, but not the following state delta that writes `$60` at
`$0D57`; fresh output therefore retains only the STA option and still rejects
there after 726 frame hashes. The 2,460-state prefix includes that next delta.
Fresh generation emits both the three-byte STA and one-byte RTS options at
`$0D57`, with the RTS option marking the unreachable trailing bytes ignored.
The same bounded replay then advances to `$9E17` after 728 frame hashes. The
2,460-state prefix does not contain the `$9E17` RTS execution evidence, which
starts at generation 26,885 in the full recording; keep that later rejection
fail-closed and distinct from the fixed `$0D57` layout. This is not a full
interpreter-parity result, and a larger replay from the same 8,000-state
recording would encounter the known `$9E17` evidence gap.

**Bolo `$8B13` replay (2026-12-07):** Full-recording generated C reaches
`$8B13` through the indirect/self-modifying `JSR` at `$875E`, which reads its
destination from `$875F..$8760`. A hardware watchpoint on `s_pc` confirmed the
transfer from the `$874D` block to `$8B13`; the live target bytes are
`A9 0C 85 81...` and match the original `bolo-patched.b33`. The
31,462-generation recording contains 102 executed variants at `$875E`, with
targets `$87E4`, `$887C`,
`$8900` and `$877F`, but no `$8B13` execution or target bytes. Consequently,
the full generated switch has no `$8B13` case and correctly reports an unknown
address when this replay selects the unrecorded fifth target. The supplied
`bolo-1-code-at.txt` asserts eight `$877C` jump-table edges, not this JSR edge.

An isolated assertion `$875E $8B13` in a temporary `--code-at` file caused
both ordinary Simple C from the full recording and generation-local Simple C
from the first-512 prefix to emit the `$8B13` body. The latter compiled and
replayed through `$8B13`, then reached the known `$9E17` missing-RTS-evidence
failure after 729 frame hashes. This isolates `$8B13` as a missing hand-asserted
dynamic edge, not a local-validity dispatch defect. Add the edge to the
working `--code-at` file and regenerate to include this statically present
routine; do not add `$8B13` as observed run-data evidence. The user's
untracked code-at file and generated full source were left unchanged.

**Bolo `$7A1A` replay with `keys2.txt` (2026-12-07):** The full-generated
program loaded 3 keys and failed with `Unknown code address: $7A1A` after 701
frame hashes. A hardware watchpoint confirmed `s_pc` transferred from the
`$7A03` block to `$7A1A`. That block writes a target into `$7A18..$7A19` and
executes `JMP ($7A18)` at `$7A17`; at failure the live operand is `$7A1A`,
whose bytes (`20 0E 75...`) are present in the original binary. The full
recording only lists `$7BB7` as the branch target at `$7A17`; it has no
execution evidence there and no recorded `$7A1A` block. The current code-at
file's `$875E $8B13` assertion does not cover this separate edge.

Adding `$7A17 $7A1A` to a temporary code-at file made generation-local Simple
C from the first-512 prefix emit the target. That output compiled and replayed
past `$7A1A`, then failed at `$9DBA` after 623 hashes, a separate remaining
prefix failure. The evidence supports `$7A1A` as another valid but unrecorded
dynamic target; add the assertion and regenerate the full output to include
it. The user's code-at file and generated source were not modified.

**Progress 7g.2–7g.3 (2026-12-09):** Added generic fall-through factoring for
indistinguishable entry alternatives. A shared, fully constrained prefix may
be emitted once when the remaining alternatives terminate before a common,
independently eligible suffix; that suffix retains its own sparse selection.
Eligibility requires execution-backed layouts, compatible overlapping
contexts, source-state suffix bytes matching complete execution-backed suffix
options, and no prefix write that can corrupt the suffix. Changed opcodes
beyond the split are accepted only when covered by that suffix inventory.
Added a two-recording non-RTS-specific fixture that covers the shared prefix,
terminal alternative and independent suffix entry; generated replay matches
interpreter RAM, registers and probes at both entries.

**7g follow-up — factoring review (2026-12-09):** The current factoring works
for the directed positive case, but duplicates parts of ordinary eligibility
and keeps its intermediate results in several parallel maps. More importantly,
a factor is put in `pendingFactors` before the ordinary per-body write-safety
check. That check can mark the entry unsupported, but the later factor pass can
still install it and erase the unsupported marker. The later check considers
writes to the selected suffix; it does not replace the ordinary check for a
prefix instruction writing a later prefix instruction. This is a potential
fail-open path, not a demonstrated Bolo failure. Complete the following before
accepting Gate 7g:

1. **Reproduce the rejection being lost.** Extend the directed fixture or add
   a small companion fixture with the same general long/boundary/terminal
   layout and an independently eligible suffix. Make one prefix instruction
   write a constrained byte of a later prefix instruction, with the write
   unable to hit the selected suffix. Ensure the evidence reaches factoring
   and the ordinary reverse write-safety scan rejects the body; assert the
   final generated entry remains unsupported rather than being reinstated.
   Demonstrate that this regression fails on the current implementation.
   Also cover a prefix write into an active suffix byte and a safe write outside
   both ranges, so the checks reject unsafe cases without banning all writes.
2. **Preserve all rejection reasons.** Only queue or finalize a factor after
   the original entry has passed every ordinary validity and write-safety
   check, or explicitly carry those results forward. Do not use a single
   unsupported marker both for “awaiting suffix validation” and for an
   independently failed check: accepting a factor must not clear an unrelated
   rejection. Retain the reverse scan for writes to later instructions within
   each prefix/body, and separately check prefix writes against every active
   constraint of the independently selected suffix. If checks are combined,
   prove the combined byte set covers both requirements, including dynamic
   operands, indexed and indirect writes, and wraparound.
3. **Normalize before the existing selection checks.** Investigate projecting
   proven-identical fall-through prefixes into one logical body before the
   ordinary pairwise distinguishability check. The existing matcher permits
   multiple matching signatures with the same body ID, and the existing check
   treats them as distinguishable for selection purposes. Keep terminal
   alternatives distinct and reuse the ordinary completeness, context, layout,
   changed-opcode and write-safety checks rather than creating a parallel
   eligibility path. Projection must preserve the present prefix constraints
   and suffix-dispatch behavior: simply relabeling full-body signatures can
   make accepted combinations too restrictive, while dropping constraints
   without proving prefix identity can admit unsafe combinations. Keep
   normalization conditional on a common instruction boundary, identical
   fall-through instructions and active bytes, execution evidence, compatible
   mapping/decode context, and an independently eligible suffix with the
   required opcode and control-flow coverage. Retain a separate suffix
   validation stage if it is needed to establish those dependencies; do not
   weaken rejection merely to reduce code.
4. **Simplify state and preserve provenance.** Keep the projected unit,
   signatures, split and prefix-body metadata together with lifetimes safe for
   `LocalCodeOptionRef`, instead of maintaining parallel factored maps.
   Compute the prefix-source/suffix-option pairing relation once and use it to
   check both that every prefix source has a matching suffix and that every
   accepted suffix is paired. Audit deduplication: `localCodeOptions` can
   merge identical body/constraint options from different code views, whereas
   `localOptionSourceStates` reads provenance from the retained view. Make
   sure correlation checks include all contributing source states, including
   duplicate options from different recordings; preserve or aggregate their
   provenance, or otherwise fail closed. Add a focused multi-recording test
   that would expose a lost source state. Avoid synthetic provenance being
   mistaken for real execution evidence.
5. **Validate safety and behavior.** Add negative cases for an unmatched
   suffix, incompatible overlapping context, missing or changed active
   operand, and ambiguous or unexecuted suffix alternatives; check that each
   remains unsupported or takes the established invalid-code path, never a
   silently accepted body. Keep positive coverage of all three layout
   alternatives and independent suffix entry. Compare interpreter and generated
   PC, registers, flags, stack and affected RAM, plus cycles, debug/probe
   events and yield behavior at budgets that end immediately before and at
   the split. Run the focused fixture and local validity/code-view tests, then
   the relevant multi-recording suite; record pre-existing failures separately.
   Regenerate and compile full two-recording Bolo output and replay both
   supplied key files. Verify explicitly that the targeted `$9DC9` paths are
   reached; successful bounded replay alone does not establish that or full
   interpreter parity. Inspect the emitted dispatch and report any remaining
   unsupported case without adding Bolo-specific selection rules.

**Review implementation update (2026-12-09):** Factoring is now queued only
after the ordinary per-entry validity and reverse write-safety scan has
completed without rejection. This prevents a later suffix check from clearing
an unrelated earlier rejection: an entry that fails the ordinary checks never
enters the pending-factor map. Accepted factor metadata is held in one
`LocalFallthroughFactor` map rather than parallel split/body/unit/signature
maps. Prefix source-state provenance now aggregates equivalent body/constraint
options across every code view, and one computed source-state/suffix-option
pairing relation must cover every prefix source and every suffix option.

The focused fall-through regression, multi-recording regression, and local
validity/index/code-view/semantic-body unit tests pass with this change. The
explicit negative fixture for an ordinary write-safety rejection being
re-enabled, and the remaining unmatched-suffix/context/operand negative cases,
are still outstanding; do not treat these passes as completing the full
negative-validation checklist or Gate 7g. Fresh full two-recording Bolo output
also compiled and replayed both supplied key files for 7,500 frames without an
unsupported-local-generation report. This confirms those bounded cases still
generate and run, not full interpreter parity.

**Chained continuation follow-up (2026-12-09):** Combined Bolo run-data exposed
a long local entry at `$0E2F` whose fall-through reaches an independently
eligible dispatcher at `$0E32`, then a further independently eligible RTS
variant at `$0E35`. The changed-opcode coverage check previously considered
only the immediate suffix; it rejected `$0E2F` because the `$0E35` RTS opcode
was not present in the `$0E2F` long-body signatures. Factoring now defers
changed opcodes at or beyond the split, validates each against complete,
execution-backed options at that exact downstream PC, and requires compatible
overlapping context and matching source-state constraints. Those downstream
constraints are included in prefix write-safety. Pending factors are checked
in reverse address order so an independently accepted later continuation is
available when validating an earlier one.

The regression now includes a three-stage STA/RTS layout and confirms that
the first entry is emitted as a fall-through prefix while independently
dispatching its downstream entries. Interpreter/generated RAM, registers, and
probes are compared for all three recorded paths. The original follow-up
assertion failed only because its grep searched for `case 0x0350 {` although
the generated C uses `case 0x0350:`; corrected the assertion to match the
actual syntax. The corrected focused test now passes, and the multi-recording
local-generation regression passes. Regenerating the reported combined Bolo
inputs emits a local dispatcher at `$0E2F` with both the STA fall-through
prefix and RTS alternative; the resulting 3.4 MB C source compiles
successfully. This addresses the chained continuation finding, but does not
close the outstanding negative-validation checklist or Gate 7g.

**Downstream opcode regression (2026-12-09):** The chained-opcode check
initially deferred every changed opcode beyond a split, including alternatives
that existing validity logic explicitly classifies as unexecuted. That
over-rejected otherwise safe factors: combined Bolo generation left `$9DED`
and `$9E83` unsupported. Address-scoped diagnostics showed `$9DED` deferred
unexecuted `$9DF0` opcode `$33`; `$9E83` likewise deferred unexecuted variants
past `$9E86`. Keep the established `isUnexecutedOpcodeAlternative` allowance:
defer a downstream opcode only when it is not an allowed unexecuted
alternative, and require those remaining execution-backed alternatives to be
covered by independently eligible downstream entries. This retains the
`$0E2F` requirement without rejecting harmless, unexecuted code-view bytes.

The chained fixture now writes `$33` at `$0356` in a path that returns before
executing that byte, then overwrites it before the later suffix path. The
fall-through regression and multi-recording regression pass. Fresh combined
Bolo generation now emits local dispatch at `$9DED` and `$9E83`; the generated
C compiles and both all-key recordings replay for 970 frames without either
reported unsupported-local-generation error.

Still required before Gate 7g: finish the source-shape,
cycle/yield/debug/probe review for all accepted split paths and keep the
unmaterialized Bolo continuation suffix as an explicit fail-closed limitation.
The Bolo `$0D57` shortest-prefix dispatch check is complete; full Bolo runtime
parity is not claimed.

### Deferred TODOs: emulator keyboard exploration

These are emulator and evidence-collection improvements, separate from the
Phase 7g acceptance criteria.

- **TODO: Explore keyboard-dependent paths from emulator state.** Investigate
  an emulator-side mode that snapshots execution when a pending keyboard value
  is read from `$C000`, forks the machine state across candidate 7-bit ASCII
  values (including control codes), and executes each fork under explicit
  instruction/frame and fork-count budgets. Record the resulting instruction
  coverage and source-to-target edges so decompilation can discover
  keyboard-selected dispatch paths without a separate recorded run per key.
  Keep this synthetic exploration evidence distinguishable from ordinary
  observed run-data; define how it is serialized, consumed by disassembly and
  IR generation, and prevented from being reported as a real execution.
  Validate with a deterministic keyboard-driven dispatch fixture and verify
  that ordinary collection and existing run-data behavior are unchanged.
- **TODO: Support control-character input in interactive `a2emu`.** Trace
  keyboard events from the windowed frontend through the shared input path.
  Translate Ctrl+letter combinations to their ASCII control values (for
  example, Ctrl+S to `0x13`) instead of queuing the letter's printable ASCII
  value; preserve unmodified key behavior. Cover the full Ctrl+A–Ctrl+Z
  mapping, and determine whether the frontend can reliably represent other
  control-key combinations such as Ctrl+Space or punctuation controls. Test
  that Ctrl+S and S remain distinct, that a queued control value reaches the
  emulated keyboard latch unchanged, and that keyboard-input behavior in the
  other frontends is not unintentionally altered.

### Phase 7h: large replacement views and whole-dispatch transitions

This phase adds the separate large-replacement mechanism on top of 7f and
7g; it is not a per-basic-block switch replicated across a long range. The
base Bolo relocation and EOS disk-loaded code are representative workloads,
not patterns or addresses to recognize specially.

- **[TASK 7h.1] Investigate large-transition evidence.** Inspect available
  base Bolo and EOS image/recording pairs and the collector's actual segment
  and execution evidence. Report changed address extents, instruction
  coverage, gaps, incoming/outgoing entries, mapping and the chronology that
  is actually known. Determine whether a large replacement is fragmented
  across saved generations and whether execution occurs while it is being
  installed. Do not align recordings from different images or infer a
  complete write log or atomic commit from segment order.
- **[TASK 7h.1a] Compare compatible recordings.** For available recordings
  of the same image, compare startup context and large replacement regions,
  actual evidenced writer/overwrite conditions and resulting code/mapping;
  separately compare the local options each recording exposes. Record
  overlap, disagreements, gaps and provenance without requiring matching
  cycle counts or generation indices. State whether the collector evidence
  can establish the hypothesized common transitions; collect or inspect
  additional real-run evidence only if needed and available.
- **[DECISION 7h.D1] Choose discovery and promotion.** Define a deterministic,
  measurable policy for grouping evidenced changes into a coherent large
  replacement, including fragmented observations, overlaps, gaps and
  uncertain boundaries. Compare footprint, changed instruction/body counts,
  number of local dispatches and estimated emitted/runtime cost; choose a
  threshold only from measured tradeoffs, with documented tie-breaking and
  fallback. Specify how to distinguish a broad replacement from many
  independent small patches. If evidence cannot establish a supported view
  and transition, keep a safe local representation or reject affected
  execution explicitly; never promote on size alone as proof of atomicity.
  Define how independently reconstructed compatible histories align matching
  views and union evidenced small options without importing another file's
  chronology. Retain separate views or reject unresolved conflicts.
- **[TASK 7h.2] Construct successor views.** Use a real replacement or a
  minimal extraction of one to implement the chosen view construction. Derive a full
  successor from its predecessor, retaining unaffected fixed code and valid
  outside option sets; remove predecessor fixed bodies and option sets in
  the replaced region and insert only supported replacement code. Test
  relevant boundaries, later local alternatives and restoration when
  supported by actual evidence or required to validate the representation.
  Preserve per-view entry/edge/mapping and provenance semantics and share
  immutable data without aliasing mutable updates.
- **[DECISION 7h.D2] Define runtime transition and emission.** Specify how
  actual writes and mapping changes invalidate relevant view and local
  validity, how a complete candidate is distinguished and validated at safe
  execution boundaries, and how unknown, partial or ambiguous states fail.
  In particular, unaffected common code may execute during installation
  without committing to a guessed view. Define cross-view calls, returns,
  dynamic targets, same-block writes, reset, host mutations, cycle/yield and
  probe boundaries; prevent stale cached choices and recursive dispatcher
  growth. Specify handling of transitions back to a prior view and of
  unrelated recording histories. A one-write sentinel is not a proof of
  complete installation.
- **[TASK 7h.3] Emit self-contained PC dispatchers.** Emit one logical PC
  case set per supported full view, including inherited surviving code and
  local choices as well as replaced code. A separate function per view is
  one possible implementation; shared code is allowed if each view remains
  complete and execution semantics are unchanged. Add safe runtime selection
  and transfer without relying on generation sequence numbers. Show generated
  snippets for fixed code, replacement, local alternatives and transfers;
  verify small changes alone do not create a full dispatcher per checkpoint.
- **[TASK 7h.4] Test installation and control flow.** Exercise observed
  multi-block replacement and interaction with surviving code, using a
  focused extraction when faster. Add partial-installation, restoration,
  invalid/ambiguous signature or old-option leakage checks as needed to
  validate the chosen safety invariant or reproduce actual behavior, not
  to require support for arbitrary hypothetical writes. Compare observable
  interpreter state and events at equivalent boundaries; unsupported tracked
  partial states must fail before stale code executes.
- **[TASK 7h.5] Validate representative workloads and cost.** With compatible
  evidence, compare unpatched Bolo startup relocation separately from
  gameplay, then an EOS replacement when its prerequisites are available.
  Report actual reached checkpoints and gaps; use `a2run` as cycle oracle.
  Measure view count, case and local-option counts, source/object sizes,
  generation/compile time, peak RSS and replay cost for 512/4096/8000 and,
  only within a documented resource budget, the full recording. Compare
  against the same 7e inputs and report diagnostics and failures separately.
  Where compatible multiple recordings are available, verify corresponding
  large views and each recording's newly evidenced local options; report
  missing proof and unsupported divergent transitions.
- **[TASK 7h.6] Consolidate.** Remove replaced experimental state/selector
  and dispatch machinery where no supported path or pending comparison needs
  it; document anything intentionally retained and its removal gate. Keep
  common emitters, explicit errors and correctness-critical write tracking.
  Update the living design with approved semantics and measured limitations.

**Gate 7h:** Review promotion evidence, threshold tradeoffs, complete
per-view source shape, partial-write and restoration safety, representative
parity and measured resource scaling. Do not enable a whole-view transition
by default solely because a generated program compiles.

### Phase 8: IR and IR-C

- **[DECISION 8.D1]** Map semantic bodies and validity operations to existing
  IR or specify the smallest needed new IR operations. Include complete
  code views, local options and safe view transitions, and specify versioned
  entry identity and failure behavior before changing `GenIR`. Identify
  generation analysis and data-structure processing in `PrintSimpleC.cpp`
  that both backends actually need; factor it into shared code as IR-C
  integration establishes commonality. Keep Simple C-specific formatting and
  emission in its writer, reuse existing shared helpers, and remove redundant
  processing rather than duplicating it or introducing a speculative framework.
- **[TASK 8.1]** Add an IR test for one shared body and distinct bodies at
  one PC. Implement body/entry construction without enabling a default.
- **[DECISION 8.D2]** Audit SSA, DCE, CFG simplification, liveness and IRC1
  lowering; specify side effects and ordering barriers for writes and
  validation. Identify unsupported transformations.
- **[TASK 8.2]** Add an optimization regression showing a tracked write
  remains before validity selection. Implement the approved effect model and
  run the relevant IR tests.
- **[TASK 8.3]** Add IR-C tests for an untracked writable single body, a
  single body requiring validity, and two local alternatives; compare
  interpreter registers, RAM and cycle events under the recording assumption.
- **[TASK 8.4]** Add independent-site, same-block and overlay cases, one at
  a time, including unknown rejection and simplified page-cross cycle parity.
  Include a large replacement with surviving code, local options in the
  successor and partial-installation rejection. Test the relevant
  optimization levels and ordering across view transitions.
- **[TASK 8.5]** Generate and run an available `decoded/` program through
  IR-C as early as its supported subset permits; compare useful execution
  checkpoints with `a2run` and report the first blocker and evidence gaps.
  Measure output, compile and execution costs on the same bounded real
  workload and focused fixtures. Present optimized IR/C snippets, extracted
  shared analysis and remaining backend-specific processing at Gate 8.

### Phase 9: representative validation and cleanup

- **[TASK 9.1]** Run the directed and ordinary no-option regressions. Record
  exact commands and independently report any pre-existing failure.
- **[TASK 9.2]** Generate and replay bounded base-image Bolo startup and
  gameplay checkpoints if the necessary recording/input is available.
  Compare state and cycles with `a2run`, not external CSV cycle counts.
- **[TASK 9.3]** Run an available non-Bolo example; record missing
  prerequisites instead of weakening acceptance or adding special cases.
- **[TASK 9.4]** Compare source/table/object bytes, generation/compile cost
  and runtime with the identical phase 1 sample. Report the 10x/4x targets
  separately from correctness results.
- **[TASK 9.5]** Investigate retaining why each generated block starts and
  emitting a concise comment where useful. Candidate reasons include program
  entry, branch target and recorded generation-change split; inventory other
  reasons and cases with multiple causes before choosing a representation.
- **[DECISION 9.D]** Review parity, measured costs, missing coverage and
  whether obsolete reference/instrumentation code can be removed. Remove only
  after approval and rerun affected tests. Stop at Gate 9.

### Phase 10: unified default

- **[TASK 10.1]** Build a CLI/workflow matrix for no run-data, older/empty
  run-data, `--no-gen`, ROM, language card, `--code-at`, `--inline-str`, and
  flag ordering. Record current behavior with focused tests.
- **[DECISION 10.D]** Review gaps in those workflows, mapping semantics,
  unknown-code behavior and the proposed compatibility alias. Specify any
  intentional change and required support before switching the default.
- **[TASK 10.2]** Route one-body inputs through the shared inventory and
  emitter under the experimental mode. Test no-run-data and existing
  supported workflows without weakening fail-closed behavior.
- **[TASK 10.3]** Route multi-body inputs through the same experimental
  emitter as one-body inputs. Test the emitter through the experimental
  selection; the existing flag-absent CLI still uses the old default here.
- **[TASK 10.4]** Make the unified path the Simple C default and retain the
  flag as an alias. Test flag-present/absent equivalence and standalone flag
  action selection. Preserve `--no-gen` semantics; run the workflow matrix.
- **[TASK 10.5]** Remove obsolete separate emitters and comparison code.
  Run focused and ordinary regressions; compare one-body output/runtime with
  the baseline and explain required validity costs.
- **[TASK 10.6]** Update CLI help and user documentation. Defer an equivalent
  IR-C default transition until its own Gate 8 and compatibility checks pass.
  Present results at the final gate.
