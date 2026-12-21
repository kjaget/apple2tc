#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

namespace eos::game::queries {

// One probe record of the Probes list (activities.md R1). number = record
// index + 1; quartersLeft 0 means in orbit.
struct ProbeRow {
  std::size_t number{};
  std::size_t owner{};
  std::size_t planet{};
  std::size_t body{};
  std::string planetName;
  std::string bodyName;
  std::uint8_t quartersLeft{};
};

[[nodiscard]] std::vector<ProbeRow> probes(const Game &game);

// A body a probe can be sent to (activities.md R3: op 36 world menu). `option`
// is the value LegalAction::option must carry with kLaunchProbe (subject =
// planet, target = body); it equals the ETA, which launch_probe stores.
struct LaunchTarget {
  std::size_t planet{};
  std::size_t body{};
  std::string name; // the body name (planet record location slot)
  std::string planetName;
  std::uint8_t eta{}; // quarters to arrival
  std::uint8_t option{};
};

// Every non-empty body slot of every planet record (up to 14 per planet).
// ETA: the difference of the orbit numbers (planet record +$13) of the target
// world and the launch world, 1 when that difference is 0 (activities.md R3,
// inferred). The launch world is taken to be Earth, the world every start
// station and probe lands from: the KB names a table $B05A for it that no note
// decodes (hypothesis). The difference is taken as an absolute value (the KB
// does not give the sign rule).
[[nodiscard]] std::vector<LaunchTarget> launchTargets(const Game &game, std::size_t player);

// 40.0 (activities.md section 1, observed).
[[nodiscard]] eos::model::Megacredits probePrice(const Game &game);

} // namespace eos::game::queries
