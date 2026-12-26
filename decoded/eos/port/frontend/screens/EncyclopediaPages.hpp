#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../../game/Game.hpp"
#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Probes.hpp"
#include "../../game/queries/Stations.hpp"
#include "../UiState.hpp"
#include "../skin/Scene.hpp"

namespace eos::frontend {

// A planet with its places, from the list of targets of the probes.
struct EncyclopediaWorld {
  std::size_t planet{};
  std::string name;
  std::vector<game::queries::LaunchTarget> bodies;
};

// The entries of every topic but the missions, in the order of the lists.
struct EncyclopediaLists {
  std::vector<EncyclopediaWorld> planets;
  std::vector<game::queries::ClassCount> classes;
  std::vector<game::queries::ModuleInfo> modules;
  std::vector<game::queries::ActivityInfo> activities;
};

// The entry that is open (ui.encyclopediaTopic and ui.encyclopediaEntry): a large picture, its
// words and its figures. What an entry names can be pressed and opens the entry of that.
void drawEncyclopediaPage(
    const game::Game &game,
    UiState &ui,
    const EncyclopediaLists &lists,
    const skin::Box &box);

} // namespace eos::frontend
