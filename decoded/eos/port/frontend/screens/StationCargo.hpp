#pragma once

#include <cstdint>
#include <vector>

#include "../../game/queries/Advanced.hpp"
#include "../../game/queries/Modules.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

// A station that is built from delivered cargo: it has no grid, but a picture of how far it is, and
// at the right what it takes with a container for each delivery, the supply of ore, and what it is
// for.
namespace eos::frontend {

inline constexpr std::uint8_t kCargolinerClass = 7, kColonyClass = 0x0E, kExplorerClass = 0x0F,
                              kMineClass = 0x14;

// In the part `box` of the view.
void drawCargoPicture(ImDrawList *draw, const game::queries::ClassInfo &info, const skin::Box &box);
void drawCargoSide(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const game::queries::ClassInfo &info,
    const std::vector<game::queries::ModuleInfo> &modules,
    const skin::Scene &page);

// Whether the type can still be another one: until something was delivered.
bool typeOpen(const game::queries::ClassInfo &info);

} // namespace eos::frontend
