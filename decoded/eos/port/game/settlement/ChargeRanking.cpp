#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {
namespace {

constexpr std::size_t kFirstRankedType = 9;
constexpr std::size_t kLastRankedType = 27;
constexpr std::uint8_t kLevelStep = 2;
constexpr std::uint8_t kLevelRaiseLimit = 199; // raised only below this
constexpr std::uint32_t kLowestStart = 0x7FFFFFFF;

} // namespace

// Step 6 ($E69F, settlement-detail.md 3.3, static), module types m = 9..27. A player of any
// type takes part with module_count != research_count; only those keep their charge in
// charge_last_quarter. A strictly higher (lower) charge takes the place of the highest
// (lowest), an equal one leaves it without a holder. Then, per technology and linked id
// equal to m, the lowest holder's level number rises by 2 and the highest holder's falls
// by 2.
void SettlementService::chargeRanking(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kChargeRanking);
  constexpr std::size_t kNone = 4;
  for (std::size_t m = kFirstRankedType; m <= kLastRankedType; ++m) {
    const std::size_t c = m - kFirstRankedType;
    std::uint32_t highest = 0;
    std::uint32_t lowest = kLowestStart;
    std::size_t highestHolder = kNone;
    std::size_t lowestHolder = kNone;
    for (std::size_t p = state.players.size(); p-- > 0;) {
      auto &player = state.players[p];
      if (player.module_count[m] == player.research_count[c])
        continue;
      player.charge_last_quarter[c] = player.charge[c];
      const std::uint32_t charge = player.charge[c].ticks();
      if (charge > highest) {
        highest = charge;
        highestHolder = p;
      } else if (charge == highest) {
        highestHolder = kNone;
      }
      if (charge < lowest) {
        lowest = charge;
        lowestHolder = p;
      } else if (charge == lowest) {
        lowestHolder = kNone;
      }
    }
    for (std::size_t t = state.technologies.size(); t-- > 0;) {
      auto &technology = state.technologies[t];
      const auto links = std::count(technology.modules.begin(), technology.modules.end(), m);
      for (std::ptrdiff_t i = 0; i < links; ++i) {
        if (lowestHolder != kNone && technology.ad_strength[lowestHolder] < kLevelRaiseLimit)
          technology.ad_strength[lowestHolder] += kLevelStep;
        if (highestHolder != kNone && technology.ad_strength[highestHolder] >= kLevelStep)
          technology.ad_strength[highestHolder] -= kLevelStep;
      }
    }
  }
}

} // namespace eos::game::settlement
