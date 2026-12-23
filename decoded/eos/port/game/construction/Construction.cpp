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
    bits =
        static_cast<std::uint8_t>(((bits << 1) & constants::kConnectionMask) | ((bits >> 3) & 1));
  }
  return static_cast<std::uint8_t>(bits & constants::kConnectionMask);
}

bool board_has_module(const StationGrid &grid) noexcept {
  return !grid.anchors.empty();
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
bool joined(
    const StationGrid &grid,
    const std::vector<Coordinate> &coordinates,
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
          grid.cells[static_cast<std::size_t>(row) * kGridWidth + static_cast<std::size_t>(column)];
      if (neighbour && (neighbour->connection_bits & (1U << ((side + 2) % 4)))) {
        return true;
      }
    }
  }
  return false;
}

std::size_t grid_index(Coordinate coordinate) noexcept {
  return coordinate.row * kGridWidth + coordinate.column;
}

// The cells a module covers: the grid index and the tile of each.
struct Footprint {
  std::vector<Coordinate> coordinates;
  std::vector<PlacedTile> tiles;
  std::vector<std::uint8_t> connections;
};

ConstructionError footprintAt(
    const ModulePlan &plan,
    std::size_t row,
    std::size_t column,
    Rotation rotation,
    Footprint &result) {
  if (row >= kGridHeight || column >= kGridWidth)
    return ConstructionError::kOutsideGrid;
  const std::size_t anchor = row * kGridWidth + column;
  for (const auto &cell : footprint(plan.tiles, plan.core_connection_bytes, rotation)) {
    // construction.md R2: every tile must be inside 0-11 x 0-11 (message 0).
    const auto r = static_cast<std::int64_t>(row) + cell.row;
    const auto c = static_cast<std::int64_t>(column) + cell.column;
    if (r < 0 || c < 0 || r >= static_cast<std::int64_t>(kGridHeight) ||
        c >= static_cast<std::int64_t>(kGridWidth))
      return ConstructionError::kOutsideGrid;
    result.coordinates.push_back({static_cast<std::size_t>(r), static_cast<std::size_t>(c)});
    result.connections.push_back(cell.sides);
    result.tiles.push_back({cell.tile, cell.sides, anchor});
  }
  // Tile (0, 0) is the anchor at every rotation; the anchor cell holds the module even
  // when that tile is $1E (construction.md R2).
  if (plan.tiles[0] == kEmptyTile) {
    result.coordinates.push_back({row, column});
    result.tiles.push_back({plan.tiles[0], 0, anchor});
    result.connections.push_back(0);
  }
  return result.tiles.empty() ? ConstructionError::kInvalidModule : ConstructionError::kNone;
}

AnchoredModule anchoredModule(
    const ModulePlan &plan,
    std::size_t row,
    std::size_t column,
    Rotation rotation,
    UseState use) {
  return {
      plan.id,
      row,
      column,
      rotation,
      use,
      plan.class_group,
      plan.class_mask,
      plan.role,
      plan.life,
      plan.galley_gym,
      plan.power,
      plan.crew,
      plan.cargo_needed,
      plan.cargo_kind,
      plan.tiles};
}

// PlacedTile::anchor_index holds the anchor cell while a grid is built; this turns it into
// the module's index in `anchors`.
void indexAnchors(StationGrid &grid) noexcept {
  for (auto &cell : grid.cells) {
    if (!cell)
      continue;
    for (std::size_t i = 0; i < grid.anchors.size(); ++i) {
      if (grid.anchors[i].row * kGridWidth + grid.anchors[i].column == cell->anchor_index) {
        cell->anchor_index = i;
        break;
      }
    }
  }
}

// The original's construction grid keeps no state on a cell without a module.
void clearEmptyStates(eos::model::Station &station) noexcept {
  for (std::size_t i = 0; i < eos::model::Station::kCellCount; ++i) {
    if (station.module_cells[i] == constants::kEmptyGridCell)
      station.state_cells[i] = 0;
  }
}

}  // namespace

std::vector<FootprintCell> footprint(
    const std::array<std::uint8_t, kTileCount> &tiles,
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

SupportTotal support(const StationGrid &grid) noexcept {
  SupportTotal result;
  for (const auto &module : grid.anchors) {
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

std::optional<StationGrid> stationGrid(
    const ModuleCatalogue &modules,
    const eos::model::Station &station) {
  if (station.owner >= constants::kPlayerCount)
    return std::nullopt;
  StationGrid grid;
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    const auto id = station.module_cells[cell];
    if (id >= modules.size())
      continue;
    const auto status = station.state_cells[cell];
    if ((status & 0x0f) > static_cast<int>(Rotation::kThreeQuarter) ||
        (status >> 4U) > static_cast<int>(UseState::kInactive))
      return std::nullopt;
    const auto rotation = static_cast<Rotation>(status & 0x0f);
    const std::size_t row = cell / kGridWidth;
    const std::size_t column = cell % kGridWidth;
    Footprint covered;
    if (footprintAt(modules[id], row, column, rotation, covered) != ConstructionError::kNone)
      return std::nullopt;
    for (std::size_t i = 0; i < covered.coordinates.size(); ++i) {
      auto &target = grid.cells[grid_index(covered.coordinates[i])];
      if (target)
        return std::nullopt;
      target = covered.tiles[i];
    }
    grid.anchors.push_back(
        anchoredModule(modules[id], row, column, rotation, static_cast<UseState>(status >> 4U)));
  }
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    if ((station.module_cells[cell] != constants::kEmptyGridCell) !=
        static_cast<bool>(grid.cells[cell]))
      return std::nullopt;
  }
  indexAnchors(grid);
  return grid;
}

PlaceResult ConstructionService::place(
    const ModuleCatalogue &modules,
    eos::model::Station &station,
    ConstructionFunds funds,
    const PlaceModuleCommand &command) const {
  auto refused = [&](ConstructionError error) {
    return PlaceResult{funds.cash, funds.ready_stock, 0, error};
  };
  const auto grid = stationGrid(modules, station);
  if (!grid)
    return refused(ConstructionError::kBadRecord);
  if (command.module >= modules.size())
    return refused(ConstructionError::kInvalidModule);
  const auto &plan = modules[command.module];
  Footprint covered;
  const auto shape = footprintAt(plan, command.row, command.column, command.rotation, covered);
  if (shape != ConstructionError::kNone)
    return refused(shape);
  for (const auto &coordinate : covered.coordinates) {
    if (grid->cells[grid_index(coordinate)])
      return refused(ConstructionError::kOccupied);
  }
  if (board_has_module(*grid) && !joined(*grid, covered.coordinates, covered.connections))
    return refused(ConstructionError::kBadConnection);
  if (command.use_ready_stock) {
    if (funds.ready_stock == 0)
      return refused(ConstructionError::kInsufficientStock);
    --funds.ready_stock;
  } else {
    if (eos::game::finance::affordability(funds.cash, plan.price) !=
        eos::game::finance::FinanceError::kNone)
      return refused(ConstructionError::kInsufficientCash);
    const auto cash = funds.cash.checked_subtract(plan.price);
    if (!cash)
      return refused(ConstructionError::kOverflow);
    funds.cash = cash.value;
  }

  // construction.md R2: $F330 holds rotation and state at placement, the state being 2
  // (Inactive) for use kind 1/2 modules ($DA8A) and 0 otherwise.
  const UseState placed_use = use_kind(plan.id) != 0 ? UseState::kInactive : UseState::kResearch;
  const std::size_t anchor = command.row * kGridWidth + command.column;
  for (const auto &coordinate : covered.coordinates) {
    const auto cell = grid_index(coordinate);
    station.module_cells[cell] =
        cell == anchor ? plan.id : static_cast<std::uint8_t>(constants::kPointerBase + anchor);
    station.state_cells[cell] = static_cast<std::uint8_t>(
        static_cast<std::uint8_t>(command.rotation) | (static_cast<std::uint8_t>(placed_use) << 4));
  }
  clearEmptyStates(station);
  return {funds.cash, funds.ready_stock, anchor, ConstructionError::kNone};
}

StateChangeResult ConstructionService::set_use_state(
    const ModuleCatalogue &modules,
    eos::model::Station &station,
    const StateChangeCommand &command) const {
  const auto grid = stationGrid(modules, station);
  if (!grid) {
    return {ConstructionError::kBadRecord, 0};
  }
  if (command.cell >= grid->cells.size() || !grid->cells[command.cell]) {
    return {ConstructionError::kInvalidModule, 0};
  }
  const std::size_t anchor = grid->cells[command.cell]->anchor_index;
  const auto target = grid->anchors[anchor].definition_id;
  if (!use_allowed(target, command.state)) {
    return {ConstructionError::kInvalidModule, 0};
  }
  auto changed_anchors = grid->anchors;
  SupportTotal totals = support(*grid);
  bool has_command = false;
  bool has_logistics = false;
  for (const auto &module : changed_anchors) {
    has_command = has_command || module.role == ModuleRole::kCommand;
    has_logistics =
        has_logistics || module.role == ModuleRole::kLogistics;
  }
  std::size_t changed = 0;
  for (std::size_t i = 0; i < changed_anchors.size(); ++i) {
    if (i != anchor && (!command.all_of_type || changed_anchors[i].definition_id != target)) {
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
  for (std::size_t i = 0; i < grid->cells.size(); ++i) {
    const auto &cell = grid->cells[i];
    if (!cell) {
      continue;
    }
    const auto &module = changed_anchors[cell->anchor_index];
    station.state_cells[i] = static_cast<std::uint8_t>(
        static_cast<std::uint8_t>(module.rotation) | (static_cast<std::uint8_t>(module.use) << 4));
  }
  clearEmptyStates(station);
  return {ConstructionError::kNone, changed};
}

bool remove_module(
    const ModuleCatalogue &modules,
    eos::model::Station &station,
    std::size_t anchor) {
  const auto grid = stationGrid(modules, station);
  if (!grid || anchor >= eos::model::Station::kCellCount ||
      station.module_cells[anchor] >= modules.size())
    return false;
  const auto index = grid->cells[anchor]->anchor_index;
  for (std::size_t i = 0; i < grid->cells.size(); ++i) {
    if (grid->cells[i] && grid->cells[i]->anchor_index == index)
      station.module_cells[i] = constants::kEmptyGridCell;
  }
  clearEmptyStates(station);
  return true;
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

bool built_from_cargo(std::uint8_t station_class) noexcept {
  return station_class >= 8 && station_class < constants::kModularClassFlag;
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

std::uint16_t delivered_total(const eos::model::Station &station) noexcept {
  std::uint16_t total = 0;
  for (const auto count : station.delivery_counters)
    total = static_cast<std::uint16_t>(total + count);
  return total;
}

DeliveryResult ConstructionService::deliver(
    eos::model::Station &station,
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
  if (station.complete || station.delivery_counters[k] >= command.cargo_needed)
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
  ++station.delivery_counters[k];
  const auto rule = completion_rule(station.station_class);
  if (delivered_total(station) >= rule.total && station.ore_units >= rule.ore)
    station.complete = true;
  return result;
}

SelectionResult ConstructionService::select_station(
    const SelectionRequest &request) const noexcept {
  if (request.slot >= constants::kStationSlotsPerPlayer || request.occupied) {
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
