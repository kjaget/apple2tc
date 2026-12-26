#pragma once

#include <array>
#include <cstddef>

#include "../../model/Megacredits.hpp"
#include "../../state/State.hpp"

// Last quarter's figures as the original computes them on each draw of the bank screen
// ($DEF6, $D374, op 59 $DA2D/$D75B; kb/notes/finance.md 4.5, observed:
// checks/vectors/bank-figures.tsv).
//
// The port differs on purpose in one place: the sponsor part of expenses. The original takes
// off the sponsored modules in research now, with no clamp, so the refund can exceed the cost:
// expenses then wrap below zero, the profit grows and so may the loan limit. The port takes off
// those in research last quarter, the quarter whose cost it is. The original's behaviour is
// recorded in kb/notes/finance.md 4.5.
namespace eos::game::finance {

inline constexpr std::size_t kFirstFigureModule = 9;
inline constexpr std::size_t kLastFigureModule = 27;
inline constexpr std::size_t kFigureModules = kLastFigureModule - kFirstFigureModule + 1;

// The four figures of one commerce module type; n = modules in commerce last quarter.
struct ModuleFigures {
  eos::model::Megacredits expect{}; // n x charge of last quarter
  eos::model::Megacredits receive{}; // expect x use percent / 100
  eos::model::Megacredits totalOp{}; // n x operating cost of last quarter
  eos::model::MegacreditDelta profit{}; // receive - totalOp
};

struct LastQuarterFigures {
  eos::model::Megacredits expected{}; // sum of expect ($D0E0)
  eos::model::Megacredits actual{}; // sum of receive ($D0E4)
  // Every module of last quarter at last quarter's cost, less the sponsored modules in
  // research then (not now, as in the original's $D0E8; see above).
  eos::model::MegacreditDelta expenses{};
  // The three parts of the expenses: the modules in commerce (the sum of totalOp), those in
  // research that no sponsor paid for, and the rest, which keeps the stations running.
  eos::model::MegacreditDelta commerceCost{}, researchCost{}, stationCost{};
  eos::model::MegacreditDelta profit{}; // actual - expenses ($D0EC)
  eos::model::Megacredits thisQuarterCash{}; // last quarter cash + profit, at least 0
  eos::model::Megacredits loanLimit{}; // loan_limit_for(profit) ($D0F4)
  eos::model::Megacredits loanRoom{}; // loanLimit - loans, at least 0 ($D0F8)
  eos::model::Megacredits totalCash{}; // cash + savings + loanRoom ($D0FC)
  // Entry m - kFirstFigureModule.
  std::array<ModuleFigures, kFigureModules> modules{};
};

// All zero for a player outside the players.
[[nodiscard]] LastQuarterFigures lastQuarter(
    const eos::state::GameState &state,
    std::size_t player);

// Op 59 ($DA2D, activities.md R13): the player sponsors a technology linked to the module
// type; types 9-27 only. A technology record holds its sponsor's player number at +$2D
// (100 = none). Same rule as the refund in settlement/Upkeep.cpp.
[[nodiscard]] bool
isSponsored(const eos::state::GameState &state, std::size_t player, std::size_t module);

} // namespace eos::game::finance
