/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// This module generates a straight-forward 1-to1 mapping from Asm to C, without
/// any optimizations.

#include "Disas.h"
#include "VariantPlan.h"
#include "Timing.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <numeric>

#include "apple2tc/a2io.h"
#include "apple2tc/apple2iodefs.h"
#include "apple2tc/apple2plus_rom.h"
#include "apple2tc/support.h"
#include "nlohmann/json.hpp"

namespace {

using SimpleCCode = std::map<uint16_t, CPUInst>;
using variant_plan::instructionWritesMemory;
using variant_plan::memoryWriteMayHitSuffix;

static bool supportedROMByte(
    bool disk2ROM, bool inputROM, uint16_t initialAddress, uint16_t byte) {
  return (disk2ROM && byte >= 0xC600 && byte <= 0xC6FF) ||
      (!inputROM && byte >= 0xD000) ||
      (inputROM && byte >= initialAddress);
}

static bool blockSizeMismatch(const CompactAsmBlock *baseBlock, const CompactAsmBlock &block) {
  return !baseBlock || baseBlock->size() != block.size();
}

/// Whether a body planned from \p state emits the observed instruction at \p pc.
/// The opcode and non-dynamic operand bytes must be mapped and equal to the
/// observation; dynamic operands are read from RAM at run time, so their values
/// are not compared.
static bool stateEmitsObservation(
    const Disas &state, uint16_t pc, const CPUInst &planned, const ObservedInstruction &observed,
    const std::set<uint16_t> &dynamicOperands) {
  const CPUInst observedInst = decodeInst(pc, observed.bytes);
  if (planned.kind != observedInst.kind || planned.addrMode != observedInst.addrMode ||
      planned.size != observedInst.size)
    return false;
  for (unsigned offset = 0; offset < observedInst.size; ++offset) {
    if (offset && dynamicOperands.count(pc))
      continue;
    const uint32_t address = static_cast<uint32_t>(pc) + offset;
    if (address > 0xFFFF)
      return false;
    const auto addr = static_cast<uint16_t>(address);
    if (!state.memoryWritability(addr) || state.peek(addr) != observed.bytes.d[offset])
      return false;
  }
  return true;
}

/// Mark each entry whose planned bodies contain a first-observed instruction that
/// no planned body of the same source file can emit. Source files are grouped by
/// run-data path, so an observation is checked against that file's states only.
static void markUnmaterializedFirstObservations(
    const std::vector<Disas *> &states, const variant_plan::Planner &planner,
    const std::set<uint16_t> &dynamicOperands,
    const std::function<void(uint16_t, const std::string &)> &markUnsupported,
    const std::function<bool(uint16_t, const ObservedInstruction &)> &considerObservation = {}) {
  struct Site {
    size_t stateIndex;
    uint16_t entry;
    CPUInst inst;
  };
  std::map<std::string, std::vector<size_t>> sourceStates;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex)
    sourceStates[states[stateIndex]->runDataPath()].push_back(stateIndex);

  for (const auto &[path, indexes] : sourceStates) {
    (void)path;
    const RuntimeData *recording = states[indexes.front()]->getRunData();
    if (!recording || !recording->firstInstructions)
      continue;

    std::map<uint16_t, std::vector<Site>> sitesByPC;
    for (size_t stateIndex : indexes)
      for (const auto &virtualBlock : planner.virtualBlocks[stateIndex]) {
        const auto range = planner.instructionRange(stateIndex, virtualBlock);
        for (auto it = range.first; it != range.second; ++it)
          sitesByPC[it->first].push_back({stateIndex, virtualBlock.entry, it->second});
      }

    for (const auto &[pc, observed] : *recording->firstInstructions) {
      if (considerObservation && !considerObservation(pc, observed))
        continue;
      const auto sites = sitesByPC.find(pc);
      if (sites == sitesByPC.end())
        continue;
      bool materialized = false;
      std::set<uint16_t> affectedEntries;
      for (const Site &site : sites->second) {
        affectedEntries.insert(site.entry);
        materialized |= stateEmitsObservation(
            *states[site.stateIndex], pc, site.inst, observed, dynamicOperands);
      }
      if (materialized)
        continue;
      for (uint16_t entry : affectedEntries)
        markUnsupported(entry, "unmaterialized first observation");
    }
  }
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
    const CompactAsmBlock &sourceBlock, const variant_plan::OpcodeEvidence &evidence,
    const std::set<uint16_t> &dynamicOperands);

void Disas::printSimpleCPrologue(FILE *f, std::optional<bool> disk2ROM) {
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
  fprintf(f, "}\n");
}

/// Generation output starts from the recorded starting RAM, not from the planning
/// image. The planning image also holds bytes seeded from first-observed
/// instructions that the program has not loaded yet, and a program may read
/// those addresses before it loads them. The host fills RAM with $FF before
/// init_emulated() runs, so only runs of other bytes are emitted.
static std::vector<std::pair<uint16_t, uint16_t>> recordedStartRuns(
    const std::vector<uint8_t> &mainRAM) {
  std::vector<std::pair<uint16_t, uint16_t>> runs;
  const unsigned size = static_cast<unsigned>(mainRAM.size());
  for (unsigned addr = 0; addr < size;) {
    if (mainRAM[addr] == 0xFF) {
      ++addr;
      continue;
    }
    const unsigned from = addr;
    unsigned end = addr + 1;
    // Absorb short runs of $FF; separate memcpy ranges cost more than the bytes.
    for (unsigned scan = end; scan < size && scan - end < 8; ++scan)
      if (mainRAM[scan] != 0xFF)
        end = scan + 1;
    addr = end;
    runs.emplace_back(static_cast<uint16_t>(from), static_cast<uint16_t>(end - from));
  }
  return runs;
}

std::vector<Disas::StartRange> Disas::startImage() const {
  std::vector<StartRange> image;
  if (!useRecordedStartRAM()) {
    for (const auto &mr : memRanges_)
      image.push_back({mr.from, static_cast<unsigned>(mr.to - mr.from + 1), nullptr});
    return image;
  }
  const auto &mainRAM = runData_->languageCardStart->mainRAM;
  for (const auto &[from, len] : recordedStartRuns(mainRAM))
    image.push_back({from, len, mainRAM.data() + from});
  for (const auto &mr : memRanges_)
    if (mr.from >= 0xC000)
      image.push_back({mr.from, static_cast<unsigned>(mr.to - mr.from + 1), nullptr});
  return image;
}

bool Disas::useRecordedStartRAM() const {
  return generationMode_ && !languageCard_ && runData_ && runData_->languageCardStart &&
      !runData_->languageCardStart->powerOn && runData_->languageCardStart->mainRAM.size() == 0xC000;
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
  for (const auto &mr : startImage()) {
    if (languageCard_ && !runData_->languageCardStart->powerOn)
      continue;
    fprintf(f, "static const uint8_t s_mem_%04x[0x%04x];\n", mr.from, mr.len);
  }
}

void Disas::printMemoryInitialization(FILE *f) {
  if (languageCard_) {
    const auto &start = *runData_->languageCardStart;
    if (start.powerOn)
      fprintf(f, "  io_load_rom(s_language_card_rom, 0x3000);\n");
    else
      fprintf(f, "  io_restore_language_card_latched(s_language_card_state, %u, %u, %u, %u);\n",
              (unsigned)start.readRom, start.bank, (unsigned)start.writeProtected,
              (unsigned)start.prewrite);
    if (!start.powerOn)
      fprintf(f, "  memcpy(s_ram, s_initial_ram, 0xc000);\n");
  }
  for (const auto &mr : startImage()) {
    if (languageCard_ &&
        (!runData_->languageCardStart->powerOn || mr.from >= 0xD000))
      continue;
    fprintf(f, "  memcpy(s_ram + 0x%04x, s_mem_%04x, 0x%04x);\n", mr.from, mr.from, mr.len);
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
  for (const auto &mr : startImage()) {
    if (languageCard_ && !runData_->languageCardStart->powerOn)
      continue;
    const unsigned len = mr.len;
    fprintf(f, "static const uint8_t s_mem_%04x[0x%04x] = {", mr.from, len);
    for (unsigned i = 0; i != len; ++i) {
      if (i % 16 == 0)
        fprintf(f, "\n  ");
      else
        fputc(' ', f);
      fprintf(f, "0x%02X", mr.recorded ? mr.recorded[i] : peek(static_cast<uint16_t>(mr.from + i)));
      if (i != len - 1)
        fputc(',', f);
    }
    fputc('\n', f);
    fprintf(f, "};\n");
  }
}

void Disas::printSimpleC(FILE *f) {
  printSimpleCPrologue(f);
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
    printSimpleCRange(f, block);
  }

  fprintf(f, "    default:\n");
  fprintf(f, "      fprintf(stderr, \"Unknown code address: $%%04X\\n\", s_pc);\n");
  fprintf(f, "      error_handler(s_pc);\n");
  fprintf(f, "    }\n");
  fprintf(f, "  }\n");
  fprintf(f, "}\n");

  printSimpleCEpilogue(f);
}

// Planning inputs and results for one unit of generated code (plan section 4.7).
// The structs hold no FILE * or C text so that another backend can consume them.
struct UnitSpec {
  std::vector<size_t> stateIndexes; // ascending global state order
  std::optional<size_t> region;     // empty for the common unit
  uint32_t version = 0;
  std::function<bool(uint16_t)> ownsEntry; // entry PC ownership; empty owns everything
  /// Evidence to plan with instead of collecting it from the unit's states
  /// (region units derive theirs from the common unit's, section 4.7).
  std::optional<variant_plan::OpcodeEvidence> evidence;
  /// Dynamic operands of the common unit that apply to this unit as well.
  const std::set<uint16_t> *extraDynamicOperands = nullptr;
  /// Which first-observed instructions count for this unit; empty means all.
  std::function<bool(uint16_t, const ObservedInstruction &)> considerObservation;
  /// Common unit only: whether an address is inside a replacement region.
  std::function<bool(uint16_t)> inReplacementRegion;
  /// Language-card store unit (plan 5.5): upper variant bytes are planned per
  /// store, so the legacy "at or above $C000" reason applies to $C000-$CFFF only.
  bool storeUnit = false;
  /// Store unit whose bytes cannot change (the card ROM): no entry-opcode check.
  bool immutableStore = false;
  /// Common unit when store units exist: upper-memory evidence belongs to them.
  bool dropUpperEvidence = false;
};

struct UnitContext {
  uint16_t initialAddress;
  const std::vector<uint8_t> &initialBytes;
  const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence;
  bool disk2ROM;
  bool inputROM;
};

struct UnitPlan {
  std::vector<Disas *> states;
  variant_plan::OpcodeEvidence sharedEvidence;
  std::set<uint16_t> dynamicOperands;
  uint64_t stateCodeEntries = 0;
  variant_plan::DynamicOperandStats dynamicOperandStats;
  decltype(variant_plan::variableSites(std::declval<const variant_plan::OpcodeEvidence &>()))
      variableSites;
  variant_plan::Planner planner;
  variant_plan::BodyInventory bodies;
  variant_plan::SiteTableInventory siteTables;
  std::map<uint16_t, std::string> unsupported;
  std::map<uint16_t, uint8_t> fixedEntryOpcodes;
  std::map<uint16_t, Disas *> missingROMEntries;
  std::map<uint16_t, Disas *> introducedBlockSources;
  Disas *base = nullptr; // the unit's first state
};

struct EmitHooks {
  /// Addresses whose stores force a signature recheck (region units only).
  const std::vector<uint16_t> *recheckSites = nullptr;
  /// Entries emitted by this unit; empty means all.
  std::function<bool(uint16_t)> ownsEntry;
  /// Statement that leaves the emitted function after error_handler().
  std::string returnStatement = "return;";
  /// Store units (plan 5.6): variant bytes are read with the mapping in force,
  /// and an instruction that may change the mapping ends the block when the
  /// mapping after it is another store. storeId is that store's UPPER_STORE_*.
  bool storeUnit = false;
  int storeId = -1;
};

static UnitPlan planUnit(
    const std::vector<Disas *> &states, const UnitSpec &spec, const UnitContext &context) {
  const auto owns = [&](uint16_t entry) { return !spec.ownsEntry || spec.ownsEntry(entry); };
  UnitPlan unit;
  unit.states = states;
  variant_plan::OpcodeEvidence &sharedEvidence = unit.sharedEvidence;
  if (spec.evidence) {
    sharedEvidence = *spec.evidence;
  } else {
    a2tc_timing::Timer timing("opcode evidence");
    sharedEvidence =
        variant_plan::collectOpcodeEvidence(
            states, context.streamedOpcodeEvidence, context.initialAddress, context.initialBytes);
    timing.report();
  }
  if (spec.dropUpperEvidence) {
    // Upper PCs are CPU-keyed here and mix ROM and card RAM; each store unit
    // collects its own (plan T2).
    sharedEvidence.changedOpcodes.erase(sharedEvidence.changedOpcodes.lower_bound(0xD000),
                                        sharedEvidence.changedOpcodes.end());
    sharedEvidence.executedOpcodes.erase(sharedEvidence.executedOpcodes.lower_bound(0xD000),
                                         sharedEvidence.executedOpcodes.end());
  }
  std::set<uint16_t> &dynamicOperands = unit.dynamicOperands;
  uint64_t &stateCodeEntries = unit.stateCodeEntries;
  variant_plan::DynamicOperandStats &dynamicOperandStats = unit.dynamicOperandStats;
  {
    a2tc_timing::Timer timing("dynamic operands");
    dynamicOperands = variant_plan::computeDynamicOperands(
        states, &dynamicOperandStats);
    if (spec.extraDynamicOperands)
      dynamicOperands.insert(spec.extraDynamicOperands->begin(), spec.extraDynamicOperands->end());
    timing.report();
  }
  unit.variableSites = variant_plan::variableSites(sharedEvidence, spec.storeUnit);
  const auto &variableSites = unit.variableSites;
  variant_plan::Planner &planner = unit.planner;
  {
    a2tc_timing::Timer timing("virtual blocks");
    planner =
        variant_plan::collectVirtualBlocks(states, variableSites, dynamicOperands, spec.ownsEntry);
    timing.report();
  }
  variant_plan::BodyInventory &bodies = unit.bodies;
  {
    a2tc_timing::Timer timing("body intern");
    bodies = variant_plan::internBodies(states, planner, dynamicOperands);
    timing.report();
  }
  variant_plan::SiteTableInventory &siteTables = unit.siteTables;
  {
    a2tc_timing::Timer timing("site tables");
    siteTables = variant_plan::buildSiteTables(
        states, planner, bodies, variableSites, dynamicOperands, sharedEvidence);
    timing.report();
  }
  a2tc_timing::Timer safetyTiming("generation safety");
  const bool multipleSources = std::any_of(states.begin(), states.end(), [&](const Disas *state) {
    return state->runDataPath() != states.front()->runDataPath();
  });
  std::map<uint16_t, std::string> &unsupported = unit.unsupported;
  std::map<uint16_t, std::set<uint8_t>> entryOpcodes;
  for (size_t stateIndex = 0; stateIndex < states.size(); ++stateIndex)
    for (const auto &virtualBlock : planner.virtualBlocks[stateIndex])
      if (states[stateIndex]->canDecodeCode(virtualBlock.entry)) {
        const uint8_t opcode = states[stateIndex]->peek(virtualBlock.entry);
        if (variant_plan::isUnexecutedUnmappedEntryOpcode(
                sharedEvidence, virtualBlock.entry,
                states[stateIndex]->memoryWritability(virtualBlock.entry).has_value(), opcode))
          continue;
        entryOpcodes[virtualBlock.entry].insert(opcode);
      }

  const auto markUnsupported = [&](uint16_t entry, const std::string &reason) {
    unsupported.try_emplace(entry, reason);
  };
  Disas &base = *states.front();
  unit.base = &base;
  std::map<uint16_t, Disas *> &missingROMEntries = unit.missingROMEntries;
  std::map<uint16_t, Disas *> &introducedBlockSources = unit.introducedBlockSources;
  std::map<uint16_t, std::pair<Disas *, const CompactAsmBlock *>> introducedBlocks;
  std::set<uint16_t> checkedIntroducedEntries;
  std::set<uint16_t> baseMismatchEntries;
  for (Disas *state : states)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(entry) || !owns(entry))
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

  std::map<uint16_t, uint8_t> &fixedEntryOpcodes = unit.fixedEntryOpcodes;
  for (const auto &[entry, opcodes] : entryOpcodes) {
    if (spec.immutableStore || variableSites.count(entry))
      continue;
    if (entry >= 0xC000 && !spec.storeUnit)
      continue;
    if (opcodes.size() != 1)
      markUnsupported(entry, "unrecorded entry opcode variation");
    else
      fixedEntryOpcodes.emplace(entry, *opcodes.begin());
  }
  for (Disas *state : states)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      const uint16_t entry = static_cast<uint16_t>(block.addr());
      if (!state->canDecodeCode(entry) || !owns(entry))
        continue;
      if (entry >= 0xC000 &&
          !supportedROMByte(context.disk2ROM, context.inputROM, context.initialAddress, entry))
        markUnsupported(entry, "unsupported ROM/I-O entry");
      for (const auto &[pc, instruction] : block.instructions(state)) {
        // Store units: an operand variant is read at run time, so its recorded
        // operand bytes need not match this state (plan 5.5).
        const bool operandVariant = spec.storeUnit && dynamicOperands.count(pc) != 0;
        if (entry >= 0xC000 && !operandVariant && !state->observedCodeMatches(pc, instruction))
          markUnsupported(entry, "observed code byte mismatch");
        for (unsigned offset = 0; offset < instruction.size; ++offset) {
          const uint16_t address = static_cast<uint16_t>(pc + offset);
          if (spec.inReplacementRegion && spec.inReplacementRegion(address))
            markUnsupported(entry, "block crosses replacement region boundary");
          if (entry >= 0xC000 &&
              !supportedROMByte(context.disk2ROM, context.inputROM, context.initialAddress, address))
            markUnsupported(entry, "unsupported ROM/I-O instruction byte");
          const bool legacyUpper = spec.storeUnit ? address < 0xD000 : address >= 0xC000;
          if (address >= 0xC000 && legacyUpper && sharedEvidence.changedOpcodes.count(address) &&
              (offset == 0 || !dynamicOperands.count(pc)))
            markUnsupported(entry, "variant byte at or above $C000");
        }
      }
    }
  if (multipleSources)
    markUnmaterializedFirstObservations(
        states, planner, dynamicOperands, markUnsupported, spec.considerObservation);
  for (const auto &[entry, source] : introducedBlocks) {
    if (unsupported.count(entry))
      continue;
    const auto table = siteTables.entries.find(entry);
    if (table != siteTables.entries.end() &&
        table->second.kind == variant_plan::SiteTableKind::Table)
      continue;
    if (!introducedBlockIsStable(base, states, *source.first, *source.second, sharedEvidence,
                                  dynamicOperands))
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

  safetyTiming.report();
  return unit;
}

static void emitUnitTables(FILE *f, const UnitPlan &unit, const std::string &prefix) {
  for (const auto &[entry, table] : unit.siteTables.entries) {
    if (table.kind != variant_plan::SiteTableKind::Table || unit.unsupported.count(entry))
      continue;

    const std::string suffix = prefix + format("%04x", entry);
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
}

static void emitUnitCases(
    FILE *f, const UnitPlan &unit, const std::string &prefix, const EmitHooks &hooks) {
  const auto emitBody = [&](int bodyId) {
    if (bodyId < 0 || static_cast<size_t>(bodyId) >= unit.bodies.bodySource.size())
      throw std::runtime_error("variant table references an unknown body");
    const auto &source = unit.bodies.bodySource[static_cast<size_t>(bodyId)];
    Disas &state = *unit.states.at(source.stateIndex);
    const auto &virtualBlock =
        unit.planner.virtualBlocks.at(source.stateIndex).at(source.virtualBlockIndex);
    const auto &instructions =
        unit.planner.sourceInstructions(source.stateIndex, virtualBlock.sourceSlot);
    unit.planner.instructionRange(source.stateIndex, virtualBlock);
    const CompactAsmBlock *sourceBlock = state.findCompactBlock(virtualBlock.sourceBlock);
    if (unit.missingROMEntries.count(virtualBlock.sourceBlock) &&
        (!sourceBlock ||
         !unit.missingROMEntries.at(virtualBlock.sourceBlock)
              ->findCompactBlock(virtualBlock.sourceBlock)))
      throw std::runtime_error("ROM variant body has no recorded source block");
    if (unit.introducedBlockSources.count(virtualBlock.sourceBlock) &&
        (!sourceBlock ||
         !unit.introducedBlockSources.at(virtualBlock.sourceBlock)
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
      fallsThrough =
          state.printSimpleCInst(f, pc, instruction, &unit.dynamicOperands);
      // A store inside a region that may change the region's signature: the
      // next block re-checks that this version is still the one running.
      if (hooks.recheckSites && instruction.kind != CPUInstKind::JSR &&
          instruction.kind != CPUInstKind::BRK &&
          variant_plan::instructionWritesMemory(instruction) &&
          variant_plan::memoryWriteMayHitSuffix(instruction, *hooks.recheckSites))
        fprintf(f, "      recheck = true;\n");
      // A store unit (plan 5.6): if this instruction may switch the mapping and
      // the next instruction is no longer in this store, leave the store now.
      // The cycles of the instructions not executed are given back.
      const size_t next = i + 1;
      if (hooks.storeUnit && fallsThrough && next < virtualBlock.instructionEnd &&
          variant_plan::mayAccessLanguageCardSwitch(instruction, unit.dynamicOperands.count(pc) != 0)) {
        unsigned remaining = 0;
        for (size_t j = next; j < virtualBlock.instructionEnd; ++j)
          if (instructions[j].second.kind != CPUInstKind::INVALID)
            remaining += cpuInstCycles(instructions[j].second.kind,
                                       instructions[j].second.addrMode);
        const uint16_t nextPC = instructions[next].first;
        fprintf(f, "      s_upper_rechecks++;\n"
                   "      if (upper_read_store(0x%04x) != %d) {\n"
                   "        s_upper_recheck_exits++;\n"
                   "        s_cycles -= %u;\n"
                   "        s_remaining_cycles += %u;\n"
                   "        s_pc = 0x%04x;\n"
                   "        return true;\n"
                   "      }\n",
                nextPC, hooks.storeId, remaining, remaining, nextPC);
      }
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

  for (const auto &[entry, table] : unit.siteTables.entries) {
    if (hooks.ownsEntry && !hooks.ownsEntry(entry))
      continue;
    if (unit.unsupported.count(entry) || table.kind == variant_plan::SiteTableKind::Unsupported) {
      fprintf(f, "    case 0x%04x:\n"
                 "      fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", s_pc);\n"
                 "      error_handler(s_pc);\n"
                 "      %s\n",
              entry, hooks.returnStatement.c_str());
      continue;
    }
    if (table.kind == variant_plan::SiteTableKind::Plain) {
      if (!table.plainBody)
        throw std::runtime_error("plain variant entry has no body");
      fprintf(f, "    case 0x%04x: {\n", entry);
      emitBody(*table.plainBody);
      fprintf(f, "    }\n");
      continue;
    }

    const std::string suffix = prefix + format("%04x", entry);
    fprintf(f, "    case 0x%04x: {\n", entry);
    if (const auto opcode = unit.fixedEntryOpcodes.find(entry);
        opcode != unit.fixedEntryOpcodes.end())
      fprintf(f, "      if (%s != 0x%02x) {\n"
                 "        fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", "
                 "s_pc);\n"
                 "        error_handler(s_pc);\n"
                 "        %s\n"
                 "      }\n",
              format(hooks.storeUnit ? "ram_peek(0x%04x)" : "s_ram[0x%04x]", entry).c_str(),
              opcode->second, hooks.returnStatement.c_str());
    fprintf(f, "      switch (%s(s_sites_%s, %zu, s_values_%s, "
               "s_bodies_%s, %zu)) {\n",
            hooks.storeUnit ? "select_variant_upper" : "select_variant",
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
               "        %s\n"
               "      }\n"
               "      break;\n"
               "    }\n",
            hooks.returnStatement.c_str());
  }
}

/// Opcode evidence for version \p version of region \p regionIndex (plan 4.7):
/// the common unit's evidence with the region's variation reduced to what the
/// version's own states, generations and image bytes show.
static variant_plan::OpcodeEvidence regionUnitEvidence(
    const std::vector<Disas *> &unitStates, const replacement_regions::Plan &plan,
    size_t regionIndex, uint32_t version, const UnitPlan &common, const UnitContext &context) {
  const replacement_regions::Region &region = plan.regions.at(regionIndex);
  const auto inCandidates = [&](uint16_t pc) {
    return pc >= region.lo && pc <= region.hi && common.sharedEvidence.changedOpcodes.count(pc);
  };
  std::map<uint16_t, std::set<uint8_t>> local, recording;
  // 1. opcodes in the unit's own decoded blocks
  for (const Disas *state : unitStates)
    for (auto handle : state->compactBlocks()) {
      const auto &block = state->compactBlock(handle);
      if (!state->canDecodeCode(static_cast<uint16_t>(block.addr())))
        continue;
      for (const auto &[pc, inst] : block.instructions(state)) {
        (void)inst;
        if (inCandidates(pc) && state->memoryWritability(pc).has_value())
          local[pc].insert(state->peek(pc));
      }
    }
  std::map<std::string, const RuntimeData *> runDataBySource;
  for (const Disas *state : unitStates)
    if (state->getRunData())
      runDataBySource.emplace(state->runDataPath(), state->getRunData());
  for (const auto &[path, runData] : runDataBySource) {
    // 2. bytes written by generations of this version's epochs
    for (size_t g = 0; g < runData->generations.size(); ++g) {
      if (plan.versionOf(regionIndex, path, static_cast<uint32_t>(g)) != version)
        continue;
      for (const auto &segment : runData->generations[g].code)
        for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
          const uint16_t address = static_cast<uint16_t>(segment.addr + offset);
          if (inCandidates(address))
            local[address].insert(segment.bytes[offset]);
        }
    }
    // 3. recording-wide opcodes (kept only where no version explains them)
    for (const auto &[pc, values] : runData->instructionEvidence.opcodes)
      if (inCandidates(pc))
        recording[pc].insert(values.begin(), values.end());
    if (runData->firstInstructions)
      for (const auto &[pc, instruction] : *runData->firstInstructions)
        if (inCandidates(pc))
          recording[pc].insert(instruction.bytes.d[0]);
  }
  for (const auto &[pc, values] : context.streamedOpcodeEvidence)
    if (inCandidates(pc))
      recording[pc].insert(values.begin(), values.end());
  // 4. the input image byte, for a version that was present from the start
  const auto &provenance = region.versions.at(version).provenance;
  const bool fromStart = std::any_of(provenance.begin(), provenance.end(), [](const auto &entry) {
    return std::get<1>(entry) == 0;
  });
  if (fromStart)
    for (const auto &[pc, values] : common.sharedEvidence.changedOpcodes) {
      (void)values;
      const size_t offset = static_cast<size_t>(pc) - context.initialAddress;
      if (inCandidates(pc) && pc >= context.initialAddress && offset < context.initialBytes.size())
        local[pc].insert(context.initialBytes[offset]);
    }
  std::vector<std::vector<int16_t>> contents;
  for (const auto &candidate : region.versions)
    contents.push_back(candidate.content);
  return variant_plan::deriveRegionEvidence(
      common.sharedEvidence, region.lo, region.hi, local, recording, contents, version);
}

/// Opcode evidence for one card store (plan 5.5, T2): only what that store's
/// own recorded executions, tagged segments and views show. A PC where ROM and
/// card RAM hold different opcodes is not variable inside either store.
static variant_plan::OpcodeEvidence storeUnitEvidence(
    const std::vector<Disas *> &unitStates, int storeId) {
  variant_plan::OpcodeEvidence evidence;
  std::map<uint16_t, std::set<uint8_t>> values;
  const auto addExecuted = [&](uint16_t pc, uint8_t opcode) {
    values[pc].insert(opcode);
    evidence.executedOpcodes[pc].insert(opcode);
  };
  std::map<std::string, const RuntimeData *> runDataBySource;
  for (const Disas *state : unitStates)
    if (state->getRunData())
      runDataBySource.emplace(state->runDataPath(), state->getRunData());
  for (const auto &[path, runData] : runDataBySource) {
    (void)path;
    for (const auto &[key, observed] : runData->upperFirstInstructions)
      if (key.first == storeId)
        addExecuted(key.second, observed.bytes.d[0]);
    for (const auto &[key, opcodes] : runData->upperVariantOpcodes)
      if (key.first == storeId)
        for (uint8_t opcode : opcodes)
          addExecuted(key.second, opcode);
  }
  if (storeId != A2_LC_STORE_ROM) {
    for (const Disas *state : unitStates)
      for (auto handle : state->compactBlocks()) {
        const auto &block = state->compactBlock(handle);
        if (!state->canDecodeCode(static_cast<uint16_t>(block.addr())))
          continue;
        for (const auto &[pc, inst] : block.instructions(state)) {
          (void)inst;
          if (pc >= 0xD000 && values.count(pc))
            values[pc].insert(state->peek(pc));
        }
      }
    for (const auto &[path, runData] : runDataBySource) {
      (void)path;
      for (const auto &generation : runData->generations)
        for (const auto &segment : generation.code) {
          if (segment.store != storeId)
            continue;
          for (size_t offset = 0; offset < segment.bytes.size(); ++offset) {
            const auto found = values.find(static_cast<uint16_t>(segment.addr + offset));
            if (found != values.end())
              found->second.insert(segment.bytes[offset]);
          }
        }
    }
  }
  for (auto &[pc, opcodes] : values)
    if (opcodes.size() > 1)
      evidence.changedOpcodes.emplace(pc, std::move(opcodes));
  return evidence;
}

struct RegionUnits {
  size_t regionIndex;
  variant_plan::RegionSignature signature;
  /// Planned units by version id; absent for versions without states.
  std::map<uint32_t, UnitPlan> units;
};

static std::string baseName(const std::string &path) {
  const size_t slash = path.find_last_of("/\\");
  return slash == std::string::npos ? path : path.substr(slash + 1);
}

/// Emits signature tables, version functions and the dispatcher of one region
/// (plan section 4.9).
static void emitRegion(
    FILE *f, const RegionUnits &entry, const replacement_regions::Region &region) {
  const auto &signature = entry.signature;
  const std::string name = format("%04x", region.lo);
  const std::string sites = "s_region_" + name + "_sites";
  const std::string values = "s_region_" + name + "_values";
  const std::string versions = "s_region_" + name + "_versions";
  const std::string select = format(
      "select_variant(%s, %zu, %s, %s, %zu)", sites.c_str(), signature.sites.size(),
      values.c_str(), versions.c_str(), signature.rowVersions.size());

  fprintf(f, "\n/* Replacement region $%04X-$%04X (%zu versions)\n", region.lo, region.hi,
          region.versions.size());
  for (size_t v = 0; v < region.versions.size(); ++v) {
    const auto &version = region.versions[v];
    fprintf(f, " *   version %zu: %s\n", v,
            version.installed ? "installed" : "not installed: no code executed here");
    for (const auto &[path, generation, writerPC] : version.provenance) {
      const auto epochs = region.epochsBySource.find(path);
      uint32_t eventBytes = 0, folds = 0;
      if (epochs != region.epochsBySource.end())
        for (const auto &epoch : epochs->second)
          if (epoch.startGeneration == generation && epoch.version == v) {
            eventBytes = epoch.eventBytes;
            folds = epoch.foldCount;
          }
      if (generation == 0)
        fprintf(f, " *     from the start of %s\n", baseName(path).c_str());
      else
        fprintf(f, " *     generation %u of %s, writer PC $%04X, %u changed bytes, %u folded\n",
                generation, baseName(path).c_str(), writerPC, eventBytes, folds);
    }
  }
  fprintf(f, " */\n");
  fprintf(f, "static const uint16_t %s[] = {", sites.c_str());
  for (uint16_t site : signature.sites)
    fprintf(f, "0x%04x,", site);
  fprintf(f, "};\nstatic const uint8_t %s[] = {", values.c_str());
  for (size_t row = 0; row < signature.rowVersions.size(); ++row) {
    for (size_t site = 0; site < signature.sites.size(); ++site)
      fprintf(f, "0x%02x,", signature.values[row * signature.sites.size() + site]);
    if (row + 1 != signature.rowVersions.size())
      fprintf(f, "\n");
  }
  fprintf(f, "};\nstatic const int %s[] = {", versions.c_str());
  for (int version : signature.rowVersions)
    fprintf(f, "%d,", version);
  fprintf(f, "};\n");

  const unsigned span = region.hi - region.lo;
  for (const auto &[version, unit] : entry.units) {
    const std::string prefix = format("r%04xv%u_", region.lo, version);
    emitUnitTables(f, unit, prefix);
    fprintf(f, "\nstatic bool region_%s_v%u(void) {\n", name.c_str(), version);
    fprintf(f, "  bool branchTarget = true;\n");
    fprintf(f, "  bool recheck = false;\n");
    fprintf(f, "  (void)branchTarget;\n");
    fprintf(f, "  while (s_remaining_cycles > 0) {\n");
    fprintf(f, "    uint16_t tmp16;\n");
    fprintf(f, "    uint8_t tmp;\n");
    fprintf(f, "    (void)tmp16;\n");
    fprintf(f, "    (void)tmp;\n");
    fprintf(f, "    if (recheck) {\n");
    fprintf(f, "      recheck = false;\n");
    fprintf(f, "      if (%s != %u)\n", select.c_str(), version);
    fprintf(f, "        return true; /* contents changed: re-dispatch */\n");
    fprintf(f, "    }\n");
    fprintf(f, "    switch (s_pc) {\n");
    EmitHooks hooks;
    hooks.recheckSites = &signature.sites;
    hooks.returnStatement = "return false;";
    hooks.ownsEntry = [lo = region.lo, hi = region.hi](uint16_t pc) { return pc >= lo && pc <= hi; };
    emitUnitCases(f, unit, prefix, hooks);
    fprintf(f, "    default:\n");
    fprintf(f, "      if ((uint16_t)(s_pc - 0x%04x) <= 0x%04x) {\n", region.lo, span);
    fprintf(f, "        fprintf(stderr, \"Unknown code address in region $%04X version %u: $%%04X\\n\", s_pc);\n",
            region.lo, version);
    fprintf(f, "        error_handler(s_pc);\n");
    fprintf(f, "        return false;\n");
    fprintf(f, "      }\n");
    fprintf(f, "      return true; /* left the region */\n");
    fprintf(f, "    }\n");
    fprintf(f, "  }\n");
    fprintf(f, "  return true;\n");
    fprintf(f, "}\n");
  }

  fprintf(f, "\nstatic bool region_%s(void) {\n", name.c_str());
  fprintf(f, "  switch (%s) {\n", select.c_str());
  for (const auto &[version, unit] : entry.units) {
    (void)unit;
    fprintf(f, "  case %u:\n    return region_%s_v%u();\n", version, name.c_str(), version);
  }
  for (int version : signature.rowVersions) {
    if (entry.units.count(static_cast<uint32_t>(version)))
      continue;
    if (!region.versions[version].installed)
      fprintf(f, "  case %d:\n"
                 "    fprintf(stderr, \"Replacement region $%04X-$%04X entered before installation "
                 "at $%%04X\\n\", s_pc);\n"
                 "    error_handler(s_pc);\n"
                 "    return false;\n",
              version, region.lo, region.hi);
  }
  fprintf(f, "  default:\n"
             "    fprintf(stderr, \"Unknown replacement region contents at $%%04X\\n\", s_pc);\n"
             "    error_handler(s_pc);\n"
             "    return false;\n"
             "  }\n"
             "}\n");
}

/// One language-card store unit (plan 5.5): the bodies planned from the store's
/// views and the function that runs them while the mapping selects the store.
struct StoreUnitPlan {
  int storeId = 0;     // UPPER_STORE_* value the mapping reports
  std::string name;    // "rom", "bank1", "bank2" or "high"
  std::string prefix;  // prefix of the variant tables and cases
  std::function<bool(uint16_t)> owns;
  UnitPlan unit;
};

/// A store function runs while the mapping selects its store. It returns true to
/// leave the store (the caller re-dispatches on s_pc) and false after an error.
///
/// Invariant at the top of the loop: the mapping selects this store for s_pc.
/// upper_dispatch() establishes it on entry, and the check after each block
/// keeps it, so the mapping is read once per block and not again on entry or
/// in `default` (plan Gate 4). A pc the store does not record therefore fails
/// closed; a pc that the mapping gives to another store (or main RAM) leaves.
static void emitStoreUnit(FILE *f, const StoreUnitPlan &store) {
  emitUnitTables(f, store.unit, store.prefix);
  fprintf(f, "\nstatic bool store_%s(void) {\n", store.name.c_str());
  fprintf(f, "  bool branchTarget = true;\n");
  fprintf(f, "  (void)branchTarget;\n");
  fprintf(f, "  /* upper_dispatch() selected this store for s_pc. */\n");
  fprintf(f, "  while (s_remaining_cycles > 0) {\n");
  fprintf(f, "    uint16_t tmp16;\n");
  fprintf(f, "    uint8_t tmp;\n");
  fprintf(f, "    (void)tmp16;\n");
  fprintf(f, "    (void)tmp;\n");
  fprintf(f, "    switch (s_pc) {\n");
  EmitHooks hooks;
  hooks.ownsEntry = store.owns;
  hooks.returnStatement = "return false;";
  hooks.storeUnit = true;
  hooks.storeId = store.storeId;
  emitUnitCases(f, store.unit, store.prefix, hooks);
  fprintf(f, "    default:\n");
  fprintf(f, "      fprintf(stderr, \"Unrecorded code in language-card store %s at $%%04X\\n\", "
             "s_pc);\n",
          store.name.c_str());
  fprintf(f, "      error_handler(s_pc);\n"
             "      return false;\n"
             "    }\n");
  fprintf(f, "    s_upper_rechecks++;\n");
  fprintf(f, "    if (upper_read_store(s_pc) != %d) {\n", store.storeId);
  fprintf(f, "      s_upper_recheck_exits++;\n");
  fprintf(f, "      return true; /* the next pc is in another store or main RAM */\n");
  fprintf(f, "    }\n");
  fprintf(f, "  }\n"
             "  return true;\n"
             "}\n");
}

/// The upper-memory dispatcher (plan 5.6): runs the store function for the
/// mapping's store at s_pc. A store with no unit fails closed.
static void emitUpperDispatch(FILE *f, const std::vector<StoreUnitPlan> &stores) {
  fprintf(f, "\nstatic bool upper_dispatch(void) {\n");
  fprintf(f, "  bool ok = false;\n");
  fprintf(f, "  const int before = s_remaining_cycles;\n");
  fprintf(f, "  s_upper_dispatches++;\n");
  fprintf(f, "  switch (upper_read_store(s_pc)) {\n");
  for (const StoreUnitPlan &store : stores)
    fprintf(f, "  case %d:\n    ok = store_%s();\n    break;\n", store.storeId,
            store.name.c_str());
  fprintf(f, "  default:\n"
             "    fprintf(stderr, \"Unrecorded language-card mapping at $%%04X\\n\", s_pc);\n"
             "    error_handler(s_pc);\n"
             "    return false;\n"
             "  }\n"
             "  if (before > s_remaining_cycles)\n"
             "    s_upper_cycles += (uint64_t)(before - s_remaining_cycles);\n"
             "  return ok;\n"
             "}\n");
}

/// Counters for store units (plan 5.7, L5 item 5). Declared before the store
/// functions that update them. lc_counters() reads them, with the a2io switch
/// counters, into out[0..5]: upper_dispatches, upper_rechecks,
/// upper_recheck_exits, upper_cycles, switch_accesses, mapping_changes.
static void emitLanguageCardCounters(FILE *f) {
  fprintf(f, "\nstatic uint64_t s_upper_dispatches, s_upper_rechecks;\n");
  fprintf(f, "static uint64_t s_upper_recheck_exits, s_upper_cycles;\n");
  fprintf(f, "void lc_counters(uint64_t out[6]) {\n"
             "  out[0] = s_upper_dispatches;\n"
             "  out[1] = s_upper_rechecks;\n"
             "  out[2] = s_upper_recheck_exits;\n"
             "  out[3] = s_upper_cycles;\n"
             "  io_lc_counters(out + 4);\n"
             "}\n");
}

class SimpleCGenerationPlan {
public:
  SimpleCGenerationPlan(const std::vector<Disas *> &states, uint16_t initialAddress,
                        const std::vector<uint8_t> &initialBytes,
                        const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence,
                        const RegionLayout *layout,
                        const std::map<uint8_t, std::vector<Disas *>> *storeViews)
      : states_(states), initialAddress_(initialAddress),
        initialBytes_(initialBytes), streamedOpcodeEvidence_(streamedOpcodeEvidence),
        layout_(layout), storeViews_(storeViews) {}
  void emitKeyed(FILE *f, bool disk2ROM, bool inputROM);

private:
  std::vector<Disas *> states_;
  uint16_t initialAddress_;
  const std::vector<uint8_t> &initialBytes_;
  const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence_;
  const RegionLayout *layout_;
  const std::map<uint8_t, std::vector<Disas *>> *storeViews_;
};

void Disas::printSimpleCGeneration(
    FILE *f, const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes, bool disk2ROM, bool inputROM,
    const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence,
    const RegionLayout *layout, const std::map<uint8_t, std::vector<Disas *>> *storeViews) {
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
  SimpleCGenerationPlan(states, initialAddress, initialBytes, streamedOpcodeEvidence, layout,
                        storeViews)
      .emitKeyed(f, disk2ROM, inputROM);
}

void SimpleCGenerationPlan::emitKeyed(FILE *f, bool disk2ROM, bool inputROM) {
  const UnitContext context{initialAddress_, initialBytes_, streamedOpcodeEvidence_, disk2ROM,
                            inputROM};
  // Replacement regions: a region whose versions have no signature is dropped
  // and stays with the common unit.
  std::vector<RegionUnits> regionUnits;
  std::vector<std::pair<uint16_t, uint16_t>> activeRegions;
  const bool verboseRegions = [] {
    const char *verbose = std::getenv("A2TC_VERBOSE");
    return verbose && verbose[0] == '1' && verbose[1] == '\0';
  }();
  if (layout_ && layout_->plan) {
    const replacement_regions::Options regionOptions;
    for (size_t r = 0; r < layout_->plan->regions.size(); ++r) {
      const auto &region = layout_->plan->regions[r];
      auto signature = variant_plan::buildRegionSignature(region, regionOptions);
      if (verboseRegions)
        for (const auto &diagnostic : signature.diagnostics)
          fprintf(stderr, "Replacement region: %s\n", diagnostic.c_str());
      if (!signature.ok)
        continue;
      regionUnits.push_back({r, std::move(signature), {}});
      activeRegions.emplace_back(region.lo, region.hi);
    }
  }
  const auto inActiveRegion = [&](uint16_t address) {
    for (const auto &[lo, hi] : activeRegions)
      if (address >= lo && address <= hi)
        return true;
    return false;
  };
  // Store units (plan 5.5) exist when a RAM view does. Then the common unit owns
  // main memory only, and upper entries belong to the store functions.
  const auto hasViews = [&](uint8_t store) {
    if (!storeViews_)
      return false;
    const auto found = storeViews_->find(store);
    return found != storeViews_->end() && !found->second.empty();
  };
  const bool emitStores = hasViews(A2_LC_STORE_BANK1) || hasViews(A2_LC_STORE_BANK2) ||
                          hasViews(A2_LC_STORE_ROM);
  UnitSpec commonSpec;
  if (!activeRegions.empty() || emitStores) {
    commonSpec.ownsEntry = [&](uint16_t entry) {
      return (!emitStores || entry < 0xD000) && !inActiveRegion(entry);
    };
  }
  commonSpec.dropUpperEvidence = emitStores;
  if (!activeRegions.empty())
    commonSpec.inReplacementRegion = inActiveRegion;
  UnitPlan unit = planUnit(states_, commonSpec, context);
  for (RegionUnits &entry : regionUnits) {
    const auto &region = layout_->plan->regions[entry.regionIndex];
    std::set<uint16_t> outsideDynamicOperands;
    for (uint16_t pc : unit.dynamicOperands)
      if (pc < region.lo || pc > region.hi)
        outsideDynamicOperands.insert(pc);
    for (uint32_t version : entry.signature.rowVersions) {
      if (!region.versions[version].installed)
        continue;
      std::vector<Disas *> unitStates;
      for (size_t i = 0; i < states_.size(); ++i)
        if (layout_->stateVersions.at(i).at(entry.regionIndex).count(version))
          unitStates.push_back(states_[i]);
      if (unitStates.empty())
        continue;
      a2tc_timing::Timer timing("region unit planning");
      UnitSpec spec;
      spec.region = entry.regionIndex;
      spec.version = version;
      spec.ownsEntry = [lo = region.lo, hi = region.hi](uint16_t pc) { return pc >= lo && pc <= hi; };
      spec.evidence = regionUnitEvidence(
          unitStates, *layout_->plan, entry.regionIndex, version, unit, context);
      spec.extraDynamicOperands = &outsideDynamicOperands;
      spec.considerObservation = [&region, version](uint16_t pc, const ObservedInstruction &seen) {
        const auto &content = region.versions[version].content;
        const CPUInst inst = decodeInst(pc, seen.bytes);
        for (unsigned offset = 0; offset < inst.size; ++offset) {
          const uint32_t address = static_cast<uint32_t>(pc) + offset;
          if (address < region.lo || address > region.hi)
            continue;
          const int16_t known = content[address - region.lo];
          if (known >= 0 && known != seen.bytes.d[offset])
            return false;
        }
        return true;
      };
      UnitPlan planned = planUnit(unitStates, spec, context);
      timing.report();
      if (verboseRegions)
        fprintf(stderr,
                "Region $%04X-$%04X version %u: states=%zu bodies=%zu unsupported_entries=%zu\n",
                region.lo, region.hi, version, unitStates.size(), planned.bodies.bodySource.size(),
                planned.unsupported.size());
      if (verboseRegions)
        for (const auto &[unsupportedEntry, reason] : planned.unsupported)
          fprintf(stderr, "Unsupported local generation at $%04X: %s (region version %u)\n",
                  unsupportedEntry, reason.c_str(), version);
      entry.units.emplace(version, std::move(planned));
    }
  }
  // Store units (plan 5.5). Each store's views are its own states, so the
  // evidence is store-local by construction. BANK1 and BANK2 own $D000-$DFFF;
  // HIGH owns $E000-$FFFF from both bank views, whose upper bytes are the same
  // high RAM. ROM owns $D000-$FFFF from the ROM view.
  std::vector<StoreUnitPlan> storeUnits;
  if (emitStores) {
    const auto viewsOf = [&](uint8_t store) {
      std::vector<Disas *> result;
      if (storeViews_ && storeViews_->count(store))
        for (const auto &view : storeViews_->at(store))
          result.push_back(view);
      return result;
    };
    const auto inDataRange = [](uint16_t pc) { return pc >= 0xD000 && pc < 0xE000; };
    const auto inHighRange = [](uint16_t pc) { return pc >= 0xE000; };
    struct Candidate {
      int storeId;
      const char *name;
      std::vector<Disas *> states;
      std::function<bool(uint16_t)> owns;
    };
    std::vector<Candidate> candidates;
    if (hasViews(A2_LC_STORE_ROM))
      candidates.push_back({A2_LC_STORE_ROM, "rom", viewsOf(A2_LC_STORE_ROM),
                            [](uint16_t pc) { return pc >= 0xD000; }});
    if (hasViews(A2_LC_STORE_BANK1))
      candidates.push_back({A2_LC_STORE_BANK1, "bank1", viewsOf(A2_LC_STORE_BANK1), inDataRange});
    if (hasViews(A2_LC_STORE_BANK2))
      candidates.push_back({A2_LC_STORE_BANK2, "bank2", viewsOf(A2_LC_STORE_BANK2), inDataRange});
    if (hasViews(A2_LC_STORE_BANK1) || hasViews(A2_LC_STORE_BANK2)) {
      // One view per representative, chosen by the caller (plan T1).
      std::vector<Disas *> high = viewsOf(A2_LC_STORE_HIGH);
      candidates.push_back({A2_LC_STORE_HIGH, "high", std::move(high), inHighRange});
    }
    for (Candidate &candidate : candidates) {
      // Instructions whose operand changed after the first observation (recorded
      // as UpperInstructionVariants of this store) read the operand at run time.
      std::set<uint16_t> variantOperands;
      for (Disas *state : candidate.states)
        if (state->getRunData())
          for (const auto &[store, pc] : state->getRunData()->upperVariantKeys)
            if (store == candidate.storeId || (candidate.storeId == A2_LC_STORE_HIGH &&
                                               pc >= 0xE000 && store != A2_LC_STORE_ROM))
              variantOperands.insert(pc);
      UnitSpec spec;
      spec.ownsEntry = candidate.owns;
      spec.storeUnit = true;
      spec.immutableStore = candidate.storeId == A2_LC_STORE_ROM;
      spec.evidence = storeUnitEvidence(candidate.states, candidate.storeId);
      spec.extraDynamicOperands = &variantOperands;
      a2tc_timing::Timer timing("store unit planning");
      StoreUnitPlan store;
      store.storeId = candidate.storeId;
      store.name = candidate.name;
      store.prefix = std::string(candidate.name) + "_";
      store.owns = candidate.owns;
      store.unit = planUnit(candidate.states, spec, context);
      timing.report();
      const UnitPlan &planned = store.unit;
      if (verboseRegions || std::getenv("A2TC_VERBOSE"))
        fprintf(stderr, "Store %s: states=%zu bodies=%zu unsupported_entries=%zu\n",
                candidate.name, candidate.states.size(), planned.bodies.bodySource.size(),
                planned.unsupported.size());
      if (std::getenv("A2TC_VERBOSE"))
        for (const auto &[unsupportedEntry, reason] : planned.unsupported)
          fprintf(stderr, "Unsupported store %s entry at $%04X: %s\n", candidate.name,
                  unsupportedEntry, reason.c_str());
      storeUnits.push_back(std::move(store));
    }
  }
  const auto &sharedEvidence = unit.sharedEvidence;
  (void)sharedEvidence;
  const auto &dynamicOperands = unit.dynamicOperands;
  const uint64_t stateCodeEntries = unit.stateCodeEntries;
  const auto &dynamicOperandStats = unit.dynamicOperandStats;
  const auto &variableSites = unit.variableSites;
  const auto &planner = unit.planner;
  const auto &bodies = unit.bodies;
  const auto &siteTables = unit.siteTables;
  const auto &unsupported = unit.unsupported;
  Disas &base = *unit.base;

  Disas::GenerationWarnings warnings;
  for (Disas *state : states_) {
    for (const auto &[address, count] : state->generationWarnings().undefinedMemory)
      warnings.undefinedMemory[address] += count;
    for (const auto &[address, count] : state->generationWarnings().invalidInstruction)
      warnings.invalidInstruction[address] += count;
  }
  if (!warnings.undefinedMemory.empty()) {
    uint64_t occurrences = 0;
    for (const auto &[address, count] : warnings.undefinedMemory) {
      (void)address;
      occurrences += count;
    }
    fprintf(
        stderr,
        "Generation warnings: %llu undefined memory warning occurrences at %zu addresses\n",
        static_cast<unsigned long long>(occurrences), warnings.undefinedMemory.size());
  }
  if (!warnings.invalidInstruction.empty()) {
    uint64_t occurrences = 0;
    for (const auto &[address, count] : warnings.invalidInstruction) {
      (void)address;
      occurrences += count;
    }
    fprintf(
        stderr,
        "Generation warnings: %llu invalid instruction warning occurrences at %zu addresses\n",
        static_cast<unsigned long long>(occurrences), warnings.invalidInstruction.size());
  }
  const char *verbose = std::getenv("A2TC_VERBOSE");
  if (verbose && verbose[0] == '1' && verbose[1] == '\0') {
    for (const auto &[entry, reason] : unsupported)
      fprintf(stderr, "Unsupported local generation at $%04X: %s\n", entry, reason.c_str());
    for (const auto &[address, count] : warnings.undefinedMemory)
      fprintf(
          stderr,
          "  undefined memory at $%04X: %llu occurrences\n", address,
          static_cast<unsigned long long>(count));
    for (const auto &[address, count] : warnings.invalidInstruction)
      fprintf(
          stderr,
          "  invalid instruction at $%04X: %llu occurrences\n", address,
          static_cast<unsigned long long>(count));
  }

  std::set<std::string> sourcePaths;
  uint64_t generationCount = 0;
  for (Disas *state : states_) {
    if (sourcePaths.insert(state->runDataPath()).second && state->getRunData())
      generationCount += state->getRunData()->generations.size();
  }
  uint64_t keyedEntries = 0;
  for (const auto &[entry, table] : siteTables.entries) {
    (void)entry;
    if (table.kind == variant_plan::SiteTableKind::Table)
      ++keyedEntries;
  }
  size_t summaryBodies = bodies.bodySource.size();
  size_t summaryUnsupported = unsupported.size();
  size_t regionVersions = 0;
  for (const RegionUnits &entry : regionUnits)
    for (const auto &[version, regionUnit] : entry.units) {
      (void)version;
      ++regionVersions;
      summaryBodies += regionUnit.bodies.bodySource.size();
      summaryUnsupported += regionUnit.unsupported.size();
      for (const auto &[regionEntry, table] : regionUnit.siteTables.entries) {
        (void)regionEntry;
        if (table.kind == variant_plan::SiteTableKind::Table)
          ++keyedEntries;
      }
    }
  for (const StoreUnitPlan &store : storeUnits) {
    summaryBodies += store.unit.bodies.bodySource.size();
    summaryUnsupported += store.unit.unsupported.size();
  }
  fprintf(
      f,
      "// Generation-aware summary: sources=%zu generations=%llu representatives=%zu "
      "variable_sites=%zu bodies=%zu keyed_entries=%llu unsupported_entries=%zu",
      sourcePaths.size(), static_cast<unsigned long long>(generationCount),
      states_.size(), variableSites.size(), summaryBodies,
      static_cast<unsigned long long>(keyedEntries), summaryUnsupported);
  if (!regionUnits.empty())
    fprintf(f, " replacement_regions=%zu region_versions=%zu", regionUnits.size(), regionVersions);
  if (!storeUnits.empty())
    fprintf(f, " lc_stores=%zu", storeUnits.size());
  fprintf(f, "\n");

  a2tc_timing::Timer prologueTiming("emit prologue and tables");
  // Store units read the interrupt vector through the mapping (plan 5.6). Every
  // state that emits code needs the flag, including the store views.
  for (Disas *state : states_)
    state->setStoreUnits(!storeUnits.empty());
  for (const StoreUnitPlan &store : storeUnits)
    for (Disas *state : store.unit.states)
      state->setStoreUnits(true);
  base.printSimpleCPrologue(f, disk2ROM);
  emitUnitTables(f, unit, std::string());
  for (const RegionUnits &entry : regionUnits)
    emitRegion(f, entry, layout_->plan->regions[entry.regionIndex]);
  // Store tables and functions (plan 5.6), then the dispatcher that selects one.
  if (!storeUnits.empty())
    emitLanguageCardCounters(f);
  for (const StoreUnitPlan &store : storeUnits)
    emitStoreUnit(f, store);
  if (!storeUnits.empty())
    emitUpperDispatch(f, storeUnits);
  prologueTiming.report();

  a2tc_timing::Timer bodyTiming("emit bodies and switch");
  fprintf(f, "\nvoid run_emulated(unsigned run_cycles) {\n");
  fprintf(f, "  bool branchTarget = true;\n");
  fprintf(f, "  s_remaining_cycles += (int)run_cycles;\n");
  fprintf(f, "  while (s_remaining_cycles > 0) {\n");
  fprintf(f, "    uint16_t tmp16;\n");
  fprintf(f, "    uint8_t tmp;\n");
  fprintf(f, "    switch (s_pc) {\n");

  // A common source block that crosses into a region can still split into a
  // virtual block whose entry is inside it; that entry must reach the region
  // dispatcher, not a case here (plan section 4.7).
  EmitHooks commonHooks;
  commonHooks.ownsEntry = commonSpec.ownsEntry;
  emitUnitCases(f, unit, std::string(), commonHooks);
  fprintf(f, "    default:\n");
  for (const RegionUnits &entry : regionUnits) {
    const auto &region = layout_->plan->regions[entry.regionIndex];
    fprintf(f, "      if ((uint16_t)(s_pc - 0x%04x) <= 0x%04x) {\n"
               "        if (!region_%04x())\n"
               "          return;\n"
               "        break;\n"
               "      }\n",
            region.lo, region.hi - region.lo, region.lo);
  }
  if (!storeUnits.empty())
    fprintf(f, "      if (s_pc >= 0xd000) {\n"
               "        if (!upper_dispatch())\n"
               "          return;\n"
               "        break;\n"
               "      }\n");
  fprintf(f, "      fprintf(stderr, \"Unknown code address: $%%04X\\n\", s_pc);\n"
             "      error_handler(s_pc);\n"
             "      return;\n"
             "    }\n"
             "  }\n"
             "}\n");
  base.printSimpleCEpilogue(f);
  if (a2tc_timing::enabled()) {
    std::map<std::string, uint64_t> representativesBySource;
    uint64_t compactBlocksVisited = 0;
    uint64_t virtualBlocks = 0;
    uint64_t decodedInstructions = 0;
    uint64_t immutableBlocksVisited = 0;
    uint64_t mutableBlocksVisited = 0;
    uint64_t crossingBlocksVisited = 0;
    std::set<CompactAsmBlockStore::Handle> immutableHandles;
    std::set<CompactAsmBlockStore::Handle> mutableHandles;
    std::set<CompactAsmBlockStore::Handle> crossingHandles;
    for (size_t stateIndex = 0; stateIndex < states_.size(); ++stateIndex) {
      ++representativesBySource[states_[stateIndex]->runDataPath()];
      compactBlocksVisited += states_[stateIndex]->compactBlocks().size();
      virtualBlocks += planner.virtualBlocks[stateIndex].size();
      for (auto handle : states_[stateIndex]->compactBlocks()) {
        const auto &block = states_[stateIndex]->compactBlock(handle);
        variant_plan::BlockMemoryKind kind =
            variant_plan::BlockMemoryKind::Crossing;
        if (block.endAddr() > block.addr()) {
          kind = variant_plan::classifyBlockMemory(
              static_cast<uint16_t>(block.addr()),
              static_cast<uint16_t>(block.endAddr() - 1),
              [&](uint16_t address) {
                return states_[stateIndex]->memoryWritability(address);
              });
        }
        if (kind == variant_plan::BlockMemoryKind::Immutable) {
          ++immutableBlocksVisited;
          immutableHandles.insert(handle);
        } else if (kind == variant_plan::BlockMemoryKind::Mutable) {
          ++mutableBlocksVisited;
          mutableHandles.insert(handle);
        } else {
          ++crossingBlocksVisited;
          crossingHandles.insert(handle);
        }
      }
    }
    std::fprintf(
        stderr,
        "A2TC_TIMING phase=block classification immutable_visits=%llu "
        "immutable_unique_handles=%zu mutable_visits=%llu mutable_unique_handles=%zu "
        "crossing_visits=%llu crossing_unique_handles=%zu\n",
        static_cast<unsigned long long>(immutableBlocksVisited),
        immutableHandles.size(),
        static_cast<unsigned long long>(mutableBlocksVisited),
        mutableHandles.size(),
        static_cast<unsigned long long>(crossingBlocksVisited),
        crossingHandles.size());
    for (const auto &[key, instructions] : planner.decodedSourceBlocks) {
      (void)key;
      decodedInstructions += instructions.instructions().size();
    }
    uint64_t keyedEntries = 0;
    for (const auto &[entry, table] : siteTables.entries) {
      (void)entry;
      if (table.kind == variant_plan::SiteTableKind::Table)
        ++keyedEntries;
    }
    size_t uniqueCompactBlocks = 0;
    if (base.compactAsmBlockStore())
      uniqueCompactBlocks = base.compactAsmBlockStore()->size();

    std::string representativesBySourceValue;
    for (const auto &[path, count] : representativesBySource) {
      (void)path;
      if (!representativesBySourceValue.empty())
        representativesBySourceValue += ",";
      representativesBySourceValue += std::to_string(count);
    }
    Disas::GenerationMemoryStats retainedStateMemory;
    for (Disas *state : states_) {
      const auto stats = state->generationMemoryStats();
      retainedStateMemory.objectBytes += stats.objectBytes;
      retainedStateMemory.fixedMemoryBytes += stats.fixedMemoryBytes;
      retainedStateMemory.memRangesSize += stats.memRangesSize;
      retainedStateMemory.memRangesCapacity += stats.memRangesCapacity;
      retainedStateMemory.asmBlocksSize += stats.asmBlocksSize;
      retainedStateMemory.compactHandlesSize += stats.compactHandlesSize;
      retainedStateMemory.compactHandlesCapacity += stats.compactHandlesCapacity;
      retainedStateMemory.workDequeSize += stats.workDequeSize;
      retainedStateMemory.workDequeCapacity += stats.workDequeCapacity;
      retainedStateMemory.dataLabelsSize += stats.dataLabelsSize;
      retainedStateMemory.selfModifiersBuckets += stats.selfModifiersBuckets;
      retainedStateMemory.selfModifiedSize += stats.selfModifiedSize;
      retainedStateMemory.selfModifiedBuckets += stats.selfModifiedBuckets;
      retainedStateMemory.observedCodeSize += stats.observedCodeSize;
      retainedStateMemory.recordedOnlyCapacity += stats.recordedOnlyCapacity;
      retainedStateMemory.branchOverlayBranches += stats.branchOverlayBranches;
      retainedStateMemory.branchOverlayBuckets += stats.branchOverlayBuckets;
    }
    CompactAsmBlockStore::MemoryStats compactStoreMemory;
    if (base.compactAsmBlockStore())
      compactStoreMemory = base.compactAsmBlockStore()->memoryStats();
    std::fprintf(stderr,
                 "A2TC_TIMING phase=planning counters states=%zu sources=%zu "
                 "representatives_by_source=%s "
                 "compact_blocks_visited=%llu unique_compact_blocks=%zu "
                 "state_code_entries=%llu candidate_operand_pcs=%llu "
                 "operand_shape_records=%llu operand_instruction_visits=%llu "
                 "sparse_operand_observations=%llu "
                 "decoded_source_blocks=%zu "
                 "decoded_instructions=%llu virtual_blocks=%llu "
                 "body_attempts=%llu unique_bodies=%zu "
                 "candidate_observations=%llu duplicate_observations=%llu "
                 "final_rows=%llu variable_sites=%zu dynamic_operands=%zu "
                 "keyed_entries=%llu unsupported_entries=%zu\n",
                 states_.size(), representativesBySource.size(),
                 representativesBySourceValue.c_str(),
                 static_cast<unsigned long long>(compactBlocksVisited),
                 uniqueCompactBlocks,
                 static_cast<unsigned long long>(stateCodeEntries),
                 static_cast<unsigned long long>(dynamicOperandStats.candidatePcs),
                 static_cast<unsigned long long>(dynamicOperandStats.shapeRecords),
                 static_cast<unsigned long long>(dynamicOperandStats.instructionVisits),
                 static_cast<unsigned long long>(dynamicOperandStats.candidatePcs),
                 planner.decodedSourceBlocks.size(),
                 static_cast<unsigned long long>(decodedInstructions),
                 static_cast<unsigned long long>(virtualBlocks),
                 static_cast<unsigned long long>(bodies.internAttempts),
                 bodies.bodySource.size(),
                 static_cast<unsigned long long>(siteTables.candidateObservations),
                 static_cast<unsigned long long>(siteTables.duplicateObservations),
                 static_cast<unsigned long long>(siteTables.finalRows),
                 variableSites.size(), dynamicOperands.size(),
                 static_cast<unsigned long long>(keyedEntries), unsupported.size());
    std::fprintf(
        stderr,
        "A2TC_TIMING phase=retained-state memory object_bytes=%llu fixed_memory_bytes=%llu "
        "mem_ranges_size=%llu mem_ranges_capacity=%llu asm_blocks_size=%llu "
        "compact_handles_size=%llu compact_handles_capacity=%llu work_deque_size=%llu "
        "work_deque_capacity=%llu data_labels_size=%llu self_modifier_buckets=%llu "
        "self_modified_size=%llu self_modified_buckets=%llu observed_code_size=%llu "
        "recorded_only_capacity=%llu branch_overlay_branches=%llu "
        "branch_overlay_buckets=%llu compact_store_blocks=%llu "
        "compact_store_handle_buckets=%llu\n",
        static_cast<unsigned long long>(retainedStateMemory.objectBytes),
        static_cast<unsigned long long>(retainedStateMemory.fixedMemoryBytes),
        static_cast<unsigned long long>(retainedStateMemory.memRangesSize),
        static_cast<unsigned long long>(retainedStateMemory.memRangesCapacity),
        static_cast<unsigned long long>(retainedStateMemory.asmBlocksSize),
        static_cast<unsigned long long>(retainedStateMemory.compactHandlesSize),
        static_cast<unsigned long long>(retainedStateMemory.compactHandlesCapacity),
        static_cast<unsigned long long>(retainedStateMemory.workDequeSize),
        static_cast<unsigned long long>(retainedStateMemory.workDequeCapacity),
        static_cast<unsigned long long>(retainedStateMemory.dataLabelsSize),
        static_cast<unsigned long long>(retainedStateMemory.selfModifiersBuckets),
        static_cast<unsigned long long>(retainedStateMemory.selfModifiedSize),
        static_cast<unsigned long long>(retainedStateMemory.selfModifiedBuckets),
        static_cast<unsigned long long>(retainedStateMemory.observedCodeSize),
        static_cast<unsigned long long>(retainedStateMemory.recordedOnlyCapacity),
        static_cast<unsigned long long>(retainedStateMemory.branchOverlayBranches),
        static_cast<unsigned long long>(retainedStateMemory.branchOverlayBuckets),
        static_cast<unsigned long long>(compactStoreMemory.blockCount),
        static_cast<unsigned long long>(compactStoreMemory.handleBucketCount));
  }
  bodyTiming.report();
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

static bool introducedBlockIsStable(
    const Disas &base, const std::vector<Disas *> &states, const Disas &source,
    const CompactAsmBlock &sourceBlock, const variant_plan::OpcodeEvidence &evidence,
    const std::set<uint16_t> &dynamicOperands) {
  // A state whose byte at the entry is one the recording never executed there
  // has not loaded this code yet (an empty overlay region). It cannot run the
  // block, and entering it anyway fails the fixed-entry opcode check.
  const uint16_t entry = static_cast<uint16_t>(sourceBlock.addr());
  const auto holdsBlock = [&](const Disas &state) {
    // A state holding an opcode here that the recording never executed (while
    // it executed another) is another program's bytes or data. The site tables
    // ignore such states as well: they have no virtual block at the entry.
    const auto executed = evidence.executedOpcodes.find(entry);
    return executed == evidence.executedOpcodes.end() ||
        !variant_plan::hasExecutedValidOpcode(executed->second) ||
        executed->second.count(state.peek(entry)) != 0;
  };
  for (const auto &[pc, instruction] : sourceBlock.instructions(&source))
    for (unsigned offset = 0; offset < instruction.size; ++offset) {
      // A dynamic operand is read at run time, so its value does not change the body.
      if (offset > 0 && dynamicOperands.count(pc))
        continue;
      const uint16_t address = static_cast<uint16_t>(pc + offset);
      const uint8_t expected = source.peek(address);
      const auto expectedWritability = source.memoryWritability(address);
      // A byte the state does not know (unmapped: never recorded, not seeded)
      // does not contradict the source; only a known, different byte does.
      const auto conflicts = [&](const Disas &state) {
        const auto writability = state.memoryWritability(address);
        if (!writability.has_value() && expectedWritability.has_value())
          return false;
        return state.peek(address) != expected || writability != expectedWritability;
      };
      if (holdsBlock(base) && conflicts(base))
        return false;
      for (const Disas *state : states)
        if (holdsBlock(*state) && conflicts(*state))
          return false;
    }
  return true;
}


namespace {
template <typename Block>
void printSimpleCBlock(FILE *f, Disas *disas, const Block &block) {
  if (block.misaligned())
    fprintf(f, "    // WARNING: misaligned block\n");
  fprintf(f, "    case 0x%04x: // [$%04X..$%04X] %4u bytes\n",
          block.addr(), block.addr(), block.endAddr() - 1, block.size());
  fprintf(f, "      CYCLES(0x%04x, %u);\n", block.addr(), block.baseCycles(disas));

  bool fall = true;
  for (const auto &[pc, inst] : block.instructions(disas))
    fall = disas->printSimpleCInst(f, pc, inst);
  if (fall) {
    const Block *fallBlock = block.getFallBlock(disas);
    assert(fallBlock && "we fell, so there must be a fall block");
    fprintf(f, "      s_pc = 0x%04x;\n      break;\n", fallBlock->addr());
  }
}
}

void Disas::printSimpleCRange(FILE *f, const AsmBlock &block) {
  printSimpleCBlock(f, this, block);
}

bool Disas::printSimpleCInst(
    FILE *f,
    uint16_t pc,
    CPUInst inst,
    const std::set<uint16_t> *dynamicOperands) {
  bool fall = true;
  scSelfModOperand_ = false;
  const bool dynamicOperand =
      (dynamicOperands && dynamicOperands->count(pc)) || languageCard_ ||
      (runData_ && runData_->firstInstructions);
  scDynamicOperand_ = dynamicOperand;
  scPC_ = pc;

  if (dynamicOperands && dynamicOperands->count(pc)) {
    fprintf(f, "      // WARNING: operand self modification.\n");
    scSelfModOperand_ = true;
  }

  if (selfModifers_.count(pc))
    fprintf(f, "      // WARNING: performs self modification.\n");

  if (operandChanged(pc, true)) {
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
    if (languageCard_ || storeUnits_)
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
