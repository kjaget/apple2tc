#include "Settlement.hpp"

#include <algorithm>

#include "../SettlementMapping.hpp"

namespace eos::game::settlement {

SettlementReport SettlementService::settleQuarter(
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &rng) {
  SettlementReport report;
  for (std::size_t i = 0; i < kSettlementStepCount; ++i) {
    report.error = runStep(static_cast<SettlementStep>(i), state, scratch, rng);
    if (report.error != eos::model::MoneyError::kNone)
      return report;
    ++report.steps_run;
  }
  return report;
}

eos::model::MoneyError SettlementService::runStep(
    SettlementStep step,
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &rng) {
  switch (step) {
  case SettlementStep::kAccounts:
    return accounts(state, scratch, rng);
  case SettlementStep::kStationBonuses:
    stationBonuses(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kColonySupply:
    colonySupply(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kMissionPoints:
    missionPoints(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kTechnologies:
    technologies(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kChargeRanking:
    chargeRanking(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kUsePercent:
    usePercent(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kIncome:
    income(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kResearchRolls:
    researchRolls(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kTechnologyLevels:
    technologyLevels(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kSponsors:
    sponsors(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  case SettlementStep::kUpkeep:
    upkeep(state, scratch, rng);
    return eos::model::MoneyError::kNone;
  default:
    return runMapped(step, state, scratch, rng);
  }
}

eos::model::MoneyError SettlementService::runMapped(
    SettlementStep step,
    eos::state::GameState &game,
    SettlementScratch &scratch,
    eos::model::RandomSource &rng) {
  auto state = toSettlementState(game);
  state.research_tries = scratch.research_tries;
  state.advanced_research_tries = scratch.advanced_research_tries;
  state.station_quotas = scratch.station_quotas;
  state.probe_quotas = scratch.probe_quotas;
  state.outer_planet_permission = scratch.outer_planet_permission;
  switch (step) {
  case SettlementStep::kPriceRises:
    priceRises(state, rng);
    break;
  case SettlementStep::kAdvanceQuarter:
    advanceQuarter(state);
    break;
  case SettlementStep::kDeliveries:
    deliveries(state, rng);
    break;
  default: // converted: runStep calls it
    break;
  }
  applySettlement(game, state);
  scratch.research_tries = state.research_tries;
  scratch.advanced_research_tries = state.advanced_research_tries;
  scratch.station_quotas = state.station_quotas;
  scratch.probe_quotas = state.probe_quotas;
  scratch.outer_planet_permission = state.outer_planet_permission;
  return eos::model::MoneyError::kNone;
}

GrowthDraw drawGrowth(
    std::uint8_t spread,
    std::uint8_t drawSpread,
    std::uint16_t base,
    std::uint8_t random,
    eos::model::RandomSource &rng) {
  const std::int32_t drawn =
      static_cast<std::int32_t>(rng.next(drawSpread, "technologies:factor")) + spread / 3;
  std::int32_t v = drawn;
  std::int32_t q = spread == 0 ? 0 : 2 * drawn / spread;
  if ((v & 1) != 0) {
    v = -v;
    q = -q;
  }
  const std::int32_t factor = v + base + random;
  GrowthDraw result;
  result.factor = static_cast<std::uint32_t>(std::max<std::int32_t>(factor, 0));
  result.trend = static_cast<std::uint8_t>(q & 0xFF);
  return result;
}

std::array<std::uint32_t, 16> drawNewGameFactors(
    const std::array<std::uint8_t, 16> &spreads,
    bool ownSpread,
    std::uint16_t base,
    std::uint8_t random,
    eos::model::RandomSource &rng) {
  std::array<std::uint32_t, 16> factors{};
  std::uint8_t loadedBefore = 0;
  for (std::size_t t = spreads.size(); t-- > 0;) {
    const auto drawSpread = ownSpread ? spreads[t] : loadedBefore;
    factors[t] = drawGrowth(spreads[t], drawSpread, base, random, rng).factor;
    loadedBefore = spreads[t];
  }
  return factors;
}

}  // namespace eos::game::settlement
