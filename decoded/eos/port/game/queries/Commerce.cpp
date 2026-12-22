#include "Commerce.hpp"

#include <algorithm>
#include <limits>

#include "../finance/LastQuarter.hpp"
#include "Modules.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
namespace {

constexpr std::size_t kFirstType = 9;
constexpr std::size_t kLastType = 27;

} // namespace

std::vector<std::size_t> commerceModuleTypes(const Game &game, std::size_t player) {
  std::vector<std::size_t> result;
  if (player >= game.state().players.size())
    return result;
  for (std::size_t m = kFirstType; m <= kLastType; ++m) {
    if (moduleAvailable(game, player, m) || !stationsHolding(game, player, m).empty())
      result.push_back(m);
  }
  return result;
}

std::vector<CommerceRow> commerceRows(const Game &game, std::size_t player) {
  std::vector<CommerceRow> rows;
  const auto &state = game.state();
  const auto figures = finance::lastQuarter(state, player);
  const auto now = finance::thisQuarter(state, player);
  for (const auto m : commerceModuleTypes(game, player)) {
    const auto &record = state.players[player];
    const auto &definition = state.module_definitions[m];
    CommerceRow row;
    row.id = m;
    row.name = moduleName(game, m);
    const std::size_t owned = record.module_count[m];
    const std::size_t research = record.research_count[m - eos::model::Player::kFirstCommerceType];
    row.count = owned > research ? owned - research : 0;
    row.expectNow = now.expect[m - finance::kFirstFigureModule];
    const std::size_t ownedLast = record.module_count_prev[m];
    const std::size_t researchLast =
        record.research_count_prev[m - eos::model::Player::kFirstCommerceType];
    row.countLast = ownedLast > researchLast ? ownedLast - researchLast : 0;
    row.usePercent = record.use_percent[m - eos::model::Player::kFirstCommerceType];
    row.charge = record.charge[m - eos::model::Player::kFirstCommerceType];
    row.chargedLast = record.charge_last_quarter[m - eos::model::Player::kFirstCommerceType];
    row.opCostEach = definition.operating_cost;
    // Every listed id is within the figure modules.
    const auto &last = figures.modules[m - finance::kFirstFigureModule];
    row.totalOp = last.totalOp;
    row.expect = last.expect;
    row.receive = last.receive;
    row.profit = last.profit;
    rows.push_back(std::move(row));
  }
  return rows;
}

finance::ThisQuarterFigures projection(const Game &game, std::size_t player) {
  return finance::thisQuarter(game.state(), player);
}

} // namespace eos::game::queries
