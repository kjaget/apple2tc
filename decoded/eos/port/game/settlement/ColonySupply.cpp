#include "Settlement.hpp"

namespace eos::game::settlement {

namespace {

constexpr std::uint8_t kCargoliner = 7; // class $07
constexpr std::uint8_t kFuelDepot = 0x13;

} // namespace

// Step 3 ($E2E2, turn.md 4.3 step 3). Ported: only the part stations-advanced.md R8
// gives, which counts the arrival of every Cargoliner and Jupiter Explorer down
// (settlement-detail.md D7, $E3EF) and refuels each Cargoliner at Low Earth or at an own
// completed Fuel Depot. The colony supply chain is not ported.
void SettlementService::colonySupply(SettlementState &state) {
  runMarker(SettlementStep::kColonySupply);
  for (auto &station : state.stations) {
    if (station.owner >= state.players.size())
      continue;
    const auto code = station.station_class;
    if (code < 1 || code > 0x1F || (code & 7) != 7)
      continue;
    if (station.arrival != 0)
      station.arrival = static_cast<std::uint8_t>(station.arrival - 1);
    if (code != kCargoliner)
      continue;
    bool refuel = eos::model::raw(station.planet) == constants::kNewStationPlanet &&
        station.location == constants::kNewStationBody;
    for (const auto &depot : state.stations) {
      if (depot.owner == station.owner && depot.station_class == kFuelDepot && depot.complete &&
          depot.planet == station.planet && depot.location == station.location)
        refuel = true;
    }
    if (refuel)
      station.fuel = constants::kStationFuelMax;
  }
}

} // namespace eos::game::settlement
