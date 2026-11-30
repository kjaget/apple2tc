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
#include <optional>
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

struct CodeByteObservation {
  std::array<uint8_t, 3> bytes{};
  uint8_t byteCount = 0;
};

struct SavedCodeObservation {
  size_t generation;
  CodeByteObservation code;
};

struct OpcodeSiteEvidence {
  uint16_t address;
  std::optional<CodeByteObservation> inputImage;
  std::optional<CodeByteObservation> firstObserved;
  std::vector<SavedCodeObservation> savedSegments;
};

/// Collect byte evidence at instruction starts without treating its sources as
/// interchangeable. `inputImage` must describe the original loaded image,
/// before first observations or generation segments are applied.
template <typename FirstInstructions, typename Generations>
std::vector<OpcodeSiteEvidence> collectOpcodeSiteEvidence(
    const Snapshot &inputImage,
    const FirstInstructions &firstInstructions,
    const Generations &generations) {
  std::map<uint16_t, OpcodeSiteEvidence> sites;
  for (const auto &[address, instruction] : firstInstructions) {
    OpcodeSiteEvidence evidence;
    evidence.address = address;
    evidence.firstObserved.emplace();
    evidence.firstObserved->byteCount = 3;
    for (size_t i = 0; i < 3; ++i)
      evidence.firstObserved->bytes[i] = instruction.bytes.d[i];

    CodeByteObservation inputBytes;
    for (size_t i = 0; i < 3 && static_cast<size_t>(address) + i < kAddressSpaceSize; ++i) {
      const size_t current = static_cast<size_t>(address) + i;
      if (inputImage.rangeKinds[current] == MemoryRangeKind::Unmapped)
        break;
      inputBytes.bytes[i] = inputImage.memory[current];
      ++inputBytes.byteCount;
    }
    if (inputBytes.byteCount)
      evidence.inputImage = inputBytes;
    sites.emplace(address, std::move(evidence));
  }

  for (size_t generation = 0; generation < generations.size(); ++generation) {
    for (const auto &segment : generations[generation].code) {
      if (segment.bytes.size() > kAddressSpaceSize - segment.addr)
        throw std::out_of_range("generation segment exceeds address space");
      const size_t segmentEnd = static_cast<size_t>(segment.addr) + segment.bytes.size();
      for (auto site = sites.lower_bound(segment.addr);
           site != sites.end() && site->first < segmentEnd;
           ++site) {
        const size_t offset = site->first - segment.addr;
        CodeByteObservation savedBytes;
        const size_t count = std::min<size_t>(3, segment.bytes.size() - offset);
        for (size_t i = 0; i < count; ++i)
          savedBytes.bytes[i] = segment.bytes[offset + i];
        savedBytes.byteCount = static_cast<uint8_t>(count);
        site->second.savedSegments.push_back({generation, savedBytes});
      }
    }
  }

  std::vector<OpcodeSiteEvidence> result;
  result.reserve(sites.size());
  for (auto &[address, evidence] : sites) {
    (void)address;
    result.push_back(std::move(evidence));
  }
  return result;
}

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
