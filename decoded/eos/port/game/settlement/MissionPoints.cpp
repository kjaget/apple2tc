#include "Settlement.hpp"

#include <algorithm>
#include <numeric>

namespace eos::game::settlement {
namespace {

// Player p's bits of a claimed byte ($E09C; kb/notes/mission-points.md M2).
constexpr std::array<std::uint8_t, 4> kClaimedMask{0x03, 0x0C, 0x30, 0xC0};
// The station class bit a required class c < 7 tests ($E0A2; mission-points.md 3.2
// rule 7): 0 and 1 never pass.
constexpr std::array<std::uint8_t, 7> kClassBit{0x00, 0x00, 0x01, 0x02, 0x04, 0x08, 0x10};
constexpr std::uint8_t kFirstExactClass = 7; // from here on the class must be equal
constexpr std::uint8_t kEarth = 2; // no quota on this planet
constexpr std::uint8_t kFirstOuterPlanet = 5; // needs the outer-planet permission

struct Place {
  std::uint8_t planet{};
  std::uint8_t location{};
  std::uint8_t owner{};
};

bool stationQualifies(const eos::model::Station &station, std::uint8_t required) {
  if (required >= kFirstExactClass)
    return station.station_class == required && station.arrival == 0 &&
        (required == kFirstExactClass || station.complete);
  return station.station_class >= 0x20 && (station.station_class & kClassBit[required]) != 0;
}

// award ($E465, mission-points.md 3.2) after the class test: one entry pays `owner`
// once. A quota is used only by a payment.
void award(
    eos::state::GameState &state,
    const SettlementScratch &scratch,
    const Place &place,
    std::uint8_t type,
    std::uint8_t points,
    std::uint8_t &claimed,
    std::uint8_t &quota,
    bool probe,
    std::uint8_t who,
    eos::model::RandomSource &rng) {
  const auto mask = kClaimedMask[place.owner];
  if ((claimed & mask) != 0)
    return;
  if (place.planet >= kFirstOuterPlanet && !scratch.outer_planet_permission[place.owner])
    return;
  if (place.planet != kEarth) {
    if (quota == 0)
      return;
    --quota;
  }
  claimed = static_cast<std::uint8_t>(claimed | mask);
  auto &total = state.players[place.owner].mission_points;
  total = static_cast<std::uint16_t>(total + points); // wraps, $E542-$E551
  (void)events::EventService::queue_mission_points_news(
      state.news, probe, place.planet, place.location, type, who, points, rng);
}

eos::model::SiteEntries *siteAt(eos::state::GameState &state, const Place &place) {
  if (place.owner >= state.players.size() || place.planet >= state.planets.size() ||
      place.location >= state.planets[place.planet].sites.size())
    return nullptr;
  return &state.planets[place.planet].sites[place.location];
}

} // namespace

// Step 4 ($E561, turn.md 4.3 step 4, mission-points.md 3.3).
void SettlementService::missionPoints(
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kMissionPoints);
  // Stations by record index (the station's id) 127..0, entries 3, 2, 1. An entry of
  // type 0 is not used.
  std::vector<std::size_t> order(state.stations.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return state.stations[a].id.value() > state.stations[b].id.value();
  });
  for (const auto index : order) {
    const auto &station = state.stations[index];
    const Place place{eos::model::raw(station.planet), station.location, station.owner};
    auto *site = siteAt(state, place);
    if (site == nullptr)
      continue;
    for (std::size_t e = site->stations.size(); e-- > 0;) {
      auto &entry = site->stations[e];
      if (entry.type == 0 || !stationQualifies(station, entry.required_class))
        continue;
      award(
          state,
          scratch,
          place,
          entry.type,
          entry.points,
          entry.claimed,
          scratch.station_quotas[place.owner],
          false,
          static_cast<std::uint8_t>(station.id.value()),
          rng);
    }
  }
  // Probe records 0, 255, 254, ..., 1. Records fill from 0 and are never freed, so a
  // probe's index in the list is its record number.
  const auto count = state.probes.size();
  for (std::size_t n = 0; n < count; ++n) {
    auto &probe = state.probes[n == 0 ? 0 : count - n];
    const auto owner = probe.owner.value();
    if (owner == constants::kFreeRecord)
      continue;
    if (probe.quarters_to_arrival != 0 && --probe.quarters_to_arrival != 0)
      continue;
    const Place place{probe.world, probe.body, owner};
    auto *site = siteAt(state, place);
    if (site == nullptr || site->probe_type == 0)
      continue;
    award(
        state,
        scratch,
        place,
        site->probe_type,
        site->probe_points,
        site->probe_claimed,
        scratch.probe_quotas[place.owner],
        true,
        place.owner,
        rng);
  }
}

} // namespace eos::game::settlement
