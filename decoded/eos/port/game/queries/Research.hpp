#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

// Read side of the Research Goal (op 52) screen. Its module list is the commerce list.
namespace eos::game::queries {

struct ResearchRow {
  std::size_t id{};
  std::string name;
  // Modules in research ($F106+2m, activities.md section 3). May be 0.
  std::size_t count{};
  eos::model::Megacredits opCostEach{}; // the module's operating cost now
  // Modules in research x operating cost (the cost the next settlement charges,
  // turn.md 4.3 step 12). Not lowered when `sponsored`, though the settlement refunds it.
  eos::model::Megacredits totalOp{};
  // Enhancements and Breakthroughs rolled by the last settlement (+$156+2m, +$17E+2m;
  // turn.md 4.3 step 9, activities.md R12 `$84`, `$86`). Always set; optional only for
  // the screen's "--" convention.
  std::optional<std::uint16_t> enhancements;
  std::optional<std::uint16_t> breakthroughs;
  // The research goal of the player for the type: 1 Enhancements, 2 Breakthroughs
  // (activities.md R12, stored at +$1B8 + m - 9).
  std::uint8_t goal{};
  // Enhancements are found as often as Breakthroughs (state::BalanceRules::equalGoals).
  bool equalGoals{};
  // The player sponsors a technology linked to the type (op 59, activities.md R13): the
  // settlement refunds the operating cost of the modules in research.
  bool sponsored{};
};

// Exactly one row per id of commerceModuleTypes, in that order.
[[nodiscard]] std::vector<ResearchRow> researchRows(const Game &game, std::size_t player);

// All rows together.
struct ResearchTotals {
  std::size_t count{}; // modules in research
  eos::model::Megacredits cost{}; // of those that no sponsor pays for
  eos::model::Megacredits sponsored{}; // what the sponsors pay
  // Found at the last quarter end.
  std::uint32_t enhancements{};
  std::uint32_t breakthroughs{};
};
[[nodiscard]] ResearchTotals researchTotals(const std::vector<ResearchRow> &rows);

} // namespace eos::game::queries
