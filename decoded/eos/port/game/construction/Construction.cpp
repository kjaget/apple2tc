#include "Construction.hpp"

#include <algorithm>
#include <array>

#include "../GameConstants.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::construction {
namespace {

struct Coordinate {
  std::size_t row;
  std::size_t column;
};

Coordinate rotate(Coordinate point, Rotation rotation) noexcept {
  const auto n = kFootprintWidth - 1;
  switch (rotation) {
    case Rotation::kQuarter:
      return {point.column, n - point.row};
    case Rotation::kHalf:
      return {n - point.row, n - point.column};
    case Rotation::kThreeQuarter:
      return {n - point.column, point.row};
    case Rotation::kZero:
      return point;
  }
  return point;
}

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

bool supply_covers_demand(const SupportTotal &total) noexcept {
  return total.life >= 0 && total.galley_gym >= 0 && total.power >= 0;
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

std::uint8_t connection_at(const ModulePlan &plan, std::size_t tile_index,
                           Rotation rotation) noexcept {
  for (std::size_t core = 0; core < plan.core_cells.size(); ++core) {
    // tile_index is in source coordinates; the placement loop rotates the
    // coordinate separately.
    if (plan.core_cells[core] == tile_index) {
      return rotate_bits(
          static_cast<std::uint8_t>(plan.core_connection_bytes[core] & 0x0F),
          rotation);
    }
  }
  return 0;
}

bool joined(const Station &station, const std::vector<Coordinate> &coordinates,
            const std::vector<std::uint8_t> &connections) noexcept {
  constexpr std::array<int, 4> kDr{{-1, 0, 1, 0}};
  constexpr std::array<int, 4> kDc{{0, 1, 0, -1}};
  for (std::size_t i = 0; i < coordinates.size(); ++i) {
    for (std::size_t side = 0; side < 4; ++side) {
      if ((connections[i] & (1U << side)) == 0) {
        continue;
      }
      const auto row = static_cast<std::int64_t>(coordinates[i].row) + kDr[side];
      const auto column =
          static_cast<std::int64_t>(coordinates[i].column) + kDc[side];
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

  for (std::size_t source_row = 0; source_row < kFootprintWidth; ++source_row) {
    for (std::size_t source_column = 0; source_column < kFootprintWidth;
         ++source_column) {
      const auto source_index = source_row * kFootprintWidth + source_column;
      const auto tile = command.plan.tiles_opaque[source_index];
      if (tile == kEmptyTile) {
        continue;
      }
      const auto offset = rotate({source_row, source_column}, command.rotation);
      if (command.row > kGridHeight || command.column > kGridWidth ||
          offset.row >= kGridHeight - std::min(kGridHeight, command.row) ||
          offset.column >= kGridWidth -
                               std::min(kGridWidth, command.column)) {
        return {funds.cash, funds.ready_stock, 0,
                ConstructionError::kOutsideGrid};
      }
      const Coordinate coordinate{command.row + offset.row,
                                  command.column + offset.column};
      const auto bits =
          connection_at(command.plan, source_index, command.rotation);
      coordinates.push_back(coordinate);
      connections.push_back(bits);
      tiles.push_back({tile, bits, station.anchors.size()});
    }
  }
  bool has_anchor_cell = false;
  for (const auto &coordinate : coordinates) {
    if (coordinate.row == command.row && coordinate.column == command.column) {
      has_anchor_cell = true;
      break;
    }
  }
  if (!has_anchor_cell) {
    if (command.row >= kGridHeight || command.column >= kGridWidth) {
      return {funds.cash, funds.ready_stock, 0,
              ConstructionError::kOutsideGrid};
    }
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
  auto changed_anchors = station.anchors;
  SupportTotal totals = support(station);
  bool has_command = false;
  bool has_logistics = false;
  for (const auto &module : changed_anchors) {
    has_command = has_command || module.role == ModuleRole::kCommand;
    has_logistics =
        has_logistics || module.role == ModuleRole::kLogistics;
  }
  if (command.state != UseState::kInactive &&
      (!has_command || !has_logistics)) {
    return {ConstructionError::kInactiveSupport, 0};
  }
  std::size_t changed = 0;
  for (std::size_t i = 0; i < changed_anchors.size(); ++i) {
    if (i != command.anchor &&
        (!command.all_of_type ||
         changed_anchors[i].definition_id != target)) {
      continue;
    }
    apply_support(changed_anchors[i], command.state, totals);
    ++changed;
  }
  if (!supply_covers_demand(totals)) {
    return {ConstructionError::kInsufficientSupply, 0};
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
