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
      std::uint32_t step_ticks) const noexcept {
    if (increase) {
      const auto maximum = static_cast<std::uint32_t>(~std::uint32_t{0});
      const auto ticks = std::min(maximum - current.ticks(), step_ticks);
      return eos::model::Megacredits::from_ticks_unchecked(current.ticks() +
                                                           ticks);
    }
    return eos::model::Megacredits::from_ticks_unchecked(
        current.ticks() > step_ticks ? current.ticks() - step_ticks : 0);
  }

  [[nodiscard]] ActivityError set_research_goal(
      std::uint8_t &goal, std::uint8_t selection) const noexcept {
    if (selection > 1) {
      return ActivityError::kInvalidGoal;
    }
    goal = static_cast<std::uint8_t>(selection + 1);
    return ActivityError::kNone;
  }

  [[nodiscard]] ProbeLaunchResult launch_probe(
      std::array<Probe, kProbeCapacity> &probes, finance::BankAccount account,
      std::uint8_t player, std::uint8_t world, std::uint8_t body,
      std::uint8_t eta) const noexcept {
    const auto found =
        std::find_if(probes.begin(), probes.end(),
                     [](const Probe &probe) {
                       return probe.owner == kFreeRecord;
                     });
    if (found == probes.end()) {
      return {account, 0, ActivityError::kNoFreeRecord};
    }
    const finance::FinanceService finance_service;
    const auto payment =
        finance_service.apply_charge(account,
            eos::model::Megacredits::from_ticks_unchecked(kProbePriceTicks));
    if (!payment) {
      return {account, 0, ActivityError::kInsufficientCash};
    }
    *found = {player, eta, world, body};
    return {payment.account,
            static_cast<std::size_t>(found - probes.begin()),
            ActivityError::kNone};
  }

  void purge_missions_before(
      std::array<ShuttleMission, kMissionCapacity> &missions,
      std::uint8_t quarter) const noexcept {
    for (auto &mission : missions) {
      if (mission.occupied && mission.launch_quarter < quarter) {
        mission = {};
        mission.owner = 4;
        mission.cargo.fill(kFreeRecord);
        mission.cargo_owner.fill(kFreeRecord);
      }
    }
  }

  [[nodiscard]] ActivityError construct_mission(
      ShuttleMission &mission, std::uint8_t shuttle_type,
      std::uint8_t flight_number, std::uint8_t launch_quarter,
      std::uint8_t owner, std::uint16_t cargo_slots) const noexcept {
    if (mission.occupied || cargo_slots > kCargoSlots) {
      return mission.occupied ? ActivityError::kInvalidMission
                              : ActivityError::kInsufficientCargo;
    }
    mission = {};
    mission.shuttle_type = shuttle_type;
    mission.flight_number = flight_number;
    mission.launch_quarter = launch_quarter;
    mission.owner = owner;
    mission.cargo_slots = cargo_slots;
    mission.occupied = true;
    mission.cargo.fill(kFreeRecord);
    mission.cargo_owner.fill(kFreeRecord);
    return ActivityError::kNone;
  }

  [[nodiscard]] LoadMissionResult load_mission(
      std::array<ShuttleMission, kMissionCapacity> &missions,
      finance::BankAccount account, const LoadMissionCommand &command) const
      noexcept {
    if (command.mission >= missions.size()) {
      return {account, command.stock, ActivityError::kInvalidMission};
    }
    auto &mission = missions[command.mission];
    if (!mission.occupied) {
      return {account, command.stock, ActivityError::kInvalidMission};
    }
    std::size_t free = 0;
    for (std::size_t i = 0; i < mission.cargo_slots; ++i) {
      if (mission.cargo[i] == kFreeRecord) {
        ++free;
      }
    }
    if (free < command.mass || command.mass == 0) {
      return {account, command.stock, ActivityError::kInsufficientCargo};
    }
    const finance::FinanceService finances;
    const auto payment = finances.purchase(account, command.cost);
    if (!payment) {
      return {account, command.stock, ActivityError::kInsufficientCash};
    }
    std::size_t used = 0;
    for (std::size_t i = 0; i < mission.cargo_slots && used < command.mass;
         ++i) {
      if (mission.cargo[i] == kFreeRecord) {
        mission.cargo[i] =
            used == 0 ? command.module : static_cast<std::uint8_t>(kFreeRecord);
        mission.cargo_owner[i] = command.player;
        ++used;
      }
    }
    return {payment.account, command.stock, ActivityError::kNone};
  }

  [[nodiscard]] std::vector<Delivery> deliver_and_remove(
      std::array<ShuttleMission, kMissionCapacity> &missions,
      std::uint8_t quarter) const {
    std::vector<Delivery> deliveries;
    for (std::size_t i = 0; i < missions.size(); ++i) {
      auto &mission = missions[i];
      if (!mission.occupied || mission.launch_quarter != quarter) {
        continue;
      }
      for (std::size_t slot = 0; slot < mission.cargo_slots; ++slot) {
        if (mission.cargo[slot] < kFreeRecord) {
          deliveries.push_back(
              {i, mission.cargo_owner[slot], mission.cargo[slot], 1});
        }
      }
      mission = {};
    }
    return deliveries;
  }

  bool lose_mission(std::array<ShuttleMission, kMissionCapacity> &missions,
                    std::size_t index) const noexcept {
    if (index >= missions.size() || !missions[index].occupied) {
      return false;
    }
    missions[index] = {};
    return true;
  }
};

}  // namespace eos::game::activities
