/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

/// Planning for generation output (docs/plans/2026-12-13-ir-generation-plan.md,
/// Stage I2). The structs hold no FILE * and no C text, so that Simple C and IR
/// can both consume them.

#include "Disas.h"
#include "VariantPlan.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

// Planning inputs and results for one unit of generated code (plan section 4.7).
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

struct RegionUnits {
  size_t regionIndex;
  variant_plan::RegionSignature signature;
  /// Planned units by version id; absent for versions without states.
  std::map<uint32_t, UnitPlan> units;
};

/// One language-card store unit (plan 5.5): the bodies planned from the store's
/// views and the function that runs them while the mapping selects the store.
struct StoreUnitPlan {
  int storeId = 0;     // UPPER_STORE_* value the mapping reports
  std::string name;    // "rom", "bank1", "bank2" or "high"
  std::string prefix;  // prefix of the variant tables and cases
  std::function<bool(uint16_t)> owns;
  UnitPlan unit;
};

/// The numbers of the "Generation-aware summary" line.
struct GenerationSummary {
  size_t sources = 0;
  uint64_t generations = 0;
  size_t representatives = 0;
  size_t variableSites = 0;
  size_t bodies = 0;
  uint64_t keyedEntries = 0;
  size_t unsupportedEntries = 0;
  size_t regions = 0;
  size_t regionVersions = 0;
  size_t stores = 0;
};

/// The first line of generation output ("// Generation-aware summary: ...").
std::string generationSummaryLine(const GenerationSummary &summary);

/// The planning result for one program: the common unit, the region units with
/// their signatures, and the store units.
struct GenerationPlan {
  std::vector<Disas *> states;           // common-unit states, global order
  UnitSpec commonSpec;                   // ownership predicate of the common unit
  UnitPlan common;
  std::vector<RegionUnits> regions;      // signature + UnitPlan per installed version
  std::vector<StoreUnitPlan> stores;     // empty when no store units
  const RegionLayout *layout = nullptr;  // owns the replacement-region plan
  GenerationSummary summary;
};

/// Plan common, region and store units. Prints the planning diagnostics
/// (warnings, A2TC_VERBOSE lists) to stderr. Prepares the states first: shares
/// one compact block store and compacts each state.
GenerationPlan planGeneration(
    const std::vector<Disas *> &states, const UnitContext &context, const RegionLayout *layout,
    const std::map<uint8_t, std::vector<Disas *>> *storeViews);

/// What is known about one planned body, shared by every back end. The
/// checks that the body has recorded source blocks happen in describeBody().
struct BodyView {
  Disas *state = nullptr; // the state the body was taken from
  const variant_plan::VirtualBlock *block = nullptr;
  /// All instructions of the source block; the body is [begin, end).
  const std::vector<variant_plan::Instruction> *instructions = nullptr;
  size_t begin = 0;
  size_t end = 0;
  unsigned cycles = 0;                 // sum of cpuInstCycles, INVALID excluded
  /// Next pc if the last instruction falls through (empty when there is none).
  std::optional<uint16_t> fallthrough;
};
BodyView describeBody(const UnitPlan &unit, int bodyId);
