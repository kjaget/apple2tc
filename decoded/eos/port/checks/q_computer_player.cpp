// The computer player's turn (P12 T16; kb/notes/opponents.md section 3): the two deliberate
// differences from the original (D6) and the anchor-only grid.
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../data/generated/computer_plans.hpp"
#include "../game/Controller.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::Megacredits;
using eos::model::Station;
namespace opponents = eos::game::opponents;

constexpr std::size_t kComputer = 1;
constexpr std::size_t kLongPlan = 7; // 69 modules
constexpr std::size_t kBuilt = 64;

class StateRandom final : public eos::model::RandomSource {
public:
  explicit StateRandom(eos::state::GameState &state) : state_(state) {}
  std::uint32_t next(std::uint32_t ceiling, const char *) override {
    return state_.random.draw(ceiling);
  }

private:
  eos::state::GameState &state_;
};

Controller start() {
  SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[kComputer] = {"Bob", PlayerKind::kComputer, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  return controller;
}

eos::state::GameState stateOf(const Controller &controller) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  return state;
}

const Station *stationAt(const eos::state::GameState &state, std::size_t slot) {
  for (const auto &station : state.stations) {
    if (station.id.value() == kComputer * 32 + slot)
      return &station;
  }
  return nullptr;
}

const eos::data::PlanModule &part(std::size_t entry) {
  return eos::data::kComputerPlanModules[eos::data::kComputerPlans[kLongPlan].first + entry];
}

std::size_t occupied(const Station &station) {
  std::size_t count = 0;
  for (const auto cell : station.module_cells)
    count += cell != Station::kEmptyCell ? 1 : 0;
  return count;
}

// A game in which the computer's slot 0 holds the long plan with 64 modules paid.
eos::state::GameState longStation() {
  auto state = stateOf(start());
  Station station;
  station.id = eos::model::StationId(kComputer * 32);
  station.name = "E 200";
  station.owner = kComputer;
  station.planet = eos::model::PlanetId::kEarth;
  station.computer_plan = kLongPlan;
  station.computer_build_step = 2 * kBuilt;
  for (std::size_t entry = 0; entry < kBuilt; ++entry) {
    station.module_cells[part(entry).cell] = part(entry).module;
    station.state_cells[part(entry).cell] =
        static_cast<std::uint8_t>((part(entry).module >= 9 ? 0x10 : 0) | part(entry).rotation);
  }
  state.stations.clear();
  state.stations.push_back(station);
  state.quarter = 10;
  return state;
}

std::uint32_t price(const eos::state::GameState &state, std::size_t entry) {
  return state.module_definitions[part(entry).module].purchase_price.ticks();
}

void turn(eos::state::GameState &state, std::uint32_t cash) {
  state.players[kComputer].cash = Megacredits::from_ticks_unchecked(cash);
  StateRandom rng(state);
  opponents::playComputerTurn(state, kComputer, rng);
}

// (i) and (iv): with money, the rest of the plan is built and the station is finished.
void finishedAtOnce() {
  const auto &plan = eos::data::kComputerPlans[kLongPlan];
  EOS_REQUIRE(plan.count == 69);
  auto state = longStation();
  turn(state, 1000000);
  const auto *station = stationAt(state, 0);
  EOS_REQUIRE(station->computer_build_step == 0xFF);
  EOS_REQUIRE(occupied(*station) == plan.count); // anchors only: one cell per module
  for (std::size_t entry = 0; entry < plan.count; ++entry)
    EOS_REQUIRE(station->module_cells[part(entry).cell] == part(entry).module);
  const auto modules = station->module_cells;
  turn(state, 1000000);
  EOS_REQUIRE(stationAt(state, 0)->module_cells == modules);
  EOS_REQUIRE(stationAt(state, 0)->computer_build_step == 0xFF);
  EOS_REQUIRE(stationAt(state, 1) != nullptr);
}

// (ii): one module a quarter, past step $80.
void finishedOverQuarters() {
  const auto count = eos::data::kComputerPlans[kLongPlan].count;
  auto state = longStation();
  for (std::size_t entry = kBuilt; entry < count; ++entry) {
    turn(state, price(state, entry));
    const auto *station = stationAt(state, 0);
    EOS_REQUIRE(occupied(*station) == entry + 1);
    EOS_REQUIRE(station->computer_build_step == (entry + 1 == count ? 0xFF : 2 * (entry + 1)));
    EOS_REQUIRE(stationAt(state, 1) == nullptr);
    ++state.quarter;
  }
  turn(state, 1000000);
  EOS_REQUIRE(occupied(*stationAt(state, 0)) == count);
  EOS_REQUIRE(stationAt(state, 1) != nullptr);
}

// (iii)
void oddsHeld() {
  EOS_REQUIRE(opponents::computerStatusOdds(64) == 70);
  EOS_REQUIRE(opponents::computerStatusOdds(65) == 70);
  EOS_REQUIRE(opponents::computerStatusOdds(255) == 70);
}

// The anchor-only stations of a computer player do not stop a human from building.
void humanBuildsBesideComputer() {
  auto controller = start();
  EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
  const auto built = stateOf(controller);
  EOS_REQUIRE(stationAt(built, 0) != nullptr && occupied(*stationAt(built, 0)) > 0);
  // Every player starts with an empty station in slot 0.
  std::size_t mine = 0;
  while (built.stations[mine].owner != 0)
    ++mine;
  eos::game::PlaceModule place;
  place.player = 0;
  place.station = mine;
  place.module = 0;
  place.row = 5;
  place.column = 5;
  EOS_REQUIRE(controller.process(Command{place}));
}

using opponents::ComputerLevel;

void levelTurn(eos::state::GameState &state, ComputerLevel level) {
  StateRandom rng(state);
  opponents::playComputerLevel(state, kComputer, level, rng);
}

// Hard takes the whole loan room before the last three quarters, not after.
void hardBorrows() {
  auto state = stateOf(start());
  EOS_REQUIRE(state.mission.quarter_limit == 8);
  for (const std::uint8_t quarter : {5, 6}) {
    for (const auto level : {ComputerLevel::kEasy, ComputerLevel::kNormal, ComputerLevel::kHard}) {
      auto copy = state;
      copy.quarter = quarter;
      const auto room = eos::game::finance::lastQuarter(copy, kComputer).loanRoom.ticks();
      const auto before = copy.players[kComputer].loans.ticks();
      EOS_REQUIRE(room > 0);
      levelTurn(copy, level);
      const bool borrows = level == ComputerLevel::kHard && quarter == 5;
      EOS_REQUIRE(copy.players[kComputer].loans.ticks() == before + (borrows ? room : 0));
    }
  }
}

// 8 quarters: commerce up to quarter 6, research (the last 8 * 35 / 100 = 2) from quarter 7.
void researchAtTheEnd() {
  for (const std::uint8_t quarter : {6, 7}) {
    auto state = longStation();
    state.mission.quarter_limit = 8;
    state.quarter = quarter;
    state.players[kComputer].cash = Megacredits::from_ticks_unchecked(1000000);
    levelTurn(state, ComputerLevel::kNormal);
    const auto &station = *stationAt(state, 0);
    std::size_t modules = 0;
    for (std::size_t cell = 0; cell < Station::kCellCount; ++cell) {
      const std::size_t m = station.module_cells[cell];
      if (m < 9 || m > 26)
        continue;
      ++modules;
      EOS_REQUIRE((station.state_cells[cell] >> 4U) == (quarter == 7 ? 0 : 1));
    }
    EOS_REQUIRE(modules > 0);
  }
}

// Without a time limit Normal and Hard give the Easy state.
void noLimitIsEasy() {
  auto easy = stateOf(start());
  easy.mission.quarter_limit = 0;
  auto normal = easy;
  auto hard = easy;
  for (int quarter = 1; quarter <= 4; ++quarter) {
    easy.quarter = normal.quarter = hard.quarter = static_cast<std::uint8_t>(quarter);
    levelTurn(easy, ComputerLevel::kEasy);
    levelTurn(normal, ComputerLevel::kNormal);
    levelTurn(hard, ComputerLevel::kHard);
    const auto expected = eos::state::save(easy);
    EOS_REQUIRE(static_cast<bool>(expected));
    EOS_REQUIRE(eos::state::save(normal).blob == expected.blob);
    EOS_REQUIRE(eos::state::save(hard).blob == expected.blob);
  }
}

} // namespace

int main() {
  finishedAtOnce();
  finishedOverQuarters();
  oddsHeld();
  humanBuildsBesideComputer();
  hardBorrows();
  researchAtTheEnd();
  noLimitIsEasy();
  std::cout << "q_computer_player: 7 cases passed\n";
  return 0;
}
