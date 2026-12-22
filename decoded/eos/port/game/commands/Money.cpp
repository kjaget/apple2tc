#include <cstddef>

#include "../finance/LastQuarter.hpp"
#include "Common.hpp"

namespace eos::game {

using namespace commands;
using eos::state::GameState;

namespace {

bool isEmptySlot(const GameState &state, std::size_t player) {
  return state.players[player].type() == eos::model::PlayerType::kEmpty;
}

bool recipientOf(const GameState &state, std::size_t player, std::size_t recipient) {
  return recipient < state.players.size() && recipient != player && !isEmptySlot(state, recipient);
}

} // namespace

bool Game::bank(const Bank &command) {
  return commit(command.player, [&](GameState &state) {
    finance::BankCommand request;
    request.operation = command.operation;
    if (static_cast<unsigned>(request.operation) > 3 || command.amount.ticks() == 0)
      return false;
    request.amount = command.amount;
    request.loan_limit = finance::lastQuarter(state, command.player).loanLimit;
    auto &player = state.players[command.player];
    const auto result = finance::FinanceService{}.apply(account(player), request);
    if (!result)
      return false;
    putAccount(player, result.account);
    return true;
  });
}

bool Game::tradeCash(const TradeCash &command) {
  return commit(command.player, [&](GameState &state) {
    if (!recipientOf(state, command.player, command.recipient) || command.amount.ticks() == 0)
      return false;
    auto &player = state.players[command.player];
    auto &recipient = state.players[command.recipient];
    const auto result =
        finance::GiftService{}.give(account(player), account(recipient), {command.amount});
    if (!result)
      return false;
    putAccount(player, result.donor);
    putAccount(recipient, result.recipient);
    return true;
  });
}

bool Game::tradeModule(const TradeModule &command) {
  return commit(command.player, [&](GameState &state) {
    if (!recipientOf(state, command.player, command.recipient) || command.module >= 40)
      return false; // unexplained: GAM-24
    auto &player = state.players[command.player];
    auto &recipient = state.players[command.recipient];
    const auto result = finance::GiftService{}.give_module(
        player.ready_stock(command.module), recipient.ready_stock(command.module));
    if (!result)
      return false;
    player.set_ready_stock(command.module, result.donor_stock);
    recipient.set_ready_stock(command.module, result.recipient_stock);
    return true;
  });
}

bool Game::tradeTechnology(const TradeTechnology &command) {
  return commit(command.player, [&](GameState &state) {
    if (!recipientOf(state, command.player, command.recipient) ||
        command.technology >= state.technologies.size())
      return false;
    auto &tech = state.technologies[command.technology];
    const finance::TechnologyLevel offered{
        tech.level_letter_opaque[command.player], tech.pad_34[command.player]};
    const finance::TechnologyLevel before{
        tech.level_letter_opaque[command.recipient], tech.pad_34[command.recipient]};
    const auto after = finance::GiftService{}.give_technology(before, offered);
    if (after.letter == before.letter && after.number == before.number)
      return false;
    tech.level_letter_opaque[command.recipient] = after.letter;
    tech.pad_34[command.recipient] = after.number;
    return true;
  });
}

} // namespace eos::game
