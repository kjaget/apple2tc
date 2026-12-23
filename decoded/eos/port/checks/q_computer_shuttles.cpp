// Computer players and the shuttle rule of a Rebalanced game (P14 T7): a computer places only
// what a shuttle brought this quarter and loads the next modules of its plan a quarter ahead,
// after its own look at the shuttle schedule (P14 T7b).
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>

#include "../data/generated/computer_plans.hpp"
#include "../game/Controller.hpp"
#include "../game/activities/Activities.hpp"
#include "../game/activities/ShuttleSchedule.hpp"
#include "../game/events/Events.hpp"
#include "../game/opponents/Opponents.hpp"
#include "../game/settlement/Settlement.hpp"
#include "Require.hpp"

namespace {

using eos::model::Station;
namespace opponents = eos::game::opponents;

constexpr std::size_t kComputers = 3;
constexpr std::size_t kModules = 40;
constexpr std::uint16_t kGames = 20;
constexpr int kQuarters = 16;
constexpr std::uint8_t kFinished = 0xFF;

// A new game of mission 2 with a computer of each level.
eos::state::GameState start(std::uint16_t seed, bool rebalanced, bool shuttles) {
  eos::game::SetupGame setup;
  setup.mission = 2;
  setup.seed = seed;
  setup.rebalanced = rebalanced;
  setup.shuttles = shuttles;
  const std::array<opponents::ComputerLevel, kComputers> levels{
      opponents::ComputerLevel::kNovice,
      opponents::ComputerLevel::kAverage,
      opponents::ComputerLevel::kSkilled};
  const std::array<const char *, kComputers> names{"Ann", "Bob", "Cat"};
  for (std::size_t p = 0; p < kComputers; ++p)
    setup.players[p] = {names[p], eos::game::PlayerKind::kComputer, {}, levels[p]};
  setup.players[kComputers] = {"Dee", eos::game::PlayerKind::kHuman, {}, {}}; // does nothing
  eos::game::Controller controller;
  EOS_REQUIRE(controller.process(eos::game::Command{setup}));
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  return state;
}

void turn(eos::state::GameState &state, std::size_t player) {
  opponents::playComputerLevel(
      state,
      player,
      static_cast<opponents::ComputerLevel>(state.play.levels[player]),
      state.random);
}

void settle(eos::state::GameState &state) {
  eos::game::settlement::SettlementScratch scratch;
  EOS_REQUIRE(
      eos::game::settlement::SettlementService{}.settleQuarter(state, scratch, state.random).ok());
  eos::game::events::quarterEndTopic(state, state.random);
  eos::game::activities::startShuttleQuarter(state);
}

std::size_t occupied(const eos::state::GameState &state, std::size_t player, std::size_t module) {
  std::size_t count = 0;
  for (const auto &station : state.stations) {
    if (station.owner != player)
      continue;
    for (const auto cell : station.module_cells)
      count += cell == module ? 1 : 0;
  }
  return count;
}

// The station a computer builds: its first one that is not finished.
const Station *building(const eos::state::GameState &state, std::size_t player) {
  const Station *first = nullptr;
  for (const auto &station : state.stations) {
    if (station.owner == player && station.computer_build_step != kFinished &&
        (first == nullptr || station.id.value() < first->id.value()))
      first = &station;
  }
  return first;
}

struct Totals {
  std::size_t placed{};
  std::size_t lost{};
  std::size_t finished{};
  std::size_t growing{};
  std::size_t stoppedByCargo{};
  std::size_t stoppedByCash{};
  std::size_t stoppedByPlanEnd{};
};

// After a turn by the rule every plan is finished or still growing: the coming quarter's
// flights hold the next modules of the plan, and the loading stopped only at the plan's end,
// at a module no flight takes or at one the cash cannot pay.
void requireLoaded(const eos::state::GameState &state, std::size_t player, Totals &totals) {
  const auto *station = building(state, player);
  EOS_REQUIRE(station != nullptr && !station->name.empty());
  std::array<std::size_t, kModules> loaded{};
  std::size_t count = 0;
  std::size_t mostFree = 0; // on one flight of the coming quarter
  for (const auto &flight : state.vehicles) {
    if (flight.launch_quarter != state.quarter + 1U)
      continue;
    const auto slots = state.vehicle_definitions[flight.definition.value()].cargo_slots;
    EOS_REQUIRE(slots <= flight.cargo.size());
    for (const auto module : eos::game::activities::cargoOf(flight, player)) {
      ++loaded[module];
      ++count;
    }
    mostFree = std::max(mostFree, eos::game::activities::freeTons(state, flight, player));
  }
  const auto &plan = eos::data::kComputerPlans[station->computer_plan];
  std::size_t entry = station->computer_build_step / 2U;
  for (std::size_t n = 0; n < count; ++n, ++entry) {
    EOS_REQUIRE(entry < plan.count);
    const auto module = eos::data::kComputerPlanModules[plan.first + entry].module;
    EOS_REQUIRE(loaded[module] > 0);
    --loaded[module];
  }
  if (entry == plan.count) {
    ++totals.stoppedByPlanEnd;
    return;
  }
  const auto &next =
      state.module_definitions[eos::data::kComputerPlanModules[plan.first + entry].module];
  if (next.mass > mostFree) {
    ++totals.stoppedByCargo;
    return;
  }
  EOS_REQUIRE(state.players[player].cash.ticks() * 100ULL / 107U < next.purchase_price.ticks());
  ++totals.stoppedByCash;
}

void play(std::uint16_t seed, bool rule, Totals &totals) {
  auto state = start(seed, true, rule);
  std::array<std::array<bool, kModules>, kComputers> lostBefore{};
  for (int quarter = 1; quarter <= kQuarters; ++quarter) {
    for (std::size_t p = 0; p < kComputers; ++p) {
      std::array<std::size_t, kModules> before{};
      for (std::size_t m = 0; m < kModules; ++m)
        before[m] = occupied(state, p, m);
      const auto stock = state.players[p].ready_stock;
      const auto flights = state.vehicles.size();
      turn(state, p);
      for (std::size_t m = 0; m < kModules; ++m) {
        const auto placed = occupied(state, p, m) - before[m];
        totals.placed += placed;
        if (!rule)
          continue;
        EOS_REQUIRE(placed <= stock[m]); // only what was ready
        const auto left = state.players[p].ready_stock[m];
        EOS_REQUIRE(left == stock[m] - placed); // and each from stock
        totals.lost += left;
        EOS_REQUIRE(left == 0 || !lostBefore[p][m]);
        lostBefore[p][m] = left != 0;
      }
      if (rule) {
        requireLoaded(state, p, totals); // it loads, so it has looked at the schedule
        EOS_REQUIRE(state.vehicles.size() == flights); // and the quarter's flights were there
      }
    }
    settle(state);
  }
  for (const auto &station : state.stations) {
    if (station.owner >= kComputers || station.name.empty())
      continue;
    ++(station.computer_build_step == kFinished ? totals.finished : totals.growing);
  }
}

// Without Rebalanced the Shuttles rule changes nothing in a computer's turn.
void ignoredWithoutRebalanced(std::uint16_t seed) {
  auto off = start(seed, false, false);
  auto on = start(seed, false, true);
  for (int quarter = 1; quarter <= kQuarters; ++quarter) {
    for (std::size_t p = 0; p < kComputers; ++p) {
      turn(off, p);
      turn(on, p);
    }
    settle(off);
    settle(on);
    auto same = on;
    same.play.shuttles = false;
    const auto expected = eos::state::save(off);
    EOS_REQUIRE(static_cast<bool>(expected));
    EOS_REQUIRE(eos::state::save(same).blob == expected.blob);
  }
}

} // namespace

int main() {
  std::array<Totals, 2> totals{};
  for (std::uint16_t seed = 1; seed <= kGames; ++seed) {
    play(seed, false, totals[0]);
    play(seed, true, totals[1]);
    ignoredWithoutRebalanced(seed);
  }
  constexpr double kTurns = double(kGames) * kQuarters * kComputers;
  std::cout << std::fixed << std::setprecision(2);
  for (std::size_t rule = 0; rule < totals.size(); ++rule)
    std::cout << "q_computer_shuttles: " << (rule != 0 ? "with" : "without") << " the rule "
              << double(totals[rule].placed) / kTurns << " modules per computer and quarter, "
              << totals[rule].finished << " plans finished, " << totals[rule].growing
              << " unfinished, " << totals[rule].lost << " ready modules lost\n";
  std::cout << "q_computer_shuttles: loading stopped by cargo space " << totals[1].stoppedByCargo
            << ", cash " << totals[1].stoppedByCash << ", plan end " << totals[1].stoppedByPlanEnd
            << " times\n";
  return 0;
}
