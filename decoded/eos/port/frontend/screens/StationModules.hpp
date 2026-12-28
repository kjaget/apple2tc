#pragma once

#include <array>
#include <string>
#include <vector>

#include "../../game/queries/Blueprint.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Stations.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

// The right side of the Stations page for a station that is built from modules: the modules there
// are or, on the other tab, the templates (StationTemplates.hpp), and the chosen one with what it
// needs, gives and costs, and what it is switched to.
namespace eos::frontend {

// `plan`: how the chosen template goes on this station; nullptr when none is chosen.
void drawModuleSide(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<game::queries::GridCell> &cells,
    const std::vector<game::queries::ModuleInfo> &modules,
    const game::queries::BlueprintPlan *plan,
    const skin::Scene &page);

// The upper part of the inspector, which is the same for a module and for a template: a bay for
// the picture, what it needs and gives, and the money.
struct Inspected {
  std::string title;
  int crew, life, galleyGym, power, tons;
  struct Figure {
    const char *caption;
    std::string value;
    ImU32 colour;
  };
  std::array<Figure, 3> figures;
};
struct InspectorSpace {
  skin::Box bay;
  float left, right; // of what is free below it
  float y; // the middle of the first line there
};
InspectorSpace inspectorHead(const skin::Scene &scene, const skin::Box &box, const Inspected &what);

} // namespace eos::frontend
