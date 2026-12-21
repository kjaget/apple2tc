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
// R2-R8, construction.md R6-R8). Rules settled by T22 as `inferred` are ported; the
// command checks below are the same functions the commands run, so a screen and a
// command agree.
namespace eos::game::queries {

// The answer to "would this command be accepted": the original's text as `reason` (or a
// port text where the original shows none).
struct Check {
  bool allowed{};
  std::string reason; // empty when allowed
};

[[nodiscard]] Check canChooseClass(const Game &game, const ChooseClass &command);
[[nodiscard]] Check canDeliver(const Game &game, const Deliver &command);
[[nodiscard]] Check canMoveStation(const Game &game, const MoveStation &command);
[[nodiscard]] Check canRenameStation(const Game &game, const RenameStation &command);
[[nodiscard]] Check canLaunchCargoliner(const Game &game, const LaunchCargoliner &command);

struct ClassChoice {
  std::uint8_t code{};
  std::string name;
  bool allowed{};
  std::string reason; // empty when allowed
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

struct ClassInfo {
  std::uint8_t classCode{};
  std::string className;
  bool complete{};
  Date startDate;
  Place location;
  std::optional<std::uint8_t> fuel; // a Cargoliner's $F28E
  std::optional<std::uint8_t> fuelCost; // a Cargoliner's cost of leaving this place
  std::array<CargoLine, 4> cargo{};
  // $F28F, for the classes whose line shows it (Catcher, Materials Plant, Fabrication
  // Plant, Space Colony, Ore Mine). No rule of the port adds ore (R7 gives none).
  std::optional<std::uint8_t> ore;
  std::vector<ClassChoice> classChoices; // all 18 entries of the class list, in item order
  std::vector<DeliverableModule> deliverable; // empty unless the class is an advanced one
  std::optional<CargolinerInfo> cargoliner; // a Cargoliner or a complete Jupiter Explorer
};

// The class info of a station (an index into game.state().stations); empty when the
// index is out of range or the record is not a full station record.
[[nodiscard]] std::optional<ClassInfo> classInfo(const Game &game, std::size_t station);

} // namespace eos::game::queries
