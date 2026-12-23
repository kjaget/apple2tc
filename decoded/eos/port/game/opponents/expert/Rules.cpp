#include "Rules.hpp"

#include <algorithm>
#include <cmath>

#include "../../settlement/Commerce.hpp"
#include "../../settlement/Settlement.hpp"
#include "StreamRandom.hpp"

namespace eos::game::opponents::expert {

namespace settlement = game::settlement;

Rules rulesOf(const state::GameState &state) noexcept {
  const auto &fields = state.play.rules;
  Rules rules;
  rules.fairGoals = fields.equalGoals;
  rules.levelGrowth = fields.levelGrowth / 100.0;
  rules.levelCap = fields.lastLevel;
  rules.adSum = fields.wideAdSum ? 65535 : 0;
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

// SettlementService::usePercent (game/settlement/UsePercent.cpp) with a wider sum.
void usePercentStep(state::GameState &state, const Rules &rules) {
  settlement::SettlementScratch scratch;
  StreamRandom none(0);
  (void)settlement::SettlementService{}.runStep(
      settlement::SettlementStep::kUsePercent, state, scratch, none);
  if (rules.adSum == 0)
    return;
  for (std::size_t m = settlement::kFirstCommerce; m <= settlement::kLastCommerce; ++m) {
    std::int64_t linked = 0;
    std::int64_t price = 0;
    std::int64_t demand = 0;
    for (const auto &technology : state.technologies) {
      if (!settlement::links(technology, m))
        continue;
      ++linked;
      price += static_cast<std::int64_t>(technology.value_d) * 100;
      demand += static_cast<std::int64_t>(technology.demand) * 1000 / 2000;
    }
    for (std::size_t p = 0; linked != 0 && p < kPlayers; ++p) {
      auto &player = state.players[p];
      int sum = 0;
      for (const auto &technology : state.technologies)
        sum += settlement::links(technology, m) ? technology.ad_strength[p] : 0;
      if (sum <= 0xFF || settlement::commerceCount(player, m) == 0)
        continue; // the byte holds it
      const std::int64_t level = std::min(sum, rules.adSum) / linked;
      const std::int64_t value = demand / linked;
      const std::int64_t fair = state.module_definitions[m].base_charge.ticks() * value / 1000;
      const std::int64_t each = price != 0 ? fair * 100 / (price / linked) : 0;
      const std::int64_t divisor = each * 1050 / 100 - each * value / 2000;
      const std::int64_t slope = divisor != 0 ? 100000 / divisor : 0;
      const std::int64_t charge = player.charge[m - settlement::kFirstCommerce].ticks();
      const std::int64_t use = charge >= fair ? 50 + level - (charge - fair) * slope / 1000
                                              : 50 + level + (fair - charge) * slope / 1000;
      player.use_percent[m - settlement::kFirstCommerce] =
          static_cast<std::uint8_t>(std::clamp<std::int64_t>(use, 0, 250) + 1);
    }
  }
}

int technologyLevel(const state::GameState &state, std::size_t technology, std::size_t player) {
  const auto &t = state.technologies[technology];
  return (t.level_letter[player] - 'A') * 100 + t.level_progress[player];
}

} // namespace eos::game::opponents::expert
