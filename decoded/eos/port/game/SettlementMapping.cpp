#include "SettlementMapping.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "GameConstants.hpp"
#include "events/Events.hpp"

namespace eos::game {
namespace {

using eos::model::Player;
using eos::state::GameState;

// Byte +$0F of a kind-4 record (shuttle type): the low byte of value_opaque, whose high
// byte (+$0E) is the cargo slot count (activities.md section 3, F44E/F44F).
std::uint8_t shuttleFlag(const eos::model::VehicleDefinition &definition) {
  return static_cast<std::uint8_t>(definition.value_opaque & 0xFFU);
}

std::size_t pricedModules(const GameState &state, const settlement::SettlementState &settlement) {
  return std::min(settlement.module_prices.size(), state.module_definitions.size());
}

void playersTo(const GameState &state, settlement::SettlementState &out) {
  for (std::size_t p = 0; p < out.players.size(); ++p) {
    const auto &source = state.players[p];
    auto &target = out.players[p];
    target.account = {source.cash, source.savings(), source.loans()};
    target.last_quarter_cash = source.last_quarter_cash;
    target.tech_points = source.tech_points();
    target.mission_points = source.mission_points();
    target.player_type = eos::model::raw(source.type());
    target.empty = source.type() == eos::model::PlayerType::kEmpty;
    target.research_goal = source.flags_opaque;
    target.charge = source.charges_1;
    target.charge_last_quarter = source.charges_2;
    target.use_percent = source.pad_1cc;
    for (std::size_t m = 0; m < target.module_count.size(); ++m) {
      target.module_count[m] = source.module_count(m);
      target.module_count_prev[m] = source.module_count_prev(m);
      target.ready_stock[m] = source.ready_stock(m);
      if (!Player::has_commerce_tables(m))
        continue;
      target.research_count[m] = source.research_count(m);
      target.research_count_prev[m] = source.research_count_prev(m);
      target.enhancements[m] = source.enhancements(m);
      target.breakthroughs[m] = source.breakthroughs(m);
    }
  }
}

void playersFrom(GameState &state, const settlement::SettlementState &in) {
  for (std::size_t p = 0; p < in.players.size(); ++p) {
    auto &target = state.players[p];
    const auto &source = in.players[p];
    target.cash = source.account.cash;
    target.set_savings(source.account.savings);
    target.set_loans(source.account.loans);
    target.last_quarter_cash = source.last_quarter_cash;
    target.set_tech_points(source.tech_points);
    target.set_mission_points(source.mission_points);
    target.set_type(static_cast<eos::model::PlayerType>(source.player_type));
    target.flags_opaque = source.research_goal;
    target.charges_2 = source.charge_last_quarter;
    target.pad_1cc = source.use_percent;
    for (std::size_t m = 0; m < source.module_count.size(); ++m) {
      target.set_module_count(m, source.module_count[m]);
      target.set_module_count_prev(m, source.module_count_prev[m]);
      // Entries 31-39 share their bytes with research entries 0-8, which are not
      // written below.
      target.set_ready_stock(m, source.ready_stock[m]);
      if (!Player::has_commerce_tables(m))
        continue;
      target.set_research_count(m, source.research_count[m]);
      target.set_research_count_prev(m, source.research_count_prev[m]);
      target.set_enhancements(m, source.enhancements[m]);
      target.set_breakthroughs(m, source.breakthroughs[m]);
    }
  }
}

void technologiesTo(const GameState &state, settlement::SettlementState &out) {
  for (std::size_t t = 0; t < state.technologies.size(); ++t) {
    const auto &source = state.technologies[t];
    auto &target = out.technologies[t];
    target.value_now = source.value_a_opaque;
    target.value_prev = source.value_b_opaque;
    target.value_c = source.value_c_opaque;
    target.value_d = source.value_d_opaque;
    target.factor = source.growth_factor();
    target.weight = source.weight_placeholder_opaque;
    target.sponsor = source.const_64;
    target.spread = source.byte_2e_opaque;
    target.letter = source.level_letter_opaque;
    target.progress = source.pad_34;
    target.level_number = source.level_number_opaque;
    target.linked = source.ids_opaque;
  }
}

void technologiesFrom(GameState &state, const settlement::SettlementState &in) {
  for (std::size_t t = 0; t < state.technologies.size(); ++t) {
    const auto &source = in.technologies[t];
    auto &target = state.technologies[t];
    target.value_a_opaque = source.value_now;
    target.value_b_opaque = source.value_prev;
    target.set_growth_factor(source.factor);
    target.const_64 = source.sponsor;
    target.level_letter_opaque = source.letter;
    target.pad_34 = source.progress;
    target.level_number_opaque = source.level_number;
  }
}

// Probes and missions too short to read are not handed to the settlement and stay.
void flightsTo(const GameState &state, settlement::SettlementState &out) {
  for (std::size_t i = 0; i < state.probes.size(); ++i) {
    const auto &probe = state.probes[i];
    if (probe.opaque.size() < eos::model::Probe::kOpaqueMinSize)
      continue;
    out.probes.push_back(
        {probe.owner.value(), probe.quarters_to_arrival(), probe.world(), probe.body(), i});
  }
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const auto &vehicle = state.vehicles[i];
    if (vehicle.opaque.size() < eos::model::VehicleState::kOpaqueSize)
      continue;
    settlement::ShuttleMissionSettlementState mission;
    mission.type = vehicle.type();
    mission.flight = vehicle.flight();
    mission.launch_quarter = vehicle.launch_quarter();
    mission.pad_03 = vehicle.opaque[eos::model::VehicleState::kLaunchQuarterOffset + 1];
    for (std::size_t s = 0; s < mission.cargo.size(); ++s) {
      mission.cargo[s] = vehicle.cargo(s);
      mission.cargo_owner[s] = vehicle.cargo_owner(s);
    }
    mission.record = i;
    out.shuttle_missions.push_back(mission);
  }
}

void flightsFrom(GameState &state, const settlement::SettlementState &in) {
  for (const auto &probe : in.probes) {
    state.probes[probe.record].opaque[eos::model::Probe::kQuartersToArrivalOffset] =
        probe.quarters_to_arrival;
  }
  // The steps only remove missions, and keep their order.
  std::vector<eos::model::VehicleState> kept;
  auto next = in.shuttle_missions.begin();
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    auto &vehicle = state.vehicles[i];
    const bool listed = next != in.shuttle_missions.end() && next->record == i;
    if (listed)
      ++next;
    if (listed || vehicle.opaque.size() < eos::model::VehicleState::kOpaqueSize)
      kept.push_back(std::move(vehicle));
  }
  state.vehicles = std::move(kept);
}

} // namespace

settlement::SettlementState toSettlementState(const GameState &state) {
  settlement::SettlementState out;
  out.quarter = state.quarter;
  out.sponsors_enabled = state.play.sponsors;
  out.growth_random = state.play.growth_random;
  out.own_technology_spread = state.play.own_technology_spread;
  out.station_permits = state.play.station_permits;
  playersTo(state, out);
  technologiesTo(state, out);
  out.stations = state.stations;
  for (std::size_t p = 0; p < out.planet_sites.size(); ++p)
    out.planet_sites[p] = state.planets[p].sites;
  flightsTo(state, out);
  if (state.module_definitions.size() > settlement::SettlementState::kColonyModule) {
    const auto &colony = state.module_definitions[settlement::SettlementState::kColonyModule];
    out.colony_cargo_needed = colony.cargo_needed;
    out.colony_crew = colony.crew;
  }
  for (std::size_t m = 0; m < out.base_charge.size() && m < state.module_definitions.size(); ++m)
    out.base_charge[m] = state.module_definitions[m].base_charge;
  for (std::size_t m = 0; m < pricedModules(state, out); ++m) {
    const auto &definition = state.module_definitions[m];
    out.module_prices[m] = {
        definition.purchase_price, definition.operating_cost, definition.operating_cost_copy};
  }
  for (std::size_t r = 0; r < out.shuttle_flags.size(); ++r)
    out.shuttle_flags[r] = shuttleFlag(state.vehicle_definitions[r]);
  return out;
}

void applySettlement(GameState &state, const settlement::SettlementState &in) {
  state.news.clear();
  for (std::size_t i = 0; i < in.news.size; ++i) {
    const auto &item = in.news.items[i];
    eos::model::NewsItem saved;
    saved.id = eos::model::NewsId(static_cast<std::uint16_t>(i));
    const auto bytes = item.bytes();
    saved.opaque.assign(bytes.begin(), bytes.end());
    state.news.push_back(std::move(saved));
  }
  for (std::size_t m = 0; m < pricedModules(state, in); ++m) {
    auto &definition = state.module_definitions[m];
    definition.purchase_price = in.module_prices[m].cost;
    definition.operating_cost = in.module_prices[m].op_cost;
    definition.operating_cost_copy = in.module_prices[m].op_cost_last;
  }
  state.quarter = in.quarter;
  playersFrom(state, in);
  state.play.growth_random = in.growth_random;
  state.play.station_permits = in.station_permits;
  technologiesFrom(state, in);
  state.stations = in.stations;
  for (std::size_t p = 0; p < in.planet_sites.size(); ++p)
    state.planets[p].sites = in.planet_sites[p];
  flightsFrom(state, in);
}

// Op 30 after op 60: r = rand(32); in an even quarter k = rand(5) and, when kind-4 record
// r has its flag (+$0F) clear, the flag is set and news `62 00 r (10+k) $64 $64` is
// queued: a shuttle type enters service (news.md 2.3 row 9).
void quarterEndTopic(
    GameState &state,
    settlement::SettlementState &settlement,
    eos::model::RandomSource &rng) {
  const auto r = rng.next(32, "end-quarter:topic-record"); // unexplained: GAM-24
  if (settlement.quarter % 2 != 0)
    return;
  const auto k = rng.next(5, "end-quarter:topic"); // unexplained: GAM-24
  auto &definition = state.vehicle_definitions[r];
  if (shuttleFlag(definition) != 0)
    return;
  definition.value_opaque = static_cast<std::uint16_t>(definition.value_opaque | 1U);
  (void)events::EventService::queue_news(
      settlement.news,
      events::kNewsShuttle,
      static_cast<std::uint8_t>(r),
      static_cast<std::uint8_t>(10 + k),
      events::kNewsRandomField,
      events::kNewsRandomField,
      rng);
}

} // namespace eos::game
