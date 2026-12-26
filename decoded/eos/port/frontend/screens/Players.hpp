#pragma once

#include "../../game/Game.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The Players dialog of a network game (P17 3.8): each seat and what its player does. Shown when
// ui.modal is Players. The host decides there for a player who does not end the quarter.
void drawPlayersModal(const game::Game &game, UiState &ui);

} // namespace eos::frontend
