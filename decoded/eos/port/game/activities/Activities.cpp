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

std::size_t freeTons(
    const eos::state::GameState &state,
    const eos::model::VehicleState &flight,
    std::size_t player) noexcept {
  const std::size_t type = flight.definition.value();
  if (type >= state.vehicle_definitions.size())
    return 0;
  const std::size_t slots =
      std::min<std::size_t>(state.vehicle_definitions[type].cargo_slots, flight.cargo.size());
  auto free = static_cast<std::size_t>(
      std::count(flight.cargo.begin(), flight.cargo.begin() + slots, kFreeRecord));
  if (!state.play.rules.sameTime)
    return free;
  for (const auto &load : flight.loads) {
    if (load.player == player && load.module < state.module_definitions.size())
      free -= std::min<std::size_t>(state.module_definitions[load.module].mass, free);
  }
  return free;
}

std::vector<std::uint8_t> cargoOf(const eos::model::VehicleState &flight, std::size_t player) {
  std::vector<std::uint8_t> modules;
  for (std::size_t i = 0; i < flight.cargo.size(); ++i) {
    // $28 and above: the further tons of a load, and what outside users fill.
    if (flight.cargo_owner[i] == player && flight.cargo[i] < constants::kContinuationCargo)
      modules.push_back(flight.cargo[i]);
  }
  for (const auto &load : flight.loads) {
    if (load.player == player)
      modules.push_back(load.module);
  }
  return modules;
}

LoadMissionCommand missionLoad(
    const eos::state::GameState &state,
    const eos::model::VehicleState &flight,
    std::size_t player,
    std::size_t module) noexcept {
  const auto &definition = state.module_definitions[module];
  LoadMissionCommand command;
  command.cargo_slots = state.vehicle_definitions[flight.definition.value()].cargo_slots;
  command.module = static_cast<std::uint8_t>(module);
  command.mass = definition.mass;
  command.player = static_cast<std::uint8_t>(player);
  command.cost = definition.purchase_price;
  command.own_space = state.play.rules.sameTime;
  command.free_tons = freeTons(state, flight, player);
  return command;
}

ProbeLaunchResult ActivityService::launch_probe(
    std::vector<eos::model::Probe> &probes,
    finance::BankAccount account,
    std::uint8_t player,
    std::uint8_t world,
    std::uint8_t body,
    std::uint8_t eta,
    bool ownRange) const {
  // The ids of this launch: all of them, or the player's own range.
  const std::size_t first = ownRange ? kProbeCapacity * player : 0;
  const std::size_t ids = ownRange ? kProbeCapacity * constants::kPlayerCount : kProbeCapacity;
  if (!ownRange && probes.size() >= kProbeCapacity) {
    return {account, 0, ActivityError::kNoFreeRecord};
  }
  std::bitset<kProbeCapacity * constants::kPlayerCount> used;
  for (const auto &probe : probes) {
    const auto index = probe.id.value();
    if (index >= ids || used[index] || probe.owner.value() >= constants::kPlayerCount) {
      return {account, 0, ActivityError::kBadRecord};
    }
    used[index] = true;
  }
  std::size_t index = first;
  while (index < first + kProbeCapacity && used[index]) {
    ++index;
  }
  if (index == first + kProbeCapacity) {
    return {account, 0, ActivityError::kNoFreeRecord};
  }
  const finance::FinanceService finance_service;
  const auto payment =
      finance_service.apply_charge(account,
          eos::model::Megacredits::from_ticks_unchecked(kProbePriceTicks));
  if (!payment) {
    return {account, 0, ActivityError::kInsufficientCash};
  }
  const auto at =
      !ownRange ? probes.end() : std::find_if(probes.begin(), probes.end(), [&](const auto &probe) {
        return probe.id.value() > index;
      });
  probes.insert(
      at,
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
  std::size_t free = command.free_tons;
  if (!command.own_space) {
    free = 0;
    for (std::size_t i = 0; i < command.cargo_slots; ++i) {
      if (flight.cargo[i] == kFreeRecord) {
        ++free;
      }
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
  if (command.own_space) {
    const auto after = std::upper_bound(
        flight.loads.begin(),
        flight.loads.end(),
        command.player,
        [](std::uint8_t player, const auto &load) { return player < load.player; });
    flight.loads.insert(after, {command.player, command.module});
    return {payment.account, command.stock, ActivityError::kNone};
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
