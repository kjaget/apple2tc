/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "VariantPlan.h"

#include <cstdlib>
#include <iostream>

int main() {
  semantic_body::SharedEvidence evidence;
  evidence.changedOpcodes.emplace(0x0300, std::set<uint8_t>{0xA9, 0xA2});
  evidence.changedOpcodes.emplace(0xBFFF, std::set<uint8_t>{0xEA, 0x60});
  evidence.changedOpcodes.emplace(0xC000, std::set<uint8_t>{0xEA, 0x60});
  evidence.changedOpcodes.emplace(0xF000, std::set<uint8_t>{0xEA, 0x60});

  const auto sites = variant_plan::variableSites(evidence);
  if (sites != std::set<uint16_t>{0x0300, 0xBFFF}) {
    std::cerr << "variableSites must include changed opcodes below $C000 only\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
