/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "apple2tc/DebugState6502.h"

#include "nlohmann/json.hpp"

#include <stdexcept>

using json = nlohmann::json;

static json saveRegs(const Emu6502::Regs &regs) {
  json jsonRegs;
  jsonRegs["pc"] = regs.pc;
  jsonRegs["a"] = regs.a;
  jsonRegs["x"] = regs.x;
  jsonRegs["y"] = regs.y;
  jsonRegs["status"] = regs.status;
  jsonRegs["sp"] = regs.sp;
  return jsonRegs;
}

void DebugState6502::finishCollection(const Emu6502 *emu, std::ostream &os) {
  if (mode_ == Mode::None)
    return;
  if (mode_ != Mode::Collect) {
    throw std::logic_error("Not currently collecting");
  }
  mode_ = Mode::None;
  clearWriteObserver();

  saveGeneration(emu, emu->getRegs());

  json root;

  json stats;
  stats["limit"] = icount_;
  stats["startRegs"] = saveRegs(collected_.startRegs);
  stats["decimalSet"] = collected_.decimalSet;
  stats["decimalADC"] = collected_.decimalADC;
  stats["decimalSBC"] = collected_.decimalSBC;
  stats["stackOverflow"] = collected_.stackOverflow;
  stats["stackUnderflow"] = collected_.stackUnderflow;

  root["BaseStats"] = stats;
  if (disk2Mounted_)
    root["Disk2Mounted"] = *disk2Mounted_;
  // BranchTargets.
  {
    std::vector<uint16_t> branchTargets;
    branchTargets.reserve(branchTargets_.size());
    branchTargets.insert(branchTargets.begin(), branchTargets_.begin(), branchTargets_.end());
    std::sort(branchTargets.begin(), branchTargets.end());
    root["BranchTargets"] = json(branchTargets);
  }
  // Branches.
  {
    std::vector<BranchDesc> allBranches;
    allBranches.reserve(allBranches_.size());
    allBranches.insert(allBranches.begin(), allBranches_.begin(), allBranches_.end());
    // Sort by
    std::sort(allBranches.begin(), allBranches.end(), [](BranchDesc a, BranchDesc b) {
      /// Sorts first by origin, then by target.
      return a.origin < b.origin || a.origin == b.origin && a.target < b.target;
    });

    json branches = json::object();
    json targets{};
    bool first = true;
    BranchDesc lastDesc = {0, 0};
    for (auto bd : allBranches) {
      if (!first && bd.origin != lastDesc.origin) {
        branches[std::to_string(lastDesc.origin)] = targets;
        targets.clear();
      }
      first = false;
      targets.push_back(bd.target);
      lastDesc = bd;
    }
    if (!first)
      branches[std::to_string(lastDesc.origin)] = targets;
    root["Branches"] = branches;
  }

  json firstInstructions = json::array();
  for (const auto &[addr, instruction] : firstInstructions_) {
    const auto &bytes = instruction.bytes;
    firstInstructions.push_back(
        {addr, bytes.d[0], bytes.d[1], bytes.d[2], instruction.operandChanged});
  }
  root["FirstInstructions"] = std::move(firstInstructions);
  json evidenceGenerations = json::array();
  uint64_t differentOpcodeExecutions = 0;
  uint64_t sameOpcodeOperandExecutions = 0;
  uint64_t ambiguousExecutions = 0;
  size_t differentOpcodePCGenerations = 0;
  size_t sameOpcodeOperandPCGenerations = 0;
  size_t ambiguousPCGenerations = 0;
  for (size_t generation = 0; generation < generations_.size(); ++generation) {
    const auto &evidence = generations_[generation].instructionEvidence;
    if (evidence.empty())
      continue;
    json sites = json::array();
    for (const auto &[pc, site] : evidence) {
      const auto &first = firstInstructions_.at(pc).bytes;
      json item{
          {"pc", pc},
          {"firstBytes", {first.d[0], first.d[1], first.d[2]}},
      };
      auto writeCount = [&](const char *name, const Generation::EvidenceCount &count,
                            uint64_t &total, size_t &pcGenerations) {
        if (!count.first)
          return;
        const auto &sample = *count.first;
        item[name] = {
            {"executions", count.executions},
            {"bytes", {sample.bytes.d[0], sample.bytes.d[1], sample.bytes.d[2]}},
            {"instructionIndex", sample.instructionIndex},
            {"cycles", sample.cycles},
            {"regs", saveRegs(sample.regs)},
        };
        total += count.executions;
        ++pcGenerations;
      };
      writeCount("differentOpcode", site.differentOpcode,
                 differentOpcodeExecutions, differentOpcodePCGenerations);
      writeCount("sameOpcodeDifferentOperands", site.sameOpcodeDifferentOperands,
                 sameOpcodeOperandExecutions, sameOpcodeOperandPCGenerations);
      writeCount("ambiguousLegacyOperandChange", site.ambiguousLegacyOperandChange,
                 ambiguousExecutions, ambiguousPCGenerations);
      sites.push_back(std::move(item));
    }
    evidenceGenerations.push_back({{"generation", generation}, {"sites", std::move(sites)}});
  }
  root["GenerationInstructionEvidence"] = {
      {"version", 1},
      {"totals",
       {{"differentOpcode", {{"executions", differentOpcodeExecutions},
                             {"pcGenerations", differentOpcodePCGenerations}}},
        {"sameOpcodeDifferentOperands", {{"executions", sameOpcodeOperandExecutions},
                                        {"pcGenerations", sameOpcodeOperandPCGenerations}}},
        {"ambiguousLegacyOperandChange", {{"executions", ambiguousExecutions},
                                          {"pcGenerations", ambiguousPCGenerations}}}}},
      {"generations", std::move(evidenceGenerations)},
  };
  json variantGenerations = json::array();
  for (size_t generation = 0; generation < generations_.size(); ++generation) {
    const auto &variants = generations_[generation].executedInstructionVariants;
    json sites = json::array();
    for (const auto &[pc, siteVariants] : variants) {
      json jsonVariants = json::array();
      for (const auto &variant : siteVariants) {
        const auto &sample = *variant.first;
        json branchTargets = json::array();
        for (uint16_t target : variant.branchTargets)
          branchTargets.push_back(target);
        json bytes = json::array();
        for (size_t i = 0; i < variant.bytes.size(); ++i)
          bytes.push_back(variant.bytes.at(i));
        jsonVariants.push_back({
            {"bytes", std::move(bytes)},
            {"executions", variant.executions},
            {"instructionIndex", sample.instructionIndex},
            {"cycles", sample.cycles},
            {"regs", saveRegs(sample.regs)},
            {"branchTargets", std::move(branchTargets)},
        });
      }
      sites.push_back({
          {"pc", pc},
          {"mapping", "main-ram"},
          {"variants", std::move(jsonVariants)},
      });
    }
    variantGenerations.push_back({
        {"generation", generation},
        {"sites", std::move(sites)},
    });
  }
  root["ExecutedInstructionVariants"] = {
      {"version", 1},
      {"generations", std::move(variantGenerations)},
  };
  if (languageCardStart_) {
    const auto &card = languageCardStart_->card;
    root["LanguageCardStart"] = {
        {"bank1", std::vector<uint8_t>(card.bank1_ram, card.bank1_ram + sizeof(card.bank1_ram))},
        {"bank2", std::vector<uint8_t>(card.bank2_ram, card.bank2_ram + sizeof(card.bank2_ram))},
        {"high", std::vector<uint8_t>(card.high_ram, card.high_ram + sizeof(card.high_ram))},
        {"rom", std::vector<uint8_t>(card.rom, card.rom + sizeof(card.rom))},
        {"readRom", card.banked_memory_read_rom},
        {"bank", card.banked_memory_ram_select == A2_LC_RAM1 ? 1 : 2},
        {"writeProtected", card.banked_memory_write_protect},
        {"prevIOAddr", languageCardStart_->prevIOAddr},
        {"mainRAM", languageCardStart_->mainRAM},
    };
  }

  json jsonGens;
  for (const auto &gen : generations_) {
    json jsonGen;
    jsonGen["regs"] = saveRegs(gen.regs);

    json jsonCode = json::array();
    auto dataIt = gen.data.begin();
    for (const auto &desc : gen.descs) {
      json jsonDesc;
      jsonDesc["addr"] = desc.addr;
      jsonDesc["bytes"] = std::vector<uint8_t>(dataIt, dataIt + desc.len);
      dataIt += desc.len;

      jsonCode.push_back(std::move(jsonDesc));
    }
    jsonGen["code"] = std::move(jsonCode);

    jsonGens.push_back(std::move(jsonGen));
  }

  root["generations"] = std::move(jsonGens);

  os << root;
}