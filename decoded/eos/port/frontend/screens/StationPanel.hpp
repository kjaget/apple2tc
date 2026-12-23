#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// Where modules come from with Shuttles on: the inspector and the Deliver row.
inline constexpr const char *kShuttleSourceHint =
    "Load it on the Shuttles page this quarter; it arrives next quarter.";

// The station information above the grid. Draws into the current window.
void drawStationPanel(const game::Game &game, UiState &ui, Intents &out);

} // namespace eos::frontend
