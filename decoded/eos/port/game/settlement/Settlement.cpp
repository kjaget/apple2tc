#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {

SettlementReport SettlementService::settleQuarter(SettlementState &state,
                                                  eos::model::RandomSource &rng) {
  SettlementReport report;
  for (std::size_t i = 0; i < kSettlementStepCount; ++i) {
    report.status[i] = statusOf(static_cast<SettlementStep>(i));
  }
  for (std::size_t i = 0; i < kSettlementStepCount; ++i) {
    report.error = runStep(static_cast<SettlementStep>(i), state, rng);
    if (report.error != eos::model::MoneyError::kNone)
      return report;
    ++report.steps_run;
  }
  return report;
}

eos::model::MoneyError SettlementService::runStep(
    SettlementStep step,
    SettlementState &state,
    eos::model::RandomSource &rng) {
  switch (step) {
  case SettlementStep::kAccounts:
    return accounts(state);
  case SettlementStep::kStationBonuses:
    stationBonuses(state);
    break;
  case SettlementStep::kColonySupply:
    colonySupply(state);
    break;
  case SettlementStep::kMissionPoints:
    missionPoints(state);
    break;
  case SettlementStep::kTechnologies:
    technologies(state, rng);
    break;
  case SettlementStep::kChargeRanking:
    chargeRanking(state);
    break;
  case SettlementStep::kUsePercent:
    usePercent(state);
    break;
  case SettlementStep::kIncome:
    income(state);
    break;
  case SettlementStep::kResearchRolls:
    researchRolls(state, rng);
    break;
  case SettlementStep::kTechnologyLevels:
    technologyLevels(state, rng);
    break;
  case SettlementStep::kSponsors:
    sponsors(state, rng);
    break;
  case SettlementStep::kUpkeep:
    upkeep(state, rng);
    break;
  case SettlementStep::kPriceRises:
    priceRises(state, rng);
    break;
  case SettlementStep::kAdvanceAndDeliveries:
    advanceAndDeliveries(state, rng);
    break;
  }
  return eos::model::MoneyError::kNone;
}

GrowthDraw drawGrowth(std::uint8_t spread, std::uint16_t base, std::uint8_t random,
                      eos::model::RandomSource &rng) {
  const std::int32_t drawn = spread == 0
      ? 0
      : static_cast<std::int32_t>(rng.next(spread, "technologies:factor")) + spread / 3;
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

std::uint32_t drawGrowthFactor(std::uint8_t spread, std::uint16_t base, std::uint8_t random,
                               eos::model::RandomSource &rng) {
  return drawGrowth(spread, base, random, rng).factor;
}

}  // namespace eos::game::settlement
