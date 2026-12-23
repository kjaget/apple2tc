#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {
namespace {

// Op 59 ($DA2D, settlement-detail.md 3.4 2b, static) refunds only these module types.
constexpr std::size_t kFirstRefundedType = 9;
constexpr std::size_t kLastRefundedType = 27;

bool sponsorsTechnologyOf(
    const eos::state::GameState &state,
    std::size_t player,
    std::size_t module) {
  return std::any_of(state.technologies.begin(), state.technologies.end(), [&](const auto &t) {
    return t.sponsor == player &&
        std::find(t.modules.begin(), t.modules.end(), module) != t.modules.end();
  });
}

} // namespace

// Step 12 ($ED46, settlement-detail.md 3.4, static; news.md 2.3 row 6), players p = 3..0 of
// every type:
// - for m = 39..0, cash -= module_count x op_cost (32 bit, wrapping); then, for m = 9..27,
//   when p sponsors a technology linked to m, cash += research_count x op_cost of last
//   quarter (op 59, once per module);
// - module_count_prev = module_count;
// - when bit 31 of cash is set: loan -= cash, news `62 09 p i $64 $64` with i = rand(4),
//   cash = 0. The loan is held at Megacredits::max(), where the original's 32 bits wrap.
void SettlementService::upkeep(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kUpkeep);
  for (std::size_t p = state.players.size(); p-- > 0;) {
    auto &player = state.players[p];
    std::uint32_t cash = player.cash.ticks();
    for (std::size_t m = player.module_count.size(); m-- > 0;) {
      cash -= player.module_count[m] * state.module_definitions[m].operating_cost.ticks();
      if (m >= kFirstRefundedType && m <= kLastRefundedType && sponsorsTechnologyOf(state, p, m))
        cash += player.research_count[m - eos::model::Player::kFirstCommerceType] *
            state.module_definitions[m].operating_cost_last.ticks();
    }
    player.cash = eos::model::Megacredits::from_ticks_unchecked(cash);
    player.module_count_prev = player.module_count;
    if (static_cast<std::int32_t>(cash) >= 0)
      continue;
    // cash is negative here: 0 - cash is what is missing.
    player.loans = player.loans.add_held(eos::model::Megacredits::from_ticks_unchecked(0U - cash));
    const auto sentence = rng.next(4, "upkeep:news-sentence");
    (void)events::EventService::queue_news(
        state.news,
        events::kNewsLoan,
        static_cast<std::uint8_t>(p),
        static_cast<std::uint8_t>(sentence),
        events::kNewsRandomField,
        events::kNewsRandomField,
        rng);
    player.cash = eos::model::Megacredits{};
  }
}

} // namespace eos::game::settlement
