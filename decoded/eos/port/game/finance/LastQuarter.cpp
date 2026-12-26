#include "LastQuarter.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>

#include "Finance.hpp"

namespace eos::game::finance {
namespace {

using eos::model::MegacreditDelta;
using eos::model::Megacredits;

// Clamped to what a Megacredits holds: below 0 gives 0.
Megacredits money(std::int64_t ticks) {
  constexpr std::int64_t kMax = std::numeric_limits<std::uint32_t>::max();
  return Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(std::clamp<std::int64_t>(ticks, 0, kMax)));
}

} // namespace

bool isSponsored(const eos::state::GameState &state, std::size_t player, std::size_t module) {
  if (module < kFirstFigureModule || module > kLastFigureModule)
    return false;
  return std::any_of(state.technologies.begin(), state.technologies.end(), [&](const auto &t) {
    return t.sponsor == player &&
        std::find(t.modules.begin(), t.modules.end(), module) != t.modules.end();
  });
}

LastQuarterFigures lastQuarter(const eos::state::GameState &state, std::size_t player) {
  LastQuarterFigures result;
  if (player >= state.players.size())
    return result;
  const auto &record = state.players[player];
  std::int64_t expected = 0;
  std::int64_t actual = 0;
  std::int64_t expenses = 0;
  std::int64_t commerce = 0;
  std::int64_t labs = 0;
  for (std::size_t m = kFirstFigureModule; m <= kLastFigureModule; ++m) {
    const std::int64_t owned = record.module_count_prev[m];
    const std::int64_t research =
        record.research_count_prev[m - eos::model::Player::kFirstCommerceType];
    const std::int64_t count = std::max<std::int64_t>(owned - research, 0);
    const auto expect = money(
        count * record.charge_last_quarter[m - eos::model::Player::kFirstCommerceType].ticks());
    const auto receive = money(
        static_cast<std::int64_t>(expect.ticks()) *
        record.use_percent[m - eos::model::Player::kFirstCommerceType] / 100);
    const auto totalOp = money(count * state.module_definitions[m].operating_cost_last.ticks());
    result.modules[m - kFirstFigureModule] = {expect, receive, totalOp, receive - totalOp};
    expected += expect.ticks();
    actual += receive.ticks();
    commerce += totalOp.ticks();
    if (!isSponsored(state, player, m))
      labs += research * state.module_definitions[m].operating_cost_last.ticks();
  }
  const auto types = std::min(record.module_count_prev.size(), state.module_definitions.size());
  for (std::size_t m = 0; m < types; ++m) {
    const std::int64_t cost = state.module_definitions[m].operating_cost_last.ticks();
    expenses += record.module_count_prev[m] * cost;
    // Differs from the original on purpose (LastQuarter.hpp): it takes the research count of
    // now, so its refund can exceed the cost (kb/notes/finance.md 4.5).
    if (isSponsored(state, player, m))
      expenses -= record.research_count_prev[m - eos::model::Player::kFirstCommerceType] * cost;
  }
  result.expected = money(expected);
  result.actual = money(actual);
  result.expenses = MegacreditDelta::from_ticks(expenses);
  result.commerceCost = MegacreditDelta::from_ticks(commerce);
  result.researchCost = MegacreditDelta::from_ticks(labs);
  result.stationCost = MegacreditDelta::from_ticks(expenses - commerce - labs);
  result.profit = MegacreditDelta::from_ticks(actual - expenses);
  result.thisQuarterCash =
      money(static_cast<std::int64_t>(record.last_quarter_cash.ticks()) + result.profit.ticks());
  result.loanLimit = loan_limit_for(result.profit);
  result.loanRoom = available_loan_room(result.loanLimit, record.loans);
  result.totalCash = money(
      static_cast<std::int64_t>(record.cash.ticks()) + record.savings.ticks() +
      result.loanRoom.ticks());
  return result;
}

} // namespace eos::game::finance
