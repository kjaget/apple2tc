# Generation-aware generation performance plan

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

Do not start by rewriting `GenerationState` canonicalization or by loading
fewer ROM bytes. The baseline shows representative discovery itself is cheap;
retention and post-disassembly processing dominate this workload.

Do not merge generation histories across files. The correct cross-file unit is
an exact planned observation plus source alias, not generation index.
