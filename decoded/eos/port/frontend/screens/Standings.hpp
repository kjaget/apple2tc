#pragma once

#include <string>
#include <vector>

#include "../../game/Game.hpp"
#include "../../game/queries/Standings.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"

namespace eos::frontend {

// The Standings page, which shows the result once the mission has ended, and the News modal.
void drawStandings(const game::Game &game, UiState &ui, Intents &out);

// The result of a finished mission in one line: the winner and the margin over the next
// player, a tie, or why nobody won.
[[nodiscard]] std::string missionResultText(
    const std::vector<game::queries::Ranked> &ranking,
    const game::queries::MissionGoal &goal);

} // namespace eos::frontend
