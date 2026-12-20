#pragma once

#include <cstddef>
#include <cstdint>

namespace eos::model {

// Player type byte. Evidence: kb/notes/subsystems.md section 2.6 Variables
// (player type $F026: 0 empty, 1 player, 2 the same before the first
// settlement, 3 computer); kb/notes/setup.md section 2 rows choose_player_type
// (cell 0 sets 1, any other cell sets 3) and apply_interest_reset_players
// (2 becomes 1).
enum class PlayerType : std::uint8_t {
  kEmpty = 0,
  kHuman = 1,
  kHumanBeforeSettlement = 2,
  kComputer = 3,
};

[[nodiscard]] constexpr std::uint8_t raw(PlayerType type) noexcept {
  return static_cast<std::uint8_t>(type);
}

// Offset of the type byte inside Player::pad_1a. Evidence: $F026 is player
// record offset 0x26 (kb/notes/vars.md row player_type $F026); pad_1a starts
// at record offset 0x1a (model/RecordTypes.hpp Player), so 0x26 - 0x1a = 12.
inline constexpr std::size_t kPlayerTypeOffset = 12;

} // namespace eos::model
