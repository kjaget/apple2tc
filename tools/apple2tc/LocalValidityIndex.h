/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "apple2tc/local-validity.h"

#include <map>
#include <set>
#include <vector>

struct LocalValidityIndex {
  std::vector<a2_local_index_entry_t> entries;
  std::vector<size_t> dependents;

  a2_local_index_t view() const {
    return {entries.data(), entries.size(), dependents.data(), dependents.size()};
  }
};

inline LocalValidityIndex buildLocalValidityIndex(const std::vector<a2_local_unit_t> &units) {
  std::map<uint16_t, std::set<size_t>> addressUnits;
  for (size_t unitIndex = 0; unitIndex < units.size(); ++unitIndex) {
    const auto &unit = units[unitIndex];
    for (size_t i = 0; i < unit.signature_count; ++i) {
      const auto &signature = unit.signatures[i];
      for (size_t j = 0; j < signature.constraint_count; ++j)
        addressUnits[signature.constraints[j].address].insert(unitIndex);
    }
  }
  LocalValidityIndex result;
  for (const auto &[address, dependents] : addressUnits) {
    result.entries.push_back({address, result.dependents.size(), dependents.size()});
    result.dependents.insert(result.dependents.end(), dependents.begin(), dependents.end());
  }
  return result;
}

inline LocalValidityIndex
buildLocalValidityIndex(const std::vector<a2_local_sparse_unit_t> &units) {
  std::map<uint16_t, std::set<size_t>> addressUnits;
  for (size_t unitIndex = 0; unitIndex < units.size(); ++unitIndex) {
    const auto &unit = units[unitIndex];
    for (size_t viewIndex = 0; viewIndex < unit.view_count; ++viewIndex) {
      const auto &view = unit.views[viewIndex];
      for (size_t i = 0; i < view.fixed_constraint_count; ++i)
        addressUnits[view.fixed_constraints[i].address].insert(unitIndex);
      for (size_t i = 0; i < view.option_count; ++i)
        for (size_t j = 0; j < view.options[i].change_count; ++j)
          addressUnits[view.options[i].changes[j].address].insert(unitIndex);
    }
  }
  LocalValidityIndex result;
  for (const auto &[address, dependents] : addressUnits) {
    result.entries.push_back({address, result.dependents.size(), dependents.size()});
    result.dependents.insert(result.dependents.end(), dependents.begin(), dependents.end());
  }
  return result;
}
