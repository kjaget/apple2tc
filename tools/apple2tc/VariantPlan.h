/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "apple2tc/d6502.h"
#include "GenerationState.h"
#include "ReplacementRegions.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <stdexcept>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

class Disas;

namespace variant_plan {

using Instruction = std::pair<uint16_t, CPUInst>;

enum class BlockMemoryKind : uint8_t {
  Immutable,
  Mutable,
  Crossing,
};

template <typename ReadWritability>
inline BlockMemoryKind classifyBlockMemory(
    uint16_t from, uint16_t to, ReadWritability readWritability) {
  if (to < from)
    throw std::invalid_argument("block memory range is empty or reversed");
  std::optional<bool> first;
  bool same = true;
  for (uint32_t address = from;; ++address) {
    const auto writability = readWritability(static_cast<uint16_t>(address));
    if (!writability) {
      same = false;
      if (address == to)
        break;
      continue;
    }
    if (!first)
      first = writability;
    else if (*first != *writability)
      same = false;
    if (address == to)
      break;
  }
  if (same && first && !*first)
    return BlockMemoryKind::Immutable;
  if (same && first && *first)
    return BlockMemoryKind::Mutable;
  return BlockMemoryKind::Crossing;
}

struct BlockInstructions {
  uint16_t entry;
  std::vector<Instruction> instructions;
  std::vector<uint32_t> successors;
  bool misaligned;
  bool invalid;
};

struct BorrowedBlockInstructions {
  uint16_t entry;
  const std::vector<Instruction> &instructions;
  std::array<uint32_t, 2> successors{};
  uint8_t successorCount = 0;
  bool misaligned;
  bool invalid;
};

struct VirtualBlock {
  uint16_t entry;
  uint16_t sourceBlock;
  size_t instructionBegin;
  size_t instructionEnd;
  std::array<uint32_t, 2> successors{};
  uint8_t successorCount = 0;
  bool misaligned;
  bool invalid;
  std::optional<uint16_t> fallthroughEntry;
  uint32_t sourceSlot = 0;
};

using StateVirtualBlocks = std::vector<std::vector<VirtualBlock>>;
using DecodedSourceBlockKey = std::pair<size_t, uint16_t>;

struct DecodedSourceBlock {
  const std::vector<Instruction> *borrowed = nullptr;
  std::shared_ptr<const std::vector<Instruction>> owned;

  const std::vector<Instruction> &instructions() const {
    if (borrowed)
      return *borrowed;
    if (owned)
      return *owned;
    throw std::invalid_argument("decoded source block has no instruction storage");
  }
};

using DecodedSourceBlocks = std::map<DecodedSourceBlockKey, DecodedSourceBlock>;

struct Planner {
  using InstructionIterator = std::vector<Instruction>::const_iterator;
  using InstructionRange = std::pair<InstructionIterator, InstructionIterator>;

  StateVirtualBlocks virtualBlocks;
  std::vector<std::vector<DecodedSourceBlock>> stateSourceSlots;
  DecodedSourceBlocks decodedSourceBlocks;

  const std::vector<Instruction> &sourceInstructions(size_t stateIndex, uint32_t sourceSlot) const {
    if (stateIndex >= stateSourceSlots.size() ||
        sourceSlot >= stateSourceSlots[stateIndex].size())
      throw std::invalid_argument("virtual block has no state source slot");
    return stateSourceSlots[stateIndex][sourceSlot].instructions();
  }

  const std::vector<Instruction> &sourceInstructions(size_t stateIndex, uint16_t sourceBlock) const {
    const auto found = decodedSourceBlocks.find({stateIndex, sourceBlock});
    if (found == decodedSourceBlocks.end())
      throw std::invalid_argument("virtual block has no cached source compact block");
    return found->second.instructions();
  }

  InstructionRange instructionRange(size_t stateIndex, const VirtualBlock &virtualBlock) const {
    const auto &instructions =
        stateIndex < stateSourceSlots.size() &&
                virtualBlock.sourceSlot < stateSourceSlots[stateIndex].size()
            ? sourceInstructions(stateIndex, virtualBlock.sourceSlot)
            : sourceInstructions(stateIndex, virtualBlock.sourceBlock);
    if (virtualBlock.instructionBegin > virtualBlock.instructionEnd ||
        virtualBlock.instructionEnd > instructions.size())
      throw std::invalid_argument("virtual block instruction range is invalid");
    return {instructions.begin() + virtualBlock.instructionBegin,
            instructions.begin() + virtualBlock.instructionEnd};
  }
};

inline std::vector<VirtualBlock> splitVirtualBlock(
    const BlockInstructions &block, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries);

struct InstKey {
  uint16_t pc;
  CPUInstKind kind;
  CPUAddrMode addrMode;
  uint8_t size;
  uint16_t operand;

  friend bool operator==(const InstKey &a, const InstKey &b) {
    return a.pc == b.pc && a.kind == b.kind && a.addrMode == b.addrMode &&
           a.size == b.size && a.operand == b.operand;
  }

  friend bool operator<(const InstKey &a, const InstKey &b) {
    return std::tie(a.pc, a.kind, a.addrMode, a.size, a.operand) <
           std::tie(b.pc, b.kind, b.addrMode, b.size, b.operand);
  }
};

struct BodyKey {
  std::vector<InstKey> insts;
  std::vector<uint32_t> successors;
  bool misaligned;
  bool invalid;

  friend bool operator==(const BodyKey &a, const BodyKey &b) {
    return a.insts == b.insts && a.successors == b.successors &&
           a.misaligned == b.misaligned && a.invalid == b.invalid;
  }

  friend bool operator<(const BodyKey &a, const BodyKey &b) {
    return std::tie(a.insts, a.successors, a.misaligned, a.invalid) <
           std::tie(b.insts, b.successors, b.misaligned, b.invalid);
  }
};

inline uint64_t hashBodyKey(const BodyKey &key) {
  uint64_t hash = 14695981039346656037ULL;
  const auto mix = [&hash](uint64_t value) {
    hash ^= value;
    hash *= 1099511628211ULL;
  };
  mix(key.insts.size());
  for (const InstKey &inst : key.insts) {
    mix(inst.pc);
    mix(static_cast<uint64_t>(inst.kind));
    mix(static_cast<uint64_t>(inst.addrMode));
    mix(inst.size);
    mix(inst.operand);
  }
  mix(key.successors.size());
  for (uint32_t successor : key.successors)
    mix(successor);
  mix(key.misaligned);
  mix(key.invalid);
  return hash;
}

struct BodySource {
  size_t stateIndex;
  size_t virtualBlockIndex;
};

struct BodyInventory {
  std::vector<BodyKey> bodyKeys;
  std::unordered_map<uint64_t, std::vector<int>> bodyBuckets;
  std::vector<BodySource> bodySource;
  std::vector<std::vector<int>> stateBodyIds;
  uint64_t internAttempts = 0;

  int intern(BodyKey key, BodySource source) {
    const uint64_t hash = hashBodyKey(key);
    return internWithHash(std::move(key), source, hash);
  }

  int internWithHash(BodyKey key, BodySource source, uint64_t hash) {
    ++internAttempts;
    auto &bucket = bodyBuckets[hash];
    for (int bodyId : bucket)
      if (bodyKeys[static_cast<size_t>(bodyId)] == key)
        return bodyId;
    if (bodySource.size() >= static_cast<size_t>(std::numeric_limits<int>::max()))
      throw std::overflow_error("too many generated bodies");

    const int bodyId = static_cast<int>(bodySource.size());
    bodyKeys.push_back(std::move(key));
    bucket.push_back(bodyId);
    bodySource.push_back(source);
    return bodyId;
  }
};

constexpr int kInvalidBody = -1;

enum class SiteTableKind : uint8_t { Plain, Table, Unsupported };

struct SiteObservations {
  std::vector<int> bodyIds;
  std::vector<uint8_t> bytes;
};

struct EntrySiteTable {
  SiteTableKind kind = SiteTableKind::Unsupported;
  std::vector<uint16_t> addrs;
  std::map<std::vector<uint8_t>, int> rows;
  std::optional<int> plainBody;
  std::string unsupportedReason;
};

/// Address to byte pairs that a plain entry checks before its body runs (plan A4).
/// Each byte is the kept body's byte at that address; a state the planner dropped
/// differs from it at one of these addresses.
using PlainEntryGuard = std::map<uint16_t, uint8_t>;

/// The addresses a body reads from memory below $C000, skipping dynamic operands.
template <typename Iterator>
inline std::set<uint16_t> plainEntryAddresses(Iterator begin, Iterator end,
                                              const std::set<uint16_t> &dynamicOperands) {
  std::set<uint16_t> addresses;
  for (auto it = begin; it != end; ++it) {
    const auto &[pc, inst] = *it;
    for (unsigned offset = 0; offset < inst.size; ++offset) {
      if (offset > 0 && dynamicOperands.count(pc))
        continue;
      const uint32_t address = static_cast<uint32_t>(pc) + offset;
      if (address >= 0xC000)
        break;
      addresses.insert(static_cast<uint16_t>(address));
    }
  }
  return addresses;
}

/// A small set of checks such that every dropped variant has at least one checked
/// address where it differs from the kept body. Greedy: repeatedly check the address
/// that the most unhit variants differ at (lowest address on a tie). The result has
/// at most one check per variant, and one check when a single address is shared.
inline PlainEntryGuard hittingSetGuard(const std::vector<PlainEntryGuard> &variants) {
  PlainEntryGuard guard;
  std::vector<bool> hit(variants.size(), false);
  size_t remaining = 0;
  for (size_t i = 0; i < variants.size(); ++i) {
    if (variants[i].empty())
      hit[i] = true;
    else
      ++remaining;
  }
  while (remaining > 0) {
    std::map<uint16_t, size_t> counts;
    for (size_t i = 0; i < variants.size(); ++i)
      if (!hit[i])
        for (const auto &[address, value] : variants[i])
          ++counts[address];
    uint16_t best = 0;
    size_t bestCount = 0;
    for (const auto &[address, count] : counts)
      if (count > bestCount) {
        best = address;
        bestCount = count;
      }
    for (size_t i = 0; i < variants.size(); ++i)
      if (!hit[i] && variants[i].count(best)) {
        hit[i] = true;
        --remaining;
      }
    // Every variant that differs at `best` holds the kept body's byte there.
    for (const auto &variant : variants)
      if (variant.count(best)) {
        guard[best] = variant.at(best);
        break;
      }
  }
  return guard;
}

/// Adds to \p guard the kept state's byte at each address where \p dropped differs.
template <typename Kept, typename Dropped>
inline void addDroppedDifferences(PlainEntryGuard &guard, const Kept &kept,
                                  const Dropped &dropped,
                                  const std::set<uint16_t> &addresses) {
  for (uint16_t address : addresses)
    if (dropped.peek(address) != kept.peek(address))
      guard.emplace(address, kept.peek(address));
}

struct SiteTableInventory {
  std::map<uint16_t, EntrySiteTable> entries;
  std::set<std::pair<size_t, uint16_t>> filteredUnexecutedEntries;
  /// Per plain entry: one difference map (address to the kept byte) for each
  /// dropped variant that differs from the kept body (plan A4).
  std::map<uint16_t, std::vector<PlainEntryGuard>> droppedVariants;
  /// Plain entries with a dropped variant: the checks the kept body makes, from
  /// hittingSetGuard() over droppedVariants (plan A4).
  std::map<uint16_t, PlainEntryGuard> guardedPlainEntries;
  uint64_t candidateObservations = 0;
  uint64_t duplicateObservations = 0;
  uint64_t finalRows = 0;
};

struct OpcodeEvidence {
  std::map<uint16_t, std::set<uint8_t>> changedOpcodes;
  std::map<uint16_t, std::set<uint8_t>> executedOpcodes;
};

OpcodeEvidence collectOpcodeEvidence(
    const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes);
OpcodeEvidence collectOpcodeEvidence(
    const std::vector<Disas *> &states,
    const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence,
    uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes);

/// Whether an instruction may access the $C080-$C08F language-card switches
/// (plan 5.5, T5), so that the instruction after it must be re-dispatched under
/// the new mapping. Only instructions that address memory can: immediate,
/// implied, accumulator, relative and zero-page modes cannot reach $C08x, and
/// JMP/JSR absolute transfer control without reading their operand. A dynamic
/// operand (read at run time) may hold any address, so it counts for the modes
/// that address memory through an operand.
inline bool mayAccessLanguageCardSwitch(CPUInst inst, bool dynamicOperand) {
  const auto inSwitches = [](uint32_t address) { return address >= 0xC080 && address <= 0xC08F; };
  switch (inst.addrMode) {
  case CPUAddrMode::Abs:
    if (inst.kind == CPUInstKind::JMP || inst.kind == CPUInstKind::JSR)
      return false;
    return dynamicOperand || inSwitches(inst.operand);
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
    // base + index (0..255) can reach the range from 255 bytes below it
    return dynamicOperand || (inst.operand >= 0xC080 - 255 && inst.operand <= 0xC08F);
  case CPUAddrMode::Ind:
    // JMP (ptr) reads its pointer at ptr and ptr + 1, and nothing else
    return dynamicOperand || inSwitches(inst.operand) || inSwitches(inst.operand + 1u);
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    // the effective address comes from zero-page contents
    return true;
  default:
    return false;
  }
}

inline bool hasExecutedValidOpcode(const std::set<uint8_t> &executed) {
  return std::any_of(executed.begin(), executed.end(), [](uint8_t opcode) {
    return decodeOpcode(opcode).kind != CPUInstKind::INVALID;
  });
}

inline bool isUnexecutedInvalidEntryOpcode(
    const OpcodeEvidence &evidence, uint16_t entry, uint16_t instructionPC,
    uint8_t opcode) {
  if (decodeOpcode(opcode).kind != CPUInstKind::INVALID)
    return false;
  const auto observed = evidence.executedOpcodes.find(entry);
  if (instructionPC != entry || observed == evidence.executedOpcodes.end() ||
      observed->second.count(opcode))
    return false;
  return hasExecutedValidOpcode(observed->second);
}

/// True when a state has no recorded content at `entry` (unmapped: never seen
/// and not seeded, so it reads as the initial fill) and the recording executed a
/// valid opcode there. A state that has not loaded the code yet (an empty overlay
/// region) is like this; it cannot run the entry. If it does at run time, the
/// fixed-entry check fails closed. A byte that is known (the recording wrote it)
/// is never discarded here, since that is a real variant.
inline bool isUnexecutedUnmappedEntryOpcode(
    const OpcodeEvidence &evidence, uint16_t entry, bool entryKnown, uint8_t opcode) {
  if (entryKnown)
    return false;
  const auto observed = evidence.executedOpcodes.find(entry);
  return observed != evidence.executedOpcodes.end() && !observed->second.count(opcode) &&
      hasExecutedValidOpcode(observed->second);
}

inline bool isUnexecutedInvalidOpcode(
    const OpcodeEvidence &evidence, uint16_t pc, uint8_t opcode) {
  if (decodeOpcode(opcode).kind != CPUInstKind::INVALID)
    return false;
  const auto observed = evidence.executedOpcodes.find(pc);
  if (observed == evidence.executedOpcodes.end() || observed->second.count(opcode))
    return false;
  return hasExecutedValidOpcode(observed->second);
}

template <typename ReadByte>
inline void setSiteObservation(
    SiteObservations &observations, size_t row, const std::vector<uint16_t> &siteAddresses,
    int bodyId, ReadByte readByte) {
  if (row >= observations.bodyIds.size() ||
      (siteAddresses.size() != 0 &&
       observations.bodyIds.size() >
           std::numeric_limits<size_t>::max() / siteAddresses.size()) ||
      observations.bytes.size() != observations.bodyIds.size() * siteAddresses.size())
    throw std::invalid_argument("site observation storage has mismatched dimensions");
  observations.bodyIds[row] = bodyId;
  const size_t offset = row * siteAddresses.size();
  for (size_t site = 0; site < siteAddresses.size(); ++site)
    observations.bytes[offset + site] = readByte(siteAddresses[site]);
}

struct DynamicOperandStats {
  uint64_t candidatePcs = 0;
  uint64_t shapeRecords = 0;
  uint64_t instructionVisits = 0;
};

std::set<uint16_t> computeDynamicOperands(
    const std::vector<Disas *> &states,
    DynamicOperandStats *stats = nullptr);
/// \p ownsSourceBlock, when set, skips the source blocks whose entry it rejects
/// (replacement-region units plan only the entries inside their region).
/// \p isSplitEntry, when set, names entries this unit does not own but where a
/// fall-through run must still end: a unit's block that falls into a neighbouring
/// unit's entry (e.g. a replacement region) is split before that entry.
Planner collectVirtualBlocks(
    const std::vector<Disas *> &states, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const std::function<bool(uint16_t)> &ownsSourceBlock = {},
    const std::function<bool(uint16_t)> &isSplitEntry = {});
inline void addSourceBlock(
    Planner &planner, size_t stateIndex, BlockInstructions block,
    const std::set<uint16_t> &variableSites, const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries = nullptr) {
  if (stateIndex >= planner.virtualBlocks.size())
    throw std::invalid_argument("source block state index is invalid");
  auto virtualBlocks = splitVirtualBlock(block, variableSites, dynamicOperands, sharedBlockEntries);
  const DecodedSourceBlockKey key{stateIndex, block.entry};
  auto owned = std::make_shared<const std::vector<Instruction>>(
      std::move(block.instructions));
  if (!planner.decodedSourceBlocks.emplace(key, DecodedSourceBlock{nullptr, owned}).second)
    throw std::invalid_argument("source compact block was decoded more than once");
  if (stateIndex >= planner.stateSourceSlots.size())
    planner.stateSourceSlots.resize(stateIndex + 1);
  const uint32_t sourceSlot =
      static_cast<uint32_t>(planner.stateSourceSlots[stateIndex].size());
  planner.stateSourceSlots[stateIndex].push_back(
      DecodedSourceBlock{nullptr, owned});
  for (auto &virtualBlock : virtualBlocks)
    virtualBlock.sourceSlot = sourceSlot;
  auto &stateBlocks = planner.virtualBlocks[stateIndex];
  stateBlocks.insert(
      stateBlocks.end(), std::make_move_iterator(virtualBlocks.begin()),
      std::make_move_iterator(virtualBlocks.end()));
}

inline void addBorrowedSourceBlock(
    Planner &planner, size_t stateIndex, BlockInstructions block,
    const std::vector<Instruction> *borrowed,
    const std::set<uint16_t> &variableSites, const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries = nullptr) {
  if (!borrowed)
    throw std::invalid_argument("borrowed source block is null");
  if (stateIndex >= planner.virtualBlocks.size())
    throw std::invalid_argument("source block state index is invalid");
  auto virtualBlocks =
      splitVirtualBlock(block, variableSites, dynamicOperands, sharedBlockEntries);
  const DecodedSourceBlockKey key{stateIndex, block.entry};
  if (!planner.decodedSourceBlocks
           .emplace(key, DecodedSourceBlock{borrowed, nullptr})
           .second)
    throw std::invalid_argument("source compact block was decoded more than once");
  auto &stateBlocks = planner.virtualBlocks[stateIndex];
  stateBlocks.insert(
      stateBlocks.end(), std::make_move_iterator(virtualBlocks.begin()),
      std::make_move_iterator(virtualBlocks.end()));
}
inline void addBorrowedBlockView(
    Planner &planner, size_t stateIndex, const BorrowedBlockInstructions &block,
    const std::set<uint16_t> &variableSites, const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries = nullptr);
inline BodyKey makeBodyKey(
    const std::vector<Instruction> &instructions, const VirtualBlock &block,
    const std::set<uint16_t> &dynamicOperands) {
  if (block.instructionBegin > block.instructionEnd ||
      block.instructionEnd > instructions.size())
    throw std::invalid_argument("virtual block instruction range is invalid");

  std::vector<uint32_t> successors;
  successors.reserve(block.successorCount);
  for (uint8_t i = 0; i < block.successorCount; ++i)
    successors.push_back(block.successors[i]);
  // A block ending in an absolute JMP or JSR whose operand is dynamic reads its target
  // at run time; the target recorded for one state is not part of the body.
  if (block.instructionBegin < block.instructionEnd) {
    const auto &[lastPC, last] = instructions[block.instructionEnd - 1];
    if ((last.kind == CPUInstKind::JMP || last.kind == CPUInstKind::JSR) &&
        last.addrMode == CPUAddrMode::Abs &&
        dynamicOperands.count(lastPC))
      successors.clear();
  }
  // Likewise a conditional branch with a dynamic operand: its taken target.
  if (block.instructionBegin < block.instructionEnd && successors.size() == 2) {
    const auto &[lastPC, last] = instructions[block.instructionEnd - 1];
    if (last.addrMode == CPUAddrMode::Rel && dynamicOperands.count(lastPC))
      successors[1] = 0;
  }
  // `invalid` says that the block falls into an invalid successor. The body is
  // the same instructions either way (the successor is dispatched by its own
  // entry), so it must not make two otherwise equal bodies differ.
  BodyKey key{{}, std::move(successors), block.misaligned, false};
  key.insts.reserve(block.instructionEnd - block.instructionBegin);
  for (size_t i = block.instructionBegin; i < block.instructionEnd; ++i) {
    const auto &[pc, inst] = instructions[i];
    key.insts.push_back(
        {pc, inst.kind, inst.addrMode, inst.size,
         dynamicOperands.count(pc) ? uint16_t{0} : inst.operand});
  }
  return key;
}
BodyInventory internBodies(
    const std::vector<Disas *> &states, const Planner &planner,
    const std::set<uint16_t> &dynamicOperands);
SiteTableInventory buildSiteTables(
    const std::vector<Disas *> &states, const Planner &planner,
    const BodyInventory &bodies, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const OpcodeEvidence &evidence);

inline std::set<uint16_t> sitesIn(
    const std::vector<Instruction> &instructions, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands) {
  std::set<uint16_t> sites;
  for (const auto &[pc, inst] : instructions)
    for (unsigned offset = 0; offset < inst.size; ++offset) {
      const uint32_t address = static_cast<uint32_t>(pc) + offset;
      if (address > 0xffff)
        break;
      const uint16_t byteAddress = static_cast<uint16_t>(address);
      if (variableSites.count(byteAddress) && (offset == 0 || !dynamicOperands.count(pc)))
        sites.insert(byteAddress);
    }
  return sites;
}
template <typename Iterator>
inline std::set<uint16_t> sitesIn(
      Iterator begin, Iterator end, const std::set<uint16_t> &variableSites,
      const std::set<uint16_t> &dynamicOperands) {
    std::set<uint16_t> sites;
    for (auto instruction = begin; instruction != end; ++instruction) {
      const auto &[pc, inst] = *instruction;
      for (unsigned offset = 0; offset < inst.size; ++offset) {
        const uint32_t address = static_cast<uint32_t>(pc) + offset;
        if (address > 0xffff)
          break;
        const uint16_t byteAddress = static_cast<uint16_t>(address);
        if (variableSites.count(byteAddress) && (offset == 0 || !dynamicOperands.count(pc)))
          sites.insert(byteAddress);
      }
    }
    return sites;
}

inline EntrySiteTable buildEntrySiteTable(
    const std::vector<uint16_t> &siteAddresses,
    const SiteObservations &observations) {
  EntrySiteTable result;
  if (observations.bodyIds.empty()) {
    result.unsupportedReason = "entry has no state observations";
    return result;
  }

  if (!std::is_sorted(siteAddresses.begin(), siteAddresses.end()) ||
      std::adjacent_find(siteAddresses.begin(), siteAddresses.end()) != siteAddresses.end())
    throw std::invalid_argument("site addresses must be sorted and unique");
  if (siteAddresses.size() != 0 &&
      observations.bodyIds.size() > std::numeric_limits<size_t>::max() / siteAddresses.size())
    throw std::length_error("site observation storage is too large");
  if (observations.bytes.size() != observations.bodyIds.size() * siteAddresses.size())
    throw std::invalid_argument("site observation storage has mismatched dimensions");
  if (std::find(observations.bodyIds.begin(), observations.bodyIds.end(), kInvalidBody) !=
      observations.bodyIds.end()) {
    SiteObservations validObservations;
    for (size_t row = 0; row < observations.bodyIds.size(); ++row) {
      if (observations.bodyIds[row] == kInvalidBody)
        continue;
      validObservations.bodyIds.push_back(observations.bodyIds[row]);
      const size_t offset = row * siteAddresses.size();
      validObservations.bytes.insert(
          validObservations.bytes.end(),
          observations.bytes.begin() + static_cast<std::ptrdiff_t>(offset),
          observations.bytes.begin() +
              static_cast<std::ptrdiff_t>(offset + siteAddresses.size()));
    }
    return buildEntrySiteTable(siteAddresses, validObservations);
  }
  std::vector<size_t> reducedSites(siteAddresses.size());
  for (size_t site = 0; site < reducedSites.size(); ++site)
    reducedSites[site] = site;

  const size_t maxSize = std::numeric_limits<size_t>::max();
  if (observations.bodyIds.size() > maxSize / 2)
    throw std::length_error("too many site observations");
  size_t bucketCount = 1;
  const size_t requiredBuckets = observations.bodyIds.size() * 2;
  while (bucketCount < requiredBuckets) {
    if (bucketCount > maxSize / 2)
      throw std::length_error("too many site observations");
    bucketCount *= 2;
  }
  const size_t emptyBucket = maxSize;
  std::vector<size_t> buckets(bucketCount, emptyBucket);
  const auto sameTuple = [&](size_t left, size_t right, size_t excludedSite) {
    const size_t leftOffset = left * siteAddresses.size();
    const size_t rightOffset = right * siteAddresses.size();
    for (size_t i = 0; i < reducedSites.size(); ++i) {
      if (i == excludedSite)
        continue;
      if (observations.bytes[leftOffset + reducedSites[i]] !=
          observations.bytes[rightOffset + reducedSites[i]])
        return false;
    }
    return true;
  };
  const auto makeRows = [&](size_t excludedSite) {
    std::fill(buckets.begin(), buckets.end(), emptyBucket);
    for (size_t row = 0; row < observations.bodyIds.size(); ++row) {
      uint64_t hash = 14695981039346656037ULL;
      const size_t offset = row * siteAddresses.size();
      for (size_t i = 0; i < reducedSites.size(); ++i) {
        if (i == excludedSite)
          continue;
        hash ^= observations.bytes[offset + reducedSites[i]];
        hash *= 1099511628211ULL;
      }
      size_t bucket = static_cast<size_t>(hash) & (bucketCount - 1);
      while (buckets[bucket] != emptyBucket) {
        const size_t previous = buckets[bucket];
        if (sameTuple(row, previous, excludedSite)) {
          if (observations.bodyIds[row] != observations.bodyIds[previous])
            return false;
          break;
        }
        bucket = (bucket + 1) & (bucketCount - 1);
      }
      if (buckets[bucket] == emptyBucket)
        buckets[bucket] = row;
    }
    return true;
  };

  if (!makeRows(maxSize)) {
    result.unsupportedReason = "site bytes do not distinguish bodies";
    return result;
  }
  // Try to drop the highest addresses first, so the sites that stay are the
  // lowest ones: the entry opcode is inside every body of the entry, while a
  // later site may lie beyond the end of one body, where its byte in a state is
  // arbitrary and a run-time row match would depend on it.
  for (size_t reverse = siteAddresses.size(); reverse-- > 0;) {
    const size_t site = reverse;
    const auto selected =
        std::lower_bound(reducedSites.begin(), reducedSites.end(), site);
    if (selected == reducedSites.end() || *selected != site)
      continue;
    const size_t selectedIndex = static_cast<size_t>(selected - reducedSites.begin());
    if (makeRows(selectedIndex))
      reducedSites.erase(selected);
  }

  if (reducedSites.size() > 8) {
    result.unsupportedReason = "entry requires more than eight site bytes";
    return result;
  }

  result.addrs.reserve(reducedSites.size());
  for (size_t site : reducedSites)
    result.addrs.push_back(siteAddresses[site]);
  for (size_t row = 0; row < observations.bodyIds.size(); ++row) {
    std::vector<uint8_t> tuple;
    tuple.reserve(reducedSites.size());
    const size_t offset = row * siteAddresses.size();
    for (size_t site : reducedSites)
      tuple.push_back(observations.bytes[offset + site]);
    result.rows.emplace(std::move(tuple), observations.bodyIds[row]);
  }
  if (result.rows.size() > 255) {
    result.unsupportedReason = "entry requires more than 255 variant rows";
    result.rows.clear();
    result.addrs.clear();
    return result;
  }

  std::set<int> validBodies;
  for (const auto &[tuple, bodyId] : result.rows) {
    (void)tuple;
    validBodies.insert(bodyId);
  }
  if (validBodies.size() == 1) {
    result.kind = SiteTableKind::Plain;
    result.plainBody = *validBodies.begin();
    result.rows.clear();
  } else {
    result.kind = SiteTableKind::Table;
  }
  return result;
}

inline bool instructionWritesMemory(CPUInst inst) {
  switch (inst.kind) {
  case CPUInstKind::ASL:
  case CPUInstKind::LSR:
  case CPUInstKind::ROL:
  case CPUInstKind::ROR:
    return inst.addrMode != CPUAddrMode::A;
  case CPUInstKind::BRK:
  case CPUInstKind::DEC:
  case CPUInstKind::INC:
  case CPUInstKind::JSR:
  case CPUInstKind::PHA:
  case CPUInstKind::PHP:
  case CPUInstKind::STA:
  case CPUInstKind::STX:
  case CPUInstKind::STY:
    return true;
  default:
    return false;
  }
}

inline void addSuffixSite(std::vector<uint16_t> &suffixSites, uint16_t address) {
  const auto site = std::lower_bound(suffixSites.begin(), suffixSites.end(), address);
  if (site == suffixSites.end() || *site != address)
    suffixSites.insert(site, address);
}

template <typename OrderedSites>
inline auto suffixLowerBound(const OrderedSites &suffixBytes, uint16_t address) {
  return std::lower_bound(suffixBytes.begin(), suffixBytes.end(), address);
}

inline auto suffixLowerBound(const std::set<uint16_t> &suffixBytes, uint16_t address) {
  return suffixBytes.lower_bound(address);
}

template <typename OrderedSites>
inline bool memoryWriteMayHitSuffix(CPUInst inst, const OrderedSites &suffixBytes) {
  if (suffixBytes.empty())
    return false;

  const auto containsRange = [&suffixBytes](uint16_t start, uint16_t end) {
    const auto it = suffixLowerBound(suffixBytes, start);
    return it != suffixBytes.end() && *it <= end;
  };
  const auto containsAddress = [&suffixBytes](uint16_t address) {
    const auto it = suffixLowerBound(suffixBytes, address);
    return it != suffixBytes.end() && *it == address;
  };
  if (inst.kind == CPUInstKind::BRK || inst.kind == CPUInstKind::JSR ||
      inst.kind == CPUInstKind::PHA || inst.kind == CPUInstKind::PHP)
    return containsRange(0x0100, 0x01ff);

  switch (inst.addrMode) {
  case CPUAddrMode::Abs:
    return containsAddress(inst.operand);
  case CPUAddrMode::Zpg:
    return containsAddress(static_cast<uint8_t>(inst.operand));
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
    if (static_cast<uint32_t>(inst.operand) + 0xff <= 0xffff)
      return containsRange(inst.operand, static_cast<uint16_t>(inst.operand + 0xff));
    return containsRange(inst.operand, 0xffff) ||
           containsRange(0, static_cast<uint16_t>(inst.operand + 0xff));
  case CPUAddrMode::Zpg_X:
  case CPUAddrMode::Zpg_Y:
    return containsRange(0, 0x00ff);
  case CPUAddrMode::Ind:
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    return true;
  case CPUAddrMode::A:
  case CPUAddrMode::Imm:
  case CPUAddrMode::Implied:
  case CPUAddrMode::Rel:
  case CPUAddrMode::_last:
  case CPUAddrMode::_invalid:
    return true;
  }
  return true;
}

inline std::vector<VirtualBlock> splitVirtualBlock(
    const BlockInstructions &block, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries = nullptr) {
  const size_t instructionCount = block.instructions.size();
  std::vector<bool> splitAfter(instructionCount, false);
  std::vector<uint16_t> suffixSites;
  for (size_t i = instructionCount; i-- > 0;) {
    const auto &[pc, inst] = block.instructions[i];
    if (i + 1 < instructionCount && sharedBlockEntries &&
        sharedBlockEntries->count(block.instructions[i + 1].first))
      splitAfter[i] = true;
    if (i + 1 < instructionCount && !suffixSites.empty() &&
        instructionWritesMemory(inst) &&
        (dynamicOperands.count(pc) || memoryWriteMayHitSuffix(inst, suffixSites)))
      splitAfter[i] = true;

    for (unsigned offset = 0; offset < inst.size; ++offset) {
      const uint32_t address = static_cast<uint32_t>(pc) + offset;
      if (address > 0xffff)
        break;
      if (variableSites.count(static_cast<uint16_t>(address)) &&
          (offset == 0 || !dynamicOperands.count(pc)))
        addSuffixSite(suffixSites, static_cast<uint16_t>(address));
    }
  }

  std::vector<VirtualBlock> result;
  if (instructionCount == 0) {
    std::array<uint32_t, 2> successors{};
    const uint8_t successorCount =
        static_cast<uint8_t>(std::min<size_t>(block.successors.size(), successors.size()));
    for (uint8_t i = 0; i < successorCount; ++i)
      successors[i] = block.successors[i];
    result.push_back(
        {block.entry, block.entry, 0, 0, successors, successorCount,
         block.misaligned, block.invalid, std::nullopt});
    return result;
  }

  size_t rangeStart = 0;
  for (size_t i = 0; i < instructionCount; ++i) {
    if (i + 1 < instructionCount && !splitAfter[i])
      continue;

    VirtualBlock virtualBlock{
        block.instructions[rangeStart].first,
        block.entry,
        rangeStart,
        i + 1,
        {},
        0,
        rangeStart == 0 && block.misaligned,
        i + 1 == instructionCount && block.invalid,
        std::nullopt,
    };
    if (i + 1 < instructionCount) {
      const uint16_t nextEntry = block.instructions[i + 1].first;
      virtualBlock.successors[0] = nextEntry;
      virtualBlock.successorCount = 1;
      virtualBlock.fallthroughEntry = nextEntry;
    } else {
      virtualBlock.successorCount =
          static_cast<uint8_t>(std::min<size_t>(block.successors.size(), 2));
      for (uint8_t successor = 0; successor < virtualBlock.successorCount; ++successor)
        virtualBlock.successors[successor] = block.successors[successor];
      if (!block.successors.empty() && block.successors.front() < 0x10000)
        virtualBlock.fallthroughEntry = static_cast<uint16_t>(block.successors.front());
    }
    result.push_back(std::move(virtualBlock));
    rangeStart = i + 1;
  }
  return result;
}

inline std::vector<VirtualBlock> splitVirtualBlock(
    const BorrowedBlockInstructions &block, const std::set<uint16_t> &variableSites,
    const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries = nullptr) {
  const size_t instructionCount = block.instructions.size();
  std::vector<bool> splitAfter(instructionCount, false);
  std::vector<uint16_t> suffixSites;
  for (size_t i = instructionCount; i-- > 0;) {
    const auto &[pc, inst] = block.instructions[i];
    if (i + 1 < instructionCount && sharedBlockEntries &&
        sharedBlockEntries->count(block.instructions[i + 1].first))
      splitAfter[i] = true;
    if (i + 1 < instructionCount && !suffixSites.empty() &&
        instructionWritesMemory(inst) &&
        (dynamicOperands.count(pc) || memoryWriteMayHitSuffix(inst, suffixSites)))
      splitAfter[i] = true;
    for (unsigned offset = 0; offset < inst.size; ++offset) {
      const uint32_t address = static_cast<uint32_t>(pc) + offset;
      if (address > 0xffff)
        break;
      if (variableSites.count(static_cast<uint16_t>(address)) &&
          (offset == 0 || !dynamicOperands.count(pc)))
        addSuffixSite(suffixSites, static_cast<uint16_t>(address));
    }
  }

  std::vector<VirtualBlock> result;
  if (instructionCount == 0) {
    result.push_back(
        {block.entry, block.entry, 0, 0, block.successors, block.successorCount,
         block.misaligned, block.invalid, std::nullopt});
    return result;
  }
  size_t rangeStart = 0;
  for (size_t i = 0; i < instructionCount; ++i) {
    if (i + 1 < instructionCount && !splitAfter[i])
      continue;
    VirtualBlock virtualBlock{
        block.instructions[rangeStart].first,
        block.entry,
        rangeStart,
        i + 1,
        {},
        0,
        rangeStart == 0 && block.misaligned,
        i + 1 == instructionCount && block.invalid,
        std::nullopt,
    };
    if (i + 1 < instructionCount) {
      const uint16_t nextEntry = block.instructions[i + 1].first;
      virtualBlock.successors[0] = nextEntry;
      virtualBlock.successorCount = 1;
      virtualBlock.fallthroughEntry = nextEntry;
    } else {
      virtualBlock.successors = block.successors;
      virtualBlock.successorCount = block.successorCount;
      if (block.successorCount && block.successors[0] < 0x10000)
        virtualBlock.fallthroughEntry = static_cast<uint16_t>(block.successors[0]);
    }
    result.push_back(std::move(virtualBlock));
    rangeStart = i + 1;
  }
  return result;
}

inline void addBorrowedBlockView(
    Planner &planner, size_t stateIndex, const BorrowedBlockInstructions &block,
    const std::set<uint16_t> &variableSites, const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> *sharedBlockEntries) {
  if (!planner.virtualBlocks.size())
    throw std::invalid_argument("borrowed block planner has no states");
  if (stateIndex >= planner.virtualBlocks.size())
    throw std::invalid_argument("source block state index is invalid");
  auto virtualBlocks =
      splitVirtualBlock(block, variableSites, dynamicOperands, sharedBlockEntries);
  const DecodedSourceBlockKey key{stateIndex, block.entry};
  if (!planner.decodedSourceBlocks
           .emplace(key, DecodedSourceBlock{&block.instructions, nullptr})
           .second)
    throw std::invalid_argument("source compact block was decoded more than once");
  if (stateIndex >= planner.stateSourceSlots.size())
    planner.stateSourceSlots.resize(stateIndex + 1);
  const uint32_t sourceSlot =
      static_cast<uint32_t>(planner.stateSourceSlots[stateIndex].size());
  planner.stateSourceSlots[stateIndex].push_back(
      DecodedSourceBlock{&block.instructions, nullptr});
  for (auto &virtualBlock : virtualBlocks)
    virtualBlock.sourceSlot = sourceSlot;
  auto &stateBlocks = planner.virtualBlocks[stateIndex];
  stateBlocks.insert(
      stateBlocks.end(), std::make_move_iterator(virtualBlocks.begin()),
      std::make_move_iterator(virtualBlocks.end()));
}

/// Opcode evidence for one version of a replacement region (plan section 4.7).
/// \p global is the evidence over every state; its entries outside [lo, hi] are
/// kept. For each pc in the region that is variable globally, the unit-local
/// values are: \p localOpcodes (opcodes seen in the unit's states and in the
/// generations of the version's epochs, and the input image byte for an
/// epoch-0 version), the version's own content byte, and the recording-wide
/// values in \p recordingOpcodes that no version's content explains. The pc stays
/// variable only if more than one value remains.
inline OpcodeEvidence deriveRegionEvidence(
    const OpcodeEvidence &global, uint16_t lo, uint16_t hi,
    const std::map<uint16_t, std::set<uint8_t>> &localOpcodes,
    const std::map<uint16_t, std::set<uint8_t>> &recordingOpcodes,
    const std::vector<std::vector<int16_t>> &versionContents, size_t version) {
  OpcodeEvidence evidence;
  evidence.executedOpcodes = global.executedOpcodes;
  for (const auto &[pc, values] : global.changedOpcodes) {
    if (pc < lo || pc > hi) {
      evidence.changedOpcodes.emplace(pc, values);
      continue;
    }
    std::set<uint8_t> local;
    if (const auto found = localOpcodes.find(pc); found != localOpcodes.end())
      local.insert(found->second.begin(), found->second.end());
    const size_t index = pc - lo;
    if (version < versionContents.size() && versionContents[version][index] >= 0)
      local.insert(static_cast<uint8_t>(versionContents[version][index]));
    if (const auto found = recordingOpcodes.find(pc); found != recordingOpcodes.end()) {
      for (uint8_t opcode : found->second) {
        bool explained = false;
        for (const auto &content : versionContents)
          explained |= content[index] == opcode;
        if (!explained)
          local.insert(opcode);
      }
    }
    if (local.size() > 1)
      evidence.changedOpcodes.emplace(pc, std::move(local));
  }
  return evidence;
}

/// Run-time selector for one replacement region (plan section 4.8).
struct RegionSignature {
  bool ok = false;
  std::vector<uint16_t> sites;
  /// Row-major: one row of sites.size() bytes per entry of rowVersions.
  std::vector<uint8_t> values;
  std::vector<int> rowVersions;
  std::vector<std::string> diagnostics;
};

inline RegionSignature buildRegionSignature(
    const replacement_regions::Region &region, const replacement_regions::Options &options) {
  RegionSignature result;
  const auto attempt = [&](bool includeUninstalled) -> bool {
    std::vector<size_t> rows;
    for (size_t v = 0; v < region.versions.size(); ++v)
      if (includeUninstalled || region.versions[v].installed)
        rows.push_back(v);
    if (rows.size() < 2)
      return false;
    std::vector<uint16_t> candidates;
    for (uint32_t address = region.lo;
         address <= region.hi && candidates.size() < options.maxSignatureCandidates; ++address) {
      const size_t index = address - region.lo;
      bool known = true, differs = false;
      for (size_t row : rows) {
        const int16_t byte = region.versions[row].content[index];
        known &= byte >= 0;
        differs |= byte != region.versions[rows.front()].content[index];
      }
      if (known && differs)
        candidates.push_back(static_cast<uint16_t>(address));
    }
    if (candidates.empty())
      return false;
    SiteObservations observations;
    observations.bodyIds.resize(rows.size());
    observations.bytes.resize(rows.size() * candidates.size());
    for (size_t i = 0; i < rows.size(); ++i)
      setSiteObservation(
          observations, i, candidates, static_cast<int>(rows[i]), [&](uint16_t address) {
            return static_cast<uint8_t>(region.versions[rows[i]].content[address - region.lo]);
          });
    EntrySiteTable table = buildEntrySiteTable(candidates, observations);
    if (table.kind != SiteTableKind::Table)
      return false;
    std::vector<uint16_t> sites = table.addrs;
    // Fences: the outermost candidates make a partly copied version unlikely to match.
    for (uint16_t fence : {candidates.front(), candidates.back()})
      if (sites.size() < 8 && !std::binary_search(sites.begin(), sites.end(), fence)) {
        sites.insert(std::lower_bound(sites.begin(), sites.end(), fence), fence);
      }
    result.sites = sites;
    result.values.clear();
    result.rowVersions.clear();
    for (size_t row : rows) {
      result.rowVersions.push_back(static_cast<int>(row));
      for (uint16_t site : sites)
        result.values.push_back(static_cast<uint8_t>(region.versions[row].content[site - region.lo]));
    }
    return true;
  };

  char text[128];
  if (attempt(true)) {
    result.ok = true;
    return result;
  }
  const bool hasUninstalled = std::any_of(
      region.versions.begin(), region.versions.end(),
      [](const replacement_regions::Version &version) { return !version.installed; });
  if (hasUninstalled && attempt(false)) {
    snprintf(text, sizeof(text), "pre-installation entry is not detectable for region $%04X",
             region.lo);
    result.diagnostics.push_back(text);
    result.ok = true;
    return result;
  }
  snprintf(text, sizeof(text), "region $%04X-$%04X dropped: its versions have no signature",
           region.lo, region.hi);
  result.diagnostics.push_back(text);
  return result;
}

/// Addresses whose opcode varies. A store unit (language-card plan 5.5) also
/// plans variable sites in $D000-$FFFF, read through the mapped store.
inline std::set<uint16_t> variableSites(const OpcodeEvidence &evidence, bool storeUnit = false) {
  std::set<uint16_t> sites;
  for (const auto &[address, opcodes] : evidence.changedOpcodes)
    if (address < 0xC000 || (storeUnit && address >= 0xD000))
      sites.insert(address);
  return sites;
}

} // namespace variant_plan
