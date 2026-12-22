#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"
#include "../finance/ThisQuarter.hpp"

// Read side of the Commerce (op 50) screen. The module list is shared with Research.
namespace eos::game::queries {

// The commerce module types of the player: ids 9..27 whose technology need the player
// meets (the op 37 list, construction.md R3, through ConstructionService::
// technology_available; tech index $FF is always met), plus any id 9..27 of which the
// player has a placed module (a traded or delivered module whose level the player
// lacks), in id order. Ids 28-38 are left out: Dry Dock and the cargo modules have no
// commerce or research tables (activities.md section 3, the tables run over m = 9..28
// and the op 37 list for the charging and research screens stops below 28). At the
// start of a game: 9, 11, 12, 13, 14, 15, 17, 21, 22, 26.
[[nodiscard]] std::vector<std::size_t> commerceModuleTypes(const Game &game, std::size_t player);

struct CommerceRow {
  std::size_t id{};
  std::string name;
  // Modules in commerce: the modules that are not Inactive minus those in Research
  // (activities.md R4: owned now minus in research now). May be 0.
  std::size_t count{};
  // Count x charge now: the income of this quarter's end if all of it is used.
  eos::model::Megacredits expectNow{};
  std::size_t countLast{}; // modules in commerce last quarter
  // The stored use percentage of last quarter (activities.md R4, $8C).
  std::optional<std::uint8_t> usePercent;
  eos::model::Megacredits charge{}; // charge now, the figure the Chrg Up / Dn keys change
  eos::model::Megacredits chargedLast{}; // charge of last quarter
  eos::model::Megacredits opCostEach{}; // the module's operating cost now
  // Last quarter's figures (finance::lastQuarter), set in every row: totalOp is last
  // quarter's modules in commerce x last quarter's cost, so receive - totalOp = profit.
  eos::model::Megacredits totalOp{};
  std::optional<eos::model::Megacredits> expect;
  std::optional<eos::model::Megacredits> receive;
  std::optional<eos::model::MegacreditDelta> profit;
};

// Exactly one row per id of commerceModuleTypes, in that order, also when the player has
// none.
[[nodiscard]] std::vector<CommerceRow> commerceRows(const Game &game, std::size_t player);

// The player's income and expenses at the coming quarter end, all modules together.
[[nodiscard]] finance::ThisQuarterFigures projection(const Game &game, std::size_t player);

} // namespace eos::game::queries
