// The Stations page with the bar and the foot of the game (P11 T9): modules are placed and
// switched, stations are founded and named. The grid itself is in ui_station_grid.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../frontend/Format.hpp"
#include "../game/queries/Advanced.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/Research.hpp"
#include "../game/queries/Stations.hpp"
#include "../game/queries/TopBar.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;
using eos::model::Megacredits;
using eos::state::GameState;

void makeRich(GameState &state) {
  state.players[0].cash = Megacredits::from_ticks_unchecked(200000);
  state.players[0].loans = {};
}

std::string cellLabel(std::size_t cell) {
  return "cell:" + std::to_string(cell);
}

eos::game::Command place(
    std::size_t station,
    std::size_t module,
    std::size_t row,
    std::size_t column,
    unsigned rotation) {
  return fe::place(0, station, row, column, module, static_cast<Rotation>(rotation), false);
}

// Places the module that is chosen in the list by a press on the grid, turned as it fits. Returns
// its cell.
std::size_t placeByClick(UiFixture &f) {
  const std::size_t module = *f.ui.module;
  for (int turn = 0; turn < 4; ++turn) {
    for (std::size_t cell = 0; cell < 144; ++cell) {
      const auto command =
          place(f.ui.station, module, cell / 12, cell % 12, static_cast<unsigned>(f.ui.rotation));
      if (!f.game().checkPlaceModule(std::get<eos::game::PlaceModule>(command)).allowed)
        continue;
      EOS_REQUIRE(f.click(cellLabel(cell)));
      const auto grid = q::grid(f.game(), f.ui.station);
      EOS_REQUIRE(grid[cell].module == module && grid[cell].anchor == cell && f.ui.cell == cell);
      return cell;
    }
    const auto before = f.ui.rotation;
    EOS_REQUIRE(f.click("Turn   (R)##rotate") && f.ui.rotation != before);
  }
  EOS_REQUIRE(false);
  return 0;
}

// A small station with what its modules live on, and Weather Centers (module 13): the first list
// has three of them, the second one.
//
// A spine on row 5: Command (5,1)-(5,2), Long Connectors (5,3)-(5,4) and (5,5)-(5,6).
// Their points: Command left, up and down on (5,1), right on (5,2); each Long Connector
// left, up and down on its first cell, up, right and down on its second. The modules
// with one left point hang off it: rotation 1 turns that point up (the module runs down
// from its anchor on row 6), rotation 3 turns it down (on row 4); Life A (left and right)
// at rotation 1 points up and down.
struct Step {
  std::size_t module, cell;
  unsigned rotation;
};
constexpr std::size_t kWeather = 13;
const std::vector<Step> kThreeCenters = {
    {0, 61, 0}, // Command (5,1)
    {8, 63, 0}, // Long Connector (5,3), left to the Command's right
    {8, 65, 0}, // Long Connector (5,5)
    {1, 75, 1}, // Logistics (6,3)-(7,3), up to (5,3)
    {2, 76, 1}, // Station Power (6,4)-(7,4), up to (5,4)
    {6, 77, 1}, // Galley & Gym (6,5)-(7,5), up to (5,5)
    {3, 51, 1}, // Life A (4,3), down to (5,3)
    {3, 52, 1}, // Life A (4,4), down to (5,4)
    {kWeather, 53, 3}, // Weather Center (4,5), down to (5,5)
    {kWeather, 54, 3}, // Weather Center (4,6), down to (5,6)
    {kWeather, 78, 1}}; // Weather Center (6,6), up to (5,6)
const std::vector<Step> kOneCenter = {
    {0, 61, 0},
    {8, 63, 0},
    {8, 65, 0},
    {1, 75, 1},
    {2, 76, 1},
    {6, 77, 1},
    {3, 51, 1},
    {kWeather, 53, 3}};

// The support modules are placed switched off (T3a), and then switched on.
void buildStation(UiFixture &f, std::size_t station, const std::vector<Step> &steps) {
  for (const auto &step : steps)
    f.send(place(station, step.module, step.cell / 12, step.cell % 12, step.rotation));
  const auto cells = q::grid(f.game(), station);
  for (const std::size_t support : {2U, 3U, 6U}) {
    const auto found = std::find_if(cells.begin(), cells.end(), [&](const auto &cell) {
      return cell.module == support && cell.anchor.has_value();
    });
    EOS_REQUIRE(found != cells.end());
    for (const auto &command :
         fe::changeUse(0, station, *found->anchor, UseState::kResearch, fe::UseScope::kStation))
      f.send(command);
  }
  f.frames(2);
}

void checkPlaceAndUse(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  EOS_REQUIRE(
      f.enabled("Next Quarter") && f.enabled("Stations") && f.enabled("cell:0") &&
      f.enabled("cell:143") && f.enabled("New Station"));
  EOS_REQUIRE(
      f.drawn("Choose a module, then a place on the grid.") && !f.drawn("Turn   (R)##rotate"));

  // The Command module, from the list to the grid. It costs its price.
  EOS_REQUIRE(
      f.click("Command") && f.ui.module == 0U && f.drawn("COMMAND") &&
      f.drawn("Placing it buys it"));
  const auto price = q::catalogue(f.game(), 0)[0].price;
  const auto cash = f.game().state().players[0].cash;
  EOS_REQUIRE(f.click("cell:52"));
  const auto grid = q::grid(f.game(), 0);
  EOS_REQUIRE(grid[52].module == 0U && grid[52].anchor == 52U && grid[53].anchor == 52U);
  EOS_REQUIRE(
      cash.ticks() - f.game().state().players[0].cash.ticks() == price.ticks() &&
      f.drawn(fe::money(f.game().state().players[0].cash)));
  // A press on any of its cells chooses it.
  f.ui.cell = fe::UiState::kNoCell;
  EOS_REQUIRE(f.click("cell:53") && f.ui.cell == 52 && f.ui.module == 0U);
  // It has no use, so there is nothing to switch.
  EOS_REQUIRE(
      f.drawn("Placed; always on.") && !f.drawn("This one##scope") && !f.drawn("PLACE") &&
      !f.drawn("Turn   (R)##rotate"));

  // What the commerce module lives on: Logistics and Station Power (the Command is placed).
  f.send(place(0, 1, 4, 6, 0));
  f.send(place(0, 2, 3, 4, 3));
  // The list shows one group or all.
  EOS_REQUIRE(
      f.click("ENG##group") && f.ui.moduleGroup == q::ModuleGroup::kEnergy &&
      f.drawn("ENG##group##on"));
  EOS_REQUIRE(f.enabled("Solar Collector") && !f.drawn("Command"));
  // A commerce module is placed with the use that is chosen, at first Commerce.
  EOS_REQUIRE(f.click("Solar Collector") && f.ui.module == 9U && f.drawn("PLACE"));
  EOS_REQUIRE(
      f.enabled("Research##placeas") && f.drawn("Commerce##placeas##on") &&
      f.enabled("Inactive##placeas"));
  const auto first = placeByClick(f);
  EOS_REQUIRE(f.ui.status.empty() && q::grid(f.game(), 0)[first].use == UseState::kCommerce);
  EOS_REQUIRE(q::commerceRows(f.game(), 0)[0].count == 1);
  // Now it is chosen, with its switch.
  EOS_REQUIRE(
      f.drawn("Commerce##use##on") && f.enabled("Research##use") && f.enabled("Inactive##use") &&
      !f.drawn("PLACE"));
  EOS_REQUIRE(
      f.drawn("This one##scope##on") && f.enabled("All here##scope") &&
      f.enabled("All stations##scope"));
  EOS_REQUIRE(
      f.click("Research##use") && f.ui.status.empty() && f.drawn("Research##use##on") &&
      !f.drawn("Commerce##use##on"));
  EOS_REQUIRE(q::grid(f.game(), 0)[first].use == UseState::kResearch);

  // Another one: a press in the list lets go of the placed one. "Inactive" places the original's
  // way.
  EOS_REQUIRE(f.click("Solar Collector") && f.drawn("PLACE") && !f.drawn("This one##scope"));
  EOS_REQUIRE(
      f.click("Inactive##placeas") && f.ui.placeUse == UseState::kInactive &&
      f.drawn("Inactive##placeas##on"));
  const auto second = placeByClick(f);
  EOS_REQUIRE(
      second != first && q::grid(f.game(), 0)[second].use == UseState::kInactive &&
      f.drawn("Inactive##use##on"));
  EOS_REQUIRE(q::grid(f.game(), 0)[first].use == UseState::kResearch);
  EOS_REQUIRE(f.click("All##group") && !f.ui.moduleGroup && f.drawn("Command"));
}

// A support module that cannot be switched on says why, when it is placed and when it is switched
// (construction.md R4, op 48).
void checkActivationReason(const Setting &setting) {
  const std::string reason = "Did not activate.. Need to place Command and Logistics modules";
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  // Station Power alone, to be placed as Support where kThreeCenters puts it.
  EOS_REQUIRE(f.ui.placeSupportUse == UseState::kResearch);
  constexpr std::size_t kPower = 76;
  f.ui.module = 2;
  f.ui.rotation = Rotation::kQuarter;
  f.frames(2);
  EOS_REQUIRE(
      f.drawn("Support##placeas##on") && f.enabled("Inactive##placeas") &&
      !f.drawn("Commerce##placeas"));
  EOS_REQUIRE(f.click(cellLabel(kPower)) && q::grid(f.game(), 0)[kPower].module == 2U);
  EOS_REQUIRE(
      q::grid(f.game(), 0)[kPower].use == UseState::kInactive &&
      f.ui.status == "Placed; " + reason && f.drawn(f.ui.status));
  EOS_REQUIRE(
      f.click(cellLabel(kPower)) && f.drawn("Inactive##use##on") && f.enabled("Support##use") &&
      !f.drawn("Commerce##use"));
  EOS_REQUIRE(
      f.click("Support##use") && f.ui.status == "Not changed on E 100: " + reason &&
      f.drawn(f.ui.status));
  // With the Command and Logistics there the same press switches it on.
  f.send(place(0, 8, 5, 3, 0)); // Long Connector (5,3), down to the Station Power
  f.send(place(0, 0, 5, 1, 0)); // Command
  f.send(place(0, 1, 6, 3, 1)); // Logistics
  EOS_REQUIRE(f.click(cellLabel(kPower)) && f.click("Support##use") && f.ui.status.empty());
  EOS_REQUIRE(
      q::grid(f.game(), 0)[kPower].use == UseState::kResearch && f.drawn("Support##use##on"));
  // A Life A that is placed as Support is on at once.
  f.ui.module = 3;
  f.ui.cell = fe::UiState::kNoCell;
  f.ui.rotation = Rotation::kQuarter;
  EOS_REQUIRE(f.click("cell:51") && q::grid(f.game(), 0)[51].module == 3U && f.ui.status.empty());
  EOS_REQUIRE(q::grid(f.game(), 0)[51].use == UseState::kResearch && f.drawn("Support##use##on"));

  // Used over what there is, on the station's card (playtest).
  const auto info = q::stations(f.game(), 0).front();
  EOS_REQUIRE(info.power.use > 0 && info.power.have > info.power.use);
  for (const auto &[name, line] :
       {std::pair("LIFE", info.life),
        std::pair("GALLEY", info.galleyGym),
        std::pair("POWER", info.power)})
    EOS_REQUIRE(
        f.drawn(name) && f.drawn(std::to_string(line.use) + "/" + std::to_string(line.have)));
  EOS_REQUIRE(f.drawn(std::to_string(info.crew)));

  // A Long Connector has no use (playtest: it said "Research"), and a right click opens no menu for
  // it but turns the module that is to be placed.
  EOS_REQUIRE(
      q::allowedUses(8).empty() && f.click("cell:63") && f.ui.module == 8U && f.ui.cell == 63);
  EOS_REQUIRE(
      f.drawn("Placed; always on.") && !f.drawn("This one##scope") && !f.drawn("Research##use") &&
      !f.drawn("Research##placeas"));
  const auto rotation = f.ui.rotation;
  f.rightClick("cell:63");
  EOS_REQUIRE(
      !f.drawn("Research##menu:one") && !f.drawn("Commerce##menu:one") &&
      f.ui.rotation != rotation);
}

// What technology a module still needs; nothing once it is reached, or when none is needed.
void checkNeeds(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  const std::string missing = "Needs Energy A 30, you have A 00";
  for (const bool reached : {false, true}) {
    f.edit([&](GameState &state) { state.technologies[0].level_progress[0] = reached ? 50 : 0; });
    f.ui.module = 10; // Energy Platform
    f.frames(2);
    EOS_REQUIRE(
        q::catalogue(f.game(), 0)[10].available == reached && f.drawn(missing) == !reached &&
        f.drawn("Placing it buys it") == reached);
    EOS_REQUIRE(f.drawn("Energy A 30") == !reached); // in the list, with a lock
  }
  f.ui.module = 9; // Solar Collector
  f.frames(2);
  EOS_REQUIRE(
      !q::catalogue(f.game(), 0)[9].need && f.drawn("Placing it buys it") && !f.drawn(missing));
}

std::size_t countUse(const UiFixture &f, std::size_t station, UseState use) {
  const auto cells = q::grid(f.game(), station);
  std::size_t count = 0;
  for (std::size_t i = 0; i < cells.size(); ++i)
    count += cells[i].module == kWeather && cells[i].anchor == i && cells[i].use == use ? 1 : 0;
  return count;
}

// The switch, from the menu of a right click and in the inspector: one module, all of its type
// here, all that the player has. Nothing else changes.
void checkScopes(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  // Station A: support and three Weather Centers. Station B: support and one.
  buildStation(f, 0, kThreeCenters);
  constexpr std::size_t kFirst = 53, kSecond = 54, kThird = 78;
  f.send(eos::game::Command{eos::game::NewStation{0, 2, 0}});
  const std::size_t b = q::stations(f.game(), 0).back().index;
  EOS_REQUIRE(b != 0);
  buildStation(f, b, kOneCenter);
  EOS_REQUIRE(countUse(f, 0, UseState::kInactive) == 3 && countUse(f, b, UseState::kInactive) == 1);
  const auto commerce = [&] { return q::commerceRows(f.game(), 0)[3].count; };
  const auto research = [&] { return q::researchRows(f.game(), 0)[3].count; };
  EOS_REQUIRE(commerce() == 0 && research() == 0);
  // The modules of other types, which no press below may change.
  const auto others = [&](std::size_t station) {
    std::vector<std::pair<std::size_t, UseState>> result;
    const auto cells = q::grid(f.game(), station);
    for (std::size_t i = 0; i < cells.size(); ++i) {
      if (cells[i].module && *cells[i].module != kWeather && cells[i].anchor == i)
        result.emplace_back(i, cells[i].use);
    }
    return result;
  };
  const auto othersA = others(0), othersB = others(b);
  EOS_REQUIRE(othersA.size() == 8 && othersB.size() == 7);
  const auto same = [&] {
    return others(0) == othersA && others(b) == othersB && f.ui.status.empty();
  };

  // A right click opens the menu, named after the type.
  f.ui.station = 0;
  f.frames(2);
  f.rightClick(cellLabel(kFirst));
  EOS_REQUIRE(f.ui.module == kWeather && f.ui.cell == kFirst && f.drawn("WEATHER CENTER"));
  for (const char *row : {"one", "here", "all"}) {
    for (const char *use : {"Research", "Commerce", "Inactive"})
      EOS_REQUIRE(f.enabled(std::string(use) + "##menu:" + row));
  }
  EOS_REQUIRE(f.drawn("Inactive##menu:one##on") && f.click("Commerce##menu:one"));
  EOS_REQUIRE(
      commerce() == 1 && countUse(f, 0, UseState::kCommerce) == 1 &&
      q::grid(f.game(), 0)[kFirst].use == UseState::kCommerce);
  EOS_REQUIRE(f.drawn("Commerce##use##on")); // the inspector follows
  EOS_REQUIRE(!f.drawn("Commerce##menu:one") && same()); // the menu has closed

  f.rightClick(cellLabel(kSecond));
  EOS_REQUIRE(f.ui.cell == kSecond && f.click("Commerce##menu:here"));
  EOS_REQUIRE(
      commerce() == 3 && countUse(f, 0, UseState::kCommerce) == 3 &&
      countUse(f, b, UseState::kInactive) == 1 && same());

  // Esc closes the menu, and nothing is switched.
  f.rightClick(cellLabel(kSecond));
  EOS_REQUIRE(f.drawn("Research##menu:all"));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(!f.drawn("Research##menu:all") && commerce() == 3);

  // The same in the inspector.
  EOS_REQUIRE(f.click(cellLabel(kThird)) && f.drawn("Commerce##use##on"));
  EOS_REQUIRE(f.click("All stations##scope") && commerce() == 3 && f.click("Research##use"));
  EOS_REQUIRE(commerce() == 0 && research() == 4 && f.drawn("Research##use##on") && same());
  EOS_REQUIRE(countUse(f, 0, UseState::kResearch) == 3 && countUse(f, b, UseState::kResearch) == 1);
  EOS_REQUIRE(f.click("This one##scope") && f.click("Inactive##use"));
  EOS_REQUIRE(
      countUse(f, 0, UseState::kInactive) == 1 && research() == 3 && f.drawn("Inactive##use##on") &&
      same());
  EOS_REQUIRE(f.click("All here##scope") && f.click("Commerce##use"));
  EOS_REQUIRE(
      countUse(f, 0, UseState::kCommerce) == 3 && countUse(f, b, UseState::kResearch) == 1 &&
      same());

  // How far the station is on its way to a type.
  EOS_REQUIRE(
      f.click("Details") && f.ui.modal == fe::Modal::StationType && f.click("Close") &&
      f.ui.modal == fe::Modal::None);

  // On a station in flight nothing is switched; the modules of the others can be.
  f.start(Demo::kCargo);
  for (const auto &station : q::stations(f.game(), 0)) {
    const auto info = q::classInfo(f.game(), station.index);
    if (!info || !info->cargoliner || info->build ||
        info->cargoliner->state != q::LinerState::kInFlight)
      continue;
    const auto cells = q::grid(f.game(), station.index);
    const auto found = std::find_if(cells.begin(), cells.end(), [](const auto &cell) {
      return cell.module && q::allowedUses(*cell.module).size() == 3;
    });
    EOS_REQUIRE(found != cells.end());
    f.ui.station = station.index;
    f.frames(3);
    f.rightClick(cellLabel(*found->anchor));
    EOS_REQUIRE(
        f.drawn("Commerce##menu:one") && !f.enabled("Commerce##menu:one") &&
        !f.enabled("Commerce##menu:here") && f.enabled("Commerce##menu:all"));
    return;
  }
  EOS_REQUIRE(false);
}

// A new station for modules. Its types and places are in ui_advanced.
void checkNewStation(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  const std::size_t before = q::stations(f.game(), 0).size();
  EOS_REQUIRE(
      f.click("New Station") && f.ui.modal == fe::Modal::NewStation &&
      f.drawn("It begins with an empty grid."));
  // The cards tell what a type does and needs, except for the one that is nothing yet.
  f.pointAt("Dry Dock##type9");
  EOS_REQUIRE(f.tip());
  f.pointAt("Free Form##stationtype");
  EOS_REQUIRE(!f.tip());
  // Modules can be placed at the Earth only, so far. A press on another world does nothing.
  EOS_REQUIRE(
      f.enabled("Earth##newworld") && f.drawn("Low Earth##newplace##on") &&
      f.drawn("Mars##newworld") && !f.enabled("Mars##newworld"));
  f.clickAt(f.middleOf("Mars##newworld"));
  EOS_REQUIRE(
      f.ui.newStationPlanet == 2 && f.ui.newStationBody == 0 &&
      q::stations(f.game(), 0).size() == before);
  EOS_REQUIRE(
      f.click("Launch##newStation") && f.ui.modal == fe::Modal::None && f.ui.status.empty());
  const auto stations = q::stations(f.game(), 0);
  EOS_REQUIRE(
      stations.size() == before + 1 && stations.back().planet == 2 && stations.back().body == 0);
  EOS_REQUIRE(stations.back().location == "Low Earth" && stations.back().classCode == 0);
  EOS_REQUIRE(f.ui.station == stations.back().index); // the new one is shown
  // The permit is spent, and the dialog says so.
  EOS_REQUIRE(f.click("New Station") && !f.enabled("Launch##newStation"));
  const auto offer = q::newStationOffer(f.game(), 0);
  EOS_REQUIRE(!offer.canOpen && !offer.reason.empty() && f.drawn(offer.reason));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && q::stations(f.game(), 0).size() == before + 1);
}

// The type on a station's card, and the types above the grid, tell what they are.
void checkTypeTips(const Setting &setting) {
  UiFixture f(setting);
  f.start(eos::checks::Demo::kYear);
  f.pointAt("COMMUNICATIONS BASE"); // of the card of Listener
  EOS_REQUIRE(f.tip());
  f.pointAt("Listener");
  EOS_REQUIRE(!f.tip());
  if (f.drawn("Life Science")) { // where there is room for it
    f.pointAt("Life Science");
    EOS_REQUIRE(f.tip());
  }
}

// What the card of a station of the player who is shown is called.
std::string cardOf(const UiFixture &f, std::size_t station) {
  const auto list = q::stations(f.game(), f.ui.player);
  const auto found = std::find_if(
      list.begin(), list.end(), [&](const auto &info) { return info.index == station; });
  EOS_REQUIRE(found != list.end());
  return eos::app::stationLabel(f.game(), station) + "  " + found->className +
      "###station:" + std::to_string(station);
}

// A press on a card shows its station; what was chosen in the other one is no longer chosen. So it
// is when the other player at the same screen takes over, who sees the own stations first.
void checkCards(const Setting &setting) {
  UiFixture f(setting);
  f.start([](fe::UiState &ui) { fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kHuman); });
  f.edit(makeRich);
  f.send(fe::newStation(0, 2, 0, 0));
  f.frames(2);
  const auto own = q::stations(f.game(), 0), other = q::stations(f.game(), 1);
  EOS_REQUIRE(own.size() == 2 && !other.empty());
  const auto choose = [&] {
    f.ui.cell = 52;
    f.ui.module = 9;
    f.frames(2);
  };
  for (const auto &station : {own[1], own[0]}) {
    choose();
    EOS_REQUIRE(f.ui.station != station.index && f.click(cardOf(f, station.index)));
    EOS_REQUIRE(f.ui.station == station.index && f.ui.cell == fe::UiState::kNoCell && !f.ui.module);
    choose(); // a press on the one that is shown leaves things as they are
    EOS_REQUIRE(
        f.click(cardOf(f, station.index)) && f.ui.station == station.index && f.ui.cell == 52 &&
        f.ui.module == 9U);
  }
  // A right click renames the one that is pressed, not the one that is shown.
  const std::string was = eos::app::stationLabel(f.game(), own[0].index);
  EOS_REQUIRE(f.ui.station == own[0].index);
  f.rightClick(cardOf(f, own[1].index));
  EOS_REQUIRE(f.ui.renameStation == own[1].index && f.ui.station == own[0].index);
  f.type("Other");
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(
      eos::app::stationLabel(f.game(), own[1].index) == "Other" &&
      eos::app::stationLabel(f.game(), own[0].index) == was);

  const std::string second = f.game().playerSetups()[1].name + "##player1";
  choose();
  f.ui.tradeModule = f.ui.loadModule = 9;
  EOS_REQUIRE(
      f.click("##playerchip") && f.click(second) && !f.drawn(second)); // the menu has closed
  EOS_REQUIRE(
      f.ui.player == 1 && f.ui.station == other.front().index &&
      f.ui.cell == fe::UiState::kNoCell && !f.ui.module);
  EOS_REQUIRE(!f.ui.tradeModule && !f.ui.loadModule);
  EOS_REQUIRE(f.enabled(cardOf(f, other.front().index)));
  // Somebody else's station is not shown, by whatever way it was chosen.
  choose();
  f.ui.station = own[1].index;
  f.frames(2);
  EOS_REQUIRE(
      f.ui.station == other.front().index && f.ui.cell == fe::UiState::kNoCell && !f.ui.module);
}

// The list goes to the station that is chosen, and stays where the mouse wheel takes it after that.
void checkList(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kCargo);
  const auto list = q::stations(f.game(), 0);
  const std::string first = cardOf(f, list.front().index), last = cardOf(f, list.back().index);
  f.ui.station = list.back().index;
  f.frames(3);
  EOS_REQUIRE(f.enabled(last) && !f.enabled(first));
  f.pointAt(last);
  ImGui::GetIO().AddMouseWheelEvent(0.0f, 100.0f);
  f.frames(30);
  EOS_REQUIRE(f.enabled(first) && !f.enabled(last) && f.ui.station == list.back().index);
}

// The bar at the head of the game with its pages, and the foot.
void checkBar(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  const auto &player = f.game().state().players[0];
  EOS_REQUIRE(
      f.drawn("CASH") && f.drawn(fe::money(player.cash)) &&
      f.drawn(fe::delta(player.cash - player.last_quarter_cash)));
  // Without the shuttles there is no such page, and F7 does nothing.
  EOS_REQUIRE(!f.game().ruleFlags().shuttles && !f.drawn("Shuttles"));
  f.key(ImGuiKey_F7);
  EOS_REQUIRE(f.ui.tab == fe::Tab::Stations);
  const std::pair<const char *, fe::Tab> pages[] = {
      {"Balance", fe::Tab::Balance},
      {"Commerce", fe::Tab::Commerce},
      {"Research", fe::Tab::Research},
      {"Probes", fe::Tab::Probes},
      {"Standings", fe::Tab::Standings},
      {"Stations", fe::Tab::Stations}};
  for (const auto &[name, tab] : pages) {
    EOS_REQUIRE(f.click(name) && f.ui.tab == tab);
    f.key(ImGuiKey_F1);
    EOS_REQUIRE(f.ui.tab == fe::Tab::Stations);
    f.key(static_cast<ImGuiKey>(ImGuiKey_F1 + static_cast<int>(tab)));
    EOS_REQUIRE(f.ui.tab == tab);
  }
  // Next Quarter asks first. Cancel keeps the turn; Yes ends it and opens the News. Behind the
  // question the keys of the pages do nothing.
  EOS_REQUIRE(f.ui.tab == fe::Tab::Stations);
  const auto quarter = q::topBar(f.game(), 0).quarter;
  EOS_REQUIRE(
      f.click("Next Quarter") && f.ui.modal == fe::Modal::ConfirmQuarter &&
      f.drawn("End this quarter?"));
  f.key(ImGuiKey_F3);
  EOS_REQUIRE(f.ui.tab == fe::Tab::Stations && f.click("Cancel") && f.ui.modal == fe::Modal::None);
  EOS_REQUIRE(q::topBar(f.game(), 0).quarter == quarter);
  EOS_REQUIRE(f.click("Next Quarter") && f.click("Yes") && f.ui.modal == fe::Modal::News);
  EOS_REQUIRE(q::topBar(f.game(), 0).quarter == quarter + 1);
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None);
  // The program saves.
  f.sent.clear();
  EOS_REQUIRE(f.click("Save Game") && f.ui.status.empty() && f.sent.size() == 1);
  EOS_REQUIRE(std::holds_alternative<fe::SaveRequested>(f.sent.front().intent));
  EOS_REQUIRE(f.click("Encyclopedia") && f.ui.modal == fe::Modal::Encyclopedia);
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.click("Options") && f.ui.modal == fe::Modal::Options);
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None);

  // With the shuttles there is the page, and F7 goes to it.
  f.start([](fe::UiState &ui) { fe::setMission(ui, 2); });
  EOS_REQUIRE(f.game().ruleFlags().shuttles && f.enabled("Shuttles"));
  f.key(ImGuiKey_F7);
  EOS_REQUIRE(f.ui.tab == fe::Tab::Shuttles);
}

// "Right-click the station name to rename it" (playtest). The field begins with the name, marked,
// so that what is typed takes its place; Enter and OK rename, Esc and Cancel do not.
void checkRename(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  const auto name = [&] { return eos::app::stationLabel(f.game(), 0); };
  const auto open = [&] { return f.drawn("STATION NAME") && f.enabled("Cancel##rename"); };
  const std::string was = name();
  EOS_REQUIRE(was == "E 100" && !open());
  EOS_REQUIRE(f.click(cardOf(f, 0)) && !open()); // a left click only chooses

  f.rightClick(cardOf(f, 0));
  EOS_REQUIRE(
      open() && f.enabled("OK##rename") && f.ui.renameText == was && f.ui.renameStation == 0);
  f.type("Discard");
  EOS_REQUIRE(f.ui.renameText == "Discard");
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(!open() && name() == was && f.ui.modal == fe::Modal::None);

  f.rightClick(cardOf(f, 0));
  f.type("Nope");
  EOS_REQUIRE(f.click("Cancel##rename") && !open() && name() == was);

  f.rightClick(cardOf(f, 0));
  f.type("Hope");
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(!open() && f.game().state().stations[0].name == "Hope" && name() == "Hope");
  EOS_REQUIRE(
      f.enabled(cardOf(f, 0)) && f.drawn("HOPE")); // on the card and at the head of the page

  // At most nine characters.
  f.rightClick(cardOf(f, 0));
  EOS_REQUIRE(f.ui.renameText == "Hope");
  f.type("ABCDEFGHIJKLM");
  EOS_REQUIRE(f.ui.renameText == "ABCDEFGHI" && f.drawn("9/9"));
  EOS_REQUIRE(f.click("OK##rename") && !open() && f.game().state().stations[0].name == "ABCDEFGHI");
  // No name, or none that can be seen, is refused.
  f.rightClick(cardOf(f, 0));
  f.key(ImGuiKey_Backspace);
  EOS_REQUIRE(f.ui.renameText.empty() && !f.enabled("OK##rename"));
  f.type("   ");
  EOS_REQUIRE(f.click("OK##rename") && f.game().state().stations[0].name == "ABCDEFGHI");

  const auto saved = f.session.save();
  EOS_REQUIRE(f.session.load(saved.blob).accepted);
  f.frames(2);
  EOS_REQUIRE(name() == "ABCDEFGHI" && f.enabled(cardOf(f, 0)));
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkPlaceAndUse(setting);
    checkActivationReason(setting);
    checkNeeds(setting);
    checkScopes(setting);
    checkNewStation(setting);
    checkTypeTips(setting);
    checkCards(setting);
    checkList(setting);
    checkBar(setting);
    checkRename(setting);
  });
  std::cout << "ui_stations passed\n";
  return 0;
}
