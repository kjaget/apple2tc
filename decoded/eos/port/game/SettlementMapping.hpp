#pragma once

// The settlement works on its own state (settlement/Settlement.hpp); these functions
// move it out of and back into the game state.

#include "../model/RandomSource.hpp"
#include "../state/State.hpp"
#include "settlement/Settlement.hpp"

namespace eos::game {

[[nodiscard]] settlement::SettlementState toSettlementState(const eos::state::GameState &state);

// Writes back every field toSettlementState read that a step may change, and the news.
// Probe records and vehicle missions the settlement removed are removed from the state.
void applySettlement(eos::state::GameState &state, const settlement::SettlementState &settlement);

// Op 30's topic news, after the settlement (turn.md 4.1 step 2). Changes a shuttle
// type's flag in the state and queues the news in the settlement's queue.
void quarterEndTopic(
    eos::state::GameState &state,
    settlement::SettlementState &settlement,
    eos::model::RandomSource &rng);

} // namespace eos::game
