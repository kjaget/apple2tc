#pragma once

#include <cstddef>
#include <vector>

#include "../../game/queries/Blueprint.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Stations.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

// The grid of a station that is built from modules, 12 x 12 places, with the station on it.
namespace eos::frontend {

// `plan`: how the chosen template goes on the station with its key; nullptr when none is chosen.
// It is shown there, and where the mouse is while that is over the grid. `box`: the part of the
// page's view that is free for the grid.
void drawStationGrid(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<game::queries::GridCell> &cells,
    const std::vector<game::queries::ModuleInfo> &modules,
    const game::queries::BlueprintPlan *plan,
    const skin::Scene &page,
    const skin::Box &box);

// Only the modules, on a grid whose upper left corner is `at`.
void drawModules(
    ImDrawList *draw,
    const game::Game &game,
    const std::vector<game::queries::GridCell> &cells,
    ImVec2 at,
    float cell);

// The modules of a template as large as they go in the middle of the box, a cell `most` px wide at
// most.
void drawBlueprint(
    ImDrawList *draw,
    const game::Game &game,
    const game::queries::Blueprint &blueprint,
    const skin::Box &box,
    float most);

// The use a new module of the type is placed with: the pick of its kind, or Inactive (no use) for a
// module that takes none.
game::construction::UseState placeUseFor(const UiState &ui, std::size_t module);
// The light of a use, as the modules show it.
ImU32 useColour(std::size_t module, game::construction::UseState use);
// The next module to be placed, by a quarter turn.
void turnModule(UiState &ui);

} // namespace eos::frontend
