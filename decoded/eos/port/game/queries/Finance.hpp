#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

namespace eos::game::queries {

// One line of the Income Summary (screen 57, scenes-start.md section 2). The
// label key names the row; the caption text is design text.
struct IncomeRow {
  std::string_view label;
  std::optional<eos::model::MegacreditDelta> value;
};

inline constexpr std::size_t kIncomeRows = 10;

// The 10 rows in screen order: last-quarter-cash, expected-earnings,
// actual-earnings, operating-expenses, profit-loss, this-quarter-cash,
// cash-now, savings, cash-to-loan, total-cash-available. Every row of a player has a
// value: the stored cash and savings, and the figures of finance::lastQuarter.
[[nodiscard]] std::array<IncomeRow, kIncomeRows> incomeStatement(
    const Game &game,
    std::size_t player);

// Where last quarter's operating expenses went; the parts add up to the row
// operating-expenses.
struct Expenses {
  eos::model::MegacreditDelta commerce{}; // the modules in commerce
  eos::model::MegacreditDelta research{}; // the modules in research, but for the sponsored
  eos::model::MegacreditDelta stations{}; // all others: what keeps the stations running
};
[[nodiscard]] Expenses expenses(const Game &game, std::size_t player);

struct Bank {
  eos::model::Megacredits cash{};
  eos::model::Megacredits savings{};
  eos::model::Megacredits loans{};
  // Interest per quarter in percent: savings x107/100 and loans x110/100 at
  // each settlement (setup.md section 2, subsystems.md section 4 step 1).
  std::uint32_t savingsRate{};
  std::uint32_t loanRate{};
  // The interest the next settlement adds (less at the money limit). Always set.
  std::optional<eos::model::Megacredits> savingsInterestNext;
  std::optional<eos::model::Megacredits> loanInterestNext;
  // loanLimit and loanRoom of finance::lastQuarter, the values the bank command uses.
  eos::model::Megacredits loanLimit{};
  eos::model::Megacredits loanRoom{};
};

[[nodiscard]] Bank bank(const Game &game, std::size_t player);

} // namespace eos::game::queries
