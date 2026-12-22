#include "Activities.hpp"

#include <algorithm>
#include <bitset>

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
    std::vector<eos::model::Probe> &probes,
    finance::BankAccount account,
    std::uint8_t player,
    std::uint8_t world,
    std::uint8_t body,
    std::uint8_t eta) const {
  if (probes.size() >= kProbeCapacity) {
    return {account, 0, ActivityError::kNoFreeRecord};
  }
  std::bitset<kProbeCapacity> used;
  for (const auto &probe : probes) {
    const auto index = probe.id.value();
    if (index >= kProbeCapacity || used[index] || probe.owner.value() >= constants::kPlayerCount) {
      return {account, 0, ActivityError::kBadRecord};
    }
    used[index] = true;
  }
  // Fewer records than the capacity, all ids different: one is free.
  std::size_t index = 0;
  while (used[index]) {
    ++index;
  }
  const finance::FinanceService finance_service;
  const auto payment =
      finance_service.apply_charge(account,
          eos::model::Megacredits::from_ticks_unchecked(kProbePriceTicks));
  if (!payment) {
    return {account, 0, ActivityError::kInsufficientCash};
  }
  probes.push_back(
      {eos::model::ProbeId(static_cast<std::uint16_t>(index)),
       eos::model::PlayerId(player),
       eta,
       world,
       body});
  return {payment.account, index, ActivityError::kNone};
}

LoadMissionResult ActivityService::load_mission(
    eos::model::VehicleState &flight,
    finance::BankAccount account,
    const LoadMissionCommand &command) const noexcept {
  if (command.cargo_slots > flight.cargo.size()) {
    return {account, command.stock, ActivityError::kInvalidMission};
  }
  std::size_t free = 0;
  for (std::size_t i = 0; i < command.cargo_slots; ++i) {
    if (flight.cargo[i] == kFreeRecord) {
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
  for (std::size_t i = 0; i < command.cargo_slots && used < command.mass; ++i) {
    if (flight.cargo[i] == kFreeRecord) {
      flight.cargo[i] = used == 0 ? command.module : static_cast<std::uint8_t>(kFreeRecord);
      flight.cargo_owner[i] = command.player;
      ++used;
    }
  }
  // Each further ton of the load holds $28. A slot still free that belongs to the loading
  // player is one of them.
  for (std::size_t i = 0; i < command.cargo_slots; ++i) {
    if (flight.cargo[i] == kFreeRecord && flight.cargo_owner[i] == command.player) {
      flight.cargo[i] = constants::kContinuationCargo;
    }
  }
  return {payment.account, command.stock, ActivityError::kNone};
}

}  // namespace eos::game::activities
