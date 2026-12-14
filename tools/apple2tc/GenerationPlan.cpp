/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "GenerationPlan.h"

#include "Timing.h"

#include <algorithm>
#include <cstdlib>
#include <numeric>

#include "apple2tc/a2io.h"
#include "apple2tc/support.h"

namespace {

static bool supportedROMByte(
    bool disk2ROM, bool inputROM, uint16_t initialAddress, uint16_t byte) {
  return (disk2ROM && byte >= 0xC600 && byte <= 0xC6FF) ||
      (!inputROM && byte >= 0xD000) ||
      (inputROM && byte >= initialAddress);
}

static bool blockSizeMismatch(const CompactAsmBlock *baseBlock, const CompactAsmBlock &block) {
  return !baseBlock || baseBlock->size() != block.size();
}

/// Whether a body planned from \p state emits the observed instruction at \p pc.
/// The opcode and non-dynamic operand bytes must be mapped and equal to the
/// observation; dynamic operands are read from RAM at run time, so their values
/// are not compared.
static bool stateEmitsObservation(
    const Disas &state, uint16_t pc, const CPUInst &planned, const ObservedInstruction &observed,
    const std::set<uint16_t> &dynamicOperands) {
  const CPUInst observedInst = decodeInst(pc, observed.bytes);
  if (planned.kind != observedInst.kind || planned.addrMode != observedInst.addrMode ||
      planned.size != observedInst.size)
    return false;
  for (unsigned offset = 0; offset < observedInst.size; ++offset) {
    if (offset && dynamicOperands.count(pc))
      continue;
    const uint32_t address = static_cast<uint32_t>(pc) + offset;
    if (address > 0xFFFF)
      return false;
    const auto addr = static_cast<uint16_t>(address);
    if (!state.memoryWritability(addr) || state.peek(addr) != observed.bytes.d[offset])
      return false;
  }
  return true;
}

/// Mark each entry whose planned bodies contain a first-observed instruction that
/// no planned body of the same source file can emit. Source files are grouped by
/// run-data path, so an observation is checked against that file's states only.
static void markUnmaterializedFirstObservations(
    const std::vector<Disas *> &states, const variant_plan::Planner &planner,
    const std::set<uint16_t> &dynamicOperands,
    const std::function<void(uint16_t, const std::string &)> &markUnsupported,
    const std::function<bool(uint16_t, const ObservedInstruction &)> &considerObservation = {}) {
  struct Site {
    size_t stateIndex;
    uint16_t entry;
    CPUInst inst;
  };
  std::map<std::string, std::vector<size_t>> sourceStates;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex)
    sourceStates[states[stateIndex]->runDataPath()].push_back(stateIndex);

  for (const auto &[path, indexes] : sourceStates) {
    (void)path;
    const RuntimeData *recording = states[indexes.front()]->getRunData();
    if (!recording || !recording->firstInstructions)
      continue;

    std::map<uint16_t, std::vector<Site>> sitesByPC;
    for (size_t stateIndex : indexes)
      for (const auto &virtualBlock : planner.virtualBlocks[stateIndex]) {
        const auto range = planner.instructionRange(stateIndex, virtualBlock);
        for (auto it = range.first; it != range.second; ++it)
          sitesByPC[it->first].push_back({stateIndex, virtualBlock.entry, it->second});
      }

    for (const auto &[pc, observed] : *recording->firstInstructions) {
      if (considerObservation && !considerObservation(pc, observed))
        continue;
      const auto sites = sitesByPC.find(pc);
      if (sites == sitesByPC.end())
        continue;
      bool materialized = false;
      std::set<uint16_t> affectedEntries;
      for (const Site &site : sites->second) {
        affectedEntries.insert(site.entry);
        materialized |= stateEmitsObservation(
            *states[site.stateIndex], pc, site.inst, observed, dynamicOperands);
      }
      if (materialized)
        continue;
      for (uint16_t entry : affectedEntries)
        markUnsupported(entry, "unmaterialized first observation");
    }
  }
}

static bool simpleCInstFallsThrough(CPUInst inst) {
  switch (inst.kind) {
  case CPUInstKind::BCC:
  case CPUInstKind::BCS:
  case CPUInstKind::BEQ:
  case CPUInstKind::BMI:
  case CPUInstKind::BNE:
  case CPUInstKind::BPL:
  case CPUInstKind::BVC:
  case CPUInstKind::BVS:
  case CPUInstKind::BRK:
  case CPUInstKind::JMP:
  case CPUInstKind::JSR:
  case CPUInstKind::RTI:
  case CPUInstKind::RTS:
    return false;
  default:
    return true;
  }
}

} // namespace

static bool validLocalBlock(const CompactAsmBlock &block, Disas &state, uint16_t entry);
static bool introducedBlockIsStable(
    const Disas &base, const std::vector<Disas *> &states, const Disas &source,
    const CompactAsmBlock &sourceBlock, const variant_plan::OpcodeEvidence &evidence,
    const std::set<uint16_t> &dynamicOperands,
    std::map<const Disas *, variant_plan::PlainEntryGuard> &droppedByState);

static UnitPlan planUnit(
    const std::vector<Disas *> &states, const UnitSpec &spec, const UnitContext &context) {
  const auto owns = [&](uint16_t entry) { return !spec.ownsEntry || spec.ownsEntry(entry); };
  UnitPlan unit;
  unit.states = states;
  variant_plan::OpcodeEvidence &sharedEvidence = unit.sharedEvidence;
  if (spec.evidence) {
    sharedEvidence = *spec.evidence;
  } else {
    a2tc_timing::Timer timing("opcode evidence");
    sharedEvidence =
        variant_plan::collectOpcodeEvidence(
            states, context.streamedOpcodeEvidence, context.initialAddress, context.initialBytes);
    timing.report();
  }
  if (spec.dropUpperEvidence) {
    // Upper PCs are CPU-keyed here and mix ROM and card RAM; each store unit
    // collects its own (plan T2).
    sharedEvidence.changedOpcodes.erase(sharedEvidence.changedOpcodes.lower_bound(0xD000),
                                        sharedEvidence.changedOpcodes.end());
    sharedEvidence.executedOpcodes.erase(sharedEvidence.executedOpcodes.lower_bound(0xD000),
                                         sharedEvidence.executedOpcodes.end());
  }
  std::set<uint16_t> &dynamicOperands = unit.dynamicOperands;
  uint64_t &stateCodeEntries = unit.stateCodeEntries;
  variant_plan::DynamicOperandStats &dynamicOperandStats = unit.dynamicOperandStats;
  {
    a2tc_timing::Timer timing("dynamic operands");
    dynamicOperands = variant_plan::computeDynamicOperands(
        states, &dynamicOperandStats);
    if (spec.extraDynamicOperands)
      dynamicOperands.insert(spec.extraDynamicOperands->begin(), spec.extraDynamicOperands->end());
    timing.report();
  }
  unit.variableSites = variant_plan::variableSites(sharedEvidence, spec.storeUnit);
  const auto &variableSites = unit.variableSites;
  variant_plan::Planner &planner = unit.planner;
  {
    a2tc_timing::Timer timing("virtual blocks");
    planner = variant_plan::collectVirtualBlocks(
        states, variableSites, dynamicOperands, spec.ownsEntry, spec.inReplacementRegion);
    timing.report();
  }
  variant_plan::BodyInventory &bodies = unit.bodies;
  {
    a2tc_timing::Timer timing("body intern");
    bodies = variant_plan::internBodies(states, planner, dynamicOperands);
    timing.report();
  }
  variant_plan::SiteTableInventory &siteTables = unit.siteTables;
  {
    a2tc_timing::Timer timing("site tables");
    siteTables = variant_plan::buildSiteTables(
        states, planner, bodies, variableSites, dynamicOperands, sharedEvidence);
    timing.report();
  }
  a2tc_timing::Timer safetyTiming("generation safety");
  const bool multipleSources = std::any_of(states.begin(), states.end(), [&](const Disas *state) {
    return state->runDataPath() != states.front()->runDataPath();
  });
  std::map<uint16_t, std::string> &unsupported = unit.unsupported;
  std::map<uint16_t, std::set<uint8_t>> entryOpcodes;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex)
    for (const auto &virtualBlock : planner.virtualBlocks[stateIndex])
      if (states[stateIndex]->canDecodeCode(virtualBlock.entry)) {
        const uint8_t opcode = states[stateIndex]->peek(virtualBlock.entry);
        if (variant_plan::isUnexecutedUnmappedEntryOpcode(
                sharedEvidence, virtualBlock.entry,
                states[stateIndex]->memoryWritability(virtualBlock.entry).has_value(), opcode))
          continue;
        entryOpcodes[virtualBlock.entry].insert(opcode);
      }

  const auto markUnsupported = [&](uint16_t entry, const std::string &reason) {
    unsupported.try_emplace(entry, reason);
  };
  Disas &base = *states.front();
  unit.base = &base;
  std::map<uint16_t, Disas *> &missingROMEntries = unit.missingROMEntries;
  std::map<uint16_t, Disas *> &introducedBlockSources = unit.introducedBlockSources;
  std::map<uint16_t, std::pair<Disas *, const CompactAsmBlock *>> introducedBlocks;
  std::set<uint16_t> checkedIntroducedEntries;
  std::set<uint16_t> baseMismatchEntries;
  for (Disas *state : states)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(entry) || !owns(entry))
        continue;
      const CompactAsmBlock *baseBlock = base.findCompactBlock(entry);
      if (entry >= 0xC000 && !baseBlock) {
        const auto [source, inserted] = missingROMEntries.emplace(entry, state);
        if (!inserted &&
            blockSizeMismatch(source->second->findCompactBlock(entry), block))
          baseMismatchEntries.insert(entry);
        continue;
      }
      if (!blockSizeMismatch(baseBlock, block))
        continue;
      baseMismatchEntries.insert(entry);
      if (entry >= 0xC000 || baseBlock ||
          !checkedIntroducedEntries.insert(entry).second)
        continue;
      if (!validLocalBlock(block, *state, entry))
        continue;
      introducedBlocks.emplace(entry, std::make_pair(state, &block));
    }

  std::map<uint16_t, uint8_t> &fixedEntryOpcodes = unit.fixedEntryOpcodes;
  for (const auto &[entry, opcodes] : entryOpcodes) {
    if (spec.immutableStore || variableSites.count(entry))
      continue;
    if (entry >= 0xC000 && !spec.storeUnit)
      continue;
    if (opcodes.size() != 1)
      markUnsupported(entry, "unrecorded entry opcode variation");
    else
      fixedEntryOpcodes.emplace(entry, *opcodes.begin());
  }
  // Entries outside this unit's region where a block's fall-through run ends.
  // The virtual blocks are split before them (collectVirtualBlocks), so a
  // fall-through into one is an exit of this unit, not part of its body.
  std::set<uint16_t> regionSplitEntries;
  if (spec.inReplacementRegion)
    for (Disas *state : states)
      for (auto handle : state->compactBlocks()) {
        const uint16_t entry = static_cast<uint16_t>(state->compactBlock(handle).addr());
        if (state->canDecodeCode(entry) && spec.inReplacementRegion(entry))
          regionSplitEntries.insert(entry);
      }
  for (Disas *state : states)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(entry) || !owns(entry))
        continue;
      if (entry >= 0xC000 &&
          !supportedROMByte(context.disk2ROM, context.inputROM, context.initialAddress, entry))
        markUnsupported(entry, "unsupported ROM/I-O entry");
      for (const auto &[pc, instruction] : block.instructions(state)) {
        if (pc != entry && regionSplitEntries.count(pc))
          break;
        // Store units: an operand variant is read at run time, so its recorded
        // operand bytes need not match this state (plan 5.5).
        const bool operandVariant = spec.storeUnit && dynamicOperands.count(pc) != 0;
        if (entry >= 0xC000 && !operandVariant && !state->observedCodeMatches(pc, instruction))
          markUnsupported(entry, "observed code byte mismatch");
        for (unsigned offset = 0; offset < instruction.size; ++offset) {
          const uint16_t address = static_cast<uint16_t>(pc + offset);
          if (spec.inReplacementRegion && spec.inReplacementRegion(address))
            markUnsupported(entry, "block crosses replacement region boundary");
          if (entry >= 0xC000 &&
              !supportedROMByte(context.disk2ROM, context.inputROM, context.initialAddress, address))
            markUnsupported(entry, "unsupported ROM/I-O instruction byte");
          const bool legacyUpper = spec.storeUnit ? address < 0xD000 : address >= 0xC000;
          if (address >= 0xC000 && legacyUpper && sharedEvidence.changedOpcodes.count(address) &&
              (offset == 0 || !dynamicOperands.count(pc)))
            markUnsupported(entry, "variant byte at or above $C000");
        }
      }
    }
  if (multipleSources)
    markUnmaterializedFirstObservations(
        states, planner, dynamicOperands, markUnsupported, spec.considerObservation);
  for (const auto &[entry, source] : introducedBlocks) {
    if (unsupported.count(entry))
      continue;
    const auto table = siteTables.entries.find(entry);
    if (table != siteTables.entries.end() &&
        table->second.kind == variant_plan::SiteTableKind::Table)
      continue;
    std::map<const Disas *, variant_plan::PlainEntryGuard> droppedByState;
    if (!introducedBlockIsStable(base, states, *source.first, *source.second, sharedEvidence,
                                  dynamicOperands, droppedByState))
      markUnsupported(entry, "introduced block is not stable across states");
    else {
      introducedBlockSources.emplace(entry, source.first);
      // A state that conflicts with this block was dropped. If the entry ends up
      // plain, it checks a hitting set of the dropped variants (plan A4).
      for (const auto &[dropped, variant] : droppedByState)
        if (!variant.empty())
          siteTables.droppedVariants[entry].push_back(variant);
      if (const auto variants = siteTables.droppedVariants.find(entry);
          variants != siteTables.droppedVariants.end()) {
        variant_plan::PlainEntryGuard guard = variant_plan::hittingSetGuard(variants->second);
        if (!guard.empty())
          siteTables.guardedPlainEntries[entry] = std::move(guard);
      }
    }
  }
  for (uint16_t entry : baseMismatchEntries)
    if (entry < 0xC000 && !introducedBlockSources.count(entry) &&
        !siteTables.entries.count(entry))
      markUnsupported(entry, "base block mismatch");
  for (const auto &[entry, table] : siteTables.entries)
    if (table.kind == variant_plan::SiteTableKind::Unsupported)
      markUnsupported(entry, table.unsupportedReason);

  safetyTiming.report();
  return unit;
}

/// Opcode evidence for version \p version of region \p regionIndex (plan 4.7):
/// the common unit's evidence with the region's variation reduced to what the
static variant_plan::OpcodeEvidence regionUnitEvidence(
    const std::vector<Disas *> &unitStates, const replacement_regions::Plan &plan,
    size_t regionIndex, uint32_t version, const UnitPlan &common, const UnitContext &context) {
  const replacement_regions::Region &region = plan.regions.at(regionIndex);
  const auto inCandidates = [&](uint16_t pc) {
    return pc >= region.lo && pc <= region.hi && common.sharedEvidence.changedOpcodes.count(pc);
  };
  std::map<uint16_t, std::set<uint8_t>> local, recording;
  // 1. opcodes in the unit's own decoded blocks
  for (const Disas *state : unitStates)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      if (!state->canDecodeCode(static_cast<uint16_t>(block.addr())))
        continue;
      for (const auto &[pc, inst] : block.instructions(state)) {
        (void)inst;
        if (inCandidates(pc) && state->memoryWritability(pc).has_value())
          local[pc].insert(state->peek(pc));
      }
    }
  std::map<std::string, const RuntimeData *> runDataBySource;
  for (const Disas *state : unitStates)
    if (state->getRunData())
      runDataBySource.emplace(state->runDataPath(), state->getRunData());
  for (const auto &[path, runData] : runDataBySource) {
    // 2. bytes written by generations of this version's epochs
    for (size_t g = 0; g < runData->generations.size(); ++g) {
      if (plan.versionOf(regionIndex, path, static_cast<uint32_t>(g)) != version)
        continue;
      for (const auto &segment : runData->generations[g].code)
        for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
          const uint16_t address = static_cast<uint16_t>(segment.addr + offset);
          if (inCandidates(address))
            local[address].insert(segment.bytes[offset]);
        }
    }
    // 3. recording-wide opcodes (kept only where no version explains them)
    for (const auto &[pc, values] : runData->instructionEvidence.opcodes)
      if (inCandidates(pc))
        recording[pc].insert(values.begin(), values.end());
    if (runData->firstInstructions)
      for (const auto &[pc, instruction] : *runData->firstInstructions)
        if (inCandidates(pc))
          recording[pc].insert(instruction.bytes.d[0]);
  }
  for (const auto &[pc, values] : context.streamedOpcodeEvidence)
    if (inCandidates(pc))
      recording[pc].insert(values.begin(), values.end());
  // 4. the input image byte, for a version that was present from the start
  const auto &provenance = region.versions.at(version).provenance;
  const bool fromStart = std::any_of(provenance.begin(), provenance.end(), [](const auto &entry) {
    return std::get<1>(entry) == 0;
  });
  if (fromStart)
    for (const auto &[pc, values] : common.sharedEvidence.changedOpcodes) {
      (void)values;
      const size_t offset = static_cast<size_t>(pc) - context.initialAddress;
      if (inCandidates(pc) && pc >= context.initialAddress && offset < context.initialBytes.size())
        local[pc].insert(context.initialBytes[offset]);
    }
  std::vector<std::vector<int16_t>> contents;
  for (const auto &candidate : region.versions)
    contents.push_back(candidate.content);
  return variant_plan::deriveRegionEvidence(
      common.sharedEvidence, region.lo, region.hi, local, recording, contents, version);
}

/// Opcode evidence for one card store (plan 5.5, T2): only what that store's
/// own recorded executions, tagged segments and views show. A PC where ROM and
/// card RAM hold different opcodes is not variable inside either store.
static variant_plan::OpcodeEvidence storeUnitEvidence(
    const std::vector<Disas *> &unitStates, int storeId) {
  variant_plan::OpcodeEvidence evidence;
  std::map<uint16_t, std::set<uint8_t>> values;
  const auto addExecuted = [&](uint16_t pc, uint8_t opcode) {
    values[pc].insert(opcode);
    evidence.executedOpcodes[pc].insert(opcode);
  };
  std::map<std::string, const RuntimeData *> runDataBySource;
  for (const Disas *state : unitStates)
    if (state->getRunData())
      runDataBySource.emplace(state->runDataPath(), state->getRunData());
  for (const auto &[path, runData] : runDataBySource) {
    (void)path;
    for (const auto &[key, observed] : runData->upperFirstInstructions)
      if (key.first == storeId)
        addExecuted(key.second, observed.bytes.d[0]);
    for (const auto &[key, opcodes] : runData->upperVariantOpcodes)
      if (key.first == storeId)
        for (uint8_t opcode : opcodes)
          addExecuted(key.second, opcode);
  }
  if (storeId != A2_LC_STORE_ROM) {
    for (const Disas *state : unitStates)
      for (auto handle : state->compactBlocks()) {
        const auto &block = state->compactBlock(handle);
        if (!state->canDecodeCode(static_cast<uint16_t>(block.addr())))
          continue;
        for (const auto &[pc, inst] : block.instructions(state)) {
          (void)inst;
          if (pc >= 0xD000 && values.count(pc))
            values[pc].insert(state->peek(pc));
        }
      }
    for (const auto &[path, runData] : runDataBySource) {
      (void)path;
      for (const auto &generation : runData->generations)
        for (const auto &segment : generation.code) {
          if (segment.store != storeId)
            continue;
          for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
            const auto found = values.find(static_cast<uint16_t>(segment.addr + offset));
            if (found != values.end())
              found->second.insert(segment.bytes[offset]);
          }
        }
    }
  }
  for (auto &[pc, opcodes] : values)
    if (opcodes.size() > 1)
      evidence.changedOpcodes.emplace(pc, std::move(opcodes));
  return evidence;
}

std::string generationSummaryLine(const GenerationSummary &summary) {
  std::string line = format(
      "// Generation-aware summary: sources=%zu generations=%llu representatives=%zu "
      "variable_sites=%zu bodies=%zu keyed_entries=%llu unsupported_entries=%zu",
      summary.sources, static_cast<unsigned long long>(summary.generations),
      summary.representatives, summary.variableSites, summary.bodies,
      static_cast<unsigned long long>(summary.keyedEntries), summary.unsupportedEntries);
  if (summary.regions)
    line += format(" replacement_regions=%zu region_versions=%zu", summary.regions,
                   summary.regionVersions);
  if (summary.stores)
    line += format(" lc_stores=%zu", summary.stores);
  return line;
}

GenerationPlan planGeneration(
    const std::vector<Disas *> &states, const UnitContext &context, const RegionLayout *layout,
    const std::map<uint8_t, std::vector<Disas *>> *storeViews) {
  {
    std::shared_ptr<CompactAsmBlockStore> blockStore;
    for (Disas *state : states)
      if (state->compactAsmBlockStore()) {
        blockStore = state->compactAsmBlockStore();
        break;
      }
    if (!blockStore)
      blockStore = std::make_shared<CompactAsmBlockStore>();
    for (Disas *state : states)
      state->setCompactAsmBlockStore(blockStore);
    for (Disas *state : states)
      state->compactGenerationBlocks();
  }
  GenerationPlan plan;
  plan.states = states;
  plan.layout = layout;
  std::vector<RegionUnits> &regionUnits = plan.regions;
  std::vector<StoreUnitPlan> &storeUnits = plan.stores;
    // Replacement regions: a region whose versions have no signature is dropped
  // and stays with the common unit.
  std::vector<std::pair<uint16_t, uint16_t>> activeRegions;
  const bool verboseRegions = [] {
    const char *verbose = std::getenv("A2TC_VERBOSE");
    return verbose && verbose[0] == '1' && verbose[1] == '\0';
  }();
  if (layout && layout->plan) {
    const replacement_regions::Options regionOptions;
    for (size_t r = 0; r < layout->plan->regions.size(); ++r) {
      const auto &region = layout->plan->regions[r];
      auto signature = variant_plan::buildRegionSignature(region, regionOptions);
      if (verboseRegions)
        for (const auto &diagnostic : signature.diagnostics)
          fprintf(stderr, "Replacement region: %s\n", diagnostic.c_str());
      if (!signature.ok)
        continue;
      regionUnits.push_back({r, std::move(signature), {}});
      activeRegions.emplace_back(region.lo, region.hi);
    }
  }
  const auto inActiveRegion = [&](uint16_t address) {
    for (const auto &[lo, hi] : activeRegions)
      if (address >= lo && address <= hi)
        return true;
    return false;
  };
  // Store units (plan 5.5) exist when a RAM view does. Then the common unit owns
  // main memory only, and upper entries belong to the store functions.
  const auto hasViews = [&](uint8_t store) {
    if (!storeViews)
      return false;
    const auto found = storeViews->find(store);
    return found != storeViews->end() && !found->second.empty();
  };
  const bool emitStores = hasViews(A2_LC_STORE_BANK1) || hasViews(A2_LC_STORE_BANK2) ||
                          hasViews(A2_LC_STORE_ROM);
  UnitSpec &commonSpec = plan.commonSpec;
  if (!activeRegions.empty() || emitStores) {
    commonSpec.ownsEntry = [activeRegions, emitStores](uint16_t entry) {
      if (emitStores && entry >= 0xD000)
        return false;
      for (const auto &[lo, hi] : activeRegions)
        if (entry >= lo && entry <= hi)
          return false;
      return true;
    };
  }
  commonSpec.dropUpperEvidence = emitStores;
  if (!activeRegions.empty())
    commonSpec.inReplacementRegion = inActiveRegion;
  plan.common = planUnit(states, commonSpec, context);
  UnitPlan &unit = plan.common;
  for (RegionUnits &entry : regionUnits) {
    const auto &region = layout->plan->regions[entry.regionIndex];
    std::set<uint16_t> outsideDynamicOperands;
    for (uint16_t pc : unit.dynamicOperands)
      if (pc < region.lo || pc > region.hi)
        outsideDynamicOperands.insert(pc);
    for (uint32_t version : entry.signature.rowVersions) {
      if (!region.versions[version].installed)
        continue;
      std::vector<Disas *> unitStates;
      for (size_t i = 0; i < states.size(); ++i)
        if (layout->stateVersions.at(i).at(entry.regionIndex).count(version))
          unitStates.push_back(states[i]);
      if (unitStates.empty())
        continue;
      a2tc_timing::Timer timing("region unit planning");
      UnitSpec spec;
      spec.region = entry.regionIndex;
      spec.version = version;
      spec.ownsEntry = [lo = region.lo, hi = region.hi](uint16_t pc) { return pc >= lo && pc <= hi; };
      spec.evidence = regionUnitEvidence(
          unitStates, *layout->plan, entry.regionIndex, version, unit, context);
      spec.extraDynamicOperands = &outsideDynamicOperands;
      spec.considerObservation = [&region, version](uint16_t pc, const ObservedInstruction &seen) {
        const auto &content = region.versions[version].content;
        const CPUInst inst = decodeInst(pc, seen.bytes);
        for (unsigned offset = 0; offset < inst.size; ++offset) {
          const uint32_t address = static_cast<uint32_t>(pc) + offset;
          if (address < region.lo || address > region.hi)
            continue;
          const int16_t known = content[address - region.lo];
          if (known >= 0 && known != seen.bytes.d[offset])
            return false;
        }
        return true;
      };
      UnitPlan planned = planUnit(unitStates, spec, context);
      timing.report();
      if (verboseRegions)
        fprintf(stderr,
                "Region $%04X-$%04X version %u: states=%zu bodies=%zu unsupported_entries=%zu\n",
                region.lo, region.hi, version, unitStates.size(), planned.bodies.bodySource.size(),
                planned.unsupported.size());
      if (verboseRegions)
        for (const auto &[unsupportedEntry, reason] : planned.unsupported)
          fprintf(stderr, "Unsupported local generation at $%04X: %s (region version %u)\n",
                  unsupportedEntry, reason.c_str(), version);
      entry.units.emplace(version, std::move(planned));
    }
  }
  // Store units (plan 5.5). Each store's views are its own states, so the
  // evidence is store-local by construction. BANK1 and BANK2 own $D000-$DFFF;
  // HIGH owns $E000-$FFFF from both bank views, whose upper bytes are the same
  // high RAM. ROM owns $D000-$FFFF from the ROM view.
  if (emitStores) {
    const auto viewsOf = [&](uint8_t store) {
      std::vector<Disas *> result;
      if (storeViews && storeViews->count(store))
        for (const auto &view : storeViews->at(store))
          result.push_back(view);
      return result;
    };
    const auto inDataRange = [](uint16_t pc) { return pc >= 0xD000 && pc < 0xE000; };
    const auto inHighRange = [](uint16_t pc) { return pc >= 0xE000; };
    struct Candidate {
      int storeId;
      const char *name;
      std::vector<Disas *> states;
      std::function<bool(uint16_t)> owns;
    };
    std::vector<Candidate> candidates;
    if (hasViews(A2_LC_STORE_ROM))
      candidates.push_back({A2_LC_STORE_ROM, "rom", viewsOf(A2_LC_STORE_ROM),
                            [](uint16_t pc) { return pc >= 0xD000; }});
    if (hasViews(A2_LC_STORE_BANK1))
      candidates.push_back({A2_LC_STORE_BANK1, "bank1", viewsOf(A2_LC_STORE_BANK1), inDataRange});
    if (hasViews(A2_LC_STORE_BANK2))
      candidates.push_back({A2_LC_STORE_BANK2, "bank2", viewsOf(A2_LC_STORE_BANK2), inDataRange});
    if (hasViews(A2_LC_STORE_BANK1) || hasViews(A2_LC_STORE_BANK2)) {
      // One view per representative, chosen by the caller (plan T1).
      std::vector<Disas *> high = viewsOf(A2_LC_STORE_HIGH);
      candidates.push_back({A2_LC_STORE_HIGH, "high", std::move(high), inHighRange});
    }
    for (Candidate &candidate : candidates) {
      // Instructions whose operand changed after the first observation (recorded
      // as UpperInstructionVariants of this store) read the operand at run time.
      std::set<uint16_t> variantOperands;
      for (Disas *state : candidate.states)
        if (state->getRunData())
          for (const auto &[store, pc] : state->getRunData()->upperVariantKeys)
            if (store == candidate.storeId || (candidate.storeId == A2_LC_STORE_HIGH &&
                                               pc >= 0xE000 && store != A2_LC_STORE_ROM))
              variantOperands.insert(pc);
      UnitSpec spec;
      spec.ownsEntry = candidate.owns;
      spec.storeUnit = true;
      spec.immutableStore = candidate.storeId == A2_LC_STORE_ROM;
      spec.evidence = storeUnitEvidence(candidate.states, candidate.storeId);
      spec.extraDynamicOperands = &variantOperands;
      a2tc_timing::Timer timing("store unit planning");
      StoreUnitPlan store;
      store.storeId = candidate.storeId;
      store.name = candidate.name;
      store.prefix = std::string(candidate.name) + "_";
      store.owns = candidate.owns;
      store.unit = planUnit(candidate.states, spec, context);
      timing.report();
      const UnitPlan &planned = store.unit;
      if (verboseRegions || std::getenv("A2TC_VERBOSE"))
        fprintf(stderr, "Store %s: states=%zu bodies=%zu unsupported_entries=%zu\n",
                candidate.name, candidate.states.size(), planned.bodies.bodySource.size(),
                planned.unsupported.size());
      if (std::getenv("A2TC_VERBOSE"))
        for (const auto &[unsupportedEntry, reason] : planned.unsupported)
          fprintf(stderr, "Unsupported store %s entry at $%04X: %s\n", candidate.name,
                  unsupportedEntry, reason.c_str());
      storeUnits.push_back(std::move(store));
    }
  }
  const auto &variableSites = unit.variableSites;
  const auto &bodies = unit.bodies;
  const auto &siteTables = unit.siteTables;
  const auto &unsupported = unit.unsupported;

  Disas::GenerationWarnings warnings;
  for (Disas *state : states) {
    for (const auto &[address, count] : state->generationWarnings().undefinedMemory)
      warnings.undefinedMemory[address] += count;
    for (const auto &[address, count] : state->generationWarnings().invalidInstruction)
      warnings.invalidInstruction[address] += count;
  }
  if (!warnings.undefinedMemory.empty()) {
    uint64_t occurrences = 0;
    for (const auto &[address, count] : warnings.undefinedMemory) {
      (void)address;
      occurrences += count;
    }
    fprintf(
        stderr,
        "Generation warnings: %llu undefined memory warning occurrences at %zu addresses\n",
        static_cast<unsigned long long>(occurrences), warnings.undefinedMemory.size());
  }
  if (!warnings.invalidInstruction.empty()) {
    uint64_t occurrences = 0;
    for (const auto &[address, count] : warnings.invalidInstruction) {
      (void)address;
      occurrences += count;
    }
    fprintf(
        stderr,
        "Generation warnings: %llu invalid instruction warning occurrences at %zu addresses\n",
        static_cast<unsigned long long>(occurrences), warnings.invalidInstruction.size());
  }
  const char *verbose = std::getenv("A2TC_VERBOSE");
  if (verbose && verbose[0] == '1' && verbose[1] == '\0') {
    for (const auto &[entry, reason] : unsupported)
      fprintf(stderr, "Unsupported local generation at $%04X: %s\n", entry, reason.c_str());
    for (const auto &[address, count] : warnings.undefinedMemory)
      fprintf(
          stderr,
          "  undefined memory at $%04X: %llu occurrences\n", address,
          static_cast<unsigned long long>(count));
    for (const auto &[address, count] : warnings.invalidInstruction)
      fprintf(
          stderr,
          "  invalid instruction at $%04X: %llu occurrences\n", address,
          static_cast<unsigned long long>(count));
  }

  std::set<std::string> sourcePaths;
  uint64_t generationCount = 0;
  for (Disas *state : states) {
    if (sourcePaths.insert(state->runDataPath()).second && state->getRunData())
      generationCount += state->getRunData()->generations.size();
  }
  uint64_t keyedEntries = 0;
  for (const auto &[entry, table] : siteTables.entries) {
    (void)entry;
    if (table.kind == variant_plan::SiteTableKind::Table)
      ++keyedEntries;
  }
  size_t summaryBodies = bodies.bodySource.size();
  size_t summaryUnsupported = unsupported.size();
  size_t regionVersions = 0;
  for (const RegionUnits &entry : regionUnits)
    for (const auto &[version, regionUnit] : entry.units) {
      (void)version;
      ++regionVersions;
      summaryBodies += regionUnit.bodies.bodySource.size();
      summaryUnsupported += regionUnit.unsupported.size();
      for (const auto &[regionEntry, table] : regionUnit.siteTables.entries) {
        (void)regionEntry;
        if (table.kind == variant_plan::SiteTableKind::Table)
          ++keyedEntries;
      }
    }
  for (const StoreUnitPlan &store : storeUnits) {
    summaryBodies += store.unit.bodies.bodySource.size();
    summaryUnsupported += store.unit.unsupported.size();
  }
  GenerationSummary &summary = plan.summary;
  summary.sources = sourcePaths.size();
  summary.generations = generationCount;
  summary.representatives = states.size();
  summary.variableSites = variableSites.size();
  summary.bodies = summaryBodies;
  summary.keyedEntries = keyedEntries;
  summary.unsupportedEntries = summaryUnsupported;
  summary.regions = regionUnits.size();
  summary.regionVersions = regionVersions;
  summary.stores = storeUnits.size();

  // Store units read the interrupt vector through the mapping (plan 5.6). Every
  // state that emits code needs the flag, including the store views.
  for (Disas *state : states)
    state->setStoreUnits(!storeUnits.empty());
  for (const StoreUnitPlan &store : storeUnits)
    for (Disas *state : store.unit.states)
      state->setStoreUnits(true);
  return plan;
}

BodyView describeBody(const UnitPlan &unit, int bodyId) {
  if (bodyId < 0 || static_cast<size_t>(bodyId) >= unit.bodies.bodySource.size())
    throw std::runtime_error("variant table references an unknown body");
  const auto &source = unit.bodies.bodySource[static_cast<size_t>(bodyId)];
  BodyView view;
  view.state = unit.states.at(source.stateIndex);
  const auto &virtualBlock =
      unit.planner.virtualBlocks.at(source.stateIndex).at(source.virtualBlockIndex);
  view.block = &virtualBlock;
  view.instructions = &unit.planner.sourceInstructions(source.stateIndex, virtualBlock.sourceSlot);
  unit.planner.instructionRange(source.stateIndex, virtualBlock);
  Disas &state = *view.state;
  const CompactAsmBlock *sourceBlock = state.findCompactBlock(virtualBlock.sourceBlock);
  if (unit.missingROMEntries.count(virtualBlock.sourceBlock) &&
      (!sourceBlock ||
       !unit.missingROMEntries.at(virtualBlock.sourceBlock)
            ->findCompactBlock(virtualBlock.sourceBlock)))
    throw std::runtime_error("ROM variant body has no recorded source block");
  if (unit.introducedBlockSources.count(virtualBlock.sourceBlock) &&
      (!sourceBlock ||
       !unit.introducedBlockSources.at(virtualBlock.sourceBlock)
            ->findCompactBlock(virtualBlock.sourceBlock)))
    throw std::runtime_error("stable introduced body has no recorded source block");

  view.begin = virtualBlock.instructionBegin;
  view.end = virtualBlock.instructionEnd;
  const auto &instructions = *view.instructions;
  for (size_t i = view.begin; i < view.end; ++i)
    if (instructions[i].second.kind != CPUInstKind::INVALID)
      view.cycles += cpuInstCycles(instructions[i].second.kind, instructions[i].second.addrMode);
  view.fallthrough = virtualBlock.fallthroughEntry;
  if (!view.fallthrough) {
    const CompactAsmBlock *fallBlock =
        state.findCompactBlock(virtualBlock.sourceBlock)->getFallBlock(&state);
    if (fallBlock)
      view.fallthrough = static_cast<uint16_t>(fallBlock->addr());
  }
  return view;
}

static bool validLocalBlock(const CompactAsmBlock &block, Disas &state, uint16_t entry) {
  if (block.invalid() || block.misaligned())
    return false;
  std::vector<std::pair<uint16_t, CPUInst>> instructions;
  for (const auto &instruction : block.instructions(&state))
    instructions.push_back(instruction);
  if (instructions.empty() || instructions.front().first != entry)
    return false;
  return !simpleCInstFallsThrough(instructions.back().second) || block.getFallBlock(&state);
}

static bool introducedBlockIsStable(
    const Disas &base, const std::vector<Disas *> &states, const Disas &source,
    const CompactAsmBlock &sourceBlock, const variant_plan::OpcodeEvidence &evidence,
    const std::set<uint16_t> &dynamicOperands,
    std::map<const Disas *, variant_plan::PlainEntryGuard> &droppedByState) {
  // A state whose byte at the entry is one the recording never executed there
  // has not loaded this code yet (an empty overlay region). It cannot run the
  // block, and entering it anyway fails the fixed-entry opcode check.
  const uint16_t entry = static_cast<uint16_t>(sourceBlock.addr());
  const auto holdsBlock = [&](const Disas &state) {
    // A state holding an opcode here that the recording never executed (while
    // it executed another) is another program's bytes or data. The site tables
    // ignore such states as well: they have no virtual block at the entry.
    const auto executed = evidence.executedOpcodes.find(entry);
    return executed == evidence.executedOpcodes.end() ||
        !variant_plan::hasExecutedValidOpcode(executed->second) ||
        executed->second.count(state.peek(entry)) != 0;
  };
  for (const auto &[pc, instruction] : sourceBlock.instructions(&source))
    for (unsigned offset = 0; offset < instruction.size; ++offset) {
      // A dynamic operand is read at run time, so its value does not change the body.
      if (offset > 0 && dynamicOperands.count(pc))
        continue;
      const uint16_t address = static_cast<uint16_t>(pc + offset);
      const uint8_t expected = source.peek(address);
      const auto expectedWritability = source.memoryWritability(address);
      // A byte the state does not know (unmapped: never recorded, not seeded)
      // does not contradict the source; only a known, different byte does.
      const auto conflicts = [&](const Disas &state) {
        const auto writability = state.memoryWritability(address);
        if (!writability.has_value() && expectedWritability.has_value())
          return false;
        return state.peek(address) != expected || writability != expectedWritability;
      };
      // A conflicting state that does not hold the block is dropped, not a
      // contradiction. Its differing byte goes into the guard (plan A4).
      const auto judge = [&](const Disas &state) {
        if (!conflicts(state))
          return true;
        if (holdsBlock(state))
          return false;
        if (state.peek(address) != expected)
          droppedByState[&state].emplace(address, expected);
        return true;
      };
      if (!judge(base))
        return false;
      for (const Disas *state : states)
        if (!judge(*state))
          return false;
    }
  return true;
}

