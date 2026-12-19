#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <utility>

#include "activities/Activities.hpp"
#include "opponents/Opponents.hpp"
#include "scoring/Scoring.hpp"
#include "settlement/Settlement.hpp"

namespace eos::game {
namespace {

using eos::model::Megacredits;
using eos::model::Player;
using eos::state::GameState;
constexpr std::size_t kSavings = 0;
constexpr std::size_t kLoans = 4;
constexpr std::size_t kTechPoints = 8;
constexpr std::size_t kMissionPoints = 10;
constexpr std::size_t kType = 12;
constexpr std::size_t kCounts = 14;
constexpr std::size_t kReady = 174;
constexpr std::size_t kResearch = 236;

std::uint16_t read16(const Player &p, std::size_t offset) {
  return static_cast<std::uint16_t>((p.pad_1a[offset] << 8U) |
                                    p.pad_1a[offset + 1]);
}

void write16(Player &p, std::size_t offset, std::uint16_t value) {
  p.pad_1a[offset] = static_cast<std::uint8_t>(value >> 8U);
  p.pad_1a[offset + 1] = static_cast<std::uint8_t>(value);
}

std::uint32_t read32(const Player &p, std::size_t offset) {
  return (static_cast<std::uint32_t>(p.pad_1a[offset]) << 24U) |
         (static_cast<std::uint32_t>(p.pad_1a[offset + 1]) << 16U) |
         (static_cast<std::uint32_t>(p.pad_1a[offset + 2]) << 8U) |
         p.pad_1a[offset + 3];
}

void write32(Player &p, std::size_t offset, std::uint32_t value) {
  p.pad_1a[offset] = static_cast<std::uint8_t>(value >> 24U);
  p.pad_1a[offset + 1] = static_cast<std::uint8_t>(value >> 16U);
  p.pad_1a[offset + 2] = static_cast<std::uint8_t>(value >> 8U);
  p.pad_1a[offset + 3] = static_cast<std::uint8_t>(value);
}

finance::BankAccount account(const Player &p) {
  return {p.cash, Megacredits::from_ticks_unchecked(read32(p, kSavings)),
          Megacredits::from_ticks_unchecked(read32(p, kLoans))};
}

void putAccount(Player &p, const finance::BankAccount &value) {
  p.cash = value.cash;
  write32(p, kSavings, value.savings.ticks());
  write32(p, kLoans, value.loans.ticks());
}

class StateRng final : public settlement::RuleRng {
 public:
  explicit StateRng(GameState &state) : state_(state) {}
  std::uint32_t next(std::uint32_t bound, const char *) override {
    if (bound == 0) return 0;
    auto bytes = state_.random.state();
    std::uint64_t value = UINT64_C(0xcbf29ce484222325);
    for (const auto byte : bytes) {
      value = (value ^ byte) * UINT64_C(0x100000001b3);
    }
    value ^= value << 13U;
    value ^= value >> 7U;
    value ^= value << 17U;
    const auto result = static_cast<std::uint32_t>(value % bound);
    for (auto &byte : bytes) {
      value ^= value << 13U;
      value ^= value >> 7U;
      value ^= value << 17U;
      byte = static_cast<std::uint8_t>(value);
    }
    state_.random.restore(bytes);
    return result;
  }

 private:
  GameState &state_;
};

construction::ModulePlan planFor(const GameState &state, std::size_t id) {
  const auto &definition = state.module_definitions[id];
  construction::ModulePlan plan;
  plan.id = static_cast<std::uint8_t>(id);
  if (id == 0) plan.role = construction::ModuleRole::kCommand;
  else if (id == 1) plan.role = construction::ModuleRole::kLogistics;
  else if ((id >= 2 && id <= 6) || id == 38)
    plan.role = construction::ModuleRole::kSupport;
  else if (id >= 9 && id <= 26)
    plan.role = construction::ModuleRole::kCommerce;
  else if (id >= 29 && id <= 32)
    plan.role = construction::ModuleRole::kCargo;
  if (id == 29) plan.cargo_kind = construction::CargoKind::kSettlementLife;
  if (id == 30) plan.cargo_kind = construction::CargoKind::kSettlementPower;
  if (id == 31) plan.cargo_kind = construction::CargoKind::kOre;
  if (id == 32) plan.cargo_kind = construction::CargoKind::kMassDriver;
  if (id >= 10 && id <= 14) { plan.class_group = 1; plan.class_mask = 1; }
  if (id >= 15 && id <= 16) { plan.class_group = 2; plan.class_mask = 2; }
  if (id >= 17 && id <= 21) { plan.class_group = 3; plan.class_mask = 4; }
  if (id >= 22 && id <= 23) { plan.class_group = 4; plan.class_mask = 8; }
  if (id >= 24 && id <= 26) { plan.class_group = 5; plan.class_mask = 16; }
  plan.life = definition.life;
  plan.galley_gym = definition.galley_gym;
  plan.power = definition.power;
  plan.crew = definition.crew;
  plan.cargo_needed = definition.cargo_needed;
  plan.core_connection_bytes = definition.opaque_2c;
  plan.core_cells = {{0, 1, 4, 5}};
  plan.definition_tail_opaque = definition.opaque_2c;
  plan.tiles_opaque = definition.tiles_opaque;
  plan.price = definition.purchase_price;
  return plan;
}

// Recreate each footprint with the construction service itself, so its
// rotation and connection interpretation is shared by new and saved grids.
bool stationFromState(const GameState &state, const eos::model::Station &saved,
                      construction::Station &station) {
  if (saved.metadata.size() != 0x140 || saved.metadata[0x0d] >= 4 ||
      saved.metadata[0x0f] != saved.planet.value()) return false;
  station.station_class = saved.metadata[0x0a];
  station.complete = saved.metadata[0x0b] != 0;
  station.ore = saved.metadata[0x0f];
  construction::ConstructionService service;
  for (std::size_t cell = 0; cell < 144; ++cell) {
    const auto id = saved.metadata[0x20 + cell];
    if (id >= state.module_definitions.size()) continue;
    const auto status = saved.metadata[0xb0 + cell];
    if ((status & 0x0f) > 3 || (status >> 4U) > 2) return false;
    auto plan = planFor(state, id);
    plan.price = Megacredits::from_ticks_unchecked(0);
    construction::Station footprint;
    construction::PlaceModuleCommand command;
    command.row = cell / 12;
    command.column = cell % 12;
    command.rotation = static_cast<construction::Rotation>(status & 0x0f);
    command.plan = plan;
    const auto result = service.place(
        footprint, {Megacredits::from_ticks_unchecked(0), 0}, command);
    if (!result || footprint.anchors.size() != 1) return false;
    auto anchor = footprint.anchors[0];
    anchor.use = static_cast<construction::UseState>(status >> 4U);
    const auto index = station.anchors.size();
    station.anchors.push_back(anchor);
    for (std::size_t j = 0; j < 144; ++j) {
      if (!footprint.cells[j].placed) continue;
      if (station.cells[j].placed) return false;
      station.cells[j] = footprint.cells[j];
      station.cells[j].placed->anchor_index = index;
      station.cells[j].station_byte = saved.metadata[0x20 + j];
      station.cells[j].state_byte = saved.metadata[0xb0 + j];
    }
  }
  for (std::size_t cell = 0; cell < 144; ++cell) {
    if ((saved.metadata[0x20 + cell] != 0x64) !=
        static_cast<bool>(station.cells[cell].placed)) return false;
  }
  return true;
}

void stationToState(const construction::Station &station,
                    eos::model::Station &saved) {
  for (std::size_t i = 0; i < 144; ++i) {
    saved.metadata[0x20 + i] = station.cells[i].station_byte;
    saved.metadata[0xb0 + i] = station.cells[i].state_byte;
  }
  std::array<unsigned, 40> count{};
  for (const auto &anchor : station.anchors) {
    if (anchor.use != construction::UseState::kInactive) {
      ++count[anchor.definition_id];
    }
  }
  if (!station.anchors.empty() &&
      (saved.metadata[0x0a] < 7 || saved.metadata[0x0a] >= 0x20)) {
    unsigned groups[5]{};
    for (unsigned i = 10; i <= 14; ++i) groups[0] += count[i];
    for (unsigned i = 15; i <= 16; ++i) groups[1] += count[i];
    for (unsigned i = 17; i <= 21; ++i) groups[2] += count[i];
    groups[3] = 3 * count[22] + count[23];
    for (unsigned i = 24; i <= 26; ++i) groups[4] += count[i];
    std::uint8_t type = 0x20;
    for (unsigned i = 0; i < 5; ++i) {
      if (groups[i] >= 7) type = static_cast<std::uint8_t>(type | (1U << i));
    }
    saved.metadata[0x0a] = type;
  }
}

bool updateCounts(GameState &state) {
  std::array<std::array<std::uint16_t, 40>, 4> counts{}, research{};
  for (const auto &saved : state.stations) {
    construction::Station station;
    if (!stationFromState(state, saved, station)) return false;
    const auto owner = saved.metadata[0x0d];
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
    for (std::size_t m = 0; m < 40; ++m) {
      write16(state.players[p], kCounts + 2 * m, counts[p][m]);
      write16(state.players[p], kResearch + 2 * m, research[p][m]);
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
    if (type >= state.vehicle_definitions.size() || vehicle.opaque.size() < 20 ||
        vehicle.opaque[0] != type || vehicle.owner.value() > 8) return false;
    const auto slots = state.vehicle_definitions[type].value_opaque >> 8U;
    if (slots != 2 && slots != 4) return false;
    auto &mission = out[i];
    mission.occupied = true;
    mission.shuttle_type = type;
    mission.flight_number = vehicle.opaque[1];
    mission.launch_quarter = vehicle.opaque[2];
    mission.owner = vehicle.owner.value();
    mission.cargo_slots = slots;
    std::copy_n(vehicle.opaque.begin() + 4, 8, mission.cargo.begin());
    std::copy_n(vehicle.opaque.begin() + 12, 8, mission.cargo_owner.begin());
  }
  return true;
}

void putMission(eos::model::VehicleState &vehicle,
                const activities::ShuttleMission &mission) {
  std::copy(mission.cargo.begin(), mission.cargo.end(),
            vehicle.opaque.begin() + 4);
  std::copy(mission.cargo_owner.begin(), mission.cargo_owner.end(),
            vehicle.opaque.begin() + 12);
}

bool technologyAvailable(const GameState &state, std::size_t player,
                         std::size_t module) {
  const auto &definition = state.module_definitions[module];
  if (definition.prerequisite_technology == 0xff) return true;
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
      command.loan_limit = finances.loan_limit({player.cash, player.value_18});
      const auto result = finances.apply(account(player), command);
      if (!result) return false;
      putAccount(player, result.account);
      return true;
    }
    case LegalActionKind::kTradeCash: {
      if (action.subject >= state.players.size() || action.subject == action.player ||
          action.amount_ticks == 0) return false;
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
          action.module >= 40) return false;
      auto &recipient = state.players[action.subject];
      const auto offset = kReady + 2 * action.module;
      const auto result = gifts.give_module(read16(player, offset),
                                             read16(recipient, offset));
      if (!result) return false;
      write16(player, offset, result.donor_stock);
      write16(recipient, offset, result.recipient_stock);
      return true;
    }
    case LegalActionKind::kTradeTechnology: {
      if (action.subject >= state.players.size() || action.subject == action.player ||
          action.module >= state.technologies.size()) return false;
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
      if (saved.metadata.size() != 0x140 || saved.metadata[0x0d] != player_id)
        return false;
      construction::Station station;
      if (!stationFromState(state, saved, station)) return false;
      construction::ConstructionService service;
      if (action.kind == LegalActionKind::kPlaceModule) {
        if (action.module >= 40 || static_cast<unsigned>(action.rotation) > 3 ||
            !technologyAvailable(state, action.player, action.module)) return false;
        const auto offset = kReady + 2 * action.module;
        construction::PlaceModuleCommand command;
        command.row = action.row;
        command.column = action.column;
        command.rotation = action.rotation;
        command.plan = planFor(state, action.module);
        command.use_ready_stock = action.flag;
        const auto result = service.place(station, {player.cash, read16(player, offset)},
                                          command);
        if (!result) return false;
        player.cash = result.cash;
        write16(player, offset, result.ready_stock);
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
            probe.owner.value() >= 4 || probe.opaque.size() < 3) return false;
        probes[index] = {probe.owner.value(), probe.opaque[0], probe.opaque[1],
                         probe.opaque[2]};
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
      if (action.subject >= state.vehicles.size() || action.module >= 40 ||
          !technologyAvailable(state, action.player, action.module)) return false;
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
        if (before.cargo[i] == 0x64 && mission.cargo[i] == 0x64 &&
            mission.cargo_owner[i] == player_id) mission.cargo[i] = 0x28;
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
      if (action.subject < 9 || action.subject > 28) return false;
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

void Game::runInitialSettlement() {
  phase_ = Phase::kSettlement;
  runSettlement();
}

void Game::runSettlement() {
  settlement::SettlementState settlement;
  settlement.quarter = state_.quarter;
  for (std::size_t p = 0; p < 4; ++p) {
    const auto &source = state_.players[p];
    auto &target = settlement.players[p];
    target.account = account(source);
    target.last_quarter_cash = source.value_18;
    target.tech_points = read16(source, kTechPoints);
    target.mission_points = read16(source, kMissionPoints);
    target.player_type = source.pad_1a[kType];
    target.research_goal = source.flags_opaque;
    for (std::size_t m = 0; m < 40; ++m) {
      target.module_count[m] = read16(source, kCounts + 2 * m);
      target.research_count[m] = read16(source, kResearch + 2 * m);
    }
  }
  StateRng rng(state_);
  settlement::SettlementService{}.settleQuarter(settlement, rng);
  state_.quarter = settlement.quarter;
  for (std::size_t p = 0; p < 4; ++p) {
    auto &target = state_.players[p];
    const auto &source = settlement.players[p];
    putAccount(target, source.account);
    target.value_18 = source.last_quarter_cash;
    write16(target, kTechPoints, source.tech_points);
    write16(target, kMissionPoints, source.mission_points);
    target.pad_1a[kType] = source.player_type;
    target.flags_opaque = source.research_goal;
    for (std::size_t m = 0; m < 40; ++m) {
      write16(target, kCounts + 2 * m, source.module_count[m]);
      write16(target, kResearch + 2 * m, source.research_count[m]);
    }
  }
  for (auto &probe : state_.probes) {
    if (probe.opaque.size() >= 3 && probe.opaque[0] != 0) --probe.opaque[0];
  }
  for (auto it = state_.vehicles.begin(); it != state_.vehicles.end();) {
    if (it->opaque.size() < 20 || it->opaque[2] > state_.quarter) {
      ++it;
      continue;
    }
    if (it->opaque[2] == state_.quarter) {
      for (std::size_t i = 0; i < 8; ++i) {
        const auto module = it->opaque[4 + i];
        const auto owner = it->opaque[12 + i];
        if (module < 40 && owner < 4) {
          auto &player = state_.players[owner];
          const auto offset = kReady + 2 * module;
          const auto previous = read16(player, offset);
          if (previous != std::numeric_limits<std::uint16_t>::max()) {
            write16(player, offset, static_cast<std::uint16_t>(previous + 1));
          }
        }
      }
    }
    it = state_.vehicles.erase(it);
  }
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

bool Game::nextQuarter() {
  if (phase_ != Phase::kPlayerTurn || state_.quarter == 255) return false;
  Game candidate = *this;
  candidate.phase_ = Phase::kComputerTurn;
  StateRng rng(candidate.state_);
  opponents::OpponentPolicy policy;
  for (std::size_t p = 0; p < 4; ++p) {
    if (candidate.players_[p].kind != PlayerKind::kComputer) continue;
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
  candidate.runSettlement();
  std::array<scoring::Score, 4> scores{};
  std::uint32_t best = 0;
  for (std::size_t p = 0; p < 4; ++p) {
    scores[p] = {read16(candidate.state_.players[p], kTechPoints),
                 read16(candidate.state_.players[p], kMissionPoints)};
    best = std::max(best, scores[p].total());
  }
  const auto &goals = candidate.state_.mission.pad_3a;
  const scoring::MissionGoal goal{
      static_cast<std::uint16_t>((goals[0] << 8U) | goals[1]),
      static_cast<std::uint16_t>((goals[2] << 8U) | goals[3]),
      candidate.state_.mission.quarter_limit};
  scoring::ScoringService scoring;
  auto winner = scoring.find_winner(scores, goal);
  if (best == 0) winner.bits = 0;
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
