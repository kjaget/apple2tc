# Generation-aware Simple C: implementation history

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and motivation; it is not an active plan and has no outstanding work. The
> generation-aware output it describes (`--generation-local-validity`) evolved
> into the default `--simple-c`, `--ir` and `--irc1` output; the option itself was
> removed. Details that newer plans contradict are out of date. For the current
> design see the [replacement-regions](2026-12-12-replacement-regions-plan.md),
> [language-card](2026-12-12-language-card-generation-plan.md) and
> [IR and IR-C](2026-12-13-ir-generation-plan.md) plans; open work is in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

## Status

This document began as the implementation plan for replacing the original
whole-state generation emitter. That work is complete. This file is retained as
a short historical record of the settled design; it is not an active task list.

The iteration history was closed on 2026-12-11 after the code-simplification
and generation-performance plans. Open follow-up work now lives in
[Generation follow-up implementation plan](2026-12-11-generation-follow-up-plan.md).
Performance investigation and final measurements are recorded in
[Generation-aware generation performance plan](2026-12-11-generation-performance-plan.md).

## Final design

The implemented generation path is a variant-table planner followed by a
small Simple C emitter. `VariantPlan` is backend-independent: it produces
virtual blocks, interned body IDs, and per-entry site tables mapping observed
byte tuples to body IDs. Simple C formatting remains in
`tools/apple2tc/PrintSimpleC.cpp`.

For each generation-capable invocation:

1. Each `--run-data` source is reconstructed independently from generation
   zero through its saved segments.
2. Equivalent generation states are canonicalized within that source.
3. Materialized states are disassembled and their compact blocks are shared.
4. `InstructionVariants` supplies alternate opcodes and dynamic operand
   offsets.
5. Variable sites split and distinguish virtual blocks.
6. Equivalent decoded bodies are interned.
7. Each PC entry receives a plain body, a site table, or an unsupported marker.
8. Generated C selects a body from the runtime byte tuple and fails closed when
   the tuple was not represented by the recording.

The planner does not merge generation timelines across run-data files. It may
reuse an exact observation across files, but source aliases and per-file first
observations remain distinct. Input ordering is normalized so compatible
recordings produce deterministic output.

The runtime format no longer uses the removed `a2_local_*` validity types,
`LocalValidityUnits`, semantic bodies, or the old write-maintained signature
resolver. Site selection is emitted directly from compact arrays and
`select_variant`.

## Recording and coverage contract

Run-data is evidence, not a complete model of every Apple II execution:

* `generations[].code` contains cumulative saved code segments.
* `FirstInstructions` records the first observed instruction at a PC.
* `Branches` and `BranchTargets` provide observed control-flow evidence.
* `InstructionVariants` records changed opcode bytes and operand byte offsets
  for PCs that can vary.
* `BaseStats.startRegs` and machine-mapping fields define startup context.
* `Disk2Mounted` is required by current generation output. It records whether
  either Disk II drive was mounted at collection start.
* `LanguageCardStart` exists for the separate `--language-card` workflow, but
  generation-aware operation remains incompatible with language-card mapping
  until the follow-up plan is completed.

The current compact schema removed `ExecutedInstructionVariants` and
`GenerationInstructionEvidence`. `tools/runtrim.py --compact` converts the old
generation evidence into global `InstructionVariants`, removes the obsolete
keys, and removes code bytes unchanged from the preceding saved generation.
For a legacy recording without `Disk2Mounted`, use
`--disk2-mounted=true|false` while compacting. See [Probe language and run
data](../probes.md#generation-run-data-json).

An unwritten or unobserved PC is not proven immutable. The current contract
omits a guard when the recording contains no evidenced opcode alternative.
This is intentionally a recording-coverage assumption: an unrecorded
modification can execute stale generated code without a diagnostic. Tracked
opcode alternatives, dynamic operands, conflicting layouts and unsupported
mappings continue to fail closed.

## Multiple run-data files

Repeated `--run-data=PATH` options are accepted. Each file retains its own
generation chronology and source provenance. The CLI validates:

* startup registers;
* `Disk2Mounted` and language-card startup mapping;
* each recording's required structure and evidence;
* that no source image identity can be verified.

Compatible recordings are sorted by path for deterministic output. The first
compatible source supplies the generated prologue's run-wide startup fields;
the remaining sources contribute independently reconstructed observations.
No transition is inferred between the final state of one file and the first
state of another. Startup fields are equality-checked, not synthetically
combined. A follow-up task will audit the remaining `BaseStats` fields and
make the precise multi-source startup contract explicit.

## Completed phases

### 1. Baseline and contracts

Established interpreter comparisons, small self-modifying fixtures, exact
startup handling, and fail-closed behavior for unsupported variants.

### 2. Variant representation

Replaced semantic-body and local-validity machinery with decoded virtual
blocks, exact body interning, site addresses, and body rows.

### 3. Split and overlap behavior

Added fixed and variable block splitting, fall-through handling, same-block
writes, overlays, dynamic operands, independent sites and invalid-row
filtering. Focused tests cover the supported classes.

### 4. Multi-recording generation

Implemented repeated run-data paths, startup compatibility checks,
source-local reconstruction, exact observation reuse, source provenance and
order-independent output.

### 5. Loading and serialization cleanup

Cached each exact recording path once per invocation, removed obsolete
per-variant payload parsing, and added the compact run-data conversion.

### 6. Performance

The
[generation-performance plan](2026-12-11-generation-performance-plan.md)
removed planner instruction copies, added dense evidence aggregation, reduced
retained state and optimized repeated scans. It records the final benchmark
matrix and the intentionally skipped risky parallel-disassembly stage.

### Phase 7a: multiple run-data files

This heading is retained as an inbound-link compatibility anchor. The
implemented behavior is described by
[Multiple run-data files](#multiple-run-data-files).

### 7. Improve collection and avoid redundant generation saves

This heading is retained as an inbound-link compatibility anchor. The compact
collector and `runtrim.py --compact` now save only changed bytes and the
compact global `InstructionVariants` evidence.

## Closed limitations and future work

The completed phases deliberately leave:

* automatic discovery of unrecorded dynamic control-flow targets;
* direct processing of a generation-count prefix;
* repeatable decoded-example recording/output tooling;
* emulator keyboard exploration and Ctrl-character input;
* large replacement views;
* IR and IR-C generation;
* making generation-aware generation the default;
* language-card support in generation-aware output.

The active ordering, acceptance criteria and technical expansion for these
items are in
[2026-12-11-generation-follow-up-plan.md](2026-12-11-generation-follow-up-plan.md).

The behavior suite also records one known test failure in the
`site-control-flow` unseen-variant check. It must be reported independently
during final validation rather than treated as proof that variant selection is
complete.
