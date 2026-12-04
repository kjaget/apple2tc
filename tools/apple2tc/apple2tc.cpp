/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "Disas.h"
#include "PubIR.h"

#include "apple2tc/support.h"

#include <algorithm>
#include <charconv>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

static std::tuple<std::vector<uint8_t>, uint16_t> loadInputBinary(const char *inputPath, bool rom) {
  std::vector<uint8_t> binary;
  uint16_t start;
  uint16_t size;

  if (FILE *f = fopen(inputPath, "rb")) {
    binary = readAll<std::vector<uint8_t>>(f);
    fclose(f);
  } else {
    perror(inputPath);
    exit(2);
  }

  if (rom) {
    if (binary.size() < 6 || binary.size() > 0xFE00) {
      fprintf(stderr, "%s: invalid rom file\n", inputPath);
      exit(3);
    }
    start = 0x10000 - binary.size();
  } else {
    if (binary.size() < 4) {
      fprintf(stderr, "%s: missing DOS3.3 file header\n", inputPath);
      exit(3);
    }
    start = binary[0] + binary[1] * 256;
    size = binary[2] + binary[3] * 256;
    if (size > 0x10000 - start || size != binary.size() - 4) {
      fprintf(stderr, "%s: invalid DOS3.3 file header\n", inputPath);
      exit(3);
    }

    binary.erase(binary.begin(), binary.begin() + 4);
  }

  return {std::move(binary), start};
}

static const char *s_appPath;
struct FileCloser {
  void operator()(FILE *file) const {
    fclose(file);
  }
};

struct GenerationStateSelection {
  std::optional<unsigned> fileIndex;
  unsigned generation;
};

static bool sameStartRegs(const Regs &a, const Regs &b) {
  return a.pc == b.pc && a.a == b.a && a.x == b.x && a.y == b.y &&
      a.status == b.status && a.sp == b.sp;
}

static bool sameMachineMapping(const RuntimeData &a, const RuntimeData &b) {
  if (a.disk2Mounted != b.disk2Mounted ||
      a.languageCardStart.has_value() != b.languageCardStart.has_value())
    return false;
  if (!a.languageCardStart)
    return true;

  const auto &left = *a.languageCardStart;
  const auto &right = *b.languageCardStart;
  return left.powerOn == right.powerOn && left.bank1 == right.bank1 &&
      left.bank2 == right.bank2 && left.high == right.high && left.rom == right.rom &&
      left.mainRAM == right.mainRAM && left.readRom == right.readRom &&
      left.bank == right.bank && left.writeProtected == right.writeProtected &&
      left.prevIOAddr == right.prevIOAddr;
}

class RunDataCache {
public:
  explicit RunDataCache(bool loadInstructionEvidence)
      : loadInstructionEvidence_(loadInstructionEvidence) {}

  std::shared_ptr<const RuntimeData> get(const std::string &path) {
    auto it = recordings_.find(path);
    if (it != recordings_.end())
      return it->second;
    std::shared_ptr<const RuntimeData> recording =
        RuntimeData::load(path, loadInstructionEvidence_);
    recordings_.emplace(path, recording);
    return recording;
  }

private:
  bool loadInstructionEvidence_;
  std::map<std::string, std::shared_ptr<const RuntimeData>> recordings_;
};

static void validateRunDataStartup(const std::vector<std::string> &paths, RunDataCache &cache) {
  if (paths.size() < 2)
    return;

  std::vector<std::shared_ptr<const RuntimeData>> recordings;
  recordings.reserve(paths.size());
  for (const auto &path : paths)
    recordings.push_back(cache.get(path));

  const Regs *expectedRegs = recordings[0]->getStartRegs();
  if (!expectedRegs)
    throw std::runtime_error("Run-data file has no startup registers: " + paths[0]);
  for (size_t i = 1; i < recordings.size(); ++i) {
    const Regs *regs = recordings[i]->getStartRegs();
    if (!regs)
      throw std::runtime_error("Run-data file has no startup registers: " + paths[i]);
    if (!sameStartRegs(*expectedRegs, *regs))
      throw std::runtime_error(
          "Incompatible run-data startup registers between " + paths[0] + " and " + paths[i]);
    if (!sameMachineMapping(*recordings[0], *recordings[i]))
      throw std::runtime_error(
          "Incompatible run-data machine mapping between " + paths[0] + " and " + paths[i]);
  }

  fprintf(stderr,
          "warning: run-data files do not record source-image identity; "
          "assuming they match the supplied input binary\n");
}

static void printHelp() {
  fprintf(stderr, "syntax: %s [options] input_file\n", s_appPath);
  fprintf(stderr, "  -v<number>          Verbosity level\n");
  fprintf(stderr, "  --rom               Input file is a ROM\n");
  fprintf(stderr, "  --asm               Generate asm listing (default)\n");
  fprintf(stderr, "  --simple-c          Generate simple C code\n");
  fprintf(stderr, "  --generation-aware  Generate Simple C with runtime code-state dispatch\n");
  fprintf(stderr, "  --generation-local-validity  Experimental Simple C local dispatch\n");
  fprintf(stderr, "  --disk2-rom=present|absent  Disk II state for a legacy recording\n");
  fprintf(stderr, "  --local-validity-shadow  Track local validity without changing dispatch\n");
  fprintf(stderr, "  --semantic-inventory=f  Write generation body or local continuation inventory "
                  "to JSON\n");
  fprintf(stderr, "  --language-card     Enable language-card mapping (requires a new recording)\n");
  fprintf(stderr, "  --ir                Generate IR\n");
  fprintf(stderr, "  --irc1              Generate C1 representation of the IR\n");
  fprintf(stderr, "  --dump-reg-liveness Dump per-function CPU register liveness\n");
  fprintf(stderr, "  --no-ir-trees       Do not reconstruct trees in IR dump\n");
  fprintf(stderr, "  --ret-addr          Preserve subroutines return address on the stack\n");
  fprintf(stderr, "  --prune-returns     Drop RTS return edges no surviving call can produce\n");
  fprintf(stderr, "  --alt-exit          Identify routines that exit by discarding their return\n");
  fprintf(stderr, "                      address and jumping into the caller\n");
  fprintf(stderr, "  -O<number>          Optimization level (default 0)\n");
  fprintf(stderr, "  --run-data=d.json   Load runtime data; repeat for independent recordings\n");
  fprintf(stderr, "  --routines-report=f Write routine candidate analysis to file\n");
  fprintf(stderr, "  --extern-routines=f Declare the routines listed in the file external\n");
  fprintf(stderr, "  --code-at=f         Add hand-asserted 'origin target' branch edges\n");
  fprintf(stderr, "  --inline-str=f      Routines taking a NUL-terminated string after the JSR\n");
  fprintf(stderr, "  --coverage=f        Write a code/data coverage report to file\n");
  fprintf(stderr, "  --known-data=f      Declare 'from to name' data ranges for --coverage\n");
  fprintf(stderr, "  --no-gen            Ignore runtime generations\n");
  fprintf(stderr, "  --generation-state=n|file:n Select a cumulative state for --asm\n");
}

int main(int argc, char **argv) {
  enum class Action {
    GenAsm,
    GenSimpleC,
    GenIR,
    GenIRC1,
    DumpRegLiveness,
  };
  bool noGenerations = false;
  bool generationAware = false;
  bool generationLocalValidity = false;
  bool localValidityShadow = false;
  bool languageCard = false;
  bool preserveRetAddr = false;
  bool altExits = false;
  bool pruneReturns = false;
  Action action = Action::GenAsm;
  unsigned verbosity = 0;
  unsigned optLevel = 0;
  bool irTrees = true;
  s_appPath = argc ? argv[0] : "apple2tc";

  std::string inputPath;
  std::vector<std::string> runDataPaths;
  std::string runDataPath;
  std::string routinesReportPath;
  std::string externRoutinesPath;
  std::string codeAtPath;
  std::string inlineStrPath;
  std::string coveragePath;
  std::string knownDataPath;
  std::string semanticInventoryPath;
  std::optional<GenerationStateSelection> generationState;
  std::optional<bool> disk2ROM;
  bool rom = false;
  for (int i = 1; i < argc; ++i) {
    if (strncmp(argv[i], "-v", 2) == 0 && strlen(argv[i]) == 3 && isdigit(argv[i][2])) {
      verbosity = argv[i][2] - '0';
      continue;
    }
    if (strcmp(argv[i], "--rom") == 0) {
      rom = true;
      continue;
    }
    if (strcmp(argv[i], "--asm") == 0) {
      action = Action::GenAsm;
      continue;
    }
    if (strcmp(argv[i], "--simple-c") == 0) {
      action = Action::GenSimpleC;
      continue;
    }
    if (strcmp(argv[i], "--generation-aware") == 0) {
      action = Action::GenSimpleC;
      generationAware = true;
      continue;
    }
    if (strcmp(argv[i], "--generation-local-validity") == 0) {
      action = Action::GenSimpleC;
      generationLocalValidity = true;
      continue;
    }
    constexpr char disk2ROMArg[] = "--disk2-rom=";
    if (strncmp(argv[i], disk2ROMArg, sizeof(disk2ROMArg) - 1) == 0) {
      const char *value = argv[i] + sizeof(disk2ROMArg) - 1;
      if (disk2ROM || (strcmp(value, "present") != 0 && strcmp(value, "absent") != 0)) {
        fprintf(stderr, "--disk2-rom must be specified once as present or absent\n");
        return 2;
      }
      disk2ROM = strcmp(value, "present") == 0;
      continue;
    }
    if (strcmp(argv[i], "--local-validity-shadow") == 0) {
      localValidityShadow = true;
      continue;
    }
    constexpr char semanticInventoryArg[] = "--semantic-inventory=";
    if (strncmp(argv[i], semanticInventoryArg, sizeof(semanticInventoryArg) - 1) == 0) {
      semanticInventoryPath = argv[i] + sizeof(semanticInventoryArg) - 1;
      if (semanticInventoryPath.empty()) {
        fprintf(stderr, "--semantic-inventory requires an output path\n");
        return 2;
      }
      continue;
    }
    if (strcmp(argv[i], "--language-card") == 0) {
      languageCard = true;
      continue;
    }
    if (strcmp(argv[i], "--ir") == 0) {
      action = Action::GenIR;
      continue;
    }
    if (strcmp(argv[i], "--irc1") == 0) {
      action = Action::GenIRC1;
      continue;
    }
    if (strcmp(argv[i], "--dump-reg-liveness") == 0) {
      action = Action::DumpRegLiveness;
      continue;
    }
    if (strcmp(argv[i], "--no-ir-trees") == 0) {
      irTrees = false;
      continue;
    }
    if (strcmp(argv[i], "--ret-addr") == 0) {
      preserveRetAddr = true;
      continue;
    }
    if (strcmp(argv[i], "--prune-returns") == 0) {
      pruneReturns = true;
      continue;
    }
    if (strcmp(argv[i], "--alt-exit") == 0) {
      altExits = true;
      continue;
    }
    if (strncmp(argv[i], "-O", 2) == 0 && strlen(argv[i]) == 3 && isdigit(argv[i][2])) {
      optLevel = argv[i][2] - '0';
      continue;
    }
    if (strncmp(argv[i], "--run-data=", 11) == 0) {
      runDataPaths.emplace_back(argv[i] + 11);
      continue;
    }
    if (strcmp(argv[i], "--no-gen") == 0) {
      noGenerations = true;
      continue;
    }
    constexpr char generationStateArg[] = "--generation-state=";
    if (strncmp(argv[i], generationStateArg, sizeof(generationStateArg) - 1) == 0) {
      const char *value = argv[i] + sizeof(generationStateArg) - 1;
      const char *separator = strchr(value, ':');
      unsigned generation;
      auto parseIndex = [](const char *begin, const char *end, unsigned &index) {
        auto result = std::from_chars(begin, end, index);
        return begin != result.ptr && result.ec == std::errc{} && result.ptr == end;
      };
      if (separator) {
        unsigned fileIndex;
        if (strchr(separator + 1, ':') || !parseIndex(value, separator, fileIndex) ||
            !parseIndex(separator + 1, value + strlen(value), generation)) {
          fprintf(stderr, "Invalid --generation-state selector: %s\n", value);
          return 2;
        }
        generationState = GenerationStateSelection{fileIndex, generation};
      } else {
        if (!parseIndex(value, value + strlen(value), generation)) {
          fprintf(stderr, "Invalid --generation-state index: %s\n", value);
          return 2;
        }
        generationState = GenerationStateSelection{std::nullopt, generation};
      }
      continue;
    }
    if (strncmp(argv[i], "--routines-report=", 18) == 0) {
      routinesReportPath = argv[i] + 18;
      continue;
    }
    if (strncmp(argv[i], "--extern-routines=", 18) == 0) {
      externRoutinesPath = argv[i] + 18;
      continue;
    }
    if (strncmp(argv[i], "--inline-str=", 13) == 0) {
      inlineStrPath = argv[i] + 13;
      continue;
    }
    if (strncmp(argv[i], "--code-at=", 10) == 0) {
      codeAtPath = argv[i] + 10;
      continue;
    }
    if (strncmp(argv[i], "--coverage=", 11) == 0) {
      coveragePath = argv[i] + 11;
      continue;
    }
    if (strncmp(argv[i], "--known-data=", 13) == 0) {
      knownDataPath = argv[i] + 13;
      continue;
    }
    if (argv[i][0] == '-') {
      printHelp();
      return 1;
    }

    if (inputPath.empty()) {
      inputPath = argv[i];
      continue;
    }

    fprintf(stderr, "Too many arguments\n");
    printHelp();
    return 1;
  }

  if (runDataPaths.size() > 1) {
    if (generationAware && !generationLocalValidity && !localValidityShadow &&
        !generationState) {
      runDataPath = *std::min_element(runDataPaths.begin(), runDataPaths.end());
    } else if (action == Action::GenAsm && generationState &&
               generationState->fileIndex) {
      if (*generationState->fileIndex >= runDataPaths.size()) {
        fprintf(stderr,
                "--generation-state file index %u is unavailable; supplied %zu run-data files\n",
                *generationState->fileIndex,
                runDataPaths.size());
        return 2;
      }
      runDataPath = runDataPaths[*generationState->fileIndex];
    } else {
      fprintf(stderr,
              "Multiple --run-data files require --generation-aware output or "
              "--asm with --generation-state=FILE_INDEX:GENERATION\n");
      return 2;
    }
  } else if (!runDataPaths.empty()) {
    runDataPath = runDataPaths.front();
    if (generationState && generationState->fileIndex &&
        *generationState->fileIndex != 0) {
      fprintf(stderr, "--generation-state file index is out of range for one run-data file\n");
      return 2;
    }
  }

  if (inputPath.empty()) {
    fprintf(stderr, "Not enough arguments\n");
    printHelp();
    return 1;
  }

  if (generationLocalValidity) {
    if (generationAware || localValidityShadow || noGenerations || languageCard ||
        generationState || !inlineStrPath.empty()) {
      fprintf(stderr,
              "--generation-local-validity cannot be combined with --generation-aware, "
              "--local-validity-shadow, --no-gen, --language-card, "
              "--generation-state, or --inline-str\n");
      return 2;
    }
    if (action != Action::GenSimpleC) {
      fprintf(stderr, "--generation-local-validity requires --simple-c output\n");
      return 2;
    }
    if (runDataPath.empty()) {
      fprintf(stderr, "--generation-local-validity requires --run-data\n");
      return 2;
    }
  } else if (disk2ROM) {
    fprintf(stderr, "--disk2-rom requires --generation-local-validity\n");
    return 2;
  }

  if (languageCard && action != Action::GenSimpleC && action != Action::GenIRC1) {
    fprintf(stderr, "--language-card requires --simple-c or --irc1\n");
    return 2;
  }
  if (languageCard && !coveragePath.empty()) {
    fprintf(stderr, "--coverage is not supported with --language-card\n");
    return 2;
  }
  if (generationState && action != Action::GenAsm) {
    fprintf(stderr, "--generation-state currently supports only --asm output\n");
    return 2;
  }
  if (generationState &&
      (noGenerations || languageCard || rom || !codeAtPath.empty() || !inlineStrPath.empty())) {
    fprintf(stderr,
            "--generation-state cannot be combined with --no-gen, --language-card, --rom, "
            "--code-at, or --inline-str\n");
    return 2;
  }
  if (generationAware && action != Action::GenSimpleC) {
    fprintf(stderr, "--generation-aware requires --simple-c output\n");
    return 2;
  }
  if (generationAware &&
      (noGenerations || languageCard || rom || !inlineStrPath.empty() ||
       generationState.has_value())) {
    fprintf(stderr,
            "--generation-aware cannot be combined with --no-gen, --generation-state, "
            "--language-card, --rom, or --inline-str\n");
    return 2;
  }
  if (generationAware && runDataPath.empty()) {
    fprintf(stderr, "--generation-aware requires --run-data\n");
    return 2;
  }
  if (!semanticInventoryPath.empty() && !generationAware && !generationLocalValidity) {
    fprintf(stderr, "--semantic-inventory requires --generation-aware or "
                    "--generation-local-validity\n");
    return 2;
  }
  if (localValidityShadow && !generationAware) {
    fprintf(stderr, "--local-validity-shadow requires --generation-aware\n");
    return 2;
  }

  // Load the input binary.
  auto [binary, start] = loadInputBinary(inputPath.c_str(), rom);
  if (generationLocalValidity && rom && binary.size() > 0x3000) {
    fprintf(stderr, "--generation-local-validity requires a ROM within $D000-$FFFF\n");
    return 2;
  }

  try {
    RunDataCache runDataCache(generationLocalValidity || localValidityShadow ||
                              ((generationAware || generationLocalValidity) &&
                               !semanticInventoryPath.empty()));
    validateRunDataStartup(runDataPaths, runDataCache);
    std::optional<bool> selectedDisk2ROM;
    if (generationLocalValidity) {
      const auto runData = runDataCache.get(runDataPath);
      if (!runData->disk2Mounted && !disk2ROM) {
        fprintf(stderr, "Recording lacks Disk2Mounted; specify --disk2-rom=present or absent "
                        "or collect a new recording\n");
        return 2;
      }
      if (runData->disk2Mounted && disk2ROM && *runData->disk2Mounted != *disk2ROM) {
        fprintf(stderr, "--disk2-rom conflicts with recorded Disk2Mounted\n");
        return 2;
      }
      selectedDisk2ROM = disk2ROM ? disk2ROM : runData->disk2Mounted;
      if (rom && runData->firstInstructions) {
        for (const auto &[pc, instruction] : *runData->firstInstructions) {
          if (pc < start)
            continue;
          const auto inst = decodeInst(pc, instruction.bytes);
          for (unsigned offset = 0; offset < inst.size && (unsigned)pc + offset < 0x10000;
               ++offset) {
            if (binary[(unsigned)pc + offset - start] != instruction.bytes.d[offset]) {
              fprintf(stderr, "Recorded instruction at $%04X conflicts with the input ROM\n", pc);
              return 2;
            }
          }
        }
      }
    }
    auto dis = std::make_shared<Disas>(runDataPath);
    if (!runDataPath.empty())
      dis->setRunData(runDataCache.get(runDataPath));
    dis->setLanguageCard(languageCard);
    if (selectedDisk2ROM)
      dis->setDisk2ROM(*selectedDisk2ROM);
    dis->setUseFirstObserved(action != Action::GenAsm);
    if (generationState)
      dis->setGenerationState(generationState->generation);
    std::vector<CodeAtEdge> codeAtEdges;
    if (!codeAtPath.empty()) {
      codeAtEdges = loadCodeAt(codeAtPath);
      dis->setCodeAt(codeAtEdges);
    }
    if (!inlineStrPath.empty()) {
      // Refused rather than warned about, because the failure is invisible.
      // A declared routine whose body is still generated pops its return
      // address off the emulated stack -- and that address has just been moved
      // past the string, so it prints from whatever follows and every check
      // downstream compares two engines doing the same wrong thing.
      if (externRoutinesPath.empty()) {
        fprintf(
            stderr,
            "--inline-str requires --extern-routines: a declared routine must be replaced,\n"
            "not generated, or it will read its argument from the wrong place.\n");
        return 2;
      }
      dis->setInlineStr(loadInlineStr(inlineStrPath));
    }
    if (rom) {
      dis->loadROM(binary.data(), binary.size());
      dis->setStart(dis->peek16(0xFFFC));
    } else {
      dis->loadBinary(start, binary.data(), binary.size());
      dis->setStart(start);
    }
    std::vector<std::shared_ptr<Disas>> generationStates;
    if (generationAware || generationLocalValidity) {
      auto disassemblyBodyCache = std::make_shared<DisassemblyBodyCache>();
      dis->setDisassemblyBodyCache(disassemblyBodyCache);
      std::vector<std::string> sourcePaths = runDataPaths;
      if (sourcePaths.empty())
        sourcePaths.push_back(runDataPath);
      std::sort(sourcePaths.begin(), sourcePaths.end());
      bool firstState = true;
      for (const auto &sourcePath : sourcePaths) {
        const auto representativeMap = Disas::findGenerationStateRepresentatives(
            sourcePath, start, binary.data(), binary.size(), selectedDisk2ROM, rom,
            runDataCache.get(sourcePath));
        const auto &representatives = representativeMap.representatives;
        for (size_t i = 0; i < representatives.size(); ++i) {
          std::shared_ptr<Disas> state;
          if (firstState) {
            state = dis;
            firstState = false;
          } else {
            state = std::make_shared<Disas>(sourcePath);
            state->setRunData(runDataCache.get(sourcePath));
            state->setUseFirstObserved(true);
            if (selectedDisk2ROM)
              state->setDisk2ROM(*selectedDisk2ROM);
            if (rom) {
              state->loadROM(binary.data(), binary.size());
              state->setStart(state->peek16(0xFFFC));
            } else {
              state->loadBinary(start, binary.data(), binary.size());
              state->setStart(start);
            }
            if (!codeAtEdges.empty())
              state->setCodeAt(codeAtEdges);
          }
          state->setDisassemblyBodyCache(disassemblyBodyCache);
          state->setGenerationState(representatives[i]);
          std::vector<unsigned> aliases;
          for (size_t generation = 0;
               generation < representativeMap.stateToRepresentative.size(); ++generation)
            if (representativeMap.stateToRepresentative[generation] == representatives[i])
              aliases.push_back((unsigned)generation);
          state->setGenerationAliases(std::move(aliases));
          state->run(false);
          generationStates.push_back(std::move(state));
        }
      }
    } else {
      dis->run(noGenerations);
    }
    if (!coveragePath.empty()) {
      FILE *cf = fopen(coveragePath.c_str(), "wt");
      if (!cf) {
        perror(coveragePath.c_str());
        return 2;
      }
      dis->printCoverage(cf, knownDataPath.empty() ? std::vector<KnownDataRange>{}
                                                    : loadKnownData(knownDataPath));
      fclose(cf);
    }
    switch (action) {
    case Action::GenAsm:
      dis->printAsmListing();
      break;
    case Action::GenSimpleC:
      if (generationAware || generationLocalValidity) {
        std::vector<Disas *> states;
        states.reserve(generationStates.size());
        for (const auto &state : generationStates)
          states.push_back(state.get());
        std::unique_ptr<FILE, FileCloser> report;
        if (!semanticInventoryPath.empty()) {
          report.reset(fopen(semanticInventoryPath.c_str(), "wt"));
          if (!report) {
            perror(semanticInventoryPath.c_str());
            return 2;
          }
        }
        if (generationLocalValidity) {
          generationStates.front()->printSimpleCLocalValidity(
              stdout, states, start, binary, *selectedDisk2ROM, rom, report.get());
        } else {
          generationStates.front()->printSimpleCGenerations(
              stdout, states, start, binary, report.get(), localValidityShadow);
        }
        if (report && fclose(report.release()) != 0) {
          perror(semanticInventoryPath.c_str());
          return 2;
        }
      } else {
        dis->printSimpleC(stdout);
      }
      break;
    case Action::GenIR:
    case Action::GenIRC1:
    case Action::DumpRegLiveness: {
      auto irCtx = newIRContext(verbosity, preserveRetAddr, altExits, pruneReturns);
      auto *mod = genIR(dis, *irCtx);
      if (optLevel > 0)
        localCPURegSSA(mod);
      if (optLevel > 1)
        dce(mod);
      if (optLevel > 2) {
        if (simplify(mod))
          dce(mod);
      }
      // Externalizing must happen before routine identification: a routine that
      // calls an unidentifiable ROM entry point is itself rejected.
      if (!externRoutinesPath.empty()) {
        auto externs = loadExternRoutines(mod, externRoutinesPath);
        // Every --inline-str routine must be among them; see the check at
        // parse time for why this is fatal rather than advisory.
        for (uint16_t addr : dis->getInlineStr()) {
          bool found = false;
          for (auto &[externAddr, name] : externs)
            found = found || externAddr == addr;
          if (!found) {
            fprintf(
                stderr,
                "--inline-str: $%04X is not in %s. A declared routine must be replaced by a\n"
                "hand-written one, which receives the string's address as its ret_addr.\n",
                addr,
                externRoutinesPath.c_str());
            return 2;
          }
        }
        externRoutines(mod, externs);
      }
      if (optLevel > 1) {
        FILE *report = nullptr;
        if (!routinesReportPath.empty()) {
          if ((report = fopen(routinesReportPath.c_str(), "wt")) == nullptr) {
            perror(routinesReportPath.c_str());
            return 2;
          }
        }
        while (identifySimpleRoutines(mod, report)) {
        }
        if (report)
          fclose(report);
      }
      if (optLevel > 2) {
        simplifyCFG(mod);
        simplify(mod);
        localCPURegSSA(mod);
        dce(mod);
      }
      if (action == Action::GenIR) {
        auto regLiveness = liveness(mod);
        dumpModule(mod, irTrees, regLiveness.get());
      } else if (action == Action::DumpRegLiveness) {
        auto regLiveness = liveness(mod);
        dumpRegLiveness(mod, regLiveness.get(), stdout);
      } else {
        printIRC1(mod, stdout, irTrees);
      }
      break;
    }
    }
  } catch (std::exception &ex) {
    fprintf(stderr, "*** FATAL: %s\n", ex.what());
    return 2;
  }

  return 0;
}
