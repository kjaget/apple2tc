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
      evidence, entry, firstInstruction.first, state.observedOpcodeByte(entry));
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

StateCode collectStateCode(const std::vector<Disas *> &states) {
  StateCode stateCode(states.size());
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    const Disas &state = *states[stateIndex];
    for (auto handle : state.compactBlocks()) {
      const auto &block = state.compactBlock(handle);
      if (!state.canDecodeCode(static_cast<uint16_t>(block.addr())))
        continue;
      for (const auto &[pc, inst] : block.instructions(&state)) {
        const uint32_t instructionEnd = static_cast<uint32_t>(pc) + inst.size;
        if (pc < 0xC100 && instructionEnd > 0xC000)
          throw std::runtime_error(format(
              "Local generation does not support executable code in I/O at $%04X", pc));
        if (instructionEnd > 0x10000)
          throw std::runtime_error(format(
              "Local generation does not support an instruction crossing $FFFF at $%04X", pc));
        auto [it, inserted] = stateCode[stateIndex].emplace(pc, inst);
        if (!inserted &&
            (it->second.kind != inst.kind || it->second.addrMode != inst.addrMode ||
             it->second.size != inst.size))
          throw std::runtime_error(format(
              "Local generation found conflicting instruction decodes at $%04X", pc));
      }
    }
  }
  if (std::all_of(stateCode.begin(), stateCode.end(), [](const auto &code) {
        return code.empty();
      }))
    throw std::runtime_error("Local generation found no code to emit");
  return stateCode;
}

std::set<uint16_t> computeDynamicOperands(const std::vector<Disas *> &states) {
  return computeDynamicOperands(states, collectStateCode(states));
}

std::set<uint16_t> computeDynamicOperands(
    const std::vector<Disas *> &states, const StateCode &stateCode) {
  if (states.size() != stateCode.size())
    throw std::invalid_argument("dynamic operand input has mismatched state counts");

  std::set<uint16_t> dynamicOperands;
  for (size_t stateIndex = 0; stateIndex < stateCode.size(); ++stateIndex)
    for (const auto &[pc, inst] : stateCode[stateIndex]) {
      (void)inst;
      if (pc < 0xC000 && states[stateIndex]->recordedOperandChanged(pc))
        dynamicOperands.insert(pc);
    }

  for (size_t stateIndex = 0; stateIndex < stateCode.size(); ++stateIndex)
    for (const auto &[pc, inst] : stateCode[stateIndex])
      for (unsigned byteIndex = 1; byteIndex < inst.size; ++byteIndex)
        if (states[stateIndex]->checkSelfModified(static_cast<uint16_t>(pc + byteIndex))) {
          dynamicOperands.insert(pc);
          break;
        }

  std::map<std::string, size_t> sourceGroupByPath;
  std::vector<std::vector<size_t>> statesBySource;
  for (size_t stateIndex = 0; stateIndex < stateCode.size(); ++stateIndex) {
    const std::string &sourcePath = states[stateIndex]->runDataPath();
    auto group = sourceGroupByPath.find(sourcePath);
    size_t groupIndex;
    if (group == sourceGroupByPath.end()) {
      groupIndex = statesBySource.size();
      sourceGroupByPath.emplace(sourcePath, groupIndex);
      statesBySource.emplace_back();
    } else {
      groupIndex = group->second;
    }
    statesBySource[groupIndex].push_back(stateIndex);
  }
  for (const auto &sourceStates : statesBySource) {
    std::map<uint16_t, size_t> referenceStates;
    for (size_t stateIndex : sourceStates)
      for (const auto &[pc, inst] : stateCode[stateIndex]) {
      (void)inst;
      referenceStates.try_emplace(pc, stateIndex);
      }
    for (const auto &[pc, referenceState] : referenceStates) {
      const CPUInst &referenceInst = stateCode[referenceState].at(pc);
      if (referenceInst.size <= 1 || dynamicOperands.count(pc))
        continue;
      for (size_t stateIndex : sourceStates) {
        if (stateIndex == referenceState)
          continue;
        auto other = stateCode[stateIndex].find(pc);
        if (other == stateCode[stateIndex].end() ||
            other->second.size != referenceInst.size ||
            other->second.kind != referenceInst.kind ||
            other->second.addrMode != referenceInst.addrMode)
          continue;
        for (unsigned offset = 1; offset < referenceInst.size; ++offset)
          if (states[referenceState]->peek(static_cast<uint16_t>(pc + offset)) !=
              states[stateIndex]->peek(static_cast<uint16_t>(pc + offset))) {
            dynamicOperands.insert(pc);
            break;
          }
        if (dynamicOperands.count(pc))
          break;
      }
      if (dynamicOperands.count(pc))
        break;
    }
  }

  return dynamicOperands;
}

Planner collectVirtualBlocks(
    const std::vector<Disas *> &states, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands) {
  Planner planner;
  planner.virtualBlocks.resize(states.size());
  std::set<uint16_t> sharedBlockEntries;
  for (const Disas *state : states)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (state->canDecodeCode(entry))
        sharedBlockEntries.insert(entry);
    }

  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    const Disas &state = *states[stateIndex];
    for (auto handle : state.compactBlocks()) {
      const auto &block = state.compactBlock(handle);
      if (!state.canDecodeCode(static_cast<uint16_t>(block.addr())))
        continue;

      BlockInstructions decodedBlock{
          static_cast<uint16_t>(block.addr()), {}, {}, block.misaligned(), block.invalid()};
      const auto &borrowedInstructions = block.instructions(&state);
      for (const auto &instruction : borrowedInstructions)
        decodedBlock.instructions.emplace_back(instruction.first, instruction.second);
      for (size_t successor = 0; successor < block.successorCount_; ++successor)
        decodedBlock.successors.push_back(block.successors_[successor]);

      const std::vector<Instruction> *borrowed =
          &borrowedInstructions;
      addBorrowedSourceBlock(
          planner, stateIndex, std::move(decodedBlock),
          borrowed, variableSites, dynamicOperands,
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
          planner.sourceInstructions(stateIndex, virtualBlock.sourceBlock);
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
        if (filtered)
          inventory.filteredUnexecutedEntries.emplace(stateIndex, virtualBlock.entry);

        visit(stateIndex, virtualBlock.entry, instructionRange, bodyId, filtered);
      }
    }
  };

  // Pass 1: the site union for each entry. Tuples cannot be formed until it is complete.
  std::map<uint16_t, std::set<uint16_t>> sitesByEntry;
  visitObservations([&](size_t, uint16_t entry, const auto &instructionRange, int, bool filtered) {
    if (filtered)
      return;
    const auto sites =
        sitesIn(instructionRange.first, instructionRange.second, variableSites, dynamicOperands);
    sitesByEntry[entry].insert(sites.begin(), sites.end());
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

  // Pass 2: insert each observation into its entry's ordered tuple map. Exact
  // duplicates are discarded; a differing body for the same tuple makes the
  // entry unsupported, exactly as the full-tuple conflict check in
  // buildEntrySiteTable does.
  std::map<uint16_t, std::vector<uint16_t>> siteAddressesByEntry;
  for (const auto &[entry, siteAddressSet] : sitesByEntry)
    siteAddressesByEntry.emplace(
        entry, std::vector<uint16_t>(siteAddressSet.begin(), siteAddressSet.end()));
  std::map<uint16_t, std::map<std::vector<uint8_t>, int>> rowsByEntry;
  std::set<uint16_t> conflictingEntries;
  visitObservations([&](size_t stateIndex, uint16_t entry, const auto &, int bodyId,
                        bool filtered) {
    if (filtered || conflictingEntries.count(entry))
      return;
    ++inventory.candidateObservations;
    const Disas &state = *states.at(stateIndex);
    const auto &siteAddresses = siteAddressesByEntry.at(entry);
    std::vector<uint8_t> tuple;
    tuple.reserve(siteAddresses.size());
    for (uint16_t address : siteAddresses)
      tuple.push_back(state.peek(address));
    auto [row, inserted] = rowsByEntry[entry].emplace(std::move(tuple), bodyId);
    if (!inserted) {
      if (row->second == bodyId)
        ++inventory.duplicateObservations;
      else
        conflictingEntries.insert(entry);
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

} // namespace variant_plan
