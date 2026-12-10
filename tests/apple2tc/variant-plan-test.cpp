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

bool sameBodyKey(const variant_plan::BodyKey &a, const variant_plan::BodyKey &b) {
  return !(a < b) && !(b < a);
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

  const variant_plan::VirtualBlock bodyBlock{
      0x0400, 0x0400, 0, 2, {0x0500, 0x0600}, false, false, std::nullopt};
  const std::vector<variant_plan::Instruction> bodyInstructions{
      {0x0400, instruction(CPUInstKind::LDA, CPUAddrMode::Imm, 0x11, 2)},
      {0x0402, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x3000, 3)},
  };
  const auto bodyKey = variant_plan::makeBodyKey(bodyInstructions, bodyBlock, {0x0400});

  const std::vector<variant_plan::Instruction> changedDynamicOperand{
      {0x0400, instruction(CPUInstKind::LDA, CPUAddrMode::Imm, 0x77, 2)},
      {0x0402, instruction(CPUInstKind::STA, CPUAddrMode::Abs, 0x3000, 3)},
  };
  if (!sameBodyKey(
          bodyKey,
          variant_plan::makeBodyKey(changedDynamicOperand, bodyBlock, {0x0400}))) {
    std::cerr << "dynamic operands must be omitted from body identity\n";
    return EXIT_FAILURE;
  }

  auto requireDistinctBody = [&](const std::vector<variant_plan::Instruction> &instructions,
                                 const variant_plan::VirtualBlock &block,
                                 const std::set<uint16_t> &dynamicOperands) {
    return !sameBodyKey(bodyKey, variant_plan::makeBodyKey(instructions, block, dynamicOperands));
  };
  auto changedStaticOperand = bodyInstructions;
  changedStaticOperand[1].second.operand = 0x3001;
  auto changedInstructionKind = bodyInstructions;
  changedInstructionKind[1].second.kind = CPUInstKind::INC;
  auto changedInstructionMode = bodyInstructions;
  changedInstructionMode[1].second.addrMode = CPUAddrMode::Abs_X;
  auto changedInstructionSize = bodyInstructions;
  changedInstructionSize[1].second.size = 2;
  auto changedInstructionPC = bodyInstructions;
  changedInstructionPC[1].first = 0x0403;
  auto changedSuccessors = bodyBlock;
  changedSuccessors.successors = {0x0500};
  auto changedMisalignment = bodyBlock;
  changedMisalignment.misaligned = true;
  auto changedInvalidity = bodyBlock;
  changedInvalidity.invalid = true;
  auto changedLength = bodyBlock;
  changedLength.instructionEnd = 1;
  if (!requireDistinctBody(changedStaticOperand, bodyBlock, {0x0400}) ||
      !requireDistinctBody(changedInstructionKind, bodyBlock, {0x0400}) ||
      !requireDistinctBody(changedInstructionMode, bodyBlock, {0x0400}) ||
      !requireDistinctBody(changedInstructionSize, bodyBlock, {0x0400}) ||
      !requireDistinctBody(changedInstructionPC, bodyBlock, {0x0400}) ||
      !requireDistinctBody(bodyInstructions, changedSuccessors, {0x0400}) ||
      !requireDistinctBody(bodyInstructions, changedMisalignment, {0x0400}) ||
      !requireDistinctBody(bodyInstructions, changedInvalidity, {0x0400}) ||
      !requireDistinctBody(bodyInstructions, changedLength, {0x0400})) {
    std::cerr << "body identity omitted a static instruction or control-flow property\n";
    return EXIT_FAILURE;
  }

  variant_plan::BodyInventory bodies;
  const int firstBody = bodies.intern(bodyKey, {0, 0});
  const int repeatedBody = bodies.intern(
      variant_plan::makeBodyKey(changedDynamicOperand, bodyBlock, {0x0400}), {1, 2});
  const int secondBody = bodies.intern(
      variant_plan::makeBodyKey(changedStaticOperand, bodyBlock, {0x0400}), {2, 3});
  if (firstBody != 0 || repeatedBody != firstBody || secondBody != 1 ||
      bodies.bodyIds.size() != 2 || bodies.bodySource.size() != 2 ||
      bodies.bodySource[0].stateIndex != 0 ||
      bodies.bodySource[0].virtualBlockIndex != 0 ||
      bodies.bodySource[1].stateIndex != 2 ||
      bodies.bodySource[1].virtualBlockIndex != 3) {
    std::cerr << "body interning must deduplicate keys and preserve the first source\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
