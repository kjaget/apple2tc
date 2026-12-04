/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "LocalValidityIndex.h"
#include "LocalValidityUnits.h"
#include "SemanticKey.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static void checkContinuationUnits() {
  using namespace semantic_body;
  Inventory inventory;
  for (uint8_t opcode : {0xa9, 0xa2}) {
    Candidate candidate{inventory.candidates.size(), std::nullopt, {}};
    for (EntryKind kind : {EntryKind::Block, EntryKind::Continuation}) {
      const uint16_t blockPC = kind == EntryKind::Block ? 0x0305 : 0x0300;
      BodyDescriptor body{
          {{{0x0305, opcode, opcode == 0xa9 ? CPUInstKind::LDA : CPUInstKind::LDX,
             CPUAddrMode::Imm, 2},
            {0x0307, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
          {{0x0305, 1, OperandKind::Constant, 0x11}},
          {0x0305, blockPC, kind, 8, kind == EntryKind::Block, false, false,
           {{EdgeKind::Return, std::nullopt}}},
          {false, {{0x0305, MemoryKind::Writable}, {0x0306, MemoryKind::Writable},
                   {0x0307, MemoryKind::Writable}}}};
      const size_t templateID = inventory.templates.intern(body.opcodes);
      const size_t bodyID = inventory.bodies.intern(body);
      candidate.entries.push_back(
          {templateID, bodyID,
           {{0x0305, 0, 0x0305, opcode, EvidenceSource::SavedSegment, 1,
             MemoryKind::Writable, Mutability::Writable, true},
            {0x0305, 1, 0x0306, 0x11, EvidenceSource::InitialImage, std::nullopt,
             MemoryKind::Writable, Mutability::Writable, true},
            {0x0307, 0, 0x0307, 0x60, EvidenceSource::InitialImage, std::nullopt,
             MemoryKind::Writable, Mutability::Writable, true}}});
    }
    inventory.candidates.push_back(std::move(candidate));
  }
  const std::set<uint16_t> dynamicInstructions;
  const auto units = buildLocalValidityUnits(inventory, &dynamicInstructions);
  check(units.size() == 2, "internal continuation and external entry retain separate units");
  auto continuation = std::find_if(units.begin(), units.end(), [](const LocalValidityUnit &unit) {
    return unit.pc == 0x0305 && unit.blockPC == 0x0300 &&
           unit.kind == EntryKind::Continuation && !unit.languageCard;
  });
  auto external = std::find_if(units.begin(), units.end(), [](const LocalValidityUnit &unit) {
    return unit.pc == 0x0305 && unit.blockPC == 0x0305 && unit.kind == EntryKind::Block;
  });
  check(continuation != units.end() && external != units.end(),
        "unit identity retains origin and entry kind");
  check(continuation->signatures.size() == 2, "continuation retains both recorded bodies");
  std::vector<a2_local_signature_t> signatures;
  for (const auto &signature : continuation->signatures) {
    check(signature.complete && signature.constraints.size() == 3,
          "continuation retains its full static signature");
    check(std::none_of(signature.constraints.begin(), signature.constraints.end(),
                       [](const a2_local_constraint_t &c) { return c.address < 0x0305; }),
          "continuation signature excludes the already executed prefix");
    signatures.push_back({signature.body, signature.constraints.data(),
                          signature.constraints.size(), signature.complete});
  }
  const a2_local_unit_t unit{signatures.data(), signatures.size()};
  uint8_t ram[0x10000] = {};
  ram[0x0305] = 0xa9;
  ram[0x0306] = 0x11;
  ram[0x0307] = 0x60;
  const auto original = a2_local_reference_match(&unit, ram);
  ram[0x0300] = 0xff;
  const auto afterPrefixChange = a2_local_reference_match(&unit, ram);
  check(original.kind == A2_LOCAL_MATCH && afterPrefixChange.kind == A2_LOCAL_MATCH &&
            afterPrefixChange.body == original.body,
        "a changed executed prefix does not invalidate the continuation");
  ram[0x0305] = 0xa2;
  const auto alternate = a2_local_reference_match(&unit, ram);
  check(alternate.kind == A2_LOCAL_MATCH && alternate.body != original.body,
        "continuation selects the other recorded opcode");
  ram[0x0306] = 0x22;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_NO_MATCH,
        "continuation rejects a mismatched static operand");

  Candidate incomplete = inventory.candidates.front();
  incomplete.state = inventory.candidates.size();
  incomplete.entries[1].bytes[1].source = EvidenceSource::Unknown;
  inventory.candidates.push_back(std::move(incomplete));
  const auto incompleteUnits = buildLocalValidityUnits(inventory, &dynamicInstructions);
  const auto incompleteContinuation =
      std::find_if(incompleteUnits.begin(), incompleteUnits.end(), [](const LocalValidityUnit &u) {
        return u.pc == 0x0305 && u.blockPC == 0x0300 && u.kind == EntryKind::Continuation;
      });
  check(incompleteContinuation != incompleteUnits.end(), "incomplete continuation is retained");
  signatures.clear();
  for (const auto &signature : incompleteContinuation->signatures)
    signatures.push_back({signature.body, signature.constraints.data(),
                          signature.constraints.size(), signature.complete});
  const a2_local_unit_t incompleteUnit{signatures.data(), signatures.size()};
  ram[0x0305] = 0xa9;
  ram[0x0306] = 0x11;
  check(a2_local_reference_match(&incompleteUnit, ram).kind == A2_LOCAL_UNKNOWN,
        "incomplete continuation evidence is not silently accepted");
}

static size_t addSingleInstructionCandidate(semantic_body::Inventory &inventory, size_t state,
                                            uint16_t pc, uint8_t opcode, CPUInstKind kind) {
  using namespace semantic_body;
  Candidate candidate{state, std::nullopt, {}};
  BodyDescriptor body{{{{pc, opcode, kind, CPUAddrMode::Implied, 1}}},
                      {},
                      {pc, pc, EntryKind::Block, 0, true, false,
                       kind == CPUInstKind::INVALID,
                       kind == CPUInstKind::RTS
                           ? std::vector<Edge>{{EdgeKind::Return, std::nullopt}}
                           : std::vector<Edge>{}},
                      {false, {{pc, MemoryKind::Writable}}}};
  const size_t templateID = inventory.templates.intern(body.opcodes);
  const size_t bodyID = inventory.bodies.intern(body);
  candidate.entries.push_back(
      {templateID, bodyID,
       {{pc, 0, pc, opcode, EvidenceSource::InitialImage, std::nullopt,
         MemoryKind::Writable, Mutability::Writable, false}}});
  inventory.candidates.push_back(std::move(candidate));
  return bodyID;
}

static void checkUnexecutedInvalidBodies() {
  using namespace semantic_body;
  constexpr uint16_t pc = 0x0400;
  Inventory inventory;
  const size_t invalidBody =
      addSingleInstructionCandidate(inventory, 0, pc, 0x02, CPUInstKind::INVALID);
  const size_t validBody =
      addSingleInstructionCandidate(inventory, 1, pc, 0x60, CPUInstKind::RTS);
  inventory.executedOpcodes[pc].insert(0x60);

  std::set<std::pair<size_t, uint16_t>> filtered;
  auto units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.size() == 1 && filtered.count({0, pc}),
        "unexecuted invalid body is reported as filtered");
  check(units.size() == 1 && units[0].signatures.size() == 1 &&
            units[0].signatures[0].body == validBody,
        "only the positively observed valid body remains");
  const a2_local_signature_t validSignature{
      units[0].signatures[0].body, units[0].signatures[0].constraints.data(),
      units[0].signatures[0].constraints.size(), units[0].signatures[0].complete};
  const a2_local_unit_t validUnit{&validSignature, 1};
  uint8_t ram[0x10000] = {};
  ram[pc] = 0x60;
  check(a2_local_reference_match(&validUnit, ram).kind == A2_LOCAL_MATCH,
        "the observed valid body matches at runtime");
  ram[pc] = 0x02;
  check(a2_local_reference_match(&validUnit, ram).kind == A2_LOCAL_NO_MATCH,
        "the filtered invalid opcode still fails closed at runtime");

  inventory.executedOpcodes[pc].insert(0x02);
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.empty() && units.size() == 1 && units[0].signatures.size() == 2 &&
            std::any_of(units[0].signatures.begin(), units[0].signatures.end(),
                        [invalidBody](const LocalValiditySignature &signature) {
                          return signature.body == invalidBody && !signature.complete;
                        }),
        "an invalid opcode with execution evidence remains fail-closed");

  inventory.executedOpcodes.clear();
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.empty() && units.size() == 1 && units[0].signatures.size() == 2,
        "missing execution evidence does not filter invalid bodies");
}

static void checkUnexecutedEntryBodies() {
  using namespace semantic_body;
  constexpr uint16_t pc = 0x0500;
  Inventory inventory;
  addSingleInstructionCandidate(inventory, 0, pc, 0xea, CPUInstKind::NOP);
  const size_t observedBody =
      addSingleInstructionCandidate(inventory, 1, pc, 0x60, CPUInstKind::RTS);
  inventory.executedOpcodes[pc].insert(0x60);

  std::set<std::pair<size_t, uint16_t>> filtered;
  auto units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.size() == 1 && filtered.count({0, pc}),
        "unexecuted entry body is filtered when another supported opcode executed");
  check(units.size() == 1 && units[0].signatures.size() == 1 &&
            units[0].signatures[0].body == observedBody,
        "the positively observed entry body is retained");
  const auto &observedSignature = units[0].signatures[0];
  const a2_local_signature_t runtimeSignature{
      observedSignature.body, observedSignature.constraints.data(),
      observedSignature.constraints.size(), observedSignature.complete};
  const a2_local_unit_t runtimeUnit{&runtimeSignature, 1};
  uint8_t ram[0x10000] = {};
  ram[pc] = 0xea;
  check(a2_local_reference_match(&runtimeUnit, ram).kind == A2_LOCAL_NO_MATCH,
        "the filtered unobserved opcode still fails closed at runtime");
  ram[pc] = 0x60;
  check(a2_local_reference_match(&runtimeUnit, ram).kind == A2_LOCAL_MATCH,
        "the positively observed opcode matches at runtime");

  inventory.executedOpcodes[pc].insert(0xea);
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.empty() && units.size() == 1 && units[0].signatures.size() == 2,
        "a body with positive execution evidence remains an alternative");

  inventory.executedOpcodes.clear();
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.empty() && units.size() == 1 && units[0].signatures.size() == 2,
        "missing entry execution evidence retains both bodies");

  inventory.executedOpcodes[pc].insert(0x02);
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  check(filtered.empty() && units.size() == 1 && units[0].signatures.size() == 2,
        "an invalid executed opcode does not justify filtering another body");
}

static void checkUnexecutedOpcodeAlternatives() {
  using namespace semantic_body;
  constexpr uint16_t pc = 0x0600;
  Inventory inventory;
  const std::set<uint8_t> supportedOpcodes{0x9d};
  inventory.executedOpcodes[pc].insert(0x9d);
  check(isUnexecutedOpcodeAlternative(inventory, pc, 0x60, supportedOpcodes),
        "an unexecuted valid alternative is ignored when a supported opcode was observed");
  check(!isUnexecutedOpcodeAlternative(inventory, pc, 0x9d, supportedOpcodes),
        "an opcode with execution evidence is not treated as unexecuted");

  inventory.executedOpcodes[pc].insert(0x60);
  check(!isUnexecutedOpcodeAlternative(inventory, pc, 0x60, supportedOpcodes),
        "a positively observed alternative remains required");

  inventory.executedOpcodes[pc].clear();
  check(!isUnexecutedOpcodeAlternative(inventory, pc, 0x60, supportedOpcodes),
        "missing execution evidence does not filter an alternative");

  inventory.executedOpcodes[pc].insert(0xea);
  check(!isUnexecutedOpcodeAlternative(inventory, pc, 0x60, supportedOpcodes),
        "evidence for an unsupported opcode does not validate the candidate layout");

  inventory.executedOpcodes[pc].clear();
  inventory.executedOpcodes[pc].insert(0x02);
  check(!isUnexecutedOpcodeAlternative(inventory, pc, 0x60, {0x02}),
        "an invalid observed opcode is not a supported alternative");
}

int main() {
  checkContinuationUnits();
  checkUnexecutedInvalidBodies();
  checkUnexecutedEntryBodies();
  checkUnexecutedOpcodeAlternatives();
  const a2_local_constraint_t first[] = {{0x301, 0x11, true}, {0x302, 0, false}};
  const a2_local_constraint_t alternative[] = {{0x301, 0x22, true}};
  const a2_local_constraint_t overlap[] = {{0x302, 0x60, true}};
  const a2_local_signature_t signatures0[] = {{0, first, 2, true}, {1, alternative, 1, true}};
  const a2_local_signature_t signatures1[] = {{2, overlap, 1, true}};
  const std::vector<a2_local_unit_t> units{{signatures0, 2}, {signatures1, 1}};
  const LocalValidityIndex storage = buildLocalValidityIndex(units);
  const a2_local_index_t index = storage.view();
  check(index.entry_count == 2 && index.dependent_count == 3,
        "index stores each address/unit pair once");
  const auto *entry = a2_local_index_find(&index, 0x301);
  check(entry && entry->count == 1 && index.dependents[entry->first] == 0,
        "multiple signatures in one unit share a dependency");
  entry = a2_local_index_find(&index, 0x302);
  check(entry && entry->count == 2 && index.dependents[entry->first] == 0 &&
            index.dependents[entry->first + 1] == 1,
        "unknown operand and overlapping opcode retain both dependents");
  check(!a2_local_index_find(&index, 0x300) && !a2_local_index_find(&index, 0x303),
        "unrelated addresses have no dependents");
  uint8_t ram[0x10000] = {};
  ram[0x301] = 0x11;
  ram[0x302] = 0x60;
  a2_local_state_t states[2];
  a2_local_initialize(units.data(), units.size(), states, ram);
  a2_local_track_write(&index, states, 2, 0x302, 0x60, 0x60);
  a2_local_track_write(&index, states, 2, 0x303, 0, 1);
  check(!states[0].dirty && !states[1].dirty,
        "unchanged and unrelated writes leave cached units clean");
  ram[0x302] = 0x61;
  a2_local_track_write(&index, states, 2, 0x302, 0x60, 0x61);
  check(states[0].dirty && states[1].dirty, "overlapping dependents are both dirtied");
  for (size_t i = 0; i < units.size(); ++i) {
    auto actual = a2_local_resolve(&units[i], &states[i], ram);
    auto expected = a2_local_reference_match(&units[i], ram);
    check(actual.kind == expected.kind && (actual.kind != A2_LOCAL_MATCH ||
                                           actual.body == expected.body),
          "resolved shadow state agrees with full matching after a write");
  }
  const std::vector<semantic_body::KeySignature> keySignatures{
      {0, {{0x400, 0xa9}, {0x401, 0x11}}},
      {1, {{0x400, 0xa2}, {0x401, 0x22}}}};
  const auto key = semantic_body::findCompactKey(keySignatures);
  check(key.status == semantic_body::KeyStatus::Found &&
            key.addresses == std::vector<uint16_t>{0x400},
        "real key search chooses the first differentiating address");
  const a2_local_constraint_t oldBody[] = {{0x400, 0xa9, true}, {0x401, 0x11, true}};
  const a2_local_constraint_t newBody[] = {{0x400, 0xa2, true}, {0x401, 0x22, true}};
  const a2_local_signature_t keyedSignatures[] = {
      {0, oldBody, 2, true}, {1, newBody, 2, true}};
  const a2_local_unit_t keyedUnit{keyedSignatures, 2};
  a2_local_state_t keyedState;
  ram[0x400] = 0xa9;
  ram[0x401] = 0x11;
  a2_local_initialize(&keyedUnit, 1, &keyedState, ram);
  ram[key.addresses[0]] = 0xa2;
  keyedState.dirty = true;
  check(ram[key.addresses[0]] == *keySignatures[1].bytes.at(key.addresses[0]),
        "partial state selects the new body by its key");
  check(a2_local_resolve(&keyedUnit, &keyedState, ram).kind == A2_LOCAL_NO_MATCH &&
            a2_local_reference_match(&keyedUnit, ram).kind == A2_LOCAL_NO_MATCH,
        "complete validation rejects the key-selected mixed state");
  std::cout << "Local validity index checks passed\n";
}
