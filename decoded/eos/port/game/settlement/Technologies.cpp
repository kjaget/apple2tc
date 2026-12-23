#include "Settlement.hpp"

#include <algorithm>
#include <cstdint>

namespace eos::game::settlement {

// Step 5 ($E5CE, turn.md 4.3 step 5): value_prev = value_now; then 13 passes, each
// growing every technology by value_now = value_now * f / 10000 + 1 and lowering f by
// 20 while byte 2 of value_now (bits 8-15) is >= $2B. In each of the first 4 passes
// r = rand(96) re-draws the factor of technology r AND 15 (op 55) and queues news
// `62 08 t (q+2) $64 $64` (news.md 2.3 row 3); r >= 89 also re-draws $6F = rand(90).
// Op 55's rand bound is the spread of the technology loaded before the redrawn one. Each
// growth pass loads 15..0 and comes before the event, so that is technology 0 at every
// event, also after an earlier event of the same quarter ($E5FB-$E676, static; bounds
// observed). The technology growth option takes the redrawn technology's own spread instead.
// Port choices where the KB is silent: a factor is not lowered below 0.
// The technology growth option also has a floor (deliberate difference, user decision,
// 2026-12-23): at the end of the step a technology below 100.0 gets its factor raised, up to
// 10100. It mirrors the original's brake at $2B00 and turns a falling technology upward.
void SettlementService::technologies(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kTechnologies);
  for (auto &technology : state.technologies)
    technology.demand_previous = technology.demand;
  constexpr int kPasses = 13;
  constexpr int kEventPasses = 4;
  for (int pass = 0; pass < kPasses; ++pass) {
    std::size_t loadedLast = 0;
    for (std::size_t t = state.technologies.size(); t-- > 0;) {
      auto &technology = state.technologies[t];
      loadedLast = t;
      const auto grown =
          static_cast<std::uint64_t>(technology.demand) * technology.growth_factor / 10000U + 1U;
      technology.demand = static_cast<std::uint32_t>(std::min<std::uint64_t>(grown, 0xFFFFFFFFU));
      if (((technology.demand >> 8U) & 0xFFU) >= 0x2BU && technology.growth_factor >= 20)
        technology.growth_factor -= 20;
    }
    if (pass >= kEventPasses)
      continue;
    // turn.md 4.3 step 5: r = rand(96), technology r AND 15.
    const auto r = rng.next(96, "technologies:event");
    auto &chosen = state.technologies[r & 15U];
    const auto drawSpread =
        state.play.own_technology_spread ? chosen.spread : state.technologies[loadedLast].spread;
    const auto draw =
        drawGrowth(chosen.spread, drawSpread, kGrowthBase, state.play.growth_random, rng);
    chosen.growth_factor = draw.factor;
    (void)events::EventService::queue_news(
        state.news,
        events::kNewsMarkets,
        static_cast<std::uint8_t>(r & 15U),
        static_cast<std::uint8_t>(draw.trend + 2),
        events::kNewsRandomField,
        events::kNewsRandomField,
        rng);
    if (r >= 89)
      state.play.growth_random = static_cast<std::uint8_t>(rng.next(90, "technologies:base"));
  }
  if (!state.play.own_technology_spread)
    return;
  constexpr std::uint32_t kFloorDemand = 1000; // 100.0
  constexpr std::uint32_t kFloorStep = 13 * 20; // the brake of the 13 growth passes
  constexpr std::uint32_t kFloorFactor = 10100;
  for (auto &technology : state.technologies) {
    if (technology.demand < kFloorDemand && technology.growth_factor < kFloorFactor)
      technology.growth_factor = std::min(technology.growth_factor + kFloorStep, kFloorFactor);
  }
}

} // namespace eos::game::settlement
