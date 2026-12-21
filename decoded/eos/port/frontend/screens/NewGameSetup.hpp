#pragma once

#include "../../game/Game.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The New Game form (P11 3.6). Start emits the SetupGame of ui.setup.
void drawNewGameSetup(const game::Game &game, UiState &ui, Intents &out);

// The Briefing modal "Message from EOS Central" (letter plus mission briefing,
// button Begin); drawn when ui.modal is Briefing. The Gameplay screen calls it
// after a Start or a Restart mission; it does nothing in any other modal state.
void drawBriefingModal(const game::Game &game, UiState &ui);

} // namespace eos::frontend
