// The station templates of the Stations page: a station is kept under a name, seen on another one
// where the mouse is, and placed there with one press, all of it or nothing; the list belongs to no
// game and is kept in a file from one run to the next (frontend/host/TemplateFile.cpp, no SDL).
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "../frontend/Format.hpp"
#include "../frontend/Templates.hpp"
#include "../frontend/host/TemplateFile.hpp"
#include "../game/queries/Blueprint.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Stations.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
namespace fs = std::filesystem;
using eos::frontend::host::TemplateFile;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;
using eos::model::Megacredits;
using eos::state::GameState;
using Side = fe::UiState::StationSide;

constexpr ImU32 kAllowed = IM_COL32(60, 220, 100, 80), kRefused = IM_COL32(235, 50, 45, 110);
const std::string kKeep = "Save This Station##template", kPlace = "Place Template",
                  kRename = "Rename##template", kDelete = "Delete##template";

void makeRich(GameState &state) {
  state.players[0].cash = Megacredits::from_ticks_unchecked(200000);
  state.play.station_permits[0] = 4;
}

void setCash(UiFixture &f, std::uint32_t ticks) {
  f.edit(
      [&](GameState &state) { state.players[0].cash = Megacredits::from_ticks_unchecked(ticks); });
}
std::uint32_t cashOf(const UiFixture &f) {
  return f.game().state().players[0].cash.ticks();
}

// Command, Logistics, power, life support and a galley, switched on.
constexpr std::size_t kModules = 5;
void build(UiFixture &f, std::size_t station) {
  f.send(fe::place(0, station, 4, 4, 0, Rotation::kZero, false));
  f.send(fe::place(0, station, 4, 6, 1, Rotation::kZero, false));
  f.send(fe::place(0, station, 3, 4, 2, Rotation::kThreeQuarter, false, UseState::kResearch));
  for (const std::size_t module : {3U, 6U}) {
    const std::size_t cell = f.place(station, module);
    f.send(fe::changeUse(0, station, cell, UseState::kResearch, fe::UseScope::kModule).front());
  }
  f.frames(2);
}

// A second station of the player, which is empty, and shown.
std::size_t launch(UiFixture &f) {
  const std::size_t index = f.game().state().stations.size();
  f.send(fe::newStation(0, 2, 0));
  f.ui.station = index;
  f.frames(2);
  return index;
}

std::string row(std::size_t number, const std::string &name) {
  return name + "###template:" + std::to_string(number);
}
std::string cell(std::size_t number) {
  return "cell:" + std::to_string(number);
}

bool same(const q::Blueprint &a, const q::Blueprint &b) {
  return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto &x, const auto &y) {
    return x.module == y.module && x.cell == y.cell && x.rotation == y.rotation && x.use == y.use;
  });
}

// Keeps the station that is shown under the name, by its key and the dialog.
void keep(UiFixture &f, const std::string &name) {
  if (f.ui.stationSide != Side::Templates)
    EOS_REQUIRE(f.click("Templates##heading"));
  EOS_REQUIRE(f.click(kKeep) && f.enabled("OK##keeptemplate"));
  f.type(name);
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(!f.drawn("OK##keeptemplate") && fe::templateNamed(f.ui.templates, name) != nullptr);
  // It is not chosen, for it would go with the mouse over the station that it came from.
  EOS_REQUIRE(f.ui.chosenTemplate != name);
}

// The cells that the modules cover.
std::vector<std::size_t> covered(const UiFixture &f, const q::Blueprint &blueprint) {
  std::vector<std::size_t> cells;
  for (const auto &module : blueprint) {
    for (const auto &part : q::moduleFootprint(f.game(), module.module, module.rotation))
      cells.push_back(static_cast<std::size_t>(module.cell + 12 * part.row + part.column));
  }
  return cells;
}

// The blueprint with its middle on the cell, as far as the grid allows; q_blueprint checks that.
q::Blueprint on(const UiFixture &f, const q::Blueprint &blueprint, std::size_t cell) {
  q::Blueprint there;
  for (const auto &module :
       q::planBlueprint(f.game(), f.ui.player, f.ui.station, blueprint, cell).modules)
    there.push_back(module.at);
  return there;
}

// Whether a template is seen in this tint over just the cells of these modules, and nothing in the
// other one.
bool seen(const UiFixture &f, ImU32 tint, const q::Blueprint &blueprint) {
  const auto tints = drawnIn(tint, 4);
  const auto cells = covered(f, blueprint);
  return tints.size() == cells.size() &&
      drawnIn(tint == kAllowed ? kRefused : kAllowed, 4).empty() &&
      std::all_of(cells.begin(), cells.end(), [&](const auto at) {
           const ImVec2 mid = f.middleOf(cell(at));
           return std::count_if(tints.begin(), tints.end(), [&](const auto &corners) {
                    return corners[0].x < mid.x && corners[0].y < mid.y && corners[2].x > mid.x &&
                        corners[2].y > mid.y;
                  }) == 1;
         });
}
bool noneSeen() {
  return drawnIn(kAllowed, 4).empty() && drawnIn(kRefused, 4).empty();
}

// A place beside the grid, where the mouse keeps it awake.
ImVec2 beside(const Setting &setting) {
  return ImVec2(4, static_cast<float>(setting.height) * 0.5f);
}

// The two tabs. One that is chosen shows its own list, and what was chosen on the other one is
// chosen no more.
void checkTabs(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(f.drawn("Modules##heading##on") && !f.drawn("Templates##heading##on"));
  EOS_REQUIRE(f.drawn("All##group") && !f.drawn(kKeep));
  EOS_REQUIRE(f.click("Command") && f.ui.module == 0U);
  EOS_REQUIRE(f.click("Templates##heading") && f.ui.stationSide == Side::Templates);
  EOS_REQUIRE(f.drawn("Templates##heading##on") && !f.drawn("Modules##heading##on"));
  EOS_REQUIRE(!f.ui.module && f.drawn("INSPECTOR") && !f.drawn("All##group"));
  // Nothing is built, so there is nothing to keep.
  EOS_REQUIRE(f.drawn(kKeep) && !f.enabled(kKeep));
  f.pointAt(kKeep);
  EOS_REQUIRE(f.tip());
  EOS_REQUIRE(f.click("Modules##heading") && f.drawn("All##group") && !f.drawn(kKeep));
}

// A station is kept under the name that is typed; under a name that there is it takes the place of
// that one.
void checkKeep(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  build(f, 0);
  EOS_REQUIRE(f.click("Templates##heading") && f.click(kKeep));
  EOS_REQUIRE(f.drawn("SAVE AS A TEMPLATE") && f.ui.templateText == "E 100");
  f.type("Nope");
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(!f.drawn("SAVE AS A TEMPLATE") && f.ui.templates.empty());
  EOS_REQUIRE(f.click(kKeep));
  EOS_REQUIRE(f.click("Cancel##keeptemplate") && f.ui.templates.empty());

  const auto first = q::blueprintOf(f.game(), 0);
  const auto price = fe::money(q::blueprintTotals(f.game(), 0, first).price);
  EOS_REQUIRE(first.size() == kModules && f.click(kKeep));
  EOS_REQUIRE(f.drawn("5 modules, " + price + " MCr"));
  EOS_REQUIRE(f.click("OK##keeptemplate") && f.ui.templates.size() == 1);
  EOS_REQUIRE(f.ui.templates[0].name == "E 100" && same(f.ui.templates[0].blueprint, first));
  EOS_REQUIRE(f.enabled(row(0, "E 100")) && f.drawn("5 modules") && f.drawn(price));

  f.place(0, 7);
  f.frames(2);
  keep(f, "Longer");
  EOS_REQUIRE(f.ui.templates.size() == 2 && f.drawn("6 modules") && f.enabled(row(1, "Longer")));
  EOS_REQUIRE(same(f.ui.templates[0].blueprint, first)); // which stays as it was
  EOS_REQUIRE(f.click(kKeep) && f.drawn("It takes the place of the one with this name"));
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(f.ui.templates.size() == 2 && f.ui.templates[0].name == "E 100");
  EOS_REQUIRE(same(f.ui.templates[0].blueprint, f.ui.templates[1].blueprint));

  // A name of blanks is none, and no name is longer than there is room for.
  EOS_REQUIRE(f.click(kKeep));
  f.type("   ");
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(f.ui.templates.size() == 2);
  EOS_REQUIRE(f.click(kKeep));
  f.type(std::string(30, 'x'));
  EOS_REQUIRE(f.drawn("18/18") && f.click("OK##keeptemplate"));
  EOS_REQUIRE(f.ui.templates.back().name == std::string(18, 'x'));

  // Names that ImGui would take for the same thing are told apart.
  keep(f, "a###b");
  keep(f, "c###b");
  EOS_REQUIRE(f.click(row(3, "a###b")) && f.ui.chosenTemplate == "a###b");
  EOS_REQUIRE(f.click(row(4, "c###b")) && f.ui.chosenTemplate == "c###b");

  // There is room for so many; one of these can still be replaced.
  while (f.ui.templates.size() < fe::kTemplates)
    fe::changeTemplates(
        f.ui, fe::KeepTemplate{{"No. " + std::to_string(f.ui.templates.size()), first}});
  EOS_REQUIRE(f.click(kKeep));
  f.type("One more");
  EOS_REQUIRE(!f.enabled("OK##keeptemplate") && f.drawn("No more than 50 can be kept"));
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(f.ui.templates.size() == fe::kTemplates && f.drawn("OK##keeptemplate"));
  f.type("No. 7");
  EOS_REQUIRE(f.click("OK##keeptemplate") && f.ui.templates.size() == fe::kTemplates);
  EOS_REQUIRE(fe::templateNamed(f.ui.templates, "No. 7")->blueprint.size() == 6);
  EOS_REQUIRE(f.enabled(row(7, "No. 7")) && !f.enabled(row(49, "No. 49"))); // the list went there
  f.ui.templateSought = "No. 49";
  f.frames(3);
  EOS_REQUIRE(f.enabled(row(49, "No. 49")) && !f.enabled(row(7, "No. 7")));
}

// The chosen template is seen where it was kept and, with the mouse over the grid, there. It is
// placed as it is seen, with the key or a press on the grid, for the sum of its prices.
void checkPlace(const Setting &setting, std::optional<std::size_t> place) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  build(f, 0);
  keep(f, "Basic");
  const auto kept = f.ui.templates[0].blueprint;
  const std::uint32_t price = q::blueprintTotals(f.game(), 0, kept).price.ticks();
  const std::size_t station = launch(f);
  EOS_REQUIRE(q::blueprintOf(f.game(), station).empty() && !f.drawn(kPlace));
  EOS_REQUIRE(f.drawn("Choose a template, then a place on the grid."));
  f.pointAt(beside(setting));
  EOS_REQUIRE(noneSeen() && f.click(row(0, "Basic")) && f.ui.chosenTemplate == "Basic");
  EOS_REQUIRE(f.enabled(kPlace) && seen(f, kAllowed, kept));
  EOS_REQUIRE(f.drawn("Press a place on the grid, or place it where it is shown"));
  std::vector<std::size_t> anchors;
  for (const std::size_t at : {0U, 11U, 40U, 66U, 101U, 132U, 143U}) {
    f.pointAt(cell(at));
    const auto there = on(f, kept, at);
    EOS_REQUIRE(seen(f, kAllowed, there) && !f.tip() && f.enabled(kPlace));
    anchors.push_back(there.front().cell);
  }
  EOS_REQUIRE(std::set<std::size_t>(anchors.begin(), anchors.end()).size() > 4);
  f.pointAt(beside(setting));
  EOS_REQUIRE(seen(f, kAllowed, kept));

  const std::uint32_t cash = cashOf(f);
  const auto wanted = place ? on(f, kept, *place) : kept;
  f.sent.clear();
  EOS_REQUIRE(f.click(place ? cell(*place) : kPlace));
  EOS_REQUIRE(f.sent.size() == kModules && std::all_of(f.sent.begin(), f.sent.end(), [](auto &one) {
                return one.accepted;
              }));
  EOS_REQUIRE(cash - cashOf(f) == price && f.ui.status.empty());
  EOS_REQUIRE(same(q::blueprintOf(f.game(), station), wanted));
  // It is chosen no more, so that it does not go with the mouse over what stands there now.
  EOS_REQUIRE(f.ui.chosenTemplate.empty() && !f.drawn(kPlace) && noneSeen());
  EOS_REQUIRE(f.click(row(0, "Basic")) && !f.enabled(kPlace));
  EOS_REQUIRE(f.drawn("All its modules are here already") && noneSeen());
}

// Where it does not fit it is seen in red, and a press says why. Over a module that is in its way
// it is not seen, and a press chooses that module. Over its own modules it fits.
void checkInTheWay(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  build(f, 0);
  keep(f, "Basic");
  const auto kept = f.ui.templates[0].blueprint;
  EOS_REQUIRE(f.click(row(0, "Basic")));
  f.sent.clear();
  const auto plan = q::planBlueprint(f.game(), 0, 0, kept, 100);
  EOS_REQUIRE(!plan.check && plan.elsewhere);
  f.pointAt(cell(100));
  EOS_REQUIRE(seen(f, kRefused, on(f, kept, 100)) && f.tip());
  EOS_REQUIRE(f.click(cell(100)) && f.ui.status == plan.check.reason && f.sent.empty());
  EOS_REQUIRE(f.ui.chosenTemplate == "Basic");
  f.pointAt(cell(53)); // the Command module
  EOS_REQUIRE(noneSeen() && f.tip());
  EOS_REQUIRE(f.click(cell(53)) && f.ui.chosenTemplate.empty() && f.ui.module == 0U);
  EOS_REQUIRE(f.drawn("COMMAND") && !f.drawn(kPlace) && f.sent.empty());

  // Two modules side by side, and the first of them stands on another station already.
  q::Blueprint pair;
  std::copy_if(kept.begin(), kept.end(), std::back_inserter(pair), [](const auto &module) {
    return module.module < 2;
  });
  fe::changeTemplates(f.ui, fe::KeepTemplate{{"Pair", pair}});
  const std::size_t station = launch(f);
  f.send(fe::place(0, station, 8, 2, 0, Rotation::kZero, false));
  const std::uint32_t cash = cashOf(f);
  EOS_REQUIRE(f.click(row(1, "Pair")) && f.drawn("1 module is here already"));
  f.pointAt(cell(102)); // too far to the right
  EOS_REQUIRE(drawnIn(kRefused, 4).size() == 4);
  f.pointAt(cell(99)); // the Command module there
  EOS_REQUIRE(seen(f, kAllowed, {on(f, pair, 99).back()}) && !f.tip());
  EOS_REQUIRE(f.click(cell(99)) && q::blueprintOf(f.game(), station).size() == 2);
  EOS_REQUIRE(same(q::blueprintOf(f.game(), station), on(f, pair, 99)));
  EOS_REQUIRE(cash - cashOf(f) == q::catalogue(f.game(), 0)[1].price.ticks());

  // A place where it does not fit is not the last word on the page either.
  const q::Blueprint loose = {{7, 0, Rotation::kZero, UseState::kResearch}};
  fe::changeTemplates(f.ui, fe::KeepTemplate{{"Loose", loose}});
  f.ui.templateSought = "Loose";
  f.frames(3);
  EOS_REQUIRE(f.click(row(2, "Loose")) && !f.enabled(kPlace));
  EOS_REQUIRE(f.drawn("No docking port meets the station. Try another place on the grid"));
}

// All or nothing: a tenth less than it costs, and nothing of it is placed.
void checkMoney(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  build(f, 0);
  keep(f, "Basic");
  const auto kept = f.ui.templates[0].blueprint;
  const auto price = q::blueprintTotals(f.game(), 0, kept).price;
  const std::size_t station = launch(f);
  setCash(f, price.ticks() - 1);
  EOS_REQUIRE(f.click(row(0, "Basic")) && !f.enabled(kPlace) && f.drawn(kPlace));
  const std::string reason =
      "Costs " + fe::money(price) + ", you have " + fe::money(f.game().state().players[0].cash);
  EOS_REQUIRE(f.drawn(reason) && drawnIn(kAllowed, 4).empty());
  f.pointAt(cell(52));
  EOS_REQUIRE(f.tip() && drawnIn(kRefused, 4).size() == covered(f, kept).size());
  f.sent.clear();
  EOS_REQUIRE(f.click(cell(52)) && f.sent.empty() && f.ui.status == reason);
  EOS_REQUIRE(q::blueprintOf(f.game(), station).empty() && cashOf(f) == price.ticks() - 1);
  setCash(f, price.ticks());
  EOS_REQUIRE(f.ui.chosenTemplate == "Basic" && f.enabled(kPlace));
  EOS_REQUIRE(f.click(kPlace) && cashOf(f) == 0);
  EOS_REQUIRE(same(q::blueprintOf(f.game(), station), kept));
}

// Over a part of it, which is neither placed nor paid again, and with Shuttles as far as the
// modules have come.
void checkParts(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  build(f, 0);
  keep(f, "Basic");
  const auto kept = f.ui.templates[0].blueprint;
  const std::size_t station = launch(f);
  // The Command module one row further down: the others follow it.
  f.send(fe::place(0, station, 5, 4, 0, Rotation::kZero, false));
  EOS_REQUIRE(f.click(row(0, "Basic")) && f.drawn("1 module is here already"));
  const auto plan = q::planBlueprint(f.game(), 0, station, kept);
  EOS_REQUIRE(f.drawn(fe::money(plan.toPay)) && plan.placed == kModules - 1);
  EOS_REQUIRE(f.click(kPlace));
  auto moved = kept;
  for (auto &module : moved)
    module.cell = static_cast<std::uint8_t>(module.cell + 12);
  EOS_REQUIRE(same(q::blueprintOf(f.game(), station), moved));

  const std::size_t third = launch(f);
  f.edit([](GameState &state) { state.play.shuttles = true; });
  EOS_REQUIRE(f.drawn("0 of 5 ready") && f.click(row(0, "Basic")));
  EOS_REQUIRE(!f.enabled(kPlace) && f.drawn("None ready on shuttles"));
  f.edit([](GameState &state) {
    state.players[0].ready_stock[0] = state.players[0].ready_stock[1] = 1;
  });
  EOS_REQUIRE(f.drawn("2 of 5 ready") && f.enabled(kPlace));
  EOS_REQUIRE(drawnIn(kAllowed, 4).size() == 4); // two modules of two cells
  const std::uint32_t cash = cashOf(f);
  EOS_REQUIRE(f.click(kPlace) && q::blueprintOf(f.game(), third).size() == 2);
  EOS_REQUIRE(f.ui.status.empty() && f.click(row(0, "Basic")) && !f.enabled(kPlace));
  f.edit([&](GameState &state) {
    for (const auto &module : kept)
      state.players[0].ready_stock[module.module] = module.module > 1 ? 1 : 0;
  });
  EOS_REQUIRE(f.enabled(kPlace) && f.click(kPlace) && cashOf(f) == cash);
  EOS_REQUIRE(same(q::blueprintOf(f.game(), third), kept));
}

// Another name, and none any more.
void checkChanges(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  build(f, 0);
  for (const char *name : {"One", "Two", "Three"})
    keep(f, name);
  f.ui.templateChanges.clear();
  EOS_REQUIRE(f.click(row(1, "Two")) && f.click(kRename) && f.drawn("TEMPLATE NAME"));
  EOS_REQUIRE(f.ui.templateText == "Two" && f.enabled("OK##renametemplate"));
  f.type("One");
  EOS_REQUIRE(!f.enabled("OK##renametemplate"));
  EOS_REQUIRE(f.drawn("There is another one with this name"));
  f.key(ImGuiKey_Enter);
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(!f.drawn("TEMPLATE NAME") && f.ui.templates[1].name == "Two");
  EOS_REQUIRE(f.ui.templateChanges.empty() && f.click(kRename));
  f.type("Second");
  EOS_REQUIRE(f.click("OK##renametemplate") && f.ui.templates[1].name == "Second");
  EOS_REQUIRE(f.ui.chosenTemplate == "Second" && f.enabled(row(1, "Second")));
  EOS_REQUIRE(f.enabled(kRename) && f.ui.templateChanges.size() == 1);

  EOS_REQUIRE(f.click(kDelete) && f.drawn("DELETE THIS TEMPLATE?"));
  EOS_REQUIRE(f.click("Cancel##deletetemplate") && f.ui.templates.size() == 3);
  EOS_REQUIRE(f.click(kDelete));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(!f.drawn("DELETE THIS TEMPLATE?") && f.ui.templates.size() == 3);
  EOS_REQUIRE(f.click(kDelete) && f.click("Delete##deletetemplate"));
  EOS_REQUIRE(f.ui.templates.size() == 2 && f.ui.chosenTemplate.empty() && !f.drawn(kDelete));
  EOS_REQUIRE(f.enabled(row(0, "One")) && f.enabled(row(1, "Three")));
  EOS_REQUIRE(f.ui.templateChanges.size() == 2);
}

// The list belongs to who sits at this computer: it is there for the next player and in the next
// game, and no game changes by it. What is chosen is chosen for one station of one player.
void checkStays() {
  UiFixture f;
  const auto two = [&] {
    f.start([](fe::UiState &ui) { fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kHuman); });
  };
  two();
  f.edit(makeRich);
  build(f, 0);
  const auto before = f.session.save().blob;
  keep(f, "Basic");
  EOS_REQUIRE(f.session.save().blob == before);
  EOS_REQUIRE(f.click(row(0, "Basic")) && f.ui.chosenTemplate == "Basic");
  const std::string second = f.game().playerSetups()[1].name + "##player1";
  EOS_REQUIRE(f.click("##playerchip") && f.click(second) && f.ui.player == 1);
  EOS_REQUIRE(f.ui.chosenTemplate.empty() && f.enabled(row(0, "Basic")));

  EOS_REQUIRE(f.click(row(0, "Basic")) && f.enabled(kPlace) && f.click(kPlace));
  const auto own = q::stations(f.game(), 1).front().index;
  EOS_REQUIRE(same(q::blueprintOf(f.game(), own), f.ui.templates[0].blueprint));

  two();
  EOS_REQUIRE(f.drawn("Modules##heading##on") && f.ui.chosenTemplate.empty());
  EOS_REQUIRE(f.click("Templates##heading") && f.click(row(0, "Basic")) && f.enabled(kPlace));
  // Another station: nothing is chosen for it yet. A new one is what a template is for.
  f.edit(makeRich);
  const std::size_t next = launch(f);
  EOS_REQUIRE(f.ui.chosenTemplate == "Basic");
  const auto card = [&](std::size_t station) {
    const auto list = q::stations(f.game(), 0);
    const auto info = std::find_if(
        list.begin(), list.end(), [&](const auto &one) { return one.index == station; });
    EOS_REQUIRE(info != list.end());
    return eos::app::stationLabel(f.game(), station) + "  " + info->className +
        "###station:" + std::to_string(station);
  };
  EOS_REQUIRE(f.click(card(0)) && f.ui.station == 0 && f.ui.chosenTemplate.empty());
  EOS_REQUIRE(f.click(row(0, "Basic")) && f.click("Modules##heading"));
  EOS_REQUIRE(f.ui.chosenTemplate.empty() && !f.drawn(kPlace) && next != 0);
}

// ---- the file

std::string read(const fs::path &path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
void write(const fs::path &path, const std::string &text) {
  std::ofstream(path, std::ios::binary) << text;
}

const q::Blueprint kPair = {
    {0, 61, Rotation::kZero, UseState::kResearch},
    {1, 63, Rotation::kHalf, UseState::kResearch}};
const q::Blueprint kSingle = {{14, 130, Rotation::kQuarter, UseState::kCommerce}};
const std::string kPairText = "0 61 0 0\n1 63 2 0\n", kSingleText = "14 130 1 1\n";

// A program with its templates open.
struct Program {
  fe::UiState ui;
  TemplateFile file;

  explicit Program(const fs::path &path) : file(path.string()) {
    ui.screen = fe::Screen::Gameplay;
    ui.tab = fe::Tab::Stations;
    file.keep(ui);
  }
  void open() { // the tab, once more
    ui.stationSide = Side::Modules;
    file.keep(ui);
    ui.stationSide = Side::Templates;
    file.keep(ui);
  }
  void change(fe::TemplateChange change) {
    fe::changeTemplates(ui, std::move(change));
    file.keep(ui);
    EOS_REQUIRE(ui.templateChanges.empty());
  }
  std::string names() const {
    std::string all;
    for (const auto &one : ui.templates)
      all += one.name + ";";
    return all;
  }
};

void checkFile() {
  const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
  const fs::path folder =
      fs::temp_directory_path() / ("eos-templates-check-" + std::to_string(stamp));
  EOS_REQUIRE(fs::create_directory(folder));
  const fs::path path = folder / "templates.cfg";
  {
    Program first(path);
    EOS_REQUIRE(first.ui.templates.empty() && !fs::exists(path)); // there are none to begin with
    first.change(fe::KeepTemplate{{"Basic", kPair}});
    EOS_REQUIRE(read(path) == "template 2 Basic\n" + kPairText);
    first.change(fe::KeepTemplate{{"Lab  2", kSingle}});
    EOS_REQUIRE(
        read(path) == "template 2 Basic\n" + kPairText + "template 1 Lab  2\n" + kSingleText);
    // Nothing else stays in the folder, and nothing is written without a change.
    EOS_REQUIRE(std::distance(fs::directory_iterator(folder), fs::directory_iterator()) == 1);
    const std::string all = read(path);
    fs::remove(path);
    first.file.keep(first.ui);
    EOS_REQUIRE(!fs::exists(path));
    write(path, all);
  }
  {
    Program next(path); // the next run
    EOS_REQUIRE(next.names() == "Basic;Lab  2;");
    EOS_REQUIRE(same(next.ui.templates[0].blueprint, kPair));
    EOS_REQUIRE(same(next.ui.templates[1].blueprint, kSingle));
    next.change(fe::RenameTemplate{"Lab  2", "Lab"});
    next.change(fe::DeleteTemplate{"Basic"});
    EOS_REQUIRE(read(path) == "template 1 Lab\n" + kSingleText);
  }
  { // Two at the same time, as for a guest and a host at one computer: neither loses anything.
    Program a(path), b(path);
    a.change(fe::KeepTemplate{{"From a", kPair}});
    b.change(fe::KeepTemplate{{"From b", kPair}});
    EOS_REQUIRE(a.names() == "Lab;From a;" && b.names() == "Lab;From a;From b;");
    a.open();
    EOS_REQUIRE(a.names() == "Lab;From a;From b;");
    b.change(fe::DeleteTemplate{"Lab"});
    a.change(fe::RenameTemplate{"Lab", "Gone"}); // it is not there any more
    EOS_REQUIRE(a.names() == "From a;From b;" && a.ui.status.empty() && b.ui.status.empty());
  }
  { // A place where nothing can be written: they are kept in this run, and it is said.
    const fs::path missing = folder / "missing";
    Program lost(missing / "templates.cfg");
    lost.change(fe::KeepTemplate{{"One", kPair}});
    EOS_REQUIRE(lost.names() == "One;" && !fs::exists(missing));
    EOS_REQUIRE(lost.ui.status.find("cannot be written") != std::string::npos);
    lost.open();
    lost.change(fe::KeepTemplate{{"Two", kPair}});
    EOS_REQUIRE(lost.names() == "One;Two;");
    // Once it can be, all that was missing is written.
    EOS_REQUIRE(fs::create_directory(missing));
    lost.ui.status.clear();
    lost.change(fe::DeleteTemplate{"One"});
    EOS_REQUIRE(lost.names() == "Two;" && lost.ui.status.empty());
    EOS_REQUIRE(read(missing / "templates.cfg") == "template 2 Two\n" + kPairText);
    Program none((fs::path()));
    none.change(fe::KeepTemplate{{"One", kPair}});
    EOS_REQUIRE(none.names() == "One;" && none.ui.status.empty());
  }
  fs::remove_all(folder);
}

// What cannot be read is left out, one template at a time, and whatever is read can be used.
void checkText() {
  const auto names = [](const std::string &text) {
    std::string all;
    for (const auto &one : fe::templatesOf(text))
      all += one.name + ";";
    return all;
  };
  const std::string good = "template 1 Lab\n" + kSingleText;
  EOS_REQUIRE(names("").empty() && names(good) == "Lab;" && names("\n\n" + good) == "Lab;");
  EOS_REQUIRE(names("template 1 Lab\r\n14 130 1 1\r\n") == "Lab;");
  EOS_REQUIRE(names("template 1 Lab\n14 130 1 1") == "Lab;");
  EOS_REQUIRE(names("template 2 Half\n0 61 0 0\n" + good) == "Lab;");
  EOS_REQUIRE(names("template 0 None\n" + good) == "Lab;");
  EOS_REQUIRE(names("template 1 \n0 61 0 0\n" + good) == "Lab;");
  EOS_REQUIRE(names("template 1\n0 61 0 0\n" + good) == "Lab;");
  EOS_REQUIRE(names("template x X\n0 61 0 0\n" + good) == "Lab;");
  EOS_REQUIRE(names("template 101 Large\n0 61 0 0\n" + good) == "Lab;");
  for (const char *bad :
       {"0 61 0",
        "0 61 0 0 0",
        "0 61 0 0 ",
        " 0 61 0 0",
        "0  61 0 0",
        "39 61 0 0", // a probe
        "0 144 0 0",
        "0 61 4 0",
        "0 61 0 3",
        "0 61 0 1", // Command has no such use
        "2 61 0 1",
        "-1 61 0 0",
        "0 1000 0 0",
        "a b c d",
        ""})
    EOS_REQUIRE(names(std::string("template 1 Bad\n") + bad + "\n" + good) == "Lab;");
  EOS_REQUIRE(names(good + good) == "Lab;");
  EOS_REQUIRE(names("template 1 A name of 26 letters 26\n" + kSingleText) == "A name of 26 lette;");
  std::string many;
  for (int i = 0; i < 60; ++i)
    many += "template 1 No. " + std::to_string(i) + "\n" + kSingleText;
  EOS_REQUIRE(fe::templatesOf(many).size() == fe::kTemplates);

  EOS_REQUIRE(fe::templateName("  A b  ") == "A b" && fe::templateName(" \t\n").empty());
  EOS_REQUIRE(
      fe::templateName("\xc3\x9c"
                       "ber") == "ber");

  // Damaged at random places: what is read is written and read again just so.
  std::string text;
  std::vector<fe::StationTemplate> list;
  for (const Demo demo : {Demo::kYear, Demo::kCargo}) {
    const auto session = demoGame(demo);
    for (const auto &info : q::stations(session.game(), 0)) {
      const auto blueprint = q::blueprintOf(session.game(), info.index);
      if (!blueprint.empty())
        fe::applyChange(
            list,
            fe::KeepTemplate{{eos::app::stationLabel(session.game(), info.index), blueprint}});
    }
  }
  text = fe::templatesText(list);
  EOS_REQUIRE(list.size() > 3 && fe::templatesText(fe::templatesOf(text)) == text);
  std::mt19937 random(5);
  std::size_t kept = 0, lost = 0;
  std::vector<fe::StationTemplate> odd;
  for (int round = 0; round < 3000; ++round) {
    std::string damaged = text;
    for (std::size_t changes = 1 + random() % 4; changes > 0; --changes) {
      const std::size_t at = random() % damaged.size();
      switch (random() % 4) {
      case 0:
        damaged.erase(at, 1 + random() % 40);
        break;
      case 1:
        damaged.insert(at, 1, static_cast<char>(random() % 256));
        break;
      case 2:
        damaged[at] = static_cast<char>('0' + random() % 10);
        break;
      default:
        damaged[at] = static_cast<char>(random() % 256);
        break;
      }
    }
    const auto found = fe::templatesOf(damaged);
    kept += found.size();
    lost += list.size() - std::min(list.size(), found.size());
    const std::string again = fe::templatesText(found);
    EOS_REQUIRE(fe::templatesText(fe::templatesOf(again)) == again);
    if (round % 100 == 0)
      odd.insert(odd.end(), found.begin(), found.end());
  }
  EOS_REQUIRE(kept > 1000 && lost > 100);

  // Whatever stands in one of them, it can be seen and is refused or placed.
  UiFixture f;
  f.start(Demo::kFull);
  f.ui.stationSide = Side::Templates;
  for (std::size_t i = 0; i < odd.size(); ++i)
    odd[i].name = std::to_string(i);
  std::size_t next = 0;
  while (next < odd.size()) {
    f.ui.templates.assign(
        odd.begin() + static_cast<std::ptrdiff_t>(next),
        odd.begin() + static_cast<std::ptrdiff_t>(std::min(odd.size(), next + fe::kTemplates)));
    for (const auto &one : f.ui.templates) {
      f.ui.chosenTemplate = one.name;
      f.ui.station = q::stations(f.game(), 0)[next++ % 3].index;
      f.frames(2);
      EOS_REQUIRE(f.drawn(kPlace));
    }
  }
}

} // namespace

int main() {
  checkText();
  checkFile();
  inEverySetting([](const Setting &setting) {
    checkTabs(setting);
    checkKeep(setting);
    checkPlace(setting, std::nullopt);
    checkPlace(setting, 101);
    checkInTheWay(setting);
    checkMoney(setting);
    checkParts(setting);
    checkChanges(setting);
  });
  checkStays();
  std::cout << "ui_templates passed\n";
  return 0;
}
