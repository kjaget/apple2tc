#include "Shuttles.hpp"

#include <algorithm>
#include <array>

#include "../GameConstants.hpp"
#include "../activities/Activities.hpp"

namespace eos::game::queries {

std::vector<Flight> flights(const Game &game, std::size_t player) {
  std::vector<Flight> result;
  const auto &state = game.state();
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const auto &vehicle = state.vehicles[i];
    const auto type = vehicle.definition.value();
    if (type >= state.vehicle_definitions.size())
      continue;
    const auto &definition = state.vehicle_definitions[type];
    // The type's slot count (activities.md R7, $F44E).
    const std::size_t slots =
        std::min<std::size_t>(definition.cargo_slots, eos::model::VehicleState::kCargoSlots);
    Flight flight;
    flight.index = i;
    flight.vehicleName = nameText(definition.name.bytes);
    flight.flight = vehicle.flight_number;
    flight.launchDate = dateOf(vehicle.launch_quarter);
    for (std::size_t slot = 0; slot < slots; ++slot) {
      if (vehicle.cargo[slot] != constants::kFreeRecord && vehicle.cargo_owner[slot] == player)
        ++flight.ownCargo;
    }
    for (const auto &load : vehicle.loads) {
      if (load.player == player && load.module < state.module_definitions.size())
        flight.ownCargo += state.module_definitions[load.module].mass;
    }
    flight.freeTons = activities::freeTons(state, vehicle, player);
    flight.loadable = state.play.shuttles && vehicle.launch_quarter > state.quarter;
    result.push_back(std::move(flight));
  }
  return result;
}

Hold hold(const Game &game, std::size_t flight, std::size_t player) {
  Hold hold;
  const auto &state = game.state();
  if (flight >= state.vehicles.size() ||
      state.vehicles[flight].definition.value() >= state.vehicle_definitions.size())
    return hold;
  const auto &vehicle = state.vehicles[flight];
  hold.tons = std::min<std::size_t>(
      state.vehicle_definitions[vehicle.definition.value()].cargo_slots,
      eos::model::VehicleState::kCargoSlots);
  hold.quartersToLaunch =
      vehicle.launch_quarter > state.quarter ? vehicle.launch_quarter - state.quarter : 0U;
  constexpr std::array<const char *, 4> kOutside{
      "NASA", "ESA", "DoD", "Sat"}; // owners 5 to 8 (activities.md R7)
  for (std::size_t slot = 0; slot < hold.tons; ++slot) {
    const auto cargo = vehicle.cargo[slot];
    const std::size_t owner = vehicle.cargo_owner[slot];
    if (cargo == constants::kFreeRecord)
      continue;
    if (cargo >= constants::kContinuationCargo) { // one more ton of the load before
      if (!hold.cargo.empty() && hold.outside.empty())
        ++hold.cargo.back().tons;
      else if (slot == 0 && owner >= 5 && owner - 5 < kOutside.size())
        hold.outside = kOutside[owner - 5];
      continue;
    }
    hold.cargo.push_back({cargo, 1, owner});
  }
  for (const auto &load : vehicle.loads) {
    if (load.player == player && load.module < state.module_definitions.size())
      hold.cargo.push_back({load.module, state.module_definitions[load.module].mass, player});
  }
  return hold;
}

bool shuttlesOpened(const Game &game, std::size_t player) {
  return player < game.state().players.size() &&
      game.state().players[player].type == eos::model::PlayerType::kHumanOpenedShuttles;
}

std::vector<ReadyStock> readyStock(const Game &game, std::size_t player) {
  std::vector<ReadyStock> result;
  if (player >= game.state().players.size())
    return result;
  const auto &record = game.state().players[player];
  for (std::size_t m = 0; m < game.state().module_definitions.size(); ++m) {
    if (record.ready_stock[m] > 0)
      result.push_back({m, record.ready_stock[m]});
  }
  return result;
}

} // namespace eos::game::queries
