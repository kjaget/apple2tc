#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"

namespace {

using eos::game::Controller;
using eos::game::LegalActionKind;
using eos::game::NewGame;
using eos::game::PlayerKind;
using eos::game::PlayerSetup;

const std::map<std::string, LegalActionKind> kActions = {
    {"place", LegalActionKind::kPlaceModule},
    {"use", LegalActionKind::kChangeModuleUse},
    {"bank", LegalActionKind::kBank},
    {"trade", LegalActionKind::kTradeCash},
    {"probe", LegalActionKind::kLaunchProbe},
    {"mission", LegalActionKind::kLoadMission},
    {"charge", LegalActionKind::kSetCharge},
    {"research", LegalActionKind::kSetResearchGoal},
};

bool replay(const std::filesystem::path &path) {
  std::ifstream input(path);
  if (!input) {
    return false;
  }
  Controller controller;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream fields(line);
    std::string command;
    fields >> command;
    if (command == "new") {
      NewGame request;
      fields >> request.mission >> request.rng_seed;
      request.players = {PlayerSetup{"A", PlayerKind::kHuman},
                         PlayerSetup{"B", PlayerKind::kComputer},
                         PlayerSetup{"C", PlayerKind::kHuman},
                         PlayerSetup{"D", PlayerKind::kComputer}};
      if (!controller.newGame(request)) {
        return false;
      }
    } else if (command == "action") {
      std::string action;
      std::size_t player{};
      std::size_t subject{};
      fields >> action >> player >> subject;
      const auto found = kActions.find(action);
      if (found == kActions.end() ||
          !controller.process(
              eos::game::LegalAction{found->second, player, subject})) {
        return false;
      }
    } else if (command == "next") {
      if (!controller.process(eos::game::NextQuarter{})) {
        return false;
      }
    } else {
      return false;
    }
  }
  return input.eof() && controller.game().phase() == eos::game::Phase::kPlayerTurn;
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
  if (paths.size() != 8) {
    std::cerr << "expected 8 semantic flows, found " << paths.size() << '\n';
    return 1;
  }
  for (const auto &path : paths) {
    if (!replay(path)) {
      std::cerr << "flow failed: " << path.filename().string() << '\n';
      return 1;
    }
  }

  NewGame request;
  request.players[0] = PlayerSetup{"one", PlayerKind::kHuman};
  request.players[1] = PlayerSetup{"two", PlayerKind::kComputer};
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
