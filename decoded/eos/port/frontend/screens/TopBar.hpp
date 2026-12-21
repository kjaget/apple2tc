#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

void drawTopBar(const game::Game &game, UiState &ui, Intents &out);

} // namespace eos::frontend
