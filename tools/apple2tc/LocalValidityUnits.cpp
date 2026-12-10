/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "LocalValidityUnits.h"

#include <algorithm>
#include <map>
#include <optional>
#include <stdexcept>
#include <tuple>

namespace {
bool sameConstraints(const std::vector<a2_local_constraint_t> &a,
                    const std::vector<a2_local_constraint_t> &b) {
  if (a.size() != b.size())
    return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i].address != b[i].address || a[i].known != b[i].known ||
        a[i].ignored != b[i].ignored ||
        (a[i].known && a[i].expected != b[i].expected))
      return false;
  return true;
}

bool sameSignature(const LocalValiditySignature &a, const LocalValiditySignature &b) {
  return a.body == b.body && sameConstraints(a.constraints, b.constraints);
}

struct GroupedValidityUnit {
  std::vector<LocalCodeView> codeViews;
};

bool hasExecutionEvidence(const semantic_body::EntryEvidence &entry,
                          const semantic_body::BodyDescriptor &body,
                          const semantic_body::Inventory &inventory) {
  if (std::any_of(entry.bytes.begin(), entry.bytes.end(), [](const auto &byte) {
        return byte.source == semantic_body::EvidenceSource::FirstExecution ||
               byte.firstExecutedOpcode;
      }))
    return true;
  const auto executed = inventory.executedOpcodes.find(body.entry.pc);
  return executed != inventory.executedOpcodes.end() &&
         !body.opcodes.instructions.empty() &&
         body.opcodes.instructions.front().pc == body.entry.pc &&
         executed->second.count(body.opcodes.instructions.front().opcode) != 0;
}

void addCodeViewOption(GroupedValidityUnit &group, size_t candidateIndex,
                       const semantic_body::Candidate &candidate,
                       const semantic_body::EntryEvidence &entry,
                       const semantic_body::BodyDescriptor &body,
                       const LocalValiditySignature &signature,
                       const semantic_body::Inventory &inventory) {
  const auto &sourceFile = candidate.sourceFile;
  auto view = std::find_if(
      group.codeViews.begin(), group.codeViews.end(), [&](const LocalCodeView &codeView) {
        const auto &identity = codeView.identity();
        return identity.sourceFile == sourceFile && identity.pc == body.entry.pc &&
               identity.blockPC == body.entry.blockPC && identity.kind == body.entry.kind &&
               identity.context == body.context;
      });
  if (view == group.codeViews.end()) {
    group.codeViews.emplace_back(sourceFile, entry.body, body, signature.constraints,
                                 signature.complete, hasExecutionEvidence(entry, body, inventory),
                                 LocalCodeProvenance{candidateIndex});
    return;
  }

  view->insert(sourceFile, entry.body, body, signature.constraints, signature.complete,
               hasExecutionEvidence(entry, body, inventory),
               LocalCodeProvenance{candidateIndex});
}

bool hasUnexecutedInvalidOpcode(const semantic_body::BodyDescriptor &body,
                                const semantic_body::Inventory &inventory) {
  bool foundInvalid = false;
  for (const auto &instruction : body.opcodes.instructions) {
    if (instruction.kind != CPUInstKind::INVALID)
      continue;
    foundInvalid = true;
    if (!isUnexecutedInvalidOpcode(inventory, instruction.pc, instruction.opcode))
      return false;
  }
  return foundInvalid;
}

bool hasUnexecutedEntryOpcode(const semantic_body::BodyDescriptor &body,
                              const semantic_body::Inventory &inventory) {
  if (body.opcodes.instructions.empty() ||
      body.opcodes.instructions.front().pc != body.entry.pc)
    return false;
  const auto &entryInstruction = body.opcodes.instructions.front();
  const auto observed = inventory.executedOpcodes.find(body.entry.pc);
  if (observed == inventory.executedOpcodes.end() ||
      observed->second.count(entryInstruction.opcode))
    return false;
  return std::any_of(observed->second.begin(), observed->second.end(), [](uint8_t opcode) {
    return decodeOpcode(opcode).kind != CPUInstKind::INVALID;
  });
}
} // namespace

bool isUnexecutedInvalidOpcode(const semantic_body::Inventory &inventory, uint16_t pc,
                               uint8_t opcode) {
  if (decodeOpcode(opcode).kind != CPUInstKind::INVALID)
    return false;
  const auto observed = inventory.executedOpcodes.find(pc);
  if (observed == inventory.executedOpcodes.end() || observed->second.count(opcode))
    return false;
  return std::any_of(observed->second.begin(), observed->second.end(), [](uint8_t executed) {
    return decodeOpcode(executed).kind != CPUInstKind::INVALID;
  });
}

template <typename Evidence>
static bool isUnexecutedOpcodeAlternativeImpl(
    const Evidence &evidence, uint16_t pc, uint8_t opcode,
    const std::set<uint8_t> &supportedOpcodes) {
  const auto observed = evidence.executedOpcodes.find(pc);
  if (observed == evidence.executedOpcodes.end() || observed->second.count(opcode))
    return false;
  return std::any_of(supportedOpcodes.begin(), supportedOpcodes.end(), [&](uint8_t supported) {
    return decodeOpcode(supported).kind != CPUInstKind::INVALID &&
           observed->second.count(supported);
  });
}

bool isUnexecutedOpcodeAlternative(const semantic_body::Inventory &inventory, uint16_t pc,
                                  uint8_t opcode, const std::set<uint8_t> &supportedOpcodes) {
  return isUnexecutedOpcodeAlternativeImpl(inventory, pc, opcode, supportedOpcodes);
}

bool isUnexecutedOpcodeAlternative(const semantic_body::SharedEvidence &evidence, uint16_t pc,
                                  uint8_t opcode, const std::set<uint8_t> &supportedOpcodes) {
  return isUnexecutedOpcodeAlternativeImpl(evidence, pc, opcode, supportedOpcodes);
}

std::vector<LocalCodeOptionRef> localCodeOptions(const LocalValidityUnit &unit) {
  std::vector<LocalCodeOptionRef> options;
  for (size_t viewIndex = 0; viewIndex < unit.codeViews.size(); ++viewIndex) {
    const auto &view = unit.codeViews[viewIndex];
    for (size_t optionIndex = 0; optionIndex < view.options().size(); ++optionIndex) {
      const auto &option = view.options()[optionIndex];
      LocalCodeOptionRef candidate{
          option.body, &view, optionIndex,
          option.complete && ((viewIndex == 0 && optionIndex == 0) || option.executionBacked),
          option.executionBacked};
      auto existing = std::find_if(options.begin(), options.end(),
                                   [&](const LocalCodeOptionRef &current) {
                                     return current.body == candidate.body &&
                                            sameConstraints(current.materialize(),
                                                            candidate.materialize());
                                   });
      if (existing == options.end())
        options.push_back(candidate);
      else {
        existing->complete |= candidate.complete;
        existing->executionBacked |= candidate.executionBacked;
      }
    }
  }
  return options;
}

std::vector<LocalValiditySignature>
materializeLocalValiditySignatures(const LocalValidityUnit &unit) {
  std::vector<LocalValiditySignature> signatures;
  for (const auto &option : localCodeOptions(unit))
    signatures.push_back({option.body, option.materialize(), option.complete});
  return signatures;
}

std::vector<LocalValidityUnit> buildLocalValidityUnits(
    const semantic_body::Inventory &inventory,
    const std::set<uint16_t> *dynamicInstructions,
    std::set<std::pair<size_t, uint16_t>> *filteredUnexecutedEntries) {
  using namespace semantic_body;
  using Identity = std::tuple<uint16_t, uint16_t, EntryKind, bool>;
  std::map<Identity, GroupedValidityUnit> grouped;
  for (size_t candidateIndex = 0; candidateIndex < inventory.candidates.size();
       ++candidateIndex) {
    const auto &candidate = inventory.candidates[candidateIndex];
    for (const auto &entry : candidate.entries) {
      const auto &body = inventory.bodies.values().at(entry.body);
      if (hasUnexecutedEntryOpcode(body, inventory) ||
          hasUnexecutedInvalidOpcode(body, inventory)) {
        if (filteredUnexecutedEntries)
          filteredUnexecutedEntries->emplace(candidate.state, body.entry.pc);
        continue;
      }
      std::map<uint16_t, std::optional<uint8_t>> dependencies;
      auto add = [&](uint16_t address, std::optional<uint8_t> value) {
        auto [it, inserted] = dependencies.emplace(address, value);
        if (!inserted && it->second != value)
          it->second.reset();
      };
      for (const auto &byte : entry.bytes) {
        if (!byte.byteOffset) {
          add(byte.address, byte.source == EvidenceSource::Unknown
                                ? std::nullopt : std::optional<uint8_t>(byte.value));
          continue;
        }
        auto binding = std::find_if(
            body.operands.begin(), body.operands.end(), [&](const OperandBinding &operand) {
              return operand.instructionPC == byte.instructionPC &&
                     operand.byteOffset == byte.byteOffset;
            });
        if (binding == body.operands.end())
          throw std::runtime_error("local validity inventory is missing an operand binding");
        if (dynamicInstructions ? dynamicInstructions->count(byte.instructionPC) != 0
                                : binding->kind == OperandKind::Dynamic)
          continue;
        if (dynamicInstructions)
          add(byte.address, byte.source != EvidenceSource::Unknown
                                ? std::optional<uint8_t>(byte.value) : std::nullopt);
        else
          add(byte.address,
              binding->kind == OperandKind::Constant && byte.source != EvidenceSource::Unknown
                  ? std::optional<uint8_t>(binding->value) : std::nullopt);
      }
      LocalValiditySignature signature{entry.body, {}, !body.entry.invalid && !dependencies.empty()};
      for (const auto &[address, value] : dependencies)
        signature.constraints.push_back({address, value.value_or(0), value.has_value()});
      Identity identity{body.entry.pc, body.entry.blockPC, body.entry.kind,
                        body.context.languageCard};
      auto &group = grouped[identity];
      addCodeViewOption(group, candidateIndex, candidate, entry, body, signature, inventory);
    }
  }
  std::vector<LocalValidityUnit> units;
  for (auto &[identity, group] : grouped)
    units.push_back({std::get<0>(identity), std::get<1>(identity), std::get<2>(identity),
                     std::get<3>(identity), std::move(group.codeViews)});
  if (units.empty())
    throw std::runtime_error("local validity inventory has no entries");
  return units;
}
