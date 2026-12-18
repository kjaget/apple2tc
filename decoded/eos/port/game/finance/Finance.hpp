#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/Megacredits.hpp"

namespace eos::game::finance {

enum class FinanceError {
  kNone,
  kInsufficientCash,
  kInsufficientSavings,
  kInsufficientLoans,
  kLoanLimit,
  kInsufficientStock,
  kMoneyOverflow,
  kNoRecipient,
};

enum class BankOperation {
  kDeposit,
  kWithdraw,
  kPayLoan,
  kMakeLoan,
};

struct BankAccount {
  eos::model::Megacredits cash{eos::model::Megacredits::from_ticks_unchecked(0)};
  eos::model::Megacredits savings{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  eos::model::Megacredits loans{eos::model::Megacredits::from_ticks_unchecked(0)};
};

struct BankCommand {
  BankOperation operation{BankOperation::kDeposit};
  eos::model::Megacredits amount{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  eos::model::Megacredits loan_limit{
      eos::model::Megacredits::from_ticks_unchecked(500)};
};

struct FinanceResult {
  BankAccount account;
  eos::model::MegacreditDelta cash_delta{
      eos::model::MegacreditDelta::from_ticks(0)};
  eos::model::MegacreditDelta savings_delta{
      eos::model::MegacreditDelta::from_ticks(0)};
  eos::model::MegacreditDelta loan_delta{
      eos::model::MegacreditDelta::from_ticks(0)};
  FinanceError error{FinanceError::kNone};

  [[nodiscard]] explicit operator bool() const noexcept {
    return error == FinanceError::kNone;
  }
};

struct Income {
  eos::model::Megacredits revenue{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  eos::model::Megacredits expenses{
      eos::model::Megacredits::from_ticks_unchecked(0)};
};

[[nodiscard]] eos::model::Megacredits loan_limit_for(
    eos::model::MegacreditDelta profit) noexcept;
[[nodiscard]] eos::model::Megacredits available_loan_room(
    eos::model::Megacredits limit, eos::model::Megacredits loans) noexcept;
[[nodiscard]] FinanceError affordability(
    eos::model::Megacredits available,
    eos::model::Megacredits required) noexcept;
[[nodiscard]] eos::model::MegacreditDelta profit(const Income &income) noexcept;

class FinanceService {
 public:
  [[nodiscard]] FinanceResult apply(BankAccount account,
                                    const BankCommand &command) const noexcept;
  [[nodiscard]] FinanceResult apply_charge(BankAccount account,
                                           eos::model::Megacredits price) const
      noexcept;
  [[nodiscard]] FinanceResult purchase(BankAccount account,
                                       eos::model::Megacredits price) const
      noexcept;
  [[nodiscard]] eos::model::Megacredits loan_limit(
      const Income &income) const noexcept;
};

struct TradeCashCommand {
  eos::model::Megacredits amount{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  bool recipient_is_donor{};
};

struct CashGiftResult {
  BankAccount donor;
  BankAccount recipient;
  FinanceError error{FinanceError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == FinanceError::kNone;
  }
};

struct ModuleGiftResult {
  std::uint16_t donor_stock{};
  std::uint16_t recipient_stock{};
  FinanceError error{FinanceError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == FinanceError::kNone;
  }
};

struct TechnologyLevel {
  std::uint8_t letter{'A'};
  std::uint8_t number{};
  [[nodiscard]] bool lower_than(TechnologyLevel other) const noexcept;
};

class GiftService {
 public:
  [[nodiscard]] CashGiftResult give(BankAccount donor, BankAccount recipient,
                                   const TradeCashCommand &command) const
      noexcept;
  [[nodiscard]] ModuleGiftResult give_module(std::uint16_t donor_stock,
                                             std::uint16_t recipient_stock) const
      noexcept;
  [[nodiscard]] TechnologyLevel give_technology(
      TechnologyLevel recipient, TechnologyLevel offered) const noexcept;
};

}  // namespace eos::game::finance
