#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

#include "GameConstants.hpp"
#include "activities/Activities.hpp"
#include "opponents/Opponents.hpp"
#include "queries/Stations.hpp"
#include "scoring/Scoring.hpp"
#include "settlement/Settlement.hpp"

namespace eos::game {
namespace {

using eos::model::Megacredits;
using eos::model::Player;
using eos::state::GameState;
finance::BankAccount account(const Player &p) {
  return {p.cash, p.savings(), p.loans()};
}

void putAccount(Player &p, const finance::BankAccount &value) {
  p.cash = value.cash;
  p.set_savings(value.savings);
  p.set_loans(value.loans);
}

bool isEmptySlot(const GameState &state, std::size_t player) {
  return state.players[player].type() == eos::model::PlayerType::kEmpty;
}

class StateRng final : public eos::model::RandomSource {
 public:
  explicit StateRng(GameState &state) : state_(state) {}
  std::uint32_t next(std::uint32_t ceiling, const char *) override {
    return state_.random.draw(ceiling);
  }

 private:
  GameState &state_;
};

construction::ModulePlan planFor(const GameState &state, std::size_t id) {
  const auto &definition = state.module_definitions[id];
  construction::ModulePlan plan;
  plan.id = static_cast<std::uint8_t>(id);
  if (const auto *row = construction::find_module_role(id)) {
    plan.role = row->role;
    plan.cargo_kind = row->cargo_kind;
    plan.class_group = row->class_group;
    plan.class_mask = row->class_mask;
  }
  plan.life = definition.life;
  plan.galley_gym = definition.galley_gym;
  plan.power = definition.power;
  plan.crew = definition.crew;
  plan.cargo_needed = definition.cargo_needed;
  plan.core_connection_bytes = definition.opaque_2c;
  plan.definition_tail_opaque = definition.opaque_2c;
  plan.tiles_opaque = definition.tiles_opaque;
  plan.price = definition.purchase_price;
  return plan;
}

// Recreate each footprint with the construction service itself, so its
// rotation and connection interpretation is shared by new and saved grids.
bool stationFromState(const GameState &state, const eos::model::Station &saved,
                      construction::Station &station) {
  if (saved.metadata.size() != constants::kStationMetadataSize || saved.owner() >= 4 ||
      saved.planet_byte() != eos::model::raw(saved.planet))
    return false; // unexplained: GAM-24
  station.station_class = saved.station_class();
  station.complete = saved.complete();
  station.ore = saved.ore(); // $F28F; port-chosen offset (RecordTypes.hpp)
  for (std::size_t k = 0; k < eos::model::Station::kCounterCount; ++k)
    station.counters[k] = saved.counter(k);
  construction::ConstructionService service;
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    const auto id = saved.module_cell(cell);
    if (id >= state.module_definitions.size()) continue;
    const auto status = saved.state_cell(cell);
    if ((status & 0x0f) > 3 || (status >> 4U) > 2)
      return false; // unexplained: GAM-24
    auto plan = planFor(state, id);
    plan.price = {};
    construction::Station footprint;
    construction::PlaceModuleCommand command;
    command.row = cell / 12; // unexplained: GAM-24
    command.column = cell % 12; // unexplained: GAM-24
    command.rotation = static_cast<construction::Rotation>(status & 0x0f);
    command.plan = plan;
    const auto result = service.place(footprint, {{}, 0}, command);
    if (!result || footprint.anchors.size() != 1) return false;
    auto anchor = footprint.anchors[0];
    anchor.use = static_cast<construction::UseState>(status >> 4U);
    const auto index = station.anchors.size();
    station.anchors.push_back(anchor);
    for (std::size_t j = 0; j < eos::model::Station::kCellCount; ++j) {
      if (!footprint.cells[j].placed) continue;
      if (station.cells[j].placed) return false;
      station.cells[j] = footprint.cells[j];
      station.cells[j].placed->anchor_index = index;
      station.cells[j].station_byte = saved.module_cell(j);
      station.cells[j].state_byte = saved.state_cell(j);
    }
  }
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    if ((saved.module_cell(cell) != constants::kEmptyGridCell) !=
        static_cast<bool>(station.cells[cell].placed))
      return false;
  }
  return true;
}

void stationToState(const construction::Station &station,
                    eos::model::Station &saved) {
  for (std::size_t i = 0; i < eos::model::Station::kCellCount; ++i) {
    saved.module_cell(i) = station.cells[i].station_byte;
    saved.state_cell(i) = station.cells[i].state_byte;
  }
  std::array<unsigned, 40> count{}; // unexplained: GAM-24
  for (const auto &anchor : station.anchors) {
    if (anchor.use != construction::UseState::kInactive) {
      ++count[anchor.definition_id];
    }
  }
  if (!station.anchors.empty() &&
      (saved.station_class() < 7 || saved.station_class() >= 0x20)) { // unexplained: GAM-24
    unsigned groups[construction::kClassGroupCount]{};
    for (const auto &row : construction::kModuleRoleTable) {
      if (row.class_group == 0)
        continue;
      for (unsigned i = row.first; i <= row.last; ++i) {
        groups[row.class_group - 1] += row.class_weight * count[i];
      }
    }
    std::uint8_t type = 0x20; // unexplained: GAM-24
    for (unsigned i = 0; i < construction::kClassGroupCount; ++i) {
      if (groups[i] >= 7) type = static_cast<std::uint8_t>(type | (1U << i));
    }
    saved.set_station_class(type);
  }
}

// Byte +$0F of a kind-4 record (shuttle type): the low byte of value_opaque, whose high
// byte (+$0E) is the cargo slot count (activities.md section 3, F44E/F44F).
std::uint8_t shuttleFlag(const eos::model::VehicleDefinition &definition) {
  return static_cast<std::uint8_t>(definition.value_opaque & 0xFFU);
}

bool updateCounts(GameState &state) {
  std::array<std::array<std::uint16_t, 40>, 4> counts{}, research{}; // unexplained: GAM-24
  for (const auto &saved : state.stations) {
    construction::Station station;
    if (!stationFromState(state, saved, station)) return false;
    const auto owner = saved.owner();
    for (const auto &anchor : station.anchors) {
      if (anchor.use == construction::UseState::kInactive) continue;
      ++counts[owner][anchor.definition_id];
      if (anchor.role == construction::ModuleRole::kCommerce &&
          anchor.use == construction::UseState::kResearch) {
        ++research[owner][anchor.definition_id];
      }
    }
  }
  for (std::size_t p = 0; p < 4; ++p) {
    for (std::size_t m = 0; m < 40; ++m) { // unexplained: GAM-24
      state.players[p].set_module_count(m, counts[p][m]);
      // The research table holds the commerce types only; its other indexes alias the
      // ready stock and the last-quarter research table (Player::kResearchCountOffset).
      if (Player::has_commerce_tables(m))
        state.players[p].set_research_count(m, research[p][m]);
    }
  }
  return true;
}

bool missionsFromState(
    const GameState &state,
    std::array<activities::ShuttleMission, activities::kMissionCapacity> &out) {
  if (state.vehicles.size() > out.size()) return false;
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const auto &vehicle = state.vehicles[i];
    const auto type = vehicle.definition.value();
    if (type >= state.vehicle_definitions.size() ||
        vehicle.opaque.size() < eos::model::VehicleState::kOpaqueSize || vehicle.type() != type ||
        vehicle.owner.value() > 8)
      return false;
    const auto slots = state.vehicle_definitions[type].value_opaque >> 8U;
    if (slots != 2 && slots != 4) return false;
    auto &mission = out[i];
    mission.occupied = true;
    mission.shuttle_type = type;
    mission.flight_number = vehicle.flight();
    mission.launch_quarter = vehicle.launch_quarter();
    mission.owner = vehicle.owner.value();
    mission.cargo_slots = slots;
    std::copy_n(
        vehicle.opaque.begin() + eos::model::VehicleState::kCargoOffset,
        eos::model::VehicleState::kCargoSlots,
        mission.cargo.begin());
    std::copy_n(
        vehicle.opaque.begin() + eos::model::VehicleState::kCargoOwnerOffset,
        eos::model::VehicleState::kCargoSlots,
        mission.cargo_owner.begin());
  }
  return true;
}

void putMission(eos::model::VehicleState &vehicle,
                const activities::ShuttleMission &mission) {
  std::copy(
      mission.cargo.begin(),
      mission.cargo.end(),
      vehicle.opaque.begin() + eos::model::VehicleState::kCargoOffset);
  std::copy(
      mission.cargo_owner.begin(),
      mission.cargo_owner.end(),
      vehicle.opaque.begin() + eos::model::VehicleState::kCargoOwnerOffset);
}

bool technologyAvailable(const GameState &state, std::size_t player,
                         std::size_t module) {
  const auto &definition = state.module_definitions[module];
  if (definition.prerequisite_technology == 0xff)
    return true; // unexplained: GAM-24
  if (definition.prerequisite_technology >= state.technologies.size()) return false;
  const auto &tech = state.technologies[definition.prerequisite_technology];
  return construction::ConstructionService{}.technology_available(
      tech.level_letter_opaque[player], tech.pad_34[player],
      definition.prerequisite_letter, definition.prerequisite_number);
}

}  // namespace

bool Game::applyAction(GameState &state, const LegalAction &action) const {
  if (action.player >= state.players.size()) return false;
  auto &player = state.players[action.player];
  const auto player_id = static_cast<std::uint8_t>(action.player);
  const finance::FinanceService finances;
  const finance::GiftService gifts;
  const activities::ActivityService activities;
  switch (action.kind) {
    case LegalActionKind::kBank: {
      finance::BankCommand command;
      command.operation = action.bank_operation;
      if (static_cast<unsigned>(command.operation) > 3 || action.amount_ticks == 0)
        return false;
      command.amount = Megacredits::from_ticks_unchecked(action.amount_ticks);
      command.loan_limit = finances.loan_limit({player.cash, player.last_quarter_cash});
      const auto result = finances.apply(account(player), command);
      if (!result) return false;
      putAccount(player, result.account);
      return true;
    }
    case LegalActionKind::kTradeCash: {
      if (action.subject >= state.players.size() || action.subject == action.player ||
          action.amount_ticks == 0 || isEmptySlot(state, action.subject))
        return false;
      auto &recipient = state.players[action.subject];
      const auto result = gifts.give(
          account(player), account(recipient),
          {Megacredits::from_ticks_unchecked(action.amount_ticks), false});
      if (!result) return false;
      putAccount(player, result.donor);
      putAccount(recipient, result.recipient);
      return true;
    }
    case LegalActionKind::kTradeModule: {
      if (action.subject >= state.players.size() || action.subject == action.player ||
          isEmptySlot(state, action.subject) || action.module >= 40)
        return false; // unexplained: GAM-24
      auto &recipient = state.players[action.subject];
      const auto result = gifts.give_module(
          player.ready_stock(action.module), recipient.ready_stock(action.module));
      if (!result) return false;
      player.set_ready_stock(action.module, result.donor_stock);
      recipient.set_ready_stock(action.module, result.recipient_stock);
      return true;
    }
    case LegalActionKind::kTradeTechnology: {
      if (action.subject >= state.players.size() || action.subject == action.player ||
          isEmptySlot(state, action.subject) || action.module >= state.technologies.size())
        return false;
      auto &tech = state.technologies[action.module];
      const finance::TechnologyLevel offered{tech.level_letter_opaque[action.player],
                                              tech.pad_34[action.player]};
      const finance::TechnologyLevel before{tech.level_letter_opaque[action.subject],
                                             tech.pad_34[action.subject]};
      const auto after = gifts.give_technology(before, offered);
      if (after.letter == before.letter && after.number == before.number) return false;
      tech.level_letter_opaque[action.subject] = after.letter;
      tech.pad_34[action.subject] = after.number;
      return true;
    }
    case LegalActionKind::kPlaceModule:
    case LegalActionKind::kChangeModuleUse: {
      if (action.subject >= state.stations.size()) return false;
      auto &saved = state.stations[action.subject];
      if (saved.metadata.size() != constants::kStationMetadataSize || saved.owner() != player_id)
        return false;
      construction::Station station;
      if (!stationFromState(state, saved, station)) return false;
      construction::ConstructionService service;
      if (action.kind == LegalActionKind::kPlaceModule) {
        if (action.module >= 40 || static_cast<unsigned>(action.rotation) > 3 ||
            !technologyAvailable(state, action.player, action.module))
          return false;
        construction::PlaceModuleCommand command;
        command.row = action.row;
        command.column = action.column;
        command.rotation = action.rotation;
        command.plan = planFor(state, action.module);
        command.use_ready_stock = action.flag;
        if (static_cast<unsigned>(action.use) > 2)
          return false;
        const auto result =
            service.place(station, {player.cash, player.ready_stock(action.module)}, command);
        if (!result) return false;
        player.cash = result.cash;
        player.set_ready_stock(action.module, result.ready_stock);
        // Op 41 places the module Inactive and op 47 ("Use for:") then sets the use the
        // player picks; a refused activation (op 48, "Did not activate..") leaves it
        // placed and Inactive (construction.md R2, R4; scenes-construction.md 47-48).
        // `use` is that pick, made before placing; kInactive is the original's default.
        if (action.use != construction::UseState::kInactive &&
            construction::use_allowed(action.module, action.use))
          (void)service.set_use_state(station, {result.placed_anchor, action.use, false});
      } else {
        if (action.target >= 144 || static_cast<unsigned>(action.use) > 2 ||
            !station.cells[action.target].placed) return false;
        const auto result = service.set_use_state(
            station, {station.cells[action.target].placed->anchor_index,
                      action.use, action.flag});
        if (!result || result.changed == 0) return false;
      }
      stationToState(station, saved);
      return updateCounts(state);
    }
    case LegalActionKind::kLaunchProbe: {
      if (action.subject >= state.planets.size() || action.target >= 14 ||
          action.option == 0 || state.probes.size() >= activities::kProbeCapacity)
        return false;
      std::array<activities::Probe, activities::kProbeCapacity> probes{};
      for (const auto &probe : state.probes) {
        const auto index = probe.id.value();
        if (index >= probes.size() || probes[index].owner != activities::kFreeRecord ||
            probe.owner.value() >= 4 || probe.opaque.size() < eos::model::Probe::kOpaqueMinSize)
          return false;
        probes[index] = {
            probe.owner.value(), probe.quarters_to_arrival(), probe.world(), probe.body()};
      }
      const auto result = activities.launch_probe(
          probes, account(player), player_id, static_cast<std::uint8_t>(action.subject),
          static_cast<std::uint8_t>(action.target), action.option);
      if (!result) return false;
      const auto &probe = probes[result.probe_index];
      state.probes.push_back({eos::model::ProbeId(
                                  static_cast<std::uint16_t>(result.probe_index)),
                              eos::model::PlayerId(player_id),
                              {probe.quarters_left, probe.world, probe.body}});
      putAccount(player, result.account);
      return true;
    }
    case LegalActionKind::kLoadMission: {
      if (!state.play.shuttles || action.subject >= state.vehicles.size() || action.module >= 40 ||
          !technologyAvailable(state, action.player, action.module))
        return false;
      std::array<activities::ShuttleMission, activities::kMissionCapacity> missions{};
      if (!missionsFromState(state, missions) ||
          missions[action.subject].launch_quarter <= state.quarter) return false;
      const auto before = missions[action.subject];
      const auto &definition = state.module_definitions[action.module];
      activities::LoadMissionCommand command;
      command.mission = action.subject;
      command.module = static_cast<std::uint8_t>(action.module);
      command.mass = definition.mass;
      command.player = player_id;
      command.cost = definition.purchase_price;
      const auto result = activities.load_mission(missions, account(player), command);
      if (!result) return false;
      auto &mission = missions[action.subject];
      // The service leaves continuation slots as free; the canonical record
      // uses $28 for each subsequent ton of the same load.
      for (std::size_t i = 0; i < mission.cargo_slots; ++i) {
        if (before.cargo[i] == constants::kFreeRecord &&
            mission.cargo[i] == constants::kFreeRecord && mission.cargo_owner[i] == player_id)
          mission.cargo[i] = 0x28; // unexplained: GAM-24
      }
      putMission(state.vehicles[action.subject], mission);
      putAccount(player, result.account);
      return true;
    }
    case LegalActionKind::kSetCharge: {
      if (action.subject < 9 || action.subject > 28 || action.amount_ticks == 0)
        return false;
      auto &charge = player.charges_1[action.subject - 9];
      const auto updated = activities.change_charge(charge, action.flag,
                                                     action.amount_ticks);
      if (updated.ticks() == charge.ticks()) return false;
      charge = updated;
      return true;
    }
    case LegalActionKind::kSetResearchGoal: {
      if (action.subject < 9 || action.subject > 28)
        return false; // unexplained: GAM-24
      auto &goal = player.flags_opaque[action.subject - 9];
      const auto before = goal;
      if (activities.set_research_goal(goal, action.option) !=
              activities::ActivityError::kNone ||
          goal == before) return false;
      return true;
    }
  }
  return false;
}

bool Game::runInitialSettlement() {
  phase_ = Phase::kSettlement;
  return runSettlement();
}

bool Game::runSettlement() {
  settlement::SettlementState settlement;
  settlement.quarter = state_.quarter;
  settlement.sponsors_enabled = state_.play.sponsors;
  for (std::size_t p = 0; p < 4; ++p) {
    const auto &source = state_.players[p];
    auto &target = settlement.players[p];
    target.account = account(source);
    target.last_quarter_cash = source.last_quarter_cash;
    target.tech_points = source.tech_points();
    target.mission_points = source.mission_points();
    target.player_type = eos::model::raw(source.type());
    target.empty = isEmptySlot(state_, p);
    target.research_goal = source.flags_opaque;
    target.charge = source.charges_1;
    target.use_percent = source.pad_1cc;
    for (std::size_t m = 0; m < 40; ++m) { // unexplained: GAM-24
      target.module_count[m] = source.module_count(m);
      if (!Player::has_commerce_tables(m))
        continue;
      target.research_count[m] = source.research_count(m);
      target.research_count_prev[m] = source.research_count_prev(m);
      target.enhancements[m] = source.enhancements(m);
      target.breakthroughs[m] = source.breakthroughs(m);
    }
  }
  StateRng rng(state_);
  settlement.growth_random = state_.play.growth_random;
  for (std::size_t t = 0; t < state_.technologies.size(); ++t) {
    auto &source = state_.technologies[t];
    // A save from before minor 1 has no growth factors (0 on the disk): draw them as New
    // Game does (op 55, setup.md R1 step 6), so the demand index does not collapse.
    if (source.growth_factor() == 0)
      source.set_growth_factor(settlement::drawGrowthFactor(
          source.byte_2e_opaque, settlement.growth_base, settlement.growth_random, rng));
    auto &target = settlement.technologies[t];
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
  for (const auto &station : state_.stations) {
    if (station.metadata.size() != constants::kStationMetadataSize || station.owner() >= 4)
      continue;
    settlement.stations.push_back(
        {station.owner(), station.station_class(), station.planet_byte()});
  }
  for (std::size_t m = 0; m < settlement.base_charge.size() && m < state_.module_definitions.size();
       ++m)
    settlement.base_charge[m] = state_.module_definitions[m].base_charge;
  const std::size_t priced =
      std::min(settlement.module_prices.size(), state_.module_definitions.size());
  for (std::size_t m = 0; m < priced; ++m) {
    const auto &definition = state_.module_definitions[m];
    settlement.module_prices[m] = {
        definition.purchase_price, definition.operating_cost, definition.operating_cost_copy};
  }
  for (std::size_t r = 0; r < settlement.shuttle_flags.size(); ++r)
    settlement.shuttle_flags[r] = shuttleFlag(state_.vehicle_definitions[r]);
  if (!settlement::SettlementService{}.settleQuarter(settlement, rng).ok()) {
    return false;
  }
  // Op 30 after op 60 (turn.md 4.1 step 2): r = rand(32); in an even quarter k = rand(5)
  // and, when kind-4 record r has its flag (+$0F) clear, the flag is set and news
  // `62 00 r (10+k) $64 $64` is queued: a shuttle type enters service (news.md 2.3 row 9).
  {
    const auto r = rng.next(32, "end-quarter:topic-record"); // unexplained: GAM-24
    if (settlement.quarter % 2 == 0) {
      const auto k = rng.next(5, "end-quarter:topic"); // unexplained: GAM-24
      auto &definition = state_.vehicle_definitions[r];
      if (shuttleFlag(definition) == 0) {
        definition.value_opaque = static_cast<std::uint16_t>(definition.value_opaque | 1U);
        (void)events::EventService::queue_news(
            settlement.news, events::kNewsShuttle, static_cast<std::uint8_t>(r),
            static_cast<std::uint8_t>(10 + k), events::kNewsRandomField,
            events::kNewsRandomField, rng);
      }
    }
  }
  state_.news.clear();
  for (std::size_t i = 0; i < settlement.news.size; ++i) {
    const auto &item = settlement.news.items[i];
    eos::model::NewsItem saved;
    saved.id = eos::model::NewsId(static_cast<std::uint16_t>(i));
    const auto bytes = item.bytes();
    saved.opaque.assign(bytes.begin(), bytes.end());
    state_.news.push_back(std::move(saved));
  }
  for (std::size_t m = 0; m < priced; ++m) {
    auto &definition = state_.module_definitions[m];
    definition.purchase_price = settlement.module_prices[m].cost;
    definition.operating_cost = settlement.module_prices[m].op_cost;
    definition.operating_cost_copy = settlement.module_prices[m].op_cost_last;
  }
  state_.quarter = settlement.quarter;
  for (std::size_t p = 0; p < 4; ++p) {
    auto &target = state_.players[p];
    const auto &source = settlement.players[p];
    putAccount(target, source.account);
    target.last_quarter_cash = source.last_quarter_cash;
    target.set_tech_points(source.tech_points);
    target.set_mission_points(source.mission_points);
    target.set_type(static_cast<eos::model::PlayerType>(source.player_type));
    target.flags_opaque = source.research_goal;
    target.pad_1cc = source.use_percent;
    for (std::size_t m = 0; m < 40; ++m) { // unexplained: GAM-24
      target.set_module_count(m, source.module_count[m]);
      if (!Player::has_commerce_tables(m))
        continue;
      target.set_research_count(m, source.research_count[m]);
      target.set_research_count_prev(m, source.research_count_prev[m]);
      target.set_enhancements(m, source.enhancements[m]);
      target.set_breakthroughs(m, source.breakthroughs[m]);
    }
  }
  state_.play.growth_random = settlement.growth_random;
  for (std::size_t t = 0; t < state_.technologies.size(); ++t) {
    const auto &source = settlement.technologies[t];
    auto &target = state_.technologies[t];
    target.value_a_opaque = source.value_now;
    target.value_b_opaque = source.value_prev;
    target.set_growth_factor(source.factor);
    target.const_64 = source.sponsor;
    target.level_letter_opaque = source.letter;
    target.pad_34 = source.progress;
    target.level_number_opaque = source.level_number;
  }
  // Settlement steps 1 and 2 ($E133, $E1B0; turn.md 4.3): $920C = 1, then +1 per
  // station of class >= $20 with bit 3 (TransBase), for every player.
  state_.play.station_permits.fill(static_cast<std::uint8_t>(constants::kBasePermits));
  for (const auto &station : state_.stations) {
    if (station.metadata.size() != constants::kStationMetadataSize || station.owner() >= 4)
      continue;
    const auto code = station.station_class();
    auto &permits = state_.play.station_permits[station.owner()];
    if (code >= constants::kModularClassFlag && (code & constants::kTransBaseClassBit) != 0 &&
        permits < 255)
      ++permits;
  }
  advanceCargoliners(state_);
  for (auto &probe : state_.probes) {
    if (probe.opaque.size() >= eos::model::Probe::kOpaqueMinSize &&
        probe.quarters_to_arrival() != 0)
      --probe.opaque[eos::model::Probe::kQuartersToArrivalOffset];
  }
  for (auto it = state_.vehicles.begin(); it != state_.vehicles.end();) {
    if (it->opaque.size() < eos::model::VehicleState::kOpaqueSize ||
        it->launch_quarter() > state_.quarter) {
      ++it;
      continue;
    }
    if (it->launch_quarter() == state_.quarter) {
      for (std::size_t i = 0; i < eos::model::VehicleState::kCargoSlots; ++i) {
        const auto module = it->cargo(i);
        const auto owner = it->cargo_owner(i);
        if (module < 40 && owner < 4) { // unexplained: GAM-24
          auto &player = state_.players[owner];
          const auto previous = player.ready_stock(module);
          if (previous != std::numeric_limits<std::uint16_t>::max()) {
            player.set_ready_stock(module, static_cast<std::uint16_t>(previous + 1));
          }
        }
      }
    }
    it = state_.vehicles.erase(it);
  }
  return true;
}

bool Game::acceptAction(const LegalAction &action) {
  if (phase_ != Phase::kPlayerTurn || action.player >= players_.size() ||
      players_[action.player].kind != PlayerKind::kHuman) return false;
  auto candidate = state_;
  if (!applyAction(candidate, action) ||
      eos::state::validate(candidate) != eos::state::StateError::kNone) return false;
  state_ = std::move(candidate);
  return true;
}

bool newStationLocationAllowed(std::size_t planet, std::size_t body) noexcept {
  return planet == constants::kNewStationPlanet && body == constants::kNewStationBody;
}

namespace {

constexpr std::size_t kSide = constants::kStationGridSide;

// The cells of the edge row or column in the direction (cell = row * 12 + column).
bool edgeCell(ShiftStation::Direction direction, std::size_t row, std::size_t column) {
  switch (direction) {
  case ShiftStation::Direction::kUp:
    return row == 0;
  case ShiftStation::Direction::kDown:
    return row == kSide - 1;
  case ShiftStation::Direction::kLeft:
    return column == 0;
  case ShiftStation::Direction::kRight:
    return column == kSide - 1;
  }
  return true;
}

} // namespace

bool stationCanShift(const eos::model::Station &station, ShiftStation::Direction direction) {
  if (station.metadata.size() != constants::kStationMetadataSize)
    return false;
  for (std::size_t cell = 0; cell < eos::model::Station::kCellCount; ++cell) {
    if (edgeCell(direction, cell / kSide, cell % kSide) &&
        station.module_cell(cell) != constants::kEmptyGridCell)
      return false;
  }
  return true;
}

bool Game::isPlayerTurn(std::size_t player) const noexcept {
  return phase_ == Phase::kPlayerTurn && player < players_.size() &&
      players_[player].kind == PlayerKind::kHuman;
}

std::optional<std::size_t> Game::nextFreeStationSlot(std::size_t player) const {
  constexpr auto kSlots = constants::kStationSlotsPerPlayer;
  std::array<bool, kSlots> used{};
  for (const auto &station : state_.stations) {
    const auto id = station.id.value();
    if (id / kSlots == player)
      used[id % kSlots] = true;
  }
  for (std::size_t slot = 0; slot < kSlots; ++slot) {
    if (!used[slot])
      return slot;
  }
  return std::nullopt;
}

std::size_t Game::newStationPermits(std::size_t player) const {
  return player < state_.play.station_permits.size() ? state_.play.station_permits[player] : 0;
}

bool Game::newStation(const NewStation &command) {
  if (!isPlayerTurn(command.player) || !newStationLocationAllowed(command.planet, command.body))
    return false;
  const auto slot = nextFreeStationSlot(command.player);
  if (!slot)
    return false;
  const auto &player = state_.players[command.player];
  // Slot 0 of the player is free of licence and tests (construction.md R1); the
  // later slots need no loans, 250.0 and a permit.
  if (*slot != 0 && player.loans().ticks() != 0)
    return false;
  construction::SelectionRequest request;
  request.slot = *slot;
  request.funds.cash = player.cash;
  request.permits =
      static_cast<std::uint8_t>(std::min<std::size_t>(newStationPermits(command.player), 255));
  request.occupied = false;
  const auto selected = construction::ConstructionService{}.select_station(request);
  if (!selected)
    return false;
  auto candidate = state_;
  candidate.players[command.player].cash = selected.cash;
  candidate.play.station_permits[command.player] = selected.permits;
  candidate.stations.push_back(makeStationRecord(
      command.player,
      *slot,
      static_cast<std::uint8_t>(command.planet),
      static_cast<std::uint8_t>(command.body),
      state_.quarter));
  if (eos::state::validate(candidate) != eos::state::StateError::kNone)
    return false;
  state_ = std::move(candidate);
  return true;
}

bool Game::shiftStation(const ShiftStation &command) {
  if (!isPlayerTurn(command.player) || command.station >= state_.stations.size())
    return false;
  auto &station = state_.stations[command.station];
  if (station.metadata.size() != constants::kStationMetadataSize ||
      station.owner() != command.player || !stationCanShift(station, command.direction))
    return false;
  using Direction = ShiftStation::Direction;
  int row_step = 0;
  int column_step = 0;
  switch (command.direction) {
  case Direction::kUp:
    row_step = -1;
    break;
  case Direction::kDown:
    row_step = 1;
    break;
  case Direction::kLeft:
    column_step = -1;
    break;
  case Direction::kRight:
    column_step = 1;
    break;
  }
  const int side = static_cast<int>(kSide);
  const int delta = row_step * side + column_step;
  const auto modules = station.metadata;
  for (int cell = 0; cell < static_cast<int>(eos::model::Station::kCellCount); ++cell) {
    const int row = (cell / side + row_step + side) % side;
    const int column = (cell % side + column_step + side) % side;
    const auto to = static_cast<std::size_t>(row * side + column);
    // The edge in the direction is empty, so the wrap only moves empty cells.
    auto module = modules[eos::model::Station::kModuleCellBase + cell];
    if (module > constants::kEmptyGridCell)
      module = static_cast<std::uint8_t>(module + delta); // pointer to the anchor cell
    station.module_cell(to) = module;
    station.state_cell(to) = modules[eos::model::Station::kStateCellBase + cell];
  }
  return true;
}

bool Game::advertise(const Advertise &command) {
  if (!state_.play.ads || !isPlayerTurn(command.player) || command.kind >= constants::kAdKinds ||
      command.activity >= state_.technologies.size())
    return false;
  const auto strength = static_cast<std::uint32_t>(command.kind + 1);
  const auto price =
      eos::model::Megacredits::from_ticks_unchecked(strength * constants::kAdPriceStepTicks);
  const auto remaining = state_.players[command.player].cash.checked_subtract(price);
  if (!remaining)
    return false;
  state_.players[command.player].cash = remaining.value;
  auto &bytes = state_.technologies[command.activity].level_number_opaque;
  for (std::size_t q = 0; q < bytes.size(); ++q) {
    const unsigned value = bytes[q];
    if (q == command.player)
      bytes[q] =
          static_cast<std::uint8_t>(std::min<unsigned>(value + strength, constants::kAdByteCap));
    else
      bytes[q] = static_cast<std::uint8_t>(value > strength ? value - strength : 0);
  }
  return true;
}

namespace {

using eos::model::Station;

constexpr std::uint8_t kCargoliner = 7;
constexpr std::uint8_t kExplorer = 0x0F;
constexpr std::uint8_t kClass2 = 0x20;
constexpr std::uint8_t kDryDock = 9;
constexpr std::uint8_t kFuelDepot = 0x13;
constexpr std::uint8_t kPropulsionUnit = 38;
constexpr std::size_t kWorlds = 9;
constexpr std::size_t kBodySlots = 14;

constexpr const char *kNotYourTurn = "Not your turn";
constexpr const char *kNoStation =
    "Couldn't find that station in orbit"; // observed (screens.tsv 49)
constexpr const char *kAllBuilt = "stations all built in this orbit"; // construction.md section 4
constexpr const char *kNotOffered = "Not offered for this station"; // port text
constexpr const char *kCargoFixed = "Cargo delivered: the class is fixed"; // port text
constexpr const char *kNeedsLiner = "Needs a Propulsion Unit and a completed Dry Dock"; // port text
constexpr const char *kNeedsDock = "Needs a completed Dry Dock"; // port text
constexpr const char *kInFlight = "Cargoliner in flight"; // port text
constexpr const char *kNoStock = "No ready stock"; // port text
constexpr const char *kNoPlace = "No such place"; // port text
constexpr const char *kAlreadyThere = "Already there"; // port text
constexpr const char *kNeedsAdvanced = "Planet is for an advanced station with nothing delivered";
constexpr const char *kNotLiner = "Not a Cargoliner or Explorer at rest"; // port text
constexpr const char *kTrapped =
    "Trapped in Gravity Well"; // $E55B list 2 items 24-25 (oplists.tsv)

CommandCheck refuse(std::string reason) {
  return {false, std::move(reason)};
}

bool isAdvancedClass(std::uint8_t code) {
  return code >= 8 && code < 0x20 && code != kCargoliner;
}

bool stationOf(const GameState &state, std::size_t player, std::size_t index) {
  return index < state.stations.size() &&
      state.stations[index].metadata.size() == constants::kStationMetadataSize &&
      state.stations[index].owner() == player;
}

std::uint16_t counterTotal(const Station &station) {
  std::uint16_t total = 0;
  for (std::size_t k = 0; k < Station::kCounterCount; ++k)
    total = static_cast<std::uint16_t>(total + station.counter(k));
  return total;
}

bool hasDelivered(const Station &station) {
  return station.complete() || counterTotal(station) > 0;
}

bool ownsCompletedDryDock(const GameState &state, std::size_t player) {
  for (const auto &station : state.stations) {
    if (station.metadata.size() == constants::kStationMetadataSize && station.owner() == player &&
        station.station_class() == kDryDock && station.complete())
      return true;
  }
  return false;
}

// $921E: the Propulsion Units on the grid that are not Inactive (anchor cells only).
std::size_t activePropulsionUnits(const Station &station) {
  std::size_t count = 0;
  for (std::size_t cell = 0; cell < Station::kCellCount; ++cell) {
    if (station.module_cell(cell) == kPropulsionUnit && (station.state_cell(cell) >> 4U) != 2)
      ++count;
  }
  return count;
}

bool linerAllowed(const GameState &state, std::size_t player, const Station &station) {
  return activePropulsionUnits(station) != 0 && ownsCompletedDryDock(state, player);
}

// $AE16[item] (stations-advanced.md S2): the body a class starts in; classes 7, 0x20+ and
// the classes with no row leave the place alone.
std::optional<std::uint8_t> classBody(std::uint8_t code) {
  switch (code) {
  case 0:
  case 8:
  case 9:
  case 0x0F:
    return 0;
  case 0x0C:
  case 0x0D:
  case 0x0E:
    return 1;
  case 0x0B:
    return 2;
  case 0x0A:
  case 0x13:
  case 0x14:
    return 3;
  default:
    return std::nullopt;
  }
}

bool isClassEntry(std::uint8_t code) {
  return code == 0 || code == kClass2 || code == 0x21 || code == 0x22 || code == 0x24 ||
      code == 0x28 || code == 0x30 || code == kCargoliner || (code >= 8 && code <= 0x0F) ||
      code == 0x13 || code == 0x14;
}

bool atPlace(const Station &station, std::uint8_t planet, std::uint8_t body) {
  return station.planet_byte() == planet && station.body() == body;
}

void setPlace(Station &station, std::uint8_t planet, std::uint8_t body) {
  station.planet = static_cast<eos::model::PlanetId>(planet);
  station.set_planet_byte(planet);
  station.metadata[Station::kLocationOffset] = body;
}

bool placeExists(const GameState &state, std::size_t planet, std::size_t body) {
  return planet < kWorlds && planet < state.planets.size() && body < kBodySlots &&
      !queries::bodyName(state.planets[planet], body).empty();
}

// $E056[world] (stations-advanced.md S7): 5 10 10 5 15 15 10 10 5; 2 from any body but 0.
std::uint8_t fuelCostAt(const Station &station) {
  static constexpr std::array<std::uint8_t, kWorlds> kCost{5, 10, 10, 5, 15, 15, 10, 10, 5};
  if (station.body() != 0)
    return 2;
  return station.planet_byte() < kWorlds ? kCost[station.planet_byte()] : kCost[0];
}

// $B059: |orbit(dest) - orbit(origin)|, 1 instead of 0 when the bodies differ.
std::uint8_t flightQuarters(
    const GameState &state,
    const Station &station,
    std::size_t planet,
    std::size_t body) {
  const int from = state.planets[station.planet_byte()].index_opaque;
  const int to = state.planets[planet].index_opaque;
  int quarters = from > to ? from - to : to - from;
  if (quarters == 0 && body != station.body())
    quarters = 1;
  return static_cast<std::uint8_t>(quarters);
}

struct DeliveryPlan {
  CommandCheck check;
  std::size_t target{};
};

// The delivery target (construction.md R7, stations-advanced.md R5): among the player's
// stations at the place of `station`, the station itself first and then slot order, one
// whose class takes the module, is not complete and whose counter has room.
DeliveryPlan planDelivery(const GameState &state, bool turn, const Deliver &command) {
  DeliveryPlan plan;
  if (!turn) {
    plan.check = refuse(kNotYourTurn);
    return plan;
  }
  if (!stationOf(state, command.player, command.station) || command.module >= 40) {
    plan.check = refuse(kNoStation);
    return plan;
  }
  const auto &named = state.stations[command.station];
  const auto module = static_cast<std::uint8_t>(command.module);
  const auto cap = state.module_definitions[module].cargo_needed;
  const auto k = construction::delivery_counter(module);
  std::vector<std::size_t> order{command.station};
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    if (i != command.station)
      order.push_back(i);
  }
  bool accepting = false;
  std::optional<std::size_t> open;
  for (const auto i : order) {
    const auto &candidate = state.stations[i];
    if (candidate.metadata.size() != constants::kStationMetadataSize ||
        candidate.owner() != command.player ||
        !atPlace(candidate, named.planet_byte(), named.body()) ||
        !construction::class_accepts_module(candidate.station_class(), module))
      continue;
    accepting = true;
    if (!candidate.complete() && candidate.counter(k) < cap) {
      open = i;
      break;
    }
  }
  if (!accepting) {
    plan.check = refuse(
        isAdvancedClass(named.station_class())
            ? "Bad Cargo for " + queries::stationClassName(named.station_class())
            : std::string(kNoStation));
    return plan;
  }
  if (!open) {
    plan.check = refuse(kAllBuilt);
    return plan;
  }
  const auto &player = state.players[command.player];
  const auto price = state.module_definitions[module].purchase_price;
  if (command.fromReadyStock) {
    if (player.ready_stock(module) == 0)
      plan.check = refuse(kNoStock);
  } else if (!player.cash.checked_subtract(price)) {
    plan.check = refuse("To buy, you need " + price.format() + " COH " + player.cash.format());
  }
  plan.target = *open;
  return plan;
}

} // namespace

CommandCheck Game::checkChooseClass(const ChooseClass &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &station = state_.stations[command.station];
  const auto current = station.station_class();
  const auto code = command.classCode;
  if (!isClassEntry(code))
    return refuse(kNotOffered);
  if (code == current)
    return {};
  const bool modular = current >= constants::kModularClassFlag;
  const bool liner = current == kCargoliner;
  if (liner && station.arrival() != 0)
    return refuse(kInFlight);
  if (code == kCargoliner) {
    if (!modular && !liner)
      return refuse(kNotOffered);
    return linerAllowed(state_, command.player, station) ? CommandCheck{} : refuse(kNeedsLiner);
  }
  if (code >= constants::kModularClassFlag) {
    if (liner)
      return code == kClass2 ? CommandCheck{} : refuse(kNotOffered);
    if (!modular)
      return refuse(kNotOffered);
    if (code == kClass2 || (current & code) == code)
      return {};
    return refuse(kNotOffered);
  }
  // Free Form and the ten advanced classes: only from Free Form, or from an advanced class
  // with nothing delivered (R2).
  if (current != 0 && !isAdvancedClass(current))
    return refuse(kNotOffered);
  if (hasDelivered(station))
    return refuse(kCargoFixed);
  if (code == kExplorer && !ownsCompletedDryDock(state_, command.player))
    return refuse(kNeedsDock);
  return {};
}

bool Game::chooseClass(const ChooseClass &command) {
  if (!checkChooseClass(command).allowed)
    return false;
  auto candidate = state_;
  auto &station = candidate.stations[command.station];
  if (command.classCode == station.station_class())
    return true;
  station.set_station_class(command.classCode);
  const auto body = command.classCode < constants::kModularClassFlag ? classBody(command.classCode)
                                                                     : std::nullopt;
  if (body)
    setPlace(station, constants::kNewStationPlanet, *body);
  if (eos::state::validate(candidate) != eos::state::StateError::kNone)
    return false;
  state_ = std::move(candidate);
  return true;
}

CommandCheck Game::checkDeliver(const Deliver &command) const {
  return planDelivery(state_, isPlayerTurn(command.player), command).check;
}

// The refusal texts are op 48's: "Did not " + verb ($6E: 2 activate, 3 deactivate) and the
// lines of table $DE5A for the reason $6D (construction.md section 4: 3 "Need to place
// Command and Logistic Mods", 6-8 "You need more Life/GGym/Pwr modules to activate it",
// 9-11 "You need Life/GGym/Pwr modules in the station"; strings.tsv d1 0A 0E C9).
CommandCheck Game::checkChangeUse(const LegalAction &action) const {
  if (action.kind != LegalActionKind::kChangeModuleUse)
    return refuse("Not a use change"); // port text
  if (!isPlayerTurn(action.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, action.player, action.subject))
    return refuse(kNoStation);
  construction::Station station;
  if (!stationFromState(state_, state_.stations[action.subject], station) ||
      action.target >= station.cells.size() || !station.cells[action.target].placed)
    return refuse("No module there"); // port text
  const auto anchor = station.cells[action.target].placed->anchor_index;
  if (!construction::use_allowed(station.anchors[anchor].definition_id, action.use))
    return refuse("This module has no such use"); // port text
  const bool activate = action.use != construction::UseState::kInactive;
  const std::string verb = activate ? "Did not activate.. " : "Did not deactivate.. ";
  const auto result =
      construction::ConstructionService{}.set_use_state(station, {anchor, action.use, action.flag});
  switch (result.error) {
  case construction::ConstructionError::kNone:
    return {};
  case construction::ConstructionError::kInactiveSupport:
    return refuse(verb + "Need to place Command and Logistic Mods");
  case construction::ConstructionError::kInsufficientSupply: {
    const char *field = result.field == construction::SupportField::kPower ? "Pwr"
        : result.field == construction::SupportField::kGalleyGym           ? "GGym"
                                                                           : "Life";
    return refuse(
        verb +
        (activate ? std::string("You need more ") + field + " modules to activate it"
                  : std::string("You need ") + field + " modules in the station"));
  }
  default:
    return refuse(verb.substr(0, verb.size() - 1));
  }
}

bool Game::deliver(const Deliver &command) {
  const auto plan = planDelivery(state_, isPlayerTurn(command.player), command);
  if (!plan.check.allowed)
    return false;
  auto candidate = state_;
  auto &saved = candidate.stations[plan.target];
  construction::Station station;
  if (!stationFromState(candidate, saved, station))
    return false;
  auto &player = candidate.players[command.player];
  const auto module = static_cast<std::uint8_t>(command.module);
  const auto &definition = candidate.module_definitions[module];
  const auto result = construction::ConstructionService{}.deliver(
      station,
      {player.cash, player.ready_stock(module)},
      {module, definition.cargo_needed, definition.purchase_price, command.fromReadyStock});
  if (!result)
    return false;
  player.cash = result.cash;
  player.set_ready_stock(module, result.ready_stock);
  for (std::size_t k = 0; k < Station::kCounterCount; ++k)
    saved.set_counter(k, station.counters[k]);
  saved.set_complete(station.complete);
  if (eos::state::validate(candidate) != eos::state::StateError::kNone)
    return false;
  state_ = std::move(candidate);
  return true;
}

CommandCheck Game::checkMoveStation(const MoveStation &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &station = state_.stations[command.station];
  if (!isAdvancedClass(station.station_class()))
    return refuse(kNeedsAdvanced);
  if (hasDelivered(station))
    return refuse("Cargo delivered: the place is fixed"); // port text
  const std::size_t planet =
      command.planet == MoveStation::kSamePlanet ? station.planet_byte() : command.planet;
  if (!placeExists(state_, planet, command.location))
    return refuse(kNoPlace);
  if (atPlace(station, static_cast<std::uint8_t>(planet), command.location))
    return refuse(kAlreadyThere);
  return {};
}

bool Game::moveStation(const MoveStation &command) {
  if (!checkMoveStation(command).allowed)
    return false;
  auto candidate = state_;
  auto &station = candidate.stations[command.station];
  const auto planet =
      command.planet == MoveStation::kSamePlanet ? station.planet_byte() : command.planet;
  setPlace(station, planet, command.location);
  if (eos::state::validate(candidate) != eos::state::StateError::kNone)
    return false;
  state_ = std::move(candidate);
  return true;
}

CommandCheck Game::checkRenameStation(const RenameStation &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  if (command.name.empty() || command.name.find_first_not_of(' ') == std::string::npos)
    return refuse("The name is empty"); // port text
  if (command.name.size() > Station::kNameMax)
    return refuse("The name is longer than 9 characters"); // port text
  for (const char c : command.name) {
    if (c < ' ' || c > '~')
      return refuse("The name has a character that cannot be shown"); // port text
  }
  return {};
}

bool Game::renameStation(const RenameStation &command) {
  if (!checkRenameStation(command).allowed)
    return false;
  auto candidate = state_;
  candidate.stations[command.station].set_name(command.name);
  if (eos::state::validate(candidate) != eos::state::StateError::kNone)
    return false;
  state_ = std::move(candidate);
  return true;
}

std::optional<std::uint8_t> Game::launchFuelCost(std::size_t station) const {
  if (station >= state_.stations.size() ||
      state_.stations[station].metadata.size() != constants::kStationMetadataSize ||
      state_.stations[station].station_class() != kCargoliner)
    return std::nullopt;
  return fuelCostAt(state_.stations[station]);
}

std::optional<std::uint8_t>
Game::launchQuarters(std::size_t station, std::size_t planet, std::size_t body) const {
  if (station >= state_.stations.size() ||
      state_.stations[station].metadata.size() != constants::kStationMetadataSize ||
      !placeExists(state_, planet, body))
    return std::nullopt;
  const auto &record = state_.stations[station];
  const auto code = record.station_class();
  const bool explorer = code == kExplorer && record.complete();
  if (code != kCargoliner && !explorer)
    return std::nullopt;
  const auto quarters = flightQuarters(state_, record, planet, body);
  return explorer && quarters != 1 ? static_cast<std::uint8_t>(quarters / 2) : quarters;
}

CommandCheck Game::checkLaunchCargoliner(const LaunchCargoliner &command) const {
  if (!isPlayerTurn(command.player))
    return refuse(kNotYourTurn);
  if (!stationOf(state_, command.player, command.station))
    return refuse(kNoStation);
  const auto &station = state_.stations[command.station];
  const auto code = station.station_class();
  const bool explorer = code == kExplorer && station.complete();
  if (code != kCargoliner && !explorer)
    return refuse(kNotLiner);
  if (station.arrival() != 0)
    return refuse(kInFlight);
  if (!placeExists(state_, command.planet, command.body))
    return refuse(kNoPlace);
  if (!explorer && station.fuel() < fuelCostAt(station))
    return refuse(kTrapped);
  return {};
}

bool Game::launchCargoliner(const LaunchCargoliner &command) {
  if (!checkLaunchCargoliner(command).allowed)
    return false;
  auto candidate = state_;
  auto &station = candidate.stations[command.station];
  auto quarters = flightQuarters(candidate, station, command.planet, command.body);
  if (station.station_class() == kCargoliner) {
    station.set_fuel(static_cast<std::uint8_t>(station.fuel() - fuelCostAt(station)));
  } else if (quarters != 1) {
    quarters = static_cast<std::uint8_t>(quarters / 2); // halved, rounded down, unless 1
  }
  setPlace(
      station, static_cast<std::uint8_t>(command.planet), static_cast<std::uint8_t>(command.body));
  station.set_arrival(quarters);
  if (eos::state::validate(candidate) != eos::state::StateError::kNone)
    return false;
  state_ = std::move(candidate);
  return true;
}

void advanceCargoliners(GameState &state) {
  for (auto &station : state.stations) {
    if (station.metadata.size() != constants::kStationMetadataSize || station.owner() >= 4)
      continue;
    const auto code = station.station_class();
    if (code < 1 || code > 0x1F || (code & 7) != 7)
      continue;
    if (station.arrival() != 0)
      station.set_arrival(static_cast<std::uint8_t>(station.arrival() - 1));
    if (code != kCargoliner)
      continue;
    bool refuel = station.planet_byte() == constants::kNewStationPlanet &&
        station.body() == constants::kNewStationBody;
    for (const auto &depot : state.stations) {
      if (depot.metadata.size() == constants::kStationMetadataSize &&
          depot.owner() == station.owner() && depot.station_class() == kFuelDepot &&
          depot.complete() && atPlace(depot, station.planet_byte(), station.body()))
        refuel = true;
    }
    if (refuel)
      station.set_fuel(constants::kStationFuelMax);
  }
}

bool Game::nextQuarter() {
  if (phase_ != Phase::kPlayerTurn || state_.quarter == 255) return false;
  Game candidate = *this;
  candidate.phase_ = Phase::kComputerTurn;
  StateRng rng(candidate.state_);
  opponents::OpponentPolicy policy;
  for (std::size_t p = 0; p < 4; ++p) {
    if (candidate.players_[p].kind != PlayerKind::kComputer)
      continue; // empty slots too
    const auto chosen = policy.choose_action(0, rng);
    LegalAction action;
    action.player = p;
    if (chosen.kind == opponents::ActionKind::kPlaceModule) {
      action.kind = LegalActionKind::kPlaceModule;
      action.subject = p;
      action.module = 0;
    } else {
      action.kind = LegalActionKind::kLoadMission;
      action.subject = 0;
      action.module = 0;
    }
    auto trial = candidate.state_;
    if (candidate.applyAction(trial, action)) candidate.state_ = std::move(trial);
  }
  candidate.phase_ = Phase::kSettlement;
  if (!candidate.runSettlement())
    return false;
  std::array<scoring::Score, 4> scores{};
  std::uint32_t best = 0;
  for (std::size_t p = 0; p < 4; ++p) {
    if (candidate.players_[p].kind == PlayerKind::kEmpty)
      continue; // score stays 0
    scores[p] = {
        candidate.state_.players[p].tech_points(), candidate.state_.players[p].mission_points()};
    best = std::max(best, scores[p].total());
  }
  const auto &mission = candidate.state_.mission;
  const scoring::MissionGoal goal{mission.goal_a(), mission.goal_b(), mission.quarter_limit};
  scoring::ScoringService scoring;
  auto winner = scoring.find_winner(scores, goal);
  if (best == 0) winner.bits = 0;
  for (std::size_t p = 0; p < 4; ++p) {
    if (candidate.players_[p].kind == PlayerKind::kEmpty)
      winner.bits = static_cast<decltype(winner.bits)>(winner.bits & ~(1U << p));
  }
  candidate.state_.play.winners = winner.bits;
  candidate.state_.score = static_cast<std::int32_t>(best);
  const auto result = scoring.mission_end(
      static_cast<std::uint8_t>(candidate.state_.quarter - 1), goal, winner);
  candidate.state_.play.ended = result != scoring::MissionEnd::kContinue;
  candidate.phase_ = candidate.state_.play.ended ? Phase::kMissionEnd
                                                 : Phase::kPlayerTurn;
  if (eos::state::validate(candidate.state_) != eos::state::StateError::kNone)
    return false;
  *this = std::move(candidate);
  return true;
}

}  // namespace eos::game
