#pragma once

#include <string>
#include <vector>

#include "../UiState.hpp"

// The saved games in a folder, for the game's own prompt (UiState::filePrompt).
namespace eos::frontend::host {

struct SavedGames {
  std::vector<std::string> files; // names, the one written last first
  std::vector<SavedGame> games; // what each of them is
};

// Every .eos file of the folder. Each is read as hostile input: one that is no saved game, or that
// is far too large for one, is in the list as not readable.
[[nodiscard]] SavedGames savedGames(const std::string &folder);

} // namespace eos::frontend::host
