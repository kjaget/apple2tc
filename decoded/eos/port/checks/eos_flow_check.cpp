#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"

namespace {

using eos::game::Controller;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::NewGame;
using eos::game::PlayerKind;
using eos::game::PlayerSetup;

// Each action spells out all operands used by its rule:
// place player station module row column rotation ready-stock
// use player station cell inactive|commerce|research all-of-type
// bank player deposit|withdraw|pay-loan|make-loan ticks
// trade player recipient ticks; probe player world body quarters
// mission player flight module; charge player module ticks increase
// research player module goal
// In 02-use, logistics (5,5) joins command (4,5); the rotated support
// anchored at (0,1) has a connection at (3,4), above command (4,4).
bool readAction(std::istringstream &fields, LegalAction &action) {
  std::string name;
  if (!(fields >> name >> action.player)) return false;
  unsigned value = 0;
  unsigned flag = 0;
  if (name == "place") {
    action.kind = LegalActionKind::kPlaceModule;
    if (!(fields >> action.subject >> action.module >> action.row >>
          action.column >> value >> flag) ||
        value > 3 || flag > 1) return false;
    action.rotation = static_cast<eos::game::construction::Rotation>(value);
    action.flag = flag != 0;
  } else if (name == "use") {
    action.kind = LegalActionKind::kChangeModuleUse;
    std::string use;
    if (!(fields >> action.subject >> action.target >> use >> flag) || flag > 1)
      return false;
    if (use == "inactive")
      action.use = eos::game::construction::UseState::kInactive;
    else if (use == "commerce")
      action.use = eos::game::construction::UseState::kCommerce;
    else if (use == "research")
      action.use = eos::game::construction::UseState::kResearch;
    else
      return false;
    action.flag = flag != 0;
  } else if (name == "bank") {
    action.kind = LegalActionKind::kBank;
    std::string operation;
    if (!(fields >> operation >> action.amount_ticks)) return false;
    if (operation == "deposit")
      action.bank_operation = eos::game::finance::BankOperation::kDeposit;
    else if (operation == "withdraw")
      action.bank_operation = eos::game::finance::BankOperation::kWithdraw;
    else if (operation == "pay-loan")
      action.bank_operation = eos::game::finance::BankOperation::kPayLoan;
    else if (operation == "make-loan")
      action.bank_operation = eos::game::finance::BankOperation::kMakeLoan;
    else return false;
  } else if (name == "trade") {
    action.kind = LegalActionKind::kTradeCash;
    if (!(fields >> action.subject >> action.amount_ticks)) return false;
  } else if (name == "probe") {
    action.kind = LegalActionKind::kLaunchProbe;
    if (!(fields >> action.subject >> action.target >> value) || value > 255)
      return false;
    action.option = static_cast<std::uint8_t>(value);
  } else if (name == "mission") {
    action.kind = LegalActionKind::kLoadMission;
    if (!(fields >> action.subject >> action.module)) return false;
  } else if (name == "charge") {
    action.kind = LegalActionKind::kSetCharge;
    if (!(fields >> action.subject >> action.amount_ticks >> flag) || flag > 1)
      return false;
    action.flag = flag != 0;
  } else if (name == "research") {
    action.kind = LegalActionKind::kSetResearchGoal;
    if (!(fields >> action.subject >> value) || value > 255) return false;
    action.option = static_cast<std::uint8_t>(value);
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
      NewGame request;
      if (started || !(fields >> request.mission >> request.rng_seed))
        return false;
      fields >> std::ws;
      if (!fields.eof()) return false;
      request.players = {PlayerSetup{"A", PlayerKind::kHuman},
                         PlayerSetup{"B", PlayerKind::kComputer},
                         PlayerSetup{"C", PlayerKind::kHuman},
                         PlayerSetup{"D", PlayerKind::kComputer}};
      if (!controller.newGame(request) || !controller.save()) {
        return false;
      }
      started = true;
    } else if (command == "action") {
      LegalAction action;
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

  NewGame request;
  request.players[0] = PlayerSetup{"one", PlayerKind::kHuman};
  request.players[1] = PlayerSetup{"two", PlayerKind::kComputer};
  request.players[2] = PlayerSetup{"three", PlayerKind::kHuman};
  request.players[3] = PlayerSetup{"four", PlayerKind::kComputer};
  request.rng_seed = 0x1234ULL;
  Controller first;
  Controller second;
  if (!first.newGame(request) || !second.newGame(request) ||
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
  std::cout << "8 semantic flows and deterministic checkpoints passed\n";
  return 0;
}
