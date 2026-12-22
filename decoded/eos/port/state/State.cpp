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
  if (state.stations.size() > kMaxDynamicRecords ||
      state.vehicles.size() > kMaxDynamicRecords ||
      state.probes.size() > kMaxDynamicRecords ||
      state.accounts.size() > kMaxDynamicRecords ||
      state.market_values.size() > state.module_definitions.size() ||
      state.events.size() > kMaxDynamicRecords ||
      state.news.size() > kMaxDynamicRecords) {
    return StateError::kCountOutOfBounds;
  }
  for (const auto &station : state.stations) {
    if (station.modules.size() > state.module_definitions.size()) {
      return StateError::kInvalidModuleCount;
    }
    if (station.name.size() > eos::model::Station::kNameMax) {
      return StateError::kInvalidEncoding;
    }
    std::unordered_set<std::uint16_t> station_ids;
    for (const auto &station : state.stations) {
      if (!station_ids.insert(station.id.value()).second) {
        return StateError::kDuplicateId;
      }
    }
    if (static_cast<std::size_t>(station.planet) >= state.planets.size()) {
      return StateError::kInvalidPrerequisite;
    }
    for (const auto &module : station.modules) {
      if (module.definition.value() >= state.module_definitions.size()) {
        return StateError::kInvalidPrerequisite;
      }
    }
  }
  for (const auto &vehicle : state.vehicles) {
    if (vehicle.owner.value() > 8 ||
        vehicle.definition.value() >= state.vehicle_definitions.size()) {
      return StateError::kInvalidPlayerReference;
    }
  }
  for (const auto &probe : state.probes) {
    if (probe.owner.value() >= state.players.size()) {
      return StateError::kInvalidPlayerReference;
    }
  }
  std::unordered_set<std::uint16_t> account_ids;
  for (const auto &account : state.accounts) {
    if (account.owner.value() >= state.players.size()) {
      return StateError::kInvalidPlayerReference;
    }
    if (!account_ids.insert(account.id.value()).second) {
      return StateError::kDuplicateId;
    }
  }
  for (const auto &market : state.market_values) {
    if (market.module.value() >= state.module_definitions.size()) {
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
  state.mission = {
      decode_name(source.mission.name),
      source.mission.const_07d0,
      source.mission.const_15,
      source.mission.target_opaque,
      source.mission.flags_1a,
      source.mission.pad_1c,
      source.mission.value_20,
      source.mission.pad_30,
      source.mission.flag_31,
      source.mission.pad_32,
      source.mission.quarters,
      source.mission.pad_3a,
      source.mission.text_40,
      source.mission.pad_cc};
  for (std::size_t i = 0; i < state.planets.size(); ++i) {
    const auto &planet = source.planets[i];
    state.planets[i] = {
        static_cast<eos::model::PlanetId>(i),
        decode_name(planet.name),
        planet.pad_12,
        planet.index_13,
        planet.pad_14,
        planet.byte_17,
        planet.pad_18,
        planet.value_20,
        planet.pad_30,
        planet.locations,
        decode_sites(planet.map_opaque)};
  }
  for (std::size_t i = 0; i < state.module_definitions.size(); ++i) {
    const auto &module = source.modules[i];
    state.module_definitions[i] = {
        eos::model::ModuleDefinitionId(static_cast<std::uint8_t>(i)),
        decode_name(module.name),
        module.crew, module.life, module.galley_gym, module.power, module.mass,
        module.cargo_needed, module.tech_index, module.tech_letter,
        module.tech_number, module.pad_1b,
        eos::model::Megacredits::from_ticks_unchecked(module.cost_ticks),
        eos::model::Megacredits::from_ticks_unchecked(module.op_cost_ticks),
        eos::model::Megacredits::from_ticks_unchecked(
            module.op_cost_copy_ticks),
        eos::model::Megacredits::from_ticks_unchecked(
            module.base_charge_ticks),
        module.opaque_2c, module.tiles_opaque};
  }
  for (std::size_t i = 0; i < state.technologies.size(); ++i) {
    const auto &technology = source.technologies[i];
    state.technologies[i] = {
        eos::model::TechnologyId(static_cast<std::uint8_t>(i)),
        decode_name(technology.name),
        technology.value_a_ticks, technology.value_b_ticks,
        technology.pad_18, technology.varying, technology.value_c,
        technology.value_d, technology.pad_24,
        technology.weight_placeholder, technology.const_64,
        technology.byte_2e, technology.pad_2f,
        technology.level_letter_opaque, technology.pad_34,
        technology.level_number_opaque, technology.ids_opaque};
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
    // The record bytes +$1A..+$1B7 hold module_count_prev (big-endian) at +$78.
    std::array<std::uint8_t, 94> pad_1a{};
    std::array<std::uint16_t, 40> module_count_prev{};
    std::array<std::uint8_t, 240> pad_c8{};
    std::copy_n(player.pad_1a.begin(), pad_1a.size(), pad_1a.begin());
    for (std::size_t m = 0; m < module_count_prev.size(); ++m)
      module_count_prev[m] = eos::model::detail::read_be16(player.pad_1a, pad_1a.size() + 2 * m);
    std::copy_n(player.pad_1a.end() - pad_c8.size(), pad_c8.size(), pad_c8.begin());
    state.players[i] = {
        eos::model::PlayerId(static_cast<std::uint8_t>(i)),
        decode_name(player.name),
        eos::model::Megacredits::from_ticks_unchecked(player.cash_ticks),
        eos::model::Megacredits::from_ticks_unchecked(player.value_18_ticks),
        pad_1a,
        module_count_prev,
        pad_c8,
        player.flags_1b8,
        player.pad_1cc,
        decode_money_array(player.charges_1_ticks),
        decode_money_array(player.charges_2_ticks)};
  }
  state.quarter = 1;
  return state;
}

}  // namespace eos::state
