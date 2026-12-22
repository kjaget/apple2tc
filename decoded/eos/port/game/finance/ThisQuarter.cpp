#include "ThisQuarter.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace eos::game::finance {
namespace {

using eos::model::MegacreditDelta;
using eos::model::Megacredits;
using eos::model::Player;

Megacredits money(std::int64_t ticks) {
  constexpr std::int64_t kMax = std::numeric_limits<std::uint32_t>::max();
  return Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(std::clamp<std::int64_t>(ticks, 0, kMax)));
}

} // namespace

ThisQuarterFigures thisQuarter(const eos::state::GameState &state, std::size_t player) {
  ThisQuarterFigures result;
  if (player >= state.players.size())
    return result;
  const auto &record = state.players[player];
  std::int64_t full = 0;
  std::int64_t atLastUse = 0;
  for (std::size_t m = kFirstFigureModule; m <= kLastFigureModule; ++m) {
    const std::size_t c = m - Player::kFirstCommerceType;
    const std::int64_t count = record.module_count[m] - record.research_count[c];
    if (count <= 0)
      continue;
    const std::int64_t expect = count * record.charge[c].ticks();
    result.expect[m - kFirstFigureModule] = money(expect);
    full += expect;
    if (record.module_count_prev[m] > record.research_count_prev[c])
      atLastUse += expect * record.use_percent[c] / 100;
    else
      ++result.typesWithoutUse;
  }
  std::int64_t expenses = 0;
  const auto types = std::min(record.module_count.size(), state.module_definitions.size());
  for (std::size_t m = 0; m < types; ++m) {
    const auto &definition = state.module_definitions[m];
    expenses += static_cast<std::int64_t>(record.module_count[m]) *
        definition.operating_cost.ticks();
    // The refund is at last quarter's cost, as in the settlement.
    if (isSponsored(state, player, m))
      expenses -= static_cast<std::int64_t>(
                      record.research_count[m - Player::kFirstCommerceType]) *
          definition.operating_cost_last.ticks();
  }
  result.incomeAtFullUse = money(full);
  result.incomeAtLastUse = money(atLastUse);
  result.expenses = MegacreditDelta::from_ticks(expenses);
  return result;
}

} // namespace eos::game::finance
