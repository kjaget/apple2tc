#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "Megacredits.hpp"
#include "PlayerType.hpp"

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
using ModuleDefinitionId = Id<ModuleDefinitionIdTag, std::uint8_t>;
using TechnologyId = Id<TechnologyIdTag, std::uint8_t>;
using VehicleDefinitionId = Id<VehicleDefinitionIdTag, std::uint8_t>;
using PlayerId = Id<PlayerIdTag, std::uint8_t>;
using StationId = Id<StationIdTag>;
using ProbeId = Id<ProbeIdTag>;
using AccountId = Id<AccountIdTag>;
using EventId = Id<EventIdTag>;
using NewsId = Id<NewsIdTag>;

// The nine planets, in table order. Evidence: the names of
// data/generated/records.hpp kGameStates[0].planets[0..8] (Mercury, Venus, Earth,
// Mars, Jupiter, Saturn, Uranus, Neptune, Pluto). Mission ids stay an Id<>: two
// of the eight mission records share the name "Research", so the table does not
// give eight distinct names.
enum class PlanetId : std::uint8_t {
  kMercury = 0,
  kVenus = 1,
  kEarth = 2,
  kMars = 3,
  kJupiter = 4,
  kSaturn = 5,
  kUranus = 6,
  kNeptune = 7,
  kPluto = 8,
};

[[nodiscard]] constexpr std::uint8_t raw(PlanetId id) noexcept {
  return static_cast<std::uint8_t>(id);
}

using OpaqueBytes = std::vector<std::uint8_t>;

namespace detail {

template <typename Bytes>
[[nodiscard]] constexpr std::uint16_t read_be16(const Bytes &bytes, std::size_t offset) noexcept {
  return static_cast<std::uint16_t>((bytes[offset] << 8U) | bytes[offset + 1]);
}

template <typename Bytes>
constexpr void write_be16(Bytes &bytes, std::size_t offset, std::uint16_t value) noexcept {
  bytes[offset] = static_cast<std::uint8_t>(value >> 8U);
  bytes[offset + 1] = static_cast<std::uint8_t>(value);
}

template <typename Bytes>
[[nodiscard]] constexpr std::uint32_t read_be32(const Bytes &bytes, std::size_t offset) noexcept {
  return (static_cast<std::uint32_t>(bytes[offset]) << 24U) |
      (static_cast<std::uint32_t>(bytes[offset + 1]) << 16U) |
      (static_cast<std::uint32_t>(bytes[offset + 2]) << 8U) | bytes[offset + 3];
}

template <typename Bytes>
constexpr void write_be32(Bytes &bytes, std::size_t offset, std::uint32_t value) noexcept {
  bytes[offset] = static_cast<std::uint8_t>(value >> 24U);
  bytes[offset + 1] = static_cast<std::uint8_t>(value >> 16U);
  bytes[offset + 2] = static_cast<std::uint8_t>(value >> 8U);
  bytes[offset + 3] = static_cast<std::uint8_t>(value);
}

} // namespace detail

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
  // Bytes 0-1 are goal_a and 2-3 goal_b (big-endian u16, see the accessors);
  // bytes 4-5 have no KB row and stay opaque (kb/notes/port-gaps.md).
  std::array<std::uint8_t, 6> pad_3a{};
  std::array<std::uint8_t, 140> text_opaque{};
  std::array<std::uint8_t, 308> pad_cc{};

  // Mission goal thresholds: header u16 at $3A and $3C, big-endian. A player counts
  // for the winner only when its tech points >= goal_a and mission points >= goal_b.
  // Evidence: kb/notes/setup.md section 3 rows mission_goal_a ($403A), mission_goal_b
  // ($403C) and section 4 R5.
  static constexpr std::size_t kGoalAOffset = 0;
  static constexpr std::size_t kGoalBOffset = 2;
  [[nodiscard]] std::uint16_t goal_a() const noexcept {
    return detail::read_be16(pad_3a, kGoalAOffset);
  }
  [[nodiscard]] std::uint16_t goal_b() const noexcept {
    return detail::read_be16(pad_3a, kGoalBOffset);
  }
  void set_goal_a(std::uint16_t value) noexcept {
    detail::write_be16(pad_3a, kGoalAOffset, value);
  }
  void set_goal_b(std::uint16_t value) noexcept {
    detail::write_be16(pad_3a, kGoalBOffset, value);
  }
};

// One of the three station entries of a location (mission points). Evidence:
// kb/notes/mission-points.md sections 2 (M1) and 3.2.
struct SiteStationEntry {
  std::uint8_t required_class{};
  std::uint8_t type{};
  std::uint8_t points{};
  std::uint8_t claimed{};
  std::array<std::uint8_t, 2> pad_04{};
};

// The 22 bytes a planet keeps per location: the probe entry, then station entries 1-3.
struct SiteEntries {
  std::uint8_t probe_type{};
  std::uint8_t probe_points{};
  std::uint8_t probe_claimed{};
  std::array<SiteStationEntry, 3> stations{};
  std::uint8_t pad_15{};
};
static_assert(sizeof(SiteEntries) == 22);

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
  std::array<SiteEntries, 14> sites{}; // one per name in `locations`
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
  Megacredits purchase_price{};
  Megacredits operating_cost{};
  Megacredits operating_cost_copy{};
  Megacredits base_charge{};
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

  // Named views of the fields above; the layout and the saved bytes do not change.
  // Evidence: kb/notes/activities.md section 1 ("demand index" is the technology
  // record's value_now at +$10, 200.0 at the start) and R6 (value_now F410,
  // value_prev F414; inferred); section 3 (F430 level letters, F43C covered
  // module types); kb/notes/services.md 4.6 (letter +$30+p, number +$34+p, observed
  // by Tech Level); kb/notes/turn.md 4.3 step 10 (letter[p] and progress[p]).
  // +$38+p (level_number_opaque) is the ad byte of op 68 (activities.md R10), not
  // progress; it has no named view here.
  static constexpr std::uint8_t kNoLinkedModule = 0x64; // activities.md R13: $64 = none
  static constexpr std::size_t kLinkedModules = 4; // +$3C..+$3F

  // Demand index in tenths (2000 = 200.0), now and at the last settlement ($F410,
  // $F414).
  [[nodiscard]] std::uint32_t demand_now() const noexcept {
    return value_a_opaque;
  }
  [[nodiscard]] std::uint32_t demand_previous() const noexcept {
    return value_b_opaque;
  }
  // The u32 growth factor at +$18 (turn.md section 3, "the `varying` field, ~10000";
  // 4.3 step 5): pad_18 holds its high bytes, varying_opaque its low 16 bits. 0 on the
  // disk; New Game draws it (setup.md R1 step 6, op 55).
  [[nodiscard]] std::uint32_t growth_factor() const noexcept {
    return (static_cast<std::uint32_t>(pad_18[0]) << 24U) |
        (static_cast<std::uint32_t>(pad_18[1]) << 16U) | varying_opaque;
  }
  void set_growth_factor(std::uint32_t value) noexcept {
    pad_18[0] = static_cast<std::uint8_t>(value >> 24U);
    pad_18[1] = static_cast<std::uint8_t>(value >> 16U);
    varying_opaque = static_cast<std::uint16_t>(value);
  }
  // The level letter of player p (+$30+p), stored as a byte and not clamped: the
  // settlement step $EB64 adds to it with no compare against 'D' ($EC24-$EC2C).
  [[nodiscard]] std::uint8_t level_letter(std::size_t player) const noexcept {
    return level_letter_opaque[player];
  }
  // The level number of player p (+$34+p): the progress inside the letter.
  [[nodiscard]] std::uint8_t level_progress(std::size_t player) const noexcept {
    return pad_34[player];
  }
  // The module types that work for this technology ($3C..$3F, kNoLinkedModule = none).
  [[nodiscard]] std::uint8_t linked_module(std::size_t index) const noexcept {
    return ids_opaque[index];
  }
};

struct VehicleDefinition {
  VehicleDefinitionId id;
  NameRecord<14> name;
  std::uint8_t cargo_slots{}; // $F44E: 2 or 4
  // $F44F: the number the type's next flight gets (op 67); 0 = the type gets no flights
  // (activities.md R9). Saved with the game.
  std::uint8_t flight_counter{};
};

// Player record. The bytes of pad_1a start at record offset 0x1A ($F01A in the
// player buffer); every named accessor below is an offset into them, so the saved
// bytes do not change. Evidence for each: kb/notes/setup.md section 3 (player
// fields), kb/notes/construction.md section 3 ($F028 counts, $F0C8 ready stock,
// $F106 research counts), kb/notes/finance.md section 3.
struct Player {
  PlayerId id;
  NameRecord<18> name;
  Megacredits cash{}; // $F012
  Megacredits last_quarter_cash{}; // $F016, copied from cash at quarter settlement
  std::array<std::uint8_t, 414> pad_1a{};
  std::array<std::uint8_t, 20> flags_opaque{};
  std::array<std::uint8_t, 20> pad_1cc{};
  std::array<Megacredits, 20> charges_1;
  std::array<Megacredits, 20> charges_2;

  // Offsets into pad_1a (record offset minus 0x1A).
  static constexpr std::size_t kSavingsOffset = 0; // $F01A u32 tenth-mcr
  static constexpr std::size_t kLoansOffset = 4; // $F01E u32 tenth-mcr
  static constexpr std::size_t kTechPointsOffset = 8; // $F022 u16 (setup.md, hypothesis)
  static constexpr std::size_t kMissionPointsOffset = 10; // $F024 u16 (setup.md, hypothesis)
  static constexpr std::size_t kTypeOffset = 12; // $F026 player type
  static constexpr std::size_t kModuleCountOffset = 14; // $F028 + 2m, 40 u16
  static constexpr std::size_t kModuleCountPrevOffset = 94; // $F078 + 2m, 40 u16
  static constexpr std::size_t kReadyStockOffset = 174; // $F0C8 + 2m, 40 u16
  static constexpr std::size_t kResearchCountOffset = 236; // $F106 + 2m, 40 u16

  [[nodiscard]] Megacredits savings() const noexcept {
    return Megacredits::from_ticks_unchecked(detail::read_be32(pad_1a, kSavingsOffset));
  }
  void set_savings(Megacredits value) noexcept {
    detail::write_be32(pad_1a, kSavingsOffset, value.ticks());
  }
  [[nodiscard]] Megacredits loans() const noexcept {
    return Megacredits::from_ticks_unchecked(detail::read_be32(pad_1a, kLoansOffset));
  }
  void set_loans(Megacredits value) noexcept {
    detail::write_be32(pad_1a, kLoansOffset, value.ticks());
  }
  [[nodiscard]] std::uint16_t tech_points() const noexcept {
    return detail::read_be16(pad_1a, kTechPointsOffset);
  }
  void set_tech_points(std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kTechPointsOffset, value);
  }
  [[nodiscard]] std::uint16_t mission_points() const noexcept {
    return detail::read_be16(pad_1a, kMissionPointsOffset);
  }
  void set_mission_points(std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kMissionPointsOffset, value);
  }
  // A byte read from a loaded save may lie outside the named values.
  [[nodiscard]] PlayerType type() const noexcept {
    return static_cast<PlayerType>(pad_1a[kTypeOffset]);
  }
  void set_type(PlayerType value) noexcept {
    pad_1a[kTypeOffset] = raw(value);
  }
  // Per module type m (0-39).
  [[nodiscard]] std::uint16_t module_count(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kModuleCountOffset + 2 * m);
  }
  void set_module_count(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kModuleCountOffset + 2 * m, value);
  }
  // module_count as copied after the last upkeep (settlement-detail.md 3.4, static).
  [[nodiscard]] std::uint16_t module_count_prev(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kModuleCountPrevOffset + 2 * m);
  }
  void set_module_count_prev(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kModuleCountPrevOffset + 2 * m, value);
  }
  [[nodiscard]] std::uint16_t ready_stock(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kReadyStockOffset + 2 * m);
  }
  void set_ready_stock(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kReadyStockOffset + 2 * m, value);
  }
  [[nodiscard]] std::uint16_t research_count(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kResearchCountOffset + 2 * m);
  }
  void set_research_count(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kResearchCountOffset + 2 * m, value);
  }

  // Research results of the commerce types m = 9..28 (u16 each): modules in research at
  // the last settlement (+$12E+2m), Enhancements (+$156+2m) and Breakthroughs (+$17E+2m)
  // rolled by the last settlement. Evidence: kb/notes/activities.md section 3 (F140,
  // F168, F190; "+$12E+2m in research last quarter, +$156+2m enhancements, +$17E+2m
  // breakthroughs") and kb/notes/turn.md section 3 and 4.3 step 9 (inferred). The
  // tables are only 20 entries long: the accessors need has_commerce_tables(m).
  static constexpr std::size_t kResearchCountPrevOffset = 276; // $F12E + 2m
  static constexpr std::size_t kEnhancementsOffset = 316; // $F156 + 2m
  static constexpr std::size_t kBreakthroughsOffset = 356; // $F17E + 2m
  [[nodiscard]] std::uint16_t research_count_prev(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kResearchCountPrevOffset + 2 * m);
  }
  void set_research_count_prev(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kResearchCountPrevOffset + 2 * m, value);
  }
  [[nodiscard]] std::uint16_t enhancements(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kEnhancementsOffset + 2 * m);
  }
  void set_enhancements(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kEnhancementsOffset + 2 * m, value);
  }
  [[nodiscard]] std::uint16_t breakthroughs(std::size_t m) const noexcept {
    return detail::read_be16(pad_1a, kBreakthroughsOffset + 2 * m);
  }
  void set_breakthroughs(std::size_t m, std::uint16_t value) noexcept {
    detail::write_be16(pad_1a, kBreakthroughsOffset + 2 * m, value);
  }

  // The per-type tables of the commerce modules m = 9..28 start at record offsets
  // +$1B8 (research goal), +$1CC (use percentage of last quarter), +$1E0 (charge now)
  // and +$230 (charge last quarter); entry m - 9. Evidence: kb/notes/activities.md
  // section 3 (F1B8 research_goal, F1CC use_percent_last_qtr, F1E0 charge_now, F230
  // charge_last; "+$1AF+m", "+$1C3+m", "+$1BC+4m", "+$20C+4m") and R4, R5, R12
  // (inferred). The accessors need has_commerce_tables(m).
  static constexpr std::size_t kFirstCommerceType = 9;
  static constexpr std::size_t kLastCommerceType = 28;
  [[nodiscard]] static constexpr bool has_commerce_tables(std::size_t m) noexcept {
    return m >= kFirstCommerceType && m <= kLastCommerceType;
  }
  // 1 Enhancements, 2 Breakthroughs (activities.md R12).
  [[nodiscard]] std::uint8_t research_goal(std::size_t m) const noexcept {
    return flags_opaque[m - kFirstCommerceType];
  }
  // Percent of the modules used last quarter ($8C of op 50, activities.md R4).
  [[nodiscard]] std::uint8_t use_percent(std::size_t m) const noexcept {
    return pad_1cc[m - kFirstCommerceType];
  }
  [[nodiscard]] Megacredits charge(std::size_t m) const noexcept {
    return charges_1[m - kFirstCommerceType];
  }
  [[nodiscard]] Megacredits charge_last_quarter(std::size_t m) const noexcept {
    return charges_2[m - kFirstCommerceType];
  }
};

struct ModuleInstance {
  ModuleDefinitionId definition;
  OpaqueBytes opaque;
};

// One side of a station's supply totals. Evidence: kb/notes/settlement-detail.md 3.1
// (body +$02-$0D, u16 demand and u16 supply), static.
struct SupportTotals {
  std::uint16_t demand{};
  std::uint16_t supply{};
};

namespace detail {

constexpr std::array<std::uint8_t, 144> filled_grid(std::uint8_t value) noexcept {
  std::array<std::uint8_t, 144> grid{};
  for (std::size_t cell = 0; cell < 144; ++cell)
    grid[cell] = value;
  return grid;
}

} // namespace detail

// A station. The original splits it into a resident header and a paged body; the port
// does not (no slot has a header without a body, and an unused or planned slot's body is
// zero except the empty grid). Field evidence: kb/notes/settlement-detail.md 3.1
// (static) and kb/notes/construction.md section 3 and R1, R9. Which original bytes each
// field holds is the replay importer's table; only the pads say it here.
struct Station {
  // A name is at most this long (the port's limit).
  static constexpr std::size_t kNameMax = 9;
  static constexpr std::size_t kCellCount = 144; // 12 x 12, cell = 12 * row + column
  static constexpr std::size_t kCounterCount = 4;
  static constexpr std::uint8_t kEmptyCell = 0x64;

  StationId id;
  PlanetId planet{}; // 2 = Earth
  std::string name; // empty: no name was given
  std::uint8_t station_class{};
  bool complete{};
  std::uint8_t start_quarter{};
  std::uint8_t owner{};
  std::uint8_t arrival{}; // quarters to arrival
  std::uint8_t location{}; // the body of the planet
  std::uint8_t computer_plan{};
  std::uint8_t computer_build_step{};
  std::uint16_t crew{};
  SupportTotals life;
  SupportTotals galley_gym;
  SupportTotals power;
  std::uint8_t fuel{};
  std::uint8_t ore_units{};
  std::array<std::uint8_t, kCounterCount> delivery_counters{};
  // Module cells: kEmptyCell, a module id at the anchor cell, or $6E + anchor cell.
  std::array<std::uint8_t, kCellCount> module_cells = detail::filled_grid(kEmptyCell);
  // State cells: the use in the high nibble, the rotation in the low one.
  std::array<std::uint8_t, kCellCount> state_cells{};
  std::array<std::uint8_t, 2> pad_header_06{}; // header +$06..+$07, no reference found
  std::array<std::uint8_t, 3> pad_header_11{}; // header +$11..+$13, no reference found
  std::array<std::uint8_t, 12> pad_body_14{}; // body +$14..+$1F, no reference found
  std::vector<ModuleInstance> modules;
};

// 20-byte shuttle mission record. Evidence: kb/notes/activities.md section 3 row
// F450 (shuttle type, flight no., launch quarter, 8 cargo slots, owner) and section
// 4 (cargo slot F44E+..., owner byte F45C+X = record offset 12 + slot).
// Accessors need opaque.size() >= kOpaqueSize; callers check that first.
struct VehicleState {
  VehicleDefinitionId definition;
  PlayerId owner;
  OpaqueBytes opaque;

  static constexpr std::size_t kOpaqueSize = 20;
  static constexpr std::size_t kCargoSlots = 8;
  static constexpr std::size_t kTypeOffset = 0;
  static constexpr std::size_t kFlightOffset = 1;
  static constexpr std::size_t kLaunchQuarterOffset = 2;
  static constexpr std::size_t kCargoOffset = 4; // 4-11: module per slot
  static constexpr std::size_t kCargoOwnerOffset = 12; // 12-19: owner per slot

  [[nodiscard]] std::uint8_t type() const {
    return opaque[kTypeOffset];
  }
  [[nodiscard]] std::uint8_t flight() const {
    return opaque[kFlightOffset];
  }
  [[nodiscard]] std::uint8_t launch_quarter() const {
    return opaque[kLaunchQuarterOffset];
  }
  [[nodiscard]] std::uint8_t cargo(std::size_t slot) const {
    return opaque[kCargoOffset + slot];
  }
  [[nodiscard]] std::uint8_t cargo_owner(std::size_t slot) const {
    return opaque[kCargoOwnerOffset + slot];
  }
};

// Probe record bytes. Evidence: kb/notes/activities.md section 3 row F47C (owner,
// quarters to arrival, world, body); the owner is the typed field above.
// Accessors need opaque.size() >= kOpaqueMinSize; callers check that first.
struct Probe {
  ProbeId id;
  PlayerId owner;
  OpaqueBytes opaque;

  static constexpr std::size_t kOpaqueMinSize = 3;
  static constexpr std::size_t kQuartersToArrivalOffset = 0;
  static constexpr std::size_t kWorldOffset = 1;
  static constexpr std::size_t kBodyOffset = 2;

  [[nodiscard]] std::uint8_t quarters_to_arrival() const {
    return opaque[kQuartersToArrivalOffset];
  }
  [[nodiscard]] std::uint8_t world() const {
    return opaque[kWorldOffset];
  }
  [[nodiscard]] std::uint8_t body() const {
    return opaque[kBodyOffset];
  }
};

struct Account {
  AccountId id;
  PlayerId owner;
  Megacredits cash{};
  Megacredits savings{};
  Megacredits loans{};
  OpaqueBytes opaque;
};

struct MarketValue {
  ModuleDefinitionId module;
  Megacredits value{};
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
