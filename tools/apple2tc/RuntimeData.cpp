/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "Disas.h"

#include "apple2tc/a2io.h"
#include "apple2tc/support.h"

#include "nlohmann/json.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>

using json = nlohmann::json;

static std::vector<uint8_t> loadLanguageCardBytes(
    const json &value, size_t expectedSize, const std::string &path) {
  if (!value.is_array() || value.size() != expectedSize)
    throw std::runtime_error("Invalid LanguageCardStart byte array in " + path);
  std::vector<uint8_t> bytes;
  bytes.reserve(expectedSize);
  for (const auto &entry : value) {
    if (!entry.is_number_integer() || entry < 0 || entry > 255)
      throw std::runtime_error("Invalid LanguageCardStart byte in " + path);
    bytes.push_back(entry.get<uint8_t>());
  }
  return bytes;
}

/// The card store named by a run-data "store" value. Main RAM has no name.
static uint8_t loadCardStore(const json &value, const std::string &path) {
  if (value.is_string()) {
    const std::string name = value.get<std::string>();
    if (name == "rom")
      return static_cast<uint8_t>(A2_LC_STORE_ROM);
    if (name == "bank1")
      return static_cast<uint8_t>(A2_LC_STORE_BANK1);
    if (name == "bank2")
      return static_cast<uint8_t>(A2_LC_STORE_BANK2);
    if (name == "high")
      return static_cast<uint8_t>(A2_LC_STORE_HIGH);
  }
  throw std::runtime_error("Invalid language-card store in " + path);
}

static uint16_t loadUpperAddress(const json &value, const std::string &path) {
  if (!value.is_number_integer() || value < 0xD000 || value > 0xFFFF)
    throw std::runtime_error("Invalid upper-memory address in " + path);
  return value.get<uint16_t>();
}

const Regs *RuntimeData::getStartRegs() const {
  if (baseStats)
    return &baseStats->startRegs;
  if (!generations.empty())
    return &generations[0].regs;
  return nullptr;
}

static Regs loadRegs(const json &jsonRegs) {
  return Regs{
      .pc = jsonRegs["pc"],
      .a = jsonRegs["a"],
      .x = jsonRegs["x"],
      .y = jsonRegs["y"],
      .status = jsonRegs["status"],
      .sp = jsonRegs["sp"],
  };
}

static uint16_t loadSegmentAddress(const json &value, const std::string &path) {
  if (!value.is_number_integer() || value < 0 || value > 0xFFFF)
    throw std::runtime_error("Invalid generation segment address in " + path);
  return value.get<uint16_t>();
}

static std::vector<uint8_t>
loadSegmentBytes(const json &value, uint16_t addr, const std::string &path) {
  if (!value.is_array() || value.empty())
    throw std::runtime_error("Invalid generation segment bytes in " + path);
  if (value.size() > 0x10000u - addr)
    throw std::runtime_error("Generation segment exceeds address space in " + path);

  std::vector<uint8_t> bytes;
  bytes.reserve(value.size());
  for (const auto &entry : value) {
    if (!entry.is_number_integer() || entry < 0 || entry > 0xFF)
      throw std::runtime_error("Invalid generation segment byte in " + path);
    bytes.push_back(entry.get<uint8_t>());
  }
  return bytes;
}

static RuntimeData::InstructionEvidence
parseInstructionEvidence(const json &root, const std::string &path) {
  RuntimeData::InstructionEvidence result;
  const auto evidence = root.find("InstructionVariants");
  if (evidence == root.end())
    return result;
  const auto invalid = [&] {
    return std::runtime_error("Invalid InstructionVariants in " + path);
  };
  if (!evidence->is_array())
    throw invalid();

  std::set<uint16_t> seenPCs;
  for (const auto &site : *evidence) {
    if (!site.is_object() || !site.contains("pc") || !site["pc"].is_number_integer() ||
        site["pc"] < 0 || site["pc"] > 0xFFFF)
      throw invalid();
    const uint16_t pc = site["pc"].get<uint16_t>();
    if (!seenPCs.insert(pc).second)
      throw invalid();

    const auto opcodes = site.find("opcodes");
    const auto operands = site.find("operands");
    if (opcodes == site.end() && operands == site.end())
      throw invalid();
    if (opcodes != site.end()) {
      if (!opcodes->is_array() || opcodes->empty())
        throw invalid();
      std::set<uint8_t> seenOpcodes;
      for (const auto &value : *opcodes) {
        if (!value.is_number_integer() || value < 0 || value > 0xFF)
          throw invalid();
        const uint8_t opcode = value.get<uint8_t>();
        if (!seenOpcodes.insert(opcode).second)
          throw invalid();
        result.opcodes[pc].insert(opcode);
      }
    }
    if (operands != site.end()) {
      if (!operands->is_array() || operands->empty())
        throw invalid();
      std::set<uint8_t> seenOperands;
      for (const auto &value : *operands) {
        if (!value.is_number_integer() || value < 1 || value > 2)
          throw invalid();
        const uint8_t offset = value.get<uint8_t>();
        if (!seenOperands.insert(offset).second)
          throw invalid();
        result.dynamicOperands[pc][offset] = true;
      }
    }
  }
  return result;
}

std::unique_ptr<RuntimeData> RuntimeData::load(const std::string &path) {
  json root;
  {
    std::ifstream is(path);
    is >> root;
    if (is.bad())
      throw std::runtime_error("Error reading from " + path);
  }

  auto res = std::make_unique<RuntimeData>();

  auto disk2Mounted = root.find("Disk2Mounted");
  if (disk2Mounted != root.end()) {
    if (!disk2Mounted->is_boolean())
      throw std::runtime_error("Invalid Disk2Mounted in " + path);
    res->disk2Mounted = disk2Mounted->get<bool>();
  }

  auto it = root.find("BaseStats");
  if (it != root.end()) {
    const json &bs = *it;
    auto baseStats = std::make_unique<BaseStats>();
    baseStats->limit = bs["limit"];
    baseStats->startRegs = loadRegs(bs["startRegs"]);
    baseStats->decimalSet = bs["decimalSet"];
    baseStats->decimalADC = bs["decimalADC"];
    baseStats->decimalSBC = bs["decimalSBC"];
    baseStats->stackOverflow = bs["stackOverflow"];
    baseStats->stackUnderflow = bs["stackUnderflow"];

    res->baseStats = std::move(baseStats);
  }

  it = root.find("LanguageCardStart");
  if (it != root.end()) {
    res->languageCardStart.emplace();
    auto &start = *res->languageCardStart;
    if (*it == "power-on") {
      start.powerOn = true;
    } else {
      start.bank1 = loadLanguageCardBytes(it->at("bank1"), 0x1000, path);
      start.bank2 = loadLanguageCardBytes(it->at("bank2"), 0x1000, path);
      start.high = loadLanguageCardBytes(it->at("high"), 0x2000, path);
      start.rom = loadLanguageCardBytes(it->at("rom"), 0x3000, path);
      start.mainRAM = loadLanguageCardBytes(it->at("mainRAM"), 0xC000, path);
      start.readRom = it->at("readRom").get<bool>();
      start.bank = it->at("bank").get<unsigned>();
      start.writeProtected = it->at("writeProtected").get<bool>();
      unsigned prev = it->at("prevIOAddr").get<unsigned>();
      if ((start.bank != 1 && start.bank != 2) || prev > 0xFFFF)
        throw std::runtime_error("Invalid LanguageCardStart in " + path);
      start.prevIOAddr = (uint16_t)prev;
      // Recordings from before the latch was stored derive it from prevIOAddr.
      const auto pw = it->find("prewrite");
      if (pw != it->end())
        start.prewrite = pw->get<bool>();
      else
        start.prewrite = (prev & 0xFFF0) == 0xC080 && (prev & 1);
    }
  }

  res->branchTargets = static_cast<std::vector<uint16_t>>(root["BranchTargets"]);

  it = root.find("FirstInstructions");
  if (it != root.end()) {
    if (!it->is_array())
      throw std::runtime_error("Invalid FirstInstructions in " + path);
    res->firstInstructions.emplace();
    bool missingOperandChanges = false;
    for (const auto &entry : *it) {
      if (!entry.is_array() || (entry.size() != 4 && entry.size() != 5))
        throw std::runtime_error("Invalid FirstInstructions entry in " + path);
      for (size_t i = 0; i < 4; ++i) {
        const auto &value = entry[i];
        if (!value.is_number_integer() || value < 0)
          throw std::runtime_error("Invalid FirstInstructions value in " + path);
      }
      if (entry[0] > 0xFFFF || entry[1] > 0xFF || entry[2] > 0xFF || entry[3] > 0xFF)
        throw std::runtime_error("Invalid FirstInstructions value in " + path);
      if (entry.size() == 5 && !entry[4].is_boolean())
        throw std::runtime_error("Invalid FirstInstructions operand-change flag in " + path);
      missingOperandChanges |= entry.size() == 4;
      unsigned addr = entry[0].get<unsigned>();
      unsigned op = entry[1].get<unsigned>();
      unsigned lo = entry[2].get<unsigned>();
      unsigned hi = entry[3].get<unsigned>();
      bool operandChanged = entry.size() == 5 && entry[4].get<bool>();
      if (!res->firstInstructions
               ->emplace(
                   (uint16_t)addr,
                   ObservedInstruction{
                       ThreeBytes{{(uint8_t)op, (uint8_t)lo, (uint8_t)hi}}, operandChanged})
               .second)
        throw std::runtime_error("Invalid or duplicate FirstInstructions entry in " + path);
    }
    if (missingOperandChanges)
      fprintf(stderr,
              "warning: FirstInstructions in %s lacks operand-change data; "
              "recollect to detect changes missed by static analysis\n",
              path.c_str());
  }

  // Mapping-aware recordings (plan Section 5.3). Upper-memory evidence and
  // segments exist only with the marker; without it, the recording is from
  // before the card was modelled.
  it = root.find("LanguageCardTracking");
  if (it != root.end()) {
    if (!it->is_number_integer() || it->get<int>() != 1)
      throw std::runtime_error("Invalid LanguageCardTracking in " + path);
    res->languageCardTracking = true;
  }

  it = root.find("UpperInstructions");
  if (it != root.end()) {
    if (!res->languageCardTracking || !it->is_array())
      throw std::runtime_error("Invalid UpperInstructions in " + path);
    for (const auto &entry : *it) {
      if (!entry.is_array() || entry.size() != 6 || !entry[1].is_number_integer() ||
          !entry[2].is_number_integer() || !entry[3].is_number_integer() ||
          !entry[4].is_number_integer() || !entry[5].is_boolean())
        throw std::runtime_error("Invalid UpperInstructions entry in " + path);
      const uint8_t store = loadCardStore(entry[0], path);
      const uint16_t pc = loadUpperAddress(entry[1], path);
      for (size_t i = 2; i < 5; ++i)
        if (entry[i] < 0 || entry[i] > 0xFF)
          throw std::runtime_error("Invalid UpperInstructions value in " + path);
      if (!res->upperFirstInstructions
               .emplace(std::make_pair(store, pc),
                        ObservedInstruction{ThreeBytes{{(uint8_t)entry[2].get<unsigned>(),
                                                        (uint8_t)entry[3].get<unsigned>(),
                                                        (uint8_t)entry[4].get<unsigned>()}},
                                            entry[5].get<bool>()})
               .second)
        throw std::runtime_error("Duplicate UpperInstructions entry in " + path);
    }
  }

  it = root.find("UpperInstructionVariants");
  if (it != root.end()) {
    if (!res->languageCardTracking || !it->is_array())
      throw std::runtime_error("Invalid UpperInstructionVariants in " + path);
    for (const auto &entry : *it) {
      if (!entry.is_object() || !entry.contains("store") || !entry.contains("pc"))
        throw std::runtime_error("Invalid UpperInstructionVariants entry in " + path);
      const auto key = std::make_pair(loadCardStore(entry["store"], path),
                                      loadUpperAddress(entry["pc"], path));
      res->upperVariantKeys.insert(key);
      if (entry.contains("opcodes")) {
        if (!entry["opcodes"].is_array())
          throw std::runtime_error("Invalid UpperInstructionVariants opcodes in " + path);
        for (const auto &value : entry["opcodes"]) {
          if (!value.is_number_integer() || value < 0 || value > 0xFF)
            throw std::runtime_error("Invalid UpperInstructionVariants opcodes in " + path);
          res->upperVariantOpcodes[key].insert(value.get<uint8_t>());
        }
      }
    }
  }

  it = root.find("Branches");
  if (it != root.end()) {
    for (auto &[originStr, jsonTargets] : it->items()) {
      auto origin = (uint16_t)std::stoul(originStr);
      std::vector<uint16_t> targets = jsonTargets;
      // Make sure the targets are sorted.
      std::sort(targets.begin(), targets.end());
      res->allBranches.try_emplace(origin, std::move(targets));
    }
  }

  const json &jsonGenerations = root["generations"];
  if (!jsonGenerations.is_array())
    throw std::runtime_error("Invalid generations in " + path);
  for (const json &jgen : jsonGenerations) {
    if (!jgen.is_object() || !jgen.contains("regs") || !jgen.contains("code") ||
        !jgen["code"].is_array())
      throw std::runtime_error("Invalid generation in " + path);
    res->generations.emplace_back();

    res->generations.back().regs = loadRegs(jgen["regs"]);

    // Ranges are keyed by store, so card segments in different stores may
    // share CPU addresses.
    std::map<uint32_t, uint32_t> ranges;
    for (const json &jseg : jgen["code"]) {
      if (!jseg.is_object() || !jseg.contains("addr") || !jseg.contains("bytes"))
        throw std::runtime_error("Invalid generation code segment in " + path);
      uint16_t addr = loadSegmentAddress(jseg["addr"], path);
      std::vector<uint8_t> bytes = loadSegmentBytes(jseg["bytes"], addr, path);
      const uint32_t segmentEnd = addr + bytes.size();
      uint8_t store = kMainStore;
      if (jseg.contains("store"))
        store = loadCardStore(jseg["store"], path);
      if (store == kMainStore) {
        if (segmentEnd > 0xD000) {
          if (!res->languageCardTracking)
            throw std::runtime_error(format(
                "generation segment at $%04X is in upper memory and the recording has no "
                "LanguageCardTracking: re-record with a mapping-aware a2run (%s)",
                addr, path.c_str()));
          throw std::runtime_error(format(
              "generation segment at $%04X is in upper memory without a store in %s",
              addr, path.c_str()));
        }
      } else {
        if (!res->languageCardTracking)
          throw std::runtime_error("store-tagged generation segment without LanguageCardTracking in " +
                                   path);
        if (store == A2_LC_STORE_ROM)
          throw std::runtime_error("generation segment written to the ROM store in " + path);
        if (addr < 0xD000)
          throw std::runtime_error(format(
              "store-tagged generation segment below $D000 at $%04X in %s", addr, path.c_str()));
        if (store == A2_LC_STORE_HIGH ? addr < 0xE000 : segmentEnd > 0xE000)
          throw std::runtime_error(format(
              "generation segment at $%04X crosses its card store in %s", addr, path.c_str()));
      }
      const uint32_t keyBase = store == kMainStore ? 0 : (uint32_t)(store + 1) << 16;
      const uint32_t begin = keyBase + addr;
      const uint32_t end = keyBase + segmentEnd;
      auto next = ranges.lower_bound(begin);
      if ((next != ranges.end() && next->first < end) ||
          (next != ranges.begin() && std::prev(next)->second > begin))
        throw std::runtime_error("Overlapping generation code segments in " + path);
      ranges.emplace(begin, end);
      res->generations.back().code.push_back(
          Segment{.addr = addr, .bytes = std::move(bytes), .store = store});
    }
  }

  res->instructionEvidence = parseInstructionEvidence(root, path);

  // LD4 (plan 9, T6): without the tracking marker, upper-memory code must be the
  // card ROM. Code that ran from card RAM that was loaded before collection
  // started has no segment, only first instructions that differ from the ROM,
  // and CPU-keyed first instructions cannot say which store they came from.
  if (!res->languageCardTracking && res->firstInstructions && res->languageCardStart &&
      !res->languageCardStart->powerOn && res->languageCardStart->rom.size() == 0x3000) {
    const auto &rom = res->languageCardStart->rom;
    for (const auto &[pc, observed] : *res->firstInstructions) {
      if (pc < 0xD000)
        continue;
      const CPUInst inst = decodeInst(pc, observed.bytes);
      for (unsigned i = 0; i < inst.size && (uint32_t)pc + i <= 0xFFFF; ++i)
        if (rom[pc + i - 0xD000] != observed.bytes.d[i])
          throw std::runtime_error(format(
              "code executed at $%04X differs from the language-card ROM and the recording has "
              "no LanguageCardTracking: re-record with a mapping-aware a2run (%s)",
              pc, path.c_str()));
    }
  }

  return res;
}

std::vector<CodeAtEdge> loadCodeAt(const std::string &path) {
  FILE *f = fopen(path.c_str(), "rt");
  if (!f)
    throw std::runtime_error(format("%s: %s", path.c_str(), strerror(errno)));
  auto contents = readAll<std::string>(f);
  fclose(f);

  std::vector<CodeAtEdge> res{};
  unsigned lineNum = 0;
  for (size_t pos = 0; pos <= contents.size();) {
    size_t eol = contents.find('\n', pos);
    if (eol == std::string::npos)
      eol = contents.size();
    std::string line = contents.substr(pos, eol - pos);
    pos = eol + 1;
    ++lineNum;

    auto fail = [&path, lineNum](const std::string &what) {
      throw std::runtime_error(format("%s:%u: %s", path.c_str(), lineNum, what.c_str()));
    };

    if (auto comment = line.find('#'); comment != std::string::npos)
      line.erase(comment);

    // Split into whitespace separated words.
    std::vector<std::string> words{};
    for (size_t i = 0; i != line.size();) {
      if (isspace((unsigned char)line[i])) {
        ++i;
        continue;
      }
      size_t start = i;
      while (i != line.size() && !isspace((unsigned char)line[i]))
        ++i;
      words.push_back(line.substr(start, i - start));
    }

    if (words.empty())
      continue;
    if (words.size() != 2)
      fail("expected '<hex-origin> <hex-target>'");

    uint16_t addr[2] = {0, 0};
    for (unsigned i = 0; i != 2; ++i) {
      // A '$' prefix is optional, so the file can look like 6502 source.
      std::string word = words[i][0] == '$' ? words[i].substr(1) : words[i];
      char *end;
      unsigned long value = strtoul(word.c_str(), &end, 16);
      if (word.empty() || *end)
        fail(format("invalid hexadecimal address '%s'", words[i].c_str()));
      if (value > 0xFFFF)
        fail(format("address '%s' is not a 16-bit value", words[i].c_str()));
      addr[i] = (uint16_t)value;
    }

    res.push_back(CodeAtEdge{.origin = addr[0], .target = addr[1]});
  }

  return res;
}

std::vector<uint16_t> loadInlineStr(const std::string &path) {
  FILE *f = fopen(path.c_str(), "rt");
  if (!f)
    throw std::runtime_error(format("%s: %s", path.c_str(), strerror(errno)));
  auto contents = readAll<std::string>(f);
  fclose(f);

  std::vector<uint16_t> res{};
  unsigned lineNum = 0;
  for (size_t pos = 0; pos <= contents.size();) {
    size_t eol = contents.find('\n', pos);
    if (eol == std::string::npos)
      eol = contents.size();
    std::string line = contents.substr(pos, eol - pos);
    pos = eol + 1;
    ++lineNum;

    auto fail = [&path, lineNum](const std::string &what) {
      throw std::runtime_error(format("%s:%u: %s", path.c_str(), lineNum, what.c_str()));
    };

    if (auto comment = line.find('#'); comment != std::string::npos)
      line.erase(comment);

    // Split into whitespace separated words.
    std::vector<std::string> words{};
    for (size_t i = 0; i != line.size();) {
      if (isspace((unsigned char)line[i])) {
        ++i;
        continue;
      }
      size_t start = i;
      while (i != line.size() && !isspace((unsigned char)line[i]))
        ++i;
      words.push_back(line.substr(start, i - start));
    }

    if (words.empty())
      continue;
    if (words.size() != 1)
      fail("expected a single hexadecimal routine address");

    // A '$' prefix is optional, so the file can look like 6502 source.
    std::string word = words[0][0] == '$' ? words[0].substr(1) : words[0];
    char *end;
    unsigned long value = strtoul(word.c_str(), &end, 16);
    if (word.empty() || *end)
      fail(format("invalid hexadecimal address '%s'", words[0].c_str()));
    if (value > 0xFFFF)
      fail(format("address '%s' is not a 16-bit value", words[0].c_str()));

    res.push_back((uint16_t)value);
  }

  return res;
}

std::vector<KnownDataRange> loadKnownData(const std::string &path) {
  FILE *f = fopen(path.c_str(), "rt");
  if (!f)
    throw std::runtime_error(format("%s: %s", path.c_str(), strerror(errno)));
  auto contents = readAll<std::string>(f);
  fclose(f);

  std::vector<KnownDataRange> res{};
  unsigned lineNum = 0;
  for (size_t pos = 0; pos <= contents.size();) {
    size_t eol = contents.find('\n', pos);
    if (eol == std::string::npos)
      eol = contents.size();
    std::string line = contents.substr(pos, eol - pos);
    pos = eol + 1;
    ++lineNum;

    auto fail = [&path, lineNum](const std::string &what) {
      throw std::runtime_error(format("%s:%u: %s", path.c_str(), lineNum, what.c_str()));
    };

    if (auto comment = line.find('#'); comment != std::string::npos)
      line.erase(comment);

    std::vector<std::string> words{};
    for (size_t i = 0; i != line.size();) {
      if (isspace((unsigned char)line[i])) {
        ++i;
        continue;
      }
      size_t start = i;
      while (i != line.size() && !isspace((unsigned char)line[i]))
        ++i;
      words.push_back(line.substr(start, i - start));
    }

    if (words.empty())
      continue;
    if (words.size() < 3)
      fail("expected '<hex-from> <hex-to> <name>'");

    uint16_t addr[2] = {0, 0};
    for (unsigned i = 0; i != 2; ++i) {
      std::string word = words[i][0] == '$' ? words[i].substr(1) : words[i];
      char *end;
      unsigned long value = strtoul(word.c_str(), &end, 16);
      if (word.empty() || *end)
        fail(format("invalid hexadecimal address '%s'", words[i].c_str()));
      if (value > 0xFFFF)
        fail(format("address '%s' is not a 16-bit value", words[i].c_str()));
      addr[i] = (uint16_t)value;
    }
    if (addr[0] > addr[1])
      fail("start address is above end address");

    // Everything after the two addresses is the name, joined with spaces.
    std::string name = words[2];
    for (size_t i = 3; i != words.size(); ++i)
      name += " " + words[i];

    res.push_back(KnownDataRange{.from = addr[0], .to = addr[1], .name = std::move(name)});
  }

  return res;
}
