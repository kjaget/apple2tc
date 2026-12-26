#include "Finance.hpp"

#include "../GameConstants.hpp"
#include "../finance/Finance.hpp"
#include "../finance/LastQuarter.hpp"

namespace eos::game::queries {
namespace {

using eos::model::MegacreditDelta;
using eos::model::Megacredits;

MegacreditDelta delta(Megacredits value) {
  return MegacreditDelta::from_ticks(static_cast<std::int64_t>(value.ticks()));
}

std::uint32_t percent(constants::Rate rate) {
  return rate.numerator * 100U / rate.denominator - 100U;
}

// What the next settlement adds: less than the rate gives when the amount would pass
// Megacredits::max().
Megacredits interestOf(Megacredits amount, constants::Rate rate) {
  const auto grown = amount.multiply_rate_held(rate.numerator, rate.denominator);
  return Megacredits::from_ticks_unchecked(grown.ticks() - amount.ticks());
}

} // namespace

Bank bank(const Game &game, std::size_t player) {
  Bank result;
  result.savingsRate = percent(constants::kSavingsInterest);
  result.loanRate = percent(constants::kLoanInterest);
  if (player >= game.state().players.size())
    return result;
  const auto &record = game.state().players[player];
  result.cash = record.cash;
  result.savings = record.savings;
  result.loans = record.loans;
  result.savingsInterestNext = interestOf(result.savings, constants::kSavingsInterest);
  result.loanInterestNext = interestOf(result.loans, constants::kLoanInterest);
  const auto figures = finance::lastQuarter(game.state(), player);
  result.loanLimit = figures.loanLimit;
  result.loanRoom = figures.loanRoom;
  return result;
}

Expenses expenses(const Game &game, std::size_t player) {
  const auto figures = finance::lastQuarter(game.state(), player);
  return {figures.commerceCost, figures.researchCost, figures.stationCost};
}

std::array<IncomeRow, kIncomeRows> incomeStatement(const Game &game, std::size_t player) {
  std::array<IncomeRow, kIncomeRows> rows{{
      {"last-quarter-cash", std::nullopt},
      {"expected-earnings", std::nullopt},
      {"actual-earnings", std::nullopt},
      {"operating-expenses", std::nullopt},
      {"profit-loss", std::nullopt},
      {"this-quarter-cash", std::nullopt},
      {"cash-now", std::nullopt},
      {"savings", std::nullopt},
      {"cash-to-loan", std::nullopt},
      {"total-cash-available", std::nullopt},
  }};
  if (player >= game.state().players.size())
    return rows;
  const auto &record = game.state().players[player];
  const auto figures = finance::lastQuarter(game.state(), player);
  rows[0].value = delta(record.last_quarter_cash);
  rows[1].value = delta(figures.expected);
  rows[2].value = delta(figures.actual);
  rows[3].value = figures.expenses;
  rows[4].value = figures.profit;
  rows[5].value = delta(figures.thisQuarterCash);
  rows[6].value = delta(record.cash);
  rows[7].value = delta(record.savings);
  rows[8].value = delta(figures.loanRoom);
  rows[9].value = delta(figures.totalCash);
  return rows;
}

} // namespace eos::game::queries
