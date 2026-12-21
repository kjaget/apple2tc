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
// label key names the row; the caption text is design text. A row whose rule
// is not ported has no value.
struct IncomeRow {
  std::string_view label;
  std::optional<eos::model::MegacreditDelta> value;
};

inline constexpr std::size_t kIncomeRows = 10;

// The 10 rows in screen order: last-quarter-cash, expected-earnings,
// actual-earnings, operating-expenses, profit-loss, this-quarter-cash,
// cash-now, savings, cash-to-loan, total-cash-available.
//
// Values (evidence: scenes-start.md 57; finance.md 4.5; Player fields in
// model/RecordTypes.hpp):
//   last-quarter-cash   stored field $F016 (observed)
//   cash-now            stored field $F012 (observed)
//   savings             stored field $F01A (observed)
//   cash-to-loan        loan room as the bank computes it, $D0F4 - $F01E, with
//                       the port's loan limit (finance.md 4.5, inferred)
// Not ported (no value): expected-earnings and actual-earnings (sums from
// routine D374, "not read" in finance.md 4.5), operating-expenses (needs the
// last-quarter module counts $F078, which the port does not keep),
// profit-loss and this-quarter-cash (both need the earnings), and
// total-cash-available ($D0FC: no formula in the KB).
[[nodiscard]] std::array<IncomeRow, kIncomeRows> incomeStatement(
    const Game &game,
    std::size_t player);

struct Bank {
  eos::model::Megacredits cash{};
  eos::model::Megacredits savings{};
  eos::model::Megacredits loans{};
  // Interest per quarter in percent: savings x107/100 and loans x110/100 at
  // each settlement (setup.md section 2, subsystems.md section 4 step 1).
  std::uint32_t savingsRate{};
  std::uint32_t loanRate{};
  // The interest the next settlement adds; empty when the product overflows.
  std::optional<eos::model::Megacredits> savingsInterestNext;
  std::optional<eos::model::Megacredits> loanInterestNext;
  // finance::FinanceService::loan_limit of (cash, last quarter cash) and
  // finance::available_loan_room, the values the bank command uses.
  eos::model::Megacredits loanLimit{};
  eos::model::Megacredits loanRoom{};
};

[[nodiscard]] Bank bank(const Game &game, std::size_t player);

} // namespace eos::game::queries
