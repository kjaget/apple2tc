#pragma once

#include "../../state/State.hpp"

namespace eos::game::activities {

// Op 65's three calls of op 67 (activities.md R7, R9): adds flights for the next three
// quarters, drawing from state.random. The flights stay sorted by launch quarter.
void scheduleShuttleFlights(eos::state::GameState &state);

} // namespace eos::game::activities
