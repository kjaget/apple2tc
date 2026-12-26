// The grid of the Stations page (P11 T9): the connection points of what stands there, the preview
// of what is to be placed, moving the station, and that the grid hides while nobody uses it.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <string>
#include <variant>
#include <vector>

#include "../game/queries/Modules.hpp"
#include "../game/queries/Stations.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
using eos::game::construction::Rotation;
using eos::model::Megacredits;
using eos::state::GameState;
using Direction = eos::game::ShiftStation::Direction;

void makeRich(GameState &state) {
  state.players[0].cash = Megacredits::from_ticks_unchecked(200000);
  state.players[0].loans = {};
}

std::string cellLabel(std::size_t cell) {
  return "cell:" + std::to_string(cell);
}

eos::game::Command
place(std::size_t station, std::size_t module, std::size_t cell, unsigned rotation) {
  return fe::place(
      0, station, cell / 12, cell % 12, module, static_cast<Rotation>(rotation), false);
}

struct Rect {
  ImVec2 lo, hi;
};
Rect cellRect(const UiFixture &f, std::size_t cell) {
  Rect rect;
  EOS_REQUIRE(f.headless.bounds(cellLabel(cell), rect.lo, rect.hi));
  return rect;
}

// The shapes of `corners` corners that the last frame drew in just this colour.
std::vector<std::vector<ImVec2>> drawnIn(ImU32 colour, std::size_t corners) {
  std::vector<std::vector<ImVec2>> shapes;
  const ImDrawData *data = ImGui::GetDrawData();
  EOS_REQUIRE(data != nullptr);
  for (int list = 0; list < data->CmdListsCount; ++list) {
    std::vector<ImVec2> points;
    for (const auto &vertex : data->CmdLists[list]->VtxBuffer) {
      if (vertex.col == colour)
        points.push_back(vertex.pos);
    }
    EOS_REQUIRE(points.size() % corners == 0);
    for (auto at = points.begin(); at != points.end(); at += static_cast<std::ptrdiff_t>(corners))
      shapes.emplace_back(at, at + static_cast<std::ptrdiff_t>(corners));
  }
  return shapes;
}

// A module without a picture shows one small triangle for each of its connection points, in the
// cell that it leaves from, its tip on that cell's edge, pointing out. (No picture is loaded here.)
void checkConnectionPoints(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  // Command at (4,4): left, up and down on (4,4), right on (4,5). Computer Lab at (4,6)
  // joins that right point; it covers (4,6) (4,7) (3,6) (3,7), with left and down on
  // (4,6) and up on (3,6).
  f.send(place(0, 0, 52, 0));
  f.send(place(0, 14, 54, 0));
  f.frames(2);
  struct Point {
    std::size_t cell;
    int dx, dy;
  };
  const Point points[] = {
      {52, -1, 0}, {52, 0, -1}, {52, 0, 1}, {53, 1, 0}, {54, -1, 0}, {54, 0, 1}, {42, 0, -1}};
  const auto triangles = drawnIn(IM_COL32(255, 200, 40, 255), 3);
  EOS_REQUIRE(triangles.size() == std::size(points));
  for (const auto &want : points) {
    const Rect cell = cellRect(f, want.cell);
    const auto found = std::count_if(triangles.begin(), triangles.end(), [&](const auto &t) {
      // The base lies along the axes; the tip is the corner off its line.
      for (std::size_t i = 0; i < 3; ++i) {
        const ImVec2 &tip = t[i], &a = t[(i + 1) % 3], &b = t[(i + 2) % 3];
        const bool upright = a.x == b.x && tip.x != a.x, level = a.y == b.y && tip.y != a.y;
        if (!upright && !level)
          continue;
        const int dx = !upright ? 0 : tip.x < a.x ? -1 : 1, dy = upright ? 0 : tip.y < a.y ? -1 : 1;
        const float edge = dx < 0 ? tip.x - cell.lo.x
            : dx > 0              ? cell.hi.x - tip.x
            : dy < 0              ? tip.y - cell.lo.y
                                  : cell.hi.y - tip.y;
        return dx == want.dx && dy == want.dy && tip.x >= cell.lo.x && tip.x <= cell.hi.x &&
            tip.y >= cell.lo.y && tip.y <= cell.hi.y && edge <= 2.0f;
      }
      return false;
    });
    EOS_REQUIRE(found == 1);
  }
}

// The preview in the cell: green where the chosen module can be placed, red where not, never both.
std::vector<std::vector<ImVec2>> preview(const UiFixture &f, std::size_t cell) {
  const auto command = place(0, *f.ui.module, cell, static_cast<unsigned>(f.ui.rotation));
  const bool allowed = f.game().checkPlaceModule(std::get<eos::game::PlaceModule>(command)).allowed;
  const auto green = drawnIn(IM_COL32(60, 220, 100, 80), 4),
             red = drawnIn(IM_COL32(235, 50, 45, 110), 4);
  EOS_REQUIRE((allowed ? red : green).empty());
  return allowed ? green : red;
}

// Over an empty cell the chosen module is shown as it would stand: a tint over exactly the cells
// that it covers. Where a part of it would be off the grid nothing is shown, and a press places
// nothing.
void checkPreview(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  f.send(place(0, 0, 52, 0));
  const auto near = [](float a, float b) { return std::fabs(a - b) <= 0.51f; };
  const ImVec2 away(4, static_cast<float>(setting.height) * 0.5f);
  const std::size_t modules = q::catalogue(f.game(), 0).size();
  std::size_t fitting = 0, refused = 0;
  for (std::size_t module = 0; module < modules; ++module) {
    for (unsigned turn = 0; turn < 4; ++turn) {
      f.ui.module = module;
      f.ui.cell = fe::UiState::kNoCell;
      f.ui.rotation = static_cast<Rotation>(turn);
      const auto parts = q::moduleFootprint(f.game(), module, f.ui.rotation);
      // One in the middle, where every module fits, and the four corners.
      for (const std::size_t cell : {90U, 0U, 11U, 132U, 143U}) {
        const auto before = q::grid(f.game(), 0);
        EOS_REQUIRE(!before[cell].module);
        f.pointAt(away); // so that the grid stays awake
        EOS_REQUIRE(preview(f, cell).empty());
        f.pointAt(cellLabel(cell));
        const auto tints = preview(f, cell);
        std::vector<std::size_t> covered;
        for (const auto &part : parts) {
          const int row = static_cast<int>(cell / 12) + part.row,
                    column = static_cast<int>(cell % 12) + part.column;
          if (row >= 0 && row < 12 && column >= 0 && column < 12)
            covered.push_back(static_cast<std::size_t>(row * 12 + column));
        }
        const bool fits = covered.size() == parts.size();
        EOS_REQUIRE(fits || cell != 90);
        if (fits) {
          ++fitting;
          EOS_REQUIRE(tints.size() == parts.size());
          for (const auto place : covered) {
            const Rect rect = cellRect(f, place);
            EOS_REQUIRE(std::count_if(tints.begin(), tints.end(), [&](const auto &tint) {
                          return std::all_of(tint.begin(), tint.end(), [&](const ImVec2 &p) {
                            return (near(p.x, rect.lo.x) || near(p.x, rect.hi.x)) &&
                                (near(p.y, rect.lo.y) || near(p.y, rect.hi.y));
                          });
                        }) == 1);
          }
          continue;
        }
        ++refused;
        EOS_REQUIRE(tints.empty() && f.click(cellLabel(cell)));
        const auto after = q::grid(f.game(), 0);
        EOS_REQUIRE(std::equal(
            before.begin(), before.end(), after.begin(), [](const auto &a, const auto &b) {
              return a.module == b.module;
            }));
      }
    }
  }
  EOS_REQUIRE(fitting > modules * 4 && refused > modules);
}

// What the preview says is what the game then does: every cell and every turn, on a station with
// free and blocked places, with the money and without.
void checkAnswer() {
  UiFixture f;
  f.start();
  f.edit(makeRich);
  f.send(place(0, 0, 64, 0));
  f.send(place(0, 8, 66, 0));
  std::size_t allowed = 0, refused = 0, poor = 0;
  for (const bool rich : {true, false}) {
    if (!rich)
      f.edit([](GameState &state) { state.players[0].cash = {}; });
    // Short Connector, Life A, Solar Collector, ShuttlePort, and Life LH2 (no technology yet).
    for (const std::size_t module : {7U, 3U, 9U, 22U, 5U}) {
      for (std::size_t cell = 0; cell < 144; ++cell) {
        for (unsigned turn = 0; turn < 4; ++turn) {
          const auto command = place(0, module, cell, turn);
          const auto check = f.game().checkPlaceModule(std::get<eos::game::PlaceModule>(command));
          auto session = f.session;
          EOS_REQUIRE(session.apply(eos::app::Intent{command}).accepted == check.allowed);
          EOS_REQUIRE(check.allowed == check.reason.empty());
          ++(check.allowed ? allowed : refused);
          poor += check.reason == "Not enough cash" ? 1 : 0;
        }
      }
    }
  }
  EOS_REQUIRE(allowed > 0 && refused > 0 && poor > 0);
}

// The whole station moves by the keys beside the grid and by the arrow keys.
void checkShift(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  f.send(place(0, 0, 52, 0)); // Command, two cells
  f.frames(2);
  const auto stands = [&](std::size_t cell) {
    const auto grid = q::grid(f.game(), 0);
    std::size_t modules = 0;
    for (const auto &one : grid)
      modules += one.module ? 1 : 0;
    return modules == 2 && grid[cell].module == 0U && grid[cell].anchor == cell;
  };
  EOS_REQUIRE(
      stands(52) && f.click("##Shift Right") && stands(53) && f.click("##Shift Down") &&
      stands(65));
  EOS_REQUIRE(f.click("##Shift Left") && stands(64) && f.click("##Shift Up") && stands(52));
  // The arrow keys do it after a press on the grid, or while the mouse is over it; not in a dialog,
  // and not where one types.
  EOS_REQUIRE(f.click("All##group") && !f.ui.gridFocused);
  f.key(ImGuiKey_LeftArrow);
  EOS_REQUIRE(stands(52));
  f.pointAt(cellLabel(100));
  f.key(ImGuiKey_LeftArrow);
  EOS_REQUIRE(stands(51));
  f.key(ImGuiKey_DownArrow);
  EOS_REQUIRE(stands(63));
  f.key(ImGuiKey_RightArrow);
  EOS_REQUIRE(stands(64));
  f.key(ImGuiKey_UpArrow);
  EOS_REQUIRE(stands(52));
  EOS_REQUIRE(f.click(cellLabel(52)) && f.ui.gridFocused);
  f.key(ImGuiKey_RightArrow);
  EOS_REQUIRE(stands(53) && !ImGui::GetIO().NavVisible); // they do not move ImGui's cursor
  f.key(ImGuiKey_LeftArrow);
  EOS_REQUIRE(f.click("Options"));
  f.key(ImGuiKey_LeftArrow);
  EOS_REQUIRE(stands(52));
  f.key(ImGuiKey_Escape);

  // Against the edge there is no way on.
  f.edit([](GameState &state) { state.stations[0].module_cells[11] = 2; });
  EOS_REQUIRE(
      !f.game().checkShiftStation({0, 0, Direction::kRight}).allowed && f.drawn("##Shift Right") &&
      !f.enabled("##Shift Right"));
  const auto before = f.session.save().blob;
  f.pointAt(cellLabel(100));
  f.key(ImGuiKey_RightArrow);
  f.clickAt(f.middleOf("##Shift Right"));
  EOS_REQUIRE(f.session.save().blob == before);
  EOS_REQUIRE(
      f.enabled("##Shift Left") == f.game().checkShiftStation({0, 0, Direction::kLeft}).allowed);
}

// The grid with its marks and keys is there while somebody uses it, and goes when the mouse has
// rested for 5 s, or 15 s where a module is about to be placed (user decision, 2026-12-25). It
// comes back at the next movement.
void checkRest(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit(makeRich);
  const auto seconds = [&](double time) { f.frames(static_cast<int>(std::lround(time * 60))); };
  const auto whole = [&] { return f.drawn("L") && f.drawn("12") && f.drawn("##Shift Up"); };
  const auto gone = [&] {
    return !f.drawn("L") && !f.drawn("12") && !f.drawn("##Shift Up") && f.drawn(cellLabel(0));
  };
  const ImVec2 cell = f.middleOf(cellLabel(100));
  f.pointAt(cell);
  EOS_REQUIRE(whole());
  seconds(4.8);
  EOS_REQUIRE(whole() && f.ui.gridRest.shown == 1.0f);
  seconds(0.7); // it fades
  EOS_REQUIRE(f.ui.gridRest.shown > 0.0f && f.ui.gridRest.shown < 1.0f);
  seconds(0.6);
  EOS_REQUIRE(gone());
  f.pointAt(ImVec2(cell.x + 20, cell.y));
  seconds(0.2);
  EOS_REQUIRE(whole() && f.ui.gridRest.shown == 1.0f);

  // Longer with a module in the hand. Then a press without a movement brings the grid back and does
  // nothing else, for nobody saw where it would go; the next one places the module.
  f.ui.module = 0;
  f.pointAt(cell);
  seconds(14.5);
  EOS_REQUIRE(whole() && f.ui.gridRest.shown == 1.0f);
  seconds(1.7);
  EOS_REQUIRE(gone());
  const auto press = [&] {
    ImGui::GetIO().AddMouseButtonEvent(0, true);
    f.frames(2);
    ImGui::GetIO().AddMouseButtonEvent(0, false);
    seconds(0.3);
  };
  press();
  EOS_REQUIRE(whole() && !q::grid(f.game(), 0)[100].module && f.sent.empty());
  press();
  EOS_REQUIRE(q::grid(f.game(), 0)[100].module == 0U && f.sent.size() == 1);
  // So it is with the keys that shift the station.
  f.ui.module.reset();
  f.pointAt("##Shift Up");
  seconds(6.5);
  EOS_REQUIRE(gone());
  press();
  EOS_REQUIRE(whole() && q::grid(f.game(), 0)[100].module && f.sent.size() == 1);
  press();
  EOS_REQUIRE(
      !q::grid(f.game(), 0)[100].module && q::grid(f.game(), 0)[88].module == 0U &&
      f.sent.size() == 2);

  // The keys wake it too, a dialog keeps it, and so does another page.
  seconds(7);
  EOS_REQUIRE(gone());
  f.key(ImGuiKey_R);
  seconds(0.2);
  EOS_REQUIRE(whole() && f.ui.rotation == Rotation::kQuarter);
  f.ui.modal = fe::Modal::Options;
  seconds(7);
  EOS_REQUIRE(whole());
  f.key(ImGuiKey_Escape);
  seconds(4);
  EOS_REQUIRE(whole());
  f.ui.tab = fe::Tab::Commerce;
  seconds(7);
  f.ui.tab = fe::Tab::Stations;
  f.frames(2);
  EOS_REQUIRE(whole());
}

} // namespace

int main() {
  checkAnswer();
  inEverySetting([](const Setting &setting) {
    checkConnectionPoints(setting);
    checkPreview(setting);
    checkShift(setting);
    checkRest(setting);
  });
  std::cout << "ui_station_grid passed\n";
  return 0;
}
