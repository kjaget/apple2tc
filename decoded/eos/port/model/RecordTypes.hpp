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
struct NewsIdTag {};
using MissionId = Id<MissionIdTag>;
using ModuleDefinitionId = Id<ModuleDefinitionIdTag, std::uint8_t>;
using TechnologyId = Id<TechnologyIdTag, std::uint8_t>;
using VehicleDefinitionId = Id<VehicleDefinitionIdTag, std::uint8_t>;
using PlayerId = Id<PlayerIdTag, std::uint8_t>;
using StationId = Id<StationIdTag>;
using ProbeId = Id<ProbeIdTag>;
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
[[nodiscard]] constexpr std::uint32_t read_be32(const Bytes &bytes, std::size_t offset) noexcept {
  return (static_cast<std::uint32_t>(bytes[offset]) << 24U) |
      (static_cast<std::uint32_t>(bytes[offset + 1]) << 16U) |
      (static_cast<std::uint32_t>(bytes[offset + 2]) << 8U) | bytes[offset + 3];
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
  std::uint16_t flags{};
  std::array<std::uint32_t, 4> value_20{};
  std::uint8_t flag_31{};
  std::uint8_t quarter_limit{};
  // Mission goal thresholds: header u16 at $3A and $3C. A player counts for the winner
  // only when its tech points >= goal_a and mission points >= goal_b. Evidence:
  // kb/notes/setup.md section 3 rows mission_goal_a ($403A), mission_goal_b ($403C) and
  // section 4 R5.
  std::uint16_t goal_a{};
  std::uint16_t goal_b{};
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
  std::uint8_t orbit{}; // +$13 (kb/structs.tsv planet index_13)
  std::array<std::uint32_t, 4> value_20{};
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
  Megacredits purchase_price{};
  Megacredits operating_cost{};
  Megacredits operating_cost_last{}; // +$24, op_cost of last quarter (turn.md 4.3 step 13)
  Megacredits base_charge{};
  // +$2C..+$2F: the connection sides of the 2x2 core tiles (construction.md R2).
  std::array<std::uint8_t, 4> connections{};
  std::array<std::uint8_t, 16> tiles{}; // +$30, the 4x4 tile block, $1E = none
  // operating_cost and purchase_price as at New Game: a falling cost has its floor by them.
  // Set by game_state_from_record and applyRebalanced; not saved.
  Megacredits first_operating_cost{};
  Megacredits first_purchase_price{};
};

// Technology record. Evidence: kb/structs.tsv rows of `technology`; kb/notes/activities.md
// section 1 ("demand index" is the record's value_now at +$10, 200.0 at the start) and R6
// (value_now F410, value_prev F414; inferred), section 3 (F430 level letters, F43C covered
// module types); kb/notes/services.md 4.6 (letter +$30+p, number +$34+p, observed by Tech
// Level); kb/notes/turn.md 4.3 steps 5 and 10.
struct Technology {
  static constexpr std::uint8_t kNoLinkedModule = 0x64; // activities.md R13: $64 = none
  static constexpr std::size_t kLinkedModules = 4; // +$3C..+$3F

  TechnologyId id;
  NameRecord<16> name;
  // Demand index in tenths (2000 = 200.0), now and at the last settlement ($F410, $F414).
  std::uint32_t demand{};
  std::uint32_t demand_previous{};
  // +$18 (turn.md section 3, "the `varying` field, ~10000"; 4.3 step 5). 0 on the disk;
  // New Game draws it (setup.md R1 step 6, op 55).
  std::uint32_t growth_factor{};
  std::uint32_t value_c{}; // +$1C
  std::uint32_t value_d{}; // +$20
  std::uint8_t weight{}; // +$2C
  std::uint8_t sponsor{}; // +$2D
  std::uint8_t spread{}; // +$2E
  // The level letter of player p (+$30+p), stored as a byte and not clamped: the
  // settlement step $EB64 adds to it with no compare against 'D' ($EC24-$EC2C).
  std::array<std::uint8_t, 4> level_letter{};
  // The level number of player p (+$34+p): the progress inside the letter.
  std::array<std::uint8_t, 4> level_progress{};
  // Not in the original's record: the research towards the next level of player p, in
  // thousandths of a point, where levels get harder (settlement::levelCost).
  std::array<std::uint32_t, 4> level_part{};
  // +$38+p, the ad byte of op 68 (activities.md R10), not progress.
  std::array<std::uint8_t, 4> ad_strength{};
  // With BalanceRules::sameTime: the ad points player p bought this quarter, which the quarter
  // end adds to the strengths (settlement::settleAds). Not a field of the original's record.
  std::array<std::uint16_t, 4> ads_bought{};
  // The module types that work for this technology ($3C..$3F, kNoLinkedModule = none).
  std::array<std::uint8_t, kLinkedModules> modules{};
};

struct VehicleDefinition {
  VehicleDefinitionId id;
  NameRecord<14> name;
  std::uint8_t cargo_slots{}; // $F44E: 2 or 4
  // $F44F: the number the type's next flight gets (op 67); 0 = the type gets no flights
  // (activities.md R9). Saved with the game.
  std::uint8_t flight_counter{};
};

// Player record. Evidence for each field: kb/structs.tsv rows of `player`, kb/notes/setup.md
// section 3 (player fields), kb/notes/construction.md section 3 ($F028 counts, $F0C8 ready
// stock, $F106 research counts), kb/notes/finance.md section 3.
struct Player {
  static constexpr std::size_t kModuleTypes = 40;
  // The commerce module types m = 9..28. Their tables below hold 20 entries, entry
  // m - kFirstCommerceType; index them only when has_commerce_tables(m).
  static constexpr std::size_t kFirstCommerceType = 9;
  static constexpr std::size_t kLastCommerceType = 28;
  static constexpr std::size_t kCommerceTypes = kLastCommerceType - kFirstCommerceType + 1;
  [[nodiscard]] static constexpr bool has_commerce_tables(std::size_t m) noexcept {
    return m >= kFirstCommerceType && m <= kLastCommerceType;
  }

  PlayerId id;
  NameRecord<18> name;
  Megacredits cash{}; // $F012
  Megacredits last_quarter_cash{}; // $F016, copied from cash at quarter settlement
  Megacredits savings{}; // $F01A
  Megacredits loans{}; // $F01E
  std::uint16_t tech_points{}; // $F022 (setup.md, hypothesis)
  std::uint16_t mission_points{}; // $F024 (setup.md, hypothesis)
  // $F026. A byte read from a loaded save may lie outside the named values.
  PlayerType type{};
  // Per module type m (0-39): modules not Inactive ($F028 + 2m).
  std::array<std::uint16_t, kModuleTypes> module_count{};
  // Per module type: module_count as copied after the last upkeep ($F078 + 2m;
  // settlement-detail.md 3.4, static).
  std::array<std::uint16_t, kModuleTypes> module_count_prev{};
  // Per module type: modules bought and waiting on shuttles ($F0C8 + 2m).
  std::array<std::uint16_t, kModuleTypes> ready_stock{};
  // Research of the commerce types (entry m - 9): modules in research now (+$106+2m)
  // and at the last settlement (+$12E+2m), and the Enhancements (+$156+2m) and
  // Breakthroughs (+$17E+2m) rolled by the last settlement. Evidence:
  // kb/notes/activities.md section 3 (F140, F168, F190) and kb/notes/turn.md section 3
  // and 4.3 step 9 (inferred).
  std::array<std::uint16_t, kCommerceTypes> research_count{};
  std::array<std::uint16_t, kCommerceTypes> research_count_prev{};
  std::array<std::uint16_t, kCommerceTypes> enhancements{};
  std::array<std::uint16_t, kCommerceTypes> breakthroughs{};
  // Entry m - 9 (+$1B8): research goal, 1 Enhancements, 2 Breakthroughs (activities.md
  // section 3 F1B8 and R12, inferred).
  std::array<std::uint8_t, kCommerceTypes> research_goal{};
  // Entry m - 9: the percent of the modules used last quarter (+$1CC, $8C of op 50), the
  // charge now (+$1E0) and last quarter (+$230). Evidence: kb/notes/activities.md
  // section 3 (F1CC, F1E0, F230) and R4, R5, R12 (inferred).
  std::array<std::uint8_t, kCommerceTypes> use_percent{};
  std::array<Megacredits, kCommerceTypes> charge{};
  std::array<Megacredits, kCommerceTypes> charge_last_quarter{};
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
};

// 20-byte shuttle mission record. Evidence: kb/notes/activities.md section 3 row
// F450 (shuttle type, flight no., launch quarter, 8 cargo slots, owner) and section
// 4 (cargo slot F44E+..., owner byte F45C+X = record offset 12 + slot).
// A module that a player loaded onto a flight when all players move at the same time
// (state::BalanceRules::sameTime).
struct CargoLoad {
  std::uint8_t player{};
  std::uint8_t module{};
  [[nodiscard]] bool operator==(const CargoLoad &other) const noexcept {
    return player == other.player && module == other.module;
  }
};

struct VehicleState {
  static constexpr std::size_t kCargoSlots = 8;

  VehicleDefinitionId definition;
  PlayerId owner;
  std::uint8_t type{};
  std::uint8_t flight_number{};
  std::uint8_t launch_quarter{};
  std::uint8_t pad_03{}; // +$03, no reference found
  std::array<std::uint8_t, kCargoSlots> cargo{}; // module per slot
  std::array<std::uint8_t, kCargoSlots> cargo_owner{}; // owner per slot
  // With the rule the players' cargo is here, sorted by player, and the slots keep the outside
  // users only: every player has the space of its own.
  std::vector<CargoLoad> loads{};
};

// Probe record. Evidence: kb/notes/activities.md section 3 row F47C (owner, quarters
// to arrival, world, body).
struct Probe {
  ProbeId id;
  PlayerId owner;
  std::uint8_t quarters_to_arrival{};
  std::uint8_t world{};
  std::uint8_t body{};
};

struct NewsItem {
  NewsId id;
  OpaqueBytes opaque;
};

}  // namespace eos::model
