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
#include "../model/RandomSource.hpp"
#include "../state/State.hpp"
#include "Layout.hpp"

namespace eos::balance {

inline constexpr std::size_t kPlayers = 4;
inline constexpr std::size_t kTechnologies = 16;
inline constexpr std::size_t kModules = 40;
inline constexpr std::size_t kFirstCommerce = 9;
inline constexpr std::size_t kLastCommerce = 26; // the types a player can switch to research
inline constexpr std::size_t kHospital = 27;
// The end of a technology's scale: its letter is one byte. One level more and the letter starts
// again at 0, below A, where the technology counts nothing and unlocks nothing.
inline constexpr int kLastLevel = (0xFF - 'A') * 100 + 99;

// A modern generator with one stream per draw label and quarter. A change that makes one
// rule draw more or fewer numbers leaves every other rule's luck as it was, so two runs with
// the same seed differ only by the change under test.
class StreamRandom final : public model::RandomSource {
public:
  explicit StreamRandom(std::uint64_t seed) : seed_(seed) {}
  void startQuarter(unsigned quarter);
  std::uint32_t next(std::uint32_t ceiling, const char *label) override;

private:
  struct Stream {
    std::uint64_t label{};
    std::uint64_t counter{};
  };
  std::uint64_t seed_{};
  std::uint64_t quarter_{};
  std::vector<Stream> streams_;
};

[[nodiscard]] std::uint64_t mix(std::uint64_t value) noexcept;

// Changes to try that are no value in the game's tables. Every default leaves the rules as
// they are.
struct Experiment {
  double adDecay{}; // share of the distance to 50 that every ad strength loses each quarter
  double adCost{1.0}; // factor on the price of an ad
  int adCap{255}; // the highest ad strength
  int lifeCap{255}; // Life Sciences bonus stops at this ad strength
  int triesCap{255}; // most Science Labs that add a research try
  int levelCap{}; // the highest technology level, 2599 = Z99; 0 = none
  double debtScore{}; // score points lost for each 100.0 of loans at the end
  bool rotate{}; // another player moves first in every quarter
  // The original's Shuttles rule, which the port does not have (FINDINGS.md 6.1): a player can
  // place only what a shuttle brought this quarter, and paid for it a quarter ahead. The number
  // is the cargo space as a multiple of the original's; 0 = no such rule.
  double shuttles{};
  // Below this demand index a falling technology turns upward again, as the original's brake
  // turns a rising one downward above 1100.8.
  double marketFloor{};
  // Each letter of the technology scale from `levelFree` on costs this share more points than the
  // letter before it. Below, a level costs one point as today: no module needs more than D00.
  double levelGrowth{};
  int levelFree{300};
  // The chance per quarter that the upkeep of a module type falls, and the same for its price, as
  // each rises today with 5 %. Neither falls below `fallLeast` times its value at New Game.
  double fallChance{};
  double fallLeast{};
  // The largest sum of the ad strengths of a module's technologies. 0: the original's, one byte
  // that starts again at 0 after 255.
  int adSum{};
  // All players move at the same time. 1: nobody sees what the others do in this quarter, so the
  // simulated players plan with the modules, charges and ad strengths of the last quarter end, and
  // the ads of all players are added up before the limits apply. 2: only the first of the two.
  int together{};
  // A module that looks for Enhancements has four chances for one, each as good as the chance for
  // a Breakthrough, instead of one of 80 %. So Science Labs help both goals alike.
  bool fairGoals{};
  // The upkeep and the price of each module type at New Game, for `fallLeast`.
  std::array<std::pair<std::uint32_t, std::uint32_t>, kModules> firstPrices{};
};

// What one more level costs in points at this level, and the level that `points` more reach.
[[nodiscard]] double levelCost(const Experiment &experiment, double level) noexcept;
[[nodiscard]] double climb(const Experiment &experiment, double level, double points) noexcept;
// Experiment::fairGoals: the Enhancements and Breakthroughs that a module looking for
// Enhancements finds per quarter, on average.
[[nodiscard]] std::pair<double, double> fairEnhancements(std::size_t tries) noexcept;
// Step 7 of the settlement with Experiment::adSum.
void usePercentStep(state::GameState &state, const Experiment &experiment);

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

// The player's level in the technology: 0 = A00, 150 = B50.
[[nodiscard]] int
technologyLevel(const state::GameState &state, std::size_t technology, std::size_t player);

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

// A planet and one of its bodies; by default Low Earth.
struct Place {
  std::uint8_t planet{game::constants::kNewStationPlanet};
  std::uint8_t body{game::constants::kNewStationBody};
  [[nodiscard]] bool operator==(const Place &other) const noexcept {
    return planet == other.planet && body == other.body;
  }
};
[[nodiscard]] Place placeOf(const model::Station &station) noexcept;
// Quarters a Cargoliner takes from one place to the other.
[[nodiscard]] std::uint8_t flightQuarters(const state::GameState &state, Place from, Place to);

inline constexpr std::uint8_t kCargolinerClass = 7;
inline constexpr std::uint8_t kDryDockClass = 9;
inline constexpr std::uint8_t kExplorerClass = 0x0F;
inline constexpr std::size_t kPropulsionUnit = 38;

// The ad strengths of all technologies and players at the start of a quarter.
using AdStrengths = std::array<std::array<std::uint8_t, kPlayers>, kTechnologies>;
[[nodiscard]] AdStrengths adStrengths(const state::GameState &state) noexcept;

// What a human player can do in a turn. Every call obeys the rules and does nothing when it
// returns false. With a log, the equivalent commands are written to it.
class Board {
public:
  Board(state::GameState &state, const Experiment &experiment, std::vector<game::Command> *log)
      : state_(state), experiment_(experiment), log_(log), strengths_(adStrengths(state)) {}

  [[nodiscard]] const state::GameState &state() const noexcept {
    return state_;
  }
  [[nodiscard]] const Experiment &experiment() const noexcept {
    return experiment_;
  }
  // As they were when the board was made, at the start of the quarter.
  [[nodiscard]] const AdStrengths &strengthsAtStart() const noexcept {
    return strengths_;
  }
  // What shuttles bring for one player in one quarter. The player chooses the modules when it
  // places them, not when it loads them, so this is a little kinder than the rule.
  struct Cargo {
    int tons{};
    std::uint32_t money{}; // ticks there were to pay for it
  };
  // Call at the start of a turn: the module prices may have changed. With Experiment::shuttles
  // the turn cannot place more than `cargo`.
  void startTurn(Cargo cargo);
  // What of it is left, and whether so much more can be placed; without shuttles, always.
  [[nodiscard]] const Cargo &cargo() const noexcept {
    return cargo_;
  }
  [[nodiscard]] bool carries(int tons, std::uint32_t price) const noexcept {
    return experiment_.shuttles == 0 || (tons <= cargo_.tons && price <= cargo_.money);
  }
  // A look at the shuttle schedule, once per player and quarter, makes new flights: their free
  // tons by launch, 1, 2 and 3 quarters ahead.
  std::array<int, 3> scheduleShuttles();
  // Call after the last placement or use change of a turn: sets the station classes and the
  // module counts, as the game does after every command.
  void finishBuilding(std::size_t player);

  [[nodiscard]] bool technologyReached(std::size_t player, std::size_t module) const;
  bool place(
      std::size_t player,
      std::size_t station,
      std::size_t module,
      Layout::Spot spot,
      game::construction::UseState use);
  bool changeUse(
      std::size_t player,
      std::size_t station,
      std::size_t cell,
      game::construction::UseState use);
  // Opens a Free Form station in Low Earth, or an advanced class at any place; its index in
  // state().stations.
  std::optional<std::size_t>
  openStation(std::size_t player, std::uint8_t classCode = 0, Place place = {});
  // Buys a cargo module for the advanced station. As in the original, and unlike the port
  // today (FINDINGS.md), it needs the module's technology and a station in Low Earth.
  bool deliver(std::size_t player, std::size_t station, std::size_t module);
  // Hands all cargo modules of the type at `cell` to the player's stations at the same place;
  // how many they took.
  std::size_t unload(std::size_t player, std::size_t station, std::size_t cell);
  // Makes the station a Cargoliner, or a modular station again.
  bool setCargoliner(std::size_t player, std::size_t station, bool cargoliner);
  bool launch(std::size_t player, std::size_t station, Place place);
  void setCharge(std::size_t player, std::size_t module, std::uint32_t ticks);
  void setGoal(std::size_t player, std::size_t module, bool breakthroughs);
  [[nodiscard]] std::uint32_t adPrice(std::size_t kind) const;
  bool advertise(std::size_t player, std::size_t technology, std::size_t kind);
  // Applies the ads of all players at once; call it after the last turn of the quarter.
  void settleAds();
  bool bank(std::size_t player, game::finance::BankOperation operation, std::uint32_t ticks);
  bool launchProbe(std::size_t player, std::size_t planet, std::size_t body);

private:
  void unloadFrom(const model::ModuleDefinition &module) noexcept {
    if (experiment_.shuttles == 0)
      return;
    cargo_.tons -= module.mass;
    cargo_.money -= module.purchase_price.ticks();
  }
  void record(game::Command command) {
    if (log_ != nullptr)
      log_->push_back(std::move(command));
  }

  state::GameState &state_;
  const Experiment &experiment_;
  std::vector<game::Command> *log_;
  AdStrengths strengths_;
  // With Experiment::together: the points each player bought this quarter.
  std::array<std::array<int, kPlayers>, kTechnologies> ads_{};
  game::construction::ModuleCatalogue catalogue_{};
  Cargo cargo_;
};

} // namespace eos::balance
