#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "../state/State.hpp"
#include "construction/Construction.hpp"
#include "finance/Finance.hpp"

namespace eos::game {

enum class Phase {
  kTitle,
  kMissionChoice,
  kPlayerSetup,
  kPlayerTurn,
  kComputerTurn,
  kSettlement,
  kMissionEnd,
};

enum class PlayerKind : std::uint8_t {
  kHuman,
  kComputer,
  // An unused slot: player type 0 (subsystems.md 2.6), no turn, no computer
  // move, no settlement accounts, no score, no trade partner. No command
  // fills it later.
  kEmpty,
};

enum class PlayerColor : std::uint8_t {
  kAmber,
  kGreen,
  kViolet,
  kCyan,
};

struct PlayerSetup {
  std::string name;
  PlayerKind kind{PlayerKind::kHuman};
  PlayerColor color{PlayerColor::kAmber};
};

struct NewGame {
  std::size_t mission{};
  std::uint64_t rng_seed{};
  std::array<PlayerSetup, 4> players{};
};

// The three Goodies toggles that change rules: Shuttles ($16), Sponsors ($19)
// and Ads ($1A). Evidence: scenes-start.md section 33, turn.md 4.3 step 11.
struct RuleFlags {
  bool shuttles{};
  bool sponsors{};
  bool ads{};
};

// Start values of the flags for a mission, from the low byte of the mission
// record's flags_1a: bit 4 Shuttles, bit 1 Sponsors, bit 0 Ads (setup.md
// section 3 row 401A and section 4 R4, inferred). A mission index outside the
// records gives all three off.
[[nodiscard]] RuleFlags missionRuleDefaults(std::size_t mission);

// Title, mission, colours and players in one step. Fails with the game
// unchanged unless mission < 7, at least one player is Human and every
// non-empty slot has a valid name.
struct SetupGame {
  std::size_t mission{};
  std::array<PlayerSetup, 4> players{};
  bool shuttles{};
  bool sponsors{};
  bool ads{};
};

enum class TitleChoice { kNewGame, kOldGame };

struct ChooseTitle {
  TitleChoice choice{TitleChoice::kNewGame};
};

struct ChooseMission {
  std::size_t mission{};
};

struct ChooseColor {
  std::size_t player{};
  PlayerColor color{PlayerColor::kAmber};
};

struct ConfigurePlayer {
  std::size_t player{};
  PlayerSetup setup;
};

enum class LegalActionKind {
  kPlaceModule,
  kChangeModuleUse,
  kBank,
  kTradeCash,
  kTradeModule,
  kTradeTechnology,
  kLaunchProbe,
  kLoadMission,
  kSetCharge,
  kSetResearchGoal,
};

struct LegalAction {
  LegalActionKind kind{LegalActionKind::kPlaceModule};
  std::size_t player{};
  // Station index for construction, recipient for gifts, mission index for
  // loading, world for probes, or module/technology index for other actions.
  std::size_t subject{};
  // Anchor cell for use changes; body for probes.
  std::size_t target{};
  std::size_t module{};
  std::size_t row{};
  std::size_t column{};
  construction::Rotation rotation{construction::Rotation::kZero};
  construction::UseState use{construction::UseState::kInactive};
  finance::BankOperation bank_operation{finance::BankOperation::kDeposit};
  std::uint32_t amount_ticks{};
  std::uint8_t option{};
  bool flag{};
};

struct NextQuarter {};

// Opens a new station of the player in the next free slot, at planet and body.
// Takes the 250.0 licence and one permit. Fails with the game unchanged unless
// it is the player's turn, loans are 0, cash covers the licence, a permit is
// left, a slot is free and newStationLocationAllowed(planet, body).
struct NewStation {
  std::size_t player{};
  std::size_t planet{};
  std::size_t body{};
};

// Op 6D (construction.md R9): moves every cell of the station one step. Fails
// with the game unchanged when the edge row or column in that direction holds a
// module, when the station is not the player's, or outside the player's turn.
struct ShiftStation {
  enum class Direction { kUp, kDown, kLeft, kRight };
  std::size_t player{};
  std::size_t station{};
  Direction direction{Direction::kUp};
};

// Op 68 (activities.md R10, inferred): buys an ad of the kind (0-6) for the
// activity (0-15). Fails with the game unchanged when Ads is off, it is not the
// player's turn, the kind or activity is out of range or cash is below the price.
struct Advertise {
  std::size_t player{};
  std::size_t activity{};
  std::size_t kind{};
};

// The one place that decides where a new station may open. Only Earth (2) /
// Low Earth (0) until a rule for others is evidenced (stations-advanced.md S1).
[[nodiscard]] bool newStationLocationAllowed(std::size_t planet, std::size_t body) noexcept;

// An empty station record in slot `slot` of the player: id 32 player + slot,
// owner, planet, location (body) and start quarter; every module cell empty.
[[nodiscard]] eos::model::Station makeStationRecord(
    std::size_t player,
    std::size_t slot,
    std::uint8_t planet,
    std::uint8_t body,
    std::uint8_t quarter);

// True when the station's edge row or column in the direction holds no module.
[[nodiscard]] bool stationCanShift(
    const eos::model::Station &station,
    ShiftStation::Direction direction);

class Game {
 public:
  Game();

  [[nodiscard]] Phase phase() const noexcept { return phase_; }
  [[nodiscard]] std::size_t mission() const noexcept { return mission_; }
  [[nodiscard]] std::uint64_t rngSeed() const noexcept { return rng_seed_; }
  [[nodiscard]] std::uint8_t winnerBits() const noexcept {
    return state_.play.winners;
  }
  [[nodiscard]] const std::array<PlayerSetup, 4> &playerSetups() const noexcept {
    return players_;
  }
  [[nodiscard]] const eos::state::GameState &state() const noexcept {
    return state_;
  }

  [[nodiscard]] bool chooseTitle(const ChooseTitle &command);
  [[nodiscard]] bool chooseMission(const ChooseMission &command);
  [[nodiscard]] bool chooseColor(const ChooseColor &command);
  [[nodiscard]] bool configurePlayer(const ConfigurePlayer &command);
  [[nodiscard]] bool startNewGame(const NewGame &request);
  [[nodiscard]] bool setupGame(const SetupGame &command);
  [[nodiscard]] bool acceptAction(const LegalAction &action);
  [[nodiscard]] bool nextQuarter();
  [[nodiscard]] bool newStation(const NewStation &command);
  [[nodiscard]] bool shiftStation(const ShiftStation &command);
  [[nodiscard]] bool advertise(const Advertise &command);

  // A player turn of a human player (the phase the original runs op 40, 6D, 68 in).
  [[nodiscard]] bool isPlayerTurn(std::size_t player) const noexcept;
  // The lowest free slot (0-31) of the player, or empty when all 32 are used.
  [[nodiscard]] std::optional<std::size_t> nextFreeStationSlot(std::size_t player) const;
  // Station permits ($920C): 1 + stations of the player with the TransBase class
  // bit, minus stations the player opened this quarter. The original sets the
  // count at settlement; the port derives it from the records (no stored field).
  [[nodiscard]] std::size_t newStationPermits(std::size_t player) const;

  [[nodiscard]] RuleFlags ruleFlags() const noexcept {
    return {state_.play.shuttles, state_.play.sponsors, state_.play.ads};
  }

  [[nodiscard]] eos::state::SaveResult checkpoint() const;
  [[nodiscard]] eos::state::LoadResult restore(
      const eos::state::Blob &checkpoint);

 private:
  [[nodiscard]] bool completeSetup();
  [[nodiscard]] bool startWithFlags(const NewGame &request, const RuleFlags &flags);
  [[nodiscard]] bool applyAction(eos::state::GameState &state,
                                 const LegalAction &action) const;
  [[nodiscard]] bool runInitialSettlement();
  [[nodiscard]] bool runSettlement();

  eos::state::GameState state_{};
  Phase phase_{Phase::kTitle};
  std::size_t mission_{};
  std::uint64_t rng_seed_{};
  std::array<PlayerSetup, 4> players_{};
  std::array<bool, 4> configured_{};
};

}  // namespace eos::game
