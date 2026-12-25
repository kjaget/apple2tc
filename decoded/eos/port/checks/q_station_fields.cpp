// Station record fields through a scripted game (P12 T6): the rows of
// vectors/station-fields.tsv. The script runs no quarter end. `--write` rewrites the file.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Advanced.hpp"
#include "../game/queries/Stations.hpp"
#include "Require.hpp"

namespace {

using eos::game::ChooseClass;
using eos::game::Command;
using eos::game::Controller;
using eos::game::Deliver;
using eos::game::LaunchCargoliner;
using eos::game::MoveStation;
using eos::game::NewStation;
using eos::game::PlayerKind;
using eos::game::PlayerSetup;
using eos::game::RenameStation;
using eos::game::SetupGame;
using eos::model::Megacredits;
namespace queries = eos::game::queries;

template <typename Edit>
void edit(Controller &controller, Edit change) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
}

std::size_t indexOf(const Controller &controller, std::size_t player, std::size_t slot) {
  const auto &stations = controller.game().state().stations;
  for (std::size_t i = 0; i < stations.size(); ++i) {
    if (stations[i].id.value() == 32 * player + slot)
      return i;
  }
  EOS_REQUIRE(false);
  return 0;
}

void place(
    Controller &controller,
    std::size_t player,
    std::size_t station,
    std::size_t module,
    std::size_t row,
    std::size_t column,
    unsigned rotation) {
  eos::game::PlaceModule action;
  action.player = player;
  action.station = station;
  action.module = module;
  action.row = row;
  action.column = column;
  action.rotation = static_cast<eos::game::construction::Rotation>(rotation);
  EOS_REQUIRE(controller.process(Command{action}));
}

void deliver(
    Controller &controller,
    std::size_t player,
    std::size_t station,
    std::size_t module,
    int count) {
  for (int i = 0; i < count; ++i)
    EOS_REQUIRE(controller.process(Command{Deliver{player, station, module, false}}));
}

// The first named body of a planet.
std::uint8_t firstBody(const Controller &controller, std::size_t planet) {
  std::uint8_t body = 0;
  while (queries::bodyName(controller.game().state().planets[planet], body).empty())
    ++body;
  return body;
}

// Two human players, five stations each, several classes.
Controller script() {
  SetupGame request;
  request.sponsors = request.ads = true; // Shuttles off: modules are bought on the spot
  request.mission = 2;
  request.seed = 7;
  request.players = {
      PlayerSetup{"A", PlayerKind::kHuman},
      PlayerSetup{"B", PlayerKind::kHuman},
      PlayerSetup{"C", PlayerKind::kComputer},
      PlayerSetup{"D", PlayerKind::kComputer}};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{request}));
  edit(controller, [](auto &state) {
    state.quarter = 5; // the new stations start with a start quarter that is not 0
    for (std::size_t p = 0; p < 2; ++p) {
      state.players[p].cash = Megacredits::from_ticks_unchecked(10000000);
      state.players[p].loans = Megacredits::from_ticks_unchecked(0);
      state.play.station_permits[p] = 10;
      for (auto &tech : state.technologies)
        tech.level_letter[p] = 'Z'; // Deliver needs the module's technology
    }
  });
  for (std::size_t p = 0; p < 2; ++p) {
    for (int slot = 1; slot < 5; ++slot)
      EOS_REQUIRE(controller.process(Command{NewStation{p, 2, 0}}));
  }
  for (std::size_t p = 0; p < 2; ++p) {
    const auto modular = indexOf(controller, p, 0);
    place(controller, p, modular, 0, 4, 4, 0);
    place(controller, p, modular, 1, 4, 6, 0);
    place(controller, p, modular, 2, 3, 4, 3);
  }

  // Player A: a Dry Dock (complete), a Hospital (part delivered), a Settlement (part),
  // a Space Colony moved to another body, a Cargoliner in flight.
  const auto dock = indexOf(controller, 0, 1);
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, dock, 9}}));
  const auto need = controller.game().state().module_definitions[28].cargo_needed;
  deliver(controller, 0, dock, 28, need);
  const auto hospital = indexOf(controller, 0, 2);
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, hospital, 8}}));
  deliver(controller, 0, hospital, 27, 3);
  const auto settlement = indexOf(controller, 0, 3);
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, settlement, 0x0A}}));
  // Deliver works in Low Earth only: deliver there, then back to the Moon.
  edit(controller, [settlement](auto &state) { state.stations[settlement].location = 0; });
  deliver(controller, 0, settlement, 29, 2);
  deliver(controller, 0, settlement, 30, 5);
  edit(controller, [settlement](auto &state) { state.stations[settlement].location = 3; });
  const auto colony = indexOf(controller, 0, 4);
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, colony, 0x0E}}));
  EOS_REQUIRE(controller.process(Command{MoveStation{0, colony, firstBody(controller, 3), 3}}));
  const auto liner = indexOf(controller, 0, 0);
  edit(controller, [liner](auto &state) {
    state.stations[liner].module_cells[0] = 38; // a Propulsion Unit, not Inactive
  });
  EOS_REQUIRE(controller.process(Command{ChooseClass{0, liner, 7}}));
  EOS_REQUIRE(controller.process(Command{LaunchCargoliner{0, liner, 3, firstBody(controller, 3)}}));
  EOS_REQUIRE(controller.process(Command{RenameStation{0, liner, "Nine chrs"}}));

  // Player B: an Explorer in flight (needs an own completed Dry Dock), a Fuel Depot, a
  // Hospital.
  const auto dockB = indexOf(controller, 1, 1);
  EOS_REQUIRE(controller.process(Command{ChooseClass{1, dockB, 9}}));
  deliver(controller, 1, dockB, 28, need);
  const auto explorer = indexOf(controller, 1, 2);
  EOS_REQUIRE(controller.process(Command{ChooseClass{1, explorer, 0x0F}}));
  edit(controller, [explorer](auto &state) {
    state.stations[explorer].complete = true;
    state.stations[explorer].delivery_counters[0] = 1;
    state.stations[explorer].delivery_counters[1] = 2;
    state.stations[explorer].delivery_counters[2] = 3;
    state.stations[explorer].delivery_counters[3] = 4;
  });
  EOS_REQUIRE(
      controller.process(Command{LaunchCargoliner{1, explorer, 4, firstBody(controller, 4)}}));
  const auto depot = indexOf(controller, 1, 3);
  EOS_REQUIRE(controller.process(Command{ChooseClass{1, depot, 0x13}}));
  const auto hospitalB = indexOf(controller, 1, 4);
  EOS_REQUIRE(controller.process(Command{ChooseClass{1, hospitalB, 8}}));
  deliver(controller, 1, hospitalB, 27, 1);
  EOS_REQUIRE(controller.process(Command{RenameStation{1, hospitalB, "Ward"}}));
  // Ore is only written by the settlement: set it directly.
  edit(controller, [settlement, hospitalB](auto &state) {
    state.stations[settlement].ore_units = 17;
    state.stations[hospitalB].ore_units = 3;
  });
  return controller;
}

std::string hex(const std::array<std::uint8_t, 144> &cells) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string text;
  for (const auto byte : cells) {
    text += kDigits[byte >> 4U];
    text += kDigits[byte & 0x0FU];
  }
  return text;
}

std::string row(const eos::model::Station &station) {
  std::array<std::uint8_t, 144> modules{};
  std::array<std::uint8_t, 144> states{};
  for (std::size_t cell = 0; cell < 144; ++cell) {
    modules[cell] = station.module_cells[cell];
    states[cell] = station.state_cells[cell];
  }
  std::ostringstream out;
  out << station.id.value() << '\t' << station.name << '\t' << int(station.station_class) << '\t'
      << station.complete << '\t' << int(station.start_quarter) << '\t' << int(station.owner)
      << '\t' << int(station.arrival) << '\t' << int(eos::model::raw(station.planet)) << '\t'
      << int(station.location) << '\t' << int(station.fuel) << '\t' << int(station.ore_units)
      << '\t';
  for (std::size_t k = 0; k < 4; ++k)
    out << (k ? "," : "") << int(station.delivery_counters[k]);
  out << '\t' << hex(modules) << '\t' << hex(states);
  return out.str();
}

constexpr const char *kHeader =
    "id\tname\tclass\tcomplete\tstart_quarter\towner\tarrival\tplanet\tlocation\tfuel\tore\t"
    "counters\tmodule_cells\tstate_cells";

} // namespace

int main(int argc, char **argv) {
  std::string path = __FILE__;
  path = path.substr(0, path.find_last_of("/\\") + 1) + "vectors/station-fields.tsv";
  const auto controller = script();
  std::vector<std::string> lines{kHeader};
  for (const auto &station : controller.game().state().stations)
    lines.push_back(row(station));

  if (argc == 2 && std::strcmp(argv[1], "--write") == 0) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    for (const auto &line : lines)
      out << line << '\n';
    EOS_REQUIRE(static_cast<bool>(out));
    std::cout << "wrote " << lines.size() - 1 << " rows\n";
    return 0;
  }

  std::ifstream in(path, std::ios::binary);
  std::vector<std::string> expected;
  for (std::string line; std::getline(in, line);)
    expected.push_back(line);
  EOS_REQUIRE(expected.size() == lines.size());
  for (std::size_t i = 0; i < lines.size(); ++i) {
    if (lines[i] != expected[i])
      std::cerr << "row " << i << "\n got: " << lines[i] << "\nwant: " << expected[i] << "\n";
    EOS_REQUIRE(lines[i] == expected[i]);
  }
  std::cout << "q_station_fields passed: " << lines.size() - 1 << " rows match\n";
  return 0;
}
