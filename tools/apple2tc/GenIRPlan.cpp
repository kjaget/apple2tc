/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// IR from the generation plan (docs/plans/2026-12-13-ir-generation-plan.md,
/// Section 4.4). The plan decides the units, bodies, site tables and ownership;
/// this file turns them into blocks and reuses GenIR::genInst() for the
/// instructions themselves.

#include "GenIR.h"

#include "GenerationPlan.h"
#include "Timing.h"

#include "apple2tc/support.h"

#include <algorithm>

namespace {
constexpr const char *kUnsupportedEntryText = "Unsupported local generation at $%04X";
constexpr const char *kNoRowText = "Invalid local code at $%04X";
constexpr const char *kUnknownPCText = "Unknown code address: $%04X";
} // namespace

BasicBlock *GenIR::planAbort(uint16_t pc, const char *text, uint16_t target) {
  const uint8_t reason = module_->abortReason(text);
  auto &slot = planAborts_[{target, reason}];
  if (slot)
    return slot;
  auto save = builder_.saveState();
  slot = createBB(target, false);
  builder_.setInsertionBlock(slot);
  builder_.setAddress(target);
  builder_.createAbort(
      builder_.getLiteralU16(pc), builder_.getLiteralU16(target), builder_.getLiteralU8(reason));
  return slot;
}

const RegionUnits *GenIR::regionOf(const UnitPlan &unit, uint32_t *version) const {
  for (const RegionUnits &region : plan_->regions)
    for (const auto &[v, regionUnit] : region.units)
      if (&regionUnit == &unit) {
        if (version)
          *version = v;
        return &region;
      }
  return nullptr;
}

const RegionUnits *GenIR::regionCovering(uint16_t pc) const {
  for (const RegionUnits &region : plan_->regions) {
    const auto &r = plan_->layout->plan->regions[region.regionIndex];
    if (pc >= r.lo && pc <= r.hi)
      return &region;
  }
  return nullptr;
}

const StoreUnitPlan *GenIR::storeOf(const UnitPlan &unit) const {
  for (const StoreUnitPlan &store : plan_->stores)
    if (&store.unit == &unit)
      return &store;
  return nullptr;
}

bool GenIR::inStoreUnit() const {
  return curUnit_ && storeOf(*curUnit_);
}

BasicBlock *GenIR::dispatchPlan(uint16_t pc) {
  const UnitPlan &unit = plan_->common;
  const auto &spec = plan_->commonSpec;
  if ((!spec.ownsEntry || spec.ownsEntry(pc)) && unit.siteTables.entries.count(pc))
    return planEntryBlock(unit, pc);
  if (const RegionUnits *region = regionCovering(pc))
    return regionDispatch(*region, pc);
  if (!plan_->stores.empty() && pc >= 0xD000)
    return upperDispatch(pc, 0);
  return planAbort(pc_, kUnknownPCText, pc);
}

BasicBlock *GenIR::resolvePlan(uint16_t pc) {
  // Inside a store, Simple C reads the mapping again at the end of every block.
  // An address below $D000 is never a store's: it needs no read.
  if (const StoreUnitPlan *store = curUnit_ ? storeOf(*curUnit_) : nullptr) {
    if (pc >= 0xD000)
      return upperDispatch(pc, static_cast<uint8_t>(1 + store->storeId));
    // Leaving the store for main RAM: Simple C counts the recheck and the exit.
    auto &slot = storeLeaves_[pc];
    if (!slot) {
      auto save = builder_.saveState();
      slot = createBB(pc, false);
      builder_.setInsertionBlock(slot);
      builder_.setAddress(pc);
      builder_.createUpperCount(builder_.getLiteralU8(1), builder_.getLiteralU32(0));
      builder_.createJmp(dispatchPlan(pc));
    }
    return slot;
  }
  // Inside a region version, an edge that stays in the region goes straight to
  // the version's own entry, unless the body has a store that may change the
  // region's signature: then it re-selects (Simple C's `recheck`).
  if (curRegion_ && !bodyRecheck_) {
    const auto &r = plan_->layout->plan->regions[curRegion_->regionIndex];
    if (pc >= r.lo && pc <= r.hi) {
      const UnitPlan &unit = curRegion_->units.at(curVersion_);
      if (unit.siteTables.entries.count(pc))
        return planEntryBlock(unit, pc);
      return planAbort(
          pc,
          format("Unknown code address in region $%04X version %u: $%%04X", r.lo, curVersion_)
              .c_str(),
          pc);
    }
  }
  return dispatchPlan(pc);
}

BasicBlock *GenIR::regionDispatch(const RegionUnits &region, uint16_t pc) {
  auto &slot = regionDispatches_[{region.regionIndex, pc}];
  if (slot)
    return slot;
  const auto &r = plan_->layout->plan->regions[region.regionIndex];
  const auto &signature = region.signature;
  auto save = builder_.saveState();
  slot = createBB(pc, true);
  BasicBlock *block = slot;

  // The signature table: its "bodies" are version ids. Versions without a unit
  // that were installed select nothing, so they reach the fail abort.
  auto [tableSlot, created] = regionTables_.try_emplace(region.regionIndex, 0);
  if (created) {
    VariantTable variants;
    variants.name = format("region_%04x", r.lo);
    variants.sites = signature.sites;
    variants.entry = r.lo;
    const size_t width = signature.sites.size();
    for (size_t row = 0; row < signature.rowVersions.size(); ++row) {
      variants.rows.emplace_back(
          signature.values.begin() + row * width, signature.values.begin() + (row + 1) * width);
      const int version = signature.rowVersions[row];
      variants.rowBody.push_back(version);
      const bool hasUnit = region.units.count(static_cast<uint32_t>(version)) != 0;
      if ((hasUnit || !r.versions[version].installed) &&
          std::find(variants.targetBodies.begin(), variants.targetBodies.end(), version) ==
              variants.targetBodies.end())
        variants.targetBodies.push_back(version);
    }
    tableSlot->second = static_cast<uint32_t>(module_->variantTables().size());
    module_->variantTables().push_back(std::move(variants));
  }
  const VariantTable &table = module_->variantTables()[tableSlot->second];
  const std::vector<int> targets = table.targetBodies;
  const uint32_t tableIndex = tableSlot->second;

  builder_.setInsertionBlock(block);
  builder_.setAddress(pc);
  auto *select = builder_.createSelectBody(
      builder_.getLiteralU32(tableIndex),
      planAbort(pc, "Unknown replacement region contents at $%04X", pc));
  for (int version : targets) {
    const auto unit = region.units.find(static_cast<uint32_t>(version));
    if (unit == region.units.end()) {
      select->pushOperand(planAbort(
          pc,
          format(
              "Replacement region $%04X-$%04X entered before installation at $%%04X", r.lo, r.hi)
              .c_str(),
          pc));
    } else if (unit->second.siteTables.entries.count(pc)) {
      select->pushOperand(planEntryBlock(unit->second, pc));
    } else {
      select->pushOperand(planAbort(
          pc,
          format("Unknown code address in region $%04X version %u: $%%04X", r.lo, version).c_str(),
          pc));
    }
  }
  return block;
}

BasicBlock *GenIR::upperDispatch(uint16_t pc, uint8_t kind) {
  auto &slot = upperDispatches_[{pc, kind}];
  if (slot)
    return slot;
  auto save = builder_.saveState();
  // Only the kind-0 selector is the block that control arriving at pc reaches,
  // and so the one that carries the real address.
  slot = createBB(pc, kind == 0);
  BasicBlock *block = slot;
  builder_.setInsertionBlock(block);
  builder_.setAddress(pc);
  auto *select = builder_.createSelectStore(
      builder_.getLiteralU16(pc), builder_.getLiteralU8(kind),
      planAbort(pc, "Unrecorded language-card mapping at $%04X", pc));
  for (const StoreUnitPlan &store : plan_->stores) {
    if (store.owns(pc) && store.unit.siteTables.entries.count(pc))
      select->pushOperand(planEntryBlock(store.unit, pc));
    else
      select->pushOperand(planAbort(
          pc, ("Unrecorded code in language-card store " + store.name + " at $%04X").c_str(), pc));
  }
  return block;
}

BasicBlock *GenIR::planEntryBlock(const UnitPlan &unit, uint16_t pc) {
  auto &slot = entryBlocks_[{&unit, pc}];
  if (slot)
    return slot;
  slot = createBB(pc, &unit == &plan_->common);
  BasicBlock *block = slot;
  work_.push_back([this, &unit, pc, block] { genPlanEntry(unit, pc, block); });
  return block;
}

BasicBlock *GenIR::planBodyBlock(const UnitPlan &unit, int bodyId) {
  auto &slot = bodyBlocks_[{&unit, bodyId}];
  if (slot)
    return slot;
  const BodyView view = describeBody(unit, bodyId);
  slot = createBB(view.block->entry, false);
  BasicBlock *block = slot;
  work_.push_back([this, &unit, bodyId, block] { genPlanBody(unit, bodyId, block); });
  return block;
}

void GenIR::genPlanEntry(const UnitPlan &unit, uint16_t pc, BasicBlock *entry) {
  const auto &table = unit.siteTables.entries.at(pc);
  builder_.setInsertionBlock(entry);
  builder_.setAddress(pc);
  if (unit.unsupported.count(pc) || table.kind == variant_plan::SiteTableKind::Unsupported) {
    builder_.createAbort(
        builder_.getLiteralU16(pc), builder_.getLiteralU16(pc),
        builder_.getLiteralU8(module_->abortReason(kUnsupportedEntryText)));
    return;
  }
  if (table.kind == variant_plan::SiteTableKind::Plain) {
    if (!table.plainBody)
      throw std::runtime_error("plain variant entry has no body");
    // A dropped state conflicted with this body: each kept byte is checked first
    // (plan A4). The body starts after the last check.
    BasicBlock *start = entry;
    if (const auto guard = unit.siteTables.guardedPlainEntries.find(pc);
        guard != unit.siteTables.guardedPlainEntries.end()) {
      for (const auto &[address, value] : guard->second) {
        BasicBlock *next = createBB(pc, false);
        auto *differs = builder_.createCmp8ne(
            builder_.createRamPeek8(builder_.getLiteralU16(address)), builder_.getLiteralU8(value));
        builder_.createJTrue(differs, planAbort(pc, kUnsupportedEntryText, pc), next);
        builder_.setInsertionBlock(next);
        builder_.setAddress(pc);
        start = next;
      }
    }
    // The body's first block is the one the entry reaches, unless the body is
    // also reached another way.
    auto &slot = bodyBlocks_[{&unit, *table.plainBody}];
    if (slot) {
      builder_.createJmp(slot);
    } else {
      slot = start;
      genPlanBody(unit, *table.plainBody, start);
    }
    return;
  }

  // Entry opcode check, then the selection on the site bytes.
  BasicBlock *selector = entry;
  if (const auto opcode = unit.fixedEntryOpcodes.find(pc); opcode != unit.fixedEntryOpcodes.end()) {
    selector = createBB(pc, false);
    auto *differs = builder_.createCmp8ne(
        builder_.createRamPeek8(builder_.getLiteralU16(pc)), builder_.getLiteralU8(opcode->second));
    builder_.createJTrue(differs, planAbort(pc, kUnsupportedEntryText, pc), selector);
    builder_.setInsertionBlock(selector);
    builder_.setAddress(pc);
  }

  const StoreUnitPlan *store = storeOf(unit);
  uint32_t version = 0;
  const RegionUnits *region = regionOf(unit, &version);
  std::string prefix = store ? store->prefix : std::string();
  if (region)
    prefix = format("r%04xv%u_", plan_->layout->plan->regions[region->regionIndex].lo, version);
  VariantTable variants;
  variants.name = prefix + format("%04x", pc);
  variants.upper = store != nullptr;
  variants.sites = table.addrs;
  variants.entry = pc;
  std::vector<int> targets;
  for (const auto &[tuple, bodyId] : table.rows) {
    variants.rows.push_back(tuple);
    variants.rowBody.push_back(bodyId);
    if (bodyId != variant_plan::kInvalidBody &&
        std::find(targets.begin(), targets.end(), bodyId) == targets.end())
      targets.push_back(bodyId);
  }
  variants.targetBodies = targets;
  const uint32_t tableIndex = static_cast<uint32_t>(module_->variantTables().size());
  module_->variantTables().push_back(std::move(variants));
  auto *select = builder_.createSelectBody(
      builder_.getLiteralU32(tableIndex), planAbort(pc, kNoRowText, pc));
  for (int bodyId : targets)
    select->pushOperand(planBodyBlock(unit, bodyId));
}

void GenIR::genPlanBody(const UnitPlan &unit, int bodyId, BasicBlock *block) {
  const BodyView view = describeBody(unit, bodyId);
  curUnit_ = &unit;
  curRegion_ = regionOf(unit, &curVersion_);
  bodyRecheck_ = false;
  if (curRegion_ && view.begin != view.end) {
    // A store that may change the region's signature: every edge out of this
    // body re-selects the version (Simple C sets `recheck`).
    for (size_t i = view.begin; i < view.end; ++i) {
      const CPUInst &inst = (*view.instructions)[i].second;
      if (inst.kind != CPUInstKind::JSR && inst.kind != CPUInstKind::BRK &&
          variant_plan::instructionWritesMemory(inst) &&
          variant_plan::memoryWriteMayHitSuffix(inst, curRegion_->signature.sites))
        bodyRecheck_ = true;
    }
  }
  bodyState_ = view.state;
  dynamicOperands_ = &unit.dynamicOperands;
  const uint16_t entry = view.block->entry;
  builder_.setInsertionBlock(block);
  builder_.setAddress(entry);
  pc_ = entry;
  builder_.createAddCycles(builder_.getLiteralU32(view.cycles));
  if (storeOf(unit))
    builder_.createUpperCount(builder_.getLiteralU8(0), builder_.getLiteralU32(view.cycles));

  if (view.begin == view.end) {
    // An empty body cannot make progress; Simple C spins on it.
    builder_.createAbort(
        builder_.getLiteralU16(entry), builder_.getLiteralU16(entry),
        builder_.getLiteralU8(module_->abortReason(kUnsupportedEntryText)));
    return;
  }
  const auto &instructions = *view.instructions;
  const StoreUnitPlan *store = storeOf(unit);
  // The block was charged view.cycles up front; an access in instruction i is
  // timed at the cycles through i, so the rest of the block is owed to it.
  unsigned charged = 0;
  for (size_t i = view.begin; i < view.end; ++i) {
    const auto &[pc, instruction] = instructions[i];
    builder_.setAddress(pc);
    if (instruction.kind != CPUInstKind::INVALID)
      charged += cpuInstCycles(instruction.kind, instruction.addrMode);
    ioOwed_ = view.cycles - charged;
    genInst(pc, instruction, nullptr);
    // A store unit (plan 5.6): if this instruction may switch the mapping and the
    // next instruction is no longer in this store, leave the store now and give
    // back the cycles of the instructions not executed.
    const size_t next = i + 1;
    if (store && next < view.end && !builder_.getCurBasicBlock()->getTerminator() &&
        variant_plan::mayAccessLanguageCardSwitch(instruction, unit.dynamicOperands.count(pc) != 0)) {
      unsigned remaining = 0;
      for (size_t j = next; j < view.end; ++j)
        if (instructions[j].second.kind != CPUInstKind::INVALID)
          remaining += cpuInstCycles(instructions[j].second.kind, instructions[j].second.addrMode);
      const uint16_t nextPC = instructions[next].first;
      BasicBlock *rest = createBB(nextPC, false);
      auto *guard = builder_.createStoreGuard(
          builder_.getLiteralU16(nextPC), builder_.getLiteralU8(static_cast<uint8_t>(store->storeId)),
          builder_.getLiteralU32(remaining));
      guard->pushOperand(rest);
      guard->pushOperand(upperDispatch(nextPC, 0));
      builder_.setInsertionBlock(rest);
    }
  }
  if (!builder_.getCurBasicBlock()->getTerminator()) {
    if (!view.fallthrough)
      throw std::runtime_error(
          format("variant body at $%04X falls through without a successor", entry));
    builder_.createJmp(resolvePlan(*view.fallthrough));
  }
}

Module *GenIR::runPlan(const GenerationPlan &plan, std::optional<bool> disk2ROM) {
  plan_ = &plan;

  // Decimal mode code is needed unless every recording says it was never set.
  decimalPossible_ = false;
  for (const Disas *state : plan.states) {
    const RuntimeData *recording = state->getRunData();
    if (!recording || !recording->baseStats || recording->baseStats->decimalSet)
      decimalPossible_ = true;
  }
  // Branch targets are those of every state: a dynamic jump does not know which
  // state it runs in.
  for (const Disas *state : plan.states) {
    if (!state->getRunData())
      continue;
    for (const auto &[origin, targets] : state->allBranches()) {
      auto &merged = planBranches_[origin];
      merged.insert(merged.end(), targets.begin(), targets.end());
    }
  }
  for (auto &[origin, targets] : planBranches_) {
    (void)origin;
    std::sort(targets.begin(), targets.end());
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
  }

  a2tc_timing::Timer timing("ir from plan");
  module_ = ctx_->createModule(dis_);
  module_->headerComment() = generationSummaryLine(plan.summary);
  module_->disk2ROM() = disk2ROM;
  for (const StoreUnitPlan &store : plan.stores) {
    module_->storeIds().push_back(static_cast<uint8_t>(store.storeId));
    module_->storeNames().push_back(store.name);
  }
  Function *func = module_->createFunction();
  builder_.setInsertionBlock(func->createBasicBlock());

  uint16_t startAddr;
  const Regs *startRegs = dis_->getRunData() ? dis_->getRunData()->getStartRegs() : nullptr;
  if (startRegs) {
    emitInitRegs(*startRegs);
    startAddr = startRegs->pc;
  } else {
    emitInitRegs((Regs){.sp = 0xff});
    startAddr = dis_->getStart().value();
  }
  BasicBlock *startBlock = builder_.getCurBasicBlock();
  pc_ = startAddr;
  builder_.createJmp(resolvePlan(startAddr));

  while (!work_.empty()) {
    auto task = std::move(work_.back());
    work_.pop_back();
    task();
  }
  (void)startBlock;
  func->createExitBlock();
  timing.report();
  return module_;
}

Module *genIRFromPlan(
    const std::shared_ptr<Disas> &base, const GenerationPlan &plan, std::optional<bool> disk2ROM,
    ir::IRContext &ctx) {
  GenIR genIR(base, &ctx);
  return genIR.runPlan(plan, disk2ROM);
}
