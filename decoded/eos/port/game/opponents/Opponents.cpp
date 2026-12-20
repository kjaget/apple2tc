#include "Opponents.hpp"

namespace eos::game::opponents {

PlayerAction OpponentPolicy::choose_action(
    std::size_t affordable_module, eos::model::RandomSource &rng) const {
  PlayerAction action;
  if (rng.next(2, "opponent:legal-action") == 0) {
    action.kind = ActionKind::kPlaceModule;
    action.placement.column = affordable_module;
  } else {
    action.kind = ActionKind::kLoadMission;
  }
  return action;
}

}  // namespace eos::game::opponents
