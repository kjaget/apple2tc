#include <limits>

#include "../activities/Activities.hpp"
#include "Settlement.hpp"

namespace eos::game::settlement {

namespace {

// $EE9A-$EF0E: the records at the head of the list, which is sorted by launch quarter,
// whose quarter is the new one deliver their cargo and are removed. Each slot whose owner
// is a player and that holds a module, and each load (BalanceRules::sameTime), adds one ready
// module to that player.
void deliverCargo(eos::state::GameState &state) {
  auto &missions = state.vehicles;
  auto it = missions.begin();
  for (; it != missions.end() && it->launch_quarter == state.quarter; ++it) {
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      auto &stock = state.players[p].ready_stock;
      for (const auto module : activities::cargoOf(*it, p)) {
        if (module < stock.size() && stock[module] != std::numeric_limits<std::uint16_t>::max())
          ++stock[module];
      }
    }
  }
  missions.erase(missions.begin(), it);
}

} // namespace

// Step 14 ($E12B, settlement-detail.md 3.5).
void SettlementService::advanceQuarter(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kAdvanceQuarter);
  ++state.quarter;
}

// Step 15 ($EE7A, settlement-detail.md 3.5): every player's ready modules are cleared
// (unused ones are lost), the new quarter's flights deliver, then the topic draws.
void SettlementService::deliveries(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kDeliveries);
  for (auto &player : state.players)
    player.ready_stock.fill(0);
  deliverCargo(state);
  // Step 15's shuttle news (turn.md 4.3 step 15; news.md 2.3 row 8): up to 100 tries of
  // r = rand(20); the first kind-4 record r with its flag (+$0F) set queues `62 00 r i $64
  // $64` with i = rand(10).
  constexpr int kTries = 100;
  for (int i = 0; i < kTries; ++i) {
    // turn.md 4.3 step 15: up to 100 tries of r = rand(20).
    const auto r = rng.next(20, "deliveries:news-record");
    if (r < state.vehicle_definitions.size() && state.vehicle_definitions[r].flight_counter != 0) {
      // turn.md 4.3 step 15: news 62 00 r rand(10).
      const auto topic = rng.next(10, "deliveries:news-topic");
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
