// The computer player's turn (P12 T16; kb/notes/opponents.md section 3): the two deliberate
// differences from the original (D6) and the anchor-only grid. And the levels the port adds
// (P14), with Average to Advanced in the missions with a goal (P14 T12, with Shuttles on T10).
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../data/generated/computer_plans.hpp"
#include "../game/Controller.hpp"
#include "../game/activities/Activities.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
#include "Parallel.hpp"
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

// Skilled takes the whole loan room before the last three quarters, not after.
void skilledBorrows() {
  auto state = stateOf(start());
  EOS_REQUIRE(state.mission.quarter_limit == 8);
  for (const std::uint8_t quarter : {5, 6}) {
    for (const auto level :
         {ComputerLevel::kNovice, ComputerLevel::kAverage, ComputerLevel::kSkilled}) {
      auto copy = state;
      copy.quarter = quarter;
      const auto room = eos::game::finance::lastQuarter(copy, kComputer).loanRoom.ticks();
      const auto before = copy.players[kComputer].loans.ticks();
      EOS_REQUIRE(room > 0);
      levelTurn(copy, level);
      const bool borrows = level == ComputerLevel::kSkilled && quarter == 5;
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
    levelTurn(state, ComputerLevel::kAverage);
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

// Without a time limit Average and Skilled give the Novice state (here in a mission without a
// goal).
void noLimitIsNovice() {
  auto novice = stateOf(start());
  novice.mission.quarter_limit = 0;
  auto average = novice;
  auto skilled = novice;
  for (int quarter = 1; quarter <= 4; ++quarter) {
    novice.quarter = average.quarter = skilled.quarter = static_cast<std::uint8_t>(quarter);
    levelTurn(novice, ComputerLevel::kNovice);
    levelTurn(average, ComputerLevel::kAverage);
    levelTurn(skilled, ComputerLevel::kSkilled);
    const auto expected = eos::state::save(novice);
    EOS_REQUIRE(static_cast<bool>(expected));
    EOS_REQUIRE(eos::state::save(average).blob == expected.blob);
    EOS_REQUIRE(eos::state::save(skilled).blob == expected.blob);
  }
}

constexpr std::size_t kDryDockMission = 1;
constexpr std::size_t kMarsRescue = 3;
constexpr std::uint8_t kDryDock = 9; // station class

// A person who does nothing and one computer at the level, the options as the New Game form
// offers them.
Controller
startLevel(std::size_t mission, unsigned seed, ComputerLevel level, bool shuttles = false) {
  SetupGame setup;
  setup.mission = mission;
  setup.seed = static_cast<std::uint16_t>(seed);
  const auto flags = eos::game::missionRuleDefaults(mission);
  setup.shuttles = shuttles;
  setup.sponsors = flags.sponsors;
  setup.ads = flags.ads;
  setup.ownTechnologySpread = true;
  setup.rebalanced = true;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[kComputer] = {"Bob", PlayerKind::kComputer, {}, level};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  return controller;
}

eos::state::Blob blobOf(const eos::state::GameState &state) {
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  return saved.blob;
}

// In a mission with a goal Average and Skilled get one or two habits, as an Expert does, and none
// in the other missions; Advanced gets them in every mission and Novice in none; with Shuttles on
// as without (user decision, 2026-12-23).
void habitsAtNewGame(bool shuttles) {
  for (std::size_t mission = 0; mission < 7; ++mission) {
    const bool goal = mission == 1 || (mission >= kMarsRescue && mission <= 5);
    EOS_REQUIRE(opponents::computersSeekGoal(mission) == goal);
    for (const auto level :
         {ComputerLevel::kNovice,
          ComputerLevel::kAverage,
          ComputerLevel::kSkilled,
          ComputerLevel::kAdvanced}) {
      const auto state = startLevel(mission, 2, level, shuttles).game().state();
      std::size_t habits = 0;
      for (unsigned mask = state.play.experts[kComputer].habits; mask != 0; mask >>= 1U)
        habits += mask & 1U;
      if (level == ComputerLevel::kAdvanced || (goal && level != ComputerLevel::kNovice))
        EOS_REQUIRE(habits == 1 || habits == 2);
      else
        EOS_REQUIRE(habits == 0);
    }
  }
}

// With Shuttles on Average fills at most 85 % of its cargo space of each coming quarter, Skilled
// and Advanced 95 %, rounded up to a ton. Whether a turn filled one up to there and left space.
bool leavesCargoSpace(const eos::state::GameState &state, ComputerLevel level) {
  const std::size_t percent = level == ComputerLevel::kAverage ? 85 : 95;
  bool limited = false;
  for (int quarter = state.quarter + 1; quarter <= state.quarter + 3; ++quarter) {
    std::size_t loaded = 0;
    std::size_t space = 0;
    for (const auto &flight : state.vehicles) {
      if (flight.launch_quarter != quarter)
        continue;
      space += eos::game::activities::freeTons(state, flight, kComputer);
      for (const auto module : eos::game::activities::cargoOf(flight, kComputer))
        loaded += state.module_definitions[module].mass;
    }
    space += loaded;
    const std::size_t most = (percent * space + 99) / 100;
    EOS_REQUIRE(loaded <= most);
    limited = limited || (loaded == most && most < space);
  }
  return limited;
}

constexpr std::array kLevelNames{"Novice", "Average", "Skilled", "Advanced", "Expert"};

// Whole games of 40 quarters in the Dry Dock mission: most build the Dry Dock and no turn fails.
// Average takes no loan, and before it buys anything it repays what the settlement lent it when the
// operating costs exceeded its cash: it owes nothing after any of its turns, unless that is more
// than the half of its money that it spends, and then the whole half goes to the loan. From quarter
// 2 on, a turn leaves at least half of the money that the computer had before it in its savings,
// at Advanced a fourth; with Shuttles on, where the money of the start lasts for two quarters, from
// quarter 3 on.
void workTowardsTheGoal() {
  constexpr unsigned kGames = 10;
  struct Case {
    ComputerLevel level;
    bool shuttles;
  };
  static constexpr std::array cases{
      Case{ComputerLevel::kAverage, true},
      Case{ComputerLevel::kSkilled, true},
      Case{ComputerLevel::kAdvanced, true},
      Case{ComputerLevel::kAverage, false},
      Case{ComputerLevel::kSkilled, false},
      Case{ComputerLevel::kAdvanced, false}};
  std::array<std::atomic<unsigned>, cases.size()> built{};
  std::array<std::atomic<unsigned>, cases.size()> limited{};
  eos::checks::inParallel(cases.size() * kGames, [&](unsigned index) {
    const auto [level, shuttles] = cases[index / kGames];
    auto controller = startLevel(kDryDockMission, 1 + index % kGames, level, shuttles);
    const auto &game = controller.game();
    while (game.phase() == eos::game::Phase::kPlayerTurn && game.state().quarter <= 40) {
      auto state = game.state();
      const auto &owner = state.players[kComputer];
      const std::uint64_t money = std::uint64_t{owner.cash.ticks()} + owner.savings.ticks();
      const std::uint64_t half = money / 2;
      const std::uint64_t kept = level == ComputerLevel::kAdvanced ? money / 4 : half;
      const std::uint64_t loans = owner.loans.ticks();
      levelTurn(state, level);
      EOS_REQUIRE(state.play.experts[kComputer].failed_turns == 0);
      if (state.quarter >= (shuttles ? 3 : 2))
        EOS_REQUIRE(owner.savings.ticks() >= kept);
      if (level == ComputerLevel::kAverage)
        EOS_REQUIRE(owner.loans.ticks() == (loans > money - half ? loans - (money - half) : 0));
      if (shuttles && leavesCargoSpace(state, level))
        ++limited[index / kGames];
      EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
      EOS_REQUIRE(eos::state::validate(game.state()) == eos::state::StateError::kNone);
      EOS_REQUIRE(game.state().play.experts[kComputer].failed_turns == 0);
    }
    for (const auto &station : game.state().stations) {
      if (station.owner == kComputer && station.station_class == kDryDock && station.complete) {
        ++built[index / kGames];
        break;
      }
    }
  });
  for (std::size_t i = 0; i < cases.size(); ++i) {
    std::cout << kLevelNames[static_cast<std::size_t>(cases[i].level)]
              << (cases[i].shuttles ? " with Shuttles" : "") << " builds the Dry Dock in "
              << built[i] << " of " << kGames << " games";
    if (cases[i].shuttles)
      std::cout << ", stops at its share of the cargo space in " << limited[i] << " turns";
    std::cout << '\n';
    EOS_REQUIRE(built[i] > kGames / 2);
    EOS_REQUIRE((limited[i] > 0) == cases[i].shuttles);
  }
}

struct GoalGame {
  std::size_t mission;
  bool shuttles;
};
constexpr std::array kGoalGames{
    GoalGame{kDryDockMission, false},
    GoalGame{kMarsRescue, false},
    GoalGame{kDryDockMission, true},
    GoalGame{kMarsRescue, true}};

// A game that is saved and loaded before every Next Quarter goes on as one that is not.
void savedGameGoesOn() {
  for (const auto &[mission, shuttles] : kGoalGames) {
    for (const auto level :
         {ComputerLevel::kAverage, ComputerLevel::kSkilled, ComputerLevel::kAdvanced}) {
      auto kept = startLevel(mission, 5, level, shuttles);
      auto loaded = kept;
      for (int quarter = 1; quarter <= 8; ++quarter) {
        Controller fresh;
        EOS_REQUIRE(static_cast<bool>(fresh.load(loaded.save().blob)));
        EOS_REQUIRE(fresh.process(Command{eos::game::NextQuarter{}}));
        loaded = fresh;
        EOS_REQUIRE(kept.process(Command{eos::game::NextQuarter{}}));
        EOS_REQUIRE(kept.save().blob == loaded.save().blob);
      }
      EOS_REQUIRE(kept.game().state().play.experts[kComputer].failed_turns == 0);
    }
  }
}

// A turn that cannot be played is the level's own turn, the one of the missions without a goal, for
// Advanced that of Skilled, and is counted.
void failedGoalTurn() {
  constexpr std::size_t kCorner = Station::kCellCount - 1;
  for (const auto &[mission, shuttles] : kGoalGames) {
    for (const auto level :
         {ComputerLevel::kAverage, ComputerLevel::kSkilled, ComputerLevel::kAdvanced}) {
      auto controller = startLevel(mission, 4, level, shuttles);
      for (int quarter = 1; quarter <= 3; ++quarter)
        EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
      auto state = controller.game().state();
      std::size_t first = 0;
      while (state.stations.at(first).owner != kComputer)
        ++first;
      // A module that reaches beyond the grid.
      EOS_REQUIRE(state.stations[first].module_cells[kCorner] == Station::kEmptyCell);
      state.stations[first].module_cells[kCorner] = 0;
      auto own = state;
      own.play.mission = 2;
      levelTurn(state, level);
      levelTurn(own, level == ComputerLevel::kAdvanced ? ComputerLevel::kSkilled : level);
      own.play.mission = static_cast<std::uint8_t>(mission);
      ++own.play.experts[kComputer].failed_turns;
      EOS_REQUIRE(blobOf(state) == blobOf(own));
    }
  }
}

// With Shuttles on Mars Rescue lasts 32 quarters, so Average and Skilled work towards its goal
// there too (user decision, 2026-12-23): their turn is not the one of the missions without a goal,
// and nothing is counted as failed.
void marsRescueWithShuttles() {
  for (const auto level : {ComputerLevel::kAverage, ComputerLevel::kSkilled}) {
    auto controller = startLevel(kMarsRescue, 4, level, true);
    for (int quarter = 1; quarter <= 5; ++quarter) {
      auto state = controller.game().state();
      auto own = state;
      own.play.mission = 2;
      levelTurn(state, level);
      levelTurn(own, level);
      own.play.mission = kMarsRescue;
      EOS_REQUIRE(state.play.experts[kComputer].failed_turns == 0);
      EOS_REQUIRE(blobOf(state) != blobOf(own));
      EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
    }
  }
}

// In the missions without a goal Average stays the Novice turn with the same draws, then the uses:
// same modules, same cash and same random numbers, and nothing remembered.
void noGoalAsBefore() {
  for (const std::size_t mission : {0, 2, 6}) {
    auto controller = startLevel(mission, 3, ComputerLevel::kAverage);
    for (int quarter = 1; quarter <= 4; ++quarter) {
      auto novice = controller.game().state();
      auto average = novice;
      levelTurn(novice, ComputerLevel::kNovice);
      levelTurn(average, ComputerLevel::kAverage);
      EOS_REQUIRE(average.random.state() == novice.random.state());
      EOS_REQUIRE(average.players[kComputer].cash == novice.players[kComputer].cash);
      EOS_REQUIRE(average.players[kComputer].savings == novice.players[kComputer].savings);
      EOS_REQUIRE(average.stations.size() == novice.stations.size());
      for (std::size_t i = 0; i < novice.stations.size(); ++i)
        EOS_REQUIRE(average.stations[i].module_cells == novice.stations[i].module_cells);
      EOS_REQUIRE(average.play.experts[kComputer].expected == 0);
      EOS_REQUIRE(average.play.experts[kComputer].habits == 0);
      EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
    }
  }
}

} // namespace

int main() {
  finishedAtOnce();
  finishedOverQuarters();
  oddsHeld();
  humanBuildsBesideComputer();
  skilledBorrows();
  researchAtTheEnd();
  noLimitIsNovice();
  habitsAtNewGame(false);
  habitsAtNewGame(true);
  workTowardsTheGoal();
  savedGameGoesOn();
  failedGoalTurn();
  marsRescueWithShuttles();
  noGoalAsBefore();
  std::cout << "q_computer_player: 13 cases passed\n";
  return 0;
}
