#include "Commerce.hpp"
#include "Settlement.hpp"

#include "../GameConstants.hpp"

#include <algorithm>

namespace eos::game::settlement {

void settleAds(eos::state::GameState &state) {
  for (auto &technology : state.technologies) {
    int all = 0;
    for (const int points : technology.ads_bought)
      all += points;
    if (all == 0)
      continue;
    for (std::size_t p = 0; p < technology.ad_strength.size(); ++p) {
      // Its own points less those of all others.
      const int next = technology.ad_strength[p] + 2 * technology.ads_bought[p] - all;
      technology.ad_strength[p] =
          static_cast<std::uint8_t>(std::clamp<int>(next, 0, constants::kAdByteCap));
    }
    technology.ads_bought.fill(0);
  }
}

// Step 7 ($E794, turn.md 4.3 step 7), m = 9..27, each player, empty slots too. Each
// player's charge is copied to charge_last_quarter ($E7A8 JSR $E679, static). A player
// with no commerce module of the type gets 1. Over the c linked technologies, value_d *
// 100 and value_now * 1000 / 2000 are taken per technology, summed and divided by c; the
// sum of the player's level numbers is one byte, so it wraps at 256, before it is
// divided by c ($E7C0-$E845, static). With BalanceRules::wideAdSum that sum does not wrap. Port
// choices where the KB is silent: the arithmetic is signed 64 bit, and a zero divisor (D, E48)
// gives slope 0, so the use percent is then 50 + L clamped.
std::uint8_t usePercentOf(const eos::state::GameState &state, std::size_t player, std::size_t m) {
  std::int64_t c = 0, sumDemand = 0, sumValue = 0;
  unsigned sumLevel = 0;
  for (const auto &technology : state.technologies) {
    if (!links(technology, m))
      continue;
    ++c;
    sumDemand += static_cast<std::int64_t>(technology.value_d) * 100;
    sumValue += static_cast<std::int64_t>(technology.demand) * 1000 / 2000;
    sumLevel += technology.ad_strength[player];
  }
  if (c == 0)
    return 1;
  if (!state.play.rules.wideAdSum)
    sumLevel = static_cast<std::uint8_t>(sumLevel);
  const std::int64_t level = sumLevel / c;
  const std::int64_t demandD = sumDemand / c;
  const std::int64_t value = sumValue / c;
  const std::int64_t fair = state.module_definitions[m].base_charge.ticks() * value / 1000;
  const std::int64_t e44 = demandD != 0 ? fair * 100 / demandD : 0;
  const std::int64_t e4c = e44 * value / 2000;
  const std::int64_t e48 = e44 * 1050 / 100 - e4c;
  const std::int64_t slope = e48 != 0 ? 100000 / e48 : 0;
  const std::int64_t charge = state.players[player].charge[m - kFirstCommerce].ticks();
  const std::int64_t u = charge >= fair ? 50 + level - (charge - fair) * slope / 1000
                                        : 50 + level + (fair - charge) * slope / 1000;
  return static_cast<std::uint8_t>(std::clamp<std::int64_t>(u, 0, 250) + 1);
}

void SettlementService::usePercent(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kUsePercent);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      auto &player = state.players[p];
      player.charge_last_quarter[m - kFirstCommerce] = player.charge[m - kFirstCommerce];
      player.use_percent[m - kFirstCommerce] =
          commerceCount(player, m) == 0 ? 1 : usePercentOf(state, p, m);
    }
  }
}

} // namespace eos::game::settlement
