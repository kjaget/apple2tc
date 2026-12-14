# Replacement regions: Phase 2 implementation plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and decisions; it is not an active plan. Open work from it is tracked in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

Status: implemented through Stage R9 (2026-12-12); Gate 2 decided (Section
11.6); results in Section 9. Remaining work is tracked in the
[generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md). This plan implements Phase 2 ("large
replacement views") of the
[generation follow-up plan](2026-12-11-generation-follow-up-plan.md#phase-2-large-replacement-views).
It is written to be followed stage by stage by an implementer who has not seen
the design discussion. Section 8 lists the decisions that need user approval.

## 1. Goal

Generation-aware Simple C already handles small self-modifying code: each
block-entry PC selects one of several bodies by reading a few "site" bytes from
`s_ram` (`select_variant()` in
[system-inc.h](../../include/apple2tc/system-inc.h)). This works well for a few
changed instructions. It does not work well when a program replaces a large
area of code at once:

* the original `bolo.b33` copies its second half from `$4000` to `$6000` at
  startup (relocation);
* EOS loads new code from disk over code that has already run (overlays).

For these cases the generator must:

1. find the generations where a large block of code is replaced;
2. emit one self-contained `switch` for each version of the replaced area
   ("region version"). A reader can then see that the whole area was replaced,
   rather than finding hundreds of per-entry variant tables. This may also open
   up more opportunities for IR-C optimization by correctly grouping blocks
   of common code together rather than intermixing different versions;
3. inside each version, plan local self-modification from that version's own
   evidence only. Variants from an older version do not leak into the new one;
4. select the current version at run time with a cheap byte comparison. Code
   that does not enter a replaced area must not pay anything.

The plan is designed to minimise structural change:

* no change to `a2io`, to `ram_poke_impl()` or to any runtime write path;
* the run-time selector reuses `select_variant()` unchanged;
* the signature (selector) tables are built by the existing
  `variant_plan::buildEntrySiteTable()`;
* each region version is planned by the existing planner (`collectVirtualBlocks`,
  `internBodies`, `buildSiteTables`) on a subset of the states;
* there is one body emitter. The current `emitKeyed()` is split into a planning
  step and an emission step, and both are reused for every unit.

## 2. Evidence that shaped the design

Measured on 2026-12-12 with `cmake-build-release`. A Python prototype of the
inference in Section 4 produced the region results.

### 2.1 What a recorded generation contains

From `DebugState6502::saveGeneration()` in
[DebugState6502.cpp](../../lib/cpuemu/DebugState6502.cpp):

* A generation is saved just before a write hits a byte that was *written and
  then executed* since the last save. `regs.pc` is the PC of the instruction
  that caused the save. It is not necessarily the code that performed the bulk
  copy.
* A generation records only bytes that were **written and then executed**, and
  only where they changed since the last save. Bytes that were written but not
  yet executed are not recorded. A byte is first recorded in the generation
  during which it is first executed, which can be much later than the write.
* Code that came from the input image and was executed without being written is
  never recorded in a generation. `FirstInstructions` holds the first-observed
  bytes at every executed PC. It covers the whole recording and has no time
  stamp.

Consequence: **evidence for a single large replacement arrives in pieces over
many generations.** For unpatched Bolo, the relocation happens before
generation 1. Generation 1 records 2026 changed bytes in `$6097-$80F6`, and the
rest of the relocated code is recorded later as it is first executed:
generations 10, 19, 26, 54, 299, 856, 1136, 2738 and others.

### 2.2 Current behaviour

| Workload | Result today |
| --- | --- |
| `decoded/bolo/bolo.b33` + `bolo_base.json` (2948 generations) | 4.6 s; 1229 representatives; **510 unsupported entries**, 505 of them "introduced block is not stable across states". All except 5 are in `$6000-$80FF` |
| `decoded/eos/eos.json` (8 generations, 5000 frames) | Fatal: `conflicting first-observed bytes at $0907 (instruction PCs $0906 and $0907)` before planning starts |
| `bolo.json`, `bolo-patched-{3,4,5-12}.json` | Work. Largest changed cluster per generation is 118 bytes: a run-time code generator writing 97–118-byte chunks |
| `robotron-1.json`, `robotron.json` | Work. Largest changed cluster is 1 byte |
| `dsk/pinball_1.json`, `pinball_2.json` (DOS 3.3 disk boot `--from-rom`, two menu choices) | Fatal: `conflicting first-observed bytes at $0801 (instruction PCs $0800 and $0801)`. The boot sector executes from `$0801`; the program loaded later starts an instruction at `$0800` |
| `dsk/pinball_3.json` | Fatal: `generation 1 does not support writes to $C100-$FFFF (segment at $E000)`. DOS 3.3 writes `JMP $F128` to language-card RAM at `$E000` and executes it. All three pinball recordings (and EOS) contain this write; recordings 1 and 2 stop at the earlier error |

### 2.2a Disk-boot recordings (pinball, 2026-12-12)

The three pinball recordings boot the same disk from ROM and then run one of
three programs. They share the boot and DOS stages: generation 1 is identical
in all three (1168 bytes: boot sector at `$0801`, DOS at `$9B00-$BFFF`, 3 bytes
at `$E000`). They diverge after the menu choice.

* **No large replacement inside a single run.** Executed code that is later
  overwritten amounts to 20 bytes (pinball 1), 57 bytes (pinball 2) and none
  (pinball 3). All of it is the boot-sector stub at `$0801-$084C`, overwritten
  by the loaded program. Each later load (DOS, then the program) goes into
  memory that has not run code yet. With the default T = 128 no region is
  detected. Even at T = 32, only pinball 2 gets a region (`$0813-$1014`, 57
  qualifying bytes, plus 1235 bytes of new code in the same cluster).
* **The base image is empty** (`--from-rom` with a 2-byte stub). The rule
  "mapped and different" never applies; only overwritten executed code counts.
  This is intended: loading code into empty memory is already handled by the
  existing introduced-block logic.
* **Across runs, the programs mostly occupy different pages.** The final
  recorded bytes differ in only 134 bytes between runs 1 and 2 (`$0800-$084C`,
  `$1796-$17C0`), 42 between 1 and 3 and 74 between 2 and 3. Using all three
  recordings together is therefore mainly a union of code plus a few local
  variants. That is a good test of multi-source determinism (shared prefix,
  then divergence), not of regions.
* Pinball 3 runs only pages `$00`, `$03`, `$08` outside DOS and ROM. It
  probably stopped before reaching its program's code.
* The stage-1 boot code being overwritten by the program is a small "overlay"
  that local variants handle. Every DOS 3.3 boot will show this shape.

Consequences for this plan:

1. Region detection does not change. Pinball joins the set of inputs whose
   output must not change at the default threshold.
2. Stage R2 is needed by every DOS 3.3 boot, not only EOS. It is a
   prerequisite, so do it first and independently of the region flag (D4).
3. Disk-booted workloads are blocked by the language-card write at `$E000`.
   This happens early in boot, so it is a Phase 4 dependency for any end-to-end
   replay of EOS or pinball (D7). Unpatched Bolo remains the only real Phase 2
   end-to-end workload.

### 2.2b More disk recordings and the evidence gap (2026-12-12)

Recordings made with
`a2run --collect --from-rom --preload --frames=6000 --disk1=dsk/<image>.dsk <2-byte stub>`,
without key input:

| Image | Generations | Large replacement | apple2tc generation today |
| --- | --- | --- | --- |
| `Neptune.dsk` | 64 | none (self-modifications of 1–45 bytes) | runs; 64 unsupported entries |
| `Bolo.dsk` | 2 | none (still in its loader after 6000 frames) | runs; 64 unsupported entries |
| `RasterBlasterNightMissionDavidsMidnightMagic.dsk` | 3 | none (waiting at the DOS menu) | fatal: `$E000` language-card write |

Findings:

* **Overlay evidence is scarce.** Across all real recordings, the only large
  replacement of executed code is EOS generation 5 (261 bytes). Without key
  input, programs stop at menus or loaders before loading another part.
  Getting more evidence needs longer, key-driven recordings. It does not need
  language-card support: `a2run` records these programs, and region inference
  (Stage R1) works on any recording.
* **The ROM boot path is rejected.** In both runs that work, all 64
  unsupported entries are `unsupported ROM/I-O entry` at `$FA00-$FFFF`. That is
  the autostart ROM boot path that a `--from-rom` recording starts in
  (generation 0 PC `$FA62`). The generated program would probably stop at its
  first instruction. The cause has not been looked into. It is separate from
  the language card, and it blocks disk-boot replay too (D8).
* The parts of this plan most likely to change with more data are the
  detection rules and defaults (Sections 4.2 and 4.3, Stage R1). Folding,
  planning units and emission (Sections 4.4–4.10, Stages R3–R6) do not depend on
  how many overlays a program has.

### 2.3 Prototype detection results (defaults from Section 4.2)

| Recording | Regions | Events | Notes |
| --- | --- | --- | --- |
| `bolo_base.json` | `$6097-$80F6` | generation 1 (writer PC `$961A`), 2026 qualifying bytes | 2891 later first-recorded bytes fold into version 1; version 0 has no executed code (0 FirstInstructions PCs show pre-install execution) |
| `eos.json` | `$0912-$0A27` (overwritten part; Section 4.3 widens it to `$0912-$0BF8`) | generation 5 (PC `$0924`), 261 overwritten bytes | version 0 is installed: 268 bytes recorded in generations 1–4 |
| `bolo.json`, `bolo-patched-*.json`, `robotron*.json` | none | – | Output must stay byte-identical |

With a single clustering gap of 256 bytes, the Bolo relocation splits into six
regions, and one of them gets a false late "install" at generation 2738. A
second merge gap of 512 bytes plus the coalescing rule in Section 4.3 step D
produce the single region shown.

## 3. Terminology

* **Source**: one `--run-data` file. Its generations are an ordered history.
  Histories from different sources are never concatenated.
* **Region**: an address range `[lo, hi]` within `$0200-$BFFF` that was
  replaced in bulk. Regions do not overlap.
* **Epoch**: for one source and one region, a run of consecutive generations
  between two replacement events. Epoch 0 starts at generation 0.
* **Event**: the generation that starts a new epoch.
* **Fold**: a byte first recorded later in an epoch. It is treated as if it
  held that value from the start of the epoch (Section 4.4).
* **Version**: the region's contents at the start of an epoch, after folds.
  Equal or compatible versions from different epochs or sources are merged
  (Section 4.5). A version is **installed** when there is evidence that code in
  it executed. Otherwise it is **uninstalled** and entering it fails closed.
* **Unit**: a set of states and the entry PCs it owns, planned together. The
  **common unit** owns every entry outside all regions. Each installed version
  of each region is one **region unit** and owns the entries inside the region.
* **Signature**: the small set of addresses in a region whose bytes identify the
  current version at run time.

The follow-up plan's "whole view" is the tuple of current versions of all
regions plus the common unit. We never emit that tuple: each region is selected
independently. This avoids one view per combination of overlays and avoids
duplicating unaffected code (decision D1 in Section 8).

## 4. Design

### 4.1 Overview of the pipeline change

```text
load all run-data ─► inferReplacementRegions()  (new, Section 4.3–4.5)
                           │ RegionPlan: regions, epochs, folds, versions
                           ▼
per source: findGenerationStateRepresentatives(..., plan)  (folds applied)
                           │ representatives + generation→state map
                           ▼
per state: disassemble (unchanged)        state→version table (new)
                           ▼
printSimpleCGeneration(..., layout)
   ├─ planUnit(common)         (existing planner, entries outside regions)
   ├─ planUnit(region r, v)    (existing planner, subset of states,
   │                            entries inside r, unit-local evidence)
   ├─ buildRegionSignature(r)  (existing buildEntrySiteTable)
   └─ emit: tables → version functions → region dispatchers → run_emulated
```

### 4.2 Options and defaults

New `apple2tc` options. They are valid only with generation output and are
rejected otherwise:

| Option | Default | Meaning |
| --- | --- | --- |
| `--replacement-regions` | off until Stage R9, then on | Enable inference and region dispatch |
| `--no-replacement-regions` | – | Disable (added in Stage R9) |
| `--replacement-min-bytes=N` | 128 | Event threshold T: qualifying bytes in one cluster of one generation |
| `--replacement-gap=N` | 256 | Cluster gap G inside one generation |

Fixed internal budgets live in `replacement_regions::Options`. They are not
command-line options:

| Field | Default |
| --- | --- |
| `mergeGap` (Section 4.3 step B) | 512 |
| `coalesceSpan` (Section 4.3 step D) | 4096 |
| `maxRegions` | 8 |
| `maxVersionsPerRegion` | 16 |
| `maxSignatureCandidates` | 256 |
| signature sites / rows | ≤ 8 / ≤ 255 (inherited from `buildEntrySiteTable`) |

T = 128 sits between the Bolo code-generator chunks (≤ 118) and the smallest
real replacement seen (261 for EOS, 2026 for Bolo). Stage R8 re-checks it.

### 4.3 Region inference

Input for each source: generations as segment lists plus the writer PC, and
`FirstInstructions` with instruction sizes. Shared input: the **base image**, an
`int16_t[0x10000]` holding the input binary byte or `-1` where nothing is
mapped. Only addresses `$0200-$BFFF` take part. Zero page, the stack page, I/O,
ROM and the language card are excluded in Phase 2.

All per-address state is held in flat 64 KiB arrays. Every step is
O(total recorded segment bytes + 64 KiB × steps).

**Step A: seeds (per source, then pooled).** Walk generations in order. Keep
`cur[a]` (starting from the base image) and `recorded[a]` (ever recorded in this
source). For generation k ≥ 1, each recorded byte `(a, v)` with `v != cur[a]`
is a *changed* byte. It is also *qualifying* if `recorded[a]` is true or the
base image maps `a`. Unmapped first records do not qualify: they introduce code
into empty memory, which the existing pipeline already handles. Sort the changed
addresses of generation k and cluster them so that neighbours are at most G
apart. A cluster with at least T qualifying bytes is a **seed** with extent
`[lowest changed, highest changed]`. Its extent includes non-qualifying changed
bytes, so a newly loaded overlay that is larger than the old one is covered.
Then update `cur` and `recorded`.

**Step B: extents.** Pool the seeds of all sources, sort them by `lo` and merge
seeds that overlap or are at most `mergeGap` apart. The result is the candidate
region list. The pooling makes the result independent of the order of
`--run-data` arguments.

**Step C1: epochs (per source, per candidate region).** Walk generations again
with `cur[a]`, `everValue[a]` (last recorded value, or none) and
`epochOfRecord[a]` (the epoch in which `a` was last recorded). For generation
k ≥ 1 and region R in epoch e, count the qualifying bytes in R:

* `v != cur[a]` and `epochOfRecord[a] == e`: executed code from this epoch is
  overwritten; or
* `e == 0`, `a` was never recorded, and the base image maps `a` with a different
  value: code is installed over the input image.

If the count is at least T, generation k is an **event**: epoch e+1 starts at k,
with the writer PC and the count kept for provenance. First records inside an
epoch e ≥ 1 never count towards an event. Gradually arriving evidence therefore
never creates new epochs.

**Step D: coalesce and drop.** Drop candidate regions with no event in any
source. Merge two neighbouring regions when their event-generation lists are
identical in every source and the gap between them is at most `coalesceSpan`.
"Replaced in the same generations" is treated as a single replacement. Re-run
Step C1 on the merged list. If more than `maxRegions` remain, keep the
`maxRegions` with the largest total event bytes (ties broken by lower `lo`) and
report the dropped ones in a diagnostic. Dropped regions fall back to the
existing local-variant handling.

**Step C2: folds and contents (per source, per region, per epoch e ≥ 1).**
During epoch e (generations `start+1 .. end-1`), a recorded byte `(a, v)` in R
is a **fold** if:

1. `a` was not recorded earlier in this epoch; and
2. `everValue[a]` is none, or it equals v. An address recorded in an earlier
   epoch with a different value may still have run its old content early in
   this epoch, so it stays an ordinary in-epoch change; and
3. if `a` was never recorded, no FirstInstructions instruction covering `a` has
   bytes that all equal the base image while at least one differs from v. Such
   an instruction would show that the base content executed.

The **version content** for epoch e is the slice of `cur` over R just after
applying generation `start`, overlaid with that epoch's fold bytes. Epoch 0
content is the slice at generation 0 and has no folds. Keep the fold bytes as
`(generation start, address, value)` for Section 4.6.

### 4.4 Why folding is safe

A byte first recorded at generation j was not executed between its last write
and generation j. If it had been, it would have been recorded earlier. Giving
it its value from the start of the epoch therefore changes only the planning
view of code that was not executing. It never changes `s_ram`. Rules 2 and 3 in
Step C2 exclude the one case where older content might still have been running.
Folds are never applied to generation 0, so the base image that initialises
`s_ram` (`printMemoryDefinitions()` uses the first state) is unchanged.

### 4.5 Versions, installation and provenance

* **Installed evidence.** Epochs e ≥ 1 are always installed, because an event
  requires executed bytes. Epoch 0 is installed if some byte in R was recorded
  during epoch 0, or if a FirstInstructions instruction in R has all its bytes
  equal to the epoch-0 content and at least one byte different from every later
  version. Otherwise epoch 0 is **uninstalled**. Bolo: uninstalled. EOS:
  installed.
* **Merging versions.** Visit epochs in a fixed order: source path ascending,
  then epoch index. Merge an epoch into the first existing version of the same
  region whose content has no conflicting known byte, taking the union of known
  bytes. Otherwise create a new version. Restoring an overlay (A → B → A)
  therefore reuses version A. An uninstalled epoch merges only with uninstalled
  versions. Number versions 0..V-1 in creation order. If V exceeds
  `maxVersionsPerRegion`, drop the region with a diagnostic.
* **Provenance** for each version: list of (source path, epoch start
  generation, writer PC, event bytes, fold count). It is emitted as a comment.

### 4.6 Applying folds to states

`Disas::findGenerationStateRepresentatives()` applies segments generation by
generation to a `Projection` and interns each projection. Change: after
applying generation k's segments, also write that source's fold bytes for
epochs starting at k into the projection. Fold addresses are always recorded
addresses, so they are already in `projection.touched`; set them with a
`lower_bound` lookup. When the real first record arrives later it writes the
same value, so the states in an epoch now canonicalise together. The number of
representatives drops; Stage R3 measures by how much.

The **state→version table** is built next to the representative map. For each
generation g of a source: `state = index of stateToRepresentative[g]`, and for
each region r, `version = plan.versionOf(r, source, g)`. Store
`std::vector<std::vector<std::set<uint32_t>>> stateVersions` (state → region →
versions). A state normally has one version per region. A state reached in two
epochs with identical content may have two, and then it is a member of both
units.

### 4.7 Planning units

`planUnit()` is the planning half of today's `SimpleCGenerationPlan::emitKeyed()`
in [PrintSimpleC.cpp](../../tools/apple2tc/PrintSimpleC.cpp). It runs:
opcode evidence → dynamic operands → `collectVirtualBlocks` → `internBodies` →
`buildSiteTables` → safety checks (fixed entry opcodes, ROM checks, introduced
and base-mismatch checks, unmaterialized first observations, unsupported
tables). Its inputs are a unit description:

```cpp
struct UnitSpec {
  std::vector<size_t> stateIndexes;        // ascending global state order
  std::optional<size_t> region;            // empty for the common unit
  uint32_t version = 0;
  std::function<bool(uint16_t)> ownsEntry; // entry PC ownership
};
```

**Common unit**: all states; owns entries outside every region; global evidence,
exactly as today. With no regions this is today's planner and its output must be
byte-identical.

**Region unit (r, v)** for every installed version:

* states: those with version v in `stateVersions[state][r]`;
* owns: entries in `[lo, hi]` of r. Ownership is checked on the *source block*
  entry when collecting blocks (skip the others to save time) and again on the
  virtual-block entry at emission;
* `base` for the introduced/base-mismatch checks is the unit's first state,
  not the global first state;
* **variable sites** = (global variable sites outside r) ∪ (unit-local variable
  sites inside r). Unit-local opcode evidence for `pc` in r, from a new function
  `collectRegionOpcodeEvidence()` in VariantPlan.cpp, is the union of:
  1. the opcode at `pc` in each member state's decoded compact blocks (same as
     `addBlockOpcodes`);
  2. generation-segment bytes at `pc` from generations whose epoch maps to v;
  3. recording-wide evidence at `pc` (InstructionVariants opcodes,
     FirstInstructions opcode) that equals **no** version's content byte at
     `pc`, i.e. unexplained variation, which is kept to stay fail-closed;
  4. the input image byte, only if v is an epoch-0 version.

  `pc` is variable if the union has more than one value. This is where "remove
  any variants for that range" happens: variation explained by other versions
  is excluded.
* **dynamic operands** = `computeDynamicOperands(unit states)` ∪ (global dynamic
  operands outside r). Known limitation: the recording-wide `operandChanged`
  flag cannot be attributed to a version, so an operand that differs between
  overlays at the same PC stays dynamic (read from RAM). This is correct but less
  readable. Stage R8 counts these cases.
* `executedOpcodes` (unexecuted-invalid filtering) stays global.
* multi-source unmaterialized-first-observation check: consider only
  observations in r whose bytes equal version v's content at that PC.

**Blocks that cross a region boundary.** A common-unit source block whose
instruction bytes extend into a region is marked unsupported with the reason
"block crosses replacement region boundary". Fail closed, and count it in
Stage R8. A region-unit block that extends past `hi` is allowed.

### 4.8 Region signature

For region r with rows = all versions, including uninstalled ones:

1. Candidates are addresses in r where every row has a known byte and the bytes
   are not all equal, in ascending address order. Keep at most
   `maxSignatureCandidates`.
2. Build `SiteObservations` with one row per version (`bodyIds[i] = version id`,
   `bytes` = that version's bytes at the candidates) and call
   `variant_plan::buildEntrySiteTable(candidates, observations)`.
3. If the result is `Unsupported` and an uninstalled row exists, retry without
   the uninstalled rows and record the diagnostic "pre-installation entry is not
   detectable for region $LO". If it is still unsupported, drop the region with
   a diagnostic.
4. **Fences**: add the lowest and highest candidate address to the reduced site
   list if they are not already in it and fewer than 8 sites are used. They make
   a partly copied version less likely to match.

The result is `sites`, a `values` matrix (row-major, one row per version) and
the version id of each row.

### 4.9 Generated C shape

Emission order: prologue → common-unit site tables (unchanged names) → for each
region, by ascending `lo`: comment block, signature tables, per-version site
tables, version functions, dispatcher → `run_emulated()` → epilogue. Example
for unpatched Bolo (values elided):

```c
/* Replacement region $6097-$80F6 (2 versions)
 *   version 0: not installed: input image, no code executed here
 *   version 1: installed at generation 1 of bolo_base.json, writer PC $961A,
 *              2026 changed bytes, 2891 bytes first executed later
 */
static const uint16_t s_region_6097_sites[] = {0x6097, 0x60a0, 0x80f6};
static const uint8_t s_region_6097_values[] = {/* version 0 */ ..., /* version 1 */ ...};
static const int s_region_6097_versions[] = {0, 1};

static bool region_6097_v1(void) {
  bool branchTarget = true;
  bool recheck = false;
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    if (recheck) {
      recheck = false;
      if (select_variant(s_region_6097_sites, 3, s_region_6097_values,
                         s_region_6097_versions, 2) != 1)
        return true; /* contents changed: re-dispatch */
    }
    switch (s_pc) {
    case 0x6097: {
      /* bodies emitted by the shared emitter */
    }
    default:
      if ((uint16_t)(s_pc - 0x6097) <= 0x205f) {
        fprintf(stderr, "Unknown code address in region $6097 version 1: $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      return true; /* left the region */
    }
  }
  return true;
}

static bool region_6097(void) {
  switch (select_variant(s_region_6097_sites, 3, s_region_6097_values,
                         s_region_6097_versions, 2)) {
  case 1:
    return region_6097_v1();
  case 0:
    fprintf(stderr, "Replacement region $6097-$80F6 entered before installation at $%04X\n", s_pc);
    error_handler(s_pc);
    return false;
  default:
    fprintf(stderr, "Unknown replacement region contents at $%04X\n", s_pc);
    error_handler(s_pc);
    return false;
  }
}

void run_emulated(unsigned run_cycles) {
  /* ... unchanged ... */
    switch (s_pc) {
    /* common-unit cases, unchanged */
    default:
      if ((uint16_t)(s_pc - 0x6097) <= 0x205f) {
        if (!region_6097())
          return;
        break;
      }
      fprintf(stderr, "Unknown code address: $%04X\n", s_pc);
      error_handler(s_pc);
      return;
    }
  /* ... */
}
```

Rules:

* The common switch has no cases inside any region, so region PCs always reach
  `default`. Common code pays nothing extra.
* Region-unit site tables are named `s_sites_r<lo>v<n>_<entry>` (and the same
  for `s_values_`/`s_bodies_`). Common names are unchanged.
* **Recheck.** While emitting a region-unit body, after each instruction for
  which `instructionWritesMemory(inst) && memoryWriteMayHitSuffix(inst,
  signatureSites)` holds, emit `      recheck = true;`. Such instructions never
  end a block, so the statement is always reached. This covers code inside the
  region that overwrites the region. Writes from outside the region are covered
  because every entry from outside goes through the dispatcher.
* Version functions return `false` only after `error_handler()`. They never call
  the dispatcher, so there is no recursion. Control always returns to
  `run_emulated()`'s loop.
* An uninstalled version gets no function, only the fail-closed `case`.
* The summary line gains `replacement_regions=%zu region_versions=%zu` **only
  when at least one region is emitted**.

### 4.10 Run-time cost

| Path | Cost |
| --- | --- |
| Block outside every region | none (same `switch` as today) |
| Entry into a region from outside, including return from a call | one function call + `select_variant` (≤ 8 sites × ≤ 16 rows; typically 2–3 sites × 2 rows) |
| Block inside a region | one test of a local `bool` + `switch` |
| Store inside a region that may hit a signature byte | sets a `bool`; the next block runs `select_variant` once |
| Leaving a region | one subtraction and comparison in the version `default:`, then return |

There are no write hooks, no dirty flags and no cached selections, which
matches the policy already used for local variants (simplification plan §1.1). If Stage R8 measures a
hot boundary crossing, the first optimisation to try is to put the most recent
version's row first. Make no other change without measurements.

### 4.11 Fail-closed behaviour and accepted limits

Fails closed (error before executing):

* entry into an uninstalled region when the signature can detect it;
* contents that match no version's signature, including most partial
  installations because of the fences;
* an unknown PC inside a region version;
* a block crossing a region boundary;
* everything the existing local planner already rejects inside a unit.

Accepted limits, documented in the CLI help and the README:

* A partial installation that happens to match a full signature, including its
  fences, is not detected. This is the same recording-coverage assumption the
  local tables use.
* Uninstalled versions whose bytes are unknown (unmapped memory) cannot always
  be detected (Section 4.8 step 3).
* Operands that differ between versions at the same PC stay dynamic
  (Section 4.7).

### 4.12 Determinism, multiple sources and old options

* Region inference pools seeds from all sources (Step B) and orders epoch merges
  by sorted source path. The output must not depend on the order of
  `--run-data` arguments.
* No transition is inferred between sources. Each source's epochs come only from
  its own history.
* Without `--replacement-regions`, or when no region survives inference, the
  output must be byte-identical to today's.
* `--rom` input, `--language-card` and `--no-gen` produce no regions. The flag is
  accepted and a note is printed in verbose mode.

## 5. Rules for the implementer

1. Keep the output byte-identical whenever no region is emitted. Check this
   with the digest script from Stage R0 after every stage.
2. Never fold into generation 0 and never change the first state's memory
   image: it produces the `s_mem_*` initialisers.
3. Do not change `system-inc.h`, `a2io` or any write path. Reuse
   `select_variant()`.
4. Do not add caching, dirty flags or write hooks without a Stage R8
   measurement that justifies them and user approval.
5. There is one body emitter. Region units call the same emission code as the
   common unit.
6. Every new loop is bounded by the budgets in Section 4.2. Report every
   dropped region and every fallback in a diagnostic, and print the
   diagnostics with `A2TC_VERBOSE=1`.
7. Add `a2tc_timing::Timer` phases `replacement regions` and
   `region unit planning`, and add counters to the existing `A2TC_TIMING` lines.
8. Build with `ninja -C cmake-build-debug` and run
   `cd tests && ./run-tests.sh ../cmake-build-debug` before every commit. Keep
   commits to one stage each.

## 6. Stages

### Execution order

Stage numbers are identifiers, not the order of work. Work in this order:

1. **R0**: baseline and digest tooling.
2. **R2**: seed-conflict fix. It is independent of the rest and needed by every
   DOS 3.3 boot. Commit it on its own.
3. **R1**: inference module, report only.
4. **R1a: evidence checkpoint.** Stop here for a user decision before going
   further.
5. Depending on the R1a decision, either **R3 → R9** (the region path), or a
   narrow language-card step first (D7, D8) and then R3 → R9.

Stages R3–R6 do not depend on the R1a outcome, except for changes R1a makes to
Sections 4.2 and 4.3. Stage R8 takes in the recordings collected in R1a.

### Stage R0: baseline and digest tooling (no generator change)

Files: `tests/generation-output-digest.sh` (new).

1. Write a script that takes a build directory and prints one line
   `<name> <sha256 of stdout> <exit code>` for each of these generation runs:
   * every fixture in the `cases` table of
     [generation-local-behavior-test.py](../../tests/generation-local-behavior-test.py),
     assembled and collected exactly as that script does it;
   * `decoded/robotron/robotron2084.b33` with `robotron-1.json`;
   * `decoded/bolo/bolo-patched.b33` with `bolo-patched-3-first1024.json`;
   * `decoded/bolo/bolo.b33` with `bolo_base.json`.

   Skip any input that is missing and print `SKIP <name>`. Extra arguments
   (for example `--replacement-regions`) are passed through to `apple2tc`.
2. Save its output from the current `HEAD` in the scratch directory, not in the
   repository. Every later stage compares against it.
3. Record the baseline numbers in Section 2.2 in the commit message.

Done when the script runs twice with identical output.

### Stage R1: inference module, report only

Files: `tools/apple2tc/ReplacementRegions.h`, `tools/apple2tc/ReplacementRegions.cpp`
(new), `tools/apple2tc/CMakeLists.txt`, `tools/apple2tc/apple2tc.cpp`,
`tests/apple2tc/replacement-regions-test.cpp` (new), `tests/apple2tc/CMakeLists.txt`,
`tests/run-tests.sh`.

1. Declare the types. They must not depend on `Disas.h`, so the test can build
   them alone:

   ```cpp
   namespace replacement_regions {
   struct Options { /* fields and defaults from Section 4.2 */ };
   struct SegmentRef { uint16_t addr; const uint8_t *bytes; size_t size; };
   struct GenerationRef { uint16_t writerPC; std::vector<SegmentRef> segments; };
   struct FirstInstructionRef { uint16_t pc; uint8_t size; std::array<uint8_t, 3> bytes; };
   struct SourceRef {
     std::string path;
     std::vector<GenerationRef> generations;
     std::vector<FirstInstructionRef> firstInstructions;
   };
   using BaseImage = std::vector<int16_t>;        // 0x10000 entries, -1 = unmapped
   struct Epoch {
     uint32_t startGeneration, endGeneration;     // [start, end)
     uint16_t writerPC; uint32_t eventBytes, foldCount; uint32_t version;
   };
   struct Fold { uint32_t generation; uint16_t address; uint8_t value; };
   struct Version {
     bool installed; std::vector<int16_t> content;  // hi-lo+1 entries
     std::vector<std::tuple<std::string, uint32_t, uint16_t>> provenance;
   };
   struct Region {
     uint16_t lo, hi;
     std::vector<Version> versions;
     std::map<std::string, std::vector<Epoch>> epochsBySource;
   };
   struct Plan {
     std::vector<Region> regions;
     std::map<std::string, std::vector<Fold>> foldsBySource; // sorted by generation
     std::vector<std::string> diagnostics;
     uint32_t versionOf(size_t region, const std::string &source, uint32_t generation) const;
     std::optional<size_t> regionOf(uint16_t address) const;
   };
   Plan infer(const std::vector<SourceRef> &sources, const BaseImage &base, const Options &options);
   }
   ```

2. Implement Steps A, B, C1, D and C2, then versions (Section 4.5), as separate
   static functions in this order, each with a one-paragraph comment pointing
   to this plan. Use flat arrays (`std::vector<int16_t>(0x10000)` and similar),
   not maps, for per-address state.
3. In `apple2tc.cpp`:
   * parse `--replacement-regions`, `--replacement-min-bytes=` and
     `--replacement-gap=` (positive integers; reject 0 and non-numbers). Reject
     them without generation output;
   * after option validation and before the per-source loop, build `SourceRef`s
     from `runDataCache` for the sorted source paths (instruction sizes from
     `decodeInst`) and a `BaseImage` from `binary`/`start` (empty for `--rom`),
     then call `infer()`;
   * with `A2TC_VERBOSE=1`, print one line per region, version and epoch and
     every diagnostic to stderr, then continue with today's generation,
     ignoring the plan.
4. Unit tests in `replacement-regions-test.cpp`. Build synthetic sources with
   helper functions, then check:
   * no event: 115-byte mapped-different chunks in successive generations
     (Bolo code-generator shape);
   * a relocation install with T exactly reached and with T-1 (no region);
   * gradual arrival: one install generation followed by first records in later
     generations gives one event, the folds, and version 0 uninstalled;
   * a pre-install FirstInstructions instruction matching the base makes
     version 0 installed;
   * overlay A → B → A gives two versions, and epoch 3 maps to version A;
   * an event that changes part of a region keeps the other bytes from the
     predecessor in the version content;
   * fold rule 2: an address recorded in epoch 1 with value x and first
     recorded in epoch 2 with value y is not folded;
   * Step B merge across `mergeGap`, and Step D coalescing (identical event
     lists) versus no coalescing (different event lists);
   * budgets: 9 regions → 8 kept plus a diagnostic; 17 versions → region dropped
     plus a diagnostic;
   * addresses below `$0200` and from `$C000` up are ignored;
   * order independence: permuting `sources` gives an identical `Plan`
     (compare a serialisation).
5. Register the test in `tests/apple2tc/CMakeLists.txt` and run it from
   `run-tests.sh` next to `generation-state-canonicalization-test`.

Done when: the unit tests pass; the verbose report for `bolo_base.json` and
`eos.json` matches Section 2.3 (EOS reports the widened extent `$0912-$0BF8`);
digests are unchanged with and without the flag; inference time for
`bolo-patched-3.json` (31462 generations) is under 5% of the total run.

### Stage R2: tolerate conflicting FirstInstructions seeds covered by generations

Files: `tools/apple2tc/Disas.cpp` (`seedGenerationFirstInstructions`).

EOS stops at `$0907` because two overlays executed different instructions over
the same unmapped bytes. That is exactly the situation that region versions
describe.

1. Before seeding, build a `std::vector<bool> coveredBySegment(0x10000)` from
   this source's generation segments.
2. When a conflict is found at `addr` and `coveredBySegment[addr]` is true, do
   not throw. Mark `addr` as "do not seed", undo any earlier seed of `addr`,
   and count it. Seeding happens per instruction, so do this in two passes:
   first collect the conflicts, then seed the addresses that are not in
   conflict.
3. If the address is not covered, keep the existing fatal error.
4. With `A2TC_VERBOSE=1`, print the number of unseeded conflicting addresses.
5. Test: in `run-tests.sh`, add a fixture to the existing language-card and
   first-instruction Python fixture block. It has two first-observed
   instructions overlapping at an unmapped address, a generation segment
   covering it (expect success), and the same without the segment (expect the
   existing error text).

Done when: digests are unchanged (no current input hits the conflict); EOS,
`dsk/pinball_1.json` and `dsk/pinball_2.json` get past the seeding step. Record
which error each stops at next in the commit message. The expected next error
is the `$E000` language-card write (Section 2.2a), which stays until Phase 4 or
until D7 is decided.

This stage does not depend on R1. It may be done first and committed on its
own.

### Stage R1a: evidence checkpoint (no generator change)

Goal: decide, with data, whether the detection rules and defaults in Sections
4.2 and 4.3 fit real overlay programs, and whether language-card work should
come before Stage R3. The output is a report and a user decision, not code.

Files: `tools/apple2tc/scripts/collect-recordings.sh` (new, small), a results
table in Section 9 of this document. Do not commit recordings, disk images or
key files. Keep them in the scratch directory or under `dsk/`, which is not
tracked.

1. **Collect key-driven recordings.** Aim for recordings in which a program
   actually loads another part of itself. For each, write a key file (see the
   `--key-file` format in `a2run --help` and `decoded/eos/eos.keys`) and record
   with
   `a2run --collect --from-rom --preload --frames=N --key-file=K --disk1=D --out=O <stub.b33>`
   (stub: any 2-byte `.b33`, as for EOS). The script only wraps this command and
   writes the exact command line next to each output. Targets:
   * EOS, longer than 5000 frames and through at least one mission load;
   * each of the three pinball programs, played past the menu (pinball 3 has
     not reached its program yet);
   * each game on `RasterBlasterNightMissionDavidsMidnightMagic.dsk`;
   * `Bolo.dsk` past its loader;
   * `Neptune.dsk` past its first level if it loads further code;
   * any other disk the user supplies.

   Use `--frames` large enough to reach the second load. Record at least two
   with different choices from the same disk, for the multi-source checks.
2. **Run the R1 report** (`A2TC_VERBOSE=1 apple2tc --generation-local-validity
   --replacement-regions ...`) on every new recording and on `bolo_base.json`,
   `eos.json` and `dsk/pinball_*.json`. If a recording stops before the report
   because of the `$E000` write or the seed conflict, run inference without the
   rest of the pipeline. A `--replacement-report-only` debug option that exits
   right after inference is acceptable for this.
3. **For each recording, record in Section 9:** generations; regions and their
   extents; events (generation, writer PC, qualifying bytes); versions and
   whether version 0 is installed; folds; the largest cluster below T (to see
   how close real code generators come); and the threshold sweep T ∈ {64, 128,
   256}, G ∈ {128, 256, 512}.
4. **Check against expectations.** For each program whose behaviour you know
   (for example "loads mission code over `$0900`"), check that it gets a region
   where expected and none where not. List every misclassification together
   with the rule that caused it.
5. **Note the blockers.** For each recording, record whether apple2tc
   generation stops at the `$E000` language-card write, at the ROM-entry
   problem (Section 2.2b) or elsewhere.
6. **Decision meeting with the user.** Propose:
   * changes to Sections 4.2 and 4.3, if any misclassification needs them;
   * the D7 option, based on how many valuable recordings the `$E000` write
     blocks;
   * whether D8 (ROM entries) comes before R3.

Done when Section 9 has the table and the user has decided D7, D8 and any
detection changes. Update this plan with the decision before starting R3.

### Stage R3: apply folds and build the state→version table

Files: `tools/apple2tc/Disas.cpp/.h` (`findGenerationStateRepresentatives`),
`tools/apple2tc/GenerationState.h` (helper), `tools/apple2tc/apple2tc.cpp`.

1. Add `generation_state::setProjectionByte(Projection &, uint16_t, uint8_t)`
   using `lower_bound`. It throws `std::logic_error` if the address is not
   touched.
2. Give `findGenerationStateRepresentatives()` an optional
   `const std::vector<replacement_regions::Fold> *folds`. In the generation loop,
   after the segments of generation k, apply every fold with
   `generation == k`. Keep a cursor into the sorted vector; do not search it.
3. In `apple2tc.cpp`, pass the source's folds when the flag is on and the plan
   has regions. Build `stateVersions` (Section 4.6). This needs a map from
   generation index to state index: `representatives[i]` is the generation
   index of state i.
4. Unit test in `generation-state-canonicalization-test.cpp`: a relocation
   history with gradually arriving evidence gives two representatives with
   folds and more without.

At this stage the output with the flag uses folded states in the single global
planner. That output is an intermediate result and is not the default.

Done when: digests without the flag are unchanged; with the flag, Bolo's
representative count is recorded (expected to fall sharply from 1229) together
with its unsupported count. That count stays high until R5, because the global
first state still differs.

### Stage R4: split `emitKeyed()` into planning and emission (pure refactor)

Files: `tools/apple2tc/PrintSimpleC.cpp`. If a backend-independent struct is
needed, put it in `VariantPlan.h` (see step 4).

1. Move everything in `emitKeyed()` from "opcode evidence" to the end of the
   safety checks into
   `UnitPlan planUnit(const std::vector<Disas *> &unitStates, const UnitSpec &,
   const UnitContext &)`. `UnitPlan` holds `variableSites`, `dynamicOperands`,
   `planner`, `bodies`, `siteTables`, `unsupported`, `fixedEntryOpcodes`,
   `missingROMEntries`, `introducedBlockSources`, the counters used by the
   timing output and `base` (the unit's first state).
2. Turn the `emitBody` lambda and the `case` loop into
   `void emitUnitTables(FILE *, const UnitPlan &, const std::string &prefix)` and
   `void emitUnitCases(FILE *, const UnitPlan &, const std::string &prefix,
   const EmitHooks &)`. The prefix is empty for the common unit. `EmitHooks`
   holds `const std::vector<uint16_t> *recheckSites` (null for the common unit)
   and `std::function<bool(uint16_t)> ownsEntry`.
3. `emitKeyed()` becomes: plan the common unit (all states, owns everything),
   print warnings and the summary, emit the prologue, tables and
   `run_emulated()` with `emitUnitCases`, then the epilogue and timing.
4. Keep the Simple C text in PrintSimpleC.cpp, but keep `UnitSpec` and the
   planning results free of `FILE *` and C strings. Phase 3 (IR-C) will
   consume them.

Done when: digests are byte-identical, with and without the flag; timing is
within noise of R0 on `bolo-patched-3-first16000.json`.

### Stage R5: region units and signatures

Files: `tools/apple2tc/VariantPlan.h/.cpp`, `tools/apple2tc/PrintSimpleC.cpp`,
`tools/apple2tc/Disas.h` (the `printSimpleCGeneration` signature),
`tools/apple2tc/apple2tc.cpp`.

1. Add a parameter `const RegionLayout *layout` to `printSimpleCGeneration`,
   where `RegionLayout { const replacement_regions::Plan *plan;
   std::vector<std::vector<std::set<uint32_t>>> stateVersions; }`. It is null
   without the flag or with no regions.
2. Add an optional `std::function<bool(uint16_t)> ownsSourceBlock` to
   `collectVirtualBlocks()` and skip source blocks whose entry it rejects.
   `internBodies` and `buildSiteTables` then only see owned blocks.
3. Add `collectRegionOpcodeEvidence()` (Section 4.7). It takes the unit
   states, the region and version, the plan, the run-data per source and the
   global evidence, and returns an `OpcodeEvidence` whose `changedOpcodes`
   holds global entries outside r and unit-local entries inside r.
4. In `planUnit()`, for region units: use that evidence; dynamic operands =
   unit ∪ global-outside-r; base = first unit state; restrict the first
   observations (Section 4.7).
5. In the common unit, mark crossing blocks unsupported (Section 4.7) and do
   not emit cases for entries inside any region.
6. Add `RegionSignature buildRegionSignature(const Region &, const Options &)`
   in VariantPlan.cpp, implementing Section 4.8 with `buildEntrySiteTable`. If it
   fails, drop the region before planning. Its entries then return to the
   common unit, which matches the flag-off behaviour for that range.
7. Unit tests in `variant-plan-test.cpp`:
   * signature for 2 versions differing in one byte (1 site + 2 fences);
   * uninstalled row whose bytes are unknown triggers the retry;
   * identical known bytes give unsupported → region dropped;
   * `collectRegionOpcodeEvidence` excludes variation explained by other
     versions and keeps unexplained recording-wide variation.

Done when: digests without the flag are unchanged; with the flag, Bolo's
unsupported count is at most the 5 entries outside the region (record the
number and reasons).

### Stage R6: emission

Files: `tools/apple2tc/PrintSimpleC.cpp`.

1. Emit the parts in the order and with the names given in Section 4.9,
   including the comment block with provenance (source file name only, not the
   full path, so outputs from different directories compare equal).
2. Version functions: the loop skeleton from Section 4.9, with cases from
   `emitUnitCases(f, unit, "r6097v1_", hooks)` with `recheckSites` = signature
   sites. In the body emitter, after `printSimpleCInst` returns for an
   instruction that matches the recheck condition, print `recheck = true;`.
3. Change the `run_emulated()` `default:` as in Section 4.9, one `if` per
   region in ascending `lo` order. With no regions, print the old text exactly.
4. Add the summary fields only when regions are emitted.
5. Compile check: the generated C for a region fixture must compile with
   `-Wall -Werror` for the new code. Use `(void)` casts for locals a version
   might not use.

Done when: digests without the flag are unchanged; Bolo with the flag compiles.

### Stage R7: behaviour fixtures and fail-closed tests

Files: `tests/generation-region-*.s` (new),
`tests/generation-local-behavior-test.py` (new cases),
`tests/generation-region-fail-test.sh` and driver `.c` files (new), `run-tests.sh`.

To keep fixtures small, all of them pass `--replacement-regions
--replacement-min-bytes=16` through the `extra_args` column of the harness,
apart from the sub-threshold case. Each case compares RAM ranges, registers and
cycle traces with the interpreter at budgets 1 and 1000, as the harness already
does.

1. `generation-region-relocate.s`: code at `$0300` copies 64 bytes from `$4000`
   to `$6000`. The image also has different bytes at `$6000` (`DFB`), so they
   are mapped and different. It calls `$6000`, forces a generation boundary
   (store `$60` to `$0500`, `JSR $0500`, store `$EA` to `$0500`), then calls
   `$6020` for the first time, so its bytes are folds. Expect one region,
   version 0 uninstalled, no unsupported entries and interpreter parity.
2. `generation-region-overlay.s`: overlays A (`$4000`) and B (`$4100`), 64 bytes
   each with a common 8-byte prefix, are copied to `$6000` in the order
   A, B, A, each followed by a call. B modifies one of its own operands
   (a local variant inside the version). Expect 2 installed versions, the
   restoration reusing A, a site table only in B's unit, and parity.
3. `generation-region-self-install.s`: a routine inside the region copies new
   bytes over the other half of the region and jumps there. This covers the
   recheck path. Expect a new version after the copy, and parity.
4. Sub-threshold: case 2 at the default threshold has no region, and its digest
   equals the run without the flag (no leakage of the old option).
5. `generation-region-fail-test.sh` with C drivers modelled on
   `generation-local-keyed-unknown-driver.c`. Each runs case 1 or case 2, calls
   `init_emulated()`, changes state and expects a non-zero exit with the given
   message:
   * set `s_pc = 0x6000` before installation → "entered before installation";
   * overwrite one signature byte with an unused value → "Unknown replacement
     region contents";
   * copy only the first half of overlay B → "Unknown replacement region
     contents" (fence);
   * jump to a PC inside the region that no version has → "Unknown code
     address in region".
6. Multiple sources: collect case 2 twice, once stopping before the
   restoration (`--frames` / `--limit`). Generate with both `--run-data` orders
   and compare the outputs byte for byte. Check that the two-source plan has
   the same versions.
7. Grep the generated text of case 2 for exactly two `static bool region_6000_v`
   definitions, no `s_sites_` table for A's entries, and the summary fields.

Done when `run-tests.sh` passes with all new cases.

### Stage R8: real workloads and measurements

Use `cmake-build-release`. Work in the scratch directory, not in the
`decoded/` source directories.

1. **Unpatched Bolo.** Generate with `--replacement-regions` from
   `decoded/bolo/bolo.b33` and `bolo_base.json`. Build the result as a console
   program, using the same objects and libraries as the `bolo-run` target
   created by `add_a2_program` in the root `CMakeLists.txt`. The quickest way is
   a temporary `add_a2_program(bolo-regions ...)` that is not committed. Compare
   with
   `a2run --frames=N --hash-frames=F --key-file=decoded/bolo/keys.txt bolo.b33`
   for an N covering the recording (check the options with `--help`). Required:
   identical frame hashes, no fail-closed exit.
2. **EOS.** Generate with the flag but without `--language-card`. Required: the
   region and version report matches Section 2.3; generation finishes or stops
   only with a reported Phase-4 (language-card) limitation; any replay stops at
   a fail-closed language-card entry rather than with a mismatch. Record the
   frame and PC of the first stop. Full EOS parity belongs to Phase 4.
3. **No-change set.** Run the digest script with and without the flag:
   robotron, the `bolo-patched` recordings and all fixtures must not change.
   Run inference on `dsk/pinball_{1,2,3}.json`, alone and all three together,
   in both argument orders. At the default threshold it must report no regions,
   and the report must not depend on argument order. If D7 adds the interim
   language-card handling, also check generation of the combined pinball input
   for order-independent output.
4. **Measurements.** Make a table with flag off/on for unpatched Bolo and the
   largest `bolo-patched` recording: representatives, regions, versions, units,
   bodies, keyed entries, unsupported entries, generation time, peak RSS
   (`/usr/bin/time -v`), generated source bytes, compile time at `-O2`, object
   size, and replay time for N frames. Include the number of crossing-block
   unsupported entries and of dynamic operands inside regions.
5. **Threshold check.** Run inference only, with T ∈ {64, 128, 256} and G ∈ {128,
   256, 512}, on all available recordings. Record region counts. Keep the
   defaults unless a known workload is misclassified; any change needs user
   approval.
6. If replay of a region-heavy workload is more than 5% slower than flag off
   (where flag off runs at all) or than the interpreter-relative baseline,
   profile and report before optimising (Section 4.10).

Done when the table and the results are added to Section 9 of this document.

### Stage R9: default on, documentation, Gate 2

1. Make region inference the default for generation output. Add
   `--no-replacement-regions`. Keep `--replacement-regions` as an accepted
   no-op.
2. Update the `apple2tc --help` text, the "decoded examples" READMEs for Bolo
   (unpatched now works) and EOS (status), and the Phase 2 section of the
   follow-up plan with a link to this plan and its outcome.
3. Gate 2 review with the user: transition semantics (Section 4.11), Stage R7
   parity, Stage R8 numbers, accepted limits, and readiness for Phase 3 (IR-C
   consumes `UnitSpec` / `UnitPlan`) and Phase 4 (language-card mapping as a
   further selector input of a region over `$D000-$FFFF`).

## 7. Mapping to the follow-up plan

| Follow-up plan item | Covered by |
| --- | --- |
| 2.1 replacement-view evidence | Section 2, Stage R1 report, Stage R1a checkpoint, Stage R8 |
| 2.2 view discovery and promotion | Section 4.3 (thresholds, coalescing, budgets) |
| 2.3 successor views | Sections 4.3 C2, 4.4, 4.5 (contents keep unaffected bytes; restoration reuses a version; folds) |
| 2.4 whole-view dispatch | Sections 4.9, 4.10 (per region, no recursion, bounded) |
| 2.5 tests and measurements | Stages R7, R8 |
| Gate 2 | Stage R9 |

## 8. Decisions for review

* **D1, per-region versions instead of whole-program views.** Each replaced
  region gets its own dispatcher and version functions; code outside regions
  stays in the one common switch. A whole view would duplicate all unaffected
  code and grow with every combination of overlays. Recommended: per region.
* **D2, thresholds.** T = 128 qualifying bytes per cluster per generation, with
  G = 256. Merge gap 512 and coalescing span 4096 are internal. Recommended as
  is, re-checked in R8.
* **D3, uninstalled versions fail closed.** Entering the relocated Bolo region
  before the copy stops with an error instead of running the relocated code on
  the original bytes. The alternative is to fold into generation 0 with no check,
  which is cheaper but silent. Recommended: fail closed.
* **D4, R2 seed-conflict relaxation is general.** It applies to every generation
  run, not only with the flag, but only to inputs that are rejected today.
  Recommended: general.
* **D5, opt-in until R9.** Recommended: yes, because it keeps every existing
  output byte-identical while the work is in progress.
* **D6, unaffected code inside a region is duplicated per version.** For example
  a routine in an overlay area that both overlays leave intact. This is accepted
  for readability; R8 measures the source size.
* **D7, language-card writes in disk-boot recordings.** Every 64 KiB DOS 3.3
  boot writes and executes `JMP $F128` at `$E000` in language-card RAM.
  Generation output rejects the whole run because of it (Section 2.2a), so
  EOS and pinball cannot reach Phase 2 planning. Options:
  (a) leave it to Phase 4 and validate Phase 2 only with unpatched Bolo and
  fixtures;
  (b) an interim stage that turns the fatal error into fail-closed unsupported
  entries at the affected PCs, so planning, inference and output size can be
  measured on disk-boot inputs. Replay would still stop at `$E000` early in the
  boot;
  (c) move the minimum language-card generation support for main-RAM programs
  forward from Phase 4.
  Recommended: decide at Stage R1a. Language-card support does not change the
  main-RAM design in this plan, and it is not needed to collect recordings or
  run inference. It is needed to plan, emit and replay disk-boot programs.
  If R1a shows that the valuable recordings are all blocked by `$E000`, choose
  (c), kept narrow: generation proceeds past upper-memory writes, and
  bank-switched code versions are left to the region mechanism, so Phase 4 can
  later reuse region versions with the bank state as an extra selector input.
  Otherwise choose (b) as a diagnostic step and leave end-to-end disk-boot
  parity to Phase 4.
  Two interactions to keep in mind for (c): code in `$D000-$FFFF` is chosen by
  bank state, not by bytes in `s_ram`, so a region selector there needs the
  mapping state; and EOS overwrites code inside language-card RAM (58 bytes at
  `$EF46` in generation 7), which combines replacement with bank switching.
* **D8, ROM boot entries.** `--from-rom` recordings report `unsupported ROM/I-O
  entry` for the autostart ROM boot path (`$FA00-$FFFF`), even without the
  language card (Section 2.2b). Investigate it at R1a. If it is a small bug in
  the ROM-entry check (`supportedROMByte()` in `PrintSimpleC.cpp`), fix it as
  a separate commit before R3. It is required for any disk-boot replay.

## 9. Results

### 9.1 Stage R1a: evidence checkpoint (2026-12-12)

No new key-driven recordings were collected (decision below). Region counts
from `--replacement-report-only` on the existing recordings, for
T ∈ {64, 128, 256} × G ∈ {128, 256, 512} (column order T64 G128/256/512, T128 ...,
T256 ...):

| Recording | Counts |
| --- | --- |
| `bolo.b33` + `bolo_base.json` | 1 1 1 · 1 1 1 · 2 1 1 |
| `bolo.json`, `robotron.json`, `eos`-stub + `pinball_1/2/3.json` and all three together | 0 at every setting |
| `bolo-patched.b33` + `bolo-patched-3.json` | 1 1 1 · 0 0 0 · 0 0 0 |
| `eos.json` | 2 2 2 · 1 1 1 · 1 1 1 |

Findings: the defaults (T=128, G=256) give the expected result for every known
workload. T=64 turns the Bolo code generator in `bolo-patched-3.json` into a
false region, and a T=256, G=128 run splits the Bolo relocation in two. At
T=32, `pinball_2` gets `$0813-$1014` (the boot stub replaced by the program).
Blockers for generation (not inference): EOS and all pinball runs stop at the
`$E000`/`$EF46` language-card write.

Decisions (user, 2026-12-12): keep the defaults of Sections 4.2 and 4.3
unchanged; D7 option (a) (leave language-card writes to Phase 4); no D8 work
before R3; no new recordings before R3. Recordings collected later are checked
in R8.

### 9.2 Stage R8 results (2026-12-12, release build)

**Unpatched Bolo** (`bolo.b33` + `bolo_base.json`):

| | flag off | `--replacement-regions` |
| --- | --- | --- |
| representatives | 1229 | 1017 |
| regions / region versions emitted | – | 1 (`$6097-$80F6`) / 1 installed (+ 1 uninstalled) |
| bodies (all units) | 3019 | 2238 |
| keyed entries | 515 | 212 |
| unsupported entries | 420 | 1 (common unit, "site bytes do not distinguish bodies"); 0 in the region unit |
| crossing-block unsupported entries | – | 0 |
| generation time | 4.39 s | 3.25 s |
| peak RSS | 527 MB | 441 MB |
| generated source | 1,295,283 B | 1,066,290 B |
| compile time (`cc -O2`) | 19.9 s | 11.6 s |
| object size | 2,254,248 B | 1,902,768 B |
| replay (`--key-file=decoded/bolo/keys.txt`, console build) | stops at frame 90: `Unsupported local generation at $6BB4` | 700 frames in 0.015 s; with 7000 frames it stops at frame 703: `Unknown code address: $0CFA` |

The plan's figure of 510 unsupported entries was not reproduced; 420 is what
this checkout gives with the flag off.

Frame-hash parity: **not established against the interpreter.** The frame
hashes of the generated build are identical to the flag-off generated build for
the 90 frames where both run (hash column only; the cycle column differs).
Against `a2run decoded/bolo/bolo.b33 --preload` with the same key file, the
hashes differ from frame 7. The existing decompiled builds (`bolo-run` from
`bolo.c`, and `bolo-generations-run`) differ from the same reference from frame
1, so this is a property of the comparison, not of the regions: a generated
build starts the program at cycle 0 with no ROM boot, while `a2run` boots the
ROM first and the key file is stamped in absolute cycles. `--key-offset` exists
only in the test driver, not in the front end. The stop at frame 703 is
recorded-coverage, not a region failure; the old decompiled build stops at 725.

**EOS** (`eos.json`, no `--language-card`): inference reports `$0912-$0BF8`
with 2 installed versions (Section 2.3). Generation stops with the Phase 4
limitation `generation 3 does not support writes to $C100-$FFFF (segment at
$EF46)`, after the R2 seed-conflict fix. No replay was possible.

**No-change set**: with and without `--replacement-regions` the digests of all
behaviour fixtures, `robotron-1` and `bolo-patched-3-first1024` are identical;
only `bolo_base` differs. `pinball_1/2/3`, alone and in the orders `1 2 3`,
`3 2 1`, `2 3 1`, report no region at the default threshold (identical
reports); at T=32 the three together give the same `$0813-$1014` report in
both orders. Generation of pinball stops at the `$E000` write (D7 option (a)).

**Thresholds**: see 9.1; no new recordings, defaults unchanged.

**Replay speed**: 700 frames take 15 ms with the flag on. No region boundary
hot spot was measured and no optimisation was attempted (Section 4.10).

Known limits found while testing:

* The collector only starts a generation when an instruction-start byte
  changes, so overlays that differ only in operands never produce an event.
* A routine that rewrites its own executed bytes records its later
  instructions in the next generation, so the earlier version's states lack
  them. The recheck handles a signature change at the next block start, but
  code after the store inside the same block is decoded from the earlier
  version. The R7 fixtures avoid this; it is not covered.

## 10. Reference notes from the planning session (2026-12-12)

This section keeps material from the planning session that the rest of the plan
does not contain. It is reference only; where it disagrees with Sections 4–6,
those sections win.

### 10.1 Reference prototype of region inference

A single-source Python version of Section 4.3, steps A, B, C1 and D. Steps C2
(folds), versions, multiple sources and budgets are not included. Use it as an
oracle when writing the Stage R1 unit tests and checking the R1 report. Its
output for the recordings in this session:

| Command | Output |
| --- | --- |
| `infer_ref.py decoded/bolo/bolo_base.json decoded/bolo/bolo.b33` | 4 candidates, then region `$6097-$80F6`, event `(1, $961A, 2026)` |
| `infer_ref.py decoded/eos/eos.json <EOS stub .b33>` | region `$0912-$0BF8`, event `(5, $0924, 261)` |
| `infer_ref.py decoded/bolo/bolo.json decoded/bolo/bolo-patched.b33` | no candidates |
| `infer_ref.py dsk/pinball_2.json <stub>` | no candidates |
| `infer_ref.py dsk/pinball_2.json <stub> 32` | region `$0813-$1014`, event `(3, $18C7, 57)` |

The EOS stub used was `/home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33`,
a 2-byte image at `$0000`. Any 2-byte `.b33` gives an empty base image.

```python
#!/usr/bin/env python3
"""Reference prototype of Section 4.3 steps A, B, C1, D (single source).
Usage: infer_ref.py RUN_DATA.json INPUT.b33 [T=128] [G=256] [MERGE=512] [SPAN=4096]"""
import json, sys
path, image = sys.argv[1], sys.argv[2]
T, G, MERGE, SPAN = [int(x) for x in (sys.argv[3:] + ['128', '256', '512', '4096'][len(sys.argv) - 3:])]
rec = json.load(open(path)); raw = open(image, 'rb').read()
load, size = raw[0] | raw[1] << 8, raw[2] | raw[3] << 8
base = [-1] * 0x10000
for i in range(size):
    if load + i < 0x10000: base[load + i] = raw[4 + i]
gens = [[(s['addr'] + o, v) for s in g['code'] for o, v in enumerate(s['bytes'])]
        for g in rec['generations']]
pcs = [g['regs']['pc'] for g in rec['generations']]
inrange = lambda a: 0x200 <= a < 0xC000

def step_a():  # seeds: per-generation clusters of changed bytes with >= T qualifying
    cur, recorded, seeds = base[:], [False] * 0x10000, []
    for k, gen in enumerate(gens):
        changed = sorted((a, recorded[a] or base[a] >= 0) for a, v in gen
                         if inrange(a) and v != cur[a])
        if k:
            cl = None
            for a, q in changed + [(1 << 20, False)]:
                if cl and a - cl[1] <= G: cl[1] = a; cl[2] += q; continue
                if cl and cl[2] >= T: seeds.append((cl[0], cl[1]))
                cl = [a, a, int(q)]
        for a, v in gen: cur[a] = v; recorded[a] = True
    return seeds

def step_b(seeds):  # merge seeds closer than MERGE
    out = []
    for lo, hi in sorted(seeds):
        if out and lo - out[-1][1] <= MERGE: out[-1][1] = max(out[-1][1], hi)
        else: out.append([lo, hi])
    return out

def step_c1(regions):  # epochs: events per region
    rid = [-1] * 0x10000
    for i, (lo, hi) in enumerate(regions):
        for a in range(lo, hi + 1): rid[a] = i
    cur, ep_of = base[:], [None] * 0x10000
    epoch, events = [0] * len(regions), [[] for _ in regions]
    for k, gen in enumerate(gens):
        q = [0] * len(regions)
        for a, v in gen:
            r = rid[a]
            if k and r >= 0 and v != cur[a] and (
                    ep_of[a] == (r, epoch[r]) or
                    (epoch[r] == 0 and ep_of[a] is None and base[a] >= 0)):
                q[r] += 1
        for r in range(len(regions)):
            if q[r] >= T: epoch[r] += 1; events[r].append((k, hex(pcs[k]), q[r]))
        for a, v in gen:
            if rid[a] >= 0: ep_of[a] = (rid[a], epoch[rid[a]])
            cur[a] = v
    return events

def step_d(regions, events):  # drop event-less, coalesce identical event lists
    out = []
    for (lo, hi), ev in zip(regions, events):
        if not ev: continue
        key = [e[0] for e in ev]
        if out and out[-1][2] == key and lo - out[-1][1] <= SPAN: out[-1][1] = hi
        else: out.append([lo, hi, key])
    return [[lo, hi] for lo, hi, _ in out]

regions = step_b(step_a())
print('candidates', [(hex(l), hex(h)) for l, h in regions])
regions = step_d(regions, step_c1(regions))
for (lo, hi), ev in zip(regions, step_c1(regions)):
    print(f'region ${lo:04X}-${hi:04X} events (generation, writer PC, qualifying bytes): {ev}')
```

### 10.2 Commands used for the measurements

```shell
# Generation summary, and unsupported entries grouped by reason and by page.
A2TC_VERBOSE=1 cmake-build-release/tools/apple2tc/apple2tc --simple-c \
  --generation-local-validity --run-data=R.json INPUT.b33 > out.c 2> out.err
grep "Generation-aware summary" out.c
grep "Unsupported local generation at" out.err | sed 's/.*: //' | sort | uniq -c
grep "Unsupported local generation at" out.err | awk '{print substr($5,2,2)}' | sort | uniq -c

# Disk-boot recording (a2run is in build/ in this checkout, not in cmake-build-release).
build/tools/a2run/a2run --collect --from-rom --preload --frames=6000 \
  --disk1=dsk/IMAGE.dsk --out=IMAGE.json STUB.b33
```

Notes - for a2run with a .dsk image it should be OK to run without the --preload and STUB.b33
arguments.  Verify the output is the same.  

Note that running RasterBlasterNightMissionDavidsMidnightMagic.dsk (the source of 
the pinball_X.json files) just pops up a menu. Pressing keys 1 2 or 3 loads 3 separate
games. The pinball_X.json file is the result of pressing 1, 2 or 3 then waiting until
the game loads to the attract screen.  We might need to generate keys.txt files for
each case to automate this process.

### 10.3 Facts from reading the code that the plan relies on

* `RepresentativeMap.representatives[i]` is the **generation index** of state
  i. `stateToRepresentative[g]` is also a generation index, not a state index.
  The generation → state map in Stage R3 must translate it.
* The first state (`dis` in `apple2tc.cpp`) is materialised like every other
  state and is also the source of the `s_mem_*` initialisers
  (`printMemoryDefinitions()`). `seedGenerationFirstInstructions()` runs for every
  state and seeds first-observed bytes into **unmapped** memory only. Seeded
  bytes therefore end up in the initial image.
* "Introduced" blocks are entries missing from the **global** first state.
  `introducedBlockIsStable()` compares the block's bytes against that state and
  every other state. Folding alone therefore does not fix unpatched Bolo:
  generation 0 still holds the original bytes at `$6xxx`. Region units, each
  with its own first state as base (Stage R5), are what fix it.
* `collectOpcodeEvidence()` adds the input image byte and every generation
  segment byte at each candidate PC, across the whole recording. That is why
  version-local evidence needs a separate function
  (`collectRegionOpcodeEvidence`).
* `computeDynamicOperands()` uses `state.operandChanged(pc, false)`. That flag
  comes from FirstInstructions and covers the whole recording, so it cannot be
  attributed to one version.
* All emitted stores go through `poke` / `poke_zpg` / `push8` and then
  `ram_poke_impl()`. Addresses from `$D000` up go to `io_poke`. Region checks
  need no store hook (Section 4.10).
* `error_handler()` in `lib/a2host/a2host.c` prints and calls `exit(1)`. The
  `return false` after it in generated code is defensive.
* `add_a2_program(NAME ...)` creates `NAME` (windowed) and `NAME-run`
  (console, same options as `a2run`). Use `NAME-run` for frame-hash parity.
* `a6502` directives: `ORG`, `EQU`/`=`, `ASC`, `DFB`, `DW`, `DS`. There is no
  macro or repeat directive. That is why fixtures use `--replacement-min-bytes`
  rather than writing 128 or more bytes of code by hand.
* Behaviour harness (`tests/generation-local-behavior-test.py`): each case is
  `(name, source, RAM ranges, probe sites, extra_args)`. It records with
  `--collect --limit=20 --frames=150`, stops at `$0380`, and uses
  `generation-switch-yield-driver.c`.
* Collector: a byte's written flag is cleared only when the byte is saved as
  part of an executed range. Generation 0 has no segments. A final generation
  is saved when the recording is serialised.

### 10.4 Data observations behind the defaults

* **The Bolo code generator** (`bolo.json`, `bolo-patched-*`) writes chunks of
  114–115 bytes at strides of 114 bytes that overlap by 1 byte (`$0D4E`,
  `$0DC0`, `$0E32`, … and `$9DAE`, `$9E0E`, …), one chunk per generation. Each
  save is triggered by the overwrite of the previous chunk's last executed byte.
  These are first records, never overwrites of executed code: at most 2
  overwritten bytes per generation.
* **Unpatched Bolo**: the relocated code is first executed in generations 1,
  10, 19, 26, 54, 299, 856, 1136, 2738 and others. Gaps between executed
  clusters are up to about `$37D` bytes. With a 256-byte merge gap the
  relocation splits into six candidates, and the one at `$6F42` gets a false
  "install" at generation 2738; hence `mergeGap = 512` plus coalescing.
* **Unpatched Bolo FirstInstructions**: 37 PCs in the region match the base
  image on the opcode byte alone, by coincidence. Requiring a match on every
  instruction byte, with a difference from the installed version, leaves 0.
  That is why the installed-evidence rule and fold rule 3 compare every byte.
* **EOS**: the overwritten part of generation 5 alone is `$0912-$0A27`; with
  the new bytes in the same cluster the region is `$0912-$0BF8`. Generation 6
  overwrites 16 bytes at `$0902-$0911`, just below the region, which stay local
  variants. Generation 7 overwrites 58 bytes at `$EF46`, in language-card RAM
  (Phase 4).
* **Pinball**: generation 1 is identical in all three recordings (1168 bytes:
  boot sector, DOS, and `$E000 = 4C 28 F1`). `pinball_2` at T = 32 gives a
  natural small real-data region (`$0813-$1014`: the boot stub replaced by the
  program). It is useful as a low-threshold test once D7 and D8 allow generation
  to proceed.

## 11. Implementation outcome and Gate 2 inputs (2026-12-12)

Stages R0, R2, R1, R1a, R3-R9 are implemented, one commit each, in the
execution order of Section 6. Regions are on by default for generation output.

### 11.1 Conclusions

* **Works:** unpatched Bolo generates with 1 unsupported entry instead of 420,
  faster and smaller (Section 9.2). Fixtures (relocate, overlay A-B-A,
  self-store) replay identically to the interpreter; the four fail-closed
  paths and two-source order independence are tested.
* **Not established:** frame-hash parity of generated unpatched Bolo with
  `a2run`. The comparison itself is flawed (generated builds start at cycle 0
  without a ROM boot; key files are stamped in absolute cycles), so even the
  existing decompiled Bolo builds diverge from frame 1. Evidence available:
  hashes equal the flag-off generated build for the 90 frames where it runs;
  700 frames replay cleanly; 7000 frames stop at frame 703 at an unrecorded
  address (`$0CFA`).
* **Blocked, not regions:** EOS and pinball stop at the language-card write
  (`$EF46`, `$E000`), a Phase 4 item (D7 option (a)). ROM-entry rejection
  (D8) was not investigated.
* **Defaults confirmed** (R1a): T=128, G=256. T=64 makes a false region from
  the Bolo code generator.

### 11.2 Findings that change how the design should be read

* The collector starts a generation only when an instruction-start (opcode)
  byte changes. Operand-only differences never produce an event.
* A generation holds code executed in the period before the write that
  triggered it. Instructions executed after that write are recorded in the
  next generation. A routine that rewrites its own executed bytes therefore
  leaves the earlier version's states without its later instructions; the
  recheck switches versions at the next block start, but code after the store
  in the same block is decoded from the earlier version. Not covered by
  tests; a mid-routine re-dispatch fixture would expose it.
* Epoch 0 content includes first-recorded bytes of epoch 0 (otherwise an
  installed epoch-0 version, e.g. EOS, has nothing to build a signature from).
  The pre-install FirstInstructions test compares against the last recorded
  value of later bytes, since fold rule 3 deliberately keeps base-executed
  bytes out of later versions.
* Fold counts omit no-op folds (2858 for Bolo versus the plan's 2891).
* Stage R3 alone lowers Bolo representatives only 1229 to 1017 and raises
  unsupported entries 420 to 485; the gain comes from R5's per-region base.

### 11.3 Deviations from the plan text

* R7: no "B modifies its own operand" local variant; the self-store fixture
  keeps the signature unchanged (recheck emitted and run, no re-dispatch).
  Harness gained per-case `collect_limits`.
* R8: no new key-driven recordings were collected; the parity check above
  replaces item 1's identical-hash requirement.
* Unit counts in the summary line include region units' bodies, keyed and
  unsupported entries.

### 11.4 Pre-existing failures (also fail without this work)

* `generation-local-multi-test.sh`: expected SHA-256 is stale.
* `generation-local-behavior-test.py` case `site-control-flow`.
  `run-tests.sh` stops at the first failure, so later tests were run directly.

### 11.5 Open items for Gate 2

1. Accept the parity gap, or add a key-offset option to the front end (or
   record from a preload start) to make a real comparison possible.
2. Fixture for mid-routine re-dispatch (11.2) and a decision on whether the
   limit needs a code fix or only documentation.
3. Collect key-driven recordings (EOS mission load, pinball programs, other
   disks) to test detection rules; decide D7/D8 once they exist.
4. Phase 3 (IR-C consumes `UnitSpec`/`UnitPlan`) and Phase 4 (language-card
   bank state as an extra selector input of a region over `$D000-$FFFF`).

### 11.6 Gate 2 decisions (2026-12-12)

Recorded after the user's review. Items marked "open" are not decided.

1. **Parity gap (11.5 item 1): accepted for now.** Kept as a TODO to
   investigate later. Options remain a key-offset or start option in the front
   end.
2. **Mid-routine re-dispatch (11.5 item 2, 12.3 item 2): documented, not
   implemented.** The proposed fix stays in this plan. The fixture is not
   written. Implement it when real software shows the pattern.
3. **Fixture gaps (12.3 items 1 and 3): accepted.** The "B modifies its own
   operand" end-to-end fixture and the no-signature fail-closed fixture wait
   until real code is blocked by them.
4. **D1-D6 (Section 8): approved at the recommended values.**
5. **D7: option (c), kept narrow.** Language-card support is built in the
   language-card plan. Region and card planning iterate there until they
   converge. **D8: closed** by the language-card regression test (Stage L0);
   it did not reproduce at HEAD.
6. **`--rom` (12.1, 12.3 item 5): inference stays on for `--rom` input.** The
   fixture is in language-card Stage L0 (`tests/generation-rom-region-test.sh`).
7. **Done (2026-12-13):** readiness for Phase 3 is shown by the [IR and IR-C generation plan](2026-12-13-ir-generation-plan.md) (Stage I7: regions in IR). 11.5 item 4 is done there too. **Was open:** Section 4.11 (fail-closed behaviour and accepted limits) and
   readiness for Phase 3 (IR-C) and Phase 4 (language card). Not decided. Need
   more detail before a decision.

**Update (2026-12-12, later): 4.11 accepted as written; items 2 and 3 reversed.**
The user approved implementing 12.3 item 2 (G2) now, so the language-card plan
can continue. Attempt so far, not yet complete:
- Fixture `tests/generation-region-mid-routine.s` (untracked, not in the
  harness yet). Version A sits in the image at `$6000` so its bytes count as
  base-mapped. Pass 2 rewrites the opcode at `$6006` mid-block. Version B
  copies over A and executes all 27 bytes, so the region covers `$6000-$6019`.
- With regions on, the region forms, but the store at `$6003` writes `$6006`,
  which is not a signature site (sites are `$6000` and `$6019`). So no recheck
  is emitted and the 12.3 item 2 mechanism is not what this fixture exercises.
- The same fixture also fails with `--no-replacement-regions`: the generated
  replay diverges from the interpreter in pass 2 at `$6006`. That is a separate
  local-generation problem and must be investigated before this fixture can
  isolate G2. Not fixed.

**Update (2026-12-12, final): G2 waived; fix documented, not implemented.**
The user chose option (b). Later attempts, all with the current generator:
- *Loop fixture* (`tests/generation-region-mid-routine.s`, untracked): pass 2
  rewrites `$6006` from LDA to LDX inside a loop block. Region forms at
  `$6000-$6019`. Outputs match the interpreter in both modes. The earlier
  "divergence" was a harness artifact: `$6006` has a block-entry marker from
  version A's path, but in version B's copy it is interior, so the PC-sequence
  check fails even though RAM and registers match.
- *Single-run fixture*: the store writes LDX over a later LDA in one block. No
  region forms. Both modes match.
- *Two-version fixture (`v4`)*: region forms at `$6008-$601C`. Signature sites
  are `$6000` and `$601C` (fences plus the distinguishing byte). The store at
  `$6003` writes `$6008`, which is not a site, so no `recheck` is emitted.
  Outputs match in both modes.

Why the bug is not reproduced: the local variant tables already cover
mid-block rewrites whose new opcode was executed in the same run. The 12.3
item 2 path needs a store that hits a signature site, with the new bytes
being a different version's content. Doing that requires rewriting every
signature-differing byte in the same block. A partial rewrite falls under the
accepted limit in 4.11, so it tests that limit rather than G2.

**Expected fix (not implemented):** in `PrintSimpleC.cpp` `emitUnitCases()`
(or `VariantPlan.h` `splitVirtualBlock()`), a region unit's virtual-block
splitter also treats the region's signature sites as suffix sites. A store that
may hit a signature byte then ends its virtual block (`s_pc = next; break;`),
so the `recheck` at the top of the version loop runs before any further
instruction is decoded from the old version. Acceptance fixture: a version whose
block rewrites its own signature byte to another version's content, followed
by an instruction whose old and new opcodes give different RAM. It must fail
without the fix and pass with it.

**Status:** G2 is waived by the user for the language-card work (L4 onward).
Until the fix is implemented, a region's version can execute stale code after a
mid-block store to its signature. The language-card plan's store units
(Section 5.5) use the same splitter, so this limit applies to them as well.

## 12. Code review of R0-R9 (2026-12-12)

Review of commits `006c6cc..5ae8058` against Sections 4-6.

### 12.1 Divergences from the plan, assessed

| Divergence | Verdict |
| --- | --- |
| Epoch-0 content includes epoch-0 first records; pre-install test uses the last recorded value (11.2) | Acceptable. Needed for EOS's installed epoch-0 signature. Side effect: entering the region after only part of epoch 0's code was loaded fails closed ("Unknown replacement region contents"), which is the safe direction |
| No-op folds omitted (2858 vs 2891) | Acceptable, no behavioural effect |
| Summary `bodies`/`keyed_entries`/`unsupported_entries` include region units (11.3) | Acceptable. Anything that parses the summary now sees totals over all units |
| R7: no "B modifies its own operand" fixture; self-store does not re-dispatch (11.3) | **Gap.** Goal 3 (local variants planned from one version's own evidence) has unit tests (`deriveRegionEvidence`) but no end-to-end parity fixture. See 12.3 item 1 |
| R8: no frame-hash parity (11.1) | Open; Gate 2 item 11.5.1 |
| Section 4.12 "`--rom` produces no regions" | Not implemented: inference also runs for `--rom` input (empty base image). `--no-gen` and `--language-card` are already rejected with generation output, so 4.12 only matters for `--rom`. The behaviour is reasonable (only overwrites of executed code count), but it is untested. Either add a ROM fixture or disable regions for `--rom` as the plan says |
| Rule 7: counters in the `A2TC_TIMING` lines | Partly done. The phase timers exist, but `phase=planning counters` still covers only the common unit |

### 12.2 Fixes made during the review

1. `ReplacementRegions.cpp` `flatten()`: the per-generation index stamp was
   `int16_t`. A generation with more than 32767 in-range bytes that rewrites an
   address past that index wrote out of bounds, silently. It is now `uint32_t`.
   Test: `testLargeGenerationLastWriteWins`.
2. `PrintSimpleC.cpp`: the common unit's `case` emission now applies the
   same ownership predicate as its planning (Section 4.7, "again on the
   virtual-block entry at emission"). A common source block that crosses into
   a region is marked unsupported only at its own entry. Its virtual blocks
   can still split (after a store that may hit a suffix site) at a PC inside
   the region. Such a `case` would have run region code without the dispatcher.
3. `apple2tc.cpp`: regions whose versions have no signature are dropped right
   after inference (`dropRegionsWithoutSignature`), before their folds reach
   the generation states. Previously they were dropped only in the emitter,
   after folding, so the range was not planned "as with the flag off" (R5
   step 6). The emitter's own check remains as a backstop.
4. `generation-local-behavior-test.py`: the sub-threshold check compared
   "no flag" with `--replacement-regions`. Since R9 both mean the same thing,
   so the check could never fail. It now compares against
   `--no-replacement-regions`.

R0 digests (release) are byte-identical before and after these fixes.

### 12.3 Follow-up work (not done in the review)

1. **Local variant inside a region version, end to end.** Extend
   `generation-region-overlay.s` so that overlay B patches one of its own
   opcodes between two calls (the collector needs an opcode change, 11.2).
   Expect a `s_sites_r6000v<B>_*` table, no table for A's entries, and
   interpreter parity.
2. **Mid-routine re-dispatch (11.2, Gate 2 item 2).** Proposed code fix: in
   region units, give the virtual-block splitter the signature sites as
   extra suffix sites. A store that may hit a signature byte then ends its
   virtual block (`s_pc = next; break;`), so the `recheck` runs before any
   further instruction decoded from the old version. This reuses the existing
   split rule in `splitVirtualBlock()`. Write the fixture first and check
   that it fails without the change.
3. **Fail-closed test for a region without a signature.** Fix 3 has no
   fixture. A synthetic plan in which only one installed version stays after
   the uninstalled-row retry exercises it.
4. **Region-unit counters** in `A2TC_TIMING phase=planning counters` (rule 7),
   plus the number of dynamic operands inside regions that R8 item 4 asked for.
5. **Decide `--rom`** (12.1): disable regions or add a fixture.
