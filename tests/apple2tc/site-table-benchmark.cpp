/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "VariantPlan.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
  constexpr uint16_t firstAddress = 0x0900;
  constexpr size_t siteCount = 256;
  constexpr int bodyCount = 128;
  constexpr int observationsPerBody = 64;

  std::vector<uint16_t> addresses;
  addresses.reserve(siteCount);
  for (size_t site = 0; site < siteCount; ++site)
    addresses.push_back(static_cast<uint16_t>(firstAddress + site));

  variant_plan::SiteObservations observations;
  const size_t observationCount = bodyCount * observationsPerBody;
  observations.bodyIds.resize(observationCount);
  observations.bytes.resize(observationCount * siteCount);
  size_t row = 0;
  for (int body = 0; body < bodyCount; ++body)
    for (int replica = 0; replica < observationsPerBody; ++replica) {
      observations.bodyIds[row] = body;
      const size_t offset = row * siteCount;
      observations.bytes[offset] = static_cast<uint8_t>(body);
      for (size_t site = 1; site < siteCount; ++site)
        observations.bytes[offset + site] = static_cast<uint8_t>(replica);
      ++row;
    }

  const auto start = std::chrono::steady_clock::now();
  const auto table = variant_plan::buildEntrySiteTable(addresses, observations);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - start);

  uint64_t digest = static_cast<uint64_t>(table.kind);
  for (uint16_t address : table.addrs)
    digest = digest * 131 + address;
  for (const auto &[tuple, body] : table.rows) {
    for (uint8_t value : tuple)
      digest = digest * 131 + value;
    digest = digest * 131 + static_cast<uint32_t>(body);
  }
  std::cout << "kind=" << static_cast<int>(table.kind) << " addresses=" << table.addrs.size()
            << " rows=" << table.rows.size() << " digest=" << digest
            << " elapsed_ms=" << elapsed.count() << '\n';

  if (table.kind != variant_plan::SiteTableKind::Table ||
      table.addrs != std::vector<uint16_t>{firstAddress} ||
      table.rows.size() != bodyCount)
    return 1;
  for (int body = 0; body < bodyCount; ++body) {
    const auto row = table.rows.find({static_cast<uint8_t>(body)});
    if (row == table.rows.end() || row->second != body)
      return 1;
  }
  return 0;
}
