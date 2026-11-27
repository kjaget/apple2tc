/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "LocalValidityShadow.h"
#include "LocalValidityIndex.h"

#include <algorithm>
#include <map>
#include <optional>
#include <stdexcept>
#include <tuple>

namespace {
struct Signature {
  size_t body;
  std::vector<a2_local_constraint_t> constraints;
  bool complete;
};

struct Unit {
  uint16_t pc;
  std::vector<Signature> signatures;
};

bool sameSignature(const Signature &a, const Signature &b) {
  if (a.body != b.body || a.complete != b.complete ||
      a.constraints.size() != b.constraints.size())
    return false;
  for (size_t i = 0; i < a.constraints.size(); ++i) {
    const auto &x = a.constraints[i];
    const auto &y = b.constraints[i];
    if (x.address != y.address || x.known != y.known || (x.known && x.expected != y.expected))
      return false;
  }
  return true;
}

std::vector<Unit> buildUnits(const semantic_body::Inventory &inventory) {
  using namespace semantic_body;
  using Identity = std::tuple<uint16_t, uint16_t, EntryKind, bool>;
  std::map<Identity, std::vector<Signature>> grouped;
  for (const auto &candidate : inventory.candidates)
    for (const auto &entry : candidate.entries) {
      const auto &body = inventory.bodies.values().at(entry.body);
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
          throw std::runtime_error("local shadow inventory is missing an operand binding");
        if (binding->kind == OperandKind::Dynamic)
          continue;
        add(byte.address,
            binding->kind == OperandKind::Constant && byte.source != EvidenceSource::Unknown
                ? std::optional<uint8_t>(binding->value) : std::nullopt);
      }
      Signature signature{entry.body, {}, !body.entry.invalid && !dependencies.empty()};
      for (const auto &[address, value] : dependencies)
        signature.constraints.push_back({address, value.value_or(0), value.has_value()});
      Identity identity{body.entry.pc, body.entry.blockPC, body.entry.kind,
                        body.context.languageCard};
      auto &signatures = grouped[identity];
      if (std::none_of(signatures.begin(), signatures.end(), [&](const Signature &existing) {
            return sameSignature(existing, signature);
          }))
        signatures.push_back(std::move(signature));
    }
  std::vector<Unit> units;
  for (auto &[identity, signatures] : grouped)
    units.push_back({std::get<0>(identity), std::move(signatures)});
  if (units.empty())
    throw std::runtime_error("local shadow inventory has no entries");
  return units;
}
} // namespace

void emitLocalValidityShadow(FILE *output, const semantic_body::Inventory &inventory) {
  const std::vector<Unit> units = buildUnits(inventory);
  std::vector<std::vector<a2_local_signature_t>> signatureViews(units.size());
  std::vector<a2_local_unit_t> unitViews;
  for (size_t i = 0; i < units.size(); ++i) {
    for (const auto &signature : units[i].signatures)
      signatureViews[i].push_back({signature.body, signature.constraints.data(),
                                   signature.constraints.size(), signature.complete});
    unitViews.push_back({signatureViews[i].data(), signatureViews[i].size()});
  }
  const LocalValidityIndex index = buildLocalValidityIndex(unitViews);
  using ConstraintKey = std::vector<std::tuple<uint16_t, uint8_t, bool>>;
  using SignatureKey = std::vector<std::tuple<size_t, size_t, bool>>;
  std::map<ConstraintKey, size_t> constraintIDs;
  std::map<SignatureKey, size_t> signatureIDs;
  std::vector<ConstraintKey> constraintLists;
  std::vector<SignatureKey> signatureLists;
  std::vector<size_t> unitSignatures;
  for (const auto &unit : units) {
    SignatureKey signatureList;
    for (const auto &signature : unit.signatures) {
      ConstraintKey constraints;
      for (const auto &constraint : signature.constraints)
        constraints.emplace_back(constraint.address, constraint.expected, constraint.known);
      auto [it, inserted] = constraintIDs.emplace(constraints, constraintLists.size());
      if (inserted)
        constraintLists.push_back(std::move(constraints));
      signatureList.emplace_back(signature.body, it->second, signature.complete);
    }
    auto [it, inserted] = signatureIDs.emplace(signatureList, signatureLists.size());
    if (inserted)
      signatureLists.push_back(std::move(signatureList));
    unitSignatures.push_back(it->second);
  }
  for (size_t i = 0; i < constraintLists.size(); ++i) {
    if (constraintLists[i].empty())
      continue;
    fprintf(output, "static const a2_local_constraint_t s_local_constraints_%zu[] = {", i);
    for (const auto &[address, expected, known] : constraintLists[i])
      fprintf(output, "{0x%04x, 0x%02x, %s},", address, expected, known ? "true" : "false");
    fprintf(output, "};\n");
  }
  for (size_t i = 0; i < signatureLists.size(); ++i) {
    fprintf(output, "static const a2_local_signature_t s_local_signatures_%zu[] = {\n", i);
    for (const auto &[body, constraintID, complete] : signatureLists[i]) {
      fprintf(output, "  {%zu, ", body);
      if (constraintLists[constraintID].empty())
        fprintf(output, "NULL");
      else
        fprintf(output, "s_local_constraints_%zu", constraintID);
      fprintf(output, ", %zu, %s},\n", constraintLists[constraintID].size(),
              complete ? "true" : "false");
    }
    fprintf(output, "};\n");
  }
  fprintf(output, "static const a2_local_unit_t s_local_units[] = {\n");
  for (size_t i = 0; i < units.size(); ++i)
    fprintf(output, "  {s_local_signatures_%zu, %zu},\n",
            unitSignatures[i], units[i].signatures.size());
  fprintf(output, "};\nstatic a2_local_state_t s_local_states[%zu];\n", units.size());
  fprintf(output, "static const a2_local_index_entry_t s_local_addresses[] = {\n");
  if (index.entries.empty())
    fprintf(output, "  {0, 0, 0},\n");
  for (const auto &entry : index.entries)
    fprintf(output, "  {0x%04x, %zu, %zu},\n", entry.address, entry.first, entry.count);
  fprintf(output, "};\nstatic const size_t s_local_dependents[] = {");
  if (index.dependents.empty())
    fprintf(output, "0");
  for (size_t unit : index.dependents)
    fprintf(output, "%zu,", unit);
  fprintf(output, "};\nstatic const a2_local_index_t s_local_index = "
                  "{s_local_addresses, %zu, s_local_dependents, %zu};\n",
          index.entries.size(), index.dependents.size());
  fprintf(output,
          "static void local_shadow_initialize(void) {\n"
          "  a2_local_initialize(s_local_units, %zu, s_local_states, s_ram);\n"
          "}\n"
          "static void local_shadow_write(uint16_t address, uint8_t old_value, "
          "uint8_t new_value) {\n"
          "  a2_local_track_write(&s_local_index, s_local_states, %zu, address, old_value, "
          "new_value);\n"
          "}\n"
          "static void local_shadow_enter(uint16_t pc) {\n"
          "  switch (pc) {\n",
          units.size(), units.size());
  std::map<uint16_t, std::vector<size_t>> entriesByPC;
  for (size_t i = 0; i < units.size(); ++i)
    entriesByPC[units[i].pc].push_back(i);
  for (const auto &[pc, ids] : entriesByPC) {
    fprintf(output, "  case 0x%04x:\n", pc);
    for (size_t id : ids)
      fprintf(output, "    (void)a2_local_resolve(&s_local_units[%zu], &s_local_states[%zu], "
                      "s_ram);\n", id, id);
    fprintf(output, "    break;\n");
  }
  fprintf(output, "  default: break;\n  }\n}\n");
}
