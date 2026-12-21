#pragma once

// Helpers shared by the commerce steps (use percentages and income).

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "Settlement.hpp"

namespace eos::game::settlement {

inline constexpr std::size_t kFirstCommerce = 9;
inline constexpr std::size_t kLastCommerce = 27;

// The modules of type m that are not in research.
inline std::int64_t commerceCount(const PlayerSettlementState &player, std::size_t m) {
  return player.module_count[m] > player.research_count[m]
      ? player.module_count[m] - player.research_count[m]
      : 0;
}

inline bool links(const TechnologySettlementState &technology, std::size_t m) {
  return std::find(
             technology.linked.begin(), technology.linked.end(), static_cast<std::uint8_t>(m)) !=
      technology.linked.end();
}

} // namespace eos::game::settlement
