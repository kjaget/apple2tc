#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../Game.hpp"

namespace eos::game::queries {

// The other players that can receive a gift: every non-empty slot but the
// donor (finance.md 4.9; an empty slot takes no trade, setup of P11 T5).
[[nodiscard]] std::vector<std::size_t> tradePartners(const Game &game, std::size_t player);

// BalanceRules::sameTime: a gift arrives at the start of next quarter, not at once.
[[nodiscard]] bool giftsArriveNextQuarter(const Game &game);

// Module types with ready stock > 0 (finance.md 4.7: "n Ready on shuttles";
// the trade is not offered at 0).
[[nodiscard]] std::vector<std::size_t> tradableModules(const Game &game, std::size_t player);

struct TradableTechnology {
  std::size_t technology{};
  std::string name;
  // Levels as kTradeTechnology reads them: letter and number per player.
  finance::TechnologyLevel offered; // the donor's level
  finance::TechnologyLevel partner; // the recipient's level
};

// Technologies whose level of `player` is higher than the partner's, using
// finance::TechnologyLevel::lower_than (finance.md 4.9).
[[nodiscard]] std::vector<TradableTechnology>
tradableTechnologies(const Game &game, std::size_t player, std::size_t partner);

} // namespace eos::game::queries
