#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

// Read side of the module list (op 37) and of a placed module (screen 47).
namespace eos::game::queries {

// The module groups of the Select A New Module list. Core (Command, Logistics, the
// support modules 2-6 and 38, and the Short and Long Connectors 7 and 8: the modules a
// basic station is built from, manual-rules HC1), Cargo and the commerce groups come from construction::kModuleRoleTable (role, and the
// class_group of the commerce rows: 1 Energy, 2 Comm, 3 Resource, 4 Shuttle,
// 5 Fabrication). Solar Collector (9) has the commerce role and no class group in the
// table; it is put in Energy because the Energy activity lists it (scenes-start.md
// section 73: Energy Platform, Solar Collector; the technology record's linked
// module types +$3C). Every other module is Other.
enum class ModuleGroup : std::uint8_t {
  kCore,
  kEnergy,
  kComm,
  kResource,
  kShuttle,
  kFabrication,
  kCargo,
  kOther,
};

[[nodiscard]] ModuleGroup moduleGroup(std::size_t module);

// The name of a module type; empty for a module id outside the definitions.
[[nodiscard]] std::string moduleName(const Game &game, std::size_t module);

// The technology a module type needs (record bytes +$18 to +$1A; the manual's Tech Needed).
struct TechnologyNeed {
  std::size_t activity{}; // the technology record, 0-15: the activity to research
  std::string name;
  char letter{};
  std::uint8_t number{};
  // The player's level in the activity now.
  char levelLetter{};
  std::uint8_t levelProgress{};
};

struct ModuleInfo {
  std::size_t id{};
  std::string name;
  ModuleGroup group{ModuleGroup::kOther};
  // Listed by op 37 for the player: the module has no technology need (tech index
  // $FF) or the player's level letter and number reach the module's. Op 37 lists
  // modules 0 to 38 only (construction.md R3), so module 39 (Probe) is never available.
  bool available{};
  std::optional<TechnologyNeed> need; // empty when no technology is needed
  eos::model::Megacredits price{};
  eos::model::Megacredits opCost{}; // the module's operating cost now
  eos::model::Megacredits baseCharge{};
  std::uint8_t crew{};
  std::int32_t life{}; // adds (+) or uses (-)
  std::int32_t galleyGym{};
  std::int32_t power{};
  std::uint8_t tons{}; // the module record's mass ("Uses n Tons", activities.md R8)
  std::uint16_t readyStock{}; // modules on shuttles waiting for the player ($F0C8+2m)
};

// The 40 module types of the player; empty for a player outside the players.
[[nodiscard]] std::vector<ModuleInfo> catalogue(const Game &game, std::size_t player);

struct PlacedModule {
  std::size_t anchor{}; // the cell holding the module id
  std::size_t id{};
  eos::game::construction::UseState use{eos::game::construction::UseState::kInactive};
  // allowedUses(id); empty for a module that takes no use.
  std::vector<eos::game::construction::UseState> allowedUses;
};

// The module covering the cell of the station, if any.
[[nodiscard]] std::optional<PlacedModule>
placedModule(const Game &game, std::size_t station, std::size_t cell);

// The uses the Use For screen offers a module type (construction.md R4 and
// scenes-construction.md section 47; construction::use_allowed), in its row order.
// UseState::kResearch is state 0, which the screen names Support for the support modules
// (2-6 and 38: Support, Inactive); the commerce modules (9-26) offer Research, Commerce
// and Inactive. Empty for the modules with no use kind (Command, Logistics, connectors,
// cargo and the rest): they keep state 0 and are always active.
[[nodiscard]] std::vector<eos::game::construction::UseState> allowedUses(std::size_t module);

// The op 47 name of a use for the module type: "Support" for state 0 of a support module,
// else "Research", "Commerce" or "Inactive"; empty for a module with no use.
[[nodiscard]] std::string useName(std::size_t module, eos::game::construction::UseState use);

// True when the player's level reaches the module's technology need.
[[nodiscard]] bool moduleAvailable(const Game &game, std::size_t player, std::size_t module);

// A per-module amount times a module count (a total operating cost); saturates at the
// largest amount a Megacredits holds.
[[nodiscard]] eos::model::Megacredits timesCount(eos::model::Megacredits each, std::size_t count);

} // namespace eos::game::queries
