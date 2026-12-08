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
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

class Disas;

namespace semantic_body {

struct Instruction {
  uint16_t pc;
  uint8_t opcode;
  CPUInstKind kind;
  CPUAddrMode mode;
  uint8_t size;

  friend bool operator==(const Instruction &a, const Instruction &b) {
    return a.pc == b.pc && a.opcode == b.opcode && a.kind == b.kind &&
           a.mode == b.mode && a.size == b.size;
  }
};

struct OpcodeTemplate {
  std::vector<Instruction> instructions;

  friend bool operator==(const OpcodeTemplate &a, const OpcodeTemplate &b) {
    return a.instructions == b.instructions;
  }
};

enum class EntryKind : uint8_t { Block, Continuation };
enum class EdgeKind : uint8_t { FallThrough, Branch, Call, Return, Indirect };
enum class OperandKind : uint8_t { Constant, Dynamic, Unknown };
enum class MemoryKind : uint8_t { Unmapped, Writable, ReadOnly, IO };
enum class Mutability : uint8_t { Writable, ProvenImmutable, Uncertain };
enum class EvidenceSource : uint8_t { InitialImage, FirstExecution, SavedSegment, Unknown };

struct MappedByte {
  uint16_t address;
  MemoryKind kind;

  friend bool operator==(const MappedByte &a, const MappedByte &b) {
    return a.address == b.address && a.kind == b.kind;
  }
};

struct DecodeContext {
  bool languageCard;
  std::vector<MappedByte> bytes;

  friend bool operator==(const DecodeContext &a, const DecodeContext &b) {
    return a.languageCard == b.languageCard && a.bytes == b.bytes;
  }
};

struct ByteEvidence {
  uint16_t instructionPC;
  uint8_t byteOffset;
  uint16_t address;
  uint8_t value;
  EvidenceSource source;
  std::optional<size_t> generation;
  MemoryKind mapping;
  Mutability mutability;
  bool firstExecutedOpcode;
  size_t sourcePathIndex; // Index into Inventory::evidenceSourcePaths.
};

struct EntryEvidence {
  size_t opcodeTemplate;
  size_t body;
  std::vector<ByteEvidence> bytes;
};

struct Edge {
  EdgeKind kind;
  std::optional<uint16_t> target;

  friend bool operator==(const Edge &a, const Edge &b) {
    return a.kind == b.kind && a.target == b.target;
  }
};

struct OperandBinding {
  uint16_t instructionPC;
  uint8_t byteOffset;
  OperandKind kind;
  uint8_t value;

  friend bool operator==(const OperandBinding &a, const OperandBinding &b) {
    return a.instructionPC == b.instructionPC && a.byteOffset == b.byteOffset &&
           a.kind == b.kind && (a.kind != OperandKind::Constant || a.value == b.value);
  }
};

struct EntryContract {
  uint16_t pc;
  uint16_t blockPC;
  EntryKind kind;
  unsigned baseCycles;
  bool chargesBlockEntry;
  bool misaligned;
  bool invalid;
  std::vector<Edge> edges;

  friend bool operator==(const EntryContract &a, const EntryContract &b) {
    return a.pc == b.pc && a.blockPC == b.blockPC && a.kind == b.kind &&
           a.baseCycles == b.baseCycles && a.chargesBlockEntry == b.chargesBlockEntry &&
           a.misaligned == b.misaligned && a.invalid == b.invalid && a.edges == b.edges;
  }
};

struct BodyDescriptor {
  OpcodeTemplate opcodes;
  std::vector<OperandBinding> operands;
  EntryContract entry;
  DecodeContext context;

  friend bool operator==(const BodyDescriptor &a, const BodyDescriptor &b) {
    return a.opcodes == b.opcodes && a.operands == b.operands && a.entry == b.entry &&
           a.context == b.context;
  }
};

inline void hashValue(uint64_t &hash, uint64_t value) {
  for (unsigned i = 0; i < 8; ++i) {
    hash ^= (value >> (i * 8)) & 0xff;
    hash *= 1099511628211ull;
  }
}

inline uint64_t hashOpcodeTemplate(const OpcodeTemplate &body) {
  uint64_t hash = 14695981039346656037ull;
  hashValue(hash, body.instructions.size());
  for (const auto &inst : body.instructions) {
    hashValue(hash, inst.pc);
    hashValue(hash, inst.opcode);
    hashValue(hash, static_cast<uint8_t>(inst.kind));
    hashValue(hash, static_cast<uint8_t>(inst.mode));
    hashValue(hash, inst.size);
  }
  return hash;
}

inline uint64_t hashBodyDescriptorWithTemplateHash(
    const BodyDescriptor &body, uint64_t templateHash) {
  uint64_t hash = templateHash;
  hashValue(hash, body.operands.size());
  for (const auto &operand : body.operands) {
    hashValue(hash, operand.instructionPC);
    hashValue(hash, operand.byteOffset);
    hashValue(hash, static_cast<uint8_t>(operand.kind));
    if (operand.kind == OperandKind::Constant)
      hashValue(hash, operand.value);
  }
  hashValue(hash, body.entry.pc);
  hashValue(hash, body.entry.blockPC);
  hashValue(hash, static_cast<uint8_t>(body.entry.kind));
  hashValue(hash, body.entry.baseCycles);
  hashValue(hash, body.entry.chargesBlockEntry);
  hashValue(hash, body.entry.misaligned);
  hashValue(hash, body.entry.invalid);
  hashValue(hash, body.entry.edges.size());
  for (const auto &edge : body.entry.edges) {
    hashValue(hash, static_cast<uint8_t>(edge.kind));
    hashValue(hash, edge.target.has_value());
    if (edge.target)
      hashValue(hash, *edge.target);
  }
  hashValue(hash, body.context.languageCard);
  hashValue(hash, body.context.bytes.size());
  for (const auto &byte : body.context.bytes) {
    hashValue(hash, byte.address);
    hashValue(hash, static_cast<uint8_t>(byte.kind));
  }
  return hash;
}

inline uint64_t hashBodyDescriptor(const BodyDescriptor &body) {
  return hashBodyDescriptorWithTemplateHash(body, hashOpcodeTemplate(body.opcodes));
}

template <typename T> class Interner {
public:
  using HashFunction = uint64_t (*)(const T &);

  explicit Interner(HashFunction hashFunction) : hashFunction_(hashFunction) {}

  size_t intern(const T &value) {
    return intern(value, hashFunction_(value));
  }

  // The supplied hash must match the configured hash function for this value.
  size_t intern(const T &value, uint64_t hash) {
    auto &bucket = buckets_[hash];
    for (size_t id : bucket)
      if (values_[id] == value)
        return id;
    const size_t id = values_.size();
    values_.push_back(value);
    bucket.push_back(id);
    return id;
  }

  const std::vector<T> &values() const {
    return values_;
  }

private:
  HashFunction hashFunction_;
  std::vector<T> values_;
  std::unordered_map<uint64_t, std::vector<size_t>> buckets_;
};

struct Candidate {
  size_t state;
  std::optional<unsigned> generation;
  std::string sourceFile;
  std::vector<EntryEvidence> entries;
  std::vector<std::string> sourceFiles{};
};

struct MaterializedState {
  size_t state;
  std::optional<unsigned> generation;
  std::string sourceFile;
  std::vector<unsigned> sourceGenerations;
};

struct Inventory {
  Interner<OpcodeTemplate> templates{hashOpcodeTemplate};
  Interner<BodyDescriptor> bodies{hashBodyDescriptor};
  std::vector<MaterializedState> materializedStates;
  std::vector<Candidate> candidates;
  std::vector<std::string> evidenceSourcePaths;
  std::map<uint16_t, std::set<uint8_t>> changedOpcodes;
  std::map<uint16_t, std::set<uint8_t>> executedOpcodes;
};

struct SharedEvidence {
  std::map<uint16_t, std::set<uint8_t>> changedOpcodes;
  std::map<uint16_t, std::set<uint8_t>> executedOpcodes;
};

} // namespace semantic_body

class SemanticInventoryBuilder {
public:
  static semantic_body::SharedEvidence collectSharedEvidence(
      const std::vector<Disas *> &states,
      uint16_t initialAddress,
      const std::vector<uint8_t> &initialBytes);

  static semantic_body::Inventory build(
      const std::vector<Disas *> &states,
      const semantic_body::SharedEvidence &sharedEvidence,
      const std::vector<size_t> &representativeStates,
      const std::set<uint16_t> &resumePCs,
      const std::set<uint16_t> *entryFilter = nullptr,
      bool includeOverlappingContinuations = false,
      const std::vector<std::vector<size_t>> *representativeAliases = nullptr);
};
