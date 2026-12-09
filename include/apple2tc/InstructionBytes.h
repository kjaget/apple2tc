/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "apple2tc/d6502.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>

class InstructionBytes {
public:
  void push_back(uint8_t byte) {
    const size_t instructionSize = size();
    if (instructionSize >= 3)
      throw std::length_error("Instruction encoding exceeds 3 bytes");
    const unsigned shift = 24 - static_cast<unsigned>(instructionSize * 8);
    encoding_ &= ~(0xFFu << shift);
    encoding_ |= static_cast<uint32_t>(byte) << shift;
    encoding_ = (encoding_ & ~0xFFu) | static_cast<uint32_t>(instructionSize + 1);
  }

  ThreeBytes bytes() const {
    return ThreeBytes{
        .d = {
            static_cast<uint8_t>(encoding_ >> 24),
            static_cast<uint8_t>(encoding_ >> 16),
            static_cast<uint8_t>(encoding_ >> 8)}};
  }

  uint8_t at(size_t index) const {
    if (index >= size())
      throw std::out_of_range("Instruction byte index out of range");
    return static_cast<uint8_t>(encoding_ >> (24 - static_cast<unsigned>(index * 8)));
  }

  uint32_t encoding() const {
    return encoding_;
  }

  size_t size() const {
    return encoding_ & 0xFF;
  }

  bool operator==(const InstructionBytes &other) const {
    return encoding_ == other.encoding_;
  }

  bool operator<(const InstructionBytes &other) const {
    return encoding_ < other.encoding_;
  }

private:
  uint32_t encoding_{0xFFFFFF00};
};
