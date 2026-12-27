#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../app/GameSession.hpp"
#include "../game/queries/Finance.hpp"

// What a screen asks of the game. The types live in app/GameSession.hpp (the
// session applies them and app/ includes no frontend/); this file adds the
// helpers that build the commands. No ImGui.
namespace eos::frontend {

using eos::app::BackToTitle;
using eos::app::Intent;
using eos::app::Intents;
using eos::app::LoadRequested;
using eos::app::PlayOn;
using eos::app::Quit;
using eos::app::RestartMission;
using eos::app::SaveRequested;

// The 25%, 50% and Max buttons: `percent` (25, 50 or 100) of the operation's
// limit. Limits: Deposit = cash, Withdraw = savings, Pay Loan = the smaller of
// loans and cash, Make Loan = the loan room (queries::Bank).
[[nodiscard]] inline eos::model::Megacredits bankPreset(
    game::finance::BankOperation operation,
    unsigned percent,
    const game::queries::Bank &bank) {
  using Op = game::finance::BankOperation;
  std::uint64_t limit = 0;
  switch (operation) {
  case Op::kDeposit:
    limit = bank.cash.ticks();
    break;
  case Op::kWithdraw:
    limit = bank.savings.ticks();
    break;
  case Op::kPayLoan:
    limit = bank.loans.ticks() < bank.cash.ticks() ? bank.loans.ticks() : bank.cash.ticks();
    break;
  case Op::kMakeLoan:
    limit = bank.loanRoom.ticks();
    break;
  }
  return eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(limit * (percent > 100 ? 100 : percent) / 100));
}

[[nodiscard]] inline game::Command
bankCommand(std::size_t player, game::finance::BankOperation operation, std::uint32_t amountTicks) {
  return game::Command{
      game::Bank{player, operation, eos::model::Megacredits::from_ticks_unchecked(amountTicks)}};
}

[[nodiscard]] inline game::Command place(
    std::size_t player,
    std::size_t station,
    std::size_t row,
    std::size_t column,
    std::size_t module,
    game::construction::Rotation rotation,
    bool useReadyStock,
    game::construction::UseState use = game::construction::UseState::kInactive) {
  // `use` is set right after placing (PlaceModule::use).
  return game::Command{
      game::PlaceModule{player, station, row, column, module, rotation, use, useReadyStock}};
}

// D13: where a use change applies.
enum class UseScope { kModule, kStation, kAllStations };

// A station and the anchor cell of a module in it (queries::stationsHolding).
struct StationAnchor {
  std::size_t station{};
  std::size_t anchor{};
};

// kModule: one command with `allOfType` false for (station, cell). kStation: one with
// `allOfType` true (the original's key G). kAllStations: one `allOfType` command per
// pair of `holding`, which the caller takes from queries::stationsHolding.
[[nodiscard]] inline std::vector<game::Command> changeUse(
    std::size_t player,
    std::size_t station,
    std::size_t cell,
    game::construction::UseState use,
    UseScope scope,
    const std::vector<StationAnchor> &holding = {}) {
  auto make = [&](std::size_t s, std::size_t c, bool allOfType) {
    return game::Command{game::ChangeUse{player, s, c, use, allOfType}};
  };
  std::vector<game::Command> commands;
  switch (scope) {
  case UseScope::kModule:
    commands.push_back(make(station, cell, false));
    break;
  case UseScope::kStation:
    commands.push_back(make(station, cell, true));
    break;
  case UseScope::kAllStations:
    for (const auto &pair : holding)
      commands.push_back(make(pair.station, pair.anchor, true));
    break;
  }
  return commands;
}

[[nodiscard]] inline game::Command
newStation(
    std::size_t player, std::size_t planet, std::size_t body, std::uint8_t classCode = 0) {
  return game::Command{game::NewStation{player, planet, body, classCode}};
}

[[nodiscard]] inline game::Command
shiftStation(std::size_t player, std::size_t station, game::ShiftStation::Direction direction) {
  return game::Command{game::ShiftStation{player, station, direction}};
}

[[nodiscard]] inline game::Command
advertise(std::size_t player, std::size_t activity, std::size_t kind) {
  return game::Command{game::Advertise{player, activity, kind}};
}

[[nodiscard]] inline game::Command openShuttles(std::size_t player) {
  return game::Command{game::OpenShuttles{player}};
}

[[nodiscard]] inline game::Command
chooseClass(std::size_t player, std::size_t station, std::uint8_t classCode) {
  return game::Command{game::ChooseClass{player, station, classCode}};
}

[[nodiscard]] inline game::Command
deliver(std::size_t player, std::size_t station, std::size_t module, bool fromReadyStock) {
  return game::Command{game::Deliver{player, station, module, fromReadyStock}};
}

// Delivers the placed cargo module at `cell`, or every one of its type on the station.
[[nodiscard]] inline game::Command
deliverPlaced(std::size_t player, std::size_t station, std::size_t cell, bool allOfType) {
  return game::Command{game::DeliverPlaced{player, station, cell, allOfType}};
}

// Moves an incomplete advanced station: `body` is the location slot, `planet` the world.
[[nodiscard]] inline game::Command
moveStation(std::size_t player, std::size_t station, std::size_t planet, std::uint8_t body) {
  game::MoveStation move;
  move.player = player;
  move.station = station;
  move.location = body;
  move.planet = static_cast<std::uint8_t>(planet);
  return game::Command{move};
}

// The name is trimmed of surrounding spaces and cut to the longest the record holds.
[[nodiscard]] inline game::Command
renameStation(std::size_t player, std::size_t station, std::string name) {
  const auto first = name.find_first_not_of(' ');
  name = first == std::string::npos ? std::string() : name.substr(first);
  while (!name.empty() && name.back() == ' ')
    name.pop_back();
  if (name.size() > eos::model::Station::kNameMax)
    name.resize(eos::model::Station::kNameMax);
  return game::Command{game::RenameStation{player, station, std::move(name)}};
}

[[nodiscard]] inline game::Command
launchCargoliner(std::size_t player, std::size_t station, std::size_t planet, std::size_t body) {
  return game::Command{game::LaunchCargoliner{player, station, planet, body}};
}

[[nodiscard]] inline game::Command
launchProbe(std::size_t player, std::size_t planet, std::size_t body) {
  return game::Command{game::LaunchProbe{player, planet, body}};
}

// Loads one module onto the shuttle flight `flight` (the index in state.vehicles).
[[nodiscard]] inline game::Command
loadShuttle(std::size_t player, std::size_t flight, std::size_t module) {
  return game::Command{game::LoadShuttle{player, flight, module}};
}

// Module type id (9-28 for the charged activities), up or down by `stepTicks`.
[[nodiscard]] inline game::Command
setCharge(std::size_t player, std::size_t moduleType, bool increase, std::uint32_t stepTicks) {
  return game::Command{game::SetCharge{
      player, moduleType, increase, eos::model::Megacredits::from_ticks_unchecked(stepTicks)}};
}

// The charge command that takes the charge `now` to the typed price; none when they are
// equal. The game judges the step.
[[nodiscard]] inline std::optional<game::Command> chargeTo(
    std::size_t player,
    std::size_t moduleType,
    eos::model::Megacredits now,
    eos::model::Megacredits typed) {
  if (typed == now)
    return std::nullopt;
  const bool increase = typed > now;
  const std::uint32_t step = increase ? typed.ticks() - now.ticks() : now.ticks() - typed.ticks();
  return setCharge(player, moduleType, increase, step);
}

// goal 0 Enhancements, 1 Breakthroughs.
[[nodiscard]] inline game::Command
setGoal(std::size_t player, std::size_t moduleType, std::uint8_t goal) {
  return game::Command{game::SetResearchGoal{player, moduleType, goal}};
}

enum class TradeKind { kCash, kModule, kTechnology };

// `value` is ticks for cash, a module type for a module, a technology index
// for a technology.
[[nodiscard]] inline game::Command
trade(TradeKind kind, std::size_t player, std::size_t partner, std::size_t value) {
  switch (kind) {
  case TradeKind::kCash:
    break;
  case TradeKind::kModule:
    return game::Command{game::TradeModule{player, partner, value}};
  case TradeKind::kTechnology:
    return game::Command{game::TradeTechnology{player, partner, value}};
  }
  return game::Command{game::TradeCash{
      player,
      partner,
      eos::model::Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(value))}};
}

[[nodiscard]] inline Intent nextQuarter() {
  return game::Command{game::NextQuarter{}};
}

// Appends to an Intents list.
inline Intents &add(Intents &out, Intent intent) {
  out.list.push_back(std::move(intent));
  return out;
}
inline Intents &add(Intents &out, const std::vector<game::Command> &commands) {
  for (const auto &command : commands)
    out.list.push_back(command);
  return out;
}

} // namespace eos::frontend
