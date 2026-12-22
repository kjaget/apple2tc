#pragma once

#include <cstddef>
#include <cstdint>

namespace eos::model {

// Player type byte. Evidence: kb/notes/subsystems.md section 2.6 Variables
// (player type $F026: 0 empty, 1 player, 3 computer); kb/notes/setup.md section 2 rows
// choose_player_type (cell 0 sets 1, any other cell sets 3) and apply_interest_reset_players
// (2 becomes 1). Type 2 means a human player who has had this quarter's first look at the
// Shuttles screen (kb/notes/activities.md R7), not "before the first settlement". The
// enumerator keeps its name.
enum class PlayerType : std::uint8_t {
  kEmpty = 0,
  kHuman = 1,
  kHumanBeforeSettlement = 2,
  kComputer = 3,
};

[[nodiscard]] constexpr std::uint8_t raw(PlayerType type) noexcept {
  return static_cast<std::uint8_t>(type);
}

} // namespace eos::model
