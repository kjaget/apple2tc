#include "Game.hpp"

#include "../data/generated/records.hpp"

namespace eos::game {

bool Game::chooseTitle(const ChooseTitle &command) {
  if (phase_ != Phase::kTitle || command.choice != TitleChoice::kNewGame) {
    return false;
  }
  phase_ = Phase::kMissionChoice;
  return true;
}

bool Game::chooseMission(const ChooseMission &command) {
  if (phase_ != Phase::kMissionChoice ||
      command.mission >= eos::data::kGameStates.size()) {
    return false;
  }
  mission_ = command.mission;
  configured_.fill(false);
  phase_ = Phase::kPlayerSetup;
  return true;
}

bool Game::chooseColor(const ChooseColor &command) {
  if (phase_ != Phase::kPlayerSetup || command.player >= players_.size()) {
    return false;
  }
  players_[command.player].color = command.color;
  return true;
}

bool Game::configurePlayer(const ConfigurePlayer &command) {
  if (phase_ != Phase::kPlayerSetup || command.player >= players_.size() ||
      command.setup.name.empty()) {
    return false;
  }
  players_[command.player] = command.setup;
  configured_[command.player] = true;
  return completeSetup();
}

bool Game::startNewGame(const NewGame &request) {
  if (request.mission >= eos::data::kGameStates.size()) {
    return false;
  }
  state_ = eos::state::game_state_from_record(request.mission);
  mission_ = request.mission;
  rng_seed_ = request.rng_seed;
  players_ = request.players;
  configured_.fill(true);
  runInitialSettlement();
  phase_ = Phase::kPlayerTurn;
  return eos::state::validate(state_) == eos::state::StateError::kNone;
}

bool Game::completeSetup() {
  for (const bool configured : configured_) {
    if (!configured) {
      return true;
    }
  }
  return startNewGame({mission_, rng_seed_, players_});
}

eos::state::SaveResult Game::checkpoint() const {
  return eos::state::save(state_);
}

eos::state::LoadResult Game::restore(const eos::state::Blob &checkpoint) {
  eos::state::GameState restored{};
  const auto result = eos::state::load(restored, checkpoint);
  if (!result) {
    return result;
  }
  state_ = std::move(restored);
  phase_ = Phase::kPlayerTurn;
  return result;
}

}  // namespace eos::game
