// A computer takes the turn of a person who is away (NextQuarter::standIns; Rebalanced;
// deliberate difference, user decision, 2026-12-24). All seven missions, Shuttles off and on,
// three seeds: four people make random commands every quarter and seats 2 and 3 are stood in for
// from quarter 3 to 8, then play on by themselves. No turn of a stand-in fails, the state stays
// valid and can be saved, a stand-in changes nothing of the other seats, and the order of the
// stand-ins does not matter. Also a person with no station to build on, and a game without
// Rebalanced, where the bits do nothing.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/opponents/Opponents.hpp"
#include "Parallel.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::game;
using eos::checks::kPlayers;
using eos::state::GameState;

constexpr unsigned kMissions = 7;
constexpr unsigned kSeeds = 3;
constexpr unsigned kQuarters = 10;
constexpr unsigned kFirstAway = 3;
constexpr unsigned kLastAway = 8;
constexpr unsigned kCommands = 20; // accepted per player and quarter
constexpr std::uint8_t kAway = 0x0C; // seats 2 and 3

bool away(std::size_t p) {
  return (kAway >> p & 1U) != 0;
}

// The state as bytes, the stations and probes in the order of their ids.
eos::state::Blob bytesOf(GameState state) {
  const auto byId = [](const auto &a, const auto &b) { return a.id.value() < b.id.value(); };
  std::sort(state.stations.begin(), state.stations.end(), byId);
  std::sort(state.probes.begin(), state.probes.end(), byId);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  return saved.blob;
}

bool nothingRemembered(const GameState::ExpertMemory &memory) {
  const GameState::ExpertMemory none;
  return memory.habits == none.habits && memory.deadline == none.deadline &&
      memory.expected == none.expected && memory.reinvested == none.reinvested &&
      memory.opening == none.opening && memory.failed_turns == none.failed_turns;
}

// `after` with everything that belongs to the seats away put back as it was in `before`.
GameState withoutAway(GameState after, const GameState &before) {
  const auto owned = [](const auto &station) { return away(station.owner); };
  after.stations.erase(
      std::remove_if(after.stations.begin(), after.stations.end(), owned), after.stations.end());
  for (const auto &station : before.stations) {
    if (owned(station))
      after.stations.push_back(station);
  }
  for (std::size_t p = 0; p < kPlayers; ++p) {
    if (!away(p))
      continue;
    after.players[p] = before.players[p];
    after.play.experts[p] = before.play.experts[p];
    after.play.station_permits[p] = before.play.station_permits[p];
  }
  EOS_REQUIRE(after.vehicles.size() == before.vehicles.size());
  for (std::size_t i = 0; i < after.vehicles.size(); ++i) {
    auto &loads = after.vehicles[i].loads;
    const auto gone = [](const auto &load) { return away(load.player); };
    loads.erase(std::remove_if(loads.begin(), loads.end(), gone), loads.end());
    for (const auto &load : before.vehicles[i].loads) {
      if (gone(load))
        loads.push_back(load);
    }
    std::stable_sort(loads.begin(), loads.end(), [](const auto &a, const auto &b) {
      return a.player < b.player;
    });
  }
  return after;
}

struct Counts {
  unsigned turns{};
  unsigned failed{};
  unsigned acted{}; // turns that changed something besides the memory
  std::size_t stations{}; // opened by stand-ins
  std::size_t loads{}; // made by stand-ins
  unsigned remembered{}; // quarters of a seat away after which it has a memory
};

std::size_t loadsOf(const GameState &state) {
  std::size_t loads = 0;
  for (const auto &flight : state.vehicles)
    loads += flight.loads.size();
  return loads;
}

SetupGame setupOf(unsigned mission, bool shuttles, unsigned seed, bool rebalanced) {
  SetupGame setup;
  setup.rebalanced = rebalanced;
  setup.shuttles = shuttles;
  setup.sponsors = true;
  setup.ads = true;
  setup.seed = static_cast<std::uint16_t>(seed);
  setup.mission = mission;
  for (auto &player : setup.players)
    player = {"P", PlayerKind::kHuman};
  return setup;
}

// One stand-in turn on `state`, counted.
void standIn(GameState &state, std::size_t p, Counts &counts) {
  const auto before = state;
  opponents::playStandIn(state, p);
  ++counts.turns;
  EOS_REQUIRE(state.play.kinds[p] == static_cast<std::uint8_t>(PlayerKind::kHuman));
  EOS_REQUIRE(state.players[p].type == before.players[p].type);
  const auto failed = static_cast<unsigned>(
      state.play.experts[p].failed_turns - before.play.experts[p].failed_turns);
  counts.failed += failed;
  auto same = state;
  same.play.experts = before.play.experts;
  counts.acted += bytesOf(same) != bytesOf(before) ? 1U : 0U;
  counts.stations += state.stations.size() - before.stations.size();
  counts.loads += loadsOf(state) - loadsOf(before);
}

Counts playGame(unsigned mission, bool shuttles, unsigned seed) {
  Controller game;
  EOS_REQUIRE(game.process(Command{setupOf(mission, shuttles, seed, true)}));
  if (seed % 2 != 0)
    eos::checks::edit(game, seed); // rich players with many kinds of station
  std::mt19937 random(seed * 100 + mission * 2 + (shuttles ? 1 : 0));
  Counts counts;
  for (unsigned quarter = 1; quarter <= kQuarters; ++quarter) {
    for (std::size_t p = 0; p < kPlayers; ++p)
      eos::checks::randomPlay(game, random, p, kCommands);
    const bool standing = quarter >= kFirstAway && quarter <= kLastAway;
    if (standing) {
      const GameState before = game.game().state();
      GameState forward = before;
      GameState backward = before;
      Counts other;
      standIn(forward, 2, counts);
      standIn(forward, 3, counts);
      standIn(backward, 3, other);
      standIn(backward, 2, other);
      EOS_REQUIRE(bytesOf(forward) == bytesOf(backward));
      EOS_REQUIRE(eos::state::validate(forward) == eos::state::StateError::kNone);
      EOS_REQUIRE(bytesOf(withoutAway(forward, before)) == bytesOf(before));
    }
    EOS_REQUIRE(game.process(Command{NextQuarter{standing ? kAway : std::uint8_t{}}}));
    const auto &state = game.game().state();
    EOS_REQUIRE(eos::state::validate(state) == eos::state::StateError::kNone);
    GameState loaded;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(loaded, game.save().blob)));
    for (std::size_t p = 0; p < kPlayers; ++p) {
      EOS_REQUIRE(state.play.kinds[p] == static_cast<std::uint8_t>(PlayerKind::kHuman));
      EOS_REQUIRE(state.play.experts[p].failed_turns == 0);
      // The memory of a stand-in is kept; a person who plays has none. A turn that spends all and
      // expects nothing leaves the values of no memory, so not every turn shows one.
      const bool remembered = !nothingRemembered(state.play.experts[p]);
      EOS_REQUIRE(!remembered || (standing && away(p)));
      counts.remembered += remembered ? 1U : 0U;
    }
    if (game.game().phase() != Phase::kPlayerTurn)
      break;
  }
  return counts;
}

// A person whose only station is of an advanced class: the stand-in opens one to build on.
void playWithoutStation(bool shuttles) {
  Controller game;
  EOS_REQUIRE(game.process(Command{setupOf(0, shuttles, 1, true)}));
  GameState state = game.game().state();
  for (auto &station : state.stations) {
    if (station.owner == 2)
      station.station_class = 9; // Dry Dock
  }
  state.players[2].cash = eos::model::Megacredits::from_ticks_unchecked(200000);
  state.players[2].ready_stock.fill(5);
  state.play.station_permits[2] = 2;
  Counts counts;
  const auto stations = state.stations.size();
  const auto cash = state.players[2].cash.ticks();
  standIn(state, 2, counts);
  EOS_REQUIRE(counts.failed == 0);
  EOS_REQUIRE(counts.acted == 1);
  EOS_REQUIRE(eos::state::validate(state) == eos::state::StateError::kNone);
  std::cout << "q_stand_in: no station to build on, shuttles " << shuttles << ": stations opened "
            << state.stations.size() - stations << ", ticks spent or saved "
            << cash - state.players[2].cash.ticks() << '\n';
}

// Without Rebalanced the bits do nothing.
void playOriginalRules() {
  Controller idle;
  EOS_REQUIRE(idle.process(Command{setupOf(0, true, 1, false)}));
  auto asked = idle;
  for (unsigned quarter = 0; quarter < 3; ++quarter) {
    EOS_REQUIRE(idle.process(Command{NextQuarter{}}));
    EOS_REQUIRE(asked.process(Command{NextQuarter{kAway}}));
    EOS_REQUIRE(bytesOf(idle.game().state()) == bytesOf(asked.game().state()));
  }
}

} // namespace

int main() {
  for (const bool shuttles : {false, true}) {
    std::array<Counts, kMissions * kSeeds> counts;
    eos::checks::inParallel(kMissions * kSeeds, [&](unsigned i) {
      counts[i] = playGame(i / kSeeds, shuttles, i % kSeeds);
    });
    Counts all;
    for (const auto &one : counts) {
      all.turns += one.turns;
      all.failed += one.failed;
      all.acted += one.acted;
      all.stations += one.stations;
      all.loads += one.loads;
      all.remembered += one.remembered;
    }
    std::cout << "q_stand_in: shuttles " << shuttles << ": stand-in turns " << all.turns
              << ", failed " << all.failed << ", acted " << all.acted << ", stations opened "
              << all.stations << ", loads " << all.loads << ", memories kept " << all.remembered
              << '\n';
    EOS_REQUIRE(all.failed == 0);
    EOS_REQUIRE(all.acted > 0);
    EOS_REQUIRE((all.loads > 0) == shuttles);
    EOS_REQUIRE(all.remembered > 0);
    playWithoutStation(shuttles);
  }
  playOriginalRules();
  std::cout << "q_stand_in passed\n";
  return 0;
}
