#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../model/Random.hpp"
#include "../model/RecordTypes.hpp"

namespace eos::state {

enum class StateError {
  kNone,
  kInvalidMagic,
  kIncompatibleMajorVersion,
  kTruncated,
  kInvalidEncoding,
  kCountOutOfBounds,
  kInvalidPrerequisite,
  kInvalidPlayerReference,
  kDuplicateId,
};

// The rules added on purpose that a game plays with (deliberate differences, user decision,
// 2026-12-23). Every default is the original's rule. A rule reads its field, not
// PlayMetadata::rebalanced.
struct BalanceRules {
  bool equalGoals{}; // Enhancements are found as often as Breakthroughs
  std::uint8_t levelGrowth{}; // percent that each letter from D on is harder than the one before
  std::uint16_t lastLevel{}; // the highest technology level, 2599 = Z 99; 0: no end
  std::uint8_t fallChance{}; // percent per quarter that upkeep or price falls
  std::uint8_t leastCost{}; // the least percent of the value at New Game that it falls to
  bool wideAdSum{}; // the ad strengths of a module's technologies add up without overflow
  bool sameTime{}; // all players move at the same time
  bool oneTechnologyGift{}; // a player receives one technology a quarter, the most helpful one
  std::uint16_t giftLevelCap{}; // highest level a gift raises to, 300 = D 00; 0: no cap
};

// Difficulty of the mission (Difficulty.hpp).
enum class MissionDifficulty : std::uint8_t { kEasy, kNormal, kHard };

// With BalanceRules::sameTime: a gift of this quarter, taken from the giver at once and given to
// the recipient after the settlement (deliberate difference, user decision, 2026-12-23).
struct Gift {
  enum class Kind : std::uint8_t { kCash, kModule, kTechnology };
  std::uint8_t giver{};
  std::uint8_t recipient{};
  Kind kind{Kind::kCash};
  std::uint8_t item{}; // module type or technology; 0 for cash
  eos::model::Megacredits amount{}; // cash
  std::uint8_t letter{}; // the giver's technology level at the time of the gift
  std::uint8_t progress{};
};

// A gift of the last quarter end and whether it arrived. A technology that did not arrive helped
// less than another one, or not at all.
struct GiftResult : Gift {
  bool arrived{};
};

struct GameState {
  // What an Expert computer player keeps from turn to turn (game/opponents/expert/Strategist.hpp:
  // Habit and Strategist::Memory); the rest it finds in the state. The numbers are in
  // millionths, and every turn starts from them, so a loaded game goes on as the saved one.
  struct ExpertMemory {
    static constexpr std::uint32_t kOne = 1000000;
    std::uint16_t habits{}; // bit n: expert::Habit n; drawn at New Game
    std::uint32_t deadline{}; // number of the quarter of the earliest win expected; 0: none yet
    std::uint32_t expected{}; // quarters to the win, by the estimate of its last turn
    std::uint32_t reinvested{kOne}; // share of its money that found a use in its last turn
    std::uint8_t opening{}; // how many of the modules that a habit buys first it has bought
    std::uint16_t failed_turns{}; // turns it could not play, which were played as Skilled
  };

  // Version 0 denotes a state without playable-session metadata.
  struct PlayMetadata {
    std::uint8_t version{};
    std::uint8_t mission{};
    std::uint16_t seed{};
    std::array<std::uint8_t, 4> kinds{};
    std::array<std::uint8_t, 4> colors{};
    // Level of each computer player (game::ComputerLevel: 0 Novice, 1 Average, 2 Skilled,
    // 3 Advanced, 4 Expert); 0 for a person or an empty slot.
    std::array<std::uint8_t, 4> levels{};
    // Used by a computer whose turn is the Expert's: at levels 3 and 4, and at levels 1 and 2 in
    // the missions with a goal.
    std::array<ExpertMemory, 4> experts{};
    std::uint8_t ended{};
    std::uint8_t winners{};
    // Rule flags: Shuttles ($16), Sponsors ($19), Ads ($1A). Evidence:
    // kb/notes/scenes-start.md section 33, kb/notes/turn.md 4.3 step 11
    // (observed for the names, inferred for the variables). Set by
    // game::SetupGame.
    bool shuttles{true};
    bool sponsors{true};
    bool ads{true};
    // Technology growth option (P12 T22): op 55 draws from the redrawn technology's own
    // spread. False is the original's rule. Evidence: kb/notes/turn.md 4.3 step 5.
    bool own_technology_spread{};
    // "Rebalanced" option (P14): the values of state/Rebalanced.cpp replace the record's.
    bool rebalanced{};
    // The rules that option switches on. Not saved: applyRebalanced sets them again on load.
    BalanceRules rules{};
    // Difficulty of the mission (deliberate difference, user decision, 2026-12-23).
    MissionDifficulty difficulty{MissionDifficulty::kNormal};
    // Station permits ($920C[player]) a player may still spend on new stations.
    // Evidence: kb/notes/turn.md 4.3 steps 1-2 (settlement sets 1, +1 per bit-3
    // station of class >= $20), kb/notes/construction.md R1 (a new station
    // decrements it; 0 refuses), inferred. Saved from major 4.
    std::array<std::uint8_t, 4> station_permits{1, 1, 1, 1};
    // $6F: the number below 90 added to every drawn technology growth factor. Drawn at
    // New Game and redrawn by settlement step 5. Evidence: kb/notes/setup.md R1 step 6,
    // kb/notes/turn.md 4.3 step 5, kb/vars.tsv 006F (inferred).
    std::uint8_t growth_random{};
  };

  eos::model::Mission mission;
  std::array<eos::model::Planet, 9> planets;
  std::array<eos::model::ModuleDefinition, 40> module_definitions;
  std::array<eos::model::Technology, 16> technologies;
  std::array<eos::model::VehicleDefinition, 32> vehicle_definitions;
  std::array<eos::model::Player, 4> players;
  std::vector<eos::model::Station> stations;
  std::vector<eos::model::VehicleState> vehicles;
  std::vector<eos::model::Probe> probes;
  std::vector<eos::model::NewsItem> news;
  std::vector<Gift> gifts; // sorted by giver, one giver's in the order made
  std::vector<GiftResult> gift_results; // of the last quarter end, in the order of gifts
  std::int32_t score{};
  std::uint8_t quarter{};
  eos::model::Random random;
  PlayMetadata play;
};

// Whether the mission has ended and is being played on (game::Game::playOn): its time limit is
// over or, without one, somebody has reached the goal.
[[nodiscard]] inline bool playedOn(const GameState &state) noexcept {
  const unsigned limit = state.mission.quarter_limit;
  return state.play.ended == 0 && (limit != 0 ? state.quarter > limit : state.play.winners != 0);
}

[[nodiscard]] StateError validate(const GameState &state) noexcept;
[[nodiscard]] GameState game_state_from_record(std::size_t mission_index);

using Blob = std::vector<std::uint8_t>;
struct SaveResult {
  Blob blob;
  StateError error{StateError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == StateError::kNone;
  }
};
struct LoadResult {
  StateError error{StateError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == StateError::kNone;
  }
};

[[nodiscard]] SaveResult save(const GameState &state);
[[nodiscard]] LoadResult load(GameState &state, const Blob &blob);

}  // namespace eos::state
