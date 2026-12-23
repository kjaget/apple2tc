#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../GameConstants.hpp"
#include "../opponents/Opponents.hpp"
#include "../queries/Stations.hpp"
#include "Common.hpp"

namespace eos::game {

using namespace commands;
using eos::state::GameState;

// $AE16[item] (stations-advanced.md S2): the body a class starts in; classes 7, 0x20+ and
// the classes with no row leave the place alone.
std::optional<std::uint8_t> classBody(std::uint8_t code) {
  switch (code) {
  case 0:
  case 8:
  case 9:
  case 0x0F: // Jupiter Explorer
    return 0;
  case 0x0C:
  case 0x0D:
  case 0x0E:
    return 1;
  case 0x0B:
    return 2;
  case 0x0A:
  case 0x13:
  case 0x14:
    return 3;
  default:
    return std::nullopt;
  }
}

bool newStationLocationAllowed(std::size_t planet, std::size_t body) noexcept {
  return planet == constants::kNewStationPlanet && body == constants::kNewStationBody;
}

namespace {

constexpr std::size_t kSide = constants::kStationGridSide;

// The cells of the edge row or column in the direction (cell = row * 12 + column).
bool edgeCell(ShiftStation::Direction direction, std::size_t row, std::size_t column) {
  switch (direction) {
  case ShiftStation::Direction::kUp:
    return row == 0;
  case ShiftStation::Direction::kDown:
    return row == kSide - 1;
  case ShiftStation::Direction::kLeft:
    return column == 0;
  case ShiftStation::Direction::kRight:
    return column == kSide - 1;
  }
  return true;
}

} // namespace

bool stationCanShift(const eos::model::Station &station, ShiftStation::Direction direction) {
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    if (edgeCell(direction, cell / kSide, cell % kSide) &&
        station.module_cells[cell] != constants::kEmptyGridCell)
      return false;
  }
  return true;
}

std::optional<std::size_t> Game::nextFreeStationSlot(std::size_t player) const {
  constexpr auto kSlots = constants::kStationSlotsPerPlayer;
  std::array<bool, kSlots> used{};
  for (const auto &station : state_.stations) {
    const auto id = station.id.value();
    if (id / kSlots == player)
      used[id % kSlots] = true;
  }
  for (std::size_t slot = 0; slot < kSlots; ++slot) {
    if (!used[slot])
      return slot;
  }
  return std::nullopt;
}

std::size_t Game::newStationPermits(std::size_t player) const {
  return player < state_.play.station_permits.size() ? state_.play.station_permits[player] : 0;
}

CommandCheck Game::checkShiftStation(const ShiftStation &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  // The port has no text for a module on the edge.
  return acceptedIf(stationCanShift(state_.stations[command.station], command.direction));
}

CommandCheck Game::shiftStation(const ShiftStation &command) {
  return commit(command.player, [&](GameState &state) {
    const auto check = checkShiftStation(command);
    if (!check)
      return check;
    auto &station = state.stations[command.station];
    using Direction = ShiftStation::Direction;
    int row_step = 0;
    int column_step = 0;
    switch (command.direction) {
    case Direction::kUp:
      row_step = -1;
      break;
    case Direction::kDown:
      row_step = 1;
      break;
    case Direction::kLeft:
      column_step = -1;
      break;
    case Direction::kRight:
      column_step = 1;
      break;
    }
    const int side = static_cast<int>(kSide);
    const int delta = row_step * side + column_step;
    const auto before = station;
    for (int cell = 0; cell < static_cast<int>(eos::model::Station::kCellCount); ++cell) {
      const int row = (cell / side + row_step + side) % side;
      const int column = (cell % side + column_step + side) % side;
      const auto to = static_cast<std::size_t>(row * side + column);
      // The edge in the direction is empty, so the wrap only moves empty cells.
      auto module = before.module_cells[cell];
      if (module > constants::kEmptyGridCell)
        module = static_cast<std::uint8_t>(module + delta); // pointer to the anchor cell
      station.module_cells[to] = module;
      station.state_cells[to] = before.state_cells[cell];
    }
    return CommandCheck{};
  });
}

namespace {

using eos::model::Station;

constexpr std::uint8_t kCargoliner = 7;
constexpr std::uint8_t kExplorer = 0x0F;
constexpr std::uint8_t kClass2 = 0x20;
constexpr std::uint8_t kDryDock = 9;
constexpr std::uint8_t kFuelDepot = 0x13;
constexpr std::uint8_t kPropulsionUnit = 38;
constexpr std::size_t kWorlds = 9;
constexpr std::size_t kBodySlots = 14;

constexpr const char *kNoTechnologyLevel = "Technology level not reached"; // port text
constexpr const char *kDeliverFromLowEarth = // port text
    "Deliver from Low Earth Orbit; elsewhere cargo goes by Cargoliner or Explorer";
constexpr const char *kAllBuilt = "stations all built in this orbit"; // construction.md section 4
constexpr const char *kNotOffered = "Not offered for this station"; // port text
constexpr const char *kNeedsFreeForm = // port text
    "This station has modules, so it cannot become one. Open a New Station of this type, "
    "then deliver the modules to it";
constexpr const char *kCargoFixed = "Cargo delivered: the class is fixed"; // port text
constexpr const char *kNeedsLiner = "Needs a Propulsion Unit and a completed Dry Dock"; // port text
constexpr const char *kNeedsDock = "Needs a completed Dry Dock"; // port text
constexpr const char *kNoStock = "No ready stock"; // port text
constexpr const char *kAlreadyThere = "Already there"; // port text
constexpr const char *kNeedsAdvanced = "Planet is for an advanced station with nothing delivered";
constexpr const char *kNotLiner = "Not a Cargoliner or Explorer at rest"; // port text
constexpr const char *kTrapped =
    "Trapped in Gravity Well"; // $E55B list 2 items 24-25 (oplists.tsv)

std::uint16_t counterTotal(const Station &station) {
  std::uint16_t total = 0;
  for (std::size_t k = 0; k < Station::kCounterCount; ++k)
    total = static_cast<std::uint16_t>(total + station.delivery_counters[k]);
  return total;
}

bool hasDelivered(const Station &station) {
  return station.complete || counterTotal(station) > 0;
}

bool ownsCompletedDryDock(const GameState &state, std::size_t player) {
  for (const auto &station : state.stations) {
    if (station.owner == player && station.station_class == kDryDock && station.complete)
      return true;
  }
  return false;
}

// $921E: the Propulsion Units on the grid that are not Inactive (anchor cells only).
std::size_t activePropulsionUnits(const Station &station) {
  std::size_t count = 0;
  for (std::size_t cell = 0; cell < Station::kCellCount; ++cell) {
    if (station.module_cells[cell] == kPropulsionUnit && (station.state_cells[cell] >> 4U) != 2)
      ++count;
  }
  return count;
}

bool linerAllowed(const GameState &state, std::size_t player, const Station &station) {
  return activePropulsionUnits(station) != 0 && ownsCompletedDryDock(state, player);
}

bool isClassEntry(std::uint8_t code) {
  return code == 0 || code == kClass2 || code == 0x21 || code == 0x22 || code == 0x24 ||
      code == 0x28 || code == 0x30 || code == kCargoliner || (code >= 8 && code <= 0x0F) ||
      code == 0x13 || code == 0x14;
}

bool atPlace(const Station &station, std::uint8_t planet, std::uint8_t body) {
  return eos::model::raw(station.planet) == planet && station.location == body;
}

void setPlace(Station &station, std::uint8_t planet, std::uint8_t body) {
  station.planet = static_cast<eos::model::PlanetId>(planet);
  station.location = body;
}

bool placeExists(const GameState &state, std::size_t planet, std::size_t body) {
  return planet < kWorlds && planet < state.planets.size() && body < kBodySlots &&
      !queries::bodyName(state.planets[planet], body).empty();
}

// The class of a new station, and whether it may open at the place.
CommandCheck checkNewStationClass(const GameState &state, const NewStation &command) {
  if (command.classCode == 0)
    return newStationLocationAllowed(command.planet, command.body) ? CommandCheck{}
                                                                   : refuse(kNewStationPlaceText);
  if (!construction::built_from_cargo(command.classCode) || !isClassEntry(command.classCode))
    return refuse(kNotOffered);
  if (command.classCode == kExplorer && !ownsCompletedDryDock(state, command.player))
    return refuse(kNeedsDock);
  if (!placeExists(state, command.planet, command.body))
    return refuse(kNoPlace);
  return {};
}

// $E056[world] (stations-advanced.md S7): 5 10 10 5 15 15 10 10 5; 2 from any body but 0.
std::uint8_t fuelCostAt(const Station &station) {
  static constexpr std::array<std::uint8_t, kWorlds> kCost{5, 10, 10, 5, 15, 15, 10, 10, 5};
  if (station.location != 0)
    return 2;
  return eos::model::raw(station.planet) < kWorlds ? kCost[eos::model::raw(station.planet)]
                                                   : kCost[0];
}

// $B059: |orbit(dest) - orbit(origin)|, 1 instead of 0 when the bodies differ.
std::uint8_t flightQuarters(
    const GameState &state,
    const Station &station,
    std::size_t planet,
    std::size_t body) {
  const int from = state.planets[eos::model::raw(station.planet)].orbit;
  const int to = state.planets[planet].orbit;
  int quarters = from > to ? from - to : to - from;
  if (quarters == 0 && body != station.location)
    quarters = 1;
  return static_cast<std::uint8_t>(quarters);
}

struct DeliveryPlan {
  CommandCheck check;
  std::size_t target{};
};

// The delivery target (construction.md R7, stations-advanced.md R5): among the player's
// stations at the place of `station`, the station itself first and then slot order, one
// whose class takes the module, is not complete and whose counter has room.
DeliveryPlan planDelivery(const GameState &state, bool turn, const Deliver &command) {
  DeliveryPlan plan;
  if (!turn) {
    plan.check = refuse(kNotYourTurn);
    return plan;
  }
  if (!stationOf(state, command.player, command.station) || command.module >= 40) {
    plan.check = refuse(kNoStation);
    return plan;
  }
  const auto &named = state.stations[command.station];
  const auto module = static_cast<std::uint8_t>(command.module);
  const auto cap = state.module_definitions[module].cargo_needed;
  const auto k = construction::delivery_counter(module);
  std::vector<std::size_t> order{command.station};
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    if (i != command.station)
      order.push_back(i);
  }
  bool accepting = false;
  std::optional<std::size_t> open;
  for (const auto i : order) {
    const auto &candidate = state.stations[i];
    if (candidate.owner != command.player ||
        !atPlace(candidate, eos::model::raw(named.planet), named.location) ||
        !construction::class_accepts_module(candidate.station_class, module))
      continue;
    accepting = true;
    if (!candidate.complete && candidate.delivery_counters[k] < cap) {
      open = i;
      break;
    }
  }
  if (!accepting) {
    plan.check = refuse(
        construction::built_from_cargo(named.station_class)
            ? "Bad Cargo for " + queries::stationClassName(named.station_class)
            : std::string(kNoStation));
    return plan;
  }
  if (!open) {
    plan.check = refuse(kAllBuilt);
    return plan;
  }
  // Op 37 lists no module without its technology (construction.md R3), and Place Mod, the
  // direct delivery, is offered in Low Earth only (stations-advanced.md, Tools-menu rows).
  if (!technologyAvailable(state, command.player, module)) {
    plan.check = refuse(kNoTechnologyLevel);
    return plan;
  }
  if (!newStationLocationAllowed(eos::model::raw(named.planet), named.location)) {
    plan.check = refuse(kDeliverFromLowEarth);
    return plan;
  }
  const auto &player = state.players[command.player];
  const auto price = state.module_definitions[module].purchase_price;
  // With Shuttles on a module comes by shuttle only, as in placeModule.
  if (state.play.shuttles) {
    if (player.ready_stock[module] == 0)
      plan.check = refuse(kNoneReady);
  } else if (command.fromReadyStock) {
    if (player.ready_stock[module] == 0)
      plan.check = refuse(kNoStock);
  } else if (!player.cash.checked_subtract(price)) {
    plan.check = refuse(
        "To buy, you need " + price.format() + " mcr; cash on hand is " + player.cash.format());
  }
  plan.target = *open;
  return plan;
}

// The first station of the player at the place of `source` that takes the cargo module and
// has room for it (`$E1BD-$E214`).
std::optional<std::size_t>
cargoTarget(const GameState &state, const Station &source, std::uint8_t module) {
  const auto k = construction::delivery_counter(module);
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    const auto &candidate = state.stations[i];
    if (candidate.owner == source.owner &&
        atPlace(candidate, eos::model::raw(source.planet), source.location) &&
        construction::class_accepts_module(candidate.station_class, module) &&
        !candidate.complete &&
        candidate.delivery_counters[k] < state.module_definitions[module].cargo_needed)
      return i;
  }
  return std::nullopt;
}

// Why no station takes the module: the class to build and where. Port text; the original
// prints kNoStation.
std::string noCargoTarget(const GameState &state, const Station &source, std::uint8_t module) {
  std::string names;
  std::uint8_t first = 0;
  for (std::uint8_t code = 8; code < kClass2; ++code) {
    if (!construction::class_accepts_module(code, module))
      continue;
    if (names.empty())
      first = code;
    names += (names.empty() ? "" : " or ") + queries::stationClassName(code);
  }
  const auto place =
      queries::bodyName(state.planets[eos::model::raw(source.planet)], source.location);
  const std::string text = "Needs an unfinished " + names + " of yours at " + place;
  // Suggest a new station only for a class whose usual place is Low Earth.
  if (atPlace(source, constants::kNewStationPlanet, constants::kNewStationBody) &&
      classBody(first) == constants::kNewStationBody)
    return text + ". Open a New Station of that type";
  return text + ". A Cargoliner takes cargo to another place";
}

// The anchor of the cargo module that covers `cell`.
std::optional<std::size_t>
cargoAnchor(const GameState &state, const Station &station, std::size_t cell) {
  if (cell >= Station::kCellCount)
    return std::nullopt;
  const auto grid = construction::stationGrid(catalogueOf(state), station);
  if (!grid || !grid->cells[cell])
    return std::nullopt;
  const auto &module = grid->anchors[grid->cells[cell]->anchor_index];
  if (module.definition_id < 27 || module.definition_id > 37)
    return std::nullopt;
  return module.row * constants::kStationGridSide + module.column;
}

} // namespace

CommandCheck Game::checkDeliverPlaced(const DeliverPlaced &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &source = state_.stations[command.station];
  if (source.arrival != 0)
    return refuse(kInFlight); // no cell can be selected in flight (R5 a)
  const auto anchor = cargoAnchor(state_, source, command.cell);
  if (!anchor)
    return refuse("No cargo module there"); // port text
  const auto module = source.module_cells[*anchor];
  if (!cargoTarget(state_, source, module))
    return refuse(noCargoTarget(state_, source, module));
  return {};
}

CommandCheck Game::deliverPlaced(const DeliverPlaced &command) {
  return commit(command.player, [&](GameState &state) {
    const auto check = checkDeliverPlaced(command);
    if (!check)
      return check;
    auto &source = state.stations[command.station];
    const auto selected = *cargoAnchor(state, source, command.cell);
    const auto module = source.module_cells[selected];
    // The selected module first, then the others from the last cell back (`$E244-$E28B`).
    std::vector<std::size_t> anchors{selected};
    for (std::size_t cell = Station::kCellCount; command.allOfType && cell-- > 0;) {
      if (cell != selected && source.module_cells[cell] == module)
        anchors.push_back(cell);
    }
    const auto modules = catalogueOf(state);
    const auto needed = state.module_definitions[module].cargo_needed;
    std::size_t delivered = 0;
    std::string completed;
    for (const auto anchor : anchors) {
      const auto to = cargoTarget(state, source, module);
      if (!to)
        break;
      auto &target = state.stations[*to];
      // Bought when it was placed, so the price is 0.
      if (!construction::ConstructionService{}.deliver(target, {}, {module, needed, {}, false}) ||
          !construction::remove_module(modules, source, anchor))
        return refused();
      ++delivered;
      if (target.complete)
        completed += "; " + stationLabel(state, *to) + " is complete";
    }
    if (!gridChanged(state, source))
      return refused();
    return CommandCheck{
        true,
        "Delivered " + std::to_string(delivered) + " of " + std::to_string(anchors.size()) +
            completed};
  });
}

// Original texts: construction.md R1 ("Pay loan and have 250$ for new station", "You need
// more TransBases for new stations", whose class name the port spells out). The slot text is
// port text.
CommandCheck Game::checkNewStation(const NewStation &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  const auto slot = nextFreeStationSlot(command.player);
  if (!slot)
    return refuse("All 32 station slots are in use");
  // Slot 0 of the player is free of licence and tests (construction.md R1).
  if (*slot != 0) {
    const auto &player = state_.players[command.player];
    const auto licence =
        eos::model::Megacredits::from_ticks_unchecked(constants::kStationLicenceTicks);
    if (player.loans.ticks() != 0 || player.cash < licence)
      return refuse("Pay loan and have 250$ for new station");
    if (newStationPermits(command.player) == 0)
      return refuse("You need more Transportation Bases for new stations");
  }
  return checkNewStationClass(state_, command);
}

CommandCheck Game::newStation(const NewStation &command) {
  auto done = commit(command.player, [&](GameState &state) {
    if (!checkNewStationClass(state, command))
      return refused();
    const auto slot = nextFreeStationSlot(command.player);
    if (!slot)
      return refused();
    const auto &player = state.players[command.player];
    // Slot 0 of the player is free of licence and tests (construction.md R1); the
    // later slots need no loans, 250.0 and a permit.
    if (*slot != 0 && player.loans.ticks() != 0)
      return refused();
    construction::SelectionRequest request;
    request.slot = *slot;
    request.funds.cash = player.cash;
    request.permits =
        static_cast<std::uint8_t>(std::min<std::size_t>(newStationPermits(command.player), 255));
    request.occupied = false;
    const auto selected = construction::ConstructionService{}.select_station(request);
    if (!selected)
      return refused();
    state.players[command.player].cash = selected.cash;
    state.play.station_permits[command.player] = selected.permits;
    state.stations.push_back(makeStationRecord(
        command.player,
        *slot,
        static_cast<std::uint8_t>(command.planet),
        static_cast<std::uint8_t>(command.body),
        state.quarter));
    state.stations.back().station_class = command.classCode;
    return CommandCheck{};
  });
  if (!done && isPlayerTurn(command.player)) {
    const auto check = checkNewStation(command);
    if (!check)
      return check;
  }
  return done;
}

CommandCheck Game::checkChooseClass(const ChooseClass &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &station = state_.stations[command.station];
  const auto current = station.station_class;
  const auto code = command.classCode;
  if (!isClassEntry(code))
    return refuse(kNotOffered);
  if (code == current)
    return {};
  const bool modular = current >= constants::kModularClassFlag;
  const bool liner = current == kCargoliner;
  if (liner && station.arrival != 0)
    return refuse(kInFlight);
  if (code == kCargoliner) {
    if (!modular && !liner)
      return refuse(kNotOffered);
    return linerAllowed(state_, command.player, station) ? CommandCheck{} : refuse(kNeedsLiner);
  }
  if (code >= constants::kModularClassFlag) {
    if (liner)
      return code == kClass2 ? CommandCheck{} : refuse(kNotOffered);
    if (!modular)
      return refuse(kNotOffered);
    if (code == kClass2 || (current & code) == code)
      return {};
    return refuse(kNotOffered);
  }
  // Free Form and the ten advanced classes: only from Free Form, or from an advanced class
  // with nothing delivered (R2).
  if (current != 0 && !construction::built_from_cargo(current))
    return refuse(code == 0 ? kNotOffered : kNeedsFreeForm);
  if (hasDelivered(station))
    return refuse(kCargoFixed);
  if (code == kExplorer && !ownsCompletedDryDock(state_, command.player))
    return refuse(kNeedsDock);
  return {};
}

CommandCheck Game::chooseClass(const ChooseClass &command) {
  return commit(command.player, [&](GameState &state) {
    const auto check = checkChooseClass(command);
    if (!check)
      return check;
    auto &station = state.stations[command.station];
    if (command.classCode == station.station_class)
      return CommandCheck{};
    station.station_class = command.classCode;
    const auto body = command.classCode < constants::kModularClassFlag
        ? classBody(command.classCode)
        : std::nullopt;
    if (body)
      setPlace(station, constants::kNewStationPlanet, *body);
    if (command.classCode >= constants::kModularClassFlag)
      opponents::recomputeStationClass(station); // the modules decide (S4 d)
    return CommandCheck{};
  });
}

CommandCheck Game::checkDeliver(const Deliver &command) const {
  return planDelivery(state_, isPlayerTurn(command.player), command).check;
}

CommandCheck Game::deliver(const Deliver &command) {
  return commit(command.player, [&](GameState &state) {
    const auto plan = planDelivery(state, true, command);
    if (!plan.check)
      return plan.check;
    auto &station = state.stations[plan.target];
    // Only a station whose cells make a construction grid takes a delivery.
    if (!construction::stationGrid(catalogueOf(state), station))
      return refused();
    auto &player = state.players[command.player];
    const auto module = static_cast<std::uint8_t>(command.module);
    const auto &definition = state.module_definitions[module];
    const auto result = construction::ConstructionService{}.deliver(
        station,
        {player.cash, player.ready_stock[module]},
        {module,
         definition.cargo_needed,
         definition.purchase_price,
         command.fromReadyStock || state.play.shuttles});
    if (!result)
      return refused();
    player.cash = result.cash;
    player.ready_stock[module] = result.ready_stock;
    // A completed station may count as modules.
    if (station.complete && !countModules(state))
      return refused();
    return CommandCheck{};
  });
}

CommandCheck Game::checkMoveStation(const MoveStation &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &station = state_.stations[command.station];
  if (!construction::built_from_cargo(station.station_class))
    return refuse(kNeedsAdvanced);
  if (hasDelivered(station))
    return refuse("Cargo delivered: the place is fixed"); // port text
  const std::size_t planet =
      command.planet == MoveStation::kSamePlanet ? eos::model::raw(station.planet) : command.planet;
  if (!placeExists(state_, planet, command.location))
    return refuse(kNoPlace);
  if (atPlace(station, static_cast<std::uint8_t>(planet), command.location))
    return refuse(kAlreadyThere);
  return {};
}

CommandCheck Game::moveStation(const MoveStation &command) {
  return commit(command.player, [&](GameState &state) {
    const auto check = checkMoveStation(command);
    if (!check)
      return check;
    auto &station = state.stations[command.station];
    const auto planet = command.planet == MoveStation::kSamePlanet ? eos::model::raw(station.planet)
                                                                   : command.planet;
    setPlace(station, planet, command.location);
    return CommandCheck{};
  });
}

CommandCheck Game::checkRenameStation(const RenameStation &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  if (command.name.empty() || command.name.find_first_not_of(' ') == std::string::npos)
    return refuse("The name is empty"); // port text
  if (command.name.size() > Station::kNameMax)
    return refuse("The name is longer than 9 characters"); // port text
  for (const char c : command.name) {
    if (c < ' ' || c > '~')
      return refuse("The name has a character that cannot be shown"); // port text
  }
  return {};
}

CommandCheck Game::renameStation(const RenameStation &command) {
  return commit(command.player, [&](GameState &state) {
    const auto check = checkRenameStation(command);
    if (!check)
      return check;
    state.stations[command.station].name = command.name;
    return CommandCheck{};
  });
}

std::optional<std::uint8_t> Game::launchFuelCost(std::size_t station) const {
  if (station >= state_.stations.size() || state_.stations[station].station_class != kCargoliner)
    return std::nullopt;
  return fuelCostAt(state_.stations[station]);
}

std::optional<std::uint8_t>
Game::launchQuarters(std::size_t station, std::size_t planet, std::size_t body) const {
  if (station >= state_.stations.size() || !placeExists(state_, planet, body))
    return std::nullopt;
  const auto &record = state_.stations[station];
  const auto code = record.station_class;
  const bool explorer = code == kExplorer && record.complete;
  if (code != kCargoliner && !explorer)
    return std::nullopt;
  const auto quarters = flightQuarters(state_, record, planet, body);
  return explorer && quarters != 1 ? static_cast<std::uint8_t>(quarters / 2) : quarters;
}

CommandCheck Game::checkLaunchCargoliner(const LaunchCargoliner &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &station = state_.stations[command.station];
  const auto code = station.station_class;
  const bool explorer = code == kExplorer && station.complete;
  if (code != kCargoliner && !explorer)
    return refuse(kNotLiner);
  if (station.arrival != 0)
    return refuse(kInFlight);
  if (!placeExists(state_, command.planet, command.body))
    return refuse(kNoPlace);
  if (!explorer && station.fuel < fuelCostAt(station))
    return refuse(kTrapped);
  return {};
}

CommandCheck Game::launchCargoliner(const LaunchCargoliner &command) {
  return commit(command.player, [&](GameState &state) {
    const auto check = checkLaunchCargoliner(command);
    if (!check)
      return check;
    auto &station = state.stations[command.station];
    auto quarters = flightQuarters(state, station, command.planet, command.body);
    if (station.station_class == kCargoliner) {
      station.fuel = static_cast<std::uint8_t>(station.fuel - fuelCostAt(station));
    } else if (quarters != 1) {
      quarters = static_cast<std::uint8_t>(quarters / 2); // halved, rounded down, unless 1
    }
    setPlace(
        station,
        static_cast<std::uint8_t>(command.planet),
        static_cast<std::uint8_t>(command.body));
    station.arrival = quarters;
    return CommandCheck{};
  });
}

} // namespace eos::game
