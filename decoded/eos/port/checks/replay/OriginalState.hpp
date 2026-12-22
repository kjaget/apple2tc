#pragma once

// The original's RAM, as settlement-replay.tsv captures it, mapped field by field onto
// the port's state and back. This is one of the three places that may hold original
// addresses (with the KB and the data generator). The port's records do not follow the
// original's layout.
//
// Layout evidence: kb/port-data/embed_data.py (the state block at $4000-$7FFF),
// kb/notes/settlement-detail.md 3.1 (station header and body) and 3.5 (shuttle missions),
// kb/notes/mission-points.md 3.1 and 3.3 (scratch, probes), kb/notes/news.md 2.1.

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "../../state/State.hpp"

namespace eos::checks::replay {

using Ram = std::array<std::uint8_t, 0x10000>;

inline constexpr std::size_t kBodySize = 320;
using Body = std::array<std::uint8_t, kBodySize>;
// Station record index -> the latest body seen for it.
using Bodies = std::map<std::size_t, Body>;

inline constexpr std::size_t kStationSlots = 128;

// The settlement's scratch ($E05C-$E06F) and growth_base ($921A).
struct Scratch {
  std::array<std::uint8_t, 4> research_tries{};
  std::array<std::uint8_t, 4> advanced_research_tries{};
  std::array<std::uint8_t, 4> station_quotas{};
  std::array<std::uint8_t, 4> probe_quotas{};
  std::array<bool, 4> outer_planet_permission{};
  std::uint16_t growth_base{};
};

struct Imported {
  eos::state::GameState state;
  Scratch scratch;
};

// One modelled byte of an exported state.
struct Cell {
  std::uint16_t addr{};
  std::string name; // port field(original record and offset)
  std::uint8_t value{};
  int station{-1}; // >= 0: a byte of that station's body
  bool flag{}; // only zero / nonzero counts
};

// Keeps `bodies` up to date: the stations of the resident block ($003C) take the bytes at
// $8600-$8FFF; the others keep what was last seen.
void updateBodies(const Ram &ram, Bodies &bodies);

// A station with a name and no entry in `bodies` (no `row:` in the capture and never in the
// resident block: the run did not read it) gets an empty body.
[[nodiscard]] Imported importState(const Ram &ram, const Bodies &bodies);

// The modelled bytes of the state, including the markers of free list slots.
[[nodiscard]] std::vector<Cell> exportState(const Imported &imported);

// The original value of an exported cell's byte; none for a byte of a body never seen.
[[nodiscard]] std::optional<std::uint8_t>
originalByte(const Cell &cell, const Ram &ram, const Bodies &bodies);

} // namespace eos::checks::replay
