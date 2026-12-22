#include "Probes.hpp"

#include <algorithm>

#include "../GameConstants.hpp"
#include "../activities/ProbeFlight.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {
namespace {

constexpr std::size_t kBodySlots = 14; // data.md: fourteen 10-byte name slots
constexpr std::size_t kSlotBytes = 10;

std::string bodyNameOf(const eos::model::Planet &planet, std::size_t body) {
  if (body >= kBodySlots)
    return {};
  const auto *slot = planet.locations.data() + body * kSlotBytes;
  std::size_t length = std::min<std::size_t>(slot[0], kSlotBytes - 1);
  std::string text(reinterpret_cast<const char *>(slot + 1), length);
  while (!text.empty() && (text.back() == ' ' || text.back() == '\0'))
    text.pop_back();
  return text;
}

} // namespace

std::vector<ProbeRow> probes(const Game &game) {
  std::vector<ProbeRow> rows;
  const auto &state = game.state();
  for (const auto &probe : state.probes) {
    ProbeRow row;
    row.number = probe.id.value() + std::size_t{1};
    row.owner = probe.owner.value();
    row.planet = probe.world;
    row.body = probe.body;
    if (row.planet < state.planets.size()) {
      row.planetName = nameText(state.planets[row.planet].name.bytes);
      row.bodyName = bodyNameOf(state.planets[row.planet], row.body);
    }
    row.quartersLeft = probe.quarters_to_arrival;
    rows.push_back(std::move(row));
  }
  std::sort(rows.begin(), rows.end(), [](const ProbeRow &a, const ProbeRow &b) {
    return a.number < b.number;
  });
  return rows;
}

std::vector<LaunchTarget> launchTargets(const Game &game, std::size_t) {
  std::vector<LaunchTarget> targets;
  const auto &planets = game.state().planets;
  for (std::size_t w = 0; w < planets.size(); ++w) {
    const auto eta = activities::probeQuarters(planets, w);
    for (std::size_t b = 0; b < kBodySlots; ++b) {
      auto name = bodyNameOf(planets[w], b);
      if (name.empty())
        continue;
      targets.push_back({w, b, std::move(name), nameText(planets[w].name.bytes), eta});
    }
  }
  return targets;
}

eos::model::Megacredits probePrice(const Game &) {
  return eos::model::Megacredits::from_ticks_unchecked(constants::kProbePriceTicks);
}

} // namespace eos::game::queries
