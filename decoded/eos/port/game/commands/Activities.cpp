#include <algorithm>
#include <array>
#include <cstdint>

#include "../GameConstants.hpp"
#include "../activities/Activities.hpp"
#include "../activities/ProbeFlight.hpp"
#include "../activities/ShuttleSchedule.hpp"
#include "Common.hpp"

namespace eos::game {

using namespace commands;
using eos::state::GameState;

namespace {

bool missionsFromState(
    const GameState &state,
    std::array<activities::ShuttleMission, activities::kMissionCapacity> &out) {
  if (state.vehicles.size() > out.size())
    return false;
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const auto &vehicle = state.vehicles[i];
    const auto type = vehicle.definition.value();
    if (type >= state.vehicle_definitions.size() || vehicle.type != type ||
        vehicle.owner.value() > 8)
      return false;
    const auto slots = state.vehicle_definitions[type].cargo_slots;
    if (slots != 2 && slots != 4)
      return false;
    auto &mission = out[i];
    mission.occupied = true;
    mission.shuttle_type = type;
    mission.flight_number = vehicle.flight_number;
    mission.launch_quarter = vehicle.launch_quarter;
    mission.owner = vehicle.owner.value();
    mission.cargo_slots = slots;
    mission.cargo = vehicle.cargo;
    mission.cargo_owner = vehicle.cargo_owner;
  }
  return true;
}

void putMission(eos::model::VehicleState &vehicle, const activities::ShuttleMission &mission) {
  vehicle.cargo = mission.cargo;
  vehicle.cargo_owner = mission.cargo_owner;
}

} // namespace

CommandCheck Game::setCharge(const SetCharge &command) {
  return commit(command.player, [&](GameState &state) {
    if (command.module < 9 || command.module > 28)
      return refused();
    if (command.amount.ticks() == 0)
      return refuse(kEnterAmount);
    auto &charge = state.players[command.player]
                       .charges_1[command.module - eos::model::Player::kFirstCommerceType];
    const auto updated = activities::ActivityService{}.change_charge(
        charge, command.increase, command.amount.ticks());
    if (updated.ticks() == charge.ticks())
      return refused();
    charge = updated;
    return CommandCheck{};
  });
}

CommandCheck Game::setResearchGoal(const SetResearchGoal &command) {
  return commit(command.player, [&](GameState &state) {
    if (command.module < eos::model::Player::kFirstCommerceType ||
        command.module >= eos::model::Player::kFirstCommerceType + constants::kCommerceTypeCount)
      return refused();
    auto &goal = state.players[command.player]
                     .research_goal[command.module - eos::model::Player::kFirstCommerceType];
    const auto before = goal;
    return acceptedIf(
        activities::ActivityService{}.set_research_goal(goal, command.goal) ==
            activities::ActivityError::kNone &&
        goal != before);
  });
}

CommandCheck Game::advertise(const Advertise &command) {
  return commit(command.player, [&](GameState &state) {
    if (!state.play.ads || command.kind >= constants::kAdKinds ||
        command.activity >= state.technologies.size())
      return refused();
    const auto strength = static_cast<std::uint32_t>(command.kind + 1);
    const auto price =
        eos::model::Megacredits::from_ticks_unchecked(strength * constants::kAdPriceStepTicks);
    const auto remaining = state.players[command.player].cash.checked_subtract(price);
    if (!remaining)
      return refuse(kNotEnoughCash);
    state.players[command.player].cash = remaining.value;
    auto &bytes = state.technologies[command.activity].level_number_opaque;
    for (std::size_t q = 0; q < bytes.size(); ++q) {
      const unsigned value = bytes[q];
      if (q == command.player)
        bytes[q] =
            static_cast<std::uint8_t>(std::min<unsigned>(value + strength, constants::kAdByteCap));
      else
        bytes[q] = static_cast<std::uint8_t>(value > strength ? value - strength : 0);
    }
    return CommandCheck{};
  });
}

CommandCheck Game::launchProbe(const LaunchProbe &command) {
  return commit(command.player, [&](GameState &state) {
    if (command.planet >= state.planets.size() || command.body >= 14)
      return refuse(kNoPlace);
    if (state.probes.size() >= activities::kProbeCapacity)
      return refused();
    std::array<activities::Probe, activities::kProbeCapacity> probes{};
    for (const auto &probe : state.probes) {
      const auto index = probe.id.value();
      if (index >= probes.size() || probes[index].owner != activities::kFreeRecord ||
          probe.owner.value() >= 4)
        return refused();
      probes[index] = {probe.owner.value(), probe.quarters_to_arrival, probe.world, probe.body};
    }
    auto &player = state.players[command.player];
    const auto player_id = static_cast<std::uint8_t>(command.player);
    const auto result = activities::ActivityService{}.launch_probe(
        probes,
        account(player),
        player_id,
        static_cast<std::uint8_t>(command.planet),
        static_cast<std::uint8_t>(command.body),
        activities::probeQuarters(state.planets, command.planet));
    if (!result)
      return result.error == activities::ActivityError::kInsufficientCash ? refuse(kNotEnoughCash)
                                                                          : refused();
    const auto &probe = probes[result.probe_index];
    state.probes.push_back(
        {eos::model::ProbeId(static_cast<std::uint16_t>(result.probe_index)),
         eos::model::PlayerId(player_id),
         probe.quarters_left,
         probe.world,
         probe.body});
    putAccount(player, result.account);
    return CommandCheck{};
  });
}

// Op 65 with argument 0 ($E4C7, activities.md R7). The player type is the only record of
// the visit; the quarter end sets it back.
CommandCheck Game::openShuttles(const OpenShuttles &command) {
  return commit(command.player, [&](GameState &state) {
    using eos::model::PlayerType;
    if (!state.play.shuttles || state.players[command.player].type() != PlayerType::kHuman)
      return refused();
    state.players[command.player].set_type(PlayerType::kHumanBeforeSettlement);
    activities::scheduleShuttleFlights(state);
    return CommandCheck{};
  });
}

CommandCheck Game::loadShuttle(const LoadShuttle &command) {
  return commit(command.player, [&](GameState &state) {
    if (!state.play.shuttles || command.flight >= state.vehicles.size() || command.module >= 40)
      return refused();
    if (!technologyAvailable(state, command.player, command.module))
      return refuse("Technology level not reached"); // port text
    std::array<activities::ShuttleMission, activities::kMissionCapacity> missions{};
    if (!missionsFromState(state, missions) ||
        missions[command.flight].launch_quarter <= state.quarter)
      return refused();
    const auto before = missions[command.flight];
    const auto &definition = state.module_definitions[command.module];
    auto &player = state.players[command.player];
    const auto player_id = static_cast<std::uint8_t>(command.player);
    activities::LoadMissionCommand request;
    request.mission = command.flight;
    request.module = static_cast<std::uint8_t>(command.module);
    request.mass = definition.mass;
    request.player = player_id;
    request.cost = definition.purchase_price;
    const auto result =
        activities::ActivityService{}.load_mission(missions, account(player), request);
    if (!result)
      return result.error == activities::ActivityError::kInsufficientCash ? refuse(kNotEnoughCash)
                                                                          : refused();
    auto &mission = missions[command.flight];
    // The service leaves continuation slots as free; the canonical record
    // uses $28 for each subsequent ton of the same load.
    for (std::size_t i = 0; i < mission.cargo_slots; ++i) {
      if (before.cargo[i] == constants::kFreeRecord && mission.cargo[i] == constants::kFreeRecord &&
          mission.cargo_owner[i] == player_id)
        mission.cargo[i] = constants::kContinuationCargo;
    }
    putMission(state.vehicles[command.flight], mission);
    putAccount(player, result.account);
    return CommandCheck{};
  });
}

} // namespace eos::game
