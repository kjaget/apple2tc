/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace generation_state {

inline constexpr size_t kAddressSpaceSize = 0x10000;

struct Projection {
  std::vector<uint16_t> touched;
  std::vector<int16_t> values;
};

struct InternResult {
  size_t representative;
  bool inserted;
};

struct RepresentativeMap {
  std::vector<unsigned> representatives;
  std::vector<unsigned> stateToRepresentative;
  std::vector<uint16_t> touched;
  std::vector<std::vector<int16_t>> values;
  std::vector<std::vector<uint32_t>> byteProvenance;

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
    Projection &projection, uint16_t address, const std::vector<uint8_t> &bytes) {
  if (bytes.size() > kAddressSpaceSize - address)
    throw std::out_of_range("generation segment exceeds address space");
  if (projection.values.size() != projection.touched.size())
    throw std::logic_error("generation projection has mismatched touched and value counts");

  const auto first = std::lower_bound(
      projection.touched.begin(), projection.touched.end(), address);
  const size_t offset = first - projection.touched.begin();
  for (size_t i = 0; i < bytes.size(); ++i) {
    const uint32_t current = static_cast<uint32_t>(address) + i;
    if (offset + i >= projection.touched.size() ||
        projection.touched[offset + i] != current)
      throw std::logic_error("generation segment address is missing from projection");
    projection.values[offset + i] = bytes[i];
  }
}

inline uint64_t hashSnapshot(const Projection &projection) {
  uint64_t hash = 14695981039346656037ull;
  auto addByte = [&hash](uint8_t byte) {
    hash ^= byte;
    hash *= 1099511628211ull;
  };

  for (int16_t value : projection.values) {
    const uint16_t encoded = static_cast<uint16_t>(value);
    addByte(static_cast<uint8_t>(encoded));
    addByte(static_cast<uint8_t>(encoded >> 8));
  }
  return hash;
}

class Canonicalizer {
public:
  using HashFunction = uint64_t (*)(const Projection &);

  explicit Canonicalizer(HashFunction hashFunction = hashSnapshot)
      : hashFunction_(hashFunction) {}

  InternResult intern(const Projection &projection) {
    if (projection.values.size() != projection.touched.size())
      throw std::logic_error("generation projection has mismatched touched and value counts");
    const uint64_t hash = hashFunction_(projection);
    auto &bucket = buckets_[hash];
    for (size_t candidate : bucket)
      if (representatives_[candidate] == projection.values)
        return {candidate, false};

    const size_t index = representatives_.size();
    representatives_.push_back(projection.values);
    bucket.push_back(index);
    return {index, true};
  }

  size_t size() const {
    return representatives_.size();
  }

  const std::vector<int16_t> &representative(size_t index) const {
    return representatives_.at(index);
  }

  std::vector<std::vector<int16_t>> releaseRepresentatives() {
    return std::move(representatives_);
  }

private:
  HashFunction hashFunction_;
  std::vector<std::vector<int16_t>> representatives_{};
  std::unordered_map<uint64_t, std::vector<size_t>> buckets_{};
};

} // namespace generation_state
