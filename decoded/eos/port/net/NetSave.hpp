#pragma once

// The saved network game (P17 3.10): what a host needs to go on. The file is read as hostile
// input. The tokens in it are secrets of the seats: the file is the host's.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../state/State.hpp"
#include "Messages.hpp"
#include "Move.hpp"

namespace eos::net {

inline constexpr std::uint16_t kNetSaveFormat = 1;

struct NetSaveSeat {
  Token token{}; // all 0: the seat is open
  std::string name; // 1 to 18 characters for a Human slot, else empty
  bool ended{};
  bool standIn{};
  std::vector<Move> moves; // accepted, this quarter
};

struct NetSave {
  GameId gameId{};
  std::uint8_t timerMinutes{}; // 0: no timer
  std::uint32_t quartersSettled{};
  std::array<NetSaveSeat, 4> seats{};
  state::Blob start; // the start of the quarter, the full state
  state::Blob restart; // the start of the mission
};

// The bytes of the file.
[[nodiscard]] Bytes writeNetSave(const NetSave &save);

// The save of a file, or empty when it is refused: a field out of its bound, bytes missing or
// left over, a state that does not load or is no network game, or a move that the game does not
// accept on its seat's view.
[[nodiscard]] std::optional<NetSave> readNetSave(const Bytes &file);

} // namespace eos::net
