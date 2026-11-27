# Generation-aware code: local validity implementation plan

## Purpose and status

This is a proposed revamp, not a description of implemented behavior. It
supersedes the table-driven-selector recommendation in the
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
new path meets its gates, then makes the unified implementation the default.
It does not claim that IR-C already supports generations.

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

The following are acceptance requirements, including for code that has only
one observed body:

- Never execute stale static instructions. An unobserved write to a single-body
  block is still an error before the affected instruction executes. Lack of a
  recorded alternative is **not** proof that a writable block cannot change.
- A guard can be omitted entirely only with a sound proof that every static
  byte on that path is immutable under all supported CPU, stack, host, probe,
  initialization, reset and mapping operations. Otherwise retain the
  smallest necessary local validity check, or an equivalent safe invalidation
  mechanism. A recorded set of writers alone is not that proof.
- Validate the current visible static bytes needed by the selected body,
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
- First target the existing low-memory subset. Do not silently relax the
  existing restrictions on I/O, upper-memory writes, ROM or language-card
  mapping. Do not fetch opcode bytes through side-effecting I/O.
- Preserve ordinary Simple C and existing debugging, probe and error-reporting
  behavior. Removing instrumentation means removing optional measurement or
  obsolete experimental machinery, not suppressing errors or eliminating
  write tracking required for correct execution.
- A unified generator must support inputs with no run-data or no recorded
  generations, not just recordings accepted by today's opt-in mode. Missing
  observations do not prove immutability or supply unrecorded alternatives.
  Preserve existing supported workflows and make any newly detected unsafe
  execution fail explicitly; document any intentional behavior change.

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

1. **Proven immutable, one body:** emit ordinary fixed code with no
   generation-specific entry guard or dispatch.
2. **Writable, one body:** emit that body directly; keep local invalidation
   and a cheap fail-closed validity check where needed. No generation-choice
   switch is required.
3. **Multiple bodies:** resolve only the relevant local validity unit and
   dispatch on its body ID. Share each body across all supporting states.
4. **Locally composable site inside a body:** represent a small evidenced
   choice locally, only if size, control flow, suffix, cycles, overlapping
   entries and same-block writes are correctly handled. Otherwise retain a
   coupled block/region alternative.

This is a semantic classification, not a rule that every modified instruction
must become its own block. A large overlay can contain many shared blocks and
some changed ones, but copying its bytes must not itself trigger execution or
assume an atomic transition.

### One generator, specialized output

The long-term implementation uses the same body inventory and emission path
for one or many alternatives. Specialization depends on the evidence and
mutability of each entry, not on whether `--generation-aware` was supplied.
One known body needs no generation-choice switch or whole-state candidate
table. If that body is writable, fail-closed invalidation may still be needed;
only proven immutable code can omit it. Thus one-body output should resemble
ordinary Simple C where safe, but need not be byte-for-byte identical.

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
ordinary RAM directly. A unit containing a single known body still needs an
invalid state.

**Cache invariant:** once a unit has been resolved, repeated entries with no
relevant write or mapping change use its cached valid body or cached invalid
result. They must not revalidate the signature, scan code memory, or compare
the tuple on every execution. A writable single-body entry may still need a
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
case 0x3000:                 /* one body, proven immutable */
  CYCLES(0x3000, /* existing block cost */);
  /* fixed translated instructions */
  break;

case 0x4000:                 /* one known body, writable */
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
executing dependent instructions. A write in a body that might alter its
unexecuted suffix requires a targeted continuation or exit before the first
affected instruction. Analyze exact direct ranges where possible; computed
stores, stack writes and overlapping streams require conservative treatment.
The continuation must validate the *remaining* relevant bytes and preserve
the original cycle and debug/probe contract. If a body cannot safely continue
after a changed-length or control-flow variant, leave it at a supported
boundary rather than guessing.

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
Keep the existing `--generation-aware` path available as a reference while
developing a separately selected experimental local-validity mode; choose
and document the CLI spelling during task 1. Do not silently change existing
option behavior. At each gate present actual generated snippets, behavioral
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

**Gate 2:** approve body identity and the inventory. No runtime changes yet.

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

**Gate 3:** review local state invariants, resolution timing, write/entry
costs and shadow results.

### 4. Emit minimal one-body cases and local body dispatch

1. Under the experimental mode, emit the three entry classifications above:
   guard-free only for proven immutable code, direct single-body code with
   local validity where writable, and local body selection for alternatives.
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
5. Test generated source shape: no generation guard on a proven-immutable
   case; no generation-choice switch or whole-state lookup on a writable
   single-body case; body dispatch only where alternatives exist. Check
   semantic behavior, not only helper names or textual counts.
6. Route generation-specific case, validity and dispatch emission through
   the task 1a boundary. Avoid adding generation-mode branches throughout
   ordinary instruction translation when a small shared interface suffices.

**Gate 4:** review C snippets and interpreter comparisons. Do not remove the
old mode yet.

### 5. Preserve tight blocks and handle hazardous transitions

1. Reuse existing write-range analysis to identify stores that may affect the
   current suffix. Emit a targeted continuation only for a possible hazard;
   an unknown computed destination must remain conservative.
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
   user-facing option/support documentation. Replace the old mode or change
   defaults only after human review of compatibility and fail-closed behavior.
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
   explicitly and retain sound validity checks where writable code can be
   changed. Add any mapping-aware support required by existing workflows;
   postpone the default switch if it cannot be made safe.
3. Generate the same Simple C through the unified path with or without the
   compatibility flag. Keep the flag accepted as the proposed alias, not a
   backend toggle; preserve the standalone flag's action-selection behavior.
   Preserve `--no-gen` as an input/evidence policy unless a separately reviewed
   CLI change is made. Remove the old non-generation and generation-aware
   emitter/selector branches only after their behavior is covered.
4. Compare flag-present and flag-absent output and behavior for one-body and
   multi-body recordings. Exercise no run-data, empty/older recordings and
   supported option combinations. Assert that an unknown write to a writable
   single-body block is rejected before stale code runs; verify known dynamic
   operands, initialization, reset and public writes.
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
- Work in checklist order within each phase. Phase 1 and 1a precede phase 2;
  phases 2-5 proceed in order. Phase 6 depends on the phase 2 inventory and
  should not replace the reference path before phase 5 passes. Phase 7's
  collector investigation may proceed after phase 1 independently, but any
  recording-format change requires its own decision and Gate 7. Phase 8
  depends on the approved representation and semantics from phases 2-5.
  Phase 9 requires the applicable earlier gates; phase 10 requires Gate 9 and
  separate compatibility review. Gates remain human review stops.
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
- **[TASK 2.1]** Add the approved descriptor types without connecting them
  to output. Add a focused equality test and build its target.
- **[TASK 2.2]** Add tests distinguishing static operands, instruction lengths,
  entry/exit targets and cycle/probe behavior. Implement equality until each
  test passes; keep dynamic-only operands out of static identity as approved.
- **[TASK 2.3]** Build descriptors for one existing candidate from `Disas`
  blocks. Test block starts and resume entries against a directed fixture;
  emitted C remains unchanged.
- **[TASK 2.4]** Intern descriptors using a hash plus equality. Test duplicate
  reuse and a forced hash collision with unequal bodies.
- **[TASK 2.5]** Inventory all reference candidates, retaining candidate-to-
  body/entry associations. Compare counts and representative bodies with the
  existing emitter; run the focused suite. Stop at Gate 2.

### Phase 3: local validity in shadow mode

- **[DECISION 3.D1]** Specify the signature, unit identity, dirty/invalid
  states and reverse-index invariants, including multiple dependents for an
  overlapping byte. Select a simple reference matcher for tests.
- **[TASK 3.1]** Add a unit test for one writable single-body signature:
  initial match, mismatch, restore and unknown. Implement the reference
  matcher without changing generated dispatch.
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
- **[TASK 3.6]** Add a repeated-entry/cache test with test-only counters:
  after initial resolution, 1,000 unchanged entries add zero full resolutions;
  a relevant change forces at most one lazy resolution before subsequent
  unchanged entries. Check unknown, ambiguity and restoration separately.
- **[TASK 3.7]** Measure synthetic independent-site scaling and write-heavy
  versus entry-heavy workloads. If eager or hybrid comparison needs a
  prototype, keep it isolated and temporary; record code, memory and time.
- **[DECISION 3.D2]** Choose lazy, eager or hybrid policy from the evidence.
  State how invalid results and partial writes are cached and which fast-path
  work remains. Stop at Gate 3.

### Phase 4: local dispatch

- **[TASK 4.1]** Add the approved experimental mode selection without changing
  the existing option's behavior. Test CLI parsing and unsupported options.
- **[TASK 4.2]** Emit a proven-immutable single-body case with no generation
  guard. Test its source shape and interpreter behavior.
- **[TASK 4.3]** Emit a writable single-body case using cached validity and
  no body-choice switch. Test unchanged execution, unknown mutation and
  restore; invalid execution must stop before the body runs.
- **[TASK 4.4]** Emit a two-body local dispatch from the cached unit ID.
  Test both alternatives and unknown/ambiguous results.
- **[DECISION 4.D]** Define the precise evidence and CFG conditions for
  independently composing sites. Specify rejection for unsupported coupled
  or overlapping combinations.
- **[TASK 4.5]** Enable only the approved composition case. Extend the
  existing independent/site-composition fixtures to cover a previously
  unrecorded valid combination and a rejected unsupported one.
- **[TASK 4.6]** Verify source shape and run the complete focused suite;
  present one case of each kind at Gate 4. Keep the reference path.

### Phase 5: continuation, overlays and timing

- **[DECISION 5.D]** Specify continuation identity and cycle/probe accounting
  for same-block writes and changed-length/terminal alternatives.
- **[TASK 5.1]** Apply existing write-range analysis to the experimental
  direct-store same-block fixture. Assert a check at the first affected suffix
  and no extra check for an unrelated direct store.
- **[TASK 5.2]** Cover indirect/indexed same-block hits and non-hits. Compare
  state and normalized cycles/probes with `a2run`.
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

### Phase 8: IR and IR-C

- **[DECISION 8.D1]** Map semantic bodies and validity operations to existing
  IR or specify the smallest needed new IR operations. Specify versioned
  entry identity and failure behavior before changing `GenIR`.
- **[TASK 8.1]** Add an IR test for one shared body and distinct bodies at
  one PC. Implement body/entry construction without enabling a default.
- **[DECISION 8.D2]** Audit SSA, DCE, CFG simplification, liveness and IRC1
  lowering; specify side effects and ordering barriers for writes and
  validation. Identify unsupported transformations.
- **[TASK 8.2]** Add an optimization regression showing a tracked write
  remains before validity selection. Implement the approved effect model and
  run the relevant IR tests.
- **[TASK 8.3]** Add IR-C tests for writable single-body validity and two
  local alternatives; compare interpreter registers, RAM and cycle events.
- **[TASK 8.4]** Add independent-site, same-block and overlay cases, one at
  a time, including unknown rejection and simplified page-cross cycle parity.
  Test the relevant optimization levels.
- **[TASK 8.5]** Measure output, compile and execution costs on the same
  bounded fixtures. Present optimized IR/C snippets at Gate 8.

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
