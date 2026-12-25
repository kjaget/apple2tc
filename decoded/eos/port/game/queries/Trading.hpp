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

// What Trade Technology does for two players that can trade: the one place of its rules.
struct TechnologyGift {
  enum class Refusal {
    kNone,
    kNothingNew, // the original's rule: the level would not rise
    kAlreadyThisQuarter, // BalanceRules::oneTechnologyGift, this and the two below
    kHasLevel,
    kAtCap,
  };
  Refusal refusal{Refusal::kNone};
  finance::TechnologyLevel level; // the level that arrives
};
[[nodiscard]] TechnologyGift technologyGift(
    const eos::state::GameState &state,
    std::size_t player,
    std::size_t partner,
    std::size_t technology);

struct TradableTechnology {
  std::size_t technology{};
  std::string name;
  // Levels as kTradeTechnology reads them: letter and number per player.
  finance::TechnologyLevel offered; // the level that arrives: the donor's, up to the cap
  finance::TechnologyLevel partner; // the recipient's level
};

// Technologies whose gift from `player` to the partner technologyGift accepts (finance.md 4.9).
[[nodiscard]] std::vector<TradableTechnology>
tradableTechnologies(const Game &game, std::size_t player, std::size_t partner);

// A gift of the last quarter end, as one of its two players sees it.
struct LastGift {
  enum class Outcome { kArrived, kOtherHelpedMore, kNoLongerHelped };
  bool given{}; // by the player; otherwise received
  std::size_t other{}; // the other player
  eos::state::Gift::Kind kind{};
  std::size_t item{}; // module type or technology
  eos::model::Megacredits amount{}; // cash
  finance::TechnologyLevel level; // technology
  Outcome outcome{Outcome::kArrived};
};

// The player's gifts, arrived or not, and those that arrived for the player.
[[nodiscard]] std::vector<LastGift> lastGifts(const Game &game, std::size_t player);

} // namespace eos::game::queries
