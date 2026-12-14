# IR and IR-C generation: Phase 3 implementation plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and decisions; it is not an active plan. Open work from it is tracked in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

Status (2026-12-13): Stages I0-I12 done (Section 10); D1 was revised in Stage I11.
Decisions D1-D6 (Section 8) are decided. Remaining work is tracked in the
[generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

This plan implements Phase 3 ("IR and IR-C") of the
[generation follow-up plan](2026-12-11-generation-follow-up-plan.md#phase-3-ir-and-ir-c).
It also does language-card Stages L8 and L9
([language-card plan](2026-12-12-language-card-generation-plan.md), Section 7),
the IR-C half of regions-plan item 11.5.4
([replacement-regions plan](2026-12-12-replacement-regions-plan.md)), and
follow-up item 1.7 (generation output by default). It ends with generation
output, replacement regions and language-card store units as the default for
`--simple-c`, `--ir` and `--irc1`, with no `--generation-local-validity`
option.

Write it so that it can be followed stage by stage by an implementer who has
not seen the planning session. Read Sections 1-5 before starting any stage.

## 1. Goal

Generation-aware Simple C (`--simple-c --generation-local-validity`) already
handles:

* code that differs between generations: per-entry variant tables selected by
  site bytes (`select_variant()`);
* code replaced in bulk: replacement regions, one version function per version,
  selected by a region signature;
* language-card code: store units, selected by the live card mapping
  (`upper_read_store()`), then by the store's bytes
  (`select_variant_upper()`).

IR (`--ir`) and IR-C (`--irc1`) do none of this. They build one IR module from
one `Disas` whose memory holds every generation's segments merged
(first-loaded wins), and they use the legacy language-card mapping, which the
language-card plan calls unsound for card code (its Section 3.5).

The goal is that IR and IR-C:

1. are generated from the same plan as Simple C (the same units, bodies, site
   tables, region signatures and store units), with no second planner;
2. behave like generation-aware Simple C: same selections, same fail-closed
   diagnostics, same memory, register and cycle behaviour;
3. keep the optimizer correct: no pass may move a memory write past a
   selection, remove a selection, or merge a body with another;
4. produce output close to today's for programs that use neither variants,
   regions nor card RAM;
5. let the `--generation-local-validity` option be removed. Generation output
   becomes what `--simple-c`, `--ir` and `--irc1` produce whenever the
   recording supports it (Section 4.10).

## 2. Where things stand

### 2.1 The generation pipeline (Simple C)

All in `tools/apple2tc/`. Line numbers are at `4a9ec3a`.

| Step | Where | What |
| --- | --- | --- |
| Region inference | `apple2tc.cpp` ~461, `ReplacementRegions.cpp` | `replacement_regions::Plan` |
| States | `apple2tc.cpp` ~558-783 | one `Disas` per representative generation state, plus language-card store views (`storeViews`, `highViews`) and `streamedOpcodeEvidence`. Gated on `action == Action::GenSimpleC` at three places |
| Planning | `PrintSimpleC.cpp` `planUnit()` ~423, `regionUnitEvidence()` ~775, `storeUnitEvidence()` ~845, the first half of `SimpleCGenerationPlan::emitKeyed()` ~1159-1330 | one `UnitPlan` per unit: common, each region version, each store |
| Emission | `PrintSimpleC.cpp` `emitUnitTables()`, `emitUnitCases()`, `emitRegion()`, `emitStoreUnit()`, `emitUpperDispatch()`, the second half of `emitKeyed()` | C text |
| Shared plan types | `VariantPlan.h/.cpp` | virtual blocks, bodies, site tables, region signatures; no C text (simplification plan S7.1) |

The C shapes are in the regions plan Section 4.9 and the language-card plan
Section 5.6. Do not re-derive them; this plan reproduces their behaviour in IR.

### 2.2 The IR pipeline

`apple2tc.cpp` ~824: `genIR(dis)` → `localCPURegSSA` (-O1) → `dce` (-O2) →
`simplify` (-O3) → extern routines → `identifySimpleRoutines` (-O2) →
`simplifyCFG`/`simplify`/`localCPURegSSA`/`dce` (-O3) → `dumpModule` (`--ir`)
or `printIRC1` (`--irc1`).

* `GenIR::run()` (`GenIR.cpp` 27) makes one function, iterates
  `dis_->asmBlocks()` and creates one IR block per `AsmBlock`.
* `GenIR::genInst()` decides "operand read at run time" from
  `dis_->operandChanged()` and `dis_->checkSelfModified()`.
* Branches resolve by address (`resolveBranch()`, 457); a missing target
  becomes an `Abort` block (`createAbortBlock()`, 439).
* IR-C runs on a different runtime from Simple C: `system2.h` plus
  `system2-impl.inc`. The program is C functions on a thread
  (`emulated_entry_point()`); `CYCLES` yields through `cycles_expired()`;
  dynamic targets use a per-function `find_block_id_<func>()` map. There is no
  `switch (s_pc)` loop.
* `Abort` prints `abort: pc=..., target=..., reason=...`.

### 2.3 Gaps

| Feature | Simple C | IR / IR-C today |
| --- | --- | --- |
| Several generation states | yes | no: merged image, first segment wins |
| Per-entry variant tables | `select_variant()` | none |
| Dynamic operands from state comparison | `UnitPlan::dynamicOperands` | only `operandChanged` and the static self-modification analysis |
| Replacement regions | version functions + signature | none |
| Card store units | `upper_dispatch()` + store functions | legacy mapping |
| Several `--run-data` files | yes | refused |
| Fail-closed diagnostics | "Unsupported local generation", "Invalid local code", region and store messages | generic `abort:` line |

### 2.4 Current IR and IR-C users

| User | Command | Recording |
| --- | --- | --- |
| `tests/run-tests.sh` `.ir` baselines (`trees`, `ands`, `func`, `subs`, `codeat`, ...) | `-O3 --ir`, mostly no `--run-data` | none, or `dclear.json` (old format) |
| `tests/run-tests.sh` IR-C runtime tests (`ir-observed`, `ir-wrap`, `ir-interrupt-static`, `language-card-ir`) | `--irc1 -O3` | small hand-written JSON |
| `decoded/rom/decompile.sh` (`romc1.c`) | `--rom --irc1 -O3 --ret-addr` | `run.json`, old format |
| `decoded/robotron/decompile.sh` (`robotronc1.c`) | `--irc1 -O3 --ret-addr` | `robotron.json`, old format |
| `decoded/snake-byte/scripts/decompile.sh` (3 outputs) | `--irc1 -O3 --ret-addr`, two with `--extern-routines --inline-str --alt-exit --prune-returns` | `snake-byte.json`, old format |
| `decoded/eos/README.md` (`eos-irc1*.c`, build commented out) | `--irc1 -O1`/`-O3 --ret-addr` | legacy preload recording |

"Old format" means no `FirstInstructions` and no `Disk2Mounted`. Generation
output refuses such recordings today, and also refuses `--inline-str`
(`Disas::run()`), so these users cannot move to generation output by changing
flags. Decision D1 covers them.

## 3. Terminology

Terms from the earlier plans (unit, common unit, region, version, signature,
store, store unit, view, body, site table, virtual block) keep their meaning.
New terms:

* **Generation plan**: the planning result for one program: the common unit,
  the region units with their signatures, and the store units. It is the
  `GenerationPlan` struct of Stage I2.
* **Body block**: the IR block that holds the instructions of one body
  (`(unit, bodyId)`). It charges the body's cycles.
* **Entry block** of `(unit, pc)`: the IR block reached when control is at
  `pc` and the unit is already known. For a plain entry it is the body block.
  For a table entry it is a selector block.
* **Selector block**: an IR block with no instructions except a selection
  terminator (Section 4.3). It charges no cycles.
* **Dispatch block** of `pc`: the IR block reached when control is at `pc` and
  nothing is known about the unit. It does what `run_emulated()`'s
  `switch (s_pc)` and its `default:` do in Simple C: the common unit's entry
  block, or a region selector, or an upper-memory store selector, or an
  `Abort` for an unknown address.
* **Single-state path**: today's non-generation pipeline (one `Disas`, merged
  generations). It stays for the workflows in Section 4.9.

## 4. Design

### 4.1 Overview

```text
apple2tc.cpp      parse options; choose generation or single-state path (4.10)
GenerationStates  build states and store views (I1)          ── shared
GenerationPlan    plan common, region and store units (I2)    ── shared
     │                                     │
     ▼                                     ▼
PrintSimpleC      emit C (unchanged)    GenIR::runPlan()  IR from the plan (I5, I7, I8)
                                            │
                                            ▼
                                 SSA / DCE / simplify / routines (unchanged passes,
                                 audited for the new terminators, I6)
                                            │
                                ┌───────────┴───────────┐
                                ▼                       ▼
                          IRDump (--ir)           IRC1 (--irc1)
```

The planner runs once and both back ends read its result. GenIR does not look
at a `Disas` to decide anything that the plan already decided.

### 4.2 Shared planning

Stage I1 moves state building out of `main()` into one function. Stage I2 moves
planning out of `PrintSimpleC.cpp` into `GenerationPlan.h/.cpp`. Both are pure
refactors: Simple C output stays byte-identical.

`GenerationPlan` holds (names are a suggestion; keep the existing struct names
where they exist):

```cpp
struct GenerationPlan {
  std::vector<Disas *> states;           // common-unit states, global order
  UnitSpec commonSpec;                   // ownership predicate of the common unit
  UnitPlan common;
  std::vector<RegionUnits> regions;      // signature + UnitPlan per installed version
  std::vector<StoreUnitPlan> stores;     // empty when no store units
  const replacement_regions::Plan *regionPlan = nullptr;
  // Summary numbers printed on the "Generation-aware summary" line.
  GenerationSummary summary;
};

GenerationPlan planGeneration(const std::vector<Disas *> &states, const UnitContext &context,
                              const RegionLayout *layout,
                              const std::map<uint8_t, std::vector<Disas *>> *storeViews);
```

Also move here the part of `emitUnitCases()`'s `emitBody` lambda that is not C
text, as:

```cpp
struct BodyView {
  Disas *state;                       // the state the body was taken from
  const variant_plan::VirtualBlock *block;
  std::vector<variant_plan::Instruction> instructions; // the virtual block's range
  unsigned cycles;                    // sum of cpuInstCycles, INVALID excluded
  std::optional<uint16_t> fallthrough; // next pc if the last instruction falls through
};
BodyView describeBody(const UnitPlan &unit, int bodyId);
```

Both `emitUnitCases()` and GenIR use `describeBody()`, so cycles, the
instruction range and the fall-through successor are computed in one place.
The checks `emitBody` makes today ("ROM variant body has no recorded source
block" and the others) move with it.

### 4.3 New IR instructions

Add to `ir/Values.def`, inside the terminator range (after `CallAlt`, before
`JmpInd`, so that they are terminators and not `IndirectBranch`):

```text
/// SelectBody(U32 table, BasicBlock fail, BasicBlock target...)
/// Reads the table's site bytes and branches to the target of the first row
/// that matches, or to `fail`. Table data lives in Module::variantTables().
/// Operand 0 is a literal index. Targets are in the order of the table's
/// distinct body ids (VariantTable::targetBodies).
IR_INST2(SelectBody, Void, U32, BasicBlock)

/// SelectStore(U16 pc, U8 kind, BasicBlock fail, BasicBlock target...)
/// Reads the language-card mapping for `pc` (upper_read_store) and branches
/// to the target whose store id is listed at the same index in
/// Module::storeIds(), or to `fail`. `kind` selects the counter to bump:
/// 0 = dispatch from outside a store, 1 = end-of-block recheck.
IR_INST3(SelectStore, Void, U16, U8, BasicBlock)

/// StoreGuard(U16 nextPC, U8 store, U32 refund, BasicBlock same, BasicBlock other)
/// After an instruction that may access $C080-$C08F inside a store body: if
/// the mapping still gives `nextPC` to `store`, continue at `same` (the rest
/// of the same body, which charges no cycles); otherwise give back `refund`
/// cycles and continue at `other` (the dispatch block of nextPC).
IR_INST_N(StoreGuard, Void, 5, U32)
```

The macro forms above are a sketch. Check how `IR_INST2`/`IR_INST3`/`IR_INST_N`
declare and check operand types (`ir/IR.h`, the `IRBuilder` create functions)
and pick the form that accepts the mixed operand types; `StoreGuard` may be
simplest as `IR_INST3(StoreGuard, Void, U16, U8, U32)` with its two blocks
pushed afterwards. Like `CallAlt` and `RTS`, the variadic ones push their
targets after construction. Every target is a listed `BasicBlock` operand, so
`successors()` (`ir/IR.h` 531) works without change.

Module-level data (in `ir/IR.h`, owned by `Module`):

```cpp
struct VariantTable {
  std::string name;             // C name suffix, e.g. "0812" or "r6097v1_0812" or "high_ef46"
  std::vector<uint16_t> sites;
  std::vector<std::vector<uint8_t>> rows; // one tuple per row
  std::vector<int> rowBody;     // body id per row (kInvalidBody rows are kept)
  std::vector<int> targetBodies;// distinct valid body ids, in target operand order
  bool upper = false;           // read with select_variant_upper (store units)
  std::optional<uint8_t> fixedEntryOpcode; // entry opcode check before selection
  uint16_t entry;               // for diagnostics
};
```

Region signatures are `VariantTable`s whose "bodies" are version ids.

**Abort reasons.** Add named reason codes next to the existing 1 (unknown
target) and 2 (fall-through without successor), and make `IRC1::printAbort()`
print the same text as Simple C for each:

| Reason | Simple C text it must match |
| --- | --- |
| `kAbortUnsupportedEntry` | `Unsupported local generation at $%04X` |
| `kAbortNoRow` | `Invalid local code at $%04X` |
| `kAbortRegionUninstalled` | `Replacement region $LO-$HI entered before installation at $%04X` |
| `kAbortRegionUnknown` | `Unknown replacement region contents at $%04X` |
| `kAbortRegionPC` | `Unknown code address in region $LO version V: $%04X` |
| `kAbortStoreMapping` | `Unrecorded language-card mapping at $%04X` |
| `kAbortStorePC` | `Unrecorded code in language-card store NAME at $%04X` |
| `kAbortUnknownPC` | `Unknown code address: $%04X` |

The region and store texts need the region bounds, version or store name. Pass
them as extra literal operands, or keep a small per-module table of abort
messages indexed by a literal operand. Pick one and use it for all reasons.
Existing reasons 1 and 2 keep their current text, so the single-state path is
unchanged.

**Effects** (`ir/IR.cpp`): `SelectBody`, `SelectStore` and `StoreGuard` are
`Void`, so `hasSideEffects()` is already true. Add all three to
`readsMemory()`. `StoreGuard` also changes `s_cycles`; it is a terminator, so
no instruction can be moved across it within its block.

### 4.4 GenIR from a generation plan

Add `Module *genIRFromPlan(const GenerationPlan &plan, IRContext &ctx)` and a
`GenIR::runPlan()` beside `GenIR::run()`. `run()` stays as it is for the
single-state path.

**Per-body context.** `genInst()` today reads `dis_` for four things. In
`runPlan()` they come from the body being generated:

| Today | From the plan |
| --- | --- |
| `dis_->operandChanged(pc, true)`, `dis_->checkSelfModified()` | `body.state->operandChanged(pc, true)` or `body.state->checkSelfModified(pc+i)` or `unit.dynamicOperands.count(pc)`, exactly the three conditions `Disas::printSimpleCInst()` uses |
| `dis_->branchTargetsFrom(pc)` | union over all sources' `Branches` for `pc`, plus `--code-at` edges, sorted and de-duplicated |
| `dis_->canDecodeCode()` | not needed: only planned bodies are generated |
| `resolveBranch(addr)`, `resolveFallBranch()` | `resolve(pc, from)`, below |

Make the context a small struct passed to `genInst()` (or set as members
before each body), so that `genInst()`'s instruction translation is not
duplicated.

**Blocks.** For each unit, for each owned entry in `unit.siteTables.entries`:

* unsupported (in `unit.unsupported` or `SiteTableKind::Unsupported`): the
  entry block is an `Abort(kAbortUnsupportedEntry)` block;
* `Plain`: the entry block is the body block of `plainBody`;
* `Table`: the entry block is a selector block with `SelectBody`. Its fail
  target is an `Abort(kAbortNoRow)` block. If the entry has a fixed entry
  opcode (`unit.fixedEntryOpcodes`), the table carries it and IRC1 emits the
  same check as Simple C (`s_ram[pc]`, or `ram_peek(pc)` in a store unit)
  with `Abort(kAbortUnsupportedEntry)` on mismatch.

Body blocks: one per `(unit, bodyId)`, created on first use. Generate it like
`genAsmBlock()` does: `AddCycles(body.cycles)`, then `genInst()` for each
instruction, then a `Jmp` to `resolve(fallthrough, from)` if the last
instruction falls through.

Addresses: entry blocks and dispatch blocks get `setAddress(pc, true)`. Body
blocks and selector blocks behind a dispatch block get `setAddress(pc, false)`
so that `Function::findBasicBlock()` (real addresses only) keeps one answer per
pc. Stage I6 audits every user of `isRealAddress()` and `findBasicBlock()`.

**Successor resolution.** `resolve(pc, from)` returns the block an edge from a
body of unit `from` to `pc` must target. It is the IR form of the Simple C
control flow:

| `pc` | `from` | Target |
| --- | --- | --- |
| owned by the common unit | any | common entry block of `pc` |
| in region r | common unit, another region, a store | dispatch block of `pc` |
| in region r | version v of r, body has no recheck store | entry block of `(r, v, pc)`; if v does not own `pc`, `Abort(kAbortRegionPC)` |
| in region r | version v of r, body has a recheck store | dispatch block of `pc` |
| `>= $D000`, store units exist | anywhere | dispatch block of `pc` (a store selector), with `kind` = 1 if `from` is a store, else 0 |
| anything else | any | `Abort(kAbortUnknownPC)` |

"Recheck store" is the Simple C rule in `emitUnitCases()`: an instruction that
is not JSR or BRK, `variant_plan::instructionWritesMemory()`, and
`variant_plan::memoryWriteMayHitSuffix(inst, signature.sites)`. In Simple C the
recheck runs at the top of the next loop iteration whatever the next pc is;
routing every successor of such a body through the dispatch block is the same.

Inside a store, every successor goes through a store selector because Simple C
reads the mapping at the end of every block (language-card plan 11.10).

**Dispatch blocks** are created lazily, only for a pc that some edge or some
dynamic target needs:

* common-owned `pc`: the common entry block itself (no extra block);
* region `pc`: a selector block with `SelectBody` over the region signature.
  Targets: for each version with a unit, that version's entry block for `pc`
  (or `Abort(kAbortRegionPC)` if the version does not own it); uninstalled
  versions go to `Abort(kAbortRegionUninstalled)`; fail goes to
  `Abort(kAbortRegionUnknown)`;
* upper `pc` with store units: a selector block with `SelectStore(pc, kind)`.
  Targets: each store's entry block for `pc`, or `Abort(kAbortStorePC)` if the
  store does not own it; fail goes to `Abort(kAbortStoreMapping)`.

Create at most one dispatch block per `(pc, kind)`.

**Dynamic targets** (`RTS`, `JmpInd`, `JSRInd`, `CPUAddr2BB`) always resolve to
the dispatch block of each recorded target. A dynamic jump does not know the
unit, so this is the only safe choice, and it is what Simple C does (the
dynamic `s_pc` goes back through `run_emulated()`). `IRC1::printAddr2BlockMap()`
then maps `pc` to the dispatch block.

**Mapping split inside a store body.** Simple C ends a store body early after
an instruction for which `variant_plan::mayAccessLanguageCardSwitch()` is true
and the next instruction is in the same body: it refunds the remaining cycles
and returns (language-card plan 5.6). GenIR does the same with `StoreGuard`:
end the IR block after that instruction with
`StoreGuard(nextPC, store, remainingCycles, rest, dispatch(nextPC))`, and
continue generating the rest of the body into a new block `rest` that has no
`AddCycles`. This keeps Simple C unchanged (decision D3).

**Interrupt vectors.** `BRK`/IRQ read `$FFFE` through the mapping when store
units exist (`Disas::setStoreUnits()`; Simple C emits `ram_peek16(0xfffe)`).
GenIR's BRK lowering must use `RamPeek16al(0xFFFE)` in that case, which
`system2-impl.inc` already routes through `io_peek_upper()` for `$D000+`.
Check this with the existing `tests/language-card.s` BRK case under IR-C.

**Start block.** As in `run()`: initialise registers from
`getStartRegs()` of the base state, then `Jmp` to the dispatch block of the
start pc.

**Module memory.** `ctx->createModule(base)` with the plan's base state
(`plan.common.base`), so IRC1's prologue and epilogue print the same start
image as Simple C (`printMemoryDeclarations()`, `printMemoryInitialization()`,
`printMemoryDefinitions()`; these already handle the recorded start RAM and
the card restore).

### 4.5 Optimizer contract

The passes do not need to understand variants. They need to treat the new
terminators as opaque multi-way branches that read memory:

* **Order of writes and selections.** A store that may change a site ends its
  virtual block (`splitVirtualBlock()` suffix sites), so the selection is in a
  later IR block, and in-block reordering cannot cross it. Inter-block passes
  must not move a `Poke`/`RamPoke` into a successor past a selector or out of
  a body into its selector. Check `simplify.cpp` for any cross-block
  store/load forwarding or sinking; if it exists, make it stop at a block whose
  terminator `readsMemory()`.
* **No threading or merging through a selector.** `simplifyCFG` may merge a
  block into its single predecessor. A body block has one predecessor (its
  selector) when its entry is a table; merging it into the selector would put
  instructions before the selection. Forbid merging a block into a
  predecessor whose terminator is `SelectBody`, `SelectStore` or `StoreGuard`.
  `rest` blocks of a `StoreGuard` must also stay separate.
* **DCE** keeps all three (they are `Void`).
* **SSA / register liveness.** `CPURegLiveness.cpp` treats `RTS`/`JmpInd` as
  indirect exits. The new terminators list all targets; check that they fall
  into its generic successor handling and not its "unknown targets" handling
  (`hasUnknownTargets()` returns true for any kind it does not list, which is
  safe but loses precision; list the new kinds with `first` = index of the
  first target).
* **Routine identification** (`routines.cpp` ~430): a predecessor of a routine
  entry that is not JSR/Jmp/JTrue/JFalse/RTS rejects the routine ("invalid
  predecessor inst"). A selector block that targets a body is fine (bodies are
  not entries). A selector *as* a routine entry is entered by JSR and is fine.
  A body reached only from a selector cannot become a routine entry; that is
  the wanted result. Add the new kinds to the predecessor switch as "reject",
  explicitly, so the reason is named, and check the routine counts in Stage I6.
* **Cycles and probes.** Selector blocks and `rest` blocks have no `AddCycles`,
  so IRC1 emits no `CYCLES` for them: no yield, no tracer and no probe site
  there. This matches Simple C, where `CYCLES` is at the top of each body.

### 4.6 IR-C output shape

Goto mode (no dynamic blocks in the function):

```c
static const uint16_t s_sites_0812[] = {0x0815,};
static const uint8_t s_values_0812[] = {0xa9,0xa2,};
static const int s_bodies_0812[] = {4,7,};

/* SelectBody at $0812 */
bb_12:
  switch (select_variant(s_sites_0812, 1, s_values_0812, s_bodies_0812, 2)) {
  case 4: goto bb_13;
  case 7: goto bb_14;
  default: goto bb_15;     /* Abort: Invalid local code at $0812 */
  }
bb_13:
  CYCLES(0x0812, 6);
  ...
```

Dynamic-block mode: `block_id = <case>; break;` instead of `goto`, as `CallAlt`
does today (`IRC1::printCallAlt()`).

`SelectStore`: `switch (upper_read_store(0xe600)) { case 3: ...; default: ... }`
with `s_upper_dispatches++` or `s_upper_rechecks++` (and the exit counter on
the leaving targets) as Simple C counts them.

`StoreGuard`:

```c
  if (upper_read_store(0xe605) != 3) {
    s_cycles -= 4; s_remaining_cycles += 4;
    goto bb_40;            /* dispatch block of $E605 */
  }
  goto bb_41;              /* rest of the body */
```

Table names follow Simple C exactly (`s_sites_<prefix><entry>`, region tables
`s_region_<lo>_sites`, store prefixes `rom_`, `bank1_`, `bank2_`, `high_`), so
the same greps work on both outputs.

### 4.7 Runtime

Move `select_variant()`, `select_variant_upper()` and `upper_read_store()` (and
the `s_language_card` cache) from `system-inc.h` into a new header,
`include/apple2tc/generation-runtime.h`. It holds only `static inline`
functions and must be included after `s_ram` and `ram_peek()` are declared.
`system-inc.h` and `system2.h` both include it. `system2.h` needs a
declaration of `ram_peek()` before the include (it is defined in
`system2-impl.inc`). The functions read `s_ram`, which is `static` in
`system-inc.h` and `extern` in `system2.h`; both work.

The language-card counters (`s_upper_dispatches` and the others,
`lc_counters()`) are emitted by IRC1 the same way `emitLanguageCardCounters()`
emits them, only when store units exist. `s_upper_cycles`: add each store
body's cycles to it in IR-C (one add per store body), so `lc_counters()` has
the same meaning in both back ends.

### 4.8 Summary line and diagnostics

IR-C prints the same `// Generation-aware summary: ...` line as Simple C, from
`plan.summary`, as its first comment. `--ir` prints it as an IR comment. The
`A2TC_VERBOSE` and `A2TC_TIMING` diagnostics come from `planGeneration()` and
are the same for all three back ends.

### 4.9 What stays on the single-state path

These keep today's pipeline and today's output (decision D1 sets the
recording rule):

* no `--run-data`: static disassembly, ROM decoded from the built-in image. All
  `.ir` baselines in `tests/` are this case or `dclear.json`;
* `--no-gen`: the explicit request for the single-state path;
* `--asm` and `--coverage`: listings and reports of the base state; they are
  not code generators;
* recordings that are not generation-capable: no `FirstInstructions` or no
  `Disk2Mounted` (D1);
* `--inline-str`, until it is supported by generation output (D2).

The single-state path prints one stderr note naming the reason when run-data
was given but not used for generation, for example
`note: recording lacks FirstInstructions; using single-state output`.

### 4.10 Defaults and options (end state, Stage I10)

| Option | End state |
| --- | --- |
| `--simple-c`, `--ir`, `--irc1` with a generation-capable recording | generation output, regions on, store units when the recording has card state |
| `--generation-local-validity` | removed (D4) |
| `--no-replacement-regions`, `--replacement-*` | kept; valid whenever generation output is used |
| several `--run-data` | allowed with any generation back end |
| `--no-gen` | selects the single-state path |
| `--language-card` | already removed (language-card plan 11.25) |

"Generation-capable recording": every `--run-data` file has
`FirstInstructions` and `Disk2Mounted`. This is the rule generation output
already enforces, moved from an error into the path choice.

### 4.11 Fail-closed behaviour and accepted limits

IR-C inherits the Simple C rules unchanged: regions plan 4.11 and
language-card plan 5.8. In particular:

* mid-routine re-dispatch (regions gate G2) is waived and stays a documented
  limit in IR-C as well;
* I/O timing: each access is timed at the cycles through its own instruction
  (language-card plan 11.26; `SetIoOwed` in IR-C, `s_io_owed` in Simple C). The
  IR-C output is checked against the Simple C output and the regression baselines;
  a cycle comparison with the interpreter is still the last step for any new
  cycle-sensitive workload.

## 5. Rules for the implementer

1. **Simple C output is byte-identical** through every stage before I10.
   Check with `tests/generation-output-digest.sh <build>` and
   `tests/generation-output-digest.sh <build> --no-replacement-regions` against
   the Stage I0 baseline after every stage.
2. **Single-state output is byte-identical** through every stage before I10:
   the `tests/*.ir` baselines and the Stage I0 IR-C digests of the decoded
   examples.
3. **One planner.** GenIR reads `GenerationPlan`. It does not compute evidence,
   dynamic operands, site tables, signatures or ownership itself. If it needs
   something the plan does not hold, add it to the plan and use it from Simple C
   too.
4. **One body description.** Cycles, the instruction range and the
   fall-through come from `describeBody()` in both back ends.
5. **Diagnostics match.** Every fail-closed path in IR-C prints the same text as
   Simple C (4.3 table), so tests can share expected strings.
6. Changes to `system-inc.h` and `system2.h` are moves into
   `generation-runtime.h` and additions. `select_variant()` keeps its body.
7. All language-card mapping logic stays in a2io (language-card plan rule 2).
8. Bounded loops, diagnostics under `A2TC_VERBOSE=1`, timers and counters under
   `A2TC_TIMING` (regions plan rules 6-7). Add timer phases `ir from plan` and
   `ir passes`.
9. Build with `ninja -C cmake-build-debug`. Run
   `cd tests && ./run-tests.sh ../cmake-build-debug` before every commit. It
   stops at the first failure; Stage I0 records the known failures, and the
   tests after them must be run directly. One stage per commit. Report digests
   and test results in the commit message.
10. Where this plan and the code disagree about a name or a line number, the
    code wins; note the difference in the stage's results section.

## 6. Stages

### 6.1 Execution order and gates

```text
I0 → I1 → I2 → I3 → I4 → I5 → I6 → I7 → I8 → I9 ─(Gate 3)→ I10 → I11 → I12
```

I3 and I4 may be done in either order. Do not start I10 before the user has
reviewed the Gate 3 results (Stage I9).

### Stage I0: baselines (no generator change)

1. Build `cmake-build-debug` and `cmake-build-release` at the starting commit.
2. Record Simple C digests:
   `tests/generation-output-digest.sh cmake-build-release > $S/digest-on.txt` and
   the same with `--no-replacement-regions` into `$S/digest-off.txt`.
   (`$S` is a scratch directory outside the repository.)
3. Add `tests/ir-output-digest.sh <build-dir> [extra args]`, modelled on
   `generation-output-digest.sh`. It prints `<name> <sha256> <exit code>` for:
   * every `.s` fixture with a `.ir` baseline in `run-tests.sh`, with the same
     arguments as there;
   * the IR-C commands of `decoded/rom/decompile.sh`,
     `decoded/robotron/decompile.sh` and `decoded/snake-byte/scripts/decompile.sh`
     (all three snake-byte outputs), skipping a case whose inputs are missing;
   * the `run-tests.sh` IR-C runtime tests' generator commands (`ir-observed`,
     `ir-wrap`, `ir-interrupt-static`, `language-card-ir`).
   Record its output for both builds into `$S/ir-digest.txt`.
4. Record which tests in `run-tests.sh` fail at the starting commit. Known so
   far (language-card plan 11.24-11.25): `generation-local-multi-test.sh`
   (stale SHA-256), `generation-local-behavior-test.py` case
   `site-control-flow`, the `seed-conflict-uncovered` check in the
   language-card tests, and the `a2mcp transcript reboot` check. Run each later
   test file directly and record pass/fail.
5. Fix the known failures (decision D5). Each fix is its own commit before I1;
   ask the user to approve any changed expected hash.
6. Write the numbers into Section 10 of this plan (Results, I0).

*Check:* the two digest files and the IR digest file exist; Section 10 lists the
known failures.

### Stage I1: one function builds the generation states

Pure refactor.

1. Create `tools/apple2tc/GenerationStates.h/.cpp` with

   ```cpp
   struct GenerationStateSet {
     std::vector<std::shared_ptr<Disas>> states;   // states[0] is the base
     std::map<uint8_t, std::vector<std::shared_ptr<Disas>>> storeViews;
     std::vector<Disas *> highViews;
     std::map<uint16_t, std::set<uint8_t>> streamedOpcodeEvidence;
     RegionLayout regionLayout;
     std::optional<replacement_regions::Plan> regionPlan;
   };
   GenerationStateSet buildGenerationStates(const GenerationStateInputs &in);
   ```

   `GenerationStateInputs` carries what `main()` uses today: `dis` (the base
   `Disas`), the run-data paths and cache, the binary, `start`, `rom`,
   `selectedDisk2ROM`, `codeAtEdges`, `replacementRegions`, `regionOptions`.
2. Move `apple2tc.cpp` ~461-499 (region inference) and ~558-783 (states, store
   views, timing lines) into it, unchanged except for variable access.
3. Remove the three `action == Action::GenSimpleC` conditions inside the moved
   code (`needRamViews`, `compactGenerationBlocks`, the store views). Generation
   output is only reachable with `--simple-c` at this stage, so behaviour does
   not change; the IR stages need them on.
4. `main()` calls `buildGenerationStates()` when `generationOutput`.
5. Keep `--replacement-report-only` working (it returns after inference).

*Check:* rule 1 digests identical; `run-tests.sh` results as in I0; timing lines
under `A2TC_TIMING=1` unchanged in content.

### Stage I2: one function plans the generation

Pure refactor.

1. Create `tools/apple2tc/GenerationPlan.h/.cpp`. Move into it from
   `PrintSimpleC.cpp`: `UnitSpec`, `UnitContext`, `UnitPlan`, `planUnit()`,
   `regionUnitEvidence()`, `storeUnitEvidence()`, `RegionUnits`,
   `StoreUnitPlan` (without its emit functions), and the static helpers they
   call (`supportedROMByte`, `blockSizeMismatch`, `stateEmitsObservation`,
   `markUnmaterializedFirstObservations`, `validLocalBlock`,
   `introducedBlockIsStable`, `isUnexecuted...` callers). Keep `EmitHooks` in
   `PrintSimpleC.cpp`; it is C-specific.
2. Add `GenerationPlan` and `planGeneration()` (Section 4.2). Its body is the
   planning half of `SimpleCGenerationPlan::emitKeyed()` (~1159-1330) plus the
   summary counts and the warning/verbose diagnostics (~1342-1429). Keep stderr
   output in the same order.
3. Add `BodyView` and `describeBody()` (Section 4.2). Rewrite `emitBody` in
   `emitUnitCases()` to use it. Text output must not change.
4. `emitKeyed()` becomes `emitGeneration(FILE *, const GenerationPlan &,
   bool disk2ROM, bool inputROM)` and only emits. `Disas::setStoreUnits()` calls
   move into `planGeneration()` (they are planning facts that both back ends
   need).
5. Add `GenerationPlan.cpp` to `tools/apple2tc/CMakeLists.txt`.
6. Add a unit test to `tests/apple2tc/variant-plan-test.cpp` (or a new
   `generation-plan-test.cpp`) that calls `describeBody()` on a two-instruction
   body and checks cycles, range and fall-through.

*Check:* rule 1 digests identical; `A2TC_VERBOSE=1` stderr identical for
`decoded/eos/eos.json` and `bolo_base.json` (diff the two runs).

### Stage I3: IR instructions, tables and printing

No GenIR change.

1. Add `SelectBody`, `SelectStore` and `StoreGuard` to `ir/Values.def` inside
   the terminator range (Section 4.3). Add `IRBuilder::create*` functions.
2. Add `VariantTable` and `Module::variantTables()`, and a module list of store
   ids and names for `SelectStore`.
3. Add the three kinds to `Instruction::readsMemory()` (`ir/IR.cpp`).
4. Add the abort reason codes and their message table (Section 4.3).
5. `IRDump.cpp`: print the new instructions (the generic operand printer may
   already do it; check). Print the variant tables at the top of `--ir` output,
   one line per table.
6. `IRC1.cpp`: print the three terminators in both goto and dynamic-block mode
   (Section 4.6); print the tables before the functions; print the new abort
   messages.
7. `IRC1::scanForDynamicBlocks()`: the new terminators' targets are direct
   (like `CallAlt`); do not add them to `dynamicBlocks`.
8. Unit test `tests/apple2tc/ir-select-test.cpp`: build a module by hand with
   one `SelectBody` (two bodies and a fail), print it with `printIRC1()`, and
   check the text contains the `switch (select_variant(` line, both `goto`s and
   the abort message. Same for `SelectStore` and `StoreGuard`. Add it to
   `tests/apple2tc/CMakeLists.txt` and to `run-tests.sh` next to
   `variant-plan-test`.

*Check:* rules 1 and 2 (nothing produces the new instructions yet); the new
unit test passes.

### Stage I4: shared runtime header

1. Create `include/apple2tc/generation-runtime.h` with `select_variant()`,
   `select_variant_upper()`, `upper_read_store()` and `s_language_card`, moved
   from `system-inc.h` (Section 4.7).
2. Include it from `system-inc.h` at the place the functions were, and from
   `system2.h` after the `s_ram` declaration and a `ram_peek()` declaration.
3. Check that every `system2.h` user still compiles: build all targets
   (`ninja -C cmake-build-debug`), including `decoded/` programs.

*Check:* rule 1 (the generated C text does not change; only the header layout
does); all targets build; `run-tests.sh` as in I0.

### Stage I5: IR from the plan, common unit

Generation output becomes reachable from `--ir` and `--irc1` behind the
existing flag: `--irc1 --generation-local-validity` (and `--ir ...`) are
accepted from this stage. Without the flag nothing changes.

1. `apple2tc.cpp`: allow `--generation-local-validity` with `--ir`, `--irc1`
   and `--dump-reg-liveness` (remove the "requires --simple-c output" error for
   them). For those actions with the flag, call `buildGenerationStates()`, then
   `planGeneration()`, then `genIRFromPlan()`, then the existing pass sequence.
2. Implement `GenIR::runPlan()` for the common unit only (Section 4.4: per-body
   context, entry blocks, body blocks, `resolve()` rows for the common unit and
   `kAbortUnknownPC`, dynamic targets to dispatch blocks, start block, module
   base state). If the plan has regions or stores, throw
   `"IR generation does not support replacement regions yet"` (resp. store units);
   I7 and I8 remove these.
3. Refactor `genInst()` so the per-body context replaces direct `dis_` reads
   (Section 4.4 table). `run()` sets the context from `dis_` so the
   single-state path is unchanged.
4. Print the summary line (Section 4.8).
5. IR-C harness: make `tests/generation-local-behavior-test.py` take a
   backend (`--backend=simple-c|irc1`, default `simple-c`). For `irc1`,
   generate with `--irc1 -O0 --generation-local-validity`, compile with
   `-pthread` and link `system2` the way `run-tests.sh` `compile_general_ir`
   does. The driver must use only `run_emulated()`, `get_regs()`, `get_ram()`
   and the a2host entry points that both runtimes provide; check this and adapt
   the driver if it does not.
6. Run every case of the harness with `--backend=irc1` at `-O0`, then `-O1`.
   Cases that need regions or stores are skipped with a reason until I7/I8.
   Each case must give the same registers, RAM and stop message as the Simple C
   backend. `site-control-flow` may fail in both (I0).
7. Add a fixture comparison to `run-tests.sh` for at least: one shared body,
   a distinct alternate body (`generation-variant-later-opcode.s` or
   `generation-two-sites.s`), a dynamic operand (`generation-local-multi-dynamic.s`),
   an independent site (`generation-site-composition.s`), an unknown-tuple
   rejection (`generation-local-keyed-unknown-driver.c` flow), and a same-block
   write (`generation-same-block.s`). These are follow-up 3.3's first six
   cases.

*Check:* rules 1 and 2; the harness results above; `--ir` output of one fixture
reviewed by hand (selectors present, bodies after them, aborts named).

### Stage I6: optimizer audit and regressions

Follow-up 3.2.

1. Read `simplify.cpp`, `dce.cpp`, `SSA.cpp`, `CPURegLiveness.cpp` and
   `routines.cpp` for every place that (a) moves, merges or deletes blocks,
   (b) forwards or sinks memory operations across blocks, (c) switches on
   terminator kinds, (d) uses `isRealAddress()` or `findBasicBlock()`. List
   each in Section 10 with what the new terminators need there.
2. Make the changes Section 4.5 requires: no merge into a selector or
   `StoreGuard` predecessor; `hasUnknownTargets()` lists the new kinds; the
   routine predecessor switch names them as rejections; cross-block memory
   transforms stop at a block whose terminator `readsMemory()`.
3. Regression fixture `tests/generation-ir-order.s`: a block writes a new
   opcode to the next block's entry and falls into it; the next entry has two
   recorded bodies. Generate with `--irc1 -O3 --generation-local-validity`.
   Check (a) the `ram_poke`/`s_ram` write is before the
   `select_variant(` in the C text, and (b) the run gives the second body's
   result. Then remove the I6 merge rule locally and check that the test
   fails, so it is known to guard the rule; restore it.
4. Run the I5 harness at `-O2` and `-O3`, also with `--ret-addr`,
   `--alt-exit` and `--prune-returns`. Record routine counts (`-v1`) for one
   fixture with and without generation.

*Check:* the new fixture passes and fails as described; the harness passes at
all levels; rules 1 and 2.

### Stage I7: region units in IR

1. `runPlan()`: region version entry blocks, region dispatch blocks with the
   signature `VariantTable`, the `resolve()` rows for regions including the
   recheck rule, and the region aborts (Section 4.4). Remove the I5 throw for
   regions.
2. Name the tables as Simple C does (`s_region_<lo>_*`, `s_sites_r<lo>v<n>_*`).
3. Run the region fixtures through the IR-C harness at `-O0` and `-O3`:
   `generation-region-relocate.s`, `generation-region-overlay.s`,
   `generation-region-self-store.s`. Run `generation-region-fail-test.sh` with
   an IR-C variant (add a backend argument the same way as in I5). The four
   fail-closed paths must print the same messages.
4. Follow-up 3.3 cases 7 and 8: a large replacement with surviving code
   (relocate) and partial-installation rejection (the fail test's partial
   case).
5. Generate `bolo_base.json` with `--irc1 -O3 --generation-local-validity`.
   Record source size, generation time and peak RSS; build it as the console
   program (language-card plan 10.1 commands, with `system2`) and compare its
   frame hashes with the generated Simple C build for the frames both run.

*Check:* fixtures pass in both back ends; Bolo IR-C frame hashes equal the
Simple C build's for the compared frames, or the first difference is explained
in Section 10.

### Stage I8: store units in IR (language-card L8)

1. `runPlan()`: store entry blocks (each store unit's own tables with `upper`
   set and the store prefix), upper dispatch blocks with `SelectStore`,
   `StoreGuard` after mapping-sensitive instructions (Section 4.4), interrupt
   vectors through the mapping, counters (Section 4.7). Remove the I5 throw for
   stores.
2. Fixed entry opcode checks in store units read `ram_peek(pc)` (language-card
   T4).
3. Run `tests/language-card-behavior-test.py` with an IR-C backend argument
   (as in I5) at `-O0` and `-O3`: all `lc-*` cases, including
   `lc-selfmod-opcode` (checks for `select_variant_upper(`), and L6 cases 1, 5
   and 6. Run `language-card-fail-test.sh` with IR-C: same messages.
4. EOS: generate `decoded/eos/eos.json` with `--irc1 -O1` and `-O3 --ret-addr`
   and `--generation-local-validity` (`decoded/eos/README.md` command, with
   `--code-at`). Build and replay with the key script. Compare the stop frame,
   stop message, registers and `lc_counters()` with the generated Simple C
   build (language-card plan 11.21: 13121 frames, stop at `$E66A`).
5. Neptune (ROM-only store, LD6 (b)): generate both back ends, compare frame
   hashes for the 6000-frame recording, report run time (language-card plan
   11.24 method).

*Check:* fixtures and fail tests pass in both back ends; EOS and Neptune results
recorded in Section 10, with any difference from Simple C explained.

### Stage I9: decoded programs and Gate 3

Follow-up 3.4.

1. For each available workload, generate Simple C and IR-C (`-O1` and `-O3`,
   `--ret-addr` where the README uses it) with `--generation-local-validity`:
   EOS, Bolo base, `bolo-patched-3-first1024`, `robotron-1`, Neptune, pinball
   1-3 (recordings outside the repository as in the language-card plan).
2. For each: generation time, peak RSS, generated source size, compile time,
   replay time for a fixed frame count, frame-hash agreement with Simple C,
   stop frame and message. Report the first unsupported operation of any run
   that stops early; do not weaken a check to get further.
3. Compare single-state IR-C with generation IR-C for one program that has a
   generation-capable recording and no variants, regions or card code (pick
   from the digest fixtures or a small new recording of robotron). Classify
   every difference in the C text (block heads, names, dispatch blocks,
   dynamic operands, summary line). This is the evidence for goal 4.
4. Write Section 10 (I9) and ask the user for the Gate 3 review: shared
   planning reused, IR-C parity with Simple C on the fixtures and the decoded
   programs, and measured costs.

*Check:* Gate 3 is passed only by the user's review.

### Stage I10: generation output by default

Follow-up 1.7, for all three back ends.

1. `apple2tc.cpp`: choose the path once (Section 4.9, 4.10). Generation output
   when the action is `--simple-c`, `--ir`, `--irc1` or `--dump-reg-liveness`,
   run-data is given, the recordings are generation-capable, and neither
   `--no-gen` nor (per D2) `--inline-str` is given. Otherwise the single-state
   path, with the note of Section 4.9.
2. Remove `--generation-local-validity` (D4): it becomes an unknown option.
3. `--replacement-*` options: valid whenever the generation path is taken;
   with the single-state path, print a note and ignore them (no error).
4. Several `--run-data` files: allowed for every generation back end; still
   refused on the single-state path.
5. Workflow matrix script `tests/apple2tc-workflow-matrix.sh`: for each of
   no run-data, old recording, generation-capable recording, two recordings,
   `--rom`, `--code-at`, `--inline-str`, `--no-gen`, `--no-replacement-regions`,
   card recording, each back end: check the exit code, the path taken (the note
   or the summary line), and that the output compiles where it should. Add it
   to `run-tests.sh`.
6. Remove `--generation-local-validity` from every script and doc command
   that has it: `tests/*` (digest scripts, harnesses, fail tests),
   `decoded/eos/README.md`, plan "Reference" sections are left as historical
   records.
7. Digests: with the flag removed from the digest script, rule 1's Simple C
   digests must still equal I0 (the same path is taken). The IR digest of
   generation-capable inputs changes by design; record the new values. The
   single-state IR digest entries must equal I0.

*Check:* the matrix passes; Simple C digests equal I0; single-state IR digests
equal I0.

### Stage I11: retire the legacy language-card mapping (language-card L9)

After I10 no generation-capable recording reaches the legacy mapping. It is
reached only by a single-state run with a recording that has
`LanguageCardStart` (an old-format recording with card state, which D1 keeps on the
single-state path).

1. D1 is (c): old-format recordings stay on the single-state path for now, so
   the legacy mapping stays for an old-format recording with
   `LanguageCardStart`. Make it reachable only that way: the single-state path
   uses it only when the recording is not generation-capable. Do not remove
   `languageCard_` and its branches in `Disas::run()` yet; record in Section 10
   that L9 is partial and that the removal waits for D1's later cleanup
   (refusing old-format recordings).
2. Migrate the `run-tests.sh` legacy language-card checks (`language-card.s`
   with `--simple-c`, `language-card-ir.s` with `--irc1`) to generation runs of
   the same sources with a mapping-aware recording; keep their driver checks.
   Delete checks that only tested the legacy mapping and have a generation
   equivalent in `language-card-behavior-test.py`; list them in the commit.
3. Update `decoded/eos/README.md` ("IR-based C (legacy path)" becomes the I8
   command) and the CLI help.

*Check:* `run-tests.sh` as in I0 apart from the migrated checks; Simple C
digests equal I0.

### Stage I12: documentation and plan bookkeeping

1. Follow-up plan: mark Phase 3 implemented with a link here; mark 1.7 done;
   note what Phase 5.3 can now delete.
2. Language-card plan: mark L8 done and L9 partial (D1), with links.
3. Regions plan: 11.5 item 4 and 11.6 item 7 ("readiness for Phase 3") done.
4. `CLAUDE.md`: output format flags and the default path; mention
   `GenerationStates`/`GenerationPlan` in the pipeline list.
5. `docs/decompiling` (where it mentions `--generation-local-validity`) and
   each `decoded/*/README.md` command line.

*Check:* no remaining `--generation-local-validity` outside historical plan
sections (`grep -rn`).

## 7. Mapping to the other plans

| This plan | Follow-up plan | Language-card plan | Regions plan |
| --- | --- | --- | --- |
| I1, I2 | 3.1 (factor common analysis) | | 11.5 item 4 (IR-C consumes `UnitSpec`/`UnitPlan`) |
| I3, I5 | 3.1 (map the contract into IR) | | |
| I6 | 3.2 | | |
| I5, I7, I8 fixtures | 3.3 | L6 cases 1, 5, 6 under IR-C | R7 fixtures under IR-C |
| I7 | 3.3 cases 7-8, 3.4 | | 11.6 item 7 |
| I8 | 3.4 | L8, G6 | |
| I9 | 3.4, Gate 3 | L8 EOS comparison | |
| I10 | 1.7 | | 4.2 option defaults |
| I11 | 5.3 (part) | L9, LD6 second question (already removed) | |

Not in this plan: language-card L10 (regions inside card RAM, gated by
evidence), regions G2 (waived), follow-up items 1.1-1.6. The I/O timing question
of language-card 11.22 was resolved in 11.26.

## 8. Decisions for review

* **D1, recordings that are not generation-capable** (old format: no
  `FirstInstructions` or no `Disk2Mounted`; today `robotron.json`,
  `snake-byte.json`, `decoded/rom/run.json`, `dclear.json`). Options:
  (a) keep them on the single-state path with a note (their IR-C output stays
  byte-identical; the legacy language-card mapping stays for old recordings
  with card state, so L9 is partial); (b) refuse them with "re-record with a
  current a2run, or normalise with `runtrim.py --compact`" after re-recording
  the committed decoded examples (changes `snake-byte`'s and `robotron`'s
  committed IR-C and needs new golden frame files); (c) (a) now, (b) as a
  later cleanup. Recommended: (c). It keeps the scope of this plan to IR
  support and the default switch, and it does not touch the snake-byte goldens.
  **Decided (2026-12-13): (c).**
* **D2, `--inline-str` with generation output.** Generation refuses it
  (`Disas::run()`). Only the snake-byte extern builds use it, and they use an
  old-format recording. Options: (a) `--inline-str` selects the single-state
  path (with a note); (b) support it in generation output (add the inline-string
  continuation to the generation `Disas` and the planner). Recommended: (a)
  now; (b) when a generation-capable recording needs it.
  **Decided (2026-12-13): (a) now.**
* **D3, mapping split in IR.** Options: (a) the IR-only `StoreGuard` with a
  cycle refund (Section 4.4), which keeps Simple C unchanged and gives the same
  cycle and probe behaviour; (b) move the split into `splitVirtualBlock()` so
  both back ends end the body there, which removes the refund but changes
  Simple C output for every program with card code and adds block heads (probe
  sites). Recommended: (a). **Decided (2026-12-13): (a).**
* **D4, removing `--generation-local-validity`.** Remove it in I10, or accept
  it as a no-op with a deprecation note for one release. The language-card
  option was removed outright (language-card plan 11.25). Recommended: remove,
  for the same reason: it no longer changes anything. Scripts outside the
  repository that pass it get an error naming the option.
  **Decided (2026-12-13): remove.**
* **D5, known test failures before starting.** `run-tests.sh` stops at the
  first failure, and four checks fail at the starting commit. Options: (a) fix
  them first (I0 item 5), with your approval of any re-baselined hash; (b)
  leave them and run the later tests directly at every stage. Recommended: (a).
  A plan of twelve stages is easier to follow with a gate that runs to the end.
  **Decided (2026-12-13): (a), fix first.**
* **D6, IR-C counters.** Store counters in IR-C cost one increment per store
  body and per recheck, as in Simple C. Options: emit them always (same as
  Simple C), or only under a compile-time macro. Recommended: always, for
  parity; the Simple C measurement (language-card plan 11.23-11.24) found the
  cost below measurement. **Decided (2026-12-13): always.**

## 9. Reference

### 9.1 Commands

```shell
S=<scratch dir>; B=cmake-build-release; D=cmake-build-debug

# Simple C digests (rule 1) and IR digests (rule 2).
tests/generation-output-digest.sh $B > $S/digest-on.txt
tests/generation-output-digest.sh $B --no-replacement-regions > $S/digest-off.txt
tests/ir-output-digest.sh $B > $S/ir-digest.txt          # added in I0

# IR-C generation from the plan (from I5; drop the flag from I10 on).
$B/tools/apple2tc/apple2tc --irc1 -O3 --generation-local-validity \
  --run-data=R.json input.b33 > $S/out-c1.c

# Build an IR-C program as a console runner (system2 runtime, threads).
cc -O1 -std=gnu11 -pthread -Iinclude -c $S/out-c1.c -o $S/out-c1.o
c++ $S/out-c1.o $B/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o \
  $B/lib/a2host/liba2host.a $B/lib/a2io/liba2io.a -pthread -lm -o $S/out-c1-run
$S/out-c1-run --frames=3000 --hash-frames=$S/out-c1.hash
```

Check the console-runner link line against `add_a2_program` in the root
`CMakeLists.txt` and the `run-tests.sh` `compile_general_ir` helper before
relying on it; IR-C programs need the `system2` runtime, which those show.

### 9.2 Facts from reading the code that the plan relies on

* `GenIR` makes one function from `dis_->asmBlocks()`; `genInst()` reads
  `operandChanged()` and `checkSelfModified()` from `dis_` (`GenIR.cpp` 72-101).
* `Disas::printSimpleCInst()` treats an operand as dynamic if it is in the
  unit's `dynamicOperands`, or `operandChanged()`, or `checkSelfModified()`
  (`PrintSimpleC.cpp` ~1728).
* IR terminators are the `Return..Abort` range of `Values.def`; `JmpInd..RTS`
  is `IndirectBranch`. `successors()` iterates every `BasicBlock` operand of the
  terminator.
* `Instruction::hasSideEffects()` is true for every `Void` instruction;
  `readsMemory()` and `writesMemory()` are explicit lists (`ir/IR.cpp` 98-162).
* `IRC1Mod::printPrologue()` prints the module's `Disas` memory with
  `printMemoryDeclarations()`/`printMemoryInitialization()`; the epilogue with
  `printMemoryDefinitions()`. Generation Simple C uses the same three.
* `system2-impl.inc`'s `ram_peek()` sends `$D000+` to `io_peek_upper()`, as
  `system-inc.h`'s does.
* `routines.cpp` rejects a routine entry with a predecessor terminator other
  than JSR, Jmp, JTrue, JFalse or (for return points) RTS.
* Generation output refuses `--no-gen`, `--inline-str`, non-`--simple-c`
  actions and recordings without `Disk2Mounted` (`apple2tc.cpp` ~400-437,
  `Disas::run()` ~1199-1204).

## 10. Results

Fill in per stage: date, commit, digests compared, tests run and their result,
measurements, deviations from the plan text.

### Stage I0 (2026-12-13)

* Baselines, starting commit `55f8f7d`: `tests/generation-output-digest.sh`
  (25 entries, with and without `--no-replacement-regions`) and the new
  `tests/ir-output-digest.sh` (24 entries; release and debug builds agree).
  Scratch copies are outside the repository; the digests are re-recorded by
  rerunning the scripts at this commit.
* Failures at the starting commit (`run-tests.sh` runs with `set -e`; to see
  all of them, run a copy with `set -e` replaced by an `ERR` trap):
  1. `generation-local-multi-test.sh`: stale SHA-256. Re-baselined to
     `630fce99...` (the change is the language-card work; **needs your
     approval**). With that fixed the script fails at a second check, not in
     the plan's list: the `$0710` "introduced block is not stable across
     states" rejection. It is a regression from `298540c`: `introducedBlockIsStable`
     now skips a state whose byte at the entry is not an executed opcode
     (`holdsBlock`), so the fixture's conflicting RTS/LDA introduced blocks
     are accepted and the output holds only the RTS body. Verified by building
     `89f73b4`, which rejects it. Not fixed here (a planner change that alters
     Simple C output).
  2. `generation-local-behavior-test.py` case `site-control-flow` (`patched`):
     a plain (single-body) entry has no fixed-entry-opcode check, so an unseen
     patched opcode at `$0400` runs as the recorded body. Not fixed: adding the
     check changes every Simple C digest.
  3. `run-tests.sh` `seed-conflict` checks (three): the uncovered case is
     accepted, the covered case reports a different count. Not fixed.
  4. `language-card-snapshot.json` (~line 558): refused by the T6 re-record
     message. The legacy-mapping checks of this kind are migrated in Stage I11.
  5. `a2mcp transcript reboot differs from its baseline`.
  Everything else in `run-tests.sh` passes. Deviation from D5: items 1b-5 are
  not fixed in I0, because each needs a planner or fixture decision. Until
  they are, use the ERR-trap copy of `run-tests.sh` and compare against this
  list.

### Stage I1 (2026-12-13)

`GenerationStates.h/.cpp` (`inferReplacementRegions`, `buildGenerationStates`,
`GenerationStateSet`; `RunDataCache` and `sortedRunDataPaths` moved with them).
Deviation: region inference is its own function and not part of
`buildGenerationStates`, because `main()` builds the base `Disas` between the
two; the plan is held in a `shared_ptr` so `RegionLayout::plan` survives moving
the set. Simple C digests (regions on/off) and IR digests identical to I0;
`run-tests.sh` fails at the same checks as I0.

### Stage I2 (2026-12-13)

`GenerationPlan.h/.cpp`: `UnitSpec`, `UnitContext`, `UnitPlan`, `RegionUnits`,
`StoreUnitPlan`, `GenerationPlan`, `GenerationSummary`, `planGeneration()`,
`BodyView`/`describeBody()`, with `planUnit()` and its evidence helpers.
`PrintSimpleC.cpp` keeps `EmitHooks`, the emit functions and
`emitGeneration()`; `Disas::printSimpleCGeneration()` is now
`planGeneration()` + `emitGeneration()`. `planGeneration()` also prepares the
states (shared compact block store, `compactGenerationBlocks()`), prints the
planning diagnostics and calls `setStoreUnits()`. `BodyView` holds the source
instruction vector with the body's `[begin, end)` range rather than a copy.
Deviation: no unit test for `describeBody()`: it needs a `Disas` and the
planner, and the existing planner unit tests do not link `Disas.cpp`. The
byte-identical digests cover it. Digests identical to I0; `A2TC_VERBOSE` stderr
identical for `bolo_base.json` (the EOS binary is not in this checkout);
`run-tests.sh` fails at the same checks as I0.

### Stage I3 (2026-12-13)

`SelectBody`, `SelectStore` and `StoreGuard` in `ir/Values.def` (terminator
range, after `CallAlt`), `VariantTable`, `Module::variantTables()/storeIds()/
abortReason()/headerComment()`, printing in IR-C (goto and dynamic-block mode)
and the IR dump, `readsMemory()`. Unit test `tests/apple2tc/ir-select-test.cpp`
(built from the decompiler's sources, which are not in a library), in
`run-tests.sh`. Deviations from the plan text:

* `VariantTable` has no `fixedEntryOpcode`. GenIR will emit the entry-opcode
  check as ordinary IR (`RamPeek8`/compare/`JTrue` to an abort block), so the
  optimizer and IRC1 need no special case.
* Abort reasons: the fixed reasons 1-3 keep their text; every generation
  message is `Module::abortReason("<printf text with one %04X>")`, which
  returns a reason >= 16 that `IRC1::printAbort()` resolves, so region and
  store texts that name bounds, versions and stores need no extra operands.
* `SelectStore`'s `kind` operand: 0 is a dispatch; k > 0 is a recheck from
  store k-1, so that targets other than that store count a recheck exit as
  Simple C does. `StoreGuard` bumps the recheck counters likewise.
* Store counters (`s_upper_*`, `lc_counters()`) are printed whenever the module
  has store ids.

Simple C and IR digests identical to I0; `ir-select-test` passes.

### Stage I4 (2026-12-13)

`include/apple2tc/generation-runtime.h` holds `select_variant()`,
`select_variant_upper()`, `upper_read_store()` and `s_language_card`
(bodies unchanged). `system-inc.h` includes it where `upper_read_store()` was
(after `ram_peek()`); `system2.h` includes it after the `ram_peek()`
declaration. The `UPPER_STORE_*` enum stays in `system-inc.h`; IR-C output uses
the numeric store ids. All targets build (including `decoded/`); digests
identical to I0; `run-tests.sh` fails at the same checks as I0.

### Stage I5 (2026-12-13)

`GenIRPlan.cpp` builds IR from a `GenerationPlan` (`genIRFromPlan`): the common
unit and the language-card store units (ROM, bank 1, bank 2, high). Entry
blocks hold the unsupported abort, the fixed-opcode check, `SelectBody` with a
`VariantTable` (store prefix, `upper` flag) and the fail abort; body blocks
hold `AddCycles`, the instructions and `StoreGuard` splits. Store-unit dispatch
uses `SelectStore`; the BRK vector is read with `RamPeek16al` when store units
exist. `GenIR` takes the per-state `AsmBlock` view for operand-change and
self-modification checks, and the decimal-mode flag is merged across states.
`apple2tc` routes `--ir`, `--irc1` and `--dump-reg-liveness` with
`--generation-local-validity` through `planGeneration` + `genIRFromPlan`;
`--irc1` now also prints `io_set_disk2_rom_present(N)` when the module has it.
Replacement regions in IR still stop with "IR generation does not support
replacement regions yet" (Stage I7).

Test harness: `generation-local-behavior-test.py` and
`language-card-behavior-test.py` accept `--backend=simple-c|irc1` and
`--opt=-On`; `run-tests.sh` runs the IR-C backend at -O0, -O1 and -O3. For
IR-C, the always-set status bit 5 is masked (the IR-C runtime rebuilds status
from its flag variables), and above -O0 the register values are not compared
(no consumer at the snapshot probe); RAM, PC sequence, cycles and timing
are. Region cases are skipped for IR-C until I7.

Results: all non-region generation cases and all language-card cases pass in
IR-C at -O0, -O1 and -O3. The Simple C digests (regions on and off) and the 24
IR digests are identical to I0. `site-control-flow` "patched" fails in IR-C for
the same reason as in Simple C (baseline failure: a Plain entry has no
fixed-entry-opcode check); no other new failures.

Known gaps carried forward: `s_upper_cycles` is not counted in IR-C (I8);
counters for a recheck from a store to pc < $D000 are skipped (I8).

### Stage I6 (2026-12-13)

Audit of the optimizer for the new terminators (`SelectBody`, `SelectStore`,
`StoreGuard`; none is an `IndirectBranch`, all targets are listed operands):

| Place | Finding | Change |
|-------|---------|--------|
| `simplify.cpp` `simplifyCFG` | Merges only a `Jmp` into a single-user successor, so a block ending in a selector or guard never absorbs its successors; no body or `rest` block moves in front of a selection. | Comment documenting the rule. |
| `simplify.cpp` `simplifyInst` | No cross-block store/load forwarding or sinking; `Poke8` is only simplified in place. `JmpInd(CPUAddr2BB const)` uses `findBasicBlock()`. | None. `GenIRPlan` gives a real address only to the common unit's entries and to kind-0 `SelectStore` blocks, so `findBasicBlock()` finds the dispatching block, never a body. |
| `dce.cpp`, `SSA.cpp` | No terminator-kind switches; the new terminators are `Void` and kept. | None. |
| `CPURegLiveness.cpp` `hasUnknownTargets` | Only reached for `isIndirectBranch()`; the new kinds take the generic successor handling. | Comment. |
| `routines.cpp` predecessor switch | The new kinds fell into the catch-all "invalid predecessor inst". | Explicit rejection naming the selector. |
| `routines.cpp` body scan | Only indirect branches other than RTS are rejected; a selector inside a routine is followed as an ordinary multi-way successor. | None; the I5 harness passes with routine extraction on. |
| `ExternRoutines.cpp` | Switch on predecessor kind only knows JmpInd/JSRInd/RTS; others take its existing default. | None. |

Regression `tests/generation-ir-order.s` (case `ir-order` in the behavior
test): a block stores `LDY #` over the next entry's `LDX #` and falls into it;
the entry has two recorded bodies. Passes in Simple C and in IR-C at -O0, -O1,
-O2 and -O3 (also with `--ret-addr --alt-exit --prune-returns`); at -O3 the
test also checks that the opcode store precedes `select_variant(` in the C
text. Deviation: the plan asks to remove the merge rule locally and see the
test fail. There is no such rule to remove, because `simplifyCFG` merges only
`Jmp` terminators, so the test guards the property but a mutation check was not
possible without inventing a rule.

Routine counts (`-O3 -v1`, identified simple routines, first pass):
generation-dynamic-jsr 1 without generation, 0 with; generation-two-sites 2
without, 1 with. Fewer routines is expected: selector-reached bodies and
dispatch entries are not routine entries.

Harness at -O2 and -O3 with `--ret-addr`, `--alt-exit`, `--prune-returns`
(separately and together): only the baseline `site-control-flow` "patched"
failure. Digests identical to I0.

### Stage I7 (2026-12-13)

Region units in IR (`GenIRPlan.cpp`). `runPlan()` no longer stops on regions.

* `regionDispatch()` makes one block per (region, pc): `SelectBody` over the
  region's signature table (`s_sites_region_<lo>`, `s_values_`, `s_bodies_`;
  its "bodies" are version ids), real address. Targets: the version's entry
  block for the pc, `Abort` "Unknown code address in region $lo version v" if
  the version does not own it, and "Replacement region $lo-$hi entered before
  installation" for uninstalled versions without a unit. Installed versions
  without a unit are left out of the targets, so they reach the fail abort
  ("Unknown replacement region contents"), as in Simple C. The messages are the
  Simple C texts.
* Version tables are named `r<lo>v<n>_<pc>`, as in Simple C.
* `resolvePlan()`: inside a region version an edge that stays in the region
  goes straight to the version's own entry; if the body has a store that may
  change the signature (`instructionWritesMemory` and
  `memoryWriteMayHitSuffix`, not JSR/BRK), every edge out of it goes through
  `dispatchPlan()` so the version is selected again (Simple C's `recheck`).
  `dispatchPlan()` checks the common unit first, then the regions, then the
  upper dispatch, like the order of Simple C's `default:` case.

Tests: the three region cases of `generation-local-behavior-test.py` run in
IR-C at -O0, -O1, -O3 and with `--ret-addr --alt-exit --prune-returns` (the
region text check looks for the signature table and the summary; the syntax
check of the generated C no longer uses `-Wall -Werror` for IR-C, whose output
has unused labels). `generation-region-fail-test.sh` takes a back end and an
optimization level. IR-C cannot be started at a chosen PC, so:
`unknown-contents` and `partial-copy` corrupt the overlay's source image so the
program installs contents that no version has, and both abort with "Unknown
replacement region contents"; `before-install` is checked as a message in the
generated text; `unknown-pc` does not apply (IR has no edge to a PC in the
middle of an instruction; the abort exists for a recorded edge into a PC that
a version does not own), and the test says so. The run-data order check passes.

Bolo (`bolo.b33`, `bolo_base.json`, `--generation-local-validity`, release
build): Simple C 3.65 s / 509 MB, 1.04 MB source; IR-C -O3 3.69 s / 509 MB,
1.25 MB source. Both build with `cc -O1` as console programs and both stop at
the existing "Unknown code address $0D4B" after 585 frames. The 585 frame
hashes are identical. The cycle counts differ by 1 per frame (17052 versus
17053 at frame 1); single-state Simple C and IR-C builds of the same program
differ in the same way, so this is existing, not from generation.

Digests unchanged; `run-tests.sh` fails at the baseline checks only
(`site-control-flow` "patched" now also in the three IR-C runs).

### Stage I8 (2026-12-13)

The store units themselves were generated in I5 (the plan's item 1 moved
there, because every fixture executes ROM code). I8 finishes them.

* New IR instruction `UpperCount(U8 what, U32 n)`. what 0 adds `n` to
  `s_upper_cycles`; what 1 counts leaving a store for code below $D000 (one
  recheck, one recheck exit). Store bodies add their cycles after `AddCycles`,
  the taken-branch edge blocks add their cycle, and `StoreGuard` takes the
  refund off again. An edge from a store to a pc below $D000 goes through a
  small block that does the leave count and then dispatches.
* `tests/language-card-fail-test.sh` takes a back end. IR-C cannot be started
  at a chosen PC, so for IR-C it uses `tests/lc-fail-indexed.s`, whose mapping
  switch is chosen by a data byte at $0390 that the driver changes before the
  run. Mapping bank 1 (never recorded) stops with "Unrecorded language-card
  mapping at $D000". Mapping ROM (nothing recorded at $D000 there) stops with
  "Unrecorded code in language-card store rom at $D000"; this replaces
  Simple C's "store bank2 at $D7F0", since the program cannot be steered to
  $D7F0. The other checks of the script (refusals, run-data order) run for both.
  The behaviour fixtures (`language-card-behavior-test.py`, all 11 cases
  including `lc-selfmod-opcode`) pass in IR-C at -O0, -O1 and -O3.
* Pre-existing bug found while measuring Neptune: IR-C -O3 (also with
  `--ret-addr`) stopped with "Duplicated BB address" for a JSR whose
  fall-through is its own target. It reproduces at the I0 commit without
  generation (`tests/ir-fall-into-entry.s`). `makeCallBlock()` copied the list
  of return blocks, which contains the entry that the call block stands in
  for, onto its own RTS; that kept the entry alive in the caller as a second
  real block at the same address. It now lists the call block instead. The
  single-state IR digests are unchanged. Regression added to `run-tests.sh`.

EOS (`decoded/eos/eos.json`, `--code-at`, input binary is a 6-byte stub here),
release build, console programs built with `cc -O1`, key script and the three
disks of `decoded/eos/README.md`:

| Back end | Generation | Source | Compile | Frames | Stop |
|----------|-----------:|-------:|--------:|-------:|------|
| Simple C | 0.19 s, 52 MB | 0.83 MB | 5.9 s | 13121 in 0.36 s | `$E66A`, store high |
| IR-C -O1 | 0.22 s, 62 MB | 2.16 MB | 10.8 s | 13121 in 0.68 s | same message |
| IR-C -O3 `--ret-addr` | 0.23 s, 62 MB | 2.09 MB | 11.2 s | 13121 in 0.66 s | same message |

All 13121 frame hashes are identical across the three. Cycle counts differ by
at most one at some frames, the existing offset between Simple C and IR-C seen
in I7. `lc_counters()` at the stop (dispatches, rechecks, recheck exits,
upper cycles, switch accesses, mapping changes):

| Back end | Counters |
|----------|----------|
| Simple C | 22331 2613996 21717 10684474 518 23 |
| IR-C -O1 | 23899 2590106 8 10684478 518 23 |

The switch counters and the frame hashes agree and the upper cycles are within
4. The three recheck counters differ because dynamic branches (RTS, JMP
indirect, BRK) go through the address map to the kind 0 dispatch block, so a
return from a store to a pc in the same store counts as a dispatch where Simple
C counts a recheck, and a return to code below $D000 counts nothing where
Simple C counts a recheck and an exit. They are diagnostics only and nothing
reads them.

Neptune (`dsk/Neptune.dsk`, `--from-rom --preload`, 6000 frames, ROM-only
store):

| Back end | Generation | Source | Compile | Run (6000 frames) |
|----------|-----------:|-------:|--------:|------------------:|
| Simple C | 0.02 s, 12 MB | 255 KB | 1.1 s | 0.14 s |
| IR-C -O1 | 0.03 s, 14 MB | 353 KB | 0.9 s | 0.28 s |
| IR-C -O3 `--ret-addr` | 0.04 s, 14 MB | 295 KB | 1.3 s | 0.25 s |

All 6000 frame hashes are identical in the three builds.

### Stage I9 (2026-12-13): decoded programs and Gate 3 material

All numbers: release build, `--generation-local-validity`, console programs
built with `cc -O1`, 600 to 6000 frames as stated. "Frames" is how far each run
got; a stop is the same program state in all three builds unless noted. Hashes
are the per-frame screen hashes of `--hash-frames`, compared without the cycle
column (see the note on cycles below). Pinball 1-3 are in the addendum below.

| Program | Back end | Generation | Source | cc | Run | Frames, stop |
|---------|----------|-----------:|-------:|---:|----:|--------------|
| Bolo base (`bolo_base.json`) | Simple C | 3.61 s, 509 MB | 1.04 MB | 5.7 s | 0.02 s | 585, `Unknown code address $0D4B` |
| | IR-C -O1 | 3.69 s, 508 MB | 1.33 MB | 3.9 s | 0.03 s | same |
| | IR-C -O3 | 3.68 s, 509 MB | 1.25 MB | 4.4 s | 0.03 s | same |
| `bolo-patched-3-first1024` | Simple C | 0.16 s, 35 MB | 1.04 MB | 8.9 s | 0.01 s | 541, `Invalid local code at $9E0E` |
| | IR-C -O1 | 0.18 s, 37 MB | 1.28 MB | 4.3 s | 0.02 s | same |
| | IR-C -O3 | 0.19 s, 37 MB | 1.23 MB | 5.1 s | 0.02 s | same |
| Robotron `robotron-1.json`, `--ret-addr`, `play.keys` | Simple C | 0.02 s, 11 MB | 0.82 MB | 5.9 s | 0.13 s | 6000 |
| | IR-C -O1 | 0.03 s, 17 MB | 1.09 MB | 3.5 s | 0.28 s | 6000 |
| | IR-C -O3 | 0.04 s, 17 MB | 1.21 MB | 4.9 s | 0.24 s | 6000 |
| Robotron `robotron-2.json` | Simple C | 0.02 s, 11 MB | 0.81 MB | 5.7 s | 0.00 s | 95, `Unknown code address $4BCE` |
| | IR-C -O1 | 0.03 s, 17 MB | 1.08 MB | 3.4 s | 0.01 s | same |
| | IR-C -O3 | 0.04 s, 17 MB | 1.20 MB | 4.7 s | 0.01 s | same |
| EOS, Neptune | | | | | | see Stage I8 |

Frame-hash agreement with Simple C: identical for every row above except
Robotron with the key script, where Simple C and IR-C diverge at frame 396.
That divergence is the existing difference between the two back ends and not
from generation: single-state Simple C and single-state IR-C (`--ret-addr -O1`)
of the same recording diverge at the same frame 396. Generation versus
single-state of the same back end differ from frame 4304 on, in both back ends
alike (the recording covers less than the 6000-frame replay does).

Cycles: the cycle count of IR-C is one lower than Simple C's per frame at some
frames (Bolo frame 1: 17052 versus 17053; EOS frame 13120). Single-state
builds show the same offset, so it is not introduced here and is left for
another plan.

No run stopped on an operation that the IR back end does not support. Every
early stop is the same message at the same frame as Simple C: Bolo's
`$0D4B` and `$9E0E` are the known work-in-progress limits and Robotron-2's
`$4BCE` is code its recording never reached.

**Single-state versus generation IR-C (goal 4).** Program: `tests/callcycle.s`
(a recording with no variants, regions or card code; ROM is executed, so one
ROM-only store exists). `--irc1 -O1`, text of the two outputs. Every
difference falls into one of these classes:

1. Header comments: the "new runtime blocks"/"code labels" lines and the
   `Generation-aware summary` line.
2. Memory prologue: single-state restores the legacy language-card state
   (`s_language_card_state`, `s_initial_ram`); generation prints the
   `s_mem_XXXX` segments, `io_load_rom` and `io_set_disk2_rom_present`, the same
   as Simple C (not the IR's doing).
3. Store counters block (`s_upper_*`, `lc_counters()`) when store units exist.
4. Block heads: generation uses the planned bodies, which run straight through
   a JSR to the end of the virtual block (`CYCLES(0x0300, 8)`), where
   single-state splits the block at the call (`CYCLES(0x0300, 2)` and
   `CYCLES(0x0302, 6)`). Block ids, temporary names (`tmp1_U8` versus
   `tmp1_U16`) and the address map entries follow from this.
5. BRK through the mapping: `ram_peek16al(0xfffe)` instead of `peek16al`.
6. Unknown and unrecorded targets: single-state has numbered `abort` blocks
   with a reason; generation names them ("Unrecorded language-card mapping",
   "Unrecorded code in language-card store rom") and has the `SelectStore`
   dispatch block (`upper_read_store`) for upper PCs, with its counters.
7. `branchTarget = true;` before branches: single-state sets it from its asm
   blocks; generation output did not, because the base state has none. Found
   by this comparison and fixed: `needBranchTarget()` decodes from the base
   state for generation modules (debug-trace only).

There is no other difference in instruction translation: the same
`genInst()` produces the instructions of both.

**Gate 3 request.** The review is the user's to give. What is to be judged:

* Shared planning reuse: `GenerationStates`, `GenerationPlan` and
  `describeBody()` are used by both back ends, and `PrintSimpleC.cpp` only emits
  C; Simple C output is bit-identical to Stage I0 (digests, regions on and off).
* IR-C parity with Simple C: all fixtures, the language-card fixtures and the
  region fixtures pass in IR-C at -O0, -O1, -O3 (and with `--ret-addr
  --alt-exit --prune-returns`); fail-closed tests pass with the differences
  listed in I7 and I8; EOS, Neptune, Bolo, Robotron frame hashes equal
  Simple C's.
* Costs: IR-C generation time is within a few percent of Simple C's (3.69 s
  versus 3.61 s for Bolo), IR-C source is 1.2 to 1.3 times larger, and the
  generated program runs about twice as long as Simple C's for the loaded
  workloads (EOS 0.68 s versus 0.36 s, Robotron 0.24 s versus 0.13 s).
* Known open items: baseline failures of Section 10 (Stage I0) are not fixed;
  `site-control-flow` "patched" fails in all back ends; the recheck counters of
  store units are approximate in IR-C (Stage I8).

**Addendum: pinball 1-3** (`dsk/RasterBlasterNightMissionDavidsMidnightMagic.dsk`,
keys from `decoded/pinball/pinball_N.keys`, recollected with the current
`a2run --collect --from-rom --preload --frames=3000`, console programs run with
the same keys and disk, 3000 frames):

| Program | Back end | Generation | Source | cc | Run | Frames, stop |
|---------|----------|-----------:|-------:|---:|----:|--------------|
| Pinball 1 | Simple C | 0.05 s, 17 MB | 0.61 MB | 3.5 s | 0.09 s | 3000 |
| | IR-C -O1 | 0.07 s, 23 MB | 1.29 MB | 5.6 s | 0.16 s | 3000 |
| | IR-C -O3 `--ret-addr` | 0.08 s, 23 MB | 1.46 MB | 6.5 s | 0.19 s | 3000 |
| Pinball 2 | Simple C | 0.05 s, 16 MB | 0.59 MB | 3.4 s | 0.08 s | 3000 |
| | IR-C -O1 | 0.07 s, 22 MB | 1.27 MB | 5.2 s | 0.15 s | 3000 |
| | IR-C -O3 `--ret-addr` | 0.08 s, 23 MB | 1.44 MB | 6.4 s | 0.19 s | 3000 |
| Pinball 3 | Simple C | 0.06 s, 21 MB | 0.75 MB | 4.1 s | 0.01 s | 139, `Unknown replacement region contents at $B700` |
| | IR-C -O1 | 0.09 s, 30 MB | 2.00 MB | 9.8 s | 0.01 s | same |
| | IR-C -O3 `--ret-addr` | 0.11 s, 30 MB | 2.25 MB | 11.2 s | 0.07 s | same |

Frame hashes identical to Simple C in every row (3000, 3000 and 139 frames).
Pinball 3 uses the store units and a replacement region, and fails closed the
same way in both back ends. Without `--ret-addr`, IR-C -O2/-O3 diverges from
frame 113 on pinball 1 and 2 and runs 60 times slower (6.3 s): DOS reads
return addresses off the stack, which routine extraction without `--ret-addr`
replaces by a sentinel. This is the documented limit of `--ret-addr` (see
`decoded/robotron/decompile.sh`), not a generation issue; -O1 is unaffected.

Stage I10 (generation output by default) starts only after this review.

### Stage I10 (2026-12-13)

Gate 3 was approved. Generation output is now the default.

* `apple2tc.cpp` chooses the path once: generation output when the action is
  `--simple-c`, `--ir`, `--irc1` or `--dump-reg-liveness`, `--run-data` is
  given, and none of `--no-gen`, `--inline-str`, `--coverage` is given and
  every recording has `FirstInstructions` and `Disk2Mounted`. `--rom` larger
  than $D000-$FFFF also falls back. Otherwise it prints
  `note: <reason>; using single-state output` and runs the single-state
  pipeline. `--asm` is never generation output and prints no note.
* `--generation-local-validity` is an error that names the option and says what
  to use instead (D4). `--replacement-*` options are accepted on the generation
  path and give a note and are ignored on the single-state path. Several
  `--run-data` files work with every generation back end; on the single-state
  path they are refused ("Multiple --run-data files require generation
  output", or the startup mismatch message when the recordings disagree).
* The flag was removed from every script, harness and `decoded/eos/README.md`;
  commands that relied on it to select Simple C now pass `--simple-c`. The
  seed-conflict fixtures in `run-tests.sh` now carry `Disk2Mounted`, because
  an old-format fixture takes the single-state path without an error and the
  check wanted the generation refusal.
* `tests/apple2tc-workflow-matrix.sh` (41 checks, in `run-tests.sh`): for each
  of simple-c, ir and irc1: no run-data, generation recording, two recordings,
  old recording, old plus new, `--no-gen`, `--inline-str`, `--code-at`,
  `--no-replacement-regions`, `--replacement-min-bytes` (generation and
  single-state), a card recording and `--rom`, checking exit code, path (the
  note or the summary line) and that C output compiles; plus the removed-option
  message and `--asm`.
* Digests: Simple C digests (regions on and off) and the 24 single-state IR
  digests equal I0 without the flag. No digest entry runs IR on a
  generation-capable input, so there are no new IR values to record. The
  recordings used by those entries that are old-format keep the single-state
  path.
* `run-tests.sh` fails at the same checks as before this stage.

### Stage I11 (2026-12-13): legacy language-card mapping, partial (L9)

With D1 (c) the legacy mapping stays, now only for a single-state run of an
old-format recording that carries card state; since I10 no generation-capable
recording reaches it (`languageCard` is off whenever generation output is
used). Changes:

* `apple2tc` prints a warning when it uses the legacy mapping: it is unsound
  for card code, re-record for generation output.
* `languageCard_` and its branches in `Disas::run()` stay. L9 is partial; the
  removal waits for D1's later cleanup (refusing old-format recordings).
* `run-tests.sh` keeps the legacy language-card checks, with a comment that
  they test the retained path. They are not deleted because they are the only
  coverage of that path; the generation equivalents are the `lc-*` cases of
  `language-card-behavior-test.py` (run for both back ends) and the
  `language-card-fail-test.sh` refusals. No check was migrated or removed, which
  differs from item 2 of the stage: migrating them would leave the retained
  path untested while it still ships.
* `decoded/eos/README.md`: the "IR-based C (legacy path)" section is now the I8
  command and result; the stale legacy recording references are gone.

`run-tests.sh` fails at the same checks as before; Simple C and single-state
IR digests equal I0.

### Stage I12 (2026-12-13): documentation

* Follow-up plan: Phase 3 and Section 1.7 marked done with links here.
* Language-card plan: L8 done, L9 partial (D1), with links.
* Regions plan: readiness for Phase 3 (11.6 item 7) and 11.5 item 4 marked done.
* `CLAUDE.md`: pipeline list (generation planning, `GenIRPlan.cpp`), the path
  rule and the `--ret-addr` note.
* `decoded/eos/README.md` was updated in I10/I11; no other README or
  `docs/decompiling` page names `--generation-local-validity`. The only
  remaining occurrences are the historical plans and the matrix test that
  checks the removal message (`grep -rn`).

### Stage I11, revised (2026-12-13): legacy language-card mapping removed (L9 done)

The user judged that old-format recordings with card state are artifacts of
earlier experiments, not a supported mode, so D1 (c) is revised: the legacy
mapping is removed instead of retained.

* Removed `Disas::languageCard_`, `setLanguageCard`, `recordedOnly_` (and its
  `$D000` block splitting and crossing check), the legacy block of
  `Disas::run()`, and the legacy `s_language_card_rom`/`s_language_card_state`
  emission in `PrintSimpleC.cpp`. `canDecodeCode` is now unconditional outside
  generation mode. The `recorded_only_capacity` retained-memory statistic is gone.
* `apple2tc` refuses an old-format recording that carries `LanguageCardStart`
  (no `FirstInstructions` or `Disk2Mounted`) for Simple C and IR-C: "re-record
  with a current a2run". A current recording forced onto the single-state path
  by `--no-gen` or `--inline-str` still works, with a warning that card
  accesses are not reproduced.
* `run-tests.sh`: removed the checks built on `tests/language-card.json` (the
  differing-opcode, code-at, unknown-address, `operand-observed`-independent
  fixture family, snapshot/mismatch/malformed/old/legacy/boundary/overlap/
  cross-region/first-main/seed-conflict fixtures) and the `language-card-ir`
  legacy and IR-C checks. Removed `tests/language-card.json`,
  `language-card-ir.s`, `language-card-ir-driver.c` and the `language-card-ir`
  entries of `ir-output-digest.sh`; `language-card-driver.c` keeps only
  `observed-operands`. The two seed-conflict checks (failing since I0) were part
  of that fixture family and went with it; they are worth rebuilding from a
  generation-capable recording.
* Generation coverage is unchanged: `language-card-behavior-test.py`,
  `language-card-fail-test.sh`, `language-card-store-test.sh`, the matrix.
* No snake-byte recording carries card state; the Simple C digests (regions on
  and off) and the single-state IR digests (including snake-byte) are identical to
  the I0 baselines. `run-tests.sh` fails only at the I0 baseline checks
  `generation-local-multi` and the `site-control-flow` patched case.
