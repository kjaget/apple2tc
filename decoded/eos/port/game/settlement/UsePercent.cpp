#include "Commerce.hpp"
#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {

// Step 7 ($E794, turn.md 4.3 step 7), m = 9..27, each player. Port choices where the KB
// is silent: averages are integer divisions over the c linked technologies, all
// arithmetic is signed 64 bit, and a zero divisor (D, E48) gives slope 0, so the use
// percent is then 50 + L clamped.
void SettlementService::usePercent(SettlementState &state) {
  runMarker(SettlementStep::kUsePercent);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    std::int64_t c = 0, sumD = 0, sumNow = 0;
    for (const auto &technology : state.technologies) {
      if (!links(technology, m))
        continue;
      ++c;
      sumD += technology.value_d;
      sumNow += technology.value_now;
    }
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      auto &player = state.players[p];
      if (player.empty)
        continue;
      auto &use = player.use_percent[m - kFirstCommerce];
      if (c == 0 || commerceCount(player, m) == 0) {
        use = 1;
        continue;
      }
      std::int64_t sumLevel = 0;
      for (const auto &technology : state.technologies) {
        if (links(technology, m))
          sumLevel += technology.level_number[p];
      }
      const std::int64_t level = sumLevel / c;
      const std::int64_t demandD = sumD / c * 100;
      const std::int64_t value = sumNow / c * 1000 / 2000;
      const std::int64_t fair = state.base_charge[m].ticks() * value / 1000;
      const std::int64_t e44 = demandD != 0 ? fair * 100 / demandD : 0;
      const std::int64_t e4c = e44 * value / 2000;
      const std::int64_t e48 = e44 * 1050 / 100 - e4c;
      const std::int64_t slope = e48 != 0 ? 100000 / e48 : 0;
      const std::int64_t charge = player.charge[m - kFirstCommerce].ticks();
      std::int64_t u = charge >= fair ? 50 + level - (charge - fair) * slope / 1000
                                      : 50 + level + (fair - charge) * slope / 1000;
      u = std::clamp<std::int64_t>(u, 0, 250);
      use = static_cast<std::uint8_t>(u + 1);
    }
  }
}

} // namespace eos::game::settlement
