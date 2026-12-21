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

bool Controller::process(const Command &command, bool settle) {
  if (!runOne(command)) {
    return false;
  }
  if ((std::holds_alternative<ConfigurePlayer>(command) ||
       std::holds_alternative<SetupGame>(command)) &&
      game_.phase() == Phase::kPlayerTurn) {
    const auto checkpoint = save();
    if (!checkpoint) {
      return false;
    }
    restart_checkpoint_ = checkpoint.blob;
  }
  if (settle && game_.phase() == Phase::kPlayerTurn) {
    return game_.nextQuarter();
  }
  return true;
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

bool Controller::runOne(const Command &command) {
  return std::visit(
      [this](const auto &value) -> bool {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, ChooseTitle>) {
          return game_.chooseTitle(value);
        } else if constexpr (std::is_same_v<T, ChooseMission>) {
          return game_.chooseMission(value);
        } else if constexpr (std::is_same_v<T, ChooseColor>) {
          return game_.chooseColor(value);
        } else if constexpr (std::is_same_v<T, ConfigurePlayer>) {
          return game_.configurePlayer(value);
        } else if constexpr (std::is_same_v<T, SetupGame>) {
          return game_.setupGame(value);
        } else if constexpr (std::is_same_v<T, LegalAction>) {
          return game_.acceptAction(value);
        } else if constexpr (std::is_same_v<T, NewStation>) {
          return game_.newStation(value);
        } else if constexpr (std::is_same_v<T, ShiftStation>) {
          return game_.shiftStation(value);
        } else if constexpr (std::is_same_v<T, Advertise>) {
          return game_.advertise(value);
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
