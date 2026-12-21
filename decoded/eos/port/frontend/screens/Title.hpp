#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The Title screen (P11 3.6): New Game, Load Game, Options, Quit.
void drawTitle(const game::Game &game, UiState &ui, Intents &out);

// The Options modal "Options - Placeholder" with Close; drawn when ui.modal is
// Options (Title calls it).
void drawOptionsModal(UiState &ui);

} // namespace eos::frontend
