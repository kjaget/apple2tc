#pragma once

#include "State.hpp"

namespace eos::state {

// The "Rebalanced" option (P14, deliberate difference, user decision, 2026-12-23): new module
// values and technology needs, and 16 quarters for Mars Rescue. Call it on a state just made
// from the record of play.mission, before anything changes the definitions.
void applyRebalanced(GameState &state);

} // namespace eos::state
