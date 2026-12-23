#include "Trading.hpp"

#include "Calendar.hpp"

namespace eos::game::queries {
namespace {

bool present(const Game &game, std::size_t player) {
  return player < game.state().players.size() &&
      game.playerSetups()[player].kind != PlayerKind::kEmpty;
}

} // namespace

std::vector<std::size_t> tradePartners(const Game &game, std::size_t player) {
  std::vector<std::size_t> result;
  if (!present(game, player))
    return result;
  for (std::size_t p = 0; p < game.state().players.size(); ++p) {
    if (p != player && present(game, p))
      result.push_back(p);
  }
  return result;
}

bool giftsArriveNextQuarter(const Game &game) {
  return game.state().play.rules.sameTime;
}

std::vector<std::size_t> tradableModules(const Game &game, std::size_t player) {
  std::vector<std::size_t> result;
  if (!present(game, player))
    return result;
  const auto &record = game.state().players[player];
  for (std::size_t m = 0; m < game.state().module_definitions.size(); ++m) {
    if (record.ready_stock[m] > 0)
      result.push_back(m);
  }
  return result;
}

std::vector<TradableTechnology>
tradableTechnologies(const Game &game, std::size_t player, std::size_t partner) {
  std::vector<TradableTechnology> result;
  if (!present(game, player) || !present(game, partner) || player == partner)
    return result;
  const auto &technologies = game.state().technologies;
  for (std::size_t t = 0; t < technologies.size(); ++t) {
    const auto &tech = technologies[t];
    const finance::TechnologyLevel offered{tech.level_letter[player], tech.level_progress[player]};
    const finance::TechnologyLevel theirs{tech.level_letter[partner], tech.level_progress[partner]};
    if (theirs.lower_than(offered))
      result.push_back({t, nameText(tech.name.bytes), offered, theirs});
  }
  return result;
}

} // namespace eos::game::queries
