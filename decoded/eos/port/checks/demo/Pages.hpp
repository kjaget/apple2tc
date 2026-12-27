#pragma once

#include <functional>
#include <string>
#include <vector>

#include "../../frontend/UiState.hpp"
#include "../../game/Game.hpp"
#include "DemoGame.hpp"

// The pages and dialogs of the front end, each in the states that change how it looks: ui_layout
// goes through them, and owi-shot takes their pictures.
namespace eos::checks {

// What is pressed to open a pop-up: a thing on the page by its label, with the left button or the
// right one.
struct Press {
  std::string label;
  bool right{false};
};

struct Page {
  std::string name;
  Demo game{Demo::kYear};
  std::function<void(const game::Game &, frontend::UiState &)> set;
  std::vector<Press> presses;
};

const std::vector<Page> &pages();

// What shows the page in its game. The presses are still to be done.
frontend::UiState stateOf(const Page &page, const game::Game &game);

} // namespace eos::checks
