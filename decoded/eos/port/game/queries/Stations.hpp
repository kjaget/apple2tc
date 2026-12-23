#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "../Game.hpp"

// Read side of the stations: the list, the 12x12 grid and the class counts.
namespace eos::game::queries {

inline constexpr std::size_t kGridCells = eos::model::Station::kCellCount; // 144

// A support total of a station: what active modules add (have) and what they use.
// Evidence: kb/notes/scenes-construction.md section 44 (Have/Using Life, GGym, Pwr
// from the support totals F282-F28D) and construction.md R4 (a module that is not
// Inactive adds its positive fields as supply and its negative fields as demand;
// an Inactive module counts for neither).
struct SupportLine {
  std::int32_t have{};
  std::int32_t use{};
};

struct StationInfo {
  std::size_t index{}; // an index into game.state().stations
  std::uint8_t classCode{}; // the stored class byte ($F46A)
  std::string className;
  std::size_t planet{}; // an index into game.state().planets
  std::string planetName;
  std::size_t body{}; // the location slot of the planet record
  std::string location; // the body's name from the planet record; empty if the slot is blank
  bool complete{};
  SupportLine life;
  SupportLine galleyGym;
  SupportLine power;
  std::size_t crew{}; // the crew of the active modules
};

// The stations of the player in slot order. A player index outside the players gives
// an empty list.
[[nodiscard]] std::vector<StationInfo> stations(const Game &game, std::size_t player);

// One cell of the 12x12 grid (row * 12 + column). `module` is the module type covering
// the cell and `anchor` the cell holding that module's id, which is where it was placed
// (the cell itself for the anchor, else the cell the pointer byte names); both are empty
// for an empty cell. `use` is the state of the covering module. `connections` holds the
// connection points that leave this cell, one bit per grid side in the order of
// construction::kSideRowStep (bit 0 left, 1 up, 2 right, 3 down): the module record's
// core byte for the tile, turned by the placed rotation (construction::footprint). A
// module may have several points on one cell and points on several cells.
struct GridCell {
  std::optional<std::uint8_t> module;
  std::optional<std::size_t> anchor;
  eos::game::construction::UseState use{eos::game::construction::UseState::kInactive};
  std::uint8_t connections{};
  // The rotation of the module; empty when its state byte holds none.
  std::optional<eos::game::construction::Rotation> rotation;
};

// The 144 cells of the station (an index into game.state().stations); empty when the
// index is out of range or the record is not a full station record.
[[nodiscard]] std::vector<GridCell> grid(const Game &game, std::size_t station);

// The footprint of a module type at a rotation (construction::footprint of its record):
// the cells relative to the anchor cell where it is placed, with their connection points.
// Empty for a module id outside the definitions.
[[nodiscard]] std::vector<eos::game::construction::FootprintCell> moduleFootprint(
    const Game &game, std::size_t module, eos::game::construction::Rotation rotation);

// The class name of a class byte. Evidence: kb/notes/scenes-start.md section 76 (the
// 18 names, observed) and construction.md R5, R6 (codes: 00 Free Form, 20 Class 2, one
// bit of 21 22 24 28 30 the class, several bits Class 1; 07 Cargoliner; 8-15, 19, 20
// the cargo classes; inferred from vars.tsv F46A and turn.md 4.3 steps 2-3). A byte
// with no row gives "Class $XX".
[[nodiscard]] std::string stationClassName(std::uint8_t code);

// The count of the player's stations per class, in the order of the Station Summary
// screen (screen 76): 8 rows in the left column, then 10 in the right.
struct ClassCount {
  std::uint8_t classCode{};
  std::string className;
  std::size_t count{};
};

// Only the player's built stations are counted (a station with at least one module cell, or of
// a class built from delivered cargo, which has none);
// an unopened slot or a station with no module is in no class. So with no station built
// every count is 0. The original's screen 76 shows 32 Free Form in a state with no station
// placed (observed); the port does not count the empty slots as Free Form. Empty for a player
// outside the players.
[[nodiscard]] std::vector<ClassCount> stationsByClass(const Game &game, std::size_t player);

struct StationHolding {
  std::size_t station{}; // an index into game.state().stations
  std::size_t anchor{}; // the first cell holding the module id
};

// The stations of the player with at least one placed module of the type, in slot order
// (whatever its use state, so a module set to Inactive counts).
[[nodiscard]] std::vector<StationHolding>
stationsHolding(const Game &game, std::size_t player, std::size_t module);

// True when the station is a full station record owned by a player.
[[nodiscard]] bool isStationRecord(const eos::model::Station &station);

// The body name from a planet record's 14 location slots (a length byte and up to 9
// characters; a blank slot gives an empty name). Evidence: kb/notes/data.md, planets.
[[nodiscard]] std::string bodyName(const eos::model::Planet &planet, std::size_t body);

// The planet names, indexed by planet.
[[nodiscard]] std::vector<std::string> planetNames(const Game &game);

} // namespace eos::game::queries
