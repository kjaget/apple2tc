#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 11 ($EC95, turn.md 4.3 step 11; news.md 2.3 row 5), only when Sponsors ($0019) is
// on, players p = 3..0: t = rand(16); S = ((sum of t's 4 letters - 260) * 100 + sum of its
// 4 progress + 20) / 2; when (letter[p] - 'A') * 100 + progress[p] >= S, t's sponsor (+$2D)
// = p and news `62 02 (16p + t) (t AND 3) $64 $64`. An empty slot draws too ($EC95-$ED3E,
// static).
void SettlementService::sponsors(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kSponsors);
  if (!state.play.sponsors)
    return;
  for (std::size_t p = state.players.size(); p-- > 0;) {
    // turn.md 4.3 step 11: t = rand(16).
    const auto t = rng.next(16, "sponsors:technology") & 15U;
    auto &technology = state.technologies[t];
    std::int32_t letters = 0;
    std::int32_t progress = 0;
    for (std::size_t i = 0; i < 4; ++i) {
      letters += technology.level_letter[i];
      progress += technology.level_progress[i];
    }
    const std::int32_t threshold = ((letters - 260) * 100 + progress + 20) / 2;
    const std::int32_t level = (static_cast<std::int32_t>(technology.level_letter[p]) - 'A') * 100 +
        technology.level_progress[p];
    if (level < threshold)
      continue;
    technology.sponsor = static_cast<std::uint8_t>(p);
    (void)events::EventService::queue_news(
        state.news,
        events::kNewsSponsor,
        static_cast<std::uint8_t>(16U * p + t),
        static_cast<std::uint8_t>(t & 3U),
        events::kNewsRandomField,
        events::kNewsRandomField,
        rng);
  }
}

} // namespace eos::game::settlement
