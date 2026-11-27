/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "LocalValidityShadow.h"
#include "LocalValidityIndex.h"
#include "LocalValidityUnits.h"

#include <algorithm>
#include <map>
#include <tuple>

void emitLocalValidityShadow(FILE *output, const semantic_body::Inventory &inventory) {
  const std::vector<LocalValidityUnit> units = buildLocalValidityUnits(inventory);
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
