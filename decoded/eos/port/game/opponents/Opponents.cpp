#include "Opponents.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../data/generated/computer_plans.hpp"
#include "../Controller.hpp"
#include "../activities/ShuttleSchedule.hpp"
#include "../commands/Common.hpp"
#include "../finance/LastQuarter.hpp"
#include "expert/Strategist.hpp"

namespace eos::game::opponents {
namespace {

using eos::model::Megacredits;
using eos::model::Player;
using eos::model::Station;

constexpr std::size_t kStationsPerPlayer = 32;
constexpr std::size_t kFirstResearchModule = 9; // the Commerce modules, 9-26
constexpr std::size_t kLastResearchModule = 26;
constexpr std::size_t kTechnologyCount = 16;
constexpr std::uint8_t kPlanEnd = 0xFF; // the end mark, also the finished step
constexpr std::uint8_t kEarth = 2;
constexpr std::uint8_t kInactiveUse = 2;
constexpr std::uint8_t kCargolinerClass = 7;
constexpr std::uint8_t kModularClass = 0x20;

// Signed test of an unsigned difference, as the original's bit 31.
bool negative(std::uint32_t value) {
  return (value & 0x80000000U) != 0;
}

std::uint32_t cashOf(const Player &player) {
  return player.cash.ticks();
}

void setCash(Player &player, std::uint32_t ticks) {
  player.cash = Megacredits::from_ticks_unchecked(ticks);
}

// The index in state.stations of the station in the player's slot, or size() if the slot
// is unused.
std::size_t findStation(const eos::state::GameState &state, std::size_t id) {
  std::size_t i = 0;
  while (i < state.stations.size() && state.stations[i].id.value() != id)
    ++i;
  return i;
}

// The plan for a new station (opponents.md section 3, step 3c-3d, `$E643-$E685`): from a
// drawn technology on, the first whose demand did not fall and is at least 210.0; with
// none, the drawn one, but with the demand change of the last one tested.
std::uint8_t choosePlan(const eos::state::GameState &state, eos::model::RandomSource &rng) {
  const std::size_t first = rng.next(kTechnologyCount, "computer:technology");
  std::size_t chosen = first;
  std::uint32_t change = 0;
  for (std::size_t n = 0; n < kTechnologyCount; ++n) {
    const std::size_t t = (first + n) % kTechnologyCount;
    const auto &technology = state.technologies[t];
    change = technology.demand - technology.demand_previous;
    if (!negative(change) && !negative(technology.demand - 2100U)) {
      chosen = t;
      break;
    }
  }
  return (change & 1U) == 0 ? eos::data::kComputerPlanEven[chosen]
                            : eos::data::kComputerPlanOdd[chosen];
}

// A computer plays by the shuttle rule in a Rebalanced game with Shuttles on. In every other
// game it ignores the shuttles, as in the original.
bool usesShuttles(const eos::state::GameState &state) {
  return state.play.rebalanced && state.play.shuttles;
}

// Whether the station is one of an Expert player: it has a class, but no plan was begun on it.
bool ofExpert(const Station &station) {
  return station.computer_build_step == 0 && station.station_class != 0;
}

// Steps 2 and 3a-3d: the station the computer builds, the first one in its slots that is not
// finished, with its plan. Null when every slot is finished or the station's plan does not
// exist. When it plays the failed turn of an Expert, it leaves the Expert's stations alone.
Station *
openStation(eos::state::GameState &state, std::size_t player, eos::model::RandomSource &rng) {
  std::size_t slot = 0;
  std::size_t index = state.stations.size();
  for (; slot < kStationsPerPlayer; ++slot) {
    index = findStation(state, player * kStationsPerPlayer + slot);
    // Deliberate difference (D6): a station is finished only at the end mark. The
    // original skips every step byte with bit 7 set (`$E61B` BPL; opponents.md section 3,
    // "Step byte quirk"), so a 69-module station never gets modules 64-68 later.
    if (index == state.stations.size() ||
        (state.stations[index].computer_build_step != kPlanEnd && !ofExpert(state.stations[index])))
      break;
  }
  if (slot == kStationsPerPlayer)
    return nullptr;

  if (index == state.stations.size()) {
    Station record;
    record.id =
        eos::model::StationId(static_cast<std::uint16_t>(player * kStationsPerPlayer + slot));
    state.stations.push_back(std::move(record));
  }
  auto &station = state.stations[index];
  // A new station, or one whose first module was never paid (`$E643-$E6BE`). By the shuttle
  // rule a station keeps its plan while its first modules are on the way; the name tells
  // that it has one.
  if (station.computer_build_step == 0 && (!usesShuttles(state) || station.name.empty())) {
    station.computer_plan = choosePlan(state, rng);
    station.owner = static_cast<std::uint8_t>(player);
    station.planet = static_cast<eos::model::PlanetId>(kEarth);
    station.name = {'E', ' ', static_cast<char>('1' + player), '0', static_cast<char>('0' + slot)};
  }
  if (station.computer_plan >= eos::data::kComputerPlans.size())
    return nullptr; // a loaded state with no such plan
  return &station;
}

// Puts the next module of the plan on the station; the caller has paid for it.
void placeNext(Player &owner, Station &station, const eos::data::PlanModule &part) {
  station.module_cells[part.cell] = part.module;
  station.state_cells[part.cell] =
      static_cast<std::uint8_t>((part.module >= kFirstResearchModule ? 0x10U : 0U) | part.rotation);
  owner.module_count[part.module] = static_cast<std::uint16_t>(owner.module_count[part.module] + 1);
  station.computer_build_step = static_cast<std::uint8_t>(station.computer_build_step + 2);
}

// The flight of the quarter with the least free space that still takes `mass` tons.
eos::model::VehicleState *tightestFlight(
    eos::state::GameState &state,
    std::uint8_t quarter,
    std::size_t player,
    std::size_t mass) {
  eos::model::VehicleState *best = nullptr;
  std::size_t bestFree = 0;
  for (auto &flight : state.vehicles) {
    if (flight.launch_quarter != quarter)
      continue;
    const auto free = activities::freeTons(state, flight, player);
    if (free >= mass && (best == nullptr || free < bestFree)) {
      best = &flight;
      bestFree = free;
    }
  }
  return best;
}

// The shuttle rule: loads the next modules of the station's plan on the flights of the coming
// quarter, in order, paying at loading time as a person does (activities.md R8). Stops at the
// first module that no flight takes or the cash cannot pay. No technology test, as in step 3e.
void loadPlan(eos::state::GameState &state, std::size_t player, const Station &station) {
  // The computer's one look at the schedule in its turn: it adds its own flights, as each
  // person's first look in a quarter does (activities.md R7). Runs at most once in a turn; a
  // computer with nothing left to build does not get here and makes no flights.
  activities::lookAtShuttleSchedule(state);
  const auto next = static_cast<std::uint8_t>(state.quarter + 1U);
  const auto &plan = eos::data::kComputerPlans[station.computer_plan];
  auto &owner = state.players[player];
  for (std::size_t entry = station.computer_build_step / 2U; entry < plan.count; ++entry) {
    const auto module = eos::data::kComputerPlanModules[plan.first + entry].module;
    const auto &definition = state.module_definitions[module];
    auto *flight = tightestFlight(state, next, player, definition.mass);
    if (flight == nullptr)
      break;
    const auto request = activities::missionLoad(state, *flight, player, module);
    const auto result =
        activities::ActivityService{}.load_mission(*flight, commands::account(owner), request);
    if (!result)
      break;
    commands::putAccount(owner, result.account);
  }
}

// The shuttle rule's building step: places what the shuttles brought, going on to the next
// slot at a plan's end, then loads what comes next. Nothing is paid at placing.
void buildFromShuttles(
    eos::state::GameState &state,
    std::size_t player,
    eos::model::RandomSource &rng) {
  while (auto *station = openStation(state, player, rng)) {
    const auto &plan = eos::data::kComputerPlans[station->computer_plan];
    auto &owner = state.players[player];
    bool placed = false;
    std::size_t entry = station->computer_build_step / 2U;
    for (; entry < plan.count; ++entry) {
      const auto &part = eos::data::kComputerPlanModules[plan.first + entry];
      if (owner.ready_stock[part.module] == 0)
        break;
      --owner.ready_stock[part.module];
      placeNext(owner, *station, part);
      placed = true;
    }
    if (placed)
      recomputeStationClass(*station);
    if (entry < plan.count) {
      loadPlan(state, player, *station);
      return;
    }
    station->computer_build_step = kPlanEnd;
  }
}

// Steps 2 and 3: at most one station is worked on.
void buildStation(eos::state::GameState &state, std::size_t player, eos::model::RandomSource &rng) {
  auto *station = openStation(state, player, rng);
  if (station == nullptr)
    return;
  const auto &plan = eos::data::kComputerPlans[station->computer_plan];
  auto &owner = state.players[player];
  bool placed = false;
  // Step 3e (`$E6C0-$E73E`): no technology, connection, crew or support test.
  while (station->computer_build_step != kPlanEnd) {
    const std::size_t entry = station->computer_build_step / 2U;
    if (entry >= plan.count) {
      station->computer_build_step = kPlanEnd;
      break;
    }
    const auto &part = eos::data::kComputerPlanModules[plan.first + entry];
    const auto rest = cashOf(owner) - state.module_definitions[part.module].purchase_price.ticks();
    if (negative(rest))
      break;
    setCash(owner, rest);
    placeNext(owner, *station, part);
    placed = true;
  }
  if (placed)
    recomputeStationClass(*station);
}

// Step 4 (`$E761-$E815`): stations in slot order up to the first with step 0, cells from
// the last down, modules 9-26 move between research and commerce.
void changeStatus(eos::state::GameState &state, std::size_t player, eos::model::RandomSource &rng) {
  auto &owner = state.players[player];
  const auto odds = computerStatusOdds(state.quarter);
  for (std::size_t slot = 0; slot < kStationsPerPlayer; ++slot) {
    const auto index = findStation(state, player * kStationsPerPlayer + slot);
    if (index == state.stations.size() || state.stations[index].computer_build_step == 0)
      break;
    auto &station = state.stations[index];
    for (std::size_t cell = Station::kCellCount; cell-- > 0;) {
      const std::size_t m = station.module_cells[cell];
      if (m < kFirstResearchModule || m > kLastResearchModule)
        continue;
      const auto roll = rng.next(100, "computer:status");
      const bool hit = (static_cast<std::uint8_t>(roll - odds) & 0x80U) != 0;
      auto &use = station.state_cells[cell];
      if (hit && (use & 0xF0U) != 0) {
        use = static_cast<std::uint8_t>(use & 0x0FU);
        owner.research_count[m - eos::model::Player::kFirstCommerceType] =
            static_cast<std::uint16_t>(
                owner.research_count[m - eos::model::Player::kFirstCommerceType] + 1);
      } else if (!hit && (use & 0xF0U) == 0) {
        use = static_cast<std::uint8_t>(use | 0x10U);
        owner.research_count[m - eos::model::Player::kFirstCommerceType] =
            static_cast<std::uint16_t>(
                owner.research_count[m - eos::model::Player::kFirstCommerceType] - 1);
      }
    }
    recomputeStationClass(station);
  }
}

// Step 5 (`$E818-$E8CF`): the charge from the mean demand of the technologies the module
// works for, and the research goal.
void setCharges(eos::state::GameState &state, std::size_t player, eos::model::RandomSource &rng) {
  auto &owner = state.players[player];
  for (std::size_t m = kFirstResearchModule; m <= kLastResearchModule; ++m) {
    std::uint32_t sum = 0;
    std::uint32_t count = 0;
    for (std::size_t t = kTechnologyCount; t-- > 0;) {
      const auto &technology = state.technologies[t];
      for (std::size_t i = eos::model::Technology::kLinkedModules; i-- > 0;) {
        if (technology.modules[i] != m)
          continue;
        sum += technology.demand * 1000U / 2000U;
        ++count;
      }
    }
    const std::uint32_t mean = count == 0 ? 0xFFFFFFFFU : sum / count;
    const std::uint32_t scale = 100U + rng.next(10, "computer:charge");
    const std::uint32_t charge =
        mean * state.module_definitions[m].base_charge.ticks() * scale / 100000U;
    const std::size_t entry = m - Player::kFirstCommerceType;
    owner.charge[entry] = Megacredits::from_ticks_unchecked(charge);
    owner.research_goal[entry] =
        (owner.research_count[m - eos::model::Player::kFirstCommerceType] & 0xFFU) < 5 ? 1 : 2;
  }
}

// Skilled: a loan of the whole loan room, under the same finance rule as a person's.
void borrowAll(eos::state::GameState &state, std::size_t player) {
  const auto figures = finance::lastQuarter(state, player);
  if (figures.loanRoom.ticks() == 0)
    return;
  auto &owner = state.players[player];
  finance::BankCommand request;
  request.operation = finance::BankOperation::kMakeLoan;
  request.amount = figures.loanRoom;
  request.loan_limit = figures.loanLimit;
  const auto result =
      finance::FinanceService{}.apply({owner.cash, owner.savings, owner.loans}, request);
  if (!result)
    return;
  owner.cash = result.account.cash;
  owner.savings = result.account.savings;
  owner.loans = result.account.loans;
}

// Average and Skilled: all modules of types 9-26 in research or all in commerce, then the goals.
void setUses(eos::state::GameState &state, std::size_t player, bool research) {
  auto &owner = state.players[player];
  for (auto &station : state.stations) {
    if (station.owner != player)
      continue;
    for (std::size_t cell = 0; cell < Station::kCellCount; ++cell) {
      const std::size_t m = station.module_cells[cell];
      if (m < kFirstResearchModule || m > kLastResearchModule)
        continue;
      auto &use = station.state_cells[cell];
      use = static_cast<std::uint8_t>((use & 0x0FU) | (research ? 0U : 0x10U));
    }
    (void)commands::gridChanged(state, station); // recounts the modules
  }
  for (std::size_t i = 0; i < owner.research_goal.size(); ++i)
    owner.research_goal[i] = owner.research_count[i] < 5 ? 1 : 2;
}

using ExpertMemory = eos::state::GameState::ExpertMemory;

// The time limit the computers play to, 0 for none: a mission that is played on after its end has
// none left.
unsigned limitOf(const eos::state::GameState &state) {
  return eos::state::playedOn(state) ? 0 : state.mission.quarter_limit;
}

// The last quarter that an Expert plans for. Without a time limit 100: measured in the balance
// tool (2026-12-23), it builds the Dry Dock as with 40, and the Lunar Settlement in more games.
unsigned lastQuarterFor(const eos::state::GameState &state) {
  constexpr unsigned kNoLimit = 100;
  const unsigned limit = limitOf(state);
  return limit != 0 ? limit : kNoLimit;
}

std::vector<expert::Habit> habitsOf(const ExpertMemory &saved) {
  std::vector<expert::Habit> habits;
  for (std::size_t i = 0; i < expert::kHabits; ++i) {
    if ((saved.habits & (1U << i)) != 0)
      habits.push_back(static_cast<expert::Habit>(i));
  }
  return habits;
}

expert::Strategist::Memory memoryOf(const ExpertMemory &saved) {
  constexpr double kOne = ExpertMemory::kOne;
  expert::Strategist::Memory memory;
  if (saved.deadline != 0)
    memory.deadline = saved.deadline / kOne;
  memory.expected = saved.expected / kOne;
  memory.reinvested = saved.reinvested / kOne;
  memory.opening = saved.opening;
  return memory;
}

void remember(ExpertMemory &saved, const expert::Strategist::Memory &memory) {
  constexpr double kMost = 1000; // no quarter number and no estimate comes near it
  const auto fixed = [&](double value) {
    return static_cast<std::uint32_t>(
        std::lround(std::clamp(value, 0.0, kMost) * ExpertMemory::kOne));
  };
  saved.deadline = memory.deadline > kMost ? 0 : fixed(memory.deadline);
  saved.expected = fixed(memory.expected);
  saved.reinvested = fixed(memory.reinvested);
  saved.opening = static_cast<std::uint8_t>(memory.opening);
}

// Whether a computer at this level takes an Expert's turn: Advanced and Expert in every mission,
// Average and Skilled where computers work towards the mission's goal.
bool playsAsExpert(const eos::state::GameState &state, ComputerLevel level) {
  return level >= ComputerLevel::kAdvanced ||
      (level != ComputerLevel::kNovice && computersSeekGoal(state.play.mission));
}

// The game as a computer that takes the Expert's turn plays it: where it does not play by the
// shuttle rule, it is the game with Shuttles off.
eos::state::GameState asPlayed(const eos::state::GameState &state) {
  auto seen = state;
  seen.play.shuttles = usesShuttles(state);
  return seen;
}

// What a level has where it plays as an Expert does: the share of its cash for one quarter, with
// Shuttles on the share of its cargo space, and loans or not. With Shuttles the space limits a
// player more than the money does: with half of the money alone Average and Skilled were about as
// hard to beat as an Expert. Measured with the balance tool, 2026-12-23 (balance/FINDINGS.md 11).
struct Means {
  double spend;
  double cargo;
  bool borrow;
};

Means meansOf(ComputerLevel level) {
  switch (level) {
  case ComputerLevel::kAverage:
    return {0.5, 0.85, false};
  case ComputerLevel::kSkilled:
    return {0.5, 0.95, true};
  case ComputerLevel::kAdvanced:
    return {0.75, 0.95, true};
  case ComputerLevel::kNovice: // never plays so
  case ComputerLevel::kExpert:
    break;
  }
  return {1, 1, true};
}

// The turn of Advanced and Expert, and of Average and Skilled in a mission with a goal. The
// strategist plans it on a copy of the state, where its board notes the commands; then the game's
// own commands play it on a copy of the game in which the player is on turn. So the game decides
// what an Expert may do, as it does for a person. Both copies are of the game asPlayed. Throws,
// with `state` as it was, when the plan fails or the game refuses a part of it. A stand-in builds
// on the stations of a person (playStandIn).
void playExpert(
    eos::state::GameState &state,
    std::size_t player,
    ComputerLevel level,
    bool standIn) {
  const auto &saved = state.play.experts[player];
  const auto last = lastQuarterFor(state);
  const auto seen = asPlayed(state);
  auto plan = seen;
  const expert::Rules rules; // the board keeps a reference
  std::vector<Command> commands;
  // Without BalanceRules::sameTime the ad strengths are an exception: the board takes them as they
  // stand now, with the ads that persons, and computers before this one, bought in this quarter.
  // The state does not hold those of the last quarter end. With the rule ads wait for the quarter
  // end, so the strengths are those of the last one.
  expert::Board board(plan, rules, &commands);
  const expert::Shapes shapes(plan);
  auto policy = expert::expertPolicy(plan, last, habitsOf(saved));
  const auto means = meansOf(level);
  policy.spend = means.spend;
  policy.cargo = means.cargo;
  policy.borrow = means.borrow;
  policy.checkPlaces = standIn;
  expert::Strategist strategist(policy, player, shapes);
  strategist.recall(plan, memoryOf(saved));
  expert::StreamRandom none(0); // an expert policy makes no choice by chance
  strategist.playTurn(board, last, none);

  Controller controller;
  controller.game() = Game::turnOf(player, seen);
  for (const auto &command : commands) {
    const auto done = controller.process(command);
    if (!done)
      throw std::runtime_error("the game refused a command of an expert computer: " + done.reason);
  }
  auto after = controller.game().state();
  after.play.shuttles = state.play.shuttles;
  after.play.kinds[player] = state.play.kinds[player];
  after.players[player].type = state.players[player].type;
  remember(after.play.experts[player], strategist.memory());
  if (eos::state::validate(after) != eos::state::StateError::kNone)
    throw std::runtime_error("the turn of an expert computer left an invalid state");
  state = std::move(after);
}

} // namespace

bool computersSeekGoal(std::size_t mission) {
  return !expert::missionGoal(mission).empty();
}

void playStandIn(eos::state::GameState &state, std::size_t player) {
  if (player >= state.players.size())
    return;
  const auto type = state.players[player].type;
  if (type != eos::model::PlayerType::kHuman &&
      type != eos::model::PlayerType::kHumanOpenedShuttles)
    return;
  try {
    playExpert(state, player, ComputerLevel::kAdvanced, true);
  } catch (const std::exception &) {
    auto &failed = state.play.experts[player].failed_turns;
    failed = static_cast<std::uint16_t>(std::min(failed + 1, 0xFFFF));
  }
}

std::uint8_t computerStatusOdds(std::uint8_t quarter) noexcept {
  // Deliberate difference (D6): the table has quarters 0-64 and the port holds the last
  // entry afterwards. The original indexes on into the plan bytes that follow it (`$E178 +
  // quarter_no`; opponents.md section 2, C2).
  const std::size_t last = eos::data::kComputerStatusOdds.size() - 1;
  return eos::data::kComputerStatusOdds[std::min<std::size_t>(quarter, last)];
}

std::array<unsigned, construction::kClassGroupCount>
classGroupWeights(const Station &station) noexcept {
  std::array<unsigned, construction::kClassGroupCount> groups{};
  for (std::size_t cell = 0; cell < Station::kCellCount; ++cell) {
    // Fillers and empty cells are above every module id.
    if (station.module_cells[cell] >= Station::kEmptyCell)
      continue;
    const auto *row = construction::find_module_role(station.module_cells[cell]);
    if (row != nullptr && row->class_group != 0 &&
        (station.state_cells[cell] >> 4U) != kInactiveUse)
      groups[row->class_group - 1U] += row->class_weight;
  }
  return groups;
}

void recomputeStationClass(Station &station) noexcept {
  if (station.station_class >= kCargolinerClass && station.station_class < kModularClass)
    return;
  if (std::all_of(station.module_cells.begin(), station.module_cells.end(), [](auto module) {
        return module >= Station::kEmptyCell;
      }))
    return;
  std::uint8_t type = kModularClass;
  const auto groups = classGroupWeights(station);
  for (std::size_t i = 0; i < groups.size(); ++i) {
    if (groups[i] >= kClassWeightNeeded)
      type = static_cast<std::uint8_t>(type | (1U << i));
  }
  station.station_class = type;
}

void playComputerTurn(
    eos::state::GameState &state,
    std::size_t player,
    eos::model::RandomSource &rng) {
  if (player >= state.players.size())
    return;
  auto &owner = state.players[player];
  if (eos::model::raw(owner.type) < eos::model::raw(eos::model::PlayerType::kComputer))
    return;
  if (state.quarter == 1)
    setCash(owner, cashOf(owner) + 500U); // `$E5E8`
  if (usesShuttles(state))
    buildFromShuttles(state, player, rng);
  else
    buildStation(state, player, rng);
  changeStatus(state, player, rng);
  setCharges(state, player, rng);
  setCash(owner, cashOf(owner) * 107U / 100U); // `$E8D2-$E8F6`
}

void startExperts(eos::state::GameState &state, eos::model::RandomSource &rng) {
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    auto &memory = state.play.experts[p];
    memory = {};
    // A person and an empty slot have level Novice.
    if (!playsAsExpert(state, static_cast<ComputerLevel>(state.play.levels[p])))
      continue;
    for (const auto habit : expert::drawHabits(asPlayed(state), lastQuarterFor(state), rng))
      memory.habits =
          static_cast<std::uint16_t>(memory.habits | 1U << static_cast<unsigned>(habit));
  }
}

void playComputerLevel(
    eos::state::GameState &state,
    std::size_t player,
    ComputerLevel level,
    eos::model::RandomSource &rng) {
  const unsigned limit = limitOf(state);
  const bool computer = player < state.players.size() &&
      state.players[player].type == eos::model::PlayerType::kComputer;
  if (computer && playsAsExpert(state, level)) {
    try {
      playExpert(state, player, level, false);
      return;
    } catch (const std::exception &) {
      auto &failed = state.play.experts[player].failed_turns;
      failed = static_cast<std::uint16_t>(std::min(failed + 1, 0xFFFF));
    }
  }
  if (level >= ComputerLevel::kAdvanced)
    level = ComputerLevel::kSkilled;
  if (level == ComputerLevel::kNovice || limit == 0 || !computer) {
    playComputerTurn(state, player, rng);
    return;
  }
  if (level == ComputerLevel::kSkilled && state.quarter + 2U < limit)
    borrowAll(state, player);
  playComputerTurn(state, player, rng);
  setUses(state, player, limit < state.quarter + limit * 35U / 100U);
}

}  // namespace eos::game::opponents
