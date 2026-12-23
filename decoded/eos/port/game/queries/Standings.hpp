#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../Game.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {

// One block of the Who Winning screen (scenes-start.md 61): name, "Tech"
// ($F022) and "Mission" ($F024). total = tech + mission (turn.md 4.5).
struct Standing {
  std::size_t player{};
  std::string name;
  PlayerColor colour{PlayerColor::kAmber};
  PlayerKind kind{PlayerKind::kHuman};
  std::uint16_t tech{};
  std::uint16_t mission{};
  std::uint32_t total{};
  // The player's 2 bits of the winner byte are set (turn.md 4.5).
  bool winner{};
};

// One entry per non-empty player, in slot order.
[[nodiscard]] std::vector<Standing> standings(const Game &game);

// One row of the ranking.
struct Ranked {
  Standing standing;
  // From 1; players level with each other share a place.
  std::size_t place{};
  // Total minus the first row's: 0 or less, but above 0 for a player who has more points than
  // the winner and missed the mission's goals.
  std::int64_t gap{};
  // tech and mission are at least the mission's goals.
  bool goalsReached{};
};

// The winners first, then the others, each by total.
[[nodiscard]] std::vector<Ranked> ranking(const Game &game);

struct MissionGoal {
  std::string name;
  // A player counts for the winner only at tech >= techGoal and mission >=
  // missionGoal (setup.md section 4 R5, turn.md 4.5).
  std::uint16_t techGoal{};
  std::uint16_t missionGoal{};
  std::optional<Date> endDate;
  MissionDifficulty difficulty{MissionDifficulty::kNormal};
};

[[nodiscard]] MissionGoal missionGoal(const Game &game);

// The news of the last quarter end is in News.hpp (newsPages).

} // namespace eos::game::queries
