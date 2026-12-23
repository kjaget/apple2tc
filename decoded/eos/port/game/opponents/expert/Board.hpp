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
// Whether a Propulsion Unit stands on the station.
[[nodiscard]] bool hasDrive(const model::Station &station) noexcept;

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
  // Call at the start of a turn: the module prices may have changed.
  void startTurn();

  // --- Shuttles ---
  // With Shuttles on a module is placed or delivered from what the shuttles brought this quarter
  // (Player::ready_stock). On a board that loads, what is missing there is first loaded onto the
  // flights of the board's quarter and paid. So a player plans its loads: it plays a coming turn
  // on a copy of the game, on such a board, and then loads what that turn loaded.
  [[nodiscard]] bool shuttles() const noexcept {
    return state_.play.shuttles;
  }
  void setLoading(bool loading) noexcept {
    loading_ = loading;
  }
  [[nodiscard]] bool loading() const noexcept {
    return loading_;
  }
  // The first look at the schedule in a quarter, which adds flights.
  void openShuttles(std::size_t player);
  // On a copy of the game: what the player has on the flights of the board's quarter has arrived.
  void unloadShuttles(std::size_t player);
  // Whether the modules can be placed together: there is money for them, and with Shuttles they
  // are in stock or, on a board that loads, there is room for the rest.
  [[nodiscard]] bool canProvide(std::size_t player, const std::vector<std::size_t> &modules) const;
  // The same, and loads what is missing; does nothing when it returns false.
  bool provide(std::size_t player, const std::vector<std::size_t> &modules);
  // Loads the module onto the flight, by its index in state().vehicles.
  bool load(std::size_t player, std::size_t flight, std::size_t module);
  // The player's free tons on the flights of the board's quarter that have room for so heavy a
  // module.
  [[nodiscard]] int freeTons(std::size_t player, int mass = 1) const;
  // The player fills at most this share of its space on the flights of the board's quarter,
  // rounded up to a ton (Policy::cargo).
  void setCargoShare(double share) noexcept {
    cargoShare_ = share;
  }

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
  bool bank(std::size_t player, game::finance::BankOperation operation, std::uint32_t ticks);
  bool launchProbe(std::size_t player, std::size_t planet, std::size_t body);

private:
  struct Berth {
    std::size_t flight{};
    std::size_t module{};
  };
  // What the player may still load onto the flights of the board's quarter (setCargoShare).
  [[nodiscard]] int tonsLeft(std::size_t player) const;
  // Where the modules that are missing in stock could be loaded; none when that is not possible.
  [[nodiscard]] std::optional<std::vector<Berth>> berthsFor(
      std::size_t player,
      const std::vector<std::size_t> &modules) const;
  void record(game::Command command) {
    if (log_ != nullptr)
      log_->push_back(std::move(command));
  }

  state::GameState &state_;
  const Rules &rules_;
  std::vector<game::Command> *log_;
  AdStrengths strengths_;
  game::construction::ModuleCatalogue catalogue_{};
  bool loading_{};
  double cargoShare_{1};
};

} // namespace eos::game::opponents::expert
