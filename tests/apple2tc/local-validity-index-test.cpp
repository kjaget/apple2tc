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
#include <map>
#include <optional>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

struct PriorMaterializedSignature {
  size_t body;
  std::vector<a2_local_constraint_t> constraints;
  bool complete;
};

// Test-only projection of the dense builder from the pre-7f revision.
static bool sameConstraints(const std::vector<a2_local_constraint_t> &a,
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

static std::vector<PriorMaterializedSignature> priorMaterializedUnit(
    const semantic_body::Inventory &inventory, const LocalValidityUnit &unit,
    const std::set<uint16_t> *dynamicInstructions) {
  using namespace semantic_body;
  std::vector<PriorMaterializedSignature> signatures;
  for (const auto &candidate : inventory.candidates)
    for (const auto &entry : candidate.entries) {
      const auto &body = inventory.bodies.values().at(entry.body);
      if (body.entry.pc != unit.pc || body.entry.blockPC != unit.blockPC ||
          body.entry.kind != unit.kind || body.context.languageCard != unit.languageCard)
        continue;

      std::map<uint16_t, std::optional<uint8_t>> dependencies;
      auto add = [&](uint16_t address, std::optional<uint8_t> value) {
        auto [it, inserted] = dependencies.emplace(address, value);
        if (!inserted && it->second != value)
          it->second.reset();
      };
      for (const auto &byte : entry.bytes) {
        if (!byte.byteOffset) {
          add(byte.address, byte.source == EvidenceSource::Unknown
                                ? std::nullopt
                                : std::optional<uint8_t>(byte.value));
          continue;
        }
        const auto binding = std::find_if(
            body.operands.begin(), body.operands.end(), [&](const OperandBinding &operand) {
              return operand.instructionPC == byte.instructionPC &&
                     operand.byteOffset == byte.byteOffset;
            });
        check(binding != body.operands.end(),
              "prior materializer fixture contains its operand binding");
        if (dynamicInstructions ? dynamicInstructions->count(byte.instructionPC) != 0
                                : binding->kind == OperandKind::Dynamic)
          continue;
        if (dynamicInstructions)
          add(byte.address, byte.source != EvidenceSource::Unknown
                                ? std::optional<uint8_t>(byte.value)
                                : std::nullopt);
        else
          add(byte.address,
              binding->kind == OperandKind::Constant && byte.source != EvidenceSource::Unknown
                  ? std::optional<uint8_t>(binding->value)
                  : std::nullopt);
      }

      PriorMaterializedSignature signature{entry.body, {}, !body.entry.invalid &&
                                                               !dependencies.empty()};
      for (const auto &[address, value] : dependencies)
        signature.constraints.push_back({address, value.value_or(0), value.has_value()});
      const bool alreadyPresent =
          std::any_of(signatures.begin(), signatures.end(), [&](const auto &existing) {
            return existing.body == signature.body && existing.complete == signature.complete &&
                   sameConstraints(existing.constraints, signature.constraints);
          });
      if (!alreadyPresent)
        signatures.push_back(std::move(signature));
    }
  return signatures;
}

static bool matchesPriorMaterialization(
    const std::vector<LocalValiditySignature> &current,
    const std::vector<PriorMaterializedSignature> &prior, bool compareCompleteness = true) {
  if (current.size() != prior.size())
    return false;
  return std::all_of(current.begin(), current.end(), [&](const auto &signature) {
    return std::any_of(prior.begin(), prior.end(), [&](const auto &baseline) {
      return signature.body == baseline.body &&
             (!compareCompleteness || signature.complete == baseline.complete) &&
             sameConstraints(signature.constraints, baseline.constraints);
    });
  });
}

static bool matchesPriorOption(const LocalCodeOptionRef &current,
                               const PriorMaterializedSignature &prior) {
  return current.body == prior.body && current.complete == prior.complete &&
         sameConstraints(current.materialize(), prior.constraints);
}

static void checkContinuationUnits() {
  using namespace semantic_body;
  Inventory inventory;
  for (uint8_t opcode : {0xa9, 0xa2}) {
    Candidate candidate{inventory.candidates.size(), std::nullopt, {}};
    candidate.sourceFile = "recording-a.json";
    candidate.generation = opcode == 0xa9 ? 0u : 1u;
    candidate.sourceFiles = {"recording-a.json", "recording-a-alias.json"};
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
           {{0x0305, 0, 0x0305, opcode,
             opcode == 0xa9 ? EvidenceSource::InitialImage : EvidenceSource::SavedSegment,
             opcode == 0xa9 ? std::nullopt : std::optional<size_t>(1),
             MemoryKind::Writable, Mutability::Writable, true},
            {0x0305, 1, 0x0306, 0x11, EvidenceSource::InitialImage, std::nullopt,
             MemoryKind::Writable, Mutability::Writable, true},
            {0x0307, 0, 0x0307, 0x60, EvidenceSource::InitialImage, std::nullopt,
             MemoryKind::Writable, Mutability::Writable, true}}});
    }
    inventory.candidates.push_back(std::move(candidate));
  }
  Candidate otherRecording = inventory.candidates.front();
  otherRecording.state = inventory.candidates.size();
  otherRecording.sourceFile = "recording-b.json";
  otherRecording.sourceFiles = {"recording-b.json"};
  inventory.candidates.push_back(std::move(otherRecording));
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
  auto continuationSignatures = materializeLocalValiditySignatures(*continuation);
  check(continuationSignatures.size() == 2, "continuation retains both recorded bodies");
  const auto priorContinuation =
      priorMaterializedUnit(inventory, *continuation, &dynamicInstructions);
  check(matchesPriorMaterialization(continuationSignatures, priorContinuation),
        "continuation bodies and full constraints match the pre-7f materialized inventory");
  check(continuation->codeViews.size() == 2,
        "separate recordings keep separate source-scoped code views");
  const auto viewForSourceA =
      std::find_if(continuation->codeViews.begin(), continuation->codeViews.end(),
                   [](const LocalCodeView &view) {
                     return view.identity().sourceFile == "recording-a.json";
                   });
  check(viewForSourceA != continuation->codeViews.end(),
        "the first recording retains its code view");
  const auto &codeView = *viewForSourceA;
  check(codeView.options().size() == 2 && codeView.fixedConstraints().size() == 3 &&
            codeView.options()[1].changes.size() == 1,
        "the inventory stores the opcode alternative as one sparse option");
  const size_t originalCandidate = codeView.options()[0].provenance[0].candidate;
  check(originalCandidate == 0 &&
            inventory.candidates[originalCandidate].generation == 0u &&
            inventory.candidates[originalCandidate].sourceFiles[1] == "recording-a-alias.json",
        "view provenance preserves generation, source candidate and history aliases");
  const size_t alternateCandidate = codeView.options()[1].provenance[0].candidate;
  check(inventory.candidates[alternateCandidate].generation == 1u,
        "sparse alternatives retain their source generation provenance");
  std::vector<a2_local_signature_t> signatures;
  for (const auto &signature : continuationSignatures) {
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
  const auto incompleteSignatures =
      materializeLocalValiditySignatures(*incompleteContinuation);
  signatures.clear();
  for (const auto &signature : incompleteSignatures)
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
  auto signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.size() == 1 && filtered.count({0, pc}),
        "unexecuted invalid body is reported as filtered");
  check(units.size() == 1 && signatures.size() == 1 &&
            signatures[0].body == validBody,
        "only the positively observed valid body remains");
  const a2_local_signature_t validSignature{
      signatures[0].body, signatures[0].constraints.data(),
      signatures[0].constraints.size(), signatures[0].complete};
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
  signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.empty() && units.size() == 1 && signatures.size() == 2 &&
            std::any_of(signatures.begin(), signatures.end(),
                        [invalidBody](const LocalValiditySignature &signature) {
                          return signature.body == invalidBody && !signature.complete;
                        }),
        "an invalid opcode with execution evidence remains fail-closed");

  inventory.executedOpcodes.clear();
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.empty() && units.size() == 1 && signatures.size() == 2,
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
  auto signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.size() == 1 && filtered.count({0, pc}),
        "unexecuted entry body is filtered when another supported opcode executed");
  check(units.size() == 1 && signatures.size() == 1 &&
            signatures[0].body == observedBody,
        "the positively observed entry body is retained");
  const auto &observedSignature = signatures[0];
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
  signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.empty() && units.size() == 1 && signatures.size() == 2,
        "a body with positive execution evidence remains an alternative");

  inventory.executedOpcodes.clear();
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.empty() && units.size() == 1 && signatures.size() == 2,
        "missing entry execution evidence retains both bodies");

  inventory.executedOpcodes[pc].insert(0x02);
  filtered.clear();
  units = buildLocalValidityUnits(inventory, nullptr, &filtered);
  signatures = materializeLocalValiditySignatures(units.at(0));
  check(filtered.empty() && units.size() == 1 && signatures.size() == 2,
        "an invalid executed opcode does not justify filtering another body");
}

static void checkSavedSegmentsAreNotExecutionEvidence() {
  using namespace semantic_body;
  constexpr uint16_t pc = 0x0700;
  Inventory inventory;
  addSingleInstructionCandidate(inventory, 0, pc, 0xea, CPUInstKind::NOP);
  addSingleInstructionCandidate(inventory, 1, pc, 0x60, CPUInstKind::RTS);
  for (auto &candidate : inventory.candidates)
    for (auto &entry : candidate.entries) {
      entry.bytes[0].source = EvidenceSource::SavedSegment;
      entry.bytes[0].generation = 1;
      entry.bytes[0].firstExecutedOpcode = false;
    }

  const auto units = buildLocalValidityUnits(inventory);
  check(units.size() == 1 && units[0].codeViews.size() == 1 &&
            units[0].codeViews[0].options().size() == 2 &&
            !units[0].codeViews[0].options()[1].executionBacked,
        "saved byte segments alone remain explicitly unverified");
  auto signatures = materializeLocalValiditySignatures(units[0]);
  check(signatures.size() == 2 && signatures[0].complete && !signatures[1].complete,
        "unverified byte alternatives are not emitted as complete signatures");
  const auto priorSignatures = priorMaterializedUnit(inventory, units[0], nullptr);
  check(priorSignatures.size() == 2 &&
            matchesPriorMaterialization(signatures, priorSignatures, false) &&
            priorSignatures[0].complete && priorSignatures[1].complete &&
            !signatures[1].complete,
        "saved-byte constraints match the prior inventory while execution support stays fail-closed");
  const auto optionRefs = localCodeOptions(units[0]);
  check(optionRefs.size() == signatures.size() &&
            optionRefs[0].body == signatures[0].body && optionRefs[0].complete &&
            optionRefs[1].body == signatures[1].body && !optionRefs[1].complete &&
            optionRefs[1].materialize().size() == signatures[1].constraints.size(),
        "non-materializing option references preserve bodies, evidence, and constraints");

  inventory.executedOpcodes[pc] = {0xea, 0x60};
  const auto executedUnits = buildLocalValidityUnits(inventory);
  signatures = materializeLocalValiditySignatures(executedUnits[0]);
  const auto executedOptionRefs = localCodeOptions(executedUnits[0]);
  check(signatures.size() == 2 && signatures[0].complete && signatures[1].complete,
        "execution evidence promotes saved byte alternatives for emission");
  check(executedOptionRefs.size() == signatures.size() &&
            executedOptionRefs[1].complete,
        "execution-backed option references retain promoted completeness");
}

static void checkDynamicOperandOverlapRemainsPerStream() {
  using namespace semantic_body;
  Inventory inventory;
  Candidate candidate{0, 0, "overlap.json", {}};
  BodyDescriptor dynamicBody{
      {{{0x0800, 0xa9, CPUInstKind::LDA, CPUAddrMode::Imm, 2},
        {0x0802, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
      {{0x0800, 1, OperandKind::Dynamic, 0}},
      {0x0800, 0x0800, EntryKind::Block, 8, true, false, false,
       {{EdgeKind::Return, std::nullopt}}},
      {false, {{0x0800, MemoryKind::Writable}, {0x0801, MemoryKind::Writable},
               {0x0802, MemoryKind::Writable}}}};
  BodyDescriptor overlappingBody{
      {{{0x0801, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
      {},
      {0x0801, 0x0801, EntryKind::Block, 6, true, false, false,
       {{EdgeKind::Return, std::nullopt}}},
      {false, {{0x0801, MemoryKind::Writable}}}};
  const size_t dynamicTemplate = inventory.templates.intern(dynamicBody.opcodes);
  const size_t dynamicID = inventory.bodies.intern(dynamicBody);
  candidate.entries.push_back(
      {dynamicTemplate, dynamicID,
       {{0x0800, 0, 0x0800, 0xa9, EvidenceSource::InitialImage, std::nullopt,
         MemoryKind::Writable, Mutability::Writable, false},
        {0x0800, 1, 0x0801, 0x60, EvidenceSource::InitialImage, std::nullopt,
         MemoryKind::Writable, Mutability::Writable, false},
        {0x0802, 0, 0x0802, 0x60, EvidenceSource::InitialImage, std::nullopt,
         MemoryKind::Writable, Mutability::Writable, false}}});
  const size_t overlappingTemplate = inventory.templates.intern(overlappingBody.opcodes);
  const size_t overlappingID = inventory.bodies.intern(overlappingBody);
  candidate.entries.push_back(
      {overlappingTemplate, overlappingID,
       {{0x0801, 0, 0x0801, 0x60, EvidenceSource::InitialImage, std::nullopt,
         MemoryKind::Writable, Mutability::Writable, false}}});
  inventory.candidates.push_back(std::move(candidate));

  const std::set<uint16_t> dynamicInstructions{0x0800};
  const auto units = buildLocalValidityUnits(inventory, &dynamicInstructions);
  const auto dynamicUnit = std::find_if(units.begin(), units.end(), [](const auto &unit) {
    return unit.pc == 0x0800;
  });
  const auto overlappingUnit = std::find_if(units.begin(), units.end(), [](const auto &unit) {
    return unit.pc == 0x0801;
  });
  check(dynamicUnit != units.end() && overlappingUnit != units.end(),
        "overlapping instruction streams remain distinct entries");
  const auto dynamicOptions = localCodeOptions(*dynamicUnit);
  const auto overlappingOptions = localCodeOptions(*overlappingUnit);
  check(dynamicOptions.size() == 1 && overlappingOptions.size() == 1,
        "overlapping instruction streams each retain their option");
  const auto dynamicConstraints = dynamicOptions[0].materialize();
  const auto overlappingConstraints = overlappingOptions[0].materialize();
  const auto priorDynamic = priorMaterializedUnit(inventory, *dynamicUnit, &dynamicInstructions);
  const auto priorOverlapping =
      priorMaterializedUnit(inventory, *overlappingUnit, &dynamicInstructions);
  check(priorDynamic.size() == 1 && priorOverlapping.size() == 1 &&
            matchesPriorOption(dynamicOptions[0], priorDynamic[0]) &&
            matchesPriorOption(overlappingOptions[0], priorOverlapping[0]),
        "dynamic-overlap constraints match the pre-7f materialized inventory per stream");
  check(std::none_of(dynamicConstraints.begin(), dynamicConstraints.end(),
                     [](const auto &constraint) { return constraint.address == 0x0801; }),
        "a dynamic operand is excluded from its own stream's static constraints");
  check(std::any_of(overlappingConstraints.begin(), overlappingConstraints.end(),
                    [](const auto &constraint) { return constraint.address == 0x0801; }),
        "the same byte remains constrained as an opcode in the overlapping stream");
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
  checkSavedSegmentsAreNotExecutionEvidence();
  checkDynamicOperandOverlapRemainsPerStream();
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
  const a2_local_constraint_t sparseFixed0[] = {{0x501, 0x11, true}};
  const a2_local_constraint_t sparseChanges0[] = {
      {0x502, 0x22, true}, {0x503, 0, false}};
  const a2_local_option_t sparseOptions0[] = {{0, sparseChanges0, 2, true}};
  const a2_local_view_t sparseViews0[] = {{sparseFixed0, 1, sparseOptions0, 1}};
  const a2_local_constraint_t sparseFixed1[] = {{0x503, 0x60, true}};
  const a2_local_option_t sparseOptions1[] = {{1, nullptr, 0, true}};
  const a2_local_view_t sparseViews1[] = {{sparseFixed1, 1, sparseOptions1, 1}};
  const std::vector<a2_local_sparse_unit_t> sparseUnits{
      {sparseViews0, 1}, {sparseViews1, 1}};
  const LocalValidityIndex sparseStorage = buildLocalValidityIndex(sparseUnits);
  const a2_local_index_t sparseIndex = sparseStorage.view();
  check(sparseIndex.entry_count == 3 && sparseIndex.dependent_count == 4,
        "sparse index includes fixed and option-only dependency addresses");
  entry = a2_local_index_find(&sparseIndex, 0x502);
  check(entry && entry->count == 1 && sparseIndex.dependents[entry->first] == 0,
        "sparse index includes added constraint addresses");
  entry = a2_local_index_find(&sparseIndex, 0x503);
  check(entry && entry->count == 2 && sparseIndex.dependents[entry->first] == 0 &&
            sparseIndex.dependents[entry->first + 1] == 1,
        "sparse unknown overrides retain invalidation for every dependent unit");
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
