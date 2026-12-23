// The Expert computer player (P14 T9): it plays by the game's commands and from the state alone,
// reaches the goals of the missions, and a turn that fails is played as Hard.
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iostream>

#include "../game/Controller.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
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
constexpr std::uint8_t kSpaceHospital = 8; // station classes
constexpr std::uint8_t kDryDock = 9;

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

// An Expert gets one or two habits, drawn after everything else that New Game draws.
void habitsAtNewGame() {
  for (const std::size_t mission : {0, 1, 2}) {
    unsigned drawn = 0;
    for (unsigned seed = 1; seed <= 20; ++seed) {
      // Hard draws habits in a mission with a goal (P14 T12), so the game without is Easy's.
      const auto easy = start(setupOf(mission, seed, {ComputerLevel::kEasy, ComputerLevel::kEasy}));
      const auto expert =
          start(setupOf(mission, seed, {ComputerLevel::kExpert, ComputerLevel::kEasy}));
      auto state = expert.game().state();
      for (std::size_t p = 0; p < state.players.size(); ++p) {
        EOS_REQUIRE(easy.game().state().play.experts[p].habits == 0);
        const auto count = bitsOf(state.play.experts[p].habits);
        EOS_REQUIRE(p == kSlot ? count == 1 || count == 2 : count == 0);
      }
      drawn |= state.play.experts[kSlot].habits;
      EOS_REQUIRE(state.play.levels[kSlot] == 3);
      EOS_REQUIRE(expert.game().playerSetups()[kSlot].level == ComputerLevel::kExpert);
      EOS_REQUIRE(!(state.random.state() == easy.game().state().random.state()));
      state.play.levels = easy.game().state().play.levels;
      state.play.experts = easy.game().state().play.experts;
      state.random = easy.game().state().random;
      EOS_REQUIRE(blobOf(state) == easy.save().blob);
    }
    EOS_REQUIRE(bitsOf(drawn) > 2);
  }
  auto beyond = setupOf(2, 1, {static_cast<ComputerLevel>(4)});
  Controller controller;
  EOS_REQUIRE(!controller.process(Command{beyond}));
}

// A game that is saved and loaded before every Next Quarter goes on as one that is not.
void savedGameGoesOn() {
  static constexpr std::array<std::size_t, 2> missions{2, kMarsRescue};
  eos::checks::inParallel(missions.size(), [](unsigned index) {
    const auto setup =
        setupOf(missions[index], 5, {ComputerLevel::kExpert, ComputerLevel::kExpert});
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
// the Expert builds what it asks for, the Space Hospital at Mars or the Dry Dock; in most of the
// others it has more points than Easy and Hard.
void wholeGames() {
  constexpr unsigned kGames = 20;
  struct Case {
    std::size_t mission;
    unsigned quarters;
    std::uint8_t goal; // station class, 0 for none
    const char *success;
  };
  // The longest games come first, so that no thread is left alone with them at the end.
  static constexpr std::array cases{
      Case{1, 40, kDryDock, "builds the Dry Dock"},
      Case{kMarsRescue, 16, kSpaceHospital, "builds the Hospital"},
      Case{2, 16, 0, "has more points than Easy and Hard"}};
  std::array<std::atomic<unsigned>, cases.size()> reached{};
  eos::checks::inParallel(cases.size() * kGames, [&](unsigned index) {
    const auto &[mission, quarters, goal, success] = cases[index / kGames];
    const unsigned seed = 1 + index % kGames;
    auto setup = setupOf(
        mission, seed, {ComputerLevel::kExpert, ComputerLevel::kEasy, ComputerLevel::kHard});
    if (goal == 0 && seed % 2 == 0) // half of them by the original's rules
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
      ++reached[index / kGames];
  });
  for (std::size_t i = 0; i < cases.size(); ++i) {
    std::cout << "mission " << cases[i].mission << ": the Expert " << cases[i].success << " in "
              << reached[i] << " of " << kGames << " games\n";
    EOS_REQUIRE(reached[i] > kGames / 2);
  }
}

// It has the money that a person has: no bonus in quarter 1 and no 7 % on its cash. With
// too little for any module and no loan to be had, it keeps exactly what it has.
void noGifts() {
  auto state = start(setupOf(2, 3, {ComputerLevel::kExpert})).game().state();
  auto &expert = state.players[kSlot];
  EOS_REQUIRE(state.quarter == 1);
  constexpr std::uint32_t kPoor = 40;
  for (const auto &definition : state.module_definitions)
    EOS_REQUIRE(definition.purchase_price.ticks() > kPoor);
  expert.cash = Megacredits::from_ticks_unchecked(kPoor);
  expert.savings = {};
  expert.loans = eos::game::finance::lastQuarter(state, kSlot).loanLimit;
  const auto loans = expert.loans;
  auto easy = state;
  levelTurn(state, ComputerLevel::kExpert);
  EOS_REQUIRE(state.play.experts[kSlot].failed_turns == 0);
  EOS_REQUIRE(expert.cash.ticks() + expert.savings.ticks() == kPoor);
  EOS_REQUIRE(expert.loans == loans && modulesOf(state) == 0);
  // Easy builds with its bonus.
  levelTurn(easy, ComputerLevel::kEasy);
  EOS_REQUIRE(modulesOf(easy) != 0);
}

// The turn is Hard's turn of the same state, with one more failed turn noted. Returns the state
// after it.
GameState failingTurn(const GameState &before) {
  auto state = before;
  levelTurn(state, ComputerLevel::kExpert);
  auto hard = before;
  levelTurn(hard, ComputerLevel::kHard);
  ++hard.play.experts[kSlot].failed_turns;
  EOS_REQUIRE(blobOf(hard) == blobOf(state));
  return state;
}

std::size_t firstStation(const GameState &state) {
  std::size_t index = 0;
  while (state.stations.at(index).owner != kSlot)
    ++index;
  return index;
}

// A turn that cannot be played leaves nothing behind: Hard plays it from the state as it was,
// beside the Expert's stations, and the next turn can be the Expert's again.
void failedTurnIsHard() {
  constexpr std::size_t kCorner = Station::kCellCount - 1;
  constexpr std::uint8_t kFiller = 0x6E; // a cell of the module whose anchor is cell 0
  auto controller = start(setupOf(2, 4, {ComputerLevel::kExpert}));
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

  // Its first turn failed: the only station has Hard's plan, and Hard goes on with it.
  auto planned = fresh;
  planned.stations[firstStation(fresh)].computer_build_step = 2;
  (void)failingTurn(failingTurn(planned));
}

// With Shuttles on it plays as Hard, until it plans its loads (P14 T10).
void shuttlesAreHard() {
  auto controller = start(setupOf(2, 6, {ComputerLevel::kExpert}, true));
  for (int quarter = 1; quarter <= 6; ++quarter) {
    auto expert = controller.game().state();
    auto hard = expert;
    levelTurn(expert, ComputerLevel::kExpert);
    levelTurn(hard, ComputerLevel::kHard);
    EOS_REQUIRE(blobOf(expert) == blobOf(hard));
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  }
  EOS_REQUIRE(controller.game().state().play.experts[kSlot].failed_turns == 0);
}

} // namespace

int main() {
  habitsAtNewGame();
  savedGameGoesOn();
  noGifts();
  failedTurnIsHard();
  shuttlesAreHard();
  wholeGames();
  std::cout << "q_expert_player: 6 cases passed\n";
  return 0;
}
