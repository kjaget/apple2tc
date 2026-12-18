#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "Megacredits.hpp"

namespace eos::model {

template <typename Tag, typename Value = std::uint16_t>
class Id {
 public:
  constexpr Id() = default;
  constexpr explicit Id(Value value) : value_(value) {}
  [[nodiscard]] constexpr Value value() const noexcept { return value_; }
  friend constexpr bool operator==(Id left, Id right) noexcept {
    return left.value_ == right.value_;
  }
  friend constexpr bool operator!=(Id left, Id right) noexcept {
    return !(left == right);
  }

 private:
  Value value_{};
};

struct MissionIdTag {};
struct PlanetIdTag {};
struct ModuleDefinitionIdTag {};
struct TechnologyIdTag {};
struct VehicleDefinitionIdTag {};
struct PlayerIdTag {};
struct StationIdTag {};
struct ProbeIdTag {};
struct AccountIdTag {};
struct EventIdTag {};
struct NewsIdTag {};
using MissionId = Id<MissionIdTag>;
using PlanetId = Id<PlanetIdTag, std::uint8_t>;
using ModuleDefinitionId = Id<ModuleDefinitionIdTag, std::uint8_t>;
using TechnologyId = Id<TechnologyIdTag, std::uint8_t>;
using VehicleDefinitionId = Id<VehicleDefinitionIdTag, std::uint8_t>;
using PlayerId = Id<PlayerIdTag, std::uint8_t>;
using StationId = Id<StationIdTag>;
using ProbeId = Id<ProbeIdTag>;
using AccountId = Id<AccountIdTag>;
using EventId = Id<EventIdTag>;
using NewsId = Id<NewsIdTag>;

using OpaqueBytes = std::vector<std::uint8_t>;

template <std::size_t N>
struct NameRecord {
  std::array<std::uint8_t, N> bytes{};
};

struct Mission {
  NameRecord<18> name;
  std::uint16_t const_07d0{};
  std::uint32_t const_15{};
  std::array<std::uint8_t, 2> target_opaque{};
  std::uint16_t flags{};
  std::array<std::uint8_t, 4> pad_1c{};
  std::array<std::uint32_t, 4> value_20{};
  std::array<std::uint8_t, 1> pad_30{};
  std::uint8_t flag_31{};
  std::array<std::uint8_t, 7> pad_32{};
  std::uint8_t quarter_limit{};
  std::array<std::uint8_t, 6> pad_3a{};
  std::array<std::uint8_t, 140> text_opaque{};
  std::array<std::uint8_t, 308> pad_cc{};
};

struct Planet {
  PlanetId id;
  NameRecord<18> name;
  std::array<std::uint8_t, 1> pad_12{};
  std::uint8_t index_opaque{};
  std::array<std::uint8_t, 3> pad_14{};
  std::int8_t byte_opaque{};
  std::array<std::uint8_t, 8> pad_18{};
  std::array<std::uint32_t, 4> value_20{};
  std::array<std::uint8_t, 16> pad_30{};
  std::array<std::uint8_t, 140> locations;
  std::array<std::uint8_t, 308> map_opaque;
};

struct ModuleDefinition {
  ModuleDefinitionId id;
  NameRecord<18> name;
  std::uint8_t crew{};
  std::int8_t life{};
  std::int8_t galley_gym{};
  std::int8_t power{};
  std::uint8_t mass{};
  std::uint8_t cargo_needed{};
  std::uint8_t prerequisite_technology{0xFF};
  std::uint8_t prerequisite_letter{};
  std::uint8_t prerequisite_number{};
  std::array<std::uint8_t, 1> pad_1b{};
  Megacredits purchase_price{Megacredits::from_ticks_unchecked(0)};
  Megacredits operating_cost{Megacredits::from_ticks_unchecked(0)};
  Megacredits operating_cost_copy{Megacredits::from_ticks_unchecked(0)};
  Megacredits base_charge{Megacredits::from_ticks_unchecked(0)};
  std::array<std::uint8_t, 4> opaque_2c{};
  std::array<std::uint8_t, 16> tiles_opaque{};
};

struct Technology {
  TechnologyId id;
  NameRecord<16> name;
  std::uint32_t value_a_opaque{};
  std::uint32_t value_b_opaque{};
  std::array<std::uint8_t, 2> pad_18{};
  std::uint16_t varying_opaque{};
  std::uint32_t value_c_opaque{};
  std::uint32_t value_d_opaque{};
  std::array<std::uint8_t, 8> pad_24{};
  std::uint8_t weight_placeholder_opaque{};
  std::uint8_t const_64{};
  std::uint8_t byte_2e_opaque{};
  std::array<std::uint8_t, 1> pad_2f{};
  std::array<std::uint8_t, 4> level_letter_opaque{};
  std::array<std::uint8_t, 4> pad_34{};
  std::array<std::uint8_t, 4> level_number_opaque{};
  std::array<std::uint8_t, 4> ids_opaque{};
};

struct VehicleDefinition {
  VehicleDefinitionId id;
  NameRecord<14> name;
  std::uint16_t value_opaque{};
};

struct Player {
  PlayerId id;
  NameRecord<18> name;
  Megacredits cash{Megacredits::from_ticks_unchecked(0)};
  Megacredits value_18{Megacredits::from_ticks_unchecked(0)};
  std::array<std::uint8_t, 414> pad_1a{};
  std::array<std::uint8_t, 20> flags_opaque{};
  std::array<std::uint8_t, 20> pad_1cc{};
  std::array<Megacredits, 20> charges_1;
  std::array<Megacredits, 20> charges_2;
};

struct ModuleInstance {
  ModuleDefinitionId definition;
  OpaqueBytes opaque;
};

struct Station {
  StationId id;
  PlanetId planet;
  OpaqueBytes metadata;
  std::vector<ModuleInstance> modules;
};

struct VehicleState {
  VehicleDefinitionId definition;
  PlayerId owner;
  OpaqueBytes opaque;
};

struct Probe {
  ProbeId id;
  PlayerId owner;
  OpaqueBytes opaque;
};

struct Account {
  AccountId id;
  PlayerId owner;
  Megacredits cash{Megacredits::from_ticks_unchecked(0)};
  Megacredits savings{Megacredits::from_ticks_unchecked(0)};
  Megacredits loans{Megacredits::from_ticks_unchecked(0)};
  OpaqueBytes opaque;
};

struct MarketValue {
  ModuleDefinitionId module;
  Megacredits value{Megacredits::from_ticks_unchecked(0)};
};

struct Progress {
  std::uint16_t completed{};
  OpaqueBytes opaque;
};

struct Event {
  EventId id;
  OpaqueBytes opaque;
};

struct NewsItem {
  NewsId id;
  OpaqueBytes opaque;
};

}  // namespace eos::model
