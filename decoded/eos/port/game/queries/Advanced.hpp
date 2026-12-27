#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"
#include "Calendar.hpp"

// Read side of the advanced stations (op 35, 42, 43, 49; kb/notes/stations-advanced.md
// R2-R8, construction.md R6-R8). Rules settled by T22 as `inferred` are ported.
namespace eos::game::queries {

struct ClassChoice {
  std::uint8_t code{};
  std::string name;
  bool allowed{};
  std::string reason; // empty when allowed
};

// How near the modules of a modular station bring it to one of the five types.
struct TypeProgress {
  std::string name;
  unsigned have{};
  unsigned needed{};
  std::uint8_t code{}; // the class byte of the type
};

// One delivery counter ($F290 + k) of the station and the module that feeds it. `needed`
// is that module's cargo_needed when the station's class takes the module, else 0.
struct CargoLine {
  std::size_t module{};
  std::uint8_t delivered{};
  std::uint8_t needed{};
};

// A module the station's class takes, with the player's ready stock and the price.
struct DeliverableModule {
  std::size_t module{};
  std::uint16_t readyStock{};
  eos::model::Megacredits price{};
};

struct Place {
  std::size_t planet{};
  std::size_t body{};
  std::string name; // the body's name from the planet record
};

struct FlightDestination {
  std::size_t planet{};
  std::size_t body{};
  std::string name;
  bool allowed{};
  std::string reason; // empty when allowed
  std::optional<std::uint8_t> eta; // quarters to arrival
};

enum class LinerState { kDocked, kInFlight };

struct CargolinerInfo {
  LinerState state{LinerState::kDocked};
  std::vector<FlightDestination> destinations; // every named body of every world
  std::optional<std::uint8_t> arrival; // quarters left, while in flight
};

// What completes a station built from cargo (construction::completion_rule).
struct BuildProgress {
  std::uint16_t delivered{}; // the four counters together
  std::uint16_t needed{};
  std::uint8_t oreNeeded{}; // 0 when the class needs no ore; the ore held is ClassInfo::ore
};

struct ClassInfo {
  std::uint8_t classCode{};
  std::string className;
  bool complete{};
  Date startDate;
  Place location;
  std::optional<std::uint8_t> fuel; // a Cargoliner's $F28E
  std::optional<std::uint8_t> fuelCost; // a Cargoliner's cost of leaving this place
  std::array<CargoLine, 4> cargo{};
  std::optional<BuildProgress> build; // a station built from cargo (codes 8-$1F)
  // $F28F, for the classes whose line shows it (Catcher, Materials Plant, Fabrication
  // Plant, Space Colony, Ore Mine). The quarter's end sets it (settlement/ColonySupply.cpp).
  std::optional<std::uint8_t> ore;
  std::vector<TypeProgress> types; // a modular station: the types it has modules for
  unsigned typeNeeded{}; // so many active modules of one kind make a type
  std::vector<ClassChoice> classChoices; // all 18 entries of the class list, in item order
  std::vector<DeliverableModule> deliverable; // empty unless the class is an advanced one
  std::optional<CargolinerInfo> cargoliner; // a Cargoliner or a complete Jupiter Explorer
};

// The complete stations of one class of the ore chain at a planet.
struct OreStage {
  std::uint8_t classCode{};
  std::size_t stations{};
  std::size_t perQuarter{}; // what they can pass on together
};

// The player's first incomplete Space Colony at the planet, in slot order.
struct OreColony {
  eos::model::StationId station{}; // all ore of the planet goes to this one
  std::uint8_t ore{};
  std::uint8_t needed{};
  std::optional<unsigned> quartersLeft; // rounded up; empty when the chain passes nothing on
};

// The supply of a player's Space Colony at a planet (settlement/ColonySupply.cpp, $E2E2):
// Ore Mines dig, Catchers pass on, the two plants work up to 4 units each, per quarter.
struct OreChain {
  std::array<OreStage, 4> stages{}; // Ore Mine, Catcher, Materials Plant, Fabrication Plant
  std::size_t perQuarter{}; // the least of the four
  std::vector<std::uint8_t> bottleneck; // the classes with that least; empty when all are equal
  std::optional<OreColony> colony; // empty: the ore is lost
};

// The chain of the player's complete stations at the planet, whatever the body.
[[nodiscard]] OreChain oreChain(const Game &game, std::size_t player, std::size_t planet);

// The class info of a station (an index into game.state().stations); empty when the
// index is out of range or the record is not a full station record.
[[nodiscard]] std::optional<ClassInfo> classInfo(const Game &game, std::size_t station);

} // namespace eos::game::queries
