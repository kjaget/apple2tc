/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// This module generates a straight-forward 1-to1 mapping from Asm to C, without
/// any optimizations.

#include "Disas.h"
#include "GenerationPlan.h"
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

} // namespace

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
  return generationMode_ && runData_ && runData_->languageCardStart &&
      !runData_->languageCardStart->powerOn && runData_->languageCardStart->mainRAM.size() == 0xC000;
}

void Disas::printMemoryDeclarations(FILE *f) {
  for (const auto &mr : startImage()) {
    fprintf(f, "static const uint8_t s_mem_%04x[0x%04x];\n", mr.from, mr.len);
  }
}

void Disas::printMemoryInitialization(FILE *f) {
  for (const auto &mr : startImage()) {
    fprintf(f, "  memcpy(s_ram + 0x%04x, s_mem_%04x, 0x%04x);\n", mr.from, mr.from, mr.len);
  }
  fprintf(f, "  io_load_rom(s_ram + 0xd000, 0x3000);\n");
}

void Disas::printSimpleCEpilogue(FILE *f) {
  printMemoryDefinitions(f);
}

void Disas::printMemoryDefinitions(FILE *f) {
  for (const auto &mr : startImage()) {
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

/// Cycles one instruction contributes to its block's CYCLES() charge. INVALID
/// contributes nothing, as in AsmBlock::baseCycles().
static unsigned chargedCycles(CPUInst inst) {
  return inst.kind == CPUInstKind::INVALID ? 0 : cpuInstCycles(inst.kind, inst.addrMode);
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
    const BodyView view = describeBody(unit, bodyId);
    Disas &state = *view.state;
    const auto &virtualBlock = *view.block;
    const auto &instructions = *view.instructions;
    fprintf(f, "      CYCLES(0x%04x, %u);\n", virtualBlock.entry, view.cycles);
    state.beginSimpleCBlock();

    if (view.begin == view.end) {
      fprintf(f, "      break;\n");
      return;
    }

    bool fallsThrough = true;
    // The block is charged view.cycles up front. An access in instruction i
    // must see the cycles through i, so the rest of the block is owed to it.
    unsigned charged = 0;
    for (size_t i = view.begin; i < view.end; ++i) {
      const auto &[pc, instruction] = instructions[i];
      charged += chargedCycles(instruction);
      fallsThrough = state.printSimpleCInst(f, pc, instruction, &unit.dynamicOperands,
                                            view.cycles - charged);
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
      if (hooks.storeUnit && fallsThrough && next < view.end &&
          variant_plan::mayAccessLanguageCardSwitch(instruction, unit.dynamicOperands.count(pc) != 0)) {
        unsigned remaining = 0;
        for (size_t j = next; j < view.end; ++j)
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
      if (!view.fallthrough)
        throw std::runtime_error(format(
            "variant body at $%04X falls through without a successor", virtualBlock.entry));
      fprintf(f, "      s_pc = 0x%04x;\n      break;\n", *view.fallthrough);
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
      // A dropped state conflicted with this body: check the kept bytes (plan A4).
      if (const auto guard = unit.siteTables.guardedPlainEntries.find(entry);
          guard != unit.siteTables.guardedPlainEntries.end())
        for (const auto &[address, value] : guard->second)
          fprintf(f, "      if (%s != 0x%02x) {\n"
                     "        fprintf(stderr, \"Unsupported local generation at $%%04X\\n\", "
                     "s_pc);\n"
                     "        error_handler(s_pc);\n"
                     "        %s\n"
                     "      }\n",
                  format(hooks.storeUnit ? "ram_peek(0x%04x)" : "s_ram[0x%04x]", address).c_str(),
                  value, hooks.returnStatement.c_str());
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

static void emitGeneration(FILE *f, const GenerationPlan &plan, bool disk2ROM, bool inputROM) {
  (void)inputROM;
  const std::vector<Disas *> &states_ = plan.states;
  const RegionLayout *layout_ = plan.layout;
  const UnitPlan &unit = plan.common;
  const UnitSpec &commonSpec = plan.commonSpec;
  const std::vector<RegionUnits> &regionUnits = plan.regions;
  const std::vector<StoreUnitPlan> &storeUnits = plan.stores;
  const GenerationSummary &summary = plan.summary;
  const auto &dynamicOperands = unit.dynamicOperands;
  const uint64_t stateCodeEntries = unit.stateCodeEntries;
  const auto &dynamicOperandStats = unit.dynamicOperandStats;
  const auto &variableSites = unit.variableSites;
  const auto &planner = unit.planner;
  const auto &bodies = unit.bodies;
  const auto &siteTables = unit.siteTables;
  const auto &unsupported = unit.unsupported;
  Disas &base = *unit.base;

  fprintf(f, "%s\n", generationSummaryLine(summary).c_str());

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
    // Region and store units (remaining-work plan B4): the same four totals per
    // kind, so the planning cost of a generation is visible outside the common unit.
    struct UnitTotals {
      size_t units = 0;
      unsigned long long bodies = 0, keyedEntries = 0, unsupportedEntries = 0,
                         dynamicOperands = 0;
      void add(const UnitPlan &u) {
        ++units;
        bodies += u.bodies.bodySource.size();
        for (const auto &[entry, table] : u.siteTables.entries) {
          (void)entry;
          if (table.kind == variant_plan::SiteTableKind::Table)
            ++keyedEntries;
        }
        unsupportedEntries += u.unsupported.size();
        dynamicOperands += u.dynamicOperands.size();
      }
    };
    UnitTotals regionTotals, storeTotals;
    for (const RegionUnits &region : regionUnits)
      for (const auto &[version, unitPlan] : region.units) {
        (void)version;
        regionTotals.add(unitPlan);
      }
    for (const StoreUnitPlan &store : storeUnits)
      storeTotals.add(store.unit);
    std::fprintf(
        stderr,
        "A2TC_TIMING phase=planning units region_units=%zu region_bodies=%llu "
        "region_keyed_entries=%llu region_unsupported_entries=%llu "
        "region_dynamic_operands=%llu store_units=%zu store_bodies=%llu "
        "store_keyed_entries=%llu store_unsupported_entries=%llu "
        "store_dynamic_operands=%llu\n",
        regionTotals.units, regionTotals.bodies, regionTotals.keyedEntries,
        regionTotals.unsupportedEntries, regionTotals.dynamicOperands, storeTotals.units,
        storeTotals.bodies, storeTotals.keyedEntries, storeTotals.unsupportedEntries,
        storeTotals.dynamicOperands);
    std::fprintf(
        stderr,
        "A2TC_TIMING phase=retained-state memory object_bytes=%llu fixed_memory_bytes=%llu "
        "mem_ranges_size=%llu mem_ranges_capacity=%llu asm_blocks_size=%llu "
        "compact_handles_size=%llu compact_handles_capacity=%llu work_deque_size=%llu "
        "work_deque_capacity=%llu data_labels_size=%llu self_modifier_buckets=%llu "
        "self_modified_size=%llu self_modified_buckets=%llu observed_code_size=%llu "
        "branch_overlay_branches=%llu "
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
        static_cast<unsigned long long>(retainedStateMemory.branchOverlayBranches),
        static_cast<unsigned long long>(retainedStateMemory.branchOverlayBuckets),
        static_cast<unsigned long long>(compactStoreMemory.blockCount),
        static_cast<unsigned long long>(compactStoreMemory.handleBucketCount));
  }
  bodyTiming.report();
}

void Disas::printSimpleCGeneration(
    FILE *f, const std::vector<Disas *> &states, uint16_t initialAddress,
    const std::vector<uint8_t> &initialBytes, bool disk2ROM, bool inputROM,
    const std::map<uint16_t, std::set<uint8_t>> &streamedOpcodeEvidence,
    const RegionLayout *layout, const std::map<uint8_t, std::vector<Disas *>> *storeViews) {
  const UnitContext context{initialAddress, initialBytes, streamedOpcodeEvidence, disk2ROM,
                            inputROM};
  const GenerationPlan plan = planGeneration(states, context, layout, storeViews);
  emitGeneration(f, plan, disk2ROM, inputROM);
}


namespace {
template <typename Block>
void printSimpleCBlock(FILE *f, Disas *disas, const Block &block) {
  if (block.misaligned())
    fprintf(f, "    // WARNING: misaligned block\n");
  fprintf(f, "    case 0x%04x: // [$%04X..$%04X] %4u bytes\n",
          block.addr(), block.addr(), block.endAddr() - 1, block.size());
  const unsigned total = block.baseCycles(disas);
  fprintf(f, "      CYCLES(0x%04x, %u);\n", block.addr(), total);
  disas->beginSimpleCBlock();

  // Each access sees the cycles through its own instruction, so the rest of
  // the block is owed to it (see printSimpleCInst).
  bool fall = true;
  unsigned charged = 0;
  for (const auto &[pc, inst] : block.instructions(disas)) {
    charged += chargedCycles(inst);
    fall = disas->printSimpleCInst(f, pc, inst, nullptr, total - charged);
  }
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
    const std::set<uint16_t> *dynamicOperands,
    unsigned ioOwed) {
  bool fall = true;
  scSelfModOperand_ = false;
  const bool dynamicOperand =
      (dynamicOperands && dynamicOperands->count(pc)) ||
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

  // The block charged its whole cost before this instruction ran, so an access
  // that can reach the I/O space must time itself at the cycles through this
  // instruction: the runtime's peek()/poke() back off s_io_owed around the
  // access. The interpreter does the same by charging an instruction, then
  // accessing. Without this, a speaker toggle or a disk read lands at the end
  // of its block (plan 11.22; plan 11.26 for the speaker).
  fprintf(f, "      /* $%04X %s */ ", pc, cpuInstName(inst.kind));
  if (mayAccessIoSpace(inst) && ioOwed != scIoOwed_) {
    fprintf(f, "s_io_owed = %u; ", ioOwed);
    scIoOwed_ = ioOwed;
  }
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
    // Once per BRK site: a loop that executes the same BRK warns once (remaining-
    // work plan B2). The static is per site because each site is its own block.
    fprintf(
        f,
        R"({ static int brkWarned; if (!brkWarned) { brkWarned = 1; )"
        R"(fprintf(stderr, "Warning: BRK at $%%04X\n", 0x%04x); } })"
        "\n",
        pc);
    fprintf(f, "%21s push16(0x%04x);\n", "", (uint16_t)(pc + 2));
    fprintf(f, "%21s push8(s_status | STATUS_B);\n", "");
    if (storeUnits_)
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
