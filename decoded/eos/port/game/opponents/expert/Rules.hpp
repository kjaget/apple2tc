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
// The end of a technology's scale: its letter is one byte. One level more and the letter starts
// again at 0, below A, where the technology counts nothing and unlocks nothing.
inline constexpr int kLastLevel = (0xFF - 'A') * 100 + 99;

// The rule switches that the Expert computer player plans with. The defaults are the rules of the
// game today; the balance tool tries other values (its Experiment).
struct Rules {
  double adCost{1.0}; // factor on the price of an ad
  int adCap{255}; // the highest ad strength
  // The largest sum of the ad strengths of a module's technologies. 0: the original's, one byte
  // that starts again at 0 after 255.
  int adSum{};
  int triesCap{255}; // most Science Labs that add a research try
  int levelCap{}; // the highest technology level, 2599 = Z99; 0 = none
  // Each letter of the technology scale from `levelFree` on costs this share more points than the
  // letter before it. Below, a level costs one point as today: no module needs more than D00.
  double levelGrowth{};
  int levelFree{300};
  // The original's Shuttles rule: a player can place only what a shuttle brought this quarter, and
  // paid for it a quarter ahead. The number is the cargo space as a multiple of the original's;
  // 0 = the board does not apply it.
  double shuttles{};
  // All players move at the same time. 1: nobody sees what the others do in this quarter, so a
  // player plans with the modules, charges and ad strengths of the last quarter end, and the ads
  // of all players are added up before the limits apply. 2: only the first of the two.
  int together{};
  // A module that looks for Enhancements has four chances for one, each as good as the chance for
  // a Breakthrough, instead of one of 80 %. So Science Labs help both goals alike.
  bool fairGoals{};
};

// What one more level costs in points at this level, and the level that `points` more reach.
[[nodiscard]] double levelCost(const Rules &rules, double level) noexcept;
[[nodiscard]] double climb(const Rules &rules, double level, double points) noexcept;
// Rules::fairGoals: the Enhancements and Breakthroughs that a module looking for
// Enhancements finds per quarter, on average.
[[nodiscard]] std::pair<double, double> fairEnhancements(std::size_t tries) noexcept;
// Step 7 of the settlement with Rules::adSum.
void usePercentStep(state::GameState &state, const Rules &rules);

// The player's level in the technology: 0 = A00, 150 = B50.
[[nodiscard]] int
technologyLevel(const state::GameState &state, std::size_t technology, std::size_t player);

// The ad strengths of all technologies and players at the start of a quarter.
using AdStrengths = std::array<std::array<std::uint8_t, kPlayers>, kTechnologies>;
[[nodiscard]] AdStrengths adStrengths(const state::GameState &state) noexcept;

} // namespace eos::game::opponents::expert
