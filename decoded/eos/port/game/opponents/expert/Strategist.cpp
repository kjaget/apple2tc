#include "Strategist.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>

#include "../../activities/Activities.hpp"
#include "../../commands/Common.hpp"
#include "../../finance/LastQuarter.hpp"
#include "../../settlement/Settlement.hpp"
#include "../Opponents.hpp"

namespace eos::game::opponents::expert {

namespace settlement = game::settlement;
using game::construction::UseState;
using game::finance::BankOperation;
using model::Player;
using settlement::SettlementStep;

namespace {

constexpr std::size_t kLastSupport = 6;
constexpr std::uint32_t kLicence = game::constants::kStationLicenceTicks;
// Quarters of upkeep counted when two support modules are compared.
constexpr double kSupportQuarters = 6;
// Spare supply (life, gym, power) beyond which more of it has no value on a station.
constexpr std::array<double, 3> kUsefulSpare{16, 24, 120};

std::vector<std::string> split(const std::string &text, char separator) {
  std::vector<std::string> parts;
  std::size_t from = 0;
  while (from <= text.size()) {
    const auto to = std::min(text.find(separator, from), text.size());
    if (to > from)
      parts.push_back(text.substr(from, to - from));
    from = to + 1;
  }
  return parts;
}

std::vector<std::size_t> moduleList(const std::string &text) {
  std::vector<std::size_t> modules;
  for (const auto &part : split(text, '+')) {
    const auto id = std::stoul(part);
    if (id >= kModules)
      throw std::invalid_argument("no such module: " + part);
    modules.push_back(id);
  }
  return modules;
}

// A station whose modules the player places: of no class yet, a Cargoliner or a modular class.
bool isModular(const model::Station &station) {
  return station.station_class == 0 || station.station_class == kCargolinerClass ||
      station.station_class >= game::constants::kModularClassFlag;
}

std::size_t entry(std::size_t module) {
  return module - Player::kFirstCommerceType;
}

// "class" or "class@planet.body", joined by +.
std::vector<Project> projectList(const std::string &text) {
  std::vector<Project> projects;
  for (const auto &part : split(text, '+')) {
    const auto at = part.find('@');
    Project project;
    project.classCode = static_cast<std::uint8_t>(std::stoul(part.substr(0, at)));
    if (at != std::string::npos) {
      const auto place = split(part.substr(at + 1), '.');
      project.place.planet = static_cast<std::uint8_t>(std::stoul(place.at(0)));
      project.place.body = static_cast<std::uint8_t>(std::stoul(place.at(1)));
    }
    projects.push_back(project);
  }
  return projects;
}

} // namespace

unsigned classBitOf(std::size_t module) {
  const auto *row = game::construction::find_module_role(module);
  return row != nullptr ? row->class_mask : 0;
}

Policy parsePolicy(const std::string &text) {
  Policy policy;
  applyPolicy(policy, text);
  return policy;
}

void applyPolicy(Policy &policy, const std::string &text) {
  for (const auto &item : split(text, ',')) {
    const auto equals = item.find('=');
    const auto key = item.substr(0, equals);
    const auto value = equals == std::string::npos ? std::string("1") : item.substr(equals + 1);
    const auto flag = [&] { return value != "0"; };
    if (key == "pricing")
      policy.pricing = value == "fair" ? Policy::Pricing::kFair : Policy::Pricing::kBest;
    else if (key == "trend")
      policy.trend = flag();
    else if (key == "patience")
      policy.patience = std::stod(value);
    else if (key == "space")
      policy.space = std::stod(value);
    else if (key == "ads")
      policy.ads = flag();
    else if (key == "bank")
      policy.bank = flag();
    else if (key == "borrow")
      policy.borrow = flag();
    else if (key == "spend")
      policy.spend = std::stod(value);
    else if (key == "cargo")
      policy.cargo = std::stod(value);
    else if (key == "hospital")
      policy.hospital = flag();
    else if (key == "labs")
      policy.labs = flag();
    else if (key == "random")
      policy.random = flag();
    else if (key == "research")
      policy.researchLast = std::stoi(value);
    else if (key == "share")
      policy.researchShare = std::stod(value);
    else if (key == "finds")
      policy.finds = std::stoi(value);
    else if (key == "cash")
      policy.cash = std::stod(value);
    else if (key == "forget")
      policy.forget = std::stoi(value);
    else if (key == "stations")
      policy.maxStations = std::stoi(value);
    else if (key == "open")
      policy.opening = moduleList(value);
    else if (key == "unlock")
      policy.unlock = moduleList(value);
    else if (key == "from")
      policy.unlockFrom = std::stoi(value);
    else if (key == "ban") {
      for (const auto m : moduleList(value))
        policy.bias[m] = 0;
    } else if (key == "only") {
      policy.bias.fill(0);
      for (const auto m : moduleList(value))
        policy.bias[m] = 1;
    } else if (key == "plan") {
      auto body = value;
      policy.plan.clear();
      policy.repeatPlan = !body.empty() && body.back() == '*';
      if (policy.repeatPlan)
        body.pop_back();
      for (const auto &station : split(body, '/'))
        policy.plan.push_back(static_cast<unsigned>(std::stoul(station)));
    } else if (key == "goal") {
      policy.missionGoal = value == "mission";
      if (!policy.missionGoal)
        policy.goal = projectList(value);
    } else if (key == "grow") {
      policy.grow = std::stoi(value);
    } else if (key == "horizon") {
      policy.horizon = std::stoi(value);
    } else if (key == "margin") {
      policy.margin = std::stod(value);
    } else if (key == "slack") {
      policy.slack = std::stoi(value);
    } else if (key == "ahead") {
      policy.ahead = std::stoi(value);
    } else if (key.rfind("bias.", 0) == 0) {
      policy.bias.at(std::stoul(key.substr(5))) = std::stod(value);
    } else {
      throw std::invalid_argument("unknown policy key: " + key);
    }
  }
}

// --- The expert ---

std::vector<Habit> habitsFor(const state::GameState &state, unsigned lastQuarter) {
  std::vector<Habit> habits{
      Habit::kIgnoresTrend,
      Habit::kLikesResourcePlatforms,
      Habit::kLikesShuttlePorts,
      Habit::kLikesCommunications,
      Habit::kPharmaceuticsFirst,
      Habit::kFillsStations};
  if (computersSeekGoal(state.play.mission))
    return habits;
  habits.push_back(Habit::kResearchesLater);
  habits.push_back(Habit::kResearchesEarlier);
  constexpr unsigned kLong = 16; // quarters; in shorter games neither has any effect
  if (state.play.shuttles) {
    // One Expert against three at Skilled in 16 quarters (balance tool, 400 games, 2026-12-23): it
    // wins 94 % of the games without a habit and 92-94 % with each of these, but 88 % when it
    // researches earlier, 90 % when it ignores the trend, 81 % as a Biologist and 76 % when it
    // advertises. There is no station plan to change.
    habits.erase(habits.begin());
    return habits;
  }
  if (state.play.ads)
    habits.push_back(Habit::kAdvertises);
  if (lastQuarter >= kLong)
    habits.insert(habits.end(), {Habit::kLifeSciences, Habit::kNoStationPlan, Habit::kBiologist});
  return habits;
}

std::vector<Habit>
drawHabits(const state::GameState &state, unsigned lastQuarter, model::RandomSource &rng) {
  auto all = habitsFor(state, lastQuarter);
  const auto draw = [&] {
    return all[rng.next(static_cast<std::uint32_t>(all.size()), "expert:habit")];
  };
  std::vector<Habit> habits{draw()};
  if (rng.next(2, "expert:second-habit") == 0)
    return habits;
  // Not the same again, and not its opposite.
  const auto excludes = [](Habit a, Habit b) {
    const auto pair = [&](Habit x, Habit y) { return (a == x && b == y) || (a == y && b == x); };
    return a == b || pair(Habit::kResearchesLater, Habit::kResearchesEarlier) ||
        pair(Habit::kLifeSciences, Habit::kNoStationPlan);
  };
  Habit second = draw();
  while (excludes(habits[0], second))
    second = draw();
  habits.push_back(second);
  return habits;
}

Policy expertPolicy(
    const state::GameState &state,
    unsigned lastQuarter,
    const std::vector<Habit> &habits) {
  constexpr std::size_t kBiologyLab = 20;
  constexpr unsigned kTransportationBase = 8;
  constexpr unsigned kLifeSciences = 4;
  Policy policy;
  // Once the mission is over there are only points left to play for.
  const bool goal = computersSeekGoal(state.play.mission) && !state::playedOn(state);
  if (goal && state.play.mission == 3) {
    policy = parsePolicy(
        "goal=mission,grow=4,plan=1,margin=1.25,patience=0.95,hospital=1,"
        "bias.9=1.3,bias.16=0,bias.18=1.3,bias.20=2,bias.21=1.6");
    // With Shuttles the last modules of the Space Hospital wait for the flights, and a plan
    // that is ready in the last quarter often misses it. In 240 games each of three equal
    // computers (Average, Skilled, Expert) one of them reached the goal in 90, 88 and 83 % of the
    // games of 32 quarters and in 25, 28 and 21 % of 28; planned to be ready 8 quarters before
    // the end, in 95, 95 and 92 %, and 59, 45 and 48 %. A computer in a game that is not
    // Rebalanced is given a state without Shuttles.
    if (state.play.shuttles)
      policy.slack = 8;
  } else if (goal) {
    policy = parsePolicy(state.play.mission == 5 ? "goal=mission,grow=7" : "goal=mission,grow=6");
  } else {
    // About a quarter of the mission. Against weaker players one quarter more brings a higher
    // score, but among experts whoever starts later wins, because it has the markets alone.
    policy.researchLast = std::max(static_cast<int>(lastQuarter * 2 + 3) / 9, 1);
    // With Shuttles the room on the flights is scarce, not the money: longer research, and no
    // module that is only there for the class of its station. With everybody's own cargo space one
    // player with 6 of 16 quarters won 71 % against three with 4 (400 games), with 7 of 24 90 %
    // against three with 6 (200), so it is three eighths of the game, at least 4 quarters.
    if (state.play.shuttles)
      policy.researchLast = std::max(static_cast<int>(lastQuarter * 3 / 8), 4);
    else if (lastQuarter >= 16)
      policy.plan = {0, kTransportationBase};
    if (state.play.mission == 6) { // half of what counts there is Biology
      policy.researchLast = static_cast<int>(lastQuarter * 2 / 5);
      policy.unlock = {kBiologyLab};
      policy.unlockFrom = 8;
    }
  }
  const auto likes = [&](std::size_t module) { policy.bias[module] *= 1.3; };
  for (const auto habit : habits) {
    switch (habit) {
    case Habit::kAdvertises:
      policy.ads = true;
      break;
    case Habit::kIgnoresTrend:
      policy.trend = false;
      break;
    case Habit::kResearchesLater:
      policy.researchLast = std::max(policy.researchLast - 1, 1);
      break;
    case Habit::kResearchesEarlier:
      ++policy.researchLast;
      break;
    case Habit::kLifeSciences:
      policy.plan = {0, kLifeSciences};
      break;
    case Habit::kNoStationPlan:
      policy.plan.clear();
      break;
    case Habit::kBiologist:
      policy.unlock = {kBiologyLab};
      policy.unlockFrom = 4;
      break;
    case Habit::kLikesResourcePlatforms:
      likes(17);
      break;
    case Habit::kLikesShuttlePorts:
      likes(22);
      break;
    case Habit::kLikesCommunications:
      likes(15);
      break;
    case Habit::kPharmaceuticsFirst:
      policy.opening = {21};
      break;
    case Habit::kFillsStations:
      policy.space = 0.6;
      break;
    }
  }
  return policy;
}

// --- ResearchValue ---

namespace {

using FindsTable = std::array<std::array<ResearchValue::Finds, 2>, ResearchValue::kMaxTries + 1>;

FindsTable measureFinds() {
  FindsTable table{};
  auto state = state::game_state_from_record(0);
  constexpr std::uint16_t kSample = 20000;
  for (std::size_t tries = 0; tries < table.size(); ++tries) {
    for (std::size_t goal = 0; goal < 2; ++goal) {
      auto &player = state.players[0];
      player.research_count.fill(0);
      player.research_count[0] = kSample;
      player.research_goal.fill(static_cast<std::uint8_t>(goal + 1));
      settlement::SettlementScratch scratch;
      scratch.research_tries[0] = static_cast<std::uint8_t>(tries);
      StreamRandom rng(1000 * tries + goal);
      (void)settlement::SettlementService{}.runStep(
          SettlementStep::kResearchRolls, state, scratch, rng);
      table[tries][goal] = {
          static_cast<double>(player.enhancements[0]) / kSample,
          static_cast<double>(player.breakthroughs[0]) / kSample};
    }
  }
  return table;
}

const ResearchValue::Finds &finds(std::size_t tries, std::size_t goal) {
  static const FindsTable table = measureFinds();
  return table[std::min(tries, ResearchValue::kMaxTries)][goal];
}

} // namespace

ResearchValue::ResearchValue(const state::GameState &state, int only)
    : fairGoals_(state.play.rules.equalGoals), only_(only) {
  auto probe = state;
  probe.stations.clear();
  probe.news.clear();
  probe.players[0].type = model::PlayerType::kHuman;
  // What is found, as levels of equal cost: harder levels and the end of the scale are counted
  // where the yield is used (levelCost).
  probe.play.rules.levelGrowth = 0;
  probe.play.rules.lastLevel = 0;
  constexpr std::uint16_t kEnhancements = 1000;
  constexpr std::uint16_t kBreakthroughs = 250;
  const auto found =
      [&](std::size_t module, std::uint16_t enhancements, std::uint16_t breakthroughs) {
        for (auto &technology : probe.technologies) {
          technology.level_letter[0] = 'A';
          technology.level_progress[0] = 0;
        }
        auto &player = probe.players[0];
        player.enhancements.fill(0);
        player.breakthroughs.fill(0);
        player.enhancements[entry(module)] = enhancements;
        player.breakthroughs[entry(module)] = breakthroughs;
        settlement::SettlementScratch scratch;
        StreamRandom rng(0);
        (void)settlement::SettlementService{}.runStep(
            SettlementStep::kTechnologyLevels, probe, scratch, rng);
        const double all = enhancements + breakthroughs;
        Yield yield;
        for (std::size_t t = 0; t < kTechnologies; ++t) {
          yield.levels[t] = technologyLevel(probe, t, 0) / all;
          yield.points[t] = yield.levels[t] * probe.technologies[t].weight / 100;
        }
        return yield;
      };
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    perEnhancement_[m] = found(m, kEnhancements, 0);
    perBreakthrough_[m] = found(m, 0, kBreakthroughs);
  }
}

ResearchValue::Finds ResearchValue::findsOf(std::size_t tries, std::size_t goal) const {
  if (goal != 0 || !fairGoals_)
    return finds(tries, goal);
  const auto found = fairEnhancements(tries);
  return {found.first, found.second};
}

double ResearchValue::better(double enhancements, double breakthroughs) const noexcept {
  return only_ == 1 ? enhancements
      : only_ == 2  ? breakthroughs
                    : std::max(enhancements, breakthroughs);
}

double ResearchValue::points(
    std::size_t module,
    std::size_t tries,
    std::size_t goal,
    const Scale &scale) const {
  const auto found = findsOf(tries, goal);
  double sum = 0;
  for (std::size_t t = 0; t < kTechnologies; ++t)
    sum += scale[t] *
        (found.enhancements * perEnhancement_[module].points[t] +
         found.breakthroughs * perBreakthrough_[module].points[t]);
  return sum;
}

double ResearchValue::points(std::size_t module, std::size_t tries, const Scale &scale) const {
  return better(points(module, tries, 0, scale), points(module, tries, 1, scale));
}

double ResearchValue::levels(std::size_t module, std::size_t technology, std::size_t tries) const {
  const auto of = [&](std::size_t goal) {
    const auto found = findsOf(tries, goal);
    return found.enhancements * perEnhancement_[module].levels[technology] +
        found.breakthroughs * perBreakthrough_[module].levels[technology];
  };
  return better(of(0), of(1));
}

double ResearchValue::points(std::size_t module, std::size_t tries) const {
  Scale all;
  all.fill(1);
  return points(module, tries, all);
}

bool ResearchValue::breakthroughsBetter(std::size_t module, std::size_t tries) const {
  if (only_ != 0)
    return only_ == 2;
  Scale all;
  all.fill(1);
  return points(module, tries, 1, all) > points(module, tries, 0, all);
}

// --- Market ---

Market::Market(const Board &board, std::size_t player, bool trend)
    : rules_(board.rules()), player_(player) {
  const auto &state = board.state();
  probe_.players = state.players;
  probe_.technologies = state.technologies;
  probe_.module_definitions = state.module_definitions;
  probe_.play.rules.wideAdSum = state.play.rules.wideAdSum; // step 7 reads it
  if (!rules_.seesOthers) { // what the last quarter end left of the others
    for (std::size_t p = 0; p < kPlayers; ++p) {
      if (p == player)
        continue;
      auto &other = probe_.players[p];
      other.module_count = other.module_count_prev;
      other.research_count = other.research_count_prev;
      other.charge = other.charge_last_quarter;
    }
    for (std::size_t t = 0; t < kTechnologies; ++t)
      probe_.technologies[t].ad_strength = board.strengthsAtStart()[t];
  }
  if (trend) {
    for (auto &t : probe_.technologies) {
      const double change = t.demand_previous == 0
          ? 1.0
          : static_cast<double>(t.demand) / static_cast<double>(t.demand_previous);
      t.demand = static_cast<std::uint32_t>(t.demand * std::clamp(change, 0.6, 1.6));
    }
  }
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
    double sum = 0;
    int linked = 0;
    for (const auto &t : probe_.technologies) {
      if (std::find(t.modules.begin(), t.modules.end(), m) == t.modules.end())
        continue;
      sum += t.demand / 2000.0;
      ++linked;
    }
    const double base = probe_.module_definitions[m].base_charge.ticks();
    fair_[m] = static_cast<std::uint32_t>(linked == 0 ? base : base * sum / linked);
  }
}

int Market::strength(std::size_t technology) const {
  return probe_.technologies[technology].ad_strength[player_];
}

void Market::setStrength(std::size_t technology, int strength) {
  probe_.technologies[technology].ad_strength[player_] = static_cast<std::uint8_t>(strength);
  levels_.fill(std::nullopt);
}

void Market::startCounts(const Counts &counts, Policy::Pricing pricing) {
  start_ = counts;
  pricing_ = pricing;
  levels_.fill(std::nullopt);
}

double Market::incomeAt(std::size_t level, std::size_t module) {
  if (!levels_[level]) {
    auto counts = start_;
    for (auto &n : counts)
      n += kLevels[level];
    levels_[level] = offers(counts, pricing_);
  }
  return (*levels_[level])[module].income;
}

double Market::income(std::size_t module, int count) {
  const int beyond = std::clamp(count - start_[module], 0, kLevels.back());
  const auto above = static_cast<std::size_t>(
      std::lower_bound(kLevels.begin(), kLevels.end(), beyond) - kLevels.begin());
  if (kLevels[above] == beyond)
    return incomeAt(above, module);
  const double low = incomeAt(above - 1, module);
  const double part =
      static_cast<double>(beyond - kLevels[above - 1]) / (kLevels[above] - kLevels[above - 1]);
  return low + part * (incomeAt(above, module) - low);
}

void Market::run(
    const Counts &counts,
    const std::array<std::uint32_t, kModules> &charges,
    Offers &best) {
  auto &player = probe_.players[player_];
  player.research_count.fill(0);
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
    player.module_count[m] = static_cast<std::uint16_t>(std::max(counts[m], 0));
    player.charge[entry(m)] = model::Megacredits::from_ticks_unchecked(charges[m]);
  }
  settlement::SettlementScratch scratch;
  StreamRandom rng(0);
  settlement::SettlementService service;
  (void)service.runStep(SettlementStep::kUsePercent, probe_, scratch, rng);
  (void)service.runStep(SettlementStep::kIncome, probe_, scratch, rng);
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
    const double income = static_cast<double>(counts[m]) * player.use_percent[entry(m)] *
        static_cast<double>(charges[m]) / 100.0;
    if (best[m].charge == 0 || income > best[m].income)
      best[m] = {income, charges[m]};
  }
}

Market::Offers Market::offers(const Counts &counts, Policy::Pricing pricing) {
  Offers best{};
  auto charges = fair_;
  for (auto &charge : charges)
    charge = std::max<std::uint32_t>(charge, 1);
  run(counts, charges, best);
  if (pricing == Policy::Pricing::kFair)
    return best;
  const auto scaled = [&](double factor, const Offers *around) {
    for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
      const double from = around != nullptr ? (*around)[m].charge : fair_[m];
      charges[m] = static_cast<std::uint32_t>(std::max(std::lround(from * factor), 1L));
    }
    run(counts, charges, best);
  };
  for (const double factor : {0.95, 1.1, 1.2, 1.35, 1.55, 1.8, 2.2, 2.8})
    scaled(factor, nullptr);
  for (const double step : {0.04, 0.02}) {
    const auto around = best;
    scaled(1 + step, &around);
    scaled(1 - step, &around);
  }
  return best;
}

// --- Strategist ---

Strategist::Strategist(Policy policy, std::size_t player, const Shapes &shapes)
    : policy_(std::move(policy)), player_(player), shapes_(shapes) {}

// The cheapest support module per unit of life, gym and power, with the power it takes.
void Strategist::updateShadowPrices(const Board &board) {
  const auto &modules = board.state().module_definitions;
  const auto supply = [&](std::size_t module, std::size_t kind) {
    const auto &d = modules[module];
    return static_cast<double>(kind == 0 ? d.life : kind == 1 ? d.galley_gym : d.power);
  };
  for (const std::size_t kind : {std::size_t{2}, std::size_t{0}, std::size_t{1}}) {
    double best = 0;
    for (std::size_t m = 2; m <= kLastSupport; ++m) {
      const double units = supply(m, kind);
      if (units <= 0 || !board.technologyReached(player_, m))
        continue;
      const double drawn = kind == 2 ? 0 : -supply(m, 2);
      const double price = (modules[m].purchase_price.ticks() + drawn * unitPrice_[2]) / units;
      const double upkeep = (modules[m].operating_cost.ticks() + drawn * unitUpkeep_[2]) / units;
      const double total = price + kSupportQuarters * upkeep;
      if (best == 0 || total < best) {
        best = total;
        unitPrice_[kind] = price;
        unitUpkeep_[kind] = upkeep;
        unitCells_[kind] =
            (static_cast<double>(shapes_.of(m, 0).size()) + drawn * unitCells_[2]) / units;
        unitTons_[kind] = (modules[m].mass + drawn * unitTons_[2]) / units;
        unitModule_[kind] = m;
      }
    }
  }
}

namespace {

// What the module needs of life, gym and power, or, below 0, what it adds that the station
// can still use.
std::array<double, 3> supportUnits(
    const model::ModuleDefinition &d,
    const std::array<int, 3> &spare) {
  const std::array<int, 3> values{d.life, d.galley_gym, d.power};
  std::array<double, 3> units{};
  for (std::size_t i = 0; i < units.size(); ++i) {
    units[i] = values[i] <= 0
        ? -values[i]
        : -std::min<double>(values[i], std::max(0.0, kUsefulSpare[i] - spare[i]));
  }
  return units;
}

} // namespace

double Strategist::supportPrice(const state::GameState &state, std::size_t module) const {
  const auto spare = lastSpare();
  const auto units =
      supportUnits(state.module_definitions[module], {spare.life, spare.gym, spare.power});
  return units[0] * unitPrice_[0] + units[1] * unitPrice_[1] + units[2] * unitPrice_[2];
}

double Strategist::supportUpkeep(const state::GameState &state, std::size_t module) const {
  const auto spare = lastSpare();
  const auto units =
      supportUnits(state.module_definitions[module], {spare.life, spare.gym, spare.power});
  return units[0] * unitUpkeep_[0] + units[1] * unitUpkeep_[1] + units[2] * unitUpkeep_[2];
}

double Strategist::cellsOf(const state::GameState &state, std::size_t module) const {
  const auto spare = lastSpare();
  const auto units =
      supportUnits(state.module_definitions[module], {spare.life, spare.gym, spare.power});
  constexpr double kWithConnectors = 1.2; // two spines of 12 cells serve 120 others
  const double own = static_cast<double>(shapes_.of(module, 0).size());
  return kWithConnectors *
      std::max(
             own + units[0] * unitCells_[0] + units[1] * unitCells_[1] + units[2] * unitCells_[2],
             0.5 * own);
}

double Strategist::tonsOf(const state::GameState &state, std::size_t module) const {
  const auto spare = lastSpare();
  const auto units =
      supportUnits(state.module_definitions[module], {spare.life, spare.gym, spare.power});
  const double own = state.module_definitions[module].mass;
  const double connectors = cellsOf(state, module) / 6; // a ton for each of their cells
  return connectors +
      std::max(
             own + units[0] * unitTons_[0] + units[1] * unitTons_[1] + units[2] * unitTons_[2],
             0.5 * own);
}

double Strategist::freeCells(const state::GameState &state) const {
  constexpr double kUsable = 126; // of 144, as Layout packs them
  double cells = 0;
  for (const auto &site : sites_) {
    if (isHome(state, site))
      cells += std::max(kUsable - static_cast<double>(site.layout.cellsUsed()), 0.0);
  }
  if (state.play.station_permits[player_] != 0 &&
      static_cast<int>(sites_.size()) < policy_.maxStations)
    cells += kUsable;
  return std::max(cells, 1.0);
}

bool Strategist::isHome(const state::GameState &state, const Site &site) const {
  const auto &station = state.stations[site.station];
  return placeOf(station) == Place{} && station.arrival == 0 &&
      station.station_class != kCargolinerClass;
}

// Cargo is there to be unloaded: what it supplies does not count. With Shuttles neither does what
// it takes, because every ton of support costs a ton of cargo: the game asks for it only when a
// module is activated, and a freighter's are active before the cargo comes.
Strategist::Totals
Strategist::supplyOf(const state::GameState &state, std::size_t module, bool cargo) const {
  const auto &d = state.module_definitions[module];
  if (!cargo)
    return {d.life, d.galley_gym, d.power};
  if (state.play.shuttles)
    return {};
  return {std::min<int>(d.life, 0), std::min<int>(d.galley_gym, 0), std::min<int>(d.power, 0)};
}

// The module with the support it lacks and the connectors it takes, in the order in which
// they can be placed and activated.
std::optional<Strategist::Bundle> Strategist::bundleFor(
    const state::GameState &state,
    const Site &site,
    std::size_t module,
    bool cargo,
    const Stock *stock) const {
  Bundle bundle;
  bundle.layout = site.layout;
  bundle.spare = site.spare;
  const auto &modules = state.module_definitions;
  Stock left{};
  if (stock != nullptr)
    left = *stock;
  // Whether there is one more of the module; without a stock it is bought.
  const auto take = [&](std::size_t m) {
    if (stock == nullptr)
      return true;
    if (left[m] == 0)
      return false;
    --left[m];
    return true;
  };
  const auto use = [&](std::size_t m, bool aboard) {
    const auto units = supplyOf(state, m, aboard);
    bundle.spare.life += units.life;
    bundle.spare.gym += units.gym;
    bundle.spare.power += units.power;
    bundle.price += modules[m].purchase_price.ticks();
  };
  std::array<std::vector<std::size_t>, 3> added; // for life, gym and power
  if (!take(module))
    return std::nullopt;
  use(module, cargo);
  for (;;) {
    const std::size_t kind = bundle.spare.life < 0 ? 0 : bundle.spare.gym < 0 ? 1 : 2;
    if (kind == 2 && bundle.spare.power >= 0)
      break;
    std::size_t support = unitModule_[kind];
    if (!take(support)) {
      // The cheapest was another one when they were loaded.
      const auto supplies = [&](std::size_t m) {
        return kind == 0 ? modules[m].life : kind == 1 ? modules[m].galley_gym : modules[m].power;
      };
      support = 2;
      while (support <= kLastSupport && (supplies(support) <= 0 || !take(support)))
        ++support;
      if (support > kLastSupport)
        return std::nullopt;
    }
    use(support, false);
    added[kind].push_back(support);
  }
  const auto put = [&](std::size_t m) {
    auto spot = bundle.layout.find(shapes_, m);
    while (!spot) {
      const auto connector = bundle.layout.nextConnector(shapes_);
      if (!connector || !take(kLongConnector))
        return false;
      bundle.layout.add(shapes_, kLongConnector, *connector);
      bundle.steps.push_back({kLongConnector, *connector});
      bundle.price += modules[kLongConnector].purchase_price.ticks();
      spot = bundle.layout.find(shapes_, m);
    }
    bundle.layout.add(shapes_, m, *spot);
    bundle.steps.push_back({m, *spot});
    return true;
  };
  for (const std::size_t kind : {std::size_t{2}, std::size_t{0}, std::size_t{1}}) {
    for (const auto support : added[kind]) {
      if (!put(support))
        return std::nullopt;
    }
  }
  if (!put(module) || (policy_.checkPlaces && !placeable(state, site, bundle)))
    return std::nullopt;
  return bundle;
}

// Whether the rules take every module of the bundle where the layout puts it. The layout knows
// only the stations that it planned itself.
bool Strategist::placeable(const state::GameState &state, const Site &site, const Bundle &bundle)
    const {
  const auto catalogue = game::commands::catalogueOf(state);
  auto station = state.stations[site.station];
  const game::construction::ConstructionService service;
  for (const auto &step : bundle.steps) {
    game::construction::PlaceModuleCommand request;
    request.row = step.spot.cell / game::construction::kGridWidth;
    request.column = step.spot.cell % game::construction::kGridWidth;
    request.rotation = static_cast<game::construction::Rotation>(step.spot.rotation);
    request.module = static_cast<std::uint8_t>(step.module);
    request.use_ready_stock = true; // one in stock: the money is not asked about here
    if (!service.place(catalogue, station, {{}, 1}, request))
      return false;
  }
  return true;
}

bool Strategist::build(Board &board, Site &site, const Bundle &bundle) {
  std::vector<std::size_t> modules;
  for (const auto &step : bundle.steps)
    modules.push_back(step.module);
  if (!board.provide(player_, modules))
    return false;
  for (const auto &step : bundle.steps) {
    const auto use = game::construction::use_kind(step.module) == 2 ? UseState::kCommerce
        : game::construction::use_kind(step.module) == 1            ? UseState::kResearch
                                                                    : UseState::kInactive;
    if (!board.place(player_, site.station, step.module, step.spot, use))
      throw std::runtime_error("the rules refused a planned module");
    ++bought_[step.module];
  }
  site.layout = bundle.layout;
  site.spare = bundle.spare;
  return true;
}

// Command and Logistics on an empty station. The first Life B joins the two connector spines;
// once a better life module is known none would be bought, so one is placed here, unused. A
// shuttle does not carry it for nothing: with Shuttles it comes with the power that it needs.
std::vector<std::size_t> Strategist::firstModules(const Board &board) const {
  std::vector<std::size_t> modules{kCommand, kLogistics};
  if (board.shuttles())
    modules.insert(modules.end(), {kStationPower, kLifeB});
  else if (unitModule_[0] != 0 && unitModule_[0] != kLifeB)
    modules.push_back(kLifeB);
  return modules;
}

bool Strategist::startStation(Board &board, Site &site) {
  const auto modules = firstModules(board);
  if (board.shuttles() && !board.provide(player_, modules))
    return false;
  for (const auto module : modules) {
    const auto spot = site.layout.find(shapes_, module);
    const bool used = board.shuttles() && module != kCommand && module != kLogistics;
    if (!spot ||
        !board.place(
            player_, site.station, module, *spot, used ? UseState::kResearch : UseState::kInactive))
      return false;
    site.layout.add(shapes_, module, *spot);
    ++bought_[module];
    if (!used)
      continue;
    const auto &d = board.state().module_definitions[module];
    site.spare.life += d.life;
    site.spare.gym += d.galley_gym;
    site.spare.power += d.power;
  }
  return true;
}

void Strategist::addSite(Site site) {
  if (!policy_.plan.empty() && (opened_ < policy_.plan.size() || policy_.repeatPlan))
    site.classBits = policy_.plan[std::min(opened_, policy_.plan.size() - 1)];
  ++opened_;
  sites_.push_back(std::move(site));
}

// Backward over the quarters left. In each a module either sells or researches; a tick is
// worth what the best purchase makes of it, or what it is worth next quarter in the bank.
double Strategist::appraise(
    std::vector<Candidate> &candidates,
    unsigned quartersLeft,
    double terminal) const {
  const double interest = policy_.bank ? 1.07 : 1.0;
  double next = terminal;
  double hold = terminal;
  for (auto &c : candidates)
    c.worth = c.keep * terminal;
  for (unsigned j = quartersLeft; j-- > 0;) {
    const double kept = std::pow(policy_.patience, j);
    double best = 0;
    // A class counts for all modules, so it pays only in the quarters in which most research.
    int selling = 0;
    int searching = 0;
    for (auto &c : candidates) {
      const bool phase = policy_.researchLast >= 0
          ? quartersLeft - j <= static_cast<unsigned>(policy_.researchLast)
          : searching > selling;
      const double found = c.points + (phase ? c.extra : 0);
      // In a fixed research phase nothing sells but the Hospital modules, which cannot research.
      const bool sells = policy_.researchLast < 0 || !phase || c.id == kHospital;
      const double sold = sells ? c.income * kept * next : 0;
      if (c.id < kModules)
        ++(sold > c.points ? selling : searching);
      c.worth += std::max(std::max(sold, found) - c.upkeep * next, 0.0);
      best = std::max(best, c.worth / c.price);
    }
    hold = next * interest;
    next = std::max(best * reinvested_, hold);
  }
  return hold;
}

// Buys the module on the station where it costs least, on a new one when none has room and
// `minimumLeft` ticks would be left after the licence and the first modules.
Strategist::Purchase Strategist::buyModule(Board &board, std::size_t module, double minimumLeft) {
  Site *cheapest = nullptr;
  std::optional<Bundle> chosen;
  bool room = false;
  int compared = 0;
  constexpr int kMostCompared = 3;
  for (auto &site : sites_) {
    if (compared == kMostCompared)
      break;
    if (!isHome(board.state(), site) || site.bound)
      continue;
    if (site.classBits != 0 && (classBitOf(module) & site.classBits) == 0) {
      room = true; // once its plan is complete
      continue;
    }
    if (site.full[module])
      continue;
    auto bundle = bundleFor(board.state(), site, module);
    if (!bundle) {
      site.full[module] = true;
      continue;
    }
    room = true;
    ++compared;
    if (!chosen || bundle->price < chosen->price) {
      cheapest = &site;
      chosen = std::move(bundle);
    }
  }
  if (cheapest != nullptr)
    return build(board, *cheapest, *chosen) ? Purchase::kDone : Purchase::kTooDear;
  if (room || static_cast<int>(sites_.size()) >= policy_.maxStations ||
      board.state().play.station_permits[player_] == 0)
    return Purchase::kNoRoom;
  const double first = board.state().module_definitions[module].purchase_price.ticks() +
      std::max(supportPrice(board.state(), module), 0.0);
  auto *site = newSite(board, std::max(first, minimumLeft));
  if (site == nullptr)
    return Purchase::kTooDear;
  if (!policy_.plan.empty() && (opened_ < policy_.plan.size() || policy_.repeatPlan))
    site->classBits = policy_.plan[std::min(opened_, policy_.plan.size() - 1)];
  ++opened_;
  if (site->classBits != 0 && (classBitOf(module) & site->classBits) == 0)
    return Purchase::kDone; // the plan decides what goes on it first
  const auto bundle = bundleFor(board.state(), *site, module);
  return bundle && build(board, *site, *bundle) ? Purchase::kDone : Purchase::kTooDear;
}

Strategist::Site *Strategist::nearestTo(const Board &board, unsigned bit, std::size_t module) {
  const auto &state = board.state();
  constexpr double kUsable = 126; // cells, as Layout packs them
  const double each = cellsOf(state, module);
  Site *best = nullptr;
  int fewest = 0;
  for (auto &site : sites_) {
    const int lacking = lackingFor(board, site, bit, module);
    if (!isHome(state, site) || site.bound || site.full[module] || lacking == 0 ||
        kUsable - static_cast<double>(site.layout.cellsUsed()) < lacking * each)
      continue;
    if (best == nullptr || lacking < fewest) {
      best = &site;
      fewest = lacking;
    }
  }
  return best;
}

int Strategist::lackingFor(const Board &board, const Site &site, unsigned bit, std::size_t module)
    const {
  std::size_t group = 0;
  while ((bit >> (group + 1)) != 0)
    ++group;
  const auto needed = static_cast<int>(game::opponents::kClassWeightNeeded);
  const auto have = static_cast<int>(
      game::opponents::classGroupWeights(board.state().stations[site.station])[group]);
  const int step = game::construction::find_module_role(module)->class_weight;
  return std::max(needed - have + step - 1, 0) / step;
}

int Strategist::addTo(Board &board, Site &site, std::size_t module, int count) {
  for (int i = 0; i < count; ++i) {
    const auto bundle = bundleFor(board.state(), site, module);
    if (!bundle)
      site.full[module] = true;
    if (!bundle || !build(board, site, *bundle))
      return i;
  }
  return count;
}

double Strategist::newStationPrice(const state::GameState &state) const {
  const auto &modules = state.module_definitions;
  return kLicence + modules[kCommand].purchase_price.ticks() +
      modules[kLogistics].purchase_price.ticks() + modules[kLifeB].purchase_price.ticks() +
      (state.play.shuttles ? modules[kStationPower].purchase_price.ticks() : 0);
}

Strategist::Site *Strategist::newSite(Board &board, double more, bool freighter) {
  const auto &owner = board.state().players[player_];
  const auto loans = owner.loans.ticks();
  // The stations that the goal still needs keep their slots, and so does a freighter for them.
  constexpr std::ptrdiff_t kSlots = 32;
  const auto &stations = board.state().stations;
  const auto open = std::count_if(stations.begin(), stations.end(), [&](const auto &station) {
    return station.owner == player_;
  });
  const auto waiting = std::count_if(targets_.begin(), targets_.end(), [](const auto &target) {
    return !target.station && target.project.classCode < game::constants::kModularClassFlag;
  });
  const bool ship = !freighter &&
      std::any_of(
          targets_.begin(),
          targets_.end(),
          [](const auto &target) { return !target.done && !(target.project.place == Place{}); }) &&
      std::none_of(sites_.begin(), sites_.end(), [](const auto &site) { return site.bound; });
  if (open + waiting + (ship ? 1 : 0) >= kSlots)
    return nullptr;
  if (board.state().play.station_permits[player_] == 0 ||
      (board.shuttles() && !board.canProvide(player_, firstModules(board))) ||
      owner.cash.ticks() < loans + newStationPrice(board.state()) + more ||
      (loans != 0 && !board.bank(player_, BankOperation::kPayLoan, loans)))
    return nullptr;
  const auto station = board.openStation(player_);
  if (!station)
    return nullptr;
  Site site;
  site.station = *station;
  if (!startStation(board, site))
    throw std::runtime_error("a new station could not be started");
  sites_.push_back(site);
  return &sites_.back();
}

Strategist::Tries Strategist::triesOf(const Board &board) const {
  Tries tries;
  for (const auto &site : sites_) {
    const auto code = board.state().stations[site.station].station_class;
    if (code < game::constants::kModularClassFlag)
      continue;
    tries.labs += (code & 1U) != 0 ? 1 : 0;
    tries.bases += (code & 16U) != 0 ? 1 : 0;
  }
  tries.labs = std::min<std::size_t>(
      tries.labs, static_cast<std::size_t>(std::max(board.rules().triesCap, 0)));
  return tries;
}

ResearchValue::Scale Strategist::scaleLeft(
    const Board &board,
    const Market::Counts &counts,
    const Tries &tries,
    unsigned quartersLeft) const {
  const auto &rules = board.rules();
  const int cap = board.state().play.rules.lastLevel;
  const double end = cap > 0 ? cap : kLastLevel;
  // With no fixed research phase nobody knows how long the modules will research.
  const double quarters =
      policy_.researchLast < 0 ? 1 : std::min<double>(quartersLeft, policy_.researchLast);
  constexpr double kNear = 0.1; // of the scale: the luck of the finds and the modules to come
  ResearchValue::Scale scale;
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    double found = 0;
    for (const std::size_t m : board.state().technologies[t].modules) {
      if (m >= kFirstCommerce && m <= kLastCommerce && counts[m] > 0)
        found += quarters * counts[m] * research_->levels(m, t, tries.of(m));
    }
    const double level =
        climb(board.state(), rules, technologyLevel(board.state(), t, player_), found);
    scale[t] = std::clamp((end - level) / (kNear * end), 0.0, 1.0) /
        levelCost(board.state(), rules, level);
  }
  return scale;
}

void Strategist::leaveFullTechnologies(
    const Board &board,
    const Market::Counts &owned,
    Market::Counts &selling) const {
  const auto &state = board.state();
  const auto tries = triesOf(board);
  const int cap = state.play.rules.lastLevel;
  ResearchValue::Scale open;
  for (std::size_t t = 0; t < kTechnologies; ++t)
    open[t] = technologyLevel(state, t, player_) < (cap > 0 ? cap : kLastLevel) ? 1 : 0;
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    if (research_->points(m, tries.of(m), open) == 0)
      selling[m] = owned[m];
  }
  if (cap > 0 || state.play.rules.levelGrowth > 0)
    return; // more levels do no harm, or are out of reach
  constexpr double kMargin = 1.15; // against good luck
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    double over = technologyLevel(state, t, player_) - kLastLevel;
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
      over += kMargin * (owned[m] - selling[m]) * research_->levels(m, t, tries.of(m));
    while (over > 0) {
      // The modules that lose the fewest points elsewhere for each level they do not add here.
      auto elsewhere = open;
      elsewhere[t] = 0;
      std::size_t best = kModules;
      double least = 0;
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        const double each = research_->levels(m, t, tries.of(m));
        if (each <= 0 || selling[m] >= owned[m])
          continue;
        const double loss = research_->points(m, tries.of(m), elsewhere) / each;
        if (best == kModules || loss < least) {
          best = m;
          least = loss;
        }
      }
      if (best == kModules)
        break;
      ++selling[best];
      over -= kMargin * research_->levels(best, t, tries.of(best));
    }
  }
}

void Strategist::assignUses(Board &board, Market &market, double hold, unsigned quartersLeft) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  const auto tries = triesOf(board);
  Market::Counts owned{};
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
    owned[m] = player.module_count[m];
  Market::Counts selling = owned;
  if (policy_.researchLast >= 0) {
    if (quartersLeft <= static_cast<unsigned>(policy_.researchLast)) {
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
        selling[m] = 0;
      leaveFullTechnologies(board, owned, selling);
    }
  } else {
    // The most modules of each type whose last one still sells for more than it would find.
    Market::Counts low{};
    Market::Counts high = owned;
    for (bool first = true;; first = false) {
      Market::Counts middle{};
      Market::Counts below{};
      bool open = false;
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        middle[m] = first ? high[m] : (low[m] + high[m] + 1) / 2; // mostly all of them sell
        below[m] = std::max(middle[m] - 1, 0);
        open = open || low[m] < high[m];
      }
      if (!open)
        break;
      const auto with = market.offers(middle, policy_.pricing);
      const auto without = market.offers(below, policy_.pricing);
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
        if (low[m] >= high[m])
          continue;
        if ((with[m].income - without[m].income) * hold >= research_->points(m, tries.of(m)))
          low[m] = middle[m];
        else
          high[m] = middle[m] - 1;
      }
    }
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
      selling[m] = low[m];
  }
  if (policy_.researchShare > 0) {
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
      selling[m] = std::min(
          selling[m], owned[m] - static_cast<int>(std::ceil(policy_.researchShare * owned[m])));
  }
  researchUnlock(board, market, selling);
  applyUses(board, market, owned, selling);
}

void Strategist::researchUnlock(const Board &board, Market &market, Market::Counts &selling) const {
  const auto &state = board.state();
  if (state.quarter < policy_.unlockFrom)
    return;
  const auto next = std::find_if(policy_.unlock.begin(), policy_.unlock.end(), [&](auto module) {
    return levelsMissing(state, module) > 0;
  });
  if (next == policy_.unlock.end())
    return;
  const std::size_t t = state.module_definitions[*next].prerequisite_technology;
  const auto tries = triesOf(board);
  constexpr double kMargin = 1.15; // against bad luck
  double missing = kMargin * levelsMissing(state, *next);
  market.startCounts({}, policy_.pricing);
  // The modules that lose the least income for the levels they bring.
  while (missing > 0) {
    std::size_t best = kModules;
    double least = 0;
    for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
      const double each = research_->levels(m, t, tries.of(m));
      if (each <= 0 || selling[m] <= 0)
        continue;
      const double loss = (market.income(m, selling[m]) - market.income(m, selling[m] - 1)) / each;
      if (best == kModules || loss < least) {
        best = m;
        least = loss;
      }
    }
    if (best == kModules)
      return;
    --selling[best];
    missing -= research_->levels(best, t, tries.of(best));
  }
}

void Strategist::applyUses(
    Board &board,
    Market &market,
    const Market::Counts &owned,
    const Market::Counts &selling) {
  const auto &state = board.state();
  const auto tries = triesOf(board);
  // Change as few modules as possible.
  Market::Counts surplus{};
  for (const auto &site : sites_) {
    const auto &station = state.stations[site.station];
    for (std::size_t cell = 0; cell < model::Station::kCellCount; ++cell) {
      const std::size_t m = station.module_cells[cell];
      if (m >= kFirstCommerce && m <= kLastCommerce && (station.state_cells[cell] >> 4U) == 1)
        ++surplus[m];
    }
  }
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
    surplus[m] -= selling[m];
  for (const auto &site : sites_) {
    for (std::size_t cell = 0; cell < model::Station::kCellCount; ++cell) {
      const std::size_t m = state.stations[site.station].module_cells[cell];
      if (m < kFirstCommerce || m > kLastCommerce || surplus[m] == 0)
        continue;
      const auto use = state.stations[site.station].state_cells[cell] >> 4U;
      if (surplus[m] > 0 && use == 1) {
        if (board.changeUse(player_, site.station, cell, UseState::kResearch))
          --surplus[m];
      } else if (surplus[m] < 0 && use == 0) {
        if (board.changeUse(player_, site.station, cell, UseState::kCommerce))
          ++surplus[m];
      }
    }
  }
  const auto offers = market.offers(selling, policy_.pricing);
  for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
    if (selling[m] > 0)
      board.setCharge(player_, m, offers[m].charge);
    if (m <= kLastCommerce && owned[m] > selling[m])
      board.setGoal(player_, m, research_->breakthroughsBetter(m, tries.of(m)));
  }
}

void Strategist::recall(const state::GameState &state, const Memory &memory) {
  deadline_ = memory.deadline;
  progress_ = {};
  progress_.quarters = memory.expected;
  reinvested_ = memory.reinvested;
  opening_ = memory.opening;
  nameTargets(state);
  sites_.clear();
  waiting_.clear();
  opened_ = 0;
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    const auto &station = state.stations[i];
    // A station of the computer's plans comes from a turn that was played for this player.
    if (station.owner != player_ || !isModular(station) || station.computer_build_step != 0)
      continue;
    Site site;
    site.station = i;
    const bool ship = state.play.shuttles && hasDrive(station); // see shipCargo()
    for (std::size_t cell = 0; cell < model::Station::kCellCount; ++cell) {
      const std::size_t m = station.module_cells[cell];
      if (m >= kModules)
        continue;
      const Step step{
          m,
          {static_cast<std::uint8_t>(cell),
           static_cast<std::uint8_t>(station.state_cells[cell] & 3U)}};
      site.layout.add(shapes_, m, step.spot);
      const bool cargo = (station.station_class == kCargolinerClass || ship) && m >= kFirstCargo &&
          m <= kLastCargo;
      if (cargo)
        site.cargo.push_back(step);
      if (static_cast<UseState>(station.state_cells[cell] >> 4U) == UseState::kInactive)
        continue; // like the first Life B
      const auto units = supplyOf(state, m, cargo);
      site.spare.life += units.life;
      site.spare.gym += units.gym;
      site.spare.power += units.power;
    }
    if (site.layout.cellsUsed() == 0) {
      waiting_.push_back(i); // the first station before the first turn, or its modules are coming
      continue;
    }
    if (ship || !site.cargo.empty())
      site.bound = placeOf(station);
    if (ship && station.station_class != kCargolinerClass && !site.cargo.empty())
      site.bound = placeFor(site.cargo.front().module);
    addSite(site);
    if (station.station_class >= game::constants::kModularClassFlag)
      sites_.back().classBits &= ~static_cast<unsigned>(station.station_class); // complete
  }
  std::vector<bool> taken(state.stations.size());
  for (auto &target : targets_) {
    target.station.reset();
    for (std::size_t i = 0; i < state.stations.size() && !target.station; ++i) {
      const auto &station = state.stations[i];
      if (taken[i] || station.owner != player_ ||
          station.station_class != target.project.classCode ||
          !(placeOf(station) == target.project.place))
        continue;
      target.station = i;
      taken[i] = true;
    }
  }
}

void Strategist::playTurn(Board &board, unsigned lastQuarter, model::RandomSource &choice) {
  if (policy_.forget != 0 || board.shuttles()) {
    Memory kept;
    kept.opening = opening_;
    recall(board.state(), policy_.forget == 2 ? kept : memory());
  }
  board.startTurn();
  if (!board.shuttles()) {
    act(board, lastQuarter, choice);
    return;
  }
  if (sites_.empty() && waiting_.empty())
    requireNoPlan(board.state());
  board.openShuttles(player_);
  takeMoney(board);
  repayAll(board); // before anything is bought
  receive(board);
  act(board, lastQuarter, choice);
  loadShuttles(board, lastQuarter, choice);
  if (seeking())
    repayForGoal(board);
  saveMoney(board);
}

// A player with no station to build on plays on, unless one has a plan of the computer's: then
// the plan goes on in the turn of a lower level.
void Strategist::requireNoPlan(const state::GameState &state) const {
  if (std::any_of(state.stations.begin(), state.stations.end(), [&](const auto &station) {
        return station.owner == player_ && station.computer_build_step != 0;
      }))
    throw std::runtime_error("a plan of the computer's was begun on every station of the player");
}

bool Strategist::seeking() const {
  return std::any_of(
      targets_.begin(), targets_.end(), [](const auto &target) { return !target.done; });
}

void Strategist::takeMoney(Board &board) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  if (player.savings.ticks() != 0)
    (void)board.bank(player_, BankOperation::kWithdraw, player.savings.ticks());
  // The money of the start is spent whole: with Shuttles on it lasts for two quarters, because
  // nothing is sold before the first modules have come.
  const unsigned start = state.play.shuttles ? 2 : 1;
  if (policy_.spend < 1 && state.quarter > start) {
    const double kept = std::clamp(1 - policy_.spend, 0.0, 1.0) * player.cash.ticks();
    (void)board.bank(player_, BankOperation::kDeposit, static_cast<std::uint32_t>(kept));
  }
}

void Strategist::repayAll(Board &board) {
  const auto &player = board.state().players[player_];
  if (policy_.bank && !policy_.borrow)
    (void)board.bank(
        player_, BankOperation::kPayLoan, std::min(player.cash.ticks(), player.loans.ticks()));
}

void Strategist::saveMoney(Board &board) {
  repayAll(board);
  if (policy_.bank)
    (void)board.bank(player_, BankOperation::kDeposit, board.state().players[player_].cash.ticks());
}

// --- Shuttles ---

void Strategist::startWaiting(Board &board) {
  // On a board that loads, the last ones are left alone when their modules come in a later quarter.
  std::size_t later = 0;
  if (board.loading()) {
    for (const auto &flight : board.state().vehicles) {
      if (flight.launch_quarter <= board.state().quarter)
        continue;
      for (const auto module : game::activities::cargoOf(flight, player_))
        later += module == kCommand ? 1 : 0;
    }
  }
  while (waiting_.size() > later) {
    Site site;
    site.station = waiting_.front();
    if (!startStation(board, site))
      return;
    waiting_.erase(waiting_.begin());
    addSite(site);
  }
}

// The state tells how many modules of each type have come, not what the turn that loaded them
// meant them for. So their places are found again, in the order that leaves the fewest over; that
// turn tried the same before it loaded them.
void Strategist::receive(Board &board) {
  updateShadowPrices(board);
  if (!research_)
    research_.emplace(board.state(), policy_.finds); // the goal's stations ask it
  startWaiting(board);
  if (sites_.empty())
    return;
  observe(board.state(), board.state().quarter);
  if (seeking())
    supplyGoal(board);
  const auto &stock = board.state().players[player_].ready_stock;
  if (std::all_of(stock.begin(), stock.end(), [](auto count) { return count == 0; }))
    return;
  std::size_t best = 0;
  double least = 0;
  for (std::size_t order = 0; order < kOrders; ++order) {
    auto state = board.state();
    auto copy = *this;
    Board there(state, board.rules(), nullptr);
    there.startTurn();
    copy.placeStock(there, order);
    double left = 0;
    for (std::size_t m = 0; m < kModules; ++m)
      left += static_cast<double>(state.players[player_].ready_stock[m]) *
          state.module_definitions[m].purchase_price.ticks();
    if (order == 0 || left < least) {
      least = left;
      best = order;
    }
    if (least == 0)
      break;
  }
  placeStock(board, best);
  board.finishBuilding(player_);
}

bool Strategist::placeReady(Board &board, std::size_t module) {
  const auto &state = board.state();
  const auto &stock = state.players[player_].ready_stock;
  if (stock[module] == 0)
    return false;
  // Not on a station that waits for the modules of its class, unless there is no other.
  for (const bool planned : {true, false}) {
    Site *cheapest = nullptr;
    std::optional<Bundle> chosen;
    for (auto &site : sites_) {
      if (!isHome(state, site) || site.bound || site.full[module] ||
          (planned && site.classBits != 0 && (classBitOf(module) & site.classBits) == 0))
        continue;
      auto bundle = bundleFor(state, site, module, false, &stock);
      if (bundle && (!chosen || bundle->price < chosen->price)) {
        cheapest = &site;
        chosen = std::move(bundle);
      }
    }
    if (cheapest != nullptr)
      return build(board, *cheapest, *chosen);
  }
  return false;
}

void Strategist::placeStock(Board &board, std::size_t order) {
  const auto &state = board.state();
  const auto &modules = state.module_definitions;
  const auto &stock = state.players[player_].ready_stock;
  // A class that the modules can complete.
  for (const unsigned bit : {1U, 16U}) {
    for (std::size_t m = kFirstCommerce; policy_.labs && m <= kLastCommerce; ++m) {
      if (stock[m] == 0 || (classBitOf(m) & bit) == 0)
        continue;
      Site *site = nearestTo(board, bit, m);
      const int lacking = site != nullptr ? lackingFor(board, *site, bit, m) : 0;
      for (int i = 0; i < lacking && lacking <= stock[m] + i; ++i) {
        const auto bundle = bundleFor(state, *site, m, false, &stock);
        if (!bundle || !build(board, *site, *bundle))
          break;
      }
    }
  }
  const auto need = [&](std::size_t m) {
    return -modules[m].power - 4 * (modules[m].life + modules[m].galley_gym);
  };
  std::vector<std::size_t> types(kHospital - kFirstCommerce + 1);
  std::iota(types.begin(), types.end(), kFirstCommerce);
  std::stable_sort(types.begin(), types.end(), [&](std::size_t a, std::size_t b) {
    switch (order) {
    case 0:
      return need(a) > need(b);
    case 1:
      return shapes_.of(a, 0).size() > shapes_.of(b, 0).size();
    case 2:
      return need(a) < need(b);
    default:
      return false;
    }
  });
  for (const auto m : types) {
    if (m == kHospital && !policy_.hospital)
      continue;
    while (placeReady(board, m)) {
    }
  }
  // What was loaded for a module that found support elsewhere is there for the next ones.
  for (const std::size_t m :
       {std::size_t{2}, std::size_t{6}, std::size_t{5}, std::size_t{4}, std::size_t{3}}) {
    while (placeReady(board, m)) {
    }
  }
  for (auto &site : sites_) {
    if (!isHome(state, site) || site.bound)
      continue;
    while (stock[kLongConnector] != 0) {
      const auto spot = site.layout.nextConnector(shapes_);
      if (!spot)
        break;
      Bundle bundle{{{kLongConnector, *spot}}, 0, site.layout, site.spare};
      bundle.layout.add(shapes_, kLongConnector, *spot);
      if (!build(board, site, bundle))
        break;
    }
  }
}

namespace {

// Plays the commands of a rehearsed turn that must be given before it: loans, new stations and
// loads.
void prepare(Board &board, std::size_t player, const std::vector<Command> &commands) {
  for (const auto &command : commands) {
    bool done = true;
    if (const auto *bank = std::get_if<game::Bank>(&command))
      done = board.bank(player, bank->operation, bank->amount.ticks());
    else if (const auto *open = std::get_if<game::NewStation>(&command))
      done =
          board
              .openStation(
                  player,
                  open->classCode,
                  {static_cast<std::uint8_t>(open->planet), static_cast<std::uint8_t>(open->body)})
              .has_value();
    else if (const auto *load = std::get_if<game::LoadShuttle>(&command))
      done = board.load(player, load->flight, load->module);
    if (!done)
      throw std::runtime_error("a rehearsed turn cannot be prepared");
  }
}

} // namespace

void Strategist::loadShuttles(Board &board, unsigned lastQuarter, model::RandomSource &choice) {
  const auto &state = board.state();
  // The game and this player's view of it as they will be, as far as its own plans go.
  auto coming = state;
  std::optional<Strategist> player(*this);
  const auto cash = [&] { return static_cast<double>(state.players[player_].cash.ticks()); };
  double spent = 0;
  for (int ahead = 1;
       ahead <= policy_.ahead && state.quarter + ahead <= static_cast<int>(lastQuarter);
       ++ahead) {
    settlement::SettlementScratch scratch;
    StreamRandom none(0);
    (void)settlement::SettlementService{}.runStep(
        SettlementStep::kColonySupply, coming, scratch, none); // the freighters fly on
    ++coming.quarter;
    std::vector<Command> commands;
    {
      auto stage = coming;
      auto actor = *player;
      Board there(stage, board.rules(), &commands);
      there.startTurn();
      there.unloadShuttles(player_);
      there.setLoading(true);
      there.setCargoShare(policy_.cargo);
      actor.receive(there);
      actor.act(there, lastQuarter, choice);
      opening_ = actor.opening_;
      if (ahead == 1) {
        deadline_ = actor.deadline_;
        progress_ = actor.progress_;
      }
    }
    // Then the quarter as it will really be played: what finds no place is not loaded.
    for (;;) {
      auto stage = coming;
      auto actor = *player;
      Board there(stage, board.rules(), nullptr);
      there.startTurn();
      prepare(there, player_, commands);
      actor.recall(stage, actor.memory());
      there.unloadShuttles(player_);
      actor.receive(there);
      auto left = stage.players[player_].ready_stock;
      const auto lost = [&](const Command &command) {
        const auto *load = std::get_if<game::LoadShuttle>(&command);
        if (load == nullptr || left[load->module] == 0)
          return false;
        --left[load->module];
        return true;
      };
      const auto kept = std::remove_if(commands.rbegin(), commands.rend(), lost);
      if (kept == commands.rend()) {
        coming = std::move(stage);
        player.emplace(std::move(actor));
        player->opening_ = opening_;
        break;
      }
      commands.erase(commands.begin(), kept.base());
    }
    const double before = cash();
    prepare(board, player_, commands);
    spent += before - cash();
    // What the coming turns earn and may open is not counted on.
    auto &owner = coming.players[player_];
    owner.cash = state.players[player_].cash;
    owner.savings = state.players[player_].savings;
    owner.loans = state.players[player_].loans;
    coming.play.station_permits[player_] = state.play.station_permits[player_];
  }
  if (state.quarter < lastQuarter)
    reinvested_ = std::clamp(spent / std::max(spent + cash(), 1.0), 0.0, 1.0);
}

void Strategist::act(Board &board, unsigned lastQuarter, model::RandomSource &choice) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  if (!research_)
    research_.emplace(state, policy_.finds);
  if (board.shuttles() && sites_.empty() && !waiting_.empty()) {
    if (policy_.borrow)
      borrowAll(board); // for the first shuttles
    return;
  }
  // With no station to build on, as for a person whose stations are all of advanced classes, the
  // turn goes on: it may open one, bank, research and set charges.
  const auto first = std::find_if(state.stations.begin(), state.stations.end(), [&](const auto &s) {
    return s.owner == player_ && isModular(s) && s.computer_build_step == 0;
  });
  if (!board.shuttles() && sites_.empty() && first == state.stations.end())
    requireNoPlan(state);
  if (!board.shuttles() && sites_.empty() && first != state.stations.end()) {
    Site site;
    site.station = static_cast<std::size_t>(first - state.stations.begin());
    if (!policy_.plan.empty())
      site.classBits = policy_.plan[0];
    opened_ = 1;
    if (!startStation(board, site)) {
      if (policy_.borrow)
        borrowAll(board);
      return;
    }
    sites_.push_back(site);
  }
  if (!board.shuttles()) {
    takeMoney(board);
    repayAll(board); // before anything is bought
  }
  const unsigned quartersLeft = lastQuarter >= state.quarter ? lastQuarter - state.quarter + 1 : 1;
  observe(state, state.quarter);
  const bool goal = seeking();
  if (policy_.borrow && !goal && quartersLeft > 2)
    borrowAll(board);
  updateShadowPrices(board);
  Market market(board, player_, policy_.trend);
  Market::Counts counts{};
  for (const auto &site : sites_) {
    for (const auto m : state.stations[site.station].module_cells) {
      if (m >= kFirstCommerce && m <= kHospital)
        ++counts[m];
    }
  }
  while (opening_ < policy_.opening.size() &&
         board.technologyReached(player_, policy_.opening[opening_])) {
    if (buyModule(board, policy_.opening[opening_], 0) != Purchase::kDone)
      break;
    ++counts[policy_.opening[opening_]];
    ++opening_;
  }
  if (goal) {
    playGoalTurn(board, market, counts, choice);
  } else {
    const double money = std::max(player.cash.ticks(), 1U);
    const double nextHold = invest(board, market, counts, quartersLeft, 0, {}, choice);
    if (!board.shuttles())
      reinvested_ = std::clamp(1 - player.cash.ticks() / money, 0.0, 1.0);
    board.finishBuilding(player_);
    assignUses(board, market, nextHold, quartersLeft);
    board.finishBuilding(player_);
  }
  if (!board.shuttles())
    saveMoney(board);
}

void Strategist::borrowAll(Board &board) {
  const auto room = game::finance::lastQuarter(board.state(), player_).loanRoom.ticks();
  (void)board.bank(player_, BankOperation::kMakeLoan, room);
}

double Strategist::invest(
    Board &board,
    Market &market,
    Market::Counts &counts,
    unsigned quartersLeft,
    double terminal,
    const std::array<double, kModules> &keep,
    model::RandomSource &choice) {
  const auto &state = board.state();
  const auto &player = state.players[player_];
  auto tries = triesOf(board);
  double hold = 0;
  // What money is worth next quarter, when a new permit makes room for every module again.
  double nextHold = 0;
  constexpr int kMostPurchases = 500;
  constexpr std::size_t kAdKind = game::constants::kAdKinds - 1;
  // With Shuttles a turn can place nothing that it buys, and a rehearsal can do nothing else.
  const bool buys = !board.shuttles() || board.loading();
  const bool advertising = policy_.ads && state.play.ads && !board.loading();
  // What an ad in each technology adds to the income, valued at the start of the turn and
  // again for the technology after each ad.
  std::array<double, kTechnologies> adIncome{};
  const auto valueAd = [&](std::size_t t) {
    const int strength = market.strength(t);
    const int cap = std::min<int>(game::constants::kAdByteCap, board.rules().adCap);
    const int raised = std::min(strength + static_cast<int>(kAdKind) + 1, cap);
    adIncome[t] = 0;
    if (raised <= strength)
      return;
    const auto now = market.offers(counts, policy_.pricing);
    market.setStrength(t, raised);
    const auto with = market.offers(counts, policy_.pricing);
    market.setStrength(t, strength);
    for (std::size_t m = kFirstCommerce; m <= kHospital; ++m)
      adIncome[t] += with[m].income - now[m].income;
  };
  if (advertising && quartersLeft > 1) {
    for (std::size_t t = 0; t < kTechnologies; ++t)
      valueAd(t);
  }
  market.startCounts(counts, policy_.pricing);
  // Modules with no room this quarter. They say nothing about what money is worth.
  std::array<bool, kModules> noRoom{};
  for (int n = 0; n < kMostPurchases; ++n) {
    const auto scale = scaleLeft(board, counts, tries, quartersLeft);
    std::vector<Candidate> candidates;
    for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
      if (policy_.bias[m] == 0 || noRoom[m] || (m == kHospital && !policy_.hospital) ||
          !board.technologyReached(player_, m))
        continue;
      const auto &d = state.module_definitions[m];
      Candidate c;
      c.id = m;
      const double own = d.purchase_price.ticks();
      c.price = std::max(own + supportPrice(state, m), 0.2 * own) / policy_.bias[m];
      c.cells = cellsOf(state, m);
      c.tons = tonsOf(state, m);
      c.upkeep = d.operating_cost.ticks() + supportUpkeep(state, m);
      // In the last quarter money has no use, so what a module sells does not matter.
      if (quartersLeft > 1 || terminal > 0)
        c.income = market.income(m, counts[m] + 1) - market.income(m, counts[m]);
      c.points = m <= kLastCommerce && terminal == 0 ? research_->points(m, tries.of(m), scale) : 0;
      c.keep = keep[m];
      candidates.push_back(c);
    }
    if (advertising) {
      for (std::size_t t = 0; t < kTechnologies; ++t) {
        if (adIncome[t] <= 0)
          continue;
        Candidate c;
        c.id = kModules + t;
        c.price = board.adPrice(kAdKind);
        c.income = adIncome[t];
        candidates.push_back(c);
      }
    }
    // A class whose last module makes all others find more, with what it lacks bought at once.
    for (const unsigned bit : {1U, 16U}) {
      if (!policy_.labs || terminal > 0)
        break;
      Candidate best;
      for (const auto &c : candidates) {
        const Site *site = c.id < kModules && (classBitOf(c.id) & bit) != 0
            ? nearestTo(board, bit, c.id)
            : nullptr;
        if (site == nullptr)
          continue;
        const int count = lackingFor(board, *site, bit, c.id);
        if (best.count > 0 && best.price != 0 && c.price * count >= best.price)
          continue;
        best = c;
        best.module = c.id;
        best.count = count;
        best.price = c.price * count;
      }
      if (best.price == 0 || best.price > player.cash.ticks())
        continue;
      auto after = tries;
      after.labs += bit == 1 ? 1 : 0;
      after.bases += bit == 16 ? 1 : 0;
      best.id = kFirstClass + bit;
      best.cells *= best.count;
      best.tons *= best.count;
      best.upkeep *= best.count;
      best.points *= best.count;
      best.income = quartersLeft > 1
          ? market.income(best.module, counts[best.module] + best.count) -
              market.income(best.module, counts[best.module])
          : 0;
      const auto gain = [&](std::size_t m) {
        return research_->points(m, after.of(m), scale) - research_->points(m, tries.of(m), scale);
      };
      best.extra = best.count * gain(best.module);
      for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
        best.extra += counts[m] * gain(m);
      candidates.push_back(best);
    }
    hold = appraise(candidates, quartersLeft, terminal);
    if (n == 0)
      nextHold = hold;
    if (!buys && !advertising)
      break;
    // A station with a plan takes only the modules that complete it, whatever they are worth.
    unsigned wanted = 0;
    for (auto &site : sites_) {
      const auto weights = game::opponents::classGroupWeights(state.stations[site.station]);
      for (std::size_t i = 0; i < weights.size(); ++i) {
        bool possible = false;
        for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m)
          possible = possible ||
              (classBitOf(m) == 1U << i && policy_.bias[m] != 0 &&
               board.technologyReached(player_, m));
        if (weights[i] >= game::opponents::kClassWeightNeeded || !possible)
          site.classBits &= ~(1U << i);
      }
      wanted |= site.classBits;
    }
    if (wanted != 0) {
      candidates.erase(
          std::remove_if(
              candidates.begin(),
              candidates.end(),
              [&](const auto &c) { return c.id >= kModules || (classBitOf(c.id) & wanted) == 0; }),
          candidates.end());
    }
    // The gain over keeping the money, per share of the money and of the cells it takes: the
    // scarcer of the two decides.
    const double cash = std::max<double>(player.cash.ticks(), 1);
    const double cells = freeCells(state);
    // The room on the flights for modules of 1 to 4 tons.
    std::array<double, 5> tons{};
    for (std::size_t mass = 1; mass < tons.size() && board.loading(); ++mass)
      tons[mass] = std::max(board.freeTons(player_, static_cast<int>(mass)), 1);
    for (auto &c : candidates) {
      const std::size_t mass = state.module_definitions[c.id < kModules ? c.id : c.module].mass;
      const double shipped = board.loading() && c.tons > 0
          ? c.tons / tons[std::clamp<std::size_t>(mass, 1, tons.size() - 1)]
          : 0;
      c.rank =
          (c.worth - hold * c.price) / (c.price / cash + policy_.space * c.cells / cells + shipped);
    }
    std::sort(candidates.begin(), candidates.end(), [](const auto &a, const auto &b) {
      return a.rank > b.rank;
    });
    if (policy_.random) {
      candidates.erase(
          std::remove_if(
              candidates.begin(),
              candidates.end(),
              [&](const auto &c) { return c.worth < 0.5 * hold * c.price; }),
          candidates.end());
      for (std::size_t i = candidates.size(); i > 1; --i)
        std::swap(
            candidates[i - 1],
            candidates[choice.next(static_cast<std::uint32_t>(i), "player:choice")]);
    }
    bool bought = false;
    for (const auto &c : candidates) {
      if (!policy_.random && wanted == 0 && c.worth < hold * c.price)
        break;
      const bool ad = c.id >= kModules && c.id < kFirstClass;
      if (!buys && !ad)
        continue;
      if (c.id >= kFirstClass) {
        Site *site = nearestTo(board, static_cast<unsigned>(c.id - kFirstClass), c.module);
        const int added = site == nullptr ? 0 : addTo(board, *site, c.module, c.count);
        counts[c.module] += added;
        bought = added > 0;
        if (!bought)
          continue;
        // The new class counts from now on.
        board.finishBuilding(player_);
        tries = triesOf(board);
        break;
      }
      if (c.id >= kModules) {
        const auto t = c.id - kModules;
        const int cap = std::min<int>(game::constants::kAdByteCap, board.rules().adCap);
        const int raised = std::min(market.strength(t) + static_cast<int>(kAdKind) + 1, cap);
        bought = board.advertise(player_, t, kAdKind);
        if (bought) {
          market.setStrength(t, raised);
          valueAd(t);
          market.startCounts(counts, policy_.pricing);
          ++ads_;
          break;
        }
        continue;
      }
      const auto before = bought_[c.id];
      // A licence is worth it when the rest of the money, invested, beats all of it kept.
      const double gain = c.worth / c.price;
      const double start = kLicence + 600.0;
      const double minimumLeft = gain > hold ? hold * start / (gain - hold)
          : wanted != 0                      ? 0
                                             : cash + 1;
      const auto purchase = buyModule(board, c.id, minimumLeft);
      counts[c.id] += bought_[c.id] - before;
      bought = purchase == Purchase::kDone;
      if (purchase == Purchase::kNoRoom) {
        noRoom[c.id] = true;
        bought = true; // value the others again without it
      }
      if (bought)
        break;
    }
    if (!bought)
      break;
    if (policy_.borrow && quartersLeft > 2)
      borrowAll(board);
  }
  return nextHold;
}

} // namespace eos::game::opponents::expert
