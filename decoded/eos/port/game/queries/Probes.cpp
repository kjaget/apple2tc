#include "Probes.hpp"

#include <algorithm>

#include "../GameConstants.hpp"
#include "../activities/ProbeFlight.hpp"
#include "Calendar.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
std::vector<ProbeRow> probes(const Game &game) {
  std::vector<ProbeRow> rows;
  const auto &state = game.state();
  for (const auto &probe : state.probes) {
    ProbeRow row;
    // With sameTime each player's ids start at a multiple of the capacity (Activities.hpp).
    row.number = probe.id.value() % constants::kProbeCapacity + 1;
    row.owner = probe.owner.value();
    row.planet = probe.world;
    row.body = probe.body;
    if (row.planet < state.planets.size()) {
      row.planetName = nameText(state.planets[row.planet].name.bytes);
      row.bodyName = bodyName(state.planets[row.planet], row.body);
    }
    row.quartersLeft = probe.quarters_to_arrival;
    rows.push_back(std::move(row));
  }
  // With sameTime the list is in id order, by player and then by number.
  if (!state.play.rules.sameTime) {
    std::sort(rows.begin(), rows.end(), [](const ProbeRow &a, const ProbeRow &b) {
      return a.number < b.number;
    });
  }
  return rows;
}

std::vector<LaunchTarget> launchTargets(const Game &game) {
  std::vector<LaunchTarget> targets;
  const auto &planets = game.state().planets;
  for (std::size_t w = 0; w < planets.size(); ++w) {
    const auto eta = activities::probeQuarters(planets, w);
    for (std::size_t b = 0; b < constants::kBodyCount; ++b) {
      auto name = bodyName(planets[w], b);
      if (name.empty())
        continue;
      targets.push_back({w, b, std::move(name), nameText(planets[w].name.bytes), eta});
    }
  }
  return targets;
}

eos::model::Megacredits probePrice() {
  return eos::model::Megacredits::from_ticks_unchecked(constants::kProbePriceTicks);
}

} // namespace eos::game::queries
