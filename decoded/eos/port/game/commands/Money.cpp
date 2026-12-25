#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "../GameConstants.hpp"
#include "../finance/LastQuarter.hpp"
#include "../queries/Finance.hpp"
#include "../queries/Trading.hpp"
#include "Common.hpp"

namespace eos::game {

using namespace commands;
using eos::state::GameState;

namespace {

bool isEmptySlot(const GameState &state, std::size_t player) {
  return state.players[player].type == eos::model::PlayerType::kEmpty;
}

bool recipientOf(const GameState &state, std::size_t player, std::size_t recipient) {
  return recipient < state.players.size() && recipient != player && !isEmptySlot(state, recipient);
}

// Why the amount cannot be moved; empty when the amount is not the cause. Design text: the KB
// records no rejection texts; the original printed "REJECTED <route>".
std::string amountReason(const Game &game, const Bank &command) {
  const auto amount = command.amount.ticks();
  if (amount == 0)
    return kEnterAmount;
  const auto bank = queries::bank(game, command.player);
  using Op = finance::BankOperation;
  switch (command.operation) {
  case Op::kDeposit:
    if (amount > bank.cash.ticks())
      return kCashShort;
    break;
  case Op::kWithdraw:
    if (amount > bank.savings.ticks())
      return "The amount is more than your savings.";
    break;
  case Op::kPayLoan:
    if (amount > bank.loans.ticks())
      return "The amount is more than your loans.";
    if (amount > bank.cash.ticks())
      return kCashShort;
    break;
  case Op::kMakeLoan:
    if (amount > bank.loanRoom.ticks())
      return "The amount is more than your loan limit allows.";
    break;
  }
  return {};
}

// With BalanceRules::sameTime: keeps the gift for the quarter end, after the giver's others.
void note(GameState &state, const eos::state::Gift &gift) {
  const auto at = std::upper_bound(
      state.gifts.begin(), state.gifts.end(), gift, [](const auto &a, const auto &b) {
        return a.giver < b.giver;
      });
  state.gifts.insert(at, gift);
}

eos::state::Gift giftOf(std::size_t giver, std::size_t recipient, eos::state::Gift::Kind kind) {
  eos::state::Gift gift;
  gift.giver = static_cast<std::uint8_t>(giver);
  gift.recipient = static_cast<std::uint8_t>(recipient);
  gift.kind = kind;
  return gift;
}

// A command's answer as a check's: outside the turn the checks say "Not your turn".
CommandCheck asCheck(CommandCheck result) {
  if (result.reason == kNotYourTurnStatus)
    return refuse(kNotYourTurn);
  return result;
}

} // namespace

CommandCheck Game::checkBank(const Bank &command) const {
  Game trial = *this;
  return asCheck(trial.bank(command));
}

CommandCheck Game::checkTradeCash(const TradeCash &command) const {
  Game trial = *this;
  return asCheck(trial.tradeCash(command));
}

// A refused amount is named before the turn.
CommandCheck Game::bank(const Bank &command) {
  auto done = commit(command.player, [&](GameState &state) {
    finance::BankCommand request;
    request.operation = command.operation;
    if (static_cast<unsigned>(request.operation) > 3 || command.amount.ticks() == 0)
      return refused();
    request.amount = command.amount;
    request.loan_limit = finance::lastQuarter(state, command.player).loanLimit;
    auto &player = state.players[command.player];
    const auto result = finance::FinanceService{}.apply(account(player), request);
    if (!result)
      return refused();
    putAccount(player, result.account);
    return CommandCheck{};
  });
  if (!done && command.player < state_.players.size()) {
    const auto reason = amountReason(*this, command);
    if (!reason.empty())
      return refuse(reason);
  }
  return done;
}

CommandCheck Game::tradeCash(const TradeCash &command) {
  return commit(command.player, [&](GameState &state) {
    if (!recipientOf(state, command.player, command.recipient))
      return refused();
    if (command.amount.ticks() == 0)
      return refuse(kEnterAmount);
    auto &player = state.players[command.player];
    auto &recipient = state.players[command.recipient];
    // With sameTime the recipient's cash has no say: it gets the gift at the quarter end.
    const bool later = state.play.rules.sameTime;
    const auto result = finance::GiftService{}.give(
        account(player), later ? finance::BankAccount{} : account(recipient), {command.amount});
    if (!result)
      return command.amount.ticks() > player.cash.ticks() ? refuse(kCashShort) : refused();
    putAccount(player, result.donor);
    if (!later) {
      putAccount(recipient, result.recipient);
      return CommandCheck{};
    }
    auto gift = giftOf(command.player, command.recipient, eos::state::Gift::Kind::kCash);
    gift.amount = command.amount;
    note(state, gift);
    return CommandCheck{};
  });
}

CommandCheck Game::tradeModule(const TradeModule &command) {
  return commit(command.player, [&](GameState &state) {
    if (!recipientOf(state, command.player, command.recipient) ||
        command.module >= constants::kModuleTypeCount)
      return refused();
    auto &player = state.players[command.player];
    auto &recipient = state.players[command.recipient];
    const bool later = state.play.rules.sameTime;
    const auto result = finance::GiftService{}.give_module(
        player.ready_stock[command.module],
        later ? std::uint16_t{0} : recipient.ready_stock[command.module]);
    if (!result)
      return player.ready_stock[command.module] == 0 ? refuse(kNoneReady) : refused();
    player.ready_stock[command.module] = result.donor_stock;
    if (!later) {
      recipient.ready_stock[command.module] = result.recipient_stock;
      return CommandCheck{};
    }
    auto gift = giftOf(command.player, command.recipient, eos::state::Gift::Kind::kModule);
    gift.item = static_cast<std::uint8_t>(command.module);
    note(state, gift);
    return CommandCheck{};
  });
}

CommandCheck Game::tradeTechnology(const TradeTechnology &command) {
  return commit(command.player, [&](GameState &state) {
    if (!recipientOf(state, command.player, command.recipient) ||
        command.technology >= state.technologies.size())
      return refused();
    const auto offer =
        queries::technologyGift(state, command.player, command.recipient, command.technology);
    using Refusal = queries::TechnologyGift::Refusal;
    switch (offer.refusal) {
    case Refusal::kNone:
      break;
    case Refusal::kNothingNew:
      return refused();
    case Refusal::kAlreadyThisQuarter:
      return refuse("You already give this player a technology this quarter.");
    case Refusal::kHasLevel:
      return refuse("They already have this level.");
    case Refusal::kAtCap:
      return refuse("Gifts raise a technology to D 00 at most.");
    }
    if (state.play.rules.sameTime) {
      auto gift = giftOf(command.player, command.recipient, eos::state::Gift::Kind::kTechnology);
      gift.item = static_cast<std::uint8_t>(command.technology);
      gift.letter = offer.level.letter;
      gift.progress = offer.level.number;
      note(state, gift);
      return CommandCheck{};
    }
    auto &tech = state.technologies[command.technology];
    tech.level_letter[command.recipient] = offer.level.letter;
    tech.level_progress[command.recipient] = offer.level.number;
    tech.level_part[command.recipient] = 0;
    return CommandCheck{};
  });
}

} // namespace eos::game
