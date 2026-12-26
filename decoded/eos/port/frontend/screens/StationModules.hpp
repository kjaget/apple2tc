#pragma once

#include <vector>

#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Stations.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../skin/Scene.hpp"

// The right side of the Stations page for a station that is built from modules: the modules there
// are, and the chosen one with what it needs, gives and costs, and what it is switched to.
namespace eos::frontend {

void drawModuleSide(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<game::queries::GridCell> &cells,
    const std::vector<game::queries::ModuleInfo> &modules,
    const skin::Scene &page);

} // namespace eos::frontend
