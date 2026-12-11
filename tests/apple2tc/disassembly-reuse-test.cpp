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
      0x123456789abcdef0,
      0,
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
  check(!cache.find(changedLength), "changed block length invalidates body reuse");

  auto changedContext = original;
  changedContext.contextHash ^= 1;
  check(!cache.find(changedContext), "changed decode context invalidates body reuse");

  check(cache.hits() == 1 && cache.misses() == 3,
        "cache accounting reflects exact hits and invalidating changes");

  DisassemblyBodyCache collisionCache(
      [](const DisassemblyBodySignature &) -> uint64_t { return 1; });
  const auto collisionA = signature();
  auto collisionB = collisionA;
  collisionB.contextHash ^= 0x55;
  const auto bodyA = collisionCache.insert(
      collisionA, {{0x1000, CPUInst{CPUInstKind::LDA, CPUAddrMode::Implied, 0, 1}}});
  const auto bodyB = collisionCache.insert(
      collisionB, {{0x1000, CPUInst{CPUInstKind::STA, CPUAddrMode::Implied, 0, 1}}});
  check(bodyA != bodyB, "forced hash collisions preserve distinct bodies");
  check(collisionCache.find(collisionA) == bodyA &&
            collisionCache.find(collisionB) == bodyB,
        "forced hash collisions use exact signature equality");
}
