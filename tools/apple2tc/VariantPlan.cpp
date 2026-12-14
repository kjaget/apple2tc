/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "VariantPlan.h"

#include "Disas.h"

#include "apple2tc/support.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <stdexcept>

namespace variant_plan {

namespace {

bool hasUnexecutedInvalidEntryOpcode(
    const Disas &state, uint16_t entry, const Instruction &firstInstruction,
    const OpcodeEvidence &evidence) {
  return isUnexecutedInvalidEntryOpcode(
             evidence, entry, firstInstruction.first, state.observedOpcodeByte(entry)) ||
      (firstInstruction.first == entry &&
       isUnexecutedUnmappedEntryOpcode(
           evidence, entry, state.memoryWritability(entry).has_value(),
           state.observedOpcodeByte(entry)));
}

/// True if some byte of the block is unmapped in the state: never recorded and
/// not seeded. The state holds only a fragment of the code (an overlay region
/// that is still empty), so its body is truncated by unknown bytes.
template <typename Iterator>
bool hasUnmappedByte(const Disas &state, Iterator begin, Iterator end) {
  for (auto instruction = begin; instruction != end; ++instruction)
    for (unsigned offset = 0; offset < instruction->second.size; ++offset)
      if (!state.memoryWritability(static_cast<uint16_t>(instruction->first + offset)).has_value())
        return true;
  return false;
}

template <typename Iterator>
bool hasUnexecutedInvalidOpcode(
    const Disas &state, Iterator begin, Iterator end,
    const OpcodeEvidence &evidence) {
  bool foundInvalid = false;
  for (auto instruction = begin; instruction != end; ++instruction) {
    const auto &[pc, inst] = *instruction;
    if (inst.kind != CPUInstKind::INVALID)
      continue;
    foundInvalid = true;
    if (!isUnexecutedInvalidOpcode(evidence, pc, state.observedOpcodeByte(pc)))
      return false;
  }
  return foundInvalid;
}

} // namespace

std::set<uint16_t> computeDynamicOperands(
    const std::vector<Disas *> &states, DynamicOperandStats *stats) {
  std::set<uint16_t> dynamicOperands;
  if (stats)
    *stats = {};

  struct OperandShapeRecord {
    size_t sourceId;
    CPUInstKind kind;
    CPUAddrMode addrMode;
    uint8_t size;
    uint8_t operandBytes[2]{};
    bool differs = false;
  };
  struct OperandCandidate {
    uint16_t pc;
    std::vector<OperandShapeRecord> shapes;
  };

  constexpr uint32_t kEmptyCandidate = std::numeric_limits<uint32_t>::max();
  std::array<uint32_t, 0x10000> pcIndex{};
  pcIndex.fill(kEmptyCandidate);
  std::vector<OperandCandidate> candidates;
  candidates.reserve(1024);

  std::array<uint32_t, 0x10000> stateStamp{};
  stateStamp.fill(0);
  std::array<CPUInst, 0x10000> stateInstruction{};

  std::map<std::string, size_t> sourceIds;
  std::vector<size_t> stateSourceIds(states.size());
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    const std::string &sourcePath = states[stateIndex]->runDataPath();
    const auto [source, inserted] = sourceIds.try_emplace(sourcePath, sourceIds.size());
    stateSourceIds[stateIndex] = source->second;
  }

  bool foundCode = false;
  uint64_t instructionVisits = 0;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    const Disas &state = *states[stateIndex];
    const uint32_t stamp = static_cast<uint32_t>(stateIndex + 1);
    for (auto handle : state.compactBlocks()) {
      const auto &block = state.compactBlock(handle);
      if (!state.canDecodeCode(static_cast<uint16_t>(block.addr())))
        continue;
      for (const auto &[pc, inst] : block.instructions(&state)) {
        ++instructionVisits;
        foundCode = true;
        const uint32_t instructionEnd = static_cast<uint32_t>(pc) + inst.size;
        if (pc < 0xC100 && instructionEnd > 0xC000)
          throw std::runtime_error(format(
              "Local generation does not support executable code in I/O at $%04X", pc));
        if (instructionEnd > 0x10000)
          throw std::runtime_error(format(
              "Local generation does not support an instruction crossing $FFFF at $%04X", pc));

        if (stateStamp[pc] == stamp) {
          const CPUInst &existing = stateInstruction[pc];
          if (existing.kind != inst.kind || existing.addrMode != inst.addrMode ||
              existing.size != inst.size)
            throw std::runtime_error(format(
                "Local generation found conflicting instruction decodes at $%04X", pc));
        } else {
          stateStamp[pc] = stamp;
          stateInstruction[pc] = inst;
        }

        if (pc < 0xC000 && state.operandChanged(pc, false))
          dynamicOperands.insert(pc);
        if (inst.size <= 1)
          continue;

        for (unsigned byteIndex = 1; byteIndex < inst.size; ++byteIndex)
          if (state.checkSelfModified(static_cast<uint16_t>(pc + byteIndex))) {
            dynamicOperands.insert(pc);
            break;
          }

        uint32_t candidateIndex = pcIndex[pc];
        if (candidateIndex == kEmptyCandidate) {
          candidateIndex = static_cast<uint32_t>(candidates.size());
          candidates.push_back({pc, {}});
          pcIndex[pc] = candidateIndex;
        }
        OperandCandidate &candidate = candidates[candidateIndex];
        OperandShapeRecord *shape = nullptr;
        for (auto &record : candidate.shapes)
          if (record.sourceId == stateSourceIds[stateIndex] &&
              record.kind == inst.kind && record.addrMode == inst.addrMode &&
              record.size == inst.size) {
            shape = &record;
            break;
          }
        if (!shape) {
          OperandShapeRecord record;
          record.sourceId = stateSourceIds[stateIndex];
          record.kind = inst.kind;
          record.addrMode = inst.addrMode;
          record.size = inst.size;
          for (unsigned byteIndex = 1; byteIndex < inst.size; ++byteIndex)
            record.operandBytes[byteIndex - 1] =
                state.peek(static_cast<uint16_t>(pc + byteIndex));
          candidate.shapes.push_back(record);
          continue;
        }
        for (unsigned byteIndex = 1; byteIndex < inst.size; ++byteIndex) {
          const uint8_t observed =
              state.peek(static_cast<uint16_t>(pc + byteIndex));
          if (shape->operandBytes[byteIndex - 1] != observed) {
            shape->differs = true;
            dynamicOperands.insert(pc);
            break;
          }
        }
      }
    }
  }
  if (!foundCode)
    throw std::runtime_error("Local generation found no code to emit");

  if (stats) {
    stats->candidatePcs = candidates.size();
    stats->instructionVisits = instructionVisits;
    for (const auto &candidate : candidates)
      stats->shapeRecords += candidate.shapes.size();
  }
  return dynamicOperands;
}

Planner collectVirtualBlocks(
    const std::vector<Disas *> &states, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const std::function<bool(uint16_t)> &ownsSourceBlock,
    const std::function<bool(uint16_t)> &isSplitEntry) {
  Planner planner;
  planner.virtualBlocks.resize(states.size());
  planner.stateSourceSlots.resize(states.size());
  std::set<uint16_t> sharedBlockEntries;
  for (const Disas *state : states)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      const bool owned = !ownsSourceBlock || ownsSourceBlock(entry);
      if (!owned && !(isSplitEntry && isSplitEntry(entry)))
        continue;
      if (state->canDecodeCode(entry))
        sharedBlockEntries.insert(entry);
    }

  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    const Disas &state = *states[stateIndex];
    for (auto handle : state.compactBlocks()) {
      const auto &block = state.compactBlock(handle);
      if (!state.canDecodeCode(static_cast<uint16_t>(block.addr())))
        continue;
      if (ownsSourceBlock && !ownsSourceBlock(static_cast<uint16_t>(block.addr())))
        continue;

      const auto &borrowedInstructions = block.instructions(&state);
      BorrowedBlockInstructions blockView{
          static_cast<uint16_t>(block.addr()),
          borrowedInstructions,
          {},
          block.successorCount_,
          block.misaligned(),
          block.invalid(),
      };
      for (size_t successor = 0; successor < block.successorCount_; ++successor)
        blockView.successors[successor] = block.successors_[successor];
      addBorrowedBlockView(
          planner, stateIndex, blockView, variableSites, dynamicOperands,
          &sharedBlockEntries);
    }
  }
  return planner;
}

BodyInventory internBodies(
    const std::vector<Disas *> &states, const Planner &planner,
    const std::set<uint16_t> &dynamicOperands) {
  if (states.size() != planner.virtualBlocks.size())
    throw std::invalid_argument("virtual block input has mismatched state counts");

  BodyInventory inventory;
  inventory.stateBodyIds.resize(states.size());
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    auto &stateBodyIds = inventory.stateBodyIds[stateIndex];
    stateBodyIds.reserve(planner.virtualBlocks[stateIndex].size());
    for (size_t virtualBlockIndex = 0;
         virtualBlockIndex < planner.virtualBlocks[stateIndex].size(); ++virtualBlockIndex) {
      const auto &virtualBlock = planner.virtualBlocks[stateIndex][virtualBlockIndex];
      const auto &instructions =
          planner.sourceInstructions(stateIndex, virtualBlock.sourceSlot);
      BodyKey key = makeBodyKey(instructions, virtualBlock, dynamicOperands);
      stateBodyIds.push_back(inventory.intern(
          std::move(key), {stateIndex, virtualBlockIndex}));
    }
  }
  return inventory;
}

SiteTableInventory buildSiteTables(
    const std::vector<Disas *> &states, const Planner &planner,
    const BodyInventory &bodies, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const OpcodeEvidence &evidence) {
  if (states.size() != planner.virtualBlocks.size() ||
      states.size() != bodies.stateBodyIds.size())
    throw std::invalid_argument("site-table input has mismatched state counts");

  SiteTableInventory inventory;
  // Visits each supported virtual block. Both passes use this so filtering and
  // body IDs are classified identically.
  // Entries that some state holds completely. Observations from a state that
  // knows only part of such a block are dropped (see hasUnmappedByte).
  std::set<uint16_t> fullyMappedEntries;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex)
    for (const auto &virtualBlock : planner.virtualBlocks[stateIndex]) {
      if (!states[stateIndex]->canDecodeCode(virtualBlock.entry))
        continue;
      const auto range = planner.instructionRange(stateIndex, virtualBlock);
      if (!hasUnmappedByte(*states[stateIndex], range.first, range.second))
        fullyMappedEntries.insert(virtualBlock.entry);
    }
  // A source block decoded from a misaligned start (AAB9 inside AAB8's code)
  // or from unloaded bytes can contain an entry that another block decodes
  // validly. Its invalid body must not compete with the valid one.
  std::set<uint16_t> validEntries;
  std::set<std::pair<size_t, uint16_t>> validStateEntries;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex)
    for (const auto &virtualBlock : planner.virtualBlocks[stateIndex])
      if (!virtualBlock.invalid) {
        validEntries.insert(virtualBlock.entry);
        validStateEntries.emplace(stateIndex, virtualBlock.entry);
      }
  const auto visitObservations = [&](auto &&visit) {
    for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
      if (bodies.stateBodyIds[stateIndex].size() !=
          planner.virtualBlocks[stateIndex].size())
        throw std::invalid_argument("site-table body IDs do not match virtual blocks");
      const Disas &state = *states[stateIndex];
      for (size_t virtualBlockIndex = 0;
           virtualBlockIndex < planner.virtualBlocks[stateIndex].size(); ++virtualBlockIndex) {
        const auto &virtualBlock = planner.virtualBlocks[stateIndex][virtualBlockIndex];
        if (!state.canDecodeCode(virtualBlock.entry))
          continue;
        const auto instructionRange = planner.instructionRange(stateIndex, virtualBlock);
        const int bodyId = bodies.stateBodyIds[stateIndex][virtualBlockIndex];
        if (bodyId < 0 || static_cast<size_t>(bodyId) >= bodies.bodySource.size())
          throw std::invalid_argument("site-table references an unknown body ID");

        bool filtered = false;
        if (instructionRange.first != instructionRange.second)
          filtered = hasUnexecutedInvalidEntryOpcode(
                         state, virtualBlock.entry, *instructionRange.first, evidence) ||
              hasUnexecutedInvalidOpcode(
                  state, instructionRange.first, instructionRange.second, evidence);
        if (!filtered && virtualBlock.invalid && validEntries.count(virtualBlock.entry)) {
          // A lone BRK reads as an invalid block but is a real opcode (it can be
          // the other version of a patched stub); only drop a block that decodes
          // an invalid instruction, or one the same state also decodes validly.
          const bool decodesInvalid = std::any_of(
              instructionRange.first, instructionRange.second,
              [](const auto &entry) { return entry.second.kind == CPUInstKind::INVALID; });
          if (decodesInvalid || validStateEntries.count({stateIndex, virtualBlock.entry}))
            filtered = true;
        }
        if (!filtered && fullyMappedEntries.count(virtualBlock.entry) &&
            hasUnmappedByte(state, instructionRange.first, instructionRange.second)) {
          // Only a fragment seeded from executed instructions: its entry opcode
          // was executed. An opcode the recording never executed here is a
          // different version of the code, not a fragment.
          const auto executed = evidence.executedOpcodes.find(virtualBlock.entry);
          if (executed != evidence.executedOpcodes.end() &&
              executed->second.count(state.peek(virtualBlock.entry)))
            filtered = true;
        }
        if (filtered)
          inventory.filteredUnexecutedEntries.emplace(stateIndex, virtualBlock.entry);

        visit(stateIndex, virtualBlock.entry, instructionRange, bodyId, filtered);
      }
    }
  };

  // Pass 1: the site union for each entry. Tuples cannot be formed until it is complete.
  // Guards (plan A4) need the first kept observation of each entry and every dropped one.
  struct Observed {
    size_t stateIndex;
    std::set<uint16_t> addresses;
  };
  std::map<uint16_t, std::set<uint16_t>> sitesByEntry;
  std::map<uint16_t, Observed> keptByEntry;
  std::map<uint16_t, std::vector<Observed>> droppedByEntry;
  visitObservations([&](size_t stateIndex, uint16_t entry, const auto &instructionRange, int,
                        bool filtered) {
    auto addresses = plainEntryAddresses(instructionRange.first, instructionRange.second,
                                         dynamicOperands);
    if (filtered) {
      droppedByEntry[entry].push_back({stateIndex, std::move(addresses)});
      return;
    }
    const auto sites =
        sitesIn(instructionRange.first, instructionRange.second, variableSites, dynamicOperands);
    sitesByEntry[entry].insert(sites.begin(), sites.end());
    keptByEntry.emplace(entry, Observed{stateIndex, std::move(addresses)});
  });

  std::set<uint16_t> filteredEntries;
  for (const auto &[stateIndex, entry] : inventory.filteredUnexecutedEntries) {
    (void)stateIndex;
    filteredEntries.insert(entry);
  }
  for (uint16_t entry : filteredEntries)
    fprintf(stderr,
            "Filtered unexecuted body at $%04X because a supported entry opcode was observed "
            "instead\n",
            entry);
  // A filtered observation is a state the planner dropped. If its entry becomes a
  // plain body, the entry must check the bytes where the dropped state differs
  // from the kept one at run time (plan A4).
  for (const auto &[entry, dropped] : droppedByEntry) {
    const auto kept = keptByEntry.find(entry);
    if (kept == keptByEntry.end())
      continue;
    auto &variants = inventory.droppedVariants[entry];
    for (const Observed &observation : dropped) {
      auto addresses = kept->second.addresses;
      addresses.insert(observation.addresses.begin(), observation.addresses.end());
      PlainEntryGuard variant;
      addDroppedDifferences(variant, *states.at(kept->second.stateIndex),
                            *states.at(observation.stateIndex), addresses);
      variants.push_back(std::move(variant));
    }
    PlainEntryGuard guard = hittingSetGuard(variants);
    if (!guard.empty())
      inventory.guardedPlainEntries[entry] = std::move(guard);
  }

  // Pass 2: insert each observation into its entry's ordered tuple map. Exact
  // duplicates are discarded; a differing body for the same tuple makes the
  // entry unsupported, exactly as the full-tuple conflict check in
  // buildEntrySiteTable does.
  std::map<uint16_t, std::vector<uint16_t>> siteAddressesByEntry;
  for (const auto &[entry, siteAddressSet] : sitesByEntry)
    siteAddressesByEntry.emplace(
        entry, std::vector<uint16_t>(siteAddressSet.begin(), siteAddressSet.end()));
  std::map<uint16_t, std::map<std::vector<uint8_t>, int>> rowsByEntry;
  struct CachedRowCandidate {
    std::vector<uint8_t> tuple;
    int bodyId;
  };
  std::map<uint16_t,
           std::unordered_map<uint64_t, std::vector<CachedRowCandidate>>>
      rowBucketsByEntry;
  std::set<uint16_t> conflictingEntries;
  visitObservations([&](size_t stateIndex, uint16_t entry, const auto &, int bodyId,
                        bool filtered) {
    if (filtered || conflictingEntries.count(entry))
      return;
    const Disas &state = *states.at(stateIndex);
    const auto &siteAddresses = siteAddressesByEntry.at(entry);
    uint64_t hash = 14695981039346656037ULL;
    for (uint16_t address : siteAddresses) {
      hash ^= state.peek(address);
      hash *= 1099511628211ULL;
    }
    auto &bucket = rowBucketsByEntry[entry][hash];
    CachedRowCandidate *exact = nullptr;
    for (auto &candidate : bucket) {
      if (candidate.tuple.size() != siteAddresses.size())
        continue;
      bool matches = true;
      for (size_t site = 0; site < siteAddresses.size(); ++site)
        if (candidate.tuple[site] != state.peek(siteAddresses[site])) {
          matches = false;
          break;
        }
      if (matches) {
        exact = &candidate;
        break;
      }
    }
    if (exact) {
      if (exact->bodyId == bodyId)
        ++inventory.duplicateObservations;
      else
        conflictingEntries.insert(entry);
      return;
    }

    std::vector<uint8_t> tuple;
    tuple.reserve(siteAddresses.size());
    for (uint16_t address : siteAddresses)
      tuple.push_back(state.peek(address));
    auto [row, inserted] = rowsByEntry[entry].emplace(tuple, bodyId);
    if (inserted) {
      ++inventory.candidateObservations;
      bucket.push_back({std::move(tuple), bodyId});
    } else if (row->second != bodyId) {
      conflictingEntries.insert(entry);
    } else {
      ++inventory.duplicateObservations;
    }
  });

  for (const auto &[entry, siteAddresses] : siteAddressesByEntry) {
    if (conflictingEntries.count(entry)) {
      EntrySiteTable unsupported;
      unsupported.unsupportedReason = "site bytes do not distinguish bodies";
      inventory.entries.emplace(entry, std::move(unsupported));
      continue;
    }
    const auto &rows = rowsByEntry.at(entry);
    if (siteAddresses.size() != 0 &&
        rows.size() > std::numeric_limits<size_t>::max() / siteAddresses.size())
      throw std::length_error("site observations are too large");
    SiteObservations observations;
    observations.bodyIds.reserve(rows.size());
    observations.bytes.reserve(rows.size() * siteAddresses.size());
    for (const auto &[tuple, bodyId] : rows) {
      observations.bodyIds.push_back(bodyId);
      observations.bytes.insert(observations.bytes.end(), tuple.begin(), tuple.end());
    }
    inventory.entries.emplace(entry, buildEntrySiteTable(siteAddresses, observations));
  }
  for (const auto &[entry, table] : inventory.entries) {
    (void)entry;
    if (table.kind == SiteTableKind::Table)
      inventory.finalRows += table.rows.size();
    else if (table.kind == SiteTableKind::Plain)
      ++inventory.finalRows;
  }
  return inventory;
}

OpcodeEvidence collectOpcodeEvidence(
    const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes) {
  std::map<std::string, const RuntimeData *> runDataBySource;
  for (const Disas *state : states) {
    if (runDataBySource.count(state->runDataPath()))
      continue;
    if (!state->getRunData())
      throw std::runtime_error("Instruction evidence was not loaded for " + state->runDataPath());
    runDataBySource.emplace(state->runDataPath(), state->getRunData());
  }

  OpcodeEvidence evidence;
  std::map<uint16_t, std::set<uint8_t>> opcodeValues;
  for (const auto &[sourcePath, runData] : runDataBySource)
    for (const auto &[pc, values] : runData->instructionEvidence.opcodes) {
      opcodeValues[pc].insert(values.begin(), values.end());
      evidence.executedOpcodes[pc].insert(values.begin(), values.end());
    }
  for (const auto &[sourcePath, runData] : runDataBySource)
    if (runData->firstInstructions)
      for (const auto &[pc, instruction] : *runData->firstInstructions) {
        opcodeValues[pc].insert(instruction.bytes.d[0]);
        evidence.executedOpcodes[pc].insert(instruction.bytes.d[0]);
      }
  for (const Disas *state : states) {
    auto addBlockOpcodes = [&](const auto &block) {
      const uint16_t blockAddress = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(blockAddress))
        return;
      for (const auto &[pc, inst] : block.instructions(state)) {
        (void)inst;
        if (state->memoryWritability(pc).has_value())
          opcodeValues[pc].insert(state->peek(pc));
      }
    };
    if (!state->compactBlocks().empty()) {
      for (auto handle : state->compactBlocks())
        addBlockOpcodes(state->compactBlock(handle));
    } else {
      for (const auto &[blockAddress, block] : state->asmBlocks()) {
        (void)blockAddress;
        addBlockOpcodes(block);
      }
    }
  }
  for (auto &[pc, values] : opcodeValues) {
    const size_t offset = (size_t)pc - initialAddress;
    if (pc >= initialAddress && offset < initialBytes.size())
      values.insert(initialBytes[offset]);
  }
  for (const auto &[sourcePath, runData] : runDataBySource)
    for (const auto &generation : runData->generations)
      for (const auto &segment : generation.code)
        for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
          const uint16_t address = (uint16_t)(segment.addr + offset);
          auto it = opcodeValues.find(address);
          if (it != opcodeValues.end())
            it->second.insert(segment.bytes[offset]);
        }
  for (auto &[pc, values] : opcodeValues)
    if (values.size() > 1)
      evidence.changedOpcodes.emplace(pc, std::move(values));
  return evidence;
}

OpcodeEvidence collectOpcodeEvidence(
    const std::vector<Disas *> &states,
    const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence,
    uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes) {
  if (streamedOpcodeEvidence.empty())
    return collectOpcodeEvidence(states, initialAddress, initialBytes);

  std::map<std::string, const RuntimeData *> runDataBySource;
  for (const Disas *state : states) {
    if (runDataBySource.count(state->runDataPath()))
      continue;
    if (!state->getRunData())
      throw std::runtime_error("Instruction evidence not loaded for " + state->runDataPath());
    runDataBySource.emplace(state->runDataPath(), state->getRunData());
  }

  OpcodeEvidence evidence;
  std::map<uint16_t, std::set<uint8_t>> opcodeValues = streamedOpcodeEvidence;
  for (const auto &[sourcePath, runData] : runDataBySource) {
    (void)sourcePath;
    for (const auto &[pc, values] : runData->instructionEvidence.opcodes) {
      opcodeValues[pc].insert(values.begin(), values.end());
      evidence.executedOpcodes[pc].insert(values.begin(), values.end());
    }
    if (runData->firstInstructions)
      for (const auto &[pc, instruction] : *runData->firstInstructions) {
        opcodeValues[pc].insert(instruction.bytes.d[0]);
        evidence.executedOpcodes[pc].insert(instruction.bytes.d[0]);
      }
  }
  for (auto &[pc, values] : opcodeValues) {
    const size_t offset = static_cast<size_t>(pc) - initialAddress;
    if (pc >= initialAddress && offset < initialBytes.size())
      values.insert(initialBytes[offset]);
  }
  for (const auto &[sourcePath, runData] : runDataBySource) {
    (void)sourcePath;
    for (const auto &generation : runData->generations)
      for (const auto &segment : generation.code)
        for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
          const uint16_t address = static_cast<uint16_t>(segment.addr + offset);
          auto it = opcodeValues.find(address);
          if (it != opcodeValues.end())
            it->second.insert(segment.bytes[offset]);
        }
  }
  for (auto &[pc, values] : opcodeValues)
    if (values.size() > 1)
      evidence.changedOpcodes.emplace(pc, std::move(values));
  return evidence;
}

} // namespace variant_plan
