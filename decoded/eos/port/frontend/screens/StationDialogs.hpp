#pragma once

#include "../../game/Game.hpp"
#include "../../game/queries/Advanced.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

// The dialogs of the Stations page. Call each every frame, outside every window.
namespace eos::frontend {

// A new station, or another type or place for one that stands empty (Modal::NewStation and
// ChangeStation).
void drawNewStationModal(const game::Game &game, UiState &ui, Intents &out);
// What a station of modules can become (Modal::StationType).
void drawStationTypeModal(const game::Game &game, UiState &ui, Intents &out);
// Where a Cargoliner or an Explorer goes (Modal::Flight).
void drawFlightModal(const game::Game &game, UiState &ui, Intents &out);
// Opens it. When the place chosen before is where the ship is, the nearest other one is chosen.
void openFlight(UiState &ui, const game::queries::ClassInfo &info);

} // namespace eos::frontend
