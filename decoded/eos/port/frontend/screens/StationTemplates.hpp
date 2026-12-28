#pragma once

#include <vector>

#include "../../game/queries/Blueprint.hpp"
#include "../../game/queries/Modules.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../skin/Scene.hpp"

// The station templates (frontend/Templates.hpp) on the Stations page: the list on its tab at the
// right, and the chosen one in the inspector. StationGrid.hpp shows it on the grid.
namespace eos::frontend {

// `top` is where the inside of the box begins, below its tabs.
void drawTemplateList(
    const game::Game &game,
    UiState &ui,
    const std::vector<game::queries::ModuleInfo> &modules,
    const skin::Box &box,
    float top);

// `plan`: how the chosen template goes on the station.
void drawTemplateInspector(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const game::queries::BlueprintPlan &plan,
    const std::vector<game::queries::ModuleInfo> &modules,
    const skin::Scene &scene,
    const skin::Box &box);

// Places what the plan says, and the template is chosen no more; or puts into the status line why
// it cannot be.
void placeTemplate(UiState &ui, Intents &out, const game::queries::BlueprintPlan &plan);

} // namespace eos::frontend
