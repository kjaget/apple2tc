#pragma once

// The difficulty of the mission (P15, deliberate difference, user decision, 2026-12-23): the money
// a person starts with and the time limit of Mars Rescue. It does not depend on "Rebalanced" or on
// the levels of the computers; a computer always starts with the mission's money. This is the one
// table of its values.

#include <array>
#include <cstddef>
#include <cstdint>

#include "State.hpp"

namespace eos::state {

struct DifficultyValues {
  std::uint32_t money; // of a person at the start, whole mcr; 0: the mission's
  std::uint32_t marsMoney; // the same in Mars Rescue
  std::uint8_t marsQuarters; // time limit of Mars Rescue
  std::uint8_t marsRebalanced; // the same with "Rebalanced"
  std::uint8_t marsShuttles; // the same with "Rebalanced" and Shuttles
};

// Easy, Normal, Hard. With Shuttles the flights of a quarter carry only 8 to 16 tons in the first
// two years, and in 16 quarters nobody reached the goal of Mars Rescue: hence the last column.
inline constexpr std::array<DifficultyValues, 3> kDifficultyValues{{
    {400, 2000, 18, 18, 36},
    {0, 0, 14, 16, 32},
    {150, 1000, 14, 14, 28},
}};

inline constexpr std::size_t kMarsRescueMission = 3;

// `missionMoney` is what the mission gives everybody.
[[nodiscard]] inline model::Megacredits personStartMoney(
    std::size_t mission,
    MissionDifficulty difficulty,
    model::Megacredits missionMoney) {
  constexpr std::uint32_t kTicksPerMcr = 10;
  const auto &values = kDifficultyValues[static_cast<std::size_t>(difficulty)];
  const auto money = mission == kMarsRescueMission ? values.marsMoney : values.money;
  return money == 0 ? missionMoney : model::Megacredits::from_ticks_unchecked(money * kTicksPerMcr);
}

// Sets the time limit from play.mission, difficulty, rebalanced and shuttles. Only Mars Rescue's
// differs from the record's. After applyRebalanced, at New Game and after a load.
inline void setTimeLimit(GameState &state) {
  if (state.play.mission != kMarsRescueMission)
    return;
  const auto &values = kDifficultyValues[static_cast<std::size_t>(state.play.difficulty)];
  state.mission.quarter_limit = !state.play.rebalanced ? values.marsQuarters
      : state.play.shuttles                            ? values.marsShuttles
                                                       : values.marsRebalanced;
}

} // namespace eos::state
