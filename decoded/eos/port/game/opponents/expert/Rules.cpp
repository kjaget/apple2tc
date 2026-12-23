#include "Rules.hpp"

#include <algorithm>
#include <cmath>

namespace eos::game::opponents::expert {

Rules rulesOf(const state::GameState &state) noexcept {
  const auto &fields = state.play.rules;
  Rules rules;
  rules.fairGoals = fields.equalGoals;
  rules.levelGrowth = fields.levelGrowth / 100.0;
  rules.levelCap = fields.lastLevel;
  rules.together = fields.sameTime ? 1 : 2;
  return rules;
}

double levelCost(const Rules &rules, double level) noexcept {
  if (rules.levelGrowth <= 0 || level < rules.levelFree)
    return 1;
  return std::pow(1 + rules.levelGrowth, std::floor((level - rules.levelFree) / 100) + 1);
}

double climb(const Rules &rules, double level, double points) noexcept {
  while (points > 1e-9) {
    const double cost = levelCost(rules, level);
    // To the next letter, or as far as the points reach.
    const double steps = std::min((std::floor(level / 100) + 1) * 100 - level, points / cost);
    level += steps;
    points -= steps * cost;
  }
  return level;
}

std::pair<double, double> fairEnhancements(std::size_t tries) noexcept {
  constexpr double kMiss = 0.8; // of one roll for a Breakthrough
  constexpr double kRare = 0.02; // the original's chance without a Science Lab
  return {4 * (1 - std::pow(kMiss, static_cast<double>(tries) + 1)), kRare};
}

AdStrengths adStrengths(const state::GameState &state) noexcept {
  AdStrengths strengths{};
  for (std::size_t t = 0; t < kTechnologies; ++t)
    strengths[t] = state.technologies[t].ad_strength;
  return strengths;
}

int technologyLevel(const state::GameState &state, std::size_t technology, std::size_t player) {
  const auto &t = state.technologies[technology];
  return (t.level_letter[player] - 'A') * 100 + t.level_progress[player];
}

} // namespace eos::game::opponents::expert
