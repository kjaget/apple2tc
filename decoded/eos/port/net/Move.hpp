#pragma once

// A player command on the wire (P17 3.4). A move names its station by id, not by index, so it
// means the same thing in any state with those stations.

#include <cstdint>
#include <optional>

#include "../game/Controller.hpp"
#include "../state/State.hpp"
#include "wire/Bytes.hpp"

namespace eos::net {

// No station: the command has none, or the move names none.
inline constexpr std::uint16_t kNoStation = 0xFFFF;

struct Move {
  game::Command command;
  std::uint16_t station{kNoStation}; // StationId: 32 x player + slot
};

// The move of a command in this state: the station index becomes its id. Empty for SetupGame and
// NextQuarter (nobody sends them), for a station index the state does not hold, and for a
// command whose fields the wire cannot carry.
[[nodiscard]] std::optional<Move> moveOf(
    const game::Command &command,
    const state::GameState &state);

// The command of a move in this state, for the seat `player`: the id becomes the index, and
// `player` is set to the given seat. Empty when the station does not exist or belongs to
// another seat, and for SetupGame and NextQuarter.
[[nodiscard]] std::optional<game::Command>
commandOf(const Move &move, const state::GameState &state, std::size_t player);

// The wire form: a u8 code, then the fields (P17 3.4). A move that a decoder refuses is never
// written by moveOf.
void writeMove(Writer &out, const Move &move);
// Empty, with the reader failed, for a code or a field outside its bound.
[[nodiscard]] std::optional<Move> readMove(Reader &in);

} // namespace eos::net
