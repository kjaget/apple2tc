#include <array>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../game/activities/Activities.hpp"
#include "../game/construction/Construction.hpp"
#include "../game/finance/Finance.hpp"
#include "../game/scoring/Scoring.hpp"
#include "../game/settlement/Settlement.hpp"
#include "BlankQuarter.hpp"

namespace {

namespace activities = eos::game::activities;
namespace construction = eos::game::construction;
namespace finance = eos::game::finance;
namespace scoring = eos::game::scoring;
namespace settlement = eos::game::settlement;
using eos::model::Megacredits;

struct Row {
  std::string name;
  std::string routine;
  std::string operation;
  std::string inputs;
  std::string outputs;
};

std::vector<std::uint8_t> bytes(const std::string &hex) {
  std::vector<std::uint8_t> result;
  for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
    result.push_back(static_cast<std::uint8_t>(
        std::stoul(hex.substr(i, 2), nullptr, 16)));
  }
  return result;
}

std::uint32_t little_u32(const std::vector<std::uint8_t> &value,
                         std::size_t offset) {
  return static_cast<std::uint32_t>(value[offset]) |
         (static_cast<std::uint32_t>(value[offset + 1]) << 8) |
         (static_cast<std::uint32_t>(value[offset + 2]) << 16) |
         (static_cast<std::uint32_t>(value[offset + 3]) << 24);
}

std::uint16_t little_u16(const std::vector<std::uint8_t> &value,
                         std::size_t offset) {
  return static_cast<std::uint16_t>(
      static_cast<std::uint16_t>(value[offset]) |
      (static_cast<std::uint16_t>(value[offset + 1]) << 8));
}

Megacredits money(std::uint32_t ticks) {
  return Megacredits::from_ticks_unchecked(ticks);
}

// The vectors directory found from the path of this source, as data_parity.cpp does.
std::string default_vectors_dir() {
  const std::string here = __FILE__;
  const std::size_t slash = here.rfind("/checks/");
  if (slash == std::string::npos) {
    return "checks/vectors";
  }
  return here.substr(0, slash) + "/checks/vectors";
}

std::vector<Row> read_rows(const std::string &vectors_dir) {
  std::ifstream in(vectors_dir + "/core.tsv");
  std::vector<Row> result;
  std::string line;
  std::getline(in, line);
  while (std::getline(in, line)) {
    std::stringstream stream(line);
    std::vector<std::string> fields;
    std::string field;
    while (std::getline(stream, field, '\t')) {
      fields.push_back(field);
    }
    if (fields.size() >= 6) {
      result.push_back(
          {fields[0], fields[1], fields[2], fields[3], fields[5]});
    }
  }
  return result;
}

// A synthetic 1x2 module: tiles (0,0) and (0,1), the anchor cell and the cell to its right
// at rotation 0, both core tiles with the given connection sides.
construction::ModulePlan module_plan(std::uint32_t price,
                                     std::uint16_t connections = 0x000F) {
  construction::ModulePlan plan;
  plan.id = 1;
  plan.price = money(price);
  plan.tiles.fill(construction::kEmptyTile);
  plan.tiles[0] = 0;
  plan.tiles[1] = 1;
  plan.core_connection_bytes[0] = static_cast<std::uint8_t>(connections);
  plan.core_connection_bytes[1] = static_cast<std::uint8_t>(connections);
  return plan;
}

// The modules of a station: its cells that hold a module id.
std::size_t count_anchors(const eos::model::Station &station) {
  return static_cast<std::size_t>(std::count_if(
      station.module_cells.begin(), station.module_cells.end(), [](std::uint8_t cell) {
        return cell < eos::game::constants::kModuleTypeCount;
      }));
}

// A catalogue that holds the synthetic plans of a case.
void add_module(construction::ModuleCatalogue &modules, const construction::ModulePlan &plan) {
  modules[plan.id] = plan;
}

bool seed_station(
    const construction::ModuleCatalogue &modules,
    eos::model::Station &station,
    std::uint8_t module,
    std::size_t row,
    std::size_t column) {
  construction::ConstructionService service;
  const auto result = service.place(
      modules,
      station,
      {money(10000), 0},
      {row, column, construction::Rotation::kZero, module, false});
  return static_cast<bool>(result);
}

// The bank operation named by a vector row; false for an unknown name.
bool bank_operation(const std::string &name, finance::BankOperation &operation) {
  if (name == "bank-deposit") {
    operation = finance::BankOperation::kDeposit;
  } else if (name == "bank-withdraw") {
    operation = finance::BankOperation::kWithdraw;
  } else if (name == "bank-pay-loan") {
    operation = finance::BankOperation::kPayLoan;
  } else if (name == "bank-make-loan") {
    operation = finance::BankOperation::kMakeLoan;
  } else {
    return false;
  }
  return true;
}

bool check_finance_row(const Row &row) {
  const auto input = bytes(row.inputs);
  const auto output = bytes(row.outputs);
  finance::BankOperation operation{};
  if (!bank_operation(row.operation, operation)) {
    return false;
  }
  finance::BankAccount account{money(little_u32(input, 1)),
                               money(little_u32(input, 5)),
                               money(little_u32(input, 9))};
  // The row holds no amount: the cash that moved is cash in minus cash out. Deposit and
  // Pay Loan take cash out, so the difference must not be negative; Withdrawal and Make
  // Loan put cash in, so it must not be positive.
  const auto cash_in = static_cast<std::int64_t>(little_u32(input, 1));
  const auto cash_out = static_cast<std::int64_t>(little_u32(output, 1));
  const std::int64_t moved = cash_in - cash_out;
  const bool takes_cash = operation == finance::BankOperation::kDeposit ||
      operation == finance::BankOperation::kPayLoan;
  if (takes_cash ? moved < 0 : moved > 0) {
    return false;
  }
  const auto amount = money(static_cast<std::uint32_t>(moved < 0 ? -moved : moved));
  finance::FinanceService service;
  const auto result = service.apply(account, {operation, amount, money(500)});
  return static_cast<bool>(result) == (output[0] != 0) &&
         result.account.cash.ticks() == little_u32(output, 1) &&
         result.account.savings.ticks() == little_u32(output, 5) &&
         result.account.loans.ticks() == little_u32(output, 9);
}

bool check_construction_row(const Row &row) {
  const auto input = bytes(row.inputs);
  const auto output = bytes(row.outputs);
  construction::ConstructionService service;
  if (row.operation == "list-module") {
    const bool expected = output[0] != 0;
    const bool actual = service.technology_available(
        input[2], input[3], input[4], input[5]);
    return actual == expected;
  }

  eos::model::Station station;
  const auto plan = module_plan(little_u16(input, 10));
  construction::ModuleCatalogue modules;
  add_module(modules, plan);
  const bool ready = input[14] != 0;
  const std::uint16_t stock = little_u16(input, 15);
  if (row.name == "construction_bad_connection") {
    if (!seed_station(modules, station, plan.id, 8, 8)) {
      return false;
    }
  } else if (row.name == "construction_cash_accept") {
    if (!seed_station(modules, station, plan.id, 0, 2)) {
      return false;
    }
  } else if (row.name == "construction_occupied") {
    if (!seed_station(modules, station, plan.id, input[0], input[1])) {
      return false;
    }
  }

  const construction::PlaceModuleCommand command{
      input[2] == 0 ? 12 : static_cast<std::size_t>(input[0]),
      input[2] == 0 ? 12 : static_cast<std::size_t>(input[1]),
      construction::Rotation::kZero,
      plan.id,
      ready};
  construction::ConstructionFunds funds{money(little_u32(input, 6)), stock};
  const auto before_cash = funds.cash;
  const auto before_count = count_anchors(station);
  const auto result = service.place(modules, station, funds, command);
  const bool success = static_cast<bool>(result);
  const auto expected_error = static_cast<std::uint8_t>(output[1]);
  std::uint8_t actual_error = 0;
  switch (result.error) {
    case construction::ConstructionError::kNone:
      actual_error = 0;
      break;
    case construction::ConstructionError::kOutsideGrid:
      actual_error = 0;
      break;
    case construction::ConstructionError::kOccupied:
      actual_error = 1;
      break;
    case construction::ConstructionError::kBadConnection:
      actual_error = 2;
      break;
    case construction::ConstructionError::kInsufficientCash:
      actual_error = 12;
      break;
    case construction::ConstructionError::kInsufficientStock:
      actual_error = 12;
      break;
    default:
      actual_error = 255;
      break;
  }
  if (success != (output[0] != 0) || actual_error != expected_error ||
      result.cash.ticks() != little_u32(output, 2)) {
    return false;
  }
  if (!success && (result.cash != before_cash || count_anchors(station) != before_count)) {
    return false;
  }
  return success ? count_anchors(station) == before_count + 1 : true;
}

bool check_probe_row(const Row &row) {
  const auto input = bytes(row.inputs);
  const auto output = bytes(row.outputs);
  activities::ActivityService service;
  std::vector<eos::model::Probe> probes;
  finance::BankAccount account;
  account.cash = money(little_u32(input, 2));
  const auto result = service.launch_probe(
      probes, account, input[0], 2, 0, input[6] == 0 ? 1 : input[6]);
  return static_cast<bool>(result) == (output[0] != 0) &&
         result.account.cash.ticks() == little_u32(output, 1) &&
         (result.error != activities::ActivityError::kNoFreeRecord);
}

bool check_settlement_row(const Row &row) {
  const auto input = bytes(row.inputs);
  const auto output = bytes(row.outputs);
  auto state = eos::checks::blankQuarterState();
  settlement::SettlementScratch scratch;
  auto &player = state.players[0];
  player.cash = money(little_u32(input, 1));
  player.savings = money(little_u32(input, 5));
  player.loans = money(little_u32(input, 9));
  struct NoDrawRng final : eos::model::RandomSource {
    std::uint32_t next(std::uint32_t, const char *) override { return 0; }
  } rng;
  settlement::SettlementService service;
  service.settleQuarter(state, scratch, rng);
  return player.cash.ticks() == little_u32(output, 0) &&
      player.savings.ticks() == little_u32(output, 4) &&
      player.loans.ticks() == little_u32(output, 8) &&
      player.last_quarter_cash.ticks() == little_u32(output, 12);
}

bool check_scoring_row(const Row &row) {
  const auto input = bytes(row.inputs);
  const auto output = bytes(row.outputs);
  std::array<scoring::Score, 4> scores;
  for (std::size_t player = 0; player < scores.size(); ++player) {
    scores[player] = {
        little_u16(input, 1 + player * 4),
        little_u16(input, 3 + player * 4)};
  }
  const scoring::MissionGoal goal{
      little_u16(input, 17), little_u16(input, 19), 0};
  return scoring::ScoringService{}.find_winner(scores, goal).bits == output[0];
}

bool run_row(const Row &row) {
  if (row.operation == "bank-deposit") {
    return check_finance_row(row);
  }
  if (row.operation == "launch-probe") {
    return check_probe_row(row);
  }
  if (row.operation == "roll-player-accounts") {
    return check_settlement_row(row);
  }
  if (row.operation == "find-mission-winner") {
    return check_scoring_row(row);
  }
  return check_construction_row(row);
}

bool invariant_checks(std::string &failed_label) {
  construction::ConstructionService service;
  eos::model::Station station;
  construction::ModuleCatalogue modules;
  auto supplier = module_plan(0);
  supplier.id = 2;
  supplier.role = construction::ModuleRole::kCommerce;
  supplier.life = 1;
  add_module(modules, supplier);
  const auto placed = service.place(
      modules, station, {money(0), 1}, {0, 0, construction::Rotation::kZero, supplier.id, true});
  if (!placed) {
    failed_label = "d1:08:0C:38/place-module-multi-cell-anchor";
    return false;
  }
  if (count_anchors(station) != 1) {
    failed_label = "d1:08:0C:38/place-module-multi-cell-anchor";
    return false;
  }
  const auto blocked =
      service.set_use_state(modules, station, {0, construction::UseState::kResearch, false});
  const auto grid = construction::stationGrid(modules, station);
  if (blocked || !grid || grid->anchors[0].use != construction::UseState::kInactive) {
    failed_label = "d1:08:02:0E/blocked-prerequisite-atomic";
    return false;
  }
  auto command = module_plan(0);
  command.id = 3;
  command.role = construction::ModuleRole::kCommand;
  command.core_connection_bytes.fill(0x05); // left and right (construction::kSideRowStep)
  auto logistics = command;
  logistics.id = 4;
  logistics.role = construction::ModuleRole::kLogistics;
  station = {};
  add_module(modules, command);
  add_module(modules, logistics);
  if (!service.place(
          modules,
          station,
          {money(0), 1},
          {0, 0, construction::Rotation::kZero, command.id, true}) ||
      !service.place(
          modules,
          station,
          {money(0), 1},
          {0, 2, construction::Rotation::kZero, logistics.id, true})) {
    failed_label = "d1:08:0C:38/complete-station-anchor-count";
    return false;
  }
  // Changed expectation: ids 3 and 4 are support types ($DA8A kind 1), which offer Support
  // (state 0) and Inactive only (construction.md R4), so they are turned on with state 0;
  // Commerce (state 1) is refused for them.
  if (count_anchors(station) != 2 ||
      service.set_use_state(modules, station, {0, construction::UseState::kCommerce, false}) ||
      !service.set_use_state(modules, station, {0, construction::UseState::kResearch, false}) ||
      !service.set_use_state(modules, station, {2, construction::UseState::kResearch, false})) {
    failed_label = "d1:08:03:DD/complete-station-anchor-count";
    return false;
  }
  // R7 (construction.md, stations-advanced.md R5): delivery is by class, not by the placed
  // module's kind. A Space Colony (class 14) takes module 36 (cargo_needed 100) and
  // completes at a counter total of 100 with 40 ore ($F28F, which no delivery adds).
  // Changed expectation: the old test completed a class-0 station with a generic kind and
  // an Ore kind; R7 refuses a module the class does not take and counts by module id.
  auto cargo = module_plan(0);
  cargo.id = 5;
  cargo.role = construction::ModuleRole::kCargo;
  cargo.cargo_needed = 100;
  cargo.cargo_kind = construction::CargoKind::kGeneric;
  auto ore = cargo;
  ore.id = 6;
  ore.cargo_needed = 40;
  ore.cargo_kind = construction::CargoKind::kOre;
  add_module(modules, cargo);
  add_module(modules, ore);
  if (!service.place(
          modules, station, {money(0), 1}, {0, 4, construction::Rotation::kZero, cargo.id, true}) ||
      !service.place(
          modules, station, {money(0), 1}, {0, 6, construction::Rotation::kZero, ore.id, true})) {
    failed_label = "d3:12:03:4D/complete-station-anchor-count";
    return false;
  }
  station.station_class = 14;
  const construction::DeliverCargoCommand colony{36, 100, money(0), true};
  if (service.deliver(station, {money(0), 100}, {5, 100, money(0), true}) ||
      service.deliver(station, {money(0), 0}, colony).error !=
          construction::ConstructionError::kInsufficientStock) {
    failed_label = "d3:12:03:4D/complete-station-anchor-count";
    return false;
  }
  std::uint16_t stock = 100;
  for (int i = 0; i < 100; ++i) {
    const auto delivered = service.deliver(station, {money(0), stock}, colony);
    if (!delivered || delivered.ready_stock != stock - 1) {
      failed_label = "d3:12:03:4D/complete-station-anchor-count";
      return false;
    }
    stock = delivered.ready_stock;
  }
  // Changed expectation: 100 modules alone no longer complete a Colony; the ore must be 40.
  if (station.complete || construction::delivered_total(station) != 100) {
    failed_label = "d3:12:03:4D/complete-station-anchor-count";
    return false;
  }
  station.ore_units = 40;
  station.delivery_counters[0] = 99;
  const auto last = service.deliver(station, {money(0), 1}, colony);
  if (!last || !station.complete || count_anchors(station) != 4) {
    failed_label = "d3:12:03:4D/complete-station-anchor-count";
    return false;
  }
  // A complete station takes nothing more.
  if (service.deliver(station, {money(0), 1}, colony).error !=
      construction::ConstructionError::kStationBuilt) {
    failed_label = "d3:12:03:4D/complete-station-anchor-count";
    return false;
  }
  return true;
}

// A two-ton load into a flight with four free slots: the module, then $28 for the second ton.
bool load_continuation_check() {
  constexpr std::uint8_t kFree = activities::kFreeRecord;
  eos::model::VehicleState flight;
  flight.cargo.fill(kFree);
  flight.cargo_owner.fill(kFree);
  activities::LoadMissionCommand command;
  command.cargo_slots = 4;
  command.module = 5;
  command.mass = 2;
  command.player = 1;
  const auto loaded = activities::ActivityService{}.load_mission(flight, {}, command);
  return loaded && flight.cargo[0] == 5 &&
      flight.cargo[1] == eos::game::constants::kContinuationCargo && flight.cargo[2] == kFree &&
      flight.cargo[3] == kFree && flight.cargo_owner[1] == 1 && flight.cargo_owner[2] == kFree;
}

class TraceObserver final : public settlement::SettlementObserver {
 public:
  void settlementStep(settlement::SettlementStep step) override {
    steps.push_back(step);
  }
  std::vector<settlement::SettlementStep> steps;
};

struct CheckingRng final : public eos::model::RandomSource {
  std::uint32_t next(std::uint32_t bound, const char *rule) override {
    ++draws;
    expected_rule = std::string(rule);
    if (bound == 0) {
      valid = false;
    }
    return 0;
  }
  std::size_t draws{};
  bool valid{true};
  std::string expected_rule;
};

bool subsystem_checks(std::string &failed_label) {
  TraceObserver trace;
  CheckingRng rng;
  auto state = eos::checks::blankQuarterState();
  settlement::SettlementScratch scratch;
  // Op 55 asks rand(spread of technology 0); no disk has a technology with spread 0.
  for (auto &technology : state.technologies)
    technology.spread = 30;
  settlement::SettlementService service(&trace);
  service.settleQuarter(state, scratch, rng);
  constexpr std::array<settlement::SettlementStep, 15> expected{
      settlement::SettlementStep::kAccounts,
      settlement::SettlementStep::kStationBonuses,
      settlement::SettlementStep::kColonySupply,
      settlement::SettlementStep::kMissionPoints,
      settlement::SettlementStep::kTechnologies,
      settlement::SettlementStep::kChargeRanking,
      settlement::SettlementStep::kUsePercent,
      settlement::SettlementStep::kIncome,
      settlement::SettlementStep::kResearchRolls,
      settlement::SettlementStep::kTechnologyLevels,
      settlement::SettlementStep::kSponsors,
      settlement::SettlementStep::kUpkeep,
      settlement::SettlementStep::kPriceRises,
      settlement::SettlementStep::kAdvanceQuarter,
      settlement::SettlementStep::kDeliveries};
  if (trace.steps != std::vector<settlement::SettlementStep>(
                         expected.begin(), expected.end()) ||
      state.quarter != 1 || !rng.valid) {
    failed_label = "settlement/fixed-order";
    return false;
  }

  return true;
}

// finance.md 4.3 and 4.4: each bank operation is accepted at its exact limit and refused one
// tick above it. The account holds cash 100.0, savings 50.0 and loans 30.0; the Make Loan
// limit is 100.0, so its room is 70.0.
struct BankLimitCase {
  const char *name;
  finance::BankOperation operation;
  std::uint32_t amount;
  finance::FinanceError error;
};

bool bank_limit_checks(std::string &failed_label) {
  const finance::BankAccount start{money(1000), money(500), money(300)};
  const finance::FinanceService service;
  const BankLimitCase cases[] = {
      {"bank/deposit-exact-cash",
       finance::BankOperation::kDeposit,
       1000,
       finance::FinanceError::kNone},
      {"bank/deposit-above-cash",
       finance::BankOperation::kDeposit,
       1001,
       finance::FinanceError::kInsufficientCash},
      {"bank/withdraw-exact-savings",
       finance::BankOperation::kWithdraw,
       500,
       finance::FinanceError::kNone},
      {"bank/withdraw-above-savings",
       finance::BankOperation::kWithdraw,
       501,
       finance::FinanceError::kInsufficientSavings},
      {"bank/pay-loan-exact-loans",
       finance::BankOperation::kPayLoan,
       300,
       finance::FinanceError::kNone},
      {"bank/pay-loan-above-loans",
       finance::BankOperation::kPayLoan,
       301,
       finance::FinanceError::kInsufficientLoans},
      {"bank/make-loan-exact-room",
       finance::BankOperation::kMakeLoan,
       700,
       finance::FinanceError::kNone},
      {"bank/make-loan-above-room",
       finance::BankOperation::kMakeLoan,
       701,
       finance::FinanceError::kLoanLimit},
  };
  for (const auto &c : cases) {
    const auto result = service.apply(start, {c.operation, money(c.amount), money(1000)});
    const bool refused_unchanged = result.account.cash == start.cash &&
        result.account.savings == start.savings && result.account.loans == start.loans;
    if (result.error != c.error ||
        (c.error != finance::FinanceError::kNone && !refused_unchanged)) {
      failed_label = c.name;
      return false;
    }
  }
  return true;
}

}  // namespace

int main(int argc, char **argv) {
  std::string filter;
  std::string vectors_dir = default_vectors_dir();
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--filter" && i + 1 < argc) {
      filter = argv[++i];
    } else if (std::string(argv[i]) == "--vectors" && i + 1 < argc) {
      vectors_dir = argv[++i];
    }
  }
  std::size_t passed = 0;
  const bool t5_filter =
      filter.find("activities") != std::string::npos ||
      filter.find("settlement") != std::string::npos ||
      filter.find("opponents") != std::string::npos ||
      filter.find("events") != std::string::npos ||
      filter.find("scoring") != std::string::npos;
  for (const auto &row : read_rows(vectors_dir)) {
    const bool selected =
        (row.operation == "bank-deposit" &&
         filter.find("finance") != std::string::npos) ||
        ((row.operation == "place-module" ||
          row.operation == "list-module") &&
         filter.find("construction") != std::string::npos) ||
        (t5_filter &&
         (row.operation == "launch-probe" ||
          row.operation == "roll-player-accounts" ||
          row.operation == "find-mission-winner"));
    if (!selected) {
      continue;
    }
    if (!run_row(row)) {
      std::cerr << row.name << " [" << row.routine << "]: failed\n";
      return 1;
    }
    ++passed;
  }
  if (passed == 0) {
    std::cerr << "no selected vectors\n";
    return 1;
  }
  if (filter.find("construction") != std::string::npos) {
    std::string failed;
    if (!invariant_checks(failed)) {
      std::cerr << failed << ": failed\n";
      return 1;
    }
  }
  if (filter.find("activities") != std::string::npos && !load_continuation_check()) {
    std::cerr << "activities/load-continuation: failed\n";
    return 1;
  }
  if (filter.find("finance") != std::string::npos) {
    std::string failed;
    if (!bank_limit_checks(failed)) {
      std::cerr << failed << ": failed\n";
      return 1;
    }
  }
  if (t5_filter) {
    std::string failed;
    if (!subsystem_checks(failed)) {
      std::cerr << failed << ": failed\n";
      return 1;
    }
  }
  std::cout << "passed " << passed << " vector branches and construction invariants\n";
  return 0;
}
