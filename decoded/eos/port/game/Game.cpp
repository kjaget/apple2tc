#include "Game.hpp"

namespace eos::game {

Game::Game() = default;

bool Game::isPlayerTurn(std::size_t player) const noexcept {
  return phase_ == Phase::kPlayerTurn && player < players_.size() &&
      players_[player].kind == PlayerKind::kHuman;
}

}  // namespace eos::game
