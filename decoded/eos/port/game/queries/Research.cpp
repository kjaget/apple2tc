#include "Research.hpp"

#include <algorithm>

#include "Calendar.hpp"
#include "Commerce.hpp"
#include "Modules.hpp"

namespace eos::game::queries {
namespace {

// Op 59 ($DA2D, activities.md R13): types 9-27 only. A technology record holds its sponsor's
// player number at +$2D (100 = none). Same rule as the refund in settlement/Upkeep.cpp.
bool isSponsored(const eos::state::GameState &state, std::size_t player, std::size_t module) {
  constexpr std::size_t kLastSponsoredType = 27;
  if (module < eos::model::Player::kFirstCommerceType || module > kLastSponsoredType)
    return false;
  return std::any_of(state.technologies.begin(), state.technologies.end(), [&](const auto &t) {
    return t.const_64 == player &&
        std::find(t.ids_opaque.begin(), t.ids_opaque.end(), module) != t.ids_opaque.end();
  });
}

} // namespace

std::vector<ResearchRow> researchRows(const Game &game, std::size_t player) {
  std::vector<ResearchRow> rows;
  const auto &state = game.state();
  for (const auto m : commerceModuleTypes(game, player)) {
    const auto &record = state.players[player];
    const auto &definition = state.module_definitions[m];
    ResearchRow row;
    row.id = m;
    row.name = nameText(definition.name.bytes);
    row.count = record.research_count(m);
    row.opCostEach = definition.operating_cost;
    row.totalOp = timesCount(row.opCostEach, row.count);
    row.goal = record.research_goal[m - eos::model::Player::kFirstCommerceType];
    row.sponsored = isSponsored(state, player, m);
    if (eos::model::Player::has_commerce_tables(m)) {
      row.enhancements = record.enhancements(m);
      row.breakthroughs = record.breakthroughs(m);
    }
    rows.push_back(std::move(row));
  }
  return rows;
}

} // namespace eos::game::queries
