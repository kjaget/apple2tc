// The plan of a station template (game/queries/Blueprint.hpp): what it says of a station is what
// the game then does. The stations of the demo games are built again from their own blueprints, for
// the exact price, at every place of the grid, from shuttles as they arrive, and over a part that
// stands there already; and random ones, whole and damaged, are carried out command by command.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Blueprint.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/Stations.hpp"
#include "../state/State.hpp"
#include "Require.hpp"
#include "demo/DemoGame.hpp"

namespace {

namespace q = eos::game::queries;
using namespace eos::game;
using construction::Rotation;
using construction::UseState;
using eos::checks::Demo;
using eos::model::Megacredits;
using eos::state::GameState;
using Part = q::BlueprintPlan::Part;

constexpr std::size_t kOwn = 0;
constexpr std::uint32_t kMuch = 5000000; // ticks

// A game that can be changed as it would be saved, and played on.
struct Table {
  Controller controller;

  explicit Table(Demo demo) {
    EOS_REQUIRE(static_cast<bool>(controller.load(eos::checks::demoGame(demo).save().blob)));
  }
  const Game &game() const {
    return controller.game();
  }
  template <typename Change>
  void edit(Change change) {
    GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
    change(state);
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
  }
  std::uint32_t cash() const {
    return game().state().players[kOwn].cash.ticks();
  }
  std::size_t ready(std::size_t module) const {
    return game().state().players[kOwn].ready_stock[module];
  }
};

Megacredits money(std::uint32_t ticks) {
  return Megacredits::from_ticks_unchecked(ticks);
}

// Every technology is reached.
void openAll(GameState &state) {
  for (auto &technology : state.technologies) {
    technology.level_letter[kOwn] = 'E';
    technology.level_progress[kOwn] = 99;
  }
}

// An empty station in Low Earth Orbit in the place of this one, nothing ready, every technology,
// and so much money.
void clear(GameState &state, std::size_t station, bool shuttles, std::uint32_t ticks) {
  const auto &old = state.stations[station];
  state.stations[station] = makeStationRecord(
      old.owner, old.id.value() % constants::kStationSlotsPerPlayer, 2, 0, old.start_quarter);
  state.play.shuttles = shuttles;
  auto &player = state.players[kOwn];
  player.ready_stock = {};
  player.cash = money(ticks);
  openAll(state);
}

// Each command is accepted, and none leaves a module switched off that it wants to switch on.
void carryOut(Table &table, const q::BlueprintPlan &plan) {
  EOS_REQUIRE(plan.check && (!plan.places.empty() || !plan.switches.empty()));
  const auto send = [&](const Command &command) {
    const auto check = table.controller.process(command);
    if (!check || !check.reason.empty())
      std::cerr << "refused: " << check.reason << '\n';
    EOS_REQUIRE(check && check.reason.empty());
  };
  for (const auto &command : plan.places)
    send(command);
  for (const auto &command : plan.switches)
    send(command);
}

q::Blueprint moved(q::Blueprint blueprint, int cells) {
  for (auto &module : blueprint)
    module.cell = static_cast<std::uint8_t>(module.cell + cells);
  return blueprint;
}

bool same(const q::BlueprintModule &a, const q::BlueprintModule &b, bool use = true) {
  return a.module == b.module && a.cell == b.cell && a.rotation == b.rotation &&
      (!use || a.use == b.use);
}

// Whether just these modules stand on the station, as they are switched.
bool stands(const Table &table, std::size_t station, const q::Blueprint &blueprint) {
  const auto there = q::blueprintOf(table.game(), station);
  return std::equal(
      there.begin(),
      there.end(),
      blueprint.begin(),
      blueprint.end(),
      [](const auto &a, const auto &b) { return same(a, b); });
}

std::uint32_t priceOf(const Table &table, const q::Blueprint &blueprint) {
  const auto modules = q::catalogue(table.game(), kOwn);
  std::uint32_t ticks = 0;
  for (const auto &module : blueprint)
    ticks += modules[module.module].price.ticks();
  return ticks;
}

bool refusedFor(const q::BlueprintPlan &plan, const std::string &reason) {
  if (plan.check.reason != reason)
    std::cerr << "refused: " << plan.check.reason << "\n not: " << reason << '\n';
  const bool forThePlace = reason == "Another module is in the way" ||
      reason == "No docking port meets the station" || reason == "Does not fit on the grid";
  return !plan.check && plan.check.reason == reason && plan.elsewhere == forThePlace &&
      plan.places.empty() && plan.switches.empty();
}

struct Sample {
  std::size_t station;
  q::Blueprint blueprint;
};
// The stations of the player that are built from modules.
std::vector<Sample> samples(const Table &table) {
  std::vector<Sample> list;
  for (const auto &info : q::stations(table.game(), kOwn)) {
    auto blueprint = q::blueprintOf(table.game(), info.index);
    if (!blueprint.empty())
      list.push_back({info.index, std::move(blueprint)});
  }
  EOS_REQUIRE(!list.empty());
  return list;
}

// A blueprint tells what the station has, and on an empty one it builds the same again for the sum
// of the prices. One tick less, and nothing is placed at all.
void checkAgain(Demo demo) {
  Table table(demo);
  for (const auto &[station, blueprint] : samples(table)) {
    const auto infoOf = [&, at = station](const Table &of) {
      const auto list = q::stations(of.game(), kOwn);
      const auto found =
          std::find_if(list.begin(), list.end(), [&](const auto &one) { return one.index == at; });
      EOS_REQUIRE(found != list.end());
      return *found;
    };
    const auto before = infoOf(table);
    EOS_REQUIRE(q::checkBlueprint(table.game(), blueprint));
    const auto totals = q::blueprintTotals(table.game(), kOwn, blueprint);
    const std::uint32_t price = priceOf(table, blueprint);
    EOS_REQUIRE(price > 0 && totals.price.ticks() == price);
    EOS_REQUIRE(totals.crew == before.crew && totals.life == before.life.have - before.life.use);
    EOS_REQUIRE(totals.galleyGym == before.galleyGym.have - before.galleyGym.use);
    EOS_REQUIRE(totals.power == before.power.have - before.power.use);
    for (const std::uint32_t have : {price - 1, price, price + 777}) {
      Table fresh = table;
      fresh.edit([&, at = station](GameState &state) { clear(state, at, false, have); });
      const auto plan = q::planBlueprint(fresh.game(), kOwn, station, blueprint);
      EOS_REQUIRE(plan.toPay.ticks() == price && plan.modules.size() == blueprint.size());
      if (have < price) {
        EOS_REQUIRE(refusedFor(
            plan, "Costs " + money(price).format() + ", you have " + money(have).format()));
        continue;
      }
      EOS_REQUIRE(plan.placed == blueprint.size() && plan.places.size() == blueprint.size());
      EOS_REQUIRE(plan.there == 0 && plan.waiting == 0 && plan.off == 0 && !plan.locked);
      carryOut(fresh, plan);
      EOS_REQUIRE(stands(fresh, station, blueprint) && fresh.cash() == have - price);
      const auto after = infoOf(fresh);
      EOS_REQUIRE(after.crew == before.crew && after.life.have == before.life.have);
      EOS_REQUIRE(after.life.use == before.life.use && after.power.use == before.power.use);
      // Once more there is nothing to do.
      const auto again = q::planBlueprint(fresh.game(), kOwn, station, blueprint);
      EOS_REQUIRE(refusedFor(again, "All its modules are here already"));
      EOS_REQUIRE(again.there == blueprint.size() && again.toPay.ticks() == 0);
    }
  }
}

// The rows and columns that a blueprint covers, by the footprints of its modules.
struct Area {
  int top{12}, foot{-1}, left{12}, right{-1};
};
Area areaOf(const Table &table, const q::Blueprint &blueprint) {
  Area area;
  for (const auto &module : blueprint) {
    for (const auto &part : q::moduleFootprint(table.game(), module.module, module.rotation)) {
      const int row = module.cell / 12 + part.row, column = module.cell % 12 + part.column;
      area.top = std::min(area.top, row);
      area.foot = std::max(area.foot, row);
      area.left = std::min(area.left, column);
      area.right = std::max(area.right, column);
    }
  }
  return area;
}

// With its middle on a place of the grid: all of it is on the grid, its modules as they are to each
// other, and nowhere else would its middle be nearer. Every place that it can have can be chosen.
void checkPlaces() {
  const Table table(Demo::kFull);
  for (const auto &[station, blueprint] : samples(table)) {
    Table empty = table;
    empty.edit([at = station](GameState &state) { clear(state, at, false, kMuch); });
    const Area area = areaOf(table, blueprint);
    const auto extent = q::extentOf(table.game(), blueprint);
    EOS_REQUIRE(extent.top == area.top && extent.foot == area.foot);
    EOS_REQUIRE(extent.left == area.left && extent.right == area.right);
    const auto nearest = [](int first, int last, int moved, int middle) {
      const auto far = [&](int by) { return std::abs(first + last + 2 * (by - middle)); };
      for (int by = -first; last + by < 12; ++by) {
        if (far(by) < far(moved))
          return false;
      }
      return first + moved >= 0 && last + moved < 12;
    };
    std::set<int> places;
    for (int cell = 0; cell < 144; ++cell) {
      const auto plan =
          q::planBlueprint(empty.game(), kOwn, station, blueprint, static_cast<std::size_t>(cell));
      EOS_REQUIRE(plan.check && !plan.elsewhere && plan.placed == blueprint.size());
      const int from = blueprint.front().cell, to = plan.modules.front().at.cell;
      EOS_REQUIRE(nearest(area.top, area.foot, to / 12 - from / 12, cell / 12));
      EOS_REQUIRE(nearest(area.left, area.right, to % 12 - from % 12, cell % 12));
      const auto want = moved(blueprint, to - from);
      for (std::size_t i = 0; i < want.size(); ++i)
        EOS_REQUIRE(same(plan.modules[i].at, want[i]));
      if (places.insert(to - from).second && places.size() % 4 == 1) {
        Table fresh = empty;
        carryOut(fresh, plan);
        EOS_REQUIRE(stands(fresh, station, want));
      }
    }
    EOS_REQUIRE(
        places.size() ==
        static_cast<std::size_t>((12 - area.foot + area.top) * (12 - area.right + area.left)));
  }
}

// Without Shuttles what is ready is placed first and the others are bought.
void checkReady(std::mt19937 &random) {
  Table table(Demo::kFull);
  for (const auto &[station, blueprint] : samples(table)) {
    for (int round = 0; round < 6; ++round) {
      std::map<std::size_t, std::size_t> needed, stock;
      std::uint32_t price = priceOf(table, blueprint);
      const auto modules = q::catalogue(table.game(), kOwn);
      for (const auto &module : blueprint)
        ++needed[module.module];
      for (const auto &[module, count] : needed) {
        stock[module] = random() % (count + 2);
        price -= modules[module].price.ticks() *
            static_cast<std::uint32_t>(std::min(count, stock[module]));
      }
      Table fresh = table;
      fresh.edit([&, at = station](GameState &state) {
        clear(state, at, false, price);
        for (const auto &[module, count] : stock)
          state.players[kOwn].ready_stock[module] = static_cast<std::uint16_t>(count);
      });
      std::size_t used = 0;
      for (const auto &[module, count] : needed)
        used += std::min(count, stock[module]);
      EOS_REQUIRE(q::blueprintTotals(fresh.game(), kOwn, blueprint).ready == used);
      const auto plan = q::planBlueprint(fresh.game(), kOwn, station, blueprint);
      EOS_REQUIRE(plan.toPay.ticks() == price && plan.placed == blueprint.size());
      carryOut(fresh, plan);
      EOS_REQUIRE(stands(fresh, station, blueprint) && fresh.cash() == 0);
      for (const auto &[module, count] : needed)
        EOS_REQUIRE(fresh.ready(module) == stock[module] - std::min(count, stock[module]));
    }
  }
}

// With Shuttles the modules come a few at a time. Those that can be docked are placed for nothing,
// for they were paid when they were loaded, and in the end the whole station stands.
void checkShuttles(std::mt19937 &random) {
  Table table(Demo::kFull);
  std::size_t inParts = 0, undocked = 0;
  for (const auto &[station, blueprint] : samples(table)) {
    for (int round = 0; round < 4; ++round) {
      Table fresh = table;
      fresh.edit([&, at = station](GameState &state) { clear(state, at, true, 0); });
      EOS_REQUIRE(refusedFor(
          q::planBlueprint(fresh.game(), kOwn, station, blueprint), "None ready on shuttles"));
      std::vector<std::size_t> coming;
      for (const auto &module : blueprint)
        coming.push_back(module.module);
      std::shuffle(coming.begin(), coming.end(), random);
      std::size_t standing = 0;
      while (!coming.empty()) {
        const std::size_t count = std::min<std::size_t>(coming.size(), 1 + random() % 5);
        fresh.edit([&](GameState &state) {
          for (std::size_t i = 0; i < count; ++i)
            ++state.players[kOwn].ready_stock[coming[coming.size() - 1 - i]];
        });
        coming.resize(coming.size() - count);
        const auto plan = q::planBlueprint(fresh.game(), kOwn, station, blueprint);
        EOS_REQUIRE(plan.toPay.ticks() == 0 && plan.there == standing);
        EOS_REQUIRE(plan.there + plan.placed + plan.waiting == blueprint.size());
        if (plan.places.empty()) {
          ++undocked;
          EOS_REQUIRE(refusedFor(plan, "What is ready has nothing to dock to yet"));
          continue;
        }
        inParts += plan.waiting != 0 ? 1 : 0;
        carryOut(fresh, plan);
        standing += plan.placed;
        const auto there = q::blueprintOf(fresh.game(), station);
        EOS_REQUIRE(there.size() == standing);
        for (const auto &module : there)
          EOS_REQUIRE(std::any_of(blueprint.begin(), blueprint.end(), [&](const auto &one) {
            return same(one, module, false);
          }));
      }
      EOS_REQUIRE(stands(fresh, station, blueprint) && fresh.cash() == 0);
    }
  }
  EOS_REQUIRE(inParts > 10 && undocked > 3);
}

// Over a part of it that stands somewhere else on the grid it goes there; what stands is neither
// placed nor paid again, and is switched on when it was off.
void checkMoved(std::mt19937 &random) {
  Table table(Demo::kFull);
  std::size_t elsewhere = 0, switched = 0;
  for (const auto &[station, blueprint] : samples(table)) {
    const auto [top, foot, left, right] = areaOf(table, blueprint);
    for (int rows = -top; foot + rows < 12; ++rows) {
      for (int columns = -left; right + columns < 12; ++columns) {
        const int shift = 12 * rows + columns;
        const auto want = moved(blueprint, shift);
        Table fresh = table;
        fresh.edit([&, at = station](GameState &state) { clear(state, at, false, kMuch); });
        // The Command module, which is there only once, and some of those docked to it.
        const auto whole = q::planBlueprint(fresh.game(), kOwn, station, want);
        const auto command =
            std::find_if(want.begin(), want.end(), [](const auto &one) { return one.module == 0; });
        EOS_REQUIRE(whole.check && command != want.end());
        std::size_t standing = 0;
        std::vector<PlaceModule> wish = whole.places;
        std::stable_partition(
            wish.begin(), wish.end(), [](const auto &one) { return one.module == 0; });
        const std::size_t few = 1 + random() % (blueprint.size() - 1);
        for (auto place : wish) {
          place.use = random() % 3 != 0 ? place.use : UseState::kInactive;
          if (standing < few && fresh.controller.process(place))
            ++standing;
        }
        const std::uint32_t cash = fresh.cash();
        const auto plan = q::planBlueprint(fresh.game(), kOwn, station, blueprint);
        EOS_REQUIRE(plan.check && plan.there == standing);
        EOS_REQUIRE(plan.placed == blueprint.size() - standing && plan.off == 0);
        EOS_REQUIRE(kMuch - cash + plan.toPay.ticks() == priceOf(table, blueprint));
        // The same with its middle on the right place.
        const auto by = q::planBlueprint(
            fresh.game(),
            kOwn,
            station,
            blueprint,
            static_cast<std::size_t>(12 * ((top + foot) / 2) + (left + right) / 2 + shift));
        EOS_REQUIRE(by.check && by.there == standing && by.toPay == plan.toPay);
        elsewhere += shift != 0 ? 1 : 0;
        switched += plan.switches.size();
        carryOut(fresh, plan);
        EOS_REQUIRE(stands(fresh, station, want));
      }
    }
  }
  EOS_REQUIRE(elsewhere > 5 && switched > 5);
}

// The game's own reasons why a station cannot be built up, and what is in the way.
void checkRefusals() {
  Table table(Demo::kFull);
  const auto [station, blueprint] = samples(table).front();
  const auto after = [&, at = station](auto change) {
    Table fresh = table;
    fresh.edit([&](GameState &state) {
      clear(state, at, false, kMuch);
      change(state, state.stations[at]);
    });
    return fresh;
  };
  const auto plan = [&, &blueprint = blueprint, at = station](const Table &fresh) {
    return q::planBlueprint(fresh.game(), kOwn, at, blueprint);
  };
  EOS_REQUIRE(plan(after([](GameState &, auto &) {})).check);
  // What a single module is told at this place.
  const auto single = [&, at = station](const Table &fresh, std::size_t module, std::size_t cell) {
    return fresh.game()
        .checkPlaceModule({kOwn, at, cell / 12, cell % 12, module, Rotation::kZero})
        .reason;
  };
  const auto asSingle = [&](const Table &fresh) {
    const std::string reason = single(fresh, 0, 64);
    return !reason.empty() && refusedFor(plan(fresh), reason);
  };
  EOS_REQUIRE(asSingle(after([](GameState &, auto &site) { site.location = 3; })));
  EOS_REQUIRE(
      asSingle(after([](GameState &, auto &site) { site.planet = eos::model::PlanetId::kMars; })));
  EOS_REQUIRE(asSingle(after([](GameState &, auto &site) { site.arrival = 2; })));
  EOS_REQUIRE(asSingle(after([](GameState &, auto &site) { site.station_class = 7; })));
  EOS_REQUIRE(asSingle(after([](GameState &, auto &site) { site.station_class = 10; })));
  Table ended(Demo::kWon); // nobody moves any more
  ended.edit([at = station](GameState &state) { clear(state, at, false, kMuch); });
  EOS_REQUIRE(asSingle(ended));
  const Table empty = after([](GameState &, auto &) {});
  const auto &all = empty.game().state().stations;
  const auto other =
      std::find_if(all.begin(), all.end(), [](const auto &site) { return site.owner != kOwn; });
  EOS_REQUIRE(other != all.end());
  const auto theirs = static_cast<std::size_t>(other - all.begin());
  EOS_REQUIRE(refusedFor(
      q::planBlueprint(empty.game(), kOwn, theirs, blueprint),
      empty.game().checkPlaceModule({kOwn, theirs, 5, 5, 0, Rotation::kZero}).reason));
  const std::size_t none = all.size();
  EOS_REQUIRE(!q::planBlueprint(empty.game(), kOwn, none, blueprint).check);
  EOS_REQUIRE(!q::planBlueprint(empty.game(), 9, station, blueprint).check);

  // Something else is in the way, or what stands there is not near it.
  const auto with = [&, at = station](std::size_t module, std::size_t cell) {
    Table fresh = after([](GameState &, auto &) {});
    EOS_REQUIRE(fresh.controller.process(
        PlaceModule{kOwn, at, cell / 12, cell % 12, module, Rotation::kZero}));
    return fresh;
  };
  EOS_REQUIRE(refusedFor(plan(with(26, 64)), "Another module is in the way"));
  EOS_REQUIRE(refusedFor(plan(with(7, 143)), "No docking port meets the station"));
}

// Every technology that a module of a station needs, each one alone a step too low. A module that
// stands there already does not need it any more.
void checkTechnologies() {
  const Table table(Demo::kFull);
  std::size_t needs = 0;
  for (const auto &[station, blueprint] : samples(table)) {
    Table empty = table;
    empty.edit([at = station](GameState &state) { clear(state, at, false, kMuch); });
    Table built = empty;
    carryOut(built, q::planBlueprint(built.game(), kOwn, station, blueprint));
    for (const auto &info : q::catalogue(empty.game(), kOwn)) {
      const bool has = std::any_of(blueprint.begin(), blueprint.end(), [&](const auto &module) {
        return module.module == info.id;
      });
      if (!has || !info.need)
        continue;
      ++needs;
      const auto lower = [&](GameState &state) {
        auto &technology = state.technologies[info.need->activity];
        const std::uint8_t number = info.need->number;
        technology.level_letter[kOwn] =
            static_cast<std::uint8_t>(number != 0 ? info.need->letter : info.need->letter - 1);
        technology.level_progress[kOwn] = static_cast<std::uint8_t>(number != 0 ? number - 1 : 99);
      };
      Table low = empty;
      low.edit(lower);
      const auto plan = q::planBlueprint(low.game(), kOwn, station, blueprint);
      EOS_REQUIRE(refusedFor(plan, "Technology level not reached") && plan.locked);
      EOS_REQUIRE(plan.toPay.ticks() == priceOf(low, blueprint));
      EOS_REQUIRE(!q::moduleAvailable(low.game(), kOwn, *plan.locked));
      EOS_REQUIRE(q::blueprintTotals(low.game(), kOwn, blueprint).locked == plan.locked);
      Table there = built;
      there.edit(lower);
      EOS_REQUIRE(refusedFor(
          q::planBlueprint(there.game(), kOwn, station, blueprint),
          "All its modules are here already"));
    }
  }
  EOS_REQUIRE(needs > 10);
}

// What can be kept as a template, and input that no station can have.
void checkOdd() {
  Table table(Demo::kFull);
  const auto [station, blueprint] = samples(table).front();
  const auto reason = [&](const q::Blueprint &odd) {
    return q::checkBlueprint(table.game(), odd).reason;
  };
  EOS_REQUIRE(reason({}) == "Nothing is built here yet");
  EOS_REQUIRE(q::blueprintOf(table.game(), 999).empty());
  EOS_REQUIRE(
      reason(q::Blueprint(q::kBlueprintModules + 1)) == "A template has 100 modules at most");
  const char *kLoose = "Its modules are not all docked to each other";
  auto twice = blueprint;
  twice.push_back(blueprint.back());
  EOS_REQUIRE(reason(twice) == kLoose);
  auto outside = blueprint;
  outside.back().cell = 143; // two cells wide, to the right
  outside.back().rotation = Rotation::kZero;
  EOS_REQUIRE(reason(outside) == kLoose);
  // Without one module: whole when it was at an end, and else in two parts.
  std::size_t whole = 0, loose = 0;
  for (std::size_t i = 0; i < blueprint.size(); ++i) {
    auto less = blueprint;
    less.erase(less.begin() + static_cast<std::ptrdiff_t>(i));
    const auto check = q::checkBlueprint(table.game(), less);
    EOS_REQUIRE(check || check.reason == kLoose);
    ++(check ? whole : loose);
    Table fresh = table;
    fresh.edit([&, at = station](GameState &state) { clear(state, at, false, kMuch); });
    const auto plan = q::planBlueprint(fresh.game(), kOwn, station, less);
    EOS_REQUIRE(check || refusedFor(plan, "No docking port meets the station"));
    if (check) // some of them may have too little to live on
      carryOut(fresh, plan);
  }
  EOS_REQUIRE(whole > 5 && loose > 2);

  Table fresh = table;
  fresh.edit([at = station](GameState &state) { clear(state, at, false, kMuch); });
  const auto at = [&](const q::Blueprint &odd) {
    return q::planBlueprint(fresh.game(), kOwn, station, odd);
  };
  EOS_REQUIRE(refusedFor(at(twice), "Another module is in the way"));
  EOS_REQUIRE(refusedFor(at(outside), "Does not fit on the grid"));
  EOS_REQUIRE(!at({}).check && at({}).places.empty());
  // One that is too wide for the grid fits nowhere, and a small one can be moved back onto it.
  const auto on = [&](const q::Blueprint &odd, std::size_t cell) {
    return q::planBlueprint(fresh.game(), kOwn, station, odd, cell);
  };
  const q::Blueprint edge = {{0, 143, Rotation::kZero, UseState::kResearch}};
  EOS_REQUIRE(refusedFor(at(edge), "Does not fit on the grid"));
  EOS_REQUIRE(refusedFor(
      on({edge[0], {1, 132, Rotation::kZero, UseState::kResearch}}, 0),
      "Does not fit on the grid"));
  for (const std::size_t cell : {0U, 77U, 143U})
    EOS_REQUIRE(on(edge, cell).check && !on({}, cell).check);
}

// ---- random ones

struct Counts {
  std::size_t placed{}, partly{}, refused{}, poor{}, off{}, over{};
};

// Any blueprint on any station: the plan is carried out by the real commands, or the real commands
// cannot do it either.
void checkRandom(
    const Table &table,
    const std::vector<Sample> &from,
    unsigned seed,
    Counts &counts) {
  std::mt19937 random(seed);
  const auto below = [&](std::size_t n) { return static_cast<std::size_t>(random() % n); };
  const std::size_t station = from.front().station;
  auto blueprint = from[below(from.size())].blueprint;
  const auto standing = from[below(from.size())].blueprint;
  // Often fewer modules, or some of them another type, moved, turned or switched.
  std::shuffle(blueprint.begin(), blueprint.end(), random);
  if (below(2) == 0)
    blueprint.resize(below(2) == 0 ? blueprint.size() - 1 : 1 + below(blueprint.size()));
  for (std::size_t changes = below(2) * (1 + below(2)); changes > 0; --changes) {
    auto &module = blueprint[below(blueprint.size())];
    switch (below(4)) {
    case 0:
      module.module = static_cast<std::uint8_t>(below(39));
      break;
    case 1:
      module.cell = static_cast<std::uint8_t>(below(144));
      break;
    case 2:
      module.rotation = static_cast<Rotation>(below(4));
      break;
    default:
      module.use = static_cast<UseState>(below(3));
      break;
    }
    if (!construction::use_allowed(module.module, module.use))
      module.use = UseState::kResearch;
  }
  if (below(2) == 0) // and whole again as far as they are docked
    std::sort(blueprint.begin(), blueprint.end(), [](const auto &a, const auto &b) {
      return a.cell < b.cell;
    });

  const bool shuttles = below(3) == 0;
  Table fresh = table;
  fresh.edit([&](GameState &state) { clear(state, station, false, kMuch); });
  const std::size_t few = below(3) == 0 ? 0 : below(standing.size());
  std::size_t stood = 0;
  for (int round = 0; round < 3; ++round) {
    for (const auto &module : standing) {
      if (stood < few &&
          fresh.controller.process(PlaceModule{
              kOwn,
              station,
              module.cell / 12U,
              module.cell % 12U,
              module.module,
              module.rotation,
              below(4) == 0 ? UseState::kInactive : module.use}))
        ++stood;
    }
  }
  const auto price = priceOf(fresh, blueprint);
  fresh.edit([&](GameState &state) {
    state.play.shuttles = shuttles;
    auto &player = state.players[kOwn];
    player.cash = money(below(4) == 0 ? static_cast<std::uint32_t>(below(price + 1)) : kMuch);
    for (const auto &module : blueprint)
      player.ready_stock[module.module] = static_cast<std::uint16_t>(
          player.ready_stock[module.module] + (below(shuttles ? 2 : 5) == 0 ? 1 : 0));
  });

  const auto before = q::blueprintOf(fresh.game(), station);
  const std::uint32_t cash = fresh.cash();
  const auto cell = below(3) == 0 ? std::optional(below(144)) : std::nullopt;
  const auto plan = q::planBlueprint(fresh.game(), kOwn, station, blueprint, cell);
  EOS_REQUIRE(plan.modules.size() == blueprint.size());
  const auto standsAt = [&](const q::Blueprint &there, const q::BlueprintModule &module) {
    return std::find_if(
        there.begin(), there.end(), [&](const auto &one) { return same(one, module, false); });
  };
  if (plan.check) {
    carryOut(fresh, plan);
    const auto after = q::blueprintOf(fresh.game(), station);
    EOS_REQUIRE(cash - fresh.cash() == plan.toPay.ticks());
    EOS_REQUIRE(after.size() == before.size() + plan.placed);
    EOS_REQUIRE(plan.there + plan.placed + plan.waiting == blueprint.size());
    EOS_REQUIRE(shuttles || plan.waiting == 0);
    for (const auto &module : before) // what stood there stays, and stays on
      EOS_REQUIRE(
          standsAt(after, module) != after.end() &&
          (module.use == UseState::kInactive ||
           standsAt(after, module)->use != UseState::kInactive));
    std::size_t off = 0;
    for (const auto &[module, part] : plan.modules) {
      const auto found = standsAt(after, module);
      EOS_REQUIRE((found == after.end()) == (part == Part::kWaiting));
      const bool stoodThere = standsAt(before, module) != before.end();
      EOS_REQUIRE(stoodThere == (part == Part::kThere));
      if (found == after.end()) {
        EOS_REQUIRE(!fresh.game().checkPlaceModule(
            {kOwn, station, module.cell / 12U, module.cell % 12U, module.module, module.rotation}));
        continue;
      }
      if (found->use == module.use || module.use == UseState::kInactive)
        continue;
      if (stoodThere && found->use != UseState::kInactive)
        continue; // it goes on with what it does
      ++off;
      EOS_REQUIRE(!fresh.game().checkChangeUse({kOwn, station, module.cell, module.use, false}));
    }
    EOS_REQUIRE(off == plan.off);
    ++(plan.waiting != 0 ? counts.partly : counts.placed);
    counts.off += off != 0 ? 1 : 0;
    counts.over += plan.there != 0 ? 1 : 0;
    return;
  }
  EOS_REQUIRE(plan.places.empty() && plan.switches.empty() && !plan.check.reason.empty());
  // Module by module with all the money there is, as often as one more can be docked.
  const auto left = [&](Table trial, bool rich) {
    if (rich)
      trial.edit([](GameState &state) { state.players[kOwn].cash = money(kMuch); });
    std::vector<q::BlueprintModule> rest;
    for (const auto &module : plan.modules) {
      if (standsAt(before, module.at) == before.end())
        rest.push_back(module.at);
    }
    for (bool any = true; any;) {
      any = false;
      for (auto it = rest.begin(); it != rest.end();) {
        const bool ready = trial.ready(it->module) > 0;
        const PlaceModule place{
            kOwn,
            station,
            it->cell / 12U,
            it->cell % 12U,
            it->module,
            it->rotation,
            UseState::kInactive,
            ready};
        const bool done = static_cast<bool>(trial.controller.process(place));
        it = done ? rest.erase(it) : it + 1;
        any = any || done;
      }
    }
    return rest.size();
  };
  if (left(fresh, false) == 0) // then there was nothing to do
    EOS_REQUIRE(plan.there == blueprint.size());
  const bool poor = plan.check.reason.rfind("Costs ", 0) == 0;
  EOS_REQUIRE(!poor || (left(fresh, true) == 0 && plan.toPay.ticks() > cash && !shuttles));
  counts.poor += poor ? 1 : 0;
  ++counts.refused;
}

} // namespace

int main() {
  for (const Demo demo : {Demo::kYear, Demo::kFull, Demo::kOriginal, Demo::kWide})
    checkAgain(demo);
  checkPlaces();
  std::mt19937 random(12);
  checkReady(random);
  checkShuttles(random);
  checkMoved(random);
  checkRefusals();
  checkTechnologies();
  checkOdd();

  const Table table(Demo::kFull);
  const auto from = samples(table);
  Counts counts;
  for (unsigned seed = 0; seed < 1200; ++seed)
    checkRandom(table, from, seed, counts);
  std::cout << "random templates: " << counts.placed << " placed, " << counts.partly << " in part, "
            << counts.refused << " refused (" << counts.poor << " for the money); " << counts.over
            << " over what stood there, " << counts.off << " with a module that stays off\n";
  EOS_REQUIRE(counts.placed > 100 && counts.partly > 50 && counts.refused > 100);
  EOS_REQUIRE(counts.poor > 20 && counts.off > 20 && counts.over > 50);
  return 0;
}
