#include "Sim.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>

#include "../data/generated/computer_plans.hpp"
#include "../game/activities/Activities.hpp"
#include "../game/activities/ShuttleSchedule.hpp"
#include "../game/commands/Common.hpp"
#include "../game/events/Events.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/Opponents.hpp"
#include "../game/settlement/Settlement.hpp"
#include "../state/Difficulty.hpp"
#include "../state/Rebalanced.hpp"

namespace eos::balance {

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
      (level != game::opponents::ComputerLevel::kEasy &&
       game::opponents::computersSeekGoal(state.play.mission));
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
      m.purchase_price = m.first_purchase_price = money(value);
    else if (field == "op")
      m.operating_cost = m.operating_cost_last = m.first_operating_cost = money(value);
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
  } else if (group == "game") { // a field of the game's own rules, state::BalanceRules
    auto &rules = state.play.rules;
    const auto upTo = [&](int most) {
      if (value < 0 || value > most || value != whole())
        throw std::invalid_argument("out of range: " + key + "=" + change.second);
      return whole();
    };
    if (key == "game.equal_goals")
      rules.equalGoals = upTo(1) != 0;
    else if (key == "game.level_growth")
      rules.levelGrowth = static_cast<std::uint8_t>(upTo(0xFF));
    else if (key == "game.last_level")
      rules.lastLevel = static_cast<std::uint16_t>(upTo(kLastLevel));
    else if (key == "game.fall_chance")
      rules.fallChance = static_cast<std::uint8_t>(upTo(100));
    else if (key == "game.least_cost")
      rules.leastCost = static_cast<std::uint8_t>(upTo(100));
    else if (key == "game.wide_ad_sum")
      rules.wideAdSum = upTo(1) != 0;
    else if (key == "game.same_time")
      rules.sameTime = upTo(1) != 0;
    else
      throw std::invalid_argument("unknown value: " + key);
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
  state.play.difficulty = setup.difficulty;
  state::setTimeLimit(state);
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
    if (kind == game::PlayerKind::kHuman)
      player.cash = state::personStartMoney(setup.mission, setup.difficulty, player.cash);
    state.play.kinds[p] = static_cast<std::uint8_t>(kind);
    state.play.colors[p] = static_cast<std::uint8_t>(p);
    state.play.levels[p] = static_cast<std::uint8_t>(setup.levels[p]);
  }
  const auto apply = [&](bool fields) {
    for (const auto &change : changes) {
      if ((change.first.rfind("game.", 0) == 0) == fields)
        applyChange(state, experiment, change);
    }
  };
  apply(true);
  // The simulated person plans with the state's rules and the rule. keys over them. Without
  // sameTime it sees what the others do in the quarter.
  static_cast<Rules &>(experiment) = rulesOf(state);
  if (!state.play.rules.sameTime)
    experiment.together = 0;
  apply(false);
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
  game::activities::startShuttleQuarter(state); // as Setup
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
    const Rules rules = rulesOf(state); // the board keeps a reference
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

// The experiment without what the game's own rules of this state already do.
Experiment toolModels(const state::GameState &state, Experiment experiment) {
  const auto &rules = state.play.rules;
  if (rules.equalGoals)
    experiment.fairGoals = false;
  if (rules.levelGrowth != 0)
    experiment.levelGrowth = 0;
  if (rules.lastLevel != 0)
    experiment.levelCap = 0;
  if (rules.fallChance != 0)
    experiment.fallChance = 0;
  if (rules.wideAdSum)
    experiment.adSum = 0;
  return experiment;
}

} // namespace

void nextQuarter(
    state::GameState &state,
    const Experiment &asked,
    model::RandomSource &rng,
    const Computers &computers,
    unsigned lastQuarter) {
  using settlement::SettlementStep;
  const Experiment experiment = toolModels(state, asked);
  for (std::size_t p = 0; p < kPlayers; ++p)
    playComputer(state, p, computers[p], lastQuarter, rng);
  settlement::settleAds(state); // as Game::nextQuarter; nothing is noted without the rule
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
  game::activities::startShuttleQuarter(state); // as Game::nextQuarter
}

} // namespace eos::balance
