#pragma once

#include "../UiState.hpp"

namespace eos::frontend {

// The Network screen: one's name, hosting, joining (P17 3.8).
void drawNetwork(UiState &ui);
// The lobby of a network game: the code, how to reach it, the seats.
void drawLobby(UiState &ui);

} // namespace eos::frontend
