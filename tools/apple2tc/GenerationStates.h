/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "Disas.h"
#include "ReplacementRegions.h"
#include "Timing.h"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

/// Loads each run-data file once.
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

/// Everything `buildGenerationStates()` needs from the command line.
struct GenerationStateInputs {
  /// The base `Disas`, already configured (run data, disk II ROM, code-at
  /// edges, binary loaded). It becomes the first state.
  std::shared_ptr<Disas> dis;
  std::vector<std::string> runDataPaths;
  std::string runDataPath;
  RunDataCache *runDataCache = nullptr;
  const std::vector<uint8_t> *binary = nullptr;
  uint16_t start = 0;
  bool rom = false;
  std::optional<bool> selectedDisk2ROM;
  std::vector<CodeAtEdge> codeAtEdges;
  bool replacementRegions = true;
  bool replacementReportOnly = false;
  replacement_regions::Options regionOptions;
};

/// The states of one generation run and what the planner needs besides them.
struct GenerationStateSet {
  /// states[0] is the base.
  std::vector<std::shared_ptr<Disas>> states;
  /// Per card store, one view per representative state.
  std::map<uint8_t, std::vector<std::shared_ptr<Disas>>> storeViews;
  /// One HIGH view per representative (BANK2 preferred); points into storeViews.
  std::vector<Disas *> highViews;
  std::map<uint16_t, std::set<uint8_t>> streamedOpcodeEvidence;
  RegionLayout regionLayout;
  /// Owned here so that regionLayout.plan stays valid when the set is moved.
  std::shared_ptr<replacement_regions::Plan> regionPlan;
};

/// Infer replacement regions (empty when disabled). Prints the report when
/// A2TC_VERBOSE or `replacementReportOnly` is set.
std::shared_ptr<replacement_regions::Plan> inferReplacementRegions(
    const GenerationStateInputs &in);

/// Sorted, duplicate-free run-data paths.
std::vector<std::string> sortedRunDataPaths(std::vector<std::string> paths);

/// Build one `Disas` per representative generation state (plus the language-card
/// store views) for every run-data file.
GenerationStateSet buildGenerationStates(
    const GenerationStateInputs &in, std::shared_ptr<replacement_regions::Plan> regionPlan);
