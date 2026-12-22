#include <array>
#include <cstdint>
#include <string>

#include "../GameConstants.hpp"
#include "../opponents/Opponents.hpp"
#include "../queries/Modules.hpp"
#include "Common.hpp"

namespace eos::game {

using namespace commands;
using eos::model::Player;
using eos::state::GameState;

construction::ModulePlan commands::planFor(const GameState &state, std::size_t id) {
  const auto &definition = state.module_definitions[id];
  construction::ModulePlan plan;
  plan.id = static_cast<std::uint8_t>(id);
  if (const auto *row = construction::find_module_role(id)) {
    plan.role = row->role;
    plan.cargo_kind = row->cargo_kind;
    plan.class_group = row->class_group;
    plan.class_mask = row->class_mask;
  }
  plan.life = definition.life;
  plan.galley_gym = definition.galley_gym;
  plan.power = definition.power;
  plan.crew = definition.crew;
  plan.cargo_needed = definition.cargo_needed;
  plan.core_connection_bytes = definition.opaque_2c;
  plan.tiles_opaque = definition.tiles_opaque;
  plan.price = definition.purchase_price;
  return plan;
}

// Recreate each footprint with the construction service itself, so its
// rotation and connection interpretation is shared by new and saved grids.
bool commands::stationFromState(
    const GameState &state,
    const eos::model::Station &saved,
    construction::Station &station) {
  if (saved.owner >= constants::kPlayerCount)
    return false;
  station.station_class = saved.station_class;
  station.complete = saved.complete;
  station.ore = saved.ore_units; // $F28F
  for (std::size_t k = 0; k < eos::model::Station::kCounterCount; ++k)
    station.counters[k] = saved.delivery_counters[k];
  construction::ConstructionService service;
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    const auto id = saved.module_cells[cell];
    if (id >= state.module_definitions.size())
      continue;
    const auto status = saved.state_cells[cell];
    if ((status & 0x0f) > static_cast<int>(construction::Rotation::kThreeQuarter) ||
        (status >> 4U) > static_cast<int>(construction::UseState::kInactive))
      return false;
    auto plan = planFor(state, id);
    plan.price = {};
    construction::Station footprint;
    construction::PlaceModuleCommand command;
    command.row = cell / constants::kStationGridSide;
    command.column = cell % constants::kStationGridSide;
    command.rotation = static_cast<construction::Rotation>(status & 0x0f);
    command.plan = plan;
    const auto result = service.place(footprint, {{}, 0}, command);
    if (!result || footprint.anchors.size() != 1)
      return false;
    auto anchor = footprint.anchors[0];
    anchor.use = static_cast<construction::UseState>(status >> 4U);
    const auto index = station.anchors.size();
    station.anchors.push_back(anchor);
    for (std::size_t j = 0; j < eos::model::Station::kCellCount; ++j) {
      if (!footprint.cells[j].placed)
        continue;
      if (station.cells[j].placed)
        return false;
      station.cells[j] = footprint.cells[j];
      station.cells[j].placed->anchor_index = index;
      station.cells[j].station_byte = saved.module_cells[j];
      station.cells[j].state_byte = saved.state_cells[j];
    }
  }
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    if ((saved.module_cells[cell] != constants::kEmptyGridCell) !=
        static_cast<bool>(station.cells[cell].placed))
      return false;
  }
  return true;
}

namespace {

void stationToState(const construction::Station &station, eos::model::Station &saved) {
  for (std::size_t i = 0; i < eos::model::Station::kCellCount; ++i) {
    saved.module_cells[i] = station.cells[i].station_byte;
    saved.state_cells[i] = station.cells[i].state_byte;
  }
  opponents::recomputeStationClass(saved);
}

bool updateCounts(GameState &state) {
  std::array<std::array<std::uint16_t, constants::kModuleTypeCount>, constants::kPlayerCount>
      counts{}, research{};
  // Counted at the anchor cells: a computer station's grid holds nothing else
  // (kb/notes/opponents.md section 4), so its footprints cannot be rebuilt.
  for (const auto &saved : state.stations) {
    const auto owner = saved.owner;
    if (owner >= constants::kPlayerCount)
      return false;
    for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
      const auto id = saved.module_cells[cell];
      if (id >= state.module_definitions.size())
        continue;
      const auto use = static_cast<construction::UseState>(saved.state_cells[cell] >> 4U);
      if (use == construction::UseState::kInactive)
        continue;
      ++counts[owner][id];
      const auto *row = construction::find_module_role(id);
      if (row != nullptr && row->role == construction::ModuleRole::kCommerce &&
          use == construction::UseState::kResearch)
        ++research[owner][id];
    }
  }
  for (std::size_t p = 0; p < constants::kPlayerCount; ++p) {
    for (std::size_t m = 0; m < constants::kModuleTypeCount; ++m) {
      state.players[p].module_count[m] = counts[p][m];
      // The research table holds the commerce types only; its other indexes alias the
      // ready stock and the last-quarter research table (Player::kResearchCountOffset).
      if (Player::has_commerce_tables(m))
        state.players[p].research_count[m - eos::model::Player::kFirstCommerceType] =
            research[p][m];
    }
  }
  return true;
}

// Runs `change` on the construction grid of the player's station, then stores the grid
// and the module counts.
template <typename Change>
bool editStation(GameState &state, std::size_t player, std::size_t index, Change change) {
  if (!stationOf(state, player, index))
    return false;
  auto &saved = state.stations[index];
  construction::Station station;
  if (!stationFromState(state, saved, station) || !change(station))
    return false;
  stationToState(station, saved);
  return updateCounts(state);
}

} // namespace

std::string stationLabel(const GameState &state, std::size_t stationIndex) {
  const auto &stations = state.stations;
  if (stationIndex >= stations.size())
    return "E ?";
  const auto name = stations[stationIndex].name;
  if (!name.empty())
    return name;
  return "E " + std::to_string(100 + stations[stationIndex].id.value() % 32);
}

bool commands::technologyAvailable(const GameState &state, std::size_t player, std::size_t module) {
  const auto &definition = state.module_definitions[module];
  if (definition.prerequisite_technology == constants::kNoTechnology)
    return true;
  if (definition.prerequisite_technology >= state.technologies.size())
    return false;
  const auto &tech = state.technologies[definition.prerequisite_technology];
  return construction::ConstructionService{}.technology_available(
      tech.level_letter[player],
      tech.level_progress[player],
      definition.prerequisite_letter,
      definition.prerequisite_number);
}

// The refusal texts are op 48's: "Did not " + verb ($6E: 2 activate, 3 deactivate) and the
// lines of table $DE5A for the reason $6D (construction.md section 4: 3 "Need to place
// Command and Logistic Mods", 6-8 "You need more Life/GGym/Pwr modules to activate it",
// 9-11 "You need Life/GGym/Pwr modules in the station"; strings.tsv d1 0A 0E C9).
CommandCheck Game::checkChangeUse(const ChangeUse &action) const {
  if (!isPlayerTurn(action.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, action.player, action.station))
    return refuse(kNoStation);
  construction::Station station;
  if (!stationFromState(state_, state_.stations[action.station], station) ||
      action.cell >= station.cells.size() || !station.cells[action.cell].placed)
    return refuse("No module there"); // port text
  const auto anchor = station.cells[action.cell].placed->anchor_index;
  if (!construction::use_allowed(station.anchors[anchor].definition_id, action.use))
    return refuse("This module has no such use"); // port text
  const bool activate = action.use != construction::UseState::kInactive;
  const std::string verb = activate ? "Did not activate.. " : "Did not deactivate.. ";
  const auto result = construction::ConstructionService{}.set_use_state(
      station, {anchor, action.use, action.allOfType});
  switch (result.error) {
  case construction::ConstructionError::kNone:
    return {};
  case construction::ConstructionError::kInactiveSupport:
    return refuse(verb + "Need to place Command and Logistic Mods");
  case construction::ConstructionError::kInsufficientSupply: {
    const char *field = result.field == construction::SupportField::kPower ? "Pwr"
        : result.field == construction::SupportField::kGalleyGym           ? "GGym"
                                                                           : "Life";
    return refuse(
        verb +
        (activate ? std::string("You need more ") + field + " modules to activate it"
                  : std::string("You need ") + field + " modules in the station"));
  }
  default:
    return refuse(verb.substr(0, verb.size() - 1));
  }
}

// The conditions of placeModule, in its order. All texts are port text.
CommandCheck Game::checkPlaceModule(const PlaceModule &action) const {
  using construction::ConstructionError;
  if (!isPlayerTurn(action.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, action.player, action.station))
    return refuse(kNoStation);
  construction::Station station;
  if (!stationFromState(state_, state_.stations[action.station], station) || action.module >= 40 ||
      static_cast<unsigned>(action.rotation) > 3 || static_cast<unsigned>(action.use) > 2)
    return refuse("This module cannot be placed");
  if (!technologyAvailable(state_, action.player, action.module))
    return refuse("Technology level not reached");
  construction::PlaceModuleCommand command;
  command.row = action.row;
  command.column = action.column;
  command.rotation = action.rotation;
  command.plan = planFor(state_, action.module);
  command.use_ready_stock = action.fromReadyStock;
  const auto &player = state_.players[action.player];
  const auto result = construction::ConstructionService{}.place(
      station, {player.cash, player.ready_stock[action.module]}, command);
  switch (result.error) {
  case ConstructionError::kNone:
    return {};
  case ConstructionError::kOutsideGrid:
    return refuse("It does not fit on the grid");
  case ConstructionError::kOccupied:
    return refuse("Another module is in the way");
  case ConstructionError::kBadConnection:
    return refuse("No docking port meets the station");
  case ConstructionError::kInsufficientCash:
    return refuse(kNotEnoughCash);
  case ConstructionError::kInsufficientStock:
    return refuse(kNoneReady);
  default:
    return refuse("This module cannot be placed");
  }
}

CommandCheck Game::placeModule(const PlaceModule &command) {
  auto done = commit(command.player, [&](GameState &state) {
    return acceptedIf(
        editStation(state, command.player, command.station, [&](construction::Station &station) {
          if (command.module >= 40 || static_cast<unsigned>(command.rotation) > 3 ||
              !technologyAvailable(state, command.player, command.module))
            return false;
          construction::PlaceModuleCommand request;
          request.row = command.row;
          request.column = command.column;
          request.rotation = command.rotation;
          request.plan = planFor(state, command.module);
          request.use_ready_stock = command.fromReadyStock;
          if (static_cast<unsigned>(command.use) > 2)
            return false;
          auto &player = state.players[command.player];
          construction::ConstructionService service;
          const auto result =
              service.place(station, {player.cash, player.ready_stock[command.module]}, request);
          if (!result)
            return false;
          player.cash = result.cash;
          player.ready_stock[command.module] = result.ready_stock;
          // Op 41 places the module Inactive and op 47 ("Use for:") then sets the use the
          // player picks; a refused activation (op 48, "Did not activate..") leaves it
          // placed and Inactive (construction.md R2, R4; scenes-construction.md 47-48).
          // `use` is that pick, made before placing; kInactive is the original's default.
          if (command.use != construction::UseState::kInactive &&
              construction::use_allowed(command.module, command.use))
            (void)service.set_use_state(station, {result.placed_anchor, command.use, false});
          return true;
        }));
  });
  if (!done) {
    // The state is unchanged by the refusal, so the check names its cause.
    if (isPlayerTurn(command.player)) {
      const auto check = checkPlaceModule(command);
      if (!check)
        return check;
    }
    return done;
  }
  // A use the placed module could not take: why a use change of it now would be refused.
  if (command.use != construction::UseState::kInactive &&
      construction::use_allowed(command.module, command.use)) {
    const auto cell = command.row * construction::kGridWidth + command.column;
    const auto placed = queries::placedModule(*this, command.station, cell);
    if (placed && placed->use != command.use) {
      const auto check =
          checkChangeUse({command.player, command.station, cell, command.use, false});
      done.reason = "Placed; " + (check.allowed ? std::string(kRefusedText) : check.reason);
    }
  }
  return done;
}

CommandCheck Game::changeUse(const ChangeUse &command) {
  auto done = commit(command.player, [&](GameState &state) {
    return acceptedIf(
        editStation(state, command.player, command.station, [&](construction::Station &station) {
          if (command.cell >= 144 || static_cast<unsigned>(command.use) > 2 ||
              !station.cells[command.cell].placed)
            return false;
          const auto result = construction::ConstructionService{}.set_use_state(
              station,
              {station.cells[command.cell].placed->anchor_index, command.use, command.allOfType});
          return result && result.changed != 0;
        }));
  });
  if (!done) {
    if (isPlayerTurn(command.player)) {
      const auto check = checkChangeUse(command);
      if (!check)
        done.reason = check.reason;
    }
    done.reason = "Not changed on " + stationLabel(state_, command.station) + ": " + done.reason;
  }
  return done;
}

} // namespace eos::game
