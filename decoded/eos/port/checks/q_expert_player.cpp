// The Expert computer player (P14 T9, with Shuttles on T10): it plays by the game's commands and
// from the state alone, reaches the goals of the missions, and a turn that fails is played as
// Skilled. Advanced does the same with less money and cargo space.
// By the shuttle rule it places only what the shuttles brought, and loads what it will place; in a
// game with Shuttles on that is not Rebalanced it ignores them.
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <numeric>
#include <vector>

#include "../data/generated/records.hpp"
#include "../game/Controller.hpp"
#include "../game/activities/Activities.hpp"
#include "../game/activities/ShuttleSchedule.hpp"
#include "../game/construction/Construction.hpp"
#include "../game/events/Events.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
#include "../game/opponents/expert/Strategist.hpp"
#include "../game/settlement/Settlement.hpp"
#include "Parallel.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::ComputerLevel;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::Megacredits;
using eos::model::Station;
using eos::state::GameState;
namespace opponents = eos::game::opponents;

constexpr std::size_t kSlot = 1; // the first Expert in every game here
constexpr std::size_t kMarsRescue = 3;
constexpr std::size_t kModules = 40;
constexpr std::uint8_t kSpaceHospital = 8; // station classes
constexpr std::uint8_t kDryDock = 9;
constexpr std::uint8_t kLunarSettlement = 0x0A;

class StateRandom final : public eos::model::RandomSource {
public:
  explicit StateRandom(GameState &state) : state_(state) {}
  std::uint32_t next(std::uint32_t ceiling, const char *) override {
    return state_.random.draw(ceiling);
  }

private:
  GameState &state_;
};

// A person who does nothing in slot 0, computers at the levels in the slots after it; the
// options as the New Game form offers them.
SetupGame setupOf(
    std::size_t mission,
    unsigned seed,
    std::initializer_list<ComputerLevel> levels,
    bool shuttles = false) {
  SetupGame setup;
  setup.mission = mission;
  setup.seed = static_cast<std::uint16_t>(seed);
  const auto flags = eos::game::missionRuleDefaults(mission);
  setup.shuttles = shuttles;
  setup.sponsors = flags.sponsors;
  setup.ads = flags.ads;
  setup.ownTechnologySpread = true;
  setup.rebalanced = true;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  for (std::size_t p = 1; p < setup.players.size(); ++p)
    setup.players[p] = {"", PlayerKind::kEmpty, {}};
  std::size_t slot = 1;
  for (const auto level : levels)
    setup.players[slot++] = {"Bob", PlayerKind::kComputer, {}, level};
  return setup;
}

Controller start(const SetupGame &setup) {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  return controller;
}

eos::state::Blob blobOf(const GameState &state) {
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  return saved.blob;
}

void levelTurn(GameState &state, ComputerLevel level) {
  StateRandom rng(state);
  opponents::playComputerLevel(state, kSlot, level, rng);
}

// The quarter end of a state that is not in a controller.
void settle(GameState &state) {
  eos::game::settlement::SettlementScratch scratch;
  eos::game::settlement::settleAds(state); // as Next Quarter
  EOS_REQUIRE(
      eos::game::settlement::SettlementService{}.settleQuarter(state, scratch, state.random).ok());
  eos::game::events::quarterEndTopic(state, state.random);
  eos::game::activities::startShuttleQuarter(state);
}

std::size_t bitsOf(unsigned mask) {
  std::size_t bits = 0;
  for (; mask != 0; mask >>= 1U)
    bits += mask & 1U;
  return bits;
}

bool hasStation(const GameState &state, std::uint8_t stationClass) {
  for (const auto &station : state.stations) {
    if (station.owner == kSlot && station.station_class == stationClass && station.complete)
      return true;
  }
  return false;
}

std::size_t modulesOf(const GameState &state) {
  std::size_t count = 0;
  for (const auto &station : state.stations) {
    for (const auto cell : station.module_cells)
      count += station.owner == kSlot && cell < Station::kEmptyCell ? 1 : 0;
  }
  return count;
}

using Counts = std::array<int, kModules>;

int totalOf(const Counts &counts) {
  return std::accumulate(counts.begin(), counts.end(), 0);
}

// By type: the modules on the player's grids and those delivered to its advanced stations.
Counts builtOf(const GameState &state) {
  Counts counts{};
  for (const auto &station : state.stations) {
    if (station.owner != kSlot)
      continue;
    for (const auto cell : station.module_cells) {
      if (cell < kModules)
        ++counts[cell];
    }
    for (std::size_t m = 27; m <= 37; ++m) {
      if (eos::game::construction::class_accepts_module(
              station.station_class, static_cast<std::uint8_t>(m)))
        counts[m] += station.delivery_counters[eos::game::construction::delivery_counter(
            static_cast<std::uint8_t>(m))];
    }
  }
  return counts;
}

// The player's modules on the shuttles.
int loadedBy(const GameState &state) {
  int count = 0;
  for (const auto &flight : state.vehicles) {
    count += static_cast<int>(eos::game::activities::cargoOf(flight, kSlot).size());
  }
  return count;
}

// An Expert gets one or two habits, drawn after everything else that New Game draws.
void habitsAtNewGame(bool shuttles) {
  for (const std::size_t mission : {0, 1, 2}) {
    unsigned drawn = 0;
    for (unsigned seed = 1; seed <= 20; ++seed) {
      // Skilled draws habits in a mission with a goal (P14 T12), so the game without is Novice's.
      const auto novice =
          start(setupOf(mission, seed, {ComputerLevel::kNovice, ComputerLevel::kNovice}, shuttles));
      const auto expert =
          start(setupOf(mission, seed, {ComputerLevel::kExpert, ComputerLevel::kNovice}, shuttles));
      auto state = expert.game().state();
      for (std::size_t p = 0; p < state.players.size(); ++p) {
        EOS_REQUIRE(novice.game().state().play.experts[p].habits == 0);
        const auto count = bitsOf(state.play.experts[p].habits);
        EOS_REQUIRE(p == kSlot ? count == 1 || count == 2 : count == 0);
      }
      drawn |= state.play.experts[kSlot].habits;
      EOS_REQUIRE(state.play.levels[kSlot] == 4);
      EOS_REQUIRE(expert.game().playerSetups()[kSlot].level == ComputerLevel::kExpert);
      EOS_REQUIRE(!(state.random.state() == novice.game().state().random.state()));
      state.play.levels = novice.game().state().play.levels;
      state.play.experts = novice.game().state().play.experts;
      state.random = novice.game().state().random;
      EOS_REQUIRE(blobOf(state) == novice.save().blob);
    }
    EOS_REQUIRE(bitsOf(drawn) > 2);
  }
  auto beyond = setupOf(2, 1, {static_cast<ComputerLevel>(5)});
  Controller controller;
  EOS_REQUIRE(!controller.process(Command{beyond}));
}

// A game that is saved and loaded before every Next Quarter goes on as one that is not.
void savedGameGoesOn() {
  struct Case {
    std::size_t mission;
    bool shuttles;
  };
  static constexpr std::array cases{
      Case{2, false}, Case{kMarsRescue, false}, Case{2, true}, Case{1, true}};
  eos::checks::inParallel(cases.size(), [](unsigned index) {
    const auto setup = setupOf(
        cases[index].mission,
        5,
        {ComputerLevel::kExpert, ComputerLevel::kAdvanced},
        cases[index].shuttles);
    auto kept = start(setup);
    auto loaded = start(setup);
    for (int quarter = 1; quarter <= 12; ++quarter) {
      Controller fresh;
      EOS_REQUIRE(static_cast<bool>(fresh.load(loaded.save().blob)));
      EOS_REQUIRE(fresh.process(Command{NextQuarter{}}));
      loaded = fresh;
      EOS_REQUIRE(kept.process(Command{NextQuarter{}}));
      EOS_REQUIRE(kept.save().blob == loaded.save().blob);
    }
    EOS_REQUIRE(kept.game().state().quarter == 13);
    for (const auto &expert : kept.game().state().play.experts)
      EOS_REQUIRE(expert.failed_turns == 0);
  });
}

// Whole games: no turn fails and every state is valid. In most games of a mission with a goal
// the Expert builds what it asks for, the Space Hospital at Mars, the Dry Dock or the Lunar
// Settlement; in most of the others it has more points than Novice and Skilled, and so has
// Advanced.
void wholeGames() {
  struct Case {
    ComputerLevel level;
    std::size_t mission;
    unsigned quarters;
    std::uint8_t goal; // station class, 0 for none
    bool shuttles;
    unsigned games;
    const char *success;
  };
  constexpr auto kExpert = ComputerLevel::kExpert;
  constexpr auto kAdvanced = ComputerLevel::kAdvanced;
  static constexpr const char *kMorePoints = "has more points than Novice and Skilled";
  // The longest games come first, so that no thread is left alone with them at the end.
  static constexpr std::array cases{
      Case{kExpert, 4, 40, kLunarSettlement, true, 20, "builds the Lunar Settlement"},
      Case{kExpert, 1, 40, kDryDock, true, 20, "builds the Dry Dock"},
      Case{kExpert, 1, 40, kDryDock, false, 20, "builds the Dry Dock"},
      Case{kExpert, kMarsRescue, 16, kSpaceHospital, false, 20, "builds the Hospital"},
      Case{kExpert, 2, 16, 0, true, 20, kMorePoints},
      Case{kExpert, 2, 16, 0, false, 20, kMorePoints},
      Case{kAdvanced, 2, 16, 0, true, 20, kMorePoints},
      Case{kAdvanced, 2, 16, 0, false, 20, kMorePoints}};
  struct Job {
    std::size_t row;
    unsigned seed;
  };
  std::vector<Job> jobs;
  for (std::size_t i = 0; i < cases.size(); ++i) {
    for (unsigned seed = 1; seed <= cases[i].games; ++seed)
      jobs.push_back({i, seed});
  }
  std::array<std::atomic<unsigned>, cases.size()> reached{};
  eos::checks::inParallel(static_cast<unsigned>(jobs.size()), [&](unsigned index) {
    const auto [row, seed] = jobs[index];
    const auto &[level, mission, quarters, goal, shuttles, games, success] = cases[row];
    auto setup =
        setupOf(mission, seed, {level, ComputerLevel::kNovice, ComputerLevel::kSkilled}, shuttles);
    // Half of them by the original's rules; with Shuttles on nobody waits for them there.
    if (goal == 0 && seed % 2 == 0)
      setup.ownTechnologySpread = setup.rebalanced = false;
    auto controller = start(setup);
    const auto &game = controller.game();
    while (game.phase() == eos::game::Phase::kPlayerTurn && game.state().quarter <= quarters) {
      EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
      EOS_REQUIRE(eos::state::validate(game.state()) == eos::state::StateError::kNone);
      EOS_REQUIRE(game.state().play.experts[kSlot].failed_turns == 0);
    }
    const auto &state = game.state();
    const auto points = [&](std::size_t p) {
      return state.players[p].tech_points + state.players[p].mission_points;
    };
    EOS_REQUIRE(goal != 0 || state.quarter == quarters + 1);
    if (goal != 0 ? hasStation(state, goal) : points(1) > points(2) && points(1) > points(3))
      ++reached[row];
  });
  for (std::size_t i = 0; i < cases.size(); ++i) {
    std::cout << "mission " << cases[i].mission << (cases[i].shuttles ? ", Shuttles" : "")
              << (cases[i].level == kExpert ? ": the Expert " : ": Advanced ") << cases[i].success
              << " in " << reached[i] << " of " << cases[i].games << " games\n";
    EOS_REQUIRE(reached[i] > cases[i].games / 2);
  }
}

// It has the money that a person has: no bonus in quarter 1 and no 7 % on its cash. With
// too little for any module and no loan to be had, it keeps exactly what it has.
void noGifts(bool shuttles) {
  auto state = start(setupOf(2, 3, {ComputerLevel::kExpert}, shuttles)).game().state();
  auto &expert = state.players[kSlot];
  EOS_REQUIRE(state.quarter == 1);
  constexpr std::uint32_t kPoor = 40;
  for (const auto &definition : state.module_definitions)
    EOS_REQUIRE(definition.purchase_price.ticks() > kPoor);
  expert.cash = Megacredits::from_ticks_unchecked(kPoor);
  expert.savings = {};
  expert.loans = eos::game::finance::lastQuarter(state, kSlot).loanLimit;
  const auto loans = expert.loans;
  auto novice = state;
  levelTurn(state, ComputerLevel::kExpert);
  EOS_REQUIRE(state.play.experts[kSlot].failed_turns == 0);
  EOS_REQUIRE(expert.cash.ticks() + expert.savings.ticks() == kPoor);
  EOS_REQUIRE(expert.loans == loans && modulesOf(state) == 0 && loadedBy(state) == 0);
  // Novice builds, or loads, with its bonus.
  levelTurn(novice, ComputerLevel::kNovice);
  EOS_REQUIRE((modulesOf(novice) != 0) == !shuttles && (loadedBy(novice) != 0) == shuttles);
}

// The turn is Skilled's turn of the same state, with one more failed turn noted. Returns the state
// after it.
GameState failingTurn(const GameState &before) {
  auto state = before;
  levelTurn(state, ComputerLevel::kExpert);
  auto skilled = before;
  levelTurn(skilled, ComputerLevel::kSkilled);
  ++skilled.play.experts[kSlot].failed_turns;
  EOS_REQUIRE(blobOf(skilled) == blobOf(state));
  return state;
}

std::size_t firstStation(const GameState &state) {
  std::size_t index = 0;
  while (state.stations.at(index).owner != kSlot)
    ++index;
  return index;
}

// A turn that cannot be played leaves nothing behind: Skilled plays it from the state as it was,
// beside the Expert's stations, and the next turn can be the Expert's again.
void failedTurnIsSkilled(bool shuttles) {
  constexpr std::size_t kCorner = Station::kCellCount - 1;
  constexpr std::uint8_t kFiller = 0x6E; // a cell of the module whose anchor is cell 0
  auto controller = start(setupOf(2, 4, {ComputerLevel::kExpert}, shuttles));
  const auto fresh = controller.game().state();
  for (int quarter = 1; quarter <= 3; ++quarter)
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  const auto sound = controller.game().state();
  const auto first = firstStation(sound);
  EOS_REQUIRE(sound.play.experts[kSlot].failed_turns == 0 && modulesOf(sound) > 5);

  // The plan fails: a module reaches beyond the grid.
  auto damaged = sound;
  auto &corner = damaged.stations[first].module_cells[kCorner];
  EOS_REQUIRE(corner == Station::kEmptyCell);
  corner = 0;
  auto state = failingTurn(damaged);
  EOS_REQUIRE(state.stations[first].module_cells == damaged.stations[first].module_cells);
  // Without the damage it plays on.
  state.stations[first].module_cells[kCorner] = Station::kEmptyCell;
  for (int turn = 0; turn < 4; ++turn) {
    if (shuttles)
      settle(state); // for what the shuttles bring
    else
      ++state.quarter;
    levelTurn(state, ComputerLevel::kExpert);
    EOS_REQUIRE(state.play.experts[kSlot].failed_turns == 1);
    EOS_REQUIRE(eos::state::validate(state) == eos::state::StateError::kNone);
  }

  // The game refuses a command: cells that look free are not.
  auto blocked = sound;
  for (auto &cell : blocked.stations[first].module_cells)
    cell = cell == Station::kEmptyCell ? kFiller : cell;
  (void)failingTurn(blocked);

  // Its first turn failed: the only station has Skilled's plan, and Skilled goes on with it.
  auto planned = fresh;
  planned.stations[firstStation(fresh)].computer_build_step = 2;
  (void)failingTurn(failingTurn(planned));
}

// In a Rebalanced game with Shuttles on it does not play as Skilled but by the rule for a person:
// in every turn it places and delivers only what the shuttles brought this quarter, nothing in
// quarter 1, and it loads for the next quarters. Of what they bring it leaves hardly anything,
// which would be lost.
void placesWhatShuttlesBring() {
  struct Case {
    std::size_t mission;
    unsigned quarters;
  };
  static constexpr std::array cases{Case{4, 26}, Case{1, 16}, Case{2, 16}, Case{0, 8}};
  constexpr unsigned kGames = 2;
  std::array<std::atomic<int>, cases.size()> brought{};
  std::array<std::atomic<int>, cases.size()> lost{};
  eos::checks::inParallel(cases.size() * kGames, [&](unsigned index) {
    const auto &[mission, quarters] = cases[index / kGames];
    auto controller = start(setupOf(
        mission, 21 + index % kGames, {ComputerLevel::kExpert, ComputerLevel::kSkilled}, true));
    const auto &game = controller.game();
    while (game.phase() == eos::game::Phase::kPlayerTurn && game.state().quarter <= quarters) {
      const auto before = game.state();
      auto state = before;
      levelTurn(state, ComputerLevel::kExpert);
      EOS_REQUIRE(state.play.experts[kSlot].failed_turns == 0);
      const auto was = builtOf(before);
      const auto is = builtOf(state);
      for (std::size_t m = 0; m < kModules; ++m) {
        const int ready = before.players[kSlot].ready_stock[m];
        const int left = state.players[kSlot].ready_stock[m];
        EOS_REQUIRE(is[m] - was[m] == ready - left);
        brought[index / kGames] += ready;
        lost[index / kGames] += left;
      }
      if (before.quarter == 1)
        EOS_REQUIRE(totalOf(is) == 0 && loadedBy(state) > 0);
      if (before.quarter == 2) // the station's first modules
        EOS_REQUIRE(is[0] == 1 && is[1] == 1);
      EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    }
  });
  for (std::size_t i = 0; i < cases.size(); ++i) {
    std::cout << "mission " << cases[i].mission << ", Shuttles: they brought the Expert "
              << brought[i] << " modules in " << kGames << " games, it lost " << lost[i] << "\n";
    EOS_REQUIRE(brought[i] > 0 && lost[i] * 50 <= brought[i]);
  }
}

// In a game with Shuttles on that is not Rebalanced a computer that takes the Expert's turn ignores
// them (D2): New Game draws the habits of the game with Shuttles off, and every turn gives the
// state of the same turn with the flag off, but for the flag. A saved and loaded game goes on the
// same.
void ignoresShuttlesUnlessRebalanced() {
  struct Case {
    std::size_t mission;
    ComputerLevel level;
  };
  static constexpr std::array cases{
      Case{2, ComputerLevel::kExpert},
      Case{2, ComputerLevel::kAdvanced},
      Case{kMarsRescue, ComputerLevel::kExpert},
      Case{1, ComputerLevel::kAverage},
      Case{1, ComputerLevel::kSkilled},
      Case{kMarsRescue, ComputerLevel::kAverage},
      Case{kMarsRescue, ComputerLevel::kSkilled}};
  constexpr unsigned kGames = 2;
  eos::checks::inParallel(cases.size() * kGames, [](unsigned index) {
    const auto [mission, level] = cases[index / kGames];
    auto setup = setupOf(mission, 31 + index % kGames, {level, ComputerLevel::kSkilled}, true);
    setup.rebalanced = false;
    auto kept = start(setup);
    auto loaded = start(setup);
    setup.shuttles = false;
    const auto without = start(setup);
    const auto &game = kept.game();
    for (std::size_t p = 0; p < game.state().play.experts.size(); ++p)
      EOS_REQUIRE(
          game.state().play.experts[p].habits == without.game().state().play.experts[p].habits);
    EOS_REQUIRE(game.state().play.experts[kSlot].habits != 0);
    int quarters = 0;
    while (game.phase() == eos::game::Phase::kPlayerTurn && game.state().quarter <= 40) {
      auto state = game.state();
      auto off = state;
      off.play.shuttles = false;
      levelTurn(state, level);
      levelTurn(off, level);
      off.play.shuttles = true;
      EOS_REQUIRE(state.play.shuttles);
      EOS_REQUIRE(blobOf(state) == blobOf(off));
      EOS_REQUIRE(loadedBy(state) == 0);
      EOS_REQUIRE(state.play.experts[kSlot].failed_turns == 0);

      Controller fresh;
      EOS_REQUIRE(static_cast<bool>(fresh.load(loaded.save().blob)));
      EOS_REQUIRE(fresh.process(Command{NextQuarter{}}));
      loaded = fresh;
      EOS_REQUIRE(kept.process(Command{NextQuarter{}}));
      EOS_REQUIRE(kept.save().blob == loaded.save().blob);
      EOS_REQUIRE(loadedBy(game.state()) == 0);
      EOS_REQUIRE(game.state().play.experts[kSlot].failed_turns == 0);
      ++quarters;
    }
    EOS_REQUIRE(quarters >= 8);
  });
}

// In a Rebalanced game with Shuttles on Mars Rescue lasts 32 quarters on Normal, in which the
// Expert works towards its goal: in most games it builds the Space Hospital.
void marsRescueWithShuttles() {
  constexpr unsigned kGames = 6;
  std::atomic<unsigned> built{};
  eos::checks::inParallel(kGames, [&](unsigned index) {
    auto controller = start(
        setupOf(kMarsRescue, 1 + index, {ComputerLevel::kExpert, ComputerLevel::kSkilled}, true));
    const auto &game = controller.game();
    EOS_REQUIRE(game.state().mission.quarter_limit == 32);
    EOS_REQUIRE(game.state().play.experts[kSlot].habits != 0);
    while (game.phase() == eos::game::Phase::kPlayerTurn) {
      EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
      EOS_REQUIRE(game.state().play.experts[kSlot].failed_turns == 0);
    }
    if (hasStation(game.state(), kSpaceHospital))
      ++built;
  });
  std::cout << "Mars Rescue with Shuttles: Space Hospital in " << built << " of " << kGames << '\n';
  EOS_REQUIRE(2 * built > kGames);
}

// Only in Mars Rescue with Shuttles it plans to be ready 8 quarters before the end.
void readyInTime() {
  auto state = start(setupOf(kMarsRescue, 1, {ComputerLevel::kExpert}, true)).game().state();
  const auto slack = [&] {
    return opponents::expert::expertPolicy(state, state.mission.quarter_limit, {}).slack;
  };
  const int usual = opponents::expert::Policy{}.slack;
  EOS_REQUIRE(slack() == 8 && usual != 8);
  // A computer in a game with Shuttles that is not Rebalanced is given the state without them
  // (ignoresShuttlesUnlessRebalanced shows that it plays by it).
  state.play.rebalanced = false;
  state.play.shuttles = false;
  EOS_REQUIRE(slack() == usual);
  state.play.rebalanced = true; // Shuttles off
  EOS_REQUIRE(slack() == usual);
  unsigned others = 0;
  for (std::size_t mission = 0; mission < eos::data::kGameStates.size(); ++mission) {
    if (mission == kMarsRescue || !opponents::computersSeekGoal(mission))
      continue;
    state.play.mission = static_cast<decltype(state.play.mission)>(mission);
    for (const bool shuttles : {false, true}) {
      state.play.shuttles = shuttles;
      EOS_REQUIRE(slack() == usual);
    }
    ++others;
  }
  EOS_REQUIRE(others > 0);
}

// With Shuttles it researches in the last three eighths of the game, at least 4 quarters; without
// them as before. Mission 6 keeps its own length, and the missions with a goal set none.
void researchLength() {
  struct Case {
    unsigned quarters;
    int with;
    int without;
  };
  static constexpr std::array cases{Case{8, 4, 2}, Case{16, 6, 3}, Case{24, 9, 5}};
  constexpr std::size_t kSearchForLife = 6;
  auto state = start(setupOf(2, 1, {ComputerLevel::kExpert}, true)).game().state();
  const auto length = [&](unsigned quarters) {
    return opponents::expert::expertPolicy(state, quarters, {}).researchLast;
  };
  unsigned goals = 0;
  for (std::size_t mission = 0; mission < eos::data::kGameStates.size(); ++mission) {
    state.play.mission = static_cast<decltype(state.play.mission)>(mission);
    const bool goal = opponents::computersSeekGoal(mission);
    goals += goal ? 1 : 0;
    for (const bool shuttles : {false, true}) {
      state.play.shuttles = shuttles;
      for (const auto &[quarters, with, without] : cases) {
        if (goal)
          EOS_REQUIRE(length(quarters) == -1);
        else if (mission == kSearchForLife)
          EOS_REQUIRE(length(quarters) == static_cast<int>(quarters * 2 / 5));
        else
          EOS_REQUIRE(length(quarters) == (shuttles ? with : without));
      }
    }
  }
  EOS_REQUIRE(goals > 0);
}

} // namespace

int main() {
  for (const bool shuttles : {false, true}) {
    habitsAtNewGame(shuttles);
    noGifts(shuttles);
    failedTurnIsSkilled(shuttles);
  }
  // The parts that play whole games run side by side too, or each would wait for the longest game
  // of the one before it.
  constexpr std::array kParts{
      wholeGames,
      placesWhatShuttlesBring,
      ignoresShuttlesUnlessRebalanced,
      savedGameGoesOn,
      marsRescueWithShuttles};
  eos::checks::inParallel(kParts.size(), [&](unsigned part) { kParts[part](); });
  readyInTime();
  researchLength();
  std::cout << "q_expert_player: 10 cases passed\n";
  return 0;
}
