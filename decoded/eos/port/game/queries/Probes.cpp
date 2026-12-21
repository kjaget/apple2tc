#include "Probes.hpp"

#include <algorithm>
#include <cstdlib>

#include "../GameConstants.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {
namespace {

constexpr std::size_t kBodySlots = 14; // data.md: fourteen 10-byte name slots
constexpr std::size_t kSlotBytes = 10;
constexpr std::size_t kLaunchWorld = 2; // Earth, see launchTargets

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
    if (probe.opaque.size() < eos::model::Probe::kOpaqueMinSize)
      continue;
    ProbeRow row;
    row.number = probe.id.value() + std::size_t{1};
    row.owner = probe.owner.value();
    row.planet = probe.world();
    row.body = probe.body();
    if (row.planet < state.planets.size()) {
      row.planetName = nameText(state.planets[row.planet].name.bytes);
      row.bodyName = bodyNameOf(state.planets[row.planet], row.body);
    }
    row.quartersLeft = probe.quarters_to_arrival();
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
  const int home = planets[kLaunchWorld].index_opaque;
  for (std::size_t w = 0; w < planets.size(); ++w) {
    const int difference = std::abs(static_cast<int>(planets[w].index_opaque) - home);
    const auto eta =
        static_cast<std::uint8_t>(std::clamp(difference == 0 ? 1 : difference, 1, 255));
    for (std::size_t b = 0; b < kBodySlots; ++b) {
      auto name = bodyNameOf(planets[w], b);
      if (name.empty())
        continue;
      targets.push_back({w, b, std::move(name), nameText(planets[w].name.bytes), eta, eta});
    }
  }
  return targets;
}

eos::model::Megacredits probePrice(const Game &) {
  return eos::model::Megacredits::from_ticks_unchecked(constants::kProbePriceTicks);
}

} // namespace eos::game::queries
