// Top bar, tab bar and Station Builder, headless (P11 T9).
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Format.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/StationBuilder.hpp"
#include "../frontend/screens/TopBar.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/Research.hpp"
#include "../game/queries/Stations.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
using eos::game::construction::UseState;
using Direction = eos::game::ShiftStation::Direction;

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;

  explicit Fixture(std::size_t mission) {
    fe::openNewGame(ui);
    fe::setMission(ui, mission);
    fe::setSlotType(ui.setup, 1, fe::SlotType::Computer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui));
    frames(2);
  }

  const eos::game::Game &game() const {
    return session.game();
  }

  void apply(const fe::Intents &intents) {
    if (intents.list.empty())
      return;
    fe::afterOutcomes(ui, session.apply(intents), session.game());
  }

  // One frame of the top bar and the Stations tab; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] {
      fe::drawTopBar(game(), ui, out);
      if (ui.tab == fe::Tab::Stations)
        fe::drawStationBuilder(game(), ui, out);
    });
    apply(out);
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i)
      frame();
  }

  // A click needs three frames before the widget reports pressed (T1).
  bool click(const std::string &label) {
    if (!headless.click(label))
      return false;
    frames(4);
    return true;
  }

  void key(ImGuiKey key) {
    ImGui::SetCurrentContext(ImGui::GetCurrentContext());
    ImGui::GetIO().AddKeyEvent(key, true);
    frame();
    ImGui::GetIO().AddKeyEvent(key, false);
    frame();
  }

  template <typename Change>
  void edit(Change change) {
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
    change(state);
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(session.load(saved.blob).accepted);
    frames(2);
  }

  void command(const eos::game::Command &command) {
    fe::Intents intents;
    intents.list.push_back(command);
    const auto outcomes = session.apply(intents);
    EOS_REQUIRE(outcomes[0].accepted);
    frames(2);
  }

  // Places a module through the palette and the grid: tries every cell and rotation.
  std::size_t placeByClicks(std::size_t moduleId) {
    // The palette is a scrolling list: later groups are below its visible part, so
    // the selection is set directly (the Command row is clicked in the caller).
    ui.module = moduleId;
    for (unsigned rotation = 0; rotation < 4; ++rotation) {
      ui.rotation = static_cast<eos::game::construction::Rotation>(rotation);
      for (std::size_t cell = 0; cell < 144; ++cell) {
        if (q::grid(game(), ui.station)[cell].module)
          continue;
        EOS_REQUIRE(click("cell:" + std::to_string(cell)));
        const auto grid = q::grid(game(), ui.station);
        if (grid[cell].module && *grid[cell].module == moduleId)
          return cell;
      }
    }
    EOS_REQUIRE(false);
    return 0;
  }
};

void setCash(eos::state::GameState &state) {
  state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(200000);
  state.players[0].set_loans(eos::model::Megacredits::from_ticks_unchecked(0));
}

eos::game::Command place(
    std::size_t station,
    std::size_t module,
    std::size_t row,
    std::size_t column,
    unsigned rotation) {
  return fe::place(
      0,
      station,
      row,
      column,
      module,
      static_cast<eos::game::construction::Rotation>(rotation),
      false);
}

// Stations with their support and Weather Centers (module 13), found by a search of the
// game's connection rules (a Solar Collector, 4x2 cells with one joint, cannot be
// repeated three times with the support in any sequence the search found). Each step
// is {module, cell, rotation}. The first has three Weather Centers, the second one.
struct Step {
  std::size_t module, cell;
  unsigned rotation;
};
const std::vector<Step> kThreeCenters = {
    {13, 41, 1},
    {7, 6, 2},
    {7, 54, 1},
    {7, 46, 0},
    {13, 53, 1},
    {3, 11, 3},
    {3, 58, 0},
    {0, 70, 0},
    {1, 66, 1},
    {8, 33, 0},
    {7, 21, 0},
    {8, 7, 1},
    {2, 17, 1},
    {7, 35, 0},
    {8, 59, 3},
    {6, 91, 1},
    {7, 68, 2},
    {13, 119, 0}};
const std::vector<Step> kOneCenter = {
    {13, 62, 0},
    {0, 49, 0},
    {3, 12, 3},
    {8, 36, 0},
    {8, 38, 0},
    {7, 26, 0},
    {8, 2, 2},
    {7, 24, 1},
    {8, 14, 0},
    {7, 6, 3},
    {6, 51, 0},
    {1, 54, 0},
    {7, 53, 0},
    {8, 28, 0},
    {2, 7, 3}};

// Placed support modules start Inactive (T3a); the game's use state 0 turns them on.
void buildStation(Fixture &f, std::size_t station, const std::vector<Step> &steps) {
  for (const auto &step : steps)
    f.command(place(station, step.module, step.cell / 12, step.cell % 12, step.rotation));
  const auto cells = q::grid(f.game(), station);
  for (const std::size_t support : {2U, 3U, 6U}) {
    for (std::size_t i = 0; i < cells.size(); ++i) {
      if (cells[i].module && *cells[i].module == support && cells[i].anchor == i) {
        for (const auto &command :
             fe::changeUse(0, station, i, UseState::kResearch, fe::UseScope::kStation))
          f.command(command);
        break;
      }
    }
  }
}

void check_place_and_use() {
  Fixture f(0);
  f.edit(setCash);
  EOS_REQUIRE(f.headless.drawn("Next Quarter") && f.headless.drawn("Stations"));
  EOS_REQUIRE(f.headless.drawn("cell:0") && f.headless.drawn("cell:143"));
  EOS_REQUIRE(f.headless.drawn("Shift Right") && f.headless.drawn("New Station"));

  // Palette module 0, a click on cell 52.
  EOS_REQUIRE(f.click("Command"));
  EOS_REQUIRE(f.ui.module && *f.ui.module == 0);
  EOS_REQUIRE(f.click("cell:52"));
  auto grid = q::grid(f.game(), 0);
  EOS_REQUIRE(grid[52].module && *grid[52].module == 0 && grid[52].anchor == 52);
  // Select the placed module.
  f.ui.cell = 0;
  EOS_REQUIRE(f.click("cell:52"));
  EOS_REQUIRE(f.ui.cell == 52 && f.ui.module == 0);

  // Support for the commerce use: Logistics and Station Power (the Command is placed).
  f.command(place(0, 1, 5, 5, 0));
  f.command(place(0, 2, 0, 1, 2));
  // A commerce module placed the same way starts Inactive; Use: Commerce + Apply.
  const auto spot = f.placeByClicks(9);
  EOS_REQUIRE(f.ui.cell == spot);
  grid = q::grid(f.game(), 0);
  EOS_REQUIRE(grid[spot].use == UseState::kInactive);
  EOS_REQUIRE(f.click("cell:" + std::to_string(spot)));
  EOS_REQUIRE(
      f.headless.drawn("Use: Commerce") && f.headless.drawn("Use: Research") &&
      f.headless.drawn("Use: Inactive"));
  EOS_REQUIRE(f.click("Use: Commerce"));
  EOS_REQUIRE(f.click("Apply"));
  EOS_REQUIRE(f.ui.status.empty());
  EOS_REQUIRE(q::grid(f.game(), 0)[spot].use == UseState::kCommerce);
  EOS_REQUIRE(q::commerceRows(f.game(), 0)[0].count == 1);
  // The Command module has no use choice.
  EOS_REQUIRE(f.click("cell:52"));
  EOS_REQUIRE(!f.headless.drawn("Use: Commerce"));
}

void check_new_station_modal() {
  Fixture f(0);
  f.edit(setCash);
  const std::size_t before = q::stations(f.game(), 0).size();
  EOS_REQUIRE(f.click("New Station"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::NewStation);
  EOS_REQUIRE(f.headless.drawn("Mars / Phobos") && f.headless.drawn("Earth / Low Earth"));
  EOS_REQUIRE(f.headless.drawn("Open"));
  // A greyed location changes nothing.
  f.click("Mars / Phobos");
  EOS_REQUIRE(f.ui.newStationPlanet == 2 && f.ui.newStationBody == 0);
  EOS_REQUIRE(q::stations(f.game(), 0).size() == before);
  EOS_REQUIRE(f.click("Earth / Low Earth"));
  EOS_REQUIRE(f.click("Open"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.status.empty());
  const auto stations = q::stations(f.game(), 0);
  EOS_REQUIRE(stations.size() == before + 1);
  EOS_REQUIRE(stations.back().planet == 2 && stations.back().body == 0);
  EOS_REQUIRE(stations.back().location == "Low Earth");
  // The permit is spent: Open is disabled with the reason.
  EOS_REQUIRE(f.click("New Station"));
  EOS_REQUIRE(!f.headless.click("Open"));
  EOS_REQUIRE(fe::closeTopModal(f.ui));
}

std::size_t countUse(const Fixture &f, std::size_t station, UseState use) {
  std::size_t count = 0;
  const auto cells = q::grid(f.game(), station);
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (cells[i].module && *cells[i].module == 13 && cells[i].anchor == i && cells[i].use == use)
      ++count;
  }
  return count;
}

void check_use_scopes() {
  Fixture f(0);
  f.edit(setCash);
  // Station A: support and three Weather Centers. Station B: support and one.
  buildStation(f, 0, kThreeCenters);
  std::vector<std::size_t> anchors;
  {
    const auto cells = q::grid(f.game(), 0);
    for (std::size_t i = 0; i < cells.size(); ++i) {
      if (cells[i].module && *cells[i].module == 13 && cells[i].anchor == i)
        anchors.push_back(i);
    }
  }
  EOS_REQUIRE(anchors.size() == 3);
  f.command(eos::game::Command{eos::game::NewStation{0, 2, 0}});
  const std::size_t b = q::stations(f.game(), 0).back().index;
  EOS_REQUIRE(b != 0);
  buildStation(f, b, kOneCenter);
  EOS_REQUIRE(countUse(f, 0, UseState::kInactive) == 3 && countUse(f, b, UseState::kInactive) == 1);

  auto commerce = [&] { return q::commerceRows(f.game(), 0)[3].count; };
  auto research = [&] { return q::researchRows(f.game(), 0)[3].count; };
  EOS_REQUIRE(commerce() == 0 && research() == 0);

  f.ui.station = 0;
  EOS_REQUIRE(f.click("cell:" + std::to_string(anchors[0])));
  EOS_REQUIRE(f.ui.module && *f.ui.module == 13 && f.ui.cell == anchors[0]);
  EOS_REQUIRE(
      f.headless.drawn("Scope: module") && f.headless.drawn("Scope: station") &&
      f.headless.drawn("Scope: all stations"));

  EOS_REQUIRE(f.click("Scope: module"));
  EOS_REQUIRE(f.click("Use: Commerce"));
  EOS_REQUIRE(f.click("Apply"));
  EOS_REQUIRE(f.ui.status.empty());
  EOS_REQUIRE(commerce() == 1 && countUse(f, 0, UseState::kCommerce) == 1);

  EOS_REQUIRE(f.click("Scope: station"));
  EOS_REQUIRE(f.click("Apply"));
  EOS_REQUIRE(commerce() == 3 && countUse(f, 0, UseState::kCommerce) == 3);
  EOS_REQUIRE(countUse(f, b, UseState::kInactive) == 1);

  EOS_REQUIRE(f.click("Scope: all stations"));
  EOS_REQUIRE(f.click("Use: Research"));
  EOS_REQUIRE(f.click("Apply"));
  EOS_REQUIRE(commerce() == 0 && research() == 4);
  EOS_REQUIRE(countUse(f, 0, UseState::kResearch) == 3 && countUse(f, b, UseState::kResearch) == 1);
}

void check_shift() {
  Fixture f(0);
  f.edit(setCash);
  EOS_REQUIRE(f.click("Command"));
  EOS_REQUIRE(f.click("cell:52"));
  EOS_REQUIRE(q::grid(f.game(), 0)[52].module == 0);
  EOS_REQUIRE(f.click("Shift Right"));
  auto grid = q::grid(f.game(), 0);
  EOS_REQUIRE(grid[53].module && *grid[53].module == 0 && !grid[52].module);
  // Arrow keys shift while the grid is focused.
  f.ui.gridFocused = true;
  f.key(ImGuiKey_LeftArrow);
  grid = q::grid(f.game(), 0);
  EOS_REQUIRE(grid[52].module && !grid[54].module);
  f.ui.gridFocused = false;
  f.ui.modal = fe::Modal::None;
  // A module in the right-hand column disables Shift Right.
  f.edit([](eos::state::GameState &state) { state.stations[0].module_cell(11) = 2; });
  EOS_REQUIRE(!q::canShift(f.game(), 0, Direction::kRight));
  EOS_REQUIRE(f.headless.drawn("Shift Right") && !f.headless.click("Shift Right"));
  const auto before = f.session.save().blob;
  f.frames(4);
  EOS_REQUIRE(f.session.save().blob == before);
  EOS_REQUIRE(f.headless.click("Shift Left") == q::canShift(f.game(), 0, Direction::kLeft));
  f.frames(4);
}

void check_next_quarter_and_tabs() {
  {
    Fixture f(0);
    const auto &player = f.game().state().players[0];
    EOS_REQUIRE(f.headless.drawn(
        "Cash " + fe::money(player.cash) + " mcr (" +
        fe::delta(player.cash - player.last_quarter_cash) + ")"));
    // Research defaults: Shuttles off, no Shuttles tab, F7 does nothing.
    EOS_REQUIRE(!f.game().ruleFlags().shuttles);
    EOS_REQUIRE(f.headless.drawn("Probes") && !f.headless.drawn("Shuttles"));
    f.key(ImGuiKey_F7);
    EOS_REQUIRE(f.ui.tab == fe::Tab::Stations);
    f.key(ImGuiKey_F3);
    EOS_REQUIRE(f.ui.tab == fe::Tab::Commerce);
    EOS_REQUIRE(f.click("Stations"));
    EOS_REQUIRE(f.ui.tab == fe::Tab::Stations);
    // Next Quarter opens News.
    EOS_REQUIRE(f.click("Next Quarter"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::News);
    EOS_REQUIRE(fe::closeTopModal(f.ui));
    // Save Game emits SaveRequested; the session answers "host".
    EOS_REQUIRE(f.click("Save Game"));
    EOS_REQUIRE(f.ui.status.empty());
  }

  // A game set up with Shuttles on draws the tab and F7 selects it.
  Fixture shuttles(2);
  EOS_REQUIRE(shuttles.game().ruleFlags().shuttles);
  EOS_REQUIRE(shuttles.headless.drawn("Shuttles"));
  shuttles.key(ImGuiKey_F7);
  EOS_REQUIRE(shuttles.ui.tab == fe::Tab::Shuttles);
}

} // namespace

int main() {
  check_place_and_use();
  check_new_station_modal();
  check_use_scopes();
  check_shift();
  check_next_quarter_and_tabs();
  std::cout << "ui_stations passed\n";
  return 0;
}
