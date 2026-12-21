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

struct MissionGoal {
  std::string name;
  // A player counts for the winner only at tech >= techGoal and mission >=
  // missionGoal (setup.md section 4 R5, turn.md 4.5).
  std::uint16_t techGoal{};
  std::uint16_t missionGoal{};
  std::optional<Date> endDate;
};

[[nodiscard]] MissionGoal missionGoal(const Game &game);

// The news lines of the last quarter: one per entry of the quarter end's news queue
// (turn.md 4.6), "<Topic>: <sentence>". The topic names are the disk's (strings.tsv
// d3 15 01 2F, "Topic : *Shuttles*Technology*..."); which topic and sentence the
// original's op 69 (`news_type_dispatch`) picks for a type is not in the KB, so the
// type-to-topic map and the sentences are the port's. Empty before the first quarter
// end and when no rule queued news.
[[nodiscard]] std::vector<std::string> news(const Game &game);

} // namespace eos::game::queries
