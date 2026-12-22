// Cargoliner and Explorer launches against the values seen in the original (P12 T14):
// vectors/flight-launch.tsv (kb/notes/stations-advanced.md S7). Each row sets up the
// station, place and fuel in a new game and checks the quarters, the fuel after and the
// "Trapped in Gravity Well" refusal.

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Advanced.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::LaunchCargoliner;
using eos::game::PlayerKind;
using eos::game::SetupGame;
namespace queries = eos::game::queries;

struct Place {
  std::size_t planet{};
  std::size_t body{};
};

Place place(const std::string &text) {
  const auto slash = text.find('/');
  EOS_REQUIRE(slash != std::string::npos);
  return {std::stoul(text.substr(0, slash)), std::stoul(text.substr(slash + 1))};
}

std::vector<std::string> split(const std::string &line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  for (;;) {
    const auto tab = line.find('\t', start);
    fields.push_back(line.substr(start, tab - start));
    if (tab == std::string::npos)
      return fields;
    start = tab + 1;
  }
}

void checkRow(const std::vector<std::string> &row) {
  EOS_REQUIRE(row.size() == 10);
  const bool explorer = row[1] == "explorer";
  EOS_REQUIRE(explorer || row[1] == "cargoliner");
  const auto origin = place(row[2]);
  const auto destination = place(row[3]);
  const auto before = static_cast<std::uint8_t>(std::stoul(row[4]));
  const auto after = static_cast<std::uint8_t>(std::stoul(row[5]));
  const auto quarters = static_cast<std::uint8_t>(std::stoul(row[6]));
  const bool trapped = row[7] == "1";

  Controller controller;
  SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", PlayerKind::kComputer, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  EOS_REQUIRE(controller.process(Command{setup}));

  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  auto &station = state.stations[0];
  station.station_class = explorer ? 0x0F : 0x07;
  station.complete = explorer;
  station.planet = static_cast<eos::model::PlanetId>(origin.planet);
  station.location = static_cast<std::uint8_t>(origin.body);
  station.arrival = 0;
  station.fuel = before;
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));

  const LaunchCargoliner command{0, 0, destination.planet, destination.body};
  const auto check = queries::canLaunchCargoliner(controller.game(), command);
  EOS_REQUIRE(check.allowed != trapped);
  if (trapped)
    EOS_REQUIRE(check.reason == "Trapped in Gravity Well");
  else
    EOS_REQUIRE(
        controller.game().launchQuarters(0, destination.planet, destination.body) == quarters);
  EOS_REQUIRE(controller.process(Command{command}) != trapped);

  const auto &result = controller.game().state().stations[0];
  EOS_REQUIRE(result.fuel == after);
  EOS_REQUIRE(result.arrival == quarters);
  const auto &at = trapped ? origin : destination;
  EOS_REQUIRE(eos::model::raw(result.planet) == at.planet && result.location == at.body);
}

} // namespace

int main() {
  const auto path = std::filesystem::path(__FILE__).parent_path() / "vectors" / "flight-launch.tsv";
  std::ifstream file(path);
  EOS_REQUIRE(static_cast<bool>(file));
  std::string line;
  std::size_t rows = 0;
  EOS_REQUIRE(static_cast<bool>(std::getline(file, line))); // header
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#')
      continue;
    const auto row = split(line);
    std::cout << "flight-launch " << row[0] << "\n";
    checkRow(row);
    ++rows;
  }
  EOS_REQUIRE(rows > 0);
  std::cout << "q_flight_launch: " << rows << " rows\n";
  return EXIT_SUCCESS;
}
