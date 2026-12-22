#include <algorithm>
#include <array>

#include "Settlement.hpp"

namespace eos::game::settlement {

namespace {

using eos::model::Station;

constexpr std::uint8_t kCargoliner = 0x07;
constexpr std::uint8_t kCatcher = 0x0B;
constexpr std::uint8_t kMaterialsPlant = 0x0C;
constexpr std::uint8_t kFabricationPlant = 0x0D;
constexpr std::uint8_t kSpaceColony = 0x0E;
constexpr std::uint8_t kFuelDepot = 0x13;
constexpr std::uint8_t kOreMine = 0x14;
constexpr std::uint8_t kPlantUnits = 4; // a plant takes at most 4 units ($E33D-$E39E)
constexpr std::uint8_t kColonyUnits = 40; // $E427
constexpr std::size_t kSlots = 32;
constexpr std::size_t kPlanets = 9;

// A player's station slots in slot order (null: no record), and the units each took part
// with in the supply chain ($E010).
struct Fleet {
  std::array<Station *, kSlots> slot{};
  std::array<std::uint8_t, kSlots> units{};

  // $E234: the first slot with this class, planet and complete flag that has no units.
  // The body of the planet is not tested.
  [[nodiscard]] std::size_t find(std::uint8_t station_class, std::size_t planet, bool complete)
      const {
    for (std::size_t i = 0; i < kSlots; ++i) {
      const auto *station = slot[i];
      if (station != nullptr && station->station_class == station_class &&
          eos::model::raw(station->planet) == planet && station->complete == complete &&
          units[i] == 0)
        return i;
    }
    return kSlots;
  }
};

// Each plant takes up to 4 of the units in, and passes them on. A plant that got less than
// 4, or the last units, ends the chain's step.
std::uint8_t
runPlants(Fleet &fleet, std::uint8_t station_class, std::size_t planet, std::uint8_t in) {
  std::uint8_t out = 0;
  while (in != 0) {
    const auto i = fleet.find(station_class, planet, true);
    if (i == kSlots)
      break;
    const auto taken = std::min(in, kPlantUnits);
    fleet.units[i] = taken;
    in = static_cast<std::uint8_t>(in - taken);
    out = static_cast<std::uint8_t>(out + taken);
  }
  return out;
}

// Steps 1-8 of settlement-detail.md 3.2: Ore Mine -> Catcher -> Materials Plant ->
// Fabrication Plant -> the first incomplete Space Colony, on each planet 8..0.
void supplyChain(Fleet &fleet) {
  for (std::size_t planet = kPlanets; planet-- > 0;) {
    std::uint8_t ore = 0;
    for (auto i = fleet.find(kOreMine, planet, true); i != kSlots;
         i = fleet.find(kOreMine, planet, true)) {
      fleet.units[i] = 1;
      ++ore;
    }
    std::uint8_t materials = 0;
    while (ore != 0) {
      const auto i = fleet.find(kCatcher, planet, true);
      if (i == kSlots)
        break;
      fleet.units[i] = 1;
      --ore;
      ++materials;
    }
    const auto fabrication = runPlants(fleet, kMaterialsPlant, planet, materials);
    const auto colony = runPlants(fleet, kFabricationPlant, planet, fabrication);
    const auto i = fleet.find(kSpaceColony, planet, false);
    if (i != kSlots)
      fleet.units[i] = colony; // with no such colony the units are lost
  }
}

// R8 of stations-advanced.md: a Cargoliner is refuelled in Low Earth and at an own
// completed Fuel Depot, by the place fields, which hold the destination in flight.
bool refuels(const Fleet &fleet, const Station &liner) {
  if (eos::model::raw(liner.planet) == constants::kNewStationPlanet &&
      liner.location == constants::kNewStationBody)
    return true;
  return std::any_of(fleet.slot.begin(), fleet.slot.end(), [&](const Station *depot) {
    return depot != nullptr && depot->station_class == kFuelDepot && depot->complete &&
        depot->planet == liner.planet && depot->location == liner.location;
  });
}

} // namespace

// Step 3 ($E2E2, settlement-detail.md 3.2): for each player 3..0, of any type, the supply
// chain, then the player's stations of classes 1-$1F in slot order: the arrival count of
// Cargoliners and Jupiter Explorers, the Cargoliner's refuel, the Space Colony's total and
// completion, and every other class's unit count.
void SettlementService::colonySupply(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kColonySupply);
  const auto &colony = state.module_definitions[kColonyModule];
  for (std::size_t p = state.players.size(); p-- > 0;) {
    Fleet fleet;
    for (auto &station : state.stations) {
      if (station.owner == p)
        fleet.slot[station.id.value() % kSlots] = &station;
    }
    supplyChain(fleet);
    for (std::size_t i = 0; i < kSlots; ++i) {
      auto *station = fleet.slot[i];
      if (station == nullptr)
        continue;
      const auto code = station->station_class;
      if (code < 1 || code > 0x1F)
        continue;
      if (station->arrival != 0 && (code & 7) == 7)
        --station->arrival;
      if (code == kCargoliner && refuels(fleet, *station))
        station->fuel = constants::kStationFuelMax;
      if (code != kSpaceColony) {
        station->ore_units = fleet.units[i];
        continue;
      }
      // The total wraps at 256; this also runs again for a complete colony.
      station->ore_units = static_cast<std::uint8_t>(station->ore_units + fleet.units[i]);
      if (station->ore_units >= kColonyUnits &&
          station->delivery_counters[0] >= colony.cargo_needed) {
        station->ore_units = kColonyUnits;
        station->complete = true;
        station->crew = static_cast<std::uint16_t>(colony.cargo_needed * colony.crew);
      }
    }
  }
}

} // namespace eos::game::settlement
