/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "apple2tc/DebugState6502.h"

#include "apple2tc/a2symbols.h"

void DebugState6502::setModeNone() {
  mode_ = Mode::None;
  clearWriteObserver();
}

void DebugState6502::setModeCollect(Emu6502 *emu, unsigned int limit) {
  clearWriteObserver();
  collectingEmu_ = emu;
  emu->setWriteObserver(this, writeObserverCB);
  mode_ = Mode::Collect;
  limit_ = limit;
  icount_ = 0;

  collected_ = Collected{};
  collected_.startRegs = emu->getRegs();
  virtualSP_ = emu->getRegs().sp;
  memoryTracking_.reset();
  firstInstructions_.clear();
  collectedInstructionCount_ = 0;
  languageCardStart_.reset();
  disk2Mounted_.reset();
  generations_.clear();
  generations_.emplace_back(emu->getRegs());
}

void DebugState6502::setModeTrace(unsigned int limit, bool btOnly) {
  mode_ = Mode::Trace;
  limit_ = limit;
  icount_ = 0;
  traceOnlyBT_ = btOnly;
  // Next instruction is a branch target.
  branchTarget_ = true;
}

void DebugState6502::enableHistory(bool on) {
  buffering_ = on;
}

void DebugState6502::setMaxHistory(unsigned maxHistory) {
  if (maxHistory < maxHistory_) {
    history_.resize(maxHistory);
    history_.shrink_to_fit();
  }
  maxHistory_ = maxHistory;
}

void DebugState6502::clearHistory() {
  history_.clear();
}

void DebugState6502::printHistory() {
  for (const auto &rec : history_) {
    printRecord(rec, true);
    printf("\n");
  }
}

void DebugState6502::clearCollectedData() {
  clearWriteObserver();
  branchTargets_.clear();
  allBranches_.clear();
  firstInstructions_.clear();
  collectedInstructionCount_ = 0;
  languageCardStart_.reset();
  disk2Mounted_.reset();
  generations_.clear();
}

void DebugState6502::addWatch(std::string name, uint16_t addr, uint8_t size) {
  auto it = std::find_if(watches_.begin(), watches_.end(), [addr, size](const Watch &w) {
    return w.addr == addr && w.size == size;
  });

  if (it != watches_.end()) {
    it->name = name;
  } else {
    watches_.emplace_back(std::move(name), addr, size);
  }
}

void DebugState6502::removeWatch(const char *name) {
  auto it = std::find_if(
      watches_.begin(), watches_.end(), [&name](const Watch &w) { return w.name == name; });
  if (it != watches_.end())
    watches_.erase(it);
}

void DebugState6502::addNonDebug(uint16_t from, uint16_t to) {
  nonDebug_.emplace_back(from, to);
}

Emu6502::StopReason DebugState6502::debugStateCB(void *ctx, Emu6502 *emu, uint16_t pc) {
  return static_cast<DebugState6502 *>(ctx)->debugState(emu, pc);
}

void DebugState6502::writeObserverCB(void *ctx, const Emu6502::MemoryWrite &write) {
  static_cast<DebugState6502 *>(ctx)->observeWrite(write);
}

void DebugState6502::clearWriteObserver() {
  if (collectingEmu_) {
    collectingEmu_->setWriteObserver(nullptr, nullptr);
    collectingEmu_ = nullptr;
  }
}

void DebugState6502::observeWrite(const Emu6502::MemoryWrite &write) {
  if (mode_ != Mode::Collect || write.oldValue == write.newValue)
    return;

  auto &memory = memoryTracking_;
  if (!memory.execStart.get(write.address))
    return;

  Emu6502 *emu = collectingEmu_;
  saveGeneration(emu, emu->getRegs(), &write);
  memory.written.set(write.address, true);
}

void DebugState6502::printRecord(const InstRecord &rec, bool showInst) const {
  auto r = rec.regs;
  // Address.
  {
    const char *name = resolveApple2Symbols_ ? findApple2Symbol(r.pc) : nullptr;
    printf("%04X: %-8s  ", r.pc, name ? name : "");
  }

  // Dump the registers.
  printf("A=%02X X=%02X Y=%02X SP=%02X SR=", r.a, r.x, r.y, r.sp);
  // Dump the flags.
  static const char names[9] = "NV.BDIZC";
  for (unsigned i = 0; i != 8; ++i)
    putchar((r.status & (0x80 >> i)) ? names[i] : '.');

  if (showInst) {
    // The PC again for convenience.
    printf(" PC=%04X  ", r.pc);
    // Dump the next instruction.
    ThreeBytes bytes = rec.bytes;
    auto inst = decodeInst(r.pc, bytes);
    auto fmt = resolveApple2Symbols_ ? formatInst(inst, bytes, apple2SymbolResolver)
                                     : formatInst(inst, bytes);
    printf("  %-8s    %s", fmt.bytes, fmt.inst);
    if (fmt.operand[0]) {
      printf("  %s", fmt.operand.c_str());
      if (inst.addrMode == CPUAddrMode::Rel)
        printf(" (%d)", (int8_t)bytes.d[1]);
    }
  }
}

void DebugState6502::addRecord(const InstRecord &rec) {
  if (history_.size() >= maxHistory_)
    history_.pop_front();
  history_.push_back(rec);
}

static uint8_t debug_peek(Emu6502 *emu, uint16_t addr) {
  return emu->inspect(addr);
}

static inline ThreeBytes ram_peek3(Emu6502 *emu, uint16_t addr) {
  ThreeBytes b;
  b.d[0] = debug_peek(emu, addr);
  b.d[1] = debug_peek(emu, (uint16_t)(addr + 1));
  b.d[2] = debug_peek(emu, (uint16_t)(addr + 2));
  return b;
}

Emu6502::StopReason DebugState6502::debugState(Emu6502 *emu, uint16_t pc) {
  if (breakpointCB_ && breakpoints_.count(pc)) {
    auto res = breakpointCB_(pc);
    if (res != Emu6502::StopReason::None)
      return res;
  }

  if (mode_ == Mode::None)
    return Emu6502::StopReason::None;

  // Don't debug in areas that have been excluded.
  for (auto p : nonDebug_) {
    if (pc >= p.first && pc <= p.second)
      return Emu6502::StopReason::None;
  }

  if (mode_ == Mode::Collect)
    return collectData(emu, pc);

  if (traceOnlyBT_) {
    bool wasBranchTarget = branchTarget_;
    CPUOpcode opc = decodeOpcode(debug_peek(emu, pc));
    branchTarget_ = instIsBranch(opc.kind, opc.addrMode) || opc.kind == CPUInstKind::RTS;
    // If the current instruction was not a branch, leave.
    if (!wasBranchTarget)
      return Emu6502::StopReason::None;
  }

  if (limit_ && icount_ >= limit_)
    return Emu6502::StopReason::StopRequesed;
  ++icount_;

  Emu6502::Regs r = emu->getRegs();
  InstRecord rec = {.regs = r, .bytes = ram_peek3(emu, pc)};

  if (buffering_) {
    addRecord(rec);

    if (decodeOpcode(rec.bytes.d[0]).kind == CPUInstKind::INVALID) {
      printf("*** INVALID OPCODE! Dumping history:\n");
      printHistory();
      return Emu6502::StopReason::StopRequesed;
    }

    return Emu6502::StopReason::None;
  }

  printRecord(rec, watches_.empty());

  // Dump watches
  for (const auto &watch : watches_) {
    putchar(' ');
    if (!watch.name.empty())
      printf("%s", watch.name.c_str());
    if (watch.addr < 256)
      printf("($%02X)=", watch.addr);
    else
      printf("($%04X)=", watch.addr);
    if (watch.size == 1)
      printf("$%02X", emu->ram_peek(watch.addr));
    else
      printf("$%04X", emu->ram_peek16(watch.addr));
  }
  putchar('\n');

  return Emu6502::StopReason::None;
}

/// Calculate the effective address that would be operated on by the instruction.
/// If the instruction doesn't access memory, just return 0, so it is always safe
/// to call this function.
static uint16_t
operandEA(Emu6502 *emu, Emu6502::Regs regs, CPUAddrMode am, uint16_t operand) {
  switch (am) {
  case CPUAddrMode::Abs:
  case CPUAddrMode::Rel:
  case CPUAddrMode::Zpg:
    return operand;

  case CPUAddrMode::Abs_X:
    return operand + regs.x;
  case CPUAddrMode::Abs_Y:
    return operand + regs.y;
  case CPUAddrMode::Ind:
    return emu->ram_peek16(operand);
  case CPUAddrMode::X_Ind:
    return emu->ram_peek16((operand + regs.x) & 0xFF);
  case CPUAddrMode::Ind_Y:
    return emu->ram_peek16(operand & 0xFF) + regs.y;
  case CPUAddrMode::Zpg_X:
    return (operand + regs.x) & 255;
  case CPUAddrMode::Zpg_Y:
    return (operand + regs.y) & 255;

  default:
    return 0;
  }
}

static inline uint8_t stack_peek8(Emu6502 *emu, unsigned sp) {
  return emu->ram_peek(Emu6502::STACK_PAGE_ADDR + ((sp + 1) & 255));
}
static inline uint16_t stack_peek16(Emu6502 *emu, uint8_t sp) {
  return stack_peek8(emu, sp) + stack_peek8(emu, sp + 1) * 256;
}

/// Calculate the stack change an instruction will effect.
static inline int getStackChange(CPUInstKind kind) {
  switch (kind) {
  case CPUInstKind::JSR:
    return -2;
  case CPUInstKind::RTS:
    return +2;
  case CPUInstKind::BRK:
    return -3;
  case CPUInstKind::RTI:
    return +3;
  case CPUInstKind::PHA:
  case CPUInstKind::PHP:
    return -1;
  case CPUInstKind::PLA:
  case CPUInstKind::PLP:
    return +1;
  default:
    return 0;
  }
}

Emu6502::StopReason DebugState6502::collectData(Emu6502 *emu, uint16_t pc) {
  auto &memory = memoryTracking_;
  ThreeBytes b = ram_peek3(emu, pc);
  CPUInst inst = decodeInst(pc, b);
  auto [first, inserted] = firstInstructions_.try_emplace(pc, ObservedInstruction{b});
  bool changedFromFirst = false;
  if (!inserted) {
    const bool differentOpcode = b.d[0] != first->second.bytes.d[0];
    const CPUInst initial = differentOpcode ? decodeInst(pc, first->second.bytes) : inst;
    bool differentOperands = false;
    for (unsigned i = 1; i < initial.size; ++i) {
      if (b.d[i] != first->second.bytes.d[i]) {
        differentOperands = true;
        break;
      }
    }
    changedFromFirst = differentOpcode || differentOperands;
    if (differentOperands)
      first->second.operandChanged = true;

    if (changedFromFirst) {
      auto &evidence = generations_.back().instructionEvidence[pc];
      auto record = [&](Generation::EvidenceCount &count) {
        ++count.executions;
        if (!count.first)
          count.first = Generation::EvidenceSample{
              b, emu->getRegs(), collectedInstructionCount_, emu->getCycles()};
      };
      if (differentOpcode) {
        record(evidence.differentOpcode);
        if (differentOperands)
          record(evidence.ambiguousLegacyOperandChange);
      } else {
        record(evidence.sameOpcodeDifferentOperands);
      }
    }
  }
  ++collectedInstructionCount_;
  Emu6502::Regs regs = emu->getRegs();
  // Effective address.
  uint16_t ea;
  if (inst.kind == CPUInstKind::RTS)
    ea = stack_peek16(emu, regs.sp) + 1;
  else if (inst.kind == CPUInstKind::RTI)
    ea = stack_peek16(emu, (uint8_t)(regs.sp + 1));
  else if (inst.kind == CPUInstKind::BRK)
    ea = debug_peek(emu, 0xFFFE) + (debug_peek(emu, 0xFFFF) << 8);
  else
    ea = operandEA(emu, regs, inst.addrMode, inst.operand);

  if (changedFromFirst && pc < 0xC000 && static_cast<unsigned>(pc) + inst.size <= 0xC000) {
    auto &variants = generations_.back().executedInstructionVariants[pc];
    InstructionBytes instructionBytes;
    for (unsigned i = 0; i < inst.size; ++i)
      instructionBytes.push_back(b.d[i]);
    auto variant = std::find_if(variants.begin(), variants.end(), [&](const auto &candidate) {
      return candidate.bytes == instructionBytes;
    });
    if (variant == variants.end()) {
      variants.push_back(Generation::ExecutedInstructionVariant{});
      variant = std::prev(variants.end());
      variant->bytes = instructionBytes;
      variant->first = Generation::EvidenceSample{
          b, regs, collectedInstructionCount_, emu->getCycles()};
    }
    ++variant->executions;
    if (instIsBranch(inst.kind, inst.addrMode) || inst.kind == CPUInstKind::RTS)
      variant->branchTargets.insert(ea);
  }

  // Track whether D was ever set and used as set.
  if (regs.status & Emu6502::STATUS_D) {
    collected_.decimalSet = true;
    if (inst.kind == CPUInstKind::ADC)
      collected_.decimalADC = true;
    if (inst.kind == CPUInstKind::SBC)
      collected_.decimalSBC = true;
  }

  // Check for stack over/under flow.
  if (inst.kind == CPUInstKind::TXS) {
    virtualSP_ = regs.x;
  } else if (int stackChange = getStackChange(inst.kind)) {
    // The real stack may have been updated explicitly with setRegs().
    if ((virtualSP_ & 255) != regs.sp) {
      fprintf(stderr, "STACK RESET from $%02X to $%02X PC $%04X\n", virtualSP_, regs.sp, pc);
      virtualSP_ = regs.sp;
    }

    int newSP = virtualSP_ + stackChange;
    if (newSP < -1) {
      // SP is the next address to push to, so -1 is fine, but if we went smaller
      // than -1, then we underflowed.
      fprintf(stderr, "STACK UNDERFLOW from %d to %d at PC $%04X\n", virtualSP_, newSP, pc);
      collected_.stackUnderflow = true;
      virtualSP_ = newSP & 0xFF;
    } else if (newSP > 255) {
      fprintf(stderr, "STACK OVERFLOW from %d to %d at PC $%04X\n", virtualSP_, newSP, pc);
      collected_.stackOverflow = true;
      virtualSP_ = newSP & 0xFF;
    } else {
      virtualSP_ = newSP;
    }
  }

  if (memory.written.get(pc)) {
    // We are executing an instruction that we previously modified. Mark it as a
    // generated instruction.
    memory.execStart.set(pc, true);
    memory.execFull.setMulti(pc, pc + inst.size, true);
  }

  if (instIsBranch(inst.kind, inst.addrMode) || inst.kind == CPUInstKind::RTS) {
    branchTargets_.insert(ea);
    allBranches_.insert(BranchDesc{.origin = pc, .target = ea});
    if (limit_ && icount_ >= limit_)
      return Emu6502::StopReason::StopRequesed;
    ++icount_;
  } else if (instWritesMemNormal(inst.kind, inst.addrMode)) {
    const bool explicitStore = inst.kind == CPUInstKind::STA ||
        inst.kind == CPUInstKind::STX || inst.kind == CPUInstKind::STY;
    const bool deferToWriteObserver =
        explicitStore && emu->isOrdinaryWritableRAM(ea);
    if (memory.execStart.get(ea) && !deferToWriteObserver) {
      // We are modifying something that we executed. Save all previously generated instructions.
      saveGeneration(emu, regs);
    }
    memory.written.set(ea, true);
  }
  return Emu6502::StopReason::None;
}

void DebugState6502::saveGeneration(
    const Emu6502 *emu, Emu6502::Regs regs, const Emu6502::MemoryWrite *pendingWrite) {
  auto &memory = memoryTracking_;
  fprintf(stderr, "Recording generation %zu\n", generations_.size());
  generations_.emplace_back(regs);
  auto &gen = generations_.back();

  unsigned from = 0;
  const auto &ram = emu->getMainRAM();
  while ((from = memory.execFull.findSetBit(from)) != memory.execFull.size()) {
    unsigned to = memory.execFull.findClearBit(from + 1);
    fprintf(stderr, "  Segment [$%04X..$%04X]\n", from, to - 1);
    branchTargets_.insert(from);
    if (pendingWrite && pendingWrite->address >= from && pendingWrite->address < to) {
      std::vector<uint8_t> snapshot(ram + from, ram + to);
      snapshot[pendingWrite->address - from] = pendingWrite->oldValue;
      gen.addRange(from, to - from, snapshot.data());
    } else {
      gen.addRange(from, to - from, ram + from);
    }
    memory.written.setMulti(from, to, false);
    if (to == memory.execFull.size())
      break;
    from = to + 1;
  }

  memory.execStart.clear();
  memory.execFull.clear();
}
