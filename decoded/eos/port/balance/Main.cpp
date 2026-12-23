// eos-balance-sim: plays many games of EOS without a screen, for balance measurements.
//
//   eos-balance-sim play [threads] < scenarios   one line per scenario, TSV out
//   eos-balance-sim tables [mission] [KEY=VALUE ...]
//                                                the values of the game's tables as TSV
//   eos-balance-sim verify [games]               replays simulated games through the game's own
//                                                command layer and compares the states
//
// balance.py is the front end; see README.md.

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "../game/finance/LastQuarter.hpp"
#include "../game/opponents/expert/Strategist.hpp"
#include "../game/scoring/Scoring.hpp"
#include "../state/Difficulty.hpp"
#include "../state/Rebalanced.hpp"
#include "Sim.hpp"

namespace {

using namespace eos;
using namespace eos::balance;

struct Scenario {
  std::string name{"-"};
  GameSetup setup;
  std::array<std::string, kPlayers> players{"investor", "computer", "computer", "computer"};
  Computers computers{};
  std::vector<Change> changes;
  unsigned games{1};
  std::uint64_t seed{1};
  unsigned quarters{}; // 0: the mission's limit
  bool originalRandom{};
  bool trace{};
};

// "expert": the best known play with one or two habits drawn by chance. "expert+3+7": with these
// (Habit), "expert+": with none. ":KEY=VALUE,..." after any of them changes the policy of the
// Expert: "expert:spend=.5,borrow=0".
bool isExpert(const std::string &player) {
  return player.rfind("expert", 0) == 0;
}

std::vector<Habit> habitsOf(
    const std::string &player,
    const state::GameState &state,
    unsigned lastQuarter,
    model::RandomSource &rng) {
  if (player == "expert")
    return drawHabits(state, lastQuarter, rng);
  std::vector<Habit> habits;
  for (std::size_t at = player.find('+'); at + 1 < player.size();) {
    std::size_t length = 0;
    const auto number = std::stoul(player.substr(at + 1), &length);
    if (number >= kHabits)
      throw std::invalid_argument("no such habit: " + player);
    habits.push_back(static_cast<Habit>(number));
    at += length + 1;
  }
  return habits;
}

unsigned lastQuarterOf(const Scenario &scenario) {
  if (scenario.quarters != 0)
    return scenario.quarters;
  auto state = state::game_state_from_record(scenario.setup.mission);
  state.play.mission = static_cast<std::uint8_t>(scenario.setup.mission);
  if (scenario.setup.rebalanced)
    state::applyRebalanced(state);
  state.play.rebalanced = scenario.setup.rebalanced;
  state.play.shuttles = scenario.setup.flags.shuttles;
  state.play.difficulty = scenario.setup.difficulty;
  state::setTimeLimit(state);
  Experiment experiment;
  for (const auto &change : scenario.changes)
    applyChange(state, experiment, change);
  return state.mission.quarter_limit != 0 ? state.mission.quarter_limit : 40;
}

// The game's levels: "computer:novice", "computer:average", "computer:skilled",
// "computer:advanced" and "computer:expert".
game::opponents::ComputerLevel parseLevel(const std::string &player) {
  using game::opponents::ComputerLevel;
  const auto name = player.substr(player.find(':') + 1);
  if (name == "novice")
    return ComputerLevel::kNovice;
  if (name == "average")
    return ComputerLevel::kAverage;
  if (name == "skilled")
    return ComputerLevel::kSkilled;
  if (name == "advanced")
    return ComputerLevel::kAdvanced;
  if (name == "expert")
    return ComputerLevel::kExpert;
  throw std::invalid_argument(
      "the levels are computer:novice, :average, :skilled, :advanced and :expert: " + player);
}

// "key=value" words. set=KEY:VALUE changes a game value and may repeat; p0-p3 are computer
// (at a level of the game, or with improvements to try: ComputerTweaks), empty, passive (a
// human who does nothing) or a policy (Strategist.hpp).
Scenario parseScenario(const std::string &line) {
  Scenario scenario;
  std::istringstream words(line);
  std::vector<std::pair<std::string, std::string>> items;
  for (std::string word; words >> word;) {
    const auto equals = word.find('=');
    if (equals == std::string::npos)
      throw std::invalid_argument("not key=value: " + word);
    items.emplace_back(word.substr(0, equals), word.substr(equals + 1));
  }
  for (const auto &item : items) {
    if (item.first == "mission")
      scenario.setup.mission = std::stoul(item.second);
  }
  if (scenario.setup.mission >= 7)
    throw std::invalid_argument("missions are 0-6");
  scenario.setup.flags = game::missionRuleDefaults(scenario.setup.mission);
  // Off in every mission unless the scenario asks: the measurements are about the modules.
  scenario.setup.flags.shuttles = false;
  for (const auto &item : items) {
    const auto &key = item.first;
    const auto &value = item.second;
    if (key == "mission")
      continue;
    if (key == "name")
      scenario.name = value;
    else if (key == "games")
      scenario.games = static_cast<unsigned>(std::stoul(value));
    else if (key == "seed")
      scenario.seed = std::stoull(value);
    else if (key == "quarters")
      scenario.quarters = static_cast<unsigned>(std::stoul(value));
    else if (key == "growth")
      scenario.setup.ownSpread = value == "own";
    else if (key == "ads")
      scenario.setup.flags.ads = value != "0";
    else if (key == "sponsors")
      scenario.setup.flags.sponsors = value != "0";
    else if (key == "shuttles")
      scenario.setup.flags.shuttles = value != "0";
    else if (key == "rebalanced")
      scenario.setup.rebalanced = value != "0";
    else if (key == "difficulty") {
      using state::MissionDifficulty;
      if (value != "easy" && value != "normal" && value != "hard")
        throw std::invalid_argument("the difficulties are easy, normal and hard: " + value);
      scenario.setup.difficulty = value == "easy" ? MissionDifficulty::kEasy
          : value == "hard"                       ? MissionDifficulty::kHard
                                                  : MissionDifficulty::kNormal;
    } else if (key == "rng")
      scenario.originalRandom = value == "original";
    else if (key == "trace")
      scenario.trace = value != "0";
    else if (key == "set") {
      const auto colon = value.find(':');
      if (colon == std::string::npos)
        throw std::invalid_argument("not set=key:value: " + value);
      scenario.changes.emplace_back(value.substr(0, colon), value.substr(colon + 1));
    } else if (key.size() == 2 && key[0] == 'p' && key[1] >= '0' && key[1] <= '3')
      scenario.players[static_cast<std::size_t>(key[1] - '0')] = value;
    else
      throw std::invalid_argument("unknown scenario key: " + key);
  }
  scenario.setup.quarters = scenario.quarters;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    auto &player = scenario.players[p];
    if (player.rfind("computer+", 0) == 0) {
      scenario.computers[p] = parseComputer(player);
      player = "computer";
    } else if (player.rfind("computer:", 0) == 0) {
      scenario.computers[p].level = parseLevel(player);
      scenario.setup.levels[p] = *scenario.computers[p].level;
      scenario.computers[p].limit = scenario.quarters;
      player = "computer";
    }
    scenario.setup.kinds[p] = player == "computer" ? game::PlayerKind::kComputer
        : player == "empty"                        ? game::PlayerKind::kEmpty
                                                   : game::PlayerKind::kHuman;
    if (scenario.setup.kinds[p] == game::PlayerKind::kHuman && player != "passive") {
      // Only to reject an unknown key before any game is played.
      const auto colon = player.find(':');
      if (!isExpert(player))
        (void)parsePolicy(player == "investor" ? "" : player);
      else if (colon != std::string::npos)
        (void)parsePolicy(player.substr(colon + 1));
    }
  }
  return scenario;
}

// One game being played: the state, the source of its luck and the simulated players.
class Table {
public:
  Table(const Scenario &scenario, unsigned game, bool log)
      : streams_(mix(scenario.seed + 0x1000003ULL * game)),
        choice_(mix(~scenario.seed - game)),
        original_(scenario.originalRandom),
        logging_(log),
        last_(lastQuarterOf(scenario)),
        computers_(scenario.computers) {
    auto setup = scenario.setup;
    // The game's own generator: the seeds of the New Game form, spread over its range.
    setup.portSeed = static_cast<std::uint16_t>(mix(scenario.seed + 0x1000003ULL * game));
    state = newGame(setup, scenario.changes, experiment_, original_ ? nullptr : &streams_);
    shapes_ = std::make_unique<Shapes>(state);
    for (std::size_t p = 0; p < kPlayers; ++p) {
      const auto &player = scenario.players[p];
      if (setup.kinds[p] != game::PlayerKind::kHuman || player == "passive")
        continue;
      auto policy = parsePolicy(player == "investor" || isExpert(player) ? "" : player);
      if (isExpert(player)) {
        const auto colon = player.find(':');
        policy =
            expertPolicy(state, last_, habitsOf(player.substr(0, colon), state, last_, choice_));
        if (colon != std::string::npos)
          applyPolicy(policy, player.substr(colon + 1));
        policy.forget = 1; // as in the game, where a saved state is all it has
      }
      players[p].emplace(policy, p, *shapes_);
      state.players[p].cash = model::Megacredits::from_ticks_unchecked(
          state.players[p].cash.ticks() + static_cast<std::uint32_t>(policy.cash * 10));
    }
  }

  // The last quarter was played, or, in a mission with no time limit, someone has won.
  [[nodiscard]] bool over() const {
    return state.quarter > last_ ||
        (state.mission.quarter_limit == 0 && state.mission.goal_b != 0 &&
         std::any_of(
             reached.begin(), reached.end(), [](unsigned quarter) { return quarter != 0; }));
  }

  void playQuarter() {
    commands.clear();
    Board board(state, experiment_, logging_ ? &commands : nullptr);
    choice_.startQuarter(state.quarter);
    for (std::size_t i = 0; i < kPlayers; ++i) {
      const std::size_t p = (i + (experiment_.rotate ? state.quarter - 1U : 0)) % kPlayers;
      auto &player = players[p];
      if (!player)
        continue;
      player->playTurn(board, last_, choice_);
    }
    std::array<std::array<int, kPlayers>, kTechnologies> before{};
    for (std::size_t t = 0; t < kTechnologies; ++t) {
      for (std::size_t p = 0; p < kPlayers; ++p)
        before[t][p] = technologyLevel(state, t, p);
    }
    streams_.startQuarter(state.quarter);
    nextQuarter(
        state,
        experiment_,
        original_ ? static_cast<model::RandomSource &>(state.random) : streams_,
        computers_,
        last_);
    for (std::size_t p = 0; p < kPlayers; ++p) {
      const auto &player = state.players[p];
      for (std::size_t t = 0; t < kTechnologies; ++t)
        lost[p] += technologyLevel(state, t, p) < before[t][p] ? 1 : 0;
      if (players[p])
        players[p]->observe(state, state.quarter - 1U);
      const bool goal = state.mission.goal_a != 0 || state.mission.goal_b != 0;
      if (goal && reached[p] == 0 && player.tech_points >= state.mission.goal_a &&
          player.mission_points >= state.mission.goal_b)
        reached[p] = state.quarter - 1U;
    }
  }

  [[nodiscard]] double score(std::size_t p) const {
    const auto &player = state.players[p];
    return player.tech_points + player.mission_points -
        experiment_.debtScore * player.loans.ticks() / 1000.0;
  }

  state::GameState state;
  std::array<std::optional<Strategist>, kPlayers> players;
  std::vector<game::Command> commands; // of the quarter just played
  std::array<unsigned, kPlayers> reached{}; // the quarter in which the mission's goal was met
  std::array<unsigned, kPlayers> lost{}; // technologies that passed the end of their scale

private:
  Experiment experiment_;
  StreamRandom streams_;
  StreamRandom choice_;
  bool original_;
  bool logging_;
  unsigned last_;
  Computers computers_;
  std::unique_ptr<Shapes> shapes_;
};

// The turns of the game's Expert computers that failed and were played as Skilled; there should be
// none.
unsigned failedTurns(const state::GameState &state) {
  unsigned turns = 0;
  for (const auto &expert : state.play.experts)
    turns += expert.failed_turns;
  return turns;
}

constexpr const char *kHeader =
    "G\tscenario\tgame\tplayer\tkind\tscore\ttech\tmission\twon\tmoney\tloans\tassets\tstations"
    "\tads\tcounts\treached\tmilestones\tlevels\tlost\n"
    "Q\tscenario\tgame\tquarter\tplayer\tscore\tincome\texpenses\tcash\tmodules\tresearch\n"
    "D\tscenario\tgame\tquarter\tdemand\n"
    "T\tscenario\tgame\tquarter\tplayer\tquarters\twealth\tcost\tlevels\n";

std::string playGame(const Scenario &scenario, unsigned game, std::atomic<unsigned> &failed) {
  Table table(scenario, game, false);
  const auto &state = table.state;
  std::ostringstream out;
  const auto start = [&](char type) -> std::ostream & {
    return out << type << '\t' << scenario.name << '\t' << game << '\t';
  };
  const auto demands = [&] {
    start('D') << static_cast<int>(state.quarter) << '\t';
    for (std::size_t t = 0; t < kTechnologies; ++t)
      out << (t == 0 ? "" : ",") << state.technologies[t].demand;
    out << '\n';
  };
  if (scenario.trace)
    demands();
  while (!table.over()) {
    table.playQuarter();
    if (!scenario.trace)
      continue;
    demands();
    for (std::size_t p = 0; p < kPlayers; ++p) {
      const auto figures = game::finance::lastQuarter(state, p);
      const auto &player = state.players[p];
      unsigned modules = 0;
      unsigned research = 0;
      for (std::size_t m = kFirstCommerce; m <= kHospital; ++m) {
        modules += player.module_count[m];
        research += player.research_count[m - model::Player::kFirstCommerceType];
      }
      start('Q') << static_cast<int>(state.quarter) - 1 << '\t' << p << '\t' << table.score(p)
                 << '\t' << figures.actual.ticks() / 10.0 << '\t'
                 << static_cast<double>(figures.expenses.ticks()) / 10.0 << '\t'
                 << (static_cast<double>(player.cash.ticks()) + player.savings.ticks()) / 10.0
                 << '\t' << modules << '\t' << research << '\n';
      if (table.players[p] && !table.players[p]->milestones().empty()) {
        const auto &progress = table.players[p]->progress();
        start('T') << static_cast<int>(state.quarter) - 1 << '\t' << p << '\t' << progress.quarters
                   << '\t' << progress.wealth << '\t' << progress.cost << '\t';
        for (std::size_t t = 0; t < kTechnologies; ++t) {
          if (progress.levels[t] > 0)
            out << t << ':' << progress.levels[t] << ' ';
        }
        out << '\n';
      }
    }
  }
  // As in the game, only who has reached the mission's goal can win.
  const bool goal = state.mission.goal_a != 0 || state.mission.goal_b != 0;
  double best = 0;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    if (!goal || table.reached[p] != 0)
      best = std::max(best, table.score(p));
  }
  for (std::size_t p = 0; p < kPlayers; ++p) {
    if (scenario.players[p] == "empty")
      continue;
    const auto &player = state.players[p];
    double assets = 0;
    unsigned stations = 0;
    std::array<unsigned, kModules> counts{};
    for (const auto &station : state.stations) {
      if (station.owner != p)
        continue;
      ++stations;
      for (const auto m : station.module_cells) {
        if (m >= kModules)
          continue;
        ++counts[m];
        assets += state.module_definitions[m].purchase_price.ticks() / 10.0;
      }
    }
    start('G') << p << '\t' << (scenario.players[p] == "computer" ? "computer" : "player") << '\t'
               << table.score(p) << '\t' << player.tech_points << '\t' << player.mission_points
               << '\t'
               << (best > 0 && (!goal || table.reached[p] != 0) && table.score(p) == best ? 1 : 0)
               << '\t' << (static_cast<double>(player.cash.ticks()) + player.savings.ticks()) / 10.0
               << '\t' << player.loans.ticks() / 10.0 << '\t' << assets << '\t' << stations << '\t'
               << (table.players[p] ? table.players[p]->adsBought() : 0) << '\t';
    for (std::size_t m = 0; m < kModules; ++m)
      out << (m == 0 ? "" : ",") << counts[m];
    out << '\t' << table.reached[p] << '\t';
    if (table.players[p]) {
      for (const auto &stone : table.players[p]->milestones())
        out << static_cast<int>(stone.project.classCode) << '@'
            << static_cast<int>(stone.project.place.planet) << '.'
            << static_cast<int>(stone.project.place.body) << ':' << stone.quarter << ' ';
    }
    out << '\t';
    for (std::size_t t = 0; t < kTechnologies; ++t)
      out << (t == 0 ? "" : ",") << technologyLevel(state, t, p);
    out << '\t' << table.lost[p] << '\n';
  }
  failed += failedTurns(state);
  return out.str();
}

int play(unsigned threads) {
  std::vector<Scenario> scenarios;
  for (std::string line; std::getline(std::cin, line);) {
    if (line.find_first_not_of(" \t\r") == std::string::npos || line[0] == '#')
      continue;
    scenarios.push_back(parseScenario(line));
  }
  struct Job {
    std::size_t scenario;
    unsigned game;
  };
  std::vector<Job> jobs;
  for (std::size_t s = 0; s < scenarios.size(); ++s) {
    for (unsigned g = 0; g < scenarios[s].games; ++g)
      jobs.push_back({s, g});
  }
  std::vector<std::string> results(jobs.size());
  std::atomic<std::size_t> next{0};
  std::atomic<unsigned> failed{0};
  std::mutex mutex;
  std::string failure;
  const auto work = [&] {
    for (std::size_t j = next++; j < jobs.size(); j = next++) {
      try {
        results[j] = playGame(scenarios[jobs[j].scenario], jobs[j].game, failed);
      } catch (const std::exception &error) {
        const std::lock_guard<std::mutex> lock(mutex);
        failure = scenarios[jobs[j].scenario].name + " game " + std::to_string(jobs[j].game) +
            ": " + error.what();
        next = jobs.size();
      }
    }
  };
  std::vector<std::thread> pool;
  for (unsigned i = 1; i < threads; ++i)
    pool.emplace_back(work);
  work();
  for (auto &thread : pool)
    thread.join();
  if (!failure.empty()) {
    std::cerr << failure << '\n';
    return 1;
  }
  if (failed != 0)
    std::cerr << failed << " turns of Expert computers failed and were played as Skilled\n";
  std::fputs(kHeader, stdout);
  for (const auto &result : results)
    std::fputs(result.c_str(), stdout);
  return 0;
}

// Plays with the game's own generator, then sends the same commands to game::Controller. The
// saved states must be equal after every quarter: the simulated players obey the rules, and
// newGame and nextQuarter are the game's.
int verify(unsigned games) {
  const std::vector<std::string> lines{
      "mission=0 growth=original p0=ads=1,borrow=1",
      "mission=2 p0=ads=1,plan=9/4* p1=random=1",
      "mission=3 ads=1 growth=original p0=borrow=1,share=0.3 p1=ads=1 p2=research=3 p3=computer",
      "mission=5 quarters=30 p0=share=0.2,hospital=1 p1=pricing=fair p2=empty",
      "mission=6 quarters=40 growth=original p0=ads=1,share=0.1 p1=computer p2=computer"
      " p3=computer",
      // The game's levels; their time limit is the mission's, so no quarters=.
      "mission=2 p0=ads=1 p1=computer:novice p2=computer:average p3=computer:skilled",
      "mission=0 rebalanced=0 p0=research=2 p1=computer:skilled p2=computer:average p3=computer",
      "mission=2 rebalanced=0 growth=original p0=research=4,plan=0/8 p1=computer",
      // Shuttles: what a turn places was loaded in the one before.
      "mission=2 shuttles=1 p0=research=5,plan=0/8 p1=research=3,ads=1 p2=computer:skilled",
      "mission=2 shuttles=1 rebalanced=0 quarters=24 p0=research=8,plan=0/8 p1=random=1"
      " p2=computer p3=computer",
      "mission=3 shuttles=1 p0=goal=mission,grow=3,plan=1 p1=goal=mission p2=computer:average",
      "mission=5 shuttles=1 quarters=60 p0=goal=mission,grow=8 p1=computer p2=empty p3=empty",
      "mission=1 quarters=30 growth=original p0=goal=mission p1=goal=mission,grow=0 p2=computer"
      " p3=empty",
      "mission=3 growth=original p0=goal=mission p1=goal=mission,grow=2,plan=1"
      " p2=goal=mission,ads=1 p3=computer",
      // A flight to Mars takes 4 quarters; not every game gets that far.
      "mission=3 seed=2 growth=original p0=goal=mission,grow=3,plan=1,margin=1.25,hospital=1"
      " p1=goal=mission,plan=1 p2=goal=mission,grow=3,plan=1"
      " p3=goal=mission,grow=3,plan=1,bias.20=2,bias.16=0",
      "mission=4 quarters=30 p0=goal=mission,grow=6 p1=goal=mission p2=computer",
      "mission=5 quarters=70 growth=original p0=goal=mission,grow=8 p1=computer p2=empty p3=empty",
      // The game's Experts, who play inside Next Quarter; none of their turns may fail. Where the
      // mission has no time limit, quarters= only ends the game: they plan for 100, as in the game.
      "mission=2 p0=ads=1 p1=computer:expert p2=computer:expert p3=computer:skilled",
      "mission=2 rebalanced=0 growth=original p0=passive p1=computer:expert p2=computer:expert"
      " p3=computer:expert",
      "mission=3 p0=expert+ p1=computer:expert p2=computer:expert p3=computer",
      "mission=6 p0=expert+ p1=computer:expert p2=computer:average p3=empty",
      "mission=1 quarters=30 p0=passive p1=computer:expert p2=computer:expert p3=computer:expert",
      "mission=4 quarters=40 growth=original p0=goal=mission p1=computer:expert p2=computer:expert"
      " p3=empty",
      "mission=5 quarters=70 p0=passive p1=computer:expert p2=computer p3=empty",
      // With Shuttles they load for the coming quarters, and so do Average and Skilled where they
      // work towards a goal.
      "mission=2 shuttles=1 p0=research=5,plan=0/8 p1=computer:expert p2=computer:skilled",
      "mission=2 shuttles=1 rebalanced=0 p0=expert+ p1=computer:expert p2=computer:expert"
      " p3=computer:skilled",
      "mission=0 shuttles=1 growth=original p0=expert+3 p1=computer:expert p2=computer:expert",
      "mission=1 shuttles=1 quarters=30 p0=expert+ p1=computer:expert p2=computer:average"
      " p3=computer:skilled",
      "mission=4 shuttles=1 quarters=40 p0=passive p1=computer:expert p2=computer:average"
      " p3=computer:skilled",
      "mission=3 shuttles=1 p0=expert+ p1=computer:expert p2=computer:average p3=computer:skilled",
      // Advanced plays as they do, with less money and cargo space.
      "mission=2 p0=ads=1 p1=computer:advanced p2=computer:expert p3=computer:skilled",
      "mission=2 shuttles=1 p0=expert+ p1=computer:advanced p2=computer:advanced"
      " p3=computer:average",
      "mission=4 shuttles=1 quarters=40 p0=passive p1=computer:advanced p2=computer:expert"
      " p3=computer:skilled",
  };
  unsigned quarters = 0;
  std::size_t commands = 0;
  for (const auto &line : lines) {
    for (unsigned g = 0; g < games; ++g) {
      auto scenario = parseScenario(line);
      scenario.originalRandom = true;
      Table table(scenario, g, true);
      game::SetupGame setup;
      setup.mission = scenario.setup.mission;
      setup.shuttles = scenario.setup.flags.shuttles;
      setup.sponsors = scenario.setup.flags.sponsors;
      setup.ads = scenario.setup.flags.ads;
      setup.ownTechnologySpread = scenario.setup.ownSpread;
      setup.rebalanced = scenario.setup.rebalanced;
      setup.difficulty = scenario.setup.difficulty;
      setup.seed = table.state.play.seed;
      for (std::size_t p = 0; p < kPlayers; ++p) {
        const auto kind = scenario.setup.kinds[p];
        setup.players[p].kind = kind;
        setup.players[p].color = static_cast<game::PlayerColor>(p);
        setup.players[p].level = scenario.setup.levels[p];
        if (kind != game::PlayerKind::kEmpty)
          setup.players[p].name = std::string(1, static_cast<char>('1' + p));
      }
      game::Controller controller;
      const auto same = [&](const char *when) {
        auto mine = table.state;
        // Next Quarter also keeps the standing, which the simulator does not.
        mine.play.ended = controller.game().state().play.ended;
        mine.play.winners = controller.game().state().play.winners;
        mine.score = controller.game().state().score;
        if (state::save(mine).blob == controller.save().blob)
          return true;
        std::cerr << "FAIL " << line << " game " << g << ": the states differ " << when
                  << " quarter " << static_cast<int>(mine.quarter) << '\n';
        return false;
      };
      if (!controller.process(game::Command{setup}) || !same("at New Game,"))
        return 1;
      while (!table.over() && controller.game().phase() == game::Phase::kPlayerTurn) {
        table.playQuarter();
        for (const auto &command : table.commands) {
          const auto done = controller.process(command);
          if (!done) {
            std::cerr << "FAIL " << line << " game " << g << ": the game refused a command ("
                      << done.reason << ")\n";
            return 1;
          }
        }
        commands += table.commands.size();
        if (!controller.process(game::Command{game::NextQuarter{}}) || !same("after the turn, now"))
          return 1;
        ++quarters;
      }
      if (failedTurns(table.state) != 0) {
        std::cerr << "FAIL " << line << " game " << g << ": " << failedTurns(table.state)
                  << " turns of Expert computers failed\n";
        return 1;
      }
    }
  }
  std::cout << "PASS: " << lines.size() * games << " games, " << quarters << " quarters, "
            << commands << " commands gave the same states\n";
  return 0;
}

std::string nameOf(const std::uint8_t *bytes, std::size_t size) {
  std::string name;
  for (std::size_t i = 0; i < size && bytes[i] != 0; ++i) {
    if (bytes[i] >= ' ' && bytes[i] <= '~')
      name += static_cast<char>(bytes[i]);
  }
  name.erase(name.find_last_not_of(' ') + 1);
  return name;
}

int tables(std::size_t mission, const std::vector<Change> &changes) {
  if (mission >= 7)
    throw std::invalid_argument("missions are 0-6");
  auto state = state::game_state_from_record(mission);
  state.play.mission = static_cast<std::uint8_t>(mission);
  Experiment experiment;
  const bool original =
      std::find(changes.begin(), changes.end(), Change{"rebalanced", "0"}) != changes.end();
  if (!original)
    state::applyRebalanced(state);
  state.play.rebalanced = !original;
  state.play.shuttles = false;
  state::setTimeLimit(state);
  for (const auto &change : changes) {
    if (change.first != "rebalanced")
      applyChange(state, experiment, change);
  }
  std::cout << "mission\t" << mission << '\t' << nameOf(state.mission.name.bytes.data(), 18) << '\t'
            << static_cast<int>(state.mission.quarter_limit) << '\t' << state.mission.goal_a << '\t'
            << state.mission.goal_b << '\t' << state.players[0].cash.ticks() / 10.0 << '\n';
  for (std::size_t m = 0; m < kModules; ++m) {
    const auto &d = state.module_definitions[m];
    const auto cells =
        game::construction::footprint(d.tiles, d.connections, game::construction::Rotation::kZero)
            .size();
    std::cout << "module\t" << m << '\t' << nameOf(d.name.bytes.data(), 18) << '\t'
              << d.purchase_price.ticks() / 10.0 << '\t' << d.operating_cost.ticks() / 10.0 << '\t'
              << d.base_charge.ticks() / 10.0 << '\t' << static_cast<int>(d.life) << '\t'
              << static_cast<int>(d.galley_gym) << '\t' << static_cast<int>(d.power) << '\t'
              << cells << '\t' << static_cast<int>(d.prerequisite_technology) << '\t'
              << (d.prerequisite_technology == game::constants::kNoTechnology
                      ? 0
                      : (d.prerequisite_letter - 'A') * 100 + d.prerequisite_number)
              << '\t' << static_cast<int>(d.mass) << '\n';
  }
  for (std::size_t t = 0; t < kTechnologies; ++t) {
    const auto &d = state.technologies[t];
    std::cout << "technology\t" << t << '\t' << nameOf(d.name.bytes.data(), 16) << '\t' << d.value_c
              << '\t' << d.value_d << '\t' << static_cast<int>(d.spread) << '\t'
              << static_cast<int>(d.weight) << '\t';
    bool first = true;
    for (const auto m : d.modules) {
      if (m >= kModules)
        continue;
      std::cout << (first ? "" : ",") << static_cast<int>(m);
      first = false;
    }
    std::cout << '\n';
  }
  // Per module and quarter in research with the better goal and no Science Lab.
  const ResearchValue research(state);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    double levels = 0;
    for (std::size_t t = 0; t < kTechnologies; ++t)
      levels += research.levels(m, t, 0);
    std::cout << "research\t" << m << '\t' << research.points(m, 0) << '\t' << levels << '\n';
  }
  return 0;
}

} // namespace

int main(int argc, char **argv) {
  const std::string command = argc > 1 ? argv[1] : "";
  const auto argument = [&](unsigned otherwise) {
    return argc > 2 ? static_cast<unsigned>(std::stoul(argv[2])) : otherwise;
  };
  try {
    if (command == "play")
      return play(argument(std::max(1U, std::thread::hardware_concurrency())));
    if (command == "verify")
      return verify(argument(3));
    if (command == "tables") {
      std::vector<Change> changes;
      for (int i = 3; i < argc; ++i) {
        const std::string text = argv[i];
        const auto equals = text.find('=');
        if (equals == std::string::npos)
          throw std::invalid_argument("not KEY=VALUE: " + text);
        changes.emplace_back(text.substr(0, equals), text.substr(equals + 1));
      }
      return tables(argument(0), changes);
    }
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  std::cerr
      << "usage: eos-balance-sim play [threads] < scenarios | tables [mission] [KEY=VALUE ...] |"
         " verify [games]\n";
  return 2;
}
