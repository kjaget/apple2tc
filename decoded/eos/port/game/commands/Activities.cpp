#include <algorithm>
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

// Whether every flight record is one: a known vehicle type with 2 or 4 cargo slots and an
// owner 0-8.
bool flightsValid(const GameState &state) {
  if (state.vehicles.size() > activities::kMissionCapacity)
    return false;
  for (const auto &vehicle : state.vehicles) {
    const auto type = vehicle.definition.value();
    if (type >= state.vehicle_definitions.size() || vehicle.type != type ||
        vehicle.owner.value() > 8)
      return false;
    const auto slots = state.vehicle_definitions[type].cargo_slots;
    if (slots != 2 && slots != 4)
      return false;
  }
  return true;
}

} // namespace

CommandCheck Game::setCharge(const SetCharge &command) {
  return commit(command.player, [&](GameState &state) {
    if (command.module < 9 || command.module > 28)
      return refused();
    if (command.amount.ticks() == 0)
      return refuse(kEnterAmount);
    auto &charge = state.players[command.player]
                       .charge[command.module - eos::model::Player::kFirstCommerceType];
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
    if (state.play.rules.sameTime) { // settlement::settleAds moves the strengths
      auto &points = state.technologies[command.activity].ads_bought[command.player];
      points = static_cast<std::uint16_t>(std::min<std::uint32_t>(points + strength, 0xFFFF));
      return CommandCheck{};
    }
    auto &bytes = state.technologies[command.activity].ad_strength;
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
    auto &player = state.players[command.player];
    const auto result = activities::ActivityService{}.launch_probe(
        state.probes,
        account(player),
        static_cast<std::uint8_t>(command.player),
        static_cast<std::uint8_t>(command.planet),
        static_cast<std::uint8_t>(command.body),
        activities::probeQuarters(state.planets, command.planet));
    if (!result)
      return result.error == activities::ActivityError::kInsufficientCash ? refuse(kNotEnoughCash)
                                                                          : refused();
    putAccount(player, result.account);
    return CommandCheck{};
  });
}

// Op 65 with argument 0 ($E4C7, activities.md R7). The player type is the only record of
// the visit; the quarter end sets it back.
CommandCheck Game::openShuttles(const OpenShuttles &command) {
  return commit(command.player, [&](GameState &state) {
    using eos::model::PlayerType;
    if (!state.play.shuttles || state.players[command.player].type != PlayerType::kHuman)
      return refused();
    state.players[command.player].type = PlayerType::kHumanOpenedShuttles;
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
    if (!flightsValid(state) || state.vehicles[command.flight].launch_quarter <= state.quarter)
      return refused();
    auto &flight = state.vehicles[command.flight];
    const auto &definition = state.module_definitions[command.module];
    auto &player = state.players[command.player];
    activities::LoadMissionCommand request;
    request.cargo_slots = state.vehicle_definitions[flight.definition.value()].cargo_slots;
    request.module = static_cast<std::uint8_t>(command.module);
    request.mass = definition.mass;
    request.player = static_cast<std::uint8_t>(command.player);
    request.cost = definition.purchase_price;
    const auto result =
        activities::ActivityService{}.load_mission(flight, account(player), request);
    if (!result)
      return result.error == activities::ActivityError::kInsufficientCash ? refuse(kNotEnoughCash)
                                                                          : refused();
    putAccount(player, result.account);
    return CommandCheck{};
  });
}

} // namespace eos::game
