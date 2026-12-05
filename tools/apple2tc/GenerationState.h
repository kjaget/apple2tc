/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace generation_state {

inline constexpr size_t kAddressSpaceSize = 0x10000;

enum class MemoryRangeKind : uint8_t {
  Unmapped,
  Writable,
  ReadOnly,
};

struct Snapshot {
  std::array<uint8_t, kAddressSpaceSize> memory{};
  std::array<MemoryRangeKind, kAddressSpaceSize> rangeKinds{};
  std::map<uint16_t, std::array<uint8_t, 3>> observedCode{};

  friend bool operator==(const Snapshot &a, const Snapshot &b) {
    return a.memory == b.memory && a.rangeKinds == b.rangeKinds &&
           a.observedCode == b.observedCode;
  }
};

struct InternResult {
  size_t representative;
  bool inserted;
};

struct RepresentativeMap {
  std::vector<unsigned> representatives;
  std::vector<unsigned> stateToRepresentative;

  void record(unsigned state, InternResult result) {
    if (result.inserted) {
      if (result.representative != representatives.size())
        throw std::logic_error("canonical state representative index is not sequential");
      representatives.push_back(state);
    }
    stateToRepresentative.push_back(representatives.at(result.representative));
  }
};

inline void applySegment(
    uint8_t *memory, uint16_t address, const std::vector<uint8_t> &bytes) {
  if (bytes.size() > kAddressSpaceSize - address)
    throw std::out_of_range("generation segment exceeds address space");
  for (size_t i = 0; i < bytes.size(); ++i)
    memory[address + i] = bytes[i];
}

inline void applySegment(
    Snapshot &snapshot, uint16_t address, const std::vector<uint8_t> &bytes) {
  applySegment(snapshot.memory.data(), address, bytes);
  for (size_t i = 0; i < bytes.size(); ++i) {
    const size_t current = address + i;
    if (snapshot.rangeKinds[current] == MemoryRangeKind::Unmapped)
      snapshot.rangeKinds[current] = MemoryRangeKind::Writable;
  }
}

inline uint64_t hashSnapshot(const Snapshot &snapshot) {
  uint64_t hash = 14695981039346656037ull;
  auto addByte = [&hash](uint8_t byte) {
    hash ^= byte;
    hash *= 1099511628211ull;
  };

  for (uint8_t byte : snapshot.memory)
    addByte(byte);
  for (MemoryRangeKind kind : snapshot.rangeKinds)
    addByte(static_cast<uint8_t>(kind));
  for (const auto &[address, bytes] : snapshot.observedCode) {
    addByte(static_cast<uint8_t>(address));
    addByte(static_cast<uint8_t>(address >> 8));
    for (uint8_t byte : bytes)
      addByte(byte);
  }
  return hash;
}

class Canonicalizer {
public:
  using HashFunction = uint64_t (*)(const Snapshot &);

  explicit Canonicalizer(HashFunction hashFunction = hashSnapshot)
      : hashFunction_(hashFunction) {}

  InternResult intern(const Snapshot &snapshot) {
    const uint64_t hash = hashFunction_(snapshot);
    auto &bucket = buckets_[hash];
    for (size_t candidate : bucket)
      if (representatives_[candidate] == snapshot)
        return {candidate, false};

    const size_t index = representatives_.size();
    representatives_.push_back(snapshot);
    bucket.push_back(index);
    return {index, true};
  }

  size_t size() const {
    return representatives_.size();
  }

  const Snapshot &representative(size_t index) const {
    return representatives_.at(index);
  }

private:
  HashFunction hashFunction_;
  std::vector<Snapshot> representatives_{};
  std::unordered_map<uint64_t, std::vector<size_t>> buckets_{};
};

} // namespace generation_state
