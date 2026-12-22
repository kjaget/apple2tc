// Settlement step 4, Mission points (P12 T15, kb/notes/mission-points.md sections 3 and
// 5): every station entry of the disk's missions pays a matching station once.
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../data/generated/records.hpp"
#include "../game/Game.hpp"
#include "../game/SettlementMapping.hpp"
#include "../game/settlement/Settlement.hpp"
#include "Require.hpp"

namespace {

namespace settlement = eos::game::settlement;
using eos::model::PlanetId;
using eos::state::GameState;

constexpr std::uint8_t kOwner = 1;

// Whether the 10-byte Pascal name at `at` has a character other than a space.
bool named(const std::array<std::uint8_t, 140> &names, std::size_t at) {
  for (std::size_t i = 1; i <= names[at] && i < 10; ++i) {
    if (names[at + i] != ' ')
      return true;
  }
  return false;
}

// A station that the entry's class test accepts; false when no class passes (0 and 1).
bool matchingStation(std::uint8_t required, eos::model::Station &station) {
  if (required < 2)
    return false;
  station.station_class =
      required >= 7 ? required : static_cast<std::uint8_t>(0x20 | (1U << (required - 2U)));
  station.complete = true;
  station.arrival = 0;
  return true;
}

// One quarter's step 4 on `state`; returns the number of news items.
std::size_t stepFour(GameState &state) {
  auto work = eos::game::toSettlementState(state);
  work.station_quotas.fill(3);
  work.outer_planet_permission.fill(true);
  eos::model::Random random;
  struct Source final : eos::model::RandomSource {
    eos::model::Random &random;
    explicit Source(eos::model::Random &r) : random(r) {}
    std::uint32_t next(std::uint32_t ceiling, const char *) override {
      return random.draw(ceiling);
    }
  } rng(random);
  settlement::SettlementService service;
  EOS_REQUIRE(
      service.runStep(settlement::SettlementStep::kMissionPoints, work, rng) ==
      eos::model::MoneyError::kNone);
  eos::game::applySettlement(state, work);
  return work.news.size;
}

} // namespace

int main() {
  std::size_t missions = 0;
  std::size_t paid = 0;
  std::size_t never = 0;
  for (std::size_t record = 0; record < eos::data::kGameStates.size(); ++record) {
    const auto disk = eos::state::game_state_from_record(record);
    bool any = false;
    for (std::size_t p = 0; p < disk.planets.size(); ++p) {
      for (std::size_t l = 0; l < disk.planets[p].sites.size(); ++l) {
        // Only a named location (10-byte Pascal name) has entries (mission-points.md M7).
        if (!named(disk.planets[p].locations, 10 * l))
          continue;
        for (std::size_t e = 0; e < 3; ++e) {
          const auto entry = disk.planets[p].sites[l].stations[e];
          if (entry.type == 0)
            continue;
          any = true;
          auto state = disk;
          // Only the entry under test is left at the location.
          auto &site = state.planets[p].sites[l];
          for (std::size_t other = 0; other < 3; ++other) {
            if (other != e)
              site.stations[other].type = 0;
          }
          eos::model::Station station;
          station.id = eos::model::StationId(40);
          station.planet = static_cast<PlanetId>(p);
          station.location = static_cast<std::uint8_t>(l);
          station.owner = kOwner;
          const bool passes = matchingStation(entry.required_class, station);
          if (!passes)
            station.station_class = 0x3F;
          state.stations = {station};
          const auto before = state.players[kOwner].mission_points();
          const auto expected = static_cast<std::uint16_t>(before + (passes ? entry.points : 0));
          EOS_REQUIRE(stepFour(state) == (passes ? 1U : 0U));
          EOS_REQUIRE(state.players[kOwner].mission_points() == expected);
          EOS_REQUIRE(stepFour(state) == 0U);
          EOS_REQUIRE(state.players[kOwner].mission_points() == expected);
          ++(passes ? paid : never);
        }
      }
    }
    if (any)
      ++missions;
  }
  std::cout << "mission points: " << missions << " states, " << paid << " entries paid once, "
            << never << " never pay\n";
  EOS_REQUIRE(missions >= 5);
  EOS_REQUIRE(paid > 0);
  return 0;
}
