#include "State.hpp"

#include "../data/generated/records.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace eos::state {
namespace {

template <std::size_t N>
eos::model::NameRecord<N> decode_name(const std::array<std::uint8_t, N> &input) {
  return {input};
}

std::array<eos::model::Megacredits, 20> decode_money_array(
    const std::array<std::uint32_t, 20> &input) {
  std::array<eos::model::Megacredits, 20> output;
  for (std::size_t i = 0; i < output.size(); ++i) {
    output[i] = eos::model::Megacredits::from_ticks_unchecked(input[i]);
  }
  return output;
}

constexpr std::size_t kMaxDynamicRecords = 4096;
constexpr std::size_t kStationSlots = 32; // of each player: a station's id is 32 player + slot

// A flight's slots: free, a module or a further ton of it, or an outside user's (owner + $24);
// the owners are the players, EOS (4), the outside users (5-8) or none.
bool cargoValid(const eos::model::VehicleState &vehicle) noexcept {
  constexpr std::uint8_t kFree = 0x64;
  constexpr std::uint8_t kLastCargo = 0x2C;
  constexpr std::uint8_t kLastOwner = 8;
  return std::all_of(
             vehicle.cargo.begin(),
             vehicle.cargo.end(),
             [](auto byte) { return byte == kFree || byte <= kLastCargo; }) &&
      std::all_of(vehicle.cargo_owner.begin(), vehicle.cargo_owner.end(), [](auto owner) {
           return owner == kFree || owner <= kLastOwner;
         });
}

// A news item: 7 bytes (form, type, b, c, d, e, last; game/events/Events.hpp) with everything in
// range that queries/News.cpp looks up by. The sentence of a mission-points item (types 3 and 4)
// is a byte of the planet record, any value.
bool newsValid(const GameState &state, const eos::model::NewsItem &item, bool first) noexcept {
  const auto &bytes = item.opaque;
  if (bytes.size() != 7)
    return false;
  const std::size_t form = bytes[0], type = bytes[1], b = bytes[2], c = bytes[3];
  // The end of the queue, where the sentences stop: nothing else of it is read.
  if (first ? type >= 0x20 : form == 0xFF)
    return true;
  if (form >= 6 || (form >= 2 && (bytes[4] >= 32 || bytes[5] >= 8)) || (form >= 4 && bytes[6] >= 8))
    return false;
  switch (type) {
  case 0: // shuttle
    return b < state.vehicle_definitions.size() && c < 15;
  case 1: // technology
    return b < state.technologies.size() && c < 4;
  case 2: // sponsor: 16 player + technology
    return (b >> 4U) < state.players.size() && c < 4;
  case 3: // mission points: planet and location
  case 4:
    return (b >> 4U) < state.planets.size() && (b & 0x0FU) < state.planets[b >> 4U].sites.size();
  case 5: // operating cost and price
  case 6:
    return b < state.module_definitions.size() && c < 8;
  case 8: // markets
    return b < state.technologies.size() && c < 5;
  case 9: // loan
    return b < state.players.size() && c < 4;
  case 7: // economy and disasters: nothing queues them and they have no body
  case 10:
    return true;
  default:
    return false;
  }
}

// The player record's bytes +$1A..+$1B7 as the disk holds them, big-endian; offsets are
// the record offset minus $1A (kb/structs.tsv rows of `player`).
void decode_player_fields(const std::array<std::uint8_t, 414> &bytes, eos::model::Player &player) {
  using eos::model::detail::read_be16;
  using eos::model::detail::read_be32;
  const auto money = [&](std::size_t at) {
    return eos::model::Megacredits::from_ticks_unchecked(read_be32(bytes, at));
  };
  const auto words = [&](std::size_t at, auto &table) {
    for (std::size_t i = 0; i < table.size(); ++i)
      table[i] = read_be16(bytes, at + 2 * i);
  };
  player.savings = money(0x1A - 0x1A);
  player.loans = money(0x1E - 0x1A);
  player.tech_points = read_be16(bytes, 0x22 - 0x1A);
  player.mission_points = read_be16(bytes, 0x24 - 0x1A);
  player.type = static_cast<eos::model::PlayerType>(bytes[0x26 - 0x1A]);
  words(0x28 - 0x1A, player.module_count);
  words(0x78 - 0x1A, player.module_count_prev);
  words(0xC8 - 0x1A, player.ready_stock);
  words(0x118 - 0x1A, player.research_count);
  words(0x140 - 0x1A, player.research_count_prev);
  words(0x168 - 0x1A, player.enhancements);
  words(0x190 - 0x1A, player.breakthroughs);
}

// The loads are sorted by player, and no player's pass the space that outside users left.
bool loadsValid(const GameState &state, const eos::model::VehicleState &vehicle) noexcept {
  const std::size_t slots = std::min<std::size_t>(
      state.vehicle_definitions[vehicle.definition.value()].cargo_slots, vehicle.cargo.size());
  const auto free = static_cast<std::size_t>(
      std::count(vehicle.cargo.begin(), vehicle.cargo.begin() + slots, std::uint8_t{0x64}));
  std::size_t tons = 0;
  std::size_t player = 0;
  for (const auto &load : vehicle.loads) {
    if (load.player < player || load.player >= state.players.size() ||
        load.module >= state.module_definitions.size())
      return false;
    if (load.player != player)
      tons = 0;
    player = load.player;
    tons += state.module_definitions[load.module].mass;
    if (tons > free)
      return false;
  }
  return true;
}

}  // namespace

StateError validate(const GameState &state) noexcept {
  if (state.play.version > 1 || state.play.ended > 1 ||
      state.play.mission >= eos::data::kGameStates.size()) {
    return StateError::kInvalidEncoding;
  }
  if (state.play.version == 1) {
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      if (state.play.kinds[p] > 2 || state.play.colors[p] > 3) {
        return StateError::kInvalidEncoding;
      }
    }
  }
  for (std::size_t index = 0; index < state.planets.size(); ++index) {
    if (static_cast<std::size_t>(state.planets[index].id) != index)
      return StateError::kDuplicateId;
  }
  for (std::size_t index = 0; index < state.module_definitions.size(); ++index) {
    const auto &module = state.module_definitions[index];
    if (module.id.value() != index) return StateError::kDuplicateId;
    if (module.prerequisite_technology != 0xFF &&
        module.prerequisite_technology >= state.technologies.size()) {
      return StateError::kInvalidPrerequisite;
    }
  }
  for (std::size_t index = 0; index < state.technologies.size(); ++index) {
    if (state.technologies[index].id.value() != index) {
      return StateError::kDuplicateId;
    }
  }
  for (std::size_t index = 0;
       index < state.vehicle_definitions.size(); ++index) {
    if (state.vehicle_definitions[index].id.value() != index) {
      return StateError::kDuplicateId;
    }
  }
  for (std::size_t index = 0; index < state.players.size(); ++index) {
    if (state.players[index].id.value() != index) return StateError::kDuplicateId;
  }
  if (state.stations.size() > kMaxDynamicRecords || state.vehicles.size() > kMaxDynamicRecords ||
      state.probes.size() > kMaxDynamicRecords || state.news.size() > kMaxDynamicRecords) {
    return StateError::kCountOutOfBounds;
  }
  std::unordered_set<std::uint16_t> station_ids;
  for (const auto &station : state.stations) {
    if (!station_ids.insert(station.id.value()).second) {
      return StateError::kDuplicateId;
    }
  }
  for (const auto &station : state.stations) {
    if (station.name.size() > eos::model::Station::kNameMax) {
      return StateError::kInvalidEncoding;
    }
    if (station.owner >= state.players.size() ||
        station.id.value() / kStationSlots != station.owner) {
      return StateError::kInvalidPlayerReference;
    }
    if (static_cast<std::size_t>(station.planet) >= state.planets.size() ||
        station.location >= state.planets[static_cast<std::size_t>(station.planet)].sites.size()) {
      return StateError::kInvalidPrerequisite;
    }
  }
  for (const auto &vehicle : state.vehicles) {
    if (vehicle.owner.value() > 8 ||
        vehicle.definition.value() >= state.vehicle_definitions.size()) {
      return StateError::kInvalidPlayerReference;
    }
    if (vehicle.type >= state.vehicle_definitions.size()) {
      return StateError::kInvalidPrerequisite;
    }
    if (!cargoValid(vehicle) || !loadsValid(state, vehicle)) {
      return StateError::kInvalidEncoding;
    }
  }
  if (state.gifts.size() > kMaxDynamicRecords || state.gift_results.size() > kMaxDynamicRecords)
    return StateError::kCountOutOfBounds;
  const auto giftError = [&state](const Gift &gift) {
    if (gift.giver >= state.players.size() || gift.recipient >= state.players.size())
      return StateError::kInvalidPlayerReference;
    const std::size_t items = gift.kind == Gift::Kind::kModule ? state.module_definitions.size()
        : gift.kind == Gift::Kind::kTechnology                 ? state.technologies.size()
                                                               : 1;
    if (gift.kind > Gift::Kind::kTechnology || gift.item >= items)
      return StateError::kInvalidEncoding;
    return StateError::kNone;
  };
  for (const auto &gift : state.gifts) {
    if (const auto error = giftError(gift); error != StateError::kNone)
      return error;
  }
  for (const auto &gift : state.gift_results) {
    if (const auto error = giftError(gift); error != StateError::kNone)
      return error;
  }
  for (const auto &item : state.news) {
    if (!newsValid(state, item, &item == state.news.data()))
      return StateError::kInvalidEncoding;
  }
  for (const auto &probe : state.probes) {
    if (probe.owner.value() >= state.players.size()) {
      return StateError::kInvalidPlayerReference;
    }
    if (probe.world >= state.planets.size() ||
        probe.body >= state.planets[probe.world].sites.size()) {
      return StateError::kInvalidPrerequisite;
    }
  }
  return StateError::kNone;
}

namespace {

// The record's 14 location entries, field by field in record order.
std::array<eos::model::SiteEntries, 14> decode_sites(const std::array<std::uint8_t, 308> &bytes) {
  std::array<eos::model::SiteEntries, 14> sites{};
  std::size_t at = 0;
  for (auto &site : sites) {
    site.probe_type = bytes[at++];
    site.probe_points = bytes[at++];
    site.probe_claimed = bytes[at++];
    for (auto &entry : site.stations) {
      entry.required_class = bytes[at++];
      entry.type = bytes[at++];
      entry.points = bytes[at++];
      entry.claimed = bytes[at++];
      for (auto &byte : entry.pad_04)
        byte = bytes[at++];
    }
    site.pad_15 = bytes[at++];
  }
  return sites;
}

} // namespace

GameState game_state_from_record(std::size_t mission_index) {
  if (mission_index >= eos::data::kGameStates.size()) {
    throw std::out_of_range("mission index");
  }
  const auto &source = eos::data::kGameStates[mission_index];
  GameState state;
  // The mission goals are the big-endian u16 at +$3A and +$3C of the record.
  state.mission = {
      decode_name(source.mission.name),
      source.mission.const_07d0,
      source.mission.const_15,
      source.mission.flags_1a,
      source.mission.value_20,
      source.mission.flag_31,
      source.mission.quarters,
      eos::model::detail::read_be16(source.mission.pad_3a, 0),
      eos::model::detail::read_be16(source.mission.pad_3a, 2)};
  for (std::size_t i = 0; i < state.planets.size(); ++i) {
    const auto &planet = source.planets[i];
    state.planets[i] = {
        static_cast<eos::model::PlanetId>(i),
        decode_name(planet.name),
        planet.index_13,
        planet.value_20,
        planet.locations,
        decode_sites(planet.map_opaque)};
  }
  for (std::size_t i = 0; i < state.module_definitions.size(); ++i) {
    const auto &module = source.modules[i];
    state.module_definitions[i] = {
        eos::model::ModuleDefinitionId(static_cast<std::uint8_t>(i)),
        decode_name(module.name),
        module.crew,
        module.life,
        module.galley_gym,
        module.power,
        module.mass,
        module.cargo_needed,
        module.tech_index,
        module.tech_letter,
        module.tech_number,
        eos::model::Megacredits::from_ticks_unchecked(module.cost_ticks),
        eos::model::Megacredits::from_ticks_unchecked(module.op_cost_ticks),
        eos::model::Megacredits::from_ticks_unchecked(module.op_cost_copy_ticks),
        eos::model::Megacredits::from_ticks_unchecked(module.base_charge_ticks),
        module.opaque_2c,
        module.tiles_opaque};
    auto &definition = state.module_definitions[i];
    definition.first_operating_cost = definition.operating_cost;
    definition.first_purchase_price = definition.purchase_price;
  }
  for (std::size_t i = 0; i < state.technologies.size(); ++i) {
    const auto &technology = source.technologies[i];
    auto &target = state.technologies[i];
    target.id = eos::model::TechnologyId(static_cast<std::uint8_t>(i));
    target.name = decode_name(technology.name);
    target.demand = technology.value_a_ticks;
    target.demand_previous = technology.value_b_ticks;
    // +$18: a big-endian u32 whose halves the generated record keeps apart.
    target.growth_factor =
        (static_cast<std::uint32_t>(eos::model::detail::read_be16(technology.pad_18, 0)) << 16U) |
        technology.varying;
    target.value_c = technology.value_c;
    target.value_d = technology.value_d;
    target.weight = technology.weight_placeholder;
    target.sponsor = technology.const_64;
    target.spread = technology.byte_2e;
    target.level_letter = technology.level_letter_opaque;
    target.level_progress = technology.pad_34;
    target.ad_strength = technology.level_number_opaque;
    target.modules = technology.ids_opaque;
  }
  for (std::size_t i = 0; i < state.vehicle_definitions.size(); ++i) {
    const auto &vehicle = source.vehicles[i];
    state.vehicle_definitions[i] = {
        eos::model::VehicleDefinitionId(static_cast<std::uint8_t>(i)),
        decode_name(vehicle.name),
        static_cast<std::uint8_t>(vehicle.value_opaque >> 8U),
        static_cast<std::uint8_t>(vehicle.value_opaque & 0xFFU)};
  }
  for (std::size_t i = 0; i < state.players.size(); ++i) {
    const auto &player = source.players[i];
    auto &target = state.players[i];
    target.id = eos::model::PlayerId(static_cast<std::uint8_t>(i));
    target.name = decode_name(player.name);
    target.cash = eos::model::Megacredits::from_ticks_unchecked(player.cash_ticks);
    target.last_quarter_cash = eos::model::Megacredits::from_ticks_unchecked(player.value_18_ticks);
    decode_player_fields(player.pad_1a, target);
    target.research_goal = player.flags_1b8;
    target.use_percent = player.pad_1cc;
    target.charge = decode_money_array(player.charges_1_ticks);
    target.charge_last_quarter = decode_money_array(player.charges_2_ticks);
  }
  state.quarter = 1;
  return state;
}

}  // namespace eos::state
