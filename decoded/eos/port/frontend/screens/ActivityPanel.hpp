#pragma once

// The parts Commerce and Research both draw: the module table frame, the activity detail
// block and the 4x4 activity grid. Standings and the Encyclopedia share the level and
// module-name texts.
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "../../game/Game.hpp"
#include "../../game/queries/Activities.hpp"
#include "../UiState.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityFocus.hpp"
#include "imgui.h"

namespace eos::frontend {

// The level letter as stored and its progress inside the level: "B 07". A letter past 'Z'
// is written as the letters past Z: "Z+3 45".
std::string levelText(char letter, unsigned progress);
std::string levelText(const game::queries::ActivityInfo &activity);

// Design colours of the level letters (P11 3.6: letters A-D, E and above in D's colour).
ImU32 levelColour(char letter);

// The names of the activity's module types.
std::vector<std::string>
moduleNameList(const game::Game &game, const game::queries::ActivityInfo &activity);

// The same names, comma separated; "--" when there are none.
std::string moduleNames(const game::Game &game, const game::queries::ActivityInfo &activity);

// A table column with a share of the table's spare width. It is at least as wide as its
// name and, for a money column, as a signed figure of seven characters.
inline void figureColumn(const char *name, bool money = false) {
  float width = ImGui::CalcTextSize(name, nullptr, true).x;
  if (money)
    width = std::max(width, ImGui::CalcTextSize("+1,234.5").x);
  ImGui::TableSetupColumn(name, ImGuiTableColumnFlags_WidthStretch, width);
}

inline constexpr float kModuleTableWidth = 960.0f;

// The table of module types above the activity grid. The first column, "Module", selects
// and highlights rows. `columns` counts it; `setupColumns` sets up the others and
// `drawCells(row)` fills them. Row has `id` and `name`. `allRows` submits the rows out of
// view too, for a table whose rows differ in height.
template <typename Row, typename SetupColumns, typename DrawCells>
void drawModuleTable(
    const char *tableId,
    int columns,
    UiState &ui,
    const std::vector<Row> &rows,
    const ActivityFocus &focus,
    const SetupColumns &setupColumns,
    const DrawCells &drawCells,
    const std::vector<imgui::HeaderGroup> &groups,
    bool allRows = false,
    float tableWidth = kModuleTableWidth) {
  // The table is left of the activity detail; room is kept under it for the activity grid
  // (4 rows) and its caption.
  constexpr float kGridReserve = 240.0f;
  const float height = std::max(120.0f, ImGui::GetContentRegionAvail().y - kGridReserve);
  constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders |
      ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings;
  if (!ImGui::BeginTable(tableId, columns, kFlags, ImVec2(tableWidth, height)))
    return;
  ImGui::TableSetupScrollFreeze(0, 2);
  // The Module column is as wide as the longest module name (plus cell padding).
  float nameWidth = ImGui::CalcTextSize("Module").x;
  for (const auto &row : rows)
    nameWidth = std::max(nameWidth, ImGui::CalcTextSize(row.name.c_str()).x);
  ImGui::TableSetupColumn(
      "Module",
      ImGuiTableColumnFlags_WidthFixed,
      nameWidth + 2.0f * ImGui::GetStyle().CellPadding.x + 4.0f);
  setupColumns();
  imgui::groupedHeaders(groups);

  // Rows out of view are not submitted.
  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(rows.size()));
  if (allRows)
    clipper.IncludeItemsByIndex(0, static_cast<int>(rows.size()));
  while (clipper.Step()) {
    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
      const auto &row = rows[static_cast<std::size_t>(i)];
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::PushID(static_cast<int>(row.id));
      if (imgui::selectable(row.name, false))
        clickModule(ui, row.id);
      ImGui::PopID();
      drawCells(row);
      imgui::markTableRow(row.name, focus.hasModule(row.id));
    }
  }
  ImGui::EndTable();
}

// The detail of the selected activity: its name, the screen's figures (`drawFigures`) and
// the modules in it, one per line. A selection out of range moves to the first activity.
template <typename DrawFigures>
void drawActivityDetail(
    const game::Game &game,
    UiState &ui,
    const std::vector<game::queries::ActivityInfo> &activities,
    const DrawFigures &drawFigures) {
  if (activities.empty())
    return;
  if (ui.activity >= activities.size())
    ui.activity = 0;
  const auto &activity = activities[ui.activity];
  imgui::text(activity.name);
  drawFigures(activity);
  imgui::text("Modules In Activity");
  // The dash also keeps a line's label apart from the table row of the same name.
  for (const auto &name : moduleNameList(game, activity))
    imgui::text("- " + name);
}

// The 4x4 activity grid. `fillCell(activity, cell)` sets a tile's value and colour.
template <typename FillCell>
void drawActivityGrid(
    UiState &ui,
    const std::vector<game::queries::ActivityInfo> &activities,
    const ActivityFocus &focus,
    const FillCell &fillCell) {
  std::array<imgui::MatrixCell, 16> cells{};
  for (std::size_t i = 0; i < activities.size() && i < cells.size(); ++i) {
    cells[i].name = activities[i].name;
    fillCell(activities[i], cells[i]);
    cells[i].highlight = focus.hasActivity(i);
  }
  const int clicked = imgui::matrix4x4(cells, static_cast<int>(ui.activity));
  if (clicked >= 0 && static_cast<std::size_t>(clicked) < activities.size())
    clickActivity(ui, static_cast<std::size_t>(clicked));
}

} // namespace eos::frontend
