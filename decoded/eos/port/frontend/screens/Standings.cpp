// Standings screen, which is also the result of a finished mission, and the News modal (P11
// T14, 3.6 "F6 Standings" and the modals of the same section). Every number comes from
// game::queries; restart and title are Intents.
#include "Standings.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/News.hpp"
#include "../../game/queries/Standings.hpp"
#include "../../game/queries/Texts.hpp"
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

// The per-player activity levels, one list per player in standing order.
using Levels = std::vector<std::vector<q::ActivityInfo>>;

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

// A player's name in the player's colour.
void playerName(const q::Standing &player) {
  ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(playerColour(player.colour)));
  imgui::text(player.name);
  ImGui::PopStyleColor();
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
    playerName(players[p]);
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
      imgui::notPorted("");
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
  imgui::text(std::string("Difficulty: ") + q::difficultyName(goal.difficulty));
  const auto text = goalText(goal);
  if (!text.empty())
    imgui::text("Goal: " + text);
  if (goal.endDate)
    imgui::text(
        (game.phase() == game::Phase::kMissionEnd ? "Mission ended " : "Mission ends ") +
        date(*goal.endDate));
}

// Part 2, the ranking; VICTORY! for the winners. The Goals column is there only when the
// mission has goals.
void drawRanking(const game::Game &game) {
  const auto goal = q::missionGoal(game);
  const bool goals = goal.techGoal != 0 || goal.missionGoal != 0;
  constexpr ImGuiTableFlags kFlags =
      ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings;
  if (!ImGui::BeginTable("##rankTable", goals ? 8 : 7, kFlags))
    return;
  ImGui::TableSetupColumn("Place", ImGuiTableColumnFlags_WidthFixed, 50.0f);
  ImGui::TableSetupColumn("Player");
  ImGui::TableSetupColumn("Tech");
  ImGui::TableSetupColumn("Mission");
  ImGui::TableSetupColumn("Total");
  ImGui::TableSetupColumn("Gap");
  if (goals)
    ImGui::TableSetupColumn("Goals");
  ImGui::TableSetupColumn("Result");
  ImGui::TableHeadersRow();
  for (const auto &entry : q::ranking(game)) {
    const auto &row = entry.standing;
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(std::to_string(entry.place).c_str());
    ImGui::TableNextColumn();
    playerName(row);
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(std::to_string(row.tech).c_str());
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(std::to_string(row.mission).c_str());
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(std::to_string(row.total).c_str());
    ImGui::TableNextColumn();
    if (entry.gap != 0)
      ImGui::TextUnformatted(((entry.gap > 0 ? "+" : "") + std::to_string(entry.gap)).c_str());
    if (goals) {
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(entry.goalsReached ? "Reached" : "Missed");
    }
    ImGui::TableNextColumn();
    if (row.winner)
      imgui::text("VICTORY!");
  }
  ImGui::EndTable();
}

// The result of a finished mission: who won and by how much, the ranking, and the ways on.
void drawMissionResult(const game::Game &game, UiState &ui, Intents &out) {
  imgui::heading("Mission result");
  drawMission(game);
  ImGui::Spacing();
  imgui::heading(missionResultText(q::ranking(game), q::missionGoal(game)));
  drawRanking(game);
  ImGui::Spacing();
  // In a network game only the host restarts, and leaving asks first.
  const bool network = ui.net.phase != NetPhase::Off;
  if (!network || ui.net.host) {
    if (imgui::button("Restart mission"))
      out.list.push_back(RestartMission{});
    ImGui::SameLine();
  }
  if (imgui::button("Title")) {
    if (network)
      confirmLeave(ui, false);
    else
      out.list.push_back(BackToTitle{});
  }
}

// The F6 page: part 1 the activity levels, part 2 the mission and the ranking. After the
// mission's end the result comes first.
void drawPage(
    const game::Game &game,
    UiState &ui,
    const std::vector<q::Standing> &rows,
    Intents &out) {
  imgui::beginPage("##standings");
  const bool ended = game.phase() == game::Phase::kMissionEnd;
  if (ended) {
    drawMissionResult(game, ui, out);
    ImGui::Separator();
  }

  Levels levels;
  for (const auto &row : rows)
    levels.push_back(q::activities(game, row.player));
  drawLevelTable(rows, levels);
  imgui::text("Legend: A-D, E+ as D");

  if (!ended) {
    ImGui::Separator();
    drawMission(game);
    drawRanking(game);
  }
  imgui::endPage();
}

// Modal News, the EOS News screen (op 69, kb/notes/news.md 4): "EOS NEWS" and "Via
// Satellite", the quarter and item number, From, Topic, the sentence, and Next, Previous
// (greyed at the last and the first item) and Exit News. Every string is the disk's (queries/News.hpp). Exit
// News is shown after Next Quarter too, where the original leaves its 2-cell slot without
// it: the port's modal needs a way out.
void drawNewsModal(const game::Game &game, UiState &ui) {
  if (!imgui::beginModal(
          "EOS News##news",
          ImVec2(560.0f, 320.0f),
          ui.modal == Modal::News,
          ImGuiWindowFlags_NoTitleBar))
    return;
  const auto labels = q::newsLabels();
  const auto pages = q::newsPages(game);
  if (ui.newsItem >= pages.size())
    ui.newsItem = 0;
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

  if (imgui::button(labels.next, ui.newsItem + 1 < pages.size()))
    ui.newsItem = q::nextNewsItem(ui.newsItem, pages.size());
  ImGui::SameLine();
  if (imgui::button(labels.previous, ui.newsItem > 0))
    ui.newsItem = q::previousNewsItem(ui.newsItem, pages.size());
  ImGui::SameLine();
  if (imgui::button(labels.exit))
    ui.modal = Modal::None;
  imgui::endModal();
}

} // namespace

std::string missionResultText(const std::vector<q::Ranked> &ranking, const q::MissionGoal &goal) {
  if (ranking.empty() || !ranking.front().standing.winner) {
    const bool points = std::any_of(ranking.begin(), ranking.end(), [](const q::Ranked &entry) {
      return entry.standing.total != 0;
    });
    if (!points)
      return "No Winner: nobody has any points";
    return "No Winner: nobody reached the goal (" + goalText(goal) + ")";
  }

  std::string winners;
  std::size_t count = 0;
  while (count < ranking.size() && ranking[count].standing.winner) {
    if (count != 0)
      winners += count + 1 < ranking.size() && ranking[count + 1].standing.winner ? ", " : " and ";
    winners += ranking[count++].standing.name;
  }
  const std::string total = std::to_string(ranking.front().standing.total);
  if (count > 1)
    return "VICTORY! " + winners + " tie with " + total + " points";
  if (count == ranking.size())
    return "VICTORY! " + winners + " finishes with " + total + " points";
  const auto &second = ranking[count];
  const std::string score = total + " to " + std::to_string(second.standing.total);
  // Only a player who missed the goals can have as many points as the winner.
  if (second.gap >= 0)
    return "VICTORY! " + winners + " wins (" + score + "): " + second.standing.name +
        " missed the goal";
  return "VICTORY! " + winners + " wins by " + std::to_string(-second.gap) + " over " +
      second.standing.name + " (" + score + ")";
}

void drawStandings(const game::Game &game, UiState &ui, Intents &out) {
  if (ui.tab == Tab::Standings)
    drawPage(game, ui, q::standings(game), out);
  // The News modal opens from the top bar on any tab, so it is drawn here always.
  drawNewsModal(game, ui);
}

} // namespace eos::frontend
