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
  kStationBuilt, // complete, or the module's counter is full (construction.md R7)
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

// Whether a module of the type can be set to the use state (construction.md R4 and
// scenes-construction.md section 47, the op 47 "Use for:" rows by $DA8A): kind 2 offers
// Research (state 0), Commerce (1) and Inactive (2); kind 1 offers Support and Inactive,
// Support being state 0 and Inactive cell 1 mapped to state 2 at $DC8D, so state 1 is never
// stored for it; kind 0 (Command, Logistics, connectors, cargo and the rest) has no state
// of its own: it keeps the 0 written at placement (R2), which counts as active, and op 47
// offers it one row (slot 7 1x1) that selects state 0 again, a change with no effect.
[[nodiscard]] inline bool use_allowed(std::size_t module, UseState state) noexcept {
  switch (use_kind(module)) {
  case 2:
    return state == UseState::kResearch || state == UseState::kCommerce ||
        state == UseState::kInactive;
  default:
    return state == UseState::kResearch || (use_kind(module) == 1 && state == UseState::kInactive);
  }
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
};

// Connection sides (construction.md R2, $D555): side 0 left, 1 up, 2 right, 3 down. Bit s
// of a side mask is side s; the opposite side is (s + 2) % 4.
inline constexpr std::array<int, 4> kSideRowStep{{0, -1, 0, 1}};
inline constexpr std::array<int, 4> kSideColumnStep{{-1, 0, 1, 0}};

// One cell of a module's footprint at a rotation: its row and column offset from the
// anchor cell, its tile byte and its connection sides in grid directions.
//
// Evidence (construction.md R2, $D42D-$D4D3 and $D555; services.md 4.5, $D737): source
// tile (r, c) of the 4x4 tile block (module record +$30 + 4r + c, $1E none) lies at
// offset (-r, c) for rotation 0, (c, r) for 1, (r, -c) for 2 and (-c, -r) for 3, so tile
// (0, 0) is always the anchor and each rotation turns the footprint a quarter turn
// clockwise about it. Only the 2x2 core (r, c < 2) has connection points: byte
// +$2C + 2r + c holds them, bit s on source side s, and grid side s of the placed tile
// tests bit (s - rotation) & 3 (mask $D01A[(4 - rot + side) & 3]). A core byte may set
// several sides and several core tiles may have points (Command: left, up and down on
// tile (0,0), right on tile (0,1)).
struct FootprintCell {
  int row{};
  int column{};
  std::uint8_t tile{};
  std::uint8_t sides{};
};

[[nodiscard]] std::vector<FootprintCell> footprint(
    const std::array<std::uint8_t, 16> &tiles,
    const std::array<std::uint8_t, 4> &core_connection_bytes,
    Rotation rotation);

struct PlacedTile {
  std::uint8_t tile_source_byte{};
  std::uint8_t connection_bits{}; // grid sides, kSideRowStep order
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
  // The four delivery counters $F290-$F293 (generic, settlement life, settlement power,
  // mine, mass driver by delivery_counter) and the ore $F28F; construction.md R7.
  std::array<std::uint8_t, 4> counters{};
  std::uint8_t ore{};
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

// A use change of the module `anchor`, or with `all_of_type` of every module of its type on
// the station (the original's key G, construction.md R4). Refused (kInvalidModule) when the
// type cannot take the state (use_allowed); the station is unchanged on any refusal.
struct StateChangeCommand {
  std::size_t anchor{};
  UseState state{UseState::kInactive};
  bool all_of_type{};
};

// The support total a use change ran short of (construction.md R4: message 6 + field on
// activation, 9 + field on deactivation; 0 Life, 1 GGym, 2 Power).
enum class SupportField : std::uint8_t { kLife, kGalleyGym, kPower };

struct StateChangeResult {
  ConstructionError error{ConstructionError::kNone};
  std::size_t changed{};
  SupportField field{SupportField::kLife}; // set with kInsufficientSupply
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

struct ClassRule {
  std::uint8_t group{};
  std::uint8_t mask{};
  std::size_t required{7};
};

// A delivery of one module (construction.md R7, stations-advanced.md R5 b). `price` is
// the module's price, `cargo_needed` its definition's cargo_needed (the cap of its
// counter).
struct DeliverCargoCommand {
  std::uint8_t module{};
  std::uint8_t cargo_needed{};
  eos::model::Megacredits price{};
  bool use_ready_stock{};
};

struct DeliveryResult {
  eos::model::Megacredits cash{};
  std::uint16_t ready_stock{};
  ConstructionError error{ConstructionError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

// Whether a station of the class takes the module ($E020[module], stations-advanced.md
// S5): 27 Hospital (8), 28 Dry Dock (9), 29-30 Settlement (10), Fuel Depot (19) and Ore
// Mine (20), 31 Fuel Depot and Ore Mine, 32 Ore Mine, 33-37 classes 11-15.
[[nodiscard]] bool class_accepts_module(std::uint8_t station_class, std::uint8_t module) noexcept;

// The counter ($F290 + k) a module adds to: 29-32 -> 0-3, every other module 0
// (construction.md R7).
[[nodiscard]] std::size_t delivery_counter(std::uint8_t module) noexcept;

// What completes a class (construction.md R7): the counter total T and, for the Space
// Colony, the ore. A class that no module feeds has total 0.
struct CompletionRule {
  std::uint16_t total{};
  std::uint8_t ore{};
};
[[nodiscard]] CompletionRule completion_rule(std::uint8_t station_class) noexcept;

// The sum of the four counters.
[[nodiscard]] std::uint16_t delivered_total(const Station &station) noexcept;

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
  // construction.md R7: refused (station unchanged) when the class does not take the
  // module (kCargoMismatch), the station is complete or the counter is at the module's
  // cargo_needed (kStationBuilt), or the payment fails (kInsufficientStock, kInsufficientCash).
  [[nodiscard]] DeliveryResult deliver(
      Station &station,
      ConstructionFunds funds,
      const DeliverCargoCommand &command) const noexcept;
  [[nodiscard]] SelectionResult select_station(
      const SelectionRequest &request) const noexcept;
  [[nodiscard]] bool technology_available(
      std::uint8_t level_letter, std::uint8_t level_number,
      std::uint8_t required_letter, std::uint8_t required_number) const noexcept;
};

}  // namespace eos::game::construction
