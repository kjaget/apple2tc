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
inline std::int64_t commerceCount(const eos::model::Player &player, std::size_t m) {
  const auto research = player.research_count[m - kFirstCommerce];
  return player.module_count[m] > research ? player.module_count[m] - research : 0;
}

inline bool links(const eos::model::Technology &technology, std::size_t m) {
  return std::find(
             technology.modules.begin(), technology.modules.end(), static_cast<std::uint8_t>(m)) !=
      technology.modules.end();
}

} // namespace eos::game::settlement
