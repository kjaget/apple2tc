#include "GameSession.hpp"

#include <algorithm>
#include <type_traits>
#include <utility>

#include "../game/queries/Finance.hpp"
#include "../game/queries/Modules.hpp"

namespace eos::app {
namespace {

using game::LegalAction;
using game::LegalActionKind;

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
std::string bankReason(const game::Game &game, const LegalAction &action) {
  if (action.player >= 4)
    return kGenericReason;
  if (action.amount_ticks == 0)
    return "Enter an amount first.";
  const auto bank = game::queries::bank(game, action.player);
  const auto amount = action.amount_ticks;
  using Op = game::finance::BankOperation;
  switch (action.bank_operation) {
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

std::string reasonFor(const game::Game &game, const game::Command &command) {
  if (const auto *action = std::get_if<LegalAction>(&command)) {
    std::string reason;
    if (action->kind == LegalActionKind::kBank)
      reason = bankReason(game, *action);
    else if (!game.isPlayerTurn(action->player))
      reason = "It is not your turn.";
    else
      reason = kGenericReason;
    if (action->kind == LegalActionKind::kChangeModuleUse) {
      // The game state is unchanged by the refusal, so the check names its cause.
      const auto check = game.checkChangeUse(*action);
      if (game.isPlayerTurn(action->player) && !check.allowed)
        reason = check.reason;
      return "Not changed on " + stationLabel(game, action->subject) + ": " + reason;
    }
    return reason;
  }
  if (std::holds_alternative<game::NextQuarter>(command))
    return "Next Quarter is not available now.";
  if (std::holds_alternative<game::SetupGame>(command))
    return "The game cannot start with these players.";
  return kGenericReason;
}

// After a module was placed with a use (LegalAction::use): empty when the module took it,
// else why not, as a use change of the placed module now would be refused.
std::string placementNote(const game::Game &game, const game::Command &command) {
  const auto *action = std::get_if<LegalAction>(&command);
  if (action == nullptr || action->kind != LegalActionKind::kPlaceModule ||
      action->use == game::construction::UseState::kInactive ||
      !game::construction::use_allowed(action->module, action->use))
    return {};
  const auto cell = action->row * game::construction::kGridWidth + action->column;
  const auto placed = game::queries::placedModule(game, action->subject, cell);
  if (!placed || placed->use == action->use)
    return {};
  LegalAction change = *action;
  change.kind = LegalActionKind::kChangeModuleUse;
  change.target = cell;
  change.flag = false;
  const auto check = game.checkChangeUse(change);
  return "Placed; " + (check.allowed ? std::string(kGenericReason) : check.reason);
}

} // namespace

std::string stationLabel(const game::Game &game, std::size_t stationIndex) {
  const auto &stations = game.state().stations;
  if (stationIndex >= stations.size())
    return "E ?";
  const auto name = stations[stationIndex].name();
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
          return {true, "host", IntentKind::kSave};
        } else if constexpr (std::is_same_v<T, LoadRequested>) {
          return {true, "host", IntentKind::kLoad};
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
