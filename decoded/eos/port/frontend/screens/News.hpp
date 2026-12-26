#pragma once

#include "../../game/Game.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The News, the EOS News screen of the original (op 69, kb/notes/news.md 4), as a broadcast: the
// picture shows what an item is about, its words run along the foot of it, and at the side are all
// headlines of the quarter. Every sentence is the disk's (queries/News.hpp). Shown when ui.modal is
// News: after each quarter, and from the bar.
void drawNewsModal(const game::Game &game, UiState &ui);

} // namespace eos::frontend
