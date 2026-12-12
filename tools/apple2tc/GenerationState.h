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
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace generation_state {

inline constexpr size_t kAddressSpaceSize = 0x10000;

/// Card RAM is projected separately (plan Section 5.4). Its addresses are
/// offsets into the three card RAM stores, laid out one after another:
/// bank 1 at 0x0000-0x0FFF, bank 2 at 0x1000-0x1FFF, high RAM at 0x2000-0x3FFF.
inline constexpr uint16_t kCardBank1Base = 0x0000;
inline constexpr uint16_t kCardBank2Base = 0x1000;
inline constexpr uint16_t kCardHighBase = 0x2000;
inline constexpr size_t kCardRAMSize = 0x4000;

struct Projection {
  std::vector<uint16_t> touched;
  std::vector<int16_t> values;
  /// Card RAM offsets (see kCardBank1Base) that generation segments touch, sorted.
  std::vector<uint16_t> cardTouched;
  std::vector<int16_t> cardValues;
};

class PackedMemoryMapping {
public:
  PackedMemoryMapping() {
    words_.fill(0);
  }

  enum class State : uint8_t {
    Unmapped = 0,
    Writable = 1,
    ReadOnly = 2,
  };

  void setRange(uint16_t from, uint16_t to, State state) {
    if (to < from)
      throw std::invalid_argument("memory mapping range is reversed");
    for (uint32_t address = from;; ++address) {
      set(static_cast<uint16_t>(address), state);
      if (address == to)
        break;
    }
  }

  State get(uint16_t address) const {
    const size_t word = address >> 5;
    const unsigned shift = (address & 31u) * 2u;
    return static_cast<State>((words_[word] >> shift) & 3u);
  }

  void set(uint16_t address, State state) {
    const size_t word = address >> 5;
    const unsigned shift = (address & 31u) * 2u;
    words_[word] &= ~(uint64_t{3} << shift);
    words_[word] |= static_cast<uint64_t>(state) << shift;
  }

private:
  std::array<uint64_t, 2048> words_{};
};

struct ByteObservation {
  int16_t value = -1;
  std::optional<bool> writability;
  friend bool operator==(const ByteObservation &left,
                         const ByteObservation &right) {
    return left.value == right.value &&
           left.writability == right.writability;
  }
};

struct GenerationObservation {
  std::string sourcePath;
  unsigned representativeIndex = 0;
  Projection projection;
  std::vector<uint32_t> compactBlockHandles;
  std::map<uint16_t, ByteObservation> extraBytes;
  std::set<std::string> sourceAliases;

  [[nodiscard]] bool hasKnownByte(uint16_t address) const {
    const auto index = projectionIndex(address);
    if (index)
      return projection.values[*index] >= 0;
    const auto extra = extraBytes.find(address);
    return extra != extraBytes.end() && extra->second.value >= 0;
  }

  [[nodiscard]] std::optional<uint8_t> readByte(uint16_t address) const {
    const auto index = projectionIndex(address);
    if (index && projection.values[*index] >= 0)
      return static_cast<uint8_t>(projection.values[*index]);
    const auto extra = extraBytes.find(address);
    if (extra != extraBytes.end() && extra->second.value >= 0)
      return static_cast<uint8_t>(extra->second.value);
    return std::nullopt;
  }

  [[nodiscard]] std::optional<bool> memoryWritability(uint16_t address) const {
    const auto index = projectionIndex(address);
    if (index && projection.values[*index] >= 0)
      return std::optional<bool>{true};
    const auto extra = extraBytes.find(address);
    if (extra != extraBytes.end())
      return extra->second.writability;
    return std::nullopt;
  }

  void setExtraByte(uint16_t address, int16_t value,
                    std::optional<bool> writability) {
    if (value < -1 || value > 0xFF)
      throw std::invalid_argument("generation observation contains an invalid byte");
    extraBytes[address] = {value, writability};
  }

private:
  [[nodiscard]] std::optional<size_t> projectionIndex(uint16_t address) const {
    const auto found = std::lower_bound(
        projection.touched.begin(), projection.touched.end(), address);
    if (found == projection.touched.end() || *found != address)
      return std::nullopt;
    const size_t index = static_cast<size_t>(found - projection.touched.begin());
    if (index >= projection.values.size())
      throw std::logic_error("generation observation has mismatched projection vectors");
    return index;
  }
};

struct InternResult {
  size_t representative;
  bool inserted;
};

struct ObservationInternResult {
  size_t observation;
  bool inserted;
};

class ObservationInterner {
public:
  ObservationInternResult intern(GenerationObservation observation) {
    for (size_t index = 0; index < observations_.size(); ++index) {
      if (sameObservation(observations_[index], observation)) {
        if (!observation.sourcePath.empty())
          observations_[index].sourceAliases.insert(observation.sourcePath);
        return {index, false};
      }
    }
    const size_t index = observations_.size();
    if (!observation.sourcePath.empty())
      observation.sourceAliases.insert(observation.sourcePath);
    observations_.push_back(std::move(observation));
    return {index, true};
  }

  size_t size() const {
    return observations_.size();
  }

  const GenerationObservation &observation(size_t index) const {
    return observations_.at(index);
  }

private:
  static bool sameObservation(
      const GenerationObservation &left,
      const GenerationObservation &right) {
    return left.projection.touched == right.projection.touched &&
           left.projection.values == right.projection.values &&
           left.compactBlockHandles == right.compactBlockHandles &&
           left.extraBytes == right.extraBytes;
  }

  std::vector<GenerationObservation> observations_;
};

struct RepresentativeMap {
  std::vector<unsigned> representatives;
  std::vector<unsigned> stateToRepresentative;
  std::vector<uint16_t> touched;
  std::vector<std::vector<int16_t>> values;
  /// Card RAM offsets and, per representative, their values.
  std::vector<uint16_t> cardTouched;
  std::vector<std::vector<int16_t>> cardValues;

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

/// Set one byte of a projection. The address must be touched by the projection.
inline void setProjectionByte(Projection &projection, uint16_t address, uint8_t value) {
  if (projection.values.size() != projection.touched.size())
    throw std::logic_error("generation projection has mismatched touched and value counts");
  const auto found =
      std::lower_bound(projection.touched.begin(), projection.touched.end(), address);
  if (found == projection.touched.end() || *found != address)
    throw std::logic_error("projection byte address is not touched");
  projection.values[found - projection.touched.begin()] = value;
}

/// Apply one card segment: `offset` is a card RAM offset (see kCardBank1Base).
inline void applyCardSegment(
    Projection &projection, uint16_t offset, const std::vector<uint8_t> &bytes) {
  if (bytes.size() > kCardRAMSize - offset)
    throw std::out_of_range("card segment exceeds its store");
  if (projection.cardValues.size() != projection.cardTouched.size())
    throw std::logic_error("generation projection has mismatched card touched and value counts");
  const auto first = std::lower_bound(
      projection.cardTouched.begin(), projection.cardTouched.end(), offset);
  const size_t start = first - projection.cardTouched.begin();
  for (size_t i = 0; i < bytes.size(); ++i) {
    const size_t at = start + i;
    if (at >= projection.cardTouched.size() ||
        projection.cardTouched[at] != static_cast<uint16_t>(offset + i))
      throw std::logic_error("card segment offset is missing from projection");
    projection.cardValues[at] = bytes[i];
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
  for (int16_t value : projection.cardValues) {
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

  /// A representative is the main values followed by the card values, so two
  /// states that differ only in card RAM are different representatives.
  InternResult intern(const Projection &projection) {
    if (projection.values.size() != projection.touched.size() ||
        projection.cardValues.size() != projection.cardTouched.size())
      throw std::logic_error("generation projection has mismatched touched and value counts");
    const uint64_t hash = hashFunction_(projection);
    std::vector<int16_t> key = projection.values;
    key.insert(key.end(), projection.cardValues.begin(), projection.cardValues.end());
    auto &bucket = buckets_[hash];
    for (size_t candidate : bucket)
      if (representatives_[candidate] == key)
        return {candidate, false};

    const size_t index = representatives_.size();
    representatives_.push_back(std::move(key));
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
