#include "StationGrid.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../../game/queries/Advanced.hpp"
#include "../art/ModuleArt.hpp"
#include "../skin/Shell.hpp"
#include "StationTemplates.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;
using game::ShiftStation;
using game::construction::Rotation;
using game::construction::UseState;

// Cell colours: Research, Commerce, Support, Inactive, and a module with no use choice.
ImU32 cellColour(std::size_t module, UseState use) {
  const auto uses = q::allowedUses(module);
  if (uses.empty())
    return IM_COL32(70, 78, 92, 255);
  switch (use) {
  case UseState::kResearch:
    if (uses.size() == 2) // Support
      return IM_COL32(120, 110, 70, 255);
    return IM_COL32(50, 90, 160, 255);
  case UseState::kCommerce:
    return IM_COL32(40, 130, 90, 255);
  case UseState::kInactive:
    break;
  }
  return IM_COL32(85, 85, 95, 255);
}

// The action a click on the empty `cell` takes: place the chosen module there.
game::Command placement(
    const game::Game &game,
    const UiState &ui,
    const std::vector<q::ModuleInfo> &modules,
    std::size_t cell) {
  return place(
      ui.player,
      ui.station,
      cell / 12,
      cell % 12,
      *ui.module,
      ui.rotation,
      game.ruleFlags().shuttles || modules[*ui.module].readyStock > 0,
      placeUseFor(ui, *ui.module));
}

void placeAt(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::ModuleInfo> &modules,
    std::size_t cell) {
  if (!ui.module || *ui.module >= modules.size())
    return;
  add(out, placement(game, ui, modules, cell));
  ui.cell = cell;
}

struct CellRect {
  ImVec2 lo, hi;
};

constexpr ImU32 kPointColour = IM_COL32(255, 200, 40, 255);
// The tint of the preview: the module can, or cannot, be placed there.
constexpr ImU32 kAllowedTint = IM_COL32(60, 220, 100, 80);
constexpr ImU32 kRefusedTint = IM_COL32(235, 50, 45, 110);

// One small triangle per connection point of a cell: `sides` has bit 0 left, 1 up,
// 2 right, 3 down (q::GridCell::connections). Each triangle lies inside the cell
// against the middle of its edge, its tip on the edge, pointing out of the cell.
void drawConnectionPoints(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    std::uint8_t sides,
    ImU32 colour) {
  const float size = std::min(hi.x - lo.x, hi.y - lo.y);
  const float depth = std::max(3.0f, size * 0.22f);
  const float half = std::max(3.0f, size * 0.2f);
  const ImVec2 mid((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
  for (std::size_t side = 0; side < 4; ++side) {
    if ((sides & (1U << side)) == 0)
      continue;
    const float dx = static_cast<float>(game::construction::kSideColumnStep[side]);
    const float dy = static_cast<float>(game::construction::kSideRowStep[side]);
    const ImVec2 tip(
        dx < 0       ? lo.x + 1.0f
            : dx > 0 ? hi.x - 1.0f
                     : mid.x,
        dy < 0       ? lo.y + 1.0f
            : dy > 0 ? hi.y - 1.0f
                     : mid.y);
    const ImVec2 base(tip.x - dx * depth, tip.y - dy * depth);
    ImVec2 a(base.x - dy * half, base.y + dx * half);
    ImVec2 b(base.x + dy * half, base.y - dx * half);
    // Clockwise on screen, as ImGui's anti-aliased fill expects.
    if ((a.x - tip.x) * (b.y - tip.y) - (a.y - tip.y) * (b.x - tip.x) < 0.0f)
      std::swap(a, b);
    draw->AddTriangleFilled(tip, a, b, colour);
  }
}

// A module's picture over the footprint cells `parts`; rectOf gives the screen rectangle of a
// part. False, with nothing drawn, when there is no picture for it.
template <typename RectOf>
bool drawPicture(
    ImDrawList *draw,
    std::size_t module,
    UseState use,
    Rotation rotation,
    const std::vector<game::construction::FootprintCell> &parts,
    float alpha,
    RectOf rectOf) {
  const auto *sprite = moduleArtLoaded() ? moduleSprite(module, use, rotation) : nullptr;
  if (sprite == nullptr || parts.empty())
    return false;
  CellRect all = rectOf(parts.front());
  for (const auto &part : parts) {
    const CellRect rect = rectOf(part);
    all.lo = ImVec2(std::min(all.lo.x, rect.lo.x), std::min(all.lo.y, rect.lo.y));
    all.hi = ImVec2(std::max(all.hi.x, rect.hi.x), std::max(all.hi.y, rect.hi.y));
  }
  drawModuleSprite(draw, *sprite, all.lo, all.hi, alpha);
  return true;
}

void outlineModule(
    ImDrawList *draw,
    const std::vector<q::GridCell> &cells,
    const std::array<Box, 144> &rects,
    std::size_t anchor,
    ImU32 colour,
    float thick) {
  for (std::size_t i = 0; i < rects.size(); ++i) {
    if (!cells[i].anchor || *cells[i].anchor != anchor)
      continue;
    const auto same = [&](bool inside, std::size_t other) {
      return inside && cells[other].anchor == cells[i].anchor;
    };
    const ImVec2 lo = rects[i].lo, hi = rects[i].hi;
    const float t = thick * 0.5f;
    if (!same(i % 12 != 0, i - 1))
      draw->AddRectFilled(ImVec2(lo.x - t, lo.y - t), ImVec2(lo.x + t, hi.y + t), colour);
    if (!same(i % 12 != 11, i + 1))
      draw->AddRectFilled(ImVec2(hi.x - t, lo.y - t), ImVec2(hi.x + t, hi.y + t), colour);
    if (!same(i >= 12, i - 12))
      draw->AddRectFilled(ImVec2(lo.x - t, lo.y - t), ImVec2(hi.x + t, lo.y + t), colour);
    if (!same(i < 132, i + 12))
      draw->AddRectFilled(ImVec2(lo.x - t, hi.y - t), ImVec2(hi.x + t, hi.y + t), colour);
  }
}

// Whether a part of a module that stands in the cell `from` is on the grid.
bool onGrid(std::size_t from, const game::construction::FootprintCell &part) {
  const int row = static_cast<int>(from / 12) + part.row,
            column = static_cast<int>(from % 12) + part.column;
  return row >= 0 && column >= 0 && row < 12 && column < 12;
}

// The parts of the module that are on the grid.
std::vector<game::construction::FootprintCell> partsOf(
    const game::Game &game,
    const q::BlueprintModule &module) {
  auto parts = q::moduleFootprint(game, module.module, module.rotation);
  parts.erase(
      std::remove_if(
          parts.begin(), parts.end(), [&](const auto &part) { return !onGrid(module.cell, part); }),
      parts.end());
  return parts;
}

std::vector<std::size_t> cellsOf(const game::Game &game, const q::BlueprintModule &module) {
  std::vector<std::size_t> cells;
  for (const auto &part : partsOf(game, module))
    cells.push_back(static_cast<std::size_t>(module.cell + 12 * part.row + part.column));
  return cells;
}

// One module on a grid whose upper left corner is `at`.
void drawModule(
    ImDrawList *draw,
    const game::Game &game,
    const q::BlueprintModule &module,
    ImVec2 at,
    float cell,
    float alpha = 1.0f) {
  const auto parts = partsOf(game, module);
  const auto rectOf = [&](const auto &part) {
    const ImVec2 lo(
        at.x + static_cast<float>(module.cell % 12 + part.column) * cell,
        at.y + static_cast<float>(module.cell / 12 + part.row) * cell);
    return CellRect{lo, ImVec2(lo.x + cell, lo.y + cell)};
  };
  if (drawPicture(draw, module.module, module.use, module.rotation, parts, alpha, rectOf))
    return;
  for (const auto &part : parts) {
    const auto rect = rectOf(part);
    draw->AddRectFilled(rect.lo, rect.hi, fade(cellColour(module.module, module.use), alpha));
    drawConnectionPoints(draw, rect.lo, rect.hi, part.sides, fade(kPointColour, alpha));
  }
}

void shiftOnce(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    ShiftStation::Direction direction) {
  if (game.checkShiftStation({ui.player, ui.station, direction}))
    add(out, Intent{shiftStation(ui.player, ui.station, direction)});
}

// What the module in the cell `anchor` does: a row of keys for it, for all of its type here and for
// all that the player has. One press does it.
void drawUseMenu(
    const game::Game &game,
    const UiState &ui,
    Intents &out,
    const std::vector<q::ModuleInfo> &modules,
    std::size_t anchor) {
  const auto placed = q::placedModule(game, ui.station, anchor);
  if (!placed || placed->allowedUses.empty() || placed->id >= modules.size())
    return;
  const std::size_t uses = placed->allowedUses.size();
  constexpr float kRows = 44, kNames = 112, kKeys = 116;
  Box body;
  if (!beginSmall(
          "##usemenu",
          modules[placed->id].name,
          Icon::kPower,
          32 + kNames + static_cast<float>(uses) * kKeys,
          50 + 3 * kRows + 14,
          body))
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  // Nothing is switched on a station in flight; the modules of the others still can be.
  const auto info = q::classInfo(game, ui.station);
  const bool inFlight =
      info && info->cargoliner && info->cargoliner->state == q::LinerState::kInFlight;
  struct Row {
    UseScope scope;
    const char *name, *id;
  };
  constexpr Row kRowsOf[] = {
      {UseScope::kModule, "This one", "one"},
      {UseScope::kStation, "All here", "here"},
      {UseScope::kAllStations, "All stations", "all"}};
  float y = body.lo.y;
  for (const auto &row : kRowsOf) {
    const bool open = !inFlight || row.scope == UseScope::kAllStations;
    text(
        draw,
        Face::kBody,
        19,
        ImVec2(body.lo.x, y + px(kRows - 6) * 0.5f),
        open ? c.ink : c.dim,
        row.name);
    for (std::size_t i = 0; i < uses; ++i) {
      const auto use = placed->allowedUses[i];
      const ImVec2 lo(body.lo.x + px(kNames) + static_cast<float>(i) * px(kKeys), y),
          hi(lo.x + px(kKeys - 5), y + px(kRows - 6));
      const std::string label = q::useName(placed->id, use) + "##menu:" + row.id;
      const bool pressed = segment(
          label,
          lo,
          hi,
          row.scope == UseScope::kModule && placed->use == use,
          useColour(placed->id, use),
          open,
          18);
      if (!open && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip(
            "%s",
            game.checkChangeUse({ui.player, ui.station, anchor, placed->use, false})
                .reason.c_str());
      if (!pressed)
        continue;
      std::vector<StationAnchor> holding;
      if (row.scope == UseScope::kAllStations) {
        for (const auto &held : q::stationsHolding(game, ui.player, placed->id))
          holding.push_back({held.station, held.anchor});
      }
      add(out, changeUse(ui.player, ui.station, anchor, use, row.scope, holding));
      ImGui::CloseCurrentPopup();
    }
    y += px(kRows);
  }
  endSmall();
}

// The modules of the plan that do not stand there yet, as they would stand: those that are placed
// now in the tint of the answer, and those that cannot be here yet fainter.
void drawPlan(
    ImDrawList *draw,
    const game::Game &game,
    const q::BlueprintPlan &plan,
    ImVec2 at,
    float cell,
    float show) {
  using Part = q::BlueprintPlan::Part;
  for (const auto &module : plan.modules) {
    if (module.part == Part::kThere)
      continue;
    const bool now = module.part == Part::kPlaced;
    drawModule(draw, game, module.at, at, cell, (now ? 0.75f : 0.35f) * show);
    if (!now)
      continue;
    for (const auto covered : cellsOf(game, module.at)) {
      const ImVec2 lo(
          at.x + static_cast<float>(covered % 12) * cell,
          at.y + static_cast<float>(covered / 12) * cell);
      draw->AddRectFilled(
          lo,
          ImVec2(lo.x + cell, lo.y + cell),
          fade(plan.check ? kAllowedTint : kRefusedTint, show));
    }
  }
}

void drawGrid(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const std::vector<q::ModuleInfo> &modules,
    const q::BlueprintPlan *plan,
    ImVec2 at,
    float cell,
    float show,
    bool woken) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const ImVec2 end(at.x + 12 * cell, at.y + 12 * cell);
  const bool lines = look() == Look::kMissionControl;
  const ImU32 light = lines ? c.accent : IM_COL32(226, 236, 255, 255);
  // Darker where the station is built, so that it stands out from the planet.
  draw->AddRectFilled(at, end, fade(IM_COL32(3, 7, 16, 96), show));
  for (int i = 0; i <= 12 && show > 0.0f; ++i) {
    const float x = at.x + static_cast<float>(i) * cell, y = at.y + static_cast<float>(i) * cell;
    const ImU32 line = fade(light, (i == 0 || i == 12 ? 0.42f : 0.13f) * show);
    draw->AddRectFilled(ImVec2(x, at.y), ImVec2(x + 1, end.y), line);
    draw->AddRectFilled(ImVec2(at.x, y), ImVec2(end.x, y + 1), line);
    if (i == 12)
      break;
    const float mid = cell * 0.5f;
    // Written over space and planet alike, so on a shadow.
    const auto mark = [&](ImVec2 spot, const std::string &name) {
      text(
          draw,
          Face::kBold,
          17,
          ImVec2(spot.x + 1, spot.y + 1),
          fade(IM_COL32(0, 4, 12, 210), show),
          name,
          0.5f);
      text(draw, Face::kBold, 17, spot, fade(IM_COL32(214, 230, 250, 225), show), name, 0.5f);
    };
    mark(ImVec2(x + mid, at.y - px(14)), std::to_string(i + 1));
    mark(ImVec2(at.x - px(15), y + mid), std::string(1, static_cast<char>('A' + i)));
  }
  // How the chosen template goes on a place. A press places it there, or chooses the module that is
  // in its way.
  const auto *chosen = plan != nullptr ? templateNamed(ui.templates, ui.chosenTemplate) : nullptr;
  const auto planAt = [&](std::size_t place) {
    return chosen != nullptr
        ? std::optional(q::planBlueprint(game, ui.player, ui.station, chosen->blueprint, place))
        : std::nullopt;
  };
  std::array<Box, 144> rects{};
  std::optional<std::size_t> hoveredCell;
  bool openUseMenu = false;
  for (std::size_t i = 0; i < 144; ++i) {
    const ImVec2 lo(
        at.x + static_cast<float>(i % 12) * cell, at.y + static_cast<float>(i / 12) * cell);
    rects[i] = {lo, ImVec2(lo.x + cell, lo.y + cell)};
    const auto state = hit("cell:" + std::to_string(i), lo, rects[i].hi);
    const auto &here = cells[i];
    if (ImGui::IsItemHovered())
      hoveredCell = i;
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
      if (here.module && here.anchor && !q::allowedUses(*here.module).empty()) {
        clearStationChoice(ui);
        ui.cell = *here.anchor;
        ui.module = *here.module;
        ui.useMenuCell = *here.anchor;
        openUseMenu = true;
      } else {
        turnModule(ui);
      }
    } else if (state.pressed) {
      const auto there = woken ? std::nullopt : planAt(i);
      if (there && (there->check || !here.module)) {
        placeTemplate(ui, out, *there);
      } else if (here.module && here.anchor) {
        clearStationChoice(ui);
        ui.cell = *here.anchor;
        ui.module = *here.module;
      } else if (!woken) {
        placeAt(game, ui, out, modules, i);
      }
    }
  }
  const auto rectOf = [&](std::size_t from) {
    return [&, from](const auto &part) {
      const auto to = static_cast<std::size_t>(
          (static_cast<int>(from / 12) + part.row) * 12 + static_cast<int>(from % 12) +
          part.column);
      return CellRect{rects[to].lo, rects[to].hi};
    };
  };
  drawModules(draw, game, cells, at, cell);
  // The template is seen where the mouse is, if a press there is about it, and without the mouse
  // where its key places it.
  const auto there = hoveredCell ? planAt(*hoveredCell) : std::nullopt;
  const bool free = hoveredCell && !cells[*hoveredCell].module, fitsThere = there && there->check;
  const auto *shown = !hoveredCell ? plan : there && (free || fitsThere) ? &*there : nullptr;
  if (shown != nullptr && show > 0.0f)
    drawPlan(draw, game, *shown, at, cell, show);
  if (hoveredCell && !fitsThere && cells[*hoveredCell].module && cells[*hoveredCell].anchor) {
    const auto &here = cells[*hoveredCell];
    if (*here.anchor != ui.cell)
      outlineModule(draw, cells, rects, *here.anchor, fade(IM_COL32_WHITE, 0.55f * show), px(2));
    if (*here.module < modules.size() && show > 0.5f) {
      const auto use = q::useName(*here.module, here.use);
      const auto &name = modules[*here.module].name;
      ImGui::SetTooltip("%s", (use.empty() ? name : name + ", " + use).c_str());
    }
  }
  if (ui.cell < cells.size() && cells[ui.cell].module && cells[ui.cell].anchor == ui.cell) {
    outlineModule(draw, cells, rects, ui.cell, fade(c.accent, 0.28f * show), px(8));
    outlineModule(draw, cells, rects, ui.cell, fade(c.accent, show), px(2.5f));
  }
  if (show < 0.5f) {
    // Nobody is at the grid: only the station.
  } else if (
      hoveredCell && !cells[*hoveredCell].module && ui.module && *ui.module < modules.size()) {
    const auto parts = q::moduleFootprint(game, *ui.module, ui.rotation);
    const bool fits = std::all_of(
        parts.begin(), parts.end(), [&](const auto &part) { return onGrid(*hoveredCell, part); });
    const auto check = game.checkPlaceModule(
        std::get<game::PlaceModule>(placement(game, ui, modules, *hoveredCell)));
    if (!check.allowed)
      ImGui::SetTooltip("%s", check.reason.c_str());
    if (fits) {
      drawPicture(
          draw,
          *ui.module,
          placeUseFor(ui, *ui.module),
          ui.rotation,
          parts,
          0.75f,
          rectOf(*hoveredCell));
      for (const auto &part : parts) {
        const auto rect = rectOf(*hoveredCell)(part);
        draw->AddRectFilled(rect.lo, rect.hi, check.allowed ? kAllowedTint : kRefusedTint);
      }
    }
  } else if (free) {
    draw->AddRectFilled(rects[*hoveredCell].lo, rects[*hoveredCell].hi, fade(light, 0.10f));
    if (there && !there->check)
      ImGui::SetTooltip("%s", there->check.reason.c_str());
  }
  if (openUseMenu)
    ImGui::OpenPopup("##usemenu");
  if (ui.useMenuCell)
    drawUseMenu(game, ui, out, modules, *ui.useMenuCell);
}

// Moving the whole station: a cross of keys in the free margin to the right of the grid, or one
// above the other where that margin is narrow.
void drawShiftKeys(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const Box &margin,
    float show,
    bool woken) {
  if (show <= 0.0f)
    return;
  setAlpha(show);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  struct Entry {
    const char *label;
    const char *hint;
    ShiftStation::Direction direction;
    int turns;
    float x, y;
  };
  static const Entry entries[] = {
      {"##Shift Up", "Shift the station up", ShiftStation::Direction::kUp, 0, 1, 0},
      {"##Shift Down", "Shift the station down", ShiftStation::Direction::kDown, 2, 1, 2},
      {"##Shift Left", "Shift the station left", ShiftStation::Direction::kLeft, 3, 0, 1},
      {"##Shift Right", "Shift the station right", ShiftStation::Direction::kRight, 1, 2, 1}};
  const float side = px(32), step = px(34);
  const bool cross = margin.w() >= 3 * step + px(14);
  const float wide = cross ? 3 * step : step, high = cross ? 3 * step : 4 * step;
  const ImVec2 at(std::round((margin.lo.x + margin.hi.x - wide) * 0.5f) + 1, margin.hi.y - high);
  if (cross) {
    // On a dark plate: the planet behind may be light.
    draw->AddRectFilled(
        ImVec2(at.x - px(6), at.y - px(28)),
        ImVec2(at.x + wide + px(4), at.y + high + px(4)),
        fade(IM_COL32(4, 9, 18, 170), show),
        px(look() == Look::kMissionControl ? 0 : 7));
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(at.x + wide * 0.5f - px(1), at.y - px(13)),
        IM_COL32(226, 236, 255, 190),
        "SHIFT",
        0.5f,
        1.5f);
  }
  int row = 0;
  for (const auto &entry : entries) {
    const ImVec2 lo(
        at.x + (cross ? entry.x * step : 0.0f),
        at.y + (cross ? entry.y : static_cast<float>(row++)) * step),
        hi(lo.x + side, lo.y + side);
    const bool allowed = game.checkShiftStation({ui.player, ui.station, entry.direction}).allowed;
    if (button(entry.label, lo, hi, allowed) && !woken)
      shiftOnce(game, ui, out, entry.direction);
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("%s", entry.hint);
    icon(
        draw,
        Icon::kArrow,
        ImVec2((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f),
        17,
        allowed ? colours().button : colours().buttonOff,
        entry.turns);
  }
  setAlpha(1.0f);
}

// How much of the grid is to be seen, 0..1. When the mouse has not moved over the page for some
// seconds the station is alone over its planet; the next movement brings the grid back. So does a
// click without one, and it is `woken`: it does nothing else, for nobody saw where it would go.
struct GridShow {
  float part;
  bool woken;
};
GridShow gridShow(UiState &ui, const Box &pageArea, bool placing) {
  constexpr double kRest = 5.0, kRestPlacing = 15.0; // s
  auto &rest = ui.gridRest;
  const ImGuiIO &io = ImGui::GetIO();
  const double now = ImGui::GetTime();
  const ImVec2 mouse = io.MousePos;
  const bool over = ImGui::IsMousePosValid() && mouse.x >= pageArea.lo.x &&
      mouse.x < pageArea.hi.x && mouse.y >= pageArea.lo.y && mouse.y < pageArea.hi.y;
  const bool moved = std::fabs(mouse.x - rest.mouseX) + std::fabs(mouse.y - rest.mouseY) > 3.0f;
  if (moved) {
    rest.mouseX = mouse.x;
    rest.mouseY = mouse.y;
  }
  const bool keys = ImGui::IsKeyDown(ImGuiKey_R) || ImGui::IsKeyDown(ImGuiKey_UpArrow) ||
      ImGui::IsKeyDown(ImGuiKey_DownArrow) || ImGui::IsKeyDown(ImGuiKey_LeftArrow) ||
      ImGui::IsKeyDown(ImGuiKey_RightArrow);
  if ((over && (moved || io.MouseWheel != 0.0f || ImGui::IsAnyMouseDown())) || keys ||
      ui.modal != Modal::None ||
      ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) ||
      ImGui::GetFrameCount() != rest.frame + 1)
    rest.used = now;
  rest.frame = ImGui::GetFrameCount();
  if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    rest.woken = rest.resting && !moved;
  rest.resting = now - rest.used > (placing ? kRestPlacing : kRest);
  rest.shown = std::clamp(
      rest.shown + (rest.resting ? -io.DeltaTime / 0.9f : io.DeltaTime / 0.15f), 0.0f, 1.0f);
  return {bare() ? 0.0f : rest.shown, rest.woken};
}

} // namespace

UseState placeUseFor(const UiState &ui, std::size_t module) {
  const auto uses = q::allowedUses(module);
  if (uses.empty())
    return UseState::kInactive;
  return uses.size() == 2 ? ui.placeSupportUse : ui.placeUse;
}

ImU32 useColour(std::size_t module, UseState use) {
  if (use == UseState::kInactive)
    return kOffLight;
  if (use == UseState::kCommerce)
    return kCommerceLight;
  return q::allowedUses(module).size() == 2 ? kSupportLight : kResearchLight;
}

void turnModule(UiState &ui) {
  ui.rotation = static_cast<Rotation>((static_cast<unsigned>(ui.rotation) + 1U) % 4U);
}

void drawModules(
    ImDrawList *draw,
    const game::Game &game,
    const std::vector<q::GridCell> &cells,
    ImVec2 at,
    float cell) {
  for (std::size_t i = 0; i < cells.size(); ++i) {
    const auto &here = cells[i];
    if (here.module && here.rotation && here.anchor == i)
      drawModule(
          draw,
          game,
          {*here.module, static_cast<std::uint8_t>(i), *here.rotation, here.use},
          at,
          cell);
  }
}

void drawBlueprint(
    ImDrawList *draw,
    const game::Game &game,
    const q::Blueprint &blueprint,
    const Box &box,
    float most) {
  if (blueprint.empty())
    return;
  const auto extent = q::extentOf(game, blueprint);
  const float cell = std::max(
      1.0f,
      std::floor(std::min(
          {box.w() / static_cast<float>(extent.columns()),
           box.h() / static_cast<float>(extent.rows()),
           px(most)})));
  const ImVec2 mid = box.mid(),
               at(std::round(
                      mid.x - static_cast<float>(extent.left + extent.right + 1) * 0.5f * cell),
                  std::round(
                      mid.y - static_cast<float>(extent.top + extent.foot + 1) * 0.5f * cell));
  for (const auto &module : blueprint)
    drawModule(draw, game, module, at, cell);
}

void drawStationGrid(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const std::vector<q::ModuleInfo> &modules,
    const q::BlueprintPlan *plan,
    const Scene &page,
    const Box &scene) {
  const ImVec2 mouse = ImGui::GetMousePos();
  const bool over = mouse.x >= scene.lo.x && mouse.x < scene.hi.x && mouse.y >= scene.lo.y &&
      mouse.y < scene.hi.y;
  if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    ui.gridFocused = over;
  // The figures stand above the grid and the letters to its left.
  const float frame = px(page.consoles ? 6 : 12), marks = px(28), keys = px(38);
  const float cell = std::floor(std::min(
      {(scene.w() - 2 * frame - marks - keys) / 12,
       (scene.h() - 2 * frame - marks) / 12,
       64.0f * std::max(1.0f, windowScale())}));
  const float centre = std::clamp(
      (scene.lo.x + scene.hi.x) * 0.5f,
      scene.lo.x + frame + marks + 6 * cell,
      scene.hi.x - frame - keys - 6 * cell);
  const ImVec2 at(
      std::round(centre - 6 * cell),
      std::round((scene.lo.y + scene.hi.y + marks - 12 * cell) * 0.5f));
  const auto under = [&]() -> const q::GridCell * {
    if (mouse.x < at.x || mouse.y < at.y || mouse.x >= at.x + 12 * cell ||
        mouse.y >= at.y + 12 * cell)
      return nullptr;
    return &cells
        [static_cast<std::size_t>((mouse.y - at.y) / cell) * 12 +
         static_cast<std::size_t>((mouse.x - at.x) / cell)];
  }();
  const auto [show, woken] = gridShow(
      ui, page.page, under != nullptr && (plan != nullptr || (ui.module && !under->module)));
  drawGrid(game, ui, out, cells, modules, plan, at, cell, show, woken);
  drawShiftKeys(
      game,
      ui,
      out,
      {ImVec2(at.x + 12 * cell, at.y), ImVec2(scene.hi.x - frame, at.y + 12 * cell)},
      show,
      woken);
  if (ui.modal == Modal::None && (ui.gridFocused || over) && !ImGui::GetIO().WantTextInput) {
    takeKeys({ImGuiKey_UpArrow, ImGuiKey_DownArrow, ImGuiKey_LeftArrow, ImGuiKey_RightArrow});
    if (ImGui::IsKeyPressed(ImGuiKey_R, false))
      turnModule(ui);
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
      shiftOnce(game, ui, out, ShiftStation::Direction::kUp);
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
      shiftOnce(game, ui, out, ShiftStation::Direction::kDown);
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
      shiftOnce(game, ui, out, ShiftStation::Direction::kLeft);
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
      shiftOnce(game, ui, out, ShiftStation::Direction::kRight);
  }
}

} // namespace eos::frontend
