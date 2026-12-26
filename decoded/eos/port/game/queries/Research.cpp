#include "Research.hpp"

#include <algorithm>

#include "../finance/LastQuarter.hpp"
#include "Commerce.hpp"
#include "Modules.hpp"

namespace eos::game::queries {
std::vector<ResearchRow> researchRows(const Game &game, std::size_t player) {
  std::vector<ResearchRow> rows;
  const auto &state = game.state();
  for (const auto m : commerceModuleTypes(game, player)) {
    const auto &record = state.players[player];
    const auto &definition = state.module_definitions[m];
    ResearchRow row;
    row.id = m;
    row.name = moduleName(game, m);
    row.count = record.research_count[m - eos::model::Player::kFirstCommerceType];
    row.opCostEach = definition.operating_cost;
    row.totalOp = timesCount(row.opCostEach, row.count);
    row.goal = record.research_goal[m - eos::model::Player::kFirstCommerceType];
    row.equalGoals = state.play.rules.equalGoals;
    row.sponsored = finance::isSponsored(state, player, m);
    if (eos::model::Player::has_commerce_tables(m)) {
      row.enhancements = record.enhancements[m - eos::model::Player::kFirstCommerceType];
      row.breakthroughs = record.breakthroughs[m - eos::model::Player::kFirstCommerceType];
    }
    rows.push_back(std::move(row));
  }
  return rows;
}

ResearchTotals researchTotals(const std::vector<ResearchRow> &rows) {
  ResearchTotals all;
  std::uint64_t cost = 0, sponsored = 0;
  for (const auto &row : rows) {
    all.count += row.count;
    (row.sponsored ? sponsored : cost) += row.totalOp.ticks();
    all.enhancements += row.enhancements.value_or(0);
    all.breakthroughs += row.breakthroughs.value_or(0);
  }
  constexpr std::uint64_t kMost = eos::model::Megacredits::max().ticks();
  all.cost = eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(std::min(cost, kMost)));
  all.sponsored = eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(std::min(sponsored, kMost)));
  return all;
}

} // namespace eos::game::queries
