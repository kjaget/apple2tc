/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "GenerationState.h"
#include "OpcodeSite.h"
#include "apple2tc/d6502.h"

#include <cstdlib>
#include <iostream>
#include <map>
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

struct EvidenceSegment {
  uint16_t addr;
  std::vector<uint8_t> bytes;
};

struct EvidenceGeneration {
  std::vector<EvidenceSegment> code;
};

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

static void testOpcodeSiteEvidenceKeepsSourcesSeparate() {
  using generation_state::MemoryRangeKind;

  auto inputImage = baseSnapshot();
  std::map<uint16_t, ObservedInstruction> firstInstructions{
      {0x0100, ObservedInstruction{ThreeBytes{{0x9d, 0x55, 0x66}}, false}},
      {0x0300, ObservedInstruction{ThreeBytes{{0x60, 0x11, 0x22}}, false}},
  };
  std::vector<EvidenceGeneration> generations(2);
  generations[0].code.push_back({0x00ff, {0xa5, 0x60, 0x11, 0x22}});
  generations[1].code.push_back({0x0100, {0x9d, 0xaa, 0xbb}});
  generations[1].code.push_back({0x0300, {0xa9, 0x11, 0x60}});
  generations[1].code.push_back({0x0400, {0xea, 0x60}});

  const auto sites = generation_state::collectOpcodeSiteEvidence(
      inputImage, firstInstructions, generations);
  check(sites.size() == 2, "only first-observed instruction starts become sites");

  const auto &mappedSite = sites[0];
  check(mappedSite.address == 0x0100 && mappedSite.inputImage.has_value() &&
            mappedSite.inputImage->byteCount == 3 &&
            mappedSite.inputImage->bytes == std::array<uint8_t, 3>{0x10, 0x20, 0x30},
        "mapped input-image bytes remain separate from observations");
  check(mappedSite.firstObserved.has_value() &&
            mappedSite.firstObserved->bytes == std::array<uint8_t, 3>{0x9d, 0x55, 0x66},
        "first-observed bytes are reported independently");
  check(mappedSite.savedSegments.size() == 2 &&
            mappedSite.savedSegments[0].generation == 0 &&
            mappedSite.savedSegments[0].code.bytes == std::array<uint8_t, 3>{0x60, 0x11, 0x22} &&
            mappedSite.savedSegments[1].generation == 1 &&
            mappedSite.savedSegments[1].code.bytes == std::array<uint8_t, 3>{0x9d, 0xaa, 0xbb},
        "saved segment bytes retain their generation and site-relative contents");

  const auto &unmappedSite = sites[1];
  check(unmappedSite.address == 0x0300 && !unmappedSite.inputImage.has_value() &&
            unmappedSite.firstObserved.has_value() &&
            unmappedSite.firstObserved->bytes == std::array<uint8_t, 3>{0x60, 0x11, 0x22},
        "unmapped input bytes are not fabricated from first observations");
  check(unmappedSite.savedSegments.size() == 1 &&
            unmappedSite.savedSegments[0].generation == 1 &&
            unmappedSite.savedSegments[0].code.bytes == std::array<uint8_t, 3>{0xa9, 0x11, 0x60},
        "saved code is reported only at known instruction starts");
  check(inputImage.rangeKinds[0x0300] == MemoryRangeKind::Unmapped,
        "evidence collection does not mutate the input image");
}

static void testOpcodeSiteVariantIdentity() {
  using generation_state::CodeByteObservation;
  using generation_state::OpcodeSiteEvidence;

  OpcodeSiteEvidence opcodeSite;
  opcodeSite.address = 0x0200;
  opcodeSite.firstObserved = CodeByteObservation{{0x60, 0, 0}, 3};
  opcodeSite.savedSegments = {
      {0, CodeByteObservation{{0x9d, 0x34, 0x12}, 3}},
      {1, CodeByteObservation{{0x60, 0, 0}, 3}},
  };
  const auto opcodeVariants =
      generation_state::collectObservedOpcodeSiteVariants(opcodeSite, false);
  check(opcodeVariants.opcodeVaries() && opcodeVariants.variants.size() == 2 &&
            opcodeVariants.variants[0].instructionSize == 1 &&
            opcodeVariants.variants[1].addressingMode == CPUAddrMode::Abs_X &&
            opcodeVariants.variants[1].staticOperandBytes ==
                std::array<uint8_t, 2>{0x34, 0x12},
        "restored opcode sites deduplicate by opcode, decode and static operands");

  OpcodeSiteEvidence operandSite;
  operandSite.address = 0x0300;
  operandSite.firstObserved = CodeByteObservation{{0xad, 0x00, 0x20}, 3};
  operandSite.savedSegments = {
      {0, CodeByteObservation{{0xad}, 1}},
      {1, CodeByteObservation{{0xad, 0x01, 0x20}, 3}},
  };
  const auto staticOperands =
      generation_state::collectObservedOpcodeSiteVariants(operandSite, false);
  check(!staticOperands.opcodeVaries() && staticOperands.variants.size() == 2 &&
            staticOperands.incompleteGenerations == std::vector<size_t>{0},
        "operand-only changes are not opcode changes and incomplete bytes stay unknown");
  const auto dynamicOperands =
      generation_state::collectObservedOpcodeSiteVariants(operandSite, true);
  check(!dynamicOperands.opcodeVaries() && dynamicOperands.variants.size() == 1 &&
            dynamicOperands.variants[0].staticOperandByteCount == 0 &&
            dynamicOperands.incompleteGenerations.empty(),
        "runtime-selected operands do not split static instruction variants");
  check(&generation_state::requireKnownOpcodeSiteVariant(
            opcodeVariants.variants,
            0x0200,
            CodeByteObservation{{0x9d, 0x34, 0x12}, 3},
            false) == &opcodeVariants.variants[1],
        "known variants require an exact opcode and static-operand match");
  bool failedOnUnobservedVariant = false;
  try {
    (void)generation_state::requireKnownOpcodeSiteVariant(
        opcodeVariants.variants, 0x0200, CodeByteObservation{{0xea, 0, 0}, 3}, false);
  } catch (const std::runtime_error &) {
    failedOnUnobservedVariant = true;
  }
  check(failedOnUnobservedVariant, "unobserved valid opcode variant fails explicitly");

  generation_state::Snapshot inputImage;
  inputImage.rangeKinds.fill(generation_state::MemoryRangeKind::Unmapped);
  inputImage.memory[0x0400] = 0xea;
  inputImage.rangeKinds[0x0400] = generation_state::MemoryRangeKind::Writable;
  const std::map<uint16_t, ObservedInstruction> noObservations;
  const std::vector<EvidenceGeneration> noGenerations;
  const auto unobserved = generation_state::collectOpcodeSiteEvidence(
      inputImage, noObservations, noGenerations);
  check(unobserved.empty(), "input-image bytes alone do not create observed code sites");

  OpcodeSiteEvidence unknownSite;
  unknownSite.address = 0x0500;
  unknownSite.firstObserved = CodeByteObservation{{0x02, 0, 0}, 3};
  bool failedOnUnknownOpcode = false;
  try {
    (void)generation_state::collectObservedOpcodeSiteVariants(unknownSite, false);
  } catch (const std::runtime_error &) {
    failedOnUnknownOpcode = true;
  }
  check(failedOnUnknownOpcode, "unknown observed opcode fails explicitly");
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
  testOpcodeSiteEvidenceKeepsSourcesSeparate();
  testOpcodeSiteVariantIdentity();
  testCumulativePartialSegmentsCanonicalize();
  testRestoredStatesRetainGenerationAliases();
  testMappingAndObservedCodeArePartOfState();
  return 0;
}
