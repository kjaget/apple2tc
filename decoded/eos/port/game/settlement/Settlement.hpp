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
  // An unused slot (player type 0 in a game with empty slots): no interest
  // and no sponsor draw.
  bool empty{};
};

struct SettlementState {
  std::array<PlayerSettlementState, 4> players{};
  std::uint8_t quarter{};
  // Step 11 runs only when the Sponsors flag ($19) is set (turn.md 4.3 step 11).
  bool sponsors_enabled{true};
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
  SettlementReport settleQuarter(SettlementState &state, eos::model::RandomSource &rng);

 private:
  void runMarker(SettlementStep step) {
    if (observer_ != nullptr) {
      observer_->settlementStep(step);
    }
  }

  [[nodiscard]] eos::model::MoneyError accounts(SettlementState &state);
  void stationBonuses(SettlementState &) {
    runMarker(SettlementStep::kStationBonuses);
  }
  void colonySupply(SettlementState &) {
    runMarker(SettlementStep::kColonySupply);
  }
  void missionPoints(SettlementState &) {
    runMarker(SettlementStep::kMissionPoints);
  }
  void technologies(SettlementState &state, eos::model::RandomSource &rng);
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
  void technologyLevels(SettlementState &state, eos::model::RandomSource &rng);
  void sponsors(SettlementState &state, eos::model::RandomSource &rng);
  void upkeep(SettlementState &, eos::model::RandomSource &) {
    runMarker(SettlementStep::kUpkeep);
  }
  void priceRises(SettlementState &, eos::model::RandomSource &) {
    runMarker(SettlementStep::kPriceRises);
  }
  void advanceAndDeliveries(SettlementState &state, eos::model::RandomSource &rng);

  // amount * rate, floored; kOverflow when the result does not fit.
  [[nodiscard]] static eos::model::MoneyResult interest(
      eos::model::Megacredits amount,
      constants::Rate rate) noexcept {
    return amount.multiply_rate(rate.numerator, rate.denominator);
  }

  SettlementObserver *observer_{};
};

}  // namespace eos::game::settlement
