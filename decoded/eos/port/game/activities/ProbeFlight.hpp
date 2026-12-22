#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

#include "../../model/RecordTypes.hpp"

namespace eos::game::activities {

// Quarters a probe takes to `planet` (an index into the planet records): the
// difference of the orbit numbers (planet record +$13) of the target world and
// the launch world, 1 when that difference is 0 (kb/notes/activities.md R3,
// inferred). The launch world is taken to be Earth, the world every start
// station and probe lands from: the KB names a table $B05A for it that no note
// decodes (hypothesis). The difference is taken as an absolute value (the KB
// does not give the sign rule).
template <std::size_t N>
[[nodiscard]] std::uint8_t probeQuarters(
    const std::array<eos::model::Planet, N> &planets,
    std::size_t planet) {
  constexpr std::size_t kLaunchWorld = 2; // Earth
  const int difference = std::abs(
      static_cast<int>(planets[planet].index_opaque) -
      static_cast<int>(planets[kLaunchWorld].index_opaque));
  return static_cast<std::uint8_t>(std::clamp(difference, 1, 255));
}

} // namespace eos::game::activities
