#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The station information above the grid. Draws into the current window.
void drawStationPanel(const game::Game &game, UiState &ui, Intents &out);

} // namespace eos::frontend
