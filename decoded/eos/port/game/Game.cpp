#include "Game.hpp"

namespace eos::game {

Game::Game() = default;

bool Game::isPlayerTurn(std::size_t player) const noexcept {
  return phase_ == Phase::kPlayerTurn && player < state_.play.kinds.size() &&
      state_.play.kinds[player] == static_cast<std::uint8_t>(PlayerKind::kHuman);
}

}  // namespace eos::game
