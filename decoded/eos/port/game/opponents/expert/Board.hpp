#pragma once

// The Expert computer player's hands: the moves of a turn on a game state, each with the
// commands a person would give. In the balance tool it is the window onto a whole game.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "../../../state/State.hpp"
#include "../../Controller.hpp"
#include "../../GameConstants.hpp"
#include "../../construction/Construction.hpp"
#include "../../finance/Finance.hpp"
#include "Layout.hpp"
#include "Rules.hpp"

namespace eos::game::opponents::expert {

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

// What a human player can do in a turn; the Expert computer player plays through it. Every call
// obeys the rules and does nothing when it returns false. With a log, the equivalent commands are
// written to it.
class Board {
public:
  Board(state::GameState &state, const Rules &rules, std::vector<game::Command> *log)
      : state_(state), rules_(rules), log_(log), strengths_(adStrengths(state)) {}

  [[nodiscard]] const state::GameState &state() const noexcept {
    return state_;
  }
  [[nodiscard]] const Rules &rules() const noexcept {
    return rules_;
  }
  // As they were when the board was made: in the balance tool at the start of the quarter, in
  // the game at the start of the player's turn.
  [[nodiscard]] const AdStrengths &strengthsAtStart() const noexcept {
    return strengths_;
  }
  // What shuttles bring for one player in one quarter. The player chooses the modules when it
  // places them, not when it loads them, so this is a little kinder than the rule.
  struct Cargo {
    int tons{};
    std::uint32_t money{}; // ticks there were to pay for it
  };
  // Call at the start of a turn: the module prices may have changed. With Rules::shuttles
  // the turn cannot place more than `cargo`.
  void startTurn(Cargo cargo);
  // What of it is left, and whether so much more can be placed; without shuttles, always.
  [[nodiscard]] const Cargo &cargo() const noexcept {
    return cargo_;
  }
  [[nodiscard]] bool carries(int tons, std::uint32_t price) const noexcept {
    return rules_.shuttles == 0 || (tons <= cargo_.tons && price <= cargo_.money);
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
  // today (balance/FINDINGS.md), it needs the module's technology and a station in Low Earth.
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
    if (rules_.shuttles == 0)
      return;
    cargo_.tons -= module.mass;
    cargo_.money -= module.purchase_price.ticks();
  }
  void record(game::Command command) {
    if (log_ != nullptr)
      log_->push_back(std::move(command));
  }

  state::GameState &state_;
  const Rules &rules_;
  std::vector<game::Command> *log_;
  AdStrengths strengths_;
  // With Rules::together: the points each player bought this quarter.
  std::array<std::array<int, kPlayers>, kTechnologies> ads_{};
  game::construction::ModuleCatalogue catalogue_{};
  Cargo cargo_;
};

} // namespace eos::game::opponents::expert
