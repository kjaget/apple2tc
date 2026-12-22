#pragma once

#include <cstddef>
#include <cstdint>

#include "../../model/RandomSource.hpp"
#include "../../state/State.hpp"
#include "../activities/Activities.hpp"
#include "../construction/Construction.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::opponents {

class LegalActionService {
 public:
  [[nodiscard]] construction::PlaceResult execute(
      construction::Station &station, construction::ConstructionFunds funds,
      const construction::PlaceModuleCommand &command) const {
    return construction_service_.place(station, funds, command);
  }

  [[nodiscard]] activities::LoadMissionResult execute(
      std::array<activities::ShuttleMission, activities::kMissionCapacity>
          &missions,
      finance::BankAccount account,
      const activities::LoadMissionCommand &command) const noexcept {
    return activity_service_.load_mission(missions, account, command);
  }

 private:
  construction::ConstructionService construction_service_;
  activities::ActivityService activity_service_;
};

// The computer player's quarter end, op 5E (kb/notes/opponents.md section 3, static;
// `$E5C4`): for a player of type computer, the quarter-one bonus, one station built from a
// fixed module plan, the research/commerce changes, the charges and research goals of
// modules 9-26, and 7 % on the cash. Does nothing for any other player. Draws from `rng`
// in the original's order (opponents.md, "Random draws of one call").
//
// A computer station holds each module at its anchor cell only, as in the original.
//
// Two deliberate differences from the original (D6, user decision 2026-12-21), each
// commented at its rule: a long station is finished, and the status odds hold after
// quarter 64.
void playComputerTurn(
    eos::state::GameState &state,
    std::size_t player,
    eos::model::RandomSource &rng);

// The percentage of a quarter for the status changes of the computer's stations.
[[nodiscard]] std::uint8_t computerStatusOdds(std::uint8_t quarter) noexcept;

// The class of a modular station from its modules that are not Inactive, as op 41's redraw
// sets it (kb/notes/construction.md R5). Leaves a station with no module, a Cargoliner and
// the advanced classes alone.
void recomputeStationClass(eos::model::Station &station) noexcept;

class PlayerTurnService {
 public:
  template <class State>
  [[nodiscard]] auto act_human(
      State &state, finance::BankAccount account,
      const activities::LoadMissionCommand &command) const {
    return legal_.execute(state, account, command);
  }

  template <class State>
  [[nodiscard]] auto act_computer(
      State &state, finance::BankAccount account,
      const activities::LoadMissionCommand &command,
      eos::model::RandomSource &rng) const {
    // Legality seam of the checks only; the game's computer turn is playComputerTurn.
    (void)rng.next(2, "opponent:legal-action");
    return legal_.execute(state, account, command);
  }

 private:
   LegalActionService legal_;
};

}  // namespace eos::game::opponents
