/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "LocalValidityUnits.h"

#include <cstdlib>
#include <iostream>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static semantic_body::BodyDescriptor body(uint8_t opcode, CPUInstKind kind, uint8_t operand) {
  return {{{{0x0300, opcode, kind, CPUAddrMode::Imm, 2},
            {0x0302, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
          {{0x0300, 1, semantic_body::OperandKind::Constant, operand}},
          {0x0300, 0x0300, semantic_body::EntryKind::Block, 8, true, false, false,
           {{semantic_body::EdgeKind::Return, std::nullopt}}},
          {false, {{0x0300, semantic_body::MemoryKind::Writable},
                   {0x0301, semantic_body::MemoryKind::Writable},
                   {0x0302, semantic_body::MemoryKind::Writable}}}};
}

static semantic_body::BodyDescriptor jumpBody() {
  using namespace semantic_body;
  return {{{{0x0300, 0x4c, CPUInstKind::JMP, CPUAddrMode::Abs, 3}}},
          {{0x0300, 1, OperandKind::Constant, 0x30},
           {0x0300, 2, OperandKind::Constant, 0x03}},
          {0x0300, 0x0300, EntryKind::Block, 3, true, false, false,
           {{EdgeKind::Branch, 0x0350}}},
          {false, {{0x0300, MemoryKind::Writable},
                   {0x0301, MemoryKind::Writable},
                   {0x0302, MemoryKind::Writable}}}};
}

static bool sameConstraint(const a2_local_constraint_t &a,
                           const a2_local_constraint_t &b) {
  return a.address == b.address && a.expected == b.expected && a.known == b.known &&
         a.ignored == b.ignored;
}

int main() {
  using namespace semantic_body;
  const auto original = body(0xa9, CPUInstKind::LDA, 0x11);
  const auto alternate = body(0xa2, CPUInstKind::LDX, 0x22);
  const auto third = body(0xa9, CPUInstKind::LDA, 0x33);
  const std::vector<a2_local_constraint_t> originalBytes{
      {0x0300, 0xa9, true}, {0x0301, 0x11, true}, {0x0302, 0x60, true}};
  const std::vector<a2_local_constraint_t> alternateBytes{
      {0x0300, 0xa2, true}, {0x0301, 0x22, true}, {0x0302, 0x60, true}};
  const std::vector<a2_local_constraint_t> thirdBytes{
      {0x0300, 0xa9, true}, {0x0301, 0x33, true}, {0x0302, 0x60, true}};
  LocalCodeView view("recording-a.json", 1, original, originalBytes, true, false, {0});
  check(view.options().size() == 1 && view.options()[0].changes.empty(),
        "the first observed code is the fixed view's initial option");
  const size_t alternateID =
      view.insert("recording-a.json", 2, alternate, alternateBytes, true, false, {1});
  check(alternateID == 1 && view.options()[alternateID].changes.size() == 2,
        "a byte-only body stores only its two changed bytes");
  check(!view.options()[alternateID].executionBacked,
        "saved bytes alone do not mark a body as executed");
  check(view.insert("recording-a.json", 2, alternate, alternateBytes, true, true, {2}) ==
                alternateID &&
            view.options()[alternateID].executionBacked,
        "execution evidence promotes the existing option without duplicating it");
  auto materialized = view.materialize(alternateID);
  check(materialized.size() == alternateBytes.size() &&
            sameConstraint(materialized[0], alternateBytes[0]) &&
            sameConstraint(materialized[1], alternateBytes[1]) &&
            sameConstraint(materialized[2], alternateBytes[2]),
        "sparse changes reconstruct the complete alternative signature");
  check(view.insert("recording-a.json", 1, original, originalBytes, true, false, {3}) == 0 &&
            view.insert("recording-a.json", 2, alternate, alternateBytes, true, true, {2}) ==
                alternateID &&
            view.options().size() == 2,
        "restores and repeated switches reuse previously interned options");
  view.insert("recording-a.json", 2, alternate, alternateBytes, true, true, {4});
  check(view.options()[alternateID].provenance.size() == 3,
        "interned alternatives retain provenance from repeated executions");

  const size_t thirdID =
      view.insert("recording-a.json", 3, third, thirdBytes, true, true, {5});
  check(view.options()[thirdID].changes.size() == 1,
        "an additional option shares the unchanged fixed opcode and return byte");

  auto incompleteBytes = alternateBytes;
  incompleteBytes[1].known = false;
  auto incompleteBody = alternate;
  incompleteBody.entry.baseCycles++;
  const size_t incompleteID =
      view.insert("recording-a.json", 4, incompleteBody, incompleteBytes, false, true,
                  {6});
  materialized = view.materialize(incompleteID);
  check(!view.options()[incompleteID].complete && !materialized[1].known,
        "an unknown sparse override remains incomplete after materialization");

  bool rejected = false;
  try {
    view.insert("other-recording.json", 5, alternate, alternateBytes, true, false,
                {6});
  } catch (const LocalCodeViewError &) {
    rejected = true;
  }
  check(rejected, "options from unrelated source histories cannot enter this view");

  rejected = false;
  auto changedMapping = alternate;
  changedMapping.context.bytes[0].kind = MemoryKind::ReadOnly;
  try {
    view.insert("recording-a.json", 6, changedMapping, alternateBytes, true, false,
                {7});
  } catch (const LocalCodeViewError &) {
    rejected = true;
  }
  check(rejected, "a different mapping context requires a distinct code view");

  const std::vector<a2_local_constraint_t> jumpBytes{
      {0x0300, 0x4c, true}, {0x0301, 0x30, true}, {0x0302, 0x03, true}};
  const auto changedLayout = jumpBody();
  const size_t jumpID =
      view.insert("recording-a.json", 7, changedLayout, jumpBytes, true, true, {8});
  check(changedLayout.opcodes.instructions.size() == 1 &&
            changedLayout.opcodes.instructions[0].size == 3 &&
            view.materialize(jumpID).size() == jumpBytes.size(),
        "execution-backed options may have a different instruction layout");

  std::cout << "Local code view checks passed\n";
}
