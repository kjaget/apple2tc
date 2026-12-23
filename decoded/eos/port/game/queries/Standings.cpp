#include "Standings.hpp"

#include <algorithm>
#include <utility>

namespace eos::game::queries {

std::vector<Standing> standings(const Game &game) {
  std::vector<Standing> rows;
  const auto &setups = game.playerSetups();
  for (std::size_t p = 0; p < setups.size(); ++p) {
    if (setups[p].kind == PlayerKind::kEmpty)
      continue;
    const auto &record = game.state().players[p];
    Standing row;
    row.player = p;
    row.name = setups[p].name;
    row.colour = setups[p].color;
    row.kind = setups[p].kind;
    row.tech = record.tech_points;
    row.mission = record.mission_points;
    row.total = static_cast<std::uint32_t>(row.tech) + row.mission;
    row.winner = ((game.winnerBits() >> (2U * p)) & 0x03U) != 0; // 2 bits per player
    rows.push_back(std::move(row));
  }
  return rows;
}

std::vector<Ranked> ranking(const Game &game) {
  auto rows = standings(game);
  std::stable_sort(rows.begin(), rows.end(), [](const Standing &a, const Standing &b) {
    return a.winner != b.winner ? a.winner : a.total > b.total;
  });
  const auto &mission = game.state().mission;
  std::vector<Ranked> ranked;
  for (auto &row : rows) {
    Ranked entry;
    entry.goalsReached = row.tech >= mission.goal_a && row.mission >= mission.goal_b;
    entry.place = ranked.size() + 1;
    if (!ranked.empty()) {
      const auto &above = ranked.back();
      if (above.standing.winner == row.winner && above.standing.total == row.total)
        entry.place = above.place;
      entry.gap = static_cast<std::int64_t>(row.total) - ranked.front().standing.total;
    }
    entry.standing = std::move(row);
    ranked.push_back(std::move(entry));
  }
  return ranked;
}

MissionGoal missionGoal(const Game &game) {
  const auto &mission = game.state().mission;
  MissionGoal goal;
  goal.name = nameText(mission.name.bytes);
  goal.techGoal = mission.goal_a;
  goal.missionGoal = mission.goal_b;
  goal.endDate = missionEnd(game);
  goal.difficulty = game.state().play.difficulty;
  return goal;
}

} // namespace eos::game::queries
