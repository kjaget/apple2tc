#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/Megacredits.hpp"
#include "../../model/RandomSource.hpp"
#include "../../state/State.hpp"
#include "../GameConstants.hpp"
#include "../events/Events.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::settlement {

// $921A growth_base (vars.tsv: u16 added to every re-drawn growth factor, 9970 in state
// 271, hypothesis; every capture of settlement-replay.tsv holds 9970).
inline constexpr std::uint16_t kGrowthBase = 9970;
// Module 36, the Space Colony's cargo: step 3 completes a colony with its cargo_needed and
// crew (settlement-detail.md 3.2).
inline constexpr std::size_t kColonyModule = 36;
// A technology's sponsor byte when it has none (turn.md section 3: "100 = none").
inline constexpr std::uint8_t kNoSponsor = 100;

// The cost of the step up from `level` (100 per letter, 0 = A 00) in thousandths of a
// research point: 1000 below D 00; from there each letter costs (100 + levelGrowth) / 100
// times the one before, in integers. Stops at the largest u32.
[[nodiscard]] std::uint32_t levelCost(const eos::state::BalanceRules &rules, int level) noexcept;

// The points the player's finds of the last quarter end give a technology: 5 per Enhancement
// and 20 per Breakthrough of its linked module types, divided by the number of types, rounded
// up (step 10).
[[nodiscard]] std::uint32_t pointsFound(
    const eos::model::Player &player,
    const eos::model::Technology &technology) noexcept;

// The Tech points the player's level in a technology is worth: `weight` for each letter from
// A 00 on, rounded down (step 10; op 53 prints it, services.md 4.6).
[[nodiscard]] std::uint32_t techPoints(
    const eos::model::Technology &technology,
    std::size_t player) noexcept;

// What lives during one quarter end only ($E05C-$E06F, mission-points.md 3.1).
struct SettlementScratch {
  std::array<std::uint8_t, 4> research_tries{};
  std::array<std::uint8_t, 4> advanced_research_tries{};
  std::array<std::uint8_t, 4> station_quotas{};
  std::array<std::uint8_t, 4> probe_quotas{};
  std::array<bool, 4> outer_planet_permission{};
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
  kAdvanceQuarter,
  kDeliveries,
};

inline constexpr std::size_t kSettlementStepCount = 15;

struct SettlementReport {
  // The first money error; kNone when the settlement completes.
  eos::model::MoneyError error{eos::model::MoneyError::kNone};
  // Number of steps that ran (all of them when error is kNone).
  std::size_t steps_run{};

  [[nodiscard]] bool ok() const noexcept {
    return error == eos::model::MoneyError::kNone;
  }
};

struct SettlementObserver {
  virtual ~SettlementObserver() = default;
  virtual void settlementStep(SettlementStep) {}
};

// Op 55 ($D6E5, turn.md 4.3 step 5; setup.md R1 step 6): v = rand(drawSpread) + spread / 3,
// negated when odd; the factor is v + base ($921A) + random ($6F). spread is the redrawn
// technology's own +$2E. drawSpread is, by the original's rule, the +$2E of the technology
// loaded before it (op 55 reads it at $D6EA, before its op 11 load at $D6F1: observed), and
// under the technology growth option the technology's own. rand(0) gives 0 and still steps the
// generator (rng.md 1), so both rules make the same number of steps.
// trend is $921C (news.md 2.3 notes): q = (2v) / spread, the low byte, negated when v is
// odd; step 5's market news takes c = q + 2 (0-1 falls, 2 steady, 3-4 rises). A spread of
// 0 gives q = 0 (port choice: the division has no meaning).
struct GrowthDraw {
  std::uint32_t factor{};
  std::uint8_t trend{};
};
[[nodiscard]] GrowthDraw drawGrowth(
    std::uint8_t spread,
    std::uint8_t drawSpread,
    std::uint16_t base,
    std::uint8_t random,
    eos::model::RandomSource &rng);

// New Game (setup.md R1 step 6): op 55 for technologies 15..0, indexed by technology. No
// technology was loaded before the first, t15: its rand bound is 0 (observed in the seven
// missions, P12 T8). Every other one takes the +$2E of the technology drawn just before.
[[nodiscard]] std::array<std::uint32_t, 16> drawNewGameFactors(
    const std::array<std::uint8_t, 16> &spreads,
    bool ownSpread,
    std::uint16_t base,
    std::uint8_t random,
    eos::model::RandomSource &rng);

// BalanceRules::sameTime: moves the ad strengths by the points bought this quarter
// (Technology::ads_bought) and clears them. Next Quarter calls it before step 1.
void settleAds(eos::state::GameState &state);

class SettlementService {
 public:
  explicit SettlementService(SettlementObserver *observer = nullptr) noexcept
      : observer_(observer) {}

  // Runs the quarter. The report carries the first money error (the state is
  // then left as it was before the failing step).
  SettlementReport settleQuarter(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);

  // Runs one step. No step fails at present.
  [[nodiscard]] eos::model::MoneyError runStep(
      SettlementStep step,
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);

private:
  void runMarker(SettlementStep step) {
    if (observer_ != nullptr) {
      observer_->settlementStep(step);
    }
  }

  [[nodiscard]] eos::model::MoneyError
  accounts(eos::state::GameState &state, SettlementScratch &scratch, eos::model::RandomSource &rng);
  void stationBonuses(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void colonySupply(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void missionPoints(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void technologies(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void chargeRanking(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void usePercent(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void
  income(eos::state::GameState &state, SettlementScratch &scratch, eos::model::RandomSource &rng);
  void researchRolls(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void technologyLevels(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void
  sponsors(eos::state::GameState &state, SettlementScratch &scratch, eos::model::RandomSource &rng);
  void
  upkeep(eos::state::GameState &state, SettlementScratch &scratch, eos::model::RandomSource &rng);
  void priceRises(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void advanceQuarter(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);
  void deliveries(
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);

  SettlementObserver *observer_{};
};

}  // namespace eos::game::settlement
