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

// A body a probe can be sent to (activities.md R3: op 36 world menu). kLaunchProbe
// takes subject = planet and target = body.
struct LaunchTarget {
  std::size_t planet{};
  std::size_t body{};
  std::string name; // the body name (planet record location slot)
  std::string planetName;
  std::uint8_t eta{}; // quarters to arrival
};

// Every non-empty body slot of every planet record (up to 14 per planet).
// ETA: activities::probeQuarters.
[[nodiscard]] std::vector<LaunchTarget> launchTargets(const Game &game);

// What the Communications Bases of a player let in at the end of the quarter (turn.md 4.3 step 2,
// mission-points.md 3.2): so many reports of probes, and none from the outer planets without a
// base at Jupiter or beyond. Probes at the Earth's own places need no base.
struct ProbeReports {
  unsigned aQuarter{};
  bool outerPlanets{};
};
[[nodiscard]] ProbeReports probeReports(const Game &game, std::size_t player);
[[nodiscard]] bool needsBase(std::size_t planet); // a report from there does
[[nodiscard]] bool isOuterPlanet(std::size_t planet);

// 40.0 (activities.md section 1, observed).
[[nodiscard]] eos::model::Megacredits probePrice();

} // namespace eos::game::queries
