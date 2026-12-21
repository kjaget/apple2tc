#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "../../model/Megacredits.hpp"

namespace eos::game::construction {

inline constexpr std::size_t kGridWidth = 12; // unexplained: GAM-24
inline constexpr std::size_t kGridHeight = 12; // unexplained: GAM-24
inline constexpr std::size_t kFootprintWidth = 4;
inline constexpr std::uint8_t kEmptyTile = 0x1E; // unexplained: GAM-24

enum class ConstructionError {
  kNone,
  kOutsideGrid,
  kOccupied,
  kBadConnection,
  kInactiveSupport,
  kInsufficientSupply,
  kInsufficientCash,
  kInsufficientStock,
  kInvalidModule,
  kInvalidStationSlot,
  kNoPermit,
  kCargoMismatch,
  kOverflow,
};

enum class Rotation : std::uint8_t { kZero, kQuarter, kHalf, kThreeQuarter };
enum class UseState : std::uint8_t { kResearch, kCommerce, kInactive };
enum class ModuleRole : std::uint8_t {
  kNone,
  kCommand,
  kLogistics,
  kSupport,
  kCommerce,
  kCargo
};
enum class CargoKind : std::uint8_t {
  kGeneric,
  kSettlementLife,
  kSettlementPower,
  kOre,
  kMassDriver
};

// Module roles, cargo kinds and station-class groups by module id, in one
// table used by Turn.cpp planFor and stationToState. A module id with no row
// has role kNone. class_weight is how much one active module adds to its
// class group count. Rows and weights: unexplained: GAM-08 (the original
// Turn.cpp literals carried no KB citation).
struct ModuleRoleRow {
  std::uint8_t first;
  std::uint8_t last;
  ModuleRole role;
  CargoKind cargo_kind;
  std::uint8_t class_group; // 1-based, 0 = none
  std::uint8_t class_mask;
  std::uint8_t class_weight;
};

inline constexpr std::size_t kClassGroupCount = 5;
inline constexpr std::array<ModuleRoleRow, 15> kModuleRoleTable{{
    // unexplained: GAM-24
    {0, 0, ModuleRole::kCommand, CargoKind::kGeneric, 0, 0, 0},
    {1, 1, ModuleRole::kLogistics, CargoKind::kGeneric, 0, 0, 0},
    {2, 6, ModuleRole::kSupport, CargoKind::kGeneric, 0, 0, 0},
    {38, 38, ModuleRole::kSupport, CargoKind::kGeneric, 0, 0, 0}, // unexplained: GAM-24
    {9, 9, ModuleRole::kCommerce, CargoKind::kGeneric, 0, 0, 0},
    {10, 14, ModuleRole::kCommerce, CargoKind::kGeneric, 1, 1, 1}, // unexplained: GAM-24
    {15, 16, ModuleRole::kCommerce, CargoKind::kGeneric, 2, 2, 1}, // unexplained: GAM-24
    {17, 21, ModuleRole::kCommerce, CargoKind::kGeneric, 3, 4, 1}, // unexplained: GAM-24
    {22, 22, ModuleRole::kCommerce, CargoKind::kGeneric, 4, 8, 3}, // unexplained: GAM-24
    {23, 23, ModuleRole::kCommerce, CargoKind::kGeneric, 4, 8, 1}, // unexplained: GAM-24
    {24, 26, ModuleRole::kCommerce, CargoKind::kGeneric, 5, 16, 1}, // unexplained: GAM-24
    {29, 29, ModuleRole::kCargo, CargoKind::kSettlementLife, 0, 0, 0}, // unexplained: GAM-24
    {30, 30, ModuleRole::kCargo, CargoKind::kSettlementPower, 0, 0, 0}, // unexplained: GAM-24
    {31, 31, ModuleRole::kCargo, CargoKind::kOre, 0, 0, 0}, // unexplained: GAM-24
    {32, 32, ModuleRole::kCargo, CargoKind::kMassDriver, 0, 0, 0}, // unexplained: GAM-24
}};

// The row for a module id, or nullptr when the id has no role.
[[nodiscard]] inline const ModuleRoleRow *find_module_role(std::size_t id) noexcept {
  for (const auto &row : kModuleRoleTable) {
    if (id >= row.first && id <= row.last)
      return &row;
  }
  return nullptr;
}

// $DA8A[module], the module's use kind: 0 none, 1 support (2-6, 38), 2 commerce/research
// (9-26). Evidence: kb vars.tsv DA8A (inferred); notes/construction.md section 3, R2 ("$F330
// holds $0C and state: 2 for kind 1/2 modules, 0 otherwise") and R4.
[[nodiscard]] inline int use_kind(std::size_t module) noexcept {
  if ((module >= 2 && module <= 6) || module == 38)
    return 1;
  if (module >= 9 && module <= 26)
    return 2;
  return 0;
}

struct ModulePlan {
  std::uint8_t id{};
  ModuleRole role{ModuleRole::kNone};
  std::int16_t life{};
  std::int16_t galley_gym{};
  std::int16_t power{};
  std::uint8_t crew{};
  std::uint8_t cargo_needed{};
  std::array<std::uint8_t, 4> core_connection_bytes{};
  std::array<std::uint8_t, 16> tiles_opaque{}; // unexplained: GAM-24
  std::array<std::uint8_t, 4> definition_tail_opaque{};
  eos::model::Megacredits price{};
  std::uint8_t class_group{};
  std::uint8_t class_mask{};
  CargoKind cargo_kind{CargoKind::kGeneric};
  // Legacy synthetic plans use a centered core; disk records use {0,1,4,5}.
  std::array<std::size_t, 4> core_cells{{5, 6, 9, 10}}; // unexplained: GAM-24
};

struct PlacedTile {
  std::uint8_t tile_source_byte{};
  std::uint8_t connection_bits{};
  std::size_t anchor_index{};
};

struct GridCell {
  std::uint8_t station_byte{100}; // unexplained: GAM-24
  std::uint8_t state_byte{0};
  std::optional<PlacedTile> placed;
  [[nodiscard]] bool empty() const noexcept { return !placed; }
};

struct AnchoredModule {
  std::uint8_t definition_id{};
  std::size_t row{};
  std::size_t column{};
  Rotation rotation{Rotation::kZero};
  UseState use{UseState::kInactive};
  std::uint8_t class_group{};
  std::uint8_t class_mask{};
  ModuleRole role{ModuleRole::kNone};
  std::int16_t life{};
  std::int16_t galley_gym{};
  std::int16_t power{};
  std::uint8_t crew{};
  std::uint8_t cargo_needed{};
  CargoKind cargo_kind{CargoKind::kGeneric};
  std::array<std::uint8_t, 16> tiles_opaque{}; // unexplained: GAM-24
};

struct SupportTotal {
  std::int32_t life{};
  std::int32_t galley_gym{};
  std::int32_t power{};
  std::size_t crew{};
};

struct Station {
  std::array<GridCell, kGridWidth * kGridHeight> cells;
  std::vector<AnchoredModule> anchors;
  std::uint8_t station_class{};
  std::uint8_t cargo{};
  std::uint8_t ore{};
  std::uint8_t settlement_life{};
  std::uint8_t settlement_power{};
  std::uint8_t mass_driver{};
  bool complete{};
};

struct PlaceModuleCommand {
  std::size_t row{};
  std::size_t column{};
  Rotation rotation{Rotation::kZero};
  ModulePlan plan;
  bool use_ready_stock{};
};

struct PlaceResult {
  eos::model::Megacredits cash{};
  std::uint16_t ready_stock{};
  std::size_t placed_anchor{};
  ConstructionError error{ConstructionError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

struct ConstructionFunds {
  eos::model::Megacredits cash{};
  std::uint16_t ready_stock{};
  [[nodiscard]] bool can_afford(eos::model::Megacredits price) const noexcept;
};

struct StateChangeCommand {
  std::size_t anchor{};
  UseState state{UseState::kInactive};
  bool all_of_type{};
};

struct StateChangeResult {
  ConstructionError error{ConstructionError::kNone};
  std::size_t changed{};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

struct ClassRule {
  std::uint8_t group{};
  std::uint8_t mask{};
  std::size_t required{7};
};

struct DeliverCargoCommand {
  std::size_t anchor{};
  CargoKind kind{CargoKind::kGeneric};
  std::uint8_t amount{1};
};

struct DeliveryResult {
  ConstructionError error{ConstructionError::kNone};
  std::uint16_t ready_stock{};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

struct SelectionRequest {
  std::size_t slot{};
  ConstructionFunds funds;
  std::uint8_t permits{};
  bool occupied{};
};

struct SelectionResult {
  std::size_t slot{};
  eos::model::Megacredits cash{};
  std::uint8_t permits{};
  ConstructionError error{ConstructionError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

[[nodiscard]] SupportTotal support(const Station &station) noexcept;
[[nodiscard]] std::size_t count_anchors(const Station &station) noexcept;
[[nodiscard]] std::uint8_t calculate_class(
    const Station &station, const std::vector<ClassRule> &rules) noexcept;

class ConstructionService {
 public:
  [[nodiscard]] PlaceResult place(Station &station, ConstructionFunds funds,
                                  const PlaceModuleCommand &command) const;
  [[nodiscard]] StateChangeResult set_use_state(
      Station &station, const StateChangeCommand &command) const noexcept;
  [[nodiscard]] DeliveryResult deliver(
      Station &station, std::uint16_t ready_stock,
      const DeliverCargoCommand &command) const noexcept;
  [[nodiscard]] SelectionResult select_station(
      const SelectionRequest &request) const noexcept;
  [[nodiscard]] bool technology_available(
      std::uint8_t level_letter, std::uint8_t level_number,
      std::uint8_t required_letter, std::uint8_t required_number) const noexcept;
};

}  // namespace eos::game::construction
