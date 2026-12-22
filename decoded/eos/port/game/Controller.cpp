#include "Controller.hpp"

namespace eos::game {

bool Controller::newGame(const NewGame &request) {
  if (!game_.startNewGame(request)) {
    return false;
  }
  const auto saved = save();
  if (!saved) {
    return false;
  }
  restart_checkpoint_ = saved.blob;
  return true;
}

CommandCheck Controller::process(const Command &command) {
  auto result = runOne(command);
  if (!result) {
    return result;
  }
  if (std::holds_alternative<SetupGame>(command) && game_.phase() == Phase::kPlayerTurn) {
    const auto checkpoint = save();
    if (!checkpoint) {
      return {false, kCannotStartText};
    }
    restart_checkpoint_ = checkpoint.blob;
  }
  return result;
}

state::SaveResult Controller::save() const { return game_.checkpoint(); }

state::LoadResult Controller::load(const state::Blob &checkpoint) {
  const auto result = game_.restore(checkpoint);
  if (result) {
    restart_checkpoint_ = checkpoint;
  }
  return result;
}

bool Controller::restart() {
  return !restart_checkpoint_.empty() && game_.restore(restart_checkpoint_);
}

CommandCheck Controller::runOne(const Command &command) {
  return std::visit(
      [this](const auto &value) -> CommandCheck {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, SetupGame>) {
          return game_.setupGame(value);
        } else if constexpr (std::is_same_v<T, PlaceModule>) {
          return game_.placeModule(value);
        } else if constexpr (std::is_same_v<T, ChangeUse>) {
          return game_.changeUse(value);
        } else if constexpr (std::is_same_v<T, Bank>) {
          return game_.bank(value);
        } else if constexpr (std::is_same_v<T, TradeCash>) {
          return game_.tradeCash(value);
        } else if constexpr (std::is_same_v<T, TradeModule>) {
          return game_.tradeModule(value);
        } else if constexpr (std::is_same_v<T, TradeTechnology>) {
          return game_.tradeTechnology(value);
        } else if constexpr (std::is_same_v<T, LaunchProbe>) {
          return game_.launchProbe(value);
        } else if constexpr (std::is_same_v<T, LoadShuttle>) {
          return game_.loadShuttle(value);
        } else if constexpr (std::is_same_v<T, SetCharge>) {
          return game_.setCharge(value);
        } else if constexpr (std::is_same_v<T, SetResearchGoal>) {
          return game_.setResearchGoal(value);
        } else if constexpr (std::is_same_v<T, NewStation>) {
          return game_.newStation(value);
        } else if constexpr (std::is_same_v<T, ShiftStation>) {
          return game_.shiftStation(value);
        } else if constexpr (std::is_same_v<T, Advertise>) {
          return game_.advertise(value);
        } else if constexpr (std::is_same_v<T, OpenShuttles>) {
          return game_.openShuttles(value);
        } else if constexpr (std::is_same_v<T, ChooseClass>) {
          return game_.chooseClass(value);
        } else if constexpr (std::is_same_v<T, Deliver>) {
          return game_.deliver(value);
        } else if constexpr (std::is_same_v<T, MoveStation>) {
          return game_.moveStation(value);
        } else if constexpr (std::is_same_v<T, RenameStation>) {
          return game_.renameStation(value);
        } else if constexpr (std::is_same_v<T, LaunchCargoliner>) {
          return game_.launchCargoliner(value);
        } else {
          return game_.nextQuarter();
        }
      },
      command);
}

}  // namespace eos::game
