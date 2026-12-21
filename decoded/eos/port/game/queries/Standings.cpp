#include "Standings.hpp"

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
    row.tech = record.tech_points();
    row.mission = record.mission_points();
    row.total = static_cast<std::uint32_t>(row.tech) + row.mission;
    row.winner = ((game.winnerBits() >> (2U * p)) & 0x03U) != 0; // 2 bits per player
    rows.push_back(std::move(row));
  }
  return rows;
}

MissionGoal missionGoal(const Game &game) {
  const auto &mission = game.state().mission;
  MissionGoal goal;
  goal.name = nameText(mission.name.bytes);
  goal.techGoal = mission.goal_a();
  goal.missionGoal = mission.goal_b();
  goal.endDate = missionEnd(game);
  return goal;
}

std::vector<std::string> news(const Game &) {
  return {};
}

} // namespace eos::game::queries
