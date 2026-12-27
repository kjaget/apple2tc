#include "Commerce.hpp"
#include "Settlement.hpp"

#include <algorithm>
#include <array>
#include <tuple>

namespace eos::game::settlement {

// Step 8 ($E939, turn.md 4.3 step 8), m = 9..27. The demand is shared out by lowering
// every nonzero use percent by 1, at least once, until the modules in use fit it (the
// decrement at $E9C3-$E9CD comes before the test at $EA05-$EA13, static); the cash is then
// commerce_count * min(use, 100) * charge / 100. A type no technology links to has no
// demand figure and pays nothing (port choice).
bool shareDemand(
    const eos::state::GameState &state,
    std::size_t m,
    const std::array<std::int64_t, 4> &counts,
    std::array<std::uint8_t, 4> &uses) {
  std::int64_t c = 0, sumC = 0, sumNow = 0;
  for (const auto &technology : state.technologies) {
    if (!links(technology, m))
      continue;
    ++c;
    sumC += technology.value_c;
    sumNow += technology.demand;
  }
  if (c == 0)
    return false;
  const std::int64_t demand = sumC * 220 / c + sumNow / c / 20;
  const auto total = [&] {
    std::int64_t sum = 0;
    for (std::size_t p = 0; p < uses.size(); ++p)
      sum += counts[p] * uses[p];
    return sum;
  };
  do {
    for (auto &use : uses) {
      if (use > 0)
        --use;
    }
  } while (total() > demand);
  return true;
}

void SettlementService::income(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kIncome);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    std::array<std::int64_t, 4> counts{};
    std::array<std::uint8_t, 4> uses{};
    static_assert(std::tuple_size_v<decltype(state.players)> == uses.size());
    for (std::size_t p = 0; p < uses.size(); ++p) {
      counts[p] = commerceCount(state.players[p], m);
      uses[p] = state.players[p].use_percent[m - kFirstCommerce];
    }
    if (!shareDemand(state, m, counts, uses))
      continue;
    for (std::size_t p = 0; p < uses.size(); ++p) {
      auto &player = state.players[p];
      auto &use = player.use_percent[m - kFirstCommerce];
      use = std::min<std::uint8_t>(uses[p], 100);
      const std::int64_t earned = counts[p] * use * player.charge[m - kFirstCommerce].ticks() / 100;
      const std::int64_t cash = static_cast<std::int64_t>(player.cash.ticks()) + earned;
      player.cash = eos::model::Megacredits::from_ticks_unchecked(
          static_cast<std::uint32_t>(std::min<std::int64_t>(cash, 0xFFFFFFFFLL)));
    }
  }
}

} // namespace eos::game::settlement
