/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "Disas.h"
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
      left.prevIOAddr == right.prevIOAddr && left.prewrite == right.prewrite;
}

class RunDataCache {
public:
  std::shared_ptr<const RuntimeData> get(const std::string &path) {
    auto it = recordings_.find(path);
    if (it != recordings_.end())
      return it->second;
    a2tc_timing::Timer timing("load run-data");
    std::shared_ptr<const RuntimeData> recording = RuntimeData::load(path);
    recordings_.emplace(path, recording);
    timing.report(path.c_str());
    return recording;
  }

private:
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

static std::vector<std::string> sortedRunDataPaths(std::vector<std::string> paths) {
  std::sort(paths.begin(), paths.end());
  paths.erase(std::unique(paths.begin(), paths.end()), paths.end());
  return paths;
}

// A region whose versions cannot be told apart at run time is dropped before
// its folds reach the generation states, so that its range is planned exactly
// as with --no-replacement-regions (plan section 6, Stage R5 step 6).
static void dropRegionsWithoutSignature(
    replacement_regions::Plan &plan, const replacement_regions::Options &options) {
  std::vector<replacement_regions::Region> kept;
  std::vector<std::pair<uint16_t, uint16_t>> dropped;
  for (auto &region : plan.regions) {
    const auto signature = variant_plan::buildRegionSignature(region, options);
    if (signature.ok) {
      kept.push_back(std::move(region));
      continue;
    }
    plan.diagnostics.insert(
        plan.diagnostics.end(), signature.diagnostics.begin(), signature.diagnostics.end());
    dropped.emplace_back(region.lo, region.hi);
  }
  plan.regions = std::move(kept);
  if (dropped.empty())
    return;
  for (auto it = plan.foldsBySource.begin(); it != plan.foldsBySource.end();) {
    auto &folds = it->second;
    folds.erase(
        std::remove_if(
            folds.begin(), folds.end(),
            [&](const replacement_regions::Fold &fold) {
              return std::any_of(dropped.begin(), dropped.end(), [&](const auto &range) {
                return fold.address >= range.first && fold.address <= range.second;
              });
            }),
        folds.end());
    it = folds.empty() ? plan.foldsBySource.erase(it) : std::next(it);
  }
}

static void printHelp() {
  fprintf(stderr, "syntax: %s [options] input_file\n", s_appPath);
  fprintf(stderr, "  -v<number>          Verbosity level\n");
  fprintf(stderr, "  --rom               Input file is a ROM\n");
  fprintf(stderr, "  --asm               Generate asm listing (default)\n");
  fprintf(stderr, "  --simple-c          Generate simple C code\n");
  fprintf(stderr, "  --generation-local-validity  Generate Simple C with local validity checks\n");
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
  fprintf(stderr, "  --no-gen            Ignore runtime generations\n");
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
  bool languageCard = false;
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
      action = Action::GenSimpleC;
      generationOutput = true;
      continue;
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
  if (runDataPaths.size() > 1 && !generationOutput) {
    fprintf(stderr,
            "Multiple --run-data files require local-validity Simple C output\n");
    return 2;
  }
  runDataPath = runDataPaths.empty() ? std::string() : runDataPaths.front();

  if (inputPath.empty()) {
    fprintf(stderr, "Not enough arguments\n");
    printHelp();
    return 1;
  }

  if (generationOutput) {
    if (noGenerations || !inlineStrPath.empty()) {
      fprintf(stderr,
              "generation output cannot be combined with --no-gen or --inline-str\n");
      return 2;
    }
    if (action != Action::GenSimpleC) {
      fprintf(stderr, "generation output requires --simple-c output\n");
      return 2;
    }
    if (runDataPath.empty()) {
      fprintf(stderr, "generation output requires --run-data\n");
      return 2;
    }
  }
  if ((replacementFlagGiven || replacementOptionGiven) && !generationOutput) {
    fprintf(stderr, "--replacement-* options require --generation-local-validity\n");
    return 2;
  }
  // Load the input binary.
  auto [binary, start] = loadInputBinary(inputPath.c_str(), rom);
  if (generationOutput && rom && binary.size() > 0x3000) {
    fprintf(stderr, "--generation-local-validity requires a ROM within $D000-$FFFF\n");
    return 2;
  }

  try {
    RunDataCache runDataCache;
    validateRunDataStartup(runDataPaths, runDataCache);
    std::optional<bool> selectedDisk2ROM;
    if (generationOutput) {
      const auto runData = runDataCache.get(runDataPath);
      if (!runData->disk2Mounted) {
        fprintf(stderr,
                "Recording lacks Disk2Mounted; compact it with "
                "runtrim.py --compact --disk2-mounted=true|false\n");
        return 2;
      }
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
    std::optional<replacement_regions::Plan> regionPlan;
    if (generationOutput && replacementRegions) {
      a2tc_timing::Timer timing("replacement regions");
      std::vector<replacement_regions::SourceRef> sourceRefs;
      for (const auto &path : runDataPaths) {
        const auto recording = runDataCache.get(path);
        replacement_regions::SourceRef ref;
        ref.path = path;
        for (const auto &generation : recording->generations) {
          replacement_regions::GenerationRef generationRef;
          generationRef.writerPC = generation.regs.pc;
          for (const auto &segment : generation.code)
            generationRef.segments.push_back(
                {segment.addr, segment.bytes.data(), segment.bytes.size()});
          ref.generations.push_back(std::move(generationRef));
        }
        if (recording->firstInstructions) {
          for (const auto &[pc, instruction] : *recording->firstInstructions) {
            const auto inst = decodeInst(pc, instruction.bytes);
            ref.firstInstructions.push_back(
                {pc, (uint8_t)inst.size,
                 {instruction.bytes.d[0], instruction.bytes.d[1], instruction.bytes.d[2]}});
          }
        }
        sourceRefs.push_back(std::move(ref));
      }
      replacement_regions::BaseImage baseImage(0x10000, -1);
      if (!rom) {
        for (size_t i = 0; i < binary.size() && (size_t)start + i < 0x10000; ++i)
          baseImage[start + i] = binary[i];
      }
      regionPlan = replacement_regions::infer(sourceRefs, baseImage, regionOptions);
      dropRegionsWithoutSignature(*regionPlan, regionOptions);
      if (getenv("A2TC_VERBOSE") || replacementReportOnly)
        fputs(replacement_regions::describe(*regionPlan).c_str(), stderr);
      timing.report();
      if (replacementReportOnly)
        return 0;
    }
    auto dis = std::make_shared<Disas>(runDataPath);
    if (!runDataPath.empty())
      dis->setRunData(runDataCache.get(runDataPath));
    // The language-card mapping needs the card state that a mapping-aware
    // recording carries, so it is on whenever the run-data has it. IR and assembly
    // listings and the coverage report do not model the card; generation output
    // has its own store units.
    const auto runData = runDataPath.empty() ? nullptr : runDataCache.get(runDataPath);
    languageCard = !generationOutput && coveragePath.empty() &&
                   (action == Action::GenSimpleC || action == Action::GenIRC1) && runData &&
                   runData->languageCardStart;
    dis->setLanguageCard(languageCard);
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
    std::vector<std::shared_ptr<Disas>> generationStates;
    // Store views (language-card plan 5.4): per card store, one state for each
    // representative, showing that store in $D000-$FFFF.
    std::map<uint8_t, std::vector<std::shared_ptr<Disas>>> storeViews;
    // HIGH unit states: one view per representative (the BANK2 view if any, else
    // the BANK1 view). Both show the same main RAM and $E000-$FFFF, so planning
    // both would only double the work (language-card plan T1).
    std::vector<Disas *> highViews;
    std::map<uint16_t, std::set<uint8_t>> streamedOpcodeEvidence;
    RegionLayout regionLayout;
    auto &stateVersions = regionLayout.stateVersions;
    uint64_t materializeElapsedMs = 0;
    uint64_t runElapsedMs = 0;
    uint64_t compactElapsedMs = 0;
    uint64_t observationElapsedMs = 0;
    uint64_t releaseElapsedMs = 0;
    if (generationOutput) {
      auto disassemblyBodyCache = std::make_shared<DisassemblyBodyCache>();
      auto compactBlockStore = std::make_shared<CompactAsmBlockStore>();
      dis->setDisassemblyBodyCache(disassemblyBodyCache);
      dis->setCompactAsmBlockStore(compactBlockStore);
      std::vector<std::string> sourcePaths = runDataPaths;
      if (sourcePaths.empty())
        sourcePaths = sortedRunDataPaths({runDataPath});
      bool firstState = true;
      // Store views are planned when some source executed code from upper memory:
      // from card RAM, or from ROM in a recording that knows the card state
      // (plan 11.24, LD6 option (b): upper entries are then routed through
      // upper_dispatch(), so an unrecorded RAM mapping fails closed).
      bool needRamViews = false;
      if (action == Action::GenSimpleC)
        for (const auto &sourcePath : sourcePaths) {
          const auto data = runDataCache.get(sourcePath);
          for (const auto &[key, observed] : data->upperFirstInstructions)
            if (key.first == A2_LC_STORE_BANK1 || key.first == A2_LC_STORE_BANK2 ||
                key.first == A2_LC_STORE_HIGH ||
                (key.first == A2_LC_STORE_ROM && data->languageCardStart))
              needRamViews = true;
        }
      const bool haveRegions = regionPlan && !regionPlan->regions.empty();
      for (const auto &sourcePath : sourcePaths) {
        a2tc_timing::Timer timing("find representatives");
        const std::vector<replacement_regions::Fold> *folds = nullptr;
        if (haveRegions) {
          const auto found = regionPlan->foldsBySource.find(sourcePath);
          if (found != regionPlan->foldsBySource.end())
            folds = &found->second;
        }
        const auto representativeMap = Disas::findGenerationStateRepresentatives(
            sourcePath, start, binary.data(), binary.size(), selectedDisk2ROM, rom,
            runDataCache.get(sourcePath), folds);
        timing.report(sourcePath.c_str());
        const auto &representatives = representativeMap.representatives;
        if (getenv("A2TC_VERBOSE"))
          fprintf(stderr, "Representatives for %s: %zu of %zu generations%s\n", sourcePath.c_str(),
                  representatives.size(), representativeMap.stateToRepresentative.size(),
                  folds ? " (folds applied)" : "");
        if (haveRegions) {
          regionLayout.plan = &*regionPlan;
          // State -> region -> versions (plan section 4.6).
          const size_t firstStateOfSource = generationStates.size();
          stateVersions.resize(
              firstStateOfSource + representatives.size(),
              std::vector<std::set<uint32_t>>(regionPlan->regions.size()));
          std::unordered_map<unsigned, size_t> stateOfRepresentative;
          for (size_t i = 0; i < representatives.size(); ++i)
            stateOfRepresentative[representatives[i]] = firstStateOfSource + i;
          for (size_t g = 0; g < representativeMap.stateToRepresentative.size(); ++g) {
            const size_t state = stateOfRepresentative.at(representativeMap.stateToRepresentative[g]);
            for (size_t r = 0; r < regionPlan->regions.size(); ++r)
              stateVersions[state][r].insert(
                  regionPlan->versionOf(r, sourcePath, (uint32_t)g));
          }
        }
        generation_state::Projection projection;
        projection.touched = representativeMap.touched;
        projection.cardTouched = representativeMap.cardTouched;
        for (size_t i = 0; i < representatives.size(); ++i) {
          const size_t stateIndex = generationStates.size();
          a2tc_timing::Timer stateTiming("per-state disassembly");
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
              state->loadROM(binary.data(), binary.size(), true);
              state->setStart(state->peek16(0xFFFC));
            } else {
              state->loadBinary(start, binary.data(), binary.size());
              state->setStart(start);
            }
            if (!codeAtEdges.empty())
              state->setCodeAt(codeAtEdges);
          }
          state->setDisassemblyBodyCache(disassemblyBodyCache);
          state->setCompactAsmBlockStore(compactBlockStore);
          state->setGenerationMode(true);
          state->setGenerationIndex(representatives[i]);
          char stateDetail[80];
          snprintf(stateDetail, sizeof(stateDetail), "state=%zu generation=%u",
                   stateIndex, representatives[i]);
          {
            a2tc_timing::Timer timer("state materialize");
            state->materializeFromProjection(projection, representativeMap.values.at(i),
                                             representativeMap.cardValues.at(i));
            materializeElapsedMs += static_cast<uint64_t>(timer.elapsedMilliseconds());
          }
          {
            a2tc_timing::Timer timer("state run");
            state->run(false);
            runElapsedMs += static_cast<uint64_t>(timer.elapsedMilliseconds());
          }
          if (action == Action::GenSimpleC) {
            a2tc_timing::Timer timer("state compact");
            state->compactGenerationBlocks(&streamedOpcodeEvidence);
            compactElapsedMs += static_cast<uint64_t>(timer.elapsedMilliseconds());
          }
          if (getenv("A2TC_VERBOSE")) {
            // Views (plan Section 5.4) and upper entries per store, for this state.
            std::string views = "ROM";
            const auto counts = state->upperStoreCounts();
            for (const auto &count : counts) {
              if (!count.entries)
                continue;
              if (count.store == A2_LC_STORE_BANK1)
                views += "+RAM1";
              else if (count.store == A2_LC_STORE_BANK2)
                views += "+RAM2";
              else if (views.find("RAM") == std::string::npos)
                views += "+RAM2(high)";
            }
            fprintf(stderr, "state=%zu generation=%u views=%s\n", stateIndex, representatives[i],
                    views.c_str());
            for (const auto &count : counts)
              fprintf(stderr, "  upper %s entries=%u planned=%u romMismatch=%u\n",
                      count.store == A2_LC_STORE_BANK1   ? "bank1"
                      : count.store == A2_LC_STORE_BANK2 ? "bank2"
                                                         : "high",
                      count.entries, count.matchView, count.romMismatch);
          }
          {
            a2tc_timing::Timer timer("state observation");
            const auto observation = state->makeGenerationObservation(
                projection, representativeMap.values.at(i), representativeMap.cardValues.at(i),
                representatives[i]);
            observationElapsedMs += static_cast<uint64_t>(timer.elapsedMilliseconds());
          }
          {
            a2tc_timing::Timer timer("state release");
            state->releasePostCompactionState();
            releaseElapsedMs += static_cast<uint64_t>(timer.elapsedMilliseconds());
          }
          if (stateTiming.active()) {
            char detail[80];
            snprintf(detail, sizeof(detail), "state=%zu generation=%u", stateIndex,
                     representatives[i]);
            stateTiming.report(detail);
          }
          // Store views exist only when the recording has upper entries (no flag needed).
          if (action == Action::GenSimpleC && needRamViews) {
            const auto counts = state->upperStoreCounts();
            std::vector<uint8_t> views;
            for (const auto &count : counts) {
              if (!count.entries)
                continue;
              if (count.store == A2_LC_STORE_BANK1) {
                views.push_back(A2_LC_STORE_BANK1);
              } else if (count.store == A2_LC_STORE_BANK2) {
                views.push_back(A2_LC_STORE_BANK2);
              } else if (count.store == A2_LC_STORE_HIGH &&
                         std::none_of(counts.begin(), counts.end(), [](const auto &c) {
                           return c.store == A2_LC_STORE_BANK2 && c.entries; })) {
                views.push_back(A2_LC_STORE_BANK2); // HIGH alone: RAM2 view (plan 5.4)
              }
            }
            // The ROM view exists only when the recording has ROM-store entries.
            const auto &cardStart = runDataCache.get(sourcePath)->languageCardStart;
            for (const auto &count : counts)
              if (count.store == A2_LC_STORE_ROM && count.entries && cardStart)
                views.push_back(A2_LC_STORE_ROM);
            std::sort(views.begin(), views.end());
            views.erase(std::unique(views.begin(), views.end()), views.end());
            for (uint8_t store : views) {
              auto view = std::make_shared<Disas>(sourcePath);
              view->setRunData(runDataCache.get(sourcePath));
              view->setUseFirstObserved(true);
              if (selectedDisk2ROM)
                view->setDisk2ROM(*selectedDisk2ROM);
              if (rom) {
                view->loadROM(binary.data(), binary.size(), true);
                view->setStart(view->peek16(0xFFFC));
              } else {
                view->loadBinary(start, binary.data(), binary.size(), false);
                view->setStart(start);
              }
              // Code-at edges describe the main image; they do not apply to a
              // card view (the same address can be ROM in one view, RAM in another).
              // Views use their own caches so they cannot change the main output.
              view->setDisassemblyBodyCache(std::make_shared<DisassemblyBodyCache>());
              view->setCompactAsmBlockStore(std::make_shared<CompactAsmBlockStore>());
              view->setQuietDiagnostics(true);
              view->setGenerationMode(true);
              view->setGenerationIndex(representatives[i]);
              view->materializeFromProjection(projection, representativeMap.values.at(i),
                                              representativeMap.cardValues.at(i));
              view->materializeStoreView(store);
              view->run(false);
              view->restoreStoreViewImage();
              view->compactGenerationBlocks(nullptr); // store evidence is per store (plan T2)
              storeViews[store].push_back(std::move(view));
            }
            // Pick this representative's HIGH view (BANK2 preferred).
            for (uint8_t store : {A2_LC_STORE_BANK2, A2_LC_STORE_BANK1})
              if (std::find(views.begin(), views.end(), store) != views.end()) {
                highViews.push_back(storeViews[store].back().get());
                break;
              }
          }
          generationStates.push_back(std::move(state));
        }
      }
      if (a2tc_timing::enabled())
        std::fprintf(
            stderr,
            "A2TC_TIMING phase=state aggregate state_count=%zu cache_hits=%zu "
            "cache_misses=%zu compact_store_blocks=%zu materialize_ms=%llu "
            "run_ms=%llu compact_ms=%llu observation_ms=%llu release_ms=%llu\n",
            generationStates.size(),
            disassemblyBodyCache->hits(),
            disassemblyBodyCache->misses(),
            compactBlockStore->size(),
            static_cast<unsigned long long>(materializeElapsedMs),
            static_cast<unsigned long long>(runElapsedMs),
            static_cast<unsigned long long>(compactElapsedMs),
            static_cast<unsigned long long>(observationElapsedMs),
            static_cast<unsigned long long>(releaseElapsedMs));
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
      if (generationOutput) {
        std::vector<Disas *> states;
        states.reserve(generationStates.size());
        for (const auto &state : generationStates)
          states.push_back(state.get());
        a2tc_timing::Timer emitTiming("emit");
        std::map<uint8_t, std::vector<Disas *>> viewStates;
        for (const auto &[store, views] : storeViews)
          for (const auto &view : views)
            viewStates[store].push_back(view.get());
        if (!highViews.empty())
          viewStates[A2_LC_STORE_HIGH] = highViews;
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
