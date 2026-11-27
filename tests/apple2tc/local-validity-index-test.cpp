/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "LocalValidityIndex.h"
#include "SemanticKey.h"

#include <cstdlib>
#include <iostream>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

int main() {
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
