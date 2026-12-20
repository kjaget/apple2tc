#include "Finance.hpp"

#include <limits>

namespace eos::game::finance {
namespace {

FinanceResult rejected(BankAccount account, FinanceError error) noexcept {
  return {account, {}, {}, {}, error};
}

}  // namespace

eos::model::Megacredits loan_limit_for(
    eos::model::MegacreditDelta profit) noexcept {
  constexpr eos::model::Megacredits kMinimum =
      eos::model::Megacredits::from_ticks_unchecked(constants::kLoanLimitMinimumTicks);
  if (profit.ticks() <= 0) {
    return kMinimum;
  }
  const eos::model::Megacredits amount = eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(profit.ticks() / constants::kLoanLimitProfitDivisor));
  return amount > kMinimum ? amount : kMinimum;
}

eos::model::Megacredits available_loan_room(
    eos::model::Megacredits limit, eos::model::Megacredits loans) noexcept {
  const auto result = limit.checked_subtract(loans);
  return result ? result.value : eos::model::Megacredits{};
}

FinanceError affordability(eos::model::Megacredits available,
                           eos::model::Megacredits required) noexcept {
  return available >= required ? FinanceError::kNone
                               : FinanceError::kInsufficientCash;
}

eos::model::MegacreditDelta profit(const Income &income) noexcept {
  return income.revenue - income.expenses;
}

FinanceResult FinanceService::apply(BankAccount account,
                                    const BankCommand &command) const noexcept {
  switch (command.operation) {
    case BankOperation::kDeposit: {
      if (affordability(account.cash, command.amount) !=
          FinanceError::kNone) {
        return rejected(account, FinanceError::kInsufficientCash);
      }
      auto cash = account.cash.checked_subtract(command.amount);
      auto savings = account.savings.checked_add(command.amount);
      if (!savings) {
        return rejected(account, FinanceError::kMoneyOverflow);
      }
      account.cash = cash.value;
      account.savings = savings.value;
      return {account,
              eos::model::MegacreditDelta::from_ticks(
                  -static_cast<std::int64_t>(command.amount.ticks())),
              eos::model::MegacreditDelta::from_ticks(command.amount.ticks()),
              {}, FinanceError::kNone};
    }
    case BankOperation::kWithdraw: {
      if (affordability(account.savings, command.amount) !=
          FinanceError::kNone) {
        return rejected(account, FinanceError::kInsufficientSavings);
      }
      auto savings = account.savings.checked_subtract(command.amount);
      auto cash = account.cash.checked_add(command.amount);
      if (!cash) {
        return rejected(account, FinanceError::kMoneyOverflow);
      }
      account.savings = savings.value;
      account.cash = cash.value;
      return {account,
              eos::model::MegacreditDelta::from_ticks(command.amount.ticks()),
              eos::model::MegacreditDelta::from_ticks(
                  -static_cast<std::int64_t>(command.amount.ticks())),
              {}, FinanceError::kNone};
    }
    case BankOperation::kPayLoan: {
      if (affordability(account.cash, command.amount) !=
              FinanceError::kNone ||
          affordability(account.loans, command.amount) !=
              FinanceError::kNone) {
        return rejected(
            account,
            account.cash < command.amount ? FinanceError::kInsufficientCash
                                          : FinanceError::kInsufficientLoans);
      }
      auto cash = account.cash.checked_subtract(command.amount);
      if (!cash) {
        return rejected(account, FinanceError::kInsufficientCash);
      }
      auto loans = account.loans.checked_subtract(command.amount);
      if (!loans) {
        return rejected(account, FinanceError::kInsufficientLoans);
      }
      account.cash = cash.value;
      account.loans = loans.value;
      return {account,
              eos::model::MegacreditDelta::from_ticks(
                  -static_cast<std::int64_t>(command.amount.ticks())),
              {},
              eos::model::MegacreditDelta::from_ticks(
                  -static_cast<std::int64_t>(command.amount.ticks())),
              FinanceError::kNone};
    }
    case BankOperation::kMakeLoan: {
      if (available_loan_room(command.loan_limit, account.loans) <
          command.amount) {
        return rejected(account, FinanceError::kLoanLimit);
      }
      auto cash = account.cash.checked_add(command.amount);
      auto loans = account.loans.checked_add(command.amount);
      if (!cash || !loans) {
        return rejected(account, FinanceError::kMoneyOverflow);
      }
      account.cash = cash.value;
      account.loans = loans.value;
      return {account,
              eos::model::MegacreditDelta::from_ticks(command.amount.ticks()),
              {},
              eos::model::MegacreditDelta::from_ticks(command.amount.ticks()),
              FinanceError::kNone};
    }
  }
  return rejected(account, FinanceError::kMoneyOverflow);
}

FinanceResult FinanceService::apply_charge(
    BankAccount account, eos::model::Megacredits price) const noexcept {
  auto cash = account.cash.checked_subtract(price);
  if (!cash) {
    return rejected(account, FinanceError::kInsufficientCash);
  }
  account.cash = cash.value;
  return {account,
          eos::model::MegacreditDelta::from_ticks(
              -static_cast<std::int64_t>(price.ticks())),
          {}, {}, FinanceError::kNone};
}

FinanceResult FinanceService::purchase(
    BankAccount account, eos::model::Megacredits price) const noexcept {
  if (affordability(account.cash, price) != FinanceError::kNone) {
    return rejected(account, FinanceError::kInsufficientCash);
  }
  return apply_charge(account, price);
}

eos::model::Megacredits FinanceService::loan_limit(
    const Income &income) const noexcept {
  return loan_limit_for(profit(income));
}

CashGiftResult GiftService::give(BankAccount donor, BankAccount recipient,
                                const TradeCashCommand &command) const noexcept {
  if (command.recipient_is_donor) {
    return {donor, donor, FinanceError::kNone};
  }
  if (affordability(donor.cash, command.amount) != FinanceError::kNone) {
    return {donor, recipient, FinanceError::kInsufficientCash};
  }
  auto cash = donor.cash.checked_subtract(command.amount);
  if (!cash) {
    return {donor, recipient, FinanceError::kInsufficientCash};
  }
  auto received = recipient.cash.checked_add(command.amount);
  if (!received) {
    return {donor, recipient, FinanceError::kMoneyOverflow};
  }
  donor.cash = cash.value;
  recipient.cash = received.value;
  return {donor, recipient, FinanceError::kNone};
}

ModuleGiftResult GiftService::give_module(std::uint16_t donor_stock,
                                         std::uint16_t recipient_stock) const
    noexcept {
  if (donor_stock == 0) {
    return {donor_stock, recipient_stock, FinanceError::kInsufficientStock};
  }
  if (recipient_stock == std::numeric_limits<std::uint16_t>::max()) {
    return {donor_stock, recipient_stock, FinanceError::kMoneyOverflow};
  }
  return {static_cast<std::uint16_t>(donor_stock - 1),
          static_cast<std::uint16_t>(recipient_stock + 1),
          FinanceError::kNone};
}

bool TechnologyLevel::lower_than(TechnologyLevel other) const noexcept {
  return letter < other.letter ||
         (letter == other.letter && number < other.number);
}

TechnologyLevel GiftService::give_technology(
    TechnologyLevel recipient, TechnologyLevel offered) const noexcept {
  return recipient.lower_than(offered) ? offered : recipient;
}

}  // namespace eos::game::finance
