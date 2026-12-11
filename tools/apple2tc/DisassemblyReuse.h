/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "apple2tc/d6502.h"

#include <cstdint>
#include <map>
#include <memory>
#include <tuple>
#include <unordered_map>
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
  uint64_t contextHash;
  uint64_t bodyHash = 0;

  friend bool operator==(const DisassemblyBodySignature &a,
                         const DisassemblyBodySignature &b) {
    return a.start == b.start && a.end == b.end &&
           a.memoryBytes == b.memoryBytes &&
           a.contextHash == b.contextHash &&
           a.bodyHash == b.bodyHash;
  }

  friend bool operator<(const DisassemblyBodySignature &a,
                        const DisassemblyBodySignature &b) {
    return std::tie(a.start, a.end, a.memoryBytes, a.contextHash) <
           std::tie(b.start, b.end, b.memoryBytes, b.contextHash);
  }
};

inline uint64_t hashDisassemblyBodySignature(
    const DisassemblyBodySignature &signature) {
  uint64_t hash = signature.bodyHash ? signature.bodyHash
                                     : 14695981039346656037ull;
  const auto mix = [&hash](uint64_t value) {
    hash ^= value;
    hash *= 1099511628211ull;
  };
  mix(signature.start);
  mix(signature.end);
  mix(signature.contextHash);
  mix(signature.memoryBytes.size());
  for (uint8_t byte : signature.memoryBytes)
    mix(byte);
  return hash;
}

class DisassemblyBodyCache {
public:
  using HashFunction = uint64_t (*)(const DisassemblyBodySignature &);

  explicit DisassemblyBodyCache(HashFunction hashFunction =
                                    hashDisassemblyBodySignature)
      : hashFunction_(hashFunction) {}

  std::shared_ptr<const DecodedInstructionBody> find(const DisassemblyBodySignature &signature) {
    auto bucket = bodies_.find(hashFunction_(signature));
    if (bucket == bodies_.end()) {
      ++misses_;
      return {};
    }
    for (const auto &entry : bucket->second)
      if (entry.signature == signature) {
        ++hits_;
        return entry.body;
      }
    ++misses_;
    return {};
  }

  std::shared_ptr<const DecodedInstructionBody> insert(
      DisassemblyBodySignature signature, DecodedInstructionBody body) {
    auto &bucket = bodies_[hashFunction_(signature)];
    for (const auto &entry : bucket)
      if (entry.signature == signature)
        return entry.body;
    auto decoded = std::make_shared<const DecodedInstructionBody>(std::move(body));
    bucket.push_back({std::move(signature), decoded});
    return decoded;
  }

  size_t hits() const {
    return hits_;
  }

  size_t misses() const {
    return misses_;
  }

private:
  struct Entry {
    DisassemblyBodySignature signature;
    std::shared_ptr<const DecodedInstructionBody> body;
  };

  HashFunction hashFunction_;
  std::unordered_map<uint64_t, std::vector<Entry>> bodies_;
  size_t hits_ = 0;
  size_t misses_ = 0;
};
