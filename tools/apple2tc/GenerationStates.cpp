/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "GenerationStates.h"

#include "Timing.h"
#include "VariantPlan.h"
#include "apple2tc/a2io.h"

#include <algorithm>
#include <cstdlib>
#include <unordered_map>

std::vector<std::string> sortedRunDataPaths(std::vector<std::string> paths) {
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

std::shared_ptr<replacement_regions::Plan> inferReplacementRegions(
    const GenerationStateInputs &in) {
  const auto &runDataPaths = in.runDataPaths;
  auto &runDataCache = *in.runDataCache;
  const auto &binary = *in.binary;
  const auto start = in.start;
  const bool rom = in.rom;
  const auto &regionOptions = in.regionOptions;
  const bool replacementReportOnly = in.replacementReportOnly;
  if (!in.replacementRegions)
    return nullptr;
  std::shared_ptr<replacement_regions::Plan> regionPlanPtr;
  std::optional<replacement_regions::Plan> regionPlan;
  {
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
    regionPlanPtr = std::make_shared<replacement_regions::Plan>(std::move(*regionPlan));
  }
  return regionPlanPtr;
}

GenerationStateSet buildGenerationStates(
    const GenerationStateInputs &in, std::shared_ptr<replacement_regions::Plan> regionPlanPtr) {
  GenerationStateSet set;
  const auto &dis = in.dis;
  const auto &runDataPaths = in.runDataPaths;
  const auto &runDataPath = in.runDataPath;
  auto &runDataCache = *in.runDataCache;
  const auto &binary = *in.binary;
  const auto start = in.start;
  const bool rom = in.rom;
  const auto &selectedDisk2ROM = in.selectedDisk2ROM;
  const auto &codeAtEdges = in.codeAtEdges;
  auto &generationStates = set.states;
  auto &storeViews = set.storeViews;
  auto &highViews = set.highViews;
  auto &streamedOpcodeEvidence = set.streamedOpcodeEvidence;
  auto &regionLayout = set.regionLayout;
  const replacement_regions::Plan *regionPlan = regionPlanPtr.get();
  set.regionPlan = std::move(regionPlanPtr);
    auto &stateVersions = regionLayout.stateVersions;
    uint64_t materializeElapsedMs = 0;
    uint64_t runElapsedMs = 0;
    uint64_t compactElapsedMs = 0;
    uint64_t observationElapsedMs = 0;
    uint64_t releaseElapsedMs = 0;
    {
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
          regionLayout.plan = regionPlan;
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
          {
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
          if (needRamViews) {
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
  }
  return set;
}
