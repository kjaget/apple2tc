#include "Settlement.hpp"

namespace eos::game::settlement {

eos::model::MoneyError SettlementService::accounts(
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kAccounts);
  // Savings and loans grow to Megacredits::max() at most, so the step cannot fail.
  for (auto &player : state.players) {
    if (player.type == eos::model::PlayerType::kEmpty)
      continue;
    player.last_quarter_cash = player.cash;
    player.savings = player.savings.multiply_rate_held(
        constants::kSavingsInterest.numerator, constants::kSavingsInterest.denominator);
    player.loans = player.loans.multiply_rate_held(
        constants::kLoanInterest.numerator, constants::kLoanInterest.denominator);
    if (player.type == eos::model::PlayerType::kHumanOpenedShuttles) {
      player.type = eos::model::PlayerType::kHuman;
    }
  }
  scratch.research_tries.fill(0);
  scratch.advanced_research_tries.fill(0);
  scratch.station_quotas.fill(0);
  scratch.probe_quotas.fill(0);
  scratch.outer_planet_permission.fill(false);
  // $920C = 1 for every player ($E133, turn.md 4.3 step 1).
  state.play.station_permits.fill(static_cast<std::uint8_t>(constants::kBasePermits));
  state.news.clear();
  return eos::model::MoneyError::kNone;
}

} // namespace eos::game::settlement
