// Top bar, tab bar and the bottom status line (P11 T9, 3.6 "Top bar").
#include "TopBar.hpp"

#include <string>

#include "../../app/GameSession.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "Players.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

struct TabEntry {
  Tab tab;
  const char *name;
};

constexpr TabEntry kTabs[] = {
    {Tab::Stations, "Stations"},
    {Tab::Balance, "Balance"},
    {Tab::Commerce, "Commerce"},
    {Tab::Research, "Research"},
    {Tab::Probes, "Probes"},
    {Tab::Standings, "Standings"},
    {Tab::Shuttles, "Shuttles"}};

// F1-F7 select tabs, Esc closes the top modal (3.5 keys).
void handleKeys(const game::Game &game, UiState &ui) {
  if (ImGui::GetIO().WantTextInput)
    return;
  if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
    closeTopModal(ui, game);
    return;
  }
  if (ui.modal != Modal::None)
    return;
  for (std::size_t function = 0; function < 7; ++function) {
    if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_F1 + function), false))
      selectTab(ui, function, game);
  }
}

// Modal ConfirmQuarter: "End this quarter?" with Yes (ends the turn) and Cancel. Esc
// closes it as Cancel. Every route to Next Quarter goes through here.
void drawConfirmQuarterModal(UiState &ui, Intents &out) {
  if (!imgui::beginModal(
          "Confirm##confirmQuarter", ImVec2(300.0f, 110.0f), ui.modal == Modal::ConfirmQuarter))
    return;
  imgui::text("End this quarter?");
  if (imgui::button("Yes")) {
    // In a network game the Players modal shows who is still playing.
    ui.modal = ui.net.phase == NetPhase::Off ? Modal::None : Modal::Players;
    out.list.push_back(nextQuarter());
  }
  ImGui::SameLine();
  if (imgui::button("Cancel"))
    ui.modal = Modal::None;
  imgui::endModal();
}

// Modal ConfirmQuit: a quit request during a game (window close, Alt+F4). Esc is Cancel.
void drawConfirmQuitModal(const game::Game &game, UiState &ui, Intents &out) {
  if (!imgui::beginModal(
          "Confirm##confirmQuit", ImVec2(470.0f, 110.0f), ui.modal == Modal::ConfirmQuit))
    return;
  imgui::text("Quit Earth Orbit Stations?");
  if (imgui::button("Save and Quit")) {
    beginSaveAndQuit(ui);
    out.list.push_back(SaveRequested{});
  }
  ImGui::SameLine();
  if (imgui::button("Quit without saving"))
    quitWithoutSaving(ui);
  ImGui::SameLine();
  if (imgui::button("Cancel"))
    closeTopModal(ui, game);
  imgui::endModal();
}

// Modal ConfirmLeave: a network game's Title button and quit request. Esc is Cancel.
void drawConfirmLeaveModal(const game::Game &game, UiState &ui) {
  if (!imgui::beginModal(
          "Confirm##confirmLeave", ImVec2(470.0f, 0.0f), ui.modal == Modal::ConfirmLeave))
    return;
  imgui::text("Leave the network game?");
  if (ui.net.host)
    imgui::text("This ends the game for everybody. It is saved.");
  if (imgui::button("Leave"))
    leaveNetworkGame(ui);
  ImGui::SameLine();
  if (imgui::button("Cancel"))
    closeTopModal(ui, game);
  imgui::endModal();
}

std::string timeLeft(int seconds) {
  const int rest = seconds % 60;
  return "Time left " + std::to_string(seconds / 60) + (rest < 10 ? ":0" : ":") +
      std::to_string(rest);
}

void drawPlayerSelector(const game::Game &game, UiState &ui, const q::TopBar &bar) {
  const auto &setups = game.playerSetups();
  const std::string current = ui.player < setups.size() ? setups[ui.player].name : std::string();
  ImGui::SetNextItemWidth(160.0f);
  if (ImGui::BeginCombo("##player", current.c_str())) {
    for (const auto player : bar.humanPlayers) {
      const bool selected = player == ui.player;
      if (ImGui::Selectable(
              (setups[player].name + "##player" + std::to_string(player)).c_str(), selected) &&
          !selected) {
        ui.player = player;
        const auto owned = q::stations(game, player);
        ui.station = owned.empty() ? 0 : owned.front().index;
        ui.cell = 0;
        ui.module.reset();
        ui.tradeModule.reset();
        ui.loadModule.reset();
        ui.deliverModule.reset();
        resetMoneyEntries(ui);
      }
    }
    ImGui::EndCombo();
  }
}

} // namespace

void drawTopBar(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  const bool network = ui.net.phase != NetPhase::Off;
  if (network)
    ui.player = ui.net.seat < 4 ? ui.net.seat : 0; // no other seat is played here
  const auto bar = q::topBar(game, ui.player);
  if (ui.tab == Tab::Shuttles && !bar.rules.shuttles)
    ui.tab = Tab::Stations;
  handleKeys(game, ui);

  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, imgui::kTopBarHeight));
  ImGui::Begin("##topbar", nullptr, imgui::kFixedWindowFlags);

  imgui::text("Cash " + money(bar.cash) + " mcr (" + delta(bar.cashDelta) + ")");
  ImGui::SameLine(0.0f, 24.0f);
  imgui::text("It is now " + date(bar.date));
  ImGui::SameLine(0.0f, 24.0f);
  // The settlement has already stepped the quarter past the last one played.
  imgui::text(
      bar.phase == game::Phase::kMissionEnd
          ? "Mission ended after " + std::to_string(bar.quarter - 1) + " quarters"
          : bar.quarterLimit == 0
          ? "Quarter " + std::to_string(bar.quarter)
          : "Quarter " + std::to_string(bar.quarter) + " of " + std::to_string(bar.quarterLimit));
  ImGui::SameLine(0.0f, 24.0f);
  if (network) {
    const auto &setups = game.playerSetups();
    imgui::text(ui.player < setups.size() ? setups[ui.player].name : std::string());
  } else {
    drawPlayerSelector(game, ui, bar);
  }
  ImGui::SameLine(0.0f, 24.0f);
  if (imgui::button("News")) { // the View menu's EOS News (69 00): from item 1
    ui.modal = Modal::News;
    ui.newsItem = 0;
  }
  ImGui::SameLine();
  if (imgui::button("Encyclopedia"))
    ui.modal = Modal::Encyclopedia;
  if (!network || ui.net.host) {
    ImGui::SameLine();
    if (imgui::button("Save Game"))
      out.list.push_back(SaveRequested{});
  }
  ImGui::SameLine();
  // The button asks first; only Yes in the confirmation ends the turn.
  const bool mayEnd = bar.phase == game::Phase::kPlayerTurn &&
      (!network || (ui.net.phase == NetPhase::Playing && !ui.net.ended && !ui.net.standIn));
  if (imgui::button(network ? "End Quarter" : "Next Quarter", mayEnd))
    ui.modal = Modal::ConfirmQuarter;

  for (const auto &entry : kTabs) {
    if (entry.tab == Tab::Shuttles && !bar.rules.shuttles)
      continue;
    if (entry.tab != Tab::Stations)
      ImGui::SameLine();
    const bool active = ui.tab == entry.tab;
    if (active)
      ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    if (imgui::button(entry.name))
      ui.tab = entry.tab;
    if (active)
      ImGui::PopStyleColor();
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("F%d", static_cast<int>(entry.tab) + 1);
  }
  // On the tab row, which has the room at 1024 pixels.
  if (network) {
    ImGui::SameLine(0.0f, 24.0f);
    if (imgui::button("Players"))
      ui.modal = Modal::Players;
    if (ui.net.secondsLeft >= 0) {
      ImGui::SameLine(0.0f, 24.0f);
      imgui::text(timeLeft(ui.net.secondsLeft));
    }
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - imgui::kStatusBarHeight));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, imgui::kStatusBarHeight));
  ImGui::Begin("##statusbar", nullptr, imgui::kFixedWindowFlags);
  imgui::text(ui.status.empty() ? std::string(" ") : ui.status);
  ImGui::End();

  drawConfirmQuarterModal(ui, out);
  drawConfirmQuitModal(game, ui, out);
  drawConfirmLeaveModal(game, ui);
  drawPlayersModal(ui);
}

} // namespace eos::frontend
