/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// This module generates a straight-forward 1-to1 mapping from Asm to C, without
/// any optimizations.

#include "Disas.h"
#include "LocalValidityIndex.h"
#include "LocalValidityShadow.h"
#include "LocalValidityUnits.h"
#include "SemanticBody.h"
#include "SemanticKey.h"

#include <algorithm>
#include <cstdarg>
#include <limits>
#include <numeric>

#include "apple2tc/apple2iodefs.h"
#include "apple2tc/apple2plus_rom.h"
#include "apple2tc/support.h"
#include "nlohmann/json.hpp"

class SimpleCWriter {
public:
  explicit SimpleCWriter(FILE *file) : file_(file) {}
  explicit SimpleCWriter(std::string *text) : text_(text) {}

  int vprint(const char *format, va_list args) {
    if (file_)
      return vfprintf(file_, format, args);

    va_list sizeArgs;
    va_copy(sizeArgs, args);
    const int size = vsnprintf(nullptr, 0, format, sizeArgs);
    va_end(sizeArgs);
    if (size < 0)
      throw std::runtime_error("failed to format generated C block");

    std::vector<char> buffer(static_cast<size_t>(size) + 1);
    const int written = vsnprintf(buffer.data(), buffer.size(), format, args);
    if (written != size)
      throw std::runtime_error("failed to format generated C block");
    text_->append(buffer.data(), static_cast<size_t>(written));
    return written;
  }

private:
  FILE *file_ = nullptr;
  std::string *text_ = nullptr;
};

static int fprintf(SimpleCWriter *f, const char *format, ...) {
  va_list args;
  va_start(args, format);
  const int result = f->vprint(format, args);
  va_end(args);
  return result;
}

namespace {

using SimpleCCode = std::map<uint16_t, CPUInst>;

static bool sameCode(
    const SimpleCCode &a,
    const SimpleCCode &b,
    const std::set<uint16_t> &opcodeSites) {
  if (a.size() != b.size())
    return false;
  auto ia = a.begin();
  auto ib = b.begin();
  for (; ia != a.end(); ++ia, ++ib) {
    if (ia->first != ib->first)
      return false;
    if (opcodeSites.count(ia->first)) {
      if (ia->second.size != ib->second.size)
        return false;
      continue;
    }
    if (ia->second.kind != ib->second.kind || ia->second.addrMode != ib->second.addrMode ||
        ia->second.size != ib->second.size)
      return false;
  }
  return true;
}

static bool simpleCInstFallsThrough(CPUInst inst) {
  switch (inst.kind) {
  case CPUInstKind::BCC:
  case CPUInstKind::BCS:
  case CPUInstKind::BEQ:
  case CPUInstKind::BMI:
  case CPUInstKind::BNE:
  case CPUInstKind::BPL:
  case CPUInstKind::BVC:
  case CPUInstKind::BVS:
  case CPUInstKind::BRK:
  case CPUInstKind::JMP:
  case CPUInstKind::JSR:
  case CPUInstKind::RTI:
  case CPUInstKind::RTS:
    return false;
  default:
    return true;
  }
}

static void printGenerationCheck(SimpleCWriter *f,
                                 uint16_t pc,
                                 unsigned cycleAdjustment,
                                 bool afterSingleWrite = false,
                                 uint16_t writePC = 0) {
  if (pc >= 0xC100)
    return;
  if (afterSingleWrite) {
    fprintf(f,
            "      if (s_generation_dirty && s_generation_write_event_valid && "
            "s_generation_last_write_origin == 0x%04x && "
            "generation_write_affects_pc(0x%04x, s_generation_last_write_address, "
            "s_generation_last_write_old_value, s_generation_last_write_new_value)) {\n",
            writePC,
            pc);
  } else {
    fprintf(f, "      if (s_generation_dirty) {\n");
  }
  fprintf(f,
          "        int complete = generation_complete_match();\n"
          "        if (complete == -2) { fprintf(stderr, \"Ambiguous generation state at "
          "$%%04X\\n\", 0x%04x); error_handler(0x%04x); return; }\n",
          pc,
          pc);
  fprintf(f,
          "        int selected = generation_match_at_pc("
          "complete >= 0 ? (unsigned)complete : s_active_generation, "
          "0x%04x, complete >= 0);\n",
          pc);
  fprintf(f,
          "        if (selected == -2) { fprintf(stderr, \"Ambiguous generation block at "
          "$%%04X\\n\", 0x%04x); error_handler(0x%04x); return; }\n"
          "        if (selected < 0) { fprintf(stderr, \"Unknown generation instruction at "
          "$%%04X\\n\", 0x%04x); error_handler(0x%04x); return; }\n"
          "        if (complete >= 0) s_generation_dirty = false;\n",
          pc,
          pc,
          pc,
          pc);
  fprintf(f, "        if ((unsigned)selected != s_active_generation) {\n");
  if (cycleAdjustment) {
    fprintf(f, "          s_cycles -= %u;\n", cycleAdjustment);
    fprintf(f, "          s_remaining_cycles += %u;\n", cycleAdjustment);
  }
  fprintf(f, "          s_pc = 0x%04x;\n", pc);
  fprintf(f, "          s_active_generation = (unsigned)selected;\n");
  fprintf(f, "          *branchTargetRef = branchTarget;\n");
  fprintf(f, "          return;\n");
  fprintf(f, "        }\n");
  fprintf(f, "      }\n");
}

static bool instructionWritesMemory(CPUInst inst) {
  switch (inst.kind) {
  case CPUInstKind::ASL:
  case CPUInstKind::LSR:
  case CPUInstKind::ROL:
  case CPUInstKind::ROR:
    return inst.addrMode != CPUAddrMode::A;
  case CPUInstKind::BRK:
  case CPUInstKind::DEC:
  case CPUInstKind::INC:
  case CPUInstKind::JSR:
  case CPUInstKind::PHA:
  case CPUInstKind::PHP:
  case CPUInstKind::STA:
  case CPUInstKind::STX:
  case CPUInstKind::STY:
    return true;
  default:
    return false;
  }
}

static bool instructionHasSingleMemoryWrite(CPUInst inst) {
  return instructionWritesMemory(inst) && inst.kind != CPUInstKind::BRK &&
         inst.kind != CPUInstKind::JSR;
}

static bool memorySuffixContainsRange(const std::set<uint16_t> &suffixBytes,
                                      uint16_t start,
                                      uint16_t end) {
  auto it = suffixBytes.lower_bound(start);
  return it != suffixBytes.end() && *it <= end;
}

static bool memoryWriteMayHitSuffix(CPUInst inst, const std::set<uint16_t> &suffixBytes) {
  if (suffixBytes.empty())
    return false;

  if (inst.kind == CPUInstKind::BRK || inst.kind == CPUInstKind::JSR ||
      inst.kind == CPUInstKind::PHA || inst.kind == CPUInstKind::PHP) {
    return memorySuffixContainsRange(suffixBytes, 0x0100, 0x01ff);
  }

  switch (inst.addrMode) {
  case CPUAddrMode::Abs:
    return suffixBytes.count(inst.operand) != 0;
  case CPUAddrMode::Zpg:
    return suffixBytes.count((uint8_t)inst.operand) != 0;
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
    if ((uint32_t)inst.operand + 0xff <= 0xffff)
      return memorySuffixContainsRange(
          suffixBytes, inst.operand, (uint16_t)(inst.operand + 0xff));
    return memorySuffixContainsRange(suffixBytes, inst.operand, 0xffff) ||
           memorySuffixContainsRange(
               suffixBytes, 0, (uint16_t)(inst.operand + 0xff));
  case CPUAddrMode::Zpg_X:
  case CPUAddrMode::Zpg_Y:
    return memorySuffixContainsRange(suffixBytes, 0, 0x00ff);
  case CPUAddrMode::Ind:
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    return true;
  case CPUAddrMode::A:
  case CPUAddrMode::Imm:
  case CPUAddrMode::Implied:
  case CPUAddrMode::Rel:
  case CPUAddrMode::_last:
  case CPUAddrMode::_invalid:
    return true;
  }
  return true;
}

static std::set<uint16_t> generationTransitionBoundaries(
    const Disas &state,
    const std::vector<std::pair<uint16_t, CPUInst>> &instructions,
    const std::set<uint16_t> &dynamicOperands,
    const std::set<uint16_t> &localOpcodeSites) {
  std::set<uint16_t> boundaries;
  std::set<uint16_t> suffixBytes;
  for (size_t i = instructions.size(); i-- > 0;) {
    const auto [pc, inst] = instructions[i];
    if (i + 1 < instructions.size() && instructionWritesMemory(inst)) {
      bool dynamicTarget = dynamicOperands.count(pc) || state.recordedOperandChanged(pc);
      for (unsigned byteIndex = 1; !dynamicTarget && byteIndex < inst.size; ++byteIndex)
        dynamicTarget = state.checkSelfModified((uint16_t)(pc + byteIndex)).has_value();

      if (dynamicTarget || memoryWriteMayHitSuffix(inst, suffixBytes))
        boundaries.insert(instructions[i + 1].first);
    }

    for (unsigned byteIndex = 0; byteIndex < inst.size; ++byteIndex) {
      if ((byteIndex == 0 && localOpcodeSites.count(pc)) ||
          (byteIndex && dynamicOperands.count(pc)))
        continue;
      suffixBytes.insert((uint16_t)(pc + byteIndex));
    }
  }
  return boundaries;
}

} // namespace

void Disas::printSimpleCPrologue(FILE *f, bool generationAware, bool localValidityShadow,
                                 std::optional<bool> disk2ROM, bool localValidity) {
  if (generationAware)
    fprintf(f, "#define APPLE2TC_GENERATION_AWARE 1\n");
  if (localValidityShadow)
    fprintf(f, "#define APPLE2TC_LOCAL_VALIDITY_SHADOW 1\n");
  if (localValidity)
    fprintf(f, "#define APPLE2TC_LOCAL_VALIDITY 1\n");
  fprintf(f, "\n#include \"apple2tc/system-inc.h\"\n\n");

  printMemoryDeclarations(f);
  fprintf(f, "\nvoid init_emulated(void) {\n");
  printMemoryInitialization(f);
  if (disk2ROM)
    fprintf(f, "  io_set_disk2_rom_present(%d);\n", *disk2ROM ? 1 : 0);

  // Generation 0 saves the registers on start. If it is present, use it.
  // FIXME: use startup regs.
  const Regs *regs = runData_ ? runData_->getStartRegs() : nullptr;
  if (regs) {
    fprintf(f, "  s_pc = 0x%04x;\n", regs->pc);
    fprintf(f, "  s_a = 0x%02x;\n", regs->a);
    fprintf(f, "  s_x = 0x%02x;\n", regs->x);
    fprintf(f, "  s_y = 0x%02x;\n", regs->y);
    fprintf(f, "  s_status = 0x%02x;\n", regs->status);
    fprintf(f, "  s_sp = 0x%02x;\n", regs->sp);
  } else {
    fprintf(f, "  s_pc = 0x%04x;\n", *start_);
  }
  if (generationAware)
    fprintf(f,
            "  s_active_generation = 0;\n"
            "  s_generation_dirty = false;\n"
            "  s_generation_write_event_valid = false;\n"
            "  s_generation_write_origin = 0xFFFF;\n"
            "  generation_initialize_validity();\n");
  if (localValidityShadow)
    fprintf(f, "  local_shadow_initialize();\n");
  if (localValidity)
    fprintf(f, "  local_validity_initialize();\n");
  fprintf(f, "}\n");
}

void Disas::printMemoryDeclarations(FILE *f) {
  if (languageCard_) {
    if (runData_->languageCardStart->powerOn)
      fprintf(f, "static const uint8_t s_language_card_rom[0x3000];\n");
    else {
      fprintf(f, "static const uint8_t s_language_card_state[0x7000];\n");
      fprintf(f, "static const uint8_t s_initial_ram[0xc000];\n");
    }
  }
  for (auto const &mr : memRanges_) {
    if (languageCard_ && !runData_->languageCardStart->powerOn)
      continue;
    unsigned len = mr.to - mr.from + 1;
    fprintf(f, "static const uint8_t s_mem_%04x[0x%04x];\n", mr.from, len);
  }
}

void Disas::printMemoryInitialization(FILE *f) {
  if (languageCard_) {
    const auto &start = *runData_->languageCardStart;
    if (start.powerOn)
      fprintf(f, "  io_load_rom(s_language_card_rom, 0x3000);\n");
    else
      fprintf(f, "  io_restore_language_card(s_language_card_state, %u, %u, %u, 0x%04x);\n",
              (unsigned)start.readRom, start.bank, (unsigned)start.writeProtected, start.prevIOAddr);
    if (!start.powerOn)
      fprintf(f, "  memcpy(s_ram, s_initial_ram, 0xc000);\n");
  }
  for (auto const &mr : memRanges_) {
    unsigned len = mr.to - mr.from + 1;
    if (languageCard_ &&
        (!runData_->languageCardStart->powerOn || mr.from >= 0xD000))
      continue;
    fprintf(f, "  memcpy(s_ram + 0x%04x, s_mem_%04x, 0x%04x);\n", mr.from, mr.from, len);
  }
  if (!languageCard_)
    fprintf(f, "  io_load_rom(s_ram + 0xd000, 0x3000);\n");
}

void Disas::printSimpleCEpilogue(FILE *f) {
  printMemoryDefinitions(f);
}

void Disas::printMemoryDefinitions(FILE *f) {
  if (languageCard_ && runData_->languageCardStart->powerOn) {
    fprintf(f, "static const uint8_t s_language_card_rom[0x3000] = {");
    const uint8_t *rom = apple2plus_rom;
    for (const auto &mr : memRanges_)
      if (!mr.writable && mr.from >= 0xD000 && mr.to == 0xFFFF)
        rom = memory_ + 0xD000;
    for (unsigned i = 0; i != 0x3000; ++i) {
      if (i % 16 == 0)
        fprintf(f, "\n  ");
      fprintf(f, "0x%02X%s", rom[i], i == 0x2FFF ? "" : ", ");
    }
    fprintf(f, "\n};\n");
  } else if (languageCard_) {
    const auto &start = *runData_->languageCardStart;
    fprintf(f, "static const uint8_t s_language_card_state[0x7000] = {");
    unsigned i = 0;
    for (const auto *bytes : {&start.bank1, &start.bank2, &start.high, &start.rom}) {
      for (uint8_t byte : *bytes) {
        if (i % 16 == 0)
          fprintf(f, "\n  ");
        fprintf(f, "0x%02X%s", byte, ++i == 0x7000 ? "" : ", ");
      }
    }
    fprintf(f, "\n};\n");
    fprintf(f, "static const uint8_t s_initial_ram[0xc000] = {");
    for (unsigned j = 0; j != start.mainRAM.size(); ++j) {
      if (j % 16 == 0)
        fprintf(f, "\n  ");
      fprintf(f, "0x%02X%s", start.mainRAM[j], j + 1 == start.mainRAM.size() ? "" : ", ");
    }
    fprintf(f, "\n};\n");
  }
  for (auto const &mr : memRanges_) {
    if (languageCard_ && !runData_->languageCardStart->powerOn)
      continue;
    unsigned len = mr.to - mr.from + 1;
    fprintf(f, "static const uint8_t s_mem_%04x[0x%04x] = {", mr.from, len);
    for (unsigned i = 0; i != len; ++i) {
      if (i % 16 == 0)
        fprintf(f, "\n  ");
      else
        fputc(' ', f);
      fprintf(f, "0x%02X", peek(mr.from + i));
      if (i != len - 1)
        fputc(',', f);
    }
    fputc('\n', f);
    fprintf(f, "};\n");
  }
}

void Disas::printSimpleC(FILE *f) {
  printSimpleCPrologue(f);
  SimpleCWriter writer(f);

  fprintf(f, "\n");
  fprintf(f, "void run_emulated(unsigned run_cycles) {\n");
  fprintf(f, "  bool branchTarget = true;\n");
  fprintf(f, "  s_remaining_cycles += (int)run_cycles;\n");
  fprintf(f, "  while (s_remaining_cycles > 0) {\n");
  fprintf(f, "    uint16_t tmp16;\n");
  fprintf(f, "    uint8_t tmp;\n");
  fprintf(f, "    switch (s_pc) {\n");

  for (auto it = asmBlocks_.begin(), end = asmBlocks_.end(); it != end;) {
    const AsmBlock &block = it->second;
    ++it;
    if (!canDecodeCode(block.addr()))
      continue;
    const AsmBlock *nextBlock = it != end ? &it->second : nullptr;
    printSimpleCRange(&writer, block, nextBlock);
  }

  fprintf(f, "    default:\n");
  fprintf(f, "      fprintf(stderr, \"Unknown code address: $%%04X\\n\", s_pc);\n");
  fprintf(f, "      error_handler(s_pc);\n");
  fprintf(f, "    }\n");
  fprintf(f, "  }\n");
  fprintf(f, "}\n");

  printSimpleCEpilogue(f);
}

class SimpleCGenerationPlan {
public:
  SimpleCGenerationPlan(const std::vector<Disas *> &states, uint16_t initialAddress,
                        const std::vector<uint8_t> &initialBytes)
      : states_(states), initialAddress_(initialAddress), initialBytes_(initialBytes) {
    buildCandidateInventory();
  }
  void emit(FILE *f, FILE *semanticReport, bool localValidityShadow);
  void emitLocal(FILE *f, bool disk2ROM, bool inputROM, FILE *semanticReport);

private:
  void buildCandidateInventory();

  using Signature = std::vector<std::pair<uint16_t, uint8_t>>;
  struct ValidityUnit {
    std::map<uint16_t, uint8_t> constraints;
  };
  using PCValidityUnits = std::map<uint16_t, std::map<size_t, std::set<size_t>>>;
  using AddressConstraints = std::map<uint16_t, std::vector<std::pair<size_t, uint8_t>>>;
  struct ValidityMetadata {
    std::vector<ValidityUnit> units;
    std::vector<size_t> wholeStateUnits;
    PCValidityUnits pcUnits;
    AddressConstraints addressConstraints;
    std::map<uint16_t, std::vector<std::pair<size_t, uint8_t>>> opcodeSiteDependencies;
    std::set<uint16_t> trackedAddresses;
    std::set<uint16_t> resumePCs;
    std::set<uint16_t> dispatchPCs;
    std::set<uint16_t> writeContinuationPCs;
  };
  struct BodyInventory {
    std::map<std::string, size_t> sharedBodies;
    std::vector<const std::string *> bodyByIndex;
    std::map<uint16_t, std::map<size_t, std::vector<size_t>>> bodiesByPC;
    std::set<size_t> dispatchedBodies;
  };

  std::vector<Disas *> states_;
  uint16_t initialAddress_;
  const std::vector<uint8_t> &initialBytes_;
  std::vector<SimpleCCode> stateCode_;
  std::vector<std::map<uint16_t, uint32_t>> stateBlocks_;
  std::set<uint16_t> codeBytes_;
  std::set<uint16_t> dynamicOperands_;
  std::set<uint16_t> localOpcodeSites_;
  std::vector<Signature> signatures_;
  std::vector<size_t> representativeStates_;
  std::vector<std::vector<size_t>> representativeStateAliases_;
  std::map<uint16_t, Disas::SimpleCOpcodeSite> opcodeSites_;

  ValidityMetadata buildValidityMetadata();
  void emitValidityTables(FILE *f, const ValidityMetadata &metadata);
  void emitRuntimeHelpers(FILE *f, const ValidityMetadata &metadata);
  BodyInventory buildBodyInventory(
      const Disas::SimpleCGenerationContext &generation, const std::set<uint16_t> &resumePCs);
  void emitDispatch(FILE *f, const BodyInventory &inventory, bool localValidityShadow);
  void reportSemanticInventory(
      FILE *f, const ValidityMetadata &metadata, const BodyInventory &reference);
};

void Disas::printSimpleCGenerations(
    FILE *f, const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes, FILE *semanticReport, bool localValidityShadow) {
  SimpleCGenerationPlan(states, initialAddress, initialBytes).emit(
      f, semanticReport, localValidityShadow);
}

void Disas::printSimpleCLocalValidity(
    FILE *f, const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes, bool disk2ROM, bool inputROM, FILE *semanticReport) {
  SimpleCGenerationPlan(states, initialAddress, initialBytes).emitLocal(
      f, disk2ROM, inputROM, semanticReport);
}

void SimpleCGenerationPlan::buildCandidateInventory() {
  stateCode_.resize(states_.size());
  stateBlocks_.resize(states_.size());
  for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex) {
    const Disas &state = *states_[stateIndex];
    for (const auto &[blockAddr, block] : state.asmBlocks()) {
      (void)blockAddr;
      if (!state.canDecodeCode((uint16_t)block.addr()))
        continue;
      stateBlocks_[stateIndex].emplace((uint16_t)block.addr(), block.size());
      for (const auto [pc, inst] : block.instructions(&state)) {
        const uint32_t instructionEnd = (uint32_t)pc + inst.size;
        if (pc < 0xC100 && instructionEnd > 0xC000)
          throw std::runtime_error(format(
              "--generation-aware does not support executable code in I/O at $%04X",
              pc));
        if (instructionEnd > 0x10000)
          throw std::runtime_error(format(
              "--generation-aware does not support an instruction crossing $FFFF at $%04X",
              pc));
        auto [it, inserted] = stateCode_[stateIndex].emplace(pc, inst);
        if (!inserted &&
            (it->second.kind != inst.kind || it->second.addrMode != inst.addrMode ||
             it->second.size != inst.size))
          throw std::runtime_error(format(
              "--generation-aware found conflicting instruction decodes at $%04X", pc));
        for (unsigned i = 0; i < inst.size; ++i) {
          uint16_t addr = (uint16_t)(pc + i);
          if (addr < 0xC000)
            codeBytes_.insert(addr);
        }
      }
    }
  }
  if (codeBytes_.empty())
    throw std::runtime_error("--generation-aware found no low-memory code to emit");

  for (size_t stateIndex = 0; stateIndex < stateCode_.size(); ++stateIndex)
    for (const auto &[pc, inst] : stateCode_[stateIndex]) {
      (void)inst;
      if (pc < 0xC000 && states_[stateIndex]->recordedOperandChanged(pc))
        dynamicOperands_.insert(pc);
    }

  for (size_t stateIndex = 0; stateIndex < stateCode_.size(); ++stateIndex) {
    for (const auto &[pc, inst] : stateCode_[stateIndex]) {
      for (unsigned byteIndex = 1; byteIndex < inst.size; ++byteIndex) {
        if (states_[stateIndex]->checkSelfModified((uint16_t)(pc + byteIndex))) {
          dynamicOperands_.insert(pc);
          break;
        }
      }
    }
  }

  std::set<uint16_t> instructionPCs;
  for (const auto &code : stateCode_)
    for (const auto &[pc, inst] : code) {
      (void)inst;
      instructionPCs.insert(pc);
    }
  std::map<std::string, std::vector<size_t>> statesBySource;
  for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex)
    statesBySource[states_[stateIndex]->runDataPath_].push_back(stateIndex);
  for (uint16_t pc : instructionPCs) {
    for (const auto &[sourcePath, sourceStates] : statesBySource) {
      (void)sourcePath;
      const CPUInst *referenceInst = nullptr;
      size_t referenceState = 0;
      for (size_t stateIndex : sourceStates) {
        auto inst = stateCode_[stateIndex].find(pc);
        if (inst != stateCode_[stateIndex].end()) {
          referenceInst = &inst->second;
          referenceState = stateIndex;
          break;
        }
      }
      if (!referenceInst || referenceInst->size <= 1 || dynamicOperands_.count(pc))
        continue;
      for (size_t stateIndex : sourceStates) {
        if (stateIndex == referenceState)
          continue;
        auto other = stateCode_[stateIndex].find(pc);
        if (other == stateCode_[stateIndex].end() ||
            other->second.size != referenceInst->size ||
            other->second.kind != referenceInst->kind ||
            other->second.addrMode != referenceInst->addrMode)
          continue;
        for (unsigned i = 1; i < referenceInst->size; ++i) {
          if (states_[referenceState]->peek((uint16_t)(pc + i)) !=
              states_[stateIndex]->peek((uint16_t)(pc + i))) {
            dynamicOperands_.insert(pc);
            break;
          }
        }
        if (dynamicOperands_.count(pc))
          break;
      }
      if (dynamicOperands_.count(pc))
        break;
    }
  }

  using OpcodeVariantSources =
      std::map<uint16_t, std::map<std::vector<uint8_t>, std::pair<CPUInst, Disas *>>>;
  struct SourceInstructionEvidence {
    std::set<uint16_t> firstObservedPCs;
    std::map<uint16_t, std::set<uint8_t>> bytes;
  };
  std::map<std::string, SourceInstructionEvidence> instructionEvidenceBySource;
  for (Disas *state : states_) {
    if (!state->runData_ || !state->runData_->firstInstructions)
      continue;
    auto &sourceEvidence = instructionEvidenceBySource[state->runDataPath_];
    for (const auto &[pc, instruction] : *state->runData_->firstInstructions) {
      sourceEvidence.firstObservedPCs.insert(pc);
      for (uint16_t offset = 0; offset < 3; ++offset)
        sourceEvidence.bytes[(uint16_t)(pc + offset)].insert(instruction.bytes.d[offset]);
    }
    for (const auto &generation : state->runData_->generations)
      for (const auto &segment : generation.code)
        for (size_t offset = 0; offset < segment.bytes.size(); ++offset)
          sourceEvidence.bytes[(uint16_t)(segment.addr + offset)].insert(segment.bytes[offset]);
  }
  OpcodeVariantSources opcodeVariantSources;
  for (size_t stateIndex = 0; stateIndex < stateCode_.size(); ++stateIndex) {
    Disas *state = states_[stateIndex];
    for (const auto &[pc, inst] : stateCode_[stateIndex]) {
      if (inst.isInvalid())
        continue;
      const uint8_t opcode = state->peek(pc);
      std::vector<uint8_t> signature{opcode};
      if (!dynamicOperands_.count(pc))
        for (unsigned byteIndex = 1; byteIndex < inst.size; ++byteIndex)
          signature.push_back(state->peek((uint16_t)(pc + byteIndex)));
      const auto sourceEvidence = instructionEvidenceBySource.find(state->runDataPath_);
      if (sourceEvidence == instructionEvidenceBySource.end() ||
          !sourceEvidence->second.firstObservedPCs.count(pc))
        continue;
      bool evidenced = true;
      for (size_t offset = 0; offset < signature.size(); ++offset) {
        auto bytes = sourceEvidence->second.bytes.find((uint16_t)(pc + offset));
        if (bytes == sourceEvidence->second.bytes.end() ||
            !bytes->second.count(signature[offset])) {
          evidenced = false;
          break;
        }
      }
      if (!evidenced)
        continue;
      auto &variants = opcodeVariantSources[pc];
      variants.emplace(std::move(signature), std::make_pair(inst, state));
    }
  }

  size_t nextOpcodeSiteId = 0;
  for (const auto &[pc, variants] : opcodeVariantSources) {
    std::set<uint8_t> opcodes;
    for (const auto &[signature, source] : variants) {
      (void)source;
      opcodes.insert(signature.front());
    }
    if (opcodes.size() < 2)
      continue;
    localOpcodeSites_.insert(pc);
    Disas::SimpleCOpcodeSite site;
    site.id = nextOpcodeSiteId++;
    for (const auto &[signature, source] : variants) {
      Disas::SimpleCOpcodeSiteVariant variant{
          signature.front(),
          source.first,
          source.second,
          cpuInstCycles(source.first.kind, source.first.addrMode)};
      variant.staticOperandByteCount = static_cast<uint8_t>(signature.size() - 1);
      for (size_t i = 1; i < signature.size(); ++i)
        variant.staticOperands[i - 1] = signature[i];
      site.byteCount =
          std::max(site.byteCount, static_cast<uint8_t>(1 + variant.staticOperandByteCount));
      site.variants.push_back(variant);
    }
    opcodeSites_.emplace(pc, std::move(site));
  }

  signatures_.resize(states_.size());
  for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex) {
    for (const auto &[pc, inst] : stateCode_[stateIndex]) {
      for (unsigned i = 0; i < inst.size; ++i) {
        if (i == 0 && localOpcodeSites_.count(pc))
          continue;
        if (i && dynamicOperands_.count(pc))
          continue;
        uint16_t addr = (uint16_t)(pc + i);
        if (addr >= 0xC000)
          continue;
        signatures_[stateIndex].emplace_back(addr, states_[stateIndex]->peek(addr));
      }
    }
  }

  for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex) {
    size_t representative = 0;
    for (; representative < representativeStates_.size(); ++representative) {
      const size_t candidate = representativeStates_[representative];
      if (signatures_[stateIndex] == signatures_[candidate] &&
          sameCode(stateCode_[stateIndex], stateCode_[candidate], localOpcodeSites_) &&
          stateBlocks_[stateIndex] == stateBlocks_[candidate])
        break;
    }
    if (representative == representativeStates_.size()) {
      representativeStates_.push_back(stateIndex);
      representativeStateAliases_.push_back({stateIndex});
    } else {
      representativeStateAliases_[representative].push_back(stateIndex);
    }
  }
}

SimpleCGenerationPlan::ValidityMetadata SimpleCGenerationPlan::buildValidityMetadata() {
  const std::vector<Disas *> &states = states_;
  if (states.empty())
    throw std::runtime_error("--generation-aware requires at least one materialized state");
  const std::vector<size_t> &representativeStates = representativeStates_;
  const std::set<uint16_t> &dynamicOperands = dynamicOperands_;
  const std::set<uint16_t> &localOpcodeSites = localOpcodeSites_;

  ValidityMetadata metadata;
  auto &validityUnits = metadata.units;
  auto &wholeStateValidityUnits = metadata.wholeStateUnits;
  auto &pcValidityUnits = metadata.pcUnits;
  auto &generationResumePCs = metadata.resumePCs;
  auto &generationDispatchPCs = metadata.dispatchPCs;
  auto &generationWriteContinuationPCs = metadata.writeContinuationPCs;
  auto addConstraint = [](ValidityUnit &unit, uint16_t addr, uint8_t value) {
    auto [it, inserted] = unit.constraints.emplace(addr, value);
    if (!inserted && it->second != value)
      throw std::runtime_error(format(
          "--generation-aware found conflicting byte constraints at $%04X", addr));
  };

  for (const auto &[pc, site] : opcodeSites_) {
    generationDispatchPCs.insert(pc);
    generationResumePCs.insert(pc);
    const unsigned firstSize = site.variants.front().instruction.size;
    const bool sameSize = std::all_of(
        site.variants.begin(), site.variants.end(), [firstSize](const auto &variant) {
          return variant.instruction.size == firstSize;
        });
    const bool allFallThrough = std::all_of(
        site.variants.begin(), site.variants.end(), [](const auto &variant) {
          return simpleCInstFallsThrough(variant.instruction);
        });
    if (!sameSize || !allFallThrough) {
      for (const auto &variant : site.variants) {
        if (!simpleCInstFallsThrough(variant.instruction))
          continue;
        const uint16_t continuation = (uint16_t)(pc + variant.instruction.size);
        generationDispatchPCs.insert(continuation);
        generationResumePCs.insert(continuation);
      }
    }
  }
  for (size_t candidate = 0; candidate < representativeStates.size(); ++candidate) {
    Disas &state = *states[representativeStates[candidate]];
    for (const auto &[blockAddress, block] : state.asmBlocks_) {
      (void)blockAddress;
      if (!state.canDecodeCode((uint16_t)block.addr()))
        continue;
      if (block.addr() >= 0xC100)
        continue;
      generationDispatchPCs.insert((uint16_t)block.addr());
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block.instructions(&state))
        instructions.push_back(instruction);
      auto boundaries =
          generationTransitionBoundaries(state,
                                         instructions,
                                         dynamicOperands,
                                         localOpcodeSites);
      generationResumePCs.insert(boundaries.begin(), boundaries.end());
      generationDispatchPCs.insert(boundaries.begin(), boundaries.end());
      for (size_t i = 0; i + 1 < instructions.size(); ++i)
        if (boundaries.count(instructions[i + 1].first) &&
            instructionHasSingleMemoryWrite(instructions[i].second))
          generationWriteContinuationPCs.insert(instructions[i + 1].first);
    }
  }
  for (size_t candidate = 0; candidate < representativeStates.size(); ++candidate) {
    ValidityUnit unit;
    wholeStateValidityUnits.push_back(validityUnits.size());
    for (const auto &[addr, byte] : signatures_[representativeStates[candidate]])
      addConstraint(unit, addr, byte);
    validityUnits.push_back(std::move(unit));
  }

  for (size_t candidate = 0; candidate < representativeStates.size(); ++candidate) {
    const Disas &state = *states[representativeStates[candidate]];
    for (const auto &[blockAddress, block] : state.asmBlocks_) {
      if (!state.canDecodeCode((uint16_t)blockAddress))
        continue;
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block.instructions(&state))
        instructions.push_back(instruction);
      for (size_t first = 0; first < instructions.size(); ++first) {
        const uint16_t pc = instructions[first].first;
        if (!generationDispatchPCs.count(pc))
          continue;
        ValidityUnit unit;
        const size_t unitIndex = validityUnits.size();
        pcValidityUnits[pc][candidate].insert(unitIndex);
        for (size_t index = first; index < instructions.size(); ++index) {
          const auto &[instructionPC, inst] = instructions[index];
          if (index != first && localOpcodeSites.count(instructionPC))
            break;
          for (unsigned i = 0; i < inst.size; ++i) {
            if (i == 0 && localOpcodeSites.count(instructionPC))
              continue;
            if (i && dynamicOperands.count(instructionPC))
              continue;
            uint16_t addr = (uint16_t)(instructionPC + i);
            if (addr < 0xC000)
              addConstraint(unit, addr, state.peek(addr));
          }
        }
        validityUnits.push_back(std::move(unit));
      }
    }
  }

  auto &addressConstraints = metadata.addressConstraints;
  for (size_t unitIndex = 0; unitIndex < validityUnits.size(); ++unitIndex)
    for (const auto &[addr, expected] : validityUnits[unitIndex].constraints)
      addressConstraints[addr].emplace_back(unitIndex, expected);
  auto &opcodeSiteDependencies = metadata.opcodeSiteDependencies;
  for (const auto &[pc, site] : opcodeSites_)
    for (uint8_t offset = 0; offset < site.byteCount; ++offset)
        opcodeSiteDependencies[(uint16_t)(pc + offset)].emplace_back(site.id, offset);
  for (auto &[addr, dependencies] : opcodeSiteDependencies) {
    (void)addr;
    std::sort(dependencies.begin(), dependencies.end());
    dependencies.erase(
        std::unique(dependencies.begin(), dependencies.end()), dependencies.end());
  }
  auto &trackedAddresses = metadata.trackedAddresses;
  for (const auto &[addr, constraints] : addressConstraints) {
    (void)constraints;
    trackedAddresses.insert(addr);
  }
  for (const auto &[addr, dependencies] : opcodeSiteDependencies) {
    (void)dependencies;
    trackedAddresses.insert(addr);
  }

  return metadata;
}

void SimpleCGenerationPlan::emitValidityTables(
    FILE *f, const ValidityMetadata &metadata) {
  const auto &validityUnits = metadata.units;
  const auto &wholeStateValidityUnits = metadata.wholeStateUnits;
  const auto &addressConstraints = metadata.addressConstraints;
  const auto &opcodeSiteDependencies = metadata.opcodeSiteDependencies;
  const auto &trackedAddresses = metadata.trackedAddresses;

  fprintf(f,
          "\n/* One expected byte for a validity unit. */\n"
          "/* unit indexes the mismatch counter; expected is the required byte at that address. */\n"
          "typedef struct {\n"
          "  size_t unit;\n"
          "  uint8_t expected;\n"
          "} generation_validity_constraint_t;\n"
          "/* Sorted by address; first/count select this address's constraints. */\n"
          "typedef struct {\n"
          "  uint16_t address;\n"
          "  size_t first;\n"
          "  size_t count;\n"
          "  size_t site_first;\n"
          "  size_t site_count;\n"
          "} generation_validity_address_t;\n");
  fprintf(f,
          "typedef struct {\n"
          "  size_t site;\n"
          "  uint8_t offset;\n"
          "} generation_opcode_site_dependency_t;\n");
  fprintf(f,
          "/* Maps candidate generation IDs to whole-state mismatch-counter indexes. */\n");
  fprintf(f, "static const size_t s_generation_whole_state_units[%zu] = {",
          wholeStateValidityUnits.size());
  for (size_t i = 0; i < wholeStateValidityUnits.size(); ++i)
    fprintf(f, "%s%zu", i ? ", " : "", wholeStateValidityUnits[i]);
  fprintf(f, "};\n");

  size_t constraintCount = 0;
  for (const auto &[addr, constraints] : addressConstraints) {
    (void)addr;
    if (constraints.size() > std::numeric_limits<size_t>::max() - constraintCount)
      throw std::runtime_error("--generation-aware validity constraint count overflows size_t");
    constraintCount += constraints.size();
  }
  fprintf(f,
          "static const generation_validity_constraint_t "
          "s_generation_validity_constraints[%zu] = {\n",
          constraintCount);
  size_t constraintOffset = 0;
  for (const auto &[addr, constraints] : addressConstraints) {
    (void)addr;
    for (const auto &[unit, expected] : constraints) {
      fprintf(f, "  {%zu, 0x%02x},\n", unit, expected);
      ++constraintOffset;
    }
  }
  assert(constraintOffset == constraintCount);
  fprintf(f, "};\n");

  size_t siteDependencyCount = 0;
  for (const auto &[addr, dependencies] : opcodeSiteDependencies) {
    (void)addr;
    if (dependencies.size() > std::numeric_limits<size_t>::max() - siteDependencyCount)
      throw std::runtime_error("--generation-aware opcode-site dependency count overflows size_t");
    siteDependencyCount += dependencies.size();
  }
  fprintf(
      f,
      "static const generation_opcode_site_dependency_t "
      "s_generation_opcode_site_dependencies[%zu] = {\n",
      std::max<size_t>(1, siteDependencyCount));
  if (!siteDependencyCount)
    fprintf(f, "  {0, 0},\n");
  else
    for (const auto &[addr, dependencies] : opcodeSiteDependencies) {
      (void)addr;
      for (const auto &[site, offset] : dependencies)
        fprintf(f, "  {%zu, %u},\n", site, offset);
    }
  fprintf(f, "};\n");

  fprintf(f,
          "static const generation_validity_address_t "
          "s_generation_validity_addresses[%zu] = {\n",
          trackedAddresses.size());
  constraintOffset = 0;
  size_t siteDependencyOffset = 0;
  for (uint16_t addr : trackedAddresses) {
    auto constraints = addressConstraints.find(addr);
    auto dependencies = opcodeSiteDependencies.find(addr);
    const size_t count =
        constraints == addressConstraints.end() ? 0 : constraints->second.size();
    const size_t dependencyCount = dependencies == opcodeSiteDependencies.end()
                                       ? 0
                                       : dependencies->second.size();
    fprintf(f,
            "  {0x%04x, %zu, %zu, %zu, %zu},\n",
            addr,
            constraintOffset,
            count,
            siteDependencyOffset,
            dependencyCount);
    constraintOffset += count;
    siteDependencyOffset += dependencyCount;
  }
  fprintf(f, "};\n");
  fprintf(f,
          "static uint8_t s_generation_opcode_site_bytes[%zu][3];\n"
          "static size_t s_generation_opcode_site_states[%zu];\n"
          "static void generation_resolve_opcode_site(size_t site) {\n"
          "  switch (site) {\n",
          std::max<size_t>(1, opcodeSites_.size()),
          std::max<size_t>(1, opcodeSites_.size()));
  for (const auto &[pc, site] : opcodeSites_) {
    fprintf(
        f,
        "  case %zu: {\n"
        "    size_t matched = SIZE_MAX;\n"
        "    bool multiple = false;\n",
        site.id);
    for (size_t variant = 0; variant < site.variants.size(); ++variant) {
      const auto &siteVariant = site.variants[variant];
      fprintf(
          f,
          "    if (s_generation_opcode_site_bytes[%zu][0] == 0x%02x",
          site.id,
          siteVariant.opcode);
      for (size_t byte = 0; byte < siteVariant.staticOperandByteCount; ++byte)
        fprintf(
            f,
            " && s_generation_opcode_site_bytes[%zu][%zu] == 0x%02x",
            site.id,
            byte + 1,
            siteVariant.staticOperands[byte]);
      fprintf(
          f,
          ") { if (matched != SIZE_MAX) multiple = true; else matched = %zu; }\n",
          variant);
    }
    fprintf(
        f,
        "    s_generation_opcode_site_states[%zu] = multiple ? SIZE_MAX : matched;\n"
        "    break;\n"
        "  }\n",
        site.id);
  }
  fprintf(f, "  default: break;\n  }\n}\n");
  fprintf(
      f,
      "static void generation_update_opcode_site_state(size_t site, uint8_t offset, "
      "uint8_t value) {\n"
      "  if (offset >= 3) return;\n"
      "  s_generation_opcode_site_bytes[site][offset] = value;\n"
      "  generation_resolve_opcode_site(site);\n"
      "}\n"
      "static void generation_initialize_opcode_sites(void) {\n");
  for (const auto &[pc, site] : opcodeSites_) {
    for (uint8_t offset = 0; offset < site.byteCount; ++offset)
      fprintf(
          f,
          "  s_generation_opcode_site_bytes[%zu][%u] = s_ram[0x%04x];\n",
          site.id,
          offset,
          static_cast<uint16_t>(pc + offset));
    fprintf(f, "  generation_resolve_opcode_site(%zu);\n", site.id);
  }
  fprintf(f, "}\n");
}

void SimpleCGenerationPlan::emitRuntimeHelpers(
    FILE *f, const ValidityMetadata &metadata) {
  const auto &validityUnits = metadata.units;
  const auto &wholeStateValidityUnits = metadata.wholeStateUnits;
  const auto &pcValidityUnits = metadata.pcUnits;
  const auto &generationDispatchPCs = metadata.dispatchPCs;
  const auto &generationWriteContinuationPCs = metadata.writeContinuationPCs;
  const auto &representativeStates = representativeStates_;

  fprintf(f,
          "/* Counter: number of this unit's expected bytes that differ from RAM. */\n"
          "static size_t s_generation_validity_mismatches[%zu];\n"
          "static bool s_generation_validity_initialized = false;\n",
          validityUnits.size());
  fprintf(f,
          "\nstatic void generation_initialize_validity(void) {\n"
          "  memset(s_generation_validity_mismatches, 0, "
          "sizeof(s_generation_validity_mismatches));\n"
          "  for (size_t i = 0; i < sizeof(s_generation_validity_addresses) / "
          "sizeof(s_generation_validity_addresses[0]); ++i) {\n"
          "    const generation_validity_address_t *address = "
          "&s_generation_validity_addresses[i];\n"
          "    for (size_t j = 0; j < address->count; ++j) {\n"
          "      const generation_validity_constraint_t *constraint = "
          "&s_generation_validity_constraints[address->first + j];\n"
          "      if (s_ram[address->address] != constraint->expected)\n"
          "        ++s_generation_validity_mismatches[constraint->unit];\n"
          "    }\n"
          "  }\n"
          "  generation_initialize_opcode_sites();\n"
          "  s_generation_validity_initialized = true;\n"
          "}\n");
  fprintf(f,
          "\nstatic bool generation_track_write(uint16_t addr, uint8_t old_value, "
          "uint8_t new_value) {\n"
          "  if (!s_generation_validity_initialized || addr >= 0xC000 || "
          "old_value == new_value)\n"
          "    return false;\n"
          "  size_t low = 0;\n"
          "  size_t high = sizeof(s_generation_validity_addresses) / "
          "sizeof(s_generation_validity_addresses[0]);\n"
          "  while (low < high) {\n"
          "    size_t middle = low + (high - low) / 2;\n"
          "    if (s_generation_validity_addresses[middle].address < addr)\n"
          "      low = middle + 1;\n"
          "    else\n"
          "      high = middle;\n"
          "  }\n"
          "  if (low == sizeof(s_generation_validity_addresses) / "
          "sizeof(s_generation_validity_addresses[0]) ||\n"
          "      s_generation_validity_addresses[low].address != addr)\n"
          "    return false;\n"
          "  const generation_validity_address_t *address = "
          "&s_generation_validity_addresses[low];\n"
          "  for (size_t i = 0; i < address->site_count; ++i) {\n"
          "    const generation_opcode_site_dependency_t *dependency = "
          "&s_generation_opcode_site_dependencies[address->site_first + i];\n"
          "    generation_update_opcode_site_state(dependency->site, dependency->offset, "
          "new_value);\n"
          "  }\n"
          "  bool changed = false;\n"
          "  for (size_t i = 0; i < address->count; ++i) {\n"
          "    const generation_validity_constraint_t *constraint = "
          "&s_generation_validity_constraints[address->first + i];\n"
          "    bool old_matches = old_value == constraint->expected;\n"
          "    bool new_matches = new_value == constraint->expected;\n"
          "    if (old_matches == new_matches)\n"
          "      continue;\n"
          "    changed = true;\n"
          "    if (new_matches) {\n"
          "      if (s_generation_validity_mismatches[constraint->unit] == 0) {\n"
          "        fprintf(stderr, \"Generation validity counter underflow at $%%04X\\n\", addr);\n"
          "        abort();\n"
          "      }\n"
          "      --s_generation_validity_mismatches[constraint->unit];\n"
          "    } else {\n"
          "      ++s_generation_validity_mismatches[constraint->unit];\n"
          "    }\n"
          "  }\n"
          "  return changed;\n"
          "}\n");

  if (!generationWriteContinuationPCs.empty()) {
    fprintf(f,
            "\nstatic bool generation_write_affects_pc(uint16_t pc, uint16_t addr, "
            "uint8_t old_value, uint8_t new_value) {\n"
            "  if (addr >= 0xC000 || old_value == new_value)\n"
            "    return false;\n"
            "  size_t low = 0;\n"
            "  size_t high = sizeof(s_generation_validity_addresses) / "
            "sizeof(s_generation_validity_addresses[0]);\n"
            "  while (low < high) {\n"
            "    size_t middle = low + (high - low) / 2;\n"
            "    if (s_generation_validity_addresses[middle].address < addr)\n"
            "      low = middle + 1;\n"
            "    else\n"
            "      high = middle;\n"
            "  }\n"
            "  if (low == sizeof(s_generation_validity_addresses) / "
            "sizeof(s_generation_validity_addresses[0]) ||\n"
            "      s_generation_validity_addresses[low].address != addr)\n"
            "    return false;\n"
            "  const generation_validity_address_t *address = "
            "&s_generation_validity_addresses[low];\n"
            "  for (size_t i = 0; i < address->count; ++i) {\n"
            "    const generation_validity_constraint_t *constraint = "
            "&s_generation_validity_constraints[address->first + i];\n"
            "    switch (pc) {\n");
    for (uint16_t pc : generationWriteContinuationPCs) {
      const auto &candidates = pcValidityUnits.at(pc);
      std::set<size_t> relevantUnits;
      for (const auto &[candidate, units] : candidates) {
        (void)candidate;
        relevantUnits.insert(units.begin(), units.end());
      }
      fprintf(f, "    case 0x%04x:\n      if (", pc);
      bool first = true;
      for (size_t unit : relevantUnits) {
        fprintf(
            f,
            "%sconstraint->unit == %zu",
            first ? "" : " || ",
            unit);
        first = false;
      }
      fprintf(f,
              ") {\n"
              "        bool old_matches = old_value == constraint->expected;\n"
              "        bool new_matches = new_value == constraint->expected;\n"
              "        if (old_matches != new_matches) return true;\n"
              "      }\n"
              "      break;\n");
    }
    fprintf(f,
            "    default: return false;\n"
            "    }\n"
            "  }\n"
            "  return false;\n"
            "}\n");
  }

  fprintf(f, "\nstatic int generation_complete_match(void) {\n");
  fprintf(f, "  int matched = -1;\n");
  for (size_t candidate = 0; candidate < representativeStates.size(); ++candidate) {
    fprintf(f,
            "  if (s_generation_validity_mismatches["
            "s_generation_whole_state_units[%zu]] == 0) {\n"
            "    if (matched >= 0) return -2;\n"
            "    matched = %zu;\n"
            "  }\n",
            wholeStateValidityUnits[candidate],
            candidate);
  }
  fprintf(f, "  return matched;\n}\n");

  fprintf(f,
          "\nstatic int generation_match_at_pc(unsigned preferred_generation, "
          "uint16_t pc, bool strict) {\n"
          "  int matched = -1;\n"
          "  switch (pc) {\n");
  for (uint16_t pc : generationDispatchPCs) {
    fprintf(f, "  case 0x%04x:\n", pc);
    auto pcUnits = pcValidityUnits.find(pc);
    assert(pcUnits != pcValidityUnits.end());
    for (const auto &[candidate, units] : pcUnits->second) {
      fprintf(f, "    if (preferred_generation == %zu && (", candidate);
      bool firstUnit = true;
      for (size_t unit : units) {
        fprintf(f, "%ss_generation_validity_mismatches[%zu] == 0",
                firstUnit ? "" : " || ",
                unit);
        firstUnit = false;
      }
      fprintf(f, ")) return %zu;\n", candidate);
    }
    for (const auto &[candidate, units] : pcUnits->second) {
      fprintf(f, "    if (!strict && (");
      bool firstUnit = true;
      for (size_t unit : units) {
        fprintf(f, "%ss_generation_validity_mismatches[%zu] == 0",
                firstUnit ? "" : " || ",
                unit);
        firstUnit = false;
      }
      fprintf(f,
              ")) { if (matched >= 0) return -2; matched = %zu; }\n",
              candidate);
    }
    fprintf(f, "    break;\n");
  }
  fprintf(f, "  default: return -1;\n  }\n  return matched;\n}\n");
}

SimpleCGenerationPlan::BodyInventory SimpleCGenerationPlan::buildBodyInventory(
    const Disas::SimpleCGenerationContext &generation, const std::set<uint16_t> &resumePCs) {
  BodyInventory inventory;
  std::vector<std::map<uint16_t, size_t>> stateBlockBodies(states_.size());
  auto blockCaseBody = [](const std::string &body, uint16_t pc) {
    char casePrefix[32];
    snprintf(casePrefix, sizeof(casePrefix), "    case 0x%04x:", pc);
    size_t start = body.find(casePrefix);
    while (start != std::string::npos && start != 0 && body[start - 1] != '\n')
      start = body.find(casePrefix, start + 1);
    if (start == std::string::npos)
      return std::string{};
    const size_t codeStart = body.find('\n', start);
    if (codeStart == std::string::npos)
      return std::string{};
    size_t end = body.find("\n    case 0x", codeStart);
    if (end == std::string::npos)
      end = body.find("\n  }", codeStart);
    if (end == std::string::npos)
      end = body.size();
    return body.substr(start, end - start) + '\n';
  };
  const std::vector<size_t> &representativeStates = representativeStates_;
  for (size_t candidate = 0; candidate < representativeStates.size(); ++candidate) {
    Disas &state = *states_[representativeStates[candidate]];
    std::map<uint16_t, uint16_t> dispatchOrigins;
    auto addDispatch = [&](uint16_t pc, const std::string &blockBody, uint16_t sourcePC) {
      std::string body = blockCaseBody(blockBody, pc);
      if (body.empty())
        throw std::runtime_error(
            format("--generation-aware could not extract generated block case at $%04X", pc));
      auto [bodyIt, insertedBody] =
          inventory.sharedBodies.emplace(std::move(body), inventory.bodyByIndex.size());
      if (insertedBody)
        inventory.bodyByIndex.push_back(&bodyIt->first);
      const size_t bodyIndex = bodyIt->second;
      auto [it, inserted] = stateBlockBodies[candidate].emplace(pc, bodyIndex);
      if (!inserted && it->second != bodyIndex) {
        const uint16_t previousSourcePC = dispatchOrigins.at(pc);
        throw std::runtime_error(
            format("--generation-aware has conflicting shared block dispatch at $%04X "
                   "(from $%04X and $%04X)",
                   pc,
                   previousSourcePC,
                   sourcePC));
      }
      dispatchOrigins.emplace(pc, sourcePC);
    };

    for (auto it = state.asmBlocks_.begin(), end = state.asmBlocks_.end(); it != end;) {
      const AsmBlock &block = it->second;
      ++it;
      if (!state.canDecodeCode((uint16_t)block.addr()))
        continue;
      const AsmBlock *nextBlock = it != end ? &it->second : nullptr;

      std::string body;
      SimpleCWriter bodyWriter(&body);
      state.printSimpleCRange(&bodyWriter, block, nextBlock, &generation);
      addDispatch((uint16_t)block.addr(), body, (uint16_t)block.addr());

      size_t instructionIndex = 0;
      for (const auto &[addr, inst] : block.instructions(&state)) {
        (void)inst;
        if (instructionIndex != 0 && resumePCs.count(addr) && !state.cfindAsmBlockAt(addr))
          addDispatch(addr, body, (uint16_t)block.addr());
        ++instructionIndex;
      }
    }
  }

  for (size_t candidate = 0; candidate < representativeStates.size(); ++candidate)
    for (const auto &[pc, bodyIndex] : stateBlockBodies[candidate])
      inventory.bodiesByPC[pc][bodyIndex].push_back(candidate);

  for (const auto &[pc, bodies] : inventory.bodiesByPC) {
    (void)pc;
    if (bodies.size() > 1)
      for (const auto &[bodyIndex, candidates] : bodies) {
        (void)candidates;
        inventory.dispatchedBodies.insert(bodyIndex);
      }
  }
  return inventory;
}

void SimpleCGenerationPlan::reportSemanticInventory(
    FILE *f, const ValidityMetadata &metadata, const BodyInventory &reference) {
  using namespace semantic_body;
  using nlohmann::json;
  const Inventory inventory =
      SemanticInventoryBuilder::build(
          states_, representativeStates_, metadata.resumePCs, initialAddress_, initialBytes_,
          nullptr, false, &representativeStateAliases_);
  json candidates = json::array();
  using FirstObservation = std::pair<std::vector<uint8_t>, bool>;
  std::map<uint16_t, std::map<FirstObservation, std::set<std::string>>> firstObservations;
  std::map<std::pair<uint16_t, uint16_t>, std::set<std::string>> observedBranchEdges;
  for (const Disas *state : states_) {
    const RuntimeData *runData = state->getRunData();
    if (!runData)
      continue;
    if (runData->firstInstructions)
      for (const auto &[pc, instruction] : *runData->firstInstructions)
        firstObservations[pc]
                         [{std::vector<uint8_t>(instruction.bytes.d, instruction.bytes.d + 3),
                           instruction.operandChanged}]
                             .insert(state->runDataPath_);
    for (const auto &[origin, targets] : state->allBranches())
      for (uint16_t target : targets)
        observedBranchEdges[{origin, target}].insert(state->runDataPath_);
  }
  json firstObservationAlternatives = json::array();
  for (const auto &[pc, observations] : firstObservations)
    for (const auto &[observation, sources] : observations) {
      json bytes = json::array();
      for (uint8_t byte : observation.first)
        bytes.push_back(byte);
      firstObservationAlternatives.push_back(
          {{"pc", pc}, {"bytes", std::move(bytes)},
           {"operandChanged", observation.second},
           {"sources", std::vector<std::string>(sources.begin(), sources.end())}});
    }
  json branchEdges = json::array();
  for (const auto &[edge, sources] : observedBranchEdges)
    branchEdges.push_back(
        {{"origin", edge.first}, {"target", edge.second},
         {"sources", std::vector<std::string>(sources.begin(), sources.end())}});
  std::map<uint16_t, std::map<uint16_t, std::vector<json>>> opcodeEvidence;
  std::map<uint16_t, std::vector<KeySignature>> keySignatures;
  std::vector<std::map<uint16_t, size_t>> candidateReference(representativeStates_.size());
  for (const auto &[pc, referenceBodies] : reference.bodiesByPC)
    for (const auto &[id, supportingCandidates] : referenceBodies)
      for (size_t candidate : supportingCandidates)
        if (!candidateReference.at(candidate).emplace(pc, id).second)
          throw std::runtime_error(format("multiple reference bodies at $%04X", pc));
  auto reportCandidate = [&](size_t candidate) {
    const Candidate &semanticCandidate = inventory.candidates.at(candidate);
    const Disas &state = *states_.at(semanticCandidate.state);
    json entries = json::array();
    std::set<uint16_t> reportedPCs;
    for (const EntryEvidence &semanticEntry : semanticCandidate.entries) {
      const BodyDescriptor &body = inventory.bodies.values().at(semanticEntry.body);
      const uint16_t entryPC = body.entry.pc;
      KeySignature signature{semanticEntry.body, {}};
      auto addDependency = [&](uint16_t address, std::optional<uint8_t> value) {
        auto [it, inserted] = signature.bytes.emplace(address, value);
        if (!inserted && it->second != value)
          it->second = std::nullopt;
      };
      json evidence = json::array();
      json staticDependencies = json::array();
      for (const ByteEvidence &item : semanticEntry.bytes) {
        json byte{{"pc", item.instructionPC}, {"offset", item.byteOffset},
                  {"address", item.address}, {"value", item.value},
                  {"sourceFile", item.sourceFile}};
        switch (item.mapping) {
        case MemoryKind::Unmapped: byte["mapping"] = "unmapped"; break;
        case MemoryKind::Writable: byte["mapping"] = "writable"; break;
        case MemoryKind::ReadOnly: byte["mapping"] = "read-only"; break;
        case MemoryKind::IO: byte["mapping"] = "io"; break;
        }
        switch (item.source) {
        case EvidenceSource::InitialImage: byte["source"] = "initial-image"; break;
        case EvidenceSource::FirstExecution: byte["source"] = "first-execution"; break;
        case EvidenceSource::SavedSegment: byte["source"] = "saved-segment"; break;
        case EvidenceSource::Unknown: byte["source"] = "unknown"; break;
        }
        switch (item.mutability) {
        case Mutability::Writable: byte["mutability"] = "writable"; break;
        case Mutability::ProvenImmutable: byte["mutability"] = "proven-immutable"; break;
        case Mutability::Uncertain: byte["mutability"] = "uncertain"; break;
        }
        if (item.generation)
          byte["generation"] = *item.generation;
        if (item.byteOffset == 0) {
          addDependency(item.address, item.source == EvidenceSource::Unknown
                                          ? std::nullopt : std::optional<uint8_t>(item.value));
          json observation{{"candidate", candidate}, {"value", item.value},
                           {"source", byte["source"]},
                           {"sourceFile", item.sourceFile},
                           {"firstExecutedValue", item.firstExecutedOpcode}};
          if (item.generation)
            observation["generation"] = *item.generation;
          opcodeEvidence[entryPC][item.instructionPC].push_back(std::move(observation));
        } else {
          const auto binding = std::find_if(
              body.operands.begin(), body.operands.end(), [&](const OperandBinding &operand) {
                return operand.instructionPC == item.instructionPC &&
                       operand.byteOffset == item.byteOffset;
              });
          if (binding != body.operands.end() && binding->kind == OperandKind::Constant)
            staticDependencies.push_back(byte);
          if (binding != body.operands.end() && binding->kind != OperandKind::Dynamic)
            addDependency(item.address,
                          binding->kind == OperandKind::Constant &&
                                  item.source != EvidenceSource::Unknown
                              ? std::optional<uint8_t>(item.value) : std::nullopt);
        }
        evidence.push_back(std::move(byte));
      }

      json entry{{"pc", body.entry.pc},
                 {"blockPC", body.entry.blockPC},
                 {"kind", body.entry.kind == EntryKind::Continuation ? "continuation" : "block"},
                 {"baseCycles", body.entry.baseCycles},
                 {"chargesBlockEntry", body.entry.chargesBlockEntry},
                 {"misaligned", body.entry.misaligned},
                 {"invalid", body.entry.invalid},
                 {"instructions", json::array()},
                 {"operands", json::array()},
                 {"staticDependencies", std::move(staticDependencies)},
                 {"referenceInstructions", json::array()},
                 {"edges", json::array()},
                 {"bytes", std::move(evidence)}};
      std::set<uint16_t> dependencies;
      for (const auto &inst : body.opcodes.instructions)
        dependencies.insert(inst.pc);
      for (const auto &operand : body.operands)
        if (operand.kind == OperandKind::Constant)
          dependencies.insert((uint16_t)(operand.instructionPC + operand.byteOffset));
      entry["knownDependencyCount"] = dependencies.size();
      entry["template"] = semanticEntry.opcodeTemplate;
      entry["body"] = semanticEntry.body;
      const auto referenceBody = candidateReference[candidate].find(entryPC);
      if (referenceBody == candidateReference[candidate].end())
        throw std::runtime_error(format("semantic inventory candidate missing at $%04X",
                                        entryPC));
      entry["referenceBody"] = referenceBody->second;
      for (const auto &inst : body.opcodes.instructions) {
        entry["instructions"].push_back({{"pc", inst.pc}, {"opcode", inst.opcode},
                                         {"kind", cpuInstName(inst.kind)},
                                         {"mode", static_cast<unsigned>(inst.mode)},
                                         {"size", inst.size}});
        json referenceInstruction{
            {"pc", inst.pc},
            {"dynamicOperand", dynamicOperands_.count(inst.pc) || state.languageCard_ ||
                                   (state.runData_ && state.runData_->firstInstructions)},
            {"siteVariants", json::array()}};
        auto site = opcodeSites_.find(inst.pc);
        if (site != opcodeSites_.end()) {
          referenceInstruction["site"] = site->second.id;
          for (const auto &variant : site->second.variants) {
            json staticOperands = json::array();
            for (unsigned i = 0; i < variant.staticOperandByteCount; ++i)
              staticOperands.push_back(variant.staticOperands[i]);
            referenceInstruction["siteVariants"].push_back(
                {{"opcode", variant.opcode},
                 {"kind", cpuInstName(variant.instruction.kind)},
                 {"mode", static_cast<unsigned>(variant.instruction.addrMode)},
                 {"size", variant.instruction.size}, {"cycles", variant.cycles},
                 {"staticOperands", std::move(staticOperands)}});
          }
        }
        entry["referenceInstructions"].push_back(std::move(referenceInstruction));
      }
      for (const auto &operand : body.operands)
        entry["operands"].push_back(
            {{"pc", operand.instructionPC}, {"offset", operand.byteOffset},
             {"kind", operand.kind == OperandKind::Constant ? "constant"
                          : operand.kind == OperandKind::Dynamic ? "dynamic" : "unknown"},
             {"value", operand.value}});
      for (const auto &edge : body.entry.edges) {
        json target = edge.target ? json(*edge.target) : json(nullptr);
        entry["edges"].push_back({{"kind", static_cast<unsigned>(edge.kind)}, {"target", target}});
      }
      reportedPCs.insert(entryPC);
      keySignatures[entryPC].push_back(std::move(signature));
      entries.push_back(std::move(entry));
    }
    for (const auto &[pc, id] : candidateReference[candidate]) {
      (void)id;
      if (!reportedPCs.count(pc))
        throw std::runtime_error(format("semantic inventory is missing reference entry $%04X", pc));
    }
    candidates.push_back({{"candidate", candidate},
                          {"state", semanticCandidate.state},
                          {"generation", semanticCandidate.generation
                                             ? json(*semanticCandidate.generation) : json(nullptr)},
                          {"sourceFile", semanticCandidate.sourceFile},
                          {"sourceFiles", semanticCandidate.sourceFiles},
                          {"entries", std::move(entries)}});
  };
  for (size_t candidate = 0; candidate < representativeStates_.size(); ++candidate)
    reportCandidate(candidate);
  json entryOpcodes = json::array();
  for (const auto &[entryPC, starts] : opcodeEvidence) {
    json opcodeStarts = json::array();
    for (const auto &[pc, alternatives] : starts)
      opcodeStarts.push_back({{"pc", pc}, {"alternatives", alternatives}});
    const KeyResult key = findCompactKey(keySignatures.at(entryPC));
    const char *status = nullptr;
    switch (key.status) {
    case KeyStatus::SingleBody: status = "single-body"; break;
    case KeyStatus::Found: status = "found"; break;
    case KeyStatus::Incomplete: status = "incomplete"; break;
    case KeyStatus::SearchLimit: status = "search-limit"; break;
    case KeyStatus::NoKeyWithinBound: status = "no-key-within-bound"; break;
    }
    json validationSizes = json::array();
    for (const auto &[body, count] : key.validationSizes)
      validationSizes.push_back({{"body", body}, {"knownAndUnknownDependencies", count}});
    entryOpcodes.push_back({{"pc", entryPC},
                            {"opcodeStarts", std::move(opcodeStarts)},
                            {"selectionKey", {{"status", status}, {"addresses", key.addresses},
                                              {"validationSizes", std::move(validationSizes)}}}});
  }
  json changedOpcodes = json::array();
  for (const auto &[pc, values] : inventory.changedOpcodes)
    changedOpcodes.push_back({{"pc", pc}, {"values", values}});
  json materializedStates = json::array();
  for (const auto &state : inventory.materializedStates)
    materializedStates.push_back(
        {{"state", state.state},
         {"generation", state.generation ? json(*state.generation) : json(nullptr)},
         {"sourceFile", state.sourceFile},
         {"sourceGenerations", state.sourceGenerations}});
  json report{{"version", 1},
              {"scope", "reference-candidates"},
              {"materializedStates", std::move(materializedStates)},
              {"templateCount", inventory.templates.values().size()},
              {"bodyCount", inventory.bodies.values().size()},
              {"referenceBodyCount", reference.bodyByIndex.size()},
              {"limitations",
               {"Descriptors describe materialized candidate decodes, not reference C text or "
                "all locally composed opcode variants.",
                "Saved-segment and initial-image bytes do not prove execution.",
                "Unknown operands are not counted as known static dependencies.",
                "Selection keys are analysis-only and do not replace complete validation.",
                "Changed opcode values are evidence, not necessarily complete executable bodies.",
                "Upper-memory mutability is uncertain pending a complete mapping model."}},
              {"changedOpcodes", std::move(changedOpcodes)},
              {"firstObservationAlternatives", std::move(firstObservationAlternatives)},
              {"observedBranchEdges", std::move(branchEdges)},
              {"entryOpcodes", std::move(entryOpcodes)},
              {"candidates", std::move(candidates)}};
  const std::string text = report.dump(2) + '\n';
  if (fwrite(text.data(), 1, text.size(), f) != text.size())
    throw std::runtime_error("failed to write semantic inventory report");
}

void SimpleCGenerationPlan::emitDispatch(
    FILE *f, const BodyInventory &inventory, bool localValidityShadow) {
  const std::vector<size_t> &representativeStates = representativeStates_;
  const auto &bodyByIndex = inventory.bodyByIndex;
  const auto &pcBodies = inventory.bodiesByPC;

  for (size_t bodyIndex : inventory.dispatchedBodies) {
    fprintf(
        f,
        "\nstatic void run_generation_block_%zu(bool *branchTargetRef) {\n"
        "  bool branchTarget = *branchTargetRef;\n"
        "  uint16_t tmp16;\n"
        "  uint8_t tmp;\n"
        "  switch (s_pc) {\n",
        bodyIndex);
    const std::string &body = *bodyByIndex[bodyIndex];
    if (fwrite(body.data(), 1, body.size(), f) != body.size())
      throw std::runtime_error("failed to write shared generation block body");
    fprintf(
        f,
        "  }\n"
        "  *branchTargetRef = branchTarget;\n"
        "}\n");
  }

  fprintf(
      f,
      "\nstatic void run_generation(bool *branchTargetRef) {\n"
      "  bool branchTarget = *branchTargetRef;\n"
      "  uint16_t tmp16;\n"
      "  uint8_t tmp;\n"
      "  if (s_active_generation >= %zu) {\n"
      "    fprintf(stderr, \"Invalid generation state %%u\\n\", s_active_generation);\n"
      "    error_handler(s_pc);\n"
      "    return;\n"
      "  }\n"
      "%s"
      "  switch (s_pc) {\n",
      representativeStates.size(), localValidityShadow ? "  local_shadow_enter(s_pc);\n" : "");
  for (const auto &[pc, bodies] : pcBodies) {
    if (bodies.size() == 1) {
      const auto &[bodyIndex, candidates] = *bodies.begin();
      if (candidates.size() != representativeStates.size()) {
        const std::string &body = *bodyByIndex[bodyIndex];
        const size_t codeStart = body.find('\n');
        if (codeStart == std::string::npos)
          throw std::runtime_error(
              format("--generation-aware could not emit generated block case at $%04X", pc));
        if (fwrite(body.data(), 1, codeStart + 1, f) != codeStart + 1)
          throw std::runtime_error("failed to write inline generation block label");
        fprintf(f, "    if (");
        for (size_t index = 0; index < candidates.size(); ++index)
          fprintf(f,
                  "%ss_active_generation != %zu",
                  index == 0 ? "" : " && ",
                  candidates[index]);
        fprintf(
            f,
            ") {\n"
            "      fprintf(stderr, \"Unknown code address in generation %%u: $%%04X\\n\", "
            "s_active_generation, s_pc);\n"
            "      error_handler(s_pc);\n"
            "      return;\n"
            "    }\n");
        if (fwrite(body.data() + codeStart + 1,
                   1,
                   body.size() - codeStart - 1,
                   f) != body.size() - codeStart - 1)
          throw std::runtime_error("failed to write inline generation block body");
        continue;
      }
      const std::string &body = *bodyByIndex[bodyIndex];
      if (fwrite(body.data(), 1, body.size(), f) != body.size())
        throw std::runtime_error("failed to write inline generation block case");
      continue;
    }

    fprintf(f, "    case 0x%04x: // generation-specific block bodies\n", pc);
    fprintf(f, "      switch (s_active_generation) {\n");
    for (const auto &[bodyIndex, candidates] : bodies) {
      for (size_t candidate : candidates)
        fprintf(f, "      case %zu:\n", candidate);
      fprintf(f,
              "        run_generation_block_%zu(&branchTarget);\n"
              "        break;\n",
              bodyIndex);
    }
    fprintf(
        f,
        "      default:\n"
        "        fprintf(stderr, \"Unknown code address in generation %%u: $%%04X\\n\", "
        "s_active_generation, s_pc);\n"
        "        error_handler(s_pc);\n"
        "        return;\n"
        "      }\n"
        "      break;\n");
  }
  fprintf(f, "  default:\n");
  fprintf(f,
          "    fprintf(stderr, \"Unknown code address in generation %%u: $%%04X\\n\", "
          "s_active_generation, s_pc);\n");
  fprintf(f, "    error_handler(s_pc);\n");
  fprintf(
      f,
      "  }\n"
      "  *branchTargetRef = branchTarget;\n"
      "}\n");

  fprintf(f, "\nvoid run_emulated(unsigned run_cycles) {\n");
  fprintf(f, "  bool branchTarget = true;\n");
  fprintf(f, "  s_remaining_cycles += (int)run_cycles;\n");
  fprintf(f, "  while (s_remaining_cycles > 0) run_generation(&branchTarget);\n");
  fprintf(f, "}\n");
}

void SimpleCGenerationPlan::emit(FILE *f, FILE *semanticReport, bool localValidityShadow) {
  const std::vector<Disas *> &states = states_;
  if (states.empty())
    throw std::runtime_error("--generation-aware requires at least one materialized state");
  Disas &base = *states.front();

  const std::set<uint16_t> &dynamicOperands = dynamicOperands_;
  const std::set<uint16_t> &localOpcodeSites = localOpcodeSites_;
  const std::vector<size_t> &representativeStates = representativeStates_;
  ValidityMetadata metadata = buildValidityMetadata();
  const auto &generationResumePCs = metadata.resumePCs;
  Disas::SimpleCGenerationContext generationContext;
  generationContext.dynamicOperands = dynamicOperands;
  generationContext.resumePCs = generationResumePCs;
  generationContext.opcodeSiteAddresses = localOpcodeSites;
  generationContext.opcodeSites = opcodeSites_;

  std::optional<semantic_body::Inventory> shadowInventory;
  if (localValidityShadow)
    shadowInventory.emplace(
        SemanticInventoryBuilder::build(
            states_, representativeStates_, generationResumePCs, initialAddress_, initialBytes_));
  base.printSimpleCPrologue(f, true, localValidityShadow);
  if (shadowInventory)
    emitLocalValidityShadow(f, *shadowInventory);
  emitValidityTables(f, metadata);
  emitRuntimeHelpers(f, metadata);
  BodyInventory bodyInventory = buildBodyInventory(generationContext, generationResumePCs);
  if (semanticReport)
    reportSemanticInventory(semanticReport, metadata, bodyInventory);
  emitDispatch(f, bodyInventory, localValidityShadow);

  base.printSimpleCEpilogue(f);
}

static void emitLocalValidity(FILE *f, const std::vector<LocalValidityUnit> &units) {
  std::vector<std::vector<a2_local_signature_t>> signatures(units.size());
  std::vector<a2_local_unit_t> views;
  views.reserve(units.size());
  for (size_t i = 0; i < units.size(); ++i) {
    for (const auto &signature : units[i].signatures)
      signatures[i].push_back({signature.body, signature.constraints.data(),
                               signature.constraints.size(), signature.complete});
    views.push_back({signatures[i].data(), signatures[i].size()});
  }
  const LocalValidityIndex index = buildLocalValidityIndex(views);
  for (size_t i = 0; i < units.size(); ++i) {
    for (size_t j = 0; j < units[i].signatures.size(); ++j) {
      fprintf(f, "static const a2_local_constraint_t s_local_constraints_%zu_%zu[] = {", i, j);
      for (const auto &constraint : units[i].signatures[j].constraints)
        fprintf(f, "{0x%04x, 0x%02x, true},", constraint.address, constraint.expected);
      fprintf(f, "};\n");
    }
    fprintf(f, "static const a2_local_signature_t s_local_signature_%zu[] = {\n", i);
    for (size_t j = 0; j < units[i].signatures.size(); ++j)
      fprintf(f, "  {%zu, s_local_constraints_%zu_%zu, %zu, true},\n",
              units[i].signatures[j].body, i, j, units[i].signatures[j].constraints.size());
    fprintf(f, "};\n");
  }
  fprintf(f, "static const a2_local_unit_t s_local_units[] = {\n");
  for (size_t i = 0; i < units.size(); ++i)
    fprintf(f, "  {s_local_signature_%zu, %zu},\n", i, units[i].signatures.size());
  fprintf(f, "};\nstatic a2_local_state_t s_local_states[%zu];\n", units.size());
  fprintf(f, "static const a2_local_index_entry_t s_local_addresses[] = {\n");
  for (const auto &entry : index.entries)
    fprintf(f, "  {0x%04x, %zu, %zu},\n", entry.address, entry.first, entry.count);
  fprintf(f, "};\nstatic const size_t s_local_dependents[] = {");
  for (size_t unit : index.dependents)
    fprintf(f, "%zu,", unit);
  fprintf(f, "};\nstatic const a2_local_index_t s_local_index = "
             "{s_local_addresses, %zu, s_local_dependents, %zu};\n",
          index.entries.size(), index.dependents.size());
  fprintf(f,
          "static void local_validity_initialize(void) {\n"
          "  a2_local_initialize(s_local_units, %zu, s_local_states, s_ram);\n"
          "}\n"
          "static void local_validity_write(uint16_t address, uint8_t old_value, "
          "uint8_t new_value) {\n"
          "  a2_local_track_write(&s_local_index, s_local_states, %zu, address, old_value, "
          "new_value);\n"
          "}\n", units.size(), units.size());
}

struct LocalContinuationInventory {
  semantic_body::Inventory inventory;
  std::vector<LocalValidityUnit> units;
  std::map<size_t, size_t> bodyStates;
};

static std::optional<LocalContinuationInventory> buildLocalContinuations(
    const std::vector<Disas *> &states, const semantic_body::Inventory &inventory,
    uint16_t initialAddress, const std::vector<uint8_t> &initialBytes,
    const std::set<uint16_t> &dynamicOperands) {
  std::set<uint16_t> changedPCs;
  for (const auto &[pc, values] : inventory.changedOpcodes) {
    (void)values;
    changedPCs.insert(pc);
  }
  if (changedPCs.empty())
    return std::nullopt;
  std::vector<size_t> allStates(states.size());
  std::iota(allStates.begin(), allStates.end(), 0);
  LocalContinuationInventory result{
      SemanticInventoryBuilder::build(
          states, allStates, changedPCs, initialAddress, initialBytes, &changedPCs, true),
      {}, {}};
  for (auto &candidate : result.inventory.candidates) {
    auto &entries = candidate.entries;
    entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const auto &entry) {
      return result.inventory.bodies.values().at(entry.body).entry.kind !=
             semantic_body::EntryKind::Continuation;
    }), entries.end());
    for (const auto &entry : entries)
      result.bodyStates.emplace(entry.body, candidate.state);
  }
  if (result.bodyStates.empty())
    return std::nullopt;
  result.units = buildLocalValidityUnits(result.inventory, &dynamicOperands);
  return result;
}

struct LocalContinuationEvidence {
  bool complete = true;
  bool lowRAM = true;
  bool compatible = true;
  bool distinguishable = true;
  std::vector<uint8_t> missingOpcodes;
};

static bool matchingOverlappingContext(const semantic_body::BodyDescriptor &a,
                                       const semantic_body::BodyDescriptor &b) {
  if (a.context.languageCard != b.context.languageCard)
    return false;
  for (const auto &x : a.context.bytes)
    for (const auto &y : b.context.bytes)
      if (x.address == y.address && x.kind != y.kind)
        return false;
  return true;
}

static bool isRTSAndSTA(const semantic_body::BodyDescriptor &a,
                        const semantic_body::BodyDescriptor &b) {
  const auto isRTS = [](const auto &body) {
    return body.opcodes.instructions.size() == 1 &&
           body.opcodes.instructions.front().kind == CPUInstKind::RTS;
  };
  const auto isSTA = [](const auto &body) {
    return !body.opcodes.instructions.empty() &&
           body.opcodes.instructions.front().kind == CPUInstKind::STA;
  };
  return (isRTS(a) && isSTA(b)) || (isRTS(b) && isSTA(a));
}

static LocalContinuationEvidence inspectLocalContinuation(
    const LocalValidityUnit &unit, const semantic_body::Inventory &inventory,
    const LocalContinuationInventory &data) {
  LocalContinuationEvidence result;
  std::set<uint8_t> materializedOpcodes;
  const auto &bodies = data.inventory.bodies.values();
  const auto &first = bodies.at(unit.signatures.front().body);
  for (const auto &signature : unit.signatures) {
    result.complete &= signature.complete && !signature.constraints.empty();
    for (const auto &constraint : signature.constraints) {
      result.complete &= constraint.known;
      result.lowRAM &= constraint.address < 0xC000;
    }
    const auto &body = bodies.at(signature.body);
    if (!body.opcodes.instructions.empty())
      materializedOpcodes.insert(body.opcodes.instructions.front().opcode);
    result.compatible &= first.entry.edges == body.entry.edges &&
                         first.entry.misaligned == body.entry.misaligned &&
                         first.context == body.context &&
                         first.opcodes.instructions.size() == body.opcodes.instructions.size();
    if (first.opcodes.instructions.size() == body.opcodes.instructions.size())
      for (size_t i = 0; i < first.opcodes.instructions.size(); ++i)
        result.compatible &= first.opcodes.instructions[i].pc == body.opcodes.instructions[i].pc &&
                             first.opcodes.instructions[i].size == body.opcodes.instructions[i].size;
  }
  for (uint8_t opcode : inventory.changedOpcodes.at(unit.pc))
    if (!materializedOpcodes.count(opcode))
      result.missingOpcodes.push_back(opcode);
  result.complete &= result.missingOpcodes.empty();
  for (size_t i = 0; i < unit.signatures.size(); ++i)
    for (size_t j = i + 1; j < unit.signatures.size(); ++j) {
      const auto &a = unit.signatures[i];
      const auto &b = unit.signatures[j];
      if (a.body == b.body)
        continue;
      bool differs = false;
      for (const auto &x : a.constraints) {
        auto y = std::lower_bound(
            b.constraints.begin(), b.constraints.end(), x.address,
            [](const auto &constraint, uint16_t address) { return constraint.address < address; });
        if (y != b.constraints.end() && y->address == x.address && x.known && y->known &&
            x.expected != y->expected) {
          differs = true;
          break;
        }
      }
      result.distinguishable &= differs;
    }
  return result;
}

static void reportLocalContinuations(FILE *f, const semantic_body::Inventory &inventory,
                                     const std::optional<LocalContinuationInventory> &data,
                                     const std::map<uint16_t, const LocalValidityUnit *> &emitted) {
  using json = nlohmann::json;
  json report{{"version", 1}, {"scope", "local-continuations"}, {"units", json::array()}};
  if (data) {
    const auto &suffixes = data->inventory;
    for (const auto &unit : data->units) {
      const auto evidence = inspectLocalContinuation(unit, inventory, *data);
      const auto selected = emitted.find(unit.blockPC);
      json signatures = json::array();
      for (const auto &signature : unit.signatures) {
        json constraints = json::array();
        for (const auto &constraint : signature.constraints)
          constraints.push_back({{"address", constraint.address},
                                 {"known", constraint.known},
                                 {"value", constraint.expected}});
        const auto &body = suffixes.bodies.values().at(signature.body);
        json instructions = json::array();
        for (const auto &instruction : body.opcodes.instructions)
          instructions.push_back({{"pc", instruction.pc}, {"opcode", instruction.opcode},
                                  {"size", instruction.size}});
        signatures.push_back({{"body", signature.body}, {"complete", signature.complete},
                              {"constraints", std::move(constraints)},
                              {"instructions", std::move(instructions)},
                              {"baseCycles", body.entry.baseCycles}});
      }
      report["units"].push_back({{"pc", unit.pc}, {"blockPC", unit.blockPC},
                                 {"languageCard", unit.languageCard},
                                 {"complete", evidence.complete}, {"lowRAM", evidence.lowRAM},
                                 {"compatibleLayout", evidence.compatible},
                                 {"distinguishable", evidence.distinguishable},
                                 {"emitted", selected != emitted.end() &&
                                                 selected->second == &unit},
                                 {"unmaterializedOpcodes", evidence.missingOpcodes},
                                 {"signatures", std::move(signatures)}});
    }
  }
  const std::string output = report.dump(2) + "\n";
  if (fwrite(output.data(), 1, output.size(), f) != output.size() || ferror(f))
    throw std::runtime_error("failed to write local continuation inventory");
}

void SimpleCGenerationPlan::emitLocal(FILE *f, bool disk2ROM, bool inputROM, FILE *semanticReport) {
  const auto inventory = SemanticInventoryBuilder::build(
      states_, representativeStates_, {}, initialAddress_, initialBytes_);
  auto continuations = buildLocalContinuations(
      states_, inventory, initialAddress_, initialBytes_, dynamicOperands_);
  Disas &base = *states_.at(representativeStates_.front());
  std::set<uint16_t> unsupported;
  std::set<uint16_t> baseMismatch;
  std::set<uint16_t> needsValidity;
  std::set<uint16_t> entries;
  for (const Disas *state : states_) {
    for (const auto &[address, block] : state->asmBlocks_) {
      if (!state->canDecodeCode((uint16_t)address))
        continue;
      const uint16_t entry = (uint16_t)address;
      entries.insert(entry);
      const auto baseBlock = base.asmBlocks_.find(address);
      if (baseBlock == base.asmBlocks_.end() || baseBlock->second.size() != block.size())
        baseMismatch.insert(entry);
      const auto supportedROMByte = [&](uint16_t byte) {
        return (disk2ROM && byte >= 0xC600 && byte <= 0xC6FF) ||
            (inputROM && byte >= initialAddress_);
      };
      if (entry >= 0xC000 && !supportedROMByte(entry)) {
        unsupported.insert(entry);
        fprintf(stderr, "Unsupported ROM entry at $%04X\n", entry);
      }
      for (const auto &[pc, inst] : block.instructions(state)) {
        for (unsigned offset = 0; offset < inst.size; ++offset) {
          const uint16_t byte = (uint16_t)(pc + offset);
          if (inventory.changedOpcodes.count(byte) &&
              (offset == 0 || !dynamicOperands_.count(pc)))
            needsValidity.insert(entry);
          if (entry >= 0xC000 && !supportedROMByte(byte)) {
            fprintf(stderr, "Unsupported ROM byte at $%04X\n", byte);
            unsupported.insert(entry);
          }
        }
        if (entry >= 0xC000) {
          auto observed = state->observedCode_.find(pc);
          if (observed != state->observedCode_.end())
            for (unsigned offset = 0; offset < inst.size; ++offset)
              if (observed->second.d[offset] != state->peek((uint16_t)(pc + offset))) {
                fprintf(stderr, "Unsupported peek() mismatch $%04X : observed $%02X, peek() $%02X\n",
                        (uint16_t)(pc + offset), observed->second.d[offset],
                        state->peek((uint16_t)(pc + offset)));
                unsupported.insert(entry);
              }
        }
      }
    }
  }

  for (uint16_t entry : baseMismatch)
    if (!needsValidity.count(entry)) {
      unsupported.insert(entry);
      fprintf(stderr, "Unsupported base mismatch at $%04X\n", entry);
    }

  std::vector<LocalValidityUnit> candidates;
  std::map<uint16_t, std::map<size_t, size_t>> bodyStates;
  std::optional<semantic_body::Inventory> localInventory;
  std::set<std::pair<size_t, uint16_t>> filteredUnexecutedEntries;
  std::set<uint16_t> filteredBaseEntries;
  if (!needsValidity.empty()) {
    std::vector<size_t> allStates(states_.size());
    std::iota(allStates.begin(), allStates.end(), 0);
    localInventory.emplace(SemanticInventoryBuilder::build(
        states_, allStates, {}, initialAddress_, initialBytes_, &needsValidity));
    candidates = buildLocalValidityUnits(
        *localInventory, &dynamicOperands_, &filteredUnexecutedEntries);
    std::set<uint16_t> filteredUnexecutedPCs;
    for (const auto &[state, entry] : filteredUnexecutedEntries) {
      (void)state;
      filteredUnexecutedPCs.insert(entry);
    }
    for (uint16_t entry : filteredUnexecutedPCs)
      fprintf(stderr,
              "Filtered unexecuted body at $%04X because a supported entry opcode was observed "
              "instead\n",
              entry);
    const size_t baseStateIndex = representativeStates_.front();
    for (const auto &[state, entry] : filteredUnexecutedEntries)
      if (state == baseStateIndex)
        filteredBaseEntries.insert(entry);
    for (const auto &candidate : localInventory->candidates)
      for (const auto &entry : candidate.entries) {
        const auto &body = localInventory->bodies.values().at(entry.body);
        if (filteredUnexecutedEntries.count({candidate.state, body.entry.pc}))
          continue;
        bodyStates[body.entry.pc].emplace(entry.body, candidate.state);
      }
  }
  const std::set<uint16_t> originalBaseMismatch = std::move(baseMismatch);
  for (uint16_t entry : originalBaseMismatch) {
    if (!needsValidity.count(entry)) {
      baseMismatch.insert(entry);
      continue;
    }
    size_t referenceState = representativeStates_.front();
    if (filteredUnexecutedEntries.count({referenceState, entry})) {
      const auto found = bodyStates.find(entry);
      if (found == bodyStates.end() || found->second.empty()) {
        baseMismatch.insert(entry);
        continue;
      }
      referenceState = found->second.begin()->second;
    }
    const auto referenceBlock = states_.at(referenceState)->asmBlocks_.find(entry);
    bool mismatch = referenceBlock == states_.at(referenceState)->asmBlocks_.end();
    for (size_t stateIndex = 0; !mismatch && stateIndex < states_.size(); ++stateIndex) {
      if (filteredUnexecutedEntries.count({stateIndex, entry}))
        continue;
      const auto block = states_[stateIndex]->asmBlocks_.find(entry);
      mismatch = block == states_[stateIndex]->asmBlocks_.end() ||
          block->second.size() != referenceBlock->second.size();
    }
    if (mismatch)
      baseMismatch.insert(entry);
  }
  std::map<uint16_t, std::vector<const LocalValidityUnit *>> unitsByPC;
  for (const auto &unit : candidates)
    unitsByPC[unit.pc].push_back(&unit);
  std::map<uint16_t, LocalValidityUnit> eligible;
  for (uint16_t entry : needsValidity) {
    if (unsupported.count(entry)) {
      fprintf(stderr, "Unsupported validity at $%04X\n", entry);
      continue;
    }
    const auto found = unitsByPC.find(entry);
    if (found == unitsByPC.end() || found->second.size() != 1 ||
        found->second.front()->signatures.empty() ||
        found->second.front()->signatures.size() > 2) {
      unsupported.insert(entry);
      fprintf(stderr, "Unsupported size or signature count at $%04X\n", entry);
      continue;
    }
    const auto &unit = *found->second.front();
    const bool multiple = unit.signatures.size() == 2;
    if ((!multiple && baseMismatch.count(entry)) ||
        (multiple && unit.signatures[0].body == unit.signatures[1].body) ||
        std::any_of(unit.signatures.begin(), unit.signatures.end(), [](const auto &signature) {
          return !signature.complete || signature.constraints.empty() ||
              std::any_of(signature.constraints.begin(), signature.constraints.end(),
                          [](const auto &c) { return !c.known || c.address >= 0xC000; });
        })) {
      fprintf(stderr, "Unsupported incomplete or unknown signature at $%04X : multiple=%d, signatures size = %ld, baseMismatch=%ld\n", entry, multiple, unit.signatures.size(), baseMismatch.count(entry));
      unsupported.insert(entry);
      continue;
    }
    if (multiple) {
      const auto &a = localInventory->bodies.values().at(unit.signatures[0].body);
      const auto &b = localInventory->bodies.values().at(unit.signatures[1].body);
      if (a.entry.misaligned || b.entry.misaligned ||
          a.context.languageCard != b.context.languageCard) {
        fprintf(stderr, "Unsupported misaligned or language card mismatch at $%04X\n", entry);
        unsupported.insert(entry);
        continue;
      }
      bool sameLayout = a.entry.edges == b.entry.edges &&
                        a.opcodes.instructions.size() == b.opcodes.instructions.size();
      if (sameLayout)
        for (size_t i = 0; i < a.opcodes.instructions.size(); ++i)
          sameLayout &= a.opcodes.instructions[i].pc == b.opcodes.instructions[i].pc &&
                        a.opcodes.instructions[i].size == b.opcodes.instructions[i].size;
      if (sameLayout && !(a.context == b.context)) {
        fprintf(stderr, "Unsupported same layout with different context at $%04X\n", entry);
        unsupported.insert(entry);
        continue;
      }
      if (!sameLayout) {
        std::map<uint16_t, std::set<uint8_t>> materialized;
        for (const auto *body : {&a, &b})
          for (const auto &inst : body->opcodes.instructions)
            materialized[inst.pc].insert(inst.opcode);
        bool complete = matchingOverlappingContext(a, b);
        for (const auto &[pc, opcodes] : materialized) {
          const auto found = inventory.changedOpcodes.find(pc);
          if (found != inventory.changedOpcodes.end())
            for (uint8_t opcode : found->second)
              if (!opcodes.count(opcode))
                complete &= isUnexecutedOpcodeAlternative(inventory, pc, opcode, opcodes);
        }
        if (!isRTSAndSTA(a, b) || !complete) {
          fprintf(stderr, "Unsupported non-RTS/STA or incomplete layout at $%04X\n", entry);
          unsupported.insert(entry);
          continue;
        }
      }
    }
    for (const auto &signature : unit.signatures) {
      const auto bodyState = bodyStates.at(entry).at(signature.body);
      const Disas &state = *states_.at(bodyState);
      const auto &block = state.asmBlocks_.at(entry);
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block.instructions(&state))
        instructions.push_back(instruction);
      std::set<uint16_t> suffix;
      for (size_t i = instructions.size(); i-- > 0;) {
        const auto &[pc, inst] = instructions[i];
        if (instructionWritesMemory(inst) && !suffix.empty() &&
            (dynamicOperands_.count(pc) || memoryWriteMayHitSuffix(inst, suffix))) {
          fprintf(stderr, "Unsupported memory write to suffix at $%04X\n", entry);
          unsupported.insert(entry);
        }
        for (unsigned offset = 0; offset < inst.size; ++offset) {
          const uint16_t address = (uint16_t)(pc + offset);
          if (std::any_of(signature.constraints.begin(), signature.constraints.end(),
                          [address](const auto &c) { return c.address == address; }))
            suffix.insert(address);
        }
      }
    }
    if (!unsupported.count(entry))
      eligible.emplace(entry, unit);
  }

  std::map<uint16_t, const LocalValidityUnit *> continuationEntries;
  if (continuations) {
    std::map<uint16_t, std::vector<const LocalValidityUnit *>> byBlock;
    for (const auto &unit : continuations->units)
      byBlock[unit.blockPC].push_back(&unit);
    for (const auto &[entry, units] : byBlock) {
      if (!unsupported.count(entry) || entry >= 0xC000 || units.size() != 1) {
        fprintf(stderr, "Unsupported continuation block at $%04X\n", entry);
        continue;
      }
      const auto &unit = *units.front();
      const auto evidence = inspectLocalContinuation(unit, inventory, *continuations);
      if (!evidence.complete || !evidence.lowRAM || !evidence.distinguishable ||
          unit.signatures.size() != 2 ||
          unit.signatures[0].body == unit.signatures[1].body)
        continue;
      const auto &bodies = continuations->inventory.bodies.values();
      const auto &firstBody = bodies.at(unit.signatures[0].body);
      const auto &secondBody = bodies.at(unit.signatures[1].body);
      if (firstBody.entry.misaligned || secondBody.entry.misaligned ||
          !matchingOverlappingContext(firstBody, secondBody) ||
          (!evidence.compatible && !isRTSAndSTA(firstBody, secondBody)))
        continue;
      const auto baseIt = base.asmBlocks_.find(entry);
      if (baseIt == base.asmBlocks_.end() || baseIt->second.misaligned() ||
          baseIt->second.invalid())
        continue;
      std::vector<std::pair<uint16_t, CPUInst>> baseInstructions;
      for (const auto &instruction : baseIt->second.instructions(&base))
        baseInstructions.push_back(instruction);
      auto split = std::find_if(baseInstructions.begin(), baseInstructions.end(),
                                [&](const auto &instruction) { return instruction.first == unit.pc; });
      if (split == baseInstructions.begin() || split == baseInstructions.end())
        continue;
      const size_t splitIndex = static_cast<size_t>(split - baseInstructions.begin());
      bool safe = true;
      for (size_t i = 0; i < splitIndex; ++i) {
        const auto &[pc, inst] = baseInstructions[i];
        safe &= !inst.isInvalid() && simpleCInstFallsThrough(inst);
        for (unsigned offset = 0; offset < inst.size; ++offset)
          if ((offset == 0 || !dynamicOperands_.count(pc)) &&
              inventory.changedOpcodes.count(static_cast<uint16_t>(pc + offset)))
            safe = false;
      }
      for (const Disas *state : states_) {
        const auto it = state->asmBlocks_.find(entry);
        if (it == state->asmBlocks_.end() || it->second.misaligned() || it->second.invalid()) {
          safe = false;
          break;
        }
        std::vector<std::pair<uint16_t, CPUInst>> instructions;
        for (const auto &instruction : it->second.instructions(state))
          instructions.push_back(instruction);
        if (instructions.size() <= splitIndex || instructions[splitIndex].first != unit.pc) {
          safe = false;
          break;
        }
        for (size_t i = 0; i < splitIndex; ++i) {
          const auto &[pc, inst] = instructions[i];
          const auto &[basePC, baseInst] = baseInstructions[i];
          if (pc != basePC || inst.kind != baseInst.kind || inst.addrMode != baseInst.addrMode ||
              inst.size != baseInst.size ||
              (!dynamicOperands_.count(pc) && inst.operand != baseInst.operand))
            safe = false;
        }
        std::set<uint16_t> suffix;
        for (size_t i = instructions.size(); i-- > 0;) {
          const auto &[pc, inst] = instructions[i];
          if (instructionWritesMemory(inst) && !suffix.empty() &&
              (dynamicOperands_.count(pc) || memoryWriteMayHitSuffix(inst, suffix)))
            safe = false;
          for (unsigned offset = 0; offset < inst.size; ++offset) {
            if (pc == unit.pc && offset == 0)
              continue;
            if (offset && dynamicOperands_.count(pc))
              continue;
            suffix.insert(static_cast<uint16_t>(pc + offset));
          }
          // Prefix writes to the selected suffix are checked at the split;
          // writes to later prefix instructions still need this safety check.
          if (i == splitIndex)
            suffix.clear();
        }
      }
      if (safe) {
        continuationEntries.emplace(entry, &unit);
        unsupported.erase(entry);
        fprintf(stderr, "Removed unsupported continuation at $%04X\n", entry);
      }
    }
  }

  std::vector<LocalValidityUnit> trackedUnits;
  std::map<uint16_t, size_t> trackedEntries;
  for (const auto &[entry, unit] : eligible) {
    trackedEntries.emplace(entry, trackedUnits.size());
    trackedUnits.push_back(unit);
  }
  std::map<uint16_t, size_t> continuationUnitIDs;
  for (const auto &[entry, unit] : continuationEntries) {
    continuationUnitIDs.emplace(entry, trackedUnits.size());
    trackedUnits.push_back(*unit);
  }

  if (semanticReport)
    reportLocalContinuations(semanticReport, inventory, continuations, continuationEntries);
  base.printSimpleCPrologue(f, false, false, disk2ROM, !trackedUnits.empty());
  if (!trackedUnits.empty())
    emitLocalValidity(f, trackedUnits);
  fprintf(f, "\nvoid run_emulated(unsigned run_cycles) {\n"
             "  bool branchTarget = true;\n"
             "  s_remaining_cycles += (int)run_cycles;\n"
             "  while (s_remaining_cycles > 0) {\n"
             "    uint16_t tmp16;\n"
             "    uint8_t tmp;\n"
             "    switch (s_pc) {\n");
  SimpleCWriter writer(f);
  for (uint16_t entry : entries) {
    if (unsupported.count(entry)) {
      fprintf(f, "    case 0x%04x:\n"
                 "      fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", s_pc);\n"
                 "      error_handler(s_pc);\n"
                 "      return;\n", entry);
      continue;
    }
    const auto continuation = continuationEntries.find(entry);
    if (continuation != continuationEntries.end()) {
      const auto &unit = *continuation->second;
      const auto &block = base.asmBlocks_.at(entry);
      const size_t unitID = continuationUnitIDs.at(entry);
      unsigned suffixCycles = 0;
      bool inSuffix = false;
      for (const auto &[pc, inst] : block.instructions(&base)) {
        if (pc == unit.pc)
          inSuffix = true;
        if (inSuffix)
          suffixCycles += cpuInstCycles(inst.kind, inst.addrMode);
      }
      fprintf(f, "    case 0x%04x: { // [$%04X..$%04X] %4u bytes\n"
                 "      CYCLES(0x%04x, %u);\n",
              entry, entry, block.endAddr() - 1, block.size(), entry, block.baseCycles(&base));
      for (const auto &[pc, inst] : block.instructions(&base)) {
        if (pc == unit.pc)
          break;
        base.printSimpleCInst(&writer, pc, inst,
                              dynamicOperands_.count(pc) || base.languageCard_ ||
                                  (base.runData_ && base.runData_->firstInstructions),
                              nullptr, &dynamicOperands_);
      }
      fprintf(f,
              "      a2_local_match_t match = a2_local_resolve("
              "&s_local_units[%zu], &s_local_states[%zu], s_ram);\n"
              "      if (match.kind != A2_LOCAL_MATCH) {\n"
              "        s_cycles -= %u; s_remaining_cycles += %u;\n"
              "        s_pc = 0x%04x;\n"
              "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
              "        error_handler(s_pc);\n"
              "        return;\n"
              "      }\n"
              "      switch (match.body) {\n", unitID, unitID, suffixCycles, suffixCycles, unit.pc);
      for (const auto &signature : unit.signatures) {
        Disas &state = *states_.at(continuations->bodyStates.at(signature.body));
        const auto &sourceBlock = state.asmBlocks_.at(entry);
        fprintf(f, "      case %zu:\n", signature.body);
        const unsigned selectedCycles =
            continuations->inventory.bodies.values().at(signature.body).entry.baseCycles;
        if (selectedCycles > suffixCycles)
          fprintf(f, "      s_cycles += %u; s_remaining_cycles -= %u;\n",
                  selectedCycles - suffixCycles, selectedCycles - suffixCycles);
        else if (selectedCycles < suffixCycles)
          fprintf(f, "      s_cycles -= %u; s_remaining_cycles += %u;\n",
                  suffixCycles - selectedCycles, suffixCycles - selectedCycles);
        bool emitting = false;
        bool fall = false;
        for (const auto &[pc, inst] : sourceBlock.instructions(&state)) {
          if (pc == unit.pc)
            emitting = true;
          if (emitting)
            fall = state.printSimpleCInst(
                &writer, pc, inst, dynamicOperands_.count(pc) || state.languageCard_ ||
                                       (state.runData_ && state.runData_->firstInstructions),
                nullptr, &dynamicOperands_);
        }
        if (fall) {
          const AsmBlock *fallBlock = sourceBlock.getFallBlock();
          assert(fallBlock && "continuation must have a fall-through block");
          fprintf(f, "      s_pc = 0x%04x;\n      break;\n", fallBlock->addr());
        }
      }
      fprintf(f, "      default:\n"
                 "        fprintf(stderr, \"Invalid local body at $%%04X\\n\", s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        return;\n"
                 "      }\n"
                 "      break;\n"
                 "    }\n");
      continue;
    }
    const auto unit = trackedEntries.find(entry);
    if (unit != trackedEntries.end() &&
        (trackedUnits[unit->second].signatures.size() == 2 ||
         filteredBaseEntries.count(entry))) {
      fprintf(f, "    case 0x%04x: {\n"
                 "      a2_local_match_t match = a2_local_resolve("
                 "&s_local_units[%zu], &s_local_states[%zu], s_ram);\n"
                 "      if (match.kind != A2_LOCAL_MATCH) {\n"
                 "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        return;\n"
                 "      }\n"
                 "      switch (match.body) {\n", entry, unit->second, unit->second);
      for (const auto &signature : trackedUnits[unit->second].signatures) {
        Disas &state = *states_.at(bodyStates.at(entry).at(signature.body));
        state.printSimpleCRange(&writer, state.asmBlocks_.at(entry), nullptr, nullptr,
                                &dynamicOperands_, std::nullopt, signature.body);
      }
      fprintf(f, "      default:\n"
                 "        fprintf(stderr, \"Invalid local body at $%%04X\\n\", s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        return;\n"
                 "      }\n"
                 "      break;\n"
                 "    }\n");
    } else {
      const auto it = base.asmBlocks_.find(entry);
      if (it == base.asmBlocks_.end())
        throw std::runtime_error("local generation entry is missing its initial block");
      base.printSimpleCRange(&writer, it->second, nullptr, nullptr, &dynamicOperands_,
                             unit == trackedEntries.end() ? std::nullopt
                                                          : std::optional<size_t>(unit->second));
    }
  }
  fprintf(f, "    default:\n"
             "      fprintf(stderr, \"Unknown code address: $%%04X\\n\", s_pc);\n"
             "      error_handler(s_pc);\n"
             "      return;\n"
             "    }\n"
             "  }\n"
             "}\n");
  base.printSimpleCEpilogue(f);
}

void Disas::printSimpleCRange(
    SimpleCWriter *f,
    const AsmBlock &block,
    const AsmBlock * /*nextBlock*/,
    const SimpleCGenerationContext *generation,
    const std::set<uint16_t> *localDynamicOperands,
    std::optional<size_t> localUnit,
    std::optional<size_t> localBodyCase) {
  if (block.misaligned())
    fprintf(f, "    // WARNING: misaligned block\n");
  if (localBodyCase)
    fprintf(f, "      case %zu: // [$%04X..$%04X] %4u bytes\n",
            *localBodyCase, block.addr(), block.endAddr() - 1, block.size());
  else
    fprintf(f, "    case 0x%04x: // [$%04X..$%04X] %4u bytes\n",
            block.addr(), block.addr(), block.endAddr() - 1, block.size());
  if (generation)
    printGenerationCheck(f, (uint16_t)block.addr(), 0);
  if (localUnit)
    fprintf(f,
            "      if (a2_local_resolve(&s_local_units[%zu], &s_local_states[%zu], s_ram).kind "
            "!= A2_LOCAL_MATCH) {\n"
            "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
            "        error_handler(s_pc);\n"
            "        return;\n"
            "      }\n", *localUnit, *localUnit);
  fprintf(f, "      CYCLES(0x%04x, %u);\n", block.addr(), block.baseCycles(this));

  std::vector<std::pair<uint16_t, CPUInst>> instructions;
  for (const auto &instruction : block.instructions(this))
    instructions.push_back(instruction);
  const std::set<uint16_t> transitionBoundaries =
      generation
          ? generationTransitionBoundaries(*this,
                                           instructions,
                                           generation->dynamicOperands,
                                           generation->opcodeSiteAddresses)
          : std::set<uint16_t>{};
  auto emitInstructions = [&](size_t first, unsigned remainingCycles) {
    bool fall = false;
    size_t index = first;
    for (auto it = instructions.begin() + first; it != instructions.end(); ++it, ++index) {
      const auto [addr, inst] = *it;
      unsigned instCycles = generation && !inst.isInvalid()
                               ? cpuInstCycles(inst.kind, inst.addrMode)
                               : 0;
      if (generation && index > first && transitionBoundaries.count(addr)) {
        const auto [writePC, writeInst] = instructions[index - 1];
        const bool afterSingleWrite = instructionHasSingleMemoryWrite(writeInst);
        printGenerationCheck(f, addr, remainingCycles, afterSingleWrite, writePC);
      }
      if (generation && instructionHasSingleMemoryWrite(inst) &&
          index + 1 < instructions.size() &&
          transitionBoundaries.count(instructions[index + 1].first)) {
        fprintf(f,
                "      s_generation_write_event_valid = false;\n"
                "      s_generation_write_origin = 0x%04x;\n",
                addr);
      }
      const SimpleCOpcodeSite *opcodeSite = nullptr;
      if (generation) {
        auto site = generation->opcodeSites.find(addr);
        if (site != generation->opcodeSites.end())
          opcodeSite = &site->second;
      }
      if (opcodeSite) {
        const auto &site = *opcodeSite;
        const unsigned firstSize = site.variants.front().instruction.size;
        const bool sameSize = std::all_of(
            site.variants.begin(), site.variants.end(), [firstSize](const auto &variant) {
              return variant.instruction.size == firstSize;
            });
        const bool allFallThrough = std::all_of(
            site.variants.begin(), site.variants.end(), [](const auto &variant) {
              return simpleCInstFallsThrough(variant.instruction);
            });
        const bool siteBoundary = !sameSize || !allFallThrough;
        fprintf(f, "      switch (s_generation_opcode_site_states[%zu]) {\n", site.id);
        for (size_t variantIndex = 0; variantIndex < site.variants.size(); ++variantIndex) {
          const auto &variant = site.variants[variantIndex];
          const bool variantFallsThrough = simpleCInstFallsThrough(variant.instruction);
          fprintf(f, "      case %zu:\n", variantIndex);
          const int cycleDelta = static_cast<int>(variant.cycles) -
                                static_cast<int>(instCycles);
          if (cycleDelta > 0)
            fprintf(
                f,
                "        s_cycles += %d; s_remaining_cycles -= %d;\n",
                cycleDelta,
                cycleDelta);
          else if (cycleDelta < 0)
            fprintf(
                f,
                "        s_cycles -= %d; s_remaining_cycles += %d;\n",
                -cycleDelta,
                -cycleDelta);
          const bool dynamicOperand =
              generation->dynamicOperands.count(addr) || languageCard_ ||
              (runData_ && runData_->firstInstructions);
          const bool emittedFallThrough =
              variant.source->printSimpleCInst(
                  f, addr, variant.instruction, dynamicOperand, generation);
          assert(emittedFallThrough == variantFallsThrough);
          if (variantFallsThrough && siteBoundary)
            fprintf(
                f,
                "        s_pc = 0x%04x;\n",
                static_cast<uint16_t>(addr + variant.instruction.size));
          if (variantFallsThrough)
            fprintf(f, "        break;\n");
        }
        fprintf(
            f,
            "      default:\n"
            "        fprintf(stderr, \"Unknown generation instruction at $%%04X\\n\", "
            "0x%04x);\n"
            "        error_handler(0x%04x);\n"
            "        return;\n"
            "      }\n",
            addr,
            addr);
        if (siteBoundary) {
          const unsigned suffixCycles = remainingCycles - instCycles;
          if (suffixCycles)
            fprintf(
                f,
                "      s_cycles -= %u; s_remaining_cycles += %u;\n",
                suffixCycles,
                suffixCycles);
          fprintf(f, "      *branchTargetRef = branchTarget;\n      return;\n");
          fall = false;
          break;
        }
        fall = true;
      } else {
        fall = printSimpleCInst(
            f,
            addr,
            inst,
            (generation && generation->dynamicOperands.count(addr)) ||
                (localDynamicOperands && localDynamicOperands->count(addr)) ||
                languageCard_ || (runData_ && runData_->firstInstructions),
            generation,
            localDynamicOperands);
      }
      remainingCycles -= instCycles;
    }

    if (fall) {
      const AsmBlock *fallBlock = block.getFallBlock();
      assert(fallBlock && "we fell, so there must be a fall block");
      fprintf(f, "      s_pc = 0x%04x;\n", fallBlock->addr());
      fprintf(f, "      break;\n");
    }
  };
  emitInstructions(0, generation ? block.baseCycles(this) : 0);

  if (!generation)
    return;

  unsigned suffixCycles = block.baseCycles(this);
  for (size_t i = 0; i < instructions.size(); ++i) {
    const auto [addr, inst] = instructions[i];
    if (i != 0 && generation->resumePCs.count(addr) && !cfindAsmBlockAt(addr)) {
      fprintf(f, "    case 0x%04x: // resume inside block $%04X\n", addr, block.addr());
      printGenerationCheck(f, addr, 0);
      fprintf(f, "      s_cycles += %u;\n", suffixCycles);
      fprintf(f, "      s_remaining_cycles -= %u;\n", suffixCycles);
      emitInstructions(i, suffixCycles);
    }
    if (!inst.isInvalid())
      suffixCycles -= cpuInstCycles(inst.kind, inst.addrMode);
  }
}

bool Disas::printSimpleCInst(
    SimpleCWriter *f,
    uint16_t pc,
    CPUInst inst,
    bool dynamicOperand,
    const SimpleCGenerationContext *generation,
    const std::set<uint16_t> *localDynamicOperands) {
  bool fall = true;
  scSelfModOperand_ = false;
  scDynamicOperand_ = dynamicOperand;
  scPC_ = pc;

  if ((generation && generation->dynamicOperands.count(pc)) ||
      (localDynamicOperands && localDynamicOperands->count(pc))) {
    fprintf(f, "      // WARNING: operand self modification.\n");
    scSelfModOperand_ = true;
  }

  if (selfModifers_.count(pc))
    fprintf(f, "      // WARNING: performs self modification.\n");

  if (observedOperandChanged(pc)) {
    fprintf(f, "      // WARNING: operand self modification.\n");
    scSelfModOperand_ = true;
  }
  for (unsigned i = 0, e = inst.size; i != e; ++i) {
    if (!checkSelfModified((uint16_t)(pc + i)))
      continue;
    if (i == 0) {
      fprintf(f, "      // WARNING: opcode self modification.\n");
    } else {
      if (!scSelfModOperand_)
        fprintf(f, "      // WARNING: operand self modification.\n");
      scSelfModOperand_ = true;
      break;
    }
  }

  fprintf(f, "      /* $%04X %s */ ", pc, cpuInstName(inst.kind));
  switch (inst.kind) {
  case CPUInstKind::ADC:
    fprintf(
        f,
        "tmp = %s, s_a = "
        "s_status & STATUS_D"
        " ? adc_decimal(s_a, tmp)"
        " : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);",
        simpleCRead(inst).c_str());
    break;
  case CPUInstKind::SBC:
    fprintf(
        f,
        "tmp = %s, s_a = "
        "s_status & STATUS_D"
        " ? sbc_decimal(s_a, tmp)"
        " : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);",
        simpleCRead(inst).c_str());
    break;
  case CPUInstKind::AND:
    fprintf(f, "s_a = update_nz(s_a & %s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::ORA:
    fprintf(f, "s_a = update_nz(s_a | %s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::EOR:
    fprintf(f, "s_a = update_nz(s_a ^ %s);", simpleCRead(inst).c_str());
    break;
  // cpuInstCycles() gives the base (not-taken) branch cost, already charged by
  // the CYCLES() call at the top of this block. The extra +1 a taken branch
  // costs belongs only on the taken path, so it is folded directly into the
  // taken arm of the ternary that already decides s_pc -- a compile-time
  // constant added where the branch outcome is already being tested, not a
  // new runtime test. This mirrors BR_COND in lib/cpuemu/emu6502.cpp, which
  // adds its +1 only when the branch actually takes.
  case CPUInstKind::BCC:
    fprintf(
        f,
        "s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BCS:
    fprintf(
        f,
        "s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BEQ:
    fprintf(
        f,
        "s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BNE:
    fprintf(
        f,
        "s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BMI:
    fprintf(
        f,
        "s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BPL:
    fprintf(
        f,
        "s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BVC:
    fprintf(
        f,
        "s_pc = !(s_status & STATUS_V) ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BVS:
    fprintf(
        f,
        "s_pc = s_status & STATUS_V ? (s_cycles++, s_remaining_cycles--, %s) : 0x%04x;\n",
        simpleCAddr(inst).c_str(),
        pc + 2);
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::BIT:
    fprintf(
        f,
        "tmp = %s, "
        "s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);",
        simpleCRead(inst).c_str());
    break;
  case CPUInstKind::BRK:
    fprintf(
        f,
        R"(fprintf(stderr, "Warning: BRK at $%%04X\n", 0x%04x);)"
        "\n",
        pc);
    fprintf(f, "%21s push16(0x%04x);\n", "", (uint16_t)(pc + 2));
    fprintf(f, "%21s push8(s_status | STATUS_B);\n", "");
    if (languageCard_)
      fprintf(f, "%21s s_pc = peek16(0xfffe);\n", "");
    else
      fprintf(f, "%21s s_pc = 0x%04x;\n", "", peek16(A2_IRQ_VEC));
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;

  case CPUInstKind::CLC:
    fprintf(f, "s_status &= ~STATUS_C;");
    break;
  case CPUInstKind::CLD:
    fprintf(f, "s_status &= ~STATUS_D;");
    break;
  case CPUInstKind::CLI:
    fprintf(f, "s_status &= ~STATUS_I;");
    break;
  case CPUInstKind::CLV:
    fprintf(f, "s_status &= ~STATUS_V;");
    break;
  case CPUInstKind::SEC:
    fprintf(f, "s_status |= STATUS_C;");
    break;
  case CPUInstKind::SED:
    fprintf(f, "s_status |= STATUS_D;");
    break;
  case CPUInstKind::SEI:
    fprintf(f, "s_status |= STATUS_I;");
    break;

  case CPUInstKind::CMP:
    fprintf(f, "update_nz_inv_c(s_a - %s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::CPX:
    fprintf(f, "update_nz_inv_c(s_x - %s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::CPY:
    fprintf(f, "update_nz_inv_c(s_y - %s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::DEC:
    fprintf(
        f,
        "tmp16 = %s, %s(tmp16, update_nz(%s(tmp16) - 1));",
        simpleCAddr(inst).c_str(),
        simpleCWriteOp(inst),
        simpleCReadOp(inst));
    break;
  case CPUInstKind::INC:
    fprintf(
        f,
        "tmp16 = %s, %s(tmp16, update_nz(%s(tmp16) + 1));",
        simpleCAddr(inst).c_str(),
        simpleCWriteOp(inst),
        simpleCReadOp(inst));
    break;
  case CPUInstKind::DEX:
    fprintf(f, "s_x = update_nz(s_x - 1);");
    break;
  case CPUInstKind::DEY:
    fprintf(f, "s_y = update_nz(s_y - 1);");
    break;
  case CPUInstKind::INX:
    fprintf(f, "s_x = update_nz(s_x + 1);");
    break;
  case CPUInstKind::INY:
    fprintf(f, "s_y = update_nz(s_y + 1);");
    break;

  case CPUInstKind::JMP:
    fprintf(f, "s_pc = %s;\n", simpleCAddr(inst).c_str());
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::JSR:
    fprintf(f, "push16(0x%04x), s_pc = %s;\n", pc + 2, simpleCAddr(inst).c_str());
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;

  case CPUInstKind::LDA:
    fprintf(f, "s_a = update_nz(%s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::LDX:
    fprintf(f, "s_x = update_nz(%s);", simpleCRead(inst).c_str());
    break;
  case CPUInstKind::LDY:
    fprintf(f, "s_y = update_nz(%s);", simpleCRead(inst).c_str());
    break;

  case CPUInstKind::ASL:
    if (inst.addrMode == CPUAddrMode::A) {
      fprintf(f, "s_a = update_nzc(s_a << 1);");
    } else {
      fprintf(
          f,
          "tmp16 = %s, %s(tmp16, update_nzc(%s(tmp16) << 1));",
          simpleCAddr(inst).c_str(),
          simpleCWriteOp(inst),
          simpleCReadOp(inst));
    }
    break;
  case CPUInstKind::LSR:
    if (inst.addrMode == CPUAddrMode::A) {
      fprintf(f, "set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);");
    } else {
      fprintf(
          f,
          "tmp16 = %s, tmp = %s(tmp16), set_c_to_bit0(tmp), %s(tmp16, update_nz(tmp >> 1));",
          simpleCAddr(inst).c_str(),
          simpleCReadOp(inst),
          simpleCWriteOp(inst));
    }
    break;
  case CPUInstKind::ROL:
    if (inst.addrMode == CPUAddrMode::A) {
      fprintf(
          f,
          "tmp = s_a, "
          "s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), "
          "set_c_to_bit0(tmp >> 7);");
    } else {
      fprintf(
          f,
          "tmp16 = %s, "
          "tmp = %s(tmp16), "
          "%s(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), "
          "set_c_to_bit0(tmp >> 7);",
          simpleCAddr(inst).c_str(),
          simpleCReadOp(inst),
          simpleCWriteOp(inst));
    }
    break;
  case CPUInstKind::ROR:
    if (inst.addrMode == CPUAddrMode::A) {
      fprintf(
          f,
          "tmp = s_a, "
          "s_a = update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7)), "
          "set_c_to_bit0(tmp);");
    } else {
      fprintf(
          f,
          "tmp16 = %s, "
          "tmp = %s(tmp16), "
          "%s(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), "
          "set_c_to_bit0(tmp);",
          simpleCAddr(inst).c_str(),
          simpleCReadOp(inst),
          simpleCWriteOp(inst));
    }
    break;

  case CPUInstKind::NOP:
    fprintf(f, "(void)0;");
    break;

  case CPUInstKind::PHA:
    fprintf(f, "push8(s_a);");
    break;
  case CPUInstKind::PHP:
    fprintf(f, "push8(s_status | STATUS_B);");
    break;
  case CPUInstKind::PLA:
    fprintf(f, "s_a = update_nz(pop8());");
    break;
  case CPUInstKind::PLP:
    fprintf(f, "s_status = pop8() & ~STATUS_B;");
    break;

  case CPUInstKind::RTI:
    fprintf(f, "s_status = pop8() & ~STATUS_B, s_pc = pop16();\n");
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;
  case CPUInstKind::RTS:
    fprintf(f, "s_pc = pop16() + 1;\n");
    fprintf(f, "      branchTarget = true;\n");
    fprintf(f, "      break;");
    fall = false;
    break;

  case CPUInstKind::STA:
    fprintf(f, "%s(%s, s_a);", simpleCWriteOp(inst), simpleCAddr(inst).c_str());
    break;
  case CPUInstKind::STX:
    fprintf(f, "%s(%s, s_x);", simpleCWriteOp(inst), simpleCAddr(inst).c_str());
    break;
  case CPUInstKind::STY:
    fprintf(f, "%s(%s, s_y);", simpleCWriteOp(inst), simpleCAddr(inst).c_str());
    break;
  case CPUInstKind::TAX:
    fprintf(f, "s_x = update_nz(s_a);");
    break;
  case CPUInstKind::TAY:
    fprintf(f, "s_y = update_nz(s_a);");
    break;
  case CPUInstKind::TSX:
    fprintf(f, "s_x = update_nz(s_sp);");
    break;
  case CPUInstKind::TXA:
    fprintf(f, "s_a = update_nz(s_x);");
    break;
  case CPUInstKind::TXS:
    fprintf(f, "s_sp = s_x;");
    break;
  case CPUInstKind::TYA:
    fprintf(f, "s_a = update_nz(s_y);");
    break;

  case CPUInstKind::INVALID:
    fprintf(f, "fprintf(stderr, \"Warning: INVALID at $%%04X\\n\", 0x%04x);\n", pc);
    fprintf(f, "%21s error_handler(s_pc);\n", "");
    fprintf(f, "      break;");
    fall = false;
    break;
  }
  fprintf(f, "\n");
  return fall;
}

std::string Disas::simpleCRead(CPUInst inst) const {
  switch (inst.addrMode) {
  case CPUAddrMode::A:
  case CPUAddrMode::Imm:
    return simpleCAddr(inst);
  case CPUAddrMode::Rel:
  case CPUAddrMode::Implied:
    abort();

  case CPUAddrMode::Abs:
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
  case CPUAddrMode::Ind:
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    return "peek(" + simpleCAddr(inst) + ")";

  case CPUAddrMode::Zpg:
  case CPUAddrMode::Zpg_X:
  case CPUAddrMode::Zpg_Y:
    return "peek_zpg(" + simpleCAddr(inst) + ")";

  case CPUAddrMode::_last:
  case CPUAddrMode::_invalid:
  default:
    abort();
  }
}

const char *Disas::simpleCReadOp(CPUInst inst) {
  switch (inst.addrMode) {
  case CPUAddrMode::A:
    return "s_a";

  case CPUAddrMode::Imm:
  case CPUAddrMode::Rel:
  case CPUAddrMode::Implied:
    abort();

  case CPUAddrMode::Abs:
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
  case CPUAddrMode::Ind:
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    return "peek";

  case CPUAddrMode::Zpg:
  case CPUAddrMode::Zpg_X:
  case CPUAddrMode::Zpg_Y:
    return "peek_zpg";

  case CPUAddrMode::_last:
  case CPUAddrMode::_invalid:
  default:
    abort();
  }
}

const char *Disas::simpleCWriteOp(CPUInst inst) {
  switch (inst.addrMode) {
  case CPUAddrMode::A:
    return "s_a = ";

  case CPUAddrMode::Imm:
  case CPUAddrMode::Rel:
  case CPUAddrMode::Implied:
    abort();

  case CPUAddrMode::Abs:
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
  case CPUAddrMode::Ind:
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    return "poke";

  case CPUAddrMode::Zpg:
  case CPUAddrMode::Zpg_X:
  case CPUAddrMode::Zpg_Y:
    return "poke_zpg";

  case CPUAddrMode::_last:
  case CPUAddrMode::_invalid:
  default:
    abort();
  }
}

std::string Disas::simpleCAddr(CPUInst inst) const {
  char buf[64];
  const char *read8 = scDynamicOperand_ ? "peek" : "ram_peek";
  const char *read16 = scDynamicOperand_ ? "peek16" : "ram_peek16";
  if (!scSelfModOperand_) {
    switch (inst.addrMode) {
    case CPUAddrMode::A:
      return "s_a";
    case CPUAddrMode::Abs:
      snprintf(buf, sizeof(buf), "0x%04x", inst.operand);
      break;
    case CPUAddrMode::Abs_X:
      snprintf(buf, sizeof(buf), "0x%04x + s_x", inst.operand);
      break;
    case CPUAddrMode::Abs_Y:
      snprintf(buf, sizeof(buf), "0x%04x + s_y", inst.operand);
      break;
    case CPUAddrMode::Imm:
      snprintf(buf, sizeof(buf), "0x%02x", inst.operand);
      break;
    case CPUAddrMode::Implied:
      return "";
    case CPUAddrMode::Ind:
      snprintf(buf, sizeof(buf), "peek16(0x%04x)", inst.operand);
      break;
    case CPUAddrMode::X_Ind:
      snprintf(buf, sizeof(buf), "peek16_zpg(0x%02x + s_x)", inst.operand);
      break;
    case CPUAddrMode::Ind_Y:
      snprintf(buf, sizeof(buf), "peek16_zpg(0x%02x) + s_y", inst.operand);
      break;
    case CPUAddrMode::Rel:
      snprintf(buf, sizeof(buf), "0x%04x", inst.operand);
      break;
    case CPUAddrMode::Zpg:
      snprintf(buf, sizeof(buf), "0x%02x", inst.operand);
      break;
    case CPUAddrMode::Zpg_X:
      snprintf(buf, sizeof(buf), "(uint8_t)(0x%02x + s_x)", inst.operand);
      break;
    case CPUAddrMode::Zpg_Y:
      snprintf(buf, sizeof(buf), "(uint8_t)(0x%02x + s_y)", inst.operand);
      break;
    case CPUAddrMode::_last:
    case CPUAddrMode::_invalid:
    default:
      abort();
    }
  } else {
    switch (inst.addrMode) {
    case CPUAddrMode::A:
      return "s_a";
    case CPUAddrMode::Abs:
      snprintf(buf, sizeof(buf), "%s(0x%04x)", read16, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Abs_X:
      snprintf(buf, sizeof(buf), "%s(0x%04x) + s_x", read16, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Abs_Y:
      snprintf(buf, sizeof(buf), "%s(0x%04x) + s_y", read16, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Imm:
      snprintf(buf, sizeof(buf), "%s(0x%04x)", read8, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Implied:
      return "";
    case CPUAddrMode::Ind:
      snprintf(buf, sizeof(buf), "peek16(%s(0x%04x))", read16, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::X_Ind:
      snprintf(buf, sizeof(buf), "peek16_zpg(%s(0x%04x) + s_x)", read8, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Ind_Y:
      snprintf(buf, sizeof(buf), "peek16_zpg(%s(0x%04x)) + s_y", read8, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Rel:
      snprintf(
          buf,
          sizeof(buf),
          "(uint16_t)(0x%04x + (int8_t)%s(0x%04x))",
          (uint16_t)(scPC_ + 2),
          read8,
          (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Zpg:
      snprintf(buf, sizeof(buf), "%s(0x%04x)", read8, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Zpg_X:
      snprintf(buf, sizeof(buf), "(uint8_t)(%s(0x%04x) + s_x)", read8, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::Zpg_Y:
      snprintf(buf, sizeof(buf), "(uint8_t)(%s(0x%04x) + s_y)", read8, (uint16_t)(scPC_ + 1));
      break;
    case CPUAddrMode::_last:
    case CPUAddrMode::_invalid:
    default:
      abort();
    }
  }
  return buf;
}
