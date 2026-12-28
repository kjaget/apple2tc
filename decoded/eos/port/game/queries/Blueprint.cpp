#include "Blueprint.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>
#include <utility>

#include "../GameConstants.hpp"
#include "../commands/Common.hpp"
#include "Modules.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
namespace {

using construction::ConstructionError;
using construction::ConstructionService;
using construction::UseState;
using eos::model::Megacredits;
using eos::model::Station;
using eos::state::GameState;

constexpr int kSide = static_cast<int>(constants::kStationGridSide);

// Whether the blueprint has it switched on. One without a switch always is.
bool wantsSwitch(const BlueprintModule &module) {
  return module.use != UseState::kInactive && construction::use_kind(module.module) != 0;
}

bool standsThere(const Station &station, const BlueprintModule &module) {
  return station.module_cells[module.cell] == module.module &&
      (station.state_cells[module.cell] & 0x0fU) == static_cast<unsigned>(module.rotation);
}

// How many cells the blueprint is moved, so that its middle is on the cell or as near to it as the
// grid allows: 0 when the grid is too small for it.
int shiftTo(const BlueprintExtent &extent, std::size_t cell) {
  if (extent.rows() > kSide || extent.columns() > kSide)
    return 0;
  const auto along = [](int first, int count, std::size_t middle) {
    return std::clamp(static_cast<int>(middle) - (count - 1) / 2, 0, kSide - count) - first;
  };
  return along(extent.top, extent.rows(), cell / kSide) * kSide +
      along(extent.left, extent.columns(), cell % kSide);
}

// The same, so that it covers as many as it can of its own modules that the station has: 0 when it
// has none of them.
int shiftFor(const Station &station, const Blueprint &blueprint) {
  int top = kSide, left = kSide, foot = 0, right = 0; // how far it can go
  for (const auto &module : blueprint) {
    top = std::min(top, module.cell / kSide);
    foot = std::max(foot, module.cell / kSide);
    left = std::min(left, module.cell % kSide);
    right = std::max(right, module.cell % kSide);
  }
  constexpr int kWays = 2 * kSide - 1;
  std::array<int, static_cast<std::size_t>(kWays) * kWays> covered{};
  int best = 0, shift = 0, way = 0;
  for (const auto &module : blueprint) {
    for (int cell = 0; cell < kSide * kSide; ++cell) {
      auto there = module;
      there.cell = static_cast<std::uint8_t>(cell);
      if (!standsThere(station, there))
        continue;
      const int rows = cell / kSide - module.cell / kSide,
                columns = cell % kSide - module.cell % kSide;
      if (top + rows < 0 || foot + rows >= kSide || left + columns < 0 || right + columns >= kSide)
        continue;
      const int count =
          ++covered[static_cast<std::size_t>((rows + kSide - 1) * kWays + columns + kSide - 1)];
      const int distance = std::abs(rows) + std::abs(columns);
      if (count > best || (count == best && distance < way)) {
        best = count;
        way = distance;
        shift = rows * kSide + columns;
      }
    }
  }
  return shift;
}

// Where the modules come from: the shuttles first, and without that rule they can be bought.
struct Supply {
  std::array<std::uint16_t, constants::kModuleTypeCount> ready{};
  bool onlyReady{};
  Megacredits toPay{};

  bool has(std::size_t module) const {
    return !onlyReady || ready[module] > 0;
  }
  // Returns whether it came by shuttle.
  bool take(std::size_t module, Megacredits price) {
    if (ready[module] > 0) {
      --ready[module];
      return true;
    }
    toPay = toPay.add_held(price);
    return false;
  }
};

// A station on which modules are placed and switched by the game's own rules. Money is not asked
// for: that is counted in Supply.
class Site {
public:
  Site(const GameState &state, Station station)
      : modules_(commands::catalogueOf(state)), station_(std::move(station)) {}

  // Why the module could not be placed, or kNone. It is left as it is placed, switched off.
  [[nodiscard]] ConstructionError place(const BlueprintModule &module) {
    construction::PlaceModuleCommand command;
    command.row = module.cell / constants::kStationGridSide;
    command.column = module.cell % constants::kStationGridSide;
    command.rotation = module.rotation;
    command.module = module.module;
    return ConstructionService{}.place(modules_, station_, {Megacredits::max(), 0}, command).error;
  }

  [[nodiscard]] bool switchOn(const BlueprintModule &module) {
    return static_cast<bool>(
        ConstructionService{}.set_use_state(modules_, station_, {module.cell, module.use, false}));
  }

  // The same at once, or nothing. A module without a switch waits too while there is too little of
  // what it uses, for then no other one could be switched on.
  [[nodiscard]] bool placeSwitched(const BlueprintModule &module) {
    const Station before = station_;
    if (place(module) != ConstructionError::kNone)
      return false;
    if (wantsSwitch(module) ? switchOn(module) : supplied(module.module))
      return true;
    station_ = before;
    return false;
  }

private:
  construction::ModuleCatalogue modules_;
  Station station_;

  bool supplied(std::size_t module) const {
    const auto &plan = modules_[module];
    if (construction::use_kind(module) != 0 ||
        (plan.life >= 0 && plan.galley_gym >= 0 && plan.power >= 0))
      return true;
    const auto grid = construction::stationGrid(modules_, station_);
    const auto total = grid ? construction::support(*grid) : construction::SupportTotal{};
    return total.life >= 0 && total.galley_gym >= 0 && total.power >= 0;
  }
};

// Places the modules of the plan that do not stand there, each as soon as it can be docked, and
// one that cannot be switched on yet after those that it lives on, as far as there are any. The
// commands go into the plan as if for the player's station `index`. Returns those that are left.
std::vector<const BlueprintPlan::Module *> build(
    const GameState &state,
    Site &site,
    Supply &supply,
    std::size_t player,
    std::size_t index,
    BlueprintPlan &plan) {
  std::vector<const BlueprintPlan::Module *> left;
  for (const auto &module : plan.modules) {
    if (module.part != BlueprintPlan::Part::kThere)
      left.push_back(&module);
  }
  // The numbers of the modules are nearly the order that is needed: what gives comes first.
  std::stable_sort(left.begin(), left.end(), [](const auto *a, const auto *b) {
    return a->at.module < b->at.module;
  });
  bool patient = true; // one that cannot be switched on yet waits
  while (!left.empty()) {
    bool any = false;
    for (auto it = left.begin(); it != left.end() && (patient || !any);) {
      const auto &module = (*it)->at;
      if (!supply.has(module.module) ||
          !(patient ? site.placeSwitched(module)
                    : site.place(module) == ConstructionError::kNone)) {
        ++it;
        continue;
      }
      plan.places.push_back(
          {player,
           index,
           module.cell / constants::kStationGridSide,
           module.cell % constants::kStationGridSide,
           module.module,
           module.rotation,
           patient && wantsSwitch(module) ? module.use : UseState::kInactive,
           supply.take(module.module, state.module_definitions[module.module].purchase_price)});
      it = left.erase(it);
      any = true;
    }
    if (!any && !patient)
      break;
    patient = any;
  }
  return left;
}

} // namespace

Blueprint blueprintOf(const Game &game, std::size_t station) {
  Blueprint blueprint;
  const auto &stations = game.state().stations;
  if (station >= stations.size())
    return blueprint;
  const auto &record = stations[station];
  for (std::size_t cell = 0; cell < Station::kCellCount; ++cell) {
    const auto module = record.module_cells[cell];
    const unsigned turns = record.state_cells[cell] & 0x0fU, use = record.state_cells[cell] >> 4U;
    if (module >= constants::kModuleTypeCount || turns > 3)
      continue;
    BlueprintModule one;
    one.module = module;
    one.cell = static_cast<std::uint8_t>(cell);
    one.rotation = static_cast<construction::Rotation>(turns);
    const auto state = static_cast<UseState>(std::min(use, 2U));
    one.use = construction::use_kind(module) == 0  ? UseState::kResearch // which counts as on
        : construction::use_allowed(module, state) ? state
                                                   : UseState::kInactive;
    blueprint.push_back(one);
  }
  return blueprint;
}

CommandCheck checkBlueprint(const Game &game, const Blueprint &blueprint) {
  if (blueprint.empty())
    return commands::refuse("Nothing is built here yet");
  if (blueprint.size() > kBlueprintModules)
    return commands::refuse(
        "A template has " + std::to_string(kBlueprintModules) + " modules at most");
  BlueprintPlan plan;
  for (const auto &module : blueprint)
    plan.modules.push_back({module});
  Site site(game.state(), Station{});
  Supply supply;
  return build(game.state(), site, supply, 0, 0, plan).empty()
      ? CommandCheck{}
      : commands::refuse("Its modules are not all docked to each other");
}

BlueprintExtent extentOf(const Game &game, const Blueprint &blueprint) {
  BlueprintExtent extent;
  const auto cover = [&](int row, int column) {
    if (extent.rows() == 0)
      extent = {row, row, column, column};
    extent.top = std::min(extent.top, row);
    extent.foot = std::max(extent.foot, row);
    extent.left = std::min(extent.left, column);
    extent.right = std::max(extent.right, column);
  };
  for (const auto &module : blueprint) {
    const int row = module.cell / kSide, column = module.cell % kSide;
    cover(row, column);
    for (const auto &part : moduleFootprint(game, module.module, module.rotation))
      cover(row + part.row, column + part.column);
  }
  return extent;
}

BlueprintTotals blueprintTotals(const Game &game, std::size_t player, const Blueprint &blueprint) {
  BlueprintTotals totals;
  const auto &state = game.state();
  if (player >= state.players.size())
    return totals;
  auto ready = state.players[player].ready_stock;
  for (const auto &module : blueprint) {
    const auto &definition = state.module_definitions[module.module];
    totals.price = totals.price.add_held(definition.purchase_price);
    totals.tons += definition.mass;
    if (ready[module.module] > 0) {
      --ready[module.module];
      ++totals.ready;
    }
    if (!totals.locked && !moduleAvailable(game, player, module.module))
      totals.locked = module.module;
    if (module.use == UseState::kInactive)
      continue;
    totals.opCost = totals.opCost.add_held(definition.operating_cost);
    totals.crew += definition.crew;
    totals.life += definition.life;
    totals.galleyGym += definition.galley_gym;
    totals.power += definition.power;
  }
  return totals;
}

BlueprintPlan planBlueprint(
    const Game &game,
    std::size_t player,
    std::size_t station,
    const Blueprint &blueprint,
    std::optional<std::size_t> cell) {
  using Part = BlueprintPlan::Part;
  BlueprintPlan plan;
  const auto refused = [&](CommandCheck why) {
    plan.check = std::move(why);
    plan.places.clear();
    plan.switches.clear();
    return plan;
  };
  const auto &state = game.state();
  if (player >= state.players.size() || !commands::stationOf(state, player, station))
    return refused(commands::refuse(commands::kNoStation));
  const auto &record = state.stations[station];
  const int shift = cell ? shiftTo(extentOf(game, blueprint), *cell) : shiftFor(record, blueprint);
  Supply supply;
  supply.ready = state.players[player].ready_stock;
  supply.onlyReady = state.play.shuttles;
  Supply all = supply; // to know what it costs also when it is refused
  for (auto module : blueprint) {
    module.cell = static_cast<std::uint8_t>(module.cell + shift);
    const bool there = standsThere(record, module);
    plan.modules.push_back({module, there ? Part::kThere : Part::kPlaced});
    plan.there += there ? 1 : 0;
    if (!there && all.has(module.module))
      (void)all.take(module.module, state.module_definitions[module.module].purchase_price);
  }
  plan.toPay = all.toPay;
  if (const auto site = commands::buildSite(record); !site)
    return refused(site);
  for (const auto &module : plan.modules) {
    if (module.part == Part::kThere ||
        commands::technologyAvailable(state, player, module.at.module))
      continue;
    plan.locked = module.at.module;
    return refused(commands::refuse(commands::kTechnologyMissing));
  }

  Site site(state, record);
  const auto left = build(state, site, supply, player, station, plan);
  const bool more = std::any_of(
      left.begin(), left.end(), [&](const auto *module) { return !supply.has(module->at.module); });
  for (const auto *module : left) { // it waits only when nothing but time is missing
    Site trial = site;
    const auto error = trial.place(module->at);
    if (error != ConstructionError::kNone &&
        !(more && error == ConstructionError::kBadConnection)) {
      plan.elsewhere = true;
      return refused(commands::placeRefusal(error));
    }
    plan.modules[static_cast<std::size_t>(module - plan.modules.data())].part = Part::kWaiting;
  }
  plan.placed = plan.places.size();
  plan.waiting = left.size();

  // What could not be switched on when it was placed, and what stood there switched off.
  std::vector<BlueprintModule> off;
  for (const auto &module : plan.modules) {
    if (module.part == Part::kWaiting || !wantsSwitch(module.at))
      continue;
    const bool placedOff =
        std::any_of(plan.places.begin(), plan.places.end(), [&](const PlaceModule &place) {
          return place.row * constants::kStationGridSide + place.column == module.at.cell &&
              place.use == UseState::kInactive;
        });
    const bool stoodOff = module.part == Part::kThere &&
        record.state_cells[module.at.cell] >> 4U == static_cast<unsigned>(UseState::kInactive);
    if (placedOff || stoodOff)
      off.push_back(module.at);
  }
  for (bool any = true; any;) {
    any = false;
    for (auto it = off.begin(); it != off.end();) {
      if (!site.switchOn(*it)) {
        ++it;
        continue;
      }
      plan.switches.push_back({player, station, it->cell, it->use, false});
      it = off.erase(it);
      any = true;
    }
  }
  plan.off = off.size();

  if (plan.places.empty() && plan.switches.empty()) {
    const bool ready = std::any_of(left.begin(), left.end(), [&](const auto *module) {
      return supply.has(module->at.module);
    });
    return refused(commands::refuse(
        ready               ? "What is ready has nothing to dock to yet"
            : !left.empty() ? commands::kNoneReady
                            : "All its modules are here already"));
  }
  const auto cash = state.players[player].cash;
  if (plan.toPay > cash)
    return refused(
        commands::refuse("Costs " + plan.toPay.format() + ", you have " + cash.format()));
  // The rest, such as whose turn it is, is the same for all of them.
  const auto first = plan.places.empty() ? game.checkChangeUse(plan.switches.front())
                                         : game.checkPlaceModule(plan.places.front());
  return first ? plan : refused(first);
}

} // namespace eos::game::queries
