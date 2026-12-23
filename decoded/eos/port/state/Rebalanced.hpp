#pragma once

#include "State.hpp"

namespace eos::state {

// The "Rebalanced" option (P14, deliberate difference, user decision, 2026-12-23): new module
// values and technology needs, and the rules of BalanceRules. Call it on a state just made from
// the record of play.mission, before anything changes the definitions. The later end of Mars
// Rescue is setTimeLimit's (Difficulty.hpp).
void applyRebalanced(GameState &state);

} // namespace eos::state
