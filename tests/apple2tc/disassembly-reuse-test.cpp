/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "DisassemblyReuse.h"

#include <cstdlib>
#include <iostream>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static DisassemblyBodySignature signature() {
  return {
      0x1000,
      0x1003,
      {0xad, 0x00, 0x20},
      {1, 1, 1},
      {1, 1, 1},
      {0, 0, 0},
      {},
      {0x1003},
      false,
      false,
  };
}

int main() {
  check(disassemblyBodyRangesOverlap(0x1000, 0x100a, 0x1005, 0x1007),
        "intersecting instruction ranges are detected");
  check(!disassemblyBodyRangesOverlap(0x1000, 0x1005, 0x1005, 0x1008),
        "adjacent instruction ranges are not considered overlapping");

  DisassemblyBodyCache cache;
  const auto original = signature();
  const auto decoded = cache.insert(original, {{0x1000, CPUInst{}}});
  check(decoded && decoded->size() == 1, "new block body is stored");
  check(cache.find(original) == decoded, "identical block body is reused");

  auto changedBody = original;
  changedBody.memoryBytes[0] = 0xae;
  check(!cache.find(changedBody), "changed instruction bytes invalidate body reuse");

  auto changedLength = original;
  changedLength.end = 0x1002;
  changedLength.memoryBytes.pop_back();
  changedLength.mappingKinds.pop_back();
  changedLength.decodeAvailability.pop_back();
  changedLength.recordedOnly.pop_back();
  check(!cache.find(changedLength), "changed block length invalidates body reuse");

  auto changedTarget = original;
  changedTarget.successors[0] = 0x2000;
  check(!cache.find(changedTarget), "changed outgoing target invalidates body reuse");

  auto changedMapping = original;
  changedMapping.mappingKinds[1] = 2;
  check(!cache.find(changedMapping), "changed memory mapping invalidates body reuse");

  auto overlapping = original;
  overlapping.misaligned = true;
  check(!cache.find(overlapping), "misaligned block state invalidates body reuse");

  check(cache.hits() == 1 && cache.misses() == 5,
        "cache accounting reflects exact hits and invalidating changes");
}
