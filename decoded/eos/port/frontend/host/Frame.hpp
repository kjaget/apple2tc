#pragma once

// One frame of the whole front end: picks the screen for the UiState and draws
// it. Header-only and free of SDL, so the native app and the playthrough check
// draw the same thing. Only frontend code (ImGui allowed); no game rule.
#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../screens/BalanceSheet.hpp"
#include "../screens/Briefing.hpp"
#include "../screens/Commerce.hpp"
#include "../screens/Encyclopedia.hpp"
#include "../screens/FilePrompt.hpp"
#include "../screens/Network.hpp"
#include "../screens/NewGameSetup.hpp"
#include "../screens/News.hpp"
#include "../screens/Options.hpp"
#include "../screens/Probes.hpp"
#include "../screens/Research.hpp"
#include "../screens/Shuttles.hpp"
#include "../screens/Standings.hpp"
#include "../screens/StationBuilder.hpp"
#include "../screens/Title.hpp"
#include "../screens/TopBar.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Skin.hpp"
#include "imgui.h"

namespace eos::frontend::host {

// The keys that change how everything looks, on every screen: F8 the view, F10 the look and F11 the
// size of the text, which a small window leaves no choice of.
inline void takeLookKeys() {
  if (ImGui::IsKeyPressed(ImGuiKey_F8, false))
    skin::nextView();
  if (ImGui::IsKeyPressed(ImGuiKey_F10, false))
    skin::nextLook();
  if (ImGui::IsKeyPressed(ImGuiKey_F11, false) && !skin::smallWindow())
    skin::setLargeText(!skin::largeChosen());
}

// Call between NewFrame, with skin::beginFrame() before it, and Render. Intents go to `out`; the
// caller applies them.
inline void drawFrame(const game::Game &game, UiState &ui, Intents &out) {
  takeLookKeys();
  switch (ui.screen) {
  case Screen::Title:
    // The top bar handles Esc during gameplay (3.5); the other screens do it here.
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ImGui::GetIO().WantTextInput)
      closeTopModal(ui, game);
    drawTitle(ui, out);
    drawOptionsModal(ui);
    break;
  case Screen::NewGameSetup:
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ImGui::GetIO().WantTextInput)
      closeTopModal(ui, game);
    drawNewGameSetup(ui, out);
    break;
  case Screen::Network:
    drawNetwork(ui);
    break;
  case Screen::Lobby:
    drawLobby(ui);
    break;
  case Screen::Gameplay:
    drawTopBar(game, ui, out);
    switch (ui.tab) {
    case Tab::Stations:
      drawStationBuilder(game, ui, out);
      break;
    case Tab::Balance:
      drawBalanceSheet(game, ui, out);
      break;
    case Tab::Commerce:
      drawCommerce(game, ui, out);
      break;
    case Tab::Research:
      drawResearch(game, ui, out);
      break;
    case Tab::Probes:
      drawProbes(game, ui, out);
      break;
    case Tab::Shuttles:
      drawShuttles(game, ui, out);
      break;
    case Tab::Standings:
      drawStandings(game, ui, out);
      break;
    }
    drawNewsModal(game, ui);
    drawEncyclopedia(game, ui);
    drawBriefingModal(game, ui);
    drawOptionsModal(ui);
    break;
  }
  drawFilePrompt(ui);
}

} // namespace eos::frontend::host
