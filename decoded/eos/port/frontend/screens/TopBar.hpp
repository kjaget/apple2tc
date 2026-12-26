#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../skin/Skin.hpp"

namespace eos::frontend {

struct TabEntry {
  Tab tab;
  const char *name;
  const char *code; // what the tab says; the name is its hint
  skin::Icon icon;
};
inline constexpr TabEntry kTabs[] = {
    {Tab::Stations, "Stations", "STN", skin::Icon::kStation},
    {Tab::Balance, "Balance", "FIN", skin::Icon::kBalance},
    {Tab::Commerce, "Commerce", "COM", skin::Icon::kCommerce},
    {Tab::Research, "Research", "RES", skin::Icon::kResearch},
    {Tab::Probes, "Probes", "PRB", skin::Icon::kProbes},
    {Tab::Standings, "Standings", "RNK", skin::Icon::kStandings},
    {Tab::Shuttles, "Shuttles", "SHU", skin::Icon::kShuttle}};

// The bar and the foot of the game, and the dialogs that can come up on any page: the questions
// (Questions.hpp) and the players of a network game. Reads F1-F7 and Esc.
void drawTopBar(const game::Game &game, UiState &ui, Intents &out);

} // namespace eos::frontend
