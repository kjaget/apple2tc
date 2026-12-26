// NewStation command and the newStationOffer query (P11 T19; construction.md R1).
#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>

#include "../game/Controller.hpp"
#include "../game/queries/NewStation.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::NewStation;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::Megacredits;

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

Megacredits ticks(std::uint32_t value) {
  return Megacredits::from_ticks_unchecked(value);
}

std::size_t countStations(const Controller &controller, std::size_t player) {
  std::size_t count = 0;
  for (const auto &station : controller.game().state().stations)
    if (station.owner == player)
      ++count;
  return count;
}

Controller start(std::uint32_t cash_ticks) {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup()}));
  edit(controller, [&](auto &state) {
    state.players[0].cash = ticks(cash_ticks);
    state.players[0].loans = ticks(0);
  });
  return controller;
}

void check_first_station() {
  auto controller = start(3000);
  const auto &game = controller.game();
  const auto offer = eos::game::queries::newStationOffer(game, 0);
  EOS_REQUIRE(offer.canOpen && offer.reason.empty());
  EOS_REQUIRE(offer.licence == ticks(2500));
  EOS_REQUIRE(offer.slotsUsed == 1 && offer.slotsMax == 32 && offer.permits == 1);
  EOS_REQUIRE(offer.loansClear);
  const auto stations_before = game.state().stations.size();
  EOS_REQUIRE(controller.process(Command{NewStation{0, 2, 0}}));
  EOS_REQUIRE(game.state().players[0].cash == ticks(500));
  EOS_REQUIRE(game.state().stations.size() == stations_before + 1);
  const auto &station = game.state().stations.back();
  EOS_REQUIRE(station.id.value() == 1 && station.owner == 0);
  EOS_REQUIRE(eos::model::raw(station.planet) == 2 && eos::model::raw(station.planet) == 2);
  EOS_REQUIRE(station.location == 0);
  EOS_REQUIRE(countStations(controller, 0) == 2);

  // The count survives a save and a load; the permit is spent by the station.
  EOS_REQUIRE(game.newStationPermits(0) == 0);
  {
    Controller other;
    EOS_REQUIRE(static_cast<bool>(other.load(controller.save().blob)));
    EOS_REQUIRE(other.game().newStationPermits(0) == 0 && other.game().newStationPermits(1) == 1);
  }
  // A second station in the same quarter fails.
  edit(controller, [](auto &state) { state.players[0].cash = ticks(30000); });
  const auto after = eos::game::queries::newStationOffer(game, 0);
  EOS_REQUIRE(!after.canOpen && after.permits == 0 && !after.reason.empty());
  const auto before = controller.save().blob;
  EOS_REQUIRE(!controller.process(Command{NewStation{0, 2, 0}}));
  EOS_REQUIRE(controller.save().blob == before);

  // The new station accepts a module placement.
  eos::game::PlaceModule place;
  place.player = 0;
  place.station = game.state().stations.size() - 1;
  place.module = 0;
  place.row = 4;
  place.column = 4;
  EOS_REQUIRE(controller.process(Command{place}));

  // A new quarter gives a new permit.
  EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
  EOS_REQUIRE(eos::game::queries::newStationOffer(game, 0).permits == 1);
}

// Settlement sets the count to 1 + the player's TransBases; the count is saved.
void check_permits_saved_and_settled() {
  auto controller = start(3000);
  EOS_REQUIRE(controller.game().newStationPermits(0) == 1);
  edit(controller, [](auto &state) {
    state.stations[0].station_class = 0x28;
    state.play.station_permits[0] = 0;
  });
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(controller.save().blob)));
  EOS_REQUIRE(other.game().newStationPermits(0) == 0);
  EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
  EOS_REQUIRE(controller.game().newStationPermits(0) == 2);
  EOS_REQUIRE(controller.game().newStationPermits(1) == 1);
}

void check_refusals() {
  { // loan
    auto controller = start(30000);
    edit(controller, [](auto &state) { state.players[0].loans = ticks(100); });
    const auto offer = eos::game::queries::newStationOffer(controller.game(), 0);
    EOS_REQUIRE(!offer.loansClear && !offer.canOpen && !offer.reason.empty());
    const auto before = controller.save().blob;
    EOS_REQUIRE(!controller.process(Command{NewStation{0, 2, 0}}));
    EOS_REQUIRE(controller.save().blob == before);
  }
  { // cash below the licence
    auto controller = start(2499);
    const auto before = controller.save().blob;
    EOS_REQUIRE(!controller.process(Command{NewStation{0, 2, 0}}));
    EOS_REQUIRE(controller.save().blob == before);
  }
  { // not a human turn
    auto controller = start(30000);
    const auto before = controller.save().blob;
    EOS_REQUIRE(!controller.process(Command{NewStation{1, 2, 0}}));
    EOS_REQUIRE(!controller.process(Command{NewStation{2, 2, 0}}));
    EOS_REQUIRE(!controller.process(Command{NewStation{4, 2, 0}}));
    EOS_REQUIRE(controller.save().blob == before);
  }
}

void check_slots_full() {
  auto controller = start(100000);
  // 29 more stations in slots 1-29, two of the 30 with the TransBase class bit
  // (permits 1 + 2 = 3).
  edit(controller, [](auto &state) {
    for (std::size_t slot = 1; slot <= 29; ++slot)
      state.stations.push_back(eos::game::makeStationRecord(0, slot, 2, 0, 0));
    state.stations[0].station_class = 0x28;
    state.stations.back().station_class = 0x28;
    state.play.station_permits[0] = 3; // as settlement would set it
  });
  EOS_REQUIRE(countStations(controller, 0) == 30);
  EOS_REQUIRE(eos::game::queries::newStationOffer(controller.game(), 0).permits == 3);
  EOS_REQUIRE(controller.process(Command{NewStation{0, 2, 0}}));
  EOS_REQUIRE(controller.process(Command{NewStation{0, 2, 0}}));
  EOS_REQUIRE(countStations(controller, 0) == 32);
  const auto offer = eos::game::queries::newStationOffer(controller.game(), 0);
  EOS_REQUIRE(offer.slotsUsed == 32 && offer.permits == 1 && !offer.canOpen);
  EOS_REQUIRE(offer.reason == "All 32 station slots are in use");
  const auto before = controller.save().blob;
  EOS_REQUIRE(!controller.process(Command{NewStation{0, 2, 0}})); // the 33rd
  EOS_REQUIRE(controller.save().blob == before);
}

void check_locations() {
  auto controller = start(30000);
  const auto &game = controller.game();
  const auto offer = eos::game::queries::newStationOffer(game, 0);
  std::array<std::size_t, 9> per_planet{};
  std::size_t allowed = 0;
  std::size_t mars = 0;
  std::size_t phobos = 0;
  bool found_phobos = false;
  for (const auto &location : offer.locations) {
    EOS_REQUIRE(location.planet < 9 && !location.name.empty());
    ++per_planet[location.planet];
    EOS_REQUIRE(location.allowed == location.reason.empty());
    if (location.allowed) {
      ++allowed;
      EOS_REQUIRE(location.planet == 2 && location.body == 0 && location.name == "Low Earth");
    } else {
      EOS_REQUIRE(location.reason == "New stations open in Low Earth orbit");
    }
    if (location.name == "Phobos") {
      found_phobos = true;
      mars = location.planet;
      phobos = location.body;
    }
  }
  for (const auto count : per_planet)
    EOS_REQUIRE(count >= 1);
  EOS_REQUIRE(per_planet[2] >= 4); // Low Earth, Lagrnge 1, Lagrnge 2, The Moon
  EOS_REQUIRE(allowed == 1);
  EOS_REQUIRE(found_phobos && mars == 3);
  const auto before = controller.save().blob;
  EOS_REQUIRE(!controller.process(Command{NewStation{0, mars, phobos}}));
  EOS_REQUIRE(!controller.process(Command{NewStation{0, 2, 1}}));
  EOS_REQUIRE(!controller.process(Command{NewStation{0, 9, 0}}));
  EOS_REQUIRE(controller.save().blob == before);
  std::cout << "locations listed: " << offer.locations.size() << '\n';
}

} // namespace

// An advanced class in one step: at its usual place or any other, never without its needs.
void check_advanced() {
  auto controller = start(30000);
  const auto &game = controller.game();
  const auto offer = eos::game::queries::newStationOffer(game, 0, 0x0B);
  EOS_REQUIRE(offer.types.size() == 11 && offer.types[0].code == 0 && offer.types[0].allowed);
  for (const auto &type : offer.types) {
    EOS_REQUIRE(type.allowed == (type.code != 0x0F) && type.allowed == type.reason.empty());
    EOS_REQUIRE((type.cargo != 0) == (type.code != 0) && type.planet == 2);
    unsigned parts = 0; // what its cargo is
    for (const auto &part : type.parts) {
      EOS_REQUIRE(part.count != 0 && part.module >= 27 && part.module <= 37);
      parts += part.count;
    }
    EOS_REQUIRE(parts == type.cargo && (type.ore != 0) == (type.code == 0x0E));
    if (type.code == 0x0B)
      EOS_REQUIRE(type.body == 2 && type.cargo == 8); // the Catcher at Lagrange 2
    if (type.code == 0x0F)
      EOS_REQUIRE(type.reason == "Needs a completed Dry Dock");
  }
  EOS_REQUIRE(std::all_of(offer.locations.begin(), offer.locations.end(), [](const auto &place) {
    return place.allowed;
  }));

  // Refused with the game unchanged: no such class, a class modules decide, a Cargoliner, the
  // Explorer without a Dry Dock, no such place, Free Form away from Low Earth.
  const auto before = controller.save().blob;
  for (const auto &command :
       {NewStation{0, 2, 0, 0x99},
        NewStation{0, 2, 0, 0x10},
        NewStation{0, 2, 0, 0x21},
        NewStation{0, 2, 0, 7},
        NewStation{0, 2, 0, 0x0F},
        NewStation{0, 9, 0, 9},
        NewStation{0, 2, 13, 9},
        NewStation{0, 2, 2, 0}}) {
    EOS_REQUIRE(!game.checkNewStation(command).allowed);
    EOS_REQUIRE(!controller.process(Command{command}));
    EOS_REQUIRE(controller.save().blob == before);
  }

  EOS_REQUIRE(controller.process(Command{NewStation{0, 2, 2, 0x0B}}));
  const auto &station = game.state().stations.back();
  EOS_REQUIRE(station.station_class == 0x0B && station.location == 2 && !station.complete);
  EOS_REQUIRE(game.state().players[0].cash == ticks(27500) && game.newStationPermits(0) == 0);

  // The same station as opening it Free Form and choosing its class afterwards.
  auto other = start(30000);
  EOS_REQUIRE(other.process(Command{NewStation{0, 2, 0}}));
  const std::size_t index = other.game().state().stations.size() - 1;
  EOS_REQUIRE(other.process(Command{eos::game::ChooseClass{0, index, 0x0B}}));
  EOS_REQUIRE(other.save().blob == controller.save().blob);
}

int main() {
  check_advanced();
  check_first_station();
  check_permits_saved_and_settled();
  check_refusals();
  check_slots_full();
  check_locations();
  std::cout << "q_new_station passed\n";
  return 0;
}
