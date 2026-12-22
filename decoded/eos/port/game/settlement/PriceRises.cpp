#include "Settlement.hpp"

namespace eos::game::settlement {

namespace {

// price * (base + rand(1000)) / 10000. The product is taken in 64 bits and the result
// kept to 32 (port choice: the width of the original's product is not in the KB).
eos::model::Megacredits raised(
    eos::model::Megacredits price,
    std::uint32_t base,
    eos::model::RandomSource &rng,
    const char *label) {
  const std::uint64_t factor = base + rng.next(1000, label);
  return eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(price.ticks() * factor / 10000U));
}

} // namespace

// Step 13 ($EDE7, turn.md 4.3 step 13; news.md 2.3 row 7), modules m = 38..0: op_cost of
// last quarter = op_cost; rand(100) < 5: op_cost = op_cost * (12000 + rand(1000)) / 10000,
// i = rand(4), news `62 05 m i $64 $64`; then rand(100) < 5: cost = cost * (11000 +
// rand(1000)) / 10000, i = rand(4), news `62 06 m i $64 $64`. Prices only rise.
void SettlementService::priceRises(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kPriceRises);
  constexpr std::size_t kLastModule = 38;
  constexpr std::uint32_t kChance = 5;
  for (std::size_t m = kLastModule + 1; m-- > 0;) {
    auto &prices = state.module_definitions[m];
    prices.operating_cost_last = prices.operating_cost;
    if (rng.next(100, "price-rises:op-cost") < kChance) {
      prices.operating_cost =
          raised(prices.operating_cost, 12000, rng, "price-rises:op-cost-factor");
      const auto sentence = rng.next(4, "price-rises:op-cost-sentence");
      (void)events::EventService::queue_news(
          state.news,
          events::kNewsOpCostRise,
          static_cast<std::uint8_t>(m),
          static_cast<std::uint8_t>(sentence),
          events::kNewsRandomField,
          events::kNewsRandomField,
          rng);
    }
    if (rng.next(100, "price-rises:cost") < kChance) {
      prices.purchase_price = raised(prices.purchase_price, 11000, rng, "price-rises:cost-factor");
      const auto sentence = rng.next(4, "price-rises:cost-sentence");
      (void)events::EventService::queue_news(
          state.news,
          events::kNewsCostRise,
          static_cast<std::uint8_t>(m),
          static_cast<std::uint8_t>(sentence),
          events::kNewsRandomField,
          events::kNewsRandomField,
          rng);
    }
  }
}

} // namespace eos::game::settlement
