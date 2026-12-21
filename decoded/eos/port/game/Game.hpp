#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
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
