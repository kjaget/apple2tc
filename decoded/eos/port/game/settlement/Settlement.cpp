#include "Settlement.hpp"

namespace eos::game::settlement {

SettlementReport SettlementService::settleQuarter(SettlementState &state,
                                                  eos::model::RandomSource &rng) {
  SettlementReport report;
  for (std::size_t i = 0; i < kSettlementStepCount; ++i) {
    report.status[i] = statusOf(static_cast<SettlementStep>(i));
  }
  report.error = accounts(state);
  if (report.error != eos::model::MoneyError::kNone)
    return report;
  report.steps_run = 1;
  stationBonuses(state);
  colonySupply(state);
  missionPoints(state);
  technologies(state, rng);
  chargeRanking(state);
  usePercent(state);
  income(state);
  researchRolls(state, rng);
  technologyLevels(state, rng);
  sponsors(state, rng);
  upkeep(state, rng);
  priceRises(state, rng);
  advanceAndDeliveries(state, rng);
  report.steps_run = kSettlementStepCount;
  return report;
}

eos::model::MoneyError SettlementService::accounts(SettlementState &state) {
  runMarker(SettlementStep::kAccounts);
  std::array<eos::model::Megacredits, 4> savings{};
  std::array<eos::model::Megacredits, 4> loans{};
  for (std::size_t i = 0; i < state.players.size(); ++i) {
    if (state.players[i].empty)
      continue;
    const auto &account = state.players[i].account;
    const auto grown_savings = interest(account.savings, constants::kSavingsInterest);
    if (!grown_savings)
      return grown_savings.error;
    const auto grown_loans = interest(account.loans, constants::kLoanInterest);
    if (!grown_loans)
      return grown_loans.error;
    savings[i] = grown_savings.value;
    loans[i] = grown_loans.value;
  }
  for (std::size_t i = 0; i < state.players.size(); ++i) {
    auto &player = state.players[i];
    if (player.empty)
      continue;
    player.last_quarter_cash = player.account.cash;
    player.account.savings = savings[i];
    player.account.loans = loans[i];
    if (player.player_type == eos::model::raw(eos::model::PlayerType::kHumanBeforeSettlement)) {
      player.player_type = eos::model::raw(eos::model::PlayerType::kHuman);
    }
  }
  state.research_tries.fill(0);
  state.advanced_research_tries.fill(0);
  state.station_quotas.fill(0);
  state.probe_quotas.fill(0);
  state.outer_planet_permission.fill(false);
  state.news.clear();
  return eos::model::MoneyError::kNone;
}

void SettlementService::technologies(SettlementState &state,
                                     eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kTechnologies);
  for (std::size_t i = 0; i < 4; ++i) {
    (void)rng.next(96, "technologies:event"); // unexplained: GAM-24
  }
  (void)state;
}

void SettlementService::technologyLevels(SettlementState &state,
                                         eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kTechnologyLevels);
  (void)rng.next(16, "technology-levels:news-technology"); // unexplained: GAM-24
  (void)rng.next(4, "technology-levels:news-player");
  (void)state;
}

void SettlementService::sponsors(SettlementState &state,
                                 eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kSponsors);
  if (!state.sponsors_enabled)
    return;
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    if (state.players[p].empty)
      continue;
    (void)rng.next(16, "sponsors:technology"); // unexplained: GAM-24
  }
}

void SettlementService::advanceAndDeliveries(SettlementState &state,
                                             eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kAdvanceAndDeliveries);
  ++state.quarter;
  (void)rng.next(20, "deliveries:news-record"); // unexplained: GAM-24
  (void)rng.next(10, "deliveries:news-topic"); // unexplained: GAM-24
}

}  // namespace eos::game::settlement
