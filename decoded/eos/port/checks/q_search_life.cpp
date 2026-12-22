// The Search Life mission load re-rolls its planets' location entries (P12 T20,
// kb/notes/mission-points.md section 6).
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../game/Game.hpp"
#include "Require.hpp"

namespace {

using eos::model::RngState;
using eos::state::GameState;

constexpr std::size_t kSearchLife = 6;
// Observed: a replay of eos_menu_6 with a probe on the generator ($A9C5). The first of
// the 120 draws of $EE06 is call 459, so 458 draws precede it; the next call ($6F,
// $EAE9) sees kAfter. The port's seed is the number of draws before New Game.
constexpr std::uint16_t kPosition = 458;
constexpr RngState kBefore{{0x94, 0x69, 0x87, 0xD3, 0xE3}};
constexpr RngState kAfter{{0xA8, 0x8E, 0x72, 0xBB, 0x5B}};
constexpr std::uint8_t kGrowthRandom = 0x0C; // $6F in the root state

struct Entry {
  std::uint8_t type;
  std::uint8_t points;
};

// The entries with a disk type of $0F-$2C as the root state m06 has them
// (p6 state 8.a2st, planet n at $4200+$200n, entries at +$CC), in the order of $EE06:
// planets 8..0, locations 13..0, station entries 1-3, probe. Observed.
constexpr std::array<Entry, 120> kRoot{{
    {16, 30},  {26, 10},  {26, 4},   {15, 15}, {25, 5},   {25, 2},   {26, 30}, {25, 2},   {24, 250},
    {15, 15},  {15, 5},   {15, 2},   {39, 75}, {35, 5},   {35, 2},   {17, 75}, {17, 45},  {15, 5},
    {15, 2},   {16, 30},  {15, 2},   {16, 30}, {25, 5},   {25, 2},   {25, 15}, {28, 100}, {28, 60},
    {26, 10},  {26, 4},   {39, 75},  {39, 25}, {38, 8},   {26, 30},  {16, 30}, {26, 4},   {15, 15},
    {24, 250}, {19, 75},  {15, 5},   {15, 2},  {18, 100}, {18, 60},  {15, 5},  {15, 2},   {26, 30},
    {16, 10},  {26, 4},   {26, 30},  {26, 4},  {29, 125}, {29, 75},  {29, 25}, {28, 8},   {16, 30},
    {25, 2},   {15, 15},  {25, 2},   {38, 60}, {38, 20},  {37, 6},   {17, 75}, {17, 45},  {17, 15},
    {17, 6},   {18, 100}, {15, 15},  {15, 5},  {15, 2},   {20, 150}, {18, 60}, {18, 20},  {15, 2},
    {18, 100}, {18, 60},  {17, 15},  {16, 4},  {15, 15},  {15, 5},   {25, 2},  {15, 15},  {15, 5},
    {25, 2},   {16, 30},  {16, 10},  {26, 4},  {15, 15},  {15, 5},   {25, 2},  {26, 30},  {25, 5},
    {32, 200}, {28, 60},  {28, 8},   {28, 8},  {28, 100}, {28, 60},  {25, 5},  {25, 2},   {15, 15},
    {35, 2},   {15, 15},  {41, 105}, {37, 15}, {36, 4},   {16, 30},  {15, 15}, {21, 175}, {16, 30},
    {16, 10},  {15, 2},   {16, 30},  {16, 30}, {36, 10},  {32, 64},  {32, 56}, {30, 36},  {26, 14},
    {25, 7},   {32, 80},  {16, 30},
}};

bool rerolled(std::uint8_t type) {
  return type >= 0x0F && type <= 0x2C;
}

// Every entry of `state` against the disk's, with the root's values where the disk
// type is re-rolled. Returns the number of entries that differ from the disk.
std::size_t require_root_entries(const GameState &state) {
  const auto disk = eos::state::game_state_from_record(kSearchLife);
  std::size_t next = 0;
  std::size_t changed = 0;
  for (std::size_t p = disk.planets.size(); p-- > 0;) {
    for (std::size_t l = disk.planets[p].sites.size(); l-- > 0;) {
      const auto &was = disk.planets[p].sites[l];
      const auto &is = state.planets[p].sites[l];
      const auto check = [&](std::uint8_t disk_type,
                             std::uint8_t disk_points,
                             std::uint8_t type,
                             std::uint8_t points) {
        if (!rerolled(disk_type)) {
          EOS_REQUIRE(type == disk_type && points == disk_points);
          return;
        }
        EOS_REQUIRE(next < kRoot.size());
        EOS_REQUIRE(type == kRoot[next].type && points == kRoot[next].points);
        ++next;
        if (type != disk_type || points != disk_points)
          ++changed;
      };
      for (std::size_t e = 0; e < was.stations.size(); ++e) {
        check(
            was.stations[e].type,
            was.stations[e].points,
            is.stations[e].type,
            is.stations[e].points);
        EOS_REQUIRE(is.stations[e].required_class == was.stations[e].required_class);
        EOS_REQUIRE(is.stations[e].claimed == was.stations[e].claimed);
      }
      check(was.probe_type, was.probe_points, is.probe_type, is.probe_points);
      EOS_REQUIRE(is.probe_claimed == was.probe_claimed);
    }
  }
  EOS_REQUIRE(next == kRoot.size());
  return changed;
}

void check_rule() {
  auto state = eos::state::game_state_from_record(kSearchLife);
  state.random.restore(eos::model::kInitialRngState);
  for (std::uint64_t i = 0; i < kPosition; ++i)
    (void)state.random.draw(16);
  EOS_REQUIRE(state.random.state() == kBefore);
  eos::game::rerollLocationEntries(state);
  EOS_REQUIRE(state.random.state() == kAfter);
  const auto changed = require_root_entries(state);
  std::cout << "search-life: " << kRoot.size() << " entries re-rolled, " << changed
            << " differ from the disk\n";
}

void check_other_missions() {
  for (std::size_t mission = 0; mission < kSearchLife; ++mission) {
    auto state = eos::state::game_state_from_record(mission);
    const auto before = eos::state::save(state);
    eos::game::rerollLocationEntries(state);
    EOS_REQUIRE(state.random.state() == eos::model::kInitialRngState);
    EOS_REQUIRE(eos::state::save(state).blob == before.blob);
  }
}

void check_new_game_and_save() {
  eos::game::Game game;
  std::array<eos::game::PlayerSetup, 4> players;
  const char *names[4] = {"Ann", "Bob", "Cy", "Di"};
  for (std::size_t p = 0; p < players.size(); ++p)
    players[p].name = names[p];
  EOS_REQUIRE(game.setupGame({kSearchLife, players, true, true, true, kPosition}));
  EOS_REQUIRE(game.state().play.growth_random == kGrowthRandom);
  require_root_entries(game.state());

  eos::game::Game loaded;
  const auto saved = game.checkpoint();
  EOS_REQUIRE(static_cast<bool>(loaded.restore(saved.blob)));
  require_root_entries(loaded.state());
}

} // namespace

int main() {
  check_rule();
  check_other_missions();
  check_new_game_and_save();
  return 0;
}
