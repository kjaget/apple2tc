#pragma once

#include <cstddef>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

namespace eos::game::queries {

// What a player should know before the quarter ends: what is at work, what comes in with the next
// quarter, and what is lost with this one. Facts of the state as it is; nothing is guessed but
// `income`, which is that of last quarter's use, and an estimate for the types that are new in
// commerce (ThisQuarterFigures::incomeLikely).
struct QuarterEnd {
  bool last{}; // the mission ends with this quarter
  // The stations: those with a module or built from cargo, their modules at work, and those that
  // are switched off although they have a use.
  std::size_t stations{};
  std::size_t modules{};
  std::size_t off{};
  // The money. `loan` is what will be missing, which the settlement takes as a loan (Upkeep.cpp).
  eos::model::Megacredits cash{};
  eos::model::Megacredits income{};
  eos::model::MegacreditDelta expenses{};
  eos::model::Megacredits loan{};
  std::size_t selling{}; // modules in commerce
  std::size_t newTypes{}; // the types in commerce whose income is an estimate
  std::size_t labs{}; // modules in research
  // Probes under way, and those of them that arrive with the next quarter.
  std::size_t probes{};
  std::size_t probesArriving{};
  // The shuttles: ready modules that nobody has placed are lost (Deliveries.cpp), and what is on
  // the flights that leave now arrives with the next quarter; so many tons there are still free.
  std::size_t lost{};
  std::size_t arriving{};
  std::size_t freeTons{};
};

// Empty for a player outside the players.
[[nodiscard]] QuarterEnd quarterEnd(const Game &game, std::size_t player);

} // namespace eos::game::queries
