// Standings screen and its modals News and MissionEnd (P11 T14, 3.6 "F6 Standings" and the
// modals of the same section). Every number comes from game::queries; restart and title are
// Intents.
#include "Standings.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/News.hpp"
#include "../../game/queries/Standings.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

constexpr float kTopBarHeight = 84.0f;
constexpr float kStatusHeight = 28.0f;
constexpr ImGuiWindowFlags kPanelFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;
constexpr ImGuiWindowFlags kModalFlags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;

// The per-player activity levels, one list per player in standing order.
using Levels = std::vector<std::vector<q::ActivityInfo>>;

// Design colours of the letter cells (P11 3.6: letters A-D, E and above in D's colour).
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

// Design colours of the four players (P11 3.6 colour names).
ImU32 playerColour(game::PlayerColor colour) {
  switch (colour) {
  case game::PlayerColor::kAmber:
    return IM_COL32(230, 170, 50, 255);
  case game::PlayerColor::kGreen:
    return IM_COL32(90, 210, 100, 255);
  case game::PlayerColor::kViolet:
    return IM_COL32(170, 120, 230, 255);
  case game::PlayerColor::kCyan:
    return IM_COL32(70, 210, 220, 255);
  }
  return IM_COL32(200, 200, 200, 255);
}

// The letter as stored and its progress inside the level: "B 37".
std::string levelText(const q::ActivityInfo &a) {
  return std::string(1, a.levelLetter) + " " + std::to_string(a.levelProgress);
}

// Part 1: the 16 activities as rows, one column per player. The header row holds the player
// names in the player colour.
void drawLevelTable(const std::vector<q::Standing> &players, const Levels &levels) {
  if (players.empty())
    return;
  std::size_t rows = levels.front().size();
  for (const auto &list : levels)
    rows = std::min(rows, list.size());

  constexpr ImGuiTableFlags kFlags =
      ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings;
  const int columns = static_cast<int>(players.size()) + 1;
  if (!ImGui::BeginTable("##standingsTable", columns, kFlags))
    return;
  ImGui::TableSetupColumn("Activity", ImGuiTableColumnFlags_WidthFixed, 220.0f);
  for (std::size_t p = 0; p < players.size(); ++p)
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_NoHeaderLabel);

  // The header: the player names, coloured. The table has no header row of its own.
  ImGui::TableNextRow();
  ImGui::TableSetColumnIndex(0);
  imgui::text("Activity");
  for (std::size_t p = 0; p < players.size(); ++p) {
    ImGui::TableSetColumnIndex(static_cast<int>(p) + 1);
    ImGui::PushStyleColor(
        ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(playerColour(players[p].colour)));
    imgui::text(players[p].name);
    ImGui::PopStyleColor();
  }

  for (std::size_t a = 0; a < rows; ++a) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    imgui::text(levels.front()[a].name);
    for (std::size_t p = 0; p < players.size(); ++p) {
      ImGui::TableSetColumnIndex(static_cast<int>(p) + 1);
      const auto &info = levels[p][a];
      ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, levelColour(info.levelLetter));
      imgui::text(levelText(info));
      // The progress bar needs the tech points per level, which is not ported yet (--).
      if (info.techPointsPerLevel && *info.techPointsPerLevel > 0) {
        const float fraction = std::min(
            1.0f,
            static_cast<float>(info.levelProgress) / static_cast<float>(*info.techPointsPerLevel));
        ImGui::ProgressBar(fraction, ImVec2(-1.0f, 0.0f));
      } else {
        imgui::notPorted("");
      }
    }
  }
  ImGui::EndTable();
}

// "Tech >= a and Mission >= b"; a goal of 0 is left out (P11 3.6).
std::string goalText(const q::MissionGoal &goal) {
  std::string text;
  if (goal.techGoal != 0)
    text += "Tech >= " + std::to_string(goal.techGoal);
  if (goal.missionGoal != 0) {
    if (!text.empty())
      text += " and ";
    text += "Mission >= " + std::to_string(goal.missionGoal);
  }
  return text;
}

// Part 2, the mission: name, goal, end date.
void drawMission(const game::Game &game) {
  const auto goal = q::missionGoal(game);
  imgui::text(goal.name);
  const auto text = goalText(goal);
  if (!text.empty())
    imgui::text("Goal: " + text);
  if (goal.endDate)
    imgui::text("Mission ends " + date(*goal.endDate));
}

// Part 2, the players ranked by total; VICTORY! for the winners.
void drawRanking(std::vector<q::Standing> rows) {
  std::stable_sort(rows.begin(), rows.end(), [](const q::Standing &a, const q::Standing &b) {
    return a.total > b.total;
  });
  constexpr ImGuiTableFlags kFlags =
      ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings;
  if (!ImGui::BeginTable("##rankTable", 5, kFlags))
    return;
  ImGui::TableSetupColumn("Player");
  ImGui::TableSetupColumn("Tech");
  ImGui::TableSetupColumn("Mission");
  ImGui::TableSetupColumn("Total");
  ImGui::TableSetupColumn("Result");
  ImGui::TableHeadersRow();
  for (const auto &row : rows) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    imgui::text(row.name);
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(std::to_string(row.tech).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(std::to_string(row.mission).c_str());
    ImGui::TableSetColumnIndex(3);
    ImGui::TextUnformatted(std::to_string(row.total).c_str());
    ImGui::TableSetColumnIndex(4);
    if (row.winner)
      imgui::text("VICTORY!");
  }
  ImGui::EndTable();
}

// The F6 page: part 1 the activity levels, part 2 the mission and the ranking.
void drawPage(const game::Game &game, const std::vector<q::Standing> &rows) {
  const ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(0.0f, kTopBarHeight));
  ImGui::SetNextWindowSize(
      ImVec2(io.DisplaySize.x, io.DisplaySize.y - kTopBarHeight - kStatusHeight));
  ImGui::Begin("##standings", nullptr, kPanelFlags);

  Levels levels;
  for (const auto &row : rows)
    levels.push_back(q::activities(game, row.player));
  drawLevelTable(rows, levels);
  imgui::text("Legend: A-D, E+ as D");

  ImGui::Separator();
  drawMission(game);
  drawRanking(rows);
  ImGui::End();
}

// Modal News, the EOS News screen (op 69, kb/notes/news.md 4): "EOS NEWS" and "Via
// Satellite", the quarter and item number, From, Topic, the sentence, and Next, Previous
// (both wrap around) and Exit News. Every string is the disk's (queries/News.hpp). Exit
// News is shown after Next Quarter too, where the original leaves its 2-cell slot without
// it: the port's modal needs a way out.
void drawNewsModal(const game::Game &game, UiState &ui) {
  if (ui.modal != Modal::News)
    return;
  const auto labels = q::newsLabels();
  const auto pages = q::newsPages(game);
  if (ui.newsItem >= pages.size())
    ui.newsItem = 0;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(560.0f, 320.0f), ImGuiCond_Always);
  ImGui::SetNextWindowFocus();
  ImGui::Begin("EOS News##news", nullptr, kModalFlags | ImGuiWindowFlags_NoTitleBar);
  // "EOS NEWS" on the left and "Via Satellite" on the right of one line (news.md 4.2).
  const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
  imgui::heading(labels.title);
  ImGui::SameLine(right - ImGui::CalcTextSize(labels.via.c_str()).x);
  imgui::text(labels.via);
  ImGui::Separator();

  // The body between the rules; the buttons stay at the bottom.
  const float buttonsHeight = ImGui::GetFrameHeightWithSpacing() + 8.0f;
  ImGui::BeginChild("##newsBody", ImVec2(0.0f, -buttonsHeight));
  if (!pages.empty()) {
    const auto &page = pages[ui.newsItem];
    imgui::text(page.quarter);
    imgui::text(page.from);
    imgui::text(page.topic);
    ImGui::Spacing();
    for (const auto &line : page.lines)
      imgui::wrappedText(line);
  }
  ImGui::EndChild();
  ImGui::Separator();

  if (imgui::button(labels.next, !pages.empty()))
    ui.newsItem = q::nextNewsItem(ui.newsItem, pages.size());
  ImGui::SameLine();
  if (imgui::button(labels.previous, !pages.empty()))
    ui.newsItem = q::previousNewsItem(ui.newsItem, pages.size());
  ImGui::SameLine();
  if (imgui::button(labels.exit))
    ui.modal = Modal::None;
  ImGui::End();
}

// Modal MissionEnd: the winners or "No Winner", Restart mission, Title.
void drawMissionEndModal(UiState &ui, Intents &out, const std::vector<q::Standing> &rows) {
  if (ui.modal != Modal::MissionEnd)
    return;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(420.0f, 160.0f), ImGuiCond_Always);
  ImGui::SetNextWindowFocus();
  ImGui::Begin("Mission End##missionEnd", nullptr, kModalFlags);
  std::string winners;
  for (const auto &row : rows) {
    if (!row.winner)
      continue;
    if (!winners.empty())
      winners += ", ";
    winners += row.name;
  }
  imgui::text(winners.empty() ? std::string("No Winner") : winners);
  if (imgui::button("Restart mission"))
    out.list.push_back(RestartMission{});
  ImGui::SameLine();
  if (imgui::button("Title"))
    out.list.push_back(BackToTitle{});
  ImGui::End();
}

} // namespace

void drawStandings(const game::Game &game, UiState &ui, Intents &out) {
  // A finished mission shows its modal until the player restarts or leaves (P11 3.5).
  if (game.phase() == game::Phase::kMissionEnd && ui.modal == Modal::None)
    ui.modal = Modal::MissionEnd;

  const auto rows = q::standings(game);
  if (ui.tab == Tab::Standings)
    drawPage(game, rows);
  // The News modal opens from the top bar on any tab, so the modals are drawn here always.
  drawNewsModal(game, ui);
  drawMissionEndModal(ui, out, rows);
}

} // namespace eos::frontend
