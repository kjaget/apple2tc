#pragma once

#include "../../game/Game.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The briefing "Message from EOS Central": the letter of the Federation, and beside it the mission
// with its place, its words and its figures. Shown when ui.modal is Briefing, after a Start or a
// Restart mission.
void drawBriefingModal(const game::Game &game, UiState &ui);

} // namespace eos::frontend
