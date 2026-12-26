#pragma once

#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The New Game form (P11 3.6), also that of a lobby. Start emits the SetupGame of ui.setup.
void drawNewGameSetup(UiState &ui, Intents &out);

} // namespace eos::frontend
