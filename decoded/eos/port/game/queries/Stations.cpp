#include "Stations.hpp"

#include <algorithm>
#include <cstdio>

#include "../GameConstants.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {
namespace {

using eos::game::construction::UseState;

constexpr std::uint8_t kEmptyCell = constants::kEmptyGridCell; // $64
// A cell value at or above this is a pointer: anchor cell + $6E (construction.md R2,
// services.md 4.5, observed in checks/q_shift_station.cpp: the byte names an anchor).
constexpr std::size_t kPointerBase = constants::kPointerBase;

struct ClassRow {
  std::uint8_t code;
  const char *name;
};

// Screen 76 order and codes (see stationClassName). The original prints short forms
// (scenes-start.md section 76, observed): Sci Lab, Com Base, Life Sci, TransBase, ConstBase,
// Sp Hsptal, Settlmnt, Mat Plant, Fab Plant, Sp Colony, Explorer. The port differs on
// purpose and shows the full names (user, 2026-12-22). Sources:
// - Science Lab: news-texts.tsv mission:67; Life Science: game-texts.tsv mission-briefing:6;
// - Communications Base: manual-rules.md HA20 (news-texts.tsv mission:68 has "Communication
//   Base");
// - Transportation Base, Construction Base: a reading of the short form (inferred; no
//   source spells them out; the news of those classes says "Shuttle Base" and
//   "Construction Platform", mission:70 and 71);
// - Space Hospital, Materials Plant, Fabrication Plant, Space Colony, Jupiter Explorer: the
//   disk's module names (strings.tsv d2 01 0A-0D); Settlement: its "Settlement Life".
constexpr std::array<ClassRow, 18> kClassRows{{
    {0x00, "Free Form"},
    {0x20, "Class 2"},
    {0x21, "Science Lab"},
    {0x22, "Communications Base"},
    {0x24, "Life Science"},
    {0x28, "Transportation Base"},
    {0x30, "Construction Base"},
    {0x07, "Cargoliner"},
    {0x08, "Space Hospital"},
    {0x09, "Dry Dock"},
    {0x0A, "Settlement"},
    {0x0B, "Catcher"},
    {0x0C, "Materials Plant"},
    {0x0D, "Fabrication Plant"},
    {0x0E, "Space Colony"},
    {0x0F, "Jupiter Explorer"},
    {0x13, "Fuel Depot"},
    {0x14, "Ore Mine"},
}};

std::string hexClass(std::uint8_t code) {
  char text[16];
  std::snprintf(text, sizeof text, "Class $%02X", static_cast<unsigned>(code));
  return text;
}

// The anchor cell of a cell value, or empty for an empty cell or a value that names no
// module. A value below 40 is a module id at its own cell.
std::optional<std::size_t> anchorOf(const eos::model::Station &station, std::size_t cell) {
  const auto value = station.module_cells[cell];
  if (value < constants::kModuleTypeCount)
    return cell;
  if (value >= kPointerBase) {
    const std::size_t anchor = value - kPointerBase;
    if (anchor < kGridCells && station.module_cells[anchor] < constants::kModuleTypeCount)
      return anchor;
  }
  return std::nullopt;
}

UseState useOf(const eos::model::Station &station, std::size_t anchor) {
  const auto nibble = static_cast<std::uint8_t>(station.state_cells[anchor] >> 4U);
  return nibble <= 2 ? static_cast<UseState>(nibble) : UseState::kInactive;
}

void add(SupportLine &line, int value) {
  if (value >= 0)
    line.have += value;
  else
    line.use += -value;
}

// The stations are listed in slot order: the id is 32 x player + slot.
template <typename Rows>
void sortBySlot(const Game &game, Rows &rows) {
  const auto &stations = game.state().stations;
  std::stable_sort(rows.begin(), rows.end(), [&](const auto &a, const auto &b) {
    return stations[a.index].id.value() < stations[b.index].id.value();
  });
}

} // namespace

bool isStationRecord(const eos::model::Station &station) {
  return station.owner < 4;
}

std::string bodyName(const eos::model::Planet &planet, std::size_t body) {
  const auto &slots = planet.locations;
  const auto offset = body * 10;
  if (offset + 10 > slots.size())
    return {};
  const std::size_t length = std::min<std::size_t>(slots[offset], 9);
  std::string name;
  for (std::size_t i = 0; i < length; ++i) {
    const char c = static_cast<char>(slots[offset + 1 + i]);
    name.push_back(c >= ' ' && c <= '~' ? c : ' ');
  }
  const auto first = name.find_first_not_of(' ');
  if (first == std::string::npos)
    return {};
  return name.substr(first, name.find_last_not_of(' ') - first + 1);
}

std::vector<std::string> planetNames(const Game &game) {
  std::vector<std::string> names;
  for (const auto &planet : game.state().planets)
    names.push_back(nameText(planet.name.bytes));
  return names;
}

std::string stationClassName(std::uint8_t code) {
  for (const auto &row : kClassRows) {
    if (row.code == code)
      return row.name;
  }
  if (code >= 0x20 && (code & 0x1FU) != 0)
    return "Class 1"; // two or more bits (construction.md R5)
  return hexClass(code);
}

std::vector<StationInfo> stations(const Game &game, std::size_t player) {
  std::vector<StationInfo> result;
  const auto &state = game.state();
  if (player >= state.players.size())
    return result;
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    const auto &station = state.stations[i];
    if (!isStationRecord(station) || station.owner != player)
      continue;
    StationInfo info;
    info.index = i;
    info.classCode = station.station_class;
    info.className = stationClassName(info.classCode);
    info.planet = eos::model::raw(station.planet);
    info.body = station.location;
    if (info.planet < state.planets.size()) {
      info.planetName = nameText(state.planets[info.planet].name.bytes);
      info.location = bodyName(state.planets[info.planet], info.body);
    }
    info.complete = station.complete;
    for (std::size_t cell = 0; cell < kGridCells; ++cell) {
      if (station.module_cells[cell] >= constants::kModuleTypeCount)
        continue; // only anchors carry a module id
      if (useOf(station, cell) == UseState::kInactive)
        continue;
      const auto &definition = state.module_definitions[station.module_cells[cell]];
      add(info.life, definition.life);
      add(info.galleyGym, definition.galley_gym);
      add(info.power, definition.power);
      info.crew += definition.crew;
    }
    result.push_back(std::move(info));
  }
  sortBySlot(game, result);
  return result;
}

std::vector<GridCell> grid(const Game &game, std::size_t station_index) {
  std::vector<GridCell> cells;
  const auto &stations = game.state().stations;
  if (station_index >= stations.size() || !isStationRecord(stations[station_index]))
    return cells;
  const auto &station = stations[station_index];
  cells.resize(kGridCells);
  for (std::size_t cell = 0; cell < kGridCells; ++cell) {
    const auto anchor = anchorOf(station, cell);
    if (!anchor)
      continue;
    cells[cell].module = station.module_cells[*anchor];
    cells[cell].anchor = *anchor;
    cells[cell].use = useOf(station, *anchor);
  }
  // Each anchor's footprint at its rotation ($F330 low nibble) gives the connection
  // points of the cells it covers.
  for (std::size_t anchor = 0; anchor < kGridCells; ++anchor) {
    if (!cells[anchor].anchor || *cells[anchor].anchor != anchor)
      continue;
    const auto nibble = static_cast<unsigned>(station.state_cells[anchor] & 0x0FU);
    if (nibble > 3)
      continue;
    const auto rotation = static_cast<construction::Rotation>(nibble);
    const int row = static_cast<int>(anchor / constants::kStationGridSide);
    const int column = static_cast<int>(anchor % constants::kStationGridSide);
    const int side = static_cast<int>(constants::kStationGridSide);
    for (const auto &part : moduleFootprint(game, *cells[anchor].module, rotation)) {
      const int r = row + part.row;
      const int c = column + part.column;
      if (r < 0 || c < 0 || r >= side || c >= side)
        continue;
      auto &target = cells[static_cast<std::size_t>(r * side + c)];
      if (target.anchor == anchor) {
        target.connections = part.sides;
        target.rotation = rotation;
      }
    }
  }
  return cells;
}

std::vector<construction::FootprintCell> moduleFootprint(
    const Game &game, std::size_t module, construction::Rotation rotation) {
  const auto &definitions = game.state().module_definitions;
  if (module >= definitions.size())
    return {};
  const auto &definition = definitions[module];
  return construction::footprint(definition.tiles, definition.connections, rotation);
}

std::vector<ClassCount> stationsByClass(const Game &game, std::size_t player) {
  std::vector<ClassCount> result;
  const auto &state = game.state();
  if (player >= state.players.size())
    return result;
  for (const auto &row : kClassRows)
    result.push_back({row.code, row.name, 0});
  // Only built stations are tallied: a station opened but with no module placed yet is in
  // no class, and the unopened slots are not stations at all. A station built from cargo has
  // its class from the start and never a module on the grid.
  for (const auto &station : state.stations) {
    if (!isStationRecord(station) || station.owner != player)
      continue;
    bool built = construction::built_from_cargo(station.station_class);
    for (std::size_t cell = 0; cell < kGridCells && !built; ++cell)
      built = station.module_cells[cell] < constants::kModuleTypeCount;
    if (!built)
      continue;
    const auto code = station.station_class;
    auto found = std::find_if(
        result.begin(), result.end(), [&](const ClassCount &row) { return row.classCode == code; });
    if (found == result.end()) {
      // Several class bits are shown as Class 1 and a byte with no row is not counted
      // on this screen (no row evidence).
      continue;
    }
    ++found->count;
  }
  return result;
}

std::vector<StationHolding>
stationsHolding(const Game &game, std::size_t player, std::size_t module) {
  std::vector<StationHolding> result;
  const auto &state = game.state();
  if (player >= state.players.size() || module >= constants::kModuleTypeCount)
    return result;
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    const auto &station = state.stations[i];
    if (!isStationRecord(station) || station.owner != player)
      continue;
    for (std::size_t cell = 0; cell < kGridCells; ++cell) {
      if (station.module_cells[cell] == module) {
        result.push_back({i, cell});
        break;
      }
    }
  }
  std::stable_sort(result.begin(), result.end(), [&](const auto &a, const auto &b) {
    return state.stations[a.station].id.value() < state.stations[b.station].id.value();
  });
  return result;
}

} // namespace eos::game::queries
