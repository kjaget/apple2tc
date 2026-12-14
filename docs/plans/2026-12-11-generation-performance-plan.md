# Generation-aware generation performance plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and motivation; it is not an active plan and has no outstanding work. The
> generation-aware output it describes (`--generation-local-validity`) evolved
> into the default `--simple-c`, `--ir` and `--irc1` output; the option itself was
> removed. Details that newer plans contradict are out of date. For the current
> design see the [replacement-regions](2026-12-12-replacement-regions-plan.md),
> [language-card](2026-12-12-language-card-generation-plan.md) and
> [IR and IR-C](2026-12-13-ir-generation-plan.md) plans; open work is in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

## Goal

Reduce wall time and peak resident memory for
`--generation-local-validity` without changing the VariantPlan contract, table
selection, generated C, or Bolo replay behavior.

This plan assumes the S4/S5 work is complete. It does not redesign local-code
validity or reintroduce the deleted provenance/semantic inventory machinery.
All work remains generic; nothing may depend on Bolo addresses or layouts.

The original performance timings in the S4/S5 plan were collected on another
computer. Use the measurements below as the local baseline and use relative
changes for acceptance.

## 0. Status

Mostly implemented.  Skipped ## R3 - parallel representative disassembly
due to risk and current perf is acceptable.

Left timing code in place for future use if needed.

## 1. Local baseline

Commands were run with the existing binary at
`build/tools/apple2tc/apple2tc` and GNU `time -v`.

The one-source command used:

```sh
./build/tools/apple2tc/apple2tc \
  --simple-c --generation-local-validity \
  --code-at=decoded/bolo/bolo-1-code-at.txt \
  --run-data=decoded/bolo/bolo-patched-3-first256.json \
  decoded/bolo/bolo-patched.b33
```

The four-source command added the other two first256 files and
`exploration-20261211-072523-259895/run-000-digits-07-all-keys.json`.

| Input | Canonical states retained | Wall | Peak RSS | Output | RSS at last state | Emit time / RSS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `bolo-patched-3-first256.json` | 37 | 2.73 s | 49 MiB | 1,101,119 B | 19.1 MiB | 1.80 s / 48 MiB |
| three first256 files | 109 | 8.49 s | 134 MiB | 1,138,222 B | 60.5 MiB | 5.81 s / 131 MiB |
| exploration file alone | 553 | 35.27 s | 523 MiB | 1,163,404 B | 235 MiB | 24.41 s / 523 MiB |
| three first256 + exploration | 662 | 47.12 s | 728 MiB | 1,328,048 B | 290 MiB | 33.51 s / 660 MiB |

Additional observations:

* The 662-state four-source run emitted 662
  `// Materialized generation state ...` comments. These are approximately one
  header line per canonical representative, not a useful summary.
* The same run printed 10,893 warnings for undefined memory or invalid
  instructions. Nearly all are repeated consequences of disassembling common
  code in many representative states.
* `Filtered unexecuted body` was printed for 82 entries. This is already
  deduplicated by entry, unlike the two decode warnings.
* The generated switch has 2,560 entry cases, 228 keyed entries, and 511 emitted
  body cases. Output size is small compared with the process memory.
* RSS grows by roughly 0.42 MiB per retained representative while states are
  being produced. That is far larger than one 64 KiB projection and proves that
  a full `Disas` object and its associated maps/vectors are being retained for
  each representative.
* Planning alone (the emit phase) increases RSS by roughly 438 MiB over the
  290 MiB retained-state baseline in the four-source run.
* `/usr/local/bin/perf` is available and works on this machine after setting
  `perf_event_paranoid=-1`.

### CPU profile

`perf record -g` and `perf report` were run on the four-source workload. The
profile contains 195,000 samples and approximately 254.6 billion cycles. The
dominant cumulative application costs are:

| Cumulative cycles | Function/group |
| ---: | --- |
| 69.36% | `SimpleCGenerationPlan::emitKeyed` / `printSimpleCGeneration` |
| 23.94% | `variant_plan::internBodies` |
| 21.54% | `Disas::run` |
| 11.79% | per-entry/lambda safety scanning inside `emitKeyed` |
| 10.74% | `variant_plan::collectVirtualBlocks` |
| 8.75% | `variant_plan::buildSiteTables` |
| 8.65% | `variant_plan::computeDynamicOperands` |
| 8.31% | `Disas::cacheDisassemblyBodies` |
| 6.57% | `Disas::identifyAsmBlocks` |
| 6.16% | `markUnmaterializedFirstObservations` |
| 4.09% | `variant_plan::collectOpcodeEvidence` |
| 3.80% | `Planner::sourceInstructions` |

Within body interning, approximately 20.6% of total cycles are attributable
to `std::map<BodyKey, int>::find` and approximately 19.9% to
lexicographic `BodyKey` comparison. This is not merely allocation overhead:
repeated ordered-tree searches compare complete instruction vectors for most
virtual blocks.

The hardware-counter run recorded:

```text
245,312,443,821 cycles
445,687,922,963 instructions (1.82 instructions/cycle)
 70,850,776,350 branches (0.85% branch misses)
  2,039,011,277 cache references (7.40% misses)
```

Thus the first CPU targets are the ordered body interner, safety scans, and
dynamic-operand/virtual-block construction. The first RSS targets remain
retained `Disas` objects and planner-owned instruction copies. The profile
does not justify optimizing generated-C formatting yet.

## 2. Current ownership and likely cost centers

The current pipeline is:

1. `apple2tc.cpp` loads every `RuntimeData` object.
2. `findGenerationStateRepresentatives` canonicalizes each source separately.
3. `apple2tc.cpp` materializes and retains one `Disas` per source-local
   representative.
4. Every retained state disassembles the complete reachable layout, compacts its
   `AsmBlock` map, and keeps state-specific metadata.
5. `emitKeyed`:
   * scans all states to build opcode evidence;
   * copies all decoded instructions into one `StateCode` map per state;
   * copies decoded compact blocks again into `Planner::decodedSourceBlocks`;
   * interns body keys;
   * builds site unions and row maps;
   * performs safety checks and emits output.

The following structures are the primary suspects, in priority order:

1. **All representative `Disas` objects remain live until output completes.**
   This retains per-state disassembly state, a 64 KiB memory image, maps, sets,
   branch overlays, labels, self-modification data, and compact handles.
   Canonicalization currently saves generations, but the materialized
   representatives still cost far more than a sparse projection.
2. **The planner copies state-major decoded instruction inventories.**
   `StateCode`, `decodedSourceBlocks`, and temporary/per-unique `BodyKey`
   vectors repeat the same compact-block instruction bodies even though the
   compact block store and disassembly body cache already share many of them.
3. **Each run-data source is canonicalized in isolation.**
   This is correct for chronology and source-local first-observation checks,
   but common observations are redisassembled and revisited independently.
4. **ROM and fixed input blocks are revisited for every state.**
   The planner sees the same immutable instructions repeatedly even though
   bytes at or above the ROM/input ranges cannot have variants.
5. **Diagnostics are per representative.**
   Decoder warnings dominate stderr on large runs, but contain little
   additional information after the first occurrence at a location.
6. **Site-table and dynamic-operand construction are repeated scans.**
   They are probably smaller than retained-state and planner-copy costs, but
   should be measured rather than assumed. The initial profile attributes
   8.65% to dynamic operands and 8.75% to site tables, so both are worthwhile
   after body interning.
7. **The ordered body interner performs expensive full-key comparisons.**
   `std::map<BodyKey, int>` accounts for about 24% cumulative time, with
   roughly 20% spent traversing and lexicographically comparing complete body
   keys. This should be replaced with an exact hash-bucket interner.

## 3. Non-negotiable invariants

Every implementation task must preserve:

* source order independent output for the same canonical set of observations;
* body and row ordering required for byte-identical generated C;
* the source-local first-observation safety check;
* fail-closed handling for unseen site tuples;
* the distinction between an unmapped byte and a known zero byte;
* exact `invalid`/`misaligned` and fallthrough semantics;
* dynamic operand bytes being omitted from body identity and site selection;
* ROM/I-O restrictions;
* the existing unsupported reason text for a given semantic failure;
* no Bolo-specific addresses, limits, or shortcuts;
* the current generated runtime behavior and Bolo replay stopping point.

For equivalence checks, generated-C byte equality is the strongest guard.
Per-representative comments are explicitly not part of the semantic output;
replace them with an optional summary before comparing, or change both sides
under test in a controlled way.

## 4. Working measurement protocol

Keep a compact benchmark matrix:

| Name | Inputs | Purpose |
| --- | --- | --- |
| `one-256` | file 3 first256 | quick 3-second feedback |
| `three-256` | files 3/4/5 first256 | multi-source behavior with little state cost |
| `explore-000` | run-000 digits-07 all-keys | representative-count/RSS scaling |
| `four-source` | three first256 + run-000 | primary multi-source benchmark |
| `first8000` | compacted full-semantic file used by S4/S5 | output equivalence and prior-plan comparison |

For each row record:

```text
source count
generation count
canonical representative count per source
state retention RSS
planner peak RSS
maximum RSS
find-representatives / state-disassembly / evidence / dynamic operands /
virtual blocks / bodies / site tables / safety / emit wall times
states, compact blocks, virtual blocks, unique bodies
site observations before and after exact duplicate collapse
generated C size and SHA-256
warning summary
```

Use `A2TC_TIMING=1` and `/usr/bin/time -v`. Save machine-local benchmark output
outside the repository. Do not commit large generated C or profiling files.

## Stage P0: make the bottlenecks measurable

**Gate:** Complete P0 before deciding how aggressively to change representation.

### P0.1 Add planner phase timings

In `SimpleCGenerationPlan::emitKeyed`, add `a2tc_timing::Timer` reports around:

1. opcode evidence collection;
2. dynamic operand/state-code construction;
3. virtual block collection;
4. body interning;
5. site-table construction;
6. safety checks;
7. prologue/table output;
8. body/switch output.

Report elapsed time and RSS from the existing helper. Keep this behind
`A2TC_TIMING`. Do not add unconditional text to normal stderr.

Acceptance:

* generated C is byte-identical;
* normal stderr/stdout are unchanged when `A2TC_TIMING` is unset;
* the four-source benchmark produces all phase rows and one final peak value.

### P0.2 Add opt-in structural counters

Add a small `A2TC_TIMING=1` summary, not a permanent object graph, containing:

* state count and per-source representative count;
* compact blocks visited and unique compact handles;
* state-code entries;
* decoded planner source-block entries and instruction count;
* virtual-block count;
* unique body count and interner attempts;
* candidate observations, exact-duplicate observations, final table rows;
* variable sites, dynamic operand PCs, keyed entries, unsupported entries.

Use `uint64_t` counters. The first report is diagnostic even if incrementing
counters requires a temporary local view into structures.

Acceptance:

* all counters agree with an independently calculated small-fixture unit test;
* no generated output change.

### P0.3 Attribute retained-state RSS

Temporarily, or behind an explicit development-only counter, record:

* `sizeof(Disas)`;
* `memRanges_`, `asmBlocks_`, `compactBlocks_`, `selfModifers_`,
  `selfModified_`, `observedCode_`, `recordedOnly_`, branch-overlay, and
  label-container capacities;
* the disassembly body cache map size and its signature byte-vector capacity;
* compact store block/handle-map size.

Container **capacity**, not just `size`, matters. A development helper in
`Disas` is acceptable if it is compiled only under existing debug/test guards
and deleted in P6.

Acceptance:

* the reported categories explain at least 80% of RSS growth between the
  first and last `per-state disassembly` samples;
* if they do not, run a heap profiler before implementing representation
  changes.

### P0.4 Add an exact baseline digest test

Store the expected SHA-256 outside generated C fixtures for:

* one focused multi-source generation test;
* the current one-256 Bolo probe;
* the existing first8000 equivalence artifact.

The existing Bolo digests may change when the input files change, so the
canonical test command and input must be named explicitly. The primary
acceptance mechanism remains existing byte-comparison scripts, with Bolo as a
manual large-input check.

The reproducible fixture guard is in
`tests/generation-local-multi-test.sh`: it assembles
`generation-local-multi.s`, collects recordings A/B, generates C from A+B,
and requires SHA-256
`01fe18fed803ebc4374043bc9b610e4e01b5522ee5c3a8e8e6f1a80b8d10271a`.

The canonical Bolo first256 probe is:

```sh
./build/tools/apple2tc/apple2tc \
  --simple-c --generation-local-validity \
  --code-at=decoded/bolo/bolo-1-code-at.txt \
  --run-data=decoded/bolo/bolo-patched-3-first256.json \
  decoded/bolo/bolo-patched.b33 |
  sha256sum
```

Its P1.2 baseline digest is
`13900ce641a1a12b31807562b433be4df6c6d7df2601f4d52bf6fb0f6aa71031`.

### P0.5 Preserve a reproducible perf recipe

For every stage benchmark, also collect:

```sh
/usr/local/bin/perf stat \
  -e cycles,instructions,branches,branch-misses,cache-references,cache-misses \
  ./build/tools/apple2tc/apple2tc ...

/usr/local/bin/perf record -g -o /tmp/apple2tc-stage.perf -- \
  ./build/tools/apple2tc/apple2tc ...

/usr/local/bin/perf report -i /tmp/apple2tc-stage.perf \
  --stdio --sort=symbol,dso --percent-limit=0.3
```

Compare cumulative percentages for the named functions above, not only the
top self-cost symbols. Keep the profile file outside the repository and delete
it when the stage is complete.

Acceptance:

* P2 reports `internBodies` and `BodyInventory::intern` separately;
* P3 reports `Disas::run`, disassembly-body caching, and block identification
  separately;
* P5 reports each global-scan phase separately;
* a function disappearing from the top report is not accepted by name alone:
  the replacement phase must be measured and the output digest must match.

P0.5 baseline result: `/usr/local/bin/perf stat` successfully captured cycles,
instructions, branches, branch misses, cache references, and cache misses.
`/usr/local/bin/perf record -g` successfully captured a 195,000-sample
call-graph profile. The profile was recorded outside the repository and the
dominant cumulative costs are documented above.

## Stage P1: cheap diagnostics and output reduction

This stage is deliberately independent of planner ownership.

### P1.1 Aggregate repeated decoder diagnostics

Change generation-mode diagnostics so identical `(message kind, address)`
warnings are counted and printed once at the end, in address order, with a
count. Preserve the existing per-occurrence text for non-generation mode.

For generation mode, report:

```text
Generation warnings: 999 undefined memory warning occurrences at 12 addresses
Generation warnings: 999 invalid instruction warning occurrences at 34 addresses
```

Follow with address details only when `A2TC_VERBOSE=1`.

Acceptance:

* four-source stderr drops from 10,893 repeated decode lines to a bounded
  summary;
* all tests remain silent unless they explicitly opt into verbose text;
* decoder termination and block invalidity are unchanged;
* no broad catch or hidden suppression of fatal errors.

### P1.2 Replace per-state generated comments with a generation summary

Remove
`// Materialized generation state <index> ...` from generated C. Emit one
brief prologue comment containing source count, generation count, canonical
representative count, and useful planner totals. Keep it deterministic and
independent of absolute input paths if paths otherwise affect output.

Acceptance:

* the four-source output has zero `Materialized generation state` lines and
  one summary;
* body/table/switch bytes remain identical after excluding the header
  summary;
* Bolo recompilation and replay pass.

### P1.3 Consider warning severity separately

Do not classify invalid/undefined observations as fatal merely because they
are common. First determine from P0 counters whether every warning maps to an
already-filtered invalid body. Add a test before suppressing any message not
represented in final table/safety filtering.

P1.3 result: warning severity is unchanged; undefined-memory and
invalid-instruction classes are summarized rather than treated as fatal or
removed. P0 structural counters showed that repeated warning counts are
separate decoder observations, so suppressing a warning without a specific
body/table safety rule would weaken diagnostics. The implementation retains
all warning addresses behind the existing opt-in verbose detail path.

## Stage P2: eliminate planner copies [first major win]

**Gate:** P0 must identify decoded instruction copies as material. Expected
outcome is lower emit-phase RSS with no retained-state redesign.

### P2.1 Replace ordered body interning with exact hash buckets

Most body interner attempts are expected to be duplicates. Replace
construction of an owned `BodyKey` vector and repeated
`std::map<BodyKey, int>::find` calls with:

1. compute an exact deterministic hash from borrowed instructions, successors,
   and flags;
2. maintain hash buckets whose entries refer to the first immutable source
   body;
3. compare every candidate field exactly on a hash hit;
4. assign body IDs in first-seen state/virtual-block order.

The comparison must not use a hash alone. Body IDs, source selection, and
collision behavior must be deterministic. Hash a canonicalized instruction
view directly where possible; if a canonical body key must be materialized
for the first unique body, materialize it once only.

Acceptance:

* all existing `BodyKey` semantics are covered by unit tests, including hash
  collision injection if the test helper permits a supplied hash function;
* dynamic operands, static operands, instruction fields, successors, flags,
  and range boundaries still distinguish bodies correctly;
* generated C is byte-identical;
* cumulative `internBodies` cost falls below 10% on the four-source profile;
* no unbounded per-block allocation is introduced.

### P2.2 Borrow compact decoded bodies instead of copying them

Replace `Planner::decodedSourceBlocks`, which owns copied vectors, with a
borrowed/interned body reference. A virtual block should identify:

* source state index;
* compact-block handle (or an immutable decoded-body pointer shared by the
  compact store);
* instruction begin/end.

Do not copy the `DecodedInstructionBody` into `VariantPlan`.

The compact body remains owned by `CompactAsmBlockStore`, which already
outlives all states participating in emission. Add bounds-checked accessors
at this boundary. Preserve the S4.8.1 invariant that each source compact block
is decoded once.

Acceptance:

* planner decoded instruction count/capacity is zero (or a small fixed
  canonical-test fixture allocation);
* first8000 and multi-source generated C are byte-identical;
* emit peak RSS and virtual-block/body timing are reported before and after;
* `collectVirtualBlocks` and `Planner::sourceInstructions` no longer own or
  repeatedly look up copied decoded vectors.

### P2.3 Remove `StateCode` as a retained object

Rewrite `computeDynamicOperands` to use a streaming scan over compact blocks,
grouped by run-data source, rather than building `std::map<uint16_t, CPUInst>`
for every state.

Prefer a sorted/merged view only for PCs whose operand can actually require
comparison. Keep `recordedOperandChanged` and self-modification evidence as the
first, cheap filters. Compare decoded shape and operand bytes on demand from
borrowed compact bodies and the corresponding state.

Acceptance:

* `StateCode` is removed or private to a focused unit test helper;
* output is byte-identical on the multi-dynamic and multi-operand fixtures;
* P0 reports show the state-code entry allocation disappears.

P2.3 status: implemented with a flat sparse candidate index. One compact-block
pass now records only multi-byte instruction observations by PC and state,
with state-sorted vectors and binary-search lookups for source comparisons.
No per-state `StateCode` map is retained. On the 662-state four-source
benchmark, `state_code_entries` is zero and `sparse_operand_observations` is
3,802,090. Dynamic-operand discovery took 6.313 s, emit took 24.283 s, and
emit peak RSS fell from approximately 508 MiB after P2.4 to 480 MiB. First256
dynamic-operand discovery fell from 305 ms to 263 ms. First256 and
four-source generated-C digests remain byte-identical.

### P2.4 Flatten virtual-block metadata

Profile after P2.1-P2.3. If `std::vector<VirtualBlock>` allocation is material,
store each state's virtual blocks in one slab with offsets, keeping the
existing deterministic state/block order. Keep `successors` at fixed capacity
(a compact block has at most two). Defer this task unless P0/P2 measurements
show at least 5% peak RSS or runtime attributable to it.

P2.4 status: implemented. `VirtualBlock::successors` is now a fixed
two-entry array plus `successorCount`, removing one heap allocation per
virtual block. On the 662-state four-source benchmark, emit peak RSS fell
from approximately 575 MiB after P2.2 to 508 MiB after P2.4, a roughly
12% reduction. First256 and four-source generated-C digests remain
13900ce641a1a12b31807562b433be4df6c6d7df2601f4d52bf6fb0f6aa71031 and
2c62bdf4a711153e5a06239092aa2c8b394151902fabc7d1063f5700601c5369 respectively.

## Stage P3: immutable and source-shared disassembly

**Gate:** Complete P2 even if P3 measurements are more complex; P2 provides a
clean planner boundary on which to build this stage.

### P3.1 Prove ROM/fixed-input blocks do not vary

Add a focused measurement that classifies compact blocks as:

* entirely in immutable input/ROM;
* entirely in mutable RAM;
* crossing a fixed/mutable boundary.

Count repeated block signatures by category and count retained planner work in
each. Add a generic unit fixture with a stable ROM-like block and multiple RAM
states.

Required result:

* no variant site may be introduced in a stable fixed region;
* any current Bolo ROM exception (such as an existing unsupported stub) stays
  byte-for-byte and reason-for-reason.

P3.1 status: implemented and measured on the one-source and four-source
benchmarks. Compact blocks are classified by the writability of every byte:

* first256: 185 immutable visits / 149 unique immutable handles, 90,239
  mutable visits / 4,135 unique mutable handles, 176 crossing visits / 9
  unique crossing handles.
* four-source: 3,310 immutable visits / 2,649 unique immutable handles,
  1,414,713 mutable visits / 7,289 unique mutable handles, 1,638 crossing
  visits / 10 unique crossing handles.

The fixed region is therefore only about 0.23% of block visits. A fixed-block
inventory can remove at most a small number of repeated blocks and is not a
primary RSS/time win. Digests remain unchanged.

### P3.2 Build the immutable block inventory once

Materialize and compact the input/ROM portion once, then let representative
states reference its blocks. State disassembly should start with the fixed
inventory and only add or reinterpret mutable-range blocks.

Do not make the optimization address-range-only in planner semantics. The
representations may use the existing generic writability/mapping information.
The P3 gate must cover:

* an immutable block falling through into mutable code;
* mutable code branching/calling immutable code;
* an observed immutable ROM entry already supported by `disk2ROM`/input-ROM
  rules;
* I/O restrictions.

Acceptance:

* fixed blocks are decoded and copied/inserted once, not once per
  representative;
* generated C and unsupported reasons are byte-identical;
* P0 counters show planner/disassembly work in fixed regions drop to a
  constant plus references.

P3.2 status: not justified by P3.1. Mutable blocks dominate in all measured
workloads, while immutable blocks are already represented by shared compact
handles. A dedicated inventory would add state/provenance complexity without
a measurable gate.

### P3.3 Reuse complete disassembly layouts across equivalent states

Before this task, determine whether the expensive part is decoded-body work or
`AsmBlock` graph construction. If it is graph construction, add an exact
whole-layout cache:

* key it by all inputs that affect reachable block layout, including compact
  body bytes, mappedness/writability, branch overlays, and observed-code
  treatment;
* on a hit, clone only the compact handle vector and required sparse state
  metadata;
* do not deduplicate solely by a 64-bit hash; compare an exact equality key on
  collisions.

If body decoding is the dominant cost but graph discovery is cheap, skip this
task and proceed to P4. Record that decision in the implementation commit.

Acceptance:

* hit rate and retained unique layouts are reported;
* the cache is bounded by unique layouts or existing input lifetime, not by
  raw generation count;
* output, source membership, and safety checks remain deterministic.

P3.3 status: deferred. The existing `CompactAsmBlockStore` already interns
decoded exact compact blocks, and P3.1 shows the main repeated work is in
mutable blocks. P4's compact post-disassembly state view is the next measured
place to deduplicate and release retained layouts. No whole-layout cache was
added until a profile isolates `identifyAsmBlocks`/layout graph construction
as more important than body decoding and state retention.

## Stage P4: retain observations, not live `Disas` objects

This is the highest expected benefit for RSS, but it is more invasive than P2
and therefore follows it.

### P4.1 Define the minimal post-disassembly state view

Add one named `GenerationObservation`/`CompactGenerationState` type containing
only data consumed after compaction:

* sorted immutable input reference plus the representative's sparse overlay;
* mappedness/writability for bytes not covered by the immutable input;
* compact block handles;
* run-data source identity;
* source/recording first-instruction evidence reference;
* generation representative index for diagnostics only;
* ROM/input-range facts needed by safety checks.

Do not retain:

* full `AsmBlock`;
* work queue;
* data labels;
* branch discovery work structures;
* per-state decoder caches;
* duplicate vectors of decoded instruction bodies.

The view must provide bounded, testable `readByte`, `mappedness`, and
`writability` operations. Prefer the existing projection's touched addresses
and values over another 64 KiB copy.

### P4.2 Stream state construction and compact immediately

For each canonical representative:

1. materialize it;
2. run/compact disassembly;
3. convert it to `GenerationObservation`;
4. update shared caches and planner aggregates;
5. release the `Disas`.

Keep a compact source representation needed to emit the canonical body. Do not
keep a full state solely so `emitBody` can call `printSimpleCInst`; refactor
that call to use the immutable compact-body instruction and the
observation-backed operand/mapping queries it actually needs.

Acceptance:

* only the current representative plus aggregate compact observations are
  live while materializing;
* retained-state RSS stops growing with the full `sizeof(Disas)` object;
* all P0 counters remain available from the observation aggregate;
* first8000 and multi-source output are byte-identical.

### P4.3 Deduplicate equivalent observations across run-data files

After P4.1, intern compact observations exactly, while retaining source
membership as a set/bitset:

* canonical memory/mappedness view;
* compact block graph;
* planner-relevant decoded bodies;
* aliases listing which source representatives contributed it.

Do not merge run-data generation numbers or timelines. The source aliases exist
only for source-local first-observation checks and diagnostics. If an exact
observation differs in branch/observed-code context, it must remain separate.

Acceptance:

* a two-file fixture with an identical initial state produces one compact
  observation with two source aliases;
* an additional variant adds only the changed observation;
* source-local unmaterialized-first-observation failures still occur;
* reversing source order remains byte-identical.

P4 status: P4.1 and P4.3 foundations are implemented and unit-tested.
`GenerationObservation` now captures sparse projection bytes, compact handles,
and source identity, and `ObservationInterner` deduplicates exact observations
while merging source aliases. P4.2's streaming capture is added at the
materialization boundary. Transient disassembly structures are released after
compaction while compact blocks, memory, mapping ranges, runtime evidence,
self-modification evidence, and observed-code evidence remain available.

P4.2 benchmark: four-source emit peak RSS fell from approximately 480 MiB
before transient-state release to 266 MiB after release. Generated-C digests
remain byte-identical. P4.3 exact interning is unit-tested; it does not merge
generation timelines or source-local first-observation evidence. P4.4 remains
optional and is not required for correctness.

### P4.4 Optional delta overlays over the first observation

P4.3 may make this task unnecessary. Only implement it if retained sparse
observation values remain material after P4.3.

Represent each source's states as a shared source-zero overlay plus sorted
delta address/value pairs. For planner iteration, compare changed blocks rather
than materializing a copy. Exact byte reads must retain unknown `-1` as a
distinct value.

Do not use generation numbers as the overlay key. Canonical snapshots may skip
generations, and a source's first representative is not necessarily its
generation-zero semantic base.

Acceptance:

* unchanged block observations are referenced, not recopied;
* all canonicalization unit tests pass;
* first256 and synthetic missing-byte fixtures are unchanged.

P4.4 status: deferred until exact observation interning is measured against
full emitter migration; source-zero delta overlays are not needed for P4
foundation correctness.

## Stage P5: avoid redundant global scans

Implement only after P2/P4 expose clean aggregate representations.

### P5.1 Build evidence while streaming representatives

Merge opcode evidence and exact site/entry observations as each state is
compacted. Avoid a final scan that rereads all instructions for every
representative solely to discover changed opcodes.

Keep two distinct products:

* execution/first-observation evidence used to filter;
* planned body/site observations used to construct tables.

Do not merge these into a new evidence graph or restore semantic provenance.

Acceptance:

* generated C unchanged;
* no source-global provenance type is introduced;
* the final evidence phase is removed or reduced to assembly of existing
  aggregates.

P5.1 status: implemented. Each compacted representative contributes only its
opcode byte values to a shared `streamedOpcodeEvidence` map. The keyed emitter
merges this small aggregate with source instruction evidence, first
instructions, initial-image bytes, and recorded generation segments. Full
`GenerationObservation` projections are not retained for this path.

### P5.2 Deduplicate before site reduction

The current entry row map already drops exact duplicate observations. Verify
that planner work before that map is also deduplicated after P4.3. Maintain a
stable encounter order for IDs while hashing exact duplicate
`(entry, site tuple, body ID)` observations early.

Acceptance:

* P0 counters show the sum of candidate observations approaches the final
  unique row/entry relationships on common-state recordings;
* 255-row and greedy site-reduction tests still pass;
* generated rows remain in their existing order.

P5 status: P5.1 and P5.2 are implemented. P5.1 reduced four-source opcode
evidence collection from 2.219 s to 21 ms while preserving peak RSS near
266 MiB. P5.2 now counts only exact unique tuple/body inserts as candidate
observations; in the four-source benchmark candidate observations fell from
1,494,970 to 2,908 and final rows are 2,844. Exact duplicate observations
remain separately counted, differing bodies remain immediate conflicts, and
row/order output is unchanged.

## Stage P6: clean up and validate

### P6.1 Set performance budgets

After P2, derive final absolute budgets from first8000/full compacted inputs.
Until then use relative gates:

* no stage may increase peak RSS by more than 3%;
* P2 must reduce emit-phase peak RSS by at least 25% or document why copied
  instruction vectors were not material;
* P4 must reduce four-source total peak RSS by at least 40%;
* the complete optimization should target under 20 seconds and under 350 MiB
  for the 662-state four-source baseline on this machine;
* retain the prior S8 target of under 10 seconds / 500 MiB for first8000, if
  that workload maps to the same canonical inputs.

These are local engineering targets, not semantic acceptance exceptions.

P6.1 final status: the 662-state four-source baseline is 43.40 s and
347,960 KiB peak RSS (about 340 MiB). It meets the 350 MiB target and P4's
40% RSS reduction: the 728 MiB baseline is reduced by roughly 63%.

The under-20-second target is not met on this machine, and P2's emit/RSS
improvement is the dominant win. The P2 emit-phase RSS reduction was at least
25%: 728 MiB baseline -> about 480 MiB after P2/P3/P2.3. P4/P5 further reduced
four-source emit peak RSS to about 266 MiB.

The first8000 target of under 10 s / 500 MiB is not met:
3:57.25 / 1,311,016 KiB (about 1.25 GiB). The compact full recording is
8:00.08 / 2,526,840 KiB (about 2.41 GiB), within the few-GiB range. These
are targets, not semantic acceptance exceptions.

### P6.2 Full validation

Run:

```sh
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Debug
ninja -C build
tests/run-tests.sh ../build
```

Run from `tests/` as required by the existing script. Also run:

* the existing multi-source, fallthrough, behavior, tracking, and
  canonicalization tests;
* input-order reversal tests;
* one-256, three-256, exploration-only, and four-source benchmark matrix;
* first8000 generated-C byte comparison and Bolo replay;
* the compacted full recording if time permits.

Report:

* wall time, max RSS, output size, unsupported count;
* representative, block, body, table, and row counts;
* generated-C SHA-256;
* Bolo frame and stopping PC;
* any accepted byte difference, limited to the one intentional summary
  header.

P6.2 measured status:

| Workload | Wall | Max RSS | Output | States | Bodies | Keyed | Unsupported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| first256 | 2.32 s | 26 MiB | 1,098,238 B | 37 | 2,698 | 111 | 1 |
| first512 | 2.33 s | 26 MiB | 1,098,238 B | 37 | 2,698 | 111 | 1 |
| first2048 | 36.00 s | 225 MiB | 1,227,964 B | 566 | 2,819 | 202 | 1 |
| first8000 compact | 3:57.25 | 1.25 GiB | 1,712,039 B | 3,377 | 2,962 | 329 | 1 |
| compact full | 8:00.08 | 2.41 GiB | 2,206,304 B | 6,534 | 3,056 | 366 | 1 |
| three256 | 7.50 s | 63 MiB | 1,129,456 B | 109 | 2,770 | 122 | 3 |
| exploration-only | 31.21 s | 196 MiB | 1,117,492 B | 553 | 2,344 | 106 | 2 |
| four-source | 43.40 s | 340 MiB | 1,273,224 B | 662 | 2,927 | 228 | 3 |

Generated-C SHA-256 values:

* first256: `13900ce641a1a12b31807562b433be4df6c6d7df2601f4d52bf6fb0f6aa71031`
* first512: `989bfd62322a50ffb7d677533a8c39eef2c7d6ed28ab3e1122407486aaefaeb4`
* first2048: `fa8df6f8dd9739f67052338369fe89d8b832454053365e165a351da51a1e6b53`
* first8000: `d4850bafe78b5fc9c7fa1f9f05bc16458eb5d8dc57b3db1a3a6d7db319d65f3e`
* compact full: `dafa7c7ac2820a44b498562bb8d423e7812a578f2a8087c1dfbb46d33b2e525d`
* three256: `35a8dadfe47bae94368f60b02de5cd6e92c8b1eead1ce0f03a67a7fbc5de78a6`
* exploration-only: `0cfb395d8cc9969b68c7137f4114857be52e8106b71305c77cd19fb0ae116ab3`
* four-source: `2c62bdf4a711153e5a06239092aa2c8b394151902fabc7d1063f5700601c5369`

P6.2 validation:

* Debug Ninja build succeeds.
* Variant-plan and generation-state canonicalization unit tests pass.
* Multi-source and fallthrough split replay tests pass.
* The full `run-tests.sh` and behavior suite stop at the known
  `site-control-flow` unseen-control-flow variant failure. The remaining
  behavior fixtures listed in the suite pass.
* Input-order reversal and exact multi-source digests remain passing.
* The compact first8000 C compiles and links. A 728-frame replay completed
  with a snapshot at `$9E17`, matching the prior P4/S4 stopping checkpoint.
* Prefix scaling is approximately flat from 256 to 512, then 36.00 s /
  225 MiB at 2048 and 3:57.25 / 1.25 GiB at 8000, so there is no near-linear
  large-prefix result and first8000 remains above the target.

### P6.3 Remove temporary instrumentation

Keep only the phase timing behind `A2TC_TIMING`. Delete:

* temporary object-size accounting;
* diagnostic counters tied to local struct internals;
* any helper whose only consumer was the P0/P3 measurement.

Remove temporary benchmark output and profiler files from the workspace.

## Stage R0: runtime review baseline and measurement

P0-P5 optimized the memory-oriented representation. The remaining runtime
problem is different: long optimized builds spend CPU on repeated
representative disassembly and several planner-wide scans. The following
baseline was collected after P5 from a Debug build and a Release build:

| Workload | Build | Wall | Max RSS | Emit |
| --- | --- | ---: | ---: | ---: |
| one-256 | Release | not a timing bottleneck | use for correctness | small |
| first2048 | Debug | 36.39 s | 225 MiB | not representative of optimized STL |
| first2048 | Release | 4.00 s | 224 MiB | 1.860 s |
| four-source | Debug | 43.40 s | 340 MiB | 24.903 s |
| four-source | Release | 4.82 s | 339 MiB | 2.533 s |
| first8000 compact | Release | 32.91 s | 1.25 GiB | 14.756 s |
| compact full | Release | 71.61 s | 2.41 GiB | 30.833 s |

Release four-source phase time:

```text
dynamic operands       0.766 s
virtual blocks         0.416 s
body intern            0.265 s
site tables            0.395 s
generation safety      0.473 s
body/switch emission   0.129 s
```

Release first8000 phase time:

```text
dynamic operands       6.734 s
virtual blocks         2.499 s
body intern            1.784 s
site tables            2.244 s
generation safety      0.425 s
body/switch emission   0.632 s
```

The current Release profile on four-source attributes about:

* 18% to `computeDynamicOperands`;
* 7% to `buildSiteTables`;
* 6% to `markUnmaterializedFirstObservations`;
* 6% to `decodeInst`;
* 5% to `internBodies`;
* 4% to malloc work;
* 3% to compact-block store operations.

Debug is still useful for cache/allocator defects, but Release is the release
acceptance build. Do not accept a container rewrite because it wins only with
`-O0`.

### R0.1 Split per-state timing into materialization and disassembly work

Wrap separate `A2TC_TIMING` scopes around:

1. state construction/materialization;
2. `Disas::run` branch discovery;
3. `identifyAsmBlocks`;
4. `cacheDisassemblyBodies`;
5. `compactGenerationBlocks`;
6. release of transient state.

The existing `per-state disassembly` timer remains as the total.

Add:

* decoded-body cache hits/misses/signature bytes;
* compact-store inserted/existing block counts;
* decoded instructions and basic-block counts per state;
* one final aggregate line so a 6,500-state run does not require parsing every
  per-state line.

Keep every new measurement behind `A2TC_TIMING`.

Acceptance:

* generated C is byte-identical;
* normal stderr is unchanged;
* first256 reports every phase;
* Release four-source and first8000 reports aggregate state counts and totals.

### R0.2 Establish the short runtime matrix

Use this matrix for all R-stage iteration:

| Fixture | Build | Use |
| --- | --- | --- |
| first256 | Debug + Release | output identity and very fast smoke timing |
| three first256 | Release | multi-source safety and ordering |
| first2048 | Release | representative growth and planner/runtime signal |
| exploration-only | Release | different layout and source shape |
| four-source | Release + Debug | main CPU profile |
| first8000 compact | Release | long-run acceptance |
| compact full | Release | optional final-only check |

Use `runtrim.py` to create a 128/256-generation copy of an exploration file
when a 30-second four-source profile is too slow for an iteration.

For each run report Debug and Release wall/RSS separately, generated-C SHA-256,
representatives, compact blocks, virtual blocks, unique bodies, dynamic
operand PCs, candidate/final site rows, and cache hits/misses.

### R0.3 Freeze correctness oracles

Before R1:

* retain the existing first256 and multi-source SHA-256 assertions;
* capture normalized first2048 output after removing no more than the
  deterministic summary header if that header gains runtime counters;
* capture first8000 and four-source SHA-256 outside the repository;
* run input-order reversal;
* retain the `variant-plan-test` collision, split, row-limit, and greedy-site
  tests.

No R-stage may update an output digest without a documented semantic
requirement.

R0 status:

* R0.1: implemented. `A2TC_TIMING=1` reports materialize/run/compact/observation/
  release aggregates once per generation run, plus the existing per-state
  disassembly total and cache/store aggregate.
* R0.2: implemented as `tests/run-runtime-matrix.sh`. It reports wall/RSS/output/
  SHA-256/summary for first256, three256, first2048, exploration-only, and
  four-source. `RUNTIME_TIMING=1` enables timing output and `RUNTIME_LONG=1`
  adds compact first8000/full.
* R0.3: implemented in the runtime matrix and existing replay tests. The matrix
  asserts first256, first2048, exploration, three256, and four-source digests;
  four-source input reversal is byte-identical; existing multi-source tests
  retain reversal, fail-closed, and replay assertions. Long-run digests are
  asserted when `RUNTIME_LONG=1`.

## Stage R1: remove repeated planner indexing and observation copies

This stage is the highest-confidence Release CPU work. It should be completed
before changing disassembly parallelism.

### R1.1 Replace dynamic-operand observation expansion with a dense aggregator

Current `computeDynamicOperands` retains 3,802,090 state observations in the
four-source workload and 14.433 s on the compact full Release run. The caller
does not need one retained observation per state. It needs only:

* decode-shape conflict validation for the same state/PC;
* recorded/self-modified dynamic evidence;
* the first operand value for each compatible source/PC/shape and a flag when
  a later matching shape differs.

Implement:

1. A reusable 65,536-entry `uint32_t` PC-to-candidate index initialized to
   `0xFFFFFFFF`, plus a vector of compact `PcOperandEvidence`.
2. Each candidate holds at most a small list of source-local shape/value
   records, not one record per state. If more than a fixed small number of
   shapes occur at one PC, append exactly and preserve conflict semantics;
   do not silently cap.
3. A reusable state-stamp array for duplicate decode detection in the current
   state. Advance the stamp per state rather than clearing 64 KiB.
4. While streaming compact instructions, compare shape and up to two operand
   bytes directly against the source-local record. Mark `dynamicOperands` on
   the first differing operand and skip later storage for that PC.
5. Keep generation of the `sparse_operand_observations` timing value, but
   redefine it to report `candidate PCs`, `shape records`, and `instruction
   visits`; the old 3.8-million-observation value should disappear.

Do not reintroduce `StateCode`, generation aliases, or provenance.

Acceptance:

* existing dynamic-operand, multi-operand, and source-local safety fixtures
  pass;
* first256 and four-source C are byte-identical;
* Release four-source dynamic-operand time improves by at least 30% from
  0.766 s;
* compact-full dynamic-operand time improves by at least 30% from 14.433 s;
* peak RSS does not increase.

R1.1 implementation status: completed. `computeDynamicOperands` now uses
a 64 KiB PC index and compact source/shape records rather than one
state-observation vector per PC. Release benchmarks:

* first2048: 617 ms -> 150 ms;
* four-source: 766 ms -> 137 ms in repeated cold/warm runs;
* compact full: 14.433 s -> 1.877 s.

First256, first2048, compact-full, and four-source generated-C digests remain
unchanged. Multi-source and fallthrough replay tests pass.

### R1.2 Split borrowed source blocks without instruction copies

`collectVirtualBlocks` still copies every decoded instruction into
`BlockInstructions` before borrowing the original vector. Replace
`BlockInstructions` in the production planner with a view:

```text
entry
const DecodedInstructionBody &instructions
successors/count/flags
```

`splitVirtualBlock` must accept an instruction iterator/range and refer to the
borrowed body. The synthetic unit-test overload may continue owning a vector.
Do not copy the source vector before splitting.

Acceptance:

* add a test with a three-way split and assert all virtual blocks refer to
  the original vector;
* `decoded_instructions` remains unchanged and no temporary instruction-copy
  counter is needed;
* first256/four-source digests match;
* Release `virtual blocks` improves by at least 15% from 0.416 s on
  four-source and by at least 15% from 2.499 s on first8000.

R1.2 implementation status: completed. Production `collectVirtualBlocks`
now passes `BorrowedBlockInstructions` directly to the split planner and does
not copy decoded instruction pairs. Release first256 virtual-block time was
22 ms; Release four-source moved from 416 ms to 349 ms (about 16%). First256,
four-source, and multi-source digests remain unchanged.

### R1.3 Replace `decodedSourceBlocks` map lookup with state-local slots

Add `sourceSlot` to `VirtualBlock`. Store one ordered vector of borrowed source
blocks per state, then make `Planner::sourceInstructions(state, slot)` an
O(1) bounds check. Keep `sourceBlock` entry separately because ROM safety,
fallthrough lookup, and emission diagnostics use the address.

Retain the `std::map` interface only for the old synthetic tests or delete it
after tests are migrated. Production `DecodedSourceBlockKey` lookup should be
absent.

Acceptance:

* tests cover invalid state/slot and range boundaries;
* the 1.49-million-virtual-block four-source planner no longer performs a
  `std::map` lookup in `sourceInstructions`;
* first256/four-source C is byte-identical;
* `sourceInstructions`, `instructionRange`, and planner virtual-block CPU share
  fall in the Release profile.

R1.3 implementation status: completed. `VirtualBlock` now carries
`sourceSlot`, `Planner` owns per-state source-block slabs, production
`sourceInstructions(state, slot)` is an O(1) bounds lookup, and the address-keyed
map remains only as a compatibility/synthetic fallback. Four-source virtual
block time was 366 ms and first8000 was 2.209 s after source-slot migration;
four-source/fallback output digests remain unchanged.

### R1.4 Remove per-observation site-set allocations

In the first site-table pass, do not call `sitesIn()` into a fresh
`std::set<uint16_t>` for every virtual block. Add a non-allocating iterator
that yields opcode and eligible non-dynamic operand site addresses, then
insert directly into `sitesByEntry[entry]`.

Keep the union behavior and ascending-address order unchanged.

Acceptance:

* all greedy-site, 255/256-row, overlap, and dynamic-operand tests pass;
* no new body/table ordering;
* Release `site tables` improves by at least 15% on four-source and
  first8000.

### R1.5 Hash exact site-row candidates without a fresh tuple vector

The four-source build still visits 1,494,970 duplicate site observations to
produce 2,908 unique relationships. Replace the second-pass tuple allocation
with:

* a deterministic hash of the entry's sorted site addresses and state bytes;
* an entry-local bucket of existing row IDs;
* exact byte-by-byte comparison against the stored row on hash collision;
* construction of the final `std::vector<uint8_t>` only on the first unique
  row.

Preserve the final `std::map<vector<uint8_t>,int>` and its row order. A hash
is never a correctness decision. Test forced collisions.

Acceptance:

* candidate/final row semantics remain unchanged;
* forced-collision test distinguishes differing tuples and detects
  differing-body conflicts;
* four-source generated C is byte-identical;
* malloc samples or site-table time falls measurably on four-source.

R1 implementation status:

* R1.1 completed and committed: 64 KiB PC index plus source/shape records.
* R1.2 completed and committed: borrowed production virtual-block views.
* R1.3 completed and committed: per-state source slots with address fallback.
* R1.4 was attempted and reverted after a pass-alignment `map::at` fatal;
  its set-based per-virtual-block union remains unchanged.
* R1.5 completed and committed: entry-local exact hash buckets in the second
  site-row pass, with exact tuple comparison on collisions.

Release benchmark deltas:

* dynamic operands: first2048 617→150 ms; four-source 766→137 ms; compact
  full 14.433→1.877 s;
* virtual blocks: four-source 416→349 ms; first8000 2499→2209 ms;
* site tables: four-source 395→168 ms; first8000 2244→1275 ms.

## Stage R2: make disassembly/cache lookups O(1) or near O(1)

Use memory headroom only where a profile from R0 shows the cost remains.

### R2.1 Add a packed memory-mapping table

Add a shared `std::array<uint64_t, 2048>` two-bit-per-address table to each
`Disas`:

* `00` unmapped;
* `01` writable;
* `10` read-only.

Update it in `addMemRange`. Use it for `memoryWritability`, mappedness checks,
disassembly-body signature construction, and the hot planner safety queries.
Keep `memRanges_` for range ownership, overlap checking, diagnostics, and
coverage.

Expected memory cost is 16 KiB per retained `Disas`: about 10 MiB for the
four-source run and about 52 MiB for the compact full recording. P2/P4 savings
are large enough to spend this explicitly.

Acceptance:

* mapped/unmapped and writable/read-only tests at `MemRange` boundaries,
  `$0000`, `$FFFF`, I/O, ROM, Disk II ROM, and materialized projection bytes;
* normal diagnostics and `canDecodeCode` behavior are unchanged;
* peak-RSS increase remains below 64 MiB on compact full;
* `findMemRange`/`memoryWritability` CPU time and total Release first2048 or
  first8000 time improve.

R2.1 implementation status: completed. `PackedMemoryMapping` uses a
2048-word 64 KiB address table at two bits per address (16 KiB per `Disas`)
and is updated in `addMemRange`. `memoryWritability`, Disk II `canDecodeCode`,
undefined-memory checks, and disassembly-body context use the packed lookup;
`memRanges_` remains the range authority. Unit boundary tests and first256,
four-source, and multi-source replay/digest checks pass.

If the profiler no longer attributes meaningful time to mappedness lookup,
skip this task.

### R2.2 Replace ordered disassembly-body cache with exact hash buckets

`DisassemblyBodySignature` is currently compared through
`std::map`, including a vector lexicographic comparison. Replace it with an
unordered table keyed by:

* start/end;
* exact memory-byte range;
* mapping/capability/context hash;
* an exact equality collision check.

Store the computed 64-bit body hash in the signature to avoid recomputing on
lookups. Reserve buckets from a measured prior cache size. Consider a
sharded small table if R3 parallelism is later enabled.

Acceptance:

* extend `disassembly-reuse-test.cpp` with forced hash collisions and
  different mapping/observed contexts;
* hit/miss counts remain semantically identical;
* generated C is byte-identical;
* cache signature construction, allocation, and lookup improve enough to
  justify any memory increase.

R2.2 implementation status: completed. `DisassemblyBodyCache` now uses exact
hash buckets with forced-collision coverage and exact signature equality.
Four-source emit changed from 1.508 s to 1.495 s and first2048 emit from
1.860 s to 1.169 s in the measured runs; cache semantics and digests remain
unchanged.

### R2.3 Move opcode evidence collection fully into compaction

The current streamed P5 path still creates `GenerationObservation` and scans
compact blocks to populate opcode evidence. Instead, while
`compactGenerationBlocks` already iterates each `AsmBlock` and decoded body,
merge opcode values directly into a caller-supplied aggregate or a small
per-state map.

Keep `GenerationObservation::opcodeEvidence` only if observation interning
still consumes it; otherwise remove that redundant per-observation map.

Acceptance:

* there is no second decoded-block scan solely for opcode evidence;
* `collectOpcodeEvidence` contains only source/first/generated-segment merging
  and already-streamed values;
* opcode evidence and changed-site sets are identical;
* P5 first256/four-source digests remain unchanged.

### R2.4 Dense source-local first-observation index

`markUnmaterializedFirstObservations` currently builds a per-source
`std::map<uint16_t, vector<Site>>` by walking every virtual block.

Build a compact 65,536-slot first-offset index and a flat `Site` vector:

1. Use the run-data's `FirstInstructions` PCs as the only valid slots.
2. While collecting/interning virtual blocks, append sites for an instruction
   only when its PC is in that first-observation set.
3. Preserve state index and entry.
4. Use a `std::bitset<65536>` or direct table for `dynamicOperands`.

If this cannot be folded into the planner without another complete pass,
skip it and retain the current exact implementation.

Acceptance:

* multi-source unmaterialized operand, stable/unstable introduced block, and
  source-order reversal tests pass;
* no source-local first observation becomes allowed by another source;
* four-source generation-safety time improves by at least 30% from 0.473 s
  Release.

R2 status:

* R2.1 completed: packed memory-mapping lookup and boundary unit coverage.
* R2.2 completed: exact-hash disassembly-body cache with forced collisions.
* R2.3 completed: opcode evidence merges during `compactGenerationBlocks`;
  a redundant per-observation compact-block scan and map field are removed.
* R2.4 skipped: Release generation-safety was 473 ms at baseline and is
  341-363 ms after R2.1-R2.3, below the required 30% improvement target.

## Stage R3: parallel representative disassembly

Do this after R1/R2 serial improvements, because it is the largest
implementation and synchronization risk.

The P6 data shows about 18 s of first8000 and 41 s of compact-full wall time
outside the already-timed planner/emitter phases. Representative
disassembly/materialization is the only large remaining serial block.

### R3.1 Refactor state materialization into an ordered task result

Extract the current loop body into a function that takes:

* source path/index;
* representative generation index;
* shared immutable binary/ROM and projection;
* representative values;
* code-at edges and mapping options;
* read-only shared run data.

Return a `shared_ptr<Disas>` placed into an explicit output index, not push
order. The serial task runner must produce byte-identical state ordering.

Acceptance:

* serial `jobs=1` output and every existing test are unchanged;
* no task captures `Disas`'s mutable global state by reference;
* source/representative index remains deterministic and available in
  diagnostics.

### R3.2 Make disassembly/body/compact caches safe for concurrent use

Prefer sharding over one global lock:

1. `DisassemblyBodyCache`: shard by signature hash, with exact lock-protected
   equality on each bucket.
2. `CompactAsmBlockStore`: protect intern map/deque mutation, or use a
   thread-safe insertion facade that returns a stable handle.
3. Keep all `Disas` state per task.
4. Use only atomics for hit/miss counters.

Do not make `compactBlock()` or planner read methods lock; no planner reads
begin until all workers finish.

Acceptance:

* ThreadSanitizer-style or stress runs at 1, 2, 4, and 8 workers produce
  byte-identical C for three- and four-source inputs;
* repeated 10-run jobs=4 checks produce stable SHA-256;
* cache hit/miss totals equal serial execution;
* compact-block handle insertion order may differ internally, but table/body
  order and output must not.

### R3.3 Add bounded worker control

Add a hidden `--generation-jobs=<N>` option or
`A2TC_GENERATION_JOBS=<N>` environment setting. Start at N=1 by default until
validated. Reject zero and values greater than a fixed memory-safe cap.

Task queue behavior:

* preserve deterministic completion storage by `(source order, representative
  order)`;
* cap the number of materialized workers so transient state does not grow with
  the whole state count;
* execute long/short tasks in source/reprepresentative order; do not merge
  generation timelines.

Budget for this memory-for-speed trade:

* jobs=2: allow first8000 peak up to 1.75 GiB and compact full up to 3.25 GiB;
* jobs=4: allow first8000 up to 2.25 GiB and compact full up to 4.0 GiB;
* reject the worker count/configuration if peak RSS or system-memory
  feasibility exceeds the machine budget.

### R3.4 Benchmark and select the default

Run Release first2048, four-source, first8000, and compact full at 1/2/4
workers. Report:

* wall, user CPU, max RSS;
* speedup from serial;
* body-cache lock contention if available;
* exact output digest;
* replay and unsupported-reason equality.

Make the default greater than one only if:

* four-source and first8000 improve by at least 1.35x with no correctness
  change;
* compact full improves by at least 1.5x, or first8000 improves by at least
  1.6x;
* RSS remains below the explicit budget above;
* the 1-worker result remains byte-identical for debugging.

## Stage R4: consolidate repeated planner scans

Only implement after R1-R3. Profile again; do not preempt a working
parallelism change with more representation churn.

### R4.1 Record reusable virtual-block classifications

While collecting virtual blocks, optionally retain:

* entry decode status;
* body source;
* variable site addresses/slab;
* ROM/fixed-byte scan facts;
* invalid/unexecuted filter state;
* first-observation PC membership.

The second site-table and generation-safety passes should consume these
classifications instead of rereading every compact block and instruction.
This is an aggregate, not a semantic evidence graph: do not add provenance,
generation aliases, or source histories.

Acceptance:

* site-table and safety reasons stay exact;
* no duplicate semantic inventory exists;
* memory cost is reported per virtual block and accepted only if the
  corresponding Release CPU phase falls.

### R4.2 Combine entry opcode/base/safety loops

The current emitter scans compact blocks repeatedly for base mismatches,
entry opcodes, ROM support, observed-code matching, and introduced-block
stability. After R4.1, fold reads that do not depend on the site table into one
deterministic pass. Preserve the exact first reason selected for every entry.

Acceptance:

* all verbose unsupported reasons match before/after;
* generation safety time improves by at least 25%;
* first8000/four-source C and runtime replay match.

## Stage R5: runtime release validation

Run the R0 matrix at Release. Required report:

* Release wall/RSS;
* per-state aggregate and emit phase totals;
* representative/compact/virtual/body/site-row counts;
* dynamic operand candidate/shape counts;
* planner source-slot, source-copy, and decoded-copy totals;
* body-cache hits/misses and compact-store intern hit ratio;
* worker count/CPU/RSS for 1/2/4 jobs;
* generated-C SHA-256 and unsupported reasons;
* Bolo 728-frame `$9E17` replay.

Targets:

* Release four-source remains byte-identical and does not regress from 4.82 s.
* Release first8000 reaches below 20 s.
* Release compact full reaches below 45 s.
* No stage may introduce an unbounded memory structure or restore per-state
  semantic provenance.

R5 final status:

* Worker count: 1 (R3 skipped).
* Release short matrix:

| Workload | Wall | Max RSS | Output | States | Compact blocks | Virtual blocks | Bodies | Rows | Unsupported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| first256 | 0.18 s | 29.5 MiB | 1,098,238 B | 37 | 90,600 | 90,523 | 2,698 | 2,622 | 1 |
| three256 | 0.58 s | 72.8 MiB | 1,129,456 B | 109 | 263,576 | 265,660 | 2,770 | 2,685 | 3 |
| first2048 | 2.99 s | 277.7 MiB | 1,227,964 B | 566 | 1,361,787 | 1,360,652 | 2,819 | 2,746 | 1 |
| exploration-only | 2.18 s | 258.4 MiB | 1,117,492 B | 553 | 1,156,085 | 1,155,498 | 2,344 | 2,309 | 2 |
| four-source | 3.19 s | 396.0 MiB | 1,273,224 B | 662 | 1,419,661 | 1,499,083 | 2,927 | 2,844 | 3 |

* Release long matrix:

| Workload | Wall | Max RSS | Output | States | Compact blocks | Virtual blocks | Bodies | Rows | Unsupported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| first8000 compact | 20.47 s | 1.56 GiB | 1,712,039 B | 3,377 | 8,116,620 | 8,109,863 | 2,962 | 2,890 | 1 |
| compact full | 46.42 s | 3.01 GiB | 2,206,304 B | 6,534 | 15,702,891 | 15,689,708 | 3,056 | 2,979 | 1 |

Final Release phase totals:

* four-source emit: 1.471 s; dynamic 148 ms, virtual 389 ms, body 223 ms,
  site tables 183 ms, safety 352 ms;
* first8000 emit: 7.954 s; dynamic 989 ms, virtual 2446 ms, body 1575 ms,
  site tables 1338 ms, safety 508 ms;
* compact-full emit: 15.836 s; dynamic 2036 ms, virtual 5112 ms, body
  3032 ms, site tables 2593 ms, safety 954 ms.

Final cache counters:

* four-source cache hits/misses: 1,409,713 / 2,977;
* compact-store blocks: 9,948;
* compact first8000 cache hits/misses: 8,098,703 / 2,863;
* compact full cache hits/misses: 15,672,252 / 2,957.

Dynamic operand dense counts:

* four-source candidate PCs 6457, shape records 24890, instruction visits
  4,506,035;
* compact full candidate PCs 6315, shape records 6402, instruction visits
  46,677,446.

Target status:

* Release four-source remains byte-identical and improved from 4.82 s to
  3.19 s.
* Release first8000 is 20.47 s, 0.47 s over the 20 s target.
* Release compact full is 46.42 s, 1.42 s over the 45 s target.
* Both workloads remain close enough to the targets to document, but R3
  parallel disassembly was intentionally omitted.

Generated-C SHA-256:

* first256 `13900ce641a1a12b31807562b433be4df6c6d7df2601f4d52bf6fb0f6aa71031`;
* first2048 `fa8df6f8dd9739f67052338369fe89d8b832454053365e165a351da51a1e6b53`;
* three256 `35a8dadfe47bae94368f60b02de5cd6e92c8b1eead1ce0f03a67a7fbc5de78a6`;
* exploration `0cfb395d8cc9969b68c7137f4114857be52e8106b71305c77cd19fb0ae116ab3`;
* four-source `2c62bdf4a711153e5a06239092aa2c8b394151902fabc7d1063f5700601c5369`;
* compact first8000 `d4850bafe78b5fc9c7fa1f9f05bc16458eb5d8dc57b3db1a3a6d7db319d65f3e`;
* compact full `dafa7c7ac2820a44b498562bb8d423e7812a578f2a8087c1dfbb46d33b2e525d`.

## 5. Executor order and stop points

A simpler model should implement tasks in this order:

1. P0.1-P0.5.
2. P1.1-P1.2.
3. P2.1, because the current profile proves it is the largest CPU hotspot.
4. P2.2 and P2.3.
5. Re-benchmark; stop and report if P0's largest emit allocation was not
   removed.
6. P3.1-P3.2.
7. Re-benchmark and decide P3.3 from evidence.
8. P4.1-P4.3.
9. Re-benchmark; implement P4.4 only if sparse overlays remain a top-three
   cost.
10. P5 only if final profiles still show repeated aggregate scans.
11. P6.
12. R0 instrumentation and Release/Debug baselines.
13. R1.1, R1.2, R1.3; stop if Release planner time is not measurably lower.
14. R1.4 and R1.5 only if site-table profile remains above 5%.
15. R2.1 and R2.2 only if mappedness/cache lookup still appears in perf.
16. R2.3 and R2.4 while preserving exact evidence semantics.
17. R3.1-R3.4; keep the 1-worker path as the default until gates pass.
18. R4 only if post-parallelism emit/safety scanning is still material.
19. R5.

Do not start by rewriting `GenerationState` canonicalization or by loading
fewer ROM bytes. The baseline shows representative discovery itself is cheap;
retention and post-disassembly processing dominate this workload.

Do not merge generation histories across files. The correct cross-file unit is
an exact planned observation plus source alias, not generation index.
