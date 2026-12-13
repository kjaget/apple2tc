/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "Disas.h"

#include "GenerationState.h"

#include "apple2tc/a2io.h"
#include "apple2tc/apple2iodefs.h"
#include "apple2tc/apple2plus_rom.h"
#include "apple2tc/support.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

void AsmBlock::splitInto(AsmBlock *nextBlock) {
  assert(nextBlock != this);
  assert(addrInside(nextBlock->addr()) && "Block to split into must overlap this one");
  assert(nextBlock->addr() != addr() && "Block to split into must have a greater start addr");
  assert(size() && "This block must have non-zero size (otherwise it wouldn't overlap anything)");
  assert(!nextBlock->size() && "Block to split into must not have a size");

  decodedBody_.reset();
  nextBlock->decodedBody_.reset();
  nextBlock->size_ = size_ + addr_ - nextBlock->addr_;
  size_ = nextBlock->addr_ - addr_;

  nextBlock->successors_.moveFrom(std::move(successors_));

  // Set our only successor as the next block.
  successors_.push_back(nextBlock);
}

unsigned AsmBlock::baseCycles(const Disas *disas) const {
  unsigned total = 0;
  for (const auto &addrInst : instructions(disas)) {
    // A block may end in an invalid-instruction terminator (see the class
    // comment above): the disassembler cut it off there because the bytes
    // don't decode, and the code generated for it is an abort stub, not a
    // real 6502 instruction. cpuInstCycles() asserts against exactly this
    // case -- "there is no meaningful cost for an instruction that was never
    // really executed" -- so it contributes nothing to the block's cost.
    if (addrInst.second.kind == CPUInstKind::INVALID)
      continue;
    total += cpuInstCycles(addrInst.second.kind, addrInst.second.addrMode);
  }
  return total;
}

AsmBlock::InstIterator::InstIterator(
    const Disas *disas,
    uint32_t addr,
    std::shared_ptr<const DecodedInstructionBody> body)
    : EndIterator(addr), disas_(disas), body_(std::move(body)) {
  if (body_) {
    auto it = std::lower_bound(
        body_->begin(), body_->end(), addr, [](const Inst &inst, uint32_t target) {
          return inst.first < target;
        });
    if (it == body_->end() || it->first != addr)
      throw std::logic_error("cached block body does not start at the requested instruction");
    bodyIndex_ = static_cast<size_t>(it - body_->begin());
    inst_ = *it;
  } else {
    inst_ = std::make_pair((uint16_t)addr, disas->decodeCode((uint16_t)addr));
  }
}

AsmBlock::InstIterator &AsmBlock::InstIterator::operator++() {
  addr_ += inst_.second.size;
  if (body_) {
    ++bodyIndex_;
    if (bodyIndex_ < body_->size())
      inst_ = (*body_)[bodyIndex_];
  } else {
    inst_ = std::make_pair((uint16_t)addr_, disas_->decodeCode((uint16_t)addr_));
  }
  return *this;
}

CPUInst Disas::decodeCode(uint16_t addr) const {
  auto it = observedCode_.find(addr);
  if (it != observedCode_.end())
    return decodeInst(addr, it->second);
  return decodeInst(addr, peek3(addr));
}

Range intersect(const Range &a, const Range &b) {
  return {std::max(a.from, b.from), std::min(a.to, b.to)};
}

Disas::Disas(std::string runDataPath) : runDataPath_(std::move(runDataPath)) {
  memset(memory_, 0xFF, sizeof(memory_));
}

Disas::~Disas() = default;

void Disas::loadBinary(uint16_t addr, const uint8_t *data, size_t len, bool announce) {
  if (len == 0)
    return;
  if (addr + len > 0x10000)
    throw std::range_error("binary is too large");
  if (languageCard_ && addr + len > 0xC000)
    throw std::runtime_error("the language-card mapping requires the input binary to be in main RAM");
  addMemRange(MemRange(addr, (uint16_t)(addr + len - 1), true));
  memcpy(memory_ + addr, data, len);

  if (announce)
    printf("// Loaded binary at [$%04X..$%04X]\n", addr, (uint16_t)(addr + len - 1));
}

void Disas::loadROM(const uint8_t *data, size_t len, bool inputROM) {
  if (len == 0)
    return;
  if (len > 0x10000)
    throw std::range_error("ROM is too large");
  const uint16_t start = 0x10000 - len;
  addMemRange(MemRange(start, 0xFFFF, false));
  if (inputROM)
    inputROMRange_ = Range{start, 0xFFFF};
  memcpy(memory_ + start, data, len);
  fprintf(stderr, "Auto-loaded Apple II ROM\n");
}

void Disas::loadDisk2ROM() {
    if (disk2ROM_ && *disk2ROM_) {
      for (const auto &range : memRanges_)
        if (range.from <= 0xC6FF && range.to >= 0xC600) {
          if (range.from != 0xC600 || range.to != 0xC6FF || range.writable)
            throw std::runtime_error("Disk II ROM overlaps an input memory range");
          for (unsigned i = 0; i != 0x100; ++i)
            if (memory_[0xC600 + i] != a2_disk2_rom_peek(i))
              throw std::runtime_error("Disk II ROM conflicts with the input memory range");
          return;
        }
    }
    const auto it = findMemRange(0xC600);
    if (it == memRanges_.cend()) {
      addMemRange(MemRange(0xC600, 0xC6FF, false));
      for (unsigned i = 0; i != 0x100; ++i)
        memory_[0xC600 + i] = a2_disk2_rom_peek(i);
      fprintf(stderr, "Auto-loaded Disk II ROM\n");
    }
}

void Disas::addMemRange(MemRange range) {
  if (range.from > range.to)
    return;
  // Point `it` to the first range with starting address larger than this range's ending address.
  auto it = std::upper_bound(
      memRanges_.begin(), memRanges_.end(), range.to, [](uint16_t to, const MemRange &b) {
        return to < b.from;
      });

  // There is either no next range, or it doesn't overlap us. The only possible overlap is with
  // the previous range.
  if (it != memRanges_.begin()) {
    auto r = intersect(range, *(it - 1));
    if (!r.empty())
      throw std::logic_error("MemRange overlap");
  }

  memRanges_.insert(it, range);
  memoryMapping_.setRange(
      range.from, range.to,
      range.writable ? generation_state::PackedMemoryMapping::State::Writable
                     : generation_state::PackedMemoryMapping::State::ReadOnly);
}

std::vector<MemRange>::const_iterator Disas::findMemRange(uint16_t addr) const {
  auto it = std::upper_bound(
      memRanges_.begin(), memRanges_.end(), addr, [](uint16_t addr, const MemRange &b) {
        return addr < b.from;
      });
  // Check if the target overlaps the previous range.
  if (it != memRanges_.begin()) {
    --it;
    if (it->inside(addr))
      return it;
  }
  return memRanges_.end();
}

AsmBlock *Disas::addWork(uint16_t addr, AsmBlock **curBlock) {
  auto res = asmBlocks_.try_emplace(addr, addr);
  AsmBlock *block = &res.first->second;
  // Already exists? We are done.
  if (!res.second)
    return block;

  // Is this a ROM call, check if we need to install Apple II ROM
  if (addr > A2_IO_RANGE_END && (memRanges_.empty() || memRanges_.back().to < addr)) {
    loadROM(apple2plus_rom, apple2plus_rom_len);
  }

  // Disk II boot ROM sits in the $C600-$C6FF soft-switch window. The live
  // emulator resolves it via the IO layer, but the disassembler needs the bytes
  // present in its own `memory_` image before `--code-at` can validate the target.
  if (addr >= 0xC600 && addr <= 0xC6FF && (!disk2ROM_ || *disk2ROM_)) {
    loadDisk2ROM();
  }

  // Iterate while the previous block overlaps addr.
  for (auto it = res.first;;) {
    if (it == asmBlocks_.begin())
      break;
    --it;
    if (!it->second.addrInside(addr))
      break;

    AsmBlock *prevBlock = &it->second;
    uint32_t iaddr = prevBlock->addr();
    assert(iaddr < addr && "A previous block must start at smaller address");
    do
      iaddr += decodeCode((uint16_t)iaddr).size;
    while (iaddr < addr);

    if (iaddr == addr) {
      // addr matches an instruction start in prevBlock. So, we must split
      // prevBlock in two at that point.
      prevBlock->splitInto(block);
      if (curBlock && *curBlock == prevBlock)
        *curBlock = block;
      return block;
    }

    // addr does not correspond to an instruction start in prevBlock. Nothing
    // more we can do. Later when we finish `block`, we can try to see if they
    // get back into alignment later (they often do after one instruction).
  }

  // We created a new block and it didn't split an existing one, so enqueue it
  // for processing.
  work_.push_back(block);
  return block;
}

void Disas::identifyAsmBlocks() {
  while (!work_.empty()) {
    AsmBlock *block = work_.front();
    work_.pop_front();

    uint32_t addr = block->addr();
    for (;;) {
      if (addr < 0x10000 && recordedOnly_[block->addr()] != recordedOnly_[addr]) {
        block->setEndAddress(addr);
        AsmBlock *next = addWork((uint16_t)addr, nullptr);
        block->finish(next, nullptr);
        break;
      }
      if (addr < 0x10000 && !canDecodeCode((uint16_t)addr)) {
        // Keep a fall-through target for the CFG, but do not generate code for
        // an upper-memory address absent from the recording.
        if (addr == block->addr()) {
          block->setEndAddress(addr + 1);
          block->finish(nullptr, nullptr, true);
        } else {
          block->setEndAddress(addr);
          block->finish(addWork((uint16_t)addr, nullptr), nullptr);
        }
        break;
      }
      if (!memoryWritability(static_cast<uint16_t>(addr))) {
        if (generationMode_)
          ++generationWarnings_.undefinedMemory[static_cast<uint16_t>(addr)];
        else
          fprintf(stderr, "warning: accessing undefined memory at $%04X\n", addr);
      }
      // If we already started a basic block and encounter another one, we must
      // terminate the current one and "fall" into the found one.
      if (addr != block->addr()) {
        if (auto *next = findAsmBlockAt(addr)) {
          block->setEndAddress(addr);
          block->finish(next, nullptr, next->invalid());
          break;
        }
      }

      CPUInst inst = decodeCode((uint16_t)addr);
      if (addr + inst.size <= 0x10000 &&
          recordedOnly_[addr] != recordedOnly_[addr + inst.size - 1])
        throw std::runtime_error(format(
            "the language-card mapping does not support an instruction crossing $D000 at $%04X", addr));
      const bool recordedOnly = recordedOnly_[addr];
      addr += inst.size;
      if (inst.isInvalid()) {
        if (generationMode_)
          ++generationWarnings_.invalidInstruction[static_cast<uint16_t>(addr - 1)];
        else
          fprintf(stderr, "warning: invalid instruction at $%04X\n", addr - 1);
        block->setEndAddress(addr);
        block->finish(nullptr, nullptr, true);
        break;
      }

      if (inst.kind == CPUInstKind::JMP) {
        block->setEndAddress(addr);
        AsmBlock *branch =
            inst.addrMode == CPUAddrMode::Abs ? addWork(inst.operand, &block) : nullptr;
        block->finish(nullptr, branch);
        break;
      } else if (inst.kind == CPUInstKind::JSR) {
        block->setEndAddress(addr);
        // A routine declared with --inline-str consumes the NUL-terminated
        // bytes that follow the call and returns past them, so control resumes
        // after the terminator rather than at `addr`. Tracing `addr` instead is
        // what decodes the first byte of a string as an instruction.
        AsmBlock *fall = addWork(
            inlineStr_.count(inst.operand) ? inlineStrContinuation(addr) : addr, nullptr);
        AsmBlock *branch = addWork(inst.operand, &block);
        block->finish(fall, branch);
        break;
      } else if (inst.addrMode == CPUAddrMode::Rel) {
        block->setEndAddress(addr);
        AsmBlock *fall = addWork(addr, nullptr);
        AsmBlock *branch = addWork(inst.operand, &block);
        block->finish(fall, branch);
        break;
      } else if (inst.kind == CPUInstKind::BRK) {
        block->setEndAddress(addr);
        // RTI resumes two bytes after BRK, not at the following opcode byte.
        addWork((uint16_t)(addr - inst.size + 2), nullptr);
        if (memRanges_.empty() || memRanges_.back().to < A2_IRQ_VEC + 1) {
          loadROM(apple2plus_rom, apple2plus_rom_len);
          fprintf(stderr, "Auto-loaded Apple II ROM\n");
        }
        AsmBlock *branch = recordedOnly ? nullptr : addWork(peek16(A2_IRQ_VEC), &block);
        block->finish(nullptr, branch, true);
        break;
      } else if (inst.kind == CPUInstKind::RTS || inst.kind == CPUInstKind::RTI) {
        block->setEndAddress(addr);
        block->finish(nullptr, nullptr);
        break;
      }

      // If we wrapped around.
      if (addr >= 0x10000) {
        block->setEndAddress(addr);
        AsmBlock *next = addWork((uint16_t)addr, nullptr);
        block->finish(next, nullptr);
        break;
      }
    }
  }
}

uint16_t Disas::inlineStrContinuation(uint16_t strAddr) const {
  // The string cannot run past the end of memory, and a routine declared by
  // mistake would otherwise walk the whole address space looking for a byte
  // that is not there. Stopping at the wrap point turns that into a decode
  // error at a nameable address instead of a silent scan.
  for (uint32_t a = strAddr; a < 0x10000; ++a) {
    if (peek((uint16_t)a) == 0)
      return (uint16_t)(a + 1);
  }
  throw std::runtime_error(format(
      "--inline-str: the string at $%04X has no $00 terminator before the end of memory",
      (unsigned)strAddr));
}

void Disas::applyCodeAt() {
  if (codeAt_.empty())
    return;

  // `--code-at` is meaningful even without a recording, since its edges are
  // asserted rather than observed. Synthesize an empty RuntimeData so they
  // reach the disassembler through the ordinary path.
  if (!runData_)
    runData_ = std::make_unique<RuntimeData>();
  branchOverlay_.emplace(BranchOverlay{runData_->branchTargets, runData_->allBranches});

  for (const auto &edge : codeAt_) {
    // Seeds disassembly of the target.
    branchOverlay_->branchTargets.push_back(edge.target);
    // Makes the target a successor of the branch at the origin. That is what
    // turns it into a "dynamic block", which is what gets an entry in the
    // generated address-to-block map -- without it the target would be
    // decompiled but unreachable.
    auto &targets = branchOverlay_->allBranches[edge.origin];
    if (std::find(targets.begin(), targets.end(), edge.target) == targets.end()) {
      targets.push_back(edge.target);
      // RuntimeData::load() sorts each target list; keep that invariant.
      std::sort(targets.begin(), targets.end());
    }
  }

  // branchTargets is documented as sorted by address. Note this only runs when
  // there is at least one edge, so a plain --run-data build is untouched.
  auto &bt = branchOverlay_->branchTargets;
  std::sort(bt.begin(), bt.end());
  bt.erase(std::unique(bt.begin(), bt.end()), bt.end());

  printf("// --code-at: %zu asserted edges applied\n", codeAt_.size());
}

void Disas::validateCodeAt() const {
  for (const auto &edge : codeAt_) {
    const AsmBlock *targetBlock = cfindAsmBlockAt(edge.target);
    if (!targetBlock)
      throw std::runtime_error(format(
          "--code-at: target $%04X is not the start of a basic block", (unsigned)edge.target));

    // Whether untraced bytes are really code is precisely what --code-at
    // asserts, so a target pointing at data cannot be diagnosed in general --
    // the disassembler will happily decode anything. The one cheap signal is
    // the target failing to decode at all, which catches the common typo.
    //
    // Deliberately the *first* instruction and not AsmBlock::invalid(), which
    // means "ends in an invalid instruction". Blocks legitimately end that way
    // when real code runs into undecodable bytes -- past a BRK, or at the end
    // of the binary -- and a warning that fires on good input gets ignored.
    if (recordedOnly_[edge.target]) {
      if (!canDecodeCode(edge.target))
        throw std::runtime_error(format(
            "--code-at: target $%04X was not recorded", (unsigned)edge.target));
    } else {
      for (auto [addr, inst] : targetBlock->instructions(this)) {
        if (inst.kind == CPUInstKind::INVALID)
          fprintf(
              stderr,
              "warning: --code-at: target $%04X does not decode to a valid instruction, "
              "so it is probably not code\n",
              (unsigned)edge.target);
        break; // Only the first instruction is of interest.
      }
    }

    if (recordedOnly_[edge.origin]) {
      auto it = observedCode_.find(edge.origin);
      if (it != observedCode_.end()) {
        CPUOpcode inst = decodeOpcode(it->second.d[0]);
        if (instIsBranch(inst.kind, inst.addrMode) && inst.kind != CPUInstKind::BRK)
          continue;
      }
      throw std::runtime_error(format(
          "--code-at: origin $%04X has no recorded branch opcode", (unsigned)edge.origin));
    }

    std::optional<CPUInst> originInst{};
    if (const AsmBlock *block = cfindAsmBlockContaining(edge.origin)) {
      for (auto [addr, inst] : block->instructions(this)) {
        if (addr >= edge.origin) {
          if (addr == edge.origin)
            originInst = inst;
          break;
        }
      }
    }

    if (!originInst)
      throw std::runtime_error(format(
          "--code-at: origin $%04X is not the start of a disassembled instruction",
          (unsigned)edge.origin));

    // These are exactly the instructions GenIR consults branchTargetsFrom() for.
    // A JMP or JSR with a plain literal operand is accepted here but cannot
    // actually take an extra target; GenIR warns about that separately.
    if (!instIsBranch(originInst->kind, originInst->addrMode) ||
        originInst->kind == CPUInstKind::BRK)
      throw std::runtime_error(format(
          "--code-at: the instruction at origin $%04X is not a branch. Only RTS, RTI, JMP, JSR "
          "and conditional branches can be given extra targets",
          (unsigned)edge.origin));
  }
}

void Disas::cacheDisassemblyBodies() {
  if (!disassemblyBodyCache_)
    return;

  std::set<uint16_t> overlappingBlocks;
  const AsmBlock *furthestBlock = nullptr;
  uint32_t furthestEnd = 0;
  for (const auto &[address, block] : asmBlocks_) {
    if (furthestBlock && disassemblyBodyRangesOverlap(
                             furthestBlock->addr(), furthestEnd, block.addr(), block.endAddr())) {
      overlappingBlocks.insert(static_cast<uint16_t>(furthestBlock->addr()));
      overlappingBlocks.insert(address);
    }
    if (block.endAddr() > furthestEnd) {
      furthestEnd = block.endAddr();
      furthestBlock = &block;
    }
  }

  for (auto it = asmBlocks_.begin(); it != asmBlocks_.end(); ++it) {
    AsmBlock &block = it->second;
    if (!block.size() || overlappingBlocks.count(it->first) ||
        !canDecodeCode(static_cast<uint16_t>(it->first)))
      continue;

    DisassemblyBodySignature signature{
        static_cast<uint16_t>(block.addr()), block.endAddr(), {}, 0};
    signature.memoryBytes.reserve(block.size());
    uint64_t contextHash = 14695981039346656037ull;
    const auto addContextByte = [&contextHash](uint8_t byte) {
      contextHash ^= byte;
      contextHash *= 1099511628211ull;
    };
    for (uint32_t address = block.addr(); address < block.endAddr(); ++address) {
      signature.memoryBytes.push_back(memory_[address]);
      const auto writability = memoryWritability(static_cast<uint16_t>(address));
      addContextByte(!writability ? 0 : (*writability ? 1 : 2));
      addContextByte(canDecodeCode(static_cast<uint16_t>(address)) ? 1 : 0);
      addContextByte(recordedOnly_[address] ? 1 : 0);
    }

    addContextByte(0xFF);
    for (auto observed = observedCode_.lower_bound(block.addr());
         observed != observedCode_.end() && observed->first < block.endAddr();
         ++observed) {
      addContextByte(static_cast<uint8_t>(observed->first));
      addContextByte(static_cast<uint8_t>(observed->first >> 8));
      for (uint8_t byte : observed->second.d)
        addContextByte(byte);
    }
    addContextByte(0xFE);
    signature.contextHash = contextHash;

    auto body = disassemblyBodyCache_->find(signature);
    if (!body) {
      DecodedInstructionBody decoded;
      decoded.reserve(block.size());
      for (const auto &[address, instruction] : block.instructions(this))
        decoded.emplace_back(address, instruction);
      body = disassemblyBodyCache_->insert(std::move(signature), std::move(decoded));
    }
    block.setDecodedBody(std::move(body));
  }
}

CompactAsmBlockStore::Key CompactAsmBlockStore::keyFor(const CompactAsmBlock &block) {
  return {
      static_cast<uint16_t>(block.address_),
      block.endAddress_,
      block.successors_,
      block.successorCount_,
      block.invalid_,
      block.misaligned_,
      block.decodedBody_.get(),
  };
}

size_t CompactAsmBlockStore::KeyHash::operator()(const Key &key) const {
  size_t hash = 0;
  const auto combine = [&hash](size_t value) {
    hash ^= value + 0x9e3779b9 + (hash << 6) + (hash >> 2);
  };
  combine(std::hash<uint16_t>{}(key.address));
  combine(std::hash<uint32_t>{}(key.endAddress));
  for (uint32_t successor : key.successors)
    combine(std::hash<uint32_t>{}(successor));
  combine(std::hash<uint8_t>{}(key.successorCount));
  combine(std::hash<bool>{}(key.invalid));
  combine(std::hash<bool>{}(key.misaligned));
  combine(std::hash<const DecodedInstructionBody *>{}(key.decodedBody));
  return hash;
}

CompactAsmBlockStore::MemoryStats CompactAsmBlockStore::memoryStats() const {
  return {
      static_cast<uint64_t>(blocks_.size()),
      static_cast<uint64_t>(blocks_.size()),
      static_cast<uint64_t>(handles_.bucket_count()),
  };
}

CompactAsmBlockStore::Handle CompactAsmBlockStore::intern(CompactAsmBlock block) {
  const Key key = keyFor(block);
  const auto existing = handles_.find(key);
  if (existing != handles_.end())
    return existing->second;
  if (blocks_.size() >= std::numeric_limits<Handle>::max())
    throw std::overflow_error("too many unique compact generation blocks");
  const auto handle = static_cast<Handle>(blocks_.size());
  blocks_.push_back(std::move(block));
  try {
    handles_.emplace(key, handle);
  } catch (...) {
    blocks_.pop_back();
    throw;
  }
  return handle;
}

void Disas::setCompactAsmBlockStore(std::shared_ptr<CompactAsmBlockStore> store) {
  if (!store)
    throw std::invalid_argument("compact generation block store must not be null");
  if (store == compactAsmBlockStore_)
    return;

  if (!compactBlocks_.empty()) {
    if (!compactAsmBlockStore_)
      throw std::logic_error("compact generation blocks have no owning store");
    std::vector<CompactAsmBlockStore::Handle> handles;
    handles.reserve(compactBlocks_.size());
    for (auto handle : compactBlocks_)
      handles.push_back(store->intern(compactAsmBlockStore_->at(handle)));
    compactBlocks_ = std::move(handles);
  }
  compactAsmBlockStore_ = std::move(store);
}

void Disas::compactGenerationBlocks(
    std::map<uint16_t, std::set<uint8_t>> *streamedOpcodeEvidence) {
  if (!compactBlocks_.empty())
    return;
  if (!compactAsmBlockStore_)
    compactAsmBlockStore_ = std::make_shared<CompactAsmBlockStore>();
  std::vector<CompactAsmBlockStore::Handle> compactBlocks;
  compactBlocks.reserve(asmBlocks_.size());
  for (const auto &[address, block] : asmBlocks_) {
    std::shared_ptr<const DecodedInstructionBody> decodedBody = block.decodedBody();
    if (!decodedBody) {
      DecodedInstructionBody decoded;
      if (canDecodeCode(static_cast<uint16_t>(address))) {
        for (const auto &instruction : block.instructions(this))
          decoded.push_back(instruction);
      } else {
        decoded.emplace_back(static_cast<uint16_t>(address), CPUInst::invalid());
      }
      decodedBody =
          std::make_shared<const DecodedInstructionBody>(std::move(decoded));
    }

    if (block.successorCount() > 2)
      throw std::logic_error("generation block has more than two successors");
    CompactAsmBlock compact;
    compact.address_ = address;
    compact.endAddress_ = block.endAddr();
    compact.successorCount_ = static_cast<uint8_t>(block.successorCount());
    compact.invalid_ = block.invalid();
    compact.misaligned_ = block.misaligned();
    compact.decodedBody_ = std::move(decodedBody);
    for (size_t successor = 0; successor < block.successorCount(); ++successor) {
      const AsmBlock *target = block.successor(successor);
      compact.successors_[successor] = target ? target->addr() : 0x10000;
    }
    if (streamedOpcodeEvidence) {
      for (const auto &[pc, inst] : *compact.decodedBody_) {
        (void)inst;
        if (memoryWritability(pc).has_value())
          (*streamedOpcodeEvidence)[pc].insert(peek(pc));
      }
    }
    compactBlocks.push_back(compactAsmBlockStore_->intern(std::move(compact)));
  }
  compactBlocks_ = std::move(compactBlocks);
  std::map<uint16_t, AsmBlock>().swap(asmBlocks_);
}

generation_state::GenerationObservation Disas::makeGenerationObservation(
    const generation_state::Projection &projection,
    const std::vector<int16_t> &values,
    const std::vector<int16_t> &cardValues,
    unsigned representativeIndex) const {
  generation_state::GenerationObservation observation;
  observation.sourcePath = runDataPath_;
  observation.sourceAliases.insert(runDataPath_);
  observation.representativeIndex = representativeIndex;
  observation.projection = projection;
  observation.projection.values = values;
  observation.projection.cardValues = cardValues;
  if (observation.projection.touched.size() !=
          observation.projection.values.size() ||
      observation.projection.cardTouched.size() !=
          observation.projection.cardValues.size())
    throw std::invalid_argument(
        "generation observation has mismatched projection vectors");
  observation.compactBlockHandles.reserve(compactBlocks_.size());
  for (auto handle : compactBlocks_)
    observation.compactBlockHandles.push_back(handle);
  for (const auto &[pc, bytes] : observedCode_) {
    (void)bytes;
    const auto writability = memoryWritability(pc);
    if (writability)
      observation.setExtraByte(pc, memory_[pc], writability);
  }
  return observation;
}

void Disas::releasePostCompactionState() {
  std::map<uint16_t, AsmBlock>().swap(asmBlocks_);
  std::deque<AsmBlock *>().swap(work_);
  std::map<uint16_t, LabelDesc>().swap(dataLabels_);
  branchOverlay_.reset();
}

Disas::GenerationMemoryStats Disas::generationMemoryStats() const {
  GenerationMemoryStats stats;
  stats.objectBytes = sizeof(*this);
  stats.fixedMemoryBytes = sizeof(memory_);
  stats.memRangesSize = memRanges_.size();
  stats.memRangesCapacity = memRanges_.capacity();
  stats.asmBlocksSize = asmBlocks_.size();
  stats.compactHandlesSize = compactBlocks_.size();
  stats.compactHandlesCapacity = compactBlocks_.capacity();
  stats.workDequeSize = work_.size();
  stats.workDequeCapacity = work_.size();
  stats.dataLabelsSize = dataLabels_.size();
  stats.selfModifiersBuckets = selfModifers_.bucket_count();
  stats.selfModifiedSize = selfModified_.size();
  stats.selfModifiedBuckets = selfModified_.bucket_count();
  stats.observedCodeSize = observedCode_.size();
  stats.recordedOnlyCapacity = recordedOnly_.capacity();
  if (branchOverlay_) {
    stats.branchOverlayBranches = branchOverlay_->allBranches.size();
    stats.branchOverlayBuckets = branchOverlay_->allBranches.bucket_count();
  } else if (runData_) {
    stats.branchOverlayBranches = runData_->allBranches.size();
  }
  return stats;
}

const CompactAsmBlock *Disas::findCompactBlock(uint16_t addr) const {
  if (!compactAsmBlockStore_)
    return nullptr;
  const auto it = std::lower_bound(
      compactBlocks_.begin(), compactBlocks_.end(), addr,
      [this](CompactAsmBlockStore::Handle handle, uint16_t address) {
        return compactAsmBlockStore_->at(handle).addr() < address;
      });
  if (it == compactBlocks_.end())
    return nullptr;
  const CompactAsmBlock &block = compactAsmBlockStore_->at(*it);
  return block.addr() == addr ? &block : nullptr;
}

const CompactAsmBlock *CompactAsmBlock::getFallBlock(const Disas *disas) const {
  if (!disas || successorCount_ == 0 || successors_[0] >= 0x10000)
    return nullptr;
  return disas->findCompactBlock(static_cast<uint16_t>(successors_[0]));
}

unsigned CompactAsmBlock::baseCycles(const Disas *disas) const {
  unsigned total = 0;
  for (const auto &instruction : instructions(disas)) {
    if (instruction.second.kind != CPUInstKind::INVALID)
      total += cpuInstCycles(instruction.second.kind, instruction.second.addrMode);
  }
  return total;
}

static void validateGenerationSegment(unsigned index, const RuntimeData::Segment &segment) {
  // Card segments are checked by the parser and projected separately.
  if (segment.store != RuntimeData::kMainStore)
    return;
  const uint32_t segmentEnd = (uint32_t)segment.addr + segment.bytes.size();
  if (segmentEnd > 0x10000)
    throw std::runtime_error(format(
        "generation %u segment exceeds address space at $%04X",
        index,
        segment.addr));
  if (segment.addr < 0xC100 && segmentEnd > 0xC000)
    throw std::runtime_error(format(
        "generation %u cannot materialize I/O segment at $%04X",
        index,
        segment.addr));
  if (segmentEnd > 0xC100)
    throw std::runtime_error(format(
        "generation %u does not support writes to $C100-$FFFF (segment at $%04X)",
        index,
        segment.addr));
}

void Disas::seedGenerationFirstInstructions() {
  if (!runData_ || !runData_->firstInstructions || runData_->firstInstructions->empty())
    throw std::runtime_error(
        "generation output requires non-empty FirstInstructions run-data");

  std::vector<bool> seededUnmapped(0x10000, false);
  std::vector<uint16_t> firstPC(0x10000, 0);
  // Addresses written by a recorded generation segment. Two first-observed
  // instructions that disagree about such an address come from different
  // versions of replaced code; the generation segments describe it, so the
  // address is left unseeded rather than rejecting the recording.
  std::vector<bool> coveredBySegment(0x10000, false);
  for (const auto &generation : runData_->generations)
    for (const auto &segment : generation.code) {
      if (segment.store != RuntimeData::kMainStore)
        continue;
      for (size_t i = 0; i < segment.bytes.size() && (size_t)segment.addr + i < 0x10000; ++i)
        coveredBySegment[segment.addr + i] = true;
    }
  std::vector<bool> conflicting(0x10000, false);
  unsigned conflictCount = 0;

  for (const auto &[pc, instruction] : *runData_->firstInstructions) {
    if (pc >= 0xC000 && pc < 0xC100)
      throw std::runtime_error(format(
          "generation output cannot materialize executable code in I/O at $%04X",
          pc));
    if (pc >= 0xC100) {
      observedCode_.emplace(pc, instruction.bytes);
      continue;
    }
    CPUInst inst = decodeInst(pc, instruction.bytes);
    if ((uint32_t)pc + inst.size > A2_IO_RANGE_START)
      throw std::runtime_error(format(
          "generation output cannot materialize instruction crossing $C000 at $%04X",
          pc));
    bool hasMappedByte = false;
    bool hasUnmappedByte = false;
    bool mappedByteDiffers = false;
    for (unsigned i = 0; i < inst.size; ++i) {
      uint16_t addr = (uint16_t)(pc + i);
      bool mapped = findMemRange(addr) != memRanges_.end();
      hasMappedByte |= mapped;
      hasUnmappedByte |= !mapped;
      mappedByteDiffers |= mapped && memory_[addr] != instruction.bytes.d[i];
    }
    const bool seedUnmappedBytes =
        !(hasMappedByte && hasUnmappedByte && mappedByteDiffers);

    for (unsigned i = 0; i < inst.size; ++i) {
      uint16_t addr = (uint16_t)(pc + i);
      uint8_t byte = instruction.bytes.d[i];
      if (findMemRange(addr) != memRanges_.end())
        continue;
      // A changed mapped byte means this observation is not a coherent image
      // for an instruction that also extends beyond the input binary. Leave
      // its unmapped tail unknown until a recorded generation supplies it.
      if (!seedUnmappedBytes)
        continue;
      if (conflicting[addr])
        continue;
      if (seededUnmapped[addr] && memory_[addr] != byte) {
        if (coveredBySegment[addr]) {
          conflicting[addr] = true;
          ++conflictCount;
          continue;
        }
        throw std::runtime_error(format(
            "conflicting first-observed bytes at $%04X (instruction PCs $%04X and $%04X)",
            addr,
            firstPC[addr],
            pc));
      }
      if (!seededUnmapped[addr]) {
        memory_[addr] = byte;
        seededUnmapped[addr] = true;
        firstPC[addr] = pc;
      }
    }
  }

  if (conflictCount) {
    for (uint32_t addr = 0; addr < A2_IO_RANGE_START; ++addr) {
      if (!conflicting[addr])
        continue;
      seededUnmapped[addr] = false;
      memory_[addr] = 0;
    }
    if (getenv("A2TC_VERBOSE"))
      fprintf(stderr,
              "Unseeded %u conflicting first-observed addresses covered by generations\n",
              conflictCount);
  }

  for (uint32_t addr = 0; addr < A2_IO_RANGE_START;) {
    if (!seededUnmapped[addr]) {
      ++addr;
      continue;
    }
    uint32_t from = addr++;
    while (addr < A2_IO_RANGE_START && seededUnmapped[addr])
      ++addr;
    addMemRange(MemRange((uint16_t)from, (uint16_t)(addr - 1), true));
  }
}

std::vector<Disas::UpperStoreCount> Disas::upperStoreCounts() const {
  std::vector<UpperStoreCount> counts;
  if (!generationMode_ || !runData_ || languageCardImage_.empty())
    return counts;
  const auto &start = runData_->languageCardStart;
  const bool romKnown = start && !start->powerOn && start->rom.size() == 0x3000;
  for (uint8_t store : {A2_LC_STORE_BANK1, A2_LC_STORE_BANK2, A2_LC_STORE_HIGH}) {
    UpperStoreCount count{store, 0, 0, 0};
    for (const auto &[key, observed] : runData_->upperFirstInstructions) {
      if (key.first != store)
        continue;
      const uint16_t pc = key.second;
      ++count.entries;
      const CPUInst inst = decodeInst(pc, observed.bytes);
      // Offset of pc in languageCardImage_ (bank1, bank2, then high RAM).
      size_t imageBase = store == A2_LC_STORE_BANK1   ? generation_state::kCardBank1Base
          : store == A2_LC_STORE_BANK2                ? generation_state::kCardBank2Base
                                                      : generation_state::kCardHighBase;
      const uint32_t storeStart = store == A2_LC_STORE_HIGH ? 0xE000 : 0xD000;
      const uint32_t storeEnd = store == A2_LC_STORE_HIGH ? 0x10000 : 0xE000;
      bool match = true;
      bool romMatch = true;
      for (unsigned i = 0; i < inst.size; ++i) {
        const uint32_t address = (uint32_t)pc + i;
        // An instruction that runs past its store's end cannot match that view.
        if (address < storeStart || address >= storeEnd)
          match = false;
        else if (languageCardImage_[imageBase + address - storeStart] != observed.bytes.d[i])
          match = false;
        if (romKnown && (address > 0xFFFF || start->rom[address - 0xD000] != observed.bytes.d[i]))
          romMatch = false;
      }
      if (match)
        ++count.matchView;
      if (romKnown && !romMatch)
        ++count.romMismatch;
    }
    counts.push_back(count);
  }
  // ROM store (plan 5.5): entries whose bytes equal the card ROM that the ROM
  // view holds. A power-on recording with its own ROM range has no image here,
  // so its entries count but match nothing.
  std::vector<uint8_t> romImage;
  if (romKnown)
    romImage = start->rom;
  else if (start && start->powerOn &&
           std::none_of(memRanges_.begin(), memRanges_.end(), [](const MemRange &mr) {
             return !mr.writable && mr.from >= 0xD000 && mr.to == 0xFFFF;
           }))
    romImage.assign(apple2plus_rom, apple2plus_rom + 0x3000);
  UpperStoreCount romCount{A2_LC_STORE_ROM, 0, 0, 0};
  for (const auto &[key, observed] : runData_->upperFirstInstructions) {
    if (key.first != A2_LC_STORE_ROM)
      continue;
    ++romCount.entries;
    const CPUInst inst = decodeInst(key.second, observed.bytes);
    bool match = !romImage.empty();
    for (unsigned i = 0; i < inst.size && match; ++i) {
      const uint32_t address = (uint32_t)key.second + i;
      match = address >= 0xD000 && address <= 0xFFFF &&
              romImage[address - 0xD000] == observed.bytes.d[i];
    }
    if (match)
      ++romCount.matchView;
  }
  counts.push_back(romCount);
  return counts;
}

void Disas::materializeStoreView(uint8_t store) {
  if (!generationMode_ || languageCardImage_.empty() || !runData_)
    throw std::logic_error("store view requires a materialized generation state");
  const auto &start = runData_->languageCardStart;
  if (store == A2_LC_STORE_ROM) {
    if (!start)
      throw std::runtime_error("ROM store view needs the language-card start state");
    if (start->powerOn) {
      // The card ROM a power-on program loads is the one printMemoryDefinitions()
      // emits: the recorded ROM range when the machine recorded one, else the
      // built-in Apple II+ ROM. The view must hold the same bytes.
      const bool recordedROM = std::any_of(memRanges_.begin(), memRanges_.end(), [](const MemRange &mr) {
        return !mr.writable && mr.from >= 0xD000 && mr.to == 0xFFFF;
      });
      if (!recordedROM)
        std::copy(apple2plus_rom, apple2plus_rom + 0x3000, memory_ + 0xD000);
    } else {
      if (start->rom.size() != 0x3000)
        throw std::runtime_error("ROM store view needs the recorded card ROM");
      std::copy(start->rom.begin(), start->rom.end(), memory_ + 0xD000);
    }
  } else {
    if (store != A2_LC_STORE_BANK1 && store != A2_LC_STORE_BANK2 && store != A2_LC_STORE_HIGH)
      throw std::invalid_argument("unknown card store for a view");
    const size_t bankBase = store == A2_LC_STORE_BANK1 ? generation_state::kCardBank1Base
                                                       : generation_state::kCardBank2Base;
    if (store != A2_LC_STORE_HIGH)
      std::copy_n(languageCardImage_.begin() + bankBase, 0x1000, memory_ + 0xD000);
    std::copy_n(languageCardImage_.begin() + generation_state::kCardHighBase, 0x2000,
                memory_ + 0xE000);
  }
  viewUpper_.assign(memory_ + 0xD000, memory_ + 0x10000);
  observedCode_.erase(observedCode_.lower_bound(0xD000), observedCode_.end());
  // An observation is a first record over the whole run. It describes this
  // view only if this state's own bytes at that PC still match it; otherwise
  // the code was not there yet (or was replaced) in this state, so it stays
  // undecodable here rather than being planned against the wrong bytes.
  for (const auto &[key, observed] : runData_->upperFirstInstructions) {
    const bool inView = key.first == store ||
                        (store != A2_LC_STORE_ROM && key.first == A2_LC_STORE_HIGH);
    if (!inView)
      continue;
    // A recorded opcode variant: this view decodes whichever recorded opcode its
    // own bytes hold at the PC (the bytes are the view's, not the first
    // observation's). An opcode no execution showed stays undecodable.
    if (const auto variants = runData_->upperVariantOpcodes.find(key);
        variants != runData_->upperVariantOpcodes.end()) {
      const uint8_t opcode = viewUpper_[key.second - 0xD000];
      if (opcode == observed.bytes.d[0] || variants->second.count(opcode)) {
        ThreeBytes bytes{};
        for (unsigned i = 0; i < 3 && (uint32_t)key.second + i <= 0xFFFF; ++i)
          bytes.d[i] = viewUpper_[key.second + i - 0xD000];
        observedCode_[key.second] = bytes;
        continue;
      }
    }
    const CPUInst inst = decodeInst(key.second, observed.bytes);
    // A recorded operand variant changed after its first observation, so only
    // the opcode is the view's evidence. The operand is read at run time.
    const bool operandVariant = runData_->upperVariantKeys.count(key) != 0;
    bool matches = true;
    for (unsigned i = 0; i < inst.size && matches; ++i) {
      if (operandVariant && i != 0)
        break;
      matches = (uint32_t)key.second + i <= 0xFFFF && key.second >= 0xD000 &&
                viewUpper_[key.second + i - 0xD000] == observed.bytes.d[i];
    }
    if (matches)
      observedCode_[key.second] = observed.bytes;
  }
}

void Disas::materializeFromProjection(const generation_state::Projection &projection,
                                      const std::vector<int16_t> &values,
                                      const std::vector<int16_t> &cardValues) {
  if (!generationMode_ || !generationIndex_)
    throw std::logic_error("generation projection requires an indexed generation state");
  if (projection.touched.size() != values.size() ||
      projection.cardTouched.size() != cardValues.size())
    throw std::invalid_argument("generation projection has inconsistent vector sizes");

  // Card RAM: the recorded start contents, then the bytes this state has written.
  languageCardImage_.assign(generation_state::kCardRAMSize, 0xFF);
  if (runData_ && runData_->languageCardStart && !runData_->languageCardStart->powerOn) {
    const auto &start = *runData_->languageCardStart;
    std::copy(start.bank1.begin(), start.bank1.end(),
              languageCardImage_.begin() + generation_state::kCardBank1Base);
    std::copy(start.bank2.begin(), start.bank2.end(),
              languageCardImage_.begin() + generation_state::kCardBank2Base);
    std::copy(start.high.begin(), start.high.end(),
              languageCardImage_.begin() + generation_state::kCardHighBase);
  }
  for (size_t i = 0; i < projection.cardTouched.size(); ++i) {
    if (cardValues[i] < -1 || cardValues[i] > 0xFF)
      throw std::logic_error("generation projection contains an invalid card byte value");
    if (cardValues[i] >= 0)
      languageCardImage_[projection.cardTouched[i]] = static_cast<uint8_t>(cardValues[i]);
  }

  if (disk2ROM_ && *disk2ROM_)
    loadDisk2ROM();
  seedGenerationFirstInstructions();

  for (size_t i = 0; i < projection.touched.size(); ++i) {
    if (values[i] < -1 || values[i] > 0xFF)
      throw std::logic_error("generation projection contains an invalid byte value");
    if (values[i] < 0)
      continue;
    memory_[projection.touched[i]] = static_cast<uint8_t>(values[i]);
  }

  // touched is sorted, so adjacent entries are adjacent addresses.
  const size_t count = projection.touched.size();
  for (size_t i = 0; i < count;) {
    const uint16_t address = projection.touched[i];
    if (values[i] < 0 || findMemRange(address) != memRanges_.end()) {
      ++i;
      continue;
    }
    const size_t first = i++;
    while (i < count && values[i] >= 0 &&
           (uint32_t)projection.touched[i] == (uint32_t)projection.touched[i - 1] + 1 &&
           findMemRange(projection.touched[i]) == memRanges_.end())
      ++i;
    addMemRange(MemRange(projection.touched[first], projection.touched[i - 1], true));
  }

}

generation_state::RepresentativeMap Disas::findGenerationStateRepresentatives(
    const std::string &runDataPath, uint16_t binaryStart, const uint8_t *binary, size_t len,
    std::optional<bool> disk2ROM, bool inputROM, std::shared_ptr<const RuntimeData> runData,
    const std::vector<replacement_regions::Fold> *folds) {
  Disas materializer(runDataPath);
  if (inputROM)
    materializer.loadROM(binary, len, true);
  else
    materializer.loadBinary(binaryStart, binary, len, false);
  if (disk2ROM)
    materializer.setDisk2ROM(*disk2ROM);
  if (disk2ROM && *disk2ROM)
    materializer.loadDisk2ROM();
  materializer.runData_ = runData ? std::move(runData) : RuntimeData::load(runDataPath);

  const size_t stateCount = materializer.generationStateCount();
  if (stateCount == 0)
    throw std::runtime_error("generation output requires at least one recorded state");
  materializer.seedGenerationFirstInstructions();

  std::vector<uint16_t> touched;
  std::vector<uint16_t> cardTouched;
  for (size_t index = 0; index < stateCount; ++index) {
    const auto &generation = materializer.runData_->generations[index];
    for (const auto &segment : generation.code) {
      validateGenerationSegment(static_cast<unsigned>(index), segment);
      if (segment.store == RuntimeData::kMainStore) {
        for (size_t offset = 0; offset < segment.bytes.size(); ++offset)
          touched.push_back(static_cast<uint16_t>(segment.addr + offset));
        continue;
      }
      const uint16_t base = segment.store == A2_LC_STORE_BANK1   ? generation_state::kCardBank1Base
          : segment.store == A2_LC_STORE_BANK2                  ? generation_state::kCardBank2Base
                                                                : generation_state::kCardHighBase;
      const uint16_t storeStart = segment.store == A2_LC_STORE_HIGH ? 0xE000 : 0xD000;
      for (size_t offset = 0; offset < segment.bytes.size(); ++offset)
        cardTouched.push_back(static_cast<uint16_t>(base + segment.addr - storeStart + offset));
    }
  }
  std::sort(touched.begin(), touched.end());
  touched.erase(std::unique(touched.begin(), touched.end()), touched.end());
  std::sort(cardTouched.begin(), cardTouched.end());
  cardTouched.erase(std::unique(cardTouched.begin(), cardTouched.end()), cardTouched.end());
  if (!cardTouched.empty() && !materializer.runData_->languageCardStart)
    throw std::runtime_error("card RAM segments require LanguageCardStart run-data");

  generation_state::Projection projection;
  projection.touched = std::move(touched);
  projection.values.resize(projection.touched.size(), -1);
  for (size_t index = 0; index < projection.touched.size(); ++index) {
    const uint16_t address = projection.touched[index];
    if (materializer.findMemRange(address) != materializer.memRanges_.end())
      projection.values[index] = materializer.memory_[address];
  }
  // Initial card contents are the recorded start state, which is known for
  // every byte; power-on contents are the card's 0xFF fill.
  projection.cardTouched = std::move(cardTouched);
  projection.cardValues.resize(projection.cardTouched.size(), 0xFF);
  if (materializer.runData_->languageCardStart && !materializer.runData_->languageCardStart->powerOn) {
    const auto &start = *materializer.runData_->languageCardStart;
    for (size_t index = 0; index < projection.cardTouched.size(); ++index) {
      const uint16_t offset = projection.cardTouched[index];
      if (offset < generation_state::kCardBank2Base)
        projection.cardValues[index] = start.bank1[offset];
      else if (offset < generation_state::kCardHighBase)
        projection.cardValues[index] = start.bank2[offset - generation_state::kCardBank2Base];
      else
        projection.cardValues[index] = start.high[offset - generation_state::kCardHighBase];
    }
  }

  generation_state::Canonicalizer canonicalizer;
  generation_state::RepresentativeMap result;
  result.representatives.reserve(stateCount);
  result.stateToRepresentative.reserve(stateCount);
  size_t nextFold = 0;
  for (size_t index = 0; index < stateCount; ++index) {
    for (const auto &segment : materializer.runData_->generations[index].code) {
      if (segment.store == RuntimeData::kMainStore) {
        generation_state::applySegment(projection, segment.addr, segment.bytes);
        continue;
      }
      const uint16_t base = segment.store == A2_LC_STORE_BANK1   ? generation_state::kCardBank1Base
          : segment.store == A2_LC_STORE_BANK2                  ? generation_state::kCardBank2Base
                                                                : generation_state::kCardHighBase;
      const uint16_t storeStart = segment.store == A2_LC_STORE_HIGH ? 0xE000 : 0xD000;
      generation_state::applyCardSegment(
          projection, static_cast<uint16_t>(base + segment.addr - storeStart), segment.bytes);
    }
    // Bytes first recorded later in a replacement epoch hold their value from
    // the start of the epoch (plan section 4.4). `folds` is sorted by generation.
    if (folds) {
      while (nextFold < folds->size() && (*folds)[nextFold].generation < index)
        ++nextFold;
      for (; nextFold < folds->size() && (*folds)[nextFold].generation == index; ++nextFold)
        generation_state::setProjectionByte(
            projection, (*folds)[nextFold].address, (*folds)[nextFold].value);
    }

    const auto interned = canonicalizer.intern(projection);
    result.record((unsigned)index, interned);
  }
  result.touched = std::move(projection.touched);
  result.cardTouched = std::move(projection.cardTouched);
  // Representatives hold main values then card values (see Canonicalizer).
  for (auto &representative : canonicalizer.releaseRepresentatives()) {
    const size_t mainCount = result.touched.size();
    result.cardValues.emplace_back(representative.begin() + mainCount, representative.end());
    representative.resize(mainCount);
    result.values.push_back(std::move(representative));
  }
  return result;
}

void Disas::run(bool noGenerations) {
  // Load the start address from runtime data, if available.
  if (!runData_ && !runDataPath_.empty())
    runData_ = RuntimeData::load(runDataPath_);

  if (disk2ROM_ && *disk2ROM_)
    loadDisk2ROM();

  if (generationMode_ && noGenerations)
    throw std::runtime_error("generation output cannot be combined with --no-gen");
  if (generationMode_ && languageCard_)
    throw std::runtime_error("generation output does not use the legacy language-card mapping");
  if (generationMode_ && !inlineStr_.empty())
    throw std::runtime_error("generation output does not support --inline-str");

  const bool hasRecording = runData_ != nullptr;
  if (languageCard_ && !runData_) {
    auto synthetic = std::make_unique<RuntimeData>();
    synthetic->languageCardStart.emplace();
    synthetic->languageCardStart->powerOn = true;
    runData_ = std::move(synthetic);
  }
  if (languageCard_ &&
      (!runData_->languageCardStart || (hasRecording && !runData_->firstInstructions)))
    throw std::runtime_error(
        "the language-card mapping requires FirstInstructions and LanguageCardStart; re-record with a mapping-aware a2run");
  if (languageCard_) {
    if (hasRecording)
      std::fill(recordedOnly_.begin() + 0xD000, recordedOnly_.end(), true);
  }
  if (!generationMode_ && useFirstObserved_ && runData_ && runData_->firstInstructions)
    for (const auto &[addr, instruction] : *runData_->firstInstructions)
      observedCode_.emplace(addr, instruction.bytes);
  if (languageCard_ && !runData_->languageCardStart->powerOn) {
    const auto &initialRAM = runData_->languageCardStart->mainRAM;
    for (const auto &range : memRanges_)
      if (range.writable &&
          !std::equal(memory_ + range.from, memory_ + range.to + 1,
                      initialRAM.begin() + range.from))
        throw std::runtime_error(
            "the input binary differs from recorded starting RAM; "
            "record with the same binary preloaded");
  }
  if (languageCard_) {
    const auto &start = *runData_->languageCardStart;
    if (memRanges_.empty() || memRanges_.back().writable || memRanges_.back().to != 0xFFFF) {
      if (start.powerOn)
        loadROM(apple2plus_rom, apple2plus_rom_len);
      else
        loadROM(start.rom.data(), start.rom.size());
    } else if (!start.powerOn &&
               (memRanges_.back().from != 0xD000 ||
                !std::equal(memory_ + 0xD000, memory_ + 0x10000, start.rom.begin()))) {
      throw std::runtime_error("the ROM differs from the recorded starting ROM");
    }
  }

  // Must happen before the branch targets below are turned into work. It may
  // synthesize an empty RuntimeData, which supplies no start regs, so the block
  // just below is unaffected.
  applyCodeAt();

  if (runData_) {
    if (auto *regs = runData_->getStartRegs())
      start_ = regs->pc;
  }

  if (!start_.has_value())
    throw std::logic_error("starting address not set");
  addWork(*start_, nullptr)->setName("START");

  // Generation-output states were materialized from their projection before run().
  if (!generationMode_ && !noGenerations && runData_) {
    unsigned genIndex = 0;
    for (const auto &gen : runData_->generations) {
      // printf("// Generation %u\n", genIndex++);
      for (const auto &seg : gen.code) {
        if (languageCard_) {
          if (seg.bytes.size() > 0x10000u - seg.addr)
            throw std::runtime_error("Recorded code segment exceeds address space");
          size_t i = 0;
          while (i < seg.bytes.size()) {
            uint16_t addr = (uint16_t)(seg.addr + i);
            if (findMemRange(addr) != memRanges_.end()) {
              ++i;
              continue;
            }
            size_t begin = i++;
            while (i < seg.bytes.size() &&
                   findMemRange((uint16_t)(seg.addr + i)) == memRanges_.end())
              ++i;
            uint16_t from = (uint16_t)(seg.addr + begin);
            uint16_t to = (uint16_t)(seg.addr + i - 1);
            addMemRange(MemRange(from, to, true));
            memcpy(memory_ + from, seg.bytes.data() + begin, i - begin);
            printf("// Loaded segment [$%04X..$%04X]\n", from, to);
          }
          continue;
        }
        uint16_t from = seg.addr;
        uint16_t to = seg.addr + seg.bytes.size() - 1;
        try {
          addMemRange(MemRange(from, to, true));
        } catch (std::logic_error &e) {
          // printf( "// SKIPPED segment [$%04X..$%04X]\n", from, to);
          continue;
        }

        printf("// Loaded segment [$%04X..$%04X]\n", from, to);
        memcpy(memory_ + seg.addr, seg.bytes.data(), seg.bytes.size());
      }
    }
  }

  identifyAsmBlocks();

  if (runData_) {
    unsigned newBlocks = 0;
    if (!generationMode_) {
      for (auto addr : branchOverlay_ ? branchOverlay_->branchTargets : runData_->branchTargets) {
        AsmBlock *block = addWork(addr, nullptr);
        newBlocks += !block->size();
      }
    } else {
      for (const CodeAtEdge &edge : codeAt_) {
        AsmBlock *block = addWork(edge.target, nullptr);
        newBlocks += !block->size();
      }

      // Static disassembly follows the current state for direct branches, but
      // cannot resolve recorded destinations for indirect JMPs or self-modified
      // absolute calls and jumps.
      if (runData_->firstInstructions) {
        for (const auto &[source, targets] : allBranches()) {
          const auto observed = runData_->firstInstructions->find(source);
          if (observed == runData_->firstInstructions->end())
            continue;
          const CPUInst inst = decodeCode(source);
          const ThreeBytes candidateBytes = peek3(source);
          const bool modifiedAbsoluteOperand =
              (inst.kind == CPUInstKind::JMP || inst.kind == CPUInstKind::JSR) &&
              inst.addrMode == CPUAddrMode::Abs &&
              observed->second.bytes.d[0] == candidateBytes.d[0] &&
              (observed->second.operandChanged ||
               observed->second.bytes.d[1] != candidateBytes.d[1] ||
               observed->second.bytes.d[2] != candidateBytes.d[2]);
          const bool indirectJmp =
              inst.kind == CPUInstKind::JMP && inst.addrMode == CPUAddrMode::Ind;
          const bool indirectJsr =
              inst.kind == CPUInstKind::JSR && inst.addrMode == CPUAddrMode::Ind;
          const bool stackReturn =
              inst.kind == CPUInstKind::RTS || inst.kind == CPUInstKind::RTI;
          if (!indirectJmp && !indirectJsr && !stackReturn && !modifiedAbsoluteOperand)
            continue;
          for (auto target : targets) {
            AsmBlock *block = addWork(target, nullptr);
            newBlocks += !block->size();
          }
        }
      }
    }
    if (newBlocks && !quietDiagnostics_)
      printf("// %u new runtime blocks added\n", newBlocks);
    // Identify additional asm blocks.
    identifyAsmBlocks();
  }

  if (!observedCode_.empty()) {
    for (const auto &branch : allBranches())
      for (uint16_t target : branch.second)
        if (recordedOnly_[target] || observedCode_.count(target))
          addWork(target, nullptr);

    // Overlapping instruction streams can have multiple fall-through edges
    // into the same address, which must remain a block entry.
    std::map<uint16_t, unsigned> predecessors;
    for (const auto &entry : observedCode_) {
      uint16_t pc = entry.first;
      CPUInst inst = decodeCode(pc);
      uint32_t next = (uint32_t)pc + inst.size;
      if (!inst.isInvalid() && !instIsBranch(inst.kind, inst.addrMode) && next < 0x10000 &&
          observedCode_.count((uint16_t)next))
        ++predecessors[(uint16_t)next];
    }
    for (const auto &[pc, count] : predecessors)
      if (count > 1)
        addWork(pc, nullptr);
    identifyAsmBlocks();

    // Seed any recorded instruction not reached from the existing CFG,
    // without splitting blocks at every sequential instruction.
    std::vector<bool> decodedStarts(0x10000, false);
    for (const auto &[addr, block] : asmBlocks_)
      if (observedCode_.count(addr))
        for (const auto &entry : block.instructions(this))
          decodedStarts[entry.first] = true;

    for (const auto &entry : observedCode_) {
      uint16_t pc = entry.first;
      if (decodedStarts[pc])
        continue;
      AsmBlock *block = addWork(pc, nullptr);
      identifyAsmBlocks();
      for (const auto &inst : block->instructions(this))
        decodedStarts[inst.first] = true;
    }
  }

  validateCodeAt();
  cacheDisassemblyBodies();

  // TODO: identify and coalesce misaligned blocks which come back in sync after
  //       one instruction.

  const auto covered = codeCoverage();

  // Collect all data labels.
  for (const auto &block : asmBlocks_) {
    if (!canDecodeCode(block.first))
      continue;
    for (auto [addr, inst] : block.second.instructions(this)) {
      if (instAccessesData(inst.addrMode)) {
        // Can we reason about the operand at all?
        if (operandIsEA(inst.addrMode)) {
          // Check for self-modifying code.
          if (instWritesMemNormal(inst.kind, inst.addrMode)) {
            if (covered[inst.operand]) {
              selfModifers_.insert(addr);

              auto smKind = operandIsIndexed(inst.addrMode) ? SelfModifiedKind::Indexed
                                                            : SelfModifiedKind::Certain;
              auto res = selfModified_.try_emplace(inst.operand, smKind);
              if (!res.second && smKind == SelfModifiedKind::Certain)
                res.first->second = SelfModifiedKind::Certain;
            }
          }
        }

        if (!(inst.operand >= A2_IO_RANGE_START && inst.operand <= A2_IO_RANGE_END) &&
            !asmBlocks_.count(inst.operand)) {
          dataLabels_[inst.operand].comingFrom.insert(addr);
        }
      }
    }
  }

  fflush(stderr);
  if (!quietDiagnostics_) {
    printf("// code labels: %zu\n", asmBlocks_.size());
    printf("// data labels: %zu\n", dataLabels_.size());
  }
}

std::vector<bool> Disas::codeCoverage() const {
  std::vector<bool> covered(0x10000, false);
  for (auto handle : compactBlocks_) {
    const auto &block = compactAsmBlockStore_->at(handle);
    if (canDecodeCode(static_cast<uint16_t>(block.addr())))
      for (uint32_t address = block.addr(); address < block.endAddr(); ++address)
        covered[static_cast<uint16_t>(address)] = true;
  }
  for (const auto &[addr, block] : asmBlocks_) {
    if (!canDecodeCode(addr))
      continue;
    for (uint32_t a = block.addr(); a < block.endAddr(); ++a)
      covered[(uint16_t)a] = true;
  }
  return covered;
}

void Disas::printCoverage(FILE *f, const std::vector<KnownDataRange> &knownData) {
  // What the disassembler reached, not what survives into the generated C:
  // this runs before IR generation, so passes that delete blocks later (see
  // --extern-routines) are not reflected. It answers "how much of this binary
  // has been classified as code", which is the number that bounds the work.
  const auto covered = codeCoverage();

  std::vector<bool> known(0x10000, false);
  for (const auto &kd : knownData)
    for (uint32_t a = kd.from; a <= kd.to; ++a)
      known[a] = true;

  auto nonzeroIn = [this](uint32_t from, uint32_t to) {
    uint32_t n = 0;
    for (uint32_t a = from; a <= to; ++a)
      if (memory_[a])
        ++n;
    return n;
  };

  if (!knownData.empty()) {
    fprintf(f, "declared data:\n");
    for (const auto &kd : knownData) {
      uint32_t len = (uint32_t)kd.to - kd.from + 1;
      uint32_t overlap = 0;
      for (uint32_t a = kd.from; a <= kd.to; ++a)
        if (covered[a])
          ++overlap;
      fprintf(f, "  $%04X-$%04X  %5u bytes  %s", kd.from, kd.to, len, kd.name.c_str());
      // Worth shouting about: the disassembler reached bytes declared as data,
      // so one of the two is wrong.
      if (overlap)
        fprintf(f, "  *** %u bytes also decompiled as code", overlap);
      fprintf(f, "\n");
    }
    fprintf(f, "\n");
  }

  for (const auto &range : memRanges_) {
    uint32_t total = range.byte_length();
    uint32_t code = 0, dataBytes = 0, unknownZero = 0, unknownNonzero = 0;
    for (uint32_t a = range.from; a <= range.to; ++a) {
      if (covered[a])
        ++code;
      else if (known[a])
        ++dataBytes;
      else if (memory_[a])
        ++unknownNonzero;
      else
        ++unknownZero;
    }

    fprintf(f, "range $%04X-$%04X  %u bytes\n", range.from, range.to, total);
    auto pct = [total](uint32_t n) { return total ? 100.0 * n / total : 0.0; };
    fprintf(f, "  code            %6u  %5.1f%%\n", code, pct(code));
    fprintf(f, "  declared data   %6u  %5.1f%%\n", dataBytes, pct(dataBytes));
    fprintf(f, "  unknown zero    %6u  %5.1f%%\n", unknownZero, pct(unknownZero));
    fprintf(
        f,
        "  unknown nonzero %6u  %5.1f%%   <- what is left to identify\n",
        unknownNonzero,
        pct(unknownNonzero));

    // Runs of unaccounted-for bytes, most nonzero first. Runs that are entirely
    // zero are buffers; listing them as work badly overstates what remains.
    struct Gap {
      uint32_t from, to, nonzero;
    };
    std::vector<Gap> gaps{};
    for (uint32_t a = range.from; a <= range.to;) {
      if (covered[a] || known[a]) {
        ++a;
        continue;
      }
      uint32_t start = a;
      while (a <= range.to && !covered[a] && !known[a])
        ++a;
      gaps.push_back({start, a - 1, nonzeroIn(start, a - 1)});
    }

    std::sort(gaps.begin(), gaps.end(), [](const Gap &a, const Gap &b) {
      return a.nonzero > b.nonzero;
    });
    unsigned shown = 0;
    for (const Gap &g : gaps) {
      if (!g.nonzero)
        continue;
      fprintf(
          f,
          "    $%04X-$%04X  %5u bytes, %u nonzero\n",
          g.from,
          g.to,
          g.to - g.from + 1,
          g.nonzero);
      ++shown;
    }
    if (!shown)
      fprintf(f, "    (no unidentified nonzero bytes)\n");
  }
}

void Disas::printAsmListing() {
  // Name all labels by address.
  unsigned labelNumber = 0;
  for (auto &block : asmBlocks_) {
    if (block.second.name()[0])
      continue;

    char buf[AsmBlock::kNameSize];
    if (labelsByAddr_)
      snprintf(buf, sizeof(buf), "L_%04X", block.first);
    else if (!block.second.implicit())
      snprintf(buf, sizeof(buf), "L_%04u", ++labelNumber);
    block.second.setName(buf);
  }
  labelNumber = 0;
  for (auto &l : dataLabels_) {
    if (l.second.name[0])
      continue;
    if (labelsByAddr_) {
      if (l.first < 0x100)
        snprintf(l.second.name, sizeof(l.second.name), "M_%02X", l.first);
      else
        snprintf(l.second.name, sizeof(l.second.name), "M_%04X", l.first);
    } else if (!l.second.implicit())
      snprintf(l.second.name, sizeof(l.second.name), "M_%04u", ++labelNumber);
  }

  for (auto &l : dataLabels_) {
    if (findMemRange(l.first) == memRanges_.end()) {
      printf("%s          EQU    $%04X", l.second.name, l.first);
      if (!l.second.comingFrom.empty()) {
        printf(" ; xref");
        unsigned xrc = 0;
        for (auto from : l.second.comingFrom) {
          if (++xrc == 9) {
            printf("...");
            break;
          }
          printf(" $%04X", from);
        }
      }
      putchar('\n');
    }
  }

  uint32_t nextData = 0;
  std::optional<uint32_t> lastAddr;
  for (const auto &[_, block] : asmBlocks_) {
    if (nextData < block.addr())
      printAsmDataRange(Range(nextData, block.addr() - 1));
    printAsmCodeRange(block, lastAddr);
    nextData = block.endAddr();
  }
  if (nextData != 0x10000)
    printAsmDataRange(Range(nextData, 0xFFFF));
}

void Disas::printAsmCodeRange(const AsmBlock &block, std::optional<uint32_t> &lastAddr) {
  if (!lastAddr || *lastAddr != block.addr()) {
    printf("; Code range [$%04X-$%04X]\n", block.addr(), block.endAddr() - 1);
    printf("/*%04X*/ ", block.addr());
    printf("            org    $%04X\n", block.addr());
  }
  lastAddr = block.endAddr();
  if (block.misaligned())
    printf("; WARNING: misaligned\n");

  if (block.name()[0]) {
    printf("/*%04X*/ ", block.addr());
    printf("%s:                             ; xref", block.name());
    for (const auto &node : block.userList()) {
      printf(" %s", node.owner()->name());
    }
    printf("\n");
  }

  for (auto const [addr, inst] : block.instructions(this)) {
    if (inst.isInvalid())
      printf("; ERROR: Invalid instruction\n");

    if (selfModifers_.count(addr))
      printf("; WARNING: Instruction performs code modification\n");
    for (unsigned i = 0, e = cpuInstSize(inst.addrMode); i != e; ++i) {
      auto it = selfModified_.find((uint16_t)(addr + i));
      if (it != selfModified_.end())
        printf(
            "; WARNING: Instruction byte %u %s modified\n",
            i,
            it->second == SelfModifiedKind::Certain ? "is" : "may be");
    }

    printf("/*%04X*/ ", addr);

    // Prepare the disassembled instruction string.
    FormattedInst fmt = formatInst(inst, peek3(addr), [this](CPUInst inst) -> std::string {
      if (inst.addrMode != CPUAddrMode::Imm) {
        if (AsmBlock *block = findAsmBlockAt(inst.operand))
          return block->name();
      }
      auto it = dataLabels_.find(inst.operand);
      if (it != dataLabels_.end())
        return it->second.name;
      return {};
    });

    printf("            %-3s", fmt.inst);
    if (!fmt.operand.empty()) {
      printf("    %-16s ; $%04X", fmt.operand.c_str(), inst.operand);
    }
    putchar('\n');
  }
}

void Disas::printAsmDataRange(Range r) {
  for (const auto &mr : memRanges_) {
    auto cross = intersect(mr, r);
    if (!cross.empty()) {
      printf("; Data range [$%04x-$%04X]\n", cross.from, cross.to);

      for (uint16_t addr = cross.from; (uint16_t)(addr - 1) != cross.to; ++addr) {
        printf("/*%04X*/ ", addr);

        auto label = dataLabels_.find(addr);
        printf(
            "%-11s DFB    $%02X", label != dataLabels_.end() ? label->second.name : "", peek(addr));
        if (label != dataLabels_.end() && !label->second.comingFrom.empty()) {
          printf(" ; xref");
          unsigned xrc = 0;
          for (auto from : label->second.comingFrom) {
            if (++xrc == 9) {
              printf("...");
              break;
            }
            printf(" $%04X", from);
          }
        }

        putchar('\n');
      }
    }
  }
}
