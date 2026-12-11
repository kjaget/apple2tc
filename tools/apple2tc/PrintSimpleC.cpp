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
#include "LocalValidityUnits.h"
#include "SemanticBody.h"
#include "VariantPlan.h"
// #include "SemanticKey.h"
#include "Timing.h"

#include <algorithm>
#include <cstdarg>
#include <cstdlib>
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
using variant_plan::instructionWritesMemory;
using variant_plan::memoryWriteMayHitSuffix;

static bool supportedROMByte(
    bool disk2ROM, bool inputROM, uint16_t initialAddress, uint16_t byte) {
  return (disk2ROM && byte >= 0xC600 && byte <= 0xC6FF) ||
      (inputROM && byte >= initialAddress);
}

static bool blockSizeMismatch(const CompactAsmBlock *baseBlock, const CompactAsmBlock &block) {
  return !baseBlock || baseBlock->size() != block.size();
}

static bool materializesFirstObservation(
    const semantic_body::EntryEvidence &entry, uint16_t instructionPC,
    const ObservedInstruction &observed, const std::set<uint16_t> &dynamicOperands) {
  for (const auto &byte : entry.bytes) {
    if (byte.instructionPC != instructionPC ||
        (byte.byteOffset && dynamicOperands.count(instructionPC)))
      continue;
    if (byte.source == semantic_body::EvidenceSource::Unknown ||
        byte.value != observed.bytes.d[byte.byteOffset])
      return false;
  }
  return true;
}

static bool sameCode(const SimpleCCode &a, const SimpleCCode &b) {
  if (a.size() != b.size())
    return false;
  auto ia = a.begin();
  auto ib = b.begin();
  for (; ia != a.end(); ++ia, ++ib) {
    if (ia->first != ib->first)
      return false;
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

} // namespace

static bool validLocalBlock(const CompactAsmBlock &block, Disas &state, uint16_t entry);
static bool introducedBlockIsStable(
    const Disas &base, const std::vector<Disas *> &states, const Disas &source,
    const CompactAsmBlock &sourceBlock);

void Disas::printSimpleCPrologue(FILE *f, std::optional<bool> disk2ROM, bool localValidity) {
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
    for (uint16_t i = 0; i != len; ++i) {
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
    printSimpleCRange(&writer, block);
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
                        const std::vector<uint8_t> &initialBytes, bool keyed)
      : states_(states), initialAddress_(initialAddress), initialBytes_(initialBytes),
        keyed_(keyed) {
    if (!keyed_)
      buildCandidateInventory();
  }
  void emitLocal(FILE *f, bool disk2ROM, bool inputROM, FILE *semanticReport);

private:
  void buildCandidateInventory();
  void emitKeyed(FILE *f, bool disk2ROM, bool inputROM);

  using Signature = std::vector<std::pair<uint16_t, uint8_t>>;

  std::vector<Disas *> states_;
  uint16_t initialAddress_;
  const std::vector<uint8_t> &initialBytes_;
  std::set<uint16_t> dynamicOperands_;
  std::vector<size_t> representativeStates_;
  bool keyed_;
};

void Disas::printSimpleCLocalValidity(
    FILE *f, const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes, bool disk2ROM, bool inputROM,
    FILE *semanticReport, bool keyed) {
  std::shared_ptr<CompactAsmBlockStore> blockStore;
  for (Disas *state : states)
    if (state->compactAsmBlockStore()) {
      blockStore = state->compactAsmBlockStore();
      break;
    }
  if (!blockStore)
    blockStore = std::make_shared<CompactAsmBlockStore>();
  for (Disas *state : states)
    state->setCompactAsmBlockStore(blockStore);
  for (Disas *state : states)
    state->compactGenerationBlocks();
  SimpleCGenerationPlan(states, initialAddress, initialBytes, keyed).emitLocal(
      f, disk2ROM, inputROM, semanticReport);
}

void SimpleCGenerationPlan::buildCandidateInventory() {
  std::vector<SimpleCCode> stateCode(states_.size());
  std::vector<std::map<uint16_t, uint32_t>> stateBlocks(states_.size());
  const variant_plan::StateCode decodedStateCode =
      variant_plan::collectStateCode(states_);
  for (size_t stateIndex = 0; stateIndex < stateCode.size(); ++stateIndex) {
    const Disas &state = *states_[stateIndex];
    for (auto handle : state.compactBlocks()) {
      const auto &block = state.compactBlock(handle);
      if (state.canDecodeCode(static_cast<uint16_t>(block.addr())))
        stateBlocks[stateIndex].emplace(static_cast<uint16_t>(block.addr()), block.size());
    }
    stateCode[stateIndex] = decodedStateCode[stateIndex];
  }
  dynamicOperands_ = variant_plan::computeDynamicOperands(states_, decodedStateCode);

  std::vector<Signature> signatures(states_.size());
  for (size_t stateIndex = 0; stateIndex < stateCode.size(); ++stateIndex)
    for (const auto &[pc, inst] : stateCode[stateIndex])
      for (unsigned offset = 0; offset < inst.size; ++offset) {
        const uint16_t address = static_cast<uint16_t>(pc + offset);
        if (address >= 0xC000 || (offset && dynamicOperands_.count(pc)))
          continue;
        signatures[stateIndex].emplace_back(address, states_[stateIndex]->peek(address));
      }

  for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex) {
    size_t representative = 0;
    for (; representative < representativeStates_.size(); ++representative) {
      const size_t candidate = representativeStates_[representative];
      if (signatures[stateIndex] == signatures[candidate] &&
          sameCode(stateCode[stateIndex], stateCode[candidate]) &&
          stateBlocks[stateIndex] == stateBlocks[candidate])
        break;
    }
    if (representative == representativeStates_.size())
      representativeStates_.push_back(stateIndex);
  }
}

void SimpleCGenerationPlan::emitKeyed(FILE *f, bool disk2ROM, bool inputROM) {
  const auto sharedEvidence = SemanticInventoryBuilder::collectSharedEvidence(
      states_, initialAddress_, initialBytes_);
  const auto dynamicOperands = [&] {
    const auto stateCode = variant_plan::collectStateCode(states_);
    return variant_plan::computeDynamicOperands(states_, stateCode);
  }();
  const auto variableSites = variant_plan::variableSites(sharedEvidence);
  const auto planner =
      variant_plan::collectVirtualBlocks(states_, variableSites, dynamicOperands);
  const auto bodies = variant_plan::internBodies(states_, planner, dynamicOperands);
  const auto siteTables = variant_plan::buildSiteTables(
      states_, planner, bodies, variableSites, dynamicOperands, sharedEvidence);
  const bool multipleSources = std::any_of(states_.begin(), states_.end(), [&](const Disas *state) {
    return state->runDataPath() != states_.front()->runDataPath();
  });
  std::optional<semantic_body::Inventory> safetyInventory;
  if (multipleSources) {
    std::vector<size_t> allStates(states_.size());
    std::iota(allStates.begin(), allStates.end(), 0);
    safetyInventory.emplace(
        SemanticInventoryBuilder::build(states_, sharedEvidence, allStates, {}));
  }

  std::map<uint16_t, std::string> unsupported;
  std::map<uint16_t, std::set<uint8_t>> entryOpcodes;
  for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex)
    for (const auto &virtualBlock : planner.virtualBlocks[stateIndex])
      if (states_[stateIndex]->canDecodeCode(virtualBlock.entry))
        entryOpcodes[virtualBlock.entry].insert(states_[stateIndex]->peek(virtualBlock.entry));

  const auto markUnsupported = [&](uint16_t entry, const std::string &reason) {
    unsupported.try_emplace(entry, reason);
  };
  const auto checkFirstObservations = [&] {
    if (!safetyInventory)
      return;
    using Observation = std::pair<std::string, uint16_t>;
    std::map<Observation, std::set<uint16_t>> observationEntries;
    std::set<Observation> materializedObservations;
    const auto &semanticBodies = safetyInventory->bodies.values();
    for (const auto &candidate : safetyInventory->candidates) {
      const auto &recording = *states_.at(candidate.state)->getRunData();
      if (!recording.firstInstructions)
        continue;
      for (const auto &entry : candidate.entries) {
        const auto &body = semanticBodies.at(entry.body);
        for (const auto &instruction : body.opcodes.instructions) {
          const auto observed = recording.firstInstructions->find(instruction.pc);
          if (observed == recording.firstInstructions->end())
            continue;
          Observation key{candidate.sourceFile, instruction.pc};
          observationEntries[key].insert(body.entry.pc);
          if (materializesFirstObservation(
                  entry, instruction.pc, observed->second, dynamicOperands))
            materializedObservations.insert(key);
        }
      }
    }
    for (const auto &[observation, affectedEntries] : observationEntries) {
      if (materializedObservations.count(observation))
        continue;
      for (uint16_t entry : affectedEntries)
        markUnsupported(entry, "unmaterialized first observation");
    }
  };

  Disas &base = *states_.front();
  std::map<uint16_t, Disas *> missingROMEntries;
  std::map<uint16_t, Disas *> introducedBlockSources;
  std::map<uint16_t, std::pair<Disas *, const CompactAsmBlock *>> introducedBlocks;
  std::set<uint16_t> checkedIntroducedEntries;
  std::set<uint16_t> baseMismatchEntries;
  for (Disas *state : states_)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(entry))
        continue;
      const CompactAsmBlock *baseBlock = base.findCompactBlock(entry);
      if (entry >= 0xC000 && !baseBlock) {
        const auto [source, inserted] = missingROMEntries.emplace(entry, state);
        if (!inserted &&
            blockSizeMismatch(source->second->findCompactBlock(entry), block))
          baseMismatchEntries.insert(entry);
        continue;
      }
      if (!blockSizeMismatch(baseBlock, block))
        continue;
      baseMismatchEntries.insert(entry);
      if (entry >= 0xC000 || baseBlock ||
          !checkedIntroducedEntries.insert(entry).second)
        continue;
      if (!validLocalBlock(block, *state, entry))
        continue;
      introducedBlocks.emplace(entry, std::make_pair(state, &block));
    }

  std::map<uint16_t, uint8_t> fixedEntryOpcodes;
  for (const auto &[entry, opcodes] : entryOpcodes) {
    if (entry >= 0xC000 || variableSites.count(entry))
      continue;
    if (opcodes.size() != 1)
      markUnsupported(entry, "unrecorded entry opcode variation");
    else
      fixedEntryOpcodes.emplace(entry, *opcodes.begin());
  }
  for (Disas *state : states_)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(entry))
        continue;
      if (entry >= 0xC000 &&
          !supportedROMByte(disk2ROM, inputROM, initialAddress_, entry))
        markUnsupported(entry, "unsupported ROM/I-O entry");
      for (const auto &[pc, instruction] : block.instructions(state)) {
        if (entry >= 0xC000 && !state->observedCodeMatches(pc, instruction))
          markUnsupported(entry, "observed code byte mismatch");
        for (unsigned offset = 0; offset < instruction.size; ++offset) {
          const uint16_t address = static_cast<uint16_t>(pc + offset);
          if (entry >= 0xC000 &&
              !supportedROMByte(disk2ROM, inputROM, initialAddress_, address))
            markUnsupported(entry, "unsupported ROM/I-O instruction byte");
          if (address >= 0xC000 && sharedEvidence.changedOpcodes.count(address) &&
              (offset == 0 || !dynamicOperands.count(pc)))
            markUnsupported(entry, "variant byte at or above $C000");
        }
      }
    }
  checkFirstObservations();
  for (const auto &[entry, source] : introducedBlocks) {
    if (unsupported.count(entry))
      continue;
    const auto table = siteTables.entries.find(entry);
    if (table != siteTables.entries.end() &&
        table->second.kind == variant_plan::SiteTableKind::Table)
      continue;
    if (!introducedBlockIsStable(base, states_, *source.first, *source.second))
      markUnsupported(entry, "introduced block is not stable across states");
    else
      introducedBlockSources.emplace(entry, source.first);
  }
  for (uint16_t entry : baseMismatchEntries)
    if (entry < 0xC000 && !introducedBlockSources.count(entry) &&
        !siteTables.entries.count(entry))
      markUnsupported(entry, "base block mismatch");
  for (const auto &[entry, table] : siteTables.entries)
    if (table.kind == variant_plan::SiteTableKind::Unsupported)
      markUnsupported(entry, table.unsupportedReason);

  const char *verbose = std::getenv("A2TC_VERBOSE");
  if (verbose && verbose[0] == '1' && verbose[1] == '\0')
    for (const auto &[entry, reason] : unsupported)
      fprintf(stderr, "Unsupported local generation at $%04X: %s\n", entry, reason.c_str());

  base.printSimpleCPrologue(f, disk2ROM, false);
  for (const auto &[entry, table] : siteTables.entries) {
    if (table.kind != variant_plan::SiteTableKind::Table || unsupported.count(entry))
      continue;

    const std::string suffix = format("%04x", entry);
    fprintf(f, "static const uint16_t s_sites_%s[] = {", suffix.c_str());
    if (table.addrs.empty())
      fprintf(f, "0");
    else
      for (uint16_t address : table.addrs)
        fprintf(f, "0x%04x,", address);
    fprintf(f, "};\nstatic const uint8_t s_values_%s[] = {", suffix.c_str());
    bool hasValue = false;
    for (const auto &[tuple, bodyId] : table.rows) {
      (void)bodyId;
      for (uint8_t value : tuple) {
        fprintf(f, "0x%02x,", value);
        hasValue = true;
      }
    }
    if (!hasValue)
      fprintf(f, "0");
    fprintf(f, "};\nstatic const int s_bodies_%s[] = {", suffix.c_str());
    for (const auto &[tuple, bodyId] : table.rows) {
      (void)tuple;
      fprintf(f, "%d,", bodyId);
    }
    fprintf(f, "};\n");
  }

  SimpleCWriter writer(f);
  fprintf(f, "\nvoid run_emulated(unsigned run_cycles) {\n");
  fprintf(f, "  bool branchTarget = true;\n");
  fprintf(f, "  s_remaining_cycles += (int)run_cycles;\n");
  fprintf(f, "  while (s_remaining_cycles > 0) {\n");
  fprintf(f, "    uint16_t tmp16;\n");
  fprintf(f, "    uint8_t tmp;\n");
  fprintf(f, "    switch (s_pc) {\n");

  const auto emitBody = [&](int bodyId) {
    if (bodyId < 0 || static_cast<size_t>(bodyId) >= bodies.bodySource.size())
      throw std::runtime_error("variant table references an unknown body");
    const auto &source = bodies.bodySource[static_cast<size_t>(bodyId)];
    Disas &state = *states_.at(source.stateIndex);
    const auto &virtualBlock =
        planner.virtualBlocks.at(source.stateIndex).at(source.virtualBlockIndex);
    const auto &instructions =
        planner.sourceInstructions(source.stateIndex, virtualBlock.sourceBlock);
    planner.instructionRange(source.stateIndex, virtualBlock);
    const CompactAsmBlock *sourceBlock = state.findCompactBlock(virtualBlock.sourceBlock);
    if (missingROMEntries.count(virtualBlock.sourceBlock) &&
        (!sourceBlock ||
         !missingROMEntries.at(virtualBlock.sourceBlock)
              ->findCompactBlock(virtualBlock.sourceBlock)))
      throw std::runtime_error("ROM variant body has no recorded source block");
    if (introducedBlockSources.count(virtualBlock.sourceBlock) &&
        (!sourceBlock ||
         !introducedBlockSources.at(virtualBlock.sourceBlock)
              ->findCompactBlock(virtualBlock.sourceBlock)))
      throw std::runtime_error("stable introduced body has no recorded source block");

    unsigned cycles = 0;
    for (size_t i = virtualBlock.instructionBegin; i < virtualBlock.instructionEnd; ++i)
      if (instructions[i].second.kind != CPUInstKind::INVALID)
        cycles += cpuInstCycles(instructions[i].second.kind, instructions[i].second.addrMode);
    fprintf(f, "      CYCLES(0x%04x, %u);\n", virtualBlock.entry, cycles);

    if (virtualBlock.instructionBegin == virtualBlock.instructionEnd) {
      fprintf(f, "      break;\n");
      return;
    }

    bool fallsThrough = true;
    for (size_t i = virtualBlock.instructionBegin; i < virtualBlock.instructionEnd; ++i) {
      const auto &[pc, instruction] = instructions[i];
      fallsThrough = state.printSimpleCInst(
          &writer, pc, instruction,
          dynamicOperands.count(pc) || state.languageCard_ ||
              (state.runData_ && state.runData_->firstInstructions),
          &dynamicOperands);
    }
    if (fallsThrough) {
      std::optional<uint16_t> next = virtualBlock.fallthroughEntry;
      if (!next) {
        const CompactAsmBlock *fallBlock =
            state.findCompactBlock(virtualBlock.sourceBlock)->getFallBlock(&state);
        if (fallBlock)
          next = static_cast<uint16_t>(fallBlock->addr());
      }
      if (!next)
        throw std::runtime_error(format(
            "variant body at $%04X falls through without a successor", virtualBlock.entry));
      fprintf(f, "      s_pc = 0x%04x;\n      break;\n", *next);
    }
  };

  for (const auto &[entry, table] : siteTables.entries) {
    if (unsupported.count(entry) || table.kind == variant_plan::SiteTableKind::Unsupported) {
      fprintf(f, "    case 0x%04x:\n"
                 "      fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", s_pc);\n"
                 "      error_handler(s_pc);\n"
                 "      return;\n",
              entry);
      continue;
    }
    if (table.kind == variant_plan::SiteTableKind::Plain) {
      if (!table.plainBody)
        throw std::runtime_error("plain variant entry has no body");
      fprintf(f, "    case 0x%04x: {\n", entry);
      if (const auto opcode = fixedEntryOpcodes.find(entry);
          opcode != fixedEntryOpcodes.end())
        fprintf(f, "      if (s_ram[0x%04x] != 0x%02x) {\n"
                   "        fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", "
                   "s_pc);\n"
                   "        error_handler(s_pc);\n"
                   "        return;\n"
                   "      }\n",
                entry, opcode->second);
      emitBody(*table.plainBody);
      fprintf(f, "    }\n");
      continue;
    }

    const std::string suffix = format("%04x", entry);
    fprintf(f, "    case 0x%04x: {\n", entry);
    if (const auto opcode = fixedEntryOpcodes.find(entry);
        opcode != fixedEntryOpcodes.end())
      fprintf(f, "      if (s_ram[0x%04x] != 0x%02x) {\n"
                 "        fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", "
                 "s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        return;\n"
                 "      }\n",
              entry, opcode->second);
    fprintf(f, "      switch (select_variant(s_sites_%s, %zu, s_values_%s, "
               "s_bodies_%s, %zu)) {\n",
            suffix.c_str(), table.addrs.size(), suffix.c_str(), suffix.c_str(),
            table.rows.size());
    std::set<int> emittedBodies;
    for (const auto &[tuple, bodyId] : table.rows) {
      (void)tuple;
      if (bodyId == variant_plan::kInvalidBody || !emittedBodies.insert(bodyId).second)
        continue;
      fprintf(f, "      case %d:\n", bodyId);
      emitBody(bodyId);
    }
    fprintf(f, "      default:\n"
               "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
               "        error_handler(s_pc);\n"
               "        return;\n"
               "      }\n"
               "      break;\n"
               "    }\n");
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

static void emitLocalValidity(
    FILE *f, const std::vector<LocalValidityUnit> &units,
    const std::vector<const std::vector<LocalCodeOptionRef> *> &materialized) {
  std::vector<std::vector<a2_local_constraint_t>> fixedConstraints(units.size());
  struct SparseOption {
    size_t body;
    std::vector<a2_local_constraint_t> changes;
    bool complete;
  };
  std::vector<std::vector<SparseOption>> options(units.size());
  for (size_t i = 0; i < units.size(); ++i) {
    const auto &signatures = *materialized[i];
    if (signatures.empty())
      continue;
    fixedConstraints[i] = signatures.front().materialize();
    for (const auto &signature : signatures) {
      const auto constraints = signature.materialize();
      SparseOption option{signature.body, {}, signature.complete};
      size_t fixedIndex = 0;
      size_t constraintIndex = 0;
      while (fixedIndex < fixedConstraints[i].size() ||
             constraintIndex < constraints.size()) {
        if (constraintIndex == constraints.size() ||
            (fixedIndex < fixedConstraints[i].size() &&
             fixedConstraints[i][fixedIndex].address <
                 constraints[constraintIndex].address)) {
          const auto &fixed = fixedConstraints[i][fixedIndex++];
          option.changes.push_back({fixed.address, 0, false, true});
        } else if (fixedIndex == fixedConstraints[i].size() ||
                   constraints[constraintIndex].address <
                       fixedConstraints[i][fixedIndex].address) {
          option.changes.push_back(constraints[constraintIndex++]);
        } else {
          const auto &fixed = fixedConstraints[i][fixedIndex++];
          const auto &constraint = constraints[constraintIndex++];
          if (fixed.known != constraint.known || fixed.ignored != constraint.ignored ||
              (fixed.known && fixed.expected != constraint.expected))
            option.changes.push_back(constraint);
        }
      }
      options[i].push_back(std::move(option));
    }
  }
  std::vector<std::vector<a2_local_option_t>> runtimeOptions(units.size());
  std::vector<a2_local_view_t> runtimeViews(units.size());
  std::vector<a2_local_sparse_unit_t> runtimeUnits(units.size());
  for (size_t i = 0; i < units.size(); ++i) {
    runtimeOptions[i].reserve(options[i].size());
    for (const auto &option : options[i])
      runtimeOptions[i].push_back(
          {option.body, option.changes.data(), option.changes.size(), option.complete});
    runtimeViews[i] = {fixedConstraints[i].data(), fixedConstraints[i].size(),
                       runtimeOptions[i].data(), runtimeOptions[i].size()};
    runtimeUnits[i] = {&runtimeViews[i], 1};
  }
  const LocalValidityIndex index = buildLocalValidityIndex(runtimeUnits);
  for (size_t i = 0; i < units.size(); ++i) {
    if (!fixedConstraints[i].empty()) {
      fprintf(f, "static const a2_local_constraint_t s_local_fixed_constraints_%zu[] = {", i);
      for (const auto &constraint : fixedConstraints[i])
        fprintf(f, "{0x%04x, 0x%02x, %s, %s},", constraint.address, constraint.expected,
                constraint.known ? "true" : "false",
                constraint.ignored ? "true" : "false");
      fprintf(f, "};\n");
    }
    for (size_t j = 0; j < options[i].size(); ++j) {
      const auto &changes = options[i][j].changes;
      if (changes.empty())
        continue;
      fprintf(f, "static const a2_local_constraint_t s_local_changes_%zu_%zu[] = {", i, j);
      for (const auto &change : changes)
        fprintf(f, "{0x%04x, 0x%02x, %s, %s},", change.address, change.expected,
                change.known ? "true" : "false", change.ignored ? "true" : "false");
      fprintf(f, "};\n");
    }
    fprintf(f, "static const a2_local_option_t s_local_options_%zu[] = {\n", i);
    for (size_t j = 0; j < options[i].size(); ++j) {
      const auto &option = options[i][j];
      const std::string changesName =
          "s_local_changes_" + std::to_string(i) + "_" + std::to_string(j);
      fprintf(f, "  {%zu, %s, %zu, %s},\n", option.body,
              option.changes.empty() ? "NULL" : changesName.c_str(),
              option.changes.size(), option.complete ? "true" : "false");
    }
    fprintf(f, "};\n");
    const std::string fixedName = "s_local_fixed_constraints_" + std::to_string(i);
    fprintf(f, "static const a2_local_view_t s_local_views_%zu[] = {\n"
               "  {%s, %zu, s_local_options_%zu, %zu},\n"
               "};\n",
            i, fixedConstraints[i].empty() ? "NULL" : fixedName.c_str(),
            fixedConstraints[i].size(), i, options[i].size());
  }
  fprintf(f, "static const a2_local_sparse_unit_t s_local_units[] = {\n");
  for (size_t i = 0; i < units.size(); ++i)
    fprintf(f, "  {s_local_views_%zu, 1},\n", i);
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
          "  a2_local_sparse_initialize(s_local_units, %zu, s_local_states, s_ram);\n"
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
    const std::vector<Disas *> &states, const semantic_body::SharedEvidence &sharedEvidence,
    const std::set<uint16_t> &dynamicOperands) {
  std::set<uint16_t> changedPCs;
  for (const auto &[pc, values] : sharedEvidence.changedOpcodes) {
    (void)values;
    changedPCs.insert(pc);
  }
  if (changedPCs.empty())
    return std::nullopt;
  std::vector<size_t> allStates(states.size());
  std::iota(allStates.begin(), allStates.end(), 0);
  LocalContinuationInventory result{
      SemanticInventoryBuilder::build(
          states, sharedEvidence, allStates, changedPCs, &changedPCs, true),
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
  a2tc_timing::Timer validityTiming("buildLocalValidityUnits");
  result.units = buildLocalValidityUnits(result.inventory, &dynamicOperands);
  validityTiming.report();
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

static bool sameLocalBodyLayout(const semantic_body::BodyDescriptor &a,
                                const semantic_body::BodyDescriptor &b) {
  if (a.entry.edges != b.entry.edges ||
      a.opcodes.instructions.size() != b.opcodes.instructions.size())
    return false;
  for (size_t i = 0; i < a.opcodes.instructions.size(); ++i)
    if (a.opcodes.instructions[i].pc != b.opcodes.instructions[i].pc ||
        a.opcodes.instructions[i].size != b.opcodes.instructions[i].size)
      return false;
  return true;
}

static bool localOptionsDistinguishable(const LocalCodeOptionRef &a,
                                        const LocalCodeOptionRef &b) {
  if (a.body == b.body)
    return true;
  const auto aConstraints = a.materialize();
  const auto bConstraints = b.materialize();
  for (const auto &x : aConstraints) {
    if (!x.known || x.ignored)
      continue;
    const auto y = std::lower_bound(
        bConstraints.begin(), bConstraints.end(), x.address,
        [](const auto &constraint, uint16_t address) { return constraint.address < address; });
    if (y != bConstraints.end() && y->address == x.address && y->known && !y->ignored &&
        x.expected != y->expected)
      return true;
  }
  return false;
}

struct LocalFallthroughFactor {
  uint16_t split;
  std::map<size_t, std::set<size_t>> prefixBodyStates;
  LocalValidityUnit unit;
  std::vector<LocalCodeOptionRef> signatures;
  std::set<std::pair<uint16_t, uint8_t>> downstreamOpcodes;
};

static bool sameLocalConstraints(const std::vector<a2_local_constraint_t> &a,
                                 const std::vector<a2_local_constraint_t> &b) {
  if (a.size() != b.size())
    return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i].address != b[i].address || a[i].known != b[i].known ||
        a[i].ignored != b[i].ignored ||
        (a[i].known && a[i].expected != b[i].expected))
      return false;
  return true;
}

static std::set<size_t> localOptionSourceStates(
    const LocalCodeOptionRef &option, const LocalValidityUnit &unit,
    const semantic_body::Inventory &inventory) {
  std::set<size_t> states;
  const auto constraints = option.materialize();
  for (const auto &view : unit.codeViews) {
    for (size_t optionIndex = 0; optionIndex < view.options().size(); ++optionIndex) {
      const auto &viewOption = view.options()[optionIndex];
      if (viewOption.body != option.body ||
          !sameLocalConstraints(view.materialize(optionIndex), constraints))
        continue;
      for (const auto &provenance : viewOption.provenance)
        if (provenance.candidate < inventory.candidates.size())
          states.insert(inventory.candidates[provenance.candidate].state);
    }
  }
  return states;
}

static bool localOptionMatchesState(const LocalCodeOptionRef &option,
                                    const Disas &state) {
  if (!option.complete)
    return false;
  for (const auto &constraint : option.materialize()) {
    if (constraint.ignored)
      continue;
    if (!constraint.known || state.peek(constraint.address) != constraint.expected)
      return false;
  }
  return true;
}

static std::optional<LocalFallthroughFactor> factorLocalFallthroughOptions(
    const LocalValidityUnit &unit, const std::vector<LocalCodeOptionRef> &signatures,
    const semantic_body::Inventory &inventory,
    const std::map<uint16_t, std::map<size_t, size_t>> &bodyStates,
    const std::vector<Disas *> &states, const std::set<uint16_t> &dynamicOperands) {
  if (signatures.size() < 3)
    return std::nullopt;
  std::set<uint16_t> candidateSplits;
  for (const auto &signature : signatures) {
    const auto &block = *states.at(bodyStates.at(unit.pc).at(signature.body))
                             ->findCompactBlock(unit.pc);
    for (const auto &[pc, instruction] : block.instructions(
             states.at(bodyStates.at(unit.pc).at(signature.body))))
      if (pc != unit.pc)
        candidateSplits.insert(pc);
    const auto instructions = block.instructions(
        states.at(bodyStates.at(unit.pc).at(signature.body)));
    if (!instructions.empty() && simpleCInstFallsThrough(instructions.back().second))
      candidateSplits.insert(static_cast<uint16_t>(block.endAddr()));
  }

  for (uint16_t split : candidateSplits) {
    std::vector<const LocalCodeOptionRef *> prefixOptions;
    std::vector<const LocalCodeOptionRef *> terminalOptions;
    bool partitioned = true;
    bool hasLongPrefix = false;
    for (const auto &signature : signatures) {
      const auto &state = *states.at(bodyStates.at(unit.pc).at(signature.body));
      const auto *block = state.findCompactBlock(unit.pc);
      if (!block || block->invalid() || block->misaligned()) {
        partitioned = false;
        break;
      }
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block->instructions(&state))
        instructions.push_back(instruction);
      auto boundary = std::find_if(instructions.begin(), instructions.end(),
                                   [split](const auto &instruction) {
                                     return instruction.first == split;
                                   });
      if (boundary != instructions.end()) {
        if (boundary == instructions.begin()) {
          partitioned = false;
          break;
        }
        prefixOptions.push_back(&signature);
        hasLongPrefix = true;
      } else if (block->endAddr() == split && !instructions.empty() &&
                 simpleCInstFallsThrough(instructions.back().second)) {
        prefixOptions.push_back(&signature);
      } else if (block->endAddr() < split && !instructions.empty() &&
                 !simpleCInstFallsThrough(instructions.back().second)) {
        terminalOptions.push_back(&signature);
      } else {
        partitioned = false;
        break;
      }
    }
    if (!partitioned || prefixOptions.size() < 2 || terminalOptions.empty() ||
        !hasLongPrefix)
      continue;

    const auto &firstBody = inventory.bodies.values().at(prefixOptions.front()->body);
    Disas &firstState = *states.at(bodyStates.at(unit.pc).at(prefixOptions.front()->body));
    const auto *firstBlock = firstState.findCompactBlock(unit.pc);
    std::vector<std::pair<uint16_t, CPUInst>> prefixInstructions;
    for (const auto &instruction : firstBlock->instructions(&firstState)) {
      if (instruction.first == split)
        break;
      prefixInstructions.push_back(instruction);
    }
    if (prefixInstructions.empty())
      continue;

    bool commonPrefix = true;
    for (const auto *option : prefixOptions) {
      const auto &body = inventory.bodies.values().at(option->body);
      const auto &state = *states.at(bodyStates.at(unit.pc).at(option->body));
      const auto *block = state.findCompactBlock(unit.pc);
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block->instructions(&state)) {
        if (instruction.first == split)
          break;
        instructions.push_back(instruction);
      }
      if (instructions.size() != prefixInstructions.size() ||
          !option->complete || !option->executionBacked ||
          !matchingOverlappingContext(firstBody, body)) {
        commonPrefix = false;
        break;
      }
      for (size_t i = 0; i < instructions.size(); ++i) {
        const auto &[pc, inst] = instructions[i];
        const auto &[firstPC, firstInst] = prefixInstructions[i];
        if (pc != firstPC || inst.kind != firstInst.kind ||
            inst.addrMode != firstInst.addrMode || inst.size != firstInst.size ||
            (!dynamicOperands.count(pc) && inst.operand != firstInst.operand) ||
            !simpleCInstFallsThrough(inst)) {
          commonPrefix = false;
          break;
        }
      }
      if (!commonPrefix)
        break;
    }
    if (!commonPrefix)
      continue;

    LocalValidityUnit projected{unit.pc, unit.blockPC, unit.kind, unit.languageCard, {}};
    auto addOption = [&](const LocalCodeOptionRef &option,
                         std::vector<a2_local_constraint_t> constraints) {
      const auto &descriptor = inventory.bodies.values().at(option.body);
      const auto &sourceView = *option.view;
      projected.codeViews.emplace_back(
          sourceView.identity().sourceFile, option.body, descriptor, constraints,
          option.complete, option.executionBacked, LocalCodeProvenance{0});
    };
    const auto prefixConstraints = prefixOptions.front()->materialize();
    std::set<uint16_t> prefixBytes;
    for (const auto &[pc, instruction] : prefixInstructions)
      for (unsigned offset = 0; offset < instruction.size; ++offset)
        prefixBytes.insert(static_cast<uint16_t>(pc + offset));
    std::vector<a2_local_constraint_t> projectedConstraints;
    for (uint16_t address : prefixBytes) {
      const auto constraint = std::lower_bound(
          prefixConstraints.begin(), prefixConstraints.end(), address,
          [](const auto &value, uint16_t key) { return value.address < key; });
      if (constraint == prefixConstraints.end() || constraint->address != address ||
          !constraint->known || constraint->ignored) {
        commonPrefix = false;
        break;
      }
      projectedConstraints.push_back(*constraint);
    }
    for (const auto *option : prefixOptions) {
      const auto constraints = option->materialize();
      for (const auto &expected : projectedConstraints) {
        const auto actual = std::lower_bound(
            constraints.begin(), constraints.end(), expected.address,
            [](const auto &value, uint16_t key) { return value.address < key; });
        if (actual == constraints.end() || actual->address != expected.address ||
            !actual->known || actual->ignored || actual->expected != expected.expected) {
          commonPrefix = false;
          break;
        }
      }
      if (!commonPrefix)
        break;
    }
    if (!commonPrefix)
      continue;
    addOption(*prefixOptions.front(), std::move(projectedConstraints));
    for (const auto *option : terminalOptions)
      addOption(*option, option->materialize());

    auto projectedSignatures = localCodeOptions(projected);
    bool distinguishable = projectedSignatures.size() == terminalOptions.size() + 1;
    for (size_t i = 0; distinguishable && i < projectedSignatures.size(); ++i)
      for (size_t j = i + 1; distinguishable && j < projectedSignatures.size(); ++j)
        distinguishable = localOptionsDistinguishable(projectedSignatures[i],
                                                      projectedSignatures[j]);
    if (!distinguishable)
      continue;

    std::set<uint16_t> suffixBytes;
    for (const auto *option : prefixOptions)
      for (const auto &constraint : option->materialize())
        if (constraint.address >= split && !constraint.ignored)
          suffixBytes.insert(constraint.address);
    for (const auto &[pc, instruction] : prefixInstructions)
      if (instructionWritesMemory(instruction) &&
          (dynamicOperands.count(pc) || memoryWriteMayHitSuffix(instruction, suffixBytes))) {
        commonPrefix = false;
        break;
      }
    if (!commonPrefix)
      continue;

    std::map<size_t, std::set<size_t>> prefixBodyStates;
    for (const auto *option : prefixOptions) {
      const auto statesForOption = localOptionSourceStates(*option, unit, inventory);
      auto &statesForBody = prefixBodyStates[option->body];
      statesForBody.insert(statesForOption.begin(), statesForOption.end());
    }
    if (std::all_of(prefixBodyStates.begin(), prefixBodyStates.end(),
                    [](const auto &entry) { return entry.second.empty(); }))
      continue;
    return LocalFallthroughFactor{split, std::move(prefixBodyStates), std::move(projected),
                                  std::move(projectedSignatures), {}};
  }
  return std::nullopt;
}

static bool validLocalBlock(const CompactAsmBlock &block, Disas &state, uint16_t entry) {
  if (block.invalid() || block.misaligned())
    return false;
  std::vector<std::pair<uint16_t, CPUInst>> instructions;
  for (const auto &instruction : block.instructions(&state))
    instructions.push_back(instruction);
  if (instructions.empty() || instructions.front().first != entry)
    return false;
  return !simpleCInstFallsThrough(instructions.back().second) || block.getFallBlock(&state);
}

static semantic_body::MemoryKind memoryKindAt(const Disas &state, uint16_t address) {
  if (address >= 0xC000 && address < 0xC100)
    return semantic_body::MemoryKind::IO;
  for (const auto &range : state.memRanges())
    if (range.inside(address))
      return range.writable ? semantic_body::MemoryKind::Writable
                            : semantic_body::MemoryKind::ReadOnly;
  return semantic_body::MemoryKind::Unmapped;
}

static bool introducedBlockIsStable(
    const Disas &base, const std::vector<Disas *> &states, const Disas &source,
    const CompactAsmBlock &sourceBlock) {
  for (const auto &[pc, instruction] : sourceBlock.instructions(&source))
    for (unsigned offset = 0; offset < instruction.size; ++offset) {
      const uint16_t address = static_cast<uint16_t>(pc + offset);
      const uint8_t expected = source.peek(address);
      const auto expectedMapping = memoryKindAt(source, address);
      if (base.peek(address) != expected || memoryKindAt(base, address) != expectedMapping)
        return false;
      for (const Disas *state : states)
        if (state->peek(address) != expected ||
            memoryKindAt(*state, address) != expectedMapping)
          return false;
    }
  return true;
}

template <typename Evidence>
static LocalContinuationEvidence inspectLocalContinuation(
    const LocalValidityUnit &unit, const Evidence &evidence,
    const LocalContinuationInventory &data,
    const std::vector<LocalCodeOptionRef> &signatures) {
  LocalContinuationEvidence result;
  std::map<uint16_t, std::set<uint8_t>> materializedOpcodes;
  const auto &bodies = data.inventory.bodies.values();
  const auto &first = bodies.at(signatures.front().body);
  for (const auto &signature : signatures) {
    const auto constraints = signature.materialize();
    result.complete &= signature.complete && !constraints.empty();
    for (const auto &constraint : constraints) {
      if (constraint.ignored)
        continue;
      result.complete &= constraint.known;
      result.lowRAM &= constraint.address < 0xC000;
    }
    const auto &body = bodies.at(signature.body);
    for (const auto &instruction : body.opcodes.instructions)
      materializedOpcodes[instruction.pc].insert(instruction.opcode);
    result.compatible &= first.entry.edges == body.entry.edges &&
                         first.entry.misaligned == body.entry.misaligned &&
                         first.context == body.context &&
                         first.opcodes.instructions.size() == body.opcodes.instructions.size();
    if (first.opcodes.instructions.size() == body.opcodes.instructions.size())
      for (size_t i = 0; i < first.opcodes.instructions.size(); ++i)
        result.compatible &= first.opcodes.instructions[i].pc == body.opcodes.instructions[i].pc &&
                             first.opcodes.instructions[i].size == body.opcodes.instructions[i].size;
  }
  for (const auto &[pc, opcodes] : materializedOpcodes) {
    const auto changed = evidence.changedOpcodes.find(pc);
    if (changed == evidence.changedOpcodes.end())
      continue;
    for (uint8_t opcode : changed->second)
      if (!opcodes.count(opcode) &&
          !isUnexecutedOpcodeAlternative(evidence, pc, opcode, opcodes))
        result.missingOpcodes.push_back(opcode);
  }
  result.complete &= result.missingOpcodes.empty();
  for (size_t i = 0; i < signatures.size(); ++i)
    for (size_t j = i + 1; j < signatures.size(); ++j) {
      const auto &a = signatures[i];
      const auto &b = signatures[j];
      if (a.body == b.body)
        continue;
      const auto aConstraints = a.materialize();
      const auto bConstraints = b.materialize();
      bool differs = false;
      for (const auto &x : aConstraints) {
        auto y = std::lower_bound(
            bConstraints.begin(), bConstraints.end(), x.address,
            [](const auto &constraint, uint16_t address) { return constraint.address < address; });
        if (y != bConstraints.end() && y->address == x.address && x.known && y->known &&
            x.expected != y->expected) {
          differs = true;
          break;
        }
      }
      result.distinguishable &= differs;
    }
  return result;
}

static void reportLocalContinuations(FILE *f, const semantic_body::SharedEvidence &sharedEvidence,
                                     const std::optional<LocalContinuationInventory> &data,
                                     const std::map<uint16_t, const LocalValidityUnit *> &emitted) {
  using json = nlohmann::json;
  json report{{"version", 1}, {"scope", "local-continuations"}, {"units", json::array()}};
  if (data) {
    const auto &suffixes = data->inventory;
    for (const auto &unit : data->units) {
      const auto materialized = localCodeOptions(unit);
      const auto evidence = inspectLocalContinuation(unit, sharedEvidence, *data, materialized);
      const auto selected = emitted.find(unit.blockPC);
      json signatures = json::array();
      for (const auto &signature : materialized) {
        json constraints = json::array();
        for (const auto &constraint : signature.materialize())
          constraints.push_back({{"address", constraint.address},
                                 {"ignored", constraint.ignored},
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
  if (keyed_) {
    emitKeyed(f, disk2ROM, inputROM);
    return;
  }

  const bool multipleSources = std::any_of(states_.begin(), states_.end(), [&](const Disas *state) {
    return state->runDataPath_ != states_.front()->runDataPath_;
  });
  a2tc_timing::Timer evidenceTiming("collectSharedEvidence");
  const auto sharedEvidence = SemanticInventoryBuilder::collectSharedEvidence(
      states_, initialAddress_, initialBytes_);
  evidenceTiming.report();
  std::optional<semantic_body::Inventory> inventory;
  if (multipleSources || semanticReport) {
    std::vector<size_t> inventoryStates = representativeStates_;
    if (multipleSources) {
      inventoryStates.resize(states_.size());
      std::iota(inventoryStates.begin(), inventoryStates.end(), 0);
    }
    a2tc_timing::Timer inventoryTiming("first SemanticInventoryBuilder::build");
    inventory.emplace(SemanticInventoryBuilder::build(
        states_, sharedEvidence, inventoryStates, {}));
    inventoryTiming.report();
  }
  auto continuations = buildLocalContinuations(
      states_, sharedEvidence, dynamicOperands_);
  Disas &base = *states_.at(representativeStates_.front());
  std::set<uint16_t> unsupported;
  std::map<uint16_t, std::string> unsupportedReasons;
  const auto markUnsupported = [&](uint16_t entry, std::string reason) {
    unsupported.insert(entry);
    unsupportedReasons.try_emplace(entry, std::move(reason));
  };
  const auto clearUnsupported = [&](uint16_t entry) {
    unsupported.erase(entry);
    unsupportedReasons.erase(entry);
  };
  std::set<uint16_t> baseMismatch;
  std::set<uint16_t> needsValidity;
  std::set<uint16_t> entries;
  // Multi-source ROM entry selection still needs the Phase 7r ROM regression.
  std::map<uint16_t, Disas *> missingROMEntries;
  if (multipleSources) {
    std::map<uint16_t, const semantic_body::EntryEvidence *> bodies;
    for (const auto &candidate : inventory->candidates)
      for (const auto &entry : candidate.entries) {
        const auto &body = inventory->bodies.values().at(entry.body);
        auto [it, inserted] = bodies.emplace(body.entry.pc, &entry);
        if (!inserted) {
          const auto &other = *it->second;
          const auto &otherBody = inventory->bodies.values().at(other.body);
          bool same = body.opcodes == otherBody.opcodes &&
              body.context == otherBody.context && entry.bytes.size() == other.bytes.size();
          for (size_t i = 0; same && i < entry.bytes.size(); ++i)
            same = entry.bytes[i].address == other.bytes[i].address &&
                entry.bytes[i].source != semantic_body::EvidenceSource::Unknown &&
                other.bytes[i].source != semantic_body::EvidenceSource::Unknown &&
                entry.bytes[i].value == other.bytes[i].value;
          if (!same)
            needsValidity.insert(body.entry.pc);
        }
      }
  }
  for (Disas *state : states_) {
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t address = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode((uint16_t)address))
        continue;
      const uint16_t entry = (uint16_t)address;
      entries.insert(entry);
      const CompactAsmBlock *baseBlock = base.findCompactBlock(address);
      if (multipleSources && entry >= 0xC000 && !baseBlock) {
        auto [it, inserted] = missingROMEntries.emplace(entry, state);
        if (!inserted &&
            blockSizeMismatch(it->second->findCompactBlock(entry), block))
          baseMismatch.insert(entry);
      } else if (blockSizeMismatch(baseBlock, block)) {
        baseMismatch.insert(entry);
        if (multipleSources && entry < 0xC000 && !baseBlock)
          needsValidity.insert(entry);
      }
      if (entry >= 0xC000 &&
          !supportedROMByte(disk2ROM, inputROM, initialAddress_, entry)) {
        markUnsupported(entry, "unsupported ROM/I-O entry");
      }
      for (const auto &[pc, inst] : block.instructions(state)) {
        for (unsigned offset = 0; offset < inst.size; ++offset) {
          const uint16_t byte = (uint16_t)(pc + offset);
          if (sharedEvidence.changedOpcodes.count(byte) &&
              (offset == 0 || !dynamicOperands_.count(pc)))
            needsValidity.insert(entry);
          if (entry >= 0xC000 &&
              !supportedROMByte(disk2ROM, inputROM, initialAddress_, byte)) {
            markUnsupported(entry, "unsupported ROM/I-O instruction byte");
          }
        }
        if (entry >= 0xC000 && !state->observedCodeMatches(pc, inst))
          markUnsupported(entry, "observed code byte mismatch");
      }
    }
  }

  if (multipleSources) {
    using Observation = std::pair<std::string, uint16_t>;
    std::map<Observation, std::set<uint16_t>> observationEntries;
    std::set<Observation> materializedObservations;
    for (const auto &candidate : inventory->candidates) {
      const auto &recording = *states_.at(candidate.state)->getRunData();
      if (!recording.firstInstructions)
        continue;
      for (const auto &entry : candidate.entries) {
        const auto &body = inventory->bodies.values().at(entry.body);
        for (const auto &instruction : body.opcodes.instructions) {
          const auto observed = recording.firstInstructions->find(instruction.pc);
          if (observed == recording.firstInstructions->end())
            continue;
          Observation key{candidate.sourceFile, instruction.pc};
          observationEntries[key].insert(body.entry.pc);
          if (materializesFirstObservation(
                  entry, instruction.pc, observed->second, dynamicOperands_))
            materializedObservations.insert(key);
        }
      }
    }
    for (const auto &[observation, affected] : observationEntries) {
      if (materializedObservations.count(observation))
        continue;
      for (uint16_t entry : affected)
        markUnsupported(entry, "unmaterialized first observation");
    }
  }

  std::map<uint16_t, Disas *> introducedBlockSources;
  for (uint16_t entry : baseMismatch)
    if (!needsValidity.count(entry) && base.findCompactBlock(entry)) {
      markUnsupported(entry, "base block mismatch");
    }

  std::vector<LocalValidityUnit> candidates;
  std::vector<std::vector<LocalCodeOptionRef>> candidateSignatures;
  std::map<uint16_t, std::map<size_t, size_t>> bodyStates;
  std::optional<semantic_body::Inventory> localInventory;
  std::set<std::pair<size_t, uint16_t>> filteredUnexecutedEntries;
  std::set<uint16_t> filteredBaseEntries;
  if (!needsValidity.empty()) {
    std::vector<size_t> allStates(states_.size());
    std::iota(allStates.begin(), allStates.end(), 0);
    localInventory.emplace(SemanticInventoryBuilder::build(
        states_, sharedEvidence, allStates, {}, &needsValidity));
    a2tc_timing::Timer validityTiming("buildLocalValidityUnits");
    candidates = buildLocalValidityUnits(
        *localInventory, &dynamicOperands_, &filteredUnexecutedEntries);
    validityTiming.report();
    candidateSignatures.reserve(candidates.size());
    for (const auto &unit : candidates)
      candidateSignatures.push_back(localCodeOptions(unit));
    if (multipleSources) {
      for (size_t unitIndex = 0; unitIndex < candidates.size(); ++unitIndex) {
        std::vector<LocalCodeOptionRef> unique;
        for (const auto &signature : candidateSignatures[unitIndex]) {
          const auto &body = localInventory->bodies.values().at(signature.body);
          const auto constraints = signature.materialize();
          const bool duplicate = std::any_of(unique.begin(), unique.end(), [&](const auto &other) {
            const auto &otherBody = localInventory->bodies.values().at(other.body);
            const auto otherConstraints = other.materialize();
            if (!(body.opcodes == otherBody.opcodes) || !(body.context == otherBody.context) ||
                !(body.entry == otherBody.entry) || signature.complete != other.complete ||
                constraints.size() != otherConstraints.size())
              return false;
            for (size_t i = 0; i < constraints.size(); ++i) {
              const auto &a = constraints[i];
              const auto &b = otherConstraints[i];
              if (a.address != b.address || a.known != b.known ||
                  a.ignored != b.ignored ||
                  (a.known && a.expected != b.expected))
                return false;
            }
            return true;
          });
          if (!duplicate)
            unique.push_back(signature);
        }
        candidateSignatures[unitIndex] = std::move(unique);
      }
    }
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
    if (multipleSources)
      for (uint16_t entry : needsValidity)
        if (!base.findCompactBlock(entry) && bodyStates.count(entry))
          filteredBaseEntries.insert(entry);
  }
  const std::set<uint16_t> originalBaseMismatch = std::move(baseMismatch);
  for (uint16_t entry : originalBaseMismatch) {
    if (!needsValidity.count(entry)) {
      baseMismatch.insert(entry);
      continue;
    }
    size_t referenceState = representativeStates_.front();
    if (filteredUnexecutedEntries.count({referenceState, entry}) ||
        (multipleSources && !states_.at(referenceState)->findCompactBlock(entry))) {
      const auto found = bodyStates.find(entry);
      if (found == bodyStates.end() || found->second.empty()) {
        baseMismatch.insert(entry);
        continue;
      }
      referenceState = found->second.begin()->second;
    }
    const CompactAsmBlock *referenceBlock =
        states_.at(referenceState)->findCompactBlock(entry);
    bool mismatch = referenceBlock == nullptr;
    for (size_t stateIndex = 0; !mismatch && stateIndex < states_.size(); ++stateIndex) {
      if (filteredUnexecutedEntries.count({stateIndex, entry}))
        continue;
      const CompactAsmBlock *block = states_[stateIndex]->findCompactBlock(entry);
      if (multipleSources && !block)
        continue;
      mismatch = !block || block->size() != referenceBlock->size();
    }
    if (mismatch)
      baseMismatch.insert(entry);
  }
  for (uint16_t entry : baseMismatch) {
    if (needsValidity.count(entry) || unsupported.count(entry) || entry >= 0xC000)
      continue;
    Disas *source = nullptr;
    for (Disas *state : states_)
      if (state->findCompactBlock(entry)) {
        source = state;
        break;
      }
    if (!source)
      continue;
    const auto &sourceBlock = *source->findCompactBlock(entry);
    if (!validLocalBlock(sourceBlock, *source, entry))
      continue;
    if (introducedBlockIsStable(base, states_, *source, sourceBlock)) {
      introducedBlockSources.emplace(entry, source);
    } else {
      markUnsupported(entry, "introduced block is not stable across states");
    }
  }
  for (const auto &[entry, source] : introducedBlockSources) {
    (void)source;
    baseMismatch.erase(entry);
  }
  std::map<uint16_t, std::vector<const LocalValidityUnit *>> unitsByPC;
  std::map<const LocalValidityUnit *, const std::vector<LocalCodeOptionRef> *>
      signaturesByUnit;
  for (size_t i = 0; i < candidates.size(); ++i) {
    unitsByPC[candidates[i].pc].push_back(&candidates[i]);
    signaturesByUnit.emplace(&candidates[i], &candidateSignatures[i]);
  }
  std::map<uint16_t, LocalValidityUnit> eligible;
  std::map<uint16_t, const std::vector<LocalCodeOptionRef> *> eligibleSignatures;
  std::map<uint16_t, LocalFallthroughFactor> pendingFactors;
  for (uint16_t entry : needsValidity) {
    if (unsupported.count(entry))
      continue;
    const auto found = unitsByPC.find(entry);
    if (found == unitsByPC.end() || found->second.size() != 1) {
      markUnsupported(entry, "missing or ambiguous local validity unit");
      continue;
    }
    const auto &unit = *found->second.front();
    const auto &signatures = *signaturesByUnit.at(&unit);
    if (signatures.empty()) {
      markUnsupported(entry, "empty local body signatures");
      continue;
    }
    const bool multiple = signatures.size() > 1;
    bool distinguishable = true;
    std::optional<LocalFallthroughFactor> factor;
    if ((!multiple && baseMismatch.count(entry)) ||
        std::any_of(signatures.begin(), signatures.end(), [](const auto &signature) {
          if (!signature.complete)
            return true;
          const auto constraints = signature.materialize();
          return constraints.empty() ||
              std::any_of(constraints.begin(), constraints.end(),
                          [](const auto &c) { return !c.ignored && (!c.known || c.address >= 0xC000); });
        })) {
      markUnsupported(entry, "incomplete or unknown local body signature");
      continue;
    }
    if (multiple) {
      const auto &bodies = localInventory->bodies.values();
      const auto &firstBody = bodies.at(signatures.front().body);
      Disas &firstState =
          *states_.at(bodyStates.at(entry).at(signatures.front().body));
      bool valid = !firstBody.entry.misaligned && !firstBody.entry.invalid &&
                   validLocalBlock(*firstState.findCompactBlock(entry), firstState, entry);
      std::map<uint16_t, std::set<uint8_t>> materializedOpcodes;
      for (const auto &signature : signatures) {
        const auto &body = bodies.at(signature.body);
        Disas &state = *states_.at(bodyStates.at(entry).at(signature.body));
        const bool sameLayout = sameLocalBodyLayout(firstBody, body);
        const bool blockValid =
            validLocalBlock(*state.findCompactBlock(entry), state, entry);
        valid &= !body.entry.misaligned && !body.entry.invalid &&
                 blockValid;
        if (sameLayout) {
          valid &= firstBody.context == body.context;
        } else {
          valid &= signature.executionBacked && signatures.front().executionBacked &&
                   matchingOverlappingContext(firstBody, body);
        }
        for (const auto &instruction : body.opcodes.instructions)
          materializedOpcodes[instruction.pc].insert(instruction.opcode);
      }
      for (size_t i = 0; valid && i < signatures.size(); ++i)
        for (size_t j = i + 1; valid && j < signatures.size(); ++j)
          distinguishable &= localOptionsDistinguishable(signatures[i], signatures[j]);
      if (valid && !distinguishable)
        factor = factorLocalFallthroughOptions(
            unit, signatures, *localInventory, bodyStates, states_, dynamicOperands_);
      for (const auto &[pc, opcodes] : materializedOpcodes) {
        const auto changed = sharedEvidence.changedOpcodes.find(pc);
        if (changed == sharedEvidence.changedOpcodes.end())
          continue;
        for (uint8_t opcode : changed->second) {
          if (!opcodes.count(opcode)) {
            bool suffixCovered = false;
            if (factor && pc >= factor->split) {
              const auto suffixCandidate = unitsByPC.find(factor->split);
              if (suffixCandidate != unitsByPC.end() && suffixCandidate->second.size() == 1) {
                const auto &suffixOptions = *signaturesByUnit.at(suffixCandidate->second.front());
                suffixCovered = std::any_of(
                    suffixOptions.begin(), suffixOptions.end(), [&](const auto &option) {
                      if (!option.complete || !option.executionBacked)
                        return false;
                      const auto &suffixBody = localInventory->bodies.values().at(option.body);
                      return std::any_of(
                          suffixBody.opcodes.instructions.begin(),
                          suffixBody.opcodes.instructions.end(),
                          [pc, opcode](const auto &instruction) {
                            return instruction.pc == pc && instruction.opcode == opcode;
                          });
                    });
              }
            }
            if (!suffixCovered) {
              const bool unexecuted =
                  isUnexecutedOpcodeAlternative(sharedEvidence, pc, opcode, opcodes);
              if (factor && pc >= factor->split && !unexecuted) {
                factor->downstreamOpcodes.emplace(pc, opcode);
              } else {
                valid &= unexecuted;
              }
            }
          }
        }
      }
      if (!valid || (!distinguishable && !factor)) {
        markUnsupported(entry, "variant bodies are not safely distinguishable");
        continue;
      }
    }
    for (const auto &signature : signatures) {
      const auto constraints = signature.materialize();
      const auto bodyState = bodyStates.at(entry).at(signature.body);
      const Disas &state = *states_.at(bodyState);
      const auto &block = *state.findCompactBlock(entry);
      std::vector<std::pair<uint16_t, CPUInst>> instructions;
      for (const auto &instruction : block.instructions(&state))
        instructions.push_back(instruction);
      std::set<uint16_t> suffix;
      for (size_t i = instructions.size(); i-- > 0;) {
        const auto &[pc, inst] = instructions[i];
        if (instructionWritesMemory(inst) && !suffix.empty() &&
            (dynamicOperands_.count(pc) || memoryWriteMayHitSuffix(inst, suffix))) {
          markUnsupported(entry, "write may modify a later instruction in the block");
        }
        for (unsigned offset = 0; offset < inst.size; ++offset) {
          const uint16_t address = (uint16_t)(pc + offset);
          if (std::any_of(constraints.begin(), constraints.end(),
                          [address](const auto &c) {
                            return !c.ignored && c.address == address;
                          }))
            suffix.insert(address);
        }
      }
    }
    // A factor may only be staged after every ordinary validity and write check passes.
    if (unsupported.count(entry))
      continue;
    if (multiple && !distinguishable) {
      assert(factor);
      pendingFactors.emplace(entry, std::move(*factor));
      // Keep the entry unresolved until the independently eligible suffix is validated.
      markUnsupported(entry, "awaiting validated fallthrough factor");
    } else {
      eligible.emplace(entry, unit);
      eligibleSignatures.emplace(entry, &signatures);
    }
  }

  std::map<uint16_t, LocalFallthroughFactor> factored;
  for (auto factorIt = pendingFactors.rbegin(); factorIt != pendingFactors.rend(); ++factorIt) {
    auto &[entry, factor] = *factorIt;
    const uint16_t split = factor.split;
    if (!eligible.count(split))
      continue;
    const auto &suffixSignatures = *eligibleSignatures.at(split);
    if (suffixSignatures.empty())
      continue;

    std::set<size_t> prefixStates;
    for (const auto &[body, sourceStates] : factor.prefixBodyStates) {
      (void)body;
      prefixStates.insert(sourceStates.begin(), sourceStates.end());
    }
    if (prefixStates.empty())
      continue;

    bool safe = true;
    std::set<uint16_t> suffixBytes;
    for (const auto &signature : suffixSignatures)
      for (const auto &constraint : signature.materialize())
        if (!constraint.ignored)
          suffixBytes.insert(constraint.address);
    std::set<size_t> pairedStates;
    std::set<size_t> pairedSuffixOptions;
    for (size_t optionIndex = 0; optionIndex < suffixSignatures.size(); ++optionIndex) {
      const auto &signature = suffixSignatures[optionIndex];
      if (!signature.executionBacked)
        continue;
      const auto &suffixDescriptor =
          localInventory->bodies.values().at(signature.body);
      for (const auto &[body, sourceStates] : factor.prefixBodyStates) {
        const auto &prefixDescriptor = localInventory->bodies.values().at(body);
        if (!matchingOverlappingContext(prefixDescriptor, suffixDescriptor))
          continue;
        for (size_t stateIndex : sourceStates)
          if (localOptionMatchesState(signature, *states_.at(stateIndex))) {
            pairedStates.insert(stateIndex);
            pairedSuffixOptions.insert(optionIndex);
          }
      }
    }
    safe &= pairedStates == prefixStates &&
            pairedSuffixOptions.size() == suffixSignatures.size();
    for (const auto &[pc, opcode] : factor.downstreamOpcodes) {
      const auto downstream = eligibleSignatures.find(pc);
      if (pc < split || downstream == eligibleSignatures.end()) {
        safe = false;
        continue;
      }

      std::set<size_t> opcodeStates;
      for (size_t stateIndex : prefixStates)
        if (states_.at(stateIndex)->peek(pc) == opcode)
          opcodeStates.insert(stateIndex);

      std::set<size_t> pairedOpcodeStates;
      bool covered = false;
      for (const auto &signature : *downstream->second) {
        if (!signature.complete || !signature.executionBacked)
          continue;
        const auto &suffixBody = localInventory->bodies.values().at(signature.body);
        const bool hasOpcode = std::any_of(
            suffixBody.opcodes.instructions.begin(), suffixBody.opcodes.instructions.end(),
            [pc, opcode](const auto &instruction) {
              return instruction.pc == pc && instruction.opcode == opcode;
            });
        if (!hasOpcode)
          continue;
        covered = true;
        for (const auto &constraint : signature.materialize())
          if (!constraint.ignored)
            suffixBytes.insert(constraint.address);
        for (const auto &[body, sourceStates] : factor.prefixBodyStates) {
          const auto &prefixBody = localInventory->bodies.values().at(body);
          if (!matchingOverlappingContext(prefixBody, suffixBody))
            continue;
          for (size_t stateIndex : sourceStates)
            if (opcodeStates.count(stateIndex) &&
                localOptionMatchesState(signature, *states_.at(stateIndex)))
              pairedOpcodeStates.insert(stateIndex);
        }
      }
      safe &= covered && !opcodeStates.empty() && pairedOpcodeStates == opcodeStates;
    }
    for (const auto &[body, sourceStates] : factor.prefixBodyStates) {
      (void)body;
      for (size_t stateIndex : sourceStates) {
        const auto &state = *states_.at(stateIndex);
        const auto *block = state.findCompactBlock(entry);
        if (!block) {
          safe = false;
          break;
        }
        for (const auto &[pc, instruction] : block->instructions(&state)) {
          if (pc == split)
            break;
          if (instructionWritesMemory(instruction) &&
              (dynamicOperands_.count(pc) ||
               memoryWriteMayHitSuffix(instruction, suffixBytes))) {
            safe = false;
            break;
          }
        }
        if (!safe)
          break;
      }
      if (!safe)
        break;
    }
    if (!safe)
      continue;

    auto [factoredEntry, inserted] = factored.emplace(entry, std::move(factor));
    assert(inserted);
    eligible.emplace(entry, factoredEntry->second.unit);
    eligibleSignatures.emplace(entry, &factoredEntry->second.signatures);
    clearUnsupported(entry);
  }

  std::map<uint16_t, const LocalValidityUnit *> continuationEntries;
  std::map<uint16_t, std::vector<LocalCodeOptionRef>> continuationSignatures;
  if (continuations) {
    std::map<uint16_t, std::vector<const LocalValidityUnit *>> byBlock;
    for (const auto &unit : continuations->units)
      byBlock[unit.blockPC].push_back(&unit);
    for (const auto &[entry, units] : byBlock) {
      if (!unsupported.count(entry) || entry >= 0xC000 || units.empty())
        continue;
      const auto earliest = std::min_element(
          units.begin(), units.end(),
          [](const LocalValidityUnit *a, const LocalValidityUnit *b) { return a->pc < b->pc; });
      if (std::count_if(units.begin(), units.end(), [&](const LocalValidityUnit *unit) {
            return unit->pc == (*earliest)->pc;
          }) != 1)
        continue;
      const auto &unit = **earliest;
      auto signatures = localCodeOptions(unit);
      const auto evidence =
          inspectLocalContinuation(unit, sharedEvidence, *continuations, signatures);
      if (!evidence.complete || !evidence.lowRAM || !evidence.distinguishable ||
          signatures.size() < 2)
        continue;
      const auto &bodies = continuations->inventory.bodies.values();
      const auto &firstBody = bodies.at(signatures[0].body);
      bool validLayouts = !firstBody.entry.misaligned && !firstBody.entry.invalid;
      for (const auto &signature : signatures) {
        const auto &body = bodies.at(signature.body);
        validLayouts &= !body.entry.misaligned && !body.entry.invalid;
        if (!evidence.compatible)
          validLayouts &= signature.executionBacked &&
                          matchingOverlappingContext(firstBody, body);
      }
      if (!validLayouts)
        continue;
      const CompactAsmBlock *baseBlock = base.findCompactBlock(entry);
      if (!baseBlock || baseBlock->misaligned() || baseBlock->invalid())
        continue;
      std::vector<std::pair<uint16_t, CPUInst>> baseInstructions;
      for (const auto &instruction : baseBlock->instructions(&base))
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
              sharedEvidence.changedOpcodes.count(static_cast<uint16_t>(pc + offset)))
            safe = false;
      }
      for (const Disas *state : states_) {
        const CompactAsmBlock *block = state->findCompactBlock(entry);
        if (!block || block->misaligned() || block->invalid()) {
          safe = false;
          break;
        }
        std::vector<std::pair<uint16_t, CPUInst>> instructions;
        for (const auto &instruction : block->instructions(state))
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
        continuationSignatures.emplace(entry, std::move(signatures));
        clearUnsupported(entry);
        fprintf(stderr, "Removed unsupported continuation at $%04X\n", entry);
      }
    }
  }

  std::vector<LocalValidityUnit> trackedUnits;
  std::vector<const std::vector<LocalCodeOptionRef> *> trackedSignatures;
  std::map<uint16_t, size_t> trackedEntries;
  for (const auto &[entry, unit] : eligible) {
    trackedEntries.emplace(entry, trackedUnits.size());
    trackedUnits.push_back(unit);
    trackedSignatures.push_back(eligibleSignatures.at(entry));
  }
  std::map<uint16_t, size_t> continuationUnitIDs;
  for (const auto &[entry, unit] : continuationEntries) {
    continuationUnitIDs.emplace(entry, trackedUnits.size());
    trackedUnits.push_back(*unit);
    trackedSignatures.push_back(&continuationSignatures.at(entry));
  }

  if (semanticReport)
    reportLocalContinuations(
        semanticReport, sharedEvidence, continuations, continuationEntries);
  std::set<uint16_t> executedROMStubInstructions;
  for (uint16_t entry : unsupported) {
    if (entry < 0xC100)
      continue;
    for (Disas *state : states_) {
      const CompactAsmBlock *block = state->findCompactBlock(entry);
      if (!block)
        continue;
      for (const auto &[pc, instruction] : block->instructions(state))
        if (pc >= 0xC100 && state->observedCode_.count(pc))
          executedROMStubInstructions.insert(pc);
    }
  }
  for (uint16_t pc : executedROMStubInstructions)
    fprintf(stderr,
            "Warning: executed ROM instruction at $%04X will stop in an unsupported local stub\n",
            pc);
  const char *verbose = std::getenv("A2TC_VERBOSE");
  if (verbose && verbose[0] == '1' && verbose[1] == '\0')
    for (const auto &[entry, reason] : unsupportedReasons)
      if (unsupported.count(entry))
        fprintf(stderr, "Unsupported local generation at $%04X: %s\n", entry, reason.c_str());
  base.printSimpleCPrologue(f, disk2ROM, !trackedUnits.empty());
  if (!trackedUnits.empty())
    emitLocalValidity(f, trackedUnits, trackedSignatures);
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
      const auto &block = *base.findCompactBlock(entry);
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
                              &dynamicOperands_);
      }
      fprintf(f,
              "      a2_local_match_t match = a2_local_sparse_resolve("
              "&s_local_units[%zu], &s_local_states[%zu], s_ram);\n"
              "      if (match.kind != A2_LOCAL_MATCH) {\n"
              "        s_cycles -= %u; s_remaining_cycles += %u;\n"
              "        s_pc = 0x%04x;\n"
              "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
              "        error_handler(s_pc);\n"
              "        return;\n"
              "      }\n"
              "      switch (match.body) {\n", unitID, unitID, suffixCycles, suffixCycles, unit.pc);
      std::set<size_t> emittedBodies;
      for (const auto &signature : *trackedSignatures[unitID]) {
        if (!emittedBodies.insert(signature.body).second)
          continue;
        Disas &state = *states_.at(continuations->bodyStates.at(signature.body));
        const auto &sourceBlock = *state.findCompactBlock(entry);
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
                &dynamicOperands_);
        }
        if (fall) {
          const CompactAsmBlock *fallBlock = sourceBlock.getFallBlock(&state);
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
        (trackedSignatures[unit->second]->size() > 1 ||
         filteredBaseEntries.count(entry))) {
      fprintf(f, "    case 0x%04x: {\n"
                 "      a2_local_match_t match = a2_local_sparse_resolve("
                 "&s_local_units[%zu], &s_local_states[%zu], s_ram);\n"
                 "      if (match.kind != A2_LOCAL_MATCH) {\n"
                 "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        return;\n"
                 "      }\n"
                 "      switch (match.body) {\n", entry, unit->second, unit->second);
      std::set<size_t> emittedBodies;
      for (const auto &signature : *trackedSignatures[unit->second]) {
        if (!emittedBodies.insert(signature.body).second)
          continue;
        Disas &state = *states_.at(bodyStates.at(entry).at(signature.body));
        const auto *block = state.findCompactBlock(entry);
        const auto split = factored.find(entry);
        if (split != factored.end() &&
            split->second.prefixBodyStates.count(signature.body)) {
          unsigned prefixCycles = 0;
          for (const auto &[pc, instruction] : block->instructions(&state)) {
            if (pc == split->second.split)
              break;
            prefixCycles += cpuInstCycles(instruction.kind, instruction.addrMode);
          }
          fprintf(f, "      case %zu: // [$%04X..$%04X] fall-through prefix\n"
                     "      CYCLES(0x%04x, %u);\n",
                  signature.body, entry, split->second.split - 1, entry, prefixCycles);
          for (const auto &[pc, instruction] : block->instructions(&state)) {
            if (pc == split->second.split)
              break;
            state.printSimpleCInst(
                &writer, pc, instruction,
                dynamicOperands_.count(pc) || state.languageCard_ ||
                    (state.runData_ && state.runData_->firstInstructions),
                &dynamicOperands_);
          }
          fprintf(f, "      s_pc = 0x%04x;\n      break;\n", split->second.split);
        } else {
          state.printSimpleCRange(&writer, *block, &dynamicOperands_,
                                  std::nullopt, signature.body);
        }
      }
      fprintf(f, "      default:\n"
                 "        fprintf(stderr, \"Invalid local body at $%%04X\\n\", s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        return;\n"
                 "      }\n"
                 "      break;\n"
                 "    }\n");
    } else {
      Disas *source = &base;
      if (multipleSources && missingROMEntries.count(entry))
        source = missingROMEntries.at(entry);
      const auto introduced = introducedBlockSources.find(entry);
      if (introduced != introducedBlockSources.end())
        source = introduced->second;
      const CompactAsmBlock *block = source->findCompactBlock(entry);
      if (!block)
        throw std::runtime_error("local generation entry is missing its initial block");
      source->printSimpleCRange(&writer, *block, &dynamicOperands_,
                                unit == trackedEntries.end()
                                    ? std::nullopt : std::optional<size_t>(unit->second));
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
  if (localUnit)
    fprintf(f,
            "      if (a2_local_sparse_resolve(&s_local_units[%zu], &s_local_states[%zu], s_ram).kind "
            "!= A2_LOCAL_MATCH) {\n"
            "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
            "        error_handler(s_pc);\n"
            "        return;\n"
            "      }\n", *localUnit, *localUnit);
  fprintf(f, "      CYCLES(0x%04x, %u);\n", block.addr(), block.baseCycles(this));

  bool fall = false;
  for (const auto &[pc, inst] : block.instructions(this))
    fall = printSimpleCInst(
        f, pc, inst,
        (localDynamicOperands && localDynamicOperands->count(pc)) || languageCard_ ||
            (runData_ && runData_->firstInstructions),
        localDynamicOperands);
  if (fall) {
    const AsmBlock *fallBlock = block.getFallBlock();
    assert(fallBlock && "we fell, so there must be a fall block");
    fprintf(f, "      s_pc = 0x%04x;\n      break;\n", fallBlock->addr());
  }
}

void Disas::printSimpleCRange(
    SimpleCWriter *f,
    const CompactAsmBlock &block,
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
  if (localUnit)
    fprintf(f,
            "      if (a2_local_sparse_resolve(&s_local_units[%zu], &s_local_states[%zu], s_ram).kind "
            "!= A2_LOCAL_MATCH) {\n"
            "        fprintf(stderr, \"Invalid local code at $%%04X\\n\", s_pc);\n"
            "        error_handler(s_pc);\n"
            "        return;\n"
            "      }\n", *localUnit, *localUnit);
  fprintf(f, "      CYCLES(0x%04x, %u);\n", block.addr(), block.baseCycles(this));

  bool fall = false;
  for (const auto &[pc, inst] : block.instructions(this))
    fall = printSimpleCInst(
        f, pc, inst,
        (localDynamicOperands && localDynamicOperands->count(pc)) || languageCard_ ||
            (runData_ && runData_->firstInstructions),
        localDynamicOperands);
  if (fall) {
    const CompactAsmBlock *fallBlock = block.getFallBlock(this);
    assert(fallBlock && "we fell, so there must be a fall block");
    fprintf(f, "      s_pc = 0x%04x;\n      break;\n", fallBlock->addr());
  }
}

bool Disas::printSimpleCInst(
    SimpleCWriter *f,
    uint16_t pc,
    CPUInst inst,
    bool dynamicOperand,
    const std::set<uint16_t> *localDynamicOperands) {
  bool fall = true;
  scSelfModOperand_ = false;
  scDynamicOperand_ = dynamicOperand;
  scPC_ = pc;

  if (localDynamicOperands && localDynamicOperands->count(pc)) {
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
