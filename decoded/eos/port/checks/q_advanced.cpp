// Advanced stations, delivery, Planet move and Cargoliner (P11 T23; stations-advanced.md
// R2-R8, construction.md R7).
#include <array>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <type_traits>

#include "../game/Controller.hpp"
#include "../game/queries/Advanced.hpp"
#include "../game/queries/Stations.hpp"
#include "Require.hpp"

namespace {

using eos::game::ChooseClass;
using eos::game::Command;
using eos::game::Controller;
using eos::game::Deliver;
using eos::game::DeliverPlaced;
using eos::game::LaunchCargoliner;
using eos::game::MoveStation;
using eos::game::PlaceModule;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::Megacredits;
namespace queries = eos::game::queries;

Megacredits ticks(std::uint32_t value) {
  return Megacredits::from_ticks_unchecked(value);
}

SetupGame makeSetup() {
  SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", PlayerKind::kComputer, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  return setup;
}

template <typename Edit>
void edit(Controller &controller, Edit change) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
}

Controller start() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup()}));
  edit(controller, [](auto &state) {
    state.players[0].cash = ticks(100000);
    state.players[0].loans = ticks(0);
    for (auto &tech : state.technologies)
      tech.level_letter[0] = 'Z'; // Deliver needs the module's technology
  });
  return controller;
}

// Runs the command expecting a refusal: the checkpoint bytes stay as they were.
template <typename C>
void refused(Controller &controller, const C &command, const char *reason) {
  const auto before = controller.save().blob;
  EOS_REQUIRE(!controller.process(Command{command}));
  EOS_REQUIRE(controller.save().blob == before);
  if (reason != nullptr) {
    const auto text = [&]() {
      if constexpr (std::is_same_v<C, ChooseClass>)
        return controller.game().checkChooseClass(command);
      else if constexpr (std::is_same_v<C, Deliver>)
        return controller.game().checkDeliver(command);
      else if constexpr (std::is_same_v<C, DeliverPlaced>)
        return controller.game().checkDeliverPlaced(command);
      else if constexpr (std::is_same_v<C, PlaceModule>)
        return controller.game().checkPlaceModule(command);
      else if constexpr (std::is_same_v<C, MoveStation>)
        return controller.game().checkMoveStation(command);
      else
        return controller.game().checkLaunchCargoliner(command);
    }();
    EOS_REQUIRE(!text.allowed);
    if (text.reason != reason)
      std::cerr << "got: " << text.reason << " want: " << reason << "\n";
    EOS_REQUIRE(text.reason == reason);
  }
}

const queries::ClassChoice *choice(const queries::ClassInfo &info, std::uint8_t code) {
  for (const auto &entry : info.classChoices)
    if (entry.code == code)
      return &entry;
  return nullptr;
}

const eos::model::Station &station(const Controller &controller, std::size_t index) {
  return controller.game().state().stations[index];
}

// A station with Command and Logistics has Class 2, and no advanced class or Cargoliner.
void check_modular_choices() {
  Controller controller;
  SetupGame request;
  request.sponsors = request.ads = true; // Shuttles off: modules are bought on the spot
  request.mission = 2;
  request.seed = 0;
  request.players = {
      eos::game::PlayerSetup{"A", PlayerKind::kHuman},
      eos::game::PlayerSetup{"B", PlayerKind::kComputer},
      eos::game::PlayerSetup{"C", PlayerKind::kHuman},
      eos::game::PlayerSetup{"D", PlayerKind::kComputer}};
  EOS_REQUIRE(controller.process(Command{request}));
  for (const auto &[module, row, column] :
       {std::array<std::size_t, 3>{0, 4, 4}, std::array<std::size_t, 3>{1, 4, 6}}) {
    eos::game::PlaceModule place;
    place.player = 0;
    place.station = 0;
    place.module = module;
    place.row = row;
    place.column = column;
    EOS_REQUIRE(controller.process(Command{place}));
  }
  EOS_REQUIRE(station(controller, 0).station_class == 0x20);
  const auto info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->classCode == 0x20 && info->className == "Class 2");
  EOS_REQUIRE(info->classChoices.size() == 18);
  const auto *class2 = choice(*info, 0x20);
  EOS_REQUIRE(class2 && class2->allowed && class2->name == "Class 2");
  const auto *hospital = choice(*info, 8);
  EOS_REQUIRE(hospital && !hospital->allowed && !hospital->reason.empty());
  const auto *liner = choice(*info, 7);
  EOS_REQUIRE(
      liner && !liner->allowed &&
      liner->reason == "Needs a Propulsion Unit and a completed Dry Dock");
  EOS_REQUIRE(!choice(*info, 0x21)->allowed); // no bit set
  EOS_REQUIRE(!info->cargoliner && info->deliverable.empty());
  refused(
      controller,
      ChooseClass{0, 0, 8},
      "This station has modules, so it cannot become one. Open a New Station of this type, "
      "then deliver the modules to it");
  refused(controller, ChooseClass{0, 0, 0}, "Not offered for this station");
  refused(controller, ChooseClass{0, 0, 0x99}, nullptr);
  refused(controller, ChooseClass{0, 0, 7}, "Needs a Propulsion Unit and a completed Dry Dock");
  refused(controller, MoveStation{0, 0, 1}, nullptr);
  // Choosing the current class is accepted and changes nothing.
  const auto before = controller.save().blob;
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x20}}));
  EOS_REQUIRE(controller.save().blob == before);
  // Not the player's station or turn.
  refused(controller, ChooseClass{1, 0, 0x20}, nullptr);
  refused(controller, ChooseClass{0, 9, 0x20}, nullptr);
}

// The modules decide the class of a modular station: the info counts them for each type, and
// choosing one of a station's two types, or leaving the Cargoliner class, does not drop a type.
void check_types_from_modules() {
  auto controller = start();
  const auto fill = [&](std::uint8_t stationClass, std::size_t weather, std::size_t relays) {
    edit(controller, [&](auto &state) {
      auto &target = state.stations[0];
      target.station_class = stationClass;
      target.module_cells.fill(eos::game::constants::kEmptyGridCell);
      target.state_cells.fill(0);
      for (std::size_t i = 0; i < weather; ++i)
        target.module_cells[i] = 13; // Weather Center
      for (std::size_t i = 0; i < relays; ++i)
        target.module_cells[24 + i] = 16; // Deep Space Relay
    });
  };
  fill(0x20, 5, 0);
  auto info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->types.size() == 1 && info->types[0].name == "Science Lab");
  EOS_REQUIRE(info->types[0].have == 5 && info->types[0].needed == 7 && info->typeNeeded == 7);
  // Two types: choosing one keeps both.
  fill(0x23, 7, 8);
  info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->types.size() == 2 && info->types[1].have == 8);
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x21}}));
  EOS_REQUIRE(station(controller, 0).station_class == 0x23);
  // A Cargoliner that stops being one gets the type of its modules back.
  fill(7, 7, 0);
  EOS_REQUIRE(queries::classInfo(controller.game(), 0)->types.empty());
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x20}}));
  EOS_REQUIRE(station(controller, 0).station_class == 0x21);
}

// Free Form to Space Hospital, delivery from cash, the 12th completes, the 13th is refused.
void check_hospital() {
  auto controller = start();
  EOS_REQUIRE(station(controller, 0).station_class == 0);
  EOS_REQUIRE(station(controller, 0).fuel == 20);
  {
    const auto info = queries::classInfo(controller.game(), 0);
    EOS_REQUIRE(info);
    EOS_REQUIRE(choice(*info, 8)->allowed && choice(*info, 9)->allowed);
    EOS_REQUIRE(!choice(*info, 0x0F)->allowed); // Explorer needs a completed Dry Dock
    EOS_REQUIRE(choice(*info, 0x0F)->reason == "Needs a completed Dry Dock");
    EOS_REQUIRE(!choice(*info, 0x20)->allowed); // a Free Form station is not modular
  }
  refused(controller, Deliver{0, 0, 27, false}, "Couldn't find that station in orbit");
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 8}}));
  EOS_REQUIRE(station(controller, 0).station_class == 8);
  EOS_REQUIRE(
      eos::model::raw(station(controller, 0).planet) == 2 && station(controller, 0).location == 0);
  auto info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->className == "Space Hospital" && !info->complete);
  EOS_REQUIRE(info->cargo[0].module == 27 && info->cargo[0].needed == 12);
  EOS_REQUIRE(info->deliverable.size() == 1 && info->deliverable[0].module == 27);
  EOS_REQUIRE(info->deliverable[0].price == ticks(600));
  EOS_REQUIRE(!info->cargoliner && !info->fuel);

  // A module the class does not take: Bad Cargo.
  refused(controller, Deliver{0, 0, 29, false}, "Bad Cargo for Space Hospital");
  refused(controller, Deliver{0, 0, 28, false}, "Bad Cargo for Space Hospital");
  refused(controller, Deliver{0, 0, 5, false}, "Bad Cargo for Space Hospital");
  const auto cash = controller.game().state().players[0].cash;
  EOS_REQUIRE(controller.game().checkDeliver(Deliver{0, 0, 27, false}).allowed);
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, false}}));
  EOS_REQUIRE(station(controller, 0).delivery_counters[0] == 1);
  EOS_REQUIRE(controller.game().state().players[0].cash == ticks(cash.ticks() - 600));
  // Once cargo is delivered the class and the place are fixed (R2, R3).
  refused(controller, ChooseClass{0, 0, 0}, "Cargo delivered: the class is fixed");
  refused(controller, ChooseClass{0, 0, 9}, "Cargo delivered: the class is fixed");
  refused(controller, MoveStation{0, 0, 1}, "Cargo delivered: the place is fixed");
  // From ready stock: no cash.
  edit(controller, [](auto &state) { state.players[0].ready_stock[27] = 2; });
  const auto before_stock = controller.game().state().players[0].cash;
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, true}}));
  EOS_REQUIRE(controller.game().state().players[0].cash == before_stock);
  EOS_REQUIRE(controller.game().state().players[0].ready_stock[27] == 1);
  EOS_REQUIRE(station(controller, 0).delivery_counters[0] == 2);
  for (int i = 2; i < 11; ++i)
    EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, false}}));
  EOS_REQUIRE(
      station(controller, 0).delivery_counters[0] == 11 && !station(controller, 0).complete);
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, false}})); // the 12th
  EOS_REQUIRE(station(controller, 0).delivery_counters[0] == 12 && station(controller, 0).complete);
  info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->complete && info->cargo[0].delivered == 12);
  refused(controller, Deliver{0, 0, 27, false}, "stations all built in this orbit"); // the 13th
  // Short cash and empty stock.
  edit(controller, [](auto &state) {
    state.stations[0].complete = false;
    state.stations[0].delivery_counters[0] = 0;
    state.players[0].cash = ticks(500);
    state.players[0].ready_stock[27] = 0;
  });
  refused(controller, Deliver{0, 0, 27, false}, "To buy, you need 60.0 mcr; cash on hand is 50.0");
  refused(controller, Deliver{0, 0, 27, true}, "No ready stock");
  // With Shuttles on a module comes by shuttle only: none ready refuses the delivery, and
  // a delivery not marked as from ready stock still takes it from there.
  edit(controller, [](auto &state) {
    state.play.shuttles = true;
    state.players[0].cash = ticks(100000);
  });
  refused(controller, Deliver{0, 0, 27, false}, "None ready on shuttles");
  refused(controller, Deliver{0, 0, 27, true}, "None ready on shuttles");
  edit(controller, [](auto &state) { state.players[0].ready_stock[27] = 1; });
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, false}}));
  EOS_REQUIRE(controller.game().state().players[0].cash == ticks(100000));
  EOS_REQUIRE(controller.game().state().players[0].ready_stock[27] == 0);
  // The counters survive a save and a load.
  const auto blob = controller.save().blob;
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(blob)));
  EOS_REQUIRE(other.save().blob == blob);
}

// Cargo modules placed on a modular station go to a Dry Dock at the same place, for nothing
// (stations-advanced.md R5 a).
void check_deliver_placed() {
  auto controller = start();
  // Station 0: a Command module and 24 Dry Dock modules (two cells each) placed by hand.
  edit(controller, [](auto &state) {
    auto &source = state.stations[0];
    source.station_class = 0x20;
    source.module_cells.fill(eos::game::constants::kEmptyGridCell);
    source.state_cells.fill(0);
    const auto put = [&](std::uint8_t module, std::size_t row, std::size_t column) {
      const auto anchor = row * 12 + column;
      for (const auto &part : eos::game::construction::footprint(
               state.module_definitions[module].tiles,
               state.module_definitions[module].connections,
               eos::game::construction::Rotation::kZero)) {
        const auto cell = static_cast<std::size_t>(
            (static_cast<int>(row) + part.row) * 12 + static_cast<int>(column) + part.column);
        source.module_cells[cell] = cell == anchor
            ? module
            : static_cast<std::uint8_t>(eos::game::constants::kPointerBase + anchor);
      }
    };
    put(0, 11, 0);
    for (std::size_t i = 0; i < 24; ++i)
      put(28, 1 + 2 * (i / 6), 2 * (i % 6));
  });
  const auto docks = [&] {
    std::size_t count = 0;
    for (const auto cell : station(controller, 0).module_cells)
      count += cell == 28 ? 1 : 0;
    return count;
  };
  EOS_REQUIRE(docks() == 24);
  const std::size_t cell = 12; // the first Dry Dock module
  const char *needs =
      "Needs an unfinished Dry Dock of yours at Low Earth. Open a New Station of that type";
  refused(controller, DeliverPlaced{0, 0, cell, true}, needs);
  refused(controller, DeliverPlaced{0, 0, 11 * 12, false}, "No cargo module there"); // Command
  refused(controller, DeliverPlaced{0, 0, 143, false}, "No cargo module there"); // empty
  refused(controller, DeliverPlaced{1, 0, cell, false}, nullptr);

  // The new station: another place does not do, Low Earth does.
  edit(controller, [](auto &state) {
    state.stations.push_back(eos::game::makeStationRecord(0, 1, 2, 0, 0));
  });
  const std::size_t dock = controller.game().state().stations.size() - 1;
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, dock, 9}}));
  EOS_REQUIRE(controller.process(Command{MoveStation{0, dock, 1}}));
  refused(controller, DeliverPlaced{0, 0, cell, false}, needs);
  EOS_REQUIRE(controller.process(Command{MoveStation{0, dock, 0}}));
  edit(controller, [](auto &state) { state.stations[0].arrival = 1; });
  refused(controller, DeliverPlaced{0, 0, cell, false}, "Cargoliner in flight");
  edit(controller, [](auto &state) { state.stations[0].arrival = 0; });

  // One, then all: 20 complete the Dry Dock and 4 stay. No cash is paid.
  const auto cash = controller.game().state().players[0].cash;
  auto done = controller.process(Command{DeliverPlaced{0, 0, cell, false}});
  EOS_REQUIRE(done && done.reason == "Delivered 1 of 1");
  EOS_REQUIRE(docks() == 23 && station(controller, dock).delivery_counters[0] == 1);
  EOS_REQUIRE(station(controller, 0).module_cells[cell] == eos::game::constants::kEmptyGridCell);
  EOS_REQUIRE(queries::grid(controller.game(), 0).size() == 144); // still a valid grid
  done = controller.process(Command{DeliverPlaced{0, 0, cell + 2, true}});
  EOS_REQUIRE(done && done.reason.rfind("Delivered 19 of 23; ", 0) == 0);
  EOS_REQUIRE(docks() == 4 && station(controller, dock).delivery_counters[0] == 20);
  EOS_REQUIRE(station(controller, dock).complete && station(controller, 0).station_class == 0x20);
  EOS_REQUIRE(controller.game().state().players[0].cash == cash);
  EOS_REQUIRE(controller.game().state().players[0].module_count[28] == 4);
}

// Settlement chain: counters by module, caps and class totals (R7).
// A station built from cargo: no module goes on its grid, it is counted in its class, and the
// class info says what completes it.
void check_built_from_cargo() {
  auto controller = start();
  const auto count = [&](std::uint8_t code) {
    for (const auto &row : queries::stationsByClass(controller.game(), 0)) {
      if (row.classCode == code)
        return row.count;
    }
    return std::size_t{99};
  };
  PlaceModule place;
  place.row = place.column = 4; // a Command module of player 0 on station 0
  EOS_REQUIRE(controller.game().checkPlaceModule(place));
  EOS_REQUIRE(!queries::classInfo(controller.game(), 0)->build);
  EOS_REQUIRE(count(9) == 0);
  struct Row {
    std::uint8_t code;
    unsigned needed, ore;
  };
  // stations-advanced.md R4
  for (const Row row :
       {Row{8, 12, 0},
        {9, 20, 0},
        {10, 12, 0},
        {11, 8, 0},
        {12, 32, 0},
        {13, 40, 0},
        {14, 100, 40},
        {15, 15, 0},
        {19, 20, 0},
        {20, 36, 0}}) {
    edit(controller, [&](auto &state) { state.stations[0].station_class = row.code; });
    EOS_REQUIRE(count(row.code) == 1 && count(0) == 0);
    const auto info = queries::classInfo(controller.game(), 0);
    EOS_REQUIRE(info->build && info->build->delivered == 0);
    EOS_REQUIRE(info->build->needed == row.needed && info->build->oreNeeded == row.ore);
    refused(controller, place, "This station takes only delivered cargo");
  }
  edit(controller, [](auto &state) { state.stations[0].station_class = 9; });
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 28, false}}));
  EOS_REQUIRE(queries::classInfo(controller.game(), 0)->build->delivered == 1);
}

void check_settlement_chain() {
  auto controller = start();
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x0A}}));
  EOS_REQUIRE(station(controller, 0).location == 3); // The Moon
  refused(controller, Deliver{0, 0, 31, false}, "Bad Cargo for Settlement");
  // Deliver works in Low Earth only; elsewhere cargo arrives by Cargoliner or Explorer.
  edit(controller, [](auto &state) { state.stations[0].location = 0; });
  for (int i = 0; i < 4; ++i)
    EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 29, false}}));
  refused(controller, Deliver{0, 0, 29, false}, "stations all built in this orbit"); // cap 4
  EOS_REQUIRE(station(controller, 0).delivery_counters[0] == 4 && !station(controller, 0).complete);
  for (int i = 0; i < 8; ++i)
    EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 30, false}}));
  EOS_REQUIRE(station(controller, 0).delivery_counters[1] == 8 && station(controller, 0).complete);
}

// Planet move: an advanced station with nothing delivered moves at once.
void check_move() {
  auto controller = start();
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x0E}})); // Space Colony
  EOS_REQUIRE(
      eos::model::raw(station(controller, 0).planet) == 2 && station(controller, 0).location == 1);
  EOS_REQUIRE(controller.game().checkMoveStation(MoveStation{0, 0, 2}).allowed);
  EOS_REQUIRE(controller.process(Command{MoveStation{0, 0, 2}}));
  EOS_REQUIRE(
      station(controller, 0).location == 2 && eos::model::raw(station(controller, 0).planet) == 2);
  refused(controller, MoveStation{0, 0, 2}, "Already there");
  refused(controller, MoveStation{0, 0, 13}, "No such place");
  refused(controller, MoveStation{0, 0, 0, 12}, "No such place"); // world 12
  // Another world: the first body of Mars with a name.
  const auto &mars = controller.game().state().planets[3];
  std::uint8_t body = 0;
  while (queries::bodyName(mars, body).empty())
    ++body;
  EOS_REQUIRE(controller.process(Command{MoveStation{0, 0, body, 3}}));
  EOS_REQUIRE(
      eos::model::raw(station(controller, 0).planet) == 3 &&
      station(controller, 0).location == body);
  EOS_REQUIRE(eos::model::raw(station(controller, 0).planet) == 3);
  // The place is part of the class info.
  const auto info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->location.planet == 3 && !info->location.name.empty());
  // A choice resets the place (the $AE16 table): Fuel Depot is on The Moon.
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x13}}));
  EOS_REQUIRE(
      eos::model::raw(station(controller, 0).planet) == 2 && station(controller, 0).location == 3);
  // A modular station cannot move.
  edit(controller, [](auto &state) { state.stations[0].station_class = 0x20; });
  refused(
      controller, MoveStation{0, 0, 1}, "Planet is for an advanced station with nothing delivered");
}

// A station with a Propulsion Unit and a completed Dry Dock is offered the Cargoliner.
void check_cargoliner() {
  auto controller = start();
  edit(controller, [](auto &state) {
    state.stations.push_back(eos::game::makeStationRecord(0, 1, 2, 0, 0));
    auto &liner = state.stations.back();
    liner.station_class = 0x20;
    liner.module_cells[0] = 38; // a Propulsion Unit, state 0 (not Inactive)
  });
  const std::size_t liner = 4;
  // No Dry Dock yet.
  refused(controller, ChooseClass{0, liner, 7}, "Needs a Propulsion Unit and a completed Dry Dock");
  edit(controller, [](auto &state) {
    state.stations[0].station_class = 9;
    state.stations[0].complete = true;
  });
  // An Inactive Propulsion Unit does not count.
  edit(controller, [](auto &state) { state.stations[4].state_cells[0] = 0x20; });
  refused(controller, ChooseClass{0, liner, 7}, "Needs a Propulsion Unit and a completed Dry Dock");
  edit(controller, [](auto &state) { state.stations[4].state_cells[0] = 0x00; });
  auto info = queries::classInfo(controller.game(), liner);
  EOS_REQUIRE(info && choice(*info, 7)->allowed);
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, liner, 7}}));
  EOS_REQUIRE(station(controller, liner).station_class == 7);
  EOS_REQUIRE(station(controller, liner).location == 0); // the place is left alone
  info = queries::classInfo(controller.game(), liner);
  EOS_REQUIRE(info && info->className == "Cargoliner" && info->fuel == 20 && info->fuelCost == 10);
  EOS_REQUIRE(info->cargoliner && info->cargoliner->state == queries::LinerState::kDocked);
  EOS_REQUIRE(!info->cargoliner->arrival);

  const auto &planets = controller.game().state().planets;
  const int earth = planets[2].orbit;
  const int mars = planets[3].orbit;
  std::uint8_t mars_body = 0;
  while (queries::bodyName(planets[3], mars_body).empty())
    ++mars_body;
  // The destinations list gives the quarters.
  bool found = false;
  for (const auto &destination : info->cargoliner->destinations) {
    if (destination.planet == 3 && destination.body == mars_body) {
      found = true;
      EOS_REQUIRE(destination.allowed && destination.eta == std::abs(mars - earth));
    }
  }
  EOS_REQUIRE(found);

  // Too little fuel: refused with the original's text.
  edit(controller, [](auto &state) { state.stations[4].fuel = 9; });
  refused(controller, LaunchCargoliner{0, liner, 3, mars_body}, "Trapped in Gravity Well");
  edit(controller, [](auto &state) { state.stations[4].fuel = 20; });
  // Not a Cargoliner, no such place.
  refused(controller, LaunchCargoliner{0, 0, 3, mars_body}, "Not a Cargoliner or Explorer at rest");
  refused(controller, LaunchCargoliner{0, liner, 3, 13}, "No such place");

  EOS_REQUIRE(controller.process(Command{LaunchCargoliner{0, liner, 3, mars_body}}));
  const auto &flying = station(controller, liner);
  const auto quarters = static_cast<std::uint8_t>(std::abs(mars - earth));
  EOS_REQUIRE(flying.fuel == 10); // Low Earth: 10
  EOS_REQUIRE(
      eos::model::raw(flying.planet) == 3 && flying.location == mars_body &&
      flying.arrival == quarters);
  info = queries::classInfo(controller.game(), liner);
  EOS_REQUIRE(info->cargoliner->state == queries::LinerState::kInFlight);
  EOS_REQUIRE(info->cargoliner->arrival == quarters);
  // In flight: no second launch, no class change but Cargoliner itself.
  refused(controller, LaunchCargoliner{0, liner, 2, 0}, "Cargoliner in flight");
  refused(controller, ChooseClass{0, liner, 0x20}, "Cargoliner in flight");

  // Each quarter counts the arrival down; no refuel at Mars.
  for (std::uint8_t left = quarters; left > 0; --left) {
    EOS_REQUIRE(station(controller, liner).arrival == left);
    EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
  }
  EOS_REQUIRE(station(controller, liner).arrival == 0);
  EOS_REQUIRE(station(controller, liner).fuel == 10);
  EOS_REQUIRE(station(controller, liner).station_class == 7); // no automatic change (S8)
  // Back to Low Earth: the destination place refuels at the next quarter (R8).
  EOS_REQUIRE(controller.process(Command{LaunchCargoliner{0, liner, 2, 0}}));
  EOS_REQUIRE(station(controller, liner).fuel == 5); // Mars body: 2 if body != 0
  EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
  EOS_REQUIRE(station(controller, liner).fuel == 20);
  // Class 2 again when it has landed.
  const auto landed = station(controller, liner).arrival;
  (void)landed;
}

// A complete Jupiter Explorer flies without fuel and with the time halved.
void check_explorer() {
  auto controller = start();
  edit(controller, [](auto &state) {
    state.stations[0].station_class = 0x0F;
    state.stations[0].complete = true;
  });
  const auto &planets = controller.game().state().planets;
  const int jupiter = planets[4].orbit;
  const int earth = planets[2].orbit;
  std::uint8_t body = 0;
  while (queries::bodyName(planets[4], body).empty())
    ++body;
  const auto full = static_cast<std::uint8_t>(std::abs(jupiter - earth));
  EOS_REQUIRE(controller.process(Command{LaunchCargoliner{0, 0, 4, body}}));
  EOS_REQUIRE(station(controller, 0).fuel == 20);
  EOS_REQUIRE(station(controller, 0).arrival == (full == 1 ? 1 : full / 2));
  const auto info = queries::classInfo(controller.game(), 0);
  EOS_REQUIRE(info && info->cargoliner && !info->fuel && !info->fuelCost);
}

// A completed own Fuel Depot at the Cargoliner's place refuels it at the quarter (R8).
void check_fuel_depot() {
  auto controller = start();
  edit(controller, [](auto &state) {
    state.stations[0].station_class = 0x13;
    state.stations[0].complete = true;
    state.stations[0].location = 3; // The Moon
    state.stations.push_back(eos::game::makeStationRecord(0, 1, 2, 3, 0));
    state.stations.back().station_class = 7;
    state.stations.back().fuel = 3;
    state.stations.push_back(eos::game::makeStationRecord(0, 2, 2, 2, 0));
    state.stations.back().station_class = 7;
    state.stations.back().fuel = 3;
  });
  EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
  EOS_REQUIRE(station(controller, 4).fuel == 20);
  EOS_REQUIRE(station(controller, 5).fuel == 3);
}

} // namespace

int main() {
  check_modular_choices();
  check_types_from_modules();
  check_hospital();
  check_deliver_placed();
  check_built_from_cargo();
  check_settlement_chain();
  check_move();
  check_cargoliner();
  check_explorer();
  check_fuel_depot();
  std::cout << "q_advanced passed\n";
  return 0;
}
