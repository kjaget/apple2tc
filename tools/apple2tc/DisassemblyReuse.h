/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "apple2tc/d6502.h"

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

using DecodedInstruction = std::pair<uint16_t, CPUInst>;
using DecodedInstructionBody = std::vector<DecodedInstruction>;

inline bool disassemblyBodyRangesOverlap(
    uint32_t aStart, uint32_t aEnd, uint32_t bStart, uint32_t bEnd) {
  return aStart < bEnd && bStart < aEnd;
}

struct DisassemblyBodySignature {
  uint16_t start;
  uint32_t end;
  std::vector<uint8_t> memoryBytes;
  std::vector<uint8_t> mappingKinds;
  std::vector<uint8_t> decodeAvailability;
  std::vector<uint8_t> recordedOnly;
  std::vector<std::pair<uint16_t, std::array<uint8_t, 3>>> observedCode;
  std::vector<uint32_t> successors;
  bool invalid;
  bool misaligned;

  friend bool operator<(const DisassemblyBodySignature &a,
                        const DisassemblyBodySignature &b) {
    return std::tie(a.start, a.end, a.memoryBytes, a.mappingKinds, a.decodeAvailability,
                    a.recordedOnly, a.observedCode, a.successors, a.invalid, a.misaligned) <
           std::tie(b.start, b.end, b.memoryBytes, b.mappingKinds, b.decodeAvailability,
                    b.recordedOnly, b.observedCode, b.successors, b.invalid, b.misaligned);
  }
};

class DisassemblyBodyCache {
public:
  std::shared_ptr<const DecodedInstructionBody> find(const DisassemblyBodySignature &signature) {
    auto it = bodies_.find(signature);
    if (it == bodies_.end()) {
      ++misses_;
      return {};
    }
    ++hits_;
    return it->second;
  }

  std::shared_ptr<const DecodedInstructionBody> insert(
      DisassemblyBodySignature signature, DecodedInstructionBody body) {
    auto decoded = std::make_shared<const DecodedInstructionBody>(std::move(body));
    auto [it, inserted] = bodies_.emplace(std::move(signature), decoded);
    return inserted ? std::move(decoded) : it->second;
  }

  size_t hits() const {
    return hits_;
  }
  size_t misses() const {
    return misses_;
  }

private:
  std::map<DisassemblyBodySignature, std::shared_ptr<const DecodedInstructionBody>> bodies_;
  size_t hits_ = 0;
  size_t misses_ = 0;
};
