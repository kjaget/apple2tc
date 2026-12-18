#include "Game.hpp"

#include <cstdint>
#include <limits>

#include "../data/generated/records.hpp"
#include "settlement/Settlement.hpp"

namespace eos::game {
namespace {

class DeterministicRng final : public settlement::RuleRng {
 public:
  explicit DeterministicRng(std::uint64_t seed) noexcept : state_(seed) {}

  std::uint32_t next(std::uint32_t bound, const char *) override {
    if (bound == 0) {
      return 0;
    }
    state_ ^= state_ << 13;
    state_ ^= state_ >> 7;
    state_ ^= state_ << 17;
    return static_cast<std::uint32_t>(state_ % bound);
  }

  [[nodiscard]] std::uint64_t state() const noexcept { return state_; }

 private:
  std::uint64_t state_{};
};

settlement::SettlementState settlementState(const state::GameState &state) {
  settlement::SettlementState result;
  result.quarter = state.quarter;
  return result;
}

}  // namespace

void Game::runInitialSettlement() {
  phase_ = Phase::kSettlement;
  runSettlement();
}

void Game::runSettlement() {
  auto settlement = settlementState(state_);
  const std::uint64_t quarter_seed =
      rng_seed_ ^ (static_cast<std::uint64_t>(state_.quarter) << 32);
  DeterministicRng rng(quarter_seed);
  settlement::SettlementService service;
  service.settleQuarter(settlement, rng);
  state_.quarter = settlement.quarter;
}

bool Game::acceptAction(const LegalAction &action) {
  if (phase_ != Phase::kPlayerTurn || action.player >= players_.size()) {
    return false;
  }
  if (players_[action.player].kind != PlayerKind::kHuman) {
    return false;
  }
  return true;
}

bool Game::nextQuarter() {
  if (phase_ != Phase::kPlayerTurn) {
    return false;
  }
  phase_ = Phase::kComputerTurn;
  phase_ = Phase::kSettlement;
  runSettlement();
  const auto quarter_limit =
      eos::data::kGameStates[mission_].mission.quarters;
  phase_ = quarter_limit != 0 && state_.quarter > quarter_limit
               ? Phase::kMissionEnd
               : Phase::kPlayerTurn;
  return true;
}

}  // namespace eos::game
