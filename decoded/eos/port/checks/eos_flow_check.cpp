#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/settlement/Settlement.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::PlayerKind;
using eos::game::PlayerSetup;
using eos::game::SetupGame;

// Each action spells out all operands used by its rule:
// place player station module row column rotation ready-stock
// use player station cell inactive|commerce|research|support all-of-type
// bank player deposit|withdraw|pay-loan|make-loan ticks
// trade player recipient ticks; probe player world body
// mission player flight module; charge player module ticks increase
// research player module goal
// In 02-use, logistics (5,5) joins command (4,5); the rotated support
// anchored at (0,1) has a connection at (3,4), above command (4,4).
bool readAction(std::istringstream &fields, Command &command) {
  std::string name;
  std::size_t player = 0;
  if (!(fields >> name >> player))
    return false;
  unsigned value = 0;
  unsigned flag = 0;
  if (name == "place") {
    eos::game::PlaceModule action;
    action.player = player;
    if (!(fields >> action.station >> action.module >> action.row >> action.column >> value >>
          flag) ||
        value > 3 || flag > 1)
      return false;
    action.rotation = static_cast<eos::game::construction::Rotation>(value);
    action.fromReadyStock = flag != 0;
    command = action;
  } else if (name == "use") {
    eos::game::ChangeUse action;
    action.player = player;
    std::string use;
    if (!(fields >> action.station >> action.cell >> use >> flag) || flag > 1)
      return false;
    if (use == "inactive")
      action.use = eos::game::construction::UseState::kInactive;
    else if (use == "commerce")
      action.use = eos::game::construction::UseState::kCommerce;
    else if (use == "research" || use == "support") // state 0 (construction.md R4)
      action.use = eos::game::construction::UseState::kResearch;
    else
      return false;
    action.allOfType = flag != 0;
    command = action;
  } else if (name == "bank") {
    eos::game::Bank action;
    action.player = player;
    std::string operation;
    std::uint32_t ticks = 0;
    if (!(fields >> operation >> ticks))
      return false;
    action.amount = eos::model::Megacredits::from_ticks_unchecked(ticks);
    if (operation == "deposit")
      action.operation = eos::game::finance::BankOperation::kDeposit;
    else if (operation == "withdraw")
      action.operation = eos::game::finance::BankOperation::kWithdraw;
    else if (operation == "pay-loan")
      action.operation = eos::game::finance::BankOperation::kPayLoan;
    else if (operation == "make-loan")
      action.operation = eos::game::finance::BankOperation::kMakeLoan;
    else return false;
    command = action;
  } else if (name == "trade") {
    eos::game::TradeCash action;
    action.player = player;
    std::uint32_t ticks = 0;
    if (!(fields >> action.recipient >> ticks))
      return false;
    action.amount = eos::model::Megacredits::from_ticks_unchecked(ticks);
    command = action;
  } else if (name == "probe") {
    eos::game::LaunchProbe action;
    action.player = player;
    if (!(fields >> action.planet >> action.body))
      return false;
    command = action;
  } else if (name == "mission") {
    eos::game::LoadShuttle action;
    action.player = player;
    if (!(fields >> action.flight >> action.module))
      return false;
    command = action;
  } else if (name == "charge") {
    eos::game::SetCharge action;
    action.player = player;
    std::uint32_t ticks = 0;
    if (!(fields >> action.module >> ticks >> flag) || flag > 1)
      return false;
    action.amount = eos::model::Megacredits::from_ticks_unchecked(ticks);
    action.increase = flag != 0;
    command = action;
  } else if (name == "research") {
    eos::game::SetResearchGoal action;
    action.player = player;
    if (!(fields >> action.module >> value) || value > 255)
      return false;
    action.goal = static_cast<std::uint8_t>(value);
    command = action;
  } else {
    return false;
  }
  fields >> std::ws;
  return fields.eof();
}

bool replay(const std::filesystem::path &path) {
  std::ifstream input(path);
  if (!input) {
    return false;
  }
  Controller controller;
  std::string line;
  std::size_t line_number = 0;
  bool started = false;
  bool acted = false;
  bool advanced = false;
  while (std::getline(input, line)) {
    ++line_number;
    std::istringstream fields(line);
    std::string command;
    fields >> command;
    if (command == "new") {
      SetupGame request;
      request.shuttles = request.sponsors = request.ads = true;
      if (started || !(fields >> request.mission >> request.seed))
        return false;
      fields >> std::ws;
      if (!fields.eof()) return false;
      request.players = {PlayerSetup{"A", PlayerKind::kHuman},
                         PlayerSetup{"B", PlayerKind::kComputer},
                         PlayerSetup{"C", PlayerKind::kHuman},
                         PlayerSetup{"D", PlayerKind::kComputer}};
      if (!controller.process(Command{request}) || !controller.save()) {
        return false;
      }
      started = true;
    } else if (command == "action") {
      Command action;
      if (!started || !readAction(fields, action)) {
        std::cerr << "invalid action at line " << line_number << '\n';
        return false;
      }
      const auto before = controller.save();
      if (!before || !controller.process(action)) {
        std::cerr << "rejected action at line " << line_number << '\n';
        return false;
      }
      const auto after = controller.save();
      if (!after || after.blob == before.blob) {
        std::cerr << "unchanged action at line " << line_number << '\n';
        return false;
      }
      acted = true;
    } else if (command == "shuttles") {
      std::size_t player = 0;
      if (!started || !(fields >> player))
        return false;
      fields >> std::ws;
      if (!fields.eof() || !controller.process(eos::game::OpenShuttles{player}))
        return false;
    } else if (command == "next") {
      fields >> std::ws;
      if (!started || !fields.eof()) return false;
      const auto before = controller.save();
      if (!before || !controller.process(eos::game::NextQuarter{})) {
        return false;
      }
      const auto after = controller.save();
      if (!after || after.blob == before.blob) return false;
      advanced = true;
    } else {
      return false;
    }
  }
  return input.eof() && started && acted && advanced &&
         controller.game().phase() == eos::game::Phase::kPlayerTurn;
}

namespace settlement = eos::game::settlement;

// Every field a settlement step could change, as one comparable list.
std::vector<std::uint64_t> fingerprint(const settlement::SettlementState &state) {
  std::vector<std::uint64_t> out;
  for (const auto &player : state.players) {
    out.push_back(player.account.cash.ticks());
    out.push_back(player.account.savings.ticks());
    out.push_back(player.account.loans.ticks());
    out.push_back(player.last_quarter_cash.ticks());
    out.push_back(player.tech_points);
    out.push_back(player.mission_points);
    out.push_back(player.player_type);
    out.insert(out.end(), player.module_count.begin(), player.module_count.end());
    out.insert(out.end(), player.ready_stock.begin(), player.ready_stock.end());
    out.insert(out.end(), player.research_count.begin(), player.research_count.end());
    out.insert(out.end(), player.research_goal.begin(), player.research_goal.end());
    out.insert(out.end(), player.use_percent.begin(), player.use_percent.end());
    out.insert(out.end(), player.research_count_prev.begin(), player.research_count_prev.end());
    out.insert(out.end(), player.enhancements.begin(), player.enhancements.end());
    out.insert(out.end(), player.breakthroughs.begin(), player.breakthroughs.end());
  }
  for (const auto &technology : state.technologies) {
    out.push_back(technology.value_now);
    out.push_back(technology.value_prev);
    out.push_back(technology.factor);
    out.push_back(technology.sponsor);
    out.insert(out.end(), technology.letter.begin(), technology.letter.end());
    out.insert(out.end(), technology.progress.begin(), technology.progress.end());
    out.insert(out.end(), technology.level_number.begin(), technology.level_number.end());
  }
  for (const auto &station : state.stations) {
    out.push_back(station.arrival);
    out.push_back(station.fuel);
    out.push_back(station.ore_units);
  }
  out.push_back(state.growth_random);
  out.push_back(state.quarter);
  out.insert(out.end(), state.research_tries.begin(), state.research_tries.end());
  out.insert(out.end(), state.advanced_research_tries.begin(), state.advanced_research_tries.end());
  out.insert(out.end(), state.station_quotas.begin(), state.station_quotas.end());
  out.insert(out.end(), state.probe_quotas.begin(), state.probe_quotas.end());
  out.insert(out.end(), state.outer_planet_permission.begin(), state.outer_planet_permission.end());
  for (const auto &prices : state.module_prices) {
    out.push_back(prices.cost.ticks());
    out.push_back(prices.op_cost.ticks());
    out.push_back(prices.op_cost_last.ticks());
  }
  out.push_back(state.news.size);
  return out;
}

// Records, for each step, the fingerprint when the step starts; the next
// marker (or the end of the run) closes the previous step.
struct StepProbe final : settlement::SettlementObserver {
  const settlement::SettlementState *state{};
  std::vector<settlement::SettlementStep> order;
  std::vector<std::vector<std::uint64_t>> starts;
  void settlementStep(settlement::SettlementStep step) override {
    order.push_back(step);
    starts.push_back(fingerprint(*state));
  }
};

struct CountingRng final : eos::model::RandomSource {
  std::uint32_t next(std::uint32_t, const char *) override {
    ++draws;
    return 0;
  }
  std::size_t draws{};
};

// A step reported implemented must change state in the unit case; a
// placeholder must draw; a blocked step must do neither.
bool checkSettlementStatus(std::array<std::size_t, 3> &counts) {
  settlement::SettlementState state;
  state.players[0].account.cash = eos::model::Megacredits::from_ticks_unchecked(10000);
  state.players[0].account.savings = eos::model::Megacredits::from_ticks_unchecked(20000);
  state.players[0].account.loans = eos::model::Megacredits::from_ticks_unchecked(30000);
  state.players[0].player_type = eos::model::raw(eos::model::PlayerType::kHumanOpenedShuttles);
  state.research_tries.fill(3);
  // A class $21 station (research try bit) for step 2; two modules of type 9 in
  // research for steps 9 and 10, linked to technology 0 (weight 100).
  eos::model::Station bonus;
  bonus.planet = eos::model::PlanetId::kEarth;
  bonus.station_class = 0x21;
  state.stations.push_back(bonus);
  // An Earth entry that the class $21 station meets (required class 2) for step 4.
  auto &entry = state.planet_sites[eos::model::raw(bonus.planet)][bonus.location].stations[0];
  entry.required_class = 2;
  entry.type = 1;
  entry.points = 5;
  // A Cargoliner in flight for step 3, and an unused ready module for step 15.
  eos::model::Station liner;
  liner.id = eos::model::StationId(1);
  liner.station_class = 0x07;
  liner.arrival = 2;
  state.stations.push_back(liner);
  state.players[0].ready_stock[1] = 1;
  state.players[0].research_count[9] = 2;
  state.players[0].research_goal[0] = 1;
  state.technologies[0].linked[0] = 9;
  state.technologies[0].weight = 100;
  // Three type-10 commerce modules at a charge of 100, linked to technology 1, for
  // steps 7 and 8 (the demand of 200 * 220 lets all of them be used).
  state.players[0].module_count[10] = 3;
  state.players[0].charge[1] = eos::model::Megacredits::from_ticks_unchecked(100);
  state.base_charge[10] = eos::model::Megacredits::from_ticks_unchecked(100);
  state.technologies[1].linked[0] = 10;
  state.technologies[1].value_now = 2000;
  state.technologies[1].value_c = 200;
  state.technologies[1].value_d = 100;
  // Step 11 (Sponsors on): with every draw 0, technology 0 at C 00 for player 0 is at or
  // above the threshold and gets player 0 as sponsor. Step 12's tail: player 1's negative
  // cash moves to the loan. Step 13 raises module 38's prices.
  state.technologies[0].letter[0] = 'C';
  state.players[1].account.cash = eos::model::Megacredits::from_ticks_unchecked(0xFFFFFF9CU);
  state.module_prices[38].op_cost = eos::model::Megacredits::from_ticks_unchecked(30);
  state.station_quotas.fill(2);
  state.outer_planet_permission.fill(true);
  (void)state.news.append({});
  StepProbe probe;
  probe.state = &state;
  CountingRng rng;
  std::vector<std::size_t> draws_at_start;
  struct DrawProbe final : settlement::SettlementObserver {
    StepProbe *inner{};
    CountingRng *rng{};
    std::vector<std::size_t> *draws{};
    void settlementStep(settlement::SettlementStep step) override {
      inner->settlementStep(step);
      draws->push_back(rng->draws);
    }
  } observer;
  observer.inner = &probe;
  observer.rng = &rng;
  observer.draws = &draws_at_start;
  const auto report = settlement::SettlementService(&observer).settleQuarter(state, rng);
  if (!report.ok() || report.steps_run != settlement::kSettlementStepCount ||
      probe.order.size() != settlement::kSettlementStepCount) {
    std::cerr << "settlement unit case did not run all steps\n";
    return false;
  }
  probe.starts.push_back(fingerprint(state));
  draws_at_start.push_back(rng.draws);
  bool ok = true;
  for (std::size_t i = 0; i < probe.order.size(); ++i) {
    const auto status = report.status[static_cast<std::size_t>(probe.order[i])];
    const bool changed = probe.starts[i] != probe.starts[i + 1];
    const bool drew = draws_at_start[i + 1] != draws_at_start[i];
    ++counts[static_cast<std::size_t>(status)];
    const auto fail = [&](const char *why) {
      std::cerr << "settlement step " << static_cast<unsigned>(probe.order[i]) << ' ' << why
                << '\n';
      ok = false;
    };
    if (status == settlement::RuleStatus::kImplemented && !changed)
      fail("is implemented but changes no state");
    if (status == settlement::RuleStatus::kPlaceholder && !drew)
      fail("is a placeholder but draws nothing");
    if (status == settlement::RuleStatus::kBlocked && (changed || drew))
      fail("is blocked but acts");
  }
  return ok;
}

}  // namespace

int main(int argc, char **argv) {
  const std::filesystem::path directory =
      argc > 1 ? argv[1] : std::filesystem::path(__FILE__).parent_path() / "flows";
  std::vector<std::filesystem::path> paths;
  for (const auto &entry : std::filesystem::directory_iterator(directory)) {
    if (entry.path().extension() == ".pkeys") {
      paths.push_back(entry.path());
    }
  }
  std::sort(paths.begin(), paths.end());
  const std::vector<std::string> expected_names{
      "01-place.pkeys", "02-use.pkeys", "03-bank.pkeys", "04-probe.pkeys",
      "05-mission.pkeys", "06-charge.pkeys", "07-research.pkeys",
      "08-trade.pkeys"};
  if (paths.size() != expected_names.size()) {
    std::cerr << "expected 8 semantic flows, found " << paths.size() << '\n';
    return 1;
  }
  for (std::size_t i = 0; i < paths.size(); ++i) {
    if (paths[i].filename().string() != expected_names[i] || !replay(paths[i])) {
      std::cerr << "flow failed: " << paths[i].filename().string() << '\n';
      return 1;
    }
  }

  SetupGame request;
  request.shuttles = request.sponsors = request.ads = true;
  request.players[0] = PlayerSetup{"one", PlayerKind::kHuman};
  request.players[1] = PlayerSetup{"two", PlayerKind::kComputer};
  request.players[2] = PlayerSetup{"three", PlayerKind::kHuman};
  request.players[3] = PlayerSetup{"four", PlayerKind::kComputer};
  request.seed = 0x1234U;
  Controller first;
  Controller second;
  if (!first.process(Command{request}) || !second.process(Command{request}) ||
      first.save().blob != second.save().blob) {
    std::cerr << "deterministic checkpoint mismatch\n";
    return 1;
  }
  const auto saved = first.save();
  const auto expected = saved.blob;
  if (!first.process(eos::game::NextQuarter{}) || !first.restart() ||
      first.save().blob != expected) {
    std::cerr << "restart mismatch\n";
    return 1;
  }
  std::array<std::size_t, 3> counts{};
  if (!checkSettlementStatus(counts))
    return 1;
  std::cout << "settlement steps: implemented " << counts[0] << ", placeholder " << counts[1]
            << ", blocked " << counts[2] << '\n';
  std::cout << "8 semantic flows and deterministic checkpoints passed\n";
  return 0;
}
