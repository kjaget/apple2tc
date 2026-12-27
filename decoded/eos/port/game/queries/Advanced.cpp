#include "Advanced.hpp"

#include <algorithm>
#include <utility>

#include "../GameConstants.hpp"
#include "../opponents/Opponents.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
namespace {

using eos::model::Station;

// The 18 entries of the class list in item order (stations-advanced.md section 3): page 1
// Free Form, Class 2, the five bit classes, Cargoliner; page 2 the ten advanced classes.
constexpr std::array<std::uint8_t, 18> kEntries{
    0x00,
    0x20,
    0x21,
    0x22,
    0x24,
    0x28,
    0x30,
    0x07,
    0x08,
    0x09,
    0x0A,
    0x13,
    0x14,
    0x0B,
    0x0C,
    0x0D,
    0x0E,
    0x0F};

constexpr std::size_t kBodySlots = 14;

// The classes of the ore chain in its order, and what one station passes on per quarter.
constexpr std::array<std::pair<std::uint8_t, std::size_t>, 4> kOreStages{
    {{0x14, 1}, {0x0B, 1}, {0x0C, 4}, {0x0D, 4}}};
constexpr std::uint8_t kSpaceColony = 0x0E;
constexpr std::uint8_t kColonyOre = 40; // $E427
constexpr std::size_t kSlotsPerPlayer = 32;

} // namespace

OreChain oreChain(const Game &game, std::size_t player, std::size_t planet) {
  OreChain chain;
  for (std::size_t k = 0; k < kOreStages.size(); ++k)
    chain.stages[k].classCode = kOreStages[k].first;
  const Station *colony = nullptr;
  for (const auto &station : game.state().stations) {
    if (station.owner != player || eos::model::raw(station.planet) != planet)
      continue;
    if (station.station_class == kSpaceColony && !station.complete &&
        (colony == nullptr ||
         station.id.value() % kSlotsPerPlayer < colony->id.value() % kSlotsPerPlayer))
      colony = &station;
    for (std::size_t k = 0; k < kOreStages.size(); ++k) {
      if (!station.complete || station.station_class != kOreStages[k].first)
        continue;
      ++chain.stages[k].stations;
      chain.stages[k].perQuarter += kOreStages[k].second;
    }
  }

  std::size_t least = chain.stages[0].perQuarter, most = least;
  for (const auto &stage : chain.stages) {
    least = std::min(least, stage.perQuarter);
    most = std::max(most, stage.perQuarter);
  }
  chain.perQuarter = least;
  if (least != most) {
    for (const auto &stage : chain.stages) {
      if (stage.perQuarter == least)
        chain.bottleneck.push_back(stage.classCode);
    }
  }

  if (colony != nullptr) {
    OreColony info{colony->id, colony->ore_units, kColonyOre, std::nullopt};
    const std::size_t left = info.ore < kColonyOre ? kColonyOre - info.ore : 0;
    if (least != 0)
      info.quartersLeft = static_cast<unsigned>((left + least - 1) / least);
    chain.colony = info;
  }
  return chain;
}

std::optional<ClassInfo> classInfo(const Game &game, std::size_t index) {
  const auto &state = game.state();
  if (index >= state.stations.size() || !isStationRecord(state.stations[index]))
    return std::nullopt;
  const auto &station = state.stations[index];
  const auto player = station.owner;
  const auto code = station.station_class;
  ClassInfo info;
  info.classCode = code;
  info.className = stationClassName(code);
  info.complete = station.complete;
  info.startDate = dateOf(station.start_quarter);
  info.location.planet = eos::model::raw(station.planet);
  info.location.body = station.location;
  if (info.location.planet < state.planets.size())
    info.location.name = bodyName(state.planets[info.location.planet], info.location.body);

  for (std::size_t k = 0; k < info.cargo.size(); ++k) {
    // Counter 0 is fed by the class's own module (27 Hospital, 28 Dry Dock, 33-37 the
    // classes 11-15; 29 for the settlement chain); counters 1-3 by modules 30-32.
    std::size_t module = 29 + k;
    if (k == 0) {
      if (code == 8)
        module = 27;
      else if (code == 9)
        module = 28;
      else if (code >= 11 && code <= 15)
        module = static_cast<std::size_t>(code) + 22;
    }
    info.cargo[k].module = module;
    info.cargo[k].delivered = station.delivery_counters[k];
    if (eos::game::construction::built_from_cargo(code) &&
        eos::game::construction::class_accepts_module(code, static_cast<std::uint8_t>(module)) &&
        module < state.module_definitions.size())
      info.cargo[k].needed = state.module_definitions[module].cargo_needed;
  }
  if (eos::game::construction::built_from_cargo(code)) {
    const auto rule = eos::game::construction::completion_rule(code);
    info.build =
        BuildProgress{eos::game::construction::delivered_total(station), rule.total, rule.ore};
  }
  if (code == 0x0B || code == 0x0C || code == 0x0D || code == 0x0E || code == 0x14)
    info.ore = station.ore_units;

  info.typeNeeded = opponents::kClassWeightNeeded;
  if (code >= constants::kModularClassFlag) {
    const auto weights = opponents::classGroupWeights(station);
    for (std::size_t i = 0; i < weights.size(); ++i) {
      const auto type = static_cast<std::uint8_t>(constants::kModularClassFlag | 1U << i);
      if (weights[i] != 0)
        info.types.push_back(
            {stationClassName(type), weights[i], opponents::kClassWeightNeeded, type});
    }
  }

  for (const auto entry : kEntries) {
    ClassChoice choice;
    choice.code = entry;
    choice.name = entry == 0x20 ? "Class 2" : stationClassName(entry);
    const auto check = game.checkChooseClass({player, index, entry});
    choice.allowed = check.allowed;
    choice.reason = check.reason;
    info.classChoices.push_back(std::move(choice));
  }

  if (eos::game::construction::built_from_cargo(code)) {
    for (std::size_t module = 27; module <= 37; ++module) {
      if (!eos::game::construction::class_accepts_module(code, static_cast<std::uint8_t>(module)))
        continue;
      info.deliverable.push_back(
          {module,
           state.players[player].ready_stock[module],
           state.module_definitions[module].purchase_price});
    }
  }

  const bool explorer = code == 0x0F && station.complete;
  if (code == 7 || explorer) {
    info.fuel = code == 7 ? std::optional<std::uint8_t>(station.fuel) : std::nullopt;
    info.fuelCost = game.launchFuelCost(index);
    CargolinerInfo liner;
    liner.state = station.arrival != 0 ? LinerState::kInFlight : LinerState::kDocked;
    if (station.arrival != 0)
      liner.arrival = station.arrival;
    for (std::size_t planet = 0; planet < state.planets.size(); ++planet) {
      for (std::size_t body = 0; body < kBodySlots; ++body) {
        auto name = bodyName(state.planets[planet], body);
        if (name.empty())
          continue;
        FlightDestination destination;
        destination.planet = planet;
        destination.body = body;
        destination.name = std::move(name);
        const auto check = game.checkLaunchCargoliner({player, index, planet, body});
        destination.allowed = check.allowed;
        destination.reason = check.reason;
        destination.eta = game.launchQuarters(index, planet, body);
        liner.destinations.push_back(std::move(destination));
      }
    }
    info.cargoliner = std::move(liner);
  }
  return info;
}

} // namespace eos::game::queries
