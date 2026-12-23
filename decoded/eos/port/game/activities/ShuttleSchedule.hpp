#pragma once

#include "../../state/State.hpp"

namespace eos::game::activities {

// Op 65's three calls of op 67 (activities.md R7, R9): adds flights for the next three
// quarters, drawing from state.random. The flights stay sorted by launch quarter.
void scheduleShuttleFlights(eos::state::GameState &state);

// A player's first look at the schedule in a quarter: makes flights, unless
// BalanceRules::sameTime has made them when the quarter began.
void lookAtShuttleSchedule(eos::state::GameState &state);

// The end of New Game and of Next Quarter: with Shuttles on and BalanceRules::sameTime, the
// flights of the quarter that begins.
void startShuttleQuarter(eos::state::GameState &state);

} // namespace eos::game::activities
