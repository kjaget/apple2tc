# Generation-aware code: simplification and cleanup plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and motivation; it is not an active plan and has no outstanding work. The
> generation-aware output it describes (`--generation-local-validity`) evolved
> into the default `--simple-c`, `--ir` and `--irc1` output; the option itself was
> removed. Details that newer plans contradict are out of date. For the current
> design see the [replacement-regions](2026-12-12-replacement-regions-plan.md),
> [language-card](2026-12-12-language-card-generation-plan.md) and
> [IR and IR-C](2026-12-13-ir-generation-plan.md) plans; open work is in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

Status: review result and executable task list. Scope is everything added since
`0a0040adf40c8b149d0e766f4a770d7f704e43f0` (`git diff 0a0040a..HEAD`, 94 files,
+18,976 lines). Background: [switching design](2026-11-17-code-generation-switching.md),
[block dispatch plan](2026-11-25-code-generation-block-dispatch-implementation.md),
[local-validity plan](2026-11-26-code-generation-local-validity-implementation.md),
[session context](../../2026-11-23-context.md).

This file is written so that each task can be done by a small coding model one
at a time. Rules for the executor are in "Working rules". Tasks marked
**[GATE]** change observable behavior or design and need the user's decision
first. Everything else is a pure refactor or deletion that must leave generated
C and test results unchanged.

## 0. Ground rules from the project owner (apply to every task)

* **Generality over examples.** Bolo is a source of *classes* of self-modifying
  code, not a spec. No constant, opcode pair, address range, or code shape from
  Bolo (or from any single fixture) may appear in the generator. Supported
  classes, each of which needs a small fixture (section 7):
  1. same-length opcode swap at a site;
  2. different-length variants (an instruction replaced by a shorter or longer
     one, so the following bytes decode differently);
  3. variants with different control flow (falls through vs. ends the block);
  4. blocks of any length with one or more sites at *any* instruction, including
     variants that share the first opcode and diverge at a later opcode;
  5. several independent sites in one block (joint combinations);
  6. a site written by another block or a callee;
  7. a site written *inside the same basic block* before it is executed
     (direct, indexed, indirect, read-modify-write and stack stores);
     (note this can be handled in apple2tc by splitting the block at the
      modified opcode address)
  8. operand-only changes (dynamic operands, not variants);
  9. overlapping instruction streams (a byte that is an operand in one decode
     and an opcode in another).
* **Correctness may not regress.** Generated programs must match the
  interpreter (`a2run`) on RAM, registers, cycles. Failing closed
  ("Unsupported local generation" / "Invalid local code") is acceptable only
  where a class is explicitly listed as unsupported in the plan. Discovery of
  new classes should be documented for future work.
* **Everything else is flexible.** This is experimental hobbyist code. Command
  line switches, JSON keys, test file names, public headers and the
  `--generation-local-validity` option name itself may be changed, renamed or
  removed. Switches added since `0a0040a` other than the generation-aware
  generator are informational/debugging only (`--semantic-inventory`,
  `--generation-state`, `--disk2-rom`) and may be deleted. Old recordings do not
  need to load; convert them with `tools/runtrim.py --compact` (S1.2) or
  re-collect. The latter approach is prefered if there isn't a specific need
  for the .json file to test performance or functionality regressions - don't
  try to make --compact a swiss army knife do-all to fix all existing .json
  files.
* **Leave alone:** the `#if 0` block in `a2_io_poke()` in `lib/a2io/a2io.c` is
  an unrelated experiment by the owner. Do not touch it. Failures outside the
  generation-aware code are out of scope unless a task happens to fix them.
* **Basic block splitting policy.** A basic block is any length. Split only
  when emulated-code correctness requires it (these are examples, not an
  exhaustive list of all possible reasons to split blocks):
  * a block *starts* at a branch/jump/call target, a recorded dynamic target,
    a fall-through after a block-ending instruction, or program entry;
  * a block *ends* after any instruction that can change the PC
    non-sequentially (taken or not taken branch, JMP, JSR, RTS, RTI, BRK);
  * variants whose instructions have different lengths or control flow produce
    different blocks (and can start a block at an address that is not a block
    start in another variant);
  * a store that may write a *site byte of a later instruction in the same
    block* requires a split immediately after that store, because the variant
    must be re-selected before the modified instruction runs (S4.2).
  Never split a block only to make the generated C simpler. Observations such
  as "Bolo's STA chains are one-instruction blocks" are consequences of the
  rules above (each STA is a dynamic call target), not of a convenience split,
  nor can it be extrapolated to STA instructions in other example programs.
* **A variant is identified by opcode bytes only.** The 1-2 operand bytes of an
  instruction never create or select a variant (a changed operand is a
  *dynamic operand* and is read from memory at run time). The opcode byte of
  *every* instruction of a block is a potential site, not just the first.
  Note that opcode byte locations not at the start of a block may be different 
  in different variants of a given block due to 6502 variable instruction length.
  Selection may need several sites (two variants with the same first opcode can
  diverge at a later instruction) - use the full set of variant opcodes within
  a block to identify the variant id.  Partial matches matching some
  opcode bytes from some cases, but no complete match of all opcode bytes of valid
  variant - should fail closed at runtime in the generated C.

## 1. Findings (summary of the review)

### 1.1 What the problem actually needs

A small number of opcodes change because of self-modifying code. Generated
C needs, per block entry, to pick one of N straight-line bodies according to the
current value of the opcode bytes that can vary within that block. The generated
program already owns a flat 64 KB array, `s_ram`, and every emulated store
already goes through `ram_poke_impl()` in
[system-inc.h](../../include/apple2tc/system-inc.h) (including `poke_zpg`,
`push8` and, through `poke`, all indexed/indirect stores), so `s_ram` always
holds "the most recent write to each address". The `s_mem_XXXX[]` arrays are
`const` initial images that are only `memcpy`'d into `s_ram` at start-up; they
are never written and are not a place to track writes.

Therefore the whole run-time mechanism can be: **at block entry, compare the
current `s_ram` values of the block's site addresses against a small table of
the recorded combinations and pick the matching body.** No write hook, no dirty
flags, no cached state, no per-byte index. A block may have any number of
sites, so the table has one column per site address and one row per recorded
combination; each row names a body. Generation time chooses the smallest set of
site addresses that distinguishes the bodies (often one address, sometimes
several) and the table lists the *combinations seen*, so unseen combinations
fail closed.

For readability the generated code calls one tiny helper (about 15 lines, in
`system-inc.h`, no mutable state) instead of an inline `if` chain:

```c
/* system-inc.h */
static inline int select_variant(const uint16_t *sites, unsigned nsites,
                                 const uint8_t *values,   /* nrows x nsites */
                                 const uint16_t *bodies,  /* nrows */
                                 unsigned nrows) {
  for (unsigned r = 0; r != nrows; ++r) {
    unsigned i = 0;
    while (i != nsites && s_ram[sites[i]] == values[r * nsites + i])
      ++i;
    if (i == nsites)
      return bodies[r];
  }
  return -1;
}

/* generated, one small table per tracked entry */
static const uint16_t s_sites_0400[]  = {0x0400, 0x0408};
static const uint8_t  s_values_0400[] = {0xa9,0x60,  0xa2,0x60,  0xa9,0x00};
static const uint16_t s_bodies_0400[] = {0, 1, 2};

case 0x0400:
  switch (select_variant(s_sites_0400, 2, s_values_0400, s_bodies_0400, 3)) {
  case 0: ... break;           /* body for first combination */
  case 1: ... break;
  case 2: ... break;
  default:
    fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
    error_handler(s_pc);
    return;
  }
  break;
```

The exact table layout is up to the implementer (for example a struct per entry)
as long as it is `static const`, one lookup call per entry, and several rows
may name the same body. Real Bolo output
(`decoded/bolo/bolo-patched-combined.c`) shows how small the actual need is in
that program: 419 tracked entries, 378 with two bodies, 41 with one body, none
with more than two, all keyed by one address. Today each is wrapped in an
`a2_local_sparse_resolve()` call backed by constraint tables, views, options, a
per-address binary-search index, dependents lists and a dirty/cached state.
That is one example of the general mechanism above, not a design target.
Prefer the simplest way of representing the variant opcode values unless there's a
compelling reason otherwise (e.g. perhaps implement caching variant ID only
if performance data shows the generated C code is too slow otherwise).

### 1.2 Where the complexity came from

| Area | Size | Verdict |
| --- | --- | --- |
| `include/apple2tc/local-validity.h` (constraints, signatures, views, options, sparse units, index, dirty state, 3 test counters) | 292 lines | Delete. Only `a2_local_sparse_*` and `a2_local_track_write` are used by generated code; the dense `a2_local_unit_t` / `a2_local_reference_match` / `a2_local_initialize` / `a2_local_resolve` path is used only by tests. Every unit is emitted with exactly one "view" (`runtimeUnits[i] = {&runtimeViews[i], 1}`), so the view layer is dead generality. Constraints cover *every byte of every tracked block*, not only the bytes that can vary. |
| `LocalValidityUnits.{h,cpp}`, `LocalValidityIndex.h` | 530 lines | Delete. Builds the above tables. `localCodeOptions()` re-materializes constraint vectors inside an O(n^2) loop. |
| `SemanticBody.{h,cpp}`, `SemanticKey.h` | 760 lines | Delete. Move only the two opcode-observation maps into `VariantPlan` as `OpcodeEvidence`; use the existing planner for first-observation coverage. `ByteEvidence` (about 48 bytes) is created for every byte of every block of every representative state; fields `generation`, `mapping`, `mutability`, `sourcePathIndex`, `Candidate::generation`, `Candidate::sourceFiles`, `MaterializedState`, `Inventory::materializedStates`, `evidenceSourcePaths`, `Inventory::templates` are never read. `findCompactKey()` (the one piece that matches the desired model) has no production caller. |
| `PrintSimpleC.cpp` `SimpleCGenerationPlan`, `emitLocal()` (about 1,330 lines), `buildLocalContinuations`, `factorLocalFallthroughOptions`, `inspectLocalContinuation`, `reportLocalContinuations`, `emitLocalValidity` | about 1,800 lines | Replace with a data-driven planner plus a small emitter (about 400 lines). Real Bolo output uses 64 "fall-through prefix" factor bodies, 0 continuation bodies, and 0 `s_cycles -=` adjustments, so continuation code is unproved and factoring exists only because the constraint model could not tell bodies apart. |
| Run-data JSON `ExecutedInstructionVariants` | 52.7 MB of a 70.1 MB Bolo recording | **Parsed, validated, stored in `RuntimeData`, and never consumed.** Delete everywhere. |
| Run-data JSON `GenerationInstructionEvidence` | 22.8 MB | Consumers use only: PC, the alternate opcode bytes, and which operand offsets changed. That is 391 PCs / 368 (pc, opcode) pairs in Bolo. Per-generation records, executions, instruction index, cycles, registers, firstBytes (duplicate of `FirstInstructions`) and totals are never read. |

### 1.3 Where run time and memory go (measured plus static analysis)

Measured on the current binary, `decoded/bolo/bolo-patched.b33` with
`--generation-local-validity`:

| input | wall | max RSS | output |
| --- | --- | --- | --- |
| first512 generations (5.2 MB JSON) | 1.22 s | 91 MB | 1.35 MB |
| first2048 (7.7 MB) | 1.85 s | 115 MB | 1.35 MB |
| first8000 (20 MB) | **51.3 s** | **4.17 GB** | 1.93 MB |

4x more generations costs 28x the time and 36x the memory, with an almost
unchanged output. Causes, in rough order of expected impact (confirm each with
the instrumentation in task S0.3 before and after changing it):

1. `SemanticInventoryBuilder::build()` (first call in `emitLocal`) creates a
   `ByteEvidence` for every byte of every block in every representative state:
   `R x code_bytes x ~48 B`. For a single recording that inventory is only used
   for `changedOpcodes` / `executedOpcodes`, which `collectSharedEvidence()`
   already returns. Candidates are only needed for the multi-recording checks
   and for the optional JSON report.
2. Each retained representative `Disas` holds `memory_[64K]`,
   `generationByteProvenance_` (`vector<uint32_t>`, **256 KB**, read only by the
   inventory builder), `generationObservedBytes_` (written, never read),
   `recordedOnly_`, plus compact block handles: about 340 KB per state, kept for
   the whole run.
3. `Disas::materializeGenerationState(index)` replays generations `0..index`
   for every representative: O(R x G) work plus three 64K vector
   allocations per state.
4. `findGenerationStateRepresentatives()` hashes and compares a 128 KB
   `Snapshot` (64K bytes + 64K range kinds + a map) for every generation
   (G x 128 KB hashed) and stores a full copy for every distinct state. Only
   addresses that appear in some saved segment can ever differ (83,570 segment
   bytes in the entire 31,462-generation Bolo recording).
5. `SimpleCGenerationPlan::buildCandidateInventory()` builds, for every state,
   a `map<pc, CPUInst>` of all instructions and a `vector<pair<addr,byte>>` of
   all code bytes, then de-duplicates states with a linear scan that compares
   those vectors (O(R^2 x code_bytes)). This de-duplication happens *after* the
   expensive per-state disassembly. Most of the "extra" generations differ only
   in dynamic operand bytes, which do not change generated code.
6. `cacheDisassemblyBodies()` builds a `DisassemblyBodySignature` with five
   byte vectors per block per state to find a cached decode. Decoding a block
   is cheaper than building that key.
7. `LocalCodeOptionRef::materialize()` allocates a vector on every call and is
   called in nested loops (`localCodeOptions`, `localOptionsDistinguishable`,
   `localOptionSourceStates`).
8. JSON DOM peak: `nlohmann::json` for a 70 MB file with 52 MB of dead
   `ExecutedInstructionVariants` numeric arrays is on the order of 1 GB.

### 1.4 Redundant or duplicated data structures

| Structure(s) | Problem | Action |
| --- | --- | --- |
| `Generation::executedInstructionVariants` (+ `ExecutedInstructionVariant`, `branchTargets` per variant, `InstructionBytes`, `collectedInstructionCount_`) | never consumed | delete (S1.1) |
| `Generation::instructionEvidence` (per generation, three `EvidenceCount` each with an `EvidenceSample{bytes, Regs, index, cycles}`) | only the union over generations is used | replace with one global per-PC record (S1.2) |
| JSON `firstBytes` in evidence rows | duplicates `FirstInstructions` | drop (S1.2) |
| `FirstInstructions[].operandChanged` plus evidence `sameOpcodeDifferentOperands` | two encodings of "operand bytes changed" | keep the legacy flag (GenIR uses it), carry per-offset detail in the same compact table (S1.2) |
| `Disas::recordedOperandChanged` vs existing `observedOperandChanged` | same code minus one condition | single helper with a parameter (S6.5) |
| `AsmBlock::decodedBody_` + `DisassemblyBodyCache` + `CompactAsmBlockStore` | two interning layers for the same bodies | keep only the compact store (S3.5) |
| `AsmBlock` and `CompactAsmBlock` plus two near-identical `printSimpleCRange` overloads | duplicated emitter | one emitter over a small block view (S6.3) |
| `sameConstraints` x3, `sameConstraint`, `normalize`, `materialize` | duplicated | all disappear with S4 |
| `RuntimeData::InstructionEvidence` | already the right shape | keep and fill directly from JSON (S1.2) |
| `generation_state::Snapshot` (128 KB) | full-memory key for a few-thousand-address problem | sparse projection (S3.2) |
| `generationByteProvenance_` (256 KB / state), `generationObservedBytes_`, `generationAliases_`, `Candidate`/`MaterializedState` provenance | write-only or only feeding unread fields | delete (S3.4, S5) |
| `SimpleCWriter(std::string*)` text mode and the `fprintf(SimpleCWriter*)` shim | no user of the string mode (left from an abandoned buffering approach) | revert to `FILE*` (S6.2) |

### 1.5 Large structures kept after last use

* `inventory` (first `SemanticInventoryBuilder::build`), `localInventory`, and
  `continuations->inventory` live until the end of `emitLocal`; the first one is
  not used for anything in the single-recording case.
* Per-state `generationByteProvenance_` and `generationObservedBytes_` (see 1.3).
* `Canonicalizer::representatives_` full snapshots until
  `findGenerationStateRepresentatives()` returns.
* `RuntimeData::load()` DOM `root` is correctly freed at return, but is large
  because of dead sections.
* In the collector, every `Generation` keeps two `std::map`s even though they are
  only needed in aggregate.

### 1.6 Collector (`a2emu` / `a2run`) review

* Two parallel save triggers: STA/STX/STY to ordinary RAM save from the new
  write observer; every other memory-writing instruction still saves *before*
  the write from `collectData()` (`deferToWriteObserver`, `explicitStore`).
  Functionally fine; unify later (S2.3, optional).
* `saveGeneration()` writes every currently executed-and-written segment even if
  the bytes equal what an earlier generation already recorded. Bolo shows
  31,462 generations with only 83,570 segment bytes in total, so most are
  repeats. Dropping unchanged bytes is exactly equivalent for the cumulative
  state and is the collection-side answer to "throw out duplicate generations"
  (S2.1).
* Unrelated edits that should be reverted or justified: `BitSet` rewritten from
  raw array to `std::vector` with a "TODO: Benchmark" comment; `a2host_gui`
  now links `engine6502`; ten commented-out `fprintf(stderr, ...)` debug lines
  in `emitLocal` (they record *why* an entry is unsupported, which is worth
  keeping as a real verbose diagnostic, see S4.5); a tracked `decoded/bolo/__pycache__/*.pyc`.
* The new unit-test executables under `tests/apple2tc/` and
  `tests/cpuemu/` are built by CMake but **no runner invokes them**
  (`tests/run-tests.sh` runs only `generation-tracking-test` and the three
  generation scripts). They protect code that this plan deletes.

### 1.7 Baseline at HEAD is not green

`tests/run-tests.sh ../build` (existing `build/` directory, binaries current)
aborts in `generation-local-behavior-test.py` with failures:
`unrelated`, `indirect`, `indexed`, `timing` ("Unsupported local generation"),
`overlay` (probe sites differ), `site-control-flow` (wrong RAM and X, driver
assertions). Later parts of `run-tests.sh` do not run (`set -e`). Section 1.8
explains each; record the exact baseline in S0.1 before changing anything.

### 1.8 Defects found in the generation-local implementation

Diagnosed by regenerating each fixture and reading the generated C. Nothing here
has been fixed. Each item names the minimal reproduction and the plan task that
resolves it.

* **B1. Same-basic-block self-modification is unsupported (class 7, the most
  important gap).** When a store inside a block may write an opcode byte of a
  *later instruction of the same block*, `emitLocal` marks the whole entry
  `Unsupported local generation` (the `memoryWriteMayHitSuffix` /
  `instructionWritesMemory` hazard check). Patch-then-execute is the most common
  form of self-modifying code, so this makes such programs unusable rather than
  wrong. Only a few shapes are rescued by the continuation / fall-through
  factor machinery (`terminal-suffix`, `generic-layout`, `multi-store-code-write`
  pass; the four below do not). Minimal reproduction (this already exists as
  `tests/generation-same-block.s`, and `generation-local-multi-test.sh`
  currently *asserts* the failure `Unsupported local generation at $0300`):

  ```
          org     $300
          lda     #$a2
          sta     $0305          ; changes the opcode at "target"
  target: lda     #$11           ; executed as LDX #$11
          sta     $0200
          jmp     done
          org     $380
  done:   jmp     done
  ```

  Same class, different store kinds (behavior-test cases that fail at HEAD):
  `unrelated` (`generation-local-unrelated-store.s`, an abs store then the
  patching store), `indirect` (`generation-validity-indirect-hit.s`,
  `sta ($10),y`), `indexed` (`generation-local-indexed-store.s`, `sta target,x`
  inside a routine), `timing` (`generation-local-timing.s`). Resolved by the
  split-after-writing-store rule in S4.2 (no special case per store kind). The
  fix also has to flip the `generation-same-block` assertion.
* **B2. Class-4 variants are handled (no defect), for the record.** Two bodies
  that share the first instruction and differ at a later opcode pass today.
  Reproduction used to check (keep as a regression fixture, S7):

  ```
          org     $300
          lda     #$a2
          sta     site
          jsr     routine
          lda     #$a9
          sta     site
          jsr     routine
          jmp     done
          org     $380
  done:   jmp     done
          org     $400
  routine: lda    #$00
  site:   lda     #$11
          sta     $0200
          rts
  ```
* **B3. `site-control-flow` is a fixture/harness bug, not a generator bug.**
  The fixture does `sta $0200,x` without ever setting `x`. The harness
  collects with plain `a2run --collect` (recorded start registers `x=$F8`,
  which the generated program reproduces) but replays the interpreter with
  `--from-rom` (enters through BASIC with `x=$9D`). The reported mismatch
  (`x` `9D` vs `F8`, RAM `8c11` vs `ff11`) is that difference. Fix the fixture
  (`ldx #$00`) and make the harness use the same entry mode for collection and
  replay.
* **B4. `overlay` expects block boundaries the new design does not need.** Its
  probe list contains `$030A` and `$0312`, the instruction after a store into
  another block's code. The generated code has no label there (the writing
  block is not affected), so the probe report differs. Probes are debugging
  aids; restrict the probe sites in that fixture to real block entries (or
  compare RAM and registers only). Do **not** add a block split for it.
* **B5. Unexplained unsupported entries below `$C000`.** The full Bolo output
  contains 45 `Unsupported local generation` stubs at RAM addresses (for example
  `$9E3D`, `$9E3F`, `$9E4B`, `$8A47`, `$0090`) in addition to ROM stubs. The
  ten commented-out `fprintf` lines were the only way to learn why. Expect many
  of them to be B1. Required: the S4.5 reason log, then classify all 45 and
  either fix by rule or list the remaining ones explicitly.
  Note - many of these may be due to a lack of evidence in the run-data json
  input.  At S4.5, evaluate if using additional run-data json inputs resolves
  unsupported cases.  If so, see if performance at this stage is good enough
  to add those additional run-data cases to the validation step.  This will create
  an inflection point in the ability to compare to previous data - perhaps get one 
  pre-change run with the additional longer json files as a new baseline for 
  S4.5 and future changes - but do not use the additional run-data inputs 
  as a need to regenerate the entire testing history.
* **B6. Statically decoded ROM inflates the output and the work.** 1,052 of the
  1,097 unsupported stubs in the full Bolo output (about 31% of all `case`
  labels at first8000) are ROM entries (`>= $D000`), although the recording
  executes only one ROM instruction (`$D43C` in the first 512 generations).
  `canDecodeCode()` in generation mode accepts any read-only mapped address
  `>= $C100`, so the whole ROM reachable from that instruction is disassembled
  for every representative state. Any ROM instruction that *is* executed is also
  emitted as an `Unsupported` stub, so a generated program that reaches it
  stops. See S3.8.
* **B7. Tests encode limitations and over-specify block shape.**
  `generation-local-fallthrough-split-test.sh` greps for `fall-through prefix`
  and exact `CYCLES` lines; `generation-local-multi-test.sh` greps for
  `a2_local_*` symbols and the `same-block` failure. These assert the old
  implementation, not behavior. Rewrite them to compare against the
  interpreter (S4.7).
* **B8. `run-tests.sh` stops at the first failing script**, so nothing after the
  generation scripts runs at HEAD; the new unit executables are not run at all
  (1.6).

## 2. Decisions needed (stop and ask before the dependent tasks)

* **D1 [GATE for S4]: selection semantics.** Recommended: at block entry,
  compare the current `s_ram` values of the block's *site* addresses (opcode
  bytes with recorded variation) against a table of recorded combinations; do
  not validate invariant bytes and do not track writes. Generation time keeps
  the smallest set of site addresses that distinguishes the bodies. Unseen
  combinations fail closed with `Invalid local code at $XXXX`. This relaxes the
  older "validate every static byte of the block" contract, consistent with the
  revised recording-coverage assumption already in the local-validity plan. It
  also drops detection of a partially installed patch when the stale byte is
  not a site. If that detection is required, key on the full site set of the
  block instead of the minimal subset (one flag, slightly larger tables).
* **D2 [GATE for S5]: continuation and fall-through-factor machinery.** The new
  planner plus the S4.2 split rule is expected to make it unnecessary. Delete it
  only after the new emitter reproduces the factored Bolo entries (64 in the
  full recording) and the `terminal-suffix`, `generic-layout` and
  `multi-store-code-write` fixtures without it.
* **D3 [GATE for S4.2]: same-block self-modification.** Recommended: support it
  by splitting the block after the writing store (class 7), and flip the
  existing `generation-same-block` test from "must fail closed" to "must match
  the interpreter". Alternative: keep it unsupported. The ground rules favor
  support.
* **D4 [GATE for S3.6/S3.7]: early folding and delta disassembly.** Only attempt
  if, after S3.1-S3.5 and S3.8, full Bolo still needs more than a few minutes or
  a few GB.

(Compatibility of old recordings, generation numbering and the debugging
switches are no longer open: see section 0.)

## 3. Target pipeline

```
run-data JSON (compact)           RuntimeData (shared, const)
  generations[] (only real changes)  -> segments, FirstInstructions,
  InstructionVariants[]                 InstructionEvidence{opcodes,dynamicOperands}
          |
          v
GenerationStates: sparse projection over "touched" addresses, operand-only
duplicates folded early  ->  R' representative states (each: Disas + compact blocks)
          |
          v
VariantPlanner (new, one small file)
  * dynamicOperands (by PC), sites V = keys(changedOpcodes) below $C000
  * virtual blocks: cut a block only after a store that may hit a later site of
    the same block (S4.2); no other splitting
  * per entry E: body id per state (interned block, dynamic operands masked)
  * per entry site table: rows of site-byte values -> body | INVALID, smallest
    set of site addresses that separates the bodies
  * existing safety checks kept: ROM/I-O entries, base mismatch, multi-recording
    first-observation check
          |
          v
Emitter: plain case for single-body entries; otherwise one select_variant()
call over small static const tables and a switch on the body number.
No write hook, no runtime state.
```

## 4. Working rules for the executor

1. Do tasks in order. One task per commit. Message: `S<n>.<m>: <title>`.
2. Build with `ninja -C build` (the existing build directory). Do not change
   CMake generators.
3. Before each task and after each task run the verification listed in the
   task. If the result differs from the recorded baseline in an unexpected way,
   revert the task and stop.
4. Do not fix unrelated things. Do not rename things not named in a task.
5. "Delete X" means: `grep -rn` the symbol across `tools lib include tests
   decoded --include=*.{c,cpp,h,txt,sh,py}` and confirm the only remaining
   users are other things being deleted in the same task. If something else
   uses it, stop and report.
6. When a task changes generated output text, say so in the commit message and
   regenerate only the fixtures named in the task.
7. Keep comments rare. Do not add new documentation files. Update the single
   docs listed in S8.

### 4.1 Standard verification commands

```shell
# Build
ninja -C build

# Unit-style tests that already run (cpuemu tracking test, generation scripts)
build/tests/cpuemu/generation-tracking-test
bash tests/generation-local-multi-test.sh build
bash tests/generation-local-fallthrough-split-test.sh build
python3 tests/generation-local-behavior-test.py build

# Whole suite (stops at the first failing script because of set -e)
(cd tests && ./run-tests.sh ../build)

# Bolo performance probe (record wall seconds and max RSS, and output size)
cd decoded/bolo
for n in 512 2048 8000; do
  /usr/bin/time -f "first$n %es %MKB" ../../build/tools/apple2tc/apple2tc \
    bolo-patched.b33 --generation-local-validity \
    --run-data=bolo-patched-3-first$n.json > /tmp/bolo-$n.c
  wc -c /tmp/bolo-$n.c
done
```

Reference numbers at HEAD: first512 1.22 s / 91 MB / 1,346,031 B; first2048
1.85 s / 115 MB / 1,354,413 B; first8000 51.3 s / 4.17 GB / 1,932,898 B.

Bolo behavior replay (accept criterion for S3 and S4): compile the generated C
the same way the CMake target `bolo-foo` does, run both the generated binary and
`a2run decoded/bolo/bolo-patched.b33` with identical `--frames`, `--key-file`
(`decoded/bolo/keys.txt`) and frame-hash options (check `--help` for the exact
hash/snapshot flag names), and compare. The replay currently stops at the first
"Invalid local code" for unrecorded behavior; record how far it gets (frame
count or PC) at HEAD in S0.2 and require "not worse".

---

## Stage S0: baseline and instrumentation

* [x] **S0.1 Record baseline.** Run all commands in 4.1. Save the output in
  `/tmp/baseline-*.log` (not in the repo). Write the list of failing
  checks (section 1.7) into the commit message of S0.3 only.
* [x] **S0.2 Bolo replay baseline.** Generate C from `bolo-patched-3-first8000.json`,
  build it as in `decoded/bolo/CMakeLists.txt` (`bolo-foo`), replay with
  `decoded/bolo/keys.txt` and note the frame/PC where it first reports an
  error. Keep the generated file in `/tmp`, not in the repo. At HEAD it reports
  `Invalid local code at $9E17` during frame 728 (zero-based), after hashes for
  frames 0 through 727.
* [x] **S0.3 Phase timing.** Add an environment-variable-gated (`A2TC_TIMING=1`)
  stderr line after each of these phases in `apple2tc.cpp` /
  `PrintSimpleC.cpp`: load run-data; find representatives; per-state disassembly
  loop; `collectSharedEvidence`; first `SemanticInventoryBuilder::build`;
  `buildLocalValidityUnits`; emit. Each line prints elapsed milliseconds and
  current RSS (`/proc/self/statm`). Remove these lines in S8.2. This is the
  only permitted instrumentation; use it to confirm the ordering in 1.3.

## Stage S1: run-data JSON slimming (collector, serializer, loader)

Goal: every field written is used; nothing is stored per generation that is
only needed in aggregate. Old recordings are converted, not supported by the
loader (section 0). No diagnostics are needed in the code if unsupported recording fields are encountered - the recordings will be regenerated once
code cleanup is finished as needed.

* [x] **S1.1 Remove `ExecutedInstructionVariants`.**
  * [DebugState6502.cpp](../../lib/cpuemu/DebugState6502.cpp) `collectData()`:
    delete the `changedFromFirst && pc < 0xC000 ...` block that fills
    `generations_.back().executedInstructionVariants`.
  * [DebugState6502.h](../../include/apple2tc/DebugState6502.h): delete
    `Generation::ExecutedInstructionVariant`, `executedInstructionVariants`,
    and the `<set>` include if unused. Defer removing
    `collectedInstructionCount_` until S1.2 because the retained
    `GenerationInstructionEvidence` still uses it for `instructionIndex`.
  * [DebugState6502Serialize.cpp](../../lib/cpuemu/DebugState6502Serialize.cpp):
    delete the `variantGenerations` block and `root["ExecutedInstructionVariants"]`.
  * [RuntimeData.cpp](../../tools/apple2tc/RuntimeData.cpp): delete
    `loadExecutedInstructionVariants` and its call. Do not validate or store
    the key if an old file contains it.
  * [Disas.h](../../tools/apple2tc/Disas.h): delete `RuntimeData::SeenVariant`,
    `ExecutedInstructionVariant`, `GenerationInstructionVariants`,
    `executedInstructionVariants`.
  * Delete `include/apple2tc/InstructionBytes.h` (and the `#include`s of it in
    `DebugState6502.h` and `Disas.h`) and
    `tests/cpuemu/instruction-variant-encoding-test.cpp` (and its CMake lines).
  * Update tests: `tests/generation-local-multi-test.sh` has a check for
    `Invalid ExecutedInstructionVariants`; delete that case.
  * Verify: build; `generation-tracking-test`; `generation-local-multi-test.sh`.
    Regenerate `/tmp/bolo-*.c` from an old recording and confirm the output is
    byte-identical to the S0.1 output (the old key is now ignored).
* [x] **S1.2 Replace per-generation evidence with a global compact table.**
  * Collector: in `DebugState6502` replace `Generation::InstructionEvidence`,
    `EvidenceCount`, `EvidenceSample`, and `collectedInstructionCount_` with one member
    `std::map<uint16_t, InstructionVariantEvidence> instructionVariants_` where
    `struct InstructionVariantEvidence { std::set<uint8_t> opcodes; uint8_t operandMask; }`.
    In `collectData()` when `changedFromFirst`: if the opcode differs from the
    first-observed opcode, insert the opcode into `opcodes`; else for each
    operand offset `i` in `1..initialSize-1` whose byte differs from the first
    bytes set bit `i` in `operandMask`. Keep the existing `operandChanged`
    legacy flag logic unchanged. Reset the map in `setModeCollect` and
    `clearCollectedData`.
  * Serializer: write
    `"InstructionVariants": [{"pc":N,"opcodes":[...],"operands":[1,2]}, ...]`
    sorted by pc, omitting empty arrays. Remove `GenerationInstructionEvidence`
    writing, `firstBytes`, `executions`, `instructionIndex`, `cycles`, `regs`
    and totals.
  * Loader: move `parseInstructionEvidence` from
    [SemanticBody.cpp](../../tools/apple2tc/SemanticBody.cpp) into
    `RuntimeData.cpp` as a static function. Always fill
    `RuntimeData::instructionEvidence` (drop the `loadInstructionEvidence`
    parameter, `RunDataCache` flag and header
    [InstructionEvidence.h](../../tools/apple2tc/InstructionEvidence.h)). New
    key: read directly into `opcodes[pc]` and `dynamicOperands[pc][offset]`
    (validate pc range, opcode 0..255, offsets 1..2). Delete the
    `GenerationInstructionEvidence` reader entirely: old recordings are
    converted with `runtrim.py --compact` (below) rather than supported by the
    loader.
  * `tools/runtrim.py`: add `--compact`: delete `ExecutedInstructionVariants`;
    convert `GenerationInstructionEvidence` to `InstructionVariants` using the
    same rules (collect `differentOpcode` and `ambiguousLegacyOperandChange`
    sample opcodes into `opcodes`, and operand offsets where
    `sameOpcodeDifferentOperands` sample bytes differ from `firstBytes`); drop
    the old key. If the input has no `Disk2Mounted`, require
    `--disk2-mounted=true|false` and write it (this replaces the `--disk2-rom`
    apple2tc switch, which is deleted in S6.7). Make `trim()` simply cut
    `generations` (per-generation evidence sections no longer exist). Also
    apply the no-op-byte elimination of S2.1 to old recordings during
    `--compact`, so converted files get the same small generation list.
  * Tests: update `generation-tracking-test.cpp` expectations from per-generation
    `GenerationInstructionEvidence` to `InstructionVariants`; update
    `generation-local-multi-test.sh` (it asserts on `Invalid
    GenerationInstructionEvidence` and trimmed per-generation sections) and the
    `tests/run-tests.sh` Python block that checks `FirstInstructions`.
  * Verify: build; `tests/cpuemu/generation-tracking-test`; run
    `python3 tools/runtrim.py --compact bolo-patched-3.json /tmp/b3c.json`;
    the full recording compacted to 3,170,111 bytes and 23,549 generations
    (from 31,462). Generated C from `/tmp/b3c.json` matches the pre-change C
    after removing only `Materialized generation state` comments; no-op
    compaction changes those diagnostic indices but not generated code.
    `generation-local-multi-test.sh` passed with fresh recordings and the
    compact-conversion cases.
* [x] **S1.3 Check load cost.** No streaming parser is needed. On the compact
  full Bolo recording, `A2TC_TIMING` reported `load run-data` at 111 ms and
  43,172 KB RSS. That is about 1% of the S0 first-8000 run's 4,170,340 KB peak;
  no loader changes are warranted.

## Stage S2: collector duplicate-generation elimination

* [x] **S2.1 Save only bytes that changed since they were last saved.**
  In `DebugState6502::saveGeneration` keep two members:
  `std::vector<uint8_t> lastSaved_(0x10000)` and a `BitSet savedValid_{0x10000}`
  (reset in `setModeCollect`/`clearCollectedData`). For each executed segment
  `[from, to)`, compute the byte values that would be stored (including the
  `pendingWrite->oldValue` substitution), then emit only maximal sub-ranges
  whose bytes are not `savedValid_` or differ from `lastSaved_`; update both
  arrays for emitted bytes. Keep `branchTargets_.insert(from)` and the
  `memory.written.setMulti(from, to, false)` / `execStart.clear()` /
  `execFull.clear()` side effects exactly as before (they are about the
  *live* tracking, not the saved data). If a generation ends up with no ranges,
  do not append a new `Generation` (and skip the `Recording generation`
  stderr line). The first save of an address is always emitted even if it
  equals the image, so memory-range mapping is preserved.
  Reason this is exact: state `g` is the cumulative application of segments
  `0..g`; a byte equal to the last recorded value for that address does not
  change the cumulative state.
  * Add a focused test in `generation-tracking-test.cpp`: write opcode A, run,
    write B, run, write A again, run, write A (same value) -> expect that
    consecutive duplicate saves are not recorded and that A, B, A (not A, B)
    are recorded.
  * Verify: `generation-tracking-test`; `generation-local-multi-test.sh`;
    both passed after a full build. Re-collecting the small operand-observed
    recording with the same keys produced byte-identical generated C before
    and after the collector change (570,246 bytes).
* [x] **S2.2 Remove the per-save stderr noise.** `saveGeneration` prints
  `Recording generation N` and a line per segment only when `A2TC_VERBOSE` is
  set. Default `generation-tracking-test` stderr was empty; with
  `A2TC_VERBOSE=1` it emitted 25 lines. `generation-local-multi-test.sh` passed.
* [ ] **S2.3 (optional, low priority) One write-notification path.** Route
  INC/DEC/ASL/LSR/ROL/ROR-memory writes in
  [emu6502.cpp](../../lib/cpuemu/emu6502.cpp) through `Emu6502::store()` and
  delete the `explicitStore` / `deferToWriteObserver` special case and the
  pre-write `saveGeneration(emu, regs)` call in `collectData()`. Pushes/BRK/JSR
  stack writes (`push8`) stay on the old path unless `generation-tracking-test`
  proves they matter. Verify with `generation-tracking-test` and a
  re-collection of one Bolo run compared before/after (same generation count and
  segment bytes after S2.1).
* [ ] **S2.4 Check emulator hot-path cost.** Run a fixed-frame `a2run` of
  `bolo-patched.b33` before/after the `store()` change (`git stash` the
  collector changes; same binary options) and confirm no measurable
  slowdown outside `--collect`. If the observer check costs more than ~1%,
  keep two `store` variants selected once per run.

## Stage S3: apple2tc state pipeline (independent of the runtime redesign)

Goal: scale roughly linearly in the number of *distinct* states, hold only small
per-state data, and fold duplicates early.

* [x] **S3.1 Do not build the full inventory for single-recording runs.**
  In `SimpleCGenerationPlan::emitLocal` replace the first
  `SemanticInventoryBuilder::build(states_, sharedEvidence, inventoryStates, {})`
  with `sharedEvidence` wherever only `changedOpcodes` / `executedOpcodes` are
  used (`isUnexecutedOpcodeAlternative`, `inspectLocalContinuation`,
  `buildLocalContinuations`, the `needsValidity` scan). Build the full
  inventory only inside `if (multipleSources)` or when
  `--semantic-inventory` is requested. Generated C must be byte-identical.
  Verify with the 4.1 Bolo probe (expect a large RSS drop at first8000) and
  `cmp` against `/tmp/bolo-*.c` from S0.1.
  (This is an interim win; the code is deleted in S5.)
* [x] **S3.2 Sparse projection instead of 128 KB snapshots.**
  In [GenerationState.h](../../tools/apple2tc/GenerationState.h) replace
  `Snapshot` (memory + rangeKinds + observedCode) by
  `struct Projection { std::vector<uint16_t> touched; std::vector<int16_t> values; }`
  where `touched` is the sorted union of all addresses in all generation
  segments of the recording (computed once) and `values[i]` is the current byte
  or `-1` if that address is unmapped in the base image and not yet written.
  `applySegment` updates `values` for addresses in the segment.
  `hashSnapshot` becomes an FNV hash of `values`; equality compares `values`
  (`touched` is shared). `observedCode` is identical for all generations and is
  dropped from the key. `Canonicalizer` keeps the same interface
  (`intern`, `RepresentativeMap`). Update
  `findGenerationStateRepresentatives()` accordingly and adapt
  `tests/apple2tc/generation-state-canonicalization-test.cpp` (keep its
  semantic cases: distinct bytes, mapping change on first write, identical
  states interned once).
  Expected: per-generation work drops from ~128 KB to O(#touched); stored
  representatives shrink by ~100x.
* [x] **S3.3 Build each representative from its projection, not by replay.**
  Add `Disas::materializeFromProjection(const Projection&, const std::vector<int16_t>& values,
  const std::vector<uint32_t>& byteProvenance)`
  that (a) runs the existing FirstInstructions seeding part of
  `materializeGenerationState` once, (b) writes `values[i] >= 0` into
  `memory_[touched[i]]` and creates `MemRange`s for newly written unmapped
  addresses exactly as the old tail loop did. Remove the `for (generation <=
  index)` replay. `findGenerationStateRepresentatives` must return the
  `values` for each representative (store them in `RepresentativeMap`).
  Delete `materializeGenerationState(index)`, the `--generation-state` switch
  and `GenerationStateSelection` (debug-only; no longer needed). The
  `generationMode_` member acts as the "generation mode" flag used by
  `canDecodeCode`. `byteProvenance` remains necessary because `SemanticBody.cpp`
  consumes it until S5.
  S2.1's trimming is done by the collector and by `runtrim.py --compact`, so
  the loader needs no trimming code.
  Verified: Bolo probe wall times were 0.59 s / 0.88 s / 34.22 s for
  first512 / first2048 / first8000; generated C matched the S0.1 outputs with
  `cmp` for all three. Generation tracking, multi-recording, fallthrough split,
  and canonicalization tests passed. `generation-local-behavior-test.py` still
  reports its existing failures; running it against the clean S3.2 baseline
  produced the same failures.
* [x] **S3.4 Delete write-only per-state arrays.**
  Remove `Disas::generationObservedBytes_` (assigned, never read),
  `generationAliases_` / `setGenerationAliases` (only feeds
  `MaterializedState`), and turn `generationByteProvenance_` from
  `vector<uint32_t>` (256 KB) into a function-local temporary of
  `materializeFrom*` (it is only needed to decide which unmapped bytes become
  `MemRange`s). If `SemanticBody.cpp` still reads it (until S5), pass a
  `std::vector<uint8_t>` (0 base, 1 first-execution, 2 saved segment) member
  and delete it with S5. Removed the write-only arrays and aliases, narrowed
  retained semantic provenance to `uint8_t` categories, and used a local copy
  for `MemRange` construction. The 512/2048/8000 Bolo outputs matched S0.1;
  focused generation and local-validity tests passed. First8000 peak RSS was
  2.35 GB.
* [x] **S3.5 Collapse the two interning layers.**
  Measure with `A2TC_TIMING`: comment out the call to `cacheDisassemblyBodies()`
  in `Disas::run` and time the Bolo probe. If time is equal or better, delete
  `cacheDisassemblyBodies`, `AsmBlock::decodedBody_`, `setDecodedBody`,
  `DisassemblyReuse.h` (`DisassemblyBodyCache`, `DisassemblyBodySignature`) and
  `tests/apple2tc/disassembly-reuse-test.cpp`; in `compactGenerationBlocks`
  always decode the block once and let `CompactAsmBlockStore::intern` dedupe by
  value (key = addr, end, successors, flags, and a 64-bit hash of the
  instruction list with a full equality fallback). Otherwise shrink
  `DisassemblyBodySignature` to `{start, end, memoryBytes}` plus one
  precomputed `uint64_t` context hash (mapping kinds / decode availability /
  recordedOnly / observed code) and keep it. With the cache disabled, first8000
  took 43.99 s / 3.79 GB versus 36.99 s / 2.35 GB with the original cache, so
  retained it and replaced its context vectors with the hash. The slim-cache
  run took 33.13 s / 2.35 GB and matched the S0.1 C output; cache and generation
  tests passed.
* [ ] **S3.6 [GATE] D4 Early folding of operand-only duplicates.**
  Only if timing from S3.1-S3.5 shows the per-state disassembly loop still
  dominates. Algorithm (exact, not heuristic): process representative candidates
  in index order. Keep a map from `hash(values with operand-masked addresses
  zeroed)` to existing representatives, where the masked addresses are
  `pc+offset` for every `dynamicOperands` entry of the run data
  (`InstructionEvidence::dynamicOperands`, plus `FirstInstructions` rows with
  `operandChanged` using the decoded size of the first bytes), **excluding**
  any address that is also the PC of a `FirstInstructions` row or a key of
  `changedOpcodes`. A new state `s` folds into representative `r` only if,
  after `r` has been disassembled, every byte where `s` and `r` differ is an
  operand byte (offset >= 1) of an instruction in `r`'s decoded blocks and the
  PC of that instruction is in the final `dynamicOperands` set. If any
  difference fails the check, `s` becomes its own representative. Verify with
  `cmp` against the unfolded output on first512/2048/8000. Gate evaluation
  after S3.5: first8000 took 26.03 s / 2.35 GB across 2,047 representatives;
  per-state disassembly was 7.16 s versus 17.03 s in `emit`, so this gate is
  not met and S3.6 was not started. Generated C still matches S0.1.
* [ ] **S3.7 [GATE] D4 Delta disassembly (research only).** Do not start
  without approval. Sketch to evaluate: disassemble the base state once; for
  each state, re-decode only blocks that contain a byte differing from base and
  whose entry/leader set could change; share all other blocks by handle. Needs
  proof that block boundaries (leaders from other blocks' control flow) are
  unaffected, so it is a design task, not a mechanical one. Deferred by user
  while S3.8 proceeds.
* [x] **S3.8 Do not statically decode ROM beyond recorded code (B6).**
  In `Disas::canDecodeCode`, for generation mode, stop returning `true` for
  every read-only mapped address `>= $C100`: accept only addresses in
  `observedCode_` (recorded first-observed bytes), plus the explicitly
  supported ranges (`--rom` input ROM, `$C600-$C6FF` Disk II ROM). Expected
  effect: the ~1,050 never-executed ROM stubs in Bolo disappear and per-state
  disassembly time drops. Verify with `cmp` of the non-ROM `case` bodies against
  the previous output (only ROM `case` labels may disappear), the
  `generation-local-multi-test.sh` ROM cases (`--rom` entries `$F000/$F030`),
  and the Bolo stub count. If any executed ROM instruction in a recording
  yields a stub, print it once at generation time (it makes the generated
  program stop at run time). Verified: the multi-recording/ROM and fallthrough
  tests passed; the generated Bolo C compiled and its non-ROM instruction
  bodies were semantically unchanged. On first8000, ROM dispatch entries fell
  from 1,052 (all unsupported stubs) to one recorded ROM stub at `$D43C`, which
  is reported once. Total unsupported stubs fell from 1,083 to 32. Runtime was
  25.09 s / 1.79 GB versus 33.13 s / 2.35 GB for S3.5, and the change is limited
  to the S0.1 comparison's ROM cases plus three unreachable, invalid non-ROM
  stubs (`$0090`, `$00B1`, `$00B7`) that had been discovered only through static
  ROM paths. The user accepted those three removals.

## Stage S4: new planner and variant-table emitter  [GATE] D1, D3

Replaces the constraint/units/views/index machinery with the model in 1.1 and
fixes B1/B5. Implementation is a new file `tools/apple2tc/VariantPlan.{h,cpp}`
plus a much smaller `emitLocal`. Keep the old path compiled until S5 so outputs
can be compared; select the new path with a temporary hidden option
`--generation-keyed` (removed in S5). Nothing in this stage may encode a
Bolo-specific shape (section 0).

* [x] **S4.1 Sites and dynamic operands.**
  Extract `buildCandidateInventory`'s dynamic-operand computation into a free
  function `computeDynamicOperands(states)` returning `std::set<uint16_t>`
  (PC-keyed), behavior unchanged. Add
  `std::set<uint16_t> variableSites(const SharedEvidence&)` = keys of
  `changedOpcodes` below `$C000` (addresses at or above `$C000` still make the
  entry unsupported exactly as today). A site is an address, not an
  instruction: it is in the set because an opcode byte there has more than one
  recorded value. Verified: the planner target and focused site test built and
  passed; multi-recording and fallthrough tests passed; first8000 Bolo C matched
  the S3.8 output byte-for-byte (1,794,327 bytes) using the same run-data input.
  `generation-local-behavior-test.py` still reports the failures listed in
  section 1.7, which were confirmed against the clean S3.2 baseline.
* [x] **S4.2 Virtual blocks and the split rule (class 7, fixes B1).**
  Work on each state's decoded compact blocks without changing `Disas`. For
  every block `B` with instructions `I0..In`, process from the last
  instruction backwards and cut `B` immediately after `Ii` (`i < n`) when
  **both** hold:
  1. `Ii` can write memory (`instructionWritesMemory`: STA/STX/STY, INC/DEC,
     shift/rotate on memory, PHA/PHP, JSR/BRK push; JSR/BRK already end the
     block) and its target is unknown (indirect modes, or a PC in
     `dynamicOperands`) or `memoryWriteMayHitSuffix` says it may hit one of
     the byte sets below;
  2. the later instructions `Ii+1..In` contain at least one site: an opcode
     byte in `variableSites`, or a non-dynamic operand byte in
     `variableSites` (overlapping stream). Use exactly those bytes as the
     `suffix` argument of `memoryWriteMayHitSuffix`.
  The result is a list of *virtual blocks* `{entry, instruction range,
  fallthrough entry}`; the first part falls through with
  `s_pc = <next entry>; break;`, exactly like an ordinary fall-through. Each
  virtual block gets its own `CYCLES(entry, cycles of its own instructions)`
  (total cycles are unchanged; only the yield granularity differs). Do **not**
  split anywhere else (section 0): no split because a block has many sites, no
  split before a site, no split per instruction. A store that cannot hit a site
  of its own block leaves the block whole. The one alignment exception (added
  in S4.6): also cut immediately before an instruction whose PC is an entry
  decoded as a compact-block start in any state (`sharedBlockEntries`, computed
  in `collectVirtualBlocks`). This keeps identical site tuples from conflicting
  only because compact-block boundaries differ between states. It introduces no
  write-hazard test, so it is the only split not covered by rule 1. The rule
  must be written once, in
  one function, and applied identically to every state. Implemented the shared
  write-hazard helpers and reverse-order split planner in `VariantPlan`; each
  virtual block records an instruction range, successors, and its fallthrough
  entry. Verified: planner/unit target builds and passes, multi-recording and
  fallthrough integration tests pass, and first8000 Bolo output remains
  byte-identical to S3.8 (1,794,327 bytes). Emission remains unchanged until
  S4.6.
* [x] **S4.3 Body identity.**
  Define `struct BodyKey { std::vector<InstKey> insts; std::vector<uint32_t>
  successors; bool misaligned, invalid; }` where `InstKey` is
  `{pc, kind, addrMode, size, operand}` and `operand` is zeroed for PCs in
  `dynamicOperands`. Intern with `std::map<BodyKey,int>`. Remember
  `bodySource[bodyId] = (stateIndex, virtual block)`. Cycles are implied by
  kinds/modes. Bodies of different length or different control flow at the same
  entry are simply different bodies. Implemented `InstKey`, ordered `BodyKey`,
  body interning, source tracking, and per-state body IDs in `VariantPlan`.
  Verified that dynamic operands do not affect identity while static operands,
  instruction fields, length, successors, misalignment, and invalidity do.
  Planner/unit build and tests, multi-recording and fallthrough tests passed;
  first8000 Bolo generation succeeded (1,684,810 bytes). The prior S3.8
  temporary comparison artifact was unavailable, so no byte comparison was
  made for this step.
* [x] **S4.4 Per-entry site table.**
  For each entry `E` (every virtual block start in every state where
  `canDecodeCode`): `sitesIn(state, vblock)` = addresses of the block's
  instruction bytes (opcode of every instruction, plus operand bytes whose PC
  is not dynamic) that are in `variableSites`. `S_E` = union over states. For
  each state build `tuple = [state.peek(a) for a in S_E]` and map it to the
  body id, or to `INVALID` when the existing "filtered unexecuted body" rules
  apply (reuse `hasUnexecutedEntryOpcode` / `hasUnexecutedInvalidOpcode`
  semantics, now written against `executedOpcodes`; keep the stderr `Filtered
  unexecuted body` message). Conflicts (same tuple, different body) mean the
  body depends on a non-site byte: mark the entry unsupported with a reason.
  Reduce `S_E` greedily in ascending address order: drop an address if the
  tuple-to-body map stays a function (this is "the smallest key"; with D1's
  full-set variant skip the reduction). Result: `Table { addrs; rows of values
  -> body }`. If `|addrs| > 8` or rows > 255 mark unsupported.
  Drop `INVALID` observations before table construction. One remaining body
  becomes a plain entry with no lookup; only multiple valid bodies require a
  table. Implemented per-entry site
  collection, `executedOpcodes`-based unexecuted-entry/invalid filtering,
  conflict detection, ascending greedy key reduction, and the 8-address/255-row
  limits in `VariantPlan`. Verified focused planner tests, multi-recording and
  fallthrough integration tests, and byte-identical Bolo output against the
  S4.2 reference (1,684,810 bytes).
* [x] **S4.5 Remaining safety checks as small named functions** (copy logic, do
  not redesign): ROM/I-O unsupported entries (`supportedROMByte`,
  `observedCode_` mismatch); `baseMismatch` / `introducedBlockSources` /
  `missingROMEntries`; the multi-recording "unmaterialized first observation"
  check. The old "write hits a later byte of its own block" check is replaced by
  the S4.2 split and is deleted. Every place that marks an entry unsupported
  records a short reason string; print the reasons to stderr only when
  `A2TC_VERBOSE` is set (this replaces the ten commented-out
  `fprintf(stderr, ...)` lines). Use the reasons to classify B5 and either fix
  by rule or list each remaining entry in the commit message. Extracted the
  named checks, added reason-gated diagnostics, and verified the multi-recording
  and fallthrough tests. The legacy emitter retains its write-suffix guard until
  it is retired; the keyed planner uses the S4.2 split.
  On first8000 Bolo, output remained 1,684,810 bytes (22.44 s / 2,438,068 KiB);
  31 RAM stubs remain: `$1100`, `$9E3D`, `$9E3F`, `$9E4B`, `$9E5B`, `$9E5D`,
  `$9E63`, `$9E6A`, `$9E6C`, `$9E70`, `$9E84`, `$9E94`, `$9E9A`, `$9EA0`,
  `$9EB0`, `$9ED5`, `$9ED9`, `$9EE4`, `$9EEA`, `$9EEE`, `$9EF9`, `$9EFA`,
  `$9F45`, `$9F57`, `$9F63`, `$9F6F`, `$9F75`, `$9F78`, `$9F9F`, `$9FA8`,
  `$9FC5`. Reasons: 29 incomplete/unknown signatures, `$1100` base-block
  mismatch, and `$9EB0` missing/ambiguous validity unit. Full file 3 (31,462
  generations) produced the same RAM stubs in 84.12 s / 7,791,172 KiB. Adding a
  bounded file-4 prefix (2,048 generations) to first8000 increased the count to
  47 RAM stubs and took 62.50 s / 4,623,440 KiB, so separate Bolo recordings
  are not added to routine validation. The first8000 output has one ROM stub,
  `$D43C`.
* [x] **S4.6 Emitter and runtime helper.**
  Add `select_variant()` (section 1.1) to `system-inc.h`, unconditionally, with
  no `#ifdef`. Emit per entry: a plain `case` for plain entries; otherwise the
  three small `static const` arrays and a
  `switch (select_variant(...))` with one `case` per body and a `default` that
  prints `Invalid local code at $%04X` and calls `error_handler` then returns.
  Reuse `printSimpleCInst` for each body's instructions from `bodySource`'s
  state. A body that falls through (including the first part of an S4.2 split)
  ends with `s_pc = next; break;`. Keep the message texts
  `Invalid local code at $%04X` and `Unsupported local generation at $%04X`. Do
  not emit `a2_local_*`, `local_validity_*` or `APPLE2TC_LOCAL_VALIDITY`.
  Implemented behind the temporary, hidden `--generation-keyed` flag; the
  existing `--generation-local-validity` path remains available. Aligned
  virtual blocks at entries discovered in other states so identical site tuples
  do not conflict solely because compact-block boundaries differ. Multi-state,
  unseen-variant fail-closed, fallthrough/split replay, and planner unit tests
  pass. First8000 Bolo generated C compiled at 1,498,932 bytes (24.49 s /
  1,955,036 KiB), with 320 variant lookups and one unsupported stub at `$D43C`;
  it contains no legacy validity runtime references.
* [x] **S4.7 Tests and acceptance.**
  Added section 7 fixtures and interpreter comparisons; all 19 behavior
  fixtures pass, including RAM/register checks. Same-block and multi-recording
  checks (including fail-closed `$0500` and reversed-order output equality),
  fallthrough replay, planner tests, and Python syntax validation pass. Removed
  the specified output-shape greps while retaining behavioral assertions; B3
  and B4 are fixed in the test harness.

  Normalized the first8000 run-data with `runtrim.py --compact` so recorded
  opcode variants are available to the loader. Keyed generation completed in
  24.32 s / 1,498,684 KiB and produced 1,857,754 bytes, below the S3.8 time/RSS
  and the 1,932,898-byte baseline. The compiled replay produced 728 frame
  hashes and stopped at `$9E17` during frame 728, matching the S0.2 stopping
  point. The normalized full recording compacted to 23,549 generations and
  generated 2,751,102 bytes in 82.06 s / 4,799,052 KiB; it has zero RAM
  unsupported stubs and one ROM stub at `$D43C`, with no ROM-stub increase.
* [x] **S4.8 Interim: S4 review follow-ups.** Found by the S4 commit review
  (`8092dd6`..`316fa54`). These are implementation tasks, not acceptance
  relaxations. After each task, run the full S4.7 suite and verify keyed Bolo
  first8000 output remains byte-identical (1,857,754 bytes) to avoid changing
  table selection while reducing its cost. Do not alter the selected addresses,
  row order, body ordering, or unsupported reason merely to make a fixture
  pass.

  * [x] **S4.8.1 Decode every compact source block once per state.**
    1. Add an internal per-state, per-source-block decoded instruction cache.
       The key is `(stateIndex, sourceBlock address)` and the value is the
       existing `std::vector<Instruction>` used by the planner. Keep the
       virtual block's existing begin/end range as the slice; do not copy the
       full source vector into every `VirtualBlock`.
    2. Build that cache in `collectVirtualBlocks` while each compact block is
       already being decoded. Return it with, or store it alongside, the
       `StateVirtualBlocks` and pass one owned planner object through
       `internBodies`, `buildSiteTables`, and `emitKeyed`.
    3. Replace all `sourceInstructions` and `virtualInstructions` decoding in
       those three consumers and in `emitBody` with views/indexed access into
       the cache. Keep range bounds checks at the API boundary.
    4. Add an invariant test containing one source block split into at least
       three virtual blocks. The test must prove each body's range refers to
       the same cached vector and that body contents are unchanged. A simple
       call-count hook in a planner test helper is acceptable; do not expose it
       in production code.
    5. Review with the largest available split fixture and confirm the number
       of decoded source blocks is one per `(stateIndex, compact block)`, not
       one per virtual block/body emission.

    Implemented an owned planner containing virtual-block ranges and one
    decoded instruction vector per `(stateIndex, source block)`. The three-way
    split invariant test verifies all body ranges share that vector and retain
    their original instruction contents. Planner tests and the S4.7 generation
    fixture scripts pass; keyed first8000 output remains byte-identical to the
    S4.7 artifact (1,857,754 bytes). The full `run-tests.sh` invocation reaches
    the later a2mcp reboot transcript check, which fails against its baseline.
  * [x] **S4.8.2 Bound the cost of greedy site reduction.**
    1. Keep the current ascending-address greedy order exactly: start with all
       sites, attempt to remove each address in ascending order, and retain a
       removal only if the remaining tuple-to-body relation is still a
       function.
    2. Change `SiteObservation` storage to values indexed by the sorted site
       address vector. This is the representation prerequisite for S4.8.3 and
       permits constructing candidate keys without a `std::map` lookup per
       byte.
    3. When the full table is constructed, reject conflicts immediately:
       dropping an address cannot repair a conflict between two identical full
       tuples. Do not apply the 255-row limit early; reducing the key can
       collapse rows. Apply the row limit to the final reduced relation.
    4. Replace the per-candidate allocation/copy path with reusable row-key
       storage. At minimum, avoid constructing a new `std::set` and fresh
       result map for every attempted removal. Preserve exact `std::vector`
       key semantics for the final comparison; do not use an unchecked hash as
       the conflict criterion.
    5. Add tests proving that (a) a conflict is rejected before reduction,
       (b) a full key with more than 255 rows can still reduce below the limit
       and must not be rejected early, (c) a 256-row irreducible key remains
       rejected, and (d) an example with removable low and later addresses
       still chooses the same ascending-greedy final key.
    6. Add a focused generation benchmark with synthetic observations and
       enough sites to exercise the pre-limit reduction path. Record time and
       peak RSS before and after in the task commit; output tables must match.

    Implemented indexed observation bytes and reusable open-addressed
    candidate storage with exact tuple comparisons, preserving the ascending
    greedy order and rejecting full-key conflicts before reduction. Added
    coverage for reducible and irreducible row limits and greedy selection.
    On the 256-site / 2,048-observation benchmark, time improved from 1.51 s
    / 29,568 KiB peak RSS to 1.12 s / 4,032 KiB; the table digest remained
    `3844806554138203267`. First8000 keyed output is byte-identical to S4.8.1.
    The full test runner reaches the later a2mcp reboot transcript-baseline
    check and fails there.
  * [x] **S4.8.3 Flatten site-table observation storage.**
    1. Give each entry a single sorted `std::vector<uint16_t>` of site
       addresses and one body plus one flat `std::vector<uint8_t>` (or
       fixed-width view) per candidate state. The value at index `i` is the
       byte for address `i`.
    2. Remove the `std::map<uint16_t, uint8_t>` allocation in each
       `SiteObservation`. If the same entry is accumulated through multiple
       states, resize/merge once after its union of addresses is known rather
       than repeatedly rebuilding maps.
    3. Convert the flattened observations to the final
       `map<vector<uint8_t>, body>` only once after reduction. Keep the
       emitted `addrs`, tuples, and body IDs byte-identical.
    4. Add an address-union test in which different virtual-block observations
       cover different site sets; assert that every row is populated from the
       correct aligned address and no missing-byte fallback is introduced.
    5. Use the S4.8.2 benchmark to verify this task lowers peak RSS.

    Flattened each entry's observation values into one row-major byte vector
    with a parallel body-ID vector, populated only after the union of site
    addresses is known. Added a union/alignment regression that checks every
    row's exact bytes. On the 256-site / 8,192-observation benchmark, peak RSS
    fell from 5,952 KiB to 5,376 KiB; the table digest remained
    `3844806554138203267` (2.82 s before, 3.02 s after). First8000 keyed output
    is byte-identical to S4.8.2. The full test runner reaches the later a2mcp
    reboot transcript-baseline check and fails there.
  * [x] **S4.8.4 Remove avoidable allocation from split and operand scans.**
    1. In `splitVirtualBlock`, retain the reverse instruction walk, but replace
       `std::set<uint16_t> suffixSites` with a sorted, duplicate-free vector of
       suffix bytes. Its ordering must be deterministic and
       `memoryWriteMayHitSuffix` must support the vector with
       `std::lower_bound`; do not switch to a linear 64-KiB-per-call bitmap.
    2. In `computeDynamicOperands`, avoid repeated source-string construction
       and pointer-path lookups: group state indices by source once, then
       compare the two operand bytes for equal decoded instruction shape as
       today. If a bulk range-comparison API already exists or is naturally
       added to `Disas`, use it; otherwise do not add a 64-KiB memory copy just
       to compare one 16-bit operand.
    3. Add split tests for adjacent duplicate site bytes, address wrap at
       `$FFFF`, indexed writes, and zero-page indexed writes against the
       vector-backed helper. Existing result tuples must not change.
    4. Benchmark Bolo planner time/RSS and confirm this task does not trade a
       measurable generation-time improvement for an unbounded per-call
       allocation.

    Replaced split suffix sets with sorted duplicate-free vectors and
    lower-bound queries, while retaining a non-allocating set overload for
    legacy callers. Operand comparisons now group states by run-data source
    once before comparing matching instruction shapes. Added tests for
    duplicate sites, wrapping indexed ranges, and zero-page indexed writes.
    First8000 Bolo time/RSS was 3:25.47 / 1,997,556 KiB before and 3:26.18 /
    1,997,860 KiB after; there was no measurable performance change, and keyed
    output is byte-identical to S4.8.3. The full test runner reaches the later
    a2mcp reboot transcript-baseline check and fails there.
  * [x] **S4.8.5 Audit and test keyed-path safety parity.**

    Keyed generation now applies the multi-recording first-observation check,
    tracks ROM entries missing from the base state, and audits base-block and
    introduced-block safety. Variant tables continue to handle materialized
    block-size differences; stable introduced blocks are allowed, while
    unstable plain introduced blocks are marked unsupported. Existing ROM/I-O
    and observed-ROM-byte checks remain in place.

    Added keyed regressions for a materialized base-size variant, stable and
    unstable introduced blocks, a ROM entry absent from the first recording,
    and an unmaterialized first observation. Unsafe cases assert the verbose
    reason and fail-closed stub; the shared base-mismatch and first-observation
    fixtures also exercise the legacy path. The full test runner passes through
    generation tests and stops at the known a2mcp reboot transcript-baseline
    mismatch. The first8000 Bolo output is byte-identical to S4.8.4
    (1,857,754 bytes).
  * [x] **S4.8.6 Restore useful acceptance assertions, not obsolete shapes.**

    The behavior harness now runs exact total-cycle and normalized event-timing
    checks at both cycle budgets for every fixture. Ambiguous per-PC cycle
    samples are handled as candidate body costs rather than silently skipping
    timing validation. Trace alignment uses the first common generated and
    interpreter event, not a hard-coded warm-restart ROM address. The overlay
    test probes `$0312`; `$030A` is documented in the fixture table as an
    internal instruction, not a keyed entry/yield boundary, so it cannot
    dispatch a probe. No legacy sparse-unit/output-shape greps were restored.

    Acceptance checklist from section 7, all passing in
    `generation-local-behavior-test.py`: class 1—`generation-switch.s`;
    classes 2–3—`generation-local-generic-layout.s`,
    `generation-local-terminal-continuation.s`, `generation-local-multi-variants.s`;
    class 4—`generation-variant-later-opcode.s`; class 5—`generation-two-sites.s`;
    class 6—`generation-local-overlay.s`, `generation-shadow-writes.s`,
    `generation-site-composition.s`; class 7—same-block, unrelated-store,
    indirect-hit, indexed-store, timing, RMW, and stack-written-code fixtures;
    class 8—`generation-local-multi-dynamic.s`; class 9—`generation-semantic-overlap.s`;
    dynamic targets—`generation-dynamic-jmp.s` and `generation-dynamic-jsr.s`.
    Full tests pass through these replay fixtures and stop at the known a2mcp
    reboot transcript-baseline mismatch.
  * [x] **S4.8.7 Verify keyed input-order determinism.**

    The keyed C outputs for `generation-local-multi` and
    `generation-local-multi-variants` are byte-identical when run-data order is
    reversed; no body interning or source-selection canonicalization was
    needed. Both orderings replay the recorded paths with matching RAM,
    registers, and probes; each variants-order executable also rejects an
    unseen tuple through the fail-closed path. `emitKeyed` already captures one
    `dynamicOperands` set for its body emitter, so no separate memoization was
    added.

    `generation-local-multi-test.sh` passes these determinism and replay checks.
    The first8000 Bolo generated C remains byte-identical to S4.8.6; the full
    test runner still stops at the known a2mcp reboot transcript-baseline
    mismatch.

## Stage S5: delete the superseded machinery  [GATE] D2

Only after S4.7 passes.

* [x] **S5.1** Delete `include/apple2tc/local-validity.h`; in
  [system-inc.h](../../include/apple2tc/system-inc.h) remove the four
  `#ifdef APPLE2TC_LOCAL_VALIDITY` regions (include, forward declarations,
  `reset_regs` call, `ram_poke_impl` old-value read and hook). Keep
  `#include <stdlib.h>` only if something still needs it.
  Result: deleted `local-validity.h` and the four regions. `<stdlib.h>` is kept
  because the `generation-local-multi-operand-driver.c` test calls `strtoul` and
  gets it through this header. Verification: all committed targets build; the
  untracked `decoded/bolo/bolo-patched-combined.c` target (`bolo-foo`, present
  only in uncommitted working-tree edits to `decoded/bolo/CMakeLists.txt`) fails
  because it defines `APPLE2TC_LOCAL_VALIDITY` itself and needs the deleted
  header. Multi, fallthrough, behavior and tracking tests pass; keyed Bolo
  first8000 is byte-identical (1,857,754 bytes, md5 `9c0d1dd3…`).
* [x] **S5.2** Delete `tools/apple2tc/LocalValidityUnits.{h,cpp}`,
  `LocalValidityIndex.h`, `SemanticKey.h` (or keep ~50 lines of it as the
  site-reduction helper if S4.4 reuses it), and from
  `SemanticBody.{h,cpp}` everything except `SharedEvidence` and
  `collectSharedEvidence` (move those into `VariantPlan.cpp`; delete the
  header and the rest).
  Result: deleted `LocalValidityUnits.{h,cpp}`, `LocalValidityIndex.h` and
  `SemanticKey.h` (no remaining users), with their CMake entries and the
  commented `SemanticKey.h` include. `SemanticBody.{h,cpp}` is kept whole
  because `SemanticInventoryBuilder::build` still runs the keyed generator's
  multi-source safety check (`PrintSimpleC.cpp`, `safetyInventory`), and it needs
  `Inventory`, `Candidate` and `BodyDescriptor`. The move of
  `collectSharedEvidence` is deferred until that check is removed. Verification:
  build passes; multi, behavior, fallthrough and tracking tests pass; keyed Bolo
  first8000 is byte-identical (1,857,754 bytes).
* [x] **S5.3** In `PrintSimpleC.cpp` delete `SimpleCGenerationPlan`'s old
  methods, `emitLocalValidity`, `LocalContinuationInventory`,
  `LocalContinuationEvidence`, `LocalFallthroughFactor`, `buildLocalContinuations`,
  `factorLocalFallthroughOptions`, `inspectLocalContinuation`,
  `reportLocalContinuations`, `localOptionSourceStates`,
  `localOptionMatchesState`, `localOptionsDistinguishable`, `sameLocalConstraints`,
  `sameLocalBodyLayout`, `matchingOverlappingContext`, `validLocalBlock` (unless
  S4.5 still uses it), the `localUnit` / `localBodyCase` parameters of
  `printSimpleCRange`, and the `--generation-keyed` temporary option.
  Remove `--semantic-inventory` from `apple2tc.cpp` and `printHelp`. Remove all
  `// fprintf(stderr, ...)` commented lines.
  Result: the keyed generator still needs `SemanticInventoryBuilder::collectSharedEvidence`,
  `SemanticInventoryBuilder::build`, `validLocalBlock`, `introducedBlockIsStable`
  and `memoryKindAt`, so those stay (S5.2 and S5.4 keep their parts). Deleted
  the local emitter and its planner helpers, the `localUnit`/`localBodyCase`
  range overload, the `--generation-keyed` and `--semantic-inventory` flags.
  `--generation-local-validity` is now the only generation flag and runs the
  keyed generator; the rename is deferred to S6.7. Test changes: the
  fallthrough test's `fall-through prefix` grep (a comment from the deleted
  emitter) is removed; the multi test's `$0500` expectation is now
  `Unsupported local generation at $0500`; the operand section asserts keyed
  fail-closed diagnostics (`unmaterialized first observation` for single-byte
  extensions, `site bytes do not distinguish bodies` for the extended
  recording) instead of local success. Verification: build passes; multi,
  behavior and fallthrough tests pass; keyed Bolo first8000 is byte-identical
  (1,857,754 bytes, md5 `9c0d1dd3…`); full runner fails only at the known
  a2mcp reboot mismatch.
* [x] **S5.4 Replace the multi-source safety inventory, then delete it and
  byte provenance.** This is one stage with ordered substeps. Do not delete
  `SemanticBody` first. The old `safetyInventory` is currently the only
  consumer of `Candidate`, `Inventory`, `BodyDescriptor`, `ByteEvidence`,
  `OperandBinding`, `MaterializedState`, `Interner`, and
  `generationByteProvenance_`; replacing its one actual query makes all of
  those structures unnecessary.

  **Invariant to preserve.** A run-data file is a source of additional
  observations, not a separate program and not a separate runtime timeline.
  Two files may have the same initial state and may have many identical
  generation states. Merge their *observations*:

  1. all materialized representative states continue to enter `VariantPlan`;
  2. `BodyKey` interns equivalent decoded bodies across files;
  3. one per-entry opcode-site table is built from the union of those bodies;
  4. duplicate `(entry, site tuple, bodyId)` observations collapse at the
     table-building step;
  5. the first-observation check is source-local: every first observation
     recorded by a source file must be materialized by a planned body from
     that same source, but it need not come from the first representative
     state.

  This is deliberately not a merge of generation numbers or a replay of one
  file's generation history into another. Generation indexes and chronology
  are irrelevant after each file has been converted to representative states.
  The existing sorted, duplicate-path-deleted `--run-data` list remains the
  canonical source order.

  * [x] **S5.4.1 Replace the first-observation inventory query with a
    planner query.** In `PrintSimpleC.cpp`, delete
    `safetyInventory`, the `SemanticInventoryBuilder::build(...)` call, and
    the old `materializesFirstObservation(EntryEvidence, ...)`. Add a small
    named function near the other keyed safety functions, for example:

    ```cpp
    void markUnmaterializedFirstObservations(
        const std::vector<Disas *> &states,
        const variant_plan::Planner &planner,
        const std::set<uint16_t> &dynamicOperands,
        MarkUnsupported);
    ```

    Implement it using only the data already in `VariantPlan`:

    1. Group state indexes by `state->runDataPath()`. Keep the resulting
       traversal deterministic by the already sorted input path order.
    2. For each unique source, read that source's
       `RuntimeData::firstInstructions` once. Do not use generation numbers.
    3. For every observed instruction `(pc, observedBytes)`, walk that
       source's virtual blocks and find ranges containing an instruction at
       `pc`. Use `Planner::instructionRange`; do not decode the block again.
    4. Add each containing virtual-block `entry` to an affected-entry set.
    5. Decide whether one of those state/body pairs can emit the observation.
       Compare exactly the bytes which the generated body fixes:
       - the opcode byte at offset 0 must equal the observed opcode;
       - every operand byte at offset >= 1 must equal the observed byte unless
         that instruction PC is in `dynamicOperands`;
       - every compared byte must be known/mapped in that state;
       - the decoded `CPUInst` at `pc` must still have the same
         kind/addressing mode/size as the planned body.
       A dynamic operand is read from `s_ram` at run time, so its recorded
       value is intentionally not compared. Opcode bytes are never skipped.
    6. If none materializes the observation, mark every affected entry
       unsupported with `unmaterialized first observation`. Preserve the
       current useful behavior where an observation with no containing body
       produces no new diagnostic (other filters already cover an
       un-emitted PC), rather than introducing a broad new rejection.

    Add a narrowly scoped `Disas` query if needed:
    `std::optional<bool> memoryWritability(uint16_t)` (null means unmapped,
    true means writable, false means read-only). This answers the only
    mapping question needed by this check and by the introduced-block check;
    do not add an evidence source enum or a provenance array.

    Keep the emitted C unchanged. Before continuing, run
    `generation-local-multi-test.sh`, especially its `operand-b` cases:
    the unextended recording must still diagnose `unmaterialized first
    observation` at `$0600`, the extended conflicting recording must still
    diagnose `site bytes do not distinguish bodies`, and `A2TC_VERBOSE=0`
    remains silent. Check that `generation-local-multi-variants` generated C
    is byte-identical before/after and input-order reversal is still
    byte-identical.
    Result: replaced `safetyInventory` and `materializesFirstObservation` with
    `markUnmaterializedFirstObservations`, which groups states by run-data path,
    indexes planned instructions by PC from `Planner::instructionRange`, and
    checks opcode, non-dynamic operands, mappedness, and decoded kind/mode/size.
    Added `Disas::memoryWritability`. The emitted C is unchanged: the
    `generation-local-multi-variants` output (85288 bytes, md5 0b1f80bb...) is
    byte-identical before and after and under input-order reversal.
    Verification: `generation-local-multi-test.sh`,
    `generation-local-fallthrough-split-test.sh`, and
    `generation-local-behavior-test.py` all pass.

  * [x] **S5.4.2 Replace the introduced-block compatibility check without
    semantic types.** Keep the policy, but reduce its representation:

    - Require `validLocalBlock` semantics inline or in a single
      `isCompleteVirtualBlock` helper in `VariantPlan`: nonempty, starts at
      its requested entry, not invalid/misaligned, and with a valid
      fall-through successor if the final instruction falls through.
    - Replace `memoryKindAt`/`semantic_body::MemoryKind` with direct
      compatibility through `memoryWritability`:
      two addresses match when both values are equal and both optional
      writability values are equal (`null/null` is a match, but
      `null/true` is not).
    - Rewrite `introducedBlockIsStable` to use the byte range from the
      planner/source block, not a `BodyDescriptor`.

    The stable `$0710` and unstable modified `$0710` cases in
    `generation-local-multi-test.sh` must retain their current result and
    reason text. No separate I/O/ROM/writable/unmapped data structure is
    needed.
    Result: replaced `memoryKindAt` with `Disas::memoryWritability` comparison
    in `introducedBlockIsStable`. The existing `validLocalBlock` already meets
    the complete-block requirement, so no new `VariantPlan` helper was added.
    Verification: `generation-local-multi-test.sh` passes, with the `$0710`
    stable and unstable cases unchanged. Keyed Bolo output (1857754 bytes, md5
    9c0d1dd3...) is byte-identical to baseline, and the variants output is
    unchanged.

  * [x] **S5.4.3 Reduce shared evidence to opcode observations and move it
    into `VariantPlan`.** `collectSharedEvidence` currently produces exactly
    two useful maps:

    ```cpp
    struct OpcodeEvidence {
      std::map<uint16_t, std::set<uint8_t>> changedOpcodes;
      std::map<uint16_t, std::set<uint8_t>> executedOpcodes;
    };
    ```

    Put this struct and `collectOpcodeEvidence` in `VariantPlan.{h,cpp}`.
    Preserve its value sources (source instruction evidence, first
    instructions, planned state bytes, the initial image, and recorded
    generation segments), but remove `SemanticInventoryBuilder::build` and
    all descriptor/provenance production. Update `VariantPlan` signatures
    and `PrintSimpleC.cpp` to use `variant_plan::OpcodeEvidence`; do not make
    `OpcodeEvidence` a general "evidence graph." It is only the opcode
    sets needed by variable-site discovery and unexecuted-alternative
    filtering.

    At this point `SemanticBody.h/.cpp` has no caller. Delete both files,
    remove their CMake entries and the `SemanticBody.h` includes/friend
    declaration, and delete the structures `Instruction`, `OpcodeTemplate`,
    `EntryKind`, `EdgeKind`, `OperandKind`, `MemoryKind`, `Mutability`,
    `EvidenceSource`, `MappedByte`, `DecodeContext`, `ByteEvidence`,
    `EntryEvidence`, `Edge`, `OperandBinding`, `EntryContract`,
    `BodyDescriptor`, `Interner`, `Candidate`, `MaterializedState`,
    `Inventory`, and `SemanticInventoryBuilder`. Do not replace them
    one-for-one.
    Result: added `variant_plan::OpcodeEvidence` and
    `variant_plan::collectOpcodeEvidence` to `VariantPlan.{h,cpp}`. The
    collector keeps the same value sources and uses public `Disas` accessors
    (`runDataPath()`, `memoryWritability()`, `asmBlocks()`), so the
    `SemanticInventoryBuilder` friend was removed. Deleted `SemanticBody.{h,cpp}`
    and their CMake entries, and updated `PrintSimpleC.cpp` and
    `variant-plan-test.cpp`.
    Verification: `variant-plan-test` and `generation-state-canonicalization-test`
    pass. `generation-local-multi-test.sh`, `generation-local-fallthrough-split-test.sh`,
    `generation-local-behavior-test.py` and `generation-tracking-test` pass.
    Keyed Bolo output (1857754 bytes, md5 9c0d1dd3...) and variants output
    (85288 bytes) are byte-identical to baseline.

  * [x] **S5.4.4 Remove `generationByteProvenance_` by using mappedness
    directly.** The projection already encodes the only required fact:
    `-1` means unknown and any `0..255` value is materialized. Provenance
    categories `1` (first instruction) and `2` (saved segment) have no
    generation-time consumer after S5.4.1-S5.4.3.

    1. Change `Disas::seedGenerationFirstInstructions` so that, after seeding
       unmapped observed bytes, it immediately installs writable `MemRange`s
       for the contiguous seeded ranges. Reject overlaps and conflicting
       bytes exactly as today. It must not retain a 64K per-state provenance
       vector or return a per-address source tag.
    2. In `findGenerationStateRepresentatives`, construct the initial
       projection after seeding. For each touched address, use the value in
       `memory_` if `findMemRange(address)` succeeds; otherwise use `-1`.
       Apply generation segments exactly as now. Remove the
       `byteProvenance` argument/vector and
       `RepresentativeMap::byteProvenance`.
    3. In `materializeFromProjection`, seed first-observation ranges, then
       copy each projection value. For a touched value `>= 0` whose address
       is still unmapped, coalesce adjacent such addresses into writable
       `MemRange`s. A `-1` value requires no range and must not write memory.
       This replaces the old full-64K provenance scan with a scan of
       `projection.touched`.
    4. Change every caller/test to stop passing/storing byte provenance.
       Delete `generationByteProvenance_` from `Disas`, all writes to it, and
       the validation that accepts values 0/1/2.

    Add or retain focused canonicalization assertions for:
    - an address initially unmapped and first-observed becomes mapped and
      known;
    - an address initially unmapped and only later written becomes mapped in
      that representative;
    - the two states remain distinct while repeated states still intern;
    - an address that stays `-1` stays unmapped.
    Run the generation-state canonicalization test, multi test, behavior
    test, and compacted full/first8000 Bolo generation. Generated C must be
    byte-identical to the pre-S5.4.4 output for the same input.
    Result: removed `generationByteProvenance_`, `RepresentativeMap::byteProvenance`
    and the `byteProvenance` argument of `materializeFromProjection`.
    `seedGenerationFirstInstructions` installs writable ranges for seeded
    bytes, and projections use `memoryWritability`-style mappedness (`-1` when
    unmapped). `materializeFromProjection` coalesces only touched addresses.
    Added `testUnmappedBytesCanonicalizeWhenObservedOrWritten` to
    `generation-state-canonicalization-test.cpp`.
    Verification: canonicalization test, `generation-local-multi-test.sh`,
    `generation-local-fallthrough-split-test.sh` and
    `generation-local-behavior-test.py` pass. Full Bolo (2707009 bytes), first8000
    Bolo (1857754 bytes) and variants (85288 bytes) output are byte-identical to
    the pre-change baseline.

  * [x] **S5.4.5 Deduplicate multi-source observations in `VariantPlan`, not
    in a second inventory.** The existing body interner already deduplicates
    repeated bodies across files, but `buildSiteTables` currently builds one
    candidate observation for every state virtual block before creating the
    final row map. Rewrite it as two passes:

    1. compute the per-entry union of relevant site addresses and count no
       source-specific data;
    2. insert each observation directly into an entry-local ordered map
       `tuple -> bodyId`, retaining the existing `kInvalidBody` filtering.
       If the tuple already exists with the same body, discard it
       immediately. If the body differs, preserve the current "site bytes do
       not distinguish bodies" failure.

    Do not retain a list of source files, generation aliases, or all
    candidate rows. The final row map is the complete union of supported
    variants; it is the object emitted. Exact same body/site observations
    contributed by several JSON files must not increase table work, table
    size or repeated greedy-reduction work. Keep the greedy site reduction
    and its bound.

    Result: `buildSiteTables` now runs two passes over the supported virtual blocks. Pass 1
    computes the per-entry site union. Pass 2 inserts each observation into an entry-local
    `tuple -> bodyId` ordered map, dropping exact duplicates and marking entries whose tuple
    maps to a differing body as "site bytes do not distinguish bodies". No source list or
    candidate-row vector remains. Verification: `variant-plan-test`, canonicalization,
    `generation-local-multi-test.sh`, `generation-local-fallthrough-split-test.sh` and
    `generation-local-behavior-test.py` pass. Full Bolo (2707009 bytes), first8000 Bolo
    (1857754 bytes) and variants (85288 bytes) are byte-identical to the baseline.

  * [x] **S5.4.6 Add a minimal multi-recording equivalence fixture, then
    verify the whole safety contract.** Extend
    `generation-local-multi-test.sh` (reuse
    `generation-local-multi-variants.s`; do not make a Bolo-specific test):

    - make recording A and recording B share an identical base/first
      generation;
    - let B contain one additional opcode variant represented by a later
      generation;
    - generate from `{A,B}`, `{B,A}`, and a single synthetic file containing
      both variants; compare the body/table semantics and replay all paths;
      byte equality between A/B order is required, while source-file wording
      is not;
    - assert that the duplicate shared observation creates no duplicate rows
      by checking semantic table behavior (the smallest body/key counts
      already exposed by unit tests), not by hard-coding generated formatting;
    - keep the existing fail-closed unseen-tuple test;
    - keep the existing deliberately unmaterialized operand case, proving
      that an extra JSON file cannot "invent" a body solely from
      `FirstInstructions`;
    - compile and run the generated C for every recorded path.

    Also run `git grep` and require no production references to
    `Candidate`/`Inventory`/`BodyDescriptor`/`ByteEvidence` in the semantic
    variant sense, `SemanticBody`, `semantic_body`, or
    `generationByteProvenance_`. Generic unrelated `Candidate` types (for
    example `routines.cpp`) are not evidence of a missed deletion.

    Result: `generation-local-multi-test.sh` now builds one synthetic recording from A and B
    (A's first instructions, unioned branch data, `InstructionVariants` listing the pc whose first
    opcode differs, and `generations = A + B[1:]`). `synthetic.json` and `synthetic-dup.json`
    (the duplicate generation also repeated) both generate C that matches `{A,B}` ignoring `//`
    header lines, and both compile and replay with the same RAM and registers for keys A and B.
    The `{A,B}`/`{B,A}` byte equality, the unseen-tuple fail-closed case and the unmaterialized
    operand case still pass. The `git grep` for `SemanticBody`, `semantic_body` and
    `generationByteProvenance_` finds no production references. `BodyInventory` and
    `SiteTableInventory` remain in `VariantPlan` as its own interned tables, not a
    per-generation inventory. Verification: `generation-local-multi-test.sh`,
    `generation-local-fallthrough-split-test.sh`, `generation-local-behavior-test.py`,
    `generation-tracking-test`, `generation-state-canonicalization-test` and `variant-plan-test`
    all pass.

  Completion criteria for S5.4: multi-source generation is the same
  VariantPlan operation as single-source generation with more state
  observations; the only source-sensitive operation is first-observation
  coverage; no provenance, per-generation body inventory, or parallel
  semantic representation remains.
* [x] **S5.5 Tests.** Delete `tests/apple2tc/{local-validity-test.c,
  local-code-view-test.cpp, local-validity-index-test.cpp,
  local-validity-benchmark.cpp, semantic-body-test.cpp}` and their
  `tests/apple2tc/CMakeLists.txt` entries. Eleven fixtures are currently
  referenced by no script, source or CMake file: `generation-dynamic-jmp.s`,
  `generation-dynamic-jsr.s`, `generation-preloaded.s`,
  `generation-semantic-overlap.s`, `generation-site-composition.s`,
  `generation-stack-written-code.s`, `generation-switch-ambiguous.s`,
  `generation-switch-delayed.s`, `generation-switch-independent.s`,
  `generation-switch-no-transition.s`, `generation-validity-rmw.s`. Several map
  to supported classes in section 7 (`semantic-overlap`, `stack-written-code`,
  `validity-rmw`, `site-composition`, `dynamic-jmp/jsr`): add those to the
  behavior test by class instead of deleting them. Delete the rest only after
  `grep -r` confirms no reference and no class needs them.
  Result: deleted the five superseded test sources and their
  `tests/apple2tc/CMakeLists.txt` entries. Deleted the five fixtures with no
  reference (`generation-preloaded.s`, `generation-switch-ambiguous.s`,
  `generation-switch-delayed.s`, `generation-switch-independent.s`,
  `generation-switch-no-transition.s`). The other six listed fixtures were
  already run by `generation-local-behavior-test.py` and are kept. The 4.1
  checks pass; the full runner stops at the known a2mcp reboot mismatch. Keyed
  Bolo first8000 output (`--generation-keyed`, compacted run-data) is
  byte-identical to HEAD: 1,857,754 bytes.
* [x] **S5.6** Wire the remaining unit tests (`generation-state-canonicalization-test`,
  `generation-tracking-test` already runs) into `tests/run-tests.sh` so they
  execute; delete any that cannot be justified.
  Result: added `generation-state-canonicalization-test` to `tests/run-tests.sh`
  after `variant-plan-test`. Nothing deleted, since the test passes and covers
  canonical state keys. Verification: the binary builds and exits 0; the
  runner line is `"$bin/tests/apple2tc/generation-state-canonicalization-test"`.
* [x] **S5.7 Verify:** full build, 4.1 commands, Bolo probe, and the S5.4.6
  multi-source equivalence cases. `git grep -n
  'a2_local\|local_validity\|LocalValidity\|SemanticBody\|semantic_body\|generationByteProvenance'`
  must return nothing outside this plan and historical docs. Check that the
  only cross-file merge object is the existing `VariantPlan` body/site-table
  output; do not accept a replacement inventory under a new name.

  Result: `ninja -C build -k 0` builds everything except `bolo-foo-obj`, which compiles the
  untracked user file `decoded/bolo/bolo-patched-combined.c` (it calls the deleted
  `local_validity_initialize` and `a2_local_*` types). That failure is not from these commits.
  `tests/run-tests.sh` stops at the pre-existing `a2mcp` reboot transcript mismatch. The four
  4.1 scripts and unit tests pass (see S5.4.6). Bolo probe with `bolo-patched-3-first{512,2048,8000}.json`:
  0.47 s / 50.7 MB, 0.68 s / 72.6 MB, 28.2 s / 1.79 GB (HEAD reference 1.22 s / 91 MB, 1.85 s / 115 MB,
  51.3 s / 4.17 GB). Output sizes 1410248, 1413504, 1829412 differ from the plan's HEAD figures because the
  probe input is a different file. With the S5.4 baseline input `/tmp/s5/first8000-compact.json`, first8000 is
  byte-identical to the S5.4.4 baseline (1857754 bytes). The grep returns nothing outside this plan
  and historical docs. The only cross-file merge object is `VariantPlan`'s `BodyInventory`/`SiteTableInventory`.

## Stage S6: general cleanup of the remaining additions

* [x] **S6.1 Revert unrelated edits** (verify build and tests after each):
  (do not touch the `#if 0` in `lib/a2io/a2io.c`; it is the owner's separate
  experiment); `include/apple2tc/BitSet.h` (restore the original raw-array
  implementation; nothing copies a `BitSet`); `lib/a2host/CMakeLists.txt`
  `engine6502` link on `a2host_gui` (revert; add back only if the build
  fails); stray includes added only for the deleted code in
  `ir/IR.h`, `ir/IRUtil.h`, `tools/a6502/a6502.cpp` need no action: they only
  add missing includes.
* [x] **S6.2 Restore `FILE*` printing.** Delete `class SimpleCWriter` and its
  `fprintf` shim. `Disas::printSimpleCRange`, `printSimpleCInst` take
  `FILE *f` again (original signatures from `0a0040a`). The only text-buffer
  constructor has no user.
* [x] **S6.3 One block emitter.** `printSimpleCRange(const AsmBlock&)` and
  `printSimpleCRange(const CompactAsmBlock&)` are identical except for the type.
  Make one function taking a tiny view
  `struct BlockView { uint32_t addr, endAddr, size; bool misaligned; const DecodedInstructionBody &insts; uint32_t fallAddr; bool hasFall; unsigned baseCycles; }`
  built by two helper constructors, or make it a template. Generated text must
  be unchanged.
* [x] **S6.4 `printSimpleCInst` dynamic-operand parameters.** Callers compute
  `(set && set->count(pc)) || languageCard_ || (runData_ && firstInstructions)`
  and then pass both that bool and the set, which the function checks again.
  Pass the set only and compute the flag inside. Unchanged output.
* [x] **S6.5 Operand-changed helper.** Merge
  `Disas::recordedOperandChanged` and `observedOperandChanged` into one function
  with a `bool requireObserved` parameter (or delete `recordedOperandChanged` if
  the planner no longer needs it).
* [x] **S6.6 `GenerationMemoryBits`.** Keep (it is the old three members
  grouped). Delete `reset()` if unused after S2.1; otherwise leave.
* [x] **S6.7 apple2tc.cpp argument handling.** Delete `--generation-state`
  (and `GenerationStateSelection`, `--asm` selection logic),
  `--semantic-inventory` and `--disk2-rom` (the recording must carry
  `Disk2Mounted`; use `runtrim.py --compact --disk2-mounted=...` for old
  files). Collapse the multi-run-data path selection
  (`runDataPath = *std::min_element(...)`, the file-index branches) into one
  helper that returns the sorted list of recording paths. Optionally rename
  `--generation-local-validity` to something shorter such as `--generation-aware`
  (update the tests and docs). Update the tests that used the deleted
  switches.
* [x] **S6.8 Repo hygiene.** `git rm decoded/bolo/__pycache__/*.pyc`; add
  `__pycache__/`, `*.pyc`, `decoded/bolo/exploration-*/`, `*.perf`,
  `perf.data*`, `*.json~`, `keys*.txt~` and `.vscode/` to `.gitignore`.
  Large untracked experiment outputs in `decoded/bolo/` (`bolo-patched-*.json`,
  `bolo-patched-*.c`, `foo.c`, `exploration-*`) stay local; do not commit them.
  Move the repo-root `2026-11-23-context.md` and `HANDOFF.md` to `docs/` (or
  `docs/plans/`) and fix inbound links.
  Remove the `bolo-foo` entry in `decoded/bolo/CMakeLists.txt` if it is only a
  scratch target.
* [x] **S6.9 Keep and document what is justified.** Explicitly keep, with a
  one-line reason in the commit message of S8.1: the emulator write observer
  (needs the old byte value to capture the pre-write code), `Disk2Mounted` and
  `io_set_disk2_rom_present` (Disk II ROM fidelity, with its `a2io_test`),
  `CompactAsmBlockStore` (cheap sharing of identical blocks),
  `RepresentativeMap`/canonicalizer (S3.2), multi-run-data merge,
  `Disas::branchOverlay_` (needed because run data is now shared const).

## Stage S7: IR-C readiness (no code, check only)

* [x] **S7.1** Confirm nothing in `VariantPlan.{h,cpp}` depends on Simple C
  formatting: it should output the virtual blocks, `{entry, siteAddrs, rows ->
  bodyId}` and `bodySource` only, so the IR-C backend can consume it later. If `VariantPlan` includes
  anything from `PrintSimpleC.cpp`, move that include out.

## Stage S8: verification and documentation

* [ ] **S8.1 Final verification.** Full build; run all of 4.1; Bolo probe on
  first512/2048/8000 and on the compacted full recording
  (`runtrim --compact`). Report wall time, max RSS, output size, number of
  `Unsupported local generation` stubs, and Bolo replay frame/PC next to the
  S0 numbers. Targets (to confirm, not guaranteed): first8000 under 10 s and
  under 500 MB; full recording under a few minutes and under a few GB; no
  superlinear growth between first2048 and first8000.
* [ ] **S8.2 Remove S0.3 instrumentation** or keep it behind `A2TC_TIMING` if the
  user wants it.
* [x] **S8.3 Docs.** Rewrite `docs/plans/2026-11-26-code-generation-local-validity-implementation.md`
  down to the current contract and the final design (the file is 5,900 lines
  of iteration history). Update
  [2026-11-17-code-generation-switching.md](2026-11-17-code-generation-switching.md)
  "Next direction" to point at the variant-table design and the revised
  recording-coverage assumption. Update `docs/decompiling` / `CLAUDE.md`
  only where they mention the `a2_local_*` runtime. Document the JSON
  changes (`InstructionVariants`, removed keys, `runtrim.py --compact`) in
  `docs/probes.md` or the doc that already describes run-data.
* [ ] **S8.4** Confirm `git diff 0a0040a..HEAD --stat` shows a net reduction of at
  least ~4,000 lines in `tools/apple2tc`, `include/apple2tc`, `lib/cpuemu` and
  `tests/apple2tc` combined (the planned deletions are roughly: local-validity
  runtime 292, LocalValidity* 530, SemanticBody/Key 760, `emitLocal` family
  ~1,400, serializer/loader dead code ~350, tests ~2,000).

## 5. Disposition of every new structure

| Structure | Where | Disposition |
| --- | --- | --- |
| `GenerationMemoryBits` | DebugState6502.h | keep |
| `Generation::{EvidenceSample,EvidenceCount,InstructionEvidence}` | DebugState6502.h | replace by one global map (S1.2) |
| `Generation::ExecutedInstructionVariant` | DebugState6502.h | delete (S1.1) |
| `InstructionBytes` | InstructionBytes.h | delete (S1.1) |
| `Emu6502::MemoryWrite`, `WriteObserver`, `store()`, `isOrdinaryWritableRAM` | emu6502.h | keep (S2.3 may widen use) |
| `RuntimeData::{SeenVariant,ExecutedInstructionVariant,GenerationInstructionVariants}` | Disas.h | delete (S1.1) |
| `RuntimeData::InstructionEvidence`, `disk2Mounted` | Disas.h | keep |
| `generation_state::{Snapshot,Canonicalizer,RepresentativeMap}` | GenerationState.h | shrink to sparse projection (S3.2) |
| `DisassemblyBodyCache/Signature` | DisassemblyReuse.h | measure, likely delete (S3.5) |
| `CompactAsmBlock`, `CompactAsmBlockStore`, `Disas::compactBlocks_` | Disas.h/.cpp | keep |
| `AsmBlock::decodedBody_` | Disas.h | delete with S3.5 if cache goes |
| `Disas::{generationState_,generationAliases_,generationByteProvenance_,generationObservedBytes_}` | Disas.h | alias/observed/provenance delete (S3.4/S5.4); `generationState_` keep |
| `Disas::branchOverlay_` | Disas.h | keep |
| `semantic_body::*` (everything) | SemanticBody.h | delete; move only the two opcode maps to `variant_plan::OpcodeEvidence` (S5.4.3) |
| `LocalCode*`, `LocalValidity*` | LocalValidity*.h/.cpp | delete (S5.2) |
| `a2_local_*` runtime types and functions | local-validity.h | delete (S5.1) |
| `SimpleCGenerationPlan`, `emitLocal` helpers | PrintSimpleC.cpp | replace (S4/S5.3) |
| `SimpleCWriter` | PrintSimpleC.cpp | delete (S6.2) |
| `findCompactKey` | SemanticKey.h | reuse idea in S4.4 or delete |

## 7. Fixtures per supported class

Every class in section 0 needs at least one fixture that is run through
`a2run --collect`, generated, compiled and compared with the interpreter for
RAM, registers and cycles. Reuse what exists; add what is missing.

| Class | Fixture |
| --- | --- |
| 1 same-length swap | `generation-switch.s` (install, replace, restore) |
| 2 different length / 3 different control flow | `generation-local-generic-layout.s`, `generation-local-terminal-continuation.s`, `generation-local-multi-variants.s` |
| 4 diverge at a later opcode | **new** `generation-variant-later-opcode.s` (B2 listing in 1.8; passes at HEAD, keep as a regression guard) |
| 5 several sites in one block | **new** `generation-two-sites.s` (below) |
| 6 written by another block or callee | `generation-local-overlay.s`, `generation-shadow-writes.s`, `generation-site-composition.s` |
| 7 written in the same block | `generation-same-block.s` (direct), `generation-local-unrelated-store.s`, `generation-validity-indirect-hit.s`, `generation-local-indexed-store.s`, `generation-local-timing.s`, `generation-validity-rmw.s` (RMW), `generation-stack-written-code.s` (stack) |
| 8 operand-only change | `generation-local-multi-dynamic.s` |
| 9 overlapping streams | `generation-semantic-overlap.s` |
| dynamic jump/call targets | `generation-dynamic-jmp.s`, `generation-dynamic-jsr.s` |

New minimal fixture for class 5 (two independent sites in one block, patched
by the caller into three combinations over three runs of the same routine; the
planner must either list every seen combination or reduce to the one site that
decides the body, never silently run a stale body for a combination that was
not seen):

```
        org     $300
        lda     #$a2
        sta     s1
        jsr     routine
        lda     #$a2
        sta     s2
        jsr     routine
        lda     #$a9
        sta     s1
        jsr     routine
        jmp     done
        org     $380
done:   jmp     done
        org     $400
routine:
s1:     lda     #$11
        sta     $0200
s2:     lda     #$22
        sta     $0201
        rts
```

Each fixture should be 5-30 lines. A failing fixture is reproduced by its
`.s` file alone; do not add a generator rule keyed to a fixture.

## 6. Risks and notes

* The variant table trades whole-block validation for simplicity (D1). The
  generator still fails closed for combinations of site values that were not
  seen and for entries whose body depends on a non-site byte, and it now handles
  a store into a later site of its own block by splitting the block (S4.2)
  instead of refusing it.
* The S4.2 split depends on `variableSites` (recorded variation). A store into
  an instruction byte with no recorded variation is not split, consistent with
  the recording-coverage assumption.
* "Filter a body whose entry opcode was never executed while a different opcode
  was" is preserved as the `INVALID` row rule in S4.4; it only needs
  `executedOpcodes`, not per-byte provenance.
* Splitting changes yield granularity and probe visibility (a new block entry
  at the instruction after the store) but not total cycles. Tests must compare
  totals, not per-block `CYCLES` lines (B7).
* Do not run the full 70 MB recording through the old pipeline for validation
  (it previously reached about 27 GB). Use `runtrim --compact` output and
  the first-N files.
