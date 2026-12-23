// OpenShuttles against the original's flight creation (P12 T23; activities.md R7, R9):
// every case of vectors/shuttle-schedule.tsv, then the command's rules in the port alone.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Shuttles.hpp"
#include "Require.hpp"
#include "replay/OriginalState.hpp"

namespace {

using namespace eos::checks::replay;
using eos::game::Command;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::OpenShuttles;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::PlayerType;

constexpr std::size_t kMission = 2; // "Shuttle!", the mission of root m02
constexpr std::size_t kLongMission = 6;
constexpr std::size_t kPlayerIndex = 0x0005, kWorkPlayer = 0xF000, kPlayers = 0x7200,
                      kPlayerSize = 0x280;

struct Case {
  std::string name;
  Ram before{};
  Ram after{};
};

std::vector<Case> readCases(const std::filesystem::path &path) {
  std::ifstream file(path);
  EOS_REQUIRE(static_cast<bool>(file));
  std::string line;
  EOS_REQUIRE(static_cast<bool>(std::getline(file, line))); // header
  std::vector<Case> cases;
  bool afterStarted = false;
  while (std::getline(file, line)) {
    std::vector<std::string> row;
    for (std::size_t start = 0;;) {
      const auto tab = line.find('\t', start);
      row.push_back(line.substr(start, tab - start));
      if (tab == std::string::npos)
        break;
      start = tab + 1;
    }
    EOS_REQUIRE(row.size() == 6);
    if (cases.empty() || cases.back().name != row[0]) {
      cases.push_back({row[0], {}, {}});
      afterStarted = false;
    }
    auto &current = cases.back();
    const bool after = row[1] == "after";
    EOS_REQUIRE(after || (row[1] == "before" && !afterStarted));
    if (after && !afterStarted) {
      current.after = current.before;
      afterStarted = true;
    }
    auto addr = static_cast<std::size_t>(std::stoul(row[2], nullptr, 16));
    for (std::size_t i = 0; i + 1 < row[3].size(); i += 2)
      (after ? current.after : current.before).at(addr++) =
          static_cast<std::uint8_t>(std::stoul(row[3].substr(i, 2), nullptr, 16));
  }
  return cases;
}

// The current player's record lives in the work buffer; op 65 does not write it back.
void overlayPlayer(Ram &ram) {
  const std::size_t p = ram[kPlayerIndex];
  EOS_REQUIRE(p < 4);
  std::copy_n(
      ram.begin() + kWorkPlayer,
      kPlayerSize,
      ram.begin() + static_cast<std::ptrdiff_t>(kPlayers + kPlayerSize * p));
}

eos::state::Blob saved(const eos::state::GameState &state) {
  const auto result = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(result));
  return result.blob;
}

// Compares the port's run of one case with the original; returns the bytes compared.
std::size_t replay(Case &c, std::size_t &flightsMade) {
  overlayPlayer(c.before);
  overlayPlayer(c.after);
  Bodies bodies;
  updateBodies(c.before, bodies);
  auto imported = importState(c.before, bodies);
  auto &state = imported.state;

  // A game to run the command in: a slot's kind follows its type, and an empty slot has
  // no name in a saved game.
  state.play.version = 1;
  state.play.mission = kMission;
  std::array<decltype(state.players[0].name), 4> names;
  for (std::size_t p = 0; p < 4; ++p) {
    auto &player = state.players[p];
    names[p] = player.name;
    const auto type = player.type;
    const auto kind = type == PlayerType::kEmpty ? PlayerKind::kEmpty
        : type == PlayerType::kComputer          ? PlayerKind::kComputer
                                                 : PlayerKind::kHuman;
    state.play.kinds[p] = static_cast<std::uint8_t>(kind);
    player.name.bytes.fill(0);
    if (kind != PlayerKind::kEmpty)
      player.name.bytes[0] = 'P';
  }
  Controller controller;
  EOS_REQUIRE(static_cast<bool>(controller.load(saved(state))));

  const std::size_t current = c.before[kPlayerIndex];
  const auto unchanged = controller.save().blob;
  const bool first = state.players[current].type == PlayerType::kHuman;
  const auto flightsBefore = controller.game().state().vehicles.size();
  EOS_REQUIRE(controller.process(Command{OpenShuttles{current}}).allowed == first);
  if (!first)
    EOS_REQUIRE(controller.save().blob == unchanged);
  flightsMade = controller.game().state().vehicles.size() - flightsBefore;

  Imported port{controller.game().state(), imported.scratch};
  for (std::size_t p = 0; p < 4; ++p)
    port.state.players[p].name = names[p];
  std::size_t compared = 0, differences = 0;
  for (const auto &cell : exportState(port)) {
    const auto original = originalByte(cell, c.after, bodies);
    EOS_REQUIRE(original.has_value());
    ++compared;
    const bool same = cell.flag ? (cell.value != 0) == (*original != 0) : cell.value == *original;
    if (!same && ++differences <= 8)
      std::cout << c.name << ": " << std::hex << cell.addr << std::dec << ' ' << cell.name
                << " port " << int(cell.value) << " original " << int(*original) << '\n';
  }
  EOS_REQUIRE(differences == 0);
  return compared;
}

void check_fixture() {
  const auto path =
      std::filesystem::path(__FILE__).parent_path() / "vectors" / "shuttle-schedule.tsv";
  auto cases = readCases(path);
  EOS_REQUIRE(cases.size() == 10);
  std::size_t total = 0;
  for (auto &c : cases) {
    std::size_t made = 0;
    const auto bytes = replay(c, made);
    total += bytes;
    std::cout << "shuttle-schedule " << c.name << ": " << made << " flights, " << bytes
              << " bytes equal\n";
  }
  std::cout << "q_shuttle_schedule: " << cases.size() << " cases, " << total << " bytes\n";
}

// Two humans, a computer and an empty slot.
SetupGame makeSetup(bool shuttles, std::uint16_t seed = 0, std::size_t mission = 0) {
  SetupGame setup;
  setup.mission = mission;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", PlayerKind::kHuman, {}};
  setup.players[2] = {"Cy", PlayerKind::kComputer, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  setup.shuttles = shuttles;
  setup.seed = seed;
  return setup;
}

void refused(Controller &controller, std::size_t player) {
  const auto before = controller.save().blob;
  EOS_REQUIRE(!controller.process(Command{OpenShuttles{player}}));
  EOS_REQUIRE(controller.save().blob == before);
}

void open(Controller &controller, std::size_t player) {
  EOS_REQUIRE(!eos::game::queries::shuttlesOpened(controller.game(), player));
  EOS_REQUIRE(controller.process(Command{OpenShuttles{player}}));
  EOS_REQUIRE(eos::game::queries::shuttlesOpened(controller.game(), player));
}

void check_command() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  const auto &state = controller.game().state();
  EOS_REQUIRE(state.quarter == 1);
  EOS_REQUIRE(state.vehicles.empty());

  refused(controller, 2); // computer
  refused(controller, 3); // empty
  refused(controller, 4); // no such player
  open(controller, 0);
  EOS_REQUIRE(state.vehicles.size() == 8);
  refused(controller, 0);
  open(controller, 1);
  EOS_REQUIRE(state.vehicles.size() == 16);
  EOS_REQUIRE(std::is_sorted(
      state.vehicles.begin(), state.vehicles.end(), [](const auto &a, const auto &b) {
        return a.launch_quarter < b.launch_quarter;
      }));

  // Saved after opening and loaded: no second creation.
  Controller loaded;
  EOS_REQUIRE(static_cast<bool>(loaded.load(controller.save().blob)));
  EOS_REQUIRE(loaded.save().blob == controller.save().blob);
  refused(loaded, 0);
  refused(loaded, 1);

  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  const auto count = state.vehicles.size();
  open(controller, 0);
  EOS_REQUIRE(state.vehicles.size() > count);

  Controller off;
  EOS_REQUIRE(off.process(Command{makeSetup(false)}));
  refused(off, 0);
}

// The flights and the random stream depend on who opens the screen.
void check_seed() {
  Controller opened, closed, again;
  for (auto *controller : {&opened, &closed, &again})
    EOS_REQUIRE(controller->process(Command{makeSetup(true, 7)}));
  EOS_REQUIRE(opened.save().blob == closed.save().blob);
  open(opened, 0);
  open(again, 0);
  EOS_REQUIRE(opened.game().state().random.state() != closed.game().state().random.state());
  EOS_REQUIRE(opened.save().blob == again.save().blob);
}

void check_later_quarters() {
  Controller controller;
  // Mission 0 ends before quarter 10.
  EOS_REQUIRE(controller.process(Command{makeSetup(true, 0, kLongMission)}));
  const auto &state = controller.game().state();
  while (state.quarter < 10) {
    open(controller, 0);
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  }
  open(controller, 0);
  const auto flights = eos::game::queries::flights(controller.game(), 0);
  EOS_REQUIRE(std::any_of(
      flights.begin(), flights.end(), [](const auto &flight) { return flight.loadable; }));
  std::cout << "quarter " << int(state.quarter) << ": " << flights.size() << " flights\n";
}

// Four persons of a Rebalanced game, in which all move at the same time.
SetupGame makeSameTime(std::uint16_t seed) {
  auto setup = makeSetup(true, seed);
  setup.players[2].kind = PlayerKind::kHuman;
  setup.players[3] = {"Dee", PlayerKind::kHuman, {}};
  setup.rebalanced = true;
  return setup;
}

eos::state::GameState loadedState(const Controller &controller) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  return state;
}

// The player loads the module onto the flight until the game refuses; how many loads it took.
std::size_t
fill(Controller &controller, std::size_t player, std::size_t flight, std::size_t module) {
  std::size_t loads = 0;
  while (controller.process(Command{eos::game::LoadShuttle{player, flight, module}}))
    ++loads;
  return loads;
}

// Every player has the whole cargo space of a flight, less what an outside user took.
void check_own_space() {
  namespace queries = eos::game::queries;
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSameTime(3)}));
  const auto &state = controller.game().state();
  EOS_REQUIRE(state.quarter == 1 && state.vehicles.size() == 8);

  // A look marks itself and changes nothing else: no flight, no random number.
  for (std::size_t p = 0; p < 4; ++p) {
    auto expected = loadedState(controller);
    expected.players[p].type = PlayerType::kHumanOpenedShuttles;
    open(controller, p);
    const auto blob = eos::state::save(expected);
    EOS_REQUIRE(static_cast<bool>(blob) && controller.save().blob == blob.blob);
  }

  // The cheapest module of one ton that needs no technology: all four fill the first flight.
  std::size_t kModule = state.module_definitions.size();
  for (std::size_t m = 0; m < state.module_definitions.size(); ++m) {
    const auto &module = state.module_definitions[m];
    if (module.mass == 1 && module.prerequisite_technology == 0xFF &&
        (kModule == state.module_definitions.size() ||
         module.purchase_price.ticks() < state.module_definitions[kModule].purchase_price.ticks()))
      kModule = m;
  }
  EOS_REQUIRE(kModule < state.module_definitions.size());
  const auto space = queries::flights(controller.game(), 0).front().freeTons;
  EOS_REQUIRE(space == state.vehicle_definitions[state.vehicles[0].type].cargo_slots);
  const auto before = controller.save().blob;
  for (std::size_t p = 0; p < 4; ++p) {
    EOS_REQUIRE(queries::flights(controller.game(), p).front().freeTons == space);
    EOS_REQUIRE(fill(controller, p, 0, kModule) == space);
    const auto flight = queries::flights(controller.game(), p).front();
    EOS_REQUIRE(flight.freeTons == 0 && flight.ownCargo == space);
  }
  EOS_REQUIRE(state.vehicles[0].loads.size() == 4 * space);

  // Saved before and after the loads the game plays on the same.
  Controller early, late;
  EOS_REQUIRE(static_cast<bool>(early.load(before)));
  EOS_REQUIRE(static_cast<bool>(late.load(controller.save().blob)));
  EOS_REQUIRE(late.save().blob == controller.save().blob);
  for (std::size_t p = 0; p < 4; ++p)
    EOS_REQUIRE(fill(early, p, 0, kModule) == space);
  EOS_REQUIRE(early.save().blob == controller.save().blob);

  // No state holds more for a player than the free tons.
  auto over = loadedState(controller);
  over.vehicles[0].loads.push_back({3, static_cast<std::uint8_t>(kModule)});
  EOS_REQUIRE(eos::state::validate(over) != eos::state::StateError::kNone);

  for (auto *game : {&controller, &late})
    EOS_REQUIRE(game->process(Command{NextQuarter{}}));
  EOS_REQUIRE(late.save().blob == controller.save().blob);
  for (std::size_t p = 0; p < 4; ++p)
    EOS_REQUIRE(state.players[p].ready_stock[kModule] == space);
  // The new quarter's flights were made with it.
  EOS_REQUIRE(std::any_of(state.vehicles.begin(), state.vehicles.end(), [&](const auto &flight) {
    return flight.launch_quarter == state.quarter + 3;
  }));

  // A flight that an outside user took has as much room for everybody.
  std::size_t taken = 0;
  for (unsigned quarter = 0; quarter < 6 && taken == 0; ++quarter) {
    for (const auto &flight : queries::flights(controller.game(), 0)) {
      if (!flight.loadable || state.vehicles[flight.index].cargo_owner[0] < 5)
        continue;
      for (std::size_t p = 0; p < 4; ++p) {
        const auto seen = queries::flights(controller.game(), p)[flight.index];
        EOS_REQUIRE(seen.freeTons == flight.freeTons && seen.ownCargo == 0);
        EOS_REQUIRE(
            seen.freeTons <
            state.vehicle_definitions[state.vehicles[flight.index].type].cargo_slots);
      }
      ++taken;
    }
    if (taken == 0)
      EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  }
  EOS_REQUIRE(taken != 0);
}

} // namespace

int main() {
  check_own_space();
  check_fixture();
  check_command();
  check_seed();
  check_later_quarters();
  return 0;
}
