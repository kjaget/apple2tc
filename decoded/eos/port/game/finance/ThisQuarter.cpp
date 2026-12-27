#include "ThisQuarter.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

#include "../settlement/Commerce.hpp"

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

// The use percent a type may get that the player had not in commerce last quarter.
std::int64_t likelyUse(
    const eos::state::GameState &state,
    std::size_t player,
    std::size_t m,
    std::int64_t count) {
  const std::size_t c = m - Player::kFirstCommerceType;
  std::array<std::int64_t, 4> counts{};
  std::array<std::uint8_t, 4> uses{};
  for (std::size_t p = 0; p < counts.size(); ++p) {
    const auto &other = state.players[p];
    counts[p] = std::max(0, other.module_count_prev[m] - other.research_count_prev[c]);
    uses[p] = other.use_percent[c];
  }
  counts[player] = count;
  uses[player] = settlement::usePercentOf(state, player, m);
  if (!settlement::shareDemand(state, m, counts, uses))
    return 0;
  return std::min<std::int64_t>(uses[player], 100);
}

} // namespace

ThisQuarterFigures thisQuarter(const eos::state::GameState &state, std::size_t player) {
  ThisQuarterFigures result;
  if (player >= state.players.size())
    return result;
  const auto &record = state.players[player];
  std::int64_t full = 0;
  std::int64_t atLastUse = 0;
  std::int64_t estimated = 0;
  for (std::size_t m = kFirstFigureModule; m <= kLastFigureModule; ++m) {
    const std::size_t c = m - Player::kFirstCommerceType;
    const std::int64_t count = record.module_count[m] - record.research_count[c];
    if (count <= 0)
      continue;
    const std::int64_t expect = count * record.charge[c].ticks();
    result.expect[m - kFirstFigureModule] = money(expect);
    full += expect;
    if (record.module_count_prev[m] > record.research_count_prev[c]) {
      atLastUse += expect * record.use_percent[c] / 100;
    } else {
      ++result.typesWithoutUse;
      estimated += expect * likelyUse(state, player, m, count) / 100;
    }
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
  result.incomeLikely = money(atLastUse + estimated);
  result.expenses = MegacreditDelta::from_ticks(expenses);
  return result;
}

} // namespace eos::game::finance
