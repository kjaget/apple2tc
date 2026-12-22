#pragma once

// The smallest state the quarter end runs on, for unit cases: four players that take part,
// technologies at level A 00 with no sponsor and no linked module, everything else zero.

#include "game/settlement/Settlement.hpp"
#include "state/State.hpp"

namespace eos::checks {

inline eos::state::GameState blankQuarterState() {
  eos::state::GameState state;
  for (auto &player : state.players)
    player.type = eos::model::PlayerType::kHuman;
  for (auto &technology : state.technologies) {
    technology.sponsor = eos::game::settlement::kNoSponsor;
    technology.level_letter.fill('A');
    technology.modules.fill(eos::model::Technology::kNoLinkedModule);
  }
  return state;
}

} // namespace eos::checks
