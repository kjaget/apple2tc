#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../model/RecordTypes.hpp"
#include "../../state/State.hpp"
#include "../GameConstants.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::activities {

inline constexpr std::size_t kProbeCapacity = constants::kProbeCapacity;
inline constexpr std::size_t kMissionCapacity = constants::kFlightCapacity;
inline constexpr std::uint8_t kFreeRecord = constants::kFreeRecord;
inline constexpr std::uint32_t kProbePriceTicks = constants::kProbePriceTicks;

enum class ActivityError {
  kNone,
  kNoFreeRecord,
  kInsufficientCash,
  kInvalidGoal,
  kInsufficientCargo,
  kModuleUnavailable,
  kInvalidMission,
  kBadRecord, // a probe record with an id or owner that no probe can have
};

struct ProbeLaunchResult {
  finance::BankAccount account;
  std::size_t probe_index{}; // the id of the new probe
  ActivityError error{ActivityError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ActivityError::kNone;
  }
};

struct LoadMissionCommand {
  std::uint8_t cargo_slots{}; // of the flight's vehicle definition
  std::uint8_t module{};
  std::uint8_t mass{1};
  std::uint8_t player{};
  eos::model::Megacredits cost{};
  std::uint16_t stock{0};
  bool own_space{}; // BalanceRules::sameTime: the load goes to VehicleState::loads
  std::size_t free_tons{}; // with own_space: the player's, by freeTons
};

// The tons the player can still load on the flight: the slots that no one has taken. With
// BalanceRules::sameTime the slots that no outside user took, less the player's own loads.
[[nodiscard]] std::size_t freeTons(
    const eos::state::GameState &state,
    const eos::model::VehicleState &flight,
    std::size_t player) noexcept;

// The modules of the player on the flight, one entry for each.
[[nodiscard]] std::vector<std::uint8_t> cargoOf(
    const eos::model::VehicleState &flight,
    std::size_t player);

// The command that loads the module onto the flight for the player; flight and module are ones
// that the state has.
[[nodiscard]] LoadMissionCommand missionLoad(
    const eos::state::GameState &state,
    const eos::model::VehicleState &flight,
    std::size_t player,
    std::size_t module) noexcept;

struct LoadMissionResult {
  finance::BankAccount account;
  std::uint16_t stock{};
  ActivityError error{ActivityError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ActivityError::kNone;
  }
};

class ActivityService {
 public:
  [[nodiscard]] eos::model::Megacredits change_charge(
      eos::model::Megacredits current, bool increase,
      std::uint32_t step_ticks) const noexcept;

  [[nodiscard]] ActivityError set_research_goal(
      std::uint8_t &goal, std::uint8_t selection) const noexcept;

  // A probe record is free when no record has its id; the new probe takes the lowest free
  // one. `probes` is unchanged on a refusal.
  // With ownRange (BalanceRules::sameTime; deliberate difference, user decision, 2026-12-23)
  // each player has the kProbeCapacity ids from kProbeCapacity * player, and the list is kept
  // sorted by id.
  [[nodiscard]] ProbeLaunchResult launch_probe(
      std::vector<eos::model::Probe> &probes,
      finance::BankAccount account,
      std::uint8_t player,
      std::uint8_t world,
      std::uint8_t body,
      std::uint8_t eta,
      bool ownRange = false) const;

  // Loads `mass` tons into free cargo slots of the flight: the module in the first, a
  // continuation ($28) in each further one. With own_space it notes the load instead.
  [[nodiscard]] LoadMissionResult load_mission(
      eos::model::VehicleState &flight,
      finance::BankAccount account,
      const LoadMissionCommand &command) const noexcept;
};

}  // namespace eos::game::activities
