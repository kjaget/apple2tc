#include "Activities.hpp"

#include <algorithm>

namespace eos::game::activities {

eos::model::Megacredits ActivityService::change_charge(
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

ActivityError ActivityService::set_research_goal(
    std::uint8_t &goal, std::uint8_t selection) const noexcept {
  if (selection > 1) {
    return ActivityError::kInvalidGoal;
  }
  goal = static_cast<std::uint8_t>(selection + 1);
  return ActivityError::kNone;
}

ProbeLaunchResult ActivityService::launch_probe(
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

LoadMissionResult ActivityService::load_mission(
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
  const auto payment = finances.apply_charge(account, command.cost);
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

}  // namespace eos::game::activities
