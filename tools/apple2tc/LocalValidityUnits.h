/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "SemanticBody.h"
#include "apple2tc/local-validity.h"

#include <algorithm>
#include <set>
#include <string>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

struct LocalCodeViewIdentity {
  std::string sourceFile;
  uint16_t pc;
  uint16_t blockPC;
  semantic_body::EntryKind kind;
  semantic_body::DecodeContext context;

  friend bool operator==(const LocalCodeViewIdentity &a, const LocalCodeViewIdentity &b) {
    return a.sourceFile == b.sourceFile && a.pc == b.pc && a.blockPC == b.blockPC &&
           a.kind == b.kind &&
           a.context == b.context;
  }
};

struct LocalCodeProvenance {
  size_t candidate;

  friend bool operator==(const LocalCodeProvenance &a, const LocalCodeProvenance &b) {
    return a.candidate == b.candidate;
  }
};

struct LocalCodeOption {
  size_t body;
  std::vector<a2_local_constraint_t> changes;
  bool complete;
  bool executionBacked;
  std::vector<LocalCodeProvenance> provenance;
};

class LocalCodeViewError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

class LocalCodeView {
public:
  LocalCodeView(std::string_view sourceFile, size_t body,
                const semantic_body::BodyDescriptor &descriptor,
                const std::vector<a2_local_constraint_t> &constraints, bool complete,
                bool executionBacked, LocalCodeProvenance provenance)
      : identity_{std::string(sourceFile), descriptor.entry.pc, descriptor.entry.blockPC,
                  descriptor.entry.kind,
                  descriptor.context},
        fixedConstraints_(normalize(constraints)) {
    options_.push_back({body, {}, complete, executionBacked, {provenance}});
  }

  size_t insert(std::string_view sourceFile, size_t body,
                const semantic_body::BodyDescriptor &descriptor,
                const std::vector<a2_local_constraint_t> &constraints, bool complete,
                bool executionBacked, LocalCodeProvenance provenance) {
    if (identity_.sourceFile.compare(sourceFile) != 0 || !matchesDescriptor(descriptor))
      throw LocalCodeViewError("local code option changes entry identity or mapping context");

    const auto normalizedConstraints = normalize(constraints);
    for (size_t i = 0; i < options_.size(); ++i)
      if (options_[i].body == body && options_[i].complete == complete &&
          sameConstraints(materialize(i), normalizedConstraints)) {
        options_[i].executionBacked |= executionBacked;
        addProvenance(options_[i].provenance, provenance);
        return i;
      }

    std::vector<a2_local_constraint_t> changes;
    for (const auto &fixed : fixedConstraints_) {
      auto current = std::lower_bound(
          normalizedConstraints.begin(), normalizedConstraints.end(), fixed.address,
          [](const a2_local_constraint_t &constraint, uint16_t address) {
            return constraint.address < address;
          });
      if (current == normalizedConstraints.end() || current->address != fixed.address ||
          !sameConstraint(fixed, *current))
        changes.push_back(current != normalizedConstraints.end() &&
                                  current->address == fixed.address
                              ? *current
                              : a2_local_constraint_t{fixed.address, 0, false, true});
    }
    for (const auto &current : normalizedConstraints) {
      auto fixed = std::lower_bound(
          fixedConstraints_.begin(), fixedConstraints_.end(), current.address,
          [](const a2_local_constraint_t &constraint, uint16_t address) {
            return constraint.address < address;
          });
      if (fixed == fixedConstraints_.end() || fixed->address != current.address)
        changes.push_back(current);
    }
    std::sort(changes.begin(), changes.end(), [](const auto &a, const auto &b) {
      return a.address < b.address;
    });
    options_.push_back({body, std::move(changes), complete, executionBacked, {provenance}});
    return options_.size() - 1;
  }

  const LocalCodeViewIdentity &identity() const {
    return identity_;
  }

  const std::vector<a2_local_constraint_t> &fixedConstraints() const {
    return fixedConstraints_;
  }

  const std::vector<LocalCodeOption> &options() const {
    return options_;
  }

  std::vector<a2_local_constraint_t> materialize(size_t option) const {
    if (option >= options_.size())
      throw LocalCodeViewError("local code option ID is out of range");
    std::vector<a2_local_constraint_t> result;
    const auto &changes = options_[option].changes;
    size_t fixedIndex = 0;
    size_t changeIndex = 0;
    while (fixedIndex < fixedConstraints_.size() || changeIndex < changes.size()) {
      if (changeIndex == changes.size() ||
          (fixedIndex < fixedConstraints_.size() &&
           fixedConstraints_[fixedIndex].address < changes[changeIndex].address)) {
        result.push_back(fixedConstraints_[fixedIndex++]);
      } else if (fixedIndex == fixedConstraints_.size() ||
                 changes[changeIndex].address < fixedConstraints_[fixedIndex].address) {
        result.push_back(changes[changeIndex++]);
      } else {
        result.push_back(changes[changeIndex++]);
        ++fixedIndex;
      }
    }
    return result;
  }

private:
  static void addProvenance(std::vector<LocalCodeProvenance> &target,
                            LocalCodeProvenance provenance) {
    if (std::find(target.begin(), target.end(), provenance) == target.end())
      target.push_back(provenance);
  }

  bool matchesDescriptor(const semantic_body::BodyDescriptor &descriptor) const {
    return identity_.pc == descriptor.entry.pc &&
           identity_.blockPC == descriptor.entry.blockPC &&
           identity_.kind == descriptor.entry.kind && identity_.context == descriptor.context;
  }

  static std::vector<a2_local_constraint_t>
  normalize(const std::vector<a2_local_constraint_t> &input) {
    std::vector<a2_local_constraint_t> constraints = input;
    std::sort(constraints.begin(), constraints.end(), [](const auto &a, const auto &b) {
      return a.address < b.address;
    });
    for (size_t i = 1; i < constraints.size(); ++i)
      if (constraints[i - 1].address == constraints[i].address)
        throw LocalCodeViewError("local code option contains duplicate byte constraints");
    return constraints;
  }

  static bool sameConstraint(const a2_local_constraint_t &a,
                             const a2_local_constraint_t &b) {
    return a.address == b.address && a.known == b.known && a.ignored == b.ignored &&
           (!a.known || a.expected == b.expected);
  }

  static bool sameConstraints(const std::vector<a2_local_constraint_t> &a,
                              const std::vector<a2_local_constraint_t> &b) {
    if (a.size() != b.size())
      return false;
    for (size_t i = 0; i < a.size(); ++i)
      if (!sameConstraint(a[i], b[i]))
        return false;
    return true;
  }

  LocalCodeViewIdentity identity_;
  std::vector<a2_local_constraint_t> fixedConstraints_;
  std::vector<LocalCodeOption> options_;
};

struct LocalValiditySignature {
  size_t body;
  std::vector<a2_local_constraint_t> constraints;
  bool complete;
};

struct LocalValidityUnit {
  uint16_t pc;
  uint16_t blockPC;
  semantic_body::EntryKind kind;
  bool languageCard;
  std::vector<LocalCodeView> codeViews;
};

struct LocalCodeOptionRef {
  size_t body;
  // Non-owning; the containing LocalValidityUnit must outlive this reference.
  const LocalCodeView *view;
  size_t optionIndex;
  bool complete;
  bool executionBacked;

  std::vector<a2_local_constraint_t> materialize() const {
    return view->materialize(optionIndex);
  }
};

std::vector<LocalCodeOptionRef> localCodeOptions(const LocalValidityUnit &unit);

std::vector<LocalValiditySignature>
materializeLocalValiditySignatures(const LocalValidityUnit &unit);

bool isUnexecutedInvalidOpcode(const semantic_body::Inventory &inventory, uint16_t pc,
                               uint8_t opcode);
bool isUnexecutedOpcodeAlternative(const semantic_body::Inventory &inventory, uint16_t pc,
                                   uint8_t opcode, const std::set<uint8_t> &supportedOpcodes);
bool isUnexecutedOpcodeAlternative(const semantic_body::SharedEvidence &evidence, uint16_t pc,
                                   uint8_t opcode, const std::set<uint8_t> &supportedOpcodes);

std::vector<LocalValidityUnit> buildLocalValidityUnits(
    const semantic_body::Inventory &inventory,
    const std::set<uint16_t> *dynamicInstructions = nullptr,
    std::set<std::pair<size_t, uint16_t>> *filteredUnexecutedEntries = nullptr);
