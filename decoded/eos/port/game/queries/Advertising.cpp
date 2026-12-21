#include "Advertising.hpp"

#include "../GameConstants.hpp"

namespace eos::game::queries {

AdOffers adOffers(const Game &game, std::size_t player) {
  AdOffers result;
  if (player >= game.state().players.size())
    return result;
  result.enabled = game.state().play.ads && game.isPlayerTurn(player);
  result.cash = game.state().players[player].cash;
  for (std::size_t kind = 0; kind < result.offers.size(); ++kind) {
    auto &offer = result.offers[kind];
    offer.kind = kind;
    offer.price = eos::model::Megacredits::from_ticks_unchecked(
        static_cast<std::uint32_t>(kind + 1) * constants::kAdPriceStepTicks);
    offer.affordable = result.cash >= offer.price;
  }
  return result;
}

} // namespace eos::game::queries
