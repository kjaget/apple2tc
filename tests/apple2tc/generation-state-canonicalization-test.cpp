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
#include <set>
#include <vector>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static uint64_t constantHash(const generation_state::Projection &) {
  return 0;
}

static generation_state::Projection baseProjection() {
  return {{0x0100, 0x0101, 0x0102, 0x0103, 0x0200}, {0x10, 0x20, 0x30, 0x40, -1}};
}

static void testCumulativePartialSegmentsCanonicalize() {
  using generation_state::Canonicalizer;

  const auto base = baseProjection();
  auto generation0 = base;
  generation_state::applySegment(generation0, 0x0100, {0xaa});

  auto generation1 = generation0;
  generation_state::applySegment(generation1, 0x0101, {0x20});

  auto generation2 = generation1;
  generation_state::applySegment(generation2, 0x0102, {0xbb});

  check(generation1.values[0] == 0xaa && generation1.values[1] == 0x20 &&
            generation1.values[2] == 0x30 && generation1.values[3] == 0x40,
        "partial segment preserves input bytes outside its range and earlier overlays");
  check(generation1.values[4] == -1, "partial segment preserves unrelated unmapped memory");
  check(generation2.values[0] == 0xaa && generation2.values[1] == 0x20 &&
            generation2.values[2] == 0xbb && generation2.values[3] == 0x40,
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

// A relocation whose later parts arrive gradually: generation 1 installs the
// first half, generation 2 records the second half. With the second half
// folded into generation 1 (replacement-region plan, section 4.4) the two
// generations are one state.
static void testFoldedGradualArrivalCanonicalizes() {
  using generation_state::Canonicalizer;
  const generation_state::Projection initial{{0x6000, 0x6001, 0x6002, 0x6003}, {0x11, 0x11, 0x11, 0x11}};
  auto run = [&](bool fold) {
    Canonicalizer canonicalizer;
    auto state = initial;
    canonicalizer.intern(state);
    generation_state::applySegment(state, 0x6000, {0x22, 0x22});
    if (fold) {
      generation_state::setProjectionByte(state, 0x6002, 0x22);
      generation_state::setProjectionByte(state, 0x6003, 0x22);
    }
    canonicalizer.intern(state);
    generation_state::applySegment(state, 0x6002, {0x22, 0x22});
    canonicalizer.intern(state);
    return canonicalizer.size();
  };
  check(run(false) == 3, "without folds each arrival is a distinct state");
  check(run(true) == 2, "with folds the gradual arrival is one state");
  bool threw = false;
  try {
    auto state = initial;
    generation_state::setProjectionByte(state, 0x7000, 1);
  } catch (const std::logic_error &) {
    threw = true;
  }
  check(threw, "setProjectionByte rejects untouched addresses");
}

static void testRestoredStatesRetainGenerationAliases() {
  using generation_state::Canonicalizer;
  using generation_state::RepresentativeMap;

  auto initial = baseProjection();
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
  check(canonicalizer.representative(0) == initial.values &&
            canonicalizer.representative(1) == installed.values,
        "canonical representatives retain exact materialized snapshots");
}

static void testMappingAndBytesArePartOfState() {
  using generation_state::Canonicalizer;

  const auto base = baseProjection();
  auto differentMapping = base;
  generation_state::applySegment(differentMapping, 0x0200, {0xff});
  auto differentByte = base;
  differentByte.values[0] = 0x99;

  Canonicalizer canonicalizer(constantHash);
  const auto original = canonicalizer.intern(base);
  const auto mapping = canonicalizer.intern(differentMapping);
  const auto byte = canonicalizer.intern(differentByte);
  const auto repeated = canonicalizer.intern(base);
  check(original.inserted && mapping.inserted && byte.inserted &&
            !repeated.inserted && repeated.representative == original.representative,
        "exact equality distinguishes mapped and changed bytes even when hashes collide");
  check(canonicalizer.size() == 3, "all semantically distinct snapshots remain separate");
}

static void testUnmappedBytesCanonicalizeWhenObservedOrWritten() {
  using generation_state::Canonicalizer;

  const auto base = baseProjection();
  auto firstObserved = base;
  firstObserved.values[4] = 0x77;
  auto laterWritten = base;
  generation_state::applySegment(laterWritten, 0x0200, {0x77});
  auto stillUnmapped = base;

  Canonicalizer canonicalizer;
  const auto unmapped = canonicalizer.intern(stillUnmapped);
  const auto observed = canonicalizer.intern(firstObserved);
  const auto written = canonicalizer.intern(laterWritten);
  const auto repeatedUnmapped = canonicalizer.intern(base);
  check(unmapped.inserted && observed.inserted && !written.inserted,
        "first observation and later write of an unmapped byte share one mapped representative");
  check(written.representative == observed.representative && repeatedUnmapped.inserted == false &&
            repeatedUnmapped.representative == unmapped.representative,
        "an address that stays unmapped keeps its own representative");
  check(canonicalizer.size() == 2, "unmapped and mapped states remain distinct");
}

static void testGenerationObservationSparseAccess() {
  generation_state::GenerationObservation observation;
  observation.sourcePath = "recording.json";
  observation.representativeIndex = 12;
  observation.projection = {{0x0100, 0x0200}, {0xA9, -1}};
  observation.compactBlockHandles = {7, 9};
  observation.setExtraByte(0xD000, 0xEA, false);

  check(observation.sourcePath == "recording.json" &&
            observation.representativeIndex == 12,
        "generation observation retains source and representative identity");
  check(observation.compactBlockHandles == std::vector<uint32_t>{7, 9},
        "generation observation retains compact block handles");
  check(observation.readByte(0x0100) == 0xA9 &&
            observation.memoryWritability(0x0100) == true,
        "generation observation reads known projected bytes");
  check(!observation.hasKnownByte(0x0200) &&
            !observation.readByte(0x0200) &&
            !observation.memoryWritability(0x0200),
        "generation observation preserves unmapped projection bytes");
  check(observation.readByte(0xD000) == 0xEA &&
            observation.memoryWritability(0xD000) == false,
        "generation observation preserves extra read-only bytes");
  check(!observation.readByte(0x0400) &&
            !observation.memoryWritability(0x0400),
        "generation observation returns null for absent bytes");
}

static void testPackedMemoryMappingBoundaries() {
  generation_state::PackedMemoryMapping mapping;
  check(mapping.get(0x0000) == generation_state::PackedMemoryMapping::State::Unmapped &&
            mapping.get(0xffff) == generation_state::PackedMemoryMapping::State::Unmapped,
        "packed mapping starts unmapped");
  mapping.setRange(0x0400, 0x04ff, generation_state::PackedMemoryMapping::State::Writable);
  mapping.setRange(0xd000, 0xffff, generation_state::PackedMemoryMapping::State::ReadOnly);
  check(mapping.get(0x0400) == generation_state::PackedMemoryMapping::State::Writable &&
            mapping.get(0x04ff) == generation_state::PackedMemoryMapping::State::Writable &&
            mapping.get(0x0500) == generation_state::PackedMemoryMapping::State::Unmapped,
        "packed mapping handles low-RAM boundaries");
  check(mapping.get(0xcfff) == generation_state::PackedMemoryMapping::State::Unmapped &&
            mapping.get(0xd000) == generation_state::PackedMemoryMapping::State::ReadOnly &&
            mapping.get(0xffff) == generation_state::PackedMemoryMapping::State::ReadOnly,
        "packed mapping handles ROM boundaries");
}

static void testGenerationObservationInterningKeepsSourceAliases() {
  generation_state::GenerationObservation a;
  a.sourcePath = "a.json";
  a.representativeIndex = 3;
  a.projection = {{0x0100}, {0xAA}};
  a.compactBlockHandles = {42};
  generation_state::GenerationObservation b = a;
  b.sourcePath = "b.json";
  b.representativeIndex = 7;

  generation_state::ObservationInterner interner;
  const auto first = interner.intern(a);
  const auto duplicate = interner.intern(b);
  check(first.inserted && !duplicate.inserted &&
        first.observation == duplicate.observation,
        "exact observations deduplicate across source files");
  check(interner.size() == 1,
        "source aliases do not create extra observations");
  check(interner.observation(first.observation).sourceAliases ==
        std::set<std::string>{"a.json", "b.json"},
        "deduplicated observations retain both source aliases");
}

// States that differ only in card RAM are distinct representatives (plan
// Section 5.4): the HIGH store and bank 2 carry code that main RAM does not show.
static void testCardOnlyDifferencesAreDistinctStates() {
  using generation_state::Canonicalizer;
  auto base = baseProjection();
  base.cardTouched = {generation_state::kCardBank2Base + 0x123,
                      generation_state::kCardHighBase + 0x10};
  base.cardValues = {0x72, 0x73};

  auto highOnly = base;
  generation_state::applyCardSegment(highOnly, generation_state::kCardHighBase + 0x10, {0x99});
  auto bank2Only = base;
  generation_state::applyCardSegment(bank2Only, generation_state::kCardBank2Base + 0x123, {0x98});
  auto sameAsBase = base;
  generation_state::applyCardSegment(sameAsBase, generation_state::kCardHighBase + 0x10, {0x73});

  Canonicalizer canonicalizer;
  const auto first = canonicalizer.intern(base);
  const auto high = canonicalizer.intern(highOnly);
  const auto bank2 = canonicalizer.intern(bank2Only);
  const auto same = canonicalizer.intern(sameAsBase);
  check(first.inserted && high.inserted && bank2.inserted,
        "card-only byte changes create distinct representatives");
  check(high.representative != bank2.representative && high.representative != first.representative,
        "HIGH and bank 2 card bytes are distinguished");
  check(!same.inserted && same.representative == first.representative,
        "rewriting a card byte with its current value reuses the representative");
  check(canonicalizer.size() == 3, "card-only states are retained separately");
}

int main() {
  testCumulativePartialSegmentsCanonicalize();
  testCardOnlyDifferencesAreDistinctStates();
  testFoldedGradualArrivalCanonicalizes();
  testRestoredStatesRetainGenerationAliases();
  testMappingAndBytesArePartOfState();
  testUnmappedBytesCanonicalizeWhenObservedOrWritten();
  testGenerationObservationSparseAccess();
  testPackedMemoryMappingBoundaries();
  testGenerationObservationInterningKeepsSourceAliases();
  return 0;
}
