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

namespace {

construction::ModulePlan planFor(const GameState &state, std::size_t id) {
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
  plan.core_connection_bytes = definition.connections;
  plan.tiles = definition.tiles;
  plan.price = definition.purchase_price;
  return plan;
}

} // namespace

construction::ModuleCatalogue commands::catalogueOf(const GameState &state) {
  construction::ModuleCatalogue catalogue;
  for (std::size_t id = 0; id < catalogue.size(); ++id)
    catalogue[id] = planFor(state, id);
  return catalogue;
}

namespace {

constexpr std::uint8_t kCargolinerClass = 7;
constexpr std::uint8_t kHospitalClass = 8;
constexpr std::size_t kHospitalModule = 27;

} // namespace

// A Free Form or modular station at rest in Low Earth (stations-advanced.md, "Tools-menu station
// rows" and S8). Texts are port text.
CommandCheck commands::buildSite(const eos::model::Station &station) {
  if (station.arrival != 0)
    return refuse(kInFlight);
  if (station.station_class == kCargolinerClass)
    return refuse("No modules can be placed on a Cargoliner");
  if (construction::built_from_cargo(station.station_class))
    return refuse(kTakesCargoOnly);
  if (!newStationLocationAllowed(eos::model::raw(station.planet), station.location))
    return refuse("Only stations in Low Earth Orbit can be built up");
  return {};
}

// All texts are port text.
CommandCheck commands::placeRefusal(construction::ConstructionError error) {
  using construction::ConstructionError;
  switch (error) {
  case ConstructionError::kNone:
    return {};
  case ConstructionError::kOutsideGrid:
    return refuse("Does not fit on the grid");
  case ConstructionError::kOccupied:
    return refuse("Another module is in the way");
  case ConstructionError::kBadConnection:
    return refuse("No docking port meets the station");
  case ConstructionError::kInsufficientCash:
    return refuse(kNotEnoughCash);
  case ConstructionError::kInsufficientStock:
    return refuse(kNoneReady);
  default:
    return refuse(kCannotBePlaced);
  }
}

namespace {

// Whether the use of the station's modules may change: no grid cell can be selected in
// flight (stations-advanced.md S8).
CommandCheck useSite(const eos::model::Station &station) {
  return station.arrival != 0 ? refuse(kInFlight) : CommandCheck{};
}

} // namespace

bool commands::countModules(GameState &state) {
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
    // A completed Space Hospital is 24 Hospital modules, 12 of them in research
    // (op 49 `$E30D-$E336`, construction.md R7).
    if (saved.station_class == kHospitalClass && saved.complete) {
      counts[owner][kHospitalModule] += 24;
      research[owner][kHospitalModule] += 12;
    }
  }
  for (std::size_t p = 0; p < constants::kPlayerCount; ++p) {
    for (std::size_t m = 0; m < constants::kModuleTypeCount; ++m) {
      state.players[p].module_count[m] = counts[p][m];
      // The research table holds the commerce types only.
      if (Player::has_commerce_tables(m))
        state.players[p].research_count[m - eos::model::Player::kFirstCommerceType] =
            research[p][m];
    }
  }
  return true;
}

bool commands::gridChanged(GameState &state, eos::model::Station &station) {
  opponents::recomputeStationClass(station);
  return countModules(state);
}

namespace {

// Runs `change` on the player's station, then sets the station's class and the module
// counts.
template <typename Change>
bool editStation(GameState &state, std::size_t player, std::size_t index, Change change) {
  if (!stationOf(state, player, index))
    return false;
  auto &station = state.stations[index];
  const auto modules = catalogueOf(state);
  if (!construction::stationGrid(modules, station) || !change(modules, station))
    return false;
  return gridChanged(state, station);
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
// 9-11 "You need Life/GGym/Pwr modules in the station"; strings.tsv d1 0A 0E C9). The port
// spells the abbreviations out (user, 2026-12-22).
CommandCheck Game::checkChangeUse(const ChangeUse &action) const {
  if (!isPlayerTurn(action.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, action.player, action.station))
    return refuse(kNoStation);
  if (const auto site = useSite(state_.stations[action.station]); !site)
    return site;
  const auto modules = catalogueOf(state_);
  auto station = state_.stations[action.station];
  const auto grid = construction::stationGrid(modules, station);
  if (!grid || action.cell >= grid->cells.size() || !grid->cells[action.cell])
    return refuse("No module there"); // port text
  const auto anchor = grid->cells[action.cell]->anchor_index;
  if (!construction::use_allowed(grid->anchors[anchor].definition_id, action.use))
    return refuse("This module has no such use"); // port text
  const bool activate = action.use != construction::UseState::kInactive;
  const std::string verb = activate ? "Did not activate.. " : "Did not deactivate.. ";
  const auto result = construction::ConstructionService{}.set_use_state(
      modules, station, {action.cell, action.use, action.allOfType});
  switch (result.error) {
  case construction::ConstructionError::kNone:
    return {};
  case construction::ConstructionError::kInactiveSupport:
    return refuse(verb + "Need to place Command and Logistics modules");
  case construction::ConstructionError::kInsufficientSupply: {
    const char *field = result.field == construction::SupportField::kPower ? "Power"
        : result.field == construction::SupportField::kGalleyGym           ? "Galley & Gym"
                                                                           : "Life Support";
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
  if (!isPlayerTurn(action.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, action.player, action.station))
    return refuse(kNoStation);
  const auto modules = catalogueOf(state_);
  auto station = state_.stations[action.station];
  if (const auto site = buildSite(station); !site)
    return site;
  if (!construction::stationGrid(modules, station) || action.module >= 40 ||
      static_cast<unsigned>(action.rotation) > 3 || static_cast<unsigned>(action.use) > 2)
    return refuse(kCannotBePlaced);
  if (!technologyAvailable(state_, action.player, action.module))
    return refuse(kTechnologyMissing);
  construction::PlaceModuleCommand command;
  command.row = action.row;
  command.column = action.column;
  command.rotation = action.rotation;
  command.module = static_cast<std::uint8_t>(action.module);
  // With Shuttles on a module comes by shuttle only: it is never bought on the spot.
  command.use_ready_stock = action.fromReadyStock || state_.play.shuttles;
  const auto &player = state_.players[action.player];
  const auto result = construction::ConstructionService{}.place(
      modules, station, {player.cash, player.ready_stock[action.module]}, command);
  return placeRefusal(result.error);
}

CommandCheck Game::placeModule(const PlaceModule &command) {
  auto done = commit(command.player, [&](GameState &state) {
    return acceptedIf(editStation(
        state, command.player, command.station, [&](const auto &modules, auto &station) {
          if (!buildSite(station) || command.module >= 40 ||
              static_cast<unsigned>(command.rotation) > 3 ||
              !technologyAvailable(state, command.player, command.module))
            return false;
          construction::PlaceModuleCommand request;
          request.row = command.row;
          request.column = command.column;
          request.rotation = command.rotation;
          request.module = static_cast<std::uint8_t>(command.module);
          request.use_ready_stock = command.fromReadyStock || state.play.shuttles;
          if (static_cast<unsigned>(command.use) > 2)
            return false;
          auto &player = state.players[command.player];
          construction::ConstructionService service;
          const auto result = service.place(
              modules, station, {player.cash, player.ready_stock[command.module]}, request);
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
            (void)service.set_use_state(modules, station, {result.placed_cell, command.use, false});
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
    return acceptedIf(editStation(
        state, command.player, command.station, [&](const auto &modules, auto &station) {
          if (!useSite(station) || command.cell >= 144 || static_cast<unsigned>(command.use) > 2)
            return false;
          const auto result = construction::ConstructionService{}.set_use_state(
              modules, station, {command.cell, command.use, command.allOfType});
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
