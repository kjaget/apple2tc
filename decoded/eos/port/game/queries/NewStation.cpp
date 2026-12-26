#include "NewStation.hpp"

#include "../GameConstants.hpp"
#include "../construction/Construction.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
NewStationOffer newStationOffer(const Game &game, std::size_t player, std::uint8_t classCode) {
  NewStationOffer offer;
  offer.licence = eos::model::Megacredits::from_ticks_unchecked(constants::kStationLicenceTicks);
  offer.slotsMax = constants::kStationSlotsPerPlayer;
  const auto &state = game.state();
  const NewStation anywhere{player, constants::kNewStationPlanet, constants::kNewStationBody};
  if (player >= state.players.size()) {
    offer.reason = game.checkNewStation(anywhere).reason;
    return offer;
  }
  const auto &record = state.players[player];
  for (const auto &station : state.stations) {
    if (station.id.value() / constants::kStationSlotsPerPlayer == player)
      ++offer.slotsUsed;
  }
  offer.permits = game.newStationPermits(player);
  offer.loansClear = record.loans.ticks() == 0;
  offer.reason = game.checkNewStation(anywhere).reason;
  offer.canOpen = offer.reason.empty();
  // In the order of the original's list (stations-advanced.md section 3).
  for (const std::uint8_t code : {0x00, 0x08, 0x09, 0x0A, 0x13, 0x14, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F}) {
    StationType type;
    type.code = code;
    type.name = stationClassName(code);
    type.planet = constants::kNewStationPlanet;
    type.body = classBody(code).value_or(constants::kNewStationBody);
    const auto rule = construction::completion_rule(code);
    type.cargo = rule.total;
    type.ore = rule.ore;
    for (std::uint8_t module = 27; module <= 37; ++module) {
      if (construction::class_accepts_module(code, module) &&
          module < state.module_definitions.size())
        type.parts.push_back({module, state.module_definitions[module].cargo_needed});
    }
    if (offer.canOpen)
      type.reason = game.checkNewStation({player, type.planet, type.body, code}).reason;
    type.allowed = type.reason.empty();
    offer.types.push_back(std::move(type));
  }
  for (std::size_t planet = 0; planet < state.planets.size(); ++planet) {
    for (std::size_t body = 0; body < constants::kBodyCount; ++body) {
      auto name = bodyName(state.planets[planet], body);
      if (name.empty())
        continue;
      StationLocation location;
      location.planet = planet;
      location.body = body;
      location.name = std::move(name);
      location.allowed = classCode != 0 || newStationLocationAllowed(planet, body);
      if (!location.allowed)
        location.reason = kNewStationPlaceText;
      offer.locations.push_back(std::move(location));
    }
  }
  return offer;
}

} // namespace eos::game::queries
