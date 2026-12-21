#include "Construction.hpp"

#include <array>
#include <optional>

#include "../GameConstants.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::construction {
namespace {

struct Coordinate {
  std::size_t row;
  std::size_t column;
};

struct Offset {
  int row;
  int column;
};

// The four formulas of $D43E-$D487 (construction.md R2): source tile (r, c) relative to
// the anchor cell.
Offset rotate(int r, int c, Rotation rotation) noexcept {
  switch (rotation) {
    case Rotation::kQuarter:
      return {c, r};
    case Rotation::kHalf:
      return {r, -c};
    case Rotation::kThreeQuarter:
      return {-c, -r};
    case Rotation::kZero:
      break;
  }
  return {-r, c};
}

// Source bit b shows on grid side (b + rotation) & 3 ($D01A[(4 - rot + side) & 3]).
std::uint8_t rotate_bits(std::uint8_t bits, Rotation rotation) noexcept {
  for (std::uint8_t i = 0; i < static_cast<std::uint8_t>(rotation); ++i) {
    bits = static_cast<std::uint8_t>(
        ((bits << 1) & 0x0F) | // unexplained: GAM-24
        ((bits >> 3) & 1));
  }
  return static_cast<std::uint8_t>(bits & 0x0F); // unexplained: GAM-24
}

bool board_has_module(const Station &station) noexcept {
  return !station.anchors.empty();
}

std::int32_t signed_value(std::int16_t value, UseState old,
                          UseState next) noexcept {
  const bool old_active = old != UseState::kInactive;
  const bool new_active = next != UseState::kInactive;
  if (old_active == new_active) {
    return 0;
  }
  return new_active ? static_cast<std::int32_t>(value)
                    : -static_cast<std::int32_t>(value);
}

// The first total whose supply is below its demand, in the order $DD0E adds and removes
// them (Power, GGym, Life; construction.md R4), or nothing when all are covered.
std::optional<SupportField> short_field(const SupportTotal &total) noexcept {
  if (total.power < 0)
    return SupportField::kPower;
  if (total.galley_gym < 0)
    return SupportField::kGalleyGym;
  if (total.life < 0)
    return SupportField::kLife;
  return std::nullopt;
}

void apply_support(AnchoredModule &module, UseState state,
                   SupportTotal &total) noexcept {
  total.life += signed_value(module.life, module.use, state);
  total.galley_gym += signed_value(module.galley_gym, module.use, state);
  total.power += signed_value(module.power, module.use, state);
  if (module.use == UseState::kInactive && state != UseState::kInactive) {
    total.crew += module.crew;
  } else if (module.use != UseState::kInactive &&
             state == UseState::kInactive) {
    total.crew -= module.crew;
  }
  module.use = state;
}

// $D555 for every core tile: true when one side of the module being placed has a
// connection point and the neighbour on that side has one on the opposite side.
bool joined(const Station &station, const std::vector<Coordinate> &coordinates,
            const std::vector<std::uint8_t> &connections) noexcept {
  for (std::size_t i = 0; i < coordinates.size(); ++i) {
    for (std::size_t side = 0; side < 4; ++side) {
      if ((connections[i] & (1U << side)) == 0) {
        continue;
      }
      const auto row = static_cast<std::int64_t>(coordinates[i].row) + kSideRowStep[side];
      const auto column =
          static_cast<std::int64_t>(coordinates[i].column) + kSideColumnStep[side];
      if (row < 0 || column < 0 || row >= static_cast<std::int64_t>(kGridHeight) ||
          column >= static_cast<std::int64_t>(kGridWidth)) {
        continue;
      }
      const auto &neighbour =
          station.cells[static_cast<std::size_t>(row) * kGridWidth +
                        static_cast<std::size_t>(column)];
      if (neighbour.placed &&
          (neighbour.placed->connection_bits & (1U << ((side + 2) % 4)))) {
        return true;
      }
    }
  }
  return false;
}

std::size_t grid_index(Coordinate coordinate) noexcept {
  return coordinate.row * kGridWidth + coordinate.column;
}

}  // namespace

std::vector<FootprintCell> footprint(
    const std::array<std::uint8_t, 16> &tiles,
    const std::array<std::uint8_t, 4> &core_connection_bytes,
    Rotation rotation) {
  std::vector<FootprintCell> cells;
  cells.reserve(tiles.size());
  for (int r = 0; r < static_cast<int>(kFootprintWidth); ++r) {
    for (int c = 0; c < static_cast<int>(kFootprintWidth); ++c) {
      const auto tile = tiles[static_cast<std::size_t>(r) * kFootprintWidth +
                              static_cast<std::size_t>(c)];
      if (tile == kEmptyTile) {
        continue;
      }
      const auto offset = rotate(r, c, rotation);
      std::uint8_t sides = 0;
      if (r < 2 && c < 2) {
        sides = rotate_bits(
            static_cast<std::uint8_t>(
                core_connection_bytes[static_cast<std::size_t>(2 * r + c)] & 0x0F),
            rotation);
      }
      cells.push_back({offset.row, offset.column, tile, sides});
    }
  }
  return cells;
}

bool ConstructionFunds::can_afford(eos::model::Megacredits price) const noexcept {
  return cash >= price;
}

SupportTotal support(const Station &station) noexcept {
  SupportTotal result;
  for (const auto &module : station.anchors) {
    if (module.use == UseState::kInactive) {
      continue;
    }
    result.life += module.life;
    result.galley_gym += module.galley_gym;
    result.power += module.power;
    result.crew += module.crew;
  }
  return result;
}

std::size_t count_anchors(const Station &station) noexcept {
  return station.anchors.size();
}

std::uint8_t calculate_class(
    const Station &station, const std::vector<ClassRule> &rules) noexcept {
  std::uint8_t mask = 0;
  std::array<std::size_t, 256> counts{}; // unexplained: GAM-24
  for (const auto &module : station.anchors) {
    if (module.use != UseState::kInactive) {
      ++counts[module.class_group];
    }
  }
  for (const auto &rule : rules) {
    if (counts[rule.group] >= rule.required) {
      mask = static_cast<std::uint8_t>(mask | rule.mask);
    }
  }
  if (mask == 0 && !station.anchors.empty()) {
    mask = 2;
  }
  return mask ? static_cast<std::uint8_t>(0x20 | mask) : 0; // unexplained: GAM-24
}

PlaceResult ConstructionService::place(
    Station &station, ConstructionFunds funds,
    const PlaceModuleCommand &command) const {
  std::vector<Coordinate> coordinates;
  std::vector<PlacedTile> tiles;
  std::vector<std::uint8_t> connections;
  coordinates.reserve(16); // unexplained: GAM-24
  tiles.reserve(16); // unexplained: GAM-24
  connections.reserve(16); // unexplained: GAM-24

  const auto cells = footprint(command.plan.tiles_opaque,
                               command.plan.core_connection_bytes,
                               command.rotation);
  if (command.row >= kGridHeight || command.column >= kGridWidth) {
    return {funds.cash, funds.ready_stock, 0, ConstructionError::kOutsideGrid};
  }
  for (const auto &cell : cells) {
    // construction.md R2: every tile must be inside 0-11 x 0-11 (message 0).
    const auto row = static_cast<std::int64_t>(command.row) + cell.row;
    const auto column = static_cast<std::int64_t>(command.column) + cell.column;
    if (row < 0 || column < 0 || row >= static_cast<std::int64_t>(kGridHeight) ||
        column >= static_cast<std::int64_t>(kGridWidth)) {
      return {funds.cash, funds.ready_stock, 0,
              ConstructionError::kOutsideGrid};
    }
    coordinates.push_back(
        {static_cast<std::size_t>(row), static_cast<std::size_t>(column)});
    connections.push_back(cell.sides);
    tiles.push_back({cell.tile, cell.sides, station.anchors.size()});
  }
  // Tile (0, 0) is the anchor at every rotation; the anchor cell holds the module even
  // when that tile is $1E (construction.md R2).
  if (command.plan.tiles_opaque[0] == kEmptyTile) {
    coordinates.push_back({command.row, command.column});
    tiles.push_back({command.plan.tiles_opaque[0], 0, station.anchors.size()});
    connections.push_back(0);
  }
  if (tiles.empty()) {
    return {funds.cash, funds.ready_stock, 0,
            ConstructionError::kInvalidModule};
  }

  for (const auto &coordinate : coordinates) {
    if (!station.cells[grid_index(coordinate)].empty()) {
      return {funds.cash, funds.ready_stock, 0,
              ConstructionError::kOccupied};
    }
  }
  if (board_has_module(station) && !joined(station, coordinates, connections)) {
    return {funds.cash, funds.ready_stock, 0,
            ConstructionError::kBadConnection};
  }
  if (command.use_ready_stock) {
    if (funds.ready_stock == 0) {
      return {funds.cash, funds.ready_stock, 0,
              ConstructionError::kInsufficientStock};
    }
    --funds.ready_stock;
  } else {
    if (eos::game::finance::affordability(funds.cash, command.plan.price) !=
        eos::game::finance::FinanceError::kNone) {
      return {funds.cash, funds.ready_stock, 0,
              ConstructionError::kInsufficientCash};
    }
    const auto cash = funds.cash.checked_subtract(command.plan.price);
    if (!cash) {
      return {funds.cash, funds.ready_stock, 0,
              ConstructionError::kOverflow};
    }
    funds.cash = cash.value;
  }

  // construction.md R2: $F330 holds rotation and state at placement, the state being 2
  // (Inactive) for use kind 1/2 modules ($DA8A) and 0 otherwise.
  const UseState placed_use =
      use_kind(command.plan.id) != 0 ? UseState::kInactive : UseState::kResearch;
  const std::size_t anchor_index = station.anchors.size();
  for (std::size_t i = 0; i < coordinates.size(); ++i) {
    auto &cell = station.cells[grid_index(coordinates[i])];
    cell.station_byte = coordinates[i].row == command.row && coordinates[i].column == command.column
        ? command.plan.id
        : static_cast<std::uint8_t>(
              0x6E + // unexplained: GAM-24
              command.row * kGridWidth + command.column);
    cell.state_byte = static_cast<std::uint8_t>(
        static_cast<std::uint8_t>(command.rotation) | (static_cast<std::uint8_t>(placed_use) << 4));
    cell.placed = tiles[i];
    cell.placed->anchor_index = anchor_index;
  }
  station.anchors.push_back(
      {command.plan.id,
       command.row,
       command.column,
       command.rotation,
       placed_use,
       command.plan.class_group,
       command.plan.class_mask,
       command.plan.role,
       command.plan.life,
       command.plan.galley_gym,
       command.plan.power,
       command.plan.crew,
       command.plan.cargo_needed,
       command.plan.cargo_kind,
       command.plan.tiles_opaque});
  return {funds.cash, funds.ready_stock, anchor_index,
          ConstructionError::kNone};
}

StateChangeResult ConstructionService::set_use_state(
    Station &station, const StateChangeCommand &command) const noexcept {
  if (command.anchor >= station.anchors.size()) {
    return {ConstructionError::kInvalidModule, 0};
  }
  const auto target = station.anchors[command.anchor].definition_id;
  if (!use_allowed(target, command.state)) {
    return {ConstructionError::kInvalidModule, 0};
  }
  auto changed_anchors = station.anchors;
  SupportTotal totals = support(station);
  bool has_command = false;
  bool has_logistics = false;
  for (const auto &module : changed_anchors) {
    has_command = has_command || module.role == ModuleRole::kCommand;
    has_logistics =
        has_logistics || module.role == ModuleRole::kLogistics;
  }
  std::size_t changed = 0;
  for (std::size_t i = 0; i < changed_anchors.size(); ++i) {
    if (i != command.anchor &&
        (!command.all_of_type ||
         changed_anchors[i].definition_id != target)) {
      continue;
    }
    // R4: only an activation (old state 2, new state not 2) needs the Command and
    // Logistics modules ($D058, $D059); a change between active states does not.
    if (changed_anchors[i].use == UseState::kInactive && command.state != UseState::kInactive &&
        (!has_command || !has_logistics)) {
      return {ConstructionError::kInactiveSupport, 0};
    }
    apply_support(changed_anchors[i], command.state, totals);
    ++changed;
  }
  if (const auto field = short_field(totals)) {
    return {ConstructionError::kInsufficientSupply, 0, *field};
  }
  station.anchors.swap(changed_anchors);
  for (std::size_t i = 0; i < station.cells.size(); ++i) {
    auto &cell = station.cells[i];
    if (!cell.placed) {
      continue;
    }
    const auto &module = station.anchors[cell.placed->anchor_index];
    cell.state_byte = static_cast<std::uint8_t>(
        static_cast<std::uint8_t>(module.rotation) |
        (static_cast<std::uint8_t>(module.use) << 4));
  }
  return {ConstructionError::kNone, changed};
}

bool class_accepts_module(std::uint8_t station_class, std::uint8_t module) noexcept {
  switch (module) {
  case 27:
    return station_class == 8;
  case 28:
    return station_class == 9;
  case 29:
  case 30:
    return station_class == 10 || station_class == 19 || station_class == 20;
  case 31:
    return station_class == 19 || station_class == 20;
  case 32:
    return station_class == 20;
  case 33:
  case 34:
  case 35:
  case 36:
  case 37:
    return station_class == module - 22;
  default:
    return false;
  }
}

std::size_t delivery_counter(std::uint8_t module) noexcept {
  return module >= 29 && module <= 32 ? static_cast<std::size_t>(module - 29) : 0;
}

CompletionRule completion_rule(std::uint8_t station_class) noexcept {
  switch (station_class) {
  case 8:
    return {12, 0};
  case 9:
    return {20, 0};
  case 10:
    return {12, 0};
  case 11:
    return {8, 0};
  case 12:
    return {32, 0};
  case 13:
    return {40, 0};
  case 14:
    return {100, 40};
  case 15:
    return {15, 0};
  case 19:
    return {20, 0};
  case 20:
    return {36, 0};
  default:
    return {};
  }
}

std::uint16_t delivered_total(const Station &station) noexcept {
  std::uint16_t total = 0;
  for (const auto count : station.counters)
    total = static_cast<std::uint16_t>(total + count);
  return total;
}

DeliveryResult ConstructionService::deliver(
    Station &station,
    ConstructionFunds funds,
    const DeliverCargoCommand &command) const noexcept {
  const DeliveryResult unchanged{funds.cash, funds.ready_stock, ConstructionError::kNone};
  auto refused = [&](ConstructionError error) {
    auto result = unchanged;
    result.error = error;
    return result;
  };
  if (!class_accepts_module(station.station_class, command.module))
    return refused(ConstructionError::kCargoMismatch);
  const auto k = delivery_counter(command.module);
  if (station.complete || station.counters[k] >= command.cargo_needed)
    return refused(ConstructionError::kStationBuilt);
  auto result = unchanged;
  if (command.use_ready_stock) {
    if (funds.ready_stock == 0)
      return refused(ConstructionError::kInsufficientStock);
    result.ready_stock = static_cast<std::uint16_t>(funds.ready_stock - 1);
  } else {
    const auto remaining = funds.cash.checked_subtract(command.price);
    if (!remaining)
      return refused(ConstructionError::kInsufficientCash);
    result.cash = remaining.value;
  }
  ++station.counters[k];
  const auto rule = completion_rule(station.station_class);
  if (delivered_total(station) >= rule.total && station.ore >= rule.ore)
    station.complete = true;
  return result;
}

SelectionResult ConstructionService::select_station(
    const SelectionRequest &request) const noexcept {
  if (request.slot >= 32 || request.occupied) { // unexplained: GAM-24
    return {request.slot, request.funds.cash, request.permits,
            ConstructionError::kInvalidStationSlot};
  }
  constexpr eos::model::Megacredits kLicence =
      eos::model::Megacredits::from_ticks_unchecked(constants::kStationLicenceTicks);
  auto cash = request.funds.cash;
  auto permits = request.permits;
  if (request.slot != 0) {
    if (permits == 0) {
      return {request.slot, cash, permits,
              ConstructionError::kNoPermit};
    }
    const auto remaining = cash.checked_subtract(kLicence);
    if (!remaining) {
      return {request.slot, cash, permits,
              ConstructionError::kInsufficientCash};
    }
    cash = remaining.value;
    --permits;
  }
  return {request.slot, cash, permits, ConstructionError::kNone};
}

bool ConstructionService::technology_available(
    std::uint8_t level_letter, std::uint8_t level_number,
    std::uint8_t required_letter,
    std::uint8_t required_number) const noexcept {
  return level_letter > required_letter ||
         (level_letter == required_letter &&
          level_number >= required_number);
}

}  // namespace eos::game::construction
