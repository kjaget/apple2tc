/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "VariantPlan.h"

#include <cstdlib>
#include <iostream>

namespace {

CPUInst instruction(CPUInstKind kind, CPUAddrMode mode, uint16_t operand, uint8_t size) {
  return {kind, mode, operand, size};
}

variant_plan::BlockInstructions makeBlock(std::vector<variant_plan::Instruction> instructions) {
  return {instructions.empty() ? uint16_t{0} : instructions.front().first,
          std::move(instructions),
          {0x0500},
          true,
          true};
}

bool hasEntries(
    const std::vector<variant_plan::VirtualBlock> &blocks,
    const std::vector<uint16_t> &entries) {
  if (blocks.size() != entries.size())
    return false;
  for (size_t i = 0; i < entries.size(); ++i)
    if (blocks[i].entry != entries[i])
      return false;
  return true;
}

} // namespace

int main() {
  semantic_body::SharedEvidence evidence;
  evidence.changedOpcodes.emplace(0x0300, std::set<uint8_t>{0xA9, 0xA2});
  evidence.changedOpcodes.emplace(0xBFFF, std::set<uint8_t>{0xEA, 0x60});
  evidence.changedOpcodes.emplace(0xC000, std::set<uint8_t>{0xEA, 0x60});
  evidence.changedOpcodes.emplace(0xF000, std::set<uint8_t>{0xEA, 0x60});

  const auto sites = variant_plan::variableSites(evidence);
  if (sites != std::set<uint16_t>{0x0300, 0xBFFF}) {
    std::cerr << "variableSites must include changed opcodes below $C000 only\n";
    return EXIT_FAILURE;
  }

  const auto directWrite = makeBlock({
      {0x0300, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x0303, 3)},
      {0x0303, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0x0304, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  });
  const auto directSplit =
      variant_plan::splitVirtualBlock(directWrite, {0x0303}, {});
  if (!hasEntries(directSplit, {0x0300, 0x0303}) ||
      directSplit[0].sourceBlock != 0x0300 ||
      directSplit[0].instructionBegin != 0 || directSplit[0].instructionEnd != 1 ||
      directSplit[1].instructionBegin != 1 || directSplit[1].instructionEnd != 3 ||
      directSplit[0].fallthroughEntry != 0x0303 ||
      directSplit[0].successors != std::vector<uint32_t>{0x0303} ||
      !directSplit[0].misaligned || directSplit[0].invalid ||
      directSplit[1].misaligned || !directSplit[1].invalid ||
      directSplit[1].successors != std::vector<uint32_t>{0x0500}) {
    std::cerr << "direct write must split immediately before its later opcode site\n";
    return EXIT_FAILURE;
  }

  const auto writesBeforeSite = makeBlock({
      {0x0300, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x0306, 3)},
      {0x0303, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x0306, 3)},
      {0x0306, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0x0307, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(writesBeforeSite, {0x0306}, {}),
          {0x0300, 0x0303, 0x0306})) {
    std::cerr << "each preceding write that may hit a later site must split\n";
    return EXIT_FAILURE;
  }

  const auto knownDisjointWrite = makeBlock({
      {0x0300, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x4000, 3)},
      {0x0303, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(knownDisjointWrite, {0x0303}, {}),
          {0x0300})) {
    std::cerr << "a known write that misses the later site must not split\n";
    return EXIT_FAILURE;
  }

  const auto sitesOnly = makeBlock({
      {0x0300, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0x0301, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  });
  if (!hasEntries(variant_plan::splitVirtualBlock(sitesOnly, {0x0301}, {}), {0x0300})) {
    std::cerr << "sites alone must not split a block\n";
    return EXIT_FAILURE;
  }

  if (!hasEntries(
          variant_plan::splitVirtualBlock(knownDisjointWrite, {0x0303}, {0x0300}),
          {0x0300, 0x0303})) {
    std::cerr << "a dynamic write target must split before a later site\n";
    return EXIT_FAILURE;
  }

  const auto operandSite = makeBlock({
      {0x0300, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x0304, 3)},
      {0x0303, instruction(CPUInstKind::LDA, CPUAddrMode::Abs, 0x1234, 3)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(operandSite, {0x0304}, {}),
          {0x0300, 0x0303}) ||
      !hasEntries(
          variant_plan::splitVirtualBlock(operandSite, {0x0304}, {0x0303}),
          {0x0300})) {
    std::cerr << "non-dynamic operand sites must count, dynamic operands must not\n";
    return EXIT_FAILURE;
  }

  const auto indexedWrite = makeBlock({
      {0x0300, instruction(CPUInstKind::STA, CPUAddrMode::Abs_X, 0x0300, 3)},
      {0x0303, instruction(CPUInstKind::LDA, CPUAddrMode::Abs, 0x1234, 3)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(indexedWrite, {0x0304}, {}),
          {0x0300, 0x0303})) {
    std::cerr << "an indexed write that may hit a later operand site must split\n";
    return EXIT_FAILURE;
  }

  const auto indirectWrite = makeBlock({
      {0x0300, instruction(CPUInstKind::STA, CPUAddrMode::Ind_Y, 0x20, 2)},
      {0x0302, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(indirectWrite, {0x0302}, {}),
          {0x0300, 0x0302})) {
    std::cerr << "an indirect write must split before a later opcode site\n";
    return EXIT_FAILURE;
  }

  const auto stackWrite = makeBlock({
      {0x01fc, instruction(CPUInstKind::PHA, CPUAddrMode::Implied, 0, 1)},
      {0x01fd, instruction(CPUInstKind::LDA, CPUAddrMode::Abs, 0x1234, 3)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(stackWrite, {0x01fe}, {}),
          {0x01fc, 0x01fd})) {
    std::cerr << "a stack write that may hit a later operand site must split\n";
    return EXIT_FAILURE;
  }

  const auto readModifyWrite = makeBlock({
      {0x0300, instruction(CPUInstKind::INC, CPUAddrMode::Abs, 0x0303, 3)},
      {0x0303, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  });
  if (!hasEntries(
          variant_plan::splitVirtualBlock(readModifyWrite, {0x0303}, {}),
          {0x0300, 0x0303})) {
    std::cerr << "a read-modify-write instruction must split before a later opcode site\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
