#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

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
  // The stored use percentage of last quarter (activities.md R4, $8C).
  std::optional<std::uint8_t> usePercent;
  eos::model::Megacredits charge{}; // charge now, the figure the Chrg Up / Dn keys change
  eos::model::Megacredits chargedLast{}; // charge of last quarter
  eos::model::Megacredits opCostEach{}; // the module's operating cost now
  // Modules in commerce x operating cost: what the next settlement charges for them
  // (turn.md 4.3 step 12). The screen's own Total Op is last quarter's count x
  // last quarter's cost; those stored values are not read (see expect).
  eos::model::Megacredits totalOp{};
  // Expect, Receive and Profit need last quarter's module counts ($F078+2m,
  // $F12E+2m, activities.md R4), which the port's settlement does not keep: empty.
  std::optional<eos::model::Megacredits> expect;
  std::optional<eos::model::Megacredits> receive;
  std::optional<eos::model::MegacreditDelta> profit;
};

// Exactly one row per id of commerceModuleTypes, in that order, also when the player has
// none.
[[nodiscard]] std::vector<CommerceRow> commerceRows(const Game &game, std::size_t player);

} // namespace eos::game::queries
