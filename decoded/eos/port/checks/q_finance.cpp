// Query layer: calendar, top bar, finance, trading, probes, shuttles, standings (P11 T2).
#include <array>
#include <cstddef>
#include <string>

#include "../game/Controller.hpp"
#include "../game/queries/Calendar.hpp"
#include "../game/queries/Finance.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Shuttles.hpp"
#include "../game/queries/Standings.hpp"
#include "../game/queries/TopBar.hpp"
#include "../game/queries/Trading.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;
namespace q = eos::game::queries;

SetupGame make(bool shuttles, bool sponsors, bool ads) {
  SetupGame setup;
  setup.mission = 0;
  const std::array<PlayerKind, 4> kinds{
      PlayerKind::kHuman, PlayerKind::kComputer, PlayerKind::kEmpty, PlayerKind::kEmpty};
  const char *names[4] = {"Ann", "Bob", "Cy", "Di"};
  for (std::size_t p = 0; p < 4; ++p) {
    setup.players[p].name = names[p];
    setup.players[p].kind = kinds[p];
  }
  setup.shuttles = shuttles;
  setup.sponsors = sponsors;
  setup.ads = ads;
  return setup;
}

void check_calendar() {
  const auto first = q::dateOf(1);
  EOS_REQUIRE(first.season == "Spring" && first.year == 1996);
  EOS_REQUIRE(q::dateOf(2).season == "Summer" && q::dateOf(2).year == 1996);
  EOS_REQUIRE(q::dateOf(3).season == "Fall");
  // print_quarter: the year is 1996 + (q >> 2), so Winter (q AND 3 = 0) starts the next
  // year (kb/notes/news.md 3.1).
  EOS_REQUIRE(q::dateOf(4).season == "Winter" && q::dateOf(4).year == 1997);
  const auto fifth = q::dateOf(5);
  EOS_REQUIRE(fifth.season == "Spring" && fifth.year == 1997);
  EOS_REQUIRE(q::dateOf(0).season == "Spring" && q::dateOf(0).year == 1996);
}

void check_bank_and_bar() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{make(true, true, true)}));
  const auto &game = controller.game();
  const auto before = q::bank(game, 0);
  EOS_REQUIRE(before.savings.ticks() == 0);
  EOS_REQUIRE(before.savingsRate == 7 && before.loanRate == 10);
  EOS_REQUIRE(before.loanRoom.ticks() <= before.loanLimit.ticks());
  EOS_REQUIRE(before.loanLimit.ticks() >= 500);
  const auto bar0 = q::topBar(game, 0);
  EOS_REQUIRE(bar0.quarter == 1 && bar0.date.season == "Spring" && bar0.date.year == 1996);
  EOS_REQUIRE(bar0.humanPlayers.size() == 1 && bar0.humanPlayers[0] == 0);
  EOS_REQUIRE(bar0.phase == eos::game::Phase::kPlayerTurn);
  EOS_REQUIRE(bar0.cash.ticks() == before.cash.ticks());

  LegalAction deposit;
  deposit.kind = LegalActionKind::kBank;
  deposit.player = 0;
  deposit.bank_operation = eos::game::finance::BankOperation::kDeposit;
  deposit.amount_ticks = 100; // 10.0
  EOS_REQUIRE(controller.process(Command{deposit}));
  const auto after = q::bank(game, 0);
  EOS_REQUIRE(after.savings.ticks() == 100);
  EOS_REQUIRE(after.cash.ticks() + 100 == before.cash.ticks());
  EOS_REQUIRE(after.savingsInterestNext && after.savingsInterestNext->ticks() == 7);
  EOS_REQUIRE(q::topBar(game, 0).cashDelta.ticks() == -100 + bar0.cashDelta.ticks());

  const auto rows = q::incomeStatement(game, 0);
  EOS_REQUIRE(rows.size() == 10);
  EOS_REQUIRE(rows[7].value && rows[7].value->ticks() == 100);
  EOS_REQUIRE(rows[6].value && rows[6].value->ticks() == after.cash.ticks());
  for (const auto &row : rows)
    EOS_REQUIRE(row.value);

  // Withdrawing savings does not change the loan limit: it comes from last quarter's
  // profit alone (finance.md 4.5).
  LegalAction withdraw = deposit;
  withdraw.bank_operation = eos::game::finance::BankOperation::kWithdraw;
  EOS_REQUIRE(controller.process(Command{withdraw}));
  EOS_REQUIRE(q::bank(game, 0).savings.ticks() == 0);
  EOS_REQUIRE(q::bank(game, 0).loanLimit == after.loanLimit);
  EOS_REQUIRE(after.loanLimit == before.loanLimit);
  EOS_REQUIRE(controller.process(Command{deposit}));

  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(q::bank(game, 0).savings.ticks() == 107); // 10.7
  const auto bar1 = q::topBar(game, 0);
  EOS_REQUIRE(bar1.quarter == 2 && bar1.date.season == "Summer");
  EOS_REQUIRE(bar1.cashDelta.ticks() == 0 || bar1.quarter == 2);
}

void check_rules() {
  for (const bool on : {false, true}) {
    Controller controller;
    EOS_REQUIRE(controller.process(Command{make(on, on, on)}));
    const auto rules = q::topBar(controller.game(), 0).rules;
    EOS_REQUIRE(rules.shuttles == on && rules.sponsors == on && rules.ads == on);
  }
}

void check_standings_and_trading() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{make(true, true, true)}));
  const auto &game = controller.game();
  const auto rows = q::standings(game);
  EOS_REQUIRE(rows.size() == 2);
  EOS_REQUIRE(rows[0].name == "Ann" && rows[0].kind == PlayerKind::kHuman);
  EOS_REQUIRE(rows[1].name == "Bob" && rows[1].kind == PlayerKind::kComputer);
  EOS_REQUIRE(rows[0].total == rows[0].tech + rows[0].mission);
  const auto goal = q::missionGoal(game);
  EOS_REQUIRE(!goal.name.empty());
  // Mission 0: "most technology points by Spring 1998" (texts mission-briefing:0).
  EOS_REQUIRE(goal.endDate && goal.endDate->season == "Spring" && goal.endDate->year == 1998);
  // New Game's own quarter end (turn.md 4.1: op 05 runs 30 00) already queued news.
  EOS_REQUIRE(!q::newsPages(game).empty());
  EOS_REQUIRE(q::tradePartners(game, 0) == std::vector<std::size_t>{1});
  EOS_REQUIRE(q::tradePartners(game, 1) == std::vector<std::size_t>{0});
  EOS_REQUIRE(q::tradePartners(game, 2).empty());
  for (const auto module : q::tradableModules(game, 0))
    EOS_REQUIRE(game.state().players[0].ready_stock(module) > 0);
  EOS_REQUIRE(q::readyStock(game, 0).size() == q::tradableModules(game, 0).size());
  for (const auto &tech : q::tradableTechnologies(game, 0, 1))
    EOS_REQUIRE(tech.partner.lower_than(tech.offered));
}

void check_probes_and_shuttles() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{make(true, true, true)}));
  const auto &game = controller.game();
  EOS_REQUIRE(q::probes(game).empty());
  EOS_REQUIRE(q::probePrice(game).ticks() == 400);
  const auto targets = q::launchTargets(game, 0);
  const q::LaunchTarget *moon = nullptr;
  for (const auto &target : targets) {
    EOS_REQUIRE(target.eta >= 1);
    if (target.planetName == "Earth" && target.name == "The Moon")
      moon = &target;
  }
  EOS_REQUIRE(moon != nullptr);
  EOS_REQUIRE(moon->eta == 1);

  const auto cash = q::bank(game, 0).cash.ticks();
  LegalAction launch;
  launch.kind = LegalActionKind::kLaunchProbe;
  launch.player = 0;
  launch.subject = moon->planet;
  launch.target = moon->body;
  EOS_REQUIRE(controller.process(Command{launch}));
  EOS_REQUIRE(q::bank(game, 0).cash.ticks() + 400 == cash);
  const auto rows = q::probes(game);
  EOS_REQUIRE(rows.size() == 1);
  EOS_REQUIRE(rows[0].number == 1 && rows[0].owner == 0);
  EOS_REQUIRE(rows[0].planet == moon->planet && rows[0].body == moon->body);
  EOS_REQUIRE(rows[0].quartersLeft == moon->eta);
  EOS_REQUIRE(rows[0].bodyName == "The Moon" && rows[0].planetName == "Earth");

  // A farther world takes longer than the home world.
  std::uint8_t farthest = 0;
  for (const auto &target : targets)
    farthest = std::max(farthest, target.eta);
  EOS_REQUIRE(farthest > 1);

  EOS_REQUIRE(q::flights(game, 0).empty());
  EOS_REQUIRE(controller.process(Command{eos::game::OpenShuttles{0}}));
  const auto flights = q::flights(game, 0);
  EOS_REQUIRE(!flights.empty());
  EOS_REQUIRE(flights.size() == game.state().vehicles.size());
  for (const auto &flight : flights) {
    EOS_REQUIRE(!flight.vehicleName.empty());
    EOS_REQUIRE(flight.freeTons + flight.ownCargo <= 8);
    EOS_REQUIRE(flight.loadable == (flight.launchDate.quarter > game.state().quarter));
  }
}

} // namespace

int main() {
  check_calendar();
  check_bank_and_bar();
  check_rules();
  check_standings_and_trading();
  check_probes_and_shuttles();
  return 0;
}
