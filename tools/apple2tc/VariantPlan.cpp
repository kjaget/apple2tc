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

bool hasUnexecutedEntryOpcode(
    const Disas &state, uint16_t entry, const Instruction &firstInstruction,
    const semantic_body::SharedEvidence &evidence) {
  return isUnexecutedEntryOpcode(
      evidence, entry, firstInstruction.first, state.observedOpcodeByte(entry));
}

bool hasUnexecutedInvalidOpcode(
    const Disas &state, const std::vector<Instruction> &instructions,
    const semantic_body::SharedEvidence &evidence) {
  bool foundInvalid = false;
  for (const auto &[pc, inst] : instructions) {
    if (inst.kind != CPUInstKind::INVALID)
      continue;
    foundInvalid = true;
    if (!isUnexecutedInvalidOpcode(evidence, pc, state.observedOpcodeByte(pc)))
      return false;
  }
  return foundInvalid;
}

std::vector<Instruction> virtualInstructions(
    const Disas &state, const VirtualBlock &virtualBlock) {
  const CompactAsmBlock *sourceBlock = state.findCompactBlock(virtualBlock.sourceBlock);
  if (!sourceBlock)
    throw std::invalid_argument("virtual block has no source compact block");

  std::vector<Instruction> instructions;
  for (const auto &instruction : sourceBlock->instructions(&state))
    instructions.emplace_back(instruction.first, instruction.second);
  if (virtualBlock.instructionBegin > virtualBlock.instructionEnd ||
      virtualBlock.instructionEnd > instructions.size())
    throw std::invalid_argument("virtual block instruction range is invalid");
  return std::vector<Instruction>(
      instructions.begin() + virtualBlock.instructionBegin,
      instructions.begin() + virtualBlock.instructionEnd);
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

  std::set<uint16_t> instructionPCs;
  std::map<std::string, std::vector<size_t>> statesBySource;
  for (size_t stateIndex = 0; stateIndex < stateCode.size(); ++stateIndex) {
    statesBySource[states[stateIndex]->runDataPath()].push_back(stateIndex);
    for (const auto &[pc, inst] : stateCode[stateIndex]) {
      (void)inst;
      instructionPCs.insert(pc);
    }
  }
  for (uint16_t pc : instructionPCs)
    for (const auto &[sourcePath, sourceStates] : statesBySource) {
      (void)sourcePath;
      const CPUInst *referenceInst = nullptr;
      size_t referenceState = 0;
      for (size_t stateIndex : sourceStates) {
        auto inst = stateCode[stateIndex].find(pc);
        if (inst != stateCode[stateIndex].end()) {
          referenceInst = &inst->second;
          referenceState = stateIndex;
          break;
        }
      }
      if (!referenceInst || referenceInst->size <= 1 || dynamicOperands.count(pc))
        continue;
      for (size_t stateIndex : sourceStates) {
        if (stateIndex == referenceState)
          continue;
        auto other = stateCode[stateIndex].find(pc);
        if (other == stateCode[stateIndex].end() ||
            other->second.size != referenceInst->size ||
            other->second.kind != referenceInst->kind ||
            other->second.addrMode != referenceInst->addrMode)
          continue;
        for (unsigned offset = 1; offset < referenceInst->size; ++offset)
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

  return dynamicOperands;
}

StateVirtualBlocks collectVirtualBlocks(
    const std::vector<Disas *> &states, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands) {
  StateVirtualBlocks stateBlocks(states.size());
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
      for (const auto &instruction : block.instructions(&state))
        decodedBlock.instructions.emplace_back(instruction.first, instruction.second);
      for (size_t successor = 0; successor < block.successorCount_; ++successor)
        decodedBlock.successors.push_back(block.successors_[successor]);

      auto virtualBlocks =
          splitVirtualBlock(decodedBlock, variableSites, dynamicOperands, &sharedBlockEntries);
      stateBlocks[stateIndex].insert(
          stateBlocks[stateIndex].end(),
          std::make_move_iterator(virtualBlocks.begin()),
          std::make_move_iterator(virtualBlocks.end()));
    }
  }
  return stateBlocks;
}

BodyInventory internBodies(
    const std::vector<Disas *> &states, const StateVirtualBlocks &virtualBlocks,
    const std::set<uint16_t> &dynamicOperands) {
  if (states.size() != virtualBlocks.size())
    throw std::invalid_argument("virtual block input has mismatched state counts");

  BodyInventory inventory;
  inventory.stateBodyIds.resize(states.size());
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    auto &stateBodyIds = inventory.stateBodyIds[stateIndex];
    stateBodyIds.reserve(virtualBlocks[stateIndex].size());
    for (size_t virtualBlockIndex = 0;
         virtualBlockIndex < virtualBlocks[stateIndex].size(); ++virtualBlockIndex) {
      const auto &virtualBlock = virtualBlocks[stateIndex][virtualBlockIndex];
      const CompactAsmBlock *sourceBlock = states[stateIndex]->findCompactBlock(
          virtualBlock.sourceBlock);
      if (!sourceBlock)
        throw std::invalid_argument("virtual block has no source compact block");

      std::vector<Instruction> instructions;
      for (const auto &instruction : sourceBlock->instructions(states[stateIndex]))
        instructions.emplace_back(instruction.first, instruction.second);
      BodyKey key = makeBodyKey(instructions, virtualBlock, dynamicOperands);
      stateBodyIds.push_back(inventory.intern(
          std::move(key), {stateIndex, virtualBlockIndex}));
    }
  }
  return inventory;
}

SiteTableInventory buildSiteTables(
    const std::vector<Disas *> &states, const StateVirtualBlocks &virtualBlocks,
    const BodyInventory &bodies, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const semantic_body::SharedEvidence &evidence) {
  if (states.size() != virtualBlocks.size() || states.size() != bodies.stateBodyIds.size())
    throw std::invalid_argument("site-table input has mismatched state counts");

  struct Candidate {
    size_t stateIndex;
    int bodyId;
    bool filtered;
  };
  std::map<uint16_t, std::vector<Candidate>> candidatesByEntry;
  std::map<uint16_t, std::set<uint16_t>> sitesByEntry;
  SiteTableInventory inventory;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    if (bodies.stateBodyIds[stateIndex].size() != virtualBlocks[stateIndex].size())
      throw std::invalid_argument("site-table body IDs do not match virtual blocks");
    const Disas &state = *states[stateIndex];
    for (size_t virtualBlockIndex = 0;
         virtualBlockIndex < virtualBlocks[stateIndex].size(); ++virtualBlockIndex) {
      const auto &virtualBlock = virtualBlocks[stateIndex][virtualBlockIndex];
      if (!state.canDecodeCode(virtualBlock.entry))
        continue;
      auto instructions = virtualInstructions(state, virtualBlock);
      const auto sites = sitesIn(instructions, variableSites, dynamicOperands);
      const int bodyId = bodies.stateBodyIds[stateIndex][virtualBlockIndex];
      if (bodyId < 0 || static_cast<size_t>(bodyId) >= bodies.bodySource.size())
        throw std::invalid_argument("site-table references an unknown body ID");

      bool filtered = false;
      if (!instructions.empty())
        filtered = hasUnexecutedEntryOpcode(state, virtualBlock.entry, instructions.front(),
                                             evidence) ||
                   hasUnexecutedInvalidOpcode(state, instructions, evidence);
      if (filtered)
        inventory.filteredUnexecutedEntries.emplace(stateIndex, virtualBlock.entry);

      sitesByEntry[virtualBlock.entry].insert(sites.begin(), sites.end());
      candidatesByEntry[virtualBlock.entry].push_back(
          {stateIndex, bodyId, filtered});
    }
  }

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

  for (const auto &[entry, candidates] : candidatesByEntry) {
    const auto &siteAddresses = sitesByEntry.at(entry);
    std::vector<SiteObservation> observations;
    observations.reserve(candidates.size());
    for (const auto &candidate : candidates) {
      SiteObservation observation;
      const Disas &state = *states.at(candidate.stateIndex);
      for (uint16_t address : siteAddresses)
        observation.bytes.emplace(address, state.peek(address));
      observation.bodyId = candidate.filtered ? kInvalidBody : candidate.bodyId;
      observations.push_back(std::move(observation));
    }
    inventory.entries.emplace(entry, buildEntrySiteTable(siteAddresses, observations));
  }
  return inventory;
}

} // namespace variant_plan
