#include "Settlement.hpp"

#include <limits>

namespace eos::game::settlement {

namespace {

void deliverCargo(SettlementState &state) {
  auto &missions = state.shuttle_missions;
  for (auto it = missions.begin(); it != missions.end();) {
    if (it->launch_quarter > state.quarter) {
      ++it;
      continue;
    }
    if (it->launch_quarter == state.quarter) {
      for (std::size_t i = 0; i < it->cargo.size(); ++i) {
        const auto module = it->cargo[i];
        const auto owner = it->cargo_owner[i];
        if (owner >= state.players.size())
          continue;
        auto &stock = state.players[owner].ready_stock;
        if (module < stock.size() && stock[module] != std::numeric_limits<std::uint16_t>::max())
          ++stock[module];
      }
    }
    it = missions.erase(it);
  }
}

} // namespace

// Steps 14 and 15 ($E12B, $EE7A, turn.md 4.3 steps 14-15). The vehicle deliveries are
// the port's placeholder: every mission of the new quarter adds its cargo to the owners'
// ready stock, and every mission of that quarter or earlier is removed. The ready stock
// is not zeroed first (kb/notes/port-gaps.md).
void SettlementService::advanceAndDeliveries(
    SettlementState &state,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kAdvanceAndDeliveries);
  ++state.quarter;
  deliverCargo(state);
  // Step 15's shuttle news (turn.md 4.3 step 15; news.md 2.3 row 8): up to 100 tries of
  // r = rand(20); the first kind-4 record r with its flag (+$0F) set queues `62 00 r i $64
  // $64` with i = rand(10).
  constexpr int kTries = 100;
  for (int i = 0; i < kTries; ++i) {
    const auto r = rng.next(20, "deliveries:news-record"); // unexplained: GAM-24
    if (r < state.shuttle_flags.size() && state.shuttle_flags[r] != 0) {
      const auto topic = rng.next(10, "deliveries:news-topic"); // unexplained: GAM-24
      (void)events::EventService::queue_news(
          state.news,
          events::kNewsShuttle,
          static_cast<std::uint8_t>(r),
          static_cast<std::uint8_t>(topic),
          events::kNewsRandomField,
          events::kNewsRandomField,
          rng);
      break;
    }
  }
}

} // namespace eos::game::settlement
