#include "NewStation.hpp"

#include "../GameConstants.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
NewStationOffer newStationOffer(const Game &game, std::size_t player) {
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
  offer.loansClear = record.loans().ticks() == 0;
  offer.reason = game.checkNewStation(anywhere).reason;
  offer.canOpen = offer.reason.empty();
  for (std::size_t planet = 0; planet < state.planets.size(); ++planet) {
    for (std::size_t body = 0; body < constants::kBodyCount; ++body) {
      auto name = bodyName(state.planets[planet], body);
      if (name.empty())
        continue;
      StationLocation location;
      location.planet = planet;
      location.body = body;
      location.name = std::move(name);
      location.allowed = newStationLocationAllowed(planet, body);
      if (!location.allowed)
        location.reason = kNewStationPlaceText;
      offer.locations.push_back(std::move(location));
    }
  }
  return offer;
}

} // namespace eos::game::queries
