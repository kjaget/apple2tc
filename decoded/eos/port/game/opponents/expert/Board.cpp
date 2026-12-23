#include "Board.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>

#include "../../activities/Activities.hpp"
#include "../../activities/ProbeFlight.hpp"
#include "../../activities/ShuttleSchedule.hpp"
#include "../../commands/Common.hpp"
#include "../../finance/LastQuarter.hpp"
#include "../Opponents.hpp"

namespace eos::game::opponents::expert {

namespace construction = game::construction;
using game::Command;
using model::Megacredits;
using model::Player;

void Board::startTurn() {
  catalogue_ = game::commands::catalogueOf(state_);
}

void Board::openShuttles(std::size_t player) {
  game::activities::scheduleShuttleFlights(state_);
  // As the command does it; a computer's type stays.
  auto &type = state_.players[player].type;
  if (type == model::PlayerType::kHuman)
    type = model::PlayerType::kHumanOpenedShuttles;
  record(game::OpenShuttles{player});
}

// As settlement/Deliveries.cpp, for one player.
void Board::unloadShuttles(std::size_t player) {
  auto &stock = state_.players[player].ready_stock;
  stock.fill(0);
  for (const auto &flight : state_.vehicles) {
    if (flight.launch_quarter != state_.quarter)
      continue;
    for (std::size_t i = 0; i < flight.cargo.size(); ++i) {
      if (flight.cargo_owner[i] == player && flight.cargo[i] < stock.size())
        ++stock[flight.cargo[i]];
    }
  }
}

int Board::freeTonsOf(const model::VehicleState &flight) const {
  const auto slots = std::min<std::size_t>(
      state_.vehicle_definitions[flight.definition.value()].cargo_slots, flight.cargo.size());
  return static_cast<int>(std::count(
      flight.cargo.begin(),
      flight.cargo.begin() + static_cast<std::ptrdiff_t>(slots),
      game::constants::kFreeRecord));
}

int Board::freeTons(int mass) const {
  int tons = 0;
  for (const auto &flight : state_.vehicles) {
    const int free = flight.launch_quarter == state_.quarter ? freeTonsOf(flight) : 0;
    tons += free >= mass ? free / mass * mass : 0;
  }
  return tons;
}

std::optional<std::vector<Board::Berth>> Board::berthsFor(
    std::size_t player,
    const std::vector<std::size_t> &modules) const {
  const auto &owner = state_.players[player];
  auto stock = owner.ready_stock;
  std::vector<Berth> berths;
  std::uint64_t price = 0;
  for (const auto module : modules) {
    if (stock[module] != 0) {
      --stock[module];
      continue;
    }
    price += state_.module_definitions[module].purchase_price.ticks();
    berths.push_back({0, module});
  }
  if (berths.empty())
    return berths;
  if (!loading_ || price > owner.cash.ticks())
    return std::nullopt;
  // The heaviest first, each on the flight with the least room that takes it.
  const auto mass = [&](const Berth &berth) {
    return static_cast<int>(state_.module_definitions[berth.module].mass);
  };
  std::stable_sort(berths.begin(), berths.end(), [&](const auto &a, const auto &b) {
    return mass(a) > mass(b);
  });
  std::vector<std::pair<std::size_t, int>> room;
  for (std::size_t f = 0; f < state_.vehicles.size(); ++f) {
    if (state_.vehicles[f].launch_quarter == state_.quarter)
      room.emplace_back(f, freeTonsOf(state_.vehicles[f]));
  }
  for (auto &berth : berths) {
    auto best = room.end();
    for (auto it = room.begin(); it != room.end(); ++it) {
      if (it->second >= mass(berth) && (best == room.end() || it->second < best->second))
        best = it;
    }
    if (best == room.end())
      return std::nullopt;
    berth.flight = best->first;
    best->second -= mass(berth);
  }
  return berths;
}

bool Board::canProvide(std::size_t player, const std::vector<std::size_t> &modules) const {
  if (shuttles())
    return berthsFor(player, modules).has_value();
  std::uint64_t price = 0;
  for (const auto module : modules)
    price += state_.module_definitions[module].purchase_price.ticks();
  return price <= state_.players[player].cash.ticks();
}

bool Board::provide(std::size_t player, const std::vector<std::size_t> &modules) {
  if (!shuttles())
    return canProvide(player, modules);
  const auto berths = berthsFor(player, modules);
  if (!berths)
    return false;
  for (const auto &berth : *berths) {
    if (!load(player, berth.flight, berth.module))
      throw std::runtime_error("a shuttle has less room than was counted");
    ++state_.players[player].ready_stock[berth.module];
  }
  return true;
}

// Game::loadShuttle.
bool Board::load(std::size_t player, std::size_t flight, std::size_t module) {
  if (flight >= state_.vehicles.size() || !technologyReached(player, module))
    return false;
  auto &owner = state_.players[player];
  const auto &definition = state_.module_definitions[module];
  auto &carrier = state_.vehicles[flight];
  game::activities::LoadMissionCommand request;
  request.cargo_slots = state_.vehicle_definitions[carrier.definition.value()].cargo_slots;
  request.module = static_cast<std::uint8_t>(module);
  request.mass = definition.mass;
  request.player = static_cast<std::uint8_t>(player);
  request.cost = definition.purchase_price;
  const auto result = game::activities::ActivityService{}.load_mission(
      carrier, game::commands::account(owner), request);
  if (!result)
    return false;
  game::commands::putAccount(owner, result.account);
  record(game::LoadShuttle{player, flight, module});
  return true;
}

void Board::finishBuilding(std::size_t player) {
  for (auto &station : state_.stations) {
    if (station.owner == player && !game::commands::gridChanged(state_, station))
      throw std::runtime_error("a station has no owner");
  }
}

bool Board::technologyReached(std::size_t player, std::size_t module) const {
  return game::commands::technologyAvailable(state_, player, module);
}

bool Board::place(
    std::size_t player,
    std::size_t station,
    std::size_t module,
    Layout::Spot spot,
    construction::UseState use) {
  auto &target = state_.stations[station];
  // The place, the flight and the class are the original's tests; the port has none of them
  // today (balance/FINDINGS.md).
  if (!technologyReached(player, module) || !(placeOf(target) == Place{}) || target.arrival != 0 ||
      target.station_class == kCargolinerClass)
    return false;
  if (shuttles() && !provide(player, {module}))
    return false;
  auto &owner = state_.players[player];
  construction::PlaceModuleCommand request;
  request.row = spot.cell / construction::kGridWidth;
  request.column = spot.cell % construction::kGridWidth;
  request.rotation = static_cast<construction::Rotation>(spot.rotation);
  request.module = static_cast<std::uint8_t>(module);
  request.use_ready_stock = shuttles();
  const construction::ConstructionService service;
  const auto placed =
      service.place(catalogue_, target, {owner.cash, owner.ready_stock[module]}, request);
  if (!placed)
    return false;
  owner.cash = placed.cash;
  owner.ready_stock[module] = placed.ready_stock;
  if (use != construction::UseState::kInactive && construction::use_allowed(module, use))
    (void)service.set_use_state(catalogue_, target, {placed.placed_cell, use, false});
  record(game::PlaceModule{
      player, station, request.row, request.column, module, request.rotation, use, false});
  return true;
}

bool Board::changeUse(
    std::size_t player,
    std::size_t station,
    std::size_t cell,
    construction::UseState use) {
  if (state_.stations[station].arrival != 0)
    return false; // nothing can be selected in flight
  const auto changed = construction::ConstructionService{}.set_use_state(
      catalogue_, state_.stations[station], {cell, use, false});
  if (!changed || changed.changed == 0)
    return false;
  record(game::ChangeUse{player, station, cell, use, false});
  return true;
}

Place placeOf(const model::Station &station) noexcept {
  return {model::raw(station.planet), station.location};
}

bool hasDrive(const model::Station &station) noexcept {
  return std::find(station.module_cells.begin(), station.module_cells.end(), kPropulsionUnit) !=
      station.module_cells.end();
}

// $B059 (stations-advanced.md S7): the difference of the orbit numbers, 1 inside one world.
std::uint8_t flightQuarters(const state::GameState &state, Place from, Place to) {
  const int quarters = std::abs(state.planets[to.planet].orbit - state.planets[from.planet].orbit);
  return static_cast<std::uint8_t>(quarters == 0 && from.body != to.body ? 1 : quarters);
}

namespace {

bool ownsDryDock(const state::GameState &state, std::size_t player) {
  return std::any_of(state.stations.begin(), state.stations.end(), [&](const auto &station) {
    return station.owner == player && station.station_class == kDryDockClass && station.complete;
  });
}

bool hasActivePropulsion(const model::Station &station) {
  for (std::size_t cell = 0; cell < model::Station::kCellCount; ++cell) {
    if (station.module_cells[cell] == kPropulsionUnit &&
        (station.state_cells[cell] >> 4U) !=
            static_cast<unsigned>(construction::UseState::kInactive))
      return true;
  }
  return false;
}

// $E056 (stations-advanced.md S7): the fuel to leave each world, 2 from any other body.
std::uint8_t fuelToLeave(Place place) {
  constexpr std::array<std::uint8_t, 9> kWorlds{5, 10, 10, 5, 15, 15, 10, 10, 5};
  return place.body != 0 ? 2 : kWorlds.at(place.planet);
}

} // namespace

std::optional<std::size_t>
Board::openStation(std::size_t player, std::uint8_t classCode, Place place) {
  auto &owner = state_.players[player];
  if (classCode == 0 ? !(place == Place{}) : !construction::built_from_cargo(classCode))
    return std::nullopt;
  if (classCode == kExplorerClass && !ownsDryDock(state_, player))
    return std::nullopt;
  std::array<bool, 32> used{};
  for (const auto &station : state_.stations) {
    if (station.id.value() / 32U == player)
      used[station.id.value() % 32U] = true;
  }
  construction::SelectionRequest request;
  request.slot =
      static_cast<std::size_t>(std::find(used.begin(), used.end(), false) - used.begin());
  if (request.slot == used.size() || (request.slot != 0 && owner.loans.ticks() != 0))
    return std::nullopt;
  request.funds.cash = owner.cash;
  request.permits = state_.play.station_permits[player];
  const auto selected = construction::ConstructionService{}.select_station(request);
  if (!selected)
    return std::nullopt;
  owner.cash = selected.cash;
  state_.play.station_permits[player] = selected.permits;
  state_.stations.push_back(
      game::makeStationRecord(player, request.slot, place.planet, place.body, state_.quarter));
  state_.stations.back().station_class = classCode;
  record(game::NewStation{player, place.planet, place.body, classCode});
  return state_.stations.size() - 1;
}

bool Board::deliver(std::size_t player, std::size_t station, std::size_t module) {
  auto &target = state_.stations[station];
  if (!(placeOf(target) == Place{}) || !technologyReached(player, module))
    return false;
  auto &owner = state_.players[player];
  const auto &definition = state_.module_definitions[module];
  if (target.complete || !construction::class_accepts_module(target.station_class, module) ||
      target.delivery_counters[construction::delivery_counter(module)] >= definition.cargo_needed)
    return false; // before a shuttle is loaded for nothing
  if (shuttles() && !provide(player, {module}))
    return false;
  const auto result = construction::ConstructionService{}.deliver(
      target,
      {owner.cash, owner.ready_stock[module]},
      {static_cast<std::uint8_t>(module),
       definition.cargo_needed,
       definition.purchase_price,
       shuttles()});
  if (!result)
    return false;
  owner.cash = result.cash;
  owner.ready_stock[module] = result.ready_stock;
  record(game::Deliver{player, station, module, false});
  return true;
}

// Game::deliverPlaced with all modules of the type.
std::size_t Board::unload(std::size_t player, std::size_t station, std::size_t cell) {
  auto &source = state_.stations[station];
  const std::uint8_t module = source.module_cells[cell];
  if (source.arrival != 0 || module < kHospital || module > 37)
    return 0;
  const auto needed = state_.module_definitions[module].cargo_needed;
  const auto counter = construction::delivery_counter(module);
  std::vector<std::size_t> anchors{cell};
  for (std::size_t c = model::Station::kCellCount; c-- > 0;) {
    if (c != cell && source.module_cells[c] == module)
      anchors.push_back(c);
  }
  std::size_t delivered = 0;
  for (const auto anchor : anchors) {
    const auto target =
        std::find_if(state_.stations.begin(), state_.stations.end(), [&](const auto &candidate) {
          return candidate.owner == player && placeOf(candidate) == placeOf(source) &&
              construction::class_accepts_module(candidate.station_class, module) &&
              !candidate.complete && candidate.delivery_counters[counter] < needed;
        });
    if (target == state_.stations.end() ||
        !construction::ConstructionService{}.deliver(*target, {}, {module, needed, {}, false}) ||
        !construction::remove_module(catalogue_, source, anchor))
      break;
    ++delivered;
  }
  if (delivered != 0)
    record(game::DeliverPlaced{player, station, cell, true});
  return delivered;
}

bool Board::setCargoliner(std::size_t player, std::size_t station, bool cargoliner) {
  auto &target = state_.stations[station];
  const bool now = target.station_class == kCargolinerClass;
  if (now == cargoliner || target.arrival != 0)
    return false;
  if (cargoliner &&
      (target.station_class < game::constants::kModularClassFlag || !hasActivePropulsion(target) ||
       !ownsDryDock(state_, player)))
    return false;
  target.station_class = cargoliner ? kCargolinerClass : game::constants::kModularClassFlag;
  if (!cargoliner)
    game::opponents::recomputeStationClass(target);
  record(game::ChooseClass{
      player, station, cargoliner ? kCargolinerClass : game::constants::kModularClassFlag});
  return true;
}

bool Board::launch(std::size_t player, std::size_t station, Place place) {
  auto &liner = state_.stations[station];
  const auto from = placeOf(liner);
  const auto fuel = fuelToLeave(from);
  if (liner.station_class != kCargolinerClass || liner.arrival != 0 || liner.fuel < fuel)
    return false;
  liner.fuel = static_cast<std::uint8_t>(liner.fuel - fuel);
  liner.arrival = flightQuarters(state_, from, place);
  liner.planet = static_cast<model::PlanetId>(place.planet);
  liner.location = place.body;
  record(game::LaunchCargoliner{player, station, place.planet, place.body});
  return true;
}

void Board::setCharge(std::size_t player, std::size_t module, std::uint32_t ticks) {
  auto &charge = state_.players[player].charge[module - Player::kFirstCommerceType];
  const auto now = charge.ticks();
  if (now == ticks)
    return;
  const bool increase = ticks > now;
  const auto amount = increase ? ticks - now : now - ticks;
  charge = game::activities::ActivityService{}.change_charge(charge, increase, amount);
  record(game::SetCharge{player, module, increase, Megacredits::from_ticks_unchecked(amount)});
}

void Board::setGoal(std::size_t player, std::size_t module, bool breakthroughs) {
  auto &goal = state_.players[player].research_goal[module - Player::kFirstCommerceType];
  const auto before = goal;
  const std::uint8_t wanted = breakthroughs ? 1 : 0;
  if (game::activities::ActivityService{}.set_research_goal(goal, wanted) ==
          game::activities::ActivityError::kNone &&
      goal != before)
    record(game::SetResearchGoal{player, module, wanted});
}

std::uint32_t Board::adPrice(std::size_t kind) const {
  return static_cast<std::uint32_t>(std::lround(
      static_cast<double>((kind + 1) * game::constants::kAdPriceStepTicks) * rules_.adCost));
}

// Game::advertise, with the price and cap of Rules.
bool Board::advertise(std::size_t player, std::size_t technology, std::size_t kind) {
  if (!state_.play.ads || kind >= game::constants::kAdKinds)
    return false;
  const auto rest = state_.players[player].cash.checked_subtract(
      Megacredits::from_ticks_unchecked(adPrice(kind)));
  if (!rest)
    return false;
  state_.players[player].cash = rest.value;
  const int points = static_cast<int>(kind) + 1;
  if (state_.play.rules.sameTime) { // as the command: the quarter end moves the strengths
    auto &noted = state_.technologies[technology].ads_bought[player];
    noted = static_cast<std::uint16_t>(std::min(noted + points, 0xFFFF));
    record(game::Advertise{player, technology, kind});
    return true;
  }
  if (rules_.together == 1) { // a rule of the tool alone: the board keeps the points
    ads_[technology][player] += points;
    return true;
  }
  const int cap = std::min<int>(game::constants::kAdByteCap, rules_.adCap);
  auto &strengths = state_.technologies[technology].ad_strength;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    const int now = strengths[p];
    strengths[p] = static_cast<std::uint8_t>(
        p == player ? std::max(now, std::min(now + points, cap)) : std::max(now - points, 0));
  }
  record(game::Advertise{player, technology, kind});
  return true;
}

void Board::settleAds() {
  const int cap = std::min<int>(game::constants::kAdByteCap, rules_.adCap);
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    int all = 0;
    for (const int points : ads_[t])
      all += points;
    for (std::size_t p = 0; p < kPlayers; ++p) {
      auto &strength = state_.technologies[t].ad_strength[p];
      const int now = strength;
      const int next = now + 2 * ads_[t][p] - all; // its own less those of the others
      strength = static_cast<std::uint8_t>(std::clamp(next, 0, std::max(now, cap)));
    }
    ads_[t].fill(0);
  }
}

bool Board::bank(std::size_t player, game::finance::BankOperation operation, std::uint32_t ticks) {
  if (ticks == 0)
    return false;
  auto &owner = state_.players[player];
  game::finance::BankCommand request;
  request.operation = operation;
  request.amount = Megacredits::from_ticks_unchecked(ticks);
  request.loan_limit = game::finance::lastQuarter(state_, player).loanLimit;
  const auto result =
      game::finance::FinanceService{}.apply({owner.cash, owner.savings, owner.loans}, request);
  if (!result)
    return false;
  owner.cash = result.account.cash;
  owner.savings = result.account.savings;
  owner.loans = result.account.loans;
  record(game::Bank{player, operation, request.amount});
  return true;
}

bool Board::launchProbe(std::size_t player, std::size_t planet, std::size_t body) {
  auto &owner = state_.players[player];
  const auto result = game::activities::ActivityService{}.launch_probe(
      state_.probes,
      {owner.cash, owner.savings, owner.loans},
      static_cast<std::uint8_t>(player),
      static_cast<std::uint8_t>(planet),
      static_cast<std::uint8_t>(body),
      game::activities::probeQuarters(state_.planets, static_cast<std::uint8_t>(planet)));
  if (!result)
    return false;
  owner.cash = result.account.cash;
  record(game::LaunchProbe{player, planet, body});
  return true;
}

} // namespace eos::game::opponents::expert
