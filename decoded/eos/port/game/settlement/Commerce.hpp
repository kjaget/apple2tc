#pragma once

// Helpers shared by the commerce steps (use percentages and income).

#include <algorithm>
#include <array>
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

// The use percent of the type m for a player with modules of it in commerce, from the charge, the
// demand and the ads as they are in `state`, before the demand is shared (UsePercent.cpp). 1 for
// a type no technology links to.
[[nodiscard]] std::uint8_t
usePercentOf(const eos::state::GameState &state, std::size_t player, std::size_t m);

// Lowers `uses`, one per player with `counts` modules, until the demand of the type m covers them
// (Income.cpp). False, and `uses` as they were, for a type no technology links to.
bool shareDemand(
    const eos::state::GameState &state,
    std::size_t m,
    const std::array<std::int64_t, 4> &counts,
    std::array<std::uint8_t, 4> &uses);

} // namespace eos::game::settlement
