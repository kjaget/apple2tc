#include "Settlement.hpp"

#include <algorithm>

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

// cost * 10000 / (base + rand(1000)), rounded down, the inverse of raised(), and not below
// leastCost % of `first` (rounded up, so that it is never under that share). False, with
// `cost` unchanged, when that is not below the cost now.
bool lowered(
    eos::model::Megacredits &cost,
    eos::model::Megacredits first,
    std::uint32_t leastCost,
    std::uint32_t base,
    eos::model::RandomSource &rng,
    const char *label) {
  const std::uint64_t divisor = base + rng.next(1000, label);
  const std::uint64_t least = (std::uint64_t{first.ticks()} * leastCost + 99U) / 100U;
  const std::uint64_t result = std::max(std::uint64_t{cost.ticks()} * 10000U / divisor, least);
  if (result >= cost.ticks())
    return false;
  cost = eos::model::Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(result));
  return true;
}

} // namespace

// Step 13 ($EDE7, turn.md 4.3 step 13; news.md 2.3 row 7), modules m = 38..0: op_cost of
// last quarter = op_cost; rand(100) < 5: op_cost = op_cost * (12000 + rand(1000)) / 10000,
// i = rand(4), news `62 05 m i $64 $64`; then rand(100) < 5: cost = cost * (11000 +
// rand(1000)) / 10000, i = rand(4), news `62 06 m i $64 $64`. In the original prices only
// rise.
// Deliberate difference (user decision, 2026-12-23): with rules.fallChance, the same draw
// r = rand(100) >= 100 - fallChance makes the value fall (lowered()), with the news sentence
// 4 + rand(4) when it did.
void SettlementService::priceRises(
    eos::state::GameState &state,
    SettlementScratch &,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kPriceRises);
  constexpr std::size_t kLastModule = 38;
  constexpr std::uint32_t kChance = 5;
  constexpr std::uint32_t kSentences = 4;
  const std::uint32_t fallsFrom = 100U - state.play.rules.fallChance;
  const std::uint32_t leastCost = state.play.rules.leastCost;
  for (std::size_t m = kLastModule + 1; m-- > 0;) {
    auto &prices = state.module_definitions[m];
    const auto news = [&](std::uint8_t type, std::uint32_t sentence) {
      (void)events::EventService::queue_news(
          state.news,
          type,
          static_cast<std::uint8_t>(m),
          static_cast<std::uint8_t>(sentence),
          events::kNewsRandomField,
          events::kNewsRandomField,
          rng);
    };
    prices.operating_cost_last = prices.operating_cost;
    const auto upkeep = rng.next(100, "price-rises:op-cost");
    if (upkeep < kChance) {
      prices.operating_cost =
          raised(prices.operating_cost, 12000, rng, "price-rises:op-cost-factor");
      news(events::kNewsOpCostRise, rng.next(kSentences, "price-rises:op-cost-sentence"));
    } else if (
        upkeep >= fallsFrom &&
        lowered(
            prices.operating_cost,
            prices.first_operating_cost,
            leastCost,
            12000,
            rng,
            "price-rises:op-cost-fall-factor")) {
      news(
          events::kNewsOpCostRise,
          kSentences + rng.next(kSentences, "price-rises:op-cost-fall-sentence"));
    }
    const auto price = rng.next(100, "price-rises:cost");
    if (price < kChance) {
      prices.purchase_price = raised(prices.purchase_price, 11000, rng, "price-rises:cost-factor");
      news(events::kNewsCostRise, rng.next(kSentences, "price-rises:cost-sentence"));
    } else if (
        price >= fallsFrom &&
        lowered(
            prices.purchase_price,
            prices.first_purchase_price,
            leastCost,
            11000,
            rng,
            "price-rises:cost-fall-factor")) {
      news(
          events::kNewsCostRise,
          kSentences + rng.next(kSentences, "price-rises:cost-fall-sentence"));
    }
  }
}

} // namespace eos::game::settlement
