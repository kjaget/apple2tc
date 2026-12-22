#include "Settlement.hpp"

namespace eos::game::settlement {

eos::model::MoneyError SettlementService::accounts(
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kAccounts);
  std::array<eos::model::Megacredits, 4> savings{};
  std::array<eos::model::Megacredits, 4> loans{};
  for (std::size_t i = 0; i < state.players.size(); ++i) {
    if (state.players[i].type == eos::model::PlayerType::kEmpty)
      continue;
    const auto &account = state.players[i];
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
    if (player.type == eos::model::PlayerType::kEmpty)
      continue;
    player.last_quarter_cash = player.cash;
    player.savings = savings[i];
    player.loans = loans[i];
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
