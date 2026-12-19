#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "../../model/Megacredits.hpp"

namespace eos::game::construction {

inline constexpr std::size_t kGridWidth = 12;
inline constexpr std::size_t kGridHeight = 12;
inline constexpr std::size_t kFootprintWidth = 4;
inline constexpr std::uint8_t kEmptyTile = 0x1E;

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

struct ModulePlan {
  std::uint8_t id{};
  ModuleRole role{ModuleRole::kNone};
  std::int16_t life{};
  std::int16_t galley_gym{};
  std::int16_t power{};
  std::uint8_t crew{};
  std::uint8_t cargo_needed{};
  std::array<std::uint8_t, 4> core_connection_bytes{};
  std::array<std::uint8_t, 16> tiles_opaque{};
  std::array<std::uint8_t, 4> definition_tail_opaque{};
  eos::model::Megacredits price{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  std::uint8_t class_group{};
  std::uint8_t class_mask{};
  CargoKind cargo_kind{CargoKind::kGeneric};
  // Legacy synthetic plans use a centered core; disk records use {0,1,4,5}.
  std::array<std::size_t, 4> core_cells{{5, 6, 9, 10}};
};

struct PlacedTile {
  std::uint8_t tile_source_byte{};
  std::uint8_t connection_bits{};
  std::size_t anchor_index{};
};

struct GridCell {
  std::uint8_t station_byte{100};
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
  std::array<std::uint8_t, 16> tiles_opaque{};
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
  eos::model::Megacredits cash{
      eos::model::Megacredits::from_ticks_unchecked(0)};
  std::uint16_t ready_stock{};
  std::size_t placed_anchor{};
  ConstructionError error{ConstructionError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == ConstructionError::kNone;
  }
};

struct ConstructionFunds {
  eos::model::Megacredits cash{
      eos::model::Megacredits::from_ticks_unchecked(0)};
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
  eos::model::Megacredits cash{
      eos::model::Megacredits::from_ticks_unchecked(0)};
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
