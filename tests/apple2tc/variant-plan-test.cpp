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

bool mayAccess(CPUInstKind kind, CPUAddrMode mode, uint16_t operand, bool dynamic = false) {
  return variant_plan::mayAccessLanguageCardSwitch(instruction(kind, mode, operand, 3), dynamic);
}

void checkMappingSplitPredicate() {
  using K = CPUInstKind;
  using M = CPUAddrMode;
  const auto expect = [](bool condition, const char *message) {
    if (!condition) {
      std::cerr << "FAIL: mapping split predicate: " << message << '\n';
      std::exit(1);
    }
  };
  // absolute
  expect(mayAccess(K::LDA, M::Abs, 0xC083), "absolute inside the switches splits");
  expect(mayAccess(K::STA, M::Abs, 0xC080), "absolute at the first switch splits");
  expect(mayAccess(K::BIT, M::Abs, 0xC08F), "absolute at the last switch splits");
  expect(!mayAccess(K::LDA, M::Abs, 0xC07F), "absolute below the switches does not split");
  expect(!mayAccess(K::LDA, M::Abs, 0xC090), "absolute above the switches does not split");
  expect(!mayAccess(K::LDA, M::Abs, 0x0200), "absolute in main RAM does not split");
  // indexed absolute: base 255 bytes below $C080 can reach it, one further cannot
  expect(mayAccess(K::LDA, M::Abs_X, 0xBF81), "indexed base 255 below the first switch splits");
  expect(!mayAccess(K::LDA, M::Abs_X, 0xBF80), "indexed base 256 below does not split");
  expect(mayAccess(K::STA, M::Abs_Y, 0xC08F), "indexed base at the last switch splits");
  expect(!mayAccess(K::STA, M::Abs_Y, 0xC090), "indexed base above the switches does not split");
  // indirect modes
  expect(mayAccess(K::LDA, M::Ind_Y, 0x80), "(zp),Y splits");
  expect(mayAccess(K::LDA, M::X_Ind, 0x80), "(zp,X) splits");
  expect(mayAccess(K::JMP, M::Ind, 0xC083), "JMP (switch) splits");
  expect(mayAccess(K::JMP, M::Ind, 0xC07F), "JMP (ptr) whose high byte is a switch splits");
  expect(!mayAccess(K::JMP, M::Ind, 0x0300), "JMP (ptr) in main RAM does not split");
  // dynamic operand: splits only where an operand addresses memory
  expect(mayAccess(K::LDA, M::Abs, 0x0200, true), "dynamic absolute splits");
  expect(mayAccess(K::LDA, M::Abs_X, 0x0200, true), "dynamic indexed splits");
  expect(!mayAccess(K::LDA, M::Imm, 0x11, true), "dynamic immediate does not split");
  expect(!mayAccess(K::LDA, M::Zpg, 0x11, true), "dynamic zero page does not split");
  expect(!mayAccess(K::LDA, M::Zpg_X, 0x11, true), "dynamic zero page indexed does not split");
  expect(!mayAccess(K::BNE, M::Rel, 0x0300, true), "dynamic relative does not split");
  // control transfer and operand-free modes
  expect(!mayAccess(K::JSR, M::Abs, 0xC083), "JSR absolute does not read its operand");
  expect(!mayAccess(K::JMP, M::Abs, 0xC083, true), "JMP absolute does not read its operand");
  expect(!mayAccess(K::INX, M::Implied, 0), "implied does not split");
  expect(!mayAccess(K::ASL, M::A, 0), "accumulator does not split");
  expect(!mayAccess(K::LDA, M::Imm, 0xC0), "immediate does not split");
}

} // namespace

int main() {
  checkMappingSplitPredicate();
  const auto immutableRange = variant_plan::classifyBlockMemory(
      0xD000, 0xD003,
      [](uint16_t) { return std::optional<bool>{false}; });
  const auto mutableRange = variant_plan::classifyBlockMemory(
      0x0400, 0x0403,
      [](uint16_t) { return std::optional<bool>{true}; });
  const auto crossingRange = variant_plan::classifyBlockMemory(
      0xCFFF, 0xD001,
      [](uint16_t address) {
        return address < 0xD000 ? std::optional<bool>{true}
                                : std::optional<bool>{false};
      });
  const auto unmappedRange = variant_plan::classifyBlockMemory(
      0x0500, 0x0501,
      [](uint16_t) { return std::optional<bool>{}; });
  if (immutableRange != variant_plan::BlockMemoryKind::Immutable ||
      mutableRange != variant_plan::BlockMemoryKind::Mutable ||
      crossingRange != variant_plan::BlockMemoryKind::Crossing ||
      unmappedRange != variant_plan::BlockMemoryKind::Crossing) {
    std::cerr << "compact block memory classification must distinguish fixed, mutable, and crossing ranges\n";
    return EXIT_FAILURE;
  }

  variant_plan::OpcodeEvidence evidence;
  evidence.changedOpcodes.emplace(0x0300, std::set<uint8_t>{0xA9, 0xA2});
  evidence.changedOpcodes.emplace(0xBFFF, std::set<uint8_t>{0xEA, 0x60});
  evidence.changedOpcodes.emplace(0xC000, std::set<uint8_t>{0xEA, 0x60});
  evidence.changedOpcodes.emplace(0xF000, std::set<uint8_t>{0xEA, 0x60});

  const auto sites = variant_plan::variableSites(evidence);
  if (sites != std::set<uint16_t>{0x0300, 0xBFFF}) {
    std::cerr << "variableSites must include changed opcodes below $C000 only\n";
    return EXIT_FAILURE;
  }

  variant_plan::OpcodeEvidence executedEvidence;
  executedEvidence.executedOpcodes[0x0400] = {0xEA};
  executedEvidence.executedOpcodes[0x0401] = {0xEA};
  if (variant_plan::isUnexecutedInvalidEntryOpcode(
          executedEvidence, 0x0400, 0x0400, 0x60) ||
      !variant_plan::isUnexecutedInvalidEntryOpcode(
          executedEvidence, 0x0400, 0x0400, 0x02) ||
      variant_plan::isUnexecutedInvalidEntryOpcode(
          executedEvidence, 0x0400, 0x0401, 0x60) ||
      variant_plan::isUnexecutedInvalidEntryOpcode(
          executedEvidence, 0x0400, 0x0400, 0xEA) ||
      !variant_plan::isUnexecutedInvalidOpcode(executedEvidence, 0x0401, 0x02) ||
      variant_plan::isUnexecutedInvalidOpcode(executedEvidence, 0x0401, 0xEA)) {
    std::cerr << "unexecuted-body filtering must use executed opcode evidence\n";
    return EXIT_FAILURE;
  }
  executedEvidence.executedOpcodes[0x0401].insert(0x02);
  if (variant_plan::isUnexecutedInvalidOpcode(executedEvidence, 0x0401, 0x02)) {
    std::cerr << "an executed invalid opcode must not be filtered\n";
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
      directSplit[0].successorCount != 1 ||
      directSplit[0].successors[0] != 0x0303 ||
      !directSplit[0].misaligned || directSplit[0].invalid ||
      directSplit[1].misaligned || !directSplit[1].invalid ||
      directSplit[1].successorCount != 1 ||
      directSplit[1].successors[0] != 0x0500) {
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
  const std::set<uint16_t> sharedBlockEntries{0x0303};
  if (!hasEntries(
          variant_plan::splitVirtualBlock(
              knownDisjointWrite, {}, {}, &sharedBlockEntries),
          {0x0300, 0x0303})) {
    std::cerr << "a block boundary observed in another state must be preserved\n";
    return EXIT_FAILURE;
  }

  std::vector<uint16_t> suffixBytes{0x0010, 0x0304, 0x4001, 0xFF80, 0xFFFF};
  variant_plan::addSuffixSite(suffixBytes, 0x0300);
  variant_plan::addSuffixSite(suffixBytes, 0x0300);
  variant_plan::addSuffixSite(suffixBytes, 0x0304);
  variant_plan::addSuffixSite(suffixBytes, 0x0010);
  if (suffixBytes !=
      std::vector<uint16_t>{0x0010, 0x0300, 0x0304, 0x4001, 0xFF80, 0xFFFF} ||
      !variant_plan::memoryWriteMayHitSuffix(
          instruction(CPUInstKind::STA, CPUAddrMode::Abs_X, 0x0300, 3), suffixBytes) ||
      !variant_plan::memoryWriteMayHitSuffix(
          instruction(CPUInstKind::STA, CPUAddrMode::Abs_Y, 0x4000, 3), suffixBytes) ||
      !variant_plan::memoryWriteMayHitSuffix(
          instruction(CPUInstKind::STA, CPUAddrMode::Abs_X, 0xFF80, 3),
          std::vector<uint16_t>{0x0010}) ||
      !variant_plan::memoryWriteMayHitSuffix(
          instruction(CPUInstKind::STA, CPUAddrMode::Zpg_X, 0x40, 2),
          std::vector<uint16_t>{0x00FE}) ||
      !variant_plan::memoryWriteMayHitSuffix(
          instruction(CPUInstKind::STA, CPUAddrMode::Zpg_Y, 0x40, 2),
          std::vector<uint16_t>{0x0000})) {
    std::cerr << "sorted suffix sites must handle duplicate, wrapped, and indexed ranges\n";
    return EXIT_FAILURE;
  }

  variant_plan::Planner planner;
  planner.virtualBlocks.resize(1);
  const auto splitEntries = std::set<uint16_t>{0x0412, 0x0413};
  variant_plan::addSourceBlock(
      planner, 0,
      makeBlock({
          {0x0410, instruction(CPUInstKind::LDA, CPUAddrMode::Imm, 0x11, 2)},
          {0x0412, instruction(CPUInstKind::TAX, CPUAddrMode::Implied, 0, 1)},
          {0x0413, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      }),
      {}, {}, &splitEntries);
  const auto &cachedInstructions =
      planner.sourceInstructions(0, static_cast<uint16_t>(0x0410));
  if (planner.decodedSourceBlocks.size() != 1 ||
      planner.virtualBlocks[0].size() != 3 || cachedInstructions.size() != 3) {
    std::cerr << "three virtual blocks must share one decoded source block\n";
    return EXIT_FAILURE;
  }
  const std::vector<uint16_t> expectedBodyPCs{0x0410, 0x0412, 0x0413};
  for (size_t i = 0; i < planner.virtualBlocks[0].size(); ++i) {
    const auto &virtualBlock = planner.virtualBlocks[0][i];
    const auto &source =
        planner.sourceInstructions(0, virtualBlock.sourceBlock);
    const auto range = planner.instructionRange(0, virtualBlock);
    const auto bodyKey = variant_plan::makeBodyKey(source, virtualBlock, {});
    if (&source != &cachedInstructions || virtualBlock.instructionBegin != i ||
        virtualBlock.instructionEnd != i + 1 || range.second - range.first != 1 ||
        range.first->first != expectedBodyPCs[i] || bodyKey.insts.size() != 1 ||
        bodyKey.insts.front().pc != expectedBodyPCs[i] ||
        bodyKey.insts.front().kind != cachedInstructions[i].second.kind) {
      std::cerr << "virtual body ranges must reuse the cached instructions unchanged\n";
      return EXIT_FAILURE;
    }
  }

  variant_plan::Planner borrowedPlanner;
  borrowedPlanner.virtualBlocks.resize(1);
  std::vector<variant_plan::Instruction> borrowedInstructions{
      {0x0420, instruction(CPUInstKind::LDA, CPUAddrMode::Imm, 0x22, 2)},
      {0x0422, instruction(CPUInstKind::RTS, CPUAddrMode::Implied, 0, 1)},
  };
  variant_plan::BlockInstructions borrowedBlock{
      0x0420,
      borrowedInstructions,
      {0x0423},
      false,
      false,
  };
  variant_plan::addBorrowedSourceBlock(
      borrowedPlanner, 0, borrowedBlock, &borrowedInstructions, {}, {});
  const auto borrowedEntry =
      borrowedPlanner.decodedSourceBlocks.find({0, 0x0420});
  if (borrowedEntry == borrowedPlanner.decodedSourceBlocks.end() ||
      borrowedEntry->second.borrowed != &borrowedInstructions ||
      borrowedEntry->second.owned ||
      &borrowedEntry->second.instructions() != &borrowedInstructions ||
      borrowedPlanner.sourceInstructions(0, static_cast<uint16_t>(0x0420)).size() != 2) {
    std::cerr << "production source blocks must borrow compact decoded instructions\n";
    return EXIT_FAILURE;
  }

  variant_plan::Planner viewPlanner;
  viewPlanner.virtualBlocks.resize(1);
  std::vector<variant_plan::Instruction> viewInstructions{
      {0x0430, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0x0431, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0x0432, instruction(CPUInstKind::RTS, CPUAddrMode::Implied, 0, 1)},
  };
  variant_plan::BorrowedBlockInstructions view{
      0x0430, viewInstructions, {0x0433, 0}, 1, false, false};
  variant_plan::addBorrowedBlockView(viewPlanner, 0, view, {}, {});
  if (viewPlanner.virtualBlocks[0].size() != 1 ||
      &viewPlanner.sourceInstructions(0, static_cast<uint16_t>(0x0430)) !=
          &viewInstructions ||
      viewPlanner.virtualBlocks[0][0].instructionBegin != 0 ||
      viewPlanner.virtualBlocks[0][0].instructionEnd != 3) {
    std::cerr << "borrowed block view must retain the original instruction vector\n";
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
      0x0400, 0x0400, 0, 2, {0x0500, 0x0600}, 2, false, false, std::nullopt};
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
  changedSuccessors.successors = {0x0500, 0};
  changedSuccessors.successorCount = 1;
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
      !requireDistinctBody(bodyInstructions, changedLength, {0x0400})) {
    std::cerr << "body identity omitted a static instruction or control-flow property\n";
    return EXIT_FAILURE;
  }
  // Invalidity says that the block falls into an invalid successor. The emitted
  // body is the same instructions, so it is not part of the identity.
  if (requireDistinctBody(bodyInstructions, changedInvalidity, {0x0400})) {
    std::cerr << "invalidity of the successor must not distinguish bodies\n";
    return EXIT_FAILURE;
  }
  // A dynamic operand's recorded target is read at run time (JMP, JSR, branch).
  {
    auto jmpBlock = bodyBlock;
    jmpBlock.instructionEnd = 1;
    jmpBlock.successorCount = 1;
    const std::vector<variant_plan::Instruction> jmp{
        {0x0400, instruction(CPUInstKind::JMP, CPUAddrMode::Abs, 0x1234, 3)}};
    auto other = jmp;
    other[0].second.operand = 0x5678;
    auto otherBlock = jmpBlock;
    otherBlock.successors = {0x5678, 0};
    jmpBlock.successors = {0x1234, 0};
    if (!sameBodyKey(variant_plan::makeBodyKey(jmp, jmpBlock, {0x0400}),
                     variant_plan::makeBodyKey(other, otherBlock, {0x0400})) ||
        sameBodyKey(variant_plan::makeBodyKey(jmp, jmpBlock, {}),
                    variant_plan::makeBodyKey(other, otherBlock, {}))) {
      std::cerr << "a dynamic JMP target must not distinguish bodies, a static one must\n";
      return EXIT_FAILURE;
    }
  }

  variant_plan::BodyInventory bodies;
  const int firstBody = bodies.intern(bodyKey, {0, 0});
  const int repeatedBody = bodies.intern(
      variant_plan::makeBodyKey(changedDynamicOperand, bodyBlock, {0x0400}), {1, 2});
  const int secondBody = bodies.intern(
      variant_plan::makeBodyKey(changedStaticOperand, bodyBlock, {0x0400}), {2, 3});
  if (firstBody != 0 || repeatedBody != firstBody || secondBody != 1 ||
      bodies.bodyKeys.size() != 2 || bodies.bodySource.size() != 2 ||
      bodies.internAttempts != 3 ||
      bodies.bodySource[0].stateIndex != 0 ||
      bodies.bodySource[0].virtualBlockIndex != 0 ||
      bodies.bodySource[1].stateIndex != 2 ||
      bodies.bodySource[1].virtualBlockIndex != 3) {
    std::cerr << "body interning must deduplicate keys and preserve the first source\n";
    return EXIT_FAILURE;
  }

  variant_plan::BodyInventory collisions;
  const int collisionFirst =
      collisions.internWithHash(bodyKey, {3, 4}, 0x1234);
  const int collisionSecond =
      collisions.internWithHash(
          variant_plan::makeBodyKey(changedStaticOperand, bodyBlock, {0x0400}),
          {4, 5}, 0x1234);
  const int collisionRepeated =
      collisions.internWithHash(bodyKey, {5, 6}, 0x1234);
  if (collisionFirst != 0 || collisionSecond != 1 || collisionRepeated != 0 ||
      collisions.bodyKeys.size() != 2 || collisions.bodyBuckets.at(0x1234).size() != 2 ||
      collisions.internAttempts != 3) {
    std::cerr << "body interning must compare exact keys inside hash buckets\n";
    return EXIT_FAILURE;
  }

  const std::vector<variant_plan::Instruction> siteInstructions{
      {0x0700, instruction(CPUInstKind::LDA, CPUAddrMode::Abs, 0x1234, 3)},
      {0x0703, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  };
  if (variant_plan::sitesIn(
          siteInstructions, {0x0700, 0x0701, 0x0702, 0x0703}, {0x0700}) !=
      std::set<uint16_t>{0x0700, 0x0703}) {
    std::cerr << "sitesIn must include opcodes and only non-dynamic operand sites\n";
    return EXIT_FAILURE;
  }

  const auto observation = [](std::initializer_list<std::pair<uint16_t, uint8_t>> values,
                              int bodyId) {
    std::map<uint16_t, uint8_t> sortedValues(values.begin(), values.end());
    std::vector<uint8_t> bytes;
    bytes.reserve(sortedValues.size());
    for (const auto &[address, value] : sortedValues) {
      (void)address;
      bytes.push_back(value);
    }
    return std::make_pair(std::move(bytes), bodyId);
  };
  const auto buildTable = [](const std::vector<uint16_t> &addresses,
                             const std::vector<std::pair<std::vector<uint8_t>, int>> &rows) {
    variant_plan::SiteObservations observations;
    observations.bodyIds.resize(rows.size());
    observations.bytes.resize(rows.size() * addresses.size());
    for (size_t row = 0; row < rows.size(); ++row) {
      size_t site = 0;
      variant_plan::setSiteObservation(
          observations, row, addresses, rows[row].second,
          [&](uint16_t) { return rows[row].first.at(site++); });
    }
    return variant_plan::buildEntrySiteTable(addresses, observations);
  };
  const auto reducedTable = buildTable(
      {0x0800, 0x0801},
      {observation({{0x0800, 0}, {0x0801, 0}}, 0),
       observation({{0x0800, 0}, {0x0801, 1}}, 1),
       observation({{0x0800, 1}, {0x0801, 0}}, 0)});
  if (reducedTable.kind != variant_plan::SiteTableKind::Table ||
      reducedTable.addrs != std::vector<uint16_t>{0x0801} ||
      reducedTable.rows.size() != 2 || reducedTable.rows.at({0}) != 0 ||
      reducedTable.rows.at({1}) != 1) {
    std::cerr << "site table reduction must greedily remove redundant addresses\n";
    return EXIT_FAILURE;
  }

  const auto plainTable = buildTable(
      {0x0800, 0x0801},
      {observation({{0x0800, 0}, {0x0801, 0}}, 7),
       observation({{0x0800, 1}, {0x0801, 1}}, 7)});
  if (plainTable.kind != variant_plan::SiteTableKind::Plain ||
      plainTable.plainBody != 7 || !plainTable.addrs.empty() || !plainTable.rows.empty()) {
    std::cerr << "a single body without invalid rows must be a plain entry\n";
    return EXIT_FAILURE;
  }

  const auto filteredTable = buildTable(
      {0x0800},
      {observation({{0x0800, 0xEA}}, 7),
       observation({{0x0800, 0x02}}, variant_plan::kInvalidBody)});
  if (filteredTable.kind != variant_plan::SiteTableKind::Plain ||
      filteredTable.plainBody != 7 || !filteredTable.addrs.empty() ||
      !filteredTable.rows.empty()) {
    std::cerr << "invalid opcode combinations must not keep single-body entries keyed\n";
    return EXIT_FAILURE;
  }

  // Plan A4: a plain entry's guard holds the kept state's byte at each address
  // where a dropped state differs. Addresses skip dynamic operands and anything at
  // or above $C000.
  const std::vector<std::pair<uint16_t, CPUInst>> guardBody = {
      {0x0800, instruction(CPUInstKind::LDA, CPUAddrMode::Abs, 0x0900, 3)},
      {0x0803, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0xBFFF, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
      {0xC000, instruction(CPUInstKind::NOP, CPUAddrMode::Implied, 0, 1)},
  };
  const auto addresses = variant_plan::plainEntryAddresses(
      guardBody.begin(), guardBody.end(), std::set<uint16_t>{0x0800});
  if (addresses != std::set<uint16_t>{0x0800, 0x0803, 0xBFFF}) {
    std::cerr << "a body's guard addresses must be below $C000 and skip dynamic operands\n";
    return EXIT_FAILURE;
  }
  struct FixedState {
    uint8_t value;
    uint8_t peek(uint16_t address) const {
      return address == 0x0803 ? value : static_cast<uint8_t>(address);
    }
  };
  variant_plan::PlainEntryGuard guard;
  variant_plan::addDroppedDifferences(guard, FixedState{0x03}, FixedState{0x04}, addresses);
  if (guard != variant_plan::PlainEntryGuard{{0x0803, 0x03}}) {
    std::cerr << "a dropped state's differing byte must give the kept state's byte\n";
    return EXIT_FAILURE;
  }
  variant_plan::addDroppedDifferences(guard, FixedState{0x03}, FixedState{0x03}, addresses);
  if (guard.size() != 1) {
    std::cerr << "a state identical to the kept one must add no guard bytes\n";
    return EXIT_FAILURE;
  }

  // Plan A4: one check per dropped variant at most, one check when an address
  // is shared, and an identical variant needs none.
  const variant_plan::PlainEntryGuard shared = variant_plan::hittingSetGuard(
      {{{0x0800, 1}, {0x0801, 2}}, {{0x0800, 1}, {0x0802, 3}}});
  if (shared != variant_plan::PlainEntryGuard{{0x0800, 1}}) {
    std::cerr << "variants sharing an address must need one check\n";
    return EXIT_FAILURE;
  }
  const variant_plan::PlainEntryGuard disjoint = variant_plan::hittingSetGuard(
      {{{0x0800, 1}}, {{0x0801, 2}}, {{0x0802, 3}}});
  if (disjoint.size() != 3) {
    std::cerr << "disjoint variants must need one check each\n";
    return EXIT_FAILURE;
  }
  const variant_plan::PlainEntryGuard withEmpty = variant_plan::hittingSetGuard(
      {{{0x0800, 1}}, {}});
  if (withEmpty != variant_plan::PlainEntryGuard{{0x0800, 1}}) {
    std::cerr << "an identical variant must not add a check\n";
    return EXIT_FAILURE;
  }

  const auto conflictTable = buildTable(
      {0x0800},
      {observation({{0x0800, 0xEA}}, 1), observation({{0x0800, 0xEA}}, 2)});
  if (conflictTable.kind != variant_plan::SiteTableKind::Unsupported ||
      conflictTable.unsupportedReason != "site bytes do not distinguish bodies") {
    std::cerr << "a site tuple mapping to multiple bodies must be unsupported\n";
    return EXIT_FAILURE;
  }

  std::vector<uint16_t> tooManySites;
  std::vector<std::pair<std::vector<uint8_t>, int>> siteLimitObservations;
  for (uint16_t site = 0; site < 9; ++site)
    tooManySites.push_back(static_cast<uint16_t>(0x0900 + site));
  for (int body = 0; body < 10; ++body) {
    std::vector<uint8_t> bytes;
    for (uint16_t site = 0; site < 9; ++site)
      bytes.push_back(body == 0 ? 0 : static_cast<uint8_t>(site + 1 == body));
    siteLimitObservations.push_back({std::move(bytes), body});
  }
  const auto siteLimitTable = buildTable(tooManySites, siteLimitObservations);
  if (siteLimitTable.kind != variant_plan::SiteTableKind::Unsupported ||
      siteLimitTable.unsupportedReason != "entry requires more than eight site bytes") {
    std::cerr << "entries requiring more than eight reduced site bytes must be unsupported\n";
    return EXIT_FAILURE;
  }

  std::vector<uint16_t> rowLimitSites;
  std::vector<std::pair<std::vector<uint8_t>, int>> rowLimitObservations;
  for (uint16_t site = 0; site < 8; ++site)
    rowLimitSites.push_back(static_cast<uint16_t>(0x0A00 + site));
  for (int body = 0; body < 256; ++body) {
    std::vector<uint8_t> bytes;
    for (uint16_t site = 0; site < 8; ++site)
      bytes.push_back(static_cast<uint8_t>((body >> site) & 1));
    rowLimitObservations.push_back({std::move(bytes), body});
  }
  const auto rowLimitTable = buildTable(rowLimitSites, rowLimitObservations);
  if (rowLimitTable.kind != variant_plan::SiteTableKind::Unsupported ||
      rowLimitTable.unsupportedReason != "entry requires more than 255 variant rows") {
    std::cerr << "entries requiring more than 255 rows must be unsupported\n";
    return EXIT_FAILURE;
  }

  std::vector<std::pair<std::vector<uint8_t>, int>> reducibleRowObservations;
  for (int body = 0; body < 128; ++body)
    for (uint8_t replica = 0; replica < 2; ++replica)
      reducibleRowObservations.push_back(
          {{static_cast<uint8_t>(body), replica}, body});
  const auto reducibleRowTable = buildTable(
      {0x0B00, 0x0B01}, reducibleRowObservations);
  if (reducibleRowTable.kind != variant_plan::SiteTableKind::Table ||
      reducibleRowTable.addrs != std::vector<uint16_t>{0x0B00} ||
      reducibleRowTable.rows.size() != 128) {
    std::cerr << "a full key above 255 rows must be allowed to reduce below the row limit\n";
    return EXIT_FAILURE;
  }

  std::vector<std::pair<std::vector<uint8_t>, int>> greedyObservations;
  for (uint8_t first : {uint8_t{0}, uint8_t{1}})
    for (uint8_t last : {uint8_t{0}, uint8_t{1}})
      greedyObservations.push_back({{first, first, last, last}, first * 2 + last});
  const auto greedyTable = buildTable(
      {0x0C00, 0x0C01, 0x0C02, 0x0C03}, greedyObservations);
  if (greedyTable.kind != variant_plan::SiteTableKind::Table ||
      greedyTable.addrs != std::vector<uint16_t>{0x0C00, 0x0C02} ||
      greedyTable.rows.size() != 4) {
    std::cerr << "greedy site reduction must retain the lowest-address key\n";
    return EXIT_FAILURE;
  }

  const std::vector<uint16_t> firstVirtualSites{0x0D00, 0x0D02};
  const std::vector<uint16_t> secondVirtualSites{0x0D01, 0x0D02};
  std::vector<uint16_t> unionSites;
  std::set_union(
      firstVirtualSites.begin(), firstVirtualSites.end(),
      secondVirtualSites.begin(), secondVirtualSites.end(), std::back_inserter(unionSites));
  const std::map<uint16_t, uint8_t> firstStateBytes{
      {0x0D00, 0x10}, {0x0D01, 0x11}, {0x0D02, 0x12}};
  const std::map<uint16_t, uint8_t> secondStateBytes{
      {0x0D00, 0x20}, {0x0D01, 0x21}, {0x0D02, 0x22}};
  variant_plan::SiteObservations alignedObservations;
  alignedObservations.bodyIds.resize(2);
  alignedObservations.bytes.resize(2 * unionSites.size());
  variant_plan::setSiteObservation(
      alignedObservations, 0, unionSites, 10,
      [&](uint16_t address) { return firstStateBytes.at(address); });
  variant_plan::setSiteObservation(
      alignedObservations, 1, unionSites, 11,
      [&](uint16_t address) { return secondStateBytes.at(address); });
  const auto unionTable =
      variant_plan::buildEntrySiteTable(unionSites, alignedObservations);
  if (unionSites != std::vector<uint16_t>{0x0D00, 0x0D01, 0x0D02} ||
      alignedObservations.bytes != std::vector<uint8_t>{0x10, 0x11, 0x12, 0x20, 0x21, 0x22} ||
      unionTable.kind != variant_plan::SiteTableKind::Table ||
      unionTable.addrs != std::vector<uint16_t>{0x0D00} ||
      unionTable.rows.size() != 2 || unionTable.rows.at({0x10}) != 10 ||
      unionTable.rows.at({0x20}) != 11) {
    std::cerr << "site union rows must read every byte at its aligned address without fallback\n";
    return EXIT_FAILURE;
  }

  {
    // Region signatures (replacement-regions plan, section 4.8).
    replacement_regions::Region region;
    region.lo = 0x6000;
    region.hi = 0x600F;
    const auto makeVersion = [](bool installed, std::vector<int16_t> content) {
      replacement_regions::Version version;
      version.installed = installed;
      version.content = std::move(content);
      return version;
    };
    std::vector<int16_t> a(16, 0x11), b(16, 0x11);
    b[2] = 0x22;
    b[5] = 0x22;
    b[9] = 0x22;
    region.versions = {makeVersion(true, a), makeVersion(true, b)};
    const auto signature =
        variant_plan::buildRegionSignature(region, replacement_regions::Options());
    if (!signature.ok || signature.rowVersions != std::vector<int>{0, 1} ||
        signature.values.size() != signature.sites.size() * 2 ||
        !std::binary_search(signature.sites.begin(), signature.sites.end(), uint16_t{0x6002}) ||
        !std::binary_search(signature.sites.begin(), signature.sites.end(), uint16_t{0x6009}) ||
        signature.sites.size() > 3) {
      std::cerr << "region signature must keep a distinguishing site and both fences\n";
      return EXIT_FAILURE;
    }

    // An uninstalled version with unknown bytes cannot be compared: retried
    // without it, with a diagnostic.
    std::vector<int16_t> unknown(16, -1);
    region.versions = {makeVersion(false, unknown), makeVersion(true, a), makeVersion(true, b)};
    const auto retried =
        variant_plan::buildRegionSignature(region, replacement_regions::Options());
    if (!retried.ok || retried.rowVersions != std::vector<int>{1, 2} ||
        retried.diagnostics.size() != 1 ||
        retried.diagnostics[0].find("pre-installation") == std::string::npos) {
      std::cerr << "uninstalled row with unknown bytes must trigger the retry\n";
      return EXIT_FAILURE;
    }

    // Identical known bytes cannot be told apart: the region is dropped.
    region.versions = {makeVersion(true, a), makeVersion(true, a)};
    if (variant_plan::buildRegionSignature(region, replacement_regions::Options()).ok) {
      std::cerr << "identical versions must not get a signature\n";
      return EXIT_FAILURE;
    }
  }

  {
    // Region-local opcode evidence (plan section 4.7).
    variant_plan::OpcodeEvidence global;
    global.changedOpcodes[0x6000] = {0xA9, 0xA2}; // explained by the versions
    global.changedOpcodes[0x6001] = {0xA9, 0xA2, 0xEA}; // 0xEA is unexplained
    global.changedOpcodes[0x7000] = {0x01, 0x02};       // outside the region
    global.executedOpcodes[0x6000] = {0xA9};
    const std::vector<std::vector<int16_t>> contents{{0xA9, 0xA9}, {0xA2, 0xA2}};
    const auto evidence = variant_plan::deriveRegionEvidence(
        global, 0x6000, 0x6001, {{0x6000, {0xA9}}, {0x6001, {0xA9}}},
        {{0x6000, {0xA9, 0xA2}}, {0x6001, {0xA9, 0xA2, 0xEA}}}, contents, 0);
    if (evidence.changedOpcodes.count(0x6000) ||
        !evidence.changedOpcodes.count(0x6001) ||
        evidence.changedOpcodes.at(0x6001) != std::set<uint8_t>{0xA9, 0xEA} ||
        !evidence.changedOpcodes.count(0x7000) || !evidence.executedOpcodes.count(0x6000)) {
      std::cerr << "region evidence must drop explained variation and keep unexplained\n";
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}
