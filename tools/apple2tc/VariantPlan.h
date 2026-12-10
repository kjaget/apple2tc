/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "SemanticBody.h"

#include <cstdint>
#include <map>
#include <set>
#include <vector>

class Disas;

namespace variant_plan {

using StateCode = std::vector<std::map<uint16_t, CPUInst>>;

StateCode collectStateCode(const std::vector<Disas *> &states);
std::set<uint16_t> computeDynamicOperands(const std::vector<Disas *> &states);
std::set<uint16_t> computeDynamicOperands(
    const std::vector<Disas *> &states, const StateCode &stateCode);

inline std::set<uint16_t> variableSites(const semantic_body::SharedEvidence &evidence) {
  std::set<uint16_t> sites;
  for (const auto &[address, opcodes] : evidence.changedOpcodes)
    if (address < 0xC000)
      sites.insert(address);
  return sites;
}

} // namespace variant_plan
