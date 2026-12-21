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

namespace {

// News types of turn.md 4.6 (game/events/Events.hpp NewsType).
constexpr std::uint8_t kTopic = 0;
constexpr std::uint8_t kTechnology = 1;
constexpr std::uint8_t kSponsor = 2;
constexpr std::uint8_t kMissionA = 3;
constexpr std::uint8_t kMissionB = 4;
constexpr std::uint8_t kOpCost = 5;
constexpr std::uint8_t kCost = 6;
constexpr std::uint8_t kFactor = 8;
constexpr std::uint8_t kLoan = 9;
// The detail of op 30's topic news is 10 + rand(5) (turn.md 4.1 step 2): a shuttle type
// entering service; step 15's is rand(10).
constexpr std::uint8_t kFirstDebutDetail = 10;

// The disk's topic names (strings.tsv d3 15 01 2F); the type each one is used for is
// the port's choice.
const char *topicName(std::uint8_t type) {
  switch (type) {
  case kTopic:
    return "Shuttles";
  case kTechnology:
    return "Technology";
  case kSponsor:
    return "Sponsors";
  case kMissionA:
  case kMissionB:
    return "Missions";
  case kOpCost:
    return "Op Costs";
  case kCost:
    return "Buy Modules";
  case kFactor:
    return "Markets";
  case kLoan:
    return "Em Loans";
  default:
    return "General";
  }
}

std::string technologyName(const Game &game, std::size_t t) {
  const auto &technologies = game.state().technologies;
  return t < technologies.size() ? nameText(technologies[t].name.bytes) : std::string("--");
}

std::string playerName(const Game &game, std::size_t p) {
  const auto &setups = game.playerSetups();
  if (p < setups.size() && !setups[p].name.empty())
    return setups[p].name;
  return "Player " + std::to_string(p + 1);
}

} // namespace

std::vector<std::string> news(const Game &game) {
  std::vector<std::string> lines;
  const auto &state = game.state();
  for (const auto &item : state.news) {
    if (item.opaque.size() < 7)
      continue;
    // The queue entry's byte order (turn.md 4.6): variant, type, b, c, d, e, last.
    const std::uint8_t type = item.opaque[1];
    const std::uint8_t b = item.opaque[2];
    const std::uint8_t c = item.opaque[3];
    std::string sentence;
    switch (type) {
    case kTopic: {
      const auto &vehicles = state.vehicle_definitions;
      const std::string name =
          b < vehicles.size() ? nameText(vehicles[b].name.bytes) : std::string("--");
      sentence = "Space Shuttle " + name +
          (c >= kFirstDebutDetail ? " enters service." : " is in service.");
      break;
    }
    case kTechnology:
      sentence = "a report on " + technologyName(game, b) + " research by " +
          playerName(game, c) + ".";
      break;
    case kFactor:
      sentence = "the demand outlook for " + technologyName(game, b) + " has changed.";
      break;
    default:
      sentence = "news item of type " + std::to_string(type) + ".";
      break;
    }
    lines.push_back(std::string(topicName(type)) + ": " + sentence);
  }
  return lines;
}

} // namespace eos::game::queries
