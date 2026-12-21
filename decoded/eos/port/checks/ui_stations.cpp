// Top bar, tab bar and Station Builder, headless (P11 T9).
#include <algorithm>
#include <cstddef>
#include <iterator>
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
#include "../game/queries/Modules.hpp"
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

// Stations with their support and Weather Centers (module 13). Each step is
// {module, cell, rotation}. The first has three Weather Centers, the second one.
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
const std::vector<Step> kThreeCenters = {
    {0, 61, 0}, // Command (5,1)
    {8, 63, 0}, // Long Connector (5,3), left to the Command's right
    {8, 65, 0}, // Long Connector (5,5)
    {1, 75, 1}, // Logistics (6,3)-(7,3), up to (5,3)
    {2, 76, 1}, // Station Power (6,4)-(7,4), up to (5,4)
    {6, 77, 1}, // Galley & Gym (6,5)-(7,5), up to (5,5)
    {3, 51, 1}, // Life A (4,3), down to (5,3)
    {3, 52, 1}, // Life A (4,4), down to (5,4)
    {13, 53, 3}, // Weather Center (4,5), down to (5,5)
    {13, 54, 3}, // Weather Center (4,6), down to (5,6)
    {13, 78, 1}}; // Weather Center (6,6), up to (5,6)
const std::vector<Step> kOneCenter = {
    {0, 61, 0},
    {8, 63, 0},
    {8, 65, 0},
    {1, 75, 1},
    {2, 76, 1},
    {6, 77, 1},
    {3, 51, 1},
    {13, 53, 3}};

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
  f.command(place(0, 1, 4, 6, 0));
  f.command(place(0, 2, 3, 4, 3));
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

// The grid draws one small triangle per connection point, inside the cell it leaves from,
// its tip on that cell's edge, pointing out; a module with several points shows all of
// them. Triangles are found in the draw data by their colour (StationBuilder.cpp
// kPointColour).
struct Triangle {
  ImVec2 tip;
  int dx, dy; // the direction the tip points
};

std::vector<Triangle> connectionTriangles() {
  const ImU32 colour = IM_COL32(255, 200, 40, 255);
  std::vector<Triangle> result;
  const ImDrawData *data = ImGui::GetDrawData();
  EOS_REQUIRE(data != nullptr);
  for (int l = 0; l < data->CmdListsCount; ++l) {
    std::vector<ImVec2> points;
    for (const auto &vertex : data->CmdLists[l]->VtxBuffer) {
      if (vertex.col == colour)
        points.push_back(vertex.pos);
    }
    EOS_REQUIRE(points.size() % 3 == 0);
    for (std::size_t i = 0; i < points.size(); i += 3) {
      const ImVec2 *p = &points[i];
      // The base is axis-aligned; the tip is the vertex off the base's line.
      for (int t = 0; t < 3; ++t) {
        const ImVec2 &a = p[(t + 1) % 3];
        const ImVec2 &b = p[(t + 2) % 3];
        const ImVec2 &tip = p[t];
        if (a.x == b.x && tip.x != a.x)
          result.push_back({tip, tip.x < a.x ? -1 : 1, 0});
        else if (a.y == b.y && tip.y != a.y)
          result.push_back({tip, 0, tip.y < a.y ? -1 : 1});
        else
          continue;
        break;
      }
    }
  }
  return result;
}

void check_connection_triangles() {
  Fixture f(0);
  f.edit(setCash);
  // Command at (4,4): left, up and down on (4,4), right on (4,5). Computer Lab at (4,6)
  // joins that right point; it covers (4,6) (4,7) (3,6) (3,7), with left and down on
  // (4,6) and up on (3,6).
  f.command(place(0, 0, 4, 4, 0));
  f.command(place(0, 14, 4, 6, 0));
  f.ui.module.reset();
  f.frames(2);
  struct Expected {
    std::size_t cell;
    int dx, dy;
  };
  const Expected expected[] = {
      {52, -1, 0}, {52, 0, -1}, {52, 0, 1}, {53, 1, 0},
      {54, -1, 0}, {54, 0, 1}, {42, 0, -1}};
  const auto triangles = connectionTriangles();
  EOS_REQUIRE(triangles.size() == std::size(expected));
  for (const auto &want : expected) {
    ImVec2 lo, hi;
    EOS_REQUIRE(f.headless.bounds("cell:" + std::to_string(want.cell), lo, hi));
    std::size_t found = 0;
    for (const auto &triangle : triangles) {
      if (triangle.dx != want.dx || triangle.dy != want.dy)
        continue;
      const ImVec2 &tip = triangle.tip;
      if (tip.x < lo.x || tip.x > hi.x || tip.y < lo.y || tip.y > hi.y)
        continue;
      // The tip is on the edge it points through.
      const float edge = want.dx < 0 ? tip.x - lo.x
          : want.dx > 0              ? hi.x - tip.x
          : want.dy < 0              ? tip.y - lo.y
                                     : hi.y - tip.y;
      if (edge <= 2.0f)
        ++found;
    }
    EOS_REQUIRE(found == 1);
  }
}

// Hovering an empty cell with a module chosen previews its footprint: the outline (the
// translucent white fill) is exactly the union of the footprint cells, and every ghost
// triangle lies inside the cell it leaves from, tip on the edge it points through.
struct Poly {
  std::vector<ImVec2> v;
};

std::vector<Poly> drawnWithColour(ImU32 colour, std::size_t perShape) {
  std::vector<Poly> result;
  const ImDrawData *data = ImGui::GetDrawData();
  EOS_REQUIRE(data != nullptr);
  for (int l = 0; l < data->CmdListsCount; ++l) {
    std::vector<ImVec2> points;
    for (const auto &vertex : data->CmdLists[l]->VtxBuffer) {
      if (vertex.col == colour)
        points.push_back(vertex.pos);
    }
    EOS_REQUIRE(points.size() % perShape == 0);
    for (std::size_t i = 0; i < points.size(); i += perShape)
      result.push_back({{points.begin() + i, points.begin() + i + perShape}});
  }
  return result;
}

bool near(float a, float b) {
  return a - b <= 0.51f && b - a <= 0.51f; // AA fill insets 0.5
}

void check_preview_geometry() {
  Fixture f(0);
  f.edit(setCash);
  f.command(place(0, 0, 4, 4, 0));
  const auto modules = q::catalogue(f.game(), 0);
  const std::size_t hover = 7 * 12 + 6; // empty; footprints of any rotation stay on the grid
  EOS_REQUIRE(!q::grid(f.game(), 0)[hover].module);
  const ImU32 ghost = IM_COL32(255, 200, 40, 170);
  const ImU32 fill = IM_COL32(255, 255, 255, 50);
  std::size_t shapes = 0;
  for (std::size_t module = 0; module < modules.size(); ++module) {
    for (unsigned r = 0; r < 4; ++r) {
      const auto rotation = static_cast<eos::game::construction::Rotation>(r);
      const auto parts = q::moduleFootprint(f.game(), module, rotation);
      f.ui.module = module;
      f.ui.rotation = rotation;
      f.headless.frame([&] {});
      f.frames(2);
      ImVec2 hlo, hhi;
      EOS_REQUIRE(f.headless.bounds("cell:" + std::to_string(hover), hlo, hhi));
      ImGui::GetIO().AddMousePosEvent((hlo.x + hhi.x) * 0.5f, (hlo.y + hhi.y) * 0.5f);
      f.frames(3);
      const auto cellRect = [&](int row, int column, ImVec2 &lo, ImVec2 &hi) {
        return f.headless.bounds("cell:" + std::to_string(row * 12 + column), lo, hi);
      };
      // The outline: one filled rectangle per footprint cell, exactly the cell.
      const auto fills = drawnWithColour(fill, 4);
      std::size_t onGrid = 0;
      for (const auto &part : parts) {
        const int row = int(hover / 12) + part.row, column = int(hover % 12) + part.column;
        EOS_REQUIRE(row >= 0 && row < 12 && column >= 0 && column < 12);
        ++onGrid;
        ImVec2 lo, hi;
        EOS_REQUIRE(cellRect(row, column, lo, hi));
        std::size_t match = 0;
        for (const auto &poly : fills) {
          bool all = true;
          for (const auto &p : poly.v)
            all = all && (near(p.x, lo.x) || near(p.x, hi.x)) && (near(p.y, lo.y) || near(p.y, hi.y));
          if (all)
            ++match;
        }
        EOS_REQUIRE(match == 1);
      }
      EOS_REQUIRE(fills.size() == onGrid);
      // The triangles: every vertex inside its cell, the tip on the edge it points through.
      const auto triangles = drawnWithColour(ghost, 3);
      std::size_t want = 0;
      for (const auto &part : parts) {
        const int row = int(hover / 12) + part.row, column = int(hover % 12) + part.column;
        ImVec2 lo, hi;
        EOS_REQUIRE(cellRect(row, column, lo, hi));
        for (int side = 0; side < 4; ++side) {
          if ((part.sides & (1U << side)) == 0)
            continue;
          ++want;
          const int dx = eos::game::construction::kSideColumnStep[side];
          const int dy = eos::game::construction::kSideRowStep[side];
          std::size_t found = 0;
          for (const auto &t : triangles) {
            bool inside = true;
            for (const auto &p : t.v)
              inside = inside && p.x >= lo.x - 0.5f && p.x <= hi.x + 0.5f && p.y >= lo.y - 0.5f &&
                  p.y <= hi.y + 0.5f;
            if (!inside)
              continue;
            // The tip: the vertex nearest the edge it points through.
            float best = 1e9f;
            for (const auto &p : t.v) {
              const float e = dx < 0 ? p.x - lo.x : dx > 0 ? hi.x - p.x : dy < 0 ? p.y - lo.y : hi.y - p.y;
              best = std::min(best, e);
            }
            const ImVec2 &a = t.v[0], &b = t.v[1], &c = t.v[2];
            // Direction: the triangle's centroid sits on the opposite side of the tip.
            const float cx = (a.x + b.x + c.x) / 3, cy = (a.y + b.y + c.y) / 3;
            const bool dir = dx != 0 ? (dx < 0 ? best <= 2.0f && cx - lo.x < (hi.x - lo.x) * 0.5f
                                               : best <= 2.0f && hi.x - cx < (hi.x - lo.x) * 0.5f)
                                     : (dy < 0 ? best <= 2.0f && cy - lo.y < (hi.y - lo.y) * 0.5f
                                               : best <= 2.0f && hi.y - cy < (hi.y - lo.y) * 0.5f);
            if (dir)
              ++found;
          }
          EOS_REQUIRE(found >= 1);
        }
      }
      EOS_REQUIRE(triangles.size() == want);
      ++shapes;
    }
  }
  EOS_REQUIRE(shapes == modules.size() * 4);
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
  check_connection_triangles();
  check_preview_geometry();
  check_new_station_modal();
  check_use_scopes();
  check_shift();
  check_next_quarter_and_tabs();
  std::cout << "ui_stations passed\n";
  return 0;
}
