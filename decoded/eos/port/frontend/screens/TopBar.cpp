// Top bar, tab bar and the bottom status line (P11 T9, 3.6 "Top bar").
#include "TopBar.hpp"

#include <string>

#include "../../app/GameSession.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

constexpr float kTopBarHeight = 84.0f;
constexpr float kStatusHeight = 28.0f;
constexpr ImGuiWindowFlags kFixedWindow = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;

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
    closeTopModal(ui);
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
  if (ui.modal != Modal::ConfirmQuarter)
    return;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(300.0f, 110.0f), ImGuiCond_Always);
  ImGui::SetNextWindowFocus();
  ImGui::Begin(
      "Confirm##confirmQuarter",
      nullptr,
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
          ImGuiWindowFlags_NoSavedSettings);
  imgui::text("End this quarter?");
  if (imgui::button("Yes")) {
    ui.modal = Modal::None;
    out.list.push_back(nextQuarter());
  }
  ImGui::SameLine();
  if (imgui::button("Cancel"))
    ui.modal = Modal::None;
  ImGui::End();
}

// Modal ConfirmQuit: a quit request during a game (window close, Alt+F4). Esc is Cancel.
void drawConfirmQuitModal(UiState &ui, Intents &out) {
  if (ui.modal != Modal::ConfirmQuit)
    return;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(470.0f, 110.0f), ImGuiCond_Always);
  ImGui::SetNextWindowFocus();
  ImGui::Begin(
      "Confirm##confirmQuit",
      nullptr,
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
          ImGuiWindowFlags_NoSavedSettings);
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
    closeTopModal(ui);
  ImGui::End();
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
      }
    }
    ImGui::EndCombo();
  }
}

} // namespace

void drawTopBar(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  const auto bar = q::topBar(game, ui.player);
  if (ui.tab == Tab::Shuttles && !bar.rules.shuttles)
    ui.tab = Tab::Stations;
  handleKeys(game, ui);

  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, kTopBarHeight));
  ImGui::Begin("##topbar", nullptr, kFixedWindow);
  ImGui::BeginDisabled(ui.modal != Modal::None);

  imgui::text("Cash " + money(bar.cash) + " mcr (" + delta(bar.cashDelta) + ")");
  ImGui::SameLine(0.0f, 24.0f);
  imgui::text("It is now " + date(bar.date));
  ImGui::SameLine(0.0f, 24.0f);
  imgui::text(
      bar.quarterLimit == 0
          ? "Quarter " + std::to_string(bar.quarter)
          : "Quarter " + std::to_string(bar.quarter) + " of " + std::to_string(bar.quarterLimit));
  ImGui::SameLine(0.0f, 24.0f);
  drawPlayerSelector(game, ui, bar);
  ImGui::SameLine(0.0f, 24.0f);
  if (imgui::button("News")) { // the View menu's EOS News (69 00): from item 1
    ui.modal = Modal::News;
    ui.newsItem = 0;
  }
  ImGui::SameLine();
  if (imgui::button("Encyclopedia"))
    ui.modal = Modal::Encyclopedia;
  ImGui::SameLine();
  if (imgui::button("Save Game"))
    out.list.push_back(SaveRequested{});
  ImGui::SameLine();
  // The button asks first; only Yes in the confirmation ends the turn.
  if (imgui::button("Next Quarter", bar.phase == game::Phase::kPlayerTurn))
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
  ImGui::EndDisabled();
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - kStatusHeight));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, kStatusHeight));
  ImGui::Begin("##statusbar", nullptr, kFixedWindow);
  imgui::text(ui.status.empty() ? std::string(" ") : ui.status);
  ImGui::End();

  drawConfirmQuarterModal(ui, out);
  drawConfirmQuitModal(ui, out);
}

} // namespace eos::frontend
