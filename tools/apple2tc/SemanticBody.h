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
#include <optional>
#include <vector>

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
enum class EvidenceSource : uint8_t { InputImage, FirstExecution, SavedSegment };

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
  uint16_t address;
  uint8_t value;
  EvidenceSource source;
  std::optional<size_t> generation;
};

struct EntryEvidence {
  size_t candidate;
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

} // namespace semantic_body
