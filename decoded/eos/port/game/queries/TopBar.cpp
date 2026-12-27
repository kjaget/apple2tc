#include "TopBar.hpp"

namespace eos::game::queries {

TopBar topBar(const Game &game, std::size_t player) {
  TopBar bar;
  const auto &state = game.state();
  if (player < state.players.size()) {
    const auto &record = state.players[player];
    bar.cash = record.cash;
    bar.cashDelta = record.cash - record.last_quarter_cash;
  }
  bar.quarter = state.quarter;
  bar.date = dateOf(state.quarter);
  bar.quarterLimit = eos::state::playedOn(state) ? 0 : state.mission.quarter_limit;
  bar.phase = game.phase();
  const auto &setups = game.playerSetups();
  for (std::size_t p = 0; p < setups.size(); ++p) {
    if (setups[p].kind == PlayerKind::kHuman)
      bar.humanPlayers.push_back(p);
  }
  bar.rules = game.ruleFlags();
  return bar;
}

} // namespace eos::game::queries
