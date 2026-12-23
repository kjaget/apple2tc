#include "Sim.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <variant>

#include "../data/generated/computer_plans.hpp"
#include "../game/activities/Activities.hpp"
#include "../game/commands/Common.hpp"
#include "../game/events/Events.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
#include "../game/settlement/Settlement.hpp"
#include "../state/Rebalanced.hpp"

namespace eos::balance {

namespace construction = game::construction;
namespace settlement = game::settlement;
using game::Command;
using model::Megacredits;
using model::Player;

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

// Runs `play`, which reads the time limit of the mission, with the limit that the level sees.
template <typename Play>
void withLimit(
    state::GameState &state,
    game::opponents::ComputerLevel level,
    unsigned quarters,
    Play play) {
  const auto limit = state.mission.quarter_limit;
  // Whoever plays as an Expert plans without a time limit as in the game.
  const bool asExpert = level == game::opponents::ComputerLevel::kExpert ||
      (level != game::opponents::ComputerLevel::kEasy && !state.play.shuttles &&
       !game::opponents::expert::missionGoal(state.play.mission).empty());
  if (quarters != 0 && (limit != 0 || !asExpert))
    state.mission.quarter_limit = static_cast<std::uint8_t>(quarters);
  play();
  state.mission.quarter_limit = limit;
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
    throw std::invalid_argument(
        "rule.market_floor is gone: the floor is part of the game's technology growth option"
        " (growth=own, the default)");
  } else if (key == "rule.rotate") {
    experiment.rotate = value != 0;
  } else if (key == "rule.shuttles") {
    throw std::invalid_argument("rule.shuttles is gone: use the scenario key shuttles=1");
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
  state.play.rebalanced = setup.rebalanced;
  if (state.play.rebalanced)
    state::applyRebalanced(state);
  experiment.shuttles = setup.flags.shuttles ? 1 : 0;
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
    state.play.levels[p] = static_cast<std::uint8_t>(setup.levels[p]);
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
  withLimit(state, game::opponents::ComputerLevel::kExpert, setup.quarters, [&] {
    game::opponents::startExperts(state, source);
  });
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

void playComputer(
    state::GameState &state,
    std::size_t p,
    const ComputerTweaks &tweaks,
    unsigned lastQuarter,
    model::RandomSource &rng) {
  auto &player = state.players[p];
  if (player.type != model::PlayerType::kComputer)
    return;
  if (tweaks.level) {
    withLimit(state, *tweaks.level, tweaks.limit, [&] {
      game::opponents::playComputerLevel(state, p, *tweaks.level, rng);
    });
    return;
  }
  if (tweaks.loans && state.quarter + 2U < lastQuarter) {
    const Rules rules; // the board keeps a reference
    Board board(state, rules, nullptr);
    const auto room = game::finance::lastQuarter(state, p).loanRoom.ticks();
    (void)board.bank(p, game::finance::BankOperation::kMakeLoan, room);
  }
  PlanChooser chooser(state, rng);
  game::opponents::playComputerTurn(
      state, p, tweaks.plan ? static_cast<model::RandomSource &>(chooser) : rng);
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

namespace {

// The flight that the game would take the module on, loaded and paid; false when none has the
// room or the money is short (Game::loadShuttle).
bool loadModule(
    state::GameState &state,
    std::size_t p,
    std::size_t module,
    std::vector<game::Command> *log) {
  if (!game::commands::technologyAvailable(state, p, module))
    return false;
  auto &owner = state.players[p];
  const auto &definition = state.module_definitions[module];
  for (std::size_t f = 0; f < state.vehicles.size(); ++f) {
    auto &flight = state.vehicles[f];
    if (flight.launch_quarter != state.quarter + 1U)
      continue;
    game::activities::LoadMissionCommand request;
    request.cargo_slots = state.vehicle_definitions[flight.definition.value()].cargo_slots;
    request.module = static_cast<std::uint8_t>(module);
    request.mass = definition.mass;
    request.player = static_cast<std::uint8_t>(p);
    request.cost = definition.purchase_price;
    const auto result = game::activities::ActivityService{}.load_mission(
        flight, game::commands::account(owner), request);
    if (!result)
      continue;
    game::commands::putAccount(owner, result.account);
    if (log != nullptr)
      log->push_back(game::LoadShuttle{p, f, module});
    return true;
  }
  return false;
}

// What the next turn would buy if it could place all that the player's next flights can carry
// and its money can pay: the player's own rules on a copy of the game.
std::vector<Command> rehearse(
    Strategist &player,
    std::size_t p,
    const state::GameState &state,
    const Experiment &experiment,
    unsigned lastQuarter,
    StreamRandom choice) {
  Board::Cargo cargo;
  for (const auto &flight : state.vehicles) {
    if (flight.launch_quarter != state.quarter + 1U)
      continue;
    const auto slots = state.vehicle_definitions[flight.definition.value()].cargo_slots;
    for (std::size_t i = 0; i < slots; ++i)
      cargo.tons += flight.cargo[i] == game::constants::kFreeRecord ? 1 : 0;
  }
  const auto &owner = state.players[p];
  cargo.money = owner.cash.add_held(owner.savings).ticks();
  auto copy = state;
  ++copy.quarter;
  std::vector<Command> log;
  Board board(copy, experiment, &log);
  player.setCargo(cargo);
  player.playTurn(board, lastQuarter, choice);
  return log;
}

// The module that a command buys.
std::optional<std::size_t> boughtBy(const Command &command) {
  if (const auto *place = std::get_if<game::PlaceModule>(&command))
    return place->module;
  if (const auto *deliver = std::get_if<game::Deliver>(&command))
    return deliver->module;
  return std::nullopt;
}

// The station of a command that an order holds.
std::size_t &stationOf(Command &command) {
  if (auto *place = std::get_if<game::PlaceModule>(&command))
    return place->station;
  if (auto *deliver = std::get_if<game::Deliver>(&command))
    return deliver->station;
  if (auto *convert = std::get_if<game::ChooseClass>(&command))
    return convert->station;
  return std::get<game::LaunchCargoliner>(command).station;
}

// Loads what the rehearsal bought, in its order, and returns what was loaded. A new station is
// opened now, and only when the modules it starts with find room.
std::vector<Command> loadOrder(
    const std::vector<Command> &wanted,
    state::GameState &state,
    std::size_t p,
    Board &board,
    std::vector<game::Command> *log) {
  std::vector<Command> order;
  const std::size_t stations = state.stations.size();
  // Stations that only the copy has: the rehearsal's index and the game's.
  std::vector<std::pair<std::size_t, std::size_t>> opened;
  std::size_t fresh = stations;
  for (std::size_t i = 0; i < wanted.size(); ++i) {
    if (const auto *open = std::get_if<game::NewStation>(&wanted[i])) {
      const std::size_t theirs = fresh++;
      if (open->classCode != 0)
        continue; // an advanced station needs no cargo to be opened: the player's turn does it
      // Command and Logistics, as Strategist::firstModules().
      auto trial = state;
      unsigned found = 0;
      for (std::size_t j = i + 1; j < wanted.size() && found < 2; ++j) {
        const auto module = boughtBy(wanted[j]);
        if (!module)
          continue;
        Command command = wanted[j];
        if (stationOf(command) != theirs)
          continue;
        if (!loadModule(trial, p, *module, nullptr))
          break;
        ++found;
      }
      if (found < 2)
        continue;
      // As in the rehearsal, the loans are repaid first: with loans there is no second station.
      const auto loans = state.players[p].loans.ticks();
      if (loans != 0 && !board.bank(p, game::finance::BankOperation::kPayLoan, loans))
        continue;
      if (const auto mine = board.openStation(p))
        opened.emplace_back(theirs, *mine);
      continue;
    }
    const auto module = boughtBy(wanted[i]);
    const auto *convert = std::get_if<game::ChooseClass>(&wanted[i]);
    const auto *launch = std::get_if<game::LaunchCargoliner>(&wanted[i]);
    // A freighter is loaded, made a Cargoliner and sent off in one turn.
    if (!module && !(convert && convert->classCode == kCargolinerClass) && !launch)
      continue;
    Command command = wanted[i];
    std::size_t station = stationOf(command);
    if (station >= stations) {
      const auto found = std::find_if(
          opened.begin(), opened.end(), [&](const auto &pair) { return pair.first == station; });
      if (found == opened.end())
        continue;
      station = found->second;
    }
    stationOf(command) = station;
    if (!module || loadModule(state, p, *module, log))
      order.push_back(std::move(command));
  }
  return order;
}

// Places or delivers from the ready stock what was loaded a quarter ago. A module that no
// longer fits stays in stock and is lost.
void receiveOrder(
    const std::vector<Command> &order,
    state::GameState &state,
    std::size_t p,
    Board &board,
    std::vector<game::Command> *log) {
  auto &owner = state.players[p];
  const auto catalogue = game::commands::catalogueOf(state);
  const construction::ConstructionService service;
  for (auto command : order) {
    const std::size_t index = stationOf(command);
    if (const auto *convert = std::get_if<game::ChooseClass>(&command)) {
      (void)board.setCargoliner(p, index, convert->classCode == kCargolinerClass);
      continue;
    }
    if (const auto *launch = std::get_if<game::LaunchCargoliner>(&command)) {
      (void)board.launch(
          p,
          index,
          {static_cast<std::uint8_t>(launch->planet), static_cast<std::uint8_t>(launch->body)});
      continue;
    }
    const std::size_t module = *boughtBy(command);
    auto &station = state.stations[index];
    if (!game::commands::technologyAvailable(state, p, module) ||
        !(game::opponents::expert::placeOf(station) == game::opponents::expert::Place{}))
      continue;
    const construction::ConstructionFunds funds{owner.cash, owner.ready_stock[module]};
    if (const auto *place = std::get_if<game::PlaceModule>(&command)) {
      if (station.arrival != 0 ||
          station.station_class == game::opponents::expert::kCargolinerClass)
        continue;
      construction::PlaceModuleCommand request;
      request.row = place->row;
      request.column = place->column;
      request.rotation = place->rotation;
      request.module = static_cast<std::uint8_t>(module);
      request.use_ready_stock = true;
      const auto placed = service.place(catalogue, station, funds, request);
      if (!placed)
        continue;
      owner.ready_stock[module] = placed.ready_stock;
      if (place->use != construction::UseState::kInactive &&
          construction::use_allowed(module, place->use))
        (void)service.set_use_state(catalogue, station, {placed.placed_cell, place->use, false});
    } else {
      const auto &definition = state.module_definitions[module];
      const auto result = service.deliver(
          station,
          funds,
          {static_cast<std::uint8_t>(module),
           definition.cargo_needed,
           definition.purchase_price,
           true});
      if (!result)
        continue;
      owner.ready_stock[module] = result.ready_stock;
    }
    if (log != nullptr)
      log->push_back(command);
  }
}

} // namespace

void playShuttleTurn(
    Strategist &player,
    std::size_t p,
    std::vector<game::Command> &order,
    state::GameState &state,
    const Experiment &experiment,
    Board &board,
    std::vector<game::Command> *log,
    unsigned lastQuarter,
    const StreamRandom &choice,
    model::RandomSource &turnChoice) {
  using game::finance::BankOperation;
  receiveOrder(order, state, p, board, log);
  board.finishBuilding(p);
  player.setCargo({}); // nothing is bought on the spot
  player.playTurn(board, lastQuarter, turnChoice);
  // The turn ends with a look at the shuttle schedule, as the command does it.
  auto &owner = state.players[p];
  if (owner.type == model::PlayerType::kHuman) {
    owner.type = model::PlayerType::kHumanOpenedShuttles;
    if (log != nullptr)
      log->push_back(game::OpenShuttles{p});
  }
  order.clear();
  if (state.quarter >= lastQuarter)
    return;
  Strategist next = player;
  const auto wanted = rehearse(next, p, state, experiment, lastQuarter, choice);
  const auto saved = owner.savings.ticks();
  if (saved != 0)
    (void)board.bank(p, BankOperation::kWithdraw, saved);
  order = loadOrder(wanted, state, p, board, log);
  if (saved != 0)
    (void)board.bank(p, BankOperation::kDeposit, state.players[p].cash.ticks());
  // What the rehearsal learnt about the way ahead is what the next turn remembers.
  player.recall(state, next.memory());
}

void nextQuarter(
    state::GameState &state,
    const Experiment &experiment,
    model::RandomSource &rng,
    const Computers &computers,
    unsigned lastQuarter) {
  using settlement::SettlementStep;
  for (std::size_t p = 0; p < kPlayers; ++p)
    playComputer(state, p, computers[p], lastQuarter, rng);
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

} // namespace eos::balance
