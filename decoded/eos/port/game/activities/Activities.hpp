#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../GameConstants.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::activities {

inline constexpr std::size_t kProbeCapacity = constants::kProbeCapacity;
inline constexpr std::size_t kMissionCapacity = 128; // unexplained: GAM-24
inline constexpr std::uint8_t kFreeRecord = constants::kFreeRecord;
inline constexpr std::uint32_t kProbePriceTicks = constants::kProbePriceTicks;
inline constexpr std::size_t kCargoSlots = 8;

enum class ActivityError {
  kNone,
  kNoFreeRecord,
  kInsufficientCash,
  kInvalidGoal,
  kInsufficientCargo,
  kModuleUnavailable,
  kInvalidMission,
};

struct Probe {
  std::uint8_t owner{kFreeRecord};
  std::uint8_t quarters_left{};
  std::uint8_t world{};
  std::uint8_t body{};
};

struct ProbeLaunchResult {
  finance::BankAccount account;
  std::size_t probe_index{};
  ActivityError error{ActivityError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ActivityError::kNone;
  }
};

struct ShuttleMission {
  std::uint8_t shuttle_type{};
  std::uint8_t flight_number{};
  std::uint8_t launch_quarter{};
  std::array<std::uint8_t, kCargoSlots> cargo{};
  std::array<std::uint8_t, kCargoSlots> cargo_owner{};
  std::uint8_t owner{};
  std::uint16_t cargo_slots{};
  bool occupied{};
};

struct LoadMissionCommand {
  std::size_t mission{};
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

struct Delivery {
  std::size_t mission{};
  std::uint8_t player{};
  std::uint8_t module{};
  std::uint8_t amount{};
};

class ActivityService {
 public:
  [[nodiscard]] eos::model::Megacredits change_charge(
      eos::model::Megacredits current, bool increase,
      std::uint32_t step_ticks) const noexcept;

  [[nodiscard]] ActivityError set_research_goal(
      std::uint8_t &goal, std::uint8_t selection) const noexcept;

  [[nodiscard]] ProbeLaunchResult launch_probe(
      std::array<Probe, kProbeCapacity> &probes, finance::BankAccount account,
      std::uint8_t player, std::uint8_t world, std::uint8_t body,
      std::uint8_t eta) const noexcept;

  void purge_missions_before(
      std::array<ShuttleMission, kMissionCapacity> &missions,
      std::uint8_t quarter) const noexcept;

  [[nodiscard]] ActivityError construct_mission(
      ShuttleMission &mission, std::uint8_t shuttle_type,
      std::uint8_t flight_number, std::uint8_t launch_quarter,
      std::uint8_t owner, std::uint16_t cargo_slots) const noexcept;

  [[nodiscard]] LoadMissionResult load_mission(
      std::array<ShuttleMission, kMissionCapacity> &missions,
      finance::BankAccount account, const LoadMissionCommand &command) const
      noexcept;

  [[nodiscard]] std::vector<Delivery> deliver_and_remove(
      std::array<ShuttleMission, kMissionCapacity> &missions,
      std::uint8_t quarter) const;

  bool lose_mission(std::array<ShuttleMission, kMissionCapacity> &missions,
                    std::size_t index) const noexcept;
};

}  // namespace eos::game::activities
