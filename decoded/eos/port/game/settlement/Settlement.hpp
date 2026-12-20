#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/RandomSource.hpp"
#include "../events/Events.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::settlement {

struct PlayerSettlementState {
  finance::BankAccount account;
  eos::model::Megacredits last_quarter_cash{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  std::uint16_t tech_points{};
  std::uint16_t mission_points{};
  std::array<std::uint16_t, 40> module_count{};
  std::array<std::uint16_t, 40> research_count{};
  std::array<std::uint8_t, 20> research_goal{};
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

struct SettlementObserver {
  virtual ~SettlementObserver() = default;
  virtual void settlementStep(SettlementStep) {}
};

class SettlementService {
 public:
  explicit SettlementService(SettlementObserver *observer = nullptr) noexcept
      : observer_(observer) {}

  void settleQuarter(SettlementState &state, eos::model::RandomSource &rng) {
    accounts(state);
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
  }

 private:
  void runMarker(SettlementStep step) {
    if (observer_ != nullptr) {
      observer_->settlementStep(step);
    }
  }

  void accounts(SettlementState &state) {
    runMarker(SettlementStep::kAccounts);
    for (auto &player : state.players) {
      player.last_quarter_cash = player.account.cash;
      player.account.savings =
          interest(player.account.savings, 107, 100);
      player.account.loans = interest(player.account.loans, 110, 100);
      if (player.player_type == 2) {
        player.player_type = 1;
      }
    }
    state.research_tries.fill(0);
    state.advanced_research_tries.fill(0);
    state.station_quotas.fill(0);
    state.probe_quotas.fill(0);
    state.outer_planet_permission.fill(false);
    state.news.clear();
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
      (void)rng.next(96, "technologies:event");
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
    (void)rng.next(16, "technology-levels:news-technology");
    (void)rng.next(4, "technology-levels:news-player");
    (void)state;
  }
  void sponsors(SettlementState &state, eos::model::RandomSource &rng) {
    runMarker(SettlementStep::kSponsors);
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      (void)rng.next(16, "sponsors:technology");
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
    (void)rng.next(20, "deliveries:news-record");
    (void)rng.next(10, "deliveries:news-topic");
  }

  [[nodiscard]] static eos::model::Megacredits interest(
      eos::model::Megacredits amount, std::uint32_t numerator,
      std::uint32_t denominator) noexcept {
    const auto ticks =
        static_cast<std::uint64_t>(amount.ticks()) * numerator / denominator;
    return eos::model::Megacredits::from_ticks_unchecked(
        static_cast<std::uint32_t>(ticks));
  }

  SettlementObserver *observer_{};
};

}  // namespace eos::game::settlement
