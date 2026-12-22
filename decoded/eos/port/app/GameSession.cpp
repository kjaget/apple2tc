#include "GameSession.hpp"

#include <algorithm>
#include <optional>
#include <type_traits>
#include <utility>

#include "../game/queries/Finance.hpp"
#include "../game/queries/Modules.hpp"

namespace eos::app {
namespace {

constexpr const char *kGenericReason = "The game refused this action.";

const char *loadErrorText(state::StateError error) {
  switch (error) {
  case state::StateError::kInvalidMagic:
    return "Not an Earth Orbit Stations saved game.";
  case state::StateError::kIncompatibleMajorVersion:
    return "This saved game has a different version.";
  case state::StateError::kTruncated:
    return "The saved game is incomplete.";
  default:
    return "The saved game could not be read.";
  }
}

// Design text. The KB records no rejection texts; the original printed
// "REJECTED <route>" (replaced by P11 3.5).
std::string bankReason(const game::Game &game, const game::Bank &command) {
  if (command.player >= 4)
    return kGenericReason;
  const auto amount = command.amount.ticks();
  if (amount == 0)
    return "Enter an amount first.";
  const auto bank = game::queries::bank(game, command.player);
  using Op = game::finance::BankOperation;
  switch (command.operation) {
  case Op::kDeposit:
    if (amount > bank.cash.ticks())
      return "The amount is more than your cash on hand.";
    break;
  case Op::kWithdraw:
    if (amount > bank.savings.ticks())
      return "The amount is more than your savings.";
    break;
  case Op::kPayLoan:
    if (amount > bank.loans.ticks())
      return "The amount is more than your loans.";
    if (amount > bank.cash.ticks())
      return "The amount is more than your cash on hand.";
    break;
  case Op::kMakeLoan:
    if (amount > bank.loanRoom.ticks())
      return "The amount is more than your loan limit allows.";
    break;
  }
  return kGenericReason;
}

// The player of a command that is one of `Commands`.
template <typename... Commands>
std::optional<std::size_t> playerOf(const game::Command &command) {
  std::optional<std::size_t> player;
  const auto take = [&](const auto *value) {
    if (value != nullptr)
      player = value->player;
  };
  (take(std::get_if<Commands>(&command)), ...);
  return player;
}

std::string reasonFor(const game::Game &game, const game::Command &command) {
  if (const auto *bank = std::get_if<game::Bank>(&command))
    return bankReason(game, *bank);
  if (const auto *change = std::get_if<game::ChangeUse>(&command)) {
    std::string reason = "It is not your turn.";
    if (game.isPlayerTurn(change->player)) {
      // The game state is unchanged by the refusal, so the check names its cause.
      const auto check = game.checkChangeUse(*change);
      reason = check.allowed ? std::string(kGenericReason) : check.reason;
    }
    return "Not changed on " + stationLabel(game, change->station) + ": " + reason;
  }
  // The other commands whose refusal says whether it is the player's turn.
  const auto player = playerOf<
      game::PlaceModule,
      game::TradeCash,
      game::TradeModule,
      game::TradeTechnology,
      game::LaunchProbe,
      game::LoadShuttle,
      game::SetCharge,
      game::SetResearchGoal>(command);
  if (player)
    return game.isPlayerTurn(*player) ? kGenericReason : "It is not your turn.";
  if (std::holds_alternative<game::NextQuarter>(command))
    return "Next Quarter is not available now.";
  if (std::holds_alternative<game::SetupGame>(command))
    return "The game cannot start with these players.";
  return kGenericReason;
}

// After a module was placed with a use (PlaceModule::use): empty when the module took it,
// else why not, as a use change of the placed module now would be refused.
std::string placementNote(const game::Game &game, const game::Command &command) {
  const auto *place = std::get_if<game::PlaceModule>(&command);
  if (place == nullptr || place->use == game::construction::UseState::kInactive ||
      !game::construction::use_allowed(place->module, place->use))
    return {};
  const auto cell = place->row * game::construction::kGridWidth + place->column;
  const auto placed = game::queries::placedModule(game, place->station, cell);
  if (!placed || placed->use == place->use)
    return {};
  const auto check = game.checkChangeUse({place->player, place->station, cell, place->use, false});
  return "Placed; " + (check.allowed ? std::string(kGenericReason) : check.reason);
}

} // namespace

std::string stationLabel(const game::Game &game, std::size_t stationIndex) {
  const auto &stations = game.state().stations;
  if (stationIndex >= stations.size())
    return "E ?";
  const auto name = stations[stationIndex].name;
  if (!name.empty())
    return name;
  return "E " + std::to_string(100 + stations[stationIndex].id.value() % 32);
}

Outcome GameSession::apply(const Intent &intent) {
  return std::visit(
      [this](const auto &value) -> Outcome {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, game::Command>) {
          if (controller_.process(value)) {
            return {
                true,
                placementNote(game(), value),
                std::holds_alternative<game::NextQuarter>(value) ? IntentKind::kNextQuarter
                                                                 : IntentKind::kCommand};
          }
          return {
              false,
              reasonFor(game(), value),
              std::holds_alternative<game::NextQuarter>(value) ? IntentKind::kNextQuarter
                                                               : IntentKind::kCommand};
        } else if constexpr (std::is_same_v<T, game::SetupGame>) {
          if (controller_.process(game::Command{value}))
            return {true, {}, IntentKind::kSetup};
          return {false, reasonFor(game(), game::Command{value}), IntentKind::kSetup};
        } else if constexpr (std::is_same_v<T, SaveRequested>) {
          return {true, {}, IntentKind::kSave};
        } else if constexpr (std::is_same_v<T, LoadRequested>) {
          return {true, {}, IntentKind::kLoadRequested};
        } else if constexpr (std::is_same_v<T, RestartMission>) {
          if (controller_.restart())
            return {true, {}, IntentKind::kRestart};
          return {false, "There is no mission start to return to.", IntentKind::kRestart};
        } else if constexpr (std::is_same_v<T, BackToTitle>) {
          controller_ = game::Controller{};
          return {true, {}, IntentKind::kTitle};
        } else {
          return {true, {}, IntentKind::kQuit};
        }
      },
      intent);
}

std::vector<Outcome> GameSession::apply(const Intents &intents) {
  std::vector<Outcome> outcomes;
  outcomes.reserve(intents.list.size());
  for (const auto &intent : intents.list)
    outcomes.push_back(apply(intent));
  return outcomes;
}

Outcome GameSession::load(const state::Blob &blob) {
  const auto result = controller_.load(blob);
  if (result)
    return {true, {}, IntentKind::kLoad};
  return {false, loadErrorText(result.error), IntentKind::kLoad};
}

} // namespace eos::app
