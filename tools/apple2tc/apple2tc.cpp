/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "Disas.h"
#include "GenerationPlan.h"
#include "GenerationStates.h"
#include "apple2tc/a2io.h"
#include "PubIR.h"
#include "ReplacementRegions.h"
#include "Timing.h"
#include "VariantPlan.h"

#include "apple2tc/support.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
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

static bool sameStartRegs(const Regs &a, const Regs &b) {
  return a.pc == b.pc && a.a == b.a && a.x == b.x && a.y == b.y &&
      a.status == b.status && a.sp == b.sp;
}

/// The first machine-mapping field on which two recordings differ, or an empty
/// string when they agree (remaining-work plan B3). The name is printed so a
/// mismatch can be traced to its field.
static std::string firstMachineMappingDifference(const RuntimeData &a, const RuntimeData &b) {
  if (a.disk2Mounted != b.disk2Mounted)
    return "Disk2Mounted";
  if (a.languageCardStart.has_value() != b.languageCardStart.has_value())
    return "LanguageCardStart";
  if (!a.languageCardStart)
    return "";

  const auto &left = *a.languageCardStart;
  const auto &right = *b.languageCardStart;
  if (left.powerOn != right.powerOn)
    return "LanguageCardStart.powerOn";
  if (left.bank1 != right.bank1)
    return "LanguageCardStart.bank1";
  if (left.bank2 != right.bank2)
    return "LanguageCardStart.bank2";
  if (left.high != right.high)
    return "LanguageCardStart.high";
  if (left.rom != right.rom)
    return "LanguageCardStart.rom";
  if (left.mainRAM != right.mainRAM)
    return "LanguageCardStart.mainRAM";
  if (left.readRom != right.readRom)
    return "LanguageCardStart.readRom";
  if (left.bank != right.bank)
    return "LanguageCardStart.bank";
  if (left.writeProtected != right.writeProtected)
    return "LanguageCardStart.writeProtected";
  if (left.prevIOAddr != right.prevIOAddr)
    return "LanguageCardStart.prevIOAddr";
  if (left.prewrite != right.prewrite)
    return "LanguageCardStart.prewrite";
  // LanguageCardTracking is not compared: it is a statistic of the recording,
  // not part of the startup mapping (remaining-work plan B3).
  // BaseStats.decimalSet is derived from any source and is not compared either.
  return "";
}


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
    if (const std::string field = firstMachineMappingDifference(*recordings[0], *recordings[i]);
        !field.empty())
      throw std::runtime_error(
          "Incompatible run-data machine mapping (" + field + ") between " + paths[0] +
          " and " + paths[i]);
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
  fprintf(stderr, "  --no-replacement-regions    Do not emit replacement regions (generation output;\n");
  fprintf(stderr, "                              they are on by default: code that is replaced in bulk,\n");
  fprintf(stderr, "                              e.g. relocated or overlaid, gets one version function\n");
  fprintf(stderr, "                              per version, chosen at run time by a few bytes.\n");
  fprintf(stderr, "                              A partial copy that matches a full version's checked\n");
  fprintf(stderr, "                              bytes is not detected)\n");
  fprintf(stderr, "  --replacement-regions       Accepted; the default\n");
  fprintf(stderr, "  --replacement-min-bytes=N   Replaced bytes that make a region (default 128)\n");
  fprintf(stderr, "  --replacement-gap=N         Cluster gap in bytes (default 256)\n");
  fprintf(stderr, "  --replacement-report-only   Print the inferred regions and exit\n");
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
  fprintf(stderr, "  --no-gen            Single-state output: ignore recorded generations (generation output is\n                      the default with a current --run-data recording)\n");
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
  bool generationOutput = false;
  // On for generation output unless --no-replacement-regions is given.
  bool replacementRegions = true;
  bool replacementFlagGiven = false;
  bool replacementReportOnly = false;
  bool replacementOptionGiven = false;
  replacement_regions::Options regionOptions;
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
    if (strcmp(argv[i], "--generation-local-validity") == 0) {
      fprintf(stderr,
              "--generation-local-validity was removed: generation output is the default when\n"
              "--run-data has a current recording (use --no-gen for the single-state output)\n");
      return 2;
    }
    if (strcmp(argv[i], "--replacement-regions") == 0) {
      // The default for generation output; accepted for compatibility.
      replacementRegions = true;
      replacementFlagGiven = true;
      continue;
    }
    if (strcmp(argv[i], "--no-replacement-regions") == 0) {
      replacementRegions = false;
      replacementFlagGiven = true;
      continue;
    }
    if (strcmp(argv[i], "--replacement-report-only") == 0) {
      replacementRegions = true;
      replacementReportOnly = true;
      replacementFlagGiven = true;
      continue;
    }
    if (strncmp(argv[i], "--replacement-min-bytes=", 24) == 0 ||
        strncmp(argv[i], "--replacement-gap=", 18) == 0) {
      const bool isMin = argv[i][14] == 'm';
      const char *text = argv[i] + (isMin ? 24 : 18);
      char *end = nullptr;
      unsigned long value = strtoul(text, &end, 10);
      if (!*text || *end || value == 0 || value > 0xFFFF || !isdigit((unsigned char)*text)) {
        fprintf(stderr, "%s requires a positive integer\n", isMin ? "--replacement-min-bytes" : "--replacement-gap");
        return 2;
      }
      (isMin ? regionOptions.minBytes : regionOptions.gap) = (uint32_t)value;
      replacementOptionGiven = true;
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

  runDataPaths = sortedRunDataPaths(std::move(runDataPaths));
  runDataPath = runDataPaths.empty() ? std::string() : runDataPaths.front();

  if (inputPath.empty()) {
    fprintf(stderr, "Not enough arguments\n");
    printHelp();
    return 1;
  }

  // Generation output is the default for the code generators when the run data
  // allows it (plan Section 4.9 and 4.10). The recording check follows below.
  const bool codeGenerator = action != Action::GenAsm;
  generationOutput = codeGenerator && !runDataPaths.empty() && !noGenerations &&
                     inlineStrPath.empty() && coveragePath.empty();
  if (codeGenerator && !runDataPaths.empty() && !generationOutput)
    fprintf(stderr, "note: %s given; using single-state output\n",
            noGenerations ? "--no-gen" : !inlineStrPath.empty() ? "--inline-str" : "--coverage");
  // Load the input binary.
  auto [binary, start] = loadInputBinary(inputPath.c_str(), rom);
  if (generationOutput && rom && binary.size() > 0x3000) {
    fprintf(stderr, "note: --rom larger than $D000-$FFFF; using single-state output\n");
    generationOutput = false;
  }

  try {
    RunDataCache runDataCache;
    validateRunDataStartup(runDataPaths, runDataCache);
    std::optional<bool> selectedDisk2ROM;
    if (generationOutput) {
      // Every recording must be generation-capable (plan Section 4.10).
      for (const auto &path : runDataPaths) {
        const auto recording = runDataCache.get(path);
        const char *missing = !recording->firstInstructions ? "FirstInstructions"
                              : !recording->disk2Mounted     ? "Disk2Mounted"
                                                             : nullptr;
        if (missing) {
          fprintf(stderr, "note: recording %s lacks %s; using single-state output\n",
                  path.c_str(), missing);
          generationOutput = false;
          break;
        }
      }
    }
    if (!generationOutput && runDataPaths.size() > 1) {
      fprintf(stderr, "Multiple --run-data files require generation output\n");
      return 2;
    }
    if (!generationOutput && (replacementFlagGiven || replacementOptionGiven) && codeGenerator &&
        !runDataPaths.empty())
      fprintf(stderr, "note: --replacement-* options ignored without generation output\n");
    if (generationOutput) {
      const auto runData = runDataCache.get(runDataPath);
      selectedDisk2ROM = runData->disk2Mounted;
      if (rom) {
        for (const auto &path : runDataPaths) {
          const auto recording = runDataCache.get(path);
          if (recording->firstInstructions) {
            for (const auto &[pc, instruction] : *recording->firstInstructions) {
              if (pc < start)
                continue;
              const auto inst = decodeInst(pc, instruction.bytes);
              for (unsigned offset = 0; offset < inst.size && (unsigned)pc + offset < 0x10000;
                   ++offset) {
                if (binary[(unsigned)pc + offset - start] != instruction.bytes.d[offset]) {
                  fprintf(stderr, "Recorded instruction at $%04X conflicts with the input ROM\n",
                          pc);
                  return 2;
                }
              }

            }
          }
        }
      }
    }
    std::shared_ptr<replacement_regions::Plan> regionPlan;
    GenerationStateInputs stateInputs;
    stateInputs.runDataPaths = runDataPaths;
    stateInputs.runDataPath = runDataPath;
    stateInputs.runDataCache = &runDataCache;
    stateInputs.binary = &binary;
    stateInputs.start = start;
    stateInputs.rom = rom;
    stateInputs.selectedDisk2ROM = selectedDisk2ROM;
    stateInputs.replacementRegions = generationOutput && replacementRegions;
    stateInputs.replacementReportOnly = replacementReportOnly;
    stateInputs.regionOptions = regionOptions;
    regionPlan = inferReplacementRegions(stateInputs);
    if (regionPlan && replacementReportOnly)
      return 0;
    auto dis = std::make_shared<Disas>(runDataPath);
    if (!runDataPath.empty())
      dis->setRunData(runDataCache.get(runDataPath));
    // Language-card state is only modelled by generation output (store units).
    // An old-format recording that carries it cannot be handled at all, so it is
    // refused. A current recording that was sent down the single-state path by
    // --no-gen or --inline-str is accepted with a warning.
    const auto runData = runDataPath.empty() ? nullptr : runDataCache.get(runDataPath);
    if (!generationOutput && coveragePath.empty() &&
        (action == Action::GenSimpleC || action == Action::GenIRC1) && runData &&
        runData->languageCardStart) {
      if (!runData->firstInstructions || !runData->disk2Mounted) {
        fprintf(stderr,
                "error: the run-data is an old-format recording that carries language-card state, "
                "which is no longer supported. Re-record with a current a2run.\n");
        return 2;
      }
      fprintf(stderr,
              "warning: the single-state output does not model the language card; its card "
              "accesses are not reproduced\n");
    }
    if (selectedDisk2ROM)
      dis->setDisk2ROM(*selectedDisk2ROM);
    dis->setUseFirstObserved(action != Action::GenAsm);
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
      dis->loadROM(binary.data(), binary.size(), true);
      dis->setStart(dis->peek16(0xFFFC));
    } else {
      dis->loadBinary(start, binary.data(), binary.size());
      dis->setStart(start);
    }
    GenerationStateSet stateSet;
    if (generationOutput) {
      stateInputs.dis = dis;
      stateInputs.codeAtEdges = codeAtEdges;
      stateSet = buildGenerationStates(stateInputs, regionPlan);
    } else {
      dis->run(noGenerations);
    }
    auto &generationStates = stateSet.states;
    auto &storeViews = stateSet.storeViews;
    auto &highViews = stateSet.highViews;
    auto &streamedOpcodeEvidence = stateSet.streamedOpcodeEvidence;
    auto &regionLayout = stateSet.regionLayout;
    const auto makeViewStates = [&] {
      std::map<uint8_t, std::vector<Disas *>> viewStates;
      for (const auto &[store, views] : storeViews)
        for (const auto &view : views)
          viewStates[store].push_back(view.get());
      if (!highViews.empty())
        viewStates[A2_LC_STORE_HIGH] = highViews;
      return viewStates;
    };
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
      if (generationOutput) {
        std::vector<Disas *> states;
        states.reserve(generationStates.size());
        for (const auto &state : generationStates)
          states.push_back(state.get());
        a2tc_timing::Timer emitTiming("emit");
        std::map<uint8_t, std::vector<Disas *>> viewStates = makeViewStates();
        generationStates.front()->printSimpleCGeneration(
            stdout, states, start, binary, *selectedDisk2ROM, rom,
            streamedOpcodeEvidence,
            regionPlan && !regionPlan->regions.empty() ? &regionLayout : nullptr,
            &viewStates);
        emitTiming.report();
      } else {
        dis->printSimpleC(stdout);
      }
      break;
    case Action::GenIR:
    case Action::GenIRC1:
    case Action::DumpRegLiveness: {
      auto irCtx = newIRContext(verbosity, preserveRetAddr, altExits, pruneReturns);
      ir::Module *mod;
      std::optional<GenerationPlan> generationPlan;
      std::map<uint8_t, std::vector<Disas *>> irViewStates;
      if (generationOutput) {
        std::vector<Disas *> states;
        for (const auto &state : generationStates)
          states.push_back(state.get());
        irViewStates = makeViewStates();
        const UnitContext context{start, binary, streamedOpcodeEvidence, *selectedDisk2ROM, rom};
        generationPlan.emplace(planGeneration(
            states, context, regionPlan && !regionPlan->regions.empty() ? &regionLayout : nullptr,
            &irViewStates));
        mod = genIRFromPlan(generationStates.front(), *generationPlan, selectedDisk2ROM, *irCtx);
      } else {
        mod = genIR(dis, *irCtx);
      }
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
