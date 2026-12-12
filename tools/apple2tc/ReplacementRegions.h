/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

// Inference of "replacement regions": address ranges whose code was replaced
// in bulk (relocation, overlays). See
// docs/plans/2026-12-12-replacement-regions-plan.md, Sections 3 and 4.3-4.5.
//
// This header deliberately does not depend on Disas.h so that the inference
// can be unit tested on synthetic recordings.

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace replacement_regions {

struct Options {
  /// Event threshold T: qualifying bytes in one cluster of one generation.
  uint32_t minBytes = 128;
  /// Cluster gap G inside one generation.
  uint32_t gap = 256;
  /// Seeds at most this far apart are merged into one candidate region.
  uint32_t mergeGap = 512;
  /// Neighbouring regions with identical event generations and at most this
  /// gap are coalesced.
  uint32_t coalesceSpan = 4096;
  size_t maxRegions = 8;
  size_t maxVersionsPerRegion = 16;
  size_t maxSignatureCandidates = 256;
};

struct SegmentRef {
  uint16_t addr;
  const uint8_t *bytes;
  size_t size;
};
struct GenerationRef {
  uint16_t writerPC;
  std::vector<SegmentRef> segments;
};
struct FirstInstructionRef {
  uint16_t pc;
  uint8_t size;
  std::array<uint8_t, 3> bytes;
};
struct SourceRef {
  std::string path;
  std::vector<GenerationRef> generations;
  std::vector<FirstInstructionRef> firstInstructions;
};

/// 0x10000 entries; the input image byte or -1 where nothing is mapped.
using BaseImage = std::vector<int16_t>;

struct Epoch {
  uint32_t startGeneration = 0, endGeneration = 0; // [start, end)
  uint16_t writerPC = 0;
  uint32_t eventBytes = 0, foldCount = 0;
  uint32_t version = 0;
};

struct Fold {
  uint32_t generation;
  uint16_t address;
  uint8_t value;
};

struct Version {
  bool installed = false;
  /// hi-lo+1 entries, -1 where the byte is unknown.
  std::vector<int16_t> content;
  /// (source path, epoch start generation, writer PC)
  std::vector<std::tuple<std::string, uint32_t, uint16_t>> provenance;
};

struct Region {
  uint16_t lo = 0, hi = 0;
  std::vector<Version> versions;
  std::map<std::string, std::vector<Epoch>> epochsBySource;
};

struct Plan {
  std::vector<Region> regions;
  /// Sorted by generation, then address.
  std::map<std::string, std::vector<Fold>> foldsBySource;
  std::vector<std::string> diagnostics;

  /// Version of region `region` in effect at `generation` of `source`.
  uint32_t versionOf(size_t region, const std::string &source, uint32_t generation) const;
  /// The region containing `address`, if any.
  std::optional<size_t> regionOf(uint16_t address) const;
};

Plan infer(const std::vector<SourceRef> &sources, const BaseImage &base, const Options &options);

/// Deterministic text description of a plan, one line per region, version,
/// epoch, fold count and diagnostic. Used for verbose reports and tests.
std::string describe(const Plan &plan);

} // namespace replacement_regions
