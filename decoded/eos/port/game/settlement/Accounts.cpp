#include "Settlement.hpp"

namespace eos::game::settlement {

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
  // $920C = 1 for every player ($E133, turn.md 4.3 step 1).
  state.station_permits.fill(static_cast<std::uint8_t>(constants::kBasePermits));
  state.news.clear();
  return eos::model::MoneyError::kNone;
}

} // namespace eos::game::settlement
