/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "SemanticBody.h"
#include "Disas.h"

#include "nlohmann/json.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>

using json = nlohmann::json;

semantic_body::Inventory SemanticInventoryBuilder::build(
    const std::vector<Disas *> &states,
    const semantic_body::SharedEvidence &sharedEvidence,
    const std::vector<size_t> &representativeStates,
    const std::set<uint16_t> &resumePCs,
    const std::set<uint16_t> *entryFilter,
    bool includeOverlappingContinuations,
    const std::vector<std::vector<size_t>> *representativeAliases) {
  using namespace semantic_body;
  Inventory inventory;
  std::map<std::string, size_t> sourcePathIndices;
  std::vector<size_t> stateSourcePathIndices;
  stateSourcePathIndices.reserve(states.size());
  for (const Disas *state : states) {
    auto [sourcePath, inserted] =
        sourcePathIndices.emplace(state->runDataPath_, inventory.evidenceSourcePaths.size());
    if (inserted)
      inventory.evidenceSourcePaths.push_back(state->runDataPath_);
    stateSourcePathIndices.push_back(sourcePath->second);
  }
  inventory.materializedStates.reserve(states.size());
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex) {
    const Disas &state = *states[stateIndex];
    inventory.materializedStates.push_back(
        {stateIndex, state.generationIndex_, state.runDataPath_, state.generationAliases_});
  }
  std::map<std::string, const RuntimeData::InstructionEvidence *> instructionEvidenceBySource;
  for (const Disas *state : states)
    if (!instructionEvidenceBySource.count(state->runDataPath_)) {
      if (!state->getRunData())
        throw std::runtime_error("Instruction evidence was not loaded for " + state->runDataPath_);
      instructionEvidenceBySource.emplace(
          state->runDataPath_, &state->getRunData()->instructionEvidence);
    }

  inventory.changedOpcodes = sharedEvidence.changedOpcodes;
  inventory.executedOpcodes = sharedEvidence.executedOpcodes;
  for (size_t stateIndex : representativeStates) {
    const Disas &state = *states.at(stateIndex);
    Candidate candidate{stateIndex, state.generationIndex_, state.runDataPath_, {},
                        {}};
    if (representativeAliases) {
      const size_t candidateIndex = inventory.candidates.size();
      if (candidateIndex >= representativeAliases->size())
        throw std::runtime_error("Invalid representative source provenance");
      for (size_t alias : representativeAliases->at(candidateIndex)) {
        const std::string &sourcePath = states.at(alias)->runDataPath_;
        if (std::find(candidate.sourceFiles.begin(), candidate.sourceFiles.end(), sourcePath) ==
            candidate.sourceFiles.end())
          candidate.sourceFiles.push_back(sourcePath);
      }
      std::sort(candidate.sourceFiles.begin(), candidate.sourceFiles.end());
    } else {
      candidate.sourceFiles.push_back(state.runDataPath_);
    }
    const auto &dynamicOperands =
        instructionEvidenceBySource.at(state.runDataPath_)->dynamicOperands;
    auto addBlockEntries = [&](uint16_t blockAddress, const auto &block) {
      if (!state.canDecodeCode((uint16_t)blockAddress))
        return;
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block.instructions(&state))
        instructions.push_back(instruction);
      for (size_t first = 0; first < instructions.size(); ++first) {
        const uint16_t entryPC = instructions[first].first;
        if (first && (!resumePCs.count(entryPC) ||
                      (!includeOverlappingContinuations &&
                       (state.findCompactBlock(entryPC) || state.cfindAsmBlockAt(entryPC)))))
          continue;
        if (entryFilter && !entryFilter->count(entryPC))
          continue;
        BodyDescriptor body{
            {}, {},
            {entryPC, (uint16_t)blockAddress, first ? EntryKind::Continuation : EntryKind::Block,
             0, first == 0, block.misaligned(), block.invalid(), {}},
            {state.languageCard_, {}}};
        std::vector<ByteEvidence> evidence;
        for (size_t i = first; i < instructions.size(); ++i) {
          const auto &[pc, inst] = instructions[i];
          auto observed = state.observedCode_.find(pc);
          const ThreeBytes bytes =
              observed == state.observedCode_.end() ? state.peek3(pc) : observed->second;
          body.opcodes.instructions.push_back({pc, bytes.d[0], inst.kind, inst.addrMode, inst.size});
          if (!inst.isInvalid())
            body.entry.baseCycles += cpuInstCycles(inst.kind, inst.addrMode);
          const auto *runData = state.getRunData();
          const ObservedInstruction *firstInstruction = nullptr;
          if (runData && runData->firstInstructions) {
            auto it = runData->firstInstructions->find(pc);
            if (it != runData->firstInstructions->end())
              firstInstruction = &it->second;
          }
          for (unsigned offset = 0; offset < inst.size; ++offset) {
            const uint16_t address = (uint16_t)(pc + offset);
            auto range = state.findMemRange(address);
            const MemoryKind mapping = address >= 0xC000 && address < 0xC100
                                           ? MemoryKind::IO
                                           : range == state.memRanges_.end()
                                                 ? MemoryKind::Unmapped
                                                 : range->writable ? MemoryKind::Writable
                                                                   : MemoryKind::ReadOnly;
            body.context.bytes.push_back({address, mapping});
            EvidenceSource source;
            std::optional<size_t> generation;
            if (observed != state.observedCode_.end()) {
              source = EvidenceSource::FirstExecution;
            } else if (address < state.generationByteProvenance_.size() &&
                       state.generationByteProvenance_[address] >= 2) {
              source = EvidenceSource::SavedSegment;
              generation = state.generationByteProvenance_[address] - 2;
            } else if (address < state.generationByteProvenance_.size() &&
                       state.generationByteProvenance_[address] == 1) {
              source = EvidenceSource::FirstExecution;
            } else {
              source = mapping == MemoryKind::Unmapped ? EvidenceSource::Unknown
                                                       : EvidenceSource::InitialImage;
            }
            evidence.push_back({pc, (uint8_t)offset, address, bytes.d[offset], source,
                                generation, mapping,
                                address < 0xC000 ? Mutability::Writable
                                                 : Mutability::Uncertain,
                                offset == 0 && firstInstruction &&
                                    firstInstruction->bytes.d[0] == bytes.d[0],
                                stateSourcePathIndices[stateIndex]});
            if (offset) {
              OperandKind kind = OperandKind::Unknown;
              uint8_t value = bytes.d[offset];
              if (firstInstruction && firstInstruction->bytes.d[0] == bytes.d[0]) {
                auto dynamic = dynamicOperands.find(pc);
                if (dynamic != dynamicOperands.end() && dynamic->second[offset]) {
                  kind = OperandKind::Dynamic;
                } else if (!firstInstruction->operandChanged &&
                           firstInstruction->bytes.d[offset] == bytes.d[offset]) {
                  kind = OperandKind::Constant;
                  value = firstInstruction->bytes.d[offset];
                }
              }
              body.operands.push_back({pc, (uint8_t)offset, kind, value});
            }
          }
        }

        const auto &[tailPC, tail] = instructions.back();
        if (const auto *fall = block.getFallBlock(&state))
          body.entry.edges.push_back({EdgeKind::FallThrough, (uint16_t)fall->addr()});
        if (tail.kind == CPUInstKind::RTS || tail.kind == CPUInstKind::RTI) {
          body.entry.edges.push_back({EdgeKind::Return, std::nullopt});
        } else if (tail.kind == CPUInstKind::BRK) {
          body.entry.edges.push_back({EdgeKind::Indirect, std::nullopt});
        } else if (tail.kind == CPUInstKind::JMP || tail.kind == CPUInstKind::JSR ||
                   tail.addrMode == CPUAddrMode::Rel) {
          const EdgeKind kind = tail.kind == CPUInstKind::JSR ? EdgeKind::Call : EdgeKind::Branch;
          const bool dynamic = tail.addrMode == CPUAddrMode::Ind ||
              std::any_of(body.operands.begin(), body.operands.end(), [&](const auto &operand) {
                return operand.instructionPC == tailPC && operand.kind != OperandKind::Constant;
              });
          body.entry.edges.push_back({kind, dynamic ? std::nullopt
                                                    : std::optional<uint16_t>(tail.operand)});
        }
        const uint64_t templateHash = hashOpcodeTemplate(body.opcodes);
        const size_t templateID = inventory.templates.intern(body.opcodes, templateHash);
        const size_t bodyID = inventory.bodies.intern(
            body, hashBodyDescriptorWithTemplateHash(body, templateHash));
        candidate.entries.push_back({templateID, bodyID, std::move(evidence)});
      }
    };
    if (!state.compactBlocks().empty()) {
      for (auto handle : state.compactBlocks()) {
        const auto &block = state.compactBlock(handle);
        addBlockEntries(static_cast<uint16_t>(block.addr()), block);
      }
    } else {
      for (const auto &[blockAddress, block] : state.asmBlocks_)
        addBlockEntries(blockAddress, block);
    }
    inventory.candidates.push_back(std::move(candidate));
  }
  return inventory;
}

semantic_body::SharedEvidence SemanticInventoryBuilder::collectSharedEvidence(
    const std::vector<Disas *> &states,
    uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes) {
  using namespace semantic_body;
  std::map<std::string, const RuntimeData::InstructionEvidence *> instructionEvidenceBySource;
  for (const Disas *state : states)
    if (!instructionEvidenceBySource.count(state->runDataPath_)) {
      if (!state->getRunData())
        throw std::runtime_error("Instruction evidence was not loaded for " + state->runDataPath_);
      instructionEvidenceBySource.emplace(
          state->runDataPath_, &state->getRunData()->instructionEvidence);
    }

  SharedEvidence evidence;
  std::map<uint16_t, std::set<uint8_t>> opcodeValues;
  for (const auto &[sourcePath, instructionEvidence] : instructionEvidenceBySource) {
    (void)sourcePath;
    for (const auto &[pc, values] : instructionEvidence->opcodes) {
      opcodeValues[pc].insert(values.begin(), values.end());
      evidence.executedOpcodes[pc].insert(values.begin(), values.end());
    }
  }
  for (const auto &[sourcePath, instructionEvidence] : instructionEvidenceBySource) {
    (void)instructionEvidence;
    const auto source = std::find_if(states.begin(), states.end(), [&](const Disas *state) {
      return state->runDataPath_ == sourcePath;
    });
    if (source == states.end())
      continue;
    const RuntimeData *runData = (*source)->getRunData();
    if (runData && runData->firstInstructions)
      for (const auto &[pc, instruction] : *runData->firstInstructions) {
        opcodeValues[pc].insert(instruction.bytes.d[0]);
        evidence.executedOpcodes[pc].insert(instruction.bytes.d[0]);
      }
  }
  for (const Disas *state : states) {
    auto addBlockOpcodes = [&](const auto &block) {
      const uint16_t blockAddress = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode((uint16_t)blockAddress))
        return;
      for (const auto &[pc, inst] : block.instructions(state)) {
        (void)inst;
        if (state->findMemRange(pc) != state->memRanges_.end())
          opcodeValues[pc].insert(state->peek(pc));
      }
    };
    if (!state->compactBlocks().empty()) {
      for (auto handle : state->compactBlocks()) {
        const auto &block = state->compactBlock(handle);
        addBlockOpcodes(block);
      }
    } else {
      for (const auto &[blockAddress, block] : state->asmBlocks_) {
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
  for (const auto &[sourcePath, instructionEvidence] : instructionEvidenceBySource) {
    (void)instructionEvidence;
    const auto source = std::find_if(states.begin(), states.end(), [&](const Disas *state) {
      return state->runDataPath_ == sourcePath;
    });
    if (source == states.end())
      continue;
    const RuntimeData *runData = (*source)->getRunData();
    if (runData)
      for (const auto &generation : runData->generations)
        for (const auto &segment : generation.code)
          for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
            const uint16_t address = (uint16_t)(segment.addr + offset);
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
