#pragma once

#include "../UiState.hpp"

namespace eos::frontend {

// The save and load prompt drawn by the game itself, for a system whose own file dialog
// cannot be shown (UiState::filePrompt). The file is chosen into filePrompt.chosen, which the
// host takes. Call it every frame, on every screen, outside every window.
void drawFilePrompt(UiState &ui);

} // namespace eos::frontend
