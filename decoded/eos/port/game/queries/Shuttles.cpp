#include "Shuttles.hpp"

#include <algorithm>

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
