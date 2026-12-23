// F1 Stations: station list, grid, palette, inspector, New Station modal (P11 T9, 3.6).
#include "StationBuilder.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../../app/GameSession.hpp"
#include "../../game/GameConstants.hpp"
#include "../../game/queries/Advanced.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/NewStation.hpp"
#include "../../game/queries/Probes.hpp"
#include "../../game/queries/Stations.hpp"
#include "../Format.hpp"
#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityPanel.hpp"
#include "StationPanel.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using game::ShiftStation;
using game::construction::Rotation;
using game::construction::UseState;

const q::StationInfo *findStation(const std::vector<q::StationInfo> &list, std::size_t index) {
  for (const auto &info : list) {
    if (info.index == index)
      return &info;
  }
  return nullptr;
}

// "<used> / <total>": what the active modules draw on the station's support, against what
// they supply (SupportLine::use / have; kb/notes/scenes-construction.md section 44, the
// "Using" and "Have" columns of the Life/Galley/Power summary).
std::string supportText(const char *name, const q::SupportLine &line) {
  return std::string(name) + " " + std::to_string(line.use) + " / " + std::to_string(line.have);
}

// A station's name may be changed with a right click on its list entry. The popup holds a
// text field of at most Station::kNameMax characters.
constexpr const char *kRenamePopup = "Rename station##rename";

void drawRenamePopup(UiState &ui, Intents &out) {
  if (!ImGui::BeginPopup(kRenamePopup))
    return;
  imgui::text("Station name");
  std::array<char, eos::model::Station::kNameMax + 1> buffer{};
  ui.renameText.copy(buffer.data(), eos::model::Station::kNameMax);
  if (ui.renameFocus) {
    ImGui::SetKeyboardFocusHere();
    ui.renameFocus = false;
  }
  const bool entered = ImGui::InputText(
      "##renamefield", buffer.data(), buffer.size(), ImGuiInputTextFlags_EnterReturnsTrue);
  ui.renameText = buffer.data();
  const bool ok = imgui::button("OK##rename");
  ImGui::SameLine();
  const bool cancel = imgui::button("Cancel##rename");
  // Esc keeps the name. The popup is closed here rather than left to keyboard navigation,
  // which an application may leave off.
  if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
    ImGui::CloseCurrentPopup();
  } else if ((entered || ok) && !cancel) {
    out.list.push_back(renameStation(ui.player, ui.renameStation, ui.renameText));
    ImGui::CloseCurrentPopup();
  } else if (cancel) {
    ImGui::CloseCurrentPopup();
  }
  ImGui::EndPopup();
}

const char *groupName(q::ModuleGroup group) {
  switch (group) {
  case q::ModuleGroup::kCore:
    return "Core";
  case q::ModuleGroup::kEnergy:
    return "Energy";
  case q::ModuleGroup::kComm:
    return "Comm";
  case q::ModuleGroup::kResource:
    return "Resource";
  case q::ModuleGroup::kShuttle:
    return "Shuttle";
  case q::ModuleGroup::kFabrication:
    return "Fabrication";
  case q::ModuleGroup::kCargo:
    return "Cargo";
  case q::ModuleGroup::kOther:
    break;
  }
  return "Other";
}

const char *rotationName(Rotation rotation) {
  switch (rotation) {
  case Rotation::kZero:
    return "0";
  case Rotation::kQuarter:
    return "90";
  case Rotation::kHalf:
    return "180";
  case Rotation::kThreeQuarter:
    break;
  }
  return "270";
}

void rotate(UiState &ui) {
  ui.rotation = static_cast<Rotation>((static_cast<unsigned>(ui.rotation) + 1U) % 4U);
}

// Cell colours: Research, Commerce, Support, Inactive, and a module with no use choice.
ImU32 cellColour(const q::GridCell &cell) {
  if (!cell.module)
    return IM_COL32(24, 28, 36, 255);
  const auto uses = q::allowedUses(*cell.module);
  if (uses.empty())
    return IM_COL32(70, 78, 92, 255);
  switch (cell.use) {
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

// A module name that fits a cell: at most five characters.
std::string shortName(const std::string &name) {
  return name.size() <= 5 ? name : name.substr(0, 5);
}

void drawStationList(
    const game::Game &game, UiState &ui, Intents &out, const std::vector<q::StationInfo> &list) {
  if (imgui::button("New Station")) {
    ui.modal = Modal::NewStation;
    ui.newStationClass = 0;
    ui.newStationPlanet = game::constants::kNewStationPlanet;
    ui.newStationBody = game::constants::kNewStationBody;
  }
  imgui::text("Used / total   (right click a name to rename)");
  ImGui::BeginChild("##stationlist", ImVec2(0.0f, -150.0f), ImGuiChildFlags_Borders);
  for (const auto &info : list) {
    const std::string label = app::stationLabel(game, info.index) + "  " + info.className +
        "###station:" + std::to_string(info.index);
    if (imgui::selectable(label, info.index == ui.station) && info.index != ui.station) {
      ui.station = info.index;
      ui.cell = 0;
      ui.module.reset();
    }
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
      ui.renameStation = info.index;
      ui.renameText = app::stationLabel(game, info.index);
      ui.renameFocus = true;
      ImGui::OpenPopup(kRenamePopup);
    }
    ImGui::Indent();
    ImGui::TextDisabled(
        "%s / %s%s",
        info.location.empty() ? "--" : info.location.c_str(),
        info.planetName.c_str(),
        info.complete ? "  complete" : "");
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    // Two lines: the full names do not fit the list on one.
    imgui::text(supportText("Life Support", info.life) + "   " + supportText("Power", info.power));
    imgui::text(
        supportText("Galley & Gym", info.galleyGym) + "   Crew " + std::to_string(info.crew));
    ImGui::PopStyleColor();
    ImGui::Unindent();
  }
  drawRenamePopup(ui, out);
  ImGui::EndChild();
  ImGui::TextUnformatted("Stations by class");
  for (const auto &row : q::stationsByClass(game, ui.player)) {
    if (row.count != 0)
      imgui::valueRow(row.className, std::to_string(row.count));
  }
}

// The use a new module of the type is placed with: the "Place as" pick of its kind, or
// Inactive (no use) for a module that takes none.
UseState placeUseFor(const UiState &ui, std::size_t module) {
  const auto uses = q::allowedUses(module);
  if (uses.empty())
    return UseState::kInactive;
  return uses.size() == 2 ? ui.placeSupportUse : ui.placeUse;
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

// The use choices of the placed module whose anchor cell is `anchor`: for each use it can
// take (op 47's rows), This module, every module of its type on this station (the
// original's key G) and every module of its type on all the player's stations. Other
// module types are never changed. The right-click menu ("menu") lists each choice with
// the type name; the inspector ("pane") has a row of three short buttons per use, the full
// text in their tooltips, so it fits the pane.
void drawUseChoices(
    const game::Game &game,
    const UiState &ui,
    Intents &out,
    const std::vector<q::ModuleInfo> &modules,
    std::size_t anchor,
    const char *where) {
  const auto placed = q::placedModule(game, ui.station, anchor);
  if (!placed || placed->allowedUses.empty() || placed->id >= modules.size())
    return;
  const bool pane = std::string(where) == "pane";
  // No use changes on a station in flight; the other stations' modules still can.
  const auto info = q::classInfo(game, ui.station);
  const bool inFlight =
      info && info->cargoliner && info->cargoliner->state == q::LinerState::kInFlight;
  const std::string refusal = inFlight
      ? game.checkChangeUse({ui.player, ui.station, anchor, placed->use, false}).reason
      : std::string();
  const std::string &type = modules[placed->id].name;
  struct Scope {
    UseScope scope;
    const char *shortLabel;
    std::string label;
  };
  const Scope scopes[] = {
      {UseScope::kModule, "This module", "This module"},
      {UseScope::kStation, "This station", "All " + type + " modules on this station"},
      {UseScope::kAllStations, "All stations", "All " + type + " modules (every station)"}};
  for (const auto use : placed->allowedUses) {
    imgui::text(q::useName(placed->id, use) + ":");
    if (!pane)
      ImGui::Indent();
    for (const auto &scope : scopes) {
      const std::string id =
          "##" + std::string(where) + ":" + std::to_string(static_cast<unsigned>(use));
      bool pressed = false;
      const bool greyed = inFlight && scope.scope != UseScope::kAllStations;
      ImGui::BeginDisabled(greyed);
      if (pane) {
        if (scope.scope != UseScope::kModule)
          ImGui::SameLine();
        else
          ImGui::Indent();
        pressed = imgui::button(scope.shortLabel + id, !greyed);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
          ImGui::SetTooltip("%s", greyed ? refusal.c_str() : scope.label.c_str());
        if (scope.scope == UseScope::kAllStations)
          ImGui::Unindent();
      } else {
        pressed = imgui::selectable(
            scope.label + id, scope.scope == UseScope::kModule && placed->use == use);
        if (greyed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
          ImGui::SetTooltip("%s", refusal.c_str());
      }
      ImGui::EndDisabled();
      if (!pressed || greyed)
        continue;
      std::vector<StationAnchor> holding;
      if (scope.scope == UseScope::kAllStations) {
        for (const auto &held : q::stationsHolding(game, ui.player, placed->id))
          holding.push_back({held.station, held.anchor});
      }
      add(out, changeUse(ui.player, ui.station, anchor, use, scope.scope, holding));
    }
    if (!pane)
      ImGui::Unindent();
  }
}

struct CellRect {
  ImVec2 lo, hi;
};

constexpr ImU32 kPointColour = IM_COL32(255, 200, 40, 255);
constexpr ImU32 kGhostPointColour = IM_COL32(255, 200, 40, 170);
// The tint of the preview: the module can, or cannot, be placed there.
constexpr ImU32 kAllowedTint = IM_COL32(60, 220, 100, 80);
constexpr ImU32 kRefusedTint = IM_COL32(235, 50, 45, 110);

// One small triangle per connection point of a cell: `sides` has bit 0 left, 1 up,
// 2 right, 3 down (q::GridCell::connections). Each triangle lies inside the cell
// against the middle of its edge, its tip on the edge, pointing out of the cell.
void drawConnectionPoints(ImDrawList *draw, ImVec2 lo, ImVec2 hi, std::uint8_t sides, ImU32 colour) {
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
        dx < 0 ? lo.x + 1.0f : dx > 0 ? hi.x - 1.0f : mid.x,
        dy < 0 ? lo.y + 1.0f : dy > 0 ? hi.y - 1.0f : mid.y);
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

// The 12x12 grid: one `cell:<index>` selectable per cell, drawn over with the draw list.
// A module with a picture shows it, its docking ports being the connection points. Another
// module shows coloured cells with its connection points (drawConnectionPoints). Hovering an empty
// cell with a module chosen shows where it would go, tinted green when it can be placed there
// and red when not, with the reason in a tooltip.
void drawGrid(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const std::vector<q::ModuleInfo> &modules,
    float cellPx) {
  const float lineHeight = ImGui::GetTextLineHeight();
  const float spacingY = std::max(0.0f, cellPx - lineHeight);
  // Selectable boxes extend by half the item spacing up and down; the cursor moves
  // down by that half so a box is exactly the cell.
  const float offsetY = std::floor(spacingY * 0.5f);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, spacingY));
  ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));
  ImDrawList *draw = ImGui::GetWindowDrawList();
  std::array<CellRect, 144> rects{};
  std::optional<std::size_t> hoveredCell;
  bool openUseMenu = false;
  if (ImGui::BeginTable("##grid", 12, ImGuiTableFlags_NoSavedSettings)) {
    for (int c = 0; c < 12; ++c)
      ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, cellPx);
    for (std::size_t row = 0; row < 12; ++row) {
      ImGui::TableNextRow(ImGuiTableRowFlags_None, cellPx);
      for (std::size_t column = 0; column < 12; ++column) {
        ImGui::TableSetColumnIndex(static_cast<int>(column));
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + offsetY);
        const std::size_t i = row * 12 + column;
        const auto &cell = cells[i];
        const bool selected = cell.anchor && *cell.anchor == ui.cell;
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 0, 0, 0));
        const bool pressed = imgui::selectable("cell:" + std::to_string(i), false, ImVec2(cellPx, 0.0f));
        ImGui::PopStyleColor();
        const bool right = ImGui::IsItemClicked(ImGuiMouseButton_Right);
        const bool hovered = ImGui::IsItemHovered();
        const ImVec2 lo = ImGui::GetItemRectMin();
        const ImVec2 hi = ImGui::GetItemRectMax();
        const bool picture = moduleArtLoaded() && cell.module && cell.rotation &&
            moduleSprite(*cell.module, cell.use, *cell.rotation) != nullptr;
        draw->AddRectFilled(
            ImVec2(lo.x + 1, lo.y + 1),
            ImVec2(hi.x - 1, hi.y - 1),
            picture ? cellColour(q::GridCell{}) : cellColour(cell));
        if (!picture && cell.module && cell.anchor && *cell.anchor == i && *cell.module < modules.size()) {
          draw->PushClipRect(lo, hi, true);
          draw->AddText(
              ImVec2(lo.x + 3, lo.y + 3),
              IM_COL32(240, 240, 240, 255),
              shortName(modules[*cell.module].name).c_str());
          draw->PopClipRect();
        }
        if (selected && !picture)
          draw->AddRect(lo, hi, IM_COL32(255, 255, 255, 255), 0.0f, 0, 2.0f);
        else if (hovered && !selected)
          draw->AddRectFilled(lo, hi, IM_COL32(255, 255, 255, 40));
        // The picture has no name on it, so the pointer shows it.
        if (hovered && picture && *cell.module < modules.size()) {
          const auto use = q::useName(*cell.module, cell.use);
          const auto &name = modules[*cell.module].name;
          ImGui::SetTooltip("%s", (use.empty() ? name : name + ", " + use).c_str());
        }
        rects[i] = {lo, hi};
        if (hovered)
          hoveredCell = i;
        if (right) {
          // On a placed module that takes a use: select it and open its use menu.
          if (cell.module && cell.anchor && !q::allowedUses(*cell.module).empty()) {
            ui.cell = *cell.anchor;
            ui.module = *cell.module;
            ui.useMenuCell = *cell.anchor;
            openUseMenu = true;
          } else {
            rotate(ui);
          }
        } else if (pressed) {
          if (cell.module && cell.anchor) {
            ui.cell = *cell.anchor;
            ui.module = *cell.module;
          } else {
            placeAt(game, ui, out, modules, i);
          }
        }
      }
    }
    ImGui::EndTable();
    // Drawn after the table so no later cell covers them.
    std::array<bool, 144> pictured{}; // by anchor cell
    for (std::size_t i = 0; i < rects.size(); ++i) {
      const auto &cell = cells[i];
      if (!cell.module || !cell.rotation || cell.anchor != i)
        continue;
      const int row = static_cast<int>(i / 12);
      const int column = static_cast<int>(i % 12);
      auto parts = q::moduleFootprint(game, *cell.module, *cell.rotation);
      parts.erase(
          std::remove_if(
              parts.begin(),
              parts.end(),
              [&](const auto &part) {
                const int r = row + part.row;
                const int c = column + part.column;
                return r < 0 || c < 0 || r >= 12 || c >= 12;
              }),
          parts.end());
      pictured[i] = drawPicture(
          draw, *cell.module, cell.use, *cell.rotation, parts, 1.0f, [&](const auto &part) {
            return rects[static_cast<std::size_t>((row + part.row) * 12 + column + part.column)];
          });
    }
    for (std::size_t i = 0; i < rects.size(); ++i) {
      if (!cells[i].module)
        continue;
      if (!cells[i].anchor || !pictured[*cells[i].anchor]) {
        drawConnectionPoints(draw, rects[i].lo, rects[i].hi, cells[i].connections, kPointColour);
        continue;
      }
      if (*cells[i].anchor != ui.cell)
        continue;
      // The selected module: a line around the outside of its footprint.
      const auto same = [&](bool inside, std::size_t other) {
        return inside && cells[other].anchor == cells[i].anchor;
      };
      const ImU32 white = IM_COL32(255, 255, 255, 255);
      const ImVec2 lo = rects[i].lo;
      const ImVec2 hi = rects[i].hi;
      if (!same(i % 12 != 0, i - 1))
        draw->AddLine(lo, ImVec2(lo.x, hi.y), white, 2.0f);
      if (!same(i % 12 != 11, i + 1))
        draw->AddLine(ImVec2(hi.x, lo.y), hi, white, 2.0f);
      if (!same(i >= 12, i - 12))
        draw->AddLine(lo, ImVec2(hi.x, lo.y), white, 2.0f);
      if (!same(i < 132, i + 12))
        draw->AddLine(ImVec2(lo.x, hi.y), hi, white, 2.0f);
    }
    // The footprint the selected module would take with its anchor at the hovered empty
    // cell, at the current rotation, with its connection points.
    if (hoveredCell && !cells[*hoveredCell].module && ui.module &&
        *ui.module < modules.size()) {
      const int row = static_cast<int>(*hoveredCell / 12);
      const int column = static_cast<int>(*hoveredCell % 12);
      const auto parts = q::moduleFootprint(game, *ui.module, ui.rotation);
      // Placement refuses a footprint with any tile off the grid (construction R2), so the
      // preview is drawn only when every tile is on it: never a partly visible module.
      const bool fits = std::all_of(parts.begin(), parts.end(), [&](const auto &part) {
        const int r = row + part.row;
        const int c = column + part.column;
        return r >= 0 && c >= 0 && r < 12 && c < 12;
      });
      const auto check = game.checkPlaceModule(
          std::get<game::PlaceModule>(placement(game, ui, modules, *hoveredCell)));
      if (!check.allowed)
        ImGui::SetTooltip("%s", check.reason.c_str());
      const bool picture = fits &&
          drawPicture(
              draw,
              *ui.module,
              placeUseFor(ui, *ui.module),
              ui.rotation,
              parts,
              0.7f,
              [&](const auto &part) {
                return rects[static_cast<std::size_t>(
                    (row + part.row) * 12 + column + part.column)];
              });
      for (const auto &part : parts) {
        if (!fits)
          break;
        const auto &rect =
            rects[static_cast<std::size_t>((row + part.row) * 12 + column + part.column)];
        draw->AddRectFilled(rect.lo, rect.hi, check.allowed ? kAllowedTint : kRefusedTint);
        if (!picture)
          drawConnectionPoints(draw, rect.lo, rect.hi, part.sides, kGhostPointColour);
      }
    }
  }
  ImGui::PopStyleVar(2);
  if (openUseMenu)
    ImGui::OpenPopup("##usemenu");
  if (ImGui::BeginPopup("##usemenu")) {
    if (ui.useMenuCell)
      drawUseChoices(game, ui, out, modules, *ui.useMenuCell, "menu");
    ImGui::EndPopup();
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

void drawShiftButtons(const game::Game &game, UiState &ui, Intents &out) {
  struct Entry {
    const char *label;
    ShiftStation::Direction direction;
  };
  static const Entry entries[] = {
      {"Shift Up", ShiftStation::Direction::kUp},
      {"Shift Down", ShiftStation::Direction::kDown},
      {"Shift Left", ShiftStation::Direction::kLeft},
      {"Shift Right", ShiftStation::Direction::kRight}};
  for (std::size_t i = 0; i < 4; ++i) {
    if (i != 0)
      ImGui::SameLine();
    if (imgui::button(
            entries[i].label,
            game.checkShiftStation({ui.player, ui.station, entries[i].direction}).allowed))
      shiftOnce(game, ui, out, entries[i].direction);
  }
}

// A station built from cargo has no grid: its picture (op 4C of the original), which follows the
// building in four stages, and how far it is.
void drawCargoStation(const q::ClassInfo &info) {
  const auto &build = *info.build;
  std::string caption = info.className + " " + std::to_string(build.delivered) + " of " +
      std::to_string(build.needed);
  const int ore = info.ore ? *info.ore : 0;
  if (build.oreNeeded != 0)
    caption += ", ore " + std::to_string(ore) + " of " + std::to_string(build.oreNeeded);
  if (info.complete)
    caption += ", complete";
  imgui::text(caption);
  const int total = build.needed + build.oreNeeded;
  const int have =
      std::min<int>(build.delivered, build.needed) + std::min<int>(ore, build.oreNeeded);
  const float part =
      info.complete || total == 0 ? 1.0f : static_cast<float>(have) / static_cast<float>(total);
  const ImVec2 room = ImGui::GetContentRegionAvail();
  const float bar = ImGui::GetTextLineHeight() * 0.6f;
  const float side = std::clamp(
      std::min(room.x, room.y - bar - 2.0f * ImGui::GetStyle().ItemSpacing.y), 216.0f, 768.0f);
  ImGui::ProgressBar(part, ImVec2(std::min(side, room.x), bar), "");
  if (!hasStationPicture(info.classCode))
    return;
  const ImVec2 lo = ImGui::GetCursorScreenPos();
  const ImVec2 hi(lo.x + side, lo.y + side);
  ImGui::Dummy(ImVec2(side, side));
  auto *draw = ImGui::GetWindowDrawList();
  draw->AddRectFilled(lo, hi, IM_COL32(10, 12, 20, 255));
  drawStationPicture(
      draw, info.classCode, stationArtStage(have, total, info.complete), lo, side);
  draw->AddRect(lo, hi, IM_COL32(85, 85, 95, 255));
}

// The technology a module needs: "Energy A 50".
std::string needText(const q::TechnologyNeed &need) {
  return need.name + " " + levelText(need.letter, need.number);
}

void drawPalette(const std::vector<q::ModuleInfo> &modules, UiState &ui) {
  for (int g = 0; g <= static_cast<int>(q::ModuleGroup::kOther); ++g) {
    const auto group = static_cast<q::ModuleGroup>(g);
    std::vector<const q::ModuleInfo *> members;
    for (const auto &info : modules) {
      if (info.group == group)
        members.push_back(&info);
    }
    if (members.empty())
      continue;
    const std::string header = std::string(groupName(group)) + "###group:" + std::to_string(g);
    // The heading has the colour of the band on the group's modules: a strip in full colour
    // and a darker bar, so the white text stays readable.
    const ImVec4 colour = ImGui::ColorConvertU32ToFloat4(groupColour(group));
    const auto shade = [&](float k) {
      return ImVec4(colour.x * k, colour.y * k, colour.z * k, 1.0f);
    };
    ImGui::PushStyleColor(ImGuiCol_Header, shade(0.42f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, shade(0.55f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, shade(0.65f));
    const bool open = ImGui::CollapsingHeader(header.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
    ImGui::PopStyleColor(3);
    const ImVec2 lo = ImGui::GetItemRectMin();
    ImGui::GetWindowDrawList()->AddRectFilled(
        lo, ImVec2(lo.x + 5.0f, ImGui::GetItemRectMax().y), groupColour(group));
    if (!open)
      continue;
    for (const auto *info : members) {
      if (!info->available)
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
      if (imgui::selectable(info->name, ui.module && *ui.module == info->id))
        ui.module = info->id;
      if (!info->available) {
        ImGui::PopStyleColor();
        if (info->need && ImGui::IsItemHovered())
          ImGui::SetTooltip(
              "Needs %s (your level: %s)",
              needText(*info->need).c_str(),
              levelText(info->need->levelLetter, info->need->levelProgress).c_str());
      }
    }
  }
}

// The chosen module's footprint at the current rotation with its connection points; the
// anchor cell (where a click on the grid puts it) is outlined.
void drawFootprintPreview(const game::Game &game, const UiState &ui) {
  const auto parts = q::moduleFootprint(game, *ui.module, ui.rotation);
  if (parts.empty())
    return;
  int minRow = 0, maxRow = 0, minColumn = 0, maxColumn = 0;
  for (const auto &part : parts) {
    minRow = std::min(minRow, part.row);
    maxRow = std::max(maxRow, part.row);
    minColumn = std::min(minColumn, part.column);
    maxColumn = std::max(maxColumn, part.column);
  }
  const bool picture =
      moduleArtLoaded() && moduleSprite(*ui.module, UseState::kResearch, ui.rotation) != nullptr;
  const float px = picture ? 32.0f : 20.0f; // a cell
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  for (const auto &part : parts) {
    const ImVec2 lo(
        origin.x + static_cast<float>(part.column - minColumn) * px,
        origin.y + static_cast<float>(part.row - minRow) * px);
    const ImVec2 hi(lo.x + px, lo.y + px);
    draw->AddRectFilled(
        ImVec2(lo.x + 1, lo.y + 1),
        ImVec2(hi.x - 1, hi.y - 1),
        picture ? cellColour(q::GridCell{}) : IM_COL32(85, 85, 95, 255));
    if (part.row == 0 && part.column == 0)
      draw->AddRect(lo, hi, IM_COL32(255, 255, 255, 255));
    if (!picture)
      drawConnectionPoints(draw, lo, hi, part.sides, kPointColour);
  }
  drawPicture(
      draw,
      *ui.module,
      placeUseFor(ui, *ui.module),
      ui.rotation,
      parts,
      1.0f,
      [&](const auto &part) {
        const ImVec2 lo(
            origin.x + static_cast<float>(part.column - minColumn) * px,
            origin.y + static_cast<float>(part.row - minRow) * px);
        return CellRect{lo, ImVec2(lo.x + px, lo.y + px)};
      });
  ImGui::Dummy(ImVec2(
      static_cast<float>(maxColumn - minColumn + 1) * px,
      static_cast<float>(maxRow - minRow + 1) * px));
}

// "Place as": the use a new module of the chosen type is placed with (placeUseFor), set
// right after placing (PlaceModule::use). Shown only for a type that takes a use.
void drawPlaceAs(UiState &ui, std::size_t module) {
  const auto uses = q::allowedUses(module);
  if (uses.empty())
    return;
  UseState &pick = uses.size() == 2 ? ui.placeSupportUse : ui.placeUse;
  imgui::text("Place as:");
  for (const auto use : uses) {
    ImGui::SameLine();
    if (imgui::radio(q::useName(module, use) + "##placeas", pick == use))
      pick = use;
  }
}

// Deliver (op 47 for a cargo module): the placed module, or all of its type on this station,
// to the player's station at this place that takes them.
void drawDeliverPlaced(
    const game::Game &game,
    const UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells) {
  const auto module = *cells[ui.cell].module;
  std::size_t count = 0;
  for (std::size_t i = 0; i < cells.size(); ++i)
    count += cells[i].anchor == i && cells[i].module == module ? 1 : 0;
  const auto check = game.checkDeliverPlaced({ui.player, ui.station, ui.cell, false});
  imgui::text("Deliver to its station:");
  if (imgui::button("This module##deliverPlaced", check.allowed))
    add(out, Intent{deliverPlaced(ui.player, ui.station, ui.cell, false)});
  ImGui::SameLine();
  if (imgui::button("All " + std::to_string(count) + "##deliverPlacedAll", check.allowed))
    add(out, Intent{deliverPlaced(ui.player, ui.station, ui.cell, true)});
  if (!check.allowed)
    imgui::wrappedText(check.reason);
}

void drawInspector(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const std::vector<q::ModuleInfo> &modules,
    bool cargoStation) {
  if (!ui.module || *ui.module >= modules.size()) {
    imgui::text("Select a module");
    return;
  }
  const auto &info = modules[*ui.module];
  ImGui::TextUnformatted(info.name.c_str());
  ImGui::TextDisabled(
      "Crew %u   Tons %u", static_cast<unsigned>(info.crew), static_cast<unsigned>(info.tons));
  ImGui::TextDisabled(
      "Life Support %d   Galley & Gym %d   Power %d",
      static_cast<int>(info.life),
      static_cast<int>(info.galleyGym),
      static_cast<int>(info.power));
  imgui::valueRow("Buy", money(info.price));
  imgui::valueRow("To Operate", money(info.opCost));
  imgui::valueRow("Base Charge", money(info.baseCharge));
  imgui::valueRow("Ready on shuttles", std::to_string(info.readyStock));
  if (!cargoStation) {
    if (info.readyStock > 0)
      ImGui::TextDisabled("Place from shuttle stock");
    else if (game.ruleFlags().shuttles)
      imgui::wrappedText(kShuttleSourceHint);
    else
      ImGui::TextDisabled("Placing buys the module");
  }
  if (info.need) {
    imgui::valueRow("Needs", needText(*info.need));
    imgui::valueRow("Your level", levelText(info.need->levelLetter, info.need->levelProgress));
  }
  if (cargoStation) {
    imgui::wrappedText("This station takes only delivered cargo; no module is placed on it");
    return;
  }
  imgui::text(std::string("Rotation ") + rotationName(ui.rotation));
  drawFootprintPreview(game, ui);
  drawPlaceAs(ui, info.id);

  // The placed module at ui.cell, when it is of this type.
  if (ui.cell >= cells.size() || !cells[ui.cell].module || cells[ui.cell].anchor != ui.cell ||
      *cells[ui.cell].module != info.id)
    return;
  const auto placed = q::placedModule(game, ui.station, ui.cell);
  if (!placed)
    return;
  ImGui::Separator();
  // A module with no use (Command, Logistics, connectors and the like) is just "Placed".
  if (placed->allowedUses.empty()) {
    imgui::text("Placed");
    if (placed->id >= 27 && placed->id <= 37)
      drawDeliverPlaced(game, ui, out, cells);
    return;
  }
  imgui::text("Placed, " + q::useName(placed->id, placed->use));
  drawUseChoices(game, ui, out, modules, ui.cell, "pane");
}

// Free Form or Advanced, and which of the advanced types. A type brings its usual place.
void drawStationType(UiState &ui, const q::NewStationOffer &offer) {
  const auto choose = [&](const q::StationType &type) {
    ui.newStationClass = type.code;
    ui.newStationPlanet = type.planet;
    ui.newStationBody = type.body;
  };
  const q::StationType *chosen = &offer.types.front();
  const q::StationType *firstAdvanced = nullptr;
  for (const auto &type : offer.types) {
    if (type.code == ui.newStationClass)
      chosen = &type;
    if (type.code != 0 && firstAdvanced == nullptr)
      firstAdvanced = &type;
  }
  imgui::heading("Station type");
  if (imgui::radio("Free Form##stationtype", chosen->code == 0))
    choose(offer.types.front());
  ImGui::SameLine();
  if (imgui::radio("Advanced##stationtype", chosen->code != 0) && chosen->code == 0)
    choose(*firstAdvanced);
  if (ui.newStationClass == 0) {
    imgui::wrappedText(
        "Built from modules you place on its grid. Enough active modules of one kind make it a "
        "Science Lab, Communications Base, Life Science, Transportation Base or Construction "
        "Base.");
    return;
  }
  if (chosen->code == 0)
    chosen = firstAdvanced; // Advanced was pressed in this frame
  ImGui::SetNextItemWidth(-1.0f);
  if (ImGui::BeginCombo("##advancedtype", chosen->name.c_str(), ImGuiComboFlags_HeightLargest)) {
    for (const auto &type : offer.types) {
      if (type.code == 0)
        continue;
      ImGui::BeginDisabled(!type.allowed);
      if (imgui::selectable(
              type.name + "##type" + std::to_string(type.code), type.code == chosen->code) &&
          type.allowed)
        choose(type);
      ImGui::EndDisabled();
      if (!type.allowed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", type.reason.c_str());
    }
    ImGui::EndCombo();
  }
  std::string needs = "Built from " + std::to_string(chosen->cargo) + " delivered cargo modules";
  if (chosen->ore != 0)
    needs += " and " + std::to_string(chosen->ore) + " ore";
  std::string place;
  for (const auto &location : offer.locations) {
    if (location.planet == chosen->planet && location.body == chosen->body)
      place = location.name;
  }
  imgui::wrappedText(
      needs + "; it has no grid. Its usual place is " + place +
      ". The type and the place are fixed by the first delivery.");
}

void drawNewStationModal(const game::Game &game, UiState &ui, Intents &out) {
  if (!imgui::beginModal(
          "New Station##modal", ImVec2(700.0f, 480.0f), ui.modal == Modal::NewStation))
    return;
  const auto offer = q::newStationOffer(game, ui.player, ui.newStationClass);
  const auto planetNames = q::planetNames(game);
  const auto planetLabel = [&](std::size_t planet) {
    return planet < planetNames.size() ? planetNames[planet] : "Planet " + std::to_string(planet);
  };

  ImGui::BeginChild("##locations", ImVec2(300.0f, -40.0f), ImGuiChildFlags_Borders);
  std::size_t shownPlanet = 99;
  bool open = false;
  for (const auto &location : offer.locations) {
    if (location.planet != shownPlanet) {
      if (open)
        ImGui::TreePop();
      shownPlanet = location.planet;
      open = ImGui::TreeNodeEx(
          (planetLabel(location.planet) + "###planet:" + std::to_string(location.planet)).c_str(),
          ImGuiTreeNodeFlags_DefaultOpen);
    }
    if (!open)
      continue;
    const std::string planet = planetLabel(location.planet);
    const bool chosen =
        ui.newStationPlanet == location.planet && ui.newStationBody == location.body;
    ImGui::BeginDisabled(!location.allowed);
    if (imgui::selectable(planet + " / " + location.name, chosen) && location.allowed) {
      ui.newStationPlanet = location.planet;
      ui.newStationBody = location.body;
    }
    ImGui::EndDisabled();
    if (!location.allowed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
      ImGui::SetTooltip("%s", location.reason.c_str());
  }
  if (open)
    ImGui::TreePop();
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("##newstationtype", ImVec2(0.0f, -40.0f));
  drawStationType(ui, offer);
  ImGui::Separator();
  imgui::valueRow("Licence cost", money(offer.licence));
  imgui::valueRow(
      "Slots used", std::to_string(offer.slotsUsed) + " of " + std::to_string(offer.slotsMax));
  imgui::valueRow("Permits", std::to_string(offer.permits));
  imgui::valueRow("Loans must be 0", offer.loansClear ? "yes" : "no");
  if (!offer.canOpen)
    imgui::wrappedText(offer.reason);
  ImGui::EndChild();

  const auto check = game.checkNewStation(
      {ui.player, ui.newStationPlanet, ui.newStationBody, ui.newStationClass});
  ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 36.0f);
  if (imgui::button("Launch##newStation", check.allowed)) {
    add(out,
        Intent{newStation(
            ui.player, ui.newStationPlanet, ui.newStationBody, ui.newStationClass)});
    ui.stationsBeforeLaunch = game.state().stations.size();
    ui.modal = Modal::None;
  }
  ImGui::SameLine();
  if (imgui::button("Cancel"))
    ui.modal = Modal::None;
  imgui::endModal();
}

} // namespace

void drawStationBuilder(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  const auto list = q::stations(game, ui.player);
  if (ui.stationsBeforeLaunch) {
    if (game.state().stations.size() > *ui.stationsBeforeLaunch) {
      ui.station = game.state().stations.size() - 1;
      ui.cell = 0;
      ui.module.reset();
    }
    ui.stationsBeforeLaunch.reset();
  }
  if (!list.empty() && findStation(list, ui.station) == nullptr) {
    ui.station = list.front().index;
    ui.cell = 0;
    ui.module.reset();
  }
  const auto modules = q::catalogue(game, ui.player);
  const auto cells = list.empty() ? std::vector<q::GridCell>() : q::grid(game, ui.station);

  const auto info = list.empty() ? std::nullopt : q::classInfo(game, ui.station);
  // Modules that an older game placed on such a station stay within reach on the grid.
  const bool cargoStation = info && info->build &&
      std::none_of(cells.begin(), cells.end(), [](const auto &cell) { return !!cell.module; });

  imgui::beginPage("##stations");

  const float width = ImGui::GetContentRegionAvail().x;
  ImGui::BeginChild("##left", ImVec2(width * 0.27f, 0.0f));
  drawStationList(game, ui, out, list);
  ImGui::EndChild();
  ImGui::SameLine();

  ImGui::BeginChild("##centre", ImVec2(width * 0.43f, 0.0f));
  const ImVec2 areaMin = ImGui::GetCursorScreenPos();
  const ImVec2 areaMax(
      areaMin.x + ImGui::GetContentRegionAvail().x, areaMin.y + ImGui::GetContentRegionAvail().y);
  const bool areaHovered = ImGui::IsMouseHoveringRect(areaMin, areaMax);
  if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    ui.gridFocused = areaHovered;
  if (cargoStation) {
    drawStationPanel(game, ui, out);
    drawCargoStation(*info);
  } else if (cells.size() == 144) {
    drawStationPanel(game, ui, out);
    const float roomY = ImGui::GetContentRegionAvail().y - 70.0f;
    const float cellPx =
        std::clamp(std::min(ImGui::GetContentRegionAvail().x / 12.0f, roomY / 12.0f), 18.0f, 64.0f);
    drawGrid(game, ui, out, cells, modules, cellPx);
    drawShiftButtons(game, ui, out);
    // The popup blocks the mouse, not the keys.
    if (ui.modal == Modal::None && (ui.gridFocused || areaHovered)) {
      if (ImGui::IsKeyPressed(ImGuiKey_R, false))
        rotate(ui);
      if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
        shiftOnce(game, ui, out, ShiftStation::Direction::kUp);
      if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
        shiftOnce(game, ui, out, ShiftStation::Direction::kDown);
      if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
        shiftOnce(game, ui, out, ShiftStation::Direction::kLeft);
      if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
        shiftOnce(game, ui, out, ShiftStation::Direction::kRight);
    }
  } else {
    imgui::text("No station");
  }
  ImGui::EndChild();
  ImGui::SameLine();

  ImGui::BeginChild("##right", ImVec2(0.0f, 0.0f));
  ImGui::BeginChild(
      "##palette", ImVec2(0.0f, ImGui::GetContentRegionAvail().y * 0.4f), ImGuiChildFlags_Borders);
  drawPalette(modules, ui);
  ImGui::EndChild();
  ImGui::BeginChild("##inspector", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
  drawInspector(game, ui, out, cells, modules, cargoStation);
  ImGui::EndChild();
  ImGui::EndChild();

  imgui::endPage();

  drawNewStationModal(game, ui, out);
}

} // namespace eos::frontend
