// Research screen (P11 T12, 3.6 "F4 Research"). Every number comes from
// game::queries; every change is an Intents helper.
#include "Research.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Research.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityFocus.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

constexpr float kTopBarHeight = 84.0f;
constexpr float kStatusHeight = 28.0f;
// The table is left of the activity detail; the activity grid is below both.
constexpr float kTableWidth = 960.0f;
// Room kept under the table for the activity grid (4 rows) and its caption.
constexpr float kGridReserve = 240.0f;
constexpr ImGuiWindowFlags kPanelFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;

// The research goal values of the Intents helper setGoal: 0 Enhancements (stored 1),
// 1 Breakthroughs (stored 2) (activities.md R12, Turn.cpp kSetResearchGoal).
constexpr std::uint8_t kGoalEnhancements = 0;
constexpr std::uint8_t kGoalBreakthroughs = 1;

// Design colours of the letter grid (P11 3.6: letters A-D, E and above in D's colour).
ImU32 levelColour(char letter) {
  switch (letter) {
  case 'A':
    return IM_COL32(60, 80, 110, 255);
  case 'B':
    return IM_COL32(40, 120, 120, 255);
  case 'C':
    return IM_COL32(60, 130, 70, 255);
  default:
    break;
  }
  if (letter >= 'D')
    return IM_COL32(150, 120, 30, 255); // D, and E and above in D's colour
  return IM_COL32(80, 80, 80, 255);
}

// The letter as stored and its progress inside the level: "B 37".
std::string levelText(const q::ActivityInfo &a) {
  char digits[16];
  std::snprintf(digits, sizeof digits, "%02u", static_cast<unsigned>(a.levelProgress));
  return std::string(1, a.levelLetter) + " " + digits;
}

// An optional count: its text, or the not-ported "--".
void optionalText(const std::optional<std::string> &value) {
  if (value)
    imgui::text(*value);
  else
    imgui::notPorted("");
}

// The Goal column: a 1-of-2 radio, Enhancements first. A stored goal other than
// Breakthroughs (2) shows as Enhancements, so exactly one is always selected.
void drawGoal(std::size_t player, const q::ResearchRow &row, bool playerTurn, Intents &out) {
  const std::string id = std::to_string(row.id);
  const bool breakthroughs = row.goal == 2;
  if (imgui::radio("Enhancements##goal" + id + "-" + std::to_string(kGoalEnhancements),
          !breakthroughs, playerTurn) &&
      breakthroughs)
    out.list.push_back(setGoal(player, row.id, kGoalEnhancements));
  ImGui::SameLine(0.0f, 8.0f);
  if (imgui::radio("Breakthroughs##goal" + id + "-" + std::to_string(kGoalBreakthroughs),
          breakthroughs, playerTurn) &&
      !breakthroughs)
    out.list.push_back(setGoal(player, row.id, kGoalBreakthroughs));
}

void drawResearchTable(
    UiState &ui,
    Intents &out,
    const std::vector<q::ResearchRow> &rows,
    bool playerTurn,
    float height,
    const ActivityFocus &focus) {
  constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders |
      ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings;
  if (!ImGui::BeginTable("##researchTable", 8, kFlags, ImVec2(kTableWidth, height)))
    return;
  ImGui::TableSetupScrollFreeze(0, 1);
  // The Module column is as wide as the longest module name (plus cell padding).
  float nameWidth = ImGui::CalcTextSize("Module").x;
  for (const auto &row : rows)
    nameWidth = std::max(nameWidth, ImGui::CalcTextSize(row.name.c_str()).x);
  ImGui::TableSetupColumn(
      "Module", ImGuiTableColumnFlags_WidthFixed, nameWidth + 2.0f * ImGui::GetStyle().CellPadding.x + 4.0f);
  ImGui::TableSetupColumn("In Research");
  ImGui::TableSetupColumn("To Operate");
  ImGui::TableSetupColumn("Total Op");
  // The last settlement's rolls, one column each (activities.md R12: Enhncmnts $84 and
  // Breakthrus $86 are two figures; turn.md 4.3 step 9).
  ImGui::TableSetupColumn("Enhancements (last qtr)");
  ImGui::TableSetupColumn("Breakthroughs (last qtr)");
  ImGui::TableSetupColumn("Goal", ImGuiTableColumnFlags_WidthFixed, 320.0f);
  ImGui::TableSetupColumn("Sponsored");
  ImGui::TableHeadersRow();

  // Rows out of view are not submitted.
  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(rows.size()));
  while (clipper.Step()) {
    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
      const auto &row = rows[static_cast<std::size_t>(i)];
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::PushID(static_cast<int>(row.id));
      if (imgui::selectable(row.name, focus.hasModule(row.id)))
        clickModule(ui, row.id);
      ImGui::PopID();
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(std::to_string(row.count).c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(money(row.opCostEach).c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(money(row.totalOp).c_str());
      ImGui::TableSetColumnIndex(4);
      optionalText(row.enhancements ? std::optional<std::string>(std::to_string(*row.enhancements))
                                    : std::nullopt);
      ImGui::TableSetColumnIndex(5);
      optionalText(row.breakthroughs
                       ? std::optional<std::string>(std::to_string(*row.breakthroughs))
                       : std::nullopt);
      ImGui::TableSetColumnIndex(6);
      drawGoal(ui.player, row, playerTurn, out);
      ImGui::TableSetColumnIndex(7);
      if (row.sponsored)
        ImGui::TextUnformatted(*row.sponsored ? "Yes" : "No");
      else
        imgui::notPorted("");
      imgui::markTableRow(row.name, focus.hasModule(row.id));
    }
  }
  ImGui::EndTable();
}

void drawActivityGrid(
    const std::vector<q::ActivityInfo> &activities, UiState &ui, const ActivityFocus &focus) {
  std::array<imgui::MatrixCell, 16> cells{};
  for (std::size_t i = 0; i < activities.size() && i < cells.size(); ++i) {
    const auto &a = activities[i];
    cells[i].name = a.name;
    cells[i].value = levelText(a);
    cells[i].colour = levelColour(a.levelLetter);
    cells[i].highlight = focus.hasActivity(i);
  }
  const int clicked = imgui::matrix4x4(cells, static_cast<int>(ui.activity));
  if (clicked >= 0 && static_cast<std::size_t>(clicked) < activities.size())
    clickActivity(ui, static_cast<std::size_t>(clicked));
}

// The detail of the selected activity.
void drawActivityDetail(
    const game::Game &game,
    const UiState &ui,
    const std::vector<q::ActivityInfo> &activities) {
  if (activities.empty())
    return;
  const auto &a = activities[std::min(ui.activity, activities.size() - 1)];
  imgui::text(a.name);
  imgui::valueRow("Tech Level", levelText(a));
  imgui::text("Tech Points per Level");
  if (a.techPointsPerLevel)
    imgui::text(std::to_string(*a.techPointsPerLevel));
  else
    imgui::notPorted("");

  const auto modules = q::catalogue(game, ui.player);
  std::string names;
  for (const auto id : a.modules) {
    const auto found =
        std::find_if(modules.begin(), modules.end(), [&](const auto &m) { return m.id == id; });
    if (found == modules.end())
      continue;
    if (!names.empty())
      names += ", ";
    names += found->name;
  }
  imgui::text("Modules In Activity");
  imgui::text(names.empty() ? std::string("--") : names);
}

} // namespace

void drawResearch(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  const auto rows = q::researchRows(game, ui.player);
  const auto activities = q::activities(game, ui.player);
  const bool playerTurn = q::topBar(game, ui.player).phase == game::Phase::kPlayerTurn;

  std::size_t inResearch = 0;
  for (const auto &row : rows)
    inResearch += row.count;

  ImGui::SetNextWindowPos(ImVec2(0.0f, kTopBarHeight));
  ImGui::SetNextWindowSize(
      ImVec2(io.DisplaySize.x, io.DisplaySize.y - kTopBarHeight - kStatusHeight));
  ImGui::Begin("##research", nullptr, kPanelFlags);
  ImGui::BeginDisabled(ui.modal != Modal::None);

  const ActivityFocus focus = makeActivityFocus(game, ui, activities);
  imgui::text(modulesInHeading("Research", inResearch));
  const float tableHeight = std::max(120.0f, ImGui::GetContentRegionAvail().y - kGridReserve);
  ImGui::BeginGroup();
  drawResearchTable(ui, out, rows, playerTurn, tableHeight, focus);
  ImGui::EndGroup();
  ImGui::SameLine(0.0f, 24.0f);
  ImGui::BeginGroup();
  drawActivityDetail(game, ui, activities);
  ImGui::EndGroup();

  ImGui::Separator();
  imgui::text("Activities");
  drawActivityGrid(activities, ui, focus);
  clearFocusOnEmptyClick(ui);
  ImGui::EndDisabled();
  ImGui::End();
}

} // namespace eos::frontend
