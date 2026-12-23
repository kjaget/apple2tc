#pragma once

// The values of state::BalanceRules that q_setup and q_save_roundtrip expect, after New Game and
// after a load.

#include <array>

#include "../state/State.hpp"
#include "Require.hpp"

// First with "Rebalanced" off, the original's rules; then with it on.
inline constexpr std::array<eos::state::BalanceRules, 2> kExpectedRules{{
    // equalGoals, levelGrowth, lastLevel, fallChance, leastCost, wideAdSum, sameTime
    {false, 0, 0, 0, 0, false, false},
    {true, 10, 2599, 5, 50, false, false},
}};

inline void requireRules(const eos::state::BalanceRules &got, bool rebalanced) {
  const auto &want = kExpectedRules[rebalanced ? 1 : 0];
  EOS_REQUIRE(got.equalGoals == want.equalGoals);
  EOS_REQUIRE(got.levelGrowth == want.levelGrowth);
  EOS_REQUIRE(got.lastLevel == want.lastLevel);
  EOS_REQUIRE(got.fallChance == want.fallChance);
  EOS_REQUIRE(got.leastCost == want.leastCost);
  EOS_REQUIRE(got.wideAdSum == want.wideAdSum);
  EOS_REQUIRE(got.sameTime == want.sameTime);
}
