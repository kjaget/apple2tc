#pragma once

#include <cstddef>
#include <cstdint>

#include "../activities/Activities.hpp"
#include "../construction/Construction.hpp"
#include "../finance/Finance.hpp"
#include "../settlement/Settlement.hpp"

namespace eos::game::opponents {

enum class ActionKind {
  kPlaceModule,
  kLoadMission,
};

struct PlayerAction {
  ActionKind kind{ActionKind::kPlaceModule};
  construction::PlaceModuleCommand placement;
  activities::LoadMissionCommand loading;
};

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

class OpponentPolicy {
 public:
  // Placeholder: one draw picks a place or load action. The original plan walk,
  // research changes and charges are not ported (kb/notes/port-gaps.md).
  static constexpr settlement::RuleStatus kStatus = settlement::RuleStatus::kPlaceholder;

  [[nodiscard]] PlayerAction choose_action(
      std::size_t affordable_module, eos::model::RandomSource &rng) const {
    PlayerAction action;
    if (rng.next(2, "opponent:legal-action") == 0) {
      action.kind = ActionKind::kPlaceModule;
      action.placement.column = affordable_module;
    } else {
      action.kind = ActionKind::kLoadMission;
    }
    return action;
  }
};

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
    (void)policy_.choose_action(0, rng);
    return legal_.execute(state, account, command);
  }

 private:
  LegalActionService legal_;
  OpponentPolicy policy_;
};

}  // namespace eos::game::opponents
