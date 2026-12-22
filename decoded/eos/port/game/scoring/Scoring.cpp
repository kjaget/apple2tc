#include "Scoring.hpp"

#include "../GameConstants.hpp"

namespace eos::game::scoring {

WinnerResult ScoringService::find_winner(
    const std::array<Score, 4> &scores,
    const MissionGoal &goal) const noexcept {
  std::uint32_t best = 0;
  std::uint8_t winners = 0;
  for (std::size_t player = 0; player < scores.size(); ++player) {
    if (scores[player].technology < goal.technology ||
        scores[player].mission < goal.mission) {
      continue;
    }
    if (scores[player].total() > best) {
      best = scores[player].total();
      winners = static_cast<std::uint8_t>(
          constants::kWinnerMask << (player * constants::kWinnerBitsPerPlayer));
    } else if (scores[player].total() == best) {
      winners = static_cast<std::uint8_t>(
          winners | (constants::kWinnerMask << (player * constants::kWinnerBitsPerPlayer)));
    }
  }
  return {winners};
}

MissionEnd ScoringService::mission_end(
    std::uint8_t quarter, const MissionGoal &goal,
    const WinnerResult &winner) const noexcept {
  if (winner.has_winner() &&
      (goal.quarter_limit == 0 || quarter >= goal.quarter_limit)) {
    return MissionEnd::kWinner;
  }
  return goal.quarter_limit != 0 && quarter >= goal.quarter_limit
             ? MissionEnd::kQuarterLimit
             : MissionEnd::kContinue;
}

}  // namespace eos::game::scoring
