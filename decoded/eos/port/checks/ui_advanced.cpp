// Stations that are built from cargo and stations that travel (P11 T24): their types and places,
// what is delivered to them, their ore, and the flight plan.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>

#include "../game/queries/Advanced.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/Stations.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
using eos::model::Megacredits;
using eos::state::GameState;

constexpr std::size_t kHospitalModule = 27;

// Enough money for all that is built here, and the technologies that deliveries need.
void makeAble(GameState &state) {
  state.players[0].cash = Megacredits::from_ticks_unchecked(100000);
  state.players[0].loans = {};
  for (auto &technology : state.technologies)
    technology.level_letter[0] = 'Z';
}

std::string typeLabel(const q::ClassChoice &choice) {
  return choice.name +
      (choice.code == 0 ? std::string("##stationtype") : "##type" + std::to_string(choice.code));
}

std::string cargoLabel(const eos::game::Game &game, std::size_t module, int have, int need) {
  return q::moduleName(game, module) + " " + std::to_string(have) + "/" + std::to_string(need) +
      "##cargo";
}

// The first station becomes a Space Hospital and gets its cargo.
void checkTypeAndCargo(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeAble);
  const auto before = q::classInfo(f.game(), 0);
  EOS_REQUIRE(before && before->classChoices.size() == 18);

  // Change Type lists Free Form and the ten advanced types, not what modules decide.
  EOS_REQUIRE(f.click("Change Type") && f.ui.modal == fe::Modal::ChangeStation);
  std::size_t listed = 0;
  const q::ClassChoice *hospital = nullptr;
  for (const auto &choice : before->classChoices) {
    const bool offered = choice.code != 7 && choice.code < 0x20;
    EOS_REQUIRE(f.drawn(typeLabel(choice)) == offered);
    listed += offered ? 1 : 0;
    if (choice.code == 8 && choice.allowed)
      hospital = &choice;
  }
  EOS_REQUIRE(listed == 11 && hospital != nullptr);
  EOS_REQUIRE(!f.enabled("Change##changeStation")); // nothing is changed yet
  EOS_REQUIRE(f.click(typeLabel(*hospital)) && f.click("Change##changeStation"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.status.empty());
  const auto after = q::classInfo(f.game(), 0);
  EOS_REQUIRE(after && after->className != before->className && after->className == hospital->name);
  EOS_REQUIRE(after->classCode == 8);

  // It has no grid, no Shift and no modules to place, but the cargo it takes: one at a press, for
  // its price.
  EOS_REQUIRE(!f.drawn("##Shift Up") && !f.drawn("cell:0") && !f.drawn("All##group"));
  EOS_REQUIRE(after->deliverable.size() == 1 && after->deliverable[0].module == kHospitalModule);
  EOS_REQUIRE(
      after->cargo[0].needed == 12 && f.drawn(cargoLabel(f.game(), kHospitalModule, 0, 12)));
  EOS_REQUIRE(f.enabled("Change Type"));
  const std::string deliver = "Deliver##deliver27";
  const auto cash = f.game().state().players[0].cash.ticks();
  EOS_REQUIRE(f.click(deliver) && f.ui.status.empty());
  EOS_REQUIRE(q::classInfo(f.game(), 0)->cargo[0].delivered == 1);
  EOS_REQUIRE(f.drawn(cargoLabel(f.game(), kHospitalModule, 1, 12)));
  EOS_REQUIRE(
      f.game().state().players[0].cash.ticks() + after->deliverable[0].price.ticks() == cash);

  // The first delivery fixes the type. It does not travel.
  EOS_REQUIRE(!f.drawn("Change Type") && !f.drawn("Flight Plan"));
  EOS_REQUIRE(!q::classInfo(f.game(), 0)->cargoliner);

  // A module of its cargo that stands on another station goes to it, alone or with its kind.
  f.edit([](GameState &state) {
    state.stations.push_back(eos::game::makeStationRecord(0, 1, 2, 0, 0));
  });
  const std::size_t source = f.game().state().stations.size() - 1;
  for (const auto &[module, column] :
       {std::pair(0, 1), std::pair(8, 3), std::pair(8, 5)}) // Command, Long Connectors
    f.send(
        fe::place(0, source, 5, column, module, eos::game::construction::Rotation::kZero, false));
  const std::size_t first = f.place(source, kHospitalModule);
  const std::size_t second = f.place(source, kHospitalModule);
  f.place(source, kHospitalModule);
  f.ui.station = source;
  f.frames(2);
  // What its modules decide is no type to choose, and it takes more to make it a Cargoliner.
  EOS_REQUIRE(
      !f.drawn("Change Type") && f.click("Details") && f.ui.modal == fe::Modal::StationType);
  EOS_REQUIRE(
      f.drawn("Make it a Cargoliner") && !f.enabled("Make it a Cargoliner") && f.click("Close"));
  EOS_REQUIRE(f.click("cell:" + std::to_string(first)) && f.ui.module == kHospitalModule);
  EOS_REQUIRE(f.enabled("Deliver all 3##deliverPlacedAll"));
  EOS_REQUIRE(f.click("Deliver this one##deliverPlaced") && f.ui.status == "Delivered 1 of 1");
  EOS_REQUIRE(q::classInfo(f.game(), 0)->cargo[0].delivered == 2);
  EOS_REQUIRE(
      f.click("cell:" + std::to_string(second)) && f.click("Deliver all 2##deliverPlacedAll"));
  EOS_REQUIRE(
      f.ui.status == "Delivered 2 of 2" && q::classInfo(f.game(), 0)->cargo[0].delivered == 4);
  EOS_REQUIRE(!f.drawn("Deliver this one##deliverPlaced") && f.drawn("##Shift Up"));

  // The rest of it.
  f.ui.station = 0;
  f.frames(2);
  for (int have = 5; have <= 12; ++have)
    EOS_REQUIRE(f.click(deliver) && f.drawn(cargoLabel(f.game(), kHospitalModule, have, 12)));
  EOS_REQUIRE(f.game().state().stations[0].complete);
  EOS_REQUIRE(!f.drawn(deliver) && f.drawn("All of it is here.") && f.drawn("COMPLETE"));
}

// A new station of a type at a place, and what it can still become before the first delivery.
void checkNewStation(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeAble);
  const std::size_t made = f.game().state().stations.size();
  EOS_REQUIRE(f.click("New Station") && f.ui.modal == fe::Modal::NewStation);
  EOS_REQUIRE(
      f.click("Cancel") && f.ui.modal == fe::Modal::None &&
      f.game().state().stations.size() == made);
  EOS_REQUIRE(f.click("New Station"));
  EOS_REQUIRE(f.click("Free Form##stationtype") && f.ui.newStationClass == 0);
  // A type goes to its usual place; another one can be chosen. Free Form goes back to the low
  // orbit.
  EOS_REQUIRE(
      f.click("Catcher##type11") && f.click("Mars##newworld") && f.click("Free Form##stationtype"));
  EOS_REQUIRE(f.ui.newStationClass == 0 && f.ui.newStationPlanet == 2 && f.ui.newStationBody == 0);
  EOS_REQUIRE(
      f.click("Catcher##type11") && f.ui.newStationClass == 11 && f.ui.newStationPlanet == 2 &&
      f.ui.newStationBody == 2);
  EOS_REQUIRE(f.click("Mars##newworld") && f.ui.newStationPlanet == 3);
  EOS_REQUIRE(f.click("Settlement##type10") && f.ui.newStationClass == 10);
  // Another world begins with the first place there that such a station can have.
  const auto places = q::newStationOffer(f.game(), 0, 10).locations;
  const auto first = std::find_if(places.begin(), places.end(), [](const auto &place) {
    return place.planet == 4 && place.allowed;
  });
  EOS_REQUIRE(f.click("Mars##newworld") && f.click("Deimos##newplace") && f.ui.newStationBody == 2);
  EOS_REQUIRE(
      first != places.end() && first->body != 2 && f.click("Jupiter##newworld") &&
      f.ui.newStationBody == first->body);
  EOS_REQUIRE(
      f.click("Mars##newworld") && f.click("Phobos##newplace") && f.ui.newStationPlanet == 3 &&
      f.ui.newStationBody == 1);
  f.ui.cell = 52;
  f.ui.module = 9;
  EOS_REQUIRE(f.click("Launch##newStation") && f.ui.modal == fe::Modal::None);
  // The new one is shown, with nothing chosen in it, and one can go back to another.
  EOS_REQUIRE(f.game().state().stations.size() == made + 1 && f.ui.station == made);
  EOS_REQUIRE(f.ui.cell == fe::UiState::kNoCell && !f.ui.module);
  f.ui.station = 0;
  f.frames(3);
  EOS_REQUIRE(f.ui.station == 0);
  f.ui.station = made;
  f.frames(3);
  const auto is = [&](int code, std::size_t planet, std::size_t body) {
    const auto &station = f.game().state().stations[made];
    return station.station_class == code && static_cast<std::size_t>(station.planet) == planet &&
        station.location == body;
  };
  EOS_REQUIRE(is(10, 3, 1));

  // The next one begins with the same choice as the first, and Change Type with what the station
  // is.
  EOS_REQUIRE(
      f.click("New Station") && f.ui.newStationClass == 0 && f.ui.newStationPlanet == 2 &&
      f.ui.newStationBody == 0);
  EOS_REQUIRE(f.click("Cancel") && f.click("Change Type"));
  EOS_REQUIRE(f.ui.newStationClass == 10 && f.ui.newStationPlanet == 3 && f.ui.newStationBody == 1);
  EOS_REQUIRE(f.click("Cancel"));

  EOS_REQUIRE(
      f.click("Change Type") && f.click("Ore Mine##type20") && f.click("Change##changeStation"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.game().state().stations[made].station_class == 20);
  EOS_REQUIRE(f.click("Change Type") && f.click("Mars##newworld") && f.click("Deimos##newplace"));
  EOS_REQUIRE(f.click("Change##changeStation") && is(20, 3, 2));
  EOS_REQUIRE(f.click("Change Type") && f.click("Space Hospital##type8"));
  EOS_REQUIRE(f.click("Cancel") && is(20, 3, 2)); // Cancel changes nothing
  EOS_REQUIRE(f.click("Change Type") && f.click("Space Hospital##type8"));
  EOS_REQUIRE(f.click("Change##changeStation") && is(8, 2, 0));
}

// The player's station of that name.
std::size_t named(const UiFixture &f, const std::string &name) {
  const auto &stations = f.game().state().stations;
  const auto found = std::find_if(stations.begin(), stations.end(), [&](const auto &station) {
    return station.owner == 0 && station.name == name;
  });
  EOS_REQUIRE(found != stations.end());
  return static_cast<std::size_t>(found - stations.begin());
}

void show(UiFixture &f, const std::string &name) {
  f.ui.station = named(f, name);
  f.frames(3);
}

// Every station of a game with one of each sort: its card scrolls into view, and its side has a
// line for each cargo.
void checkEveryStation(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kCargo);
  std::size_t ofCargo = 0;
  for (const auto &station : q::stations(f.game(), 0)) {
    f.ui.station = station.index;
    f.frames(3);
    const std::string card = eos::app::stationLabel(f.game(), station.index) + "  " +
        station.className + "###station:" + std::to_string(station.index);
    ImVec2 lo, hi;
    EOS_REQUIRE(
        f.headless.bounds(card, lo, hi) && lo.y > 0.0f && hi.y < ImGui::GetIO().DisplaySize.y);
    const auto info = q::classInfo(f.game(), station.index);
    EOS_REQUIRE(info.has_value() && f.drawn("cell:0") == !info->build);
    if (!info->build)
      continue;
    ++ofCargo;
    for (const auto &line : info->cargo) {
      if (line.needed == 0)
        continue; // not a cargo of this type
      EOS_REQUIRE(f.drawn(cargoLabel(f.game(), line.module, line.delivered, line.needed)));
      EOS_REQUIRE(
          f.drawn("Deliver##deliver" + std::to_string(line.module)) ==
          (line.delivered < line.needed));
    }
  }
  EOS_REQUIRE(ofCargo == 10);

  // What becomes of the ore: who holds it up, how much there is, and that it can be lost.
  show(f, "Eden");
  EOS_REQUIRE(f.drawn("The colony gets no ore until a Fabrication Plant is complete."));
  f.edit([&](GameState &state) {
    auto &foundry = state.stations[named(f, "Foundry")];
    foundry.delivery_counters[0] = 32;
    foundry.complete = true;
  });
  for (const char *name : {"Eden", "Tycho", "Net One", "Smelter", "Foundry"}) {
    show(f, name);
    EOS_REQUIRE(f.drawn(
        "The colony gets 1 unit a quarter: 28 more quarters to 40. It is held up by: Ore Mine and Catcher."));
  }
  f.edit([&](GameState &state) { state.stations[named(f, "Eden")].ore_units = 40; });
  show(f, "Eden");
  EOS_REQUIRE(f.drawn("The colony has its 40 units of ore."));
  f.edit([&](GameState &state) { state.stations[named(f, "Eden")].station_class = 0; });
  show(f, "Tycho");
  EOS_REQUIRE(f.drawn("No Space Colony is being built here: the ore is lost."));
}

// Of two unfinished Space Colonies at a planet the first gets all the ore, and the other one waits.
void checkTwoColonies(const Setting &setting) {
  const std::string alone = "The colony gets no ore yet: it takes all four kinds of station.";
  const std::string waits = "Another Space Colony here gets all the ore until it is complete.";
  UiFixture f(setting);
  f.start();
  f.edit([](GameState &state) {
    auto &first = state.stations.front();
    first.station_class = 0x0E;
    first.complete = false;
    first.ore_units = 12;
    auto second = first;
    second.id = eos::model::StationId(1);
    second.name = "Second";
    second.ore_units = 0;
    state.stations.push_back(second);
  });
  EOS_REQUIRE(f.ui.station == 0 && f.drawn(alone) && !f.drawn(waits) && f.drawn("12/40"));
  show(f, "Second");
  EOS_REQUIRE(f.drawn(waits) && !f.drawn(alone) && f.drawn("0/40"));
  f.edit([](GameState &state) { state.stations.front().complete = true; });
  show(f, "Second");
  EOS_REQUIRE(f.drawn(alone) && !f.drawn(waits));
}

// The flight plans of a Cargoliner that is here, one that is on its way, and an Explorer.
void checkFlight(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kCargo);
  const std::size_t docked = named(f, "Ares One");
  EOS_REQUIRE(q::classInfo(f.game(), docked)->cargoliner->state != q::LinerState::kInFlight);

  show(f, "Luna Gate");
  EOS_REQUIRE(q::classInfo(f.game(), f.ui.station)->cargoliner->state == q::LinerState::kInFlight);
  EOS_REQUIRE(f.click("Flight Plan") && f.ui.modal == fe::Modal::Flight);
  EOS_REQUIRE(!f.drawn("Launch##flight") && !f.drawn("Stop being a Cargoliner"));
  EOS_REQUIRE(f.click("Close") && f.ui.modal == fe::Modal::None);

  show(f, "Argo");
  EOS_REQUIRE(f.click("Flight Plan") && f.drawn("Launch##flight"));
  EOS_REQUIRE(
      !f.drawn("FUEL") &&
      !f.drawn("Stop being a Cargoliner")); // it needs none, and stays what it is
  EOS_REQUIRE(f.click("Cancel"));

  show(f, "Ares One");
  f.ui.cargoPlanet = f.ui.cargoBody = 0; // nothing was chosen yet
  EOS_REQUIRE(f.click("Flight Plan") && f.drawn("FUEL") && f.drawn("Launch##flight"));
  // It begins with the nearest of the other places.
  const auto here = q::classInfo(f.game(), docked);
  const q::FlightDestination *nearest = nullptr;
  for (const auto &one : here->cargoliner->destinations) {
    const bool there = one.planet == here->location.planet && one.body == here->location.body;
    if (!there && one.eta && (nearest == nullptr || *one.eta < *nearest->eta))
      nearest = &one;
  }
  EOS_REQUIRE(
      nearest != nullptr && f.ui.cargoPlanet == nearest->planet && f.ui.cargoBody == nearest->body);
  EOS_REQUIRE(f.click("Jupiter##newworld") && f.ui.cargoPlanet == 4);
  EOS_REQUIRE(f.click("Europa##newplace") && f.ui.cargoBody == 3);
  EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::None && f.click("Flight Plan"));
  EOS_REQUIRE(f.ui.cargoPlanet == 4 && f.ui.cargoBody == 3); // what was chosen stays
  EOS_REQUIRE(f.click("Launch##flight") && f.ui.modal == fe::Modal::None);
  const auto info = q::classInfo(f.game(), docked);
  EOS_REQUIRE(info->cargoliner->state == q::LinerState::kInFlight);
  EOS_REQUIRE(info->location.planet == 4 && info->location.body == 3);
}

// A Cargoliner that is here becomes a station of modules again, and the other way round.
void checkCargoliner(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kCargo);
  show(f, "Ares One");
  const auto code = [&] { return f.game().state().stations[f.ui.station].station_class; };
  EOS_REQUIRE(code() == 7 && f.click("Flight Plan") && f.click("Stop being a Cargoliner"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && code() >= 0x20);
  // It takes a Propulsion Unit that is at work, and a completed Dry Dock, which this player has.
  constexpr std::size_t kPropulsion = 38;
  show(f, "Outpost"); // its grid is empty
  f.edit([&](GameState &state) {
    makeAble(state);
    for (const std::size_t module :
         {std::size_t{0}, std::size_t{8}, kPropulsion}) // up here with the shuttles
      state.players[0].ready_stock[module] = 1;
  });
  for (const auto &[module, column] : {std::pair(0, 1), std::pair(8, 3)}) // Command, Long Connector
    f.send(fe::place(
        0, f.ui.station, 5, column, module, eos::game::construction::Rotation::kZero, false));
  const std::size_t cell = f.place(f.ui.station, kPropulsion);
  f.frames(2);
  EOS_REQUIRE(
      f.click("Details") && f.drawn("Make it a Cargoliner") && !f.enabled("Make it a Cargoliner") &&
      f.click("Close"));
  f.edit([&](GameState &state) {
    state.stations[f.ui.station].state_cells[cell] &= 0x0FU;
  }); // switched on
  EOS_REQUIRE(f.click("Details") && f.drawn("It has all that it takes."));
  EOS_REQUIRE(f.click("Make it a Cargoliner") && f.ui.modal == fe::Modal::None && code() == 7);
}

// A dialog about a station closes when the station is gone, as it may be when the next quarter of a
// network game begins.
void checkGone(const Setting &setting) {
  const std::pair<const char *, fe::Modal> kDialogs[] = {
      {"Eden", fe::Modal::ChangeStation},
      {"Ares One", fe::Modal::Flight},
      {"Luna Gate", fe::Modal::StationType}};
  for (const auto &[name, dialog] : kDialogs) {
    UiFixture f(setting);
    f.start(Demo::kCargo);
    show(f, name);
    f.ui.modal = dialog;
    f.frames(3);
    EOS_REQUIRE(f.ui.modal == dialog);
    f.edit([](GameState &state) { state.stations.clear(); });
    EOS_REQUIRE(f.ui.modal == fe::Modal::None);
  }
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkTypeAndCargo(setting);
    checkNewStation(setting);
    checkEveryStation(setting);
    checkTwoColonies(setting);
    checkFlight(setting);
    checkCargoliner(setting);
    checkGone(setting);
  });
  std::cout << "ui_advanced passed\n";
  return 0;
}
