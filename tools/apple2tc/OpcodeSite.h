/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "GenerationState.h"
#include "apple2tc/d6502.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace generation_state {

struct OpcodeSiteVariant {
  uint8_t opcode = 0;
  CPUInstKind kind = CPUInstKind::INVALID;
  CPUAddrMode addressingMode = CPUAddrMode::_invalid;
  uint8_t instructionSize = 0;
  std::array<uint8_t, 2> staticOperandBytes{};
  uint8_t staticOperandByteCount = 0;

  friend bool operator==(const OpcodeSiteVariant &a, const OpcodeSiteVariant &b) {
    return a.opcode == b.opcode && a.kind == b.kind &&
           a.addressingMode == b.addressingMode &&
           a.instructionSize == b.instructionSize &&
           a.staticOperandBytes == b.staticOperandBytes &&
           a.staticOperandByteCount == b.staticOperandByteCount;
  }
};

struct OpcodeSiteVariants {
  std::vector<OpcodeSiteVariant> variants;
  bool firstObservationIncomplete = false;
  std::vector<size_t> incompleteGenerations;

  bool opcodeVaries() const {
    if (variants.size() < 2)
      return false;
    const uint8_t firstOpcode = variants.front().opcode;
    return std::any_of(variants.begin() + 1, variants.end(), [firstOpcode](const auto &variant) {
      return variant.opcode != firstOpcode;
    });
  }
};

inline std::optional<OpcodeSiteVariant> makeOpcodeSiteVariant(
    uint16_t address, const CodeByteObservation &observation, bool dynamicOperands) {
  if (observation.byteCount == 0)
    throw std::runtime_error("empty observed instruction at $" + std::to_string(address));

  const uint8_t opcodeByte = observation.bytes[0];
  const CPUOpcode opcode = decodeOpcode(opcodeByte);
  if (opcode.kind == CPUInstKind::INVALID) {
    char message[96];
    std::snprintf(
        message,
        sizeof(message),
        "unknown opcode $%02X observed at $%04X",
        opcodeByte,
        address);
    throw std::runtime_error(message);
  }

  const unsigned size = cpuInstSize(opcode.addrMode);
  if (!dynamicOperands && observation.byteCount < size)
    return std::nullopt;

  OpcodeSiteVariant variant;
  variant.opcode = opcodeByte;
  variant.kind = opcode.kind;
  variant.addressingMode = opcode.addrMode;
  variant.instructionSize = static_cast<uint8_t>(size);
  if (!dynamicOperands) {
    variant.staticOperandByteCount = static_cast<uint8_t>(size - 1);
    for (unsigned i = 1; i < size; ++i)
      variant.staticOperandBytes[i - 1] = observation.bytes[i];
  }
  return variant;
}

inline OpcodeSiteVariants collectObservedOpcodeSiteVariants(
    const OpcodeSiteEvidence &evidence, bool dynamicOperands) {
  OpcodeSiteVariants result;
  auto add = [&](const CodeByteObservation &observation, std::optional<size_t> generation) {
    auto variant = makeOpcodeSiteVariant(evidence.address, observation, dynamicOperands);
    if (!variant) {
      if (generation)
        result.incompleteGenerations.push_back(*generation);
      else
        result.firstObservationIncomplete = true;
      return;
    }
    if (std::find(result.variants.begin(), result.variants.end(), *variant) ==
        result.variants.end())
      result.variants.push_back(*variant);
  };

  if (evidence.firstObserved)
    add(*evidence.firstObserved, std::nullopt);
  for (const auto &saved : evidence.savedSegments)
    add(saved.code, saved.generation);
  return result;
}

inline const OpcodeSiteVariant &requireKnownOpcodeSiteVariant(
    const std::vector<OpcodeSiteVariant> &knownVariants,
    uint16_t address,
    const CodeByteObservation &observation,
    bool dynamicOperands) {
  const auto variant = makeOpcodeSiteVariant(address, observation, dynamicOperands);
  if (!variant)
    throw std::runtime_error(
        "incomplete static operands for opcode site at $" + std::to_string(address));
  const auto it = std::find(knownVariants.begin(), knownVariants.end(), *variant);
  if (it == knownVariants.end()) {
    char message[112];
    std::snprintf(
        message,
        sizeof(message),
        "unobserved opcode variant $%02X at $%04X",
        variant->opcode,
        address);
    throw std::runtime_error(message);
  }
  return *it;
}

} // namespace generation_state
