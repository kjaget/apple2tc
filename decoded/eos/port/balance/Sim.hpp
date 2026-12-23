#pragma once

// A headless game of EOS on the port's own rules, for balance measurements: no command
// layer, no copies per action, any number of games in parallel. `verify` in Main.cpp replays
// the logged commands through game::Controller and compares the states.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/GameConstants.hpp"
#include "../game/opponents/expert/Board.hpp"
#include "../game/opponents/expert/Layout.hpp"
#include "../game/opponents/expert/Rules.hpp"
#include "../game/opponents/expert/StreamRandom.hpp"
#include "../model/RandomSource.hpp"
#include "../state/State.hpp"

namespace eos::balance {

// The simulated person is the game's Expert computer player, with its board and rules.
using namespace game::opponents::expert;

// Changes to try that are no value in the game's tables. Every default leaves the rules as
// they are. Those that the simulated person also plans with are in expert::Rules.
struct Experiment : game::opponents::expert::Rules {
  double adDecay{}; // share of the distance to 50 that every ad strength loses each quarter
  int lifeCap{255}; // Life Sciences bonus stops at this ad strength
  double debtScore{}; // score points lost for each 100.0 of loans at the end
  bool rotate{}; // another player moves first in every quarter
  // Below this demand index a falling technology turns upward again, as the original's brake
  // turns a rising one downward above 1100.8.
  double marketFloor{};
  // The chance per quarter that the upkeep of a module type falls, and the same for its price, as
  // each rises today with 5 %. Neither falls below `fallLeast` times its value at New Game.
  double fallChance{};
  double fallLeast{};
  // The upkeep and the price of each module type at New Game, for `fallLeast`.
  std::array<std::pair<std::uint32_t, std::uint32_t>, kModules> firstPrices{};
};

// One change of a value: "module.shuttleport.cost" "90.0", "technology.7.spread" "100",
// "mission.cash" "300.0", "rule.ad_decay" "0.1". Names are the game's, letters and digits
// only, or their beginning, or the number. Throws std::invalid_argument for a key or value it does
// not know.
using Change = std::pair<std::string, std::string>;
void applyChange(state::GameState &state, Experiment &experiment, const Change &change);

struct GameSetup {
  std::size_t mission{};
  std::array<game::PlayerKind, kPlayers> kinds{};
  game::RuleFlags flags{};
  bool ownSpread{true}; // as the New Game form offers it
  std::uint16_t portSeed{}; // used with the original generator only
};

// The New Game of game/Setup.cpp with a random source of the caller's choice. `changes` are
// made before anything is drawn.
[[nodiscard]] state::GameState newGame(
    const GameSetup &setup,
    const std::vector<Change> &changes,
    Experiment &experiment,
    model::RandomSource *rng); // null: the state's own generator, as in the game

// Changes of the computer players to try; the game has none of them. The text form is
// "computer+loans+last=4+plan+shuttles".
struct ComputerTweaks {
  bool loans{}; // takes every loan the bank allows
  int researchLast{-1}; // all modules sell, and research in the last n quarters; -1: as today
  bool plan{}; // builds the station plan that returns most, not a random one
  bool shuttles{}; // places no more than the shuttles would bring for one more person
};
[[nodiscard]] ComputerTweaks parseComputer(const std::string &text);
using Computers = std::array<ComputerTweaks, kPlayers>;

// Next Quarter without the end-of-mission test: the computer players, the settlement and the
// topic of the quarter end. `lastQuarter` is the number of the last quarter of the game.
void nextQuarter(
    state::GameState &state,
    const Experiment &experiment,
    model::RandomSource &rng,
    const Computers &computers = {},
    unsigned lastQuarter = 0);

} // namespace eos::balance
