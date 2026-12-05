/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "GenerationState.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static uint64_t constantHash(const generation_state::Snapshot &) {
  return 0;
}

static generation_state::Snapshot baseSnapshot() {
  generation_state::Snapshot snapshot;
  snapshot.memory.fill(0xff);
  snapshot.rangeKinds.fill(generation_state::MemoryRangeKind::Unmapped);
  snapshot.memory[0x0100] = 0x10;
  snapshot.memory[0x0101] = 0x20;
  snapshot.memory[0x0102] = 0x30;
  snapshot.memory[0x0103] = 0x40;
  for (size_t address = 0x0100; address <= 0x0103; ++address)
    snapshot.rangeKinds[address] = generation_state::MemoryRangeKind::Writable;
  return snapshot;
}

static void testCumulativePartialSegmentsCanonicalize() {
  using generation_state::Canonicalizer;
  using generation_state::MemoryRangeKind;

  const auto base = baseSnapshot();
  auto generation0 = base;
  generation_state::applySegment(generation0, 0x0100, {0xaa});

  auto generation1 = generation0;
  generation_state::applySegment(generation1, 0x0101, {0x20});

  auto generation2 = generation1;
  generation_state::applySegment(generation2, 0x0102, {0xbb});

  check(generation1.memory[0x0100] == 0xaa && generation1.memory[0x0101] == 0x20 &&
            generation1.memory[0x0102] == 0x30 && generation1.memory[0x0103] == 0x40,
        "partial segment preserves input bytes outside its range and earlier overlays");
  check(generation1.memory[0x0200] == 0xff &&
            generation1.rangeKinds[0x0200] == MemoryRangeKind::Unmapped,
        "partial segment preserves unrelated unmapped memory");
  check(generation2.memory[0x0100] == 0xaa && generation2.memory[0x0101] == 0x20 &&
            generation2.memory[0x0102] == 0xbb && generation2.memory[0x0103] == 0x40,
        "later partial segment overlays cumulatively");

  Canonicalizer canonicalizer;
  const auto first = canonicalizer.intern(generation0);
  const auto repeated = canonicalizer.intern(generation1);
  const auto changed = canonicalizer.intern(generation2);
  check(first.inserted && first.representative == 0, "first state becomes representative");
  check(!repeated.inserted && repeated.representative == first.representative,
        "no-op partial overlay reuses the same representative");
  check(changed.inserted && changed.representative != first.representative,
        "changed cumulative code byte gets a distinct representative");
  check(canonicalizer.size() == 2, "only distinct states are retained");
}

static void testRestoredStatesRetainGenerationAliases() {
  using generation_state::Canonicalizer;
  using generation_state::RepresentativeMap;

  auto initial = baseSnapshot();
  auto installed = initial;
  generation_state::applySegment(installed, 0x0100, {0xaa});
  auto restored = installed;
  generation_state::applySegment(restored, 0x0100, {0x10});
  auto duplicate = restored;
  generation_state::applySegment(duplicate, 0x0101, {0x20});

  Canonicalizer canonicalizer;
  RepresentativeMap map;
  map.record(0, canonicalizer.intern(initial));
  map.record(1, canonicalizer.intern(installed));
  map.record(2, canonicalizer.intern(restored));
  map.record(3, canonicalizer.intern(duplicate));

  check(map.representatives == std::vector<unsigned>{0, 1},
        "restored bytes reuse the original representative");
  check(map.stateToRepresentative == std::vector<unsigned>{0, 1, 0, 0},
        "every original generation keeps its representative association");
  check(canonicalizer.representative(0) == initial &&
            canonicalizer.representative(1) == installed,
        "canonical representatives retain exact materialized snapshots");
}

static void testMappingAndObservedCodeArePartOfState() {
  using generation_state::Canonicalizer;
  using generation_state::MemoryRangeKind;

  const auto base = baseSnapshot();
  auto differentMapping = base;
  differentMapping.rangeKinds[0x0103] = MemoryRangeKind::Unmapped;
  auto differentObservation = base;
  differentObservation.observedCode.emplace(0xc600, std::array<uint8_t, 3>{0xa9, 0x11, 0x60});

  Canonicalizer canonicalizer(constantHash);
  const auto original = canonicalizer.intern(base);
  const auto mapping = canonicalizer.intern(differentMapping);
  const auto observation = canonicalizer.intern(differentObservation);
  const auto repeated = canonicalizer.intern(base);
  check(original.inserted && mapping.inserted && observation.inserted &&
            !repeated.inserted && repeated.representative == original.representative,
        "exact equality distinguishes state fields even when hashes collide");
  check(canonicalizer.size() == 3, "all semantically distinct snapshots remain separate");
}

int main() {
  testCumulativePartialSegmentsCanonicalize();
  testRestoredStatesRetainGenerationAliases();
  testMappingAndObservedCodeArePartOfState();
  return 0;
}
