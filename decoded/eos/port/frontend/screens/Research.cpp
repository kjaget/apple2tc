// Research screen (P11 T12, 3.6 "F4 Research"). Every number comes from
// game::queries; every change is an Intents helper.
#include "Research.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Research.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityPanel.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

// The research goal values of the Intents helper setGoal: 0 Enhancements (stored 1),
// 1 Breakthroughs (stored 2) (activities.md R12, Game::setResearchGoal).
constexpr std::uint8_t kGoalEnhancements = 0;
constexpr std::uint8_t kGoalBreakthroughs = 1;

// An optional count: its text, or the not-ported "--".
void optionalText(const std::optional<std::string> &value) {
  if (value)
    imgui::text(*value);
  else
    imgui::notPorted("");
}

// What a goal gives, where Enhancements are found as often as Breakthroughs.
void goalTooltip(const q::ResearchRow &row, const char *text) {
  if (row.equalGoals && ImGui::IsItemHovered())
    ImGui::SetTooltip("%s", text);
}

// The lines under the level: what the next step takes, or that there is none.
void drawLevelRule(const q::ActivityInfo &activity) {
  if (activity.lastLevel) {
    imgui::wrappedText("This is the highest level. More research brings nothing.");
  } else if (activity.nextCost != 1000) {
    char text[96];
    std::snprintf(
        text,
        sizeof text,
        "Each level takes %.2f times the research of a level below D.",
        activity.nextCost / 1000.0);
    imgui::wrappedText(text);
  }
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
  goalTooltip(
      row, "Four chances per module and quarter for 5 points each. Science Labs raise them.");
  ImGui::SameLine(0.0f, 8.0f);
  if (imgui::radio("Breakthroughs##goal" + id + "-" + std::to_string(kGoalBreakthroughs),
          breakthroughs, playerTurn) &&
      !breakthroughs)
    out.list.push_back(setGoal(player, row.id, kGoalBreakthroughs));
  goalTooltip(row, "One chance per module and quarter for 20 points. Science Labs raise it.");
}

void drawResearchTable(
    UiState &ui,
    Intents &out,
    const std::vector<q::ResearchRow> &rows,
    bool playerTurn,
    const ActivityFocus &focus) {
  const auto setupColumns = [] {
    figureColumn("In Research");
    figureColumn("To Operate", true);
    // The cost now times the modules now (queries/Research.cpp): not last quarter's.
    figureColumn("Total Op", true);
    // The last settlement's rolls, one column each (activities.md R12: Enhncmnts $84 and
    // Breakthrus $86 are two figures; turn.md 4.3 step 9).
    figureColumn("Enhancements");
    figureColumn("Breakthroughs");
    ImGui::TableSetupColumn("Goal", ImGuiTableColumnFlags_WidthFixed, 232.0f);
    figureColumn("Sponsored");
  };
  const auto drawCells = [&](const q::ResearchRow &row) {
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(std::to_string(row.count).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(money(row.opCostEach).c_str());
    ImGui::TableSetColumnIndex(3);
    ImGui::TextUnformatted(money(row.totalOp).c_str());
    ImGui::TableSetColumnIndex(4);
    optionalText(
        row.enhancements ? std::optional<std::string>(std::to_string(*row.enhancements))
                         : std::nullopt);
    ImGui::TableSetColumnIndex(5);
    optionalText(
        row.breakthroughs ? std::optional<std::string>(std::to_string(*row.breakthroughs))
                          : std::nullopt);
    ImGui::TableSetColumnIndex(6);
    drawGoal(ui.player, row, playerTurn, out);
    ImGui::TableSetColumnIndex(7);
    imgui::text(row.sponsored ? "Yes" : "No");
  };
  drawModuleTable("##researchTable", 8, ui, rows, focus, setupColumns, drawCells, {{"Last quarter", 4, 5}});
}

} // namespace

void drawResearch(const game::Game &game, UiState &ui, Intents &out) {
  const auto rows = q::researchRows(game, ui.player);
  const auto activities = q::activities(game, ui.player);
  const bool playerTurn = q::topBar(game, ui.player).phase == game::Phase::kPlayerTurn;

  std::size_t inResearch = 0;
  for (const auto &row : rows)
    inResearch += row.count;

  imgui::beginPage("##research");

  const ActivityFocus focus = makeActivityFocus(game, ui, activities);
  imgui::text(modulesInHeading("Research", inResearch));
  ImGui::BeginGroup();
  drawResearchTable(ui, out, rows, playerTurn, focus);
  ImGui::EndGroup();
  ImGui::SameLine(0.0f, 24.0f);
  ImGui::BeginGroup();
  drawActivityDetail(game, ui, activities, [](const q::ActivityInfo &a) {
    imgui::valueRow("Tech Level", levelText(a));
    drawLevelRule(a);
  });
  ImGui::EndGroup();

  ImGui::Separator();
  imgui::text("Activities");
  drawActivityGrid(ui, activities, focus, [](const q::ActivityInfo &a, imgui::MatrixCell &cell) {
    cell.value = levelText(a);
    cell.colour = levelColour(a.levelLetter);
  });
  clearFocusOnEmptyClick(ui);
  imgui::endPage();
}

} // namespace eos::frontend
