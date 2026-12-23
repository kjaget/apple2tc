// How Strategist, the Expert computer player, plays the missions that are won with advanced
// stations. It grows for some quarters, and from then on every purchase must bring the win nearer:
// quartersToGoal() estimates the time from the technology levels and the money that are still
// missing, with the same modules selling and researching in turn. Research starts as late as that
// allows, because money earned early grows.

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

#include "../../activities/Activities.hpp"
#include "../../finance/LastQuarter.hpp"
#include "../Opponents.hpp"
#include "Strategist.hpp"

namespace eos::game::opponents::expert {

namespace construction = game::construction;
using game::finance::BankOperation;

namespace {

constexpr double kLicence = game::constants::kStationLicenceTicks;
constexpr std::uint8_t kModular = game::constants::kModularClassFlag;
constexpr std::uint8_t kComBase = 0x22;
constexpr std::uint8_t kCatcher = 0x0B;
constexpr std::uint8_t kMaterialsPlant = 0x0C;
constexpr std::uint8_t kFabricationPlant = 0x0D;
constexpr std::uint8_t kColony = 0x0E;
constexpr std::uint8_t kOreMine = 0x14;
constexpr double kColonyOre = 40;
constexpr double kNever = 240; // quarters
constexpr double kFullLoad = 40; // cargo modules worth a new freighter

double value(const model::Megacredits &money) {
  return static_cast<double>(money.ticks());
}

bool links(const model::Technology &technology, std::size_t module) {
  return std::find(technology.modules.begin(), technology.modules.end(), module) !=
      technology.modules.end();
}

int total(const std::array<int, kModules> &counts) {
  return std::accumulate(counts.begin(), counts.end(), 0);
}

// The stations between the Moon's ore and the colony.
bool feedsColony(std::uint8_t code) {
  return code == kOreMine || code == kCatcher || code == kMaterialsPlant ||
      code == kFabricationPlant;
}

} // namespace

std::vector<Project> missionGoal(std::size_t mission) {
  constexpr Place kMars{3, 0};
  constexpr Place kLagrange1{2, 1};
  constexpr Place kLagrange2{2, 2};
  constexpr Place kMoon{2, 3};
  switch (mission) {
  case 1:
    return {{kDryDockClass, {}}};
  case 3:
    return {{kDryDockClass, {}}, {0x08, kMars}, {kComBase, {}}};
  case 4:
    return {{kDryDockClass, {}}, {0x0A, kMoon}};
  case 5: { // everything that pays points except the probe
    std::vector<Project> goal{
        {kDryDockClass, {}},
        {0x08, {}},
        {kMaterialsPlant, kLagrange1},
        {kFabricationPlant, kLagrange1}};
    // Each pair brings one of the 40 units of ore per quarter, and the plants can take four.
    for (int pair = 0; pair < 4; ++pair) {
      goal.push_back({kOreMine, kMoon});
      goal.push_back({kCatcher, kLagrange2});
    }
    goal.push_back({kColony, kLagrange1});
    return goal;
  }
  default:
    return {};
  }
}

// The income of each module type by the number that sell, for one turn.
class Strategist::IncomeTable {
public:
  IncomeTable(Market &market, Policy::Pricing pricing) {
    market.startCounts({}, pricing);
    for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
      for (std::size_t n = 0; n < kMost; ++n)
        income_[m][n] = market.income(m, static_cast<int>(n));
    }
  }
  [[nodiscard]] double at(std::size_t module, double count) const {
    const double inside = std::clamp(count, 0.0, static_cast<double>(kMost - 1));
    const auto low = static_cast<std::size_t>(inside);
    const auto high = std::min(low + 1, kMost - 1);
    const auto &row = income_[module];
    return row[low] + (inside - static_cast<double>(low)) * (row[high] - row[low]);
  }

private:
  static constexpr std::size_t kMost = 200;
  std::array<std::array<double, kMost>, kModules> income_{};
};

void Strategist::nameTargets(const state::GameState &state) {
  if (policy_.missionGoal) {
    policy_.goal = missionGoal(state.play.mission);
    policy_.missionGoal = false;
  }
  if (targets_.empty()) {
    for (const auto &project : policy_.goal) {
      targets_.push_back({project, std::nullopt, false});
      milestones_.push_back({project, 0});
    }
  }
}

void Strategist::observe(const state::GameState &state, unsigned quarter) {
  nameTargets(state);
  for (std::size_t i = 0; i < targets_.size(); ++i) {
    auto &target = targets_[i];
    const auto code = target.project.classCode;
    if (code >= kModular) {
      target.done = std::any_of(sites_.begin(), sites_.end(), [&](const auto &site) {
        const auto now = state.stations[site.station].station_class;
        return now >= kModular && (now & code) == code;
      });
    } else {
      target.done = target.station && state.stations[*target.station].complete;
    }
    if (target.done && milestones_[i].quarter == 0)
      milestones_[i].quarter = quarter;
  }
}

// The cargo each target still lacks beyond what is aboard a freighter and, with `loaded`, on the
// shuttles of later quarters.
std::vector<std::array<int, kModules>> Strategist::missingCargo(
    const state::GameState &state,
    bool loaded) const {
  std::array<int, kModules> aboard{};
  for (const auto &site : sites_) {
    for (const auto &step : site.cargo)
      ++aboard[step.module];
  }
  for (const auto &flight : state.vehicles) {
    if (!loaded || !state.play.shuttles || flight.launch_quarter <= state.quarter)
      continue;
    for (const auto module : game::activities::cargoOf(flight, player_)) {
      if (module < kModules)
        ++aboard[module];
    }
  }
  std::vector<std::array<int, kModules>> missing(targets_.size());
  for (std::size_t i = 0; i < targets_.size(); ++i) {
    const auto &target = targets_[i];
    if (target.done || target.project.classCode >= kModular)
      continue;
    for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
      const auto module = static_cast<std::uint8_t>(m);
      if (!construction::class_accepts_module(target.project.classCode, module))
        continue;
      int needed = state.module_definitions[m].cargo_needed;
      if (target.station)
        needed -= state.stations[*target.station]
                      .delivery_counters[construction::delivery_counter(module)];
      const int coming = std::min(aboard[m], needed);
      aboard[m] -= coming;
      missing[i][m] = needed - coming;
    }
  }
  return missing;
}

int Strategist::levelsMissing(const state::GameState &state, std::size_t module) const {
  const auto &definition = state.module_definitions[module];
  if (definition.prerequisite_technology == game::constants::kNoTechnology)
    return 0;
  const int have = technologyLevel(state, definition.prerequisite_technology, player_);
  const int need = (definition.prerequisite_letter - 'A') * 100 + definition.prerequisite_number;
  return std::max(need - have, 0);
}

bool Strategist::cargoKnown(const Board &board, const Project &project) const {
  for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
    if (construction::class_accepts_module(project.classCode, static_cast<std::uint8_t>(m)) &&
        !board.technologyReached(player_, m))
      return false;
  }
  return true;
}

// Quarters until the colony has its ore: one unit per quarter for each Ore Mine with a Catcher,
// counting all that are planned, or only those that work already.
double Strategist::oreQuarters(const state::GameState &state, bool working) const {
  const auto count = [&](std::uint8_t code) {
    return std::count_if(targets_.begin(), targets_.end(), [&](const auto &target) {
      return target.project.classCode == code && (target.done || !working);
    });
  };
  const auto colony = std::find_if(targets_.begin(), targets_.end(), [](const auto &target) {
    return target.project.classCode == kColony;
  });
  if (colony == targets_.end() || colony->done)
    return 0;
  const auto pairs = std::min(count(kOreMine), count(kCatcher));
  if (pairs == 0 || count(kMaterialsPlant) == 0 || count(kFabricationPlant) == 0)
    return working ? kNever : 0;
  const double there = colony->station ? state.stations[*colony->station].ore_units : 0;
  return std::ceil(std::max(kColonyOre - there, 0.0) / static_cast<double>(pairs));
}

Strategist::Outlook Strategist::outlook(const Board &board, const Tries &tries) const {
  const auto &state = board.state();
  const auto &modules = state.module_definitions;
  Outlook rest;
  const auto require = [&](std::size_t module, double lead) {
    const int levels = levelsMissing(state, module);
    if (levels == 0)
      return;
    const std::size_t t = modules[module].prerequisite_technology;
    rest.levels[t] = std::max<double>(rest.levels[t], levels);
    rest.lead[t] = std::max(rest.lead[t], lead);
  };
  const double oreTime = oreQuarters(state, false);
  const auto missing = missingCargo(state);
  double flight = 0;
  for (std::size_t i = 0; i < targets_.size(); ++i) {
    const auto &target = targets_[i];
    if (target.done)
      continue;
    const auto code = target.project.classCode;
    if (code >= kModular) {
      unsigned most = 0;
      for (const auto &site : sites_) {
        const auto weights = game::opponents::classGroupWeights(state.stations[site.station]);
        for (std::size_t g = 0; g < weights.size(); ++g) {
          if ((code & (1U << g)) != 0)
            most = std::max(most, weights[g]);
        }
      }
      double price = 0;
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        if ((classBitOf(m) & code) != 0 && board.technologyReached(player_, m)) {
          const double own = value(modules[m].purchase_price) + supportPrice(state, m);
          price = price == 0 ? own : std::min(price, own);
        }
      }
      rest.cost += price *
          (game::opponents::kClassWeightNeeded -
           std::min<unsigned>(most, game::opponents::kClassWeightNeeded));
      continue;
    }
    const bool away = !(target.project.place == Place{});
    const double way = away ? flightQuarters(state, Place{}, target.project.place) : 0;
    const double lead = way + (feedsColony(code) ? oreTime : 0);
    if (!target.station) {
      rest.cost += kLicence;
      ++rest.stations;
    }
    if (total(missing[i]) == 0)
      continue;
    for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
      if (missing[i][m] > 0) {
        rest.cost += missing[i][m] * value(modules[m].purchase_price);
        require(m, lead);
      }
    }
    rest.least = std::max(rest.least, lead);
    if (away) {
      rest.shipping = true;
      rest.shipLead = std::max(rest.shipLead, lead);
      flight = std::max(flight, way);
    }
  }
  for (const auto &site : sites_)
    rest.least = std::max<double>(rest.least, state.stations[site.station].arrival);
  if (rest.shipping) {
    require(kPropulsionUnit, rest.shipLead);
    for (const auto &target : targets_) {
      if (target.project.classCode == kDryDockClass && !target.done)
        require(28, rest.shipLead);
    }
    if (std::none_of(sites_.begin(), sites_.end(), [&](const auto &site) {
          return hasDrive(state.stations[site.station]);
        }))
      rest.cost += value(modules[kPropulsionUnit].purchase_price) + 30 * unitPrice_[2];
    rest.moneyLead = flight;
  }
  // A technology whose own modules are not known yet waits for the technology of the first of
  // them.
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    if (rest.levels[t] <= 0)
      continue;
    std::size_t first = kModules;
    bool known = false;
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
      if (!links(state.technologies[t], m) || policy_.bias[m] == 0)
        continue;
      known = known || board.technologyReached(player_, m);
      if (first == kModules || levelsMissing(state, m) < levelsMissing(state, first))
        first = m;
    }
    if (known || first == kModules)
      continue;
    constexpr double kCrew = 8; // modules that will do the research
    const double after = rest.levels[t] / (kCrew * research_->levels(first, t, tries.of(first)));
    require(first, rest.lead[t] + after);
    rest.cost += kCrew * value(modules[first].purchase_price);
    rest.levels[t] = 0;
  }
  return rest;
}

// Whether `quarters` are enough when the modules that give up the least income do the
// research, spread evenly over the time.
bool Strategist::reachable(
    const IncomeTable &income,
    const Fleet &fleet,
    const Outlook &rest,
    double quarters) const {
  if (quarters < std::max(rest.least, rest.stations / fleet.permits - 1))
    return false;
  auto selling = fleet.counts;
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    if (rest.levels[t] <= 0)
      continue;
    const double window = quarters - rest.lead[t];
    if (window < 1)
      return false;
    double lacking = rest.levels[t] / window;
    std::array<double, kModules> each{};
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
      if (fleet.counts[m] <= 0)
        continue;
      each[m] = research_->levels(m, t, fleet.tries.of(m));
      lacking -= (fleet.counts[m] - selling[m]) * each[m];
    }
    while (lacking > 1e-9) {
      std::size_t best = kModules;
      double least = 0;
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        if (each[m] <= 0 || selling[m] <= 1e-9)
          continue;
        const double part = std::min(selling[m], 1.0);
        const double loss =
            (income.at(m, selling[m]) - income.at(m, selling[m] - part)) / (part * each[m]);
        if (best == kModules || loss < least) {
          best = m;
          least = loss;
        }
      }
      if (best == kModules)
        return false;
      const double step =
          std::min({std::max(fleet.counts[best] / 10, 1.0), selling[best], lacking / each[best]});
      selling[best] -= step;
      lacking -= step * each[best];
    }
  }
  double net = -fleet.upkeep;
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
    net += income.at(m, selling[m]);
  return quarters >= rest.moneyLead &&
      fleet.wealth + (quarters - rest.moneyLead) * net >= rest.cost;
}

Strategist::Estimate Strategist::quartersToGoal(
    const Board &board,
    const IncomeTable &income,
    Fleet fleet,
    Outlook rest) const {
  const auto &state = board.state();
  double all = -fleet.upkeep;
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
    all += income.at(m, fleet.counts[m]);
  constexpr double kLongest = 400;
  double delays = rest.stations / fleet.permits +
      std::clamp((rest.cost - fleet.wealth) / std::max(all, 10.0), 0.0, kLongest);
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    if (rest.levels[t] <= 0)
      continue;
    // With no module that researches it, count on the cheapest one.
    std::size_t cheapest = kModules;
    double price = 0;
    double levels = 0;
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
      if (!links(state.technologies[t], m))
        continue;
      levels += fleet.counts[m] * research_->levels(m, t, fleet.tries.of(m));
      if (policy_.bias[m] == 0 || !board.technologyReached(player_, m))
        continue;
      const double own = value(state.module_definitions[m].purchase_price) + supportPrice(state, m);
      if (cheapest == kModules || own < price) {
        cheapest = m;
        price = own;
      }
    }
    delays += std::min(rest.lead[t] + rest.levels[t] / std::max(levels, 0.5), kLongest);
    if (levels > 0 || cheapest == kModules)
      continue;
    fleet.counts[cheapest] += 1;
    fleet.wealth -= price;
    fleet.upkeep += value(state.module_definitions[cheapest].operating_cost);
  }
  double low = 0;
  double high = kNever;
  if (reachable(income, fleet, rest, kNever)) {
    while (high - low > 0.02 * std::max(low, 0.5)) {
      const double middle = (low + high) / 2;
      (reachable(income, fleet, rest, middle) ? high : low) = middle;
    }
  }
  constexpr double kShare = 0.1;
  return {high, high + kShare * delays};
}

// Opens the station when `needed` ticks remain after the loans and the licence are paid.
bool Strategist::openTarget(Board &board, Target &target, double needed) {
  const auto &player = board.state().players[player_];
  const auto loans = player.loans.ticks();
  if (board.state().play.station_permits[player_] == 0 ||
      value(player.cash) < loans + kLicence + std::max(needed, 0.0))
    return false;
  if (loans != 0 && !board.bank(player_, BankOperation::kPayLoan, loans))
    return false;
  target.station = board.openStation(player_, target.project.classCode, target.project.place);
  return target.station.has_value();
}

// Freighters at rest hand over their cargo, and come home when there is more to carry.
void Strategist::unloadCargo(Board &board) {
  const auto &state = board.state();
  for (auto &site : sites_) {
    const auto &station = state.stations[site.station];
    if (station.station_class != kCargolinerClass || station.arrival != 0)
      continue;
    for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
      const auto first = std::find_if(
          site.cargo.begin(), site.cargo.end(), [&](const auto &step) { return step.module == m; });
      if (first == site.cargo.end() || board.unload(player_, site.station, first->spot.cell) == 0)
        continue;
      const auto units = supplyOf(state, m, true);
      const auto gone =
          std::stable_partition(site.cargo.begin(), site.cargo.end(), [&](const auto &step) {
            return station.module_cells[step.spot.cell] == step.module;
          });
      for (auto step = gone; step != site.cargo.end(); ++step) {
        site.layout.remove(shapes_, step->module, step->spot);
        site.spare.life -= units.life;
        site.spare.gym -= units.gym;
        site.spare.power -= units.power;
      }
      site.cargo.erase(gone, site.cargo.end());
      site.full.fill(false);
    }
    if (!site.cargo.empty())
      continue;
    site.bound.reset();
    const auto missing = missingCargo(state, false);
    bool more = false;
    for (std::size_t i = 0; i < targets_.size(); ++i)
      more = more || (!(targets_[i].project.place == Place{}) && total(missing[i]) > 0);
    if (placeOf(station) == Place{} || !more || !board.launch(player_, site.station, Place{}))
      (void)board.setCargoliner(player_, site.station, false);
    // One freighter stays free for the cargo that is still to come, with Shuttles all of them.
    if (more && placeOf(station) == Place{} &&
        (board.shuttles() ||
         std::none_of(sites_.begin(), sites_.end(), [](const auto &other) { return other.bound; })))
      site.bound = Place{};
  }
}

// What the station can take aboard of the missing cargo.
Strategist::Load
Strategist::loadFor(const Board &board, const Site &site, std::array<int, kModules> missing) const {
  Site copy = site;
  Load load;
  const auto add = [&](std::size_t module, bool cargo) {
    auto bundle = bundleFor(board.state(), copy, module, cargo);
    if (!bundle)
      return false;
    copy.layout = bundle->layout;
    copy.spare = bundle->spare;
    load.price += bundle->price;
    return true;
  };
  if (!hasDrive(board.state().stations[site.station]) && !add(kPropulsionUnit, false))
    return {};
  for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
    for (; missing[m] > 0; --missing[m], ++load.modules) {
      if (!add(m, true))
        return load;
    }
  }
  return load;
}

// Puts aboard what loadFor() counted.
void Strategist::loadShip(Board &board, Site &site, std::array<int, kModules> &missing) {
  const auto &state = board.state();
  if (!hasDrive(state.stations[site.station])) {
    const auto drive = bundleFor(state, site, kPropulsionUnit);
    if (!drive || !build(board, site, *drive))
      return;
  }
  for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
    while (missing[m] > 0) {
      const auto bundle = bundleFor(state, site, m, true);
      if (!bundle || !build(board, site, *bundle))
        return;
      site.cargo.push_back(bundle->steps.back());
      --missing[m];
    }
  }
}

void Strategist::loadCargo(Board &board) {
  const auto &state = board.state();
  if (!board.technologyReached(player_, kPropulsionUnit) ||
      std::none_of(targets_.begin(), targets_.end(), [&](const auto &target) {
        return target.project.classCode == kDryDockClass && target.station &&
            state.stations[*target.station].complete;
      }))
    return;
  auto missing = missingCargo(state);
  for (std::size_t i = 0; i < targets_.size(); ++i) {
    const auto &project = targets_[i].project;
    if (targets_[i].done || project.place == Place{} || !cargoKnown(board, project))
      continue;
    const int lacking = total(missing[i]);
    if (lacking == 0)
      continue;
    // The colony's 100 modules cost 4,400 mcr upkeep per quarter, so they leave when the ore
    // is nearly there.
    constexpr double kLoading = 3; // quarters for all freighters
    if (project.classCode == kColony &&
        oreQuarters(state, true) > flightQuarters(state, Place{}, project.place) + kLoading)
      continue;
    Site *ship = nullptr;
    Load load;
    for (auto &site : sites_) {
      // A Communications Base must stay one.
      if (!isHome(state, site) ||
          (state.stations[site.station].station_class & kComBase) == kComBase)
        continue;
      const auto possible = loadFor(board, site, missing[i]);
      if (possible.modules > load.modules) {
        load = possible;
        ship = &site;
      }
    }
    if (static_cast<double>(load.modules) < std::min<double>(lacking, kFullLoad)) {
      if (auto *site = newSite(
              board, value(state.module_definitions[kPropulsionUnit].purchase_price), true)) {
        ship = site;
        load = loadFor(board, *site, missing[i]);
      } else if (load.modules * 3 < std::min(lacking, 30)) {
        continue; // not worth a flight
      }
    }
    // Cargo aboard pays its upkeep every quarter, so it is bought in the turn of the launch.
    if (ship == nullptr || value(state.players[player_].cash) < load.price)
      continue;
    loadShip(board, *ship, missing[i]);
    board.finishBuilding(player_);
    ship->bound = project.place;
    if (board.setCargoliner(player_, ship->station, true))
      (void)board.launch(player_, ship->station, project.place);
  }
}

Place Strategist::placeFor(std::size_t module) const {
  for (const auto &target : targets_) {
    if (!(target.project.place == Place{}) &&
        construction::class_accepts_module(
            target.project.classCode, static_cast<std::uint8_t>(module)))
      return target.project.place;
  }
  return {};
}

// The freighter at home that takes the module to the place: one that has cargo for it, an empty
// one, a station of no class with much room, or on a board that loads a new station.
Strategist::Site *Strategist::shipFor(Board &board, Place place, std::size_t module) {
  const auto &state = board.state();
  constexpr double kMostUsed = 60; // cells of 144; the drive and a full load take the others
  Site *best = nullptr;
  Site *spare = nullptr;
  int ships = 0;
  for (auto &site : sites_) {
    const auto &station = state.stations[site.station];
    const bool ship = hasDrive(station);
    ships += ship ? 1 : 0;
    if (!isHome(state, site) || site.full[module])
      continue;
    if (ship && site.bound && *site.bound == place)
      return &site;
    if (ship && site.cargo.empty() && best == nullptr)
      best = &site;
    if (!ship && !site.bound && station.station_class == kModular &&
        static_cast<double>(site.layout.cellsUsed()) <= kMostUsed &&
        (spare == nullptr || site.layout.cellsUsed() < spare->layout.cellsUsed()))
      spare = &site;
  }
  int left = 0; // cargo for all places
  const auto missing = missingCargo(state, false);
  for (std::size_t i = 0; i < targets_.size(); ++i)
    left += targets_[i].project.place == Place{} ? 0 : total(missing[i]);
  constexpr int kMostShips = 3;
  if (best != nullptr || ships >= std::min(1 + left / static_cast<int>(kFullLoad), kMostShips))
    return best;
  if (spare == nullptr && board.loading() && board.canProvide(player_, {kPropulsionUnit}))
    spare = newSite(board, value(state.module_definitions[kPropulsionUnit].purchase_price), true);
  if (spare == nullptr)
    return nullptr;
  const auto drive = bundleFor(state, *spare, kPropulsionUnit);
  if (!drive || !build(board, *spare, *drive))
    return nullptr;
  spare->bound = Place{};
  return spare;
}

// With Shuttles the cargo comes over some quarters, so a freighter gathers it: a station with a
// Propulsion Unit, which takes nothing else. It leaves with all that its place lacks, or with a
// good load.
void Strategist::shipCargo(Board &board) {
  const auto &state = board.state();
  if (!board.technologyReached(player_, kPropulsionUnit))
    return;
  auto missing = missingCargo(state, board.loading());
  for (std::size_t i = 0; i < targets_.size(); ++i) {
    const auto &project = targets_[i].project;
    if (targets_[i].done || project.place == Place{} || !cargoKnown(board, project))
      continue;
    for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
      while (missing[i][m] > 0 && board.canProvide(player_, {m})) {
        Site *ship = shipFor(board, project.place, m);
        if (ship == nullptr)
          break;
        const auto bundle = bundleFor(state, *ship, m, true);
        if (!bundle) {
          ship->full[m] = true; // the next one
          continue;
        }
        if (!build(board, *ship, *bundle))
          break;
        ship->cargo.push_back(bundle->steps.back());
        ship->bound = project.place;
        --missing[i][m];
      }
    }
  }
  board.finishBuilding(player_);
  constexpr std::size_t kGoodLoad = 20; // modules
  missing = missingCargo(state, false);
  for (auto &site : sites_) {
    if (site.cargo.empty() || !isHome(state, site))
      continue;
    const Place place = *site.bound;
    int lacking = 0;
    for (std::size_t i = 0; i < targets_.size(); ++i)
      lacking += targets_[i].project.place == place && cargoKnown(board, targets_[i].project)
          ? total(missing[i])
          : 0;
    if ((lacking == 0 || site.cargo.size() >= kGoodLoad) &&
        board.setCargoliner(player_, site.station, true))
      (void)board.launch(player_, site.station, place);
  }
}

// Science Lab and Construction Base find more, a Transportation Base brings a permit.
static constexpr unsigned kUsefulClasses = 1U | 8U | 16U;

// Buys what one of the home stations lacks for the class; false when that was not possible.
bool Strategist::completeClass(Board &board, unsigned bit) {
  const auto &state = board.state();
  std::size_t cheapest = kModules;
  double price = 0;
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    if ((classBitOf(m) & bit) == 0 || !board.technologyReached(player_, m))
      continue;
    const double own = value(state.module_definitions[m].purchase_price) + supportPrice(state, m);
    if (cheapest == kModules || own < price) {
      cheapest = m;
      price = own;
    }
  }
  if (cheapest == kModules)
    return false;
  Site *best = nearestTo(board, bit, cheapest);
  if (best == nullptr)
    best = newSite(board, price);
  if (best == nullptr)
    return false;
  const int lacking = lackingFor(board, *best, bit, cheapest);
  return addTo(board, *best, cheapest, lacking) == lacking;
}

// Buys whatever brings the win nearer, most quarters saved per tick first.
void Strategist::investInGoal(
    Board &board,
    const IncomeTable &income,
    Market::Counts &counts,
    Fleet &fleet) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  std::array<bool, kModules> noRoom{};
  constexpr int kMostPurchases = 200;
  constexpr double kLeastGain = 0.005; // quarters
  for (int n = 0; n < kMostPurchases; ++n) {
    const auto rest = outlook(board, fleet.tries);
    const double now = quartersToGoal(board, income, fleet, rest).rank;
    const double cash = value(player.cash);
    struct Option {
      std::size_t module{};
      int count{};
      unsigned bit{};
      double price{};
      double gain{};
    } best;
    const auto consider = [&](Option option, const Tries &tries) {
      if (option.price > cash || option.count == 0)
        return;
      const auto &definition = state.module_definitions[option.module];
      Fleet with = fleet;
      with.counts[option.module] += option.count;
      with.wealth -= option.price;
      with.upkeep +=
          option.count * (value(definition.operating_cost) + supportUpkeep(state, option.module));
      with.tries = tries;
      with.permits += option.bit == 8 ? 1 : 0;
      const double saved = now - quartersToGoal(board, income, with, rest).rank;
      option.gain = saved / option.price;
      if (saved > kLeastGain && option.gain > best.gain)
        best = option;
    };
    for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
      if (policy_.bias[m] == 0 || noRoom[m] || (m == kHospital && !policy_.hospital) ||
          !board.technologyReached(player_, m))
        continue;
      const double own = value(state.module_definitions[m].purchase_price);
      const double each = std::max(own + supportPrice(state, m), 0.2 * own);
      const int lot = std::clamp(static_cast<int>(cash / (each * 12)), 1, 8);
      const bool room = std::any_of(sites_.begin(), sites_.end(), [&](const auto &site) {
        return isHome(state, site) && !site.bound && !site.full[m];
      });
      consider({m, lot, 0, each * lot + (room ? 0 : newStationPrice(state)), 0}, fleet.tries);
      const unsigned bit = classBitOf(m) & kUsefulClasses;
      const Site *site = bit == 0 ? nullptr : nearestTo(board, bit, m);
      if (site == nullptr)
        continue;
      const int lacking = lackingFor(board, *site, bit, m);
      auto tries = fleet.tries;
      tries.labs += bit == 1 ? 1 : 0;
      tries.bases += bit == 16 ? 1 : 0;
      consider({m, lacking, bit, each * lacking, 0}, tries);
    }
    if (best.count == 0)
      break;
    const auto before = bought_[best.module];
    bool bought = false;
    if (best.bit != 0) {
      Site *site = nearestTo(board, best.bit, best.module);
      bought = site != nullptr && addTo(board, *site, best.module, best.count) > 0;
      if (!bought)
        noRoom[best.module] = true;
    } else {
      for (int i = 0; i < best.count; ++i) {
        const auto purchase = buyModule(board, best.module, 0);
        if (purchase != Purchase::kDone) {
          noRoom[best.module] = true;
          break;
        }
        bought = true;
      }
    }
    counts[best.module] += bought_[best.module] - before;
    if (bought) {
      board.finishBuilding(player_);
      fleet = fleetOf(board, counts);
    }
  }
}

Strategist::Fleet Strategist::fleetOf(const Board &board, const Market::Counts &counts) const {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  Fleet fleet;
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
    fleet.counts[m] = counts[m];
  const auto figures = game::finance::lastQuarter(state, player_);
  // The bank's last loan need not be paid back before the win.
  fleet.wealth = value(player.cash) + value(player.savings) - value(player.loans) +
      (policy_.borrow ? value(figures.loanLimit) : 0);
  for (const auto &site : sites_) {
    for (const std::size_t m : state.stations[site.station].module_cells) {
      if (m < kModules)
        fleet.upkeep += value(state.module_definitions[m].operating_cost);
    }
  }
  fleet.tries = triesOf(board);
  for (const auto &site : sites_) {
    const auto code = state.stations[site.station].station_class;
    fleet.permits += code >= kModular && (code & 8U) != 0 ? 1 : 0;
  }
  return fleet;
}

// The levels that later quarters cannot bring are researched now, by the modules that lose the
// least income.
void Strategist::assignForGoal(
    Board &board,
    Market &market,
    const IncomeTable &income,
    const Fleet &fleet) {
  const auto &state = board.state();
  const auto rest = outlook(board, fleet.tries);
  const double expected = quartersToGoal(board, income, fleet, rest).quarters;
  progress_ = {expected, fleet.wealth / 10, rest.cost / 10, rest.levels};
  // Hold on to the earliest win that was ever expected, or every quarter would put the
  // research off to the next one.
  deadline_ = std::min(deadline_, state.quarter + expected);
  if (state.mission.quarter_limit != 0)
    deadline_ = std::min<double>(deadline_, state.mission.quarter_limit + 1 - policy_.slack);
  const double quarters = deadline_ - state.quarter;
  Market::Counts owned{};
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
    owned[m] = state.players[player_].module_count[m];
  auto selling = owned;
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    if (rest.levels[t] <= 0)
      continue;
    std::array<double, kModules> each{};
    double all = 0;
    double now = policy_.margin * rest.levels[t];
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
      each[m] = research_->levels(m, t, fleet.tries.of(m));
      all += owned[m] * each[m];
      now -= (owned[m] - selling[m]) * each[m];
    }
    now -= std::max(quarters - rest.lead[t] - 1, 0.0) * all;
    while (now > 0) {
      std::size_t best = kModules;
      double least = 0;
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        if (each[m] <= 0 || selling[m] == 0)
          continue;
        const double loss = (income.at(m, selling[m]) - income.at(m, selling[m] - 1)) / each[m];
        if (best == kModules || loss < least) {
          best = m;
          least = loss;
        }
      }
      if (best == kModules)
        break;
      --selling[best];
      now -= each[best];
    }
  }
  applyUses(board, market, owned, selling);
}

// A station with room for the cargo is kept free for it when the launch is near.
void Strategist::reserveShip(Board &board, double quartersToLaunch) {
  const auto &state = board.state();
  constexpr double kNear = 3; // quarters
  constexpr double kCells = 45; // the drive, 12 cargo modules and what connects them
  if (quartersToLaunch > kNear || std::any_of(sites_.begin(), sites_.end(), [](const auto &site) {
        return site.bound.has_value();
      }))
    return;
  Site *best = nullptr;
  for (auto &site : sites_) {
    if (isHome(state, site) &&
        (state.stations[site.station].station_class & kComBase) != kComBase &&
        144 - static_cast<double>(site.layout.cellsUsed()) >= kCells &&
        (best == nullptr || site.layout.cellsUsed() < best->layout.cellsUsed()))
      best = &site;
  }
  if (best == nullptr)
    best = newSite(board, 0, true);
  if (best != nullptr)
    best->bound = Place{};
}

// The stations of the goal come before all others, because they need the permits: first a
// freighter, then the Dry Dock, then what is complete at once, and last the stations that wait
// for a freighter.
void Strategist::openStations(Board &board) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  const auto rest = outlook(board, triesOf(board));
  const auto figures = game::finance::lastQuarter(state, player_);
  const double loanLimit = policy_.borrow ? value(figures.loanLimit) : 0;
  const auto worth = [&] { return value(player.cash) - value(player.loans); };
  const bool rich = worth() > 2 * rest.cost;
  double toLaunch = kNever;
  if (rest.shipping && !board.shuttles()) {
    toLaunch = 0;
    if (levelsMissing(state, kPropulsionUnit) > 0 || rest.levels != decltype(rest.levels){})
      toLaunch = std::max(progress_.quarters - rest.shipLead - 1, 1.0);
    if (progress_.quarters == 0)
      toLaunch = kNever; // the first turn
    reserveShip(board, toLaunch);
  }
  const auto missing = missingCargo(state);
  const auto ashore = missingCargo(state, false);
  const auto price = [&](std::size_t i) {
    double sum = 0;
    for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m)
      sum += missing[i][m] * value(state.module_definitions[m].purchase_price);
    return sum;
  };
  // The colony's station collects ore as soon as it is open, even without a module.
  const auto coming = [&](std::uint8_t code) {
    for (std::size_t i = 0; i < targets_.size(); ++i) {
      if (targets_[i].project.classCode == code && total(missing[i]) == 0)
        return true;
    }
    return false;
  };
  const bool ore =
      coming(kOreMine) && coming(kCatcher) && coming(kMaterialsPlant) && coming(kFabricationPlant);
  // With Shuttles a freighter brings the cargo of a station in parts.
  const auto partAboard = [&](std::size_t i) {
    for (std::size_t m = kFirstCargo; board.shuttles() && m <= kLastCargo; ++m) {
      if (construction::class_accepts_module(
              targets_[i].project.classCode, static_cast<std::uint8_t>(m)) &&
          ashore[i][m] < state.module_definitions[m].cargo_needed)
        return true;
    }
    return false;
  };
  for (const int stage : {0, 1, 2}) {
    for (std::size_t i = 0; i < targets_.size(); ++i) {
      auto &target = targets_[i];
      const auto code = target.project.classCode;
      if (target.done || target.station || code >= kModular)
        continue;
      const bool away = !(target.project.place == Place{});
      const bool known = cargoKnown(board, target.project);
      if (stage == 0 && code == kDryDockClass) {
        if (rest.shipping && !board.shuttles() ? toLaunch <= 2 : known)
          (void)openTarget(board, target, known ? price(i) - loanLimit : 0);
      } else if (stage == 1 && !away && known) {
        (void)openTarget(board, target, price(i) - loanLimit);
      } else if (
          stage == 2 && away &&
          (rich || total(missing[i]) == 0 || partAboard(i) || (code == kColony && ore))) {
        (void)openTarget(board, target, 0); // its cargo or its ore is on the way
      }
    }
    if (stage == 1 && rich) {
      for (auto &target : targets_) {
        if (!target.done && !target.station && target.project.classCode < kModular)
          (void)openTarget(board, target, 0);
      }
    }
  }
}

// The stations of the goal and their cargo.
void Strategist::supplyGoal(Board &board) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  openStations(board);
  unloadCargo(board);
  auto missing = missingCargo(state, board.loading());
  const bool poor = value(player.cash) < 2 * outlook(board, triesOf(board)).cost;
  if (policy_.borrow && poor && (!board.shuttles() || board.loading()))
    borrowAll(board);
  for (std::size_t i = 0; i < targets_.size(); ++i) {
    const auto &target = targets_[i];
    if (target.done || !target.station || !(target.project.place == Place{}))
      continue;
    for (std::size_t m = kFirstCargo; m <= kLastCargo; ++m) {
      while (missing[i][m] > 0 && board.deliver(player_, *target.station, m))
        --missing[i][m];
    }
  }
  observe(state, state.quarter);
  if (board.shuttles())
    shipCargo(board);
  else
    loadCargo(board);
  board.finishBuilding(player_);
}

void Strategist::playGoalTurn(
    Board &board,
    Market &market,
    Market::Counts &counts,
    model::RandomSource &choice) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  const auto &modules = state.module_definitions;
  const auto figures = game::finance::lastQuarter(state, player_);
  const double loanLimit = policy_.borrow ? value(figures.loanLimit) : 0;
  const bool buys = !board.shuttles() || board.loading();
  if (!board.shuttles())
    supplyGoal(board);

  if (buys && state.quarter <= policy_.grow) {
    // A module that will be needed for research keeps its price.
    const auto rest = outlook(board, triesOf(board));
    std::array<double, kModules> keep{};
    constexpr double kResearchQuarters = 3;
    for (std::size_t t = 0; t < kTechnologies; ++t) {
      if (rest.levels[t] <= 0)
        continue;
      double levels = 0;
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
        levels += counts[m] * research_->levels(m, t, 0);
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        if (links(state.technologies[t], m) && levels * kResearchQuarters < rest.levels[t])
          keep[m] = value(modules[m].purchase_price);
      }
    }
    (void)invest(board, market, counts, static_cast<unsigned>(policy_.horizon), 1, keep, choice);
    board.finishBuilding(player_);
  }
  const IncomeTable income(market, policy_.pricing);
  auto fleet = fleetOf(board, counts);
  if (buys && state.quarter > policy_.grow) {
    for (const auto &target : targets_) {
      if (target.done || target.project.classCode < kModular)
        continue;
      // A class the goal needs: once it is all that is left to pay, or can be paid as well.
      const auto rest = outlook(board, fleet.tries);
      const bool carrying = std::any_of(
          sites_.begin(), sites_.end(), [](const auto &site) { return !site.cargo.empty(); });
      if (carrying || value(player.cash) + loanLimit >= rest.cost)
        (void)completeClass(board, target.project.classCode & 0x1FU);
      board.finishBuilding(player_);
      for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
        counts[m] = state.players[player_].module_count[m];
      fleet = fleetOf(board, counts);
    }
    investInGoal(board, income, counts, fleet);
    board.finishBuilding(player_);
  }
  assignForGoal(board, market, income, fleet);
  board.finishBuilding(player_);
  if (!board.shuttles())
    repayForGoal(board);
  observe(state, state.quarter);
}

// Loans cost more than savings bring: money that has no use soon pays them.
void Strategist::repayForGoal(Board &board) {
  const auto &player = board.state().players[player_];
  constexpr double kSoon = 5; // quarters
  if (progress_.quarters > kSoon ||
      value(player.cash) > outlook(board, triesOf(board)).cost + value(player.loans))
    (void)board.bank(
        player_, BankOperation::kPayLoan, std::min(player.cash.ticks(), player.loans.ticks()));
}

} // namespace eos::game::opponents::expert
