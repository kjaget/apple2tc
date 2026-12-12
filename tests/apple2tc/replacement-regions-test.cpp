/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "ReplacementRegions.h"

#include <cstdlib>
#include <deque>
#include <iostream>

using namespace replacement_regions;

namespace {

int s_failures = 0;

#define CHECK(cond)                                                              \
  do {                                                                           \
    if (!(cond)) {                                                               \
      std::cerr << __FILE__ << ":" << __LINE__ << ": check failed: " #cond "\n"; \
      ++s_failures;                                                              \
    }                                                                            \
  } while (0)

// A synthetic recording. Generation 0 is created empty, like a real one.
struct Source {
  std::deque<std::vector<uint8_t>> storage;
  SourceRef ref;
  explicit Source(std::string path) {
    ref.path = std::move(path);
    ref.generations.push_back({0, {}});
  }
  // Add a generation made of (address, count, value) fills.
  void gen(uint16_t writerPC, std::vector<std::tuple<uint16_t, size_t, uint8_t>> fills) {
    GenerationRef generation{writerPC, {}};
    for (const auto &[address, count, value] : fills) {
      storage.emplace_back(count, value);
      generation.segments.push_back({address, storage.back().data(), count});
    }
    ref.generations.push_back(std::move(generation));
  }
  void instruction(uint16_t pc, std::vector<uint8_t> bytes) {
    FirstInstructionRef fi{pc, (uint8_t)bytes.size(), {0, 0, 0}};
    for (size_t i = 0; i < bytes.size(); ++i)
      fi.bytes[i] = bytes[i];
    ref.firstInstructions.push_back(fi);
  }
};

BaseImage emptyBase() {
  return BaseImage(0x10000, -1);
}

void mapBase(BaseImage &base, uint16_t from, size_t count, uint8_t value) {
  for (size_t i = 0; i < count; ++i)
    base[from + i] = value;
}

// Small thresholds so that fixtures stay small.
Options smallOptions() {
  Options options;
  options.minBytes = 16;
  options.gap = 32;
  options.mergeGap = 64;
  options.coalesceSpan = 512;
  return options;
}

void testNoEventForCodeGenerator() {
  // Bolo code generator shape: 115-byte chunks over mapped, different bytes.
  BaseImage base = emptyBase();
  mapBase(base, 0x4000, 0x2000, 0x11);
  Source source("s");
  for (unsigned i = 0; i < 20; ++i)
    source.gen(0x1234, {{(uint16_t)(0x4000 + 114 * i), 115, 0x22}});
  Plan plan = infer({source.ref}, base, Options());
  CHECK(plan.regions.empty());
}

void testThresholdBoundary() {
  BaseImage base = emptyBase();
  mapBase(base, 0x6000, 0x400, 0x11);
  {
    Source source("s");
    source.gen(0x961A, {{0x6000, 128, 0x22}});
    Plan plan = infer({source.ref}, base, Options());
    CHECK(plan.regions.size() == 1);
    CHECK(plan.regions[0].lo == 0x6000 && plan.regions[0].hi == 0x607F);
    CHECK(plan.regions[0].versions.size() == 2);
    CHECK(!plan.regions[0].versions[0].installed);
    CHECK(plan.regions[0].versions[1].installed);
    CHECK(plan.versionOf(0, "s", 0) == 0);
    CHECK(plan.versionOf(0, "s", 1) == 1);
    CHECK(plan.regionOf(0x6000) && plan.regionOf(0x607F));
    CHECK(!plan.regionOf(0x6080) && !plan.regionOf(0x5FFF));
    const auto &epoch = plan.regions[0].epochsBySource.at("s")[1];
    CHECK(epoch.writerPC == 0x961A && epoch.eventBytes == 128);
  }
  {
    Source source("s");
    source.gen(0x961A, {{0x6000, 127, 0x22}});
    CHECK(infer({source.ref}, base, Options()).regions.empty());
  }
}

void testGradualArrival() {
  BaseImage base = emptyBase();
  mapBase(base, 0x6000, 0x400, 0x11);
  Source source("s");
  source.gen(0x1111, {{0x6000, 0x40, 0x22}, {0x6060, 0x40, 0x22}});
  source.gen(0x2222, {{0x6040, 0x20, 0x22}}); // first records arrive later
  Plan plan = infer({source.ref}, base, smallOptions());
  CHECK(plan.regions.size() == 1);
  const Region &region = plan.regions.at(0);
  CHECK(region.lo == 0x6000 && region.hi == 0x609F);
  CHECK(region.versions.size() == 2);
  CHECK(!region.versions[0].installed);
  CHECK(region.versions[1].content[0x40] == 0x22);
  CHECK(region.versions[0].content[0x40] == 0x11);
  const auto &epochs = region.epochsBySource.at("s");
  CHECK(epochs.size() == 2); // one event only
  CHECK(epochs[1].foldCount == 0x20);
  const auto &folds = plan.foldsBySource.at("s");
  CHECK(folds.size() == 0x20);
  CHECK(folds.front().generation == 1 && folds.front().address == 0x6040 &&
        folds.front().value == 0x22);
}

void testPreInstallExecution() {
  BaseImage base = emptyBase();
  mapBase(base, 0x6000, 0x400, 0x11);
  Source source("s");
  source.gen(0x1111, {{0x6000, 0x40, 0x22}, {0x6060, 0x40, 0x22}});
  source.gen(0x2222, {{0x6040, 0x20, 0x22}});
  // The base byte at $6050 ran before the install.
  source.instruction(0x6050, {0x11});
  Plan plan = infer({source.ref}, base, smallOptions());
  CHECK(plan.regions.size() == 1);
  CHECK(plan.regions[0].versions[0].installed);
  CHECK(plan.regions[0].epochsBySource.at("s")[1].foldCount == 0x1F); // rule 3
}

void testOverlayRestore() {
  BaseImage base = emptyBase();
  Source source("s");
  source.gen(0x1000, {{0x6000, 64, 0x11}}); // A
  source.gen(0x1001, {{0x6000, 64, 0x22}}); // B
  source.gen(0x1002, {{0x6000, 64, 0x11}}); // A again
  Plan plan = infer({source.ref}, base, smallOptions());
  CHECK(plan.regions.size() == 1);
  const Region &region = plan.regions.at(0);
  CHECK(region.versions.size() == 2);
  CHECK(region.versions[0].installed && region.versions[1].installed);
  CHECK(plan.versionOf(0, "s", 1) == 0);
  CHECK(plan.versionOf(0, "s", 2) == 1);
  CHECK(plan.versionOf(0, "s", 3) == 0);
  CHECK(region.epochsBySource.at("s").size() == 3);
}

void testPartialReplacementKeepsPredecessor() {
  BaseImage base = emptyBase();
  Source source("s");
  source.gen(0x1000, {{0x6000, 64, 0x11}});
  source.gen(0x1001, {{0x6000, 64, 0x22}});
  source.gen(0x1002, {{0x6000, 32, 0x33}}); // changes only the first half
  Plan plan = infer({source.ref}, base, smallOptions());
  CHECK(plan.regions.size() == 1);
  const Region &region = plan.regions.at(0);
  CHECK(region.lo == 0x6000 && region.hi == 0x603F);
  CHECK(region.versions.size() == 3);
  CHECK(region.versions[2].content[0] == 0x33);
  CHECK(region.versions[2].content[0x20] == 0x22);
}

void testFoldRuleTwo() {
  BaseImage base = emptyBase();
  Source source("s");
  source.gen(0x1000, {{0x6000, 0x30, 0x11}, {0x6038, 8, 0x11}}); // $6030-$6037 unrecorded
  source.gen(0x1001, {{0x6000, 0x20, 0x22}, {0x6038, 8, 0x22}}); // event: epoch 1
  source.gen(0x1002, {{0x6030, 1, 0x33}});                       // folded into epoch 1
  source.gen(0x1003, {{0x6000, 0x20, 0x44}, {0x6038, 8, 0x44}}); // event: epoch 2
  source.gen(0x1004, {{0x6030, 1, 0x55}});                       // differs from epoch 1: no fold
  Plan plan = infer({source.ref}, base, smallOptions());
  CHECK(plan.regions.size() == 1);
  const auto &folds = plan.foldsBySource.at("s");
  CHECK(folds.size() == 1);
  CHECK(folds[0].address == 0x6030 && folds[0].value == 0x33 && folds[0].generation == 2);
}

void testMergeAndCoalesce() {
  auto build = [](unsigned secondEvent) {
    Source source("s");
    source.gen(0x1000, {{0x6000, 64, 0x11}, {0x6100, 64, 0x11}});
    if (secondEvent == 2) {
      source.gen(0x1001, {{0x6000, 64, 0x22}, {0x6100, 64, 0x22}});
    } else {
      source.gen(0x1001, {{0x6000, 64, 0x22}});
      source.gen(0x1002, {{0x6100, 64, 0x22}});
    }
    return source;
  };
  BaseImage base = emptyBase();
  {
    Source source = build(2);
    Plan plan = infer({source.ref}, base, smallOptions()); // gap 192 > mergeGap 64
    CHECK(plan.regions.size() == 1); // identical events, within coalesceSpan
    CHECK(plan.regions[0].lo == 0x6000 && plan.regions[0].hi == 0x613F);
  }
  {
    Source source = build(2);
    Options options = smallOptions();
    options.coalesceSpan = 100;
    CHECK(infer({source.ref}, base, options).regions.size() == 2);
  }
  {
    Source source = build(2);
    Options options = smallOptions();
    options.mergeGap = 256; // step B merges the seeds
    options.coalesceSpan = 0;
    Plan plan = infer({source.ref}, base, options);
    CHECK(plan.regions.size() == 1);
  }
  {
    Source source = build(3); // different event generations: no coalescing
    Plan plan = infer({source.ref}, base, smallOptions());
    CHECK(plan.regions.size() == 2);
  }
}

void testBudgets() {
  BaseImage base = emptyBase();
  {
    Source source("s");
    std::vector<std::tuple<uint16_t, size_t, uint8_t>> first, second;
    for (unsigned i = 0; i < 9; ++i) {
      first.emplace_back((uint16_t)(0x1000 + 0x400 * i), 16 + i, 0x11);
      second.emplace_back((uint16_t)(0x1000 + 0x400 * i), 16 + i, 0x22);
    }
    source.gen(0x1000, first);
    source.gen(0x1001, second);
    Plan plan = infer({source.ref}, base, smallOptions());
    CHECK(plan.regions.size() == 8);
    CHECK(plan.regions.front().lo == 0x1400); // the smallest (first) one was dropped
    CHECK(plan.diagnostics.size() == 1);
  }
  {
    Source source("s");
    source.gen(0x1000, {{0x6000, 64, 0x11}});
    for (unsigned i = 0; i < 17; ++i)
      source.gen(0x1001, {{0x6000, 64, (uint8_t)(0x20 + i)}});
    Plan plan = infer({source.ref}, base, smallOptions());
    CHECK(plan.regions.empty());
    CHECK(plan.diagnostics.size() == 1);
    CHECK(plan.foldsBySource.empty());
  }
}

void testIgnoredAddresses() {
  BaseImage base = emptyBase();
  mapBase(base, 0x0100, 0x100, 0x11);
  mapBase(base, 0xC100, 0x100, 0x11);
  Source source("s");
  source.gen(0x1000, {{0x0100, 0x80, 0x22}, {0xC100, 0x80, 0x22}});
  CHECK(infer({source.ref}, base, smallOptions()).regions.empty());
}

void testLargeGenerationLastWriteWins() {
  // More than 32767 recorded bytes in one generation, with a later segment
  // rewriting an address whose per-generation list index is past 32767.
  BaseImage base = emptyBase();
  mapBase(base, 0x0800, 0x9000, 0x11);
  Source source("s");
  source.gen(0x1000, {{0x0800, 0x9000, 0x22}, {0x8800, 1, 0x33}});
  Plan plan = infer({source.ref}, base, Options());
  CHECK(plan.regions.size() == 1);
  if (plan.regions.size() == 1 && plan.regions[0].versions.size() == 2) {
    const auto &content = plan.regions[0].versions[1].content;
    CHECK(content.at(0x8800 - plan.regions[0].lo) == 0x33);
    CHECK(content.at(0x8801 - plan.regions[0].lo) == 0x22);
  }
}

void testOrderIndependence() {
  BaseImage base = emptyBase();
  mapBase(base, 0x6000, 0x400, 0x11);
  Source a("a"), b("b");
  a.gen(0x1000, {{0x6000, 64, 0x22}});
  a.gen(0x1001, {{0x6040, 16, 0x22}});
  b.gen(0x1000, {{0x6100, 64, 0x33}});
  b.gen(0x1001, {{0x6100, 64, 0x44}});
  const std::string forward = describe(infer({a.ref, b.ref}, base, smallOptions()));
  const std::string reverse = describe(infer({b.ref, a.ref}, base, smallOptions()));
  CHECK(forward == reverse);
  CHECK(!forward.empty());
}

} // namespace

int main() {
  testNoEventForCodeGenerator();
  testThresholdBoundary();
  testGradualArrival();
  testPreInstallExecution();
  testOverlayRestore();
  testPartialReplacementKeepsPredecessor();
  testFoldRuleTwo();
  testMergeAndCoalesce();
  testBudgets();
  testIgnoredAddresses();
  testOrderIndependence();
  testLargeGenerationLastWriteWins();
  return s_failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
