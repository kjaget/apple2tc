#include "Sim.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>

#include "../data/generated/computer_plans.hpp"
#include "../game/activities/Activities.hpp"
#include "../game/activities/ProbeFlight.hpp"
#include "../game/activities/ShuttleSchedule.hpp"
#include "../game/commands/Common.hpp"
#include "../game/events/Events.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
#include "../game/settlement/Commerce.hpp"
#include "../game/settlement/Settlement.hpp"

namespace eos::balance {

namespace construction = game::construction;
namespace settlement = game::settlement;
using game::Command;
using model::Megacredits;
using model::Player;

// splitmix64's output function.
std::uint64_t mix(std::uint64_t value) noexcept {
  value += 0x9E3779B97F4A7C15ULL;
  value = (value ^ (value >> 30U)) * 0xBF58476D1CE4E5B9ULL;
  value = (value ^ (value >> 27U)) * 0x94D049BB133111EBULL;
  return value ^ (value >> 31U);
}

void StreamRandom::startQuarter(unsigned quarter) {
  quarter_ = quarter;
  for (auto &stream : streams_)
    stream.counter = 0;
}

std::uint32_t StreamRandom::next(std::uint32_t ceiling, const char *label) {
  std::uint64_t name = 1469598103934665603ULL; // FNV-1a
  for (const char *c = label; *c != 0; ++c)
    name = (name ^ static_cast<unsigned char>(*c)) * 1099511628211ULL;
  auto stream = std::find_if(
      streams_.begin(), streams_.end(), [&](const auto &s) { return s.label == name; });
  if (stream == streams_.end())
    stream = streams_.insert(streams_.end(), {name, 0});
  const auto value = mix(mix(mix(seed_ ^ name) + quarter_) + stream->counter++);
  return static_cast<std::uint32_t>(((value >> 32U) * ceiling) >> 32U);
}

namespace {

// Letters and digits only, in lower case.
std::string plain(std::string_view text) {
  std::string result;
  for (const char c : text) {
    if (c >= 'A' && c <= 'Z')
      result += static_cast<char>(c - 'A' + 'a');
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
      result += c;
  }
  return result;
}

template <std::size_t N>
std::string plain(const model::NameRecord<N> &name) {
  return plain(std::string_view(reinterpret_cast<const char *>(name.bytes.data()), N));
}

template <typename Table>
std::size_t indexOf(const Table &table, const std::string &name, const std::string &key) {
  if (!name.empty() && name.find_first_not_of("0123456789") == std::string::npos) {
    const auto index = std::stoul(name);
    if (index < table.size())
      return index;
  }
  std::size_t found = table.size();
  for (std::size_t i = 0; i < table.size(); ++i) {
    const auto full = plain(table[i].name);
    if (full == plain(name))
      return i;
    if (full.rfind(plain(name), 0) == 0) {
      if (found != table.size())
        throw std::invalid_argument("more than one name fits " + key);
      found = i;
    }
  }
  if (found == table.size())
    throw std::invalid_argument("no such name in " + key);
  return found;
}

double number(const Change &change) {
  std::size_t end = 0;
  double value = 0;
  try {
    value = std::stod(change.second, &end);
  } catch (const std::exception &) {
    end = 0;
  }
  if (end == 0 || end != change.second.size())
    throw std::invalid_argument("not a number: " + change.first + "=" + change.second);
  return value;
}

Megacredits money(double credits) {
  return Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(std::lround(std::max(credits, 0.0) * 10)));
}

} // namespace

void applyChange(state::GameState &state, Experiment &experiment, const Change &change) {
  const auto &key = change.first;
  const auto first = key.find('.');
  const auto last = key.rfind('.');
  const auto group = key.substr(0, first);
  const auto field = last == std::string::npos ? std::string() : key.substr(last + 1);
  const auto name = last > first ? key.substr(first + 1, last - first - 1) : std::string();
  const double value = field == "shape" ? 0 : number(change);
  const auto whole = [&] { return static_cast<int>(std::lround(value)); };
  if (group == "module") {
    auto &m = state.module_definitions[indexOf(state.module_definitions, name, key)];
    if (field == "cost")
      m.purchase_price = money(value);
    else if (field == "op")
      m.operating_cost = m.operating_cost_last = money(value);
    else if (field == "charge")
      m.base_charge = money(value);
    else if (field == "life")
      m.life = static_cast<std::int8_t>(whole());
    else if (field == "gym")
      m.galley_gym = static_cast<std::int8_t>(whole());
    else if (field == "power")
      m.power = static_cast<std::int8_t>(whole());
    else if (field == "shape") { // as large as another module, with its docking sides
      const auto &other =
          state.module_definitions[indexOf(state.module_definitions, change.second, key)];
      m.tiles = other.tiles;
      m.connections = other.connections;
    } else if (field == "mass") // tons of cargo on a shuttle
      m.mass = static_cast<std::uint8_t>(whole());
    else if (field == "need") // the level to reach, 0 = A00, 150 = B50
      m.prerequisite_letter = static_cast<std::uint8_t>('A' + whole() / 100),
      m.prerequisite_number = static_cast<std::uint8_t>(whole() % 100);
    else
      throw std::invalid_argument("no such module field: " + key);
  } else if (group == "technology") {
    auto &t = state.technologies[indexOf(state.technologies, name, key)];
    if (field == "market") // value_c: the size of the market
      t.value_c = static_cast<std::uint32_t>(whole());
    else if (field == "price") // value_d: how hard a high charge is punished
      t.value_d = static_cast<std::uint32_t>(whole());
    else if (field == "spread")
      t.spread = static_cast<std::uint8_t>(whole());
    else if (field == "weight")
      t.weight = static_cast<std::uint8_t>(whole());
    else if (field == "demand")
      t.demand = t.demand_previous = static_cast<std::uint32_t>(std::lround(value * 10));
    else
      throw std::invalid_argument("no such technology field: " + key);
  } else if (key == "mission.cash") {
    for (auto &player : state.players)
      player.cash = money(value);
  } else if (key == "mission.quarters") {
    state.mission.quarter_limit = static_cast<std::uint8_t>(whole());
  } else if (key == "mission.goal") {
    state.mission.goal_b = static_cast<std::uint16_t>(whole());
  } else if (key == "rule.ad_decay") {
    experiment.adDecay = value;
  } else if (key == "rule.ad_cost") {
    experiment.adCost = value;
  } else if (key == "rule.ad_cap") {
    experiment.adCap = whole();
  } else if (key == "rule.life_cap") {
    experiment.lifeCap = whole();
  } else if (key == "rule.tries_cap") {
    experiment.triesCap = whole();
  } else if (key == "rule.level_cap") {
    experiment.levelCap = whole();
  } else if (key == "rule.debt_score") {
    experiment.debtScore = value;
  } else if (key == "rule.market_floor") {
    experiment.marketFloor = value;
  } else if (key == "rule.rotate") {
    experiment.rotate = value != 0;
  } else if (key == "rule.shuttles") {
    experiment.shuttles = value;
  } else if (key == "rule.level_growth") {
    experiment.levelGrowth = value;
  } else if (key == "rule.level_free") {
    experiment.levelFree = whole();
  } else if (key == "rule.price_falls") {
    experiment.fallChance = value;
  } else if (key == "rule.price_least") {
    experiment.fallLeast = value;
  } else if (key == "rule.ad_sum") {
    experiment.adSum = whole();
  } else if (key == "rule.together") {
    experiment.together = whole();
  } else if (key == "rule.fair_goals") {
    experiment.fairGoals = value != 0;
  } else {
    throw std::invalid_argument("unknown value: " + key);
  }
}

double levelCost(const Experiment &experiment, double level) noexcept {
  if (experiment.levelGrowth <= 0 || level < experiment.levelFree)
    return 1;
  return std::pow(1 + experiment.levelGrowth, std::floor((level - experiment.levelFree) / 100) + 1);
}

double climb(const Experiment &experiment, double level, double points) noexcept {
  while (points > 1e-9) {
    const double cost = levelCost(experiment, level);
    // To the next letter, or as far as the points reach.
    const double steps = std::min((std::floor(level / 100) + 1) * 100 - level, points / cost);
    level += steps;
    points -= steps * cost;
  }
  return level;
}

std::pair<double, double> fairEnhancements(std::size_t tries) noexcept {
  constexpr double kMiss = 0.8; // of one roll for a Breakthrough
  constexpr double kRare = 0.02; // the original's chance without a Science Lab
  return {4 * (1 - std::pow(kMiss, static_cast<double>(tries) + 1)), kRare};
}

AdStrengths adStrengths(const state::GameState &state) noexcept {
  AdStrengths strengths{};
  for (std::size_t t = 0; t < kTechnologies; ++t)
    strengths[t] = state.technologies[t].ad_strength;
  return strengths;
}

// SettlementService::usePercent (game/settlement/UsePercent.cpp) with a wider sum.
void usePercentStep(state::GameState &state, const Experiment &experiment) {
  settlement::SettlementScratch scratch;
  StreamRandom none(0);
  (void)settlement::SettlementService{}.runStep(
      settlement::SettlementStep::kUsePercent, state, scratch, none);
  if (experiment.adSum == 0)
    return;
  for (std::size_t m = settlement::kFirstCommerce; m <= settlement::kLastCommerce; ++m) {
    std::int64_t linked = 0;
    std::int64_t price = 0;
    std::int64_t demand = 0;
    for (const auto &technology : state.technologies) {
      if (!settlement::links(technology, m))
        continue;
      ++linked;
      price += static_cast<std::int64_t>(technology.value_d) * 100;
      demand += static_cast<std::int64_t>(technology.demand) * 1000 / 2000;
    }
    for (std::size_t p = 0; linked != 0 && p < kPlayers; ++p) {
      auto &player = state.players[p];
      int sum = 0;
      for (const auto &technology : state.technologies)
        sum += settlement::links(technology, m) ? technology.ad_strength[p] : 0;
      if (sum <= 0xFF || settlement::commerceCount(player, m) == 0)
        continue; // the byte holds it
      const std::int64_t level = std::min(sum, experiment.adSum) / linked;
      const std::int64_t value = demand / linked;
      const std::int64_t fair = state.module_definitions[m].base_charge.ticks() * value / 1000;
      const std::int64_t each = price != 0 ? fair * 100 / (price / linked) : 0;
      const std::int64_t divisor = each * 1050 / 100 - each * value / 2000;
      const std::int64_t slope = divisor != 0 ? 100000 / divisor : 0;
      const std::int64_t charge = player.charge[m - settlement::kFirstCommerce].ticks();
      const std::int64_t use = charge >= fair ? 50 + level - (charge - fair) * slope / 1000
                                              : 50 + level + (fair - charge) * slope / 1000;
      player.use_percent[m - settlement::kFirstCommerce] =
          static_cast<std::uint8_t>(std::clamp<std::int64_t>(use, 0, 250) + 1);
    }
  }
}

int technologyLevel(const state::GameState &state, std::size_t technology, std::size_t player) {
  const auto &t = state.technologies[technology];
  return (t.level_letter[player] - 'A') * 100 + t.level_progress[player];
}

state::GameState newGame(
    const GameSetup &setup,
    const std::vector<Change> &changes,
    Experiment &experiment,
    model::RandomSource *rng) {
  // The steps of Game::setupGame, in its order.
  auto state = state::game_state_from_record(setup.mission);
  state.play.version = 1;
  state.play.mission = static_cast<std::uint8_t>(setup.mission);
  state.play.seed = setup.portSeed;
  state.play.shuttles = setup.flags.shuttles;
  state.play.sponsors = setup.flags.sponsors;
  state.play.ads = setup.flags.ads;
  state.play.own_technology_spread = setup.ownSpread;
  state.quarter = 0;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    auto &player = state.players[p];
    const auto kind = setup.kinds[p];
    player.name.bytes.fill(0);
    if (kind != game::PlayerKind::kEmpty)
      player.name.bytes[0] = static_cast<std::uint8_t>('1' + p);
    player.type = kind == game::PlayerKind::kHuman ? model::PlayerType::kHuman
        : kind == game::PlayerKind::kComputer      ? model::PlayerType::kComputer
                                                   : model::PlayerType::kEmpty;
    state.play.kinds[p] = static_cast<std::uint8_t>(kind);
    state.play.colors[p] = static_cast<std::uint8_t>(p);
  }
  for (const auto &change : changes)
    applyChange(state, experiment, change);
  for (std::size_t m = 0; m < kModules; ++m)
    experiment.firstPrices[m] = {
        state.module_definitions[m].operating_cost.ticks(),
        state.module_definitions[m].purchase_price.ticks()};
  state.stations.clear();
  for (std::size_t p = 0; p < kPlayers; ++p)
    state.stations.push_back(
        game::makeStationRecord(p, 0, model::raw(model::PlanetId::kEarth), 0, 0));
  state.random.restore(model::kInitialRngState);
  std::uint32_t skip = setup.portSeed;
  if (rng != nullptr) // the re-roll of Search Life's places uses the state's generator
    skip = rng->next(65536, "setup:places");
  for (std::uint32_t i = 0; i < skip; ++i)
    (void)state.random.draw(16);
  game::rerollLocationEntries(state);
  model::RandomSource &source = rng != nullptr ? *rng : state.random;
  state.play.growth_random = static_cast<std::uint8_t>(source.next(90, "setup:growth-random"));
  std::array<std::uint8_t, kTechnologies> spreads{};
  for (std::size_t t = 0; t < spreads.size(); ++t)
    spreads[t] = state.technologies[t].spread;
  const auto factors = settlement::drawNewGameFactors(
      spreads, setup.ownSpread, settlement::kGrowthBase, state.play.growth_random, source);
  for (std::size_t t = 0; t < factors.size(); ++t)
    state.technologies[t].growth_factor = factors[t];
  settlement::SettlementScratch scratch;
  (void)settlement::SettlementService{}.settleQuarter(state, scratch, source);
  game::events::quarterEndTopic(state, source);
  return state;
}

ComputerTweaks parseComputer(const std::string &text) {
  ComputerTweaks tweaks;
  std::size_t from = text.find('+');
  while (from != std::string::npos) {
    const auto to = text.find('+', from + 1);
    const auto word = text.substr(from + 1, to == std::string::npos ? to : to - from - 1);
    if (word == "loans")
      tweaks.loans = true;
    else if (word == "plan")
      tweaks.plan = true;
    else if (word == "shuttles")
      tweaks.shuttles = true;
    else if (word.rfind("last=", 0) == 0)
      tweaks.researchLast = std::stoi(word.substr(5));
    else
      throw std::invalid_argument("unknown computer improvement: " + word);
    from = to;
  }
  return tweaks;
}

namespace {

// What a station plan earns per quarter at the fair charge, per tick of its price.
double planReturn(const state::GameState &state, std::uint8_t number) {
  const auto &plan = data::kComputerPlans[number];
  double price = 0;
  double earned = 0;
  for (std::size_t i = 0; i < plan.count; ++i) {
    const std::size_t m = data::kComputerPlanModules[plan.first + i].module;
    const auto &definition = state.module_definitions[m];
    price += definition.purchase_price.ticks();
    earned -= definition.operating_cost.ticks();
    double demand = 0;
    int linked = 0;
    for (const auto &technology : state.technologies) {
      if (std::find(technology.modules.begin(), technology.modules.end(), m) ==
          technology.modules.end())
        continue;
      demand += technology.demand / 2000.0;
      ++linked;
    }
    if (linked > 0)
      earned += definition.base_charge.ticks() * demand / linked;
  }
  return earned / price;
}

// Answers the draw that chooses a computer player's station plan with the technology that
// leads to the best plan; every other draw goes to the source.
class PlanChooser final : public model::RandomSource {
public:
  PlanChooser(const state::GameState &state, model::RandomSource &source)
      : state_(state), source_(source) {}
  std::uint32_t next(std::uint32_t ceiling, const char *label) override {
    const auto drawn = source_.next(ceiling, label);
    if (std::string_view(label) != "computer:technology")
      return drawn;
    std::uint32_t best = drawn;
    double most = -1e9;
    for (std::uint32_t first = 0; first < ceiling; ++first) {
      const double value = planReturn(state_, planFrom(first));
      if (value > most) {
        most = value;
        best = first;
      }
    }
    return best;
  }

private:
  // As choosePlan() in game/opponents/Opponents.cpp.
  [[nodiscard]] std::uint8_t planFrom(std::size_t first) const {
    std::size_t chosen = first;
    std::uint32_t change = 0;
    for (std::size_t n = 0; n < kTechnologies; ++n) {
      const auto &technology = state_.technologies[(first + n) % kTechnologies];
      change = technology.demand - technology.demand_previous;
      if ((change >> 31U) == 0 && technology.demand >= 2100) {
        chosen = (first + n) % kTechnologies;
        break;
      }
    }
    return (change & 1U) == 0 ? data::kComputerPlanEven[chosen] : data::kComputerPlanOdd[chosen];
  }
  const state::GameState &state_;
  model::RandomSource &source_;
};

// The free cargo of the flights launching in a quarter that one person's looks at the schedule
// make (scheduleShuttleFlights): a fifth of them belong to others, the rest take 2 or 4 tons.
double tonsIn(unsigned quarter) {
  if (quarter < 3)
    return quarter == 2 ? 14 : 0;
  const unsigned flights =
      (quarter - 1) / 4 + 3 + (quarter - 2) / 4 + 1 + (quarter > 3 ? (quarter - 3) / 8 + 1 : 0);
  return 1.92 * flights;
}

// Takes back the last modules of the plan that the computer player placed beyond `tons`.
// `first` is the build step at which its turn began.
void sendBack(state::GameState &state, model::Station &station, unsigned first, double tons) {
  constexpr std::uint8_t kPlanEnd = 0xFF;
  const auto &plan = data::kComputerPlans[station.computer_plan];
  auto &owner = state.players[station.owner];
  const auto part = [&](std::size_t entry) {
    return data::kComputerPlanModules[plan.first + entry];
  };
  std::size_t end =
      station.computer_build_step == kPlanEnd ? plan.count : station.computer_build_step / 2U;
  for (std::size_t entry = first / 2U; entry < end; ++entry)
    tons -= state.module_definitions[part(entry).module].mass;
  while (tons < 0 && end > first / 2U) {
    const auto [module, rotation, cell] = part(--end);
    const auto &definition = state.module_definitions[module];
    tons += definition.mass;
    // The turn has already paid its interest of 7 % on the money that was left.
    owner.cash = Megacredits::from_ticks_unchecked(
        owner.cash.ticks() + definition.purchase_price.ticks() * 107U / 100U);
    --owner.module_count[module];
    if (module >= kFirstCommerce && (station.state_cells[cell] >> 4U) == 0)
      --owner.research_count[module - model::Player::kFirstCommerceType];
    station.module_cells[cell] = model::Station::kEmptyCell;
    station.state_cells[cell] = 0;
    station.computer_build_step = static_cast<std::uint8_t>(2 * end);
  }
  game::opponents::recomputeStationClass(station);
}

void playComputer(
    state::GameState &state,
    std::size_t p,
    const ComputerTweaks &tweaks,
    double cargoSpace,
    unsigned lastQuarter,
    model::RandomSource &rng) {
  auto &player = state.players[p];
  if (player.type != model::PlayerType::kComputer)
    return;
  if (tweaks.loans && state.quarter + 2U < lastQuarter) {
    Board board(state, Experiment{}, nullptr);
    const auto room = game::finance::lastQuarter(state, p).loanRoom.ticks();
    (void)board.bank(p, game::finance::BankOperation::kMakeLoan, room);
  }
  std::vector<unsigned> steps; // of each station before the turn
  for (const auto &station : state.stations)
    steps.push_back(station.computer_build_step);
  PlanChooser chooser(state, rng);
  game::opponents::playComputerTurn(
      state, p, tweaks.plan ? static_cast<model::RandomSource &>(chooser) : rng);
  steps.resize(state.stations.size()); // a new one began at 0
  for (std::size_t i = 0; tweaks.shuttles && i < steps.size(); ++i) {
    if (state.stations[i].owner == p && state.stations[i].computer_build_step != steps[i])
      sendBack(state, state.stations[i], steps[i], tonsIn(state.quarter) * cargoSpace);
  }
  if (tweaks.researchLast < 0)
    return;
  const bool research = lastQuarter < state.quarter + static_cast<unsigned>(tweaks.researchLast);
  for (auto &station : state.stations) {
    if (station.owner != p)
      continue;
    for (std::size_t cell = 0; cell < model::Station::kCellCount; ++cell) {
      const std::size_t m = station.module_cells[cell];
      if (m < kFirstCommerce || m > kLastCommerce)
        continue;
      auto &use = station.state_cells[cell];
      use = static_cast<std::uint8_t>((use & 0x0FU) | (research ? 0U : 0x10U));
    }
    (void)game::commands::gridChanged(state, station);
  }
  for (std::size_t i = 0; i < player.research_goal.size(); ++i)
    player.research_goal[i] = player.research_count[i] < 5 ? 1 : 2;
}

} // namespace

namespace {

// The levels before the quarter's research was added.
using Levels = std::array<std::array<int, kPlayers>, kTechnologies>;

// Makes the levels gained this quarter as dear as the experiment says, takes back every level
// above the cap and counts the technology points again.
void limitLevels(
    state::GameState &state,
    const Experiment &experiment,
    const Levels &before,
    model::RandomSource &rng) {
  const int cap = experiment.levelCap > 0 ? experiment.levelCap : kLastLevel;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    std::uint32_t points = 0;
    for (std::size_t t = 0; t < kTechnologies; ++t) {
      auto &technology = state.technologies[t];
      int level = technologyLevel(state, t, p);
      if (experiment.levelGrowth > 0 && level > before[t][p]) {
        const double reached = climb(experiment, before[t][p], level - before[t][p]);
        // The part of a level that is left over counts by chance.
        const double part = reached - std::floor(reached);
        level = static_cast<int>(reached) + (rng.next(10000, "rule:level") < part * 10000 ? 1 : 0);
      }
      level = std::min(level, cap);
      technology.level_letter[p] = static_cast<std::uint8_t>('A' + level / 100);
      technology.level_progress[p] = static_cast<std::uint8_t>(level % 100);
      points += static_cast<std::uint32_t>(technologyLevel(state, t, p)) * technology.weight / 100;
    }
    if (state.players[p].type != model::PlayerType::kEmpty)
      state.players[p].tech_points = static_cast<std::uint16_t>(points);
  }
}

// Experiment::fairGoals: draws again what the modules with the goal Enhancements found.
void fairGoals(
    state::GameState &state,
    const settlement::SettlementScratch &scratch,
    model::RandomSource &rng) {
  for (std::size_t p = 0; p < kPlayers; ++p) {
    auto &player = state.players[p];
    for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
      const std::size_t c = m - Player::kFirstCommerceType;
      if (player.research_goal[c] == 2)
        continue;
      const unsigned tries = scratch.research_tries[p] +
          (m >= 24 && m <= 26 ? scratch.advanced_research_tries[p] : 0U);
      const auto finds = fairEnhancements(tries);
      player.enhancements[c] = 0;
      player.breakthroughs[c] = 0;
      for (unsigned n = 0; n < player.research_count[c]; ++n) {
        for (int chance = 0; chance < 4; ++chance)
          player.enhancements[c] +=
              rng.next(10000, "rule:enhancement") < finds.first * 2500 ? 1 : 0;
        player.breakthroughs[c] +=
            rng.next(10000, "rule:rare-breakthrough") < finds.second * 10000 ? 1 : 0;
      }
    }
  }
}

// Experiment::fallChance: the mirror of step 13, by 1 / 1.2 to 1 / 1.3 and 1 / 1.1 to 1 / 1.2.
void priceFalls(state::GameState &state, const Experiment &experiment, model::RandomSource &rng) {
  const auto fallen = [&](Megacredits price, std::uint32_t base, std::uint32_t first) {
    const double factor = 10000.0 / (base + rng.next(1000, "rule:price-factor"));
    const double least = experiment.fallLeast * first;
    const double now = price.ticks();
    return Megacredits::from_ticks_unchecked(
        static_cast<std::uint32_t>(std::lround(std::min(now, std::max(now * factor, least)))));
  };
  const auto chance = static_cast<std::uint32_t>(std::lround(experiment.fallChance * 1000));
  constexpr std::size_t kPricedModules = 39; // as step 13
  for (std::size_t m = 0; m < kPricedModules; ++m) {
    auto &definition = state.module_definitions[m];
    if (rng.next(1000, "rule:upkeep-falls") < chance)
      definition.operating_cost =
          fallen(definition.operating_cost, 12000, experiment.firstPrices[m].first);
    if (rng.next(1000, "rule:price-falls") < chance)
      definition.purchase_price =
          fallen(definition.purchase_price, 11000, experiment.firstPrices[m].second);
  }
}

} // namespace

void nextQuarter(
    state::GameState &state,
    const Experiment &experiment,
    model::RandomSource &rng,
    const Computers &computers,
    unsigned lastQuarter) {
  using settlement::SettlementStep;
  for (std::size_t p = 0; p < kPlayers; ++p)
    playComputer(
        state,
        p,
        computers[p],
        experiment.shuttles == 0 ? 1 : experiment.shuttles,
        lastQuarter,
        rng);
  settlement::SettlementScratch scratch;
  settlement::SettlementService service;
  for (std::size_t i = 0; i < settlement::kSettlementStepCount; ++i) {
    const auto step = static_cast<SettlementStep>(i);
    const AdStrengths before = adStrengths(state);
    Levels levels{};
    for (std::size_t t = 0; t < kTechnologies; ++t) {
      for (std::size_t p = 0; p < kPlayers; ++p)
        levels[t][p] = technologyLevel(state, t, p);
    }
    if (service.runStep(step, state, scratch, rng) != model::MoneyError::kNone)
      throw std::runtime_error(
          "a debt outgrew the game's money in quarter " + std::to_string(state.quarter) +
          ", where the game refuses Next Quarter");
    // The experiments; none of them does anything at its default.
    if (step == SettlementStep::kUsePercent && experiment.adSum != 0)
      usePercentStep(state, experiment);
    if (step == SettlementStep::kResearchRolls && experiment.fairGoals)
      fairGoals(state, scratch, rng);
    if (step == SettlementStep::kPriceRises && experiment.fallChance > 0)
      priceFalls(state, experiment, rng);
    if (step == SettlementStep::kTechnologies) {
      constexpr std::uint32_t kBrake = 13 * 20; // of the 13 growth passes
      constexpr std::uint32_t kRecovery = 10100; // about +14 % per quarter
      for (auto &technology : state.technologies) {
        if (technology.demand < experiment.marketFloor * 10 && technology.growth_factor < kRecovery)
          technology.growth_factor = std::min(technology.growth_factor + kBrake, kRecovery);
      }
    }
    if (step == SettlementStep::kTechnologyLevels &&
        (experiment.levelCap > 0 || experiment.levelGrowth > 0))
      limitLevels(state, experiment, levels, rng);
    if (step != SettlementStep::kStationBonuses)
      continue;
    for (auto &tries : scratch.research_tries)
      tries = static_cast<std::uint8_t>(std::min<int>(tries, experiment.triesCap));
    for (std::size_t t = 0; t < kTechnologies; ++t) {
      for (std::size_t p = 0; p < kPlayers; ++p) {
        auto &strength = state.technologies[t].ad_strength[p];
        const int old = before[t][p];
        if (strength > experiment.lifeCap)
          strength = static_cast<std::uint8_t>(std::max(old, experiment.lifeCap));
        if (experiment.adDecay > 0)
          strength = static_cast<std::uint8_t>(
              std::lround(strength - experiment.adDecay * (static_cast<int>(strength) - 50)));
      }
    }
  }
  game::events::quarterEndTopic(state, rng);
}

void Board::startTurn(Cargo cargo) {
  catalogue_ = game::commands::catalogueOf(state_);
  cargo_ = cargo;
}

std::array<int, 3> Board::scheduleShuttles() {
  std::array<int, 3> added{};
  const auto count = [&](int sign) {
    for (const auto &flight : state_.vehicles) {
      const unsigned ahead = flight.launch_quarter - state_.quarter - 1U;
      if (ahead < added.size() && flight.cargo[0] == game::constants::kFreeRecord)
        added[ahead] += sign * state_.vehicle_definitions[flight.definition.value()].cargo_slots;
    }
  };
  count(-1);
  game::activities::scheduleShuttleFlights(state_);
  count(1);
  return added;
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
  // today (FINDINGS.md).
  if (!technologyReached(player, module) || !(placeOf(target) == Place{}) || target.arrival != 0 ||
      target.station_class == kCargolinerClass)
    return false;
  auto &owner = state_.players[player];
  const auto &definition = state_.module_definitions[module];
  if (!carries(definition.mass, definition.purchase_price.ticks()))
    return false;
  construction::PlaceModuleCommand request;
  request.row = spot.cell / construction::kGridWidth;
  request.column = spot.cell % construction::kGridWidth;
  request.rotation = static_cast<construction::Rotation>(spot.rotation);
  request.module = static_cast<std::uint8_t>(module);
  const construction::ConstructionService service;
  const auto placed = service.place(catalogue_, target, {owner.cash, 0}, request);
  if (!placed)
    return false;
  owner.cash = placed.cash;
  unloadFrom(definition);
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
  if (!carries(definition.mass, definition.purchase_price.ticks()))
    return false;
  const auto result = construction::ConstructionService{}.deliver(
      target,
      {owner.cash, 0},
      {static_cast<std::uint8_t>(module),
       definition.cargo_needed,
       definition.purchase_price,
       false});
  if (!result)
    return false;
  owner.cash = result.cash;
  unloadFrom(definition);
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
      static_cast<double>((kind + 1) * game::constants::kAdPriceStepTicks) * experiment_.adCost));
}

// Game::advertise, with the experiments' price and cap.
bool Board::advertise(std::size_t player, std::size_t technology, std::size_t kind) {
  if (!state_.play.ads || kind >= game::constants::kAdKinds)
    return false;
  const auto rest = state_.players[player].cash.checked_subtract(
      Megacredits::from_ticks_unchecked(adPrice(kind)));
  if (!rest)
    return false;
  state_.players[player].cash = rest.value;
  const int points = static_cast<int>(kind) + 1;
  if (experiment_.together == 1) {
    ads_[technology][player] += points;
    return true;
  }
  const int cap = std::min<int>(game::constants::kAdByteCap, experiment_.adCap);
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
  const int cap = std::min<int>(game::constants::kAdByteCap, experiment_.adCap);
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

} // namespace eos::balance
