#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/Megacredits.hpp"
#include "../../model/PlayerType.hpp"
#include "../../model/RandomSource.hpp"
#include "../GameConstants.hpp"
#include "../events/Events.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::settlement {

struct PlayerSettlementState {
  finance::BankAccount account;
  eos::model::Megacredits last_quarter_cash{};
  std::uint16_t tech_points{};
  std::uint16_t mission_points{};
  std::array<std::uint16_t, 40> module_count{}; // unexplained: GAM-24
  std::array<std::uint16_t, 40> research_count{}; // unexplained: GAM-24
  std::array<std::uint8_t, 20> research_goal{}; // unexplained: GAM-24
  std::uint8_t player_type{};
};

struct SettlementState {
  std::array<PlayerSettlementState, 4> players{};
  std::uint8_t quarter{};
  std::array<std::uint8_t, 4> research_tries{};
  std::array<std::uint8_t, 4> advanced_research_tries{};
  std::array<std::uint8_t, 4> station_quotas{};
  std::array<std::uint8_t, 4> probe_quotas{};
  std::array<bool, 4> outer_planet_permission{};
  events::NewsQueue news;
};

enum class SettlementStep : std::uint8_t {
  kAccounts,
  kStationBonuses,
  kColonySupply,
  kMissionPoints,
  kTechnologies,
  kChargeRanking,
  kUsePercent,
  kIncome,
  kResearchRolls,
  kTechnologyLevels,
  kSponsors,
  kUpkeep,
  kPriceRises,
  kAdvanceAndDeliveries,
};

// How far a rule is ported. implemented: the rule changes state as the KB
// describes. placeholder: the rule only makes its random draws (or a part of
// it), so the generator state stays in step with the original. blocked: the
// rule is not ported and does nothing. Each non-implemented step has a row in
// kb/notes/port-gaps.md.
enum class RuleStatus : std::uint8_t {
  kImplemented,
  kPlaceholder,
  kBlocked,
};

inline constexpr std::size_t kSettlementStepCount = 14;

[[nodiscard]] constexpr RuleStatus statusOf(SettlementStep step) noexcept {
  switch (step) {
  case SettlementStep::kAccounts:
    return RuleStatus::kImplemented;
  case SettlementStep::kTechnologies:
  case SettlementStep::kTechnologyLevels:
  case SettlementStep::kSponsors:
  case SettlementStep::kAdvanceAndDeliveries: // quarter += 1 and draws only
    return RuleStatus::kPlaceholder;
  case SettlementStep::kStationBonuses:
  case SettlementStep::kColonySupply:
  case SettlementStep::kMissionPoints:
  case SettlementStep::kChargeRanking:
  case SettlementStep::kUsePercent:
  case SettlementStep::kIncome:
  case SettlementStep::kResearchRolls:
  case SettlementStep::kUpkeep:
  case SettlementStep::kPriceRises:
    return RuleStatus::kBlocked;
  }
  return RuleStatus::kBlocked;
}

struct SettlementReport {
  // The first money error; kNone when the settlement completes.
  eos::model::MoneyError error{eos::model::MoneyError::kNone};
  // Number of steps that ran (all of them when error is kNone).
  std::size_t steps_run{};
  // Status of each step, indexed by SettlementStep.
  std::array<RuleStatus, kSettlementStepCount> status{};

  [[nodiscard]] bool ok() const noexcept {
    return error == eos::model::MoneyError::kNone;
  }
  [[nodiscard]] std::size_t count(RuleStatus wanted) const noexcept {
    std::size_t total = 0;
    for (const auto entry : status) {
      if (entry == wanted)
        ++total;
    }
    return total;
  }
};

struct SettlementObserver {
  virtual ~SettlementObserver() = default;
  virtual void settlementStep(SettlementStep) {}
};

class SettlementService {
 public:
  explicit SettlementService(SettlementObserver *observer = nullptr) noexcept
      : observer_(observer) {}

  // Runs the quarter. The report carries the first money error (the state is
  // then left as it was before the failing step) and the status of each step.
  SettlementReport settleQuarter(SettlementState &state, eos::model::RandomSource &rng) {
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

 private:
  void runMarker(SettlementStep step) {
    if (observer_ != nullptr) {
      observer_->settlementStep(step);
    }
  }

  [[nodiscard]] eos::model::MoneyError accounts(SettlementState &state) {
    runMarker(SettlementStep::kAccounts);
    std::array<eos::model::Megacredits, 4> savings{};
    std::array<eos::model::Megacredits, 4> loans{};
    for (std::size_t i = 0; i < state.players.size(); ++i) {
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
  void stationBonuses(SettlementState &) {
    runMarker(SettlementStep::kStationBonuses);
  }
  void colonySupply(SettlementState &) {
    runMarker(SettlementStep::kColonySupply);
  }
  void missionPoints(SettlementState &) {
    runMarker(SettlementStep::kMissionPoints);
  }
  void technologies(SettlementState &state, eos::model::RandomSource &rng) {
    runMarker(SettlementStep::kTechnologies);
    for (std::size_t i = 0; i < 4; ++i) {
      (void)rng.next(96, "technologies:event"); // unexplained: GAM-24
    }
    (void)state;
  }
  void chargeRanking(SettlementState &) {
    runMarker(SettlementStep::kChargeRanking);
  }
  void usePercent(SettlementState &) {
    runMarker(SettlementStep::kUsePercent);
  }
  void income(SettlementState &) { runMarker(SettlementStep::kIncome); }
  void researchRolls(SettlementState &, eos::model::RandomSource &) {
    runMarker(SettlementStep::kResearchRolls);
  }
  void technologyLevels(SettlementState &state, eos::model::RandomSource &rng) {
    runMarker(SettlementStep::kTechnologyLevels);
    (void)rng.next(16, "technology-levels:news-technology"); // unexplained: GAM-24
    (void)rng.next(4, "technology-levels:news-player");
    (void)state;
  }
  void sponsors(SettlementState &state, eos::model::RandomSource &rng) {
    runMarker(SettlementStep::kSponsors);
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      (void)rng.next(16, "sponsors:technology"); // unexplained: GAM-24
    }
  }
  void upkeep(SettlementState &, eos::model::RandomSource &) {
    runMarker(SettlementStep::kUpkeep);
  }
  void priceRises(SettlementState &, eos::model::RandomSource &) {
    runMarker(SettlementStep::kPriceRises);
  }
  void advanceAndDeliveries(SettlementState &state, eos::model::RandomSource &rng) {
    runMarker(SettlementStep::kAdvanceAndDeliveries);
    ++state.quarter;
    (void)rng.next(20, "deliveries:news-record"); // unexplained: GAM-24
    (void)rng.next(10, "deliveries:news-topic"); // unexplained: GAM-24
  }

  // amount * rate, floored; kOverflow when the result does not fit.
  [[nodiscard]] static eos::model::MoneyResult interest(
      eos::model::Megacredits amount,
      constants::Rate rate) noexcept {
    return amount.multiply_rate(rate.numerator, rate.denominator);
  }

  SettlementObserver *observer_{};
};

}  // namespace eos::game::settlement
