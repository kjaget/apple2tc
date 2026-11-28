/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "SemanticBody.h"
#include "apple2tc/local-validity.h"

#include <set>
#include <vector>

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
  std::vector<LocalValiditySignature> signatures;
};

std::vector<LocalValidityUnit> buildLocalValidityUnits(
    const semantic_body::Inventory &inventory,
    const std::set<uint16_t> *dynamicInstructions = nullptr);
