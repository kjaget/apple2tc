/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "apple2tc/DebugState6502.h"

#include "apple2tc/a2symbols.h"

#include <algorithm>
#include <cstdlib>

namespace {

/// Physical index that a read of `addr` uses: `addr` itself below $D000, and
/// the store that the card maps there otherwise (plan Section 5.3). Without a
/// card, every address is its own index, as before the card was modelled.
unsigned readIndex(const a2_language_card_t *card, uint16_t addr) {
  if (!card || addr < 0xD000)
    return addr;
  unsigned offset = 0;
  const a2_lc_store_t store = a2_lc_read_store(a2_language_card_mapping(card), addr, &offset);
  return a2_lc_phys_index(store, offset);
}

/// Physical index that a write of `addr` reaches, or A2_LC_PHYS_NONE for a
/// write that the card drops (write-protected).
unsigned writeIndex(const a2_language_card_t *card, uint16_t addr) {
  if (!card || addr < 0xD000)
    return addr;
  unsigned offset = 0;
  const a2_lc_store_t store = a2_lc_write_store(a2_language_card_mapping(card), addr, &offset);
  return store == A2_LC_STORE_NONE ? A2_LC_PHYS_NONE : a2_lc_phys_index(store, offset);
}

/// The card store that holds physical index `phys` (a card index, not below $D000).
a2_lc_store_t storeOfPhys(unsigned phys) {
  if (phys >= A2_LC_PHYS_HIGH)
    return A2_LC_STORE_HIGH;
  if (phys >= A2_LC_PHYS_BANK2)
    return A2_LC_STORE_BANK2;
  if (phys >= A2_LC_PHYS_BANK1)
    return A2_LC_STORE_BANK1;
  return A2_LC_STORE_ROM;
}

/// The CPU address that a card index is seen at under the mapping that selects it.
uint16_t cpuOfPhys(unsigned phys) {
  if (phys < A2_LC_PHYS_ROM)
    return static_cast<uint16_t>(phys);
  switch (storeOfPhys(phys)) {
  case A2_LC_STORE_HIGH:
    return static_cast<uint16_t>(0xE000 + (phys - A2_LC_PHYS_HIGH));
  case A2_LC_STORE_BANK2:
    return static_cast<uint16_t>(0xD000 + (phys - A2_LC_PHYS_BANK2));
  case A2_LC_STORE_BANK1:
    return static_cast<uint16_t>(0xD000 + (phys - A2_LC_PHYS_BANK1));
  default:
    return static_cast<uint16_t>(0xD000 + (phys - A2_LC_PHYS_ROM));
  }
}

/// First physical index of a card store.
unsigned physBaseOf(a2_lc_store_t store) {
  switch (store) {
  case A2_LC_STORE_BANK1:
    return A2_LC_PHYS_BANK1;
  case A2_LC_STORE_BANK2:
    return A2_LC_PHYS_BANK2;
  case A2_LC_STORE_HIGH:
    return A2_LC_PHYS_HIGH;
  default:
    return A2_LC_PHYS_ROM;
  }
}

/// Byte of a card store, read from the store and not from the visible view.
uint8_t cardByte(const a2_language_card_t *card, unsigned phys) {
  const a2_lc_store_t store = storeOfPhys(phys);
  unsigned size = 0;
  const uint8_t *base = a2_language_card_store(card, store, &size);
  return base[phys - physBaseOf(store)];
}

/// Record one executed instruction under `key`: its first-observed bytes, and
/// any later difference in opcode or operands (plan 2.3). `pc` is the CPU
/// address the bytes were fetched from, and `inst` decodes `b` at that address.
/// With `recordVariants` false only the first-observed bytes are kept. A CPU
/// address in $D000-$FFFF with a card has one variant per store, so its
/// evidence is kept per store (UpperInstructionVariants) and not per address.
template <typename Key, typename FirstMap, typename VariantMap>
void observeInstruction(FirstMap &firsts, VariantMap &variants, const Key &key, uint16_t pc,
                        const ThreeBytes &b, const CPUInst &inst, bool recordVariants) {
  auto [first, inserted] = firsts.try_emplace(key, ObservedInstruction{b});
  if (inserted)
    return;
  const bool differentOpcode = b.d[0] != first->second.bytes.d[0];
  const CPUInst initial = differentOpcode ? decodeInst(pc, first->second.bytes) : inst;
  bool differentOperands = false;
  for (unsigned i = 1; i < initial.size; ++i) {
    if (b.d[i] != first->second.bytes.d[i]) {
      differentOperands = true;
      break;
    }
  }
  if (differentOperands)
    first->second.operandChanged = true;
  if (recordVariants && (differentOpcode || differentOperands)) {
    auto &evidence = variants[key];
    if (differentOpcode)
      evidence.opcodes.insert(b.d[0]);
    else
      for (unsigned i = 1; i < initial.size; ++i)
        if (b.d[i] != first->second.bytes.d[i])
          evidence.operandMask |= static_cast<uint8_t>(1U << i);
  }
}

} // namespace

const char *DebugState6502::storeName(uint8_t store) {
  switch (static_cast<a2_lc_store_t>(store)) {
  case A2_LC_STORE_ROM:
    return "rom";
  case A2_LC_STORE_BANK1:
    return "bank1";
  case A2_LC_STORE_BANK2:
    return "bank2";
  case A2_LC_STORE_HIGH:
    return "high";
  case A2_LC_STORE_NONE:
  default:
    return "main";
  }
}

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
  std::fill(lastSaved_.begin(), lastSaved_.end(), 0);
  savedValid_.clear();
  firstInstructions_.clear();
  instructionVariants_.clear();
  upperFirstInstructions_.clear();
  upperVariants_.clear();
  card_ = emu->languageCard();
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
  instructionVariants_.clear();
  upperFirstInstructions_.clear();
  upperVariants_.clear();
  std::fill(lastSaved_.begin(), lastSaved_.end(), 0);
  savedValid_.clear();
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
  const bool upperWithCard = card_ && pc >= 0xD000;
  observeInstruction(firstInstructions_, instructionVariants_, pc, pc, b, inst, !upperWithCard);
  if (upperWithCard) {
    const UpperKey key{static_cast<uint8_t>(storeOfPhys(readIndex(card_, pc))), pc};
    observeInstruction(upperFirstInstructions_, upperVariants_, key, pc, b, inst, true);
  }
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

  // Keyed by the physical index of each byte under the mapping that is current
  // before the instruction runs (plan Section 5.3).
  const unsigned fetch = readIndex(card_, pc);
  if (memory.written.get(fetch)) {
    // We are executing an instruction that we previously modified. Mark it as a
    // generated instruction.
    memory.execStart.set(fetch, true);
    for (unsigned i = 0; i < inst.size; ++i)
      memory.execFull.set(readIndex(card_, static_cast<uint16_t>(pc + i)), true);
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
    // A write that the card drops (write-protected) changes nothing.
    const unsigned target = writeIndex(card_, ea);
    if (target != A2_LC_PHYS_NONE) {
      if (memory.execStart.get(target) && !deferToWriteObserver) {
        // We are modifying something that we executed. Save all previously generated instructions.
        saveGeneration(emu, regs);
      }
      memory.written.set(target, true);
    }
  }
  return Emu6502::StopReason::None;
}

void DebugState6502::saveGeneration(
    const Emu6502 *emu, Emu6502::Regs regs, const Emu6502::MemoryWrite *pendingWrite) {
  auto &memory = memoryTracking_;
  Generation gen(regs);
  if (card_)
    gen.card = a2_language_card_mapping(card_);

  unsigned from = 0;
  const auto &ram = emu->getMainRAM();
  while ((from = memory.execFull.findSetBit(from)) != memory.execFull.size()) {
    unsigned to = memory.execFull.findClearBit(from + 1);
    branchTargets_.insert(cpuOfPhys(from));
    unsigned runStart = 0;
    uint8_t runStore = kMainStore;
    std::vector<uint8_t> runBytes;
    auto finishRun = [&]() {
      if (runBytes.empty())
        return;
      gen.addRange(cpuOfPhys(runStart), static_cast<uint16_t>(runBytes.size()), runStore,
                   runBytes.data());
      runBytes.clear();
    };
    for (unsigned address = from; address < to; ++address) {
      // A run stays within one store, so its bytes are contiguous in the store.
      const uint8_t store = (card_ && address >= A2_LC_PHYS_ROM)
          ? static_cast<uint8_t>(storeOfPhys(address))
          : kMainStore;
      if (!runBytes.empty() && store != runStore)
        finishRun();
      uint8_t value = (card_ && address >= A2_LC_PHYS_ROM) ? cardByte(card_, address)
                                                          : ram[address];
      if (pendingWrite && pendingWrite->address == address)
        value = pendingWrite->oldValue;
      if (!savedValid_.get(address) || lastSaved_[address] != value) {
        if (runBytes.empty()) {
          runStart = address;
          runStore = store;
        }
        runBytes.push_back(value);
        lastSaved_[address] = value;
        savedValid_.set(address, true);
      } else {
        finishRun();
      }
    }
    finishRun();
    memory.written.setMulti(from, to, false);
    if (to == memory.execFull.size())
      break;
    from = to + 1;
  }

  memory.execStart.clear();
  memory.execFull.clear();
  if (!gen.descs.empty()) {
    if (std::getenv("A2TC_VERBOSE")) {
      fprintf(stderr, "Recording generation %zu\n", generations_.size());
      for (const auto &desc : gen.descs)
        fprintf(stderr, "  Segment [$%04X..$%04X]\n", static_cast<unsigned>(desc.addr),
                static_cast<unsigned>(desc.addr) + desc.len - 1);
    }
    generations_.push_back(std::move(gen));
  }
}
