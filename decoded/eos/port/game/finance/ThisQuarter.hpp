#pragma once

#include <array>
#include <cstddef>

#include "../../model/Megacredits.hpp"
#include "../../state/State.hpp"
#include "LastQuarter.hpp"

// What the coming quarter end will bring if nothing more changes. The original has no such
// figures: its commerce screen (op 50) works out "Expect" for last quarter only.
//
// Expenses are exact: they are the settlement's upkeep (settlement/Upkeep.cpp). Income is not
// known, since the use percent depends on the other players' charges and on the demand drawn
// at the quarter end; it is given for full use, for last quarter's use, and with an estimate for
// the types that had no use then.
namespace eos::game::finance {

struct ThisQuarterFigures {
  // Modules in commerce now x charge now, the original's "Expect" with this quarter's values.
  // Entry m - kFirstFigureModule.
  std::array<eos::model::Megacredits, kFigureModules> expect{};
  eos::model::Megacredits incomeAtFullUse{}; // sum of expect
  // Each type at its use percent of last quarter; a type that had no module in commerce then
  // has no use percent and adds nothing.
  eos::model::Megacredits incomeAtLastUse{};
  std::size_t typesWithoutUse{}; // the types in commerce now that add nothing for that reason
  // As incomeAtLastUse, but a type without a use percent counts with the one the settlement would
  // give it for today's charge, demand and ads, next to what the others had in commerce last
  // quarter. The demand and the ads still move before it does, so this is an estimate.
  eos::model::Megacredits incomeLikely{};
  // Every module that is not Inactive at its cost now, less the refund for sponsored research.
  eos::model::MegacreditDelta expenses{};
};

// All zero for a player outside the players.
[[nodiscard]] ThisQuarterFigures thisQuarter(
    const eos::state::GameState &state,
    std::size_t player);

} // namespace eos::game::finance
