#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "../state/State.hpp"
#include "construction/Construction.hpp"
#include "finance/Finance.hpp"
#include "opponents/Opponents.hpp"

namespace eos::game {

enum class Phase {
  kTitle,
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

using opponents::ComputerLevel;
using state::MissionDifficulty;

struct PlayerSetup {
  std::string name;
  PlayerKind kind{PlayerKind::kHuman};
  PlayerColor color{PlayerColor::kAmber};
  // Of a computer player; ignored for a person or an empty slot.
  ComputerLevel level{ComputerLevel::kNovice};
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
  // The port seed of the game's random generator (rng.md 5).
  std::uint16_t seed{};
  // Technology growth option (P12 T22): each technology's growth factor is drawn from its own
  // spread. False is the original's rule (turn.md 4.3 step 5). The New Game form ticks it by
  // default; a plain SetupGame does not, so a caller that wants it sets it.
  bool ownTechnologySpread{};
  // "Rebalanced" option (P14): new module values and rules (state/Rebalanced.hpp), and a later
  // end of Mars Rescue (state/Difficulty.hpp). Ticked by default in the New Game form, not here.
  bool rebalanced{};
  // Difficulty of the mission (state/Difficulty.hpp).
  MissionDifficulty difficulty{MissionDifficulty::kNormal};
};

// What every command and check returns. `allowed` false: `reason` is why, the text for the
// status line or the tooltip. `allowed` true: `reason` is empty or a note ("Placed; ...").
struct CommandCheck {
  bool allowed{true};
  std::string reason;
  [[nodiscard]] explicit operator bool() const noexcept {
    return allowed;
  }
};

// A refusal for which the port has no text of its own.
inline constexpr const char *kRefusedText = "The game refused this action.";
// A command's refusal outside the player's turn; the checks' tooltips say "Not your turn".
inline constexpr const char *kNotYourTurnStatus = "It is not your turn.";
inline constexpr const char *kCannotStartText = "The game cannot start with these players.";
// A place newStationLocationAllowed refuses (port text).
inline constexpr const char *kNewStationPlaceText = "New stations open in Low Earth orbit";

// The player commands. Game accepts one only in that player's turn; a refused command
// leaves the game unchanged. `station`, `recipient`, `module`, `technology`, `planet`,
// `body` and `flight` are indexes.

// Ops 41 and 47: places a module with its anchor at (row, column).
struct PlaceModule {
  std::size_t player{};
  std::size_t station{};
  std::size_t row{};
  std::size_t column{};
  std::size_t module{};
  construction::Rotation rotation{construction::Rotation::kZero};
  // The use to set right after placing (op 47 after op 41): kInactive, the original's
  // placed state, sets none; a refused activation leaves the module placed and Inactive.
  construction::UseState use{construction::UseState::kInactive};
  bool fromReadyStock{};
};

// Op 48: the new use of the module at `cell`, or of every module of its type.
struct ChangeUse {
  std::size_t player{};
  std::size_t station{};
  std::size_t cell{};
  construction::UseState use{construction::UseState::kInactive};
  bool allOfType{};
};

struct Bank {
  std::size_t player{};
  finance::BankOperation operation{finance::BankOperation::kDeposit};
  eos::model::Megacredits amount{};
};

struct TradeCash {
  std::size_t player{};
  std::size_t recipient{};
  eos::model::Megacredits amount{};
};

struct TradeModule {
  std::size_t player{};
  std::size_t recipient{};
  std::size_t module{};
};

struct TradeTechnology {
  std::size_t player{};
  std::size_t recipient{};
  std::size_t technology{};
};

struct LaunchProbe {
  std::size_t player{};
  std::size_t planet{};
  std::size_t body{};
};

// `flight` is the index in state.vehicles.
struct LoadShuttle {
  std::size_t player{};
  std::size_t flight{};
  std::size_t module{};
};

struct SetCharge {
  std::size_t player{};
  std::size_t module{};
  bool increase{};
  eos::model::Megacredits amount{};
};

// goal 0 Enhancements, 1 Breakthroughs.
struct SetResearchGoal {
  std::size_t player{};
  std::size_t module{};
  std::uint8_t goal{};
};

// `standIns`: bit p for a person whose turn a computer plays after the moves made so far
// (opponents::playStandIn). The computer's memory of that player is kept while the bit is set each
// quarter. Deliberate difference (user decision, 2026-12-24): only in a Rebalanced game; in any
// other game the bits do nothing.
struct NextQuarter {
  std::uint8_t standIns{};
};

// Opens a new station of the player in the next free slot, at planet and body.
// Takes the 250.0 licence and one permit. Fails with the game unchanged unless
// it is the player's turn, loans are 0, cash covers the licence, a permit is
// left, a slot is free and the class may open at the place. classCode is 0 for Free Form
// (built from modules; newStationLocationAllowed(planet, body)) or an advanced class, which
// may open at any place: this is the original's new station, New Class and Planet in one
// step (R1-R3 of stations-advanced.md).
struct NewStation {
  std::size_t player{};
  std::size_t planet{};
  std::size_t body{};
  std::uint8_t classCode{};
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

// Op 65 with argument 0 (activities.md R7): the player opens the Shuttles screen. The first
// time in a quarter makes flights. The number of flights and the random stream depend on who
// opens the Shuttles screen and when, so a comparison of two games with the same seed is valid
// only if the same players open the tab at the same points of the same quarters.
struct OpenShuttles {
  std::size_t player{};
};

// Op 68 (activities.md R10, inferred): buys an ad of the kind (0-6) for the
// activity (0-15). Fails with the game unchanged when Ads is off, it is not the
// player's turn, the kind or activity is out of range or cash is below the price.
struct Advertise {
  std::size_t player{};
  std::size_t activity{};
  std::size_t kind{};
};

// Op 35 (stations-advanced.md R2, R6): sets the class of one of the player's stations to
// the class code of an entry the class list offers (Free Form 0, Class 2 0x20, one bit
// class 0x21 0x22 0x24 0x28 0x30, Cargoliner 7, Hospital 8, Dry Dock 9, Settlement 0x0A,
// Catcher 0x0B, Materials Plant 0x0C, Fabrication Plant 0x0D, Colony 0x0E, Explorer 0x0F,
// Fuel Depot 0x13, Ore Mine 0x14). A class below 0x20 other than 7 also sets the place
// from the $AE16 table. Choosing the current class is accepted and changes nothing.
// The modules decide the class of a modular station: a choice of 0x20 or more is set by
// recomputeStationClass at once, as the original's next redraw does (S4 d).
// Fails with the game unchanged when the entry is not offered or it is not the player's turn.
struct ChooseClass {
  std::size_t player{};
  std::size_t station{};
  std::uint8_t classCode{};
};

// Op 49 (stations-advanced.md R5 b, construction.md R7): delivers one module (27-37) to a
// station of the player. The module is bought from ready stock or cash as for placing.
// `station` is the station you are in; the target is that station when it takes the module
// and has room, else the first station of the player (slot order) at the same planet and
// body that does. Fails with the game unchanged when none takes it or the payment fails.
struct Deliver {
  std::size_t player{};
  std::size_t station{};
  std::size_t module{};
  bool fromReadyStock{};
};

// Op 49 from a grid cell (stations-advanced.md R5 a; `$E17A-$E28D`): the cargo module
// (27-37) at `cell` of the player's station goes to the first station of the player at the
// same planet and body whose class takes it, that is not complete and has room. Nothing is
// paid: the module was bought when it was placed, and it leaves the grid. `allOfType` (key
// G) delivers every module of its type, as many as there is room for; the reason of the
// accepted command says how many went. Fails with the game unchanged when none can go.
struct DeliverPlaced {
  std::size_t player{};
  std::size_t station{};
  std::size_t cell{};
  bool allOfType{};
};

// The Tools item "Planet" (op 43 -> 36 -> 4A; stations-advanced.md R3): moves an incomplete
// advanced station that has delivered nothing to another place at once. `location` is the
// body of the destination (the planet's location slot, 0 = the world itself); `planet` is
// the destination world, kSamePlanet meaning the station's own.
struct MoveStation {
  static constexpr std::uint8_t kSamePlanet = 0xFF;
  std::size_t player{};
  std::size_t station{};
  std::uint8_t location{};
  std::uint8_t planet{kSamePlanet};
};

// Renames one of the player's stations (the name is the pstr at the start of the station
// record, kb/vars.tsv F460 station_name). `name` is 1 to Station::kNameMax characters, each
// printable ASCII ($20-$7E), and not all spaces. Fails with the game unchanged otherwise.
struct RenameStation {
  std::size_t player{};
  std::size_t station{};
  std::string name;
};

// Op 4A for a Cargoliner (class 7) at rest, or a complete Jupiter Explorer (stations-
// advanced.md R7): pays the fuel (Cargoliner only), sets the place to the destination and
// the quarters to arrival. Fails with the game unchanged when the fuel is short ("Trapped
// in Gravity Well"), the station is in flight or the destination does not exist.
struct LaunchCargoliner {
  std::size_t player{};
  std::size_t station{};
  std::size_t planet{};
  std::size_t body{};
};

// The one place that decides where a new Free Form station may open. Only Earth (2) /
// Low Earth (0) until a rule for others is evidenced (stations-advanced.md S1).
[[nodiscard]] bool newStationLocationAllowed(std::size_t planet, std::size_t body) noexcept;

// $AE16[item] (stations-advanced.md S2): the body near Earth a class starts at; empty for
// the classes that leave the place alone.
[[nodiscard]] std::optional<std::uint8_t> classBody(std::uint8_t code);

// The mission load's re-roll of the planets' location entries, run when mission flag
// bit 11 is set (only Search Life); it draws nothing otherwise. Evidence:
// kb/notes/mission-points.md section 6 ($EE06, observed on a replay of eos_menu_6).
void rerollLocationEntries(eos::state::GameState &state);

// An empty station record in slot `slot` of the player: id 32 player + slot,
// owner, planet, location (body) and start quarter; every module cell empty.
[[nodiscard]] eos::model::Station makeStationRecord(
    std::size_t player,
    std::size_t slot,
    std::uint8_t planet,
    std::uint8_t body,
    std::uint8_t quarter);

// "E 102" style label of a station record, for status lines: its name, else "E " and 100 +
// the station's slot (id % 32). The original prints "E 100" for the first station
// (kb/notes/vars.md, station_name $F460, hypothesis); the number is a hypothesis.
[[nodiscard]] std::string stationLabel(
    const eos::state::GameState &state,
    std::size_t stationIndex);

// True when the station's edge row or column in the direction holds no module.
[[nodiscard]] bool stationCanShift(
    const eos::model::Station &station,
    ShiftStation::Direction direction);

class Game {
 public:
  Game();

  [[nodiscard]] Phase phase() const noexcept { return phase_; }
  [[nodiscard]] std::size_t mission() const noexcept {
    return state_.play.mission;
  }
  [[nodiscard]] std::uint16_t rngSeed() const noexcept {
    return state_.play.seed;
  }
  [[nodiscard]] std::uint8_t winnerBits() const noexcept {
    return state_.play.winners;
  }
  // Name, kind and colour of the four slots, built from the state.
  [[nodiscard]] std::array<PlayerSetup, 4> playerSetups() const;
  [[nodiscard]] const eos::state::GameState &state() const noexcept {
    return state_;
  }

  [[nodiscard]] CommandCheck setupGame(const SetupGame &command);
  [[nodiscard]] CommandCheck placeModule(const PlaceModule &command);
  [[nodiscard]] CommandCheck changeUse(const ChangeUse &command);
  [[nodiscard]] CommandCheck bank(const Bank &command);
  [[nodiscard]] CommandCheck tradeCash(const TradeCash &command);
  [[nodiscard]] CommandCheck tradeModule(const TradeModule &command);
  [[nodiscard]] CommandCheck tradeTechnology(const TradeTechnology &command);
  [[nodiscard]] CommandCheck launchProbe(const LaunchProbe &command);
  [[nodiscard]] CommandCheck loadShuttle(const LoadShuttle &command);
  [[nodiscard]] CommandCheck setCharge(const SetCharge &command);
  [[nodiscard]] CommandCheck setResearchGoal(const SetResearchGoal &command);
  [[nodiscard]] CommandCheck nextQuarter(const NextQuarter &command = {});
  // After the end of the mission the turn goes on, as after the original's "Leave WhoWin"
  // (scenes-start.md section 2, 61: `3A 00`). Its result comes once: later quarters end as any
  // other (state::playedOn). False when the mission has not ended.
  [[nodiscard]] bool playOn();
  [[nodiscard]] CommandCheck newStation(const NewStation &command);
  [[nodiscard]] CommandCheck shiftStation(const ShiftStation &command);
  [[nodiscard]] CommandCheck advertise(const Advertise &command);
  [[nodiscard]] CommandCheck openShuttles(const OpenShuttles &command);
  [[nodiscard]] CommandCheck chooseClass(const ChooseClass &command);
  [[nodiscard]] CommandCheck deliver(const Deliver &command);
  [[nodiscard]] CommandCheck deliverPlaced(const DeliverPlaced &command);
  [[nodiscard]] CommandCheck moveStation(const MoveStation &command);
  [[nodiscard]] CommandCheck renameStation(const RenameStation &command);
  [[nodiscard]] CommandCheck launchCargoliner(const LaunchCargoliner &command);

  // The fuel op 4A takes from a Cargoliner leaving its place, and the quarters to arrival a
  // launch to (planet, body) would set (R7: Jupiter Explorer halved); empty when the station
  // is not a Cargoliner or complete Explorer, or the place does not exist.
  [[nodiscard]] std::optional<std::uint8_t> launchFuelCost(std::size_t station) const;
  [[nodiscard]] std::optional<std::uint8_t>
  launchQuarters(std::size_t station, std::size_t planet, std::size_t body) const;

  // checkBank and checkTradeCash run the command on a copy of the game, so their reasons are
  // the command's: an amount that cannot be moved is named before the turn (checkBank).
  [[nodiscard]] CommandCheck checkBank(const Bank &command) const;
  [[nodiscard]] CommandCheck checkTradeCash(const TradeCash &command) const;
  // Whether the command would be accepted now, with the reason when not. Outside the
  // player's turn the reason is "Not your turn" (the commands say "It is not your turn.").
  [[nodiscard]] CommandCheck checkChooseClass(const ChooseClass &command) const;
  [[nodiscard]] CommandCheck checkDeliver(const Deliver &command) const;
  [[nodiscard]] CommandCheck checkDeliverPlaced(const DeliverPlaced &command) const;
  [[nodiscard]] CommandCheck checkMoveStation(const MoveStation &command) const;
  [[nodiscard]] CommandCheck checkRenameStation(const RenameStation &command) const;
  [[nodiscard]] CommandCheck checkLaunchCargoliner(const LaunchCargoliner &command) const;
  // checkNewStation tests the class and then the place last, so for an allowed class and
  // place it names what else blocks.
  [[nodiscard]] CommandCheck checkNewStation(const NewStation &command) const;
  [[nodiscard]] CommandCheck checkShiftStation(const ShiftStation &command) const;
  // Whether the use change would be accepted, with op 48's "Did not activate.." /
  // "Did not deactivate.." text when not (construction.md R4).
  [[nodiscard]] CommandCheck checkChangeUse(const ChangeUse &command) const;
  // Whether the placement would be accepted, with the reason when not. Its use is not
  // checked: a refused activation leaves the module placed and Inactive.
  [[nodiscard]] CommandCheck checkPlaceModule(const PlaceModule &command) const;

  // A player turn of a human player (the phase the original runs op 40, 6D, 68 in).
  [[nodiscard]] bool isPlayerTurn(std::size_t player) const noexcept;
  // The game at `state` with the player on turn as a person. An Expert computer player gives its
  // commands to such a copy (opponents::playComputerLevel): it can do what a person can, and
  // nothing else.
  [[nodiscard]] static Game turnOf(std::size_t player, eos::state::GameState state);
  // The lowest free slot (0-31) of the player, or empty when all 32 are used.
  [[nodiscard]] std::optional<std::size_t> nextFreeStationSlot(std::size_t player) const;
  // Station permits ($920C): the stored count (play.station_permits). Settlement
  // sets it to 1 + the player's TransBase stations; NewStation takes one.
  [[nodiscard]] std::size_t newStationPermits(std::size_t player) const;

  [[nodiscard]] RuleFlags ruleFlags() const noexcept {
    return {state_.play.shuttles, state_.play.sponsors, state_.play.ads};
  }

  [[nodiscard]] eos::state::SaveResult checkpoint() const;
  [[nodiscard]] eos::state::LoadResult restore(
      const eos::state::Blob &checkpoint);

private:
  // The steps every player command shares: it is the player's turn, `change` runs on a
  // copy of the state, and the copy is kept when `change` accepts and the result is valid.
  template <typename Change>
  [[nodiscard]] CommandCheck commit(std::size_t player, Change change) {
    if (!isPlayerTurn(player))
      return {false, kNotYourTurnStatus};
    auto candidate = state_;
    CommandCheck result = change(candidate);
    if (!result)
      return result;
    if (eos::state::validate(candidate) != eos::state::StateError::kNone)
      return {false, kRefusedText};
    state_ = std::move(candidate);
    return result;
  }
  [[nodiscard]] bool runInitialSettlement();
  [[nodiscard]] bool runSettlement();

  eos::state::GameState state_{};
  Phase phase_{Phase::kTitle};
};

}  // namespace eos::game
