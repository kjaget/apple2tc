#pragma once

// What the Expert computer player knows of the rules beyond the state: the sizes of the tables,
// the rule switches and the few sums it works out as the settlement does.

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "../../../state/State.hpp"

namespace eos::game::opponents::expert {

inline constexpr std::size_t kPlayers = 4;
inline constexpr std::size_t kTechnologies = 16;
inline constexpr std::size_t kModules = 40;
inline constexpr std::size_t kFirstCommerce = 9;
inline constexpr std::size_t kLastCommerce = 26; // the types a player can switch to research
inline constexpr std::size_t kHospital = 27;
// The end of a technology's scale: its letter is one byte, and the settlement holds a level that
// would pass it there.
inline constexpr int kLastLevel = (0xFF - 'A') * 100 + 99;

// What the Expert computer player plans with that no state says; the rules of the game it reads
// from the state (play.rules). The defaults are how the game's computers play; the balance tool
// tries other values (its Experiment).
struct Rules {
  double adCost{1.0}; // factor on the price of an ad
  int adCap{255}; // the highest ad strength
  int triesCap{255}; // most Science Labs that add a research try
  // The level from which the player counts letters as harder (BalanceRules::levelGrowth). The
  // game's settlement begins at D 00.
  int levelFree{300};
  // The player sees what the others do in this quarter, as a person at the screen does where not
  // all move at the same time. Without it: the modules, charges and ad strengths of the last
  // quarter end. The game's computers never use what others do in the same quarter.
  bool seesOthers{};
};

// What one more level costs in points at this level, and the level that `points` more reach.
[[nodiscard]] double
levelCost(const state::GameState &state, const Rules &rules, double level) noexcept;
[[nodiscard]] double
climb(const state::GameState &state, const Rules &rules, double level, double points) noexcept;
// BalanceRules::equalGoals: the Enhancements and Breakthroughs that a module looking for
// Enhancements finds per quarter, on average.
[[nodiscard]] std::pair<double, double> fairEnhancements(std::size_t tries) noexcept;
// The player's level in the technology: 0 = A00, 150 = B50.
[[nodiscard]] int
technologyLevel(const state::GameState &state, std::size_t technology, std::size_t player);

// The ad strengths of all technologies and players at the start of a quarter.
using AdStrengths = std::array<std::array<std::uint8_t, kPlayers>, kTechnologies>;
[[nodiscard]] AdStrengths adStrengths(const state::GameState &state) noexcept;

} // namespace eos::game::opponents::expert
