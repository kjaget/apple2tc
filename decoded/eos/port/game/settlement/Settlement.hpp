#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../../model/PlayerType.hpp"
#include "../../model/RandomSource.hpp"
#include "../../model/RecordTypes.hpp"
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

// What lives during one quarter end only ($E05C-$E06F, mission-points.md 3.1).
struct SettlementScratch {
  std::array<std::uint8_t, 4> research_tries{};
  std::array<std::uint8_t, 4> advanced_research_tries{};
  std::array<std::uint8_t, 4> station_quotas{};
  std::array<std::uint8_t, 4> probe_quotas{};
  std::array<bool, 4> outer_planet_permission{};
};

struct PlayerSettlementState {
  finance::BankAccount account;
  eos::model::Megacredits last_quarter_cash{};
  std::uint16_t tech_points{};
  std::uint16_t mission_points{};
  std::array<std::uint16_t, constants::kModuleTypeCount> module_count{};
  // The copy of module_count made after upkeep (+$78+2m, settlement-detail.md 3.4).
  std::array<std::uint16_t, constants::kModuleTypeCount> module_count_prev{};
  // Modules bought and waiting on shuttles (+$C8+2m, settlement-detail.md 3.5).
  std::array<std::uint16_t, constants::kModuleTypeCount> ready_stock{};
  std::array<std::uint16_t, constants::kModuleTypeCount> research_count{};
  // Commerce types only (m = 9..28; the other entries stay 0): modules in research at
  // the last settlement and the Enhancements and Breakthroughs rolled by it (turn.md
  // 4.3 step 9, player record +$12E/+$156/+$17E + 2m).
  std::array<std::uint16_t, constants::kModuleTypeCount> research_count_prev{};
  std::array<std::uint16_t, constants::kModuleTypeCount> enhancements{};
  std::array<std::uint16_t, constants::kModuleTypeCount> breakthroughs{};
  std::array<std::uint8_t, constants::kCommerceTypeCount> research_goal{};
  // Commerce types m = 9..28 (entry m - 9): the price charged now and the use percent
  // (turn.md 4.3 steps 7 and 8; player record +$1E0 and +$1CC), and the charge of the last
  // quarter the player took part in step 6 (settlement-detail.md 3.3; +$230).
  std::array<eos::model::Megacredits, constants::kCommerceTypeCount> charge{};
  std::array<eos::model::Megacredits, constants::kCommerceTypeCount> charge_last_quarter{};
  std::array<std::uint8_t, constants::kCommerceTypeCount> use_percent{};
  std::uint8_t player_type{};
  // An unused slot (player type 0 in a game with empty slots): no interest
  // and no sponsor draw.
  bool empty{};
};

// The technology record fields the settlement reads and writes (turn.md section 3:
// +$10 value_now, +$14 value_prev, +$18 growth factor, +$2C weight, +$2D sponsor,
// +$2E spread of op 55, +$30+p letter, +$34+p progress, +$38+p level number, +$3C the
// four linked module types, kNoLinkedModule = none).
struct TechnologySettlementState {
  std::uint32_t value_now{};
  std::uint32_t value_prev{};
  std::uint32_t value_c{}; // +$1C, demand input of step 8
  std::uint32_t value_d{}; // +$20, price sensitivity input of step 7
  std::uint32_t factor{};
  std::uint8_t weight{};
  std::uint8_t sponsor{eos::game::settlement::kNoSponsor};
  std::uint8_t spread{};
  std::array<std::uint8_t, 4> letter{'A', 'A', 'A', 'A'};
  std::array<std::uint8_t, 4> progress{};
  std::array<std::uint8_t, 4> level_number{};
  std::array<std::uint8_t, 4> linked{kNoLinkedModule, kNoLinkedModule, kNoLinkedModule,
                                     kNoLinkedModule};

  static constexpr std::uint8_t kNoLinkedModule = 0x64; // activities.md R13
};

// The module record prices step 13 raises (turn.md section 3: +$1C cost, +$20 op_cost,
// +$24 op_cost of last quarter), per module type.
struct ModulePriceState {
  eos::model::Megacredits cost{};
  eos::model::Megacredits op_cost{};
  eos::model::Megacredits op_cost_last{};
};

// A probe (kind-2 record; mission-points.md 3.3): owner (byte 0), countdown (byte 1),
// planet (byte 2) and location (byte 3).
struct ProbeSettlementState {
  std::uint8_t owner{};
  std::uint8_t quarters_to_arrival{};
  std::uint8_t planet{};
  std::uint8_t location{};
  std::size_t record{}; // port bookkeeping: index in GameState::probes
};

// A shuttle mission (kind-5 record; settlement-detail.md 3.5): type (+$00), flight
// (+$01), launch quarter (+$02), cargo module per slot (+$04..+$0B) and owner per slot.
// The original has owners for 4 slots (+$0C..+$0F); the port's record has 8.
struct ShuttleMissionSettlementState {
  std::uint8_t type{};
  std::uint8_t flight{};
  std::uint8_t launch_quarter{};
  std::uint8_t pad_03{}; // +$03, not read by the settlement
  std::array<std::uint8_t, eos::model::VehicleState::kCargoSlots> cargo{};
  std::array<std::uint8_t, eos::model::VehicleState::kCargoSlots> cargo_owner{};
  std::size_t record{}; // port bookkeeping: index in GameState::vehicles
};

struct SettlementState {
  std::array<PlayerSettlementState, constants::kPlayerCount> players{};
  std::array<TechnologySettlementState, constants::kTechnologyCount> technologies{};
  // Every station of the game, in state order. An unused slot has no record in the
  // port; a station without a name is still a station.
  std::vector<eos::model::Station> stations;
  // The location entries of the planets (+$CC of the planet record, mission-points.md
  // 3.2).
  std::array<std::array<eos::model::SiteEntries, constants::kBodyCount>, constants::kPlanetCount>
      planet_sites{};
  std::vector<ProbeSettlementState> probes;
  std::vector<ShuttleMissionSettlementState> shuttle_missions; // in record order
  // $920C: the stations each player may still open (turn.md 4.3 steps 1 and 2).
  std::array<std::uint8_t, 4> station_permits{};
  // Module record +$28 base_charge, per module type (step 7).
  std::array<eos::model::Megacredits, constants::kModuleTypeCount> base_charge{};
  std::array<ModulePriceState, constants::kModuleTypeCount> module_prices{};
  // $921A growth_base (vars.tsv: u16 added to every re-drawn growth factor, 9970 in
  // state 271, hypothesis) and $6F (a number below 90, drawn at New Game and redrawn
  // in step 5; turn.md 4.3 step 5, setup.md R1 step 6).
  std::uint16_t growth_base{kGrowthBase};
  std::uint8_t growth_random{};
  // Testing option (PlayMetadata::own_technology_spread): op 55 draws from the redrawn
  // technology's own spread, not from that of the technology loaded before it.
  bool own_technology_spread{};
  // Byte +$0F of the 32 kind-4 records (the shuttle types, $6600 + 16r; activities.md
  // R7/R9 `F44F`): step 15 picks a topic news among those that are not 0.
  std::array<std::uint8_t, 32> shuttle_flags{};
  std::uint8_t quarter{};
  // Module kColonyModule's cargo_needed and crew.
  std::uint8_t colony_cargo_needed{};
  std::uint8_t colony_crew{};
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
// under the testing option the technology's own. rand(0) gives 0 and still steps the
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

  // Runs one step. Only the accounts step can fail; it then leaves the state unchanged.
  [[nodiscard]] eos::model::MoneyError runStep(
      SettlementStep step,
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);

private:
  // A step not yet on GameState: runs on a SettlementState mapped out of and back into it.
  [[nodiscard]] eos::model::MoneyError runMapped(
      SettlementStep step,
      eos::state::GameState &state,
      SettlementScratch &scratch,
      eos::model::RandomSource &rng);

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
  void priceRises(SettlementState &state, eos::model::RandomSource &rng);
  void advanceQuarter(SettlementState &state);
  void deliveries(SettlementState &state, eos::model::RandomSource &rng);

  // amount * rate, floored; kOverflow when the result does not fit.
  [[nodiscard]] static eos::model::MoneyResult interest(
      eos::model::Megacredits amount,
      constants::Rate rate) noexcept {
    return amount.multiply_rate(rate.numerator, rate.denominator);
  }

  SettlementObserver *observer_{};
};

}  // namespace eos::game::settlement
