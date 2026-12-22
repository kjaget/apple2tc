#include "Commerce.hpp"
#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {

// Step 8 ($E939, turn.md 4.3 step 8), m = 9..27. The demand is shared out by lowering
// every nonzero use percent by 1, at least once, until the modules in use fit it (the
// decrement at $E9C3-$E9CD comes before the test at $EA05-$EA13, static); the cash is then
// commerce_count * min(use, 100) * charge / 100. A type no technology links to has no
// demand figure and pays nothing (port choice).
void SettlementService::income(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kIncome);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    std::int64_t c = 0, sumC = 0, sumNow = 0;
    for (const auto &technology : state.technologies) {
      if (!links(technology, m))
        continue;
      ++c;
      sumC += technology.value_c;
      sumNow += technology.demand;
    }
    if (c == 0)
      continue;
    const std::int64_t demand = sumC * 220 / c + sumNow / c / 20;
    const auto total = [&] {
      std::int64_t sum = 0;
      for (const auto &player : state.players)
        sum += commerceCount(player, m) * player.use_percent[m - kFirstCommerce];
      return sum;
    };
    do {
      for (auto &player : state.players) {
        auto &use = player.use_percent[m - kFirstCommerce];
        if (use > 0)
          --use;
      }
    } while (total() > demand);
    for (auto &player : state.players) {
      auto &use = player.use_percent[m - kFirstCommerce];
      use = std::min<std::uint8_t>(use, 100);
      const std::int64_t earned =
          commerceCount(player, m) * use * player.charge[m - kFirstCommerce].ticks() / 100;
      const std::int64_t cash = static_cast<std::int64_t>(player.cash.ticks()) + earned;
      player.cash = eos::model::Megacredits::from_ticks_unchecked(
          static_cast<std::uint32_t>(std::min<std::int64_t>(cash, 0xFFFFFFFFLL)));
    }
  }
}

} // namespace eos::game::settlement
