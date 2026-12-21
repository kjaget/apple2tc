#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 12 ($ED46, turn.md 4.3 step 12, HT8; news.md 2.3 row 6). Only the tail is ported:
// players p = 3..0, when the 32-bit cash is negative, loan -= cash, news `62 09 p i $64 $64`
// with i = rand(4), cash = 0. The upkeep before it (op_cost per module, op 59's sponsor
// refunds, module_count_prev) is not ported (kb/notes/port-gaps.md), so the cash only goes
// negative when it already was.
void SettlementService::upkeep(SettlementState &state, eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kUpkeep);
  for (std::size_t p = state.players.size(); p-- > 0;) {
    auto &account = state.players[p].account;
    if (state.players[p].empty || static_cast<std::int32_t>(account.cash.ticks()) >= 0)
      continue;
    const std::uint32_t owed = 0U - account.cash.ticks();
    account.loans = eos::model::Megacredits::from_ticks_unchecked(account.loans.ticks() + owed);
    const auto sentence = rng.next(4, "upkeep:news-sentence");
    (void)events::EventService::queue_news(
        state.news,
        events::kNewsLoan,
        static_cast<std::uint8_t>(p),
        static_cast<std::uint8_t>(sentence),
        events::kNewsRandomField,
        events::kNewsRandomField,
        rng);
    account.cash = eos::model::Megacredits{};
  }
}

} // namespace eos::game::settlement
