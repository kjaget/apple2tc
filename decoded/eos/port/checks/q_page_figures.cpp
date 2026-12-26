// The figures that the pages show beside the rows, against what the rules do with them: the parts
// of last quarter's expenses, the points that the research found, the reports of the probes, what
// was discovered, and the cargo bays of the shuttles.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <random>
#include <set>
#include <tuple>

#include "../game/finance/LastQuarter.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/Finance.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Research.hpp"
#include "../game/queries/Shuttles.hpp"
#include "../game/settlement/Settlement.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace q = eos::game::queries;

constexpr std::size_t kSearchLife = 6; // points for probes at most places
constexpr std::size_t kEarth = 2, kMars = 3, kJupiter = 4, kSaturn = 5;

Controller newGame(bool rebalanced, bool shuttles) {
  SetupGame setup;
  setup.mission = kSearchLife;
  setup.seed = 4711;
  setup.shuttles = shuttles;
  setup.sponsors = true;
  setup.rebalanced = rebalanced;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    setup.players[p].kind = PlayerKind::kHuman;
    setup.players[p].name = "P" + std::to_string(p);
  }
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  return controller;
}

template <typename Change>
void change(Controller &controller, Change what) {
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  what(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved) && static_cast<bool>(controller.load(saved.blob)));
}

std::int64_t ticksOf(const Game &game, std::size_t player, std::string_view label) {
  for (const auto &row : q::incomeStatement(game, player)) {
    if (row.label == label)
      return row.value->ticks();
  }
  EOS_REQUIRE(!"a row of the income statement");
  return 0;
}

// The three parts are the expenses, and each is the sum of its modules at last quarter's cost.
void check_expenses(const Game &game, std::size_t player) {
  const auto &state = game.state();
  const auto &record = state.players[player];
  std::int64_t commerce = 0, research = 0, stations = 0;
  for (std::size_t m = 0; m < state.module_definitions.size(); ++m) {
    const std::int64_t cost = state.module_definitions[m].operating_cost_last.ticks();
    const std::int64_t owned = record.module_count_prev[m];
    if (m < finance::kFirstFigureModule || m > finance::kLastFigureModule) {
      stations += owned * cost;
      continue;
    }
    const std::int64_t inLabs =
        record.research_count_prev[m - eos::model::Player::kFirstCommerceType];
    commerce += (owned - inLabs) * cost;
    bool sponsored = false;
    for (const auto activity : q::activitiesOfModule(game, m))
      sponsored = sponsored || state.technologies[activity].sponsor == player;
    research += sponsored ? 0 : inLabs * cost;
  }
  const auto parts = q::expenses(game, player);
  EOS_REQUIRE(commerce > 0 && research > 0 && stations > 0);
  EOS_REQUIRE(parts.commerce.ticks() == commerce && parts.research.ticks() == research);
  EOS_REQUIRE(parts.stations.ticks() == stations);
  EOS_REQUIRE(commerce + research + stations == ticksOf(game, player, "operating-expenses"));
}

void check_research_totals(const Game &game, std::size_t player) {
  const auto rows = q::researchRows(game, player);
  const auto all = q::researchTotals(rows);
  std::size_t count = 0;
  std::uint64_t ticks = 0, found = 0;
  for (const auto &row : rows) {
    count += row.count;
    ticks += row.totalOp.ticks();
    found += *row.enhancements + *row.breakthroughs;
  }
  EOS_REQUIRE(all.count == count && all.enhancements + all.breakthroughs == found);
  EOS_REQUIRE(all.cost.ticks() + std::uint64_t{all.sponsored.ticks()} == ticks);
}

int stepOf(const GameState &state, std::size_t player, std::size_t technology) {
  const auto &record = state.technologies[technology];
  return (record.level_letter[player] - 'A') * 100 + record.level_progress[player];
}

struct NoNews final : eos::model::RandomSource {
  std::uint32_t next(std::uint32_t, const char *) override {
    return 0;
  }
};

// The step of the settlement that raises the levels, once more on a copy: each level gains what
// `found` says, at the cost that `nextCost` says. (A real quarter's end also spreads technology
// and hands out gifts.)
unsigned check_found(const Game &game, std::size_t player) {
  auto after = game.state();
  settlement::SettlementScratch scratch;
  NoNews random;
  settlement::SettlementService service;
  EOS_REQUIRE(
      service.runStep(settlement::SettlementStep::kTechnologyLevels, after, scratch, random) ==
      eos::model::MoneyError::kNone);
  const auto &rules = game.state().play.rules;
  unsigned risen = 0;
  for (const auto &info : q::activities(game, player)) {
    int step = stepOf(game.state(), player, info.index);
    EOS_REQUIRE(info.sponsored == (game.state().technologies[info.index].sponsor == player));
    EOS_REQUIRE(info.nextCost == settlement::levelCost(rules, step));
    EOS_REQUIRE(info.lastLevel == (rules.lastLevel != 0 && step >= rules.lastLevel));
    std::uint64_t part =
        game.state().technologies[info.index].level_part[player] + std::uint64_t{1000} * info.found;
    while (!(rules.lastLevel != 0 && step >= rules.lastLevel) &&
           part >= settlement::levelCost(rules, step)) {
      part -= settlement::levelCost(rules, step);
      ++step;
    }
    EOS_REQUIRE(step == stepOf(after, player, info.index));
    risen += info.found != 0 ? 1U : 0U;
  }
  return risen;
}

// Every ton of the bay is a load of the player, of somebody else, or free.
unsigned check_holds(const Game &game, std::size_t player) {
  const auto &state = game.state();
  unsigned own = 0;
  for (const auto &flight : q::flights(game, player)) {
    const auto hold = q::hold(game, flight.index, player);
    std::size_t mine = 0, others = 0;
    for (const auto &cargo : hold.cargo) {
      EOS_REQUIRE(cargo.module && cargo.tons == state.module_definitions[*cargo.module].mass);
      (cargo.owner == player ? mine : others) += cargo.tons;
    }
    EOS_REQUIRE(mine == flight.ownCargo && mine + others <= hold.tons);
    EOS_REQUIRE(
        hold.quartersToLaunch == state.vehicles[flight.index].launch_quarter - state.quarter);
    if (flight.loadable)
      EOS_REQUIRE(flight.freeTons == (hold.outside.empty() ? hold.tons - mine - others : 0));
    if (!hold.outside.empty())
      EOS_REQUIRE(hold.cargo.empty());
    EOS_REQUIRE(others == 0 || !state.play.rules.sameTime); // nobody sees what others load
    own += mine != 0 ? 1U : 0U;
  }
  return own;
}

// Games in which every player has modules of all types, some of them labs that found something.
void check_figures(bool rebalanced) {
  std::mt19937 random(5);
  const auto below = [&](unsigned n) { return static_cast<std::uint16_t>(random() % n); };
  unsigned risen = 0;
  for (int games = 0; games < 40; ++games) {
    Controller controller = newGame(rebalanced, false);
    change(controller, [&](GameState &state) {
      for (auto &definition : state.module_definitions)
        definition.operating_cost_last =
            eos::model::Megacredits::from_ticks_unchecked(1 + below(90));
      for (auto &technology : state.technologies) {
        technology.sponsor = static_cast<std::uint8_t>(below(3) == 0 ? below(kPlayers) : 0xFF);
        for (std::size_t p = 0; p < kPlayers; ++p) {
          technology.level_letter[p] = static_cast<std::uint8_t>('A' + below(5));
          technology.level_progress[p] = static_cast<std::uint8_t>(below(100));
        }
      }
      for (auto &player : state.players) {
        for (auto &count : player.module_count_prev)
          count = static_cast<std::uint16_t>(3 + below(20));
        for (auto &count : player.research_count_prev)
          count = below(4);
        for (auto &found : player.enhancements)
          found = below(9);
        for (auto &found : player.breakthroughs)
          found = below(3);
      }
    });
    for (std::size_t p = 0; p < kPlayers; ++p) {
      check_expenses(controller.game(), p);
      check_research_totals(controller.game(), p);
      risen += check_found(controller.game(), p);
    }
  }
  EOS_REQUIRE(risen > 1000);
}

void check_random_play(bool rebalanced) {
  Controller controller = newGame(rebalanced, true);
  edit(controller, 11);
  std::mt19937 random(5);
  unsigned loaded = 0, outside = 0;
  for (int quarter = 0; quarter < 10; ++quarter) {
    for (std::size_t p = 0; p < kPlayers; ++p) {
      (void)controller.process(Command{OpenShuttles{p}});
      randomPlay(controller, random, p, 80);
    }
    for (std::size_t p = 0; p < kPlayers; ++p) {
      loaded += check_holds(controller.game(), p);
      check_research_totals(controller.game(), p);
    }
    for (std::size_t flight = 0; flight < controller.game().state().vehicles.size(); ++flight)
      outside += q::hold(controller.game(), flight, 0).outside.empty() ? 0U : 1U;
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  }
  std::cout << (rebalanced ? "rebalanced" : "original") << ": flights with cargo " << loaded
            << ", taken by others " << outside << '\n';
  EOS_REQUIRE(loaded > 0 && outside > 0);
}

using Place = std::tuple<std::size_t, std::size_t, bool>;

std::set<Place> placesOf(const Game &game, std::size_t player) {
  std::set<Place> places;
  for (const auto &found : q::discoveries(game, player))
    places.insert({found.planet, found.body, found.probe});
  return places;
}

// Probes in orbit everywhere, and Communications Bases at the planets named: the reports of one
// quarter's end, by place.
std::set<Place> reports(const std::vector<std::size_t> &bases, q::ProbeReports &said) {
  Controller controller = newGame(true, false);
  const auto targets = q::launchTargets(controller.game());
  change(controller, [&](GameState &state) {
    state.stations.clear();
    for (std::size_t i = 0; i < bases.size(); ++i) {
      state.stations.push_back(
          makeStationRecord(1, i, static_cast<std::uint8_t>(bases[i]), 0, state.quarter));
      state.stations.back().station_class = 0x22;
    }
    state.probes.clear();
    for (const auto &target : targets) {
      eos::model::Probe probe;
      probe.id = eos::model::ProbeId(static_cast<std::uint16_t>(256 + state.probes.size()));
      probe.owner = eos::model::PlayerId(1);
      probe.world = static_cast<std::uint8_t>(target.planet);
      probe.body = static_cast<std::uint8_t>(target.body);
      state.probes.push_back(probe);
    }
  });
  EOS_REQUIRE(q::discoveries(controller.game(), 1).empty());
  said = q::probeReports(controller.game(), 1);
  const auto points = controller.game().state().players[1].mission_points;
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  // Each has a news item in the same words, and its points are paid.
  const auto found = q::discoveries(controller.game(), 1);
  unsigned paid = 0;
  std::size_t told = 0;
  for (const auto &page : q::newsPages(controller.game())) {
    if (page.subject.kind != q::NewsSubject::Kind::kProbe)
      continue;
    EOS_REQUIRE(page.subject.player == std::size_t{1});
    const auto it = std::find_if(found.begin(), found.end(), [&](const q::Discovery &one) {
      return one.probe && one.planet == page.subject.planet && one.body == page.subject.body;
    });
    EOS_REQUIRE(it != found.end() && it->points == page.subject.points);
    std::string words;
    for (const auto &line : page.lines)
      words += line + " ";
    EOS_REQUIRE(words.find(it->text.substr(0, it->text.size() - 1)) != std::string::npos);
    ++told;
  }
  for (const auto &one : found)
    paid += one.points;
  EOS_REQUIRE(std::count_if(found.begin(), found.end(), [](const auto &one) {
                return one.probe;
              }) == static_cast<std::ptrdiff_t>(told));
  EOS_REQUIRE(controller.game().state().players[1].mission_points == points + paid);
  for (std::size_t p = 0; p < kPlayers; ++p)
    EOS_REQUIRE(p == 1 || q::discoveries(controller.game(), p).empty()); // the others know nothing
  return placesOf(controller.game(), 1);
}

void check_probe_reports() {
  EOS_REQUIRE(!q::needsBase(kEarth) && q::needsBase(kMars) && q::needsBase(kJupiter));
  EOS_REQUIRE(!q::isOuterPlanet(kJupiter) && q::isOuterPlanet(kSaturn));
  std::size_t home = 0;
  const std::vector<std::vector<std::size_t>> kBases{
      {}, {kEarth}, {kMars, kEarth}, {kJupiter}, {kSaturn, kJupiter}, {2, 2, 2, 2, 2, 2, 2, 2}};
  for (const auto &bases : kBases) {
    q::ProbeReports said;
    std::size_t near = 0, far = 0, outer = 0;
    for (const auto &[planet, body, probe] : reports(bases, said)) {
      if (!probe)
        continue;
      ++(q::needsBase(planet) ? far : near);
      outer += q::isOuterPlanet(planet) ? 1U : 0U;
    }
    if (bases.empty())
      home = near;
    std::cout << bases.size() << " bases: " << near << " reports from home, " << far << " others, "
              << outer << " of the outer planets\n";
    EOS_REQUIRE(near == home && near > 0);
    EOS_REQUIRE(said.aQuarter == 7 * bases.size() && far <= said.aQuarter);
    EOS_REQUIRE(said.outerPlanets || outer == 0);
    EOS_REQUIRE(bases.empty() || bases.size() > 2 || far == said.aQuarter);
    if (bases.size() == 2 && said.outerPlanets)
      EOS_REQUIRE(outer > 0);
  }
}

} // namespace

int main() {
  for (const bool rebalanced : {true, false}) {
    check_figures(rebalanced);
    check_random_play(rebalanced);
  }
  check_probe_reports();
  EOS_REQUIRE(q::discoveries(newGame(true, false).game(), 7).empty());
  EOS_REQUIRE(q::hold(newGame(true, true).game(), 500, 0).tons == 0);
  return 0;
}
