#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

void drawShuttles(const game::Game &game, UiState &ui, Intents &out);

} // namespace eos::frontend
