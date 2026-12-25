#pragma once

// What a client gets (P17 3.6): the state with what no screen shows taken out, and the CRC that
// compares a client's copy with the host's.

#include <cstddef>
#include <cstdint>

#include "../state/State.hpp"
#include "wire/Bytes.hpp"

namespace eos::net {

// The state as seat `seat` (0 to 3) sees it.
[[nodiscard]] state::GameState seatView(const state::GameState &state, std::size_t seat);

// CRC-32 (IEEE 802.3, as zlib computes it).
[[nodiscard]] std::uint32_t crc32(const Bytes &data) noexcept;

} // namespace eos::net
