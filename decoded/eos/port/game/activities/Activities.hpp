#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../model/RecordTypes.hpp"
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
};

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
  [[nodiscard]] ProbeLaunchResult launch_probe(
      std::vector<eos::model::Probe> &probes,
      finance::BankAccount account,
      std::uint8_t player,
      std::uint8_t world,
      std::uint8_t body,
      std::uint8_t eta) const;

  // Loads `mass` tons into free cargo slots of the flight: the module in the first, a
  // continuation ($28) in each further one.
  [[nodiscard]] LoadMissionResult load_mission(
      eos::model::VehicleState &flight,
      finance::BankAccount account,
      const LoadMissionCommand &command) const noexcept;
};

}  // namespace eos::game::activities
