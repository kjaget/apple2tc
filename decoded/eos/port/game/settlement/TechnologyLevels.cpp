#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {

// Step 10 ($EB64, turn.md 4.3 step 10): per player, each technology's points are 5 per
// Enhancement and 20 per Breakthrough of its linked module types (up to the first
// kNoLinkedModule); P = ceil(points / linked) + progress; the letter rises by P / 100
// and progress = P mod 100; tech points are the sum of ((letter - 'A') * 100 +
// progress) * weight / 100. Then one news `62 01 t i $64 $64` with t = rand(16) and i =
// rand(4), the index of the technology's sentence (news.md 2.3 row 4).
void SettlementService::technologyLevels(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kTechnologyLevels);
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    auto &player = state.players[p];
    if (player.type == eos::model::PlayerType::kEmpty)
      continue;
    std::uint32_t tech = 0;
    for (auto &technology : state.technologies) {
      std::uint32_t points = 0;
      std::uint32_t linked = 0;
      for (const auto m : technology.modules) {
        if (m == eos::model::Technology::kNoLinkedModule)
          break;
        ++linked;
        if (eos::model::Player::has_commerce_tables(m)) {
          const std::size_t c = m - eos::model::Player::kFirstCommerceType;
          points += 5U * player.enhancements[c] + 20U * player.breakthroughs[c];
        }
      }
      std::uint32_t total = technology.level_progress[p];
      if (linked != 0)
        total += (points + linked - 1) / linked;
      std::uint32_t letter = technology.level_letter[p] + total / 100;
      std::uint32_t progress = total % 100;
      // A deliberate difference: the original does not stop the level here ($EC24-$EC57),
      // and its one-byte letter wraps.
      if (letter > 0xFF) {
        letter = 0xFF;
        progress = 99;
      }
      technology.level_letter[p] = static_cast<std::uint8_t>(letter);
      technology.level_progress[p] = static_cast<std::uint8_t>(progress);
      const std::int32_t level =
          (static_cast<std::int32_t>(technology.level_letter[p]) - 'A') * 100 +
          technology.level_progress[p];
      if (level > 0)
        tech += static_cast<std::uint32_t>(level) * technology.weight / 100;
    }
    player.tech_points = static_cast<std::uint16_t>(std::min<std::uint32_t>(tech, 0xFFFF));
  }
  // turn.md 4.3 step 10: news 62 01 rand(16) rand(4).
  const auto technology = rng.next(16, "technology-levels:news-technology");
  const auto sentence = rng.next(4, "technology-levels:news-sentence");
  (void)events::EventService::queue_news(
      state.news,
      events::kNewsTechnology,
      static_cast<std::uint8_t>(technology),
      static_cast<std::uint8_t>(sentence),
      events::kNewsRandomField,
      events::kNewsRandomField,
      rng);
}

} // namespace eos::game::settlement
