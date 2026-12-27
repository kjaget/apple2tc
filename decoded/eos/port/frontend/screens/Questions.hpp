#pragma once

#include "../../game/Game.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The questions that come up over any page of the game. Esc is Cancel in each.
//
// Whether to end the quarter (Modal::ConfirmQuarter); every way to the next quarter goes through
// it. Before it ends, the pages report in turn, as the consoles of a control room do before a
// launch: each says "go", or "hold" when something would be lost.
void drawEndQuarter(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const game::queries::TopBar &bar);
// Whether to quit during a game (Modal::ConfirmQuit).
void drawConfirmQuit(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const game::queries::TopBar &bar);
// Whether to leave a network game (Modal::ConfirmLeave).
void drawConfirmLeave(const game::Game &game, UiState &ui, Intents &out);

} // namespace eos::frontend
