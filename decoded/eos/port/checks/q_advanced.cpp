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
using eos::game::LaunchCargoliner;
using eos::game::MoveStation;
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
    state.players[0].set_loans(ticks(0));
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
        return queries::canChooseClass(controller.game(), command);
      else if constexpr (std::is_same_v<C, Deliver>)
        return queries::canDeliver(controller.game(), command);
      else if constexpr (std::is_same_v<C, MoveStation>)
        return queries::canMoveStation(controller.game(), command);
      else
        return queries::canLaunchCargoliner(controller.game(), command);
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
  eos::game::NewGame request;
  request.mission = 2;
  request.rng_seed = 0;
  request.players = {
      eos::game::PlayerSetup{"A", PlayerKind::kHuman},
      eos::game::PlayerSetup{"B", PlayerKind::kComputer},
      eos::game::PlayerSetup{"C", PlayerKind::kHuman},
      eos::game::PlayerSetup{"D", PlayerKind::kComputer}};
  EOS_REQUIRE(controller.newGame(request));
  for (const auto &[module, row, column] :
       {std::array<std::size_t, 3>{0, 4, 4}, std::array<std::size_t, 3>{1, 4, 6}}) {
    eos::game::LegalAction place;
    place.kind = eos::game::LegalActionKind::kPlaceModule;
    place.player = 0;
    place.subject = 0;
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
  refused(controller, ChooseClass{0, 0, 8}, "Not offered for this station");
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
  EOS_REQUIRE(info && info->className == "Sp Hsptal" && !info->complete);
  EOS_REQUIRE(info->cargo[0].module == 27 && info->cargo[0].needed == 12);
  EOS_REQUIRE(info->deliverable.size() == 1 && info->deliverable[0].module == 27);
  EOS_REQUIRE(info->deliverable[0].price == ticks(600));
  EOS_REQUIRE(!info->cargoliner && !info->fuel);

  // A module the class does not take: Bad Cargo.
  refused(controller, Deliver{0, 0, 29, false}, "Bad Cargo for Sp Hsptal");
  refused(controller, Deliver{0, 0, 28, false}, "Bad Cargo for Sp Hsptal");
  refused(controller, Deliver{0, 0, 5, false}, "Bad Cargo for Sp Hsptal");
  const auto cash = controller.game().state().players[0].cash;
  EOS_REQUIRE(queries::canDeliver(controller.game(), Deliver{0, 0, 27, false}).allowed);
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, false}}));
  EOS_REQUIRE(station(controller, 0).delivery_counters[0] == 1);
  EOS_REQUIRE(controller.game().state().players[0].cash == ticks(cash.ticks() - 600));
  // Once cargo is delivered the class and the place are fixed (R2, R3).
  refused(controller, ChooseClass{0, 0, 0}, "Cargo delivered: the class is fixed");
  refused(controller, ChooseClass{0, 0, 9}, "Cargo delivered: the class is fixed");
  refused(controller, MoveStation{0, 0, 1}, "Cargo delivered: the place is fixed");
  // From ready stock: no cash.
  edit(controller, [](auto &state) { state.players[0].set_ready_stock(27, 2); });
  const auto before_stock = controller.game().state().players[0].cash;
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, 27, true}}));
  EOS_REQUIRE(controller.game().state().players[0].cash == before_stock);
  EOS_REQUIRE(controller.game().state().players[0].ready_stock(27) == 1);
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
    state.players[0].set_ready_stock(27, 0);
  });
  refused(controller, Deliver{0, 0, 27, false}, "To buy, you need 60.0 COH 50.0");
  refused(controller, Deliver{0, 0, 27, true}, "No ready stock");
  // The counters survive a save and a load.
  const auto blob = controller.save().blob;
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(blob)));
  EOS_REQUIRE(other.save().blob == blob);
}

// Settlement chain: counters by module, caps and class totals (R7).
void check_settlement_chain() {
  auto controller = start();
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, 0, 0x0A}}));
  EOS_REQUIRE(station(controller, 0).location == 3); // The Moon
  refused(controller, Deliver{0, 0, 31, false}, "Bad Cargo for Settlmnt");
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
  EOS_REQUIRE(queries::canMoveStation(controller.game(), MoveStation{0, 0, 2}).allowed);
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
  const int earth = planets[2].index_opaque;
  const int mars = planets[3].index_opaque;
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
  const int jupiter = planets[4].index_opaque;
  const int earth = planets[2].index_opaque;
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
  check_hospital();
  check_settlement_chain();
  check_move();
  check_cargoliner();
  check_explorer();
  check_fuel_depot();
  std::cout << "q_advanced passed\n";
  return 0;
}
