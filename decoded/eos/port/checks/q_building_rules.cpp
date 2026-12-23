// Delivery and building rules of the original (P14 T1): technology and Low Earth for
// Deliver, where modules may be placed, no use change in flight, and the modules a completed
// Space Hospital counts as (construction.md R3, R7; stations-advanced.md).
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>

#include "../game/Controller.hpp"
#include "Require.hpp"

namespace {

using eos::game::ChangeUse;
using eos::game::Command;
using eos::game::CommandCheck;
using eos::game::Controller;
using eos::game::Deliver;
using eos::game::PlaceModule;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::game::construction::UseState;
using eos::model::Megacredits;

constexpr std::size_t kHospitalModule = 27;

template <typename Edit>
void edit(Controller &controller, Edit change) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
}

void setLevels(Controller &controller, char letter) {
  edit(controller, [letter](auto &state) {
    for (auto &tech : state.technologies)
      tech.level_letter[0] = letter;
  });
}

// One human player with cash, every technology at Z, station 0 a Free Form in Low Earth.
Controller start() {
  SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", PlayerKind::kComputer, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  edit(controller, [](auto &state) {
    state.players[0].cash = Megacredits::from_ticks_unchecked(10000000);
    state.players[0].loans = Megacredits::from_ticks_unchecked(0);
  });
  setLevels(controller, 'Z');
  return controller;
}

// The check and the command refuse with the same text, and the state stays as it was.
template <typename C>
void refused(Controller &controller, const C &command, const std::string &reason) {
  const auto before = controller.save().blob;
  CommandCheck check;
  if constexpr (std::is_same_v<C, Deliver>)
    check = controller.game().checkDeliver(command);
  else if constexpr (std::is_same_v<C, PlaceModule>)
    check = controller.game().checkPlaceModule(command);
  else
    check = controller.game().checkChangeUse(command);
  const auto done = controller.process(Command{command});
  if (check.reason != reason)
    std::cerr << "got: " << check.reason << " want: " << reason << "\n";
  EOS_REQUIRE(!check.allowed && check.reason == reason);
  EOS_REQUIRE(!done && done.reason.find(reason) != std::string::npos);
  EOS_REQUIRE(controller.save().blob == before);
}

void check_deliver() {
  auto controller = start();
  edit(controller, [](auto &state) { state.stations[0].station_class = 8; });
  const Deliver one{0, 0, kHospitalModule, false};
  setLevels(controller, 0);
  refused(controller, one, "Technology level not reached");
  setLevels(controller, 'Z');
  const char *lowEarth =
      "Deliver from Low Earth Orbit; elsewhere cargo goes by Cargoliner or "
      "Explorer";
  edit(controller, [](auto &state) { state.stations[0].location = 1; });
  refused(controller, one, lowEarth);
  edit(controller, [](auto &state) { state.stations[0].location = 0; });
  EOS_REQUIRE(controller.game().checkDeliver(one).allowed);
  EOS_REQUIRE(controller.process(Command{one}));
}

void check_place() {
  auto controller = start();
  PlaceModule place; // a Command module
  place.row = place.column = 4;
  EOS_REQUIRE(controller.game().checkPlaceModule(place).allowed);
  edit(controller, [](auto &state) { state.stations[0].location = 1; });
  refused(controller, place, "Only stations in Low Earth Orbit can be built up");
  edit(controller, [](auto &state) {
    state.stations[0].location = 0;
    state.stations[0].station_class = 7;
  });
  refused(controller, place, "No modules can be placed on a Cargoliner");
  edit(controller, [](auto &state) { state.stations[0].arrival = 1; });
  refused(controller, place, "Cargoliner in flight");
  edit(controller, [](auto &state) {
    state.stations[0].arrival = 0;
    state.stations[0].station_class = 0x20;
  });
  EOS_REQUIRE(controller.process(Command{place}));
}

void check_change_use() {
  auto controller = start();
  PlaceModule place; // a Command module, then Logistics
  place.row = place.column = 4;
  EOS_REQUIRE(controller.process(Command{place}));
  place.module = 1;
  place.column = 6;
  EOS_REQUIRE(controller.process(Command{place}));
  const ChangeUse change{0, 0, 4 * 12 + 4, UseState::kResearch, false};
  edit(controller, [](auto &state) {
    state.stations[0].station_class = 7;
    state.stations[0].arrival = 1;
  });
  refused(controller, change, "Cargoliner in flight");
  edit(controller, [](auto &state) { state.stations[0].arrival = 0; });
  EOS_REQUIRE(controller.game().checkChangeUse(change).allowed);
  EOS_REQUIRE(controller.process(Command{change}));
}

// The 12th delivery completes a Space Hospital, which counts as 24 Hospital modules, 12 of
// them in research.
void check_hospital_count() {
  auto controller = start();
  edit(controller, [](auto &state) { state.stations[0].station_class = 8; });
  const auto count = [&] {
    return controller.game().state().players[0].module_count[kHospitalModule];
  };
  const auto research = [&] {
    return controller.game()
        .state()
        .players[0]
        .research_count[kHospitalModule - eos::model::Player::kFirstCommerceType];
  };
  for (int i = 0; i < 11; ++i)
    EOS_REQUIRE(controller.process(Command{Deliver{0, 0, kHospitalModule, false}}));
  EOS_REQUIRE(count() == 0 && research() == 0);
  EOS_REQUIRE(controller.process(Command{Deliver{0, 0, kHospitalModule, false}}));
  EOS_REQUIRE(controller.game().state().stations[0].complete);
  EOS_REQUIRE(count() == 24 && research() == 12);
}

} // namespace

int main() {
  check_deliver();
  check_place();
  check_change_use();
  check_hospital_count();
  std::cout << "q_building_rules passed\n";
  return 0;
}
