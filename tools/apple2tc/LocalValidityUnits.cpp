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
bool sameSignature(const LocalValiditySignature &a, const LocalValiditySignature &b) {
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
} // namespace

std::vector<LocalValidityUnit> buildLocalValidityUnits(
    const semantic_body::Inventory &inventory,
    const std::set<uint16_t> *dynamicInstructions) {
  using namespace semantic_body;
  using Identity = std::tuple<uint16_t, uint16_t, EntryKind, bool>;
  std::map<Identity, std::vector<LocalValiditySignature>> grouped;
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
      auto &signatures = grouped[identity];
      if (std::none_of(signatures.begin(), signatures.end(), [&](const LocalValiditySignature &s) {
            return sameSignature(s, signature);
          }))
        signatures.push_back(std::move(signature));
    }
  std::vector<LocalValidityUnit> units;
  for (auto &[identity, signatures] : grouped)
    units.push_back({std::get<0>(identity), std::get<1>(identity), std::get<2>(identity),
                     std::get<3>(identity), std::move(signatures)});
  if (units.empty())
    throw std::runtime_error("local validity inventory has no entries");
  return units;
}
