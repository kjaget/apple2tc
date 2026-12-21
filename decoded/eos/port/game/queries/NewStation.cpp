#include "NewStation.hpp"

#include <algorithm>

#include "../GameConstants.hpp"

namespace eos::game::queries {
namespace {

// Original texts: construction.md R1 ("Pay loan and have 250$ for new station",
// "You need more TransBases for new stations"). The other three are port text.
constexpr const char *kReasonLoanOrCash = "Pay loan and have 250$ for new station";
constexpr const char *kReasonPermit = "You need more TransBases for new stations";
constexpr const char *kReasonFull = "All 32 station slots are in use";
constexpr const char *kReasonTurn = "Not your turn";
constexpr const char *kReasonPlace = "New stations open in Low Earth orbit";

// A location slot of a planet record: a length byte and 9 characters; an empty
// slot is nine spaces (data.md, planets).
std::string bodyName(const std::array<std::uint8_t, 140> &slots, std::size_t body) {
  const auto offset = body * 10;
  const std::size_t length = std::min<std::size_t>(slots[offset], 9);
  std::string name;
  for (std::size_t i = 0; i < length; ++i) {
    const char c = static_cast<char>(slots[offset + 1 + i]);
    name.push_back(c >= ' ' && c <= '~' ? c : ' ');
  }
  const auto first = name.find_first_not_of(' ');
  if (first == std::string::npos)
    return {};
  return name.substr(first, name.find_last_not_of(' ') - first + 1);
}

} // namespace

NewStationOffer newStationOffer(const Game &game, std::size_t player) {
  NewStationOffer offer;
  offer.licence = eos::model::Megacredits::from_ticks_unchecked(constants::kStationLicenceTicks);
  offer.slotsMax = constants::kStationSlotsPerPlayer;
  const auto &state = game.state();
  if (player >= state.players.size()) {
    offer.reason = kReasonTurn;
    return offer;
  }
  const auto &record = state.players[player];
  for (const auto &station : state.stations) {
    if (station.id.value() / constants::kStationSlotsPerPlayer == player)
      ++offer.slotsUsed;
  }
  offer.permits = game.newStationPermits(player);
  offer.loansClear = record.loans().ticks() == 0;
  const bool free_first =
      !game.nextFreeStationSlot(player) ? false : *game.nextFreeStationSlot(player) == 0;
  if (!game.isPlayerTurn(player)) {
    offer.reason = kReasonTurn;
  } else if (!game.nextFreeStationSlot(player)) {
    offer.reason = kReasonFull;
  } else if (!free_first && (!offer.loansClear || record.cash < offer.licence)) {
    offer.reason = kReasonLoanOrCash;
  } else if (!free_first && offer.permits == 0) {
    offer.reason = kReasonPermit;
  }
  offer.canOpen = offer.reason.empty();
  for (std::size_t planet = 0; planet < state.planets.size(); ++planet) {
    const auto &slots = state.planets[planet].locations;
    for (std::size_t body = 0; body < slots.size() / 10; ++body) {
      auto name = bodyName(slots, body);
      if (name.empty())
        continue;
      StationLocation location;
      location.planet = planet;
      location.body = body;
      location.name = std::move(name);
      location.allowed = newStationLocationAllowed(planet, body);
      if (!location.allowed)
        location.reason = kReasonPlace;
      offer.locations.push_back(std::move(location));
    }
  }
  return offer;
}

bool canShift(const Game &game, std::size_t station, ShiftStation::Direction direction) {
  return station < game.state().stations.size() &&
      stationCanShift(game.state().stations[station], direction);
}

} // namespace eos::game::queries
