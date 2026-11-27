/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "SemanticBody.h"

#include <cstdlib>
#include <iostream>

using namespace semantic_body;

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

int main() {
  const BodyDescriptor body{
      {{{0x0300, 0xa9, CPUInstKind::LDA, CPUAddrMode::Imm, 2},
        {0x0302, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
      {{0x0300, 1, OperandKind::Constant, 0x11}},
      {0x0300, 0x0300, EntryKind::Block, 8, true, false, false,
       {{EdgeKind::Return, std::nullopt}}},
      {false, {{0x0300, MemoryKind::Writable}, {0x0301, MemoryKind::Writable}}}};
  BodyDescriptor other = body;
  check(body == other, "identical descriptors compare equal");

  other.operands[0].value = 0x22;
  check(body.opcodes == other.opcodes && !(body == other),
        "different static bindings share a template but not a specialization");
  other.operands[0].kind = OperandKind::Dynamic;
  BodyDescriptor dynamic = body;
  dynamic.operands[0].kind = OperandKind::Dynamic;
  check(dynamic == other && !(body == dynamic), "dynamic bindings omit operand values");
  other.operands[0].kind = OperandKind::Unknown;
  check(!(dynamic == other), "unknown evidence is not a dynamic operand");

  other = body;
  other.opcodes.instructions[0].size = 3;
  check(!(body.opcodes == other.opcodes), "instruction length affects template identity");
  other = body;
  other.opcodes.instructions[0].pc = 0x0400;
  check(!(body.opcodes == other.opcodes), "absolute instruction PCs affect template identity");
  other = body;
  other.opcodes.instructions[0].opcode = 0xa2;
  other.opcodes.instructions[0].kind = CPUInstKind::LDX;
  check(!(body.opcodes == other.opcodes), "opcode alternatives remain distinct");

  other = body;
  other.entry.kind = EntryKind::Continuation;
  other.entry.chargesBlockEntry = false;
  check(!(body == other), "block and continuation entry contracts remain distinct");
  other = body;
  other.entry.baseCycles++;
  check(!(body == other), "cycle charges are part of the body contract");
  other = body;
  other.entry.chargesBlockEntry = false;
  check(!(body == other), "probe entry behavior is part of the body contract");
  other = body;
  other.entry.edges = {{EdgeKind::Branch, 0x0400}};
  dynamic = other;
  dynamic.entry.edges[0].target = 0x0500;
  check(!(other == dynamic), "different static outgoing targets remain distinct");
  other = body;
  other.context.bytes[0].kind = MemoryKind::ReadOnly;
  check(body.opcodes == other.opcodes && !(body == other),
        "mapping context does not split a template but distinguishes body contracts");

  std::cout << "Semantic body descriptor checks passed\n";
}
