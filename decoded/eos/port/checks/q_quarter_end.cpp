// queries::quarterEnd against what the quarter's end then does: the modules that are lost and those
// that arrive, the probes that arrive, and the loan for costs that nothing pays.
#include <cstddef>
#include <iostream>
#include <random>

#include "../game/queries/QuarterEnd.hpp"
#include "../game/queries/Shuttles.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace q = eos::game::queries;

Controller newGame(bool rebalanced, bool shuttles) {
  SetupGame setup;
  setup.mission = 6; // Search Life: probes, 40 quarters
  setup.seed = 77;
  setup.shuttles = shuttles;
  setup.rebalanced = rebalanced;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    setup.players[p].kind = PlayerKind::kHuman;
    setup.players[p].name = "P" + std::to_string(p);
  }
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  return controller;
}

std::size_t ready(const Game &game, std::size_t player) {
  std::size_t all = 0;
  for (const auto &stock : q::readyStock(game, player))
    all += stock.count;
  return all;
}

std::size_t inOrbit(const Game &game, std::size_t player) {
  std::size_t all = 0;
  for (const auto &probe : game.state().probes)
    all += probe.owner.value() == player && probe.quarters_to_arrival == 0 ? 1U : 0U;
  return all;
}

void check_random_play(bool rebalanced) {
  Controller controller = newGame(rebalanced, true);
  edit(controller, 5);
  std::mt19937 random(9);
  std::size_t lost = 0, arriving = 0, probes = 0, off = 0;
  for (int quarter = 0; quarter < 12; ++quarter) {
    for (std::size_t p = 0; p < kPlayers; ++p) {
      (void)controller.process(Command{OpenShuttles{p}});
      randomPlay(controller, random, p, 60);
    }
    std::array<q::QuarterEnd, kPlayers> said;
    std::array<std::size_t, kPlayers> there{}, given{};
    // Modules that others give arrive too, where all players move at the same time; the player is
    // not told of them before.
    for (const auto &gift : controller.game().state().gifts)
      given[gift.recipient] += gift.kind == eos::state::Gift::Kind::kModule ? 1U : 0U;
    for (std::size_t p = 0; p < kPlayers; ++p) {
      said[p] = q::quarterEnd(controller.game(), p);
      there[p] = inOrbit(controller.game(), p);
      EOS_REQUIRE(said[p].lost == ready(controller.game(), p));
      EOS_REQUIRE(!said[p].last && said[p].probesArriving <= said[p].probes);
      lost += said[p].lost, arriving += said[p].arriving, probes += said[p].probesArriving,
          off += said[p].off;
      // Every module at work is counted by the game too.
      std::size_t counted = 0;
      for (const auto count : controller.game().state().players[p].module_count)
        counted += count;
      EOS_REQUIRE(counted == said[p].modules);
    }
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    for (std::size_t p = 0; p < kPlayers; ++p) {
      EOS_REQUIRE(ready(controller.game(), p) == said[p].arriving + given[p]);
      EOS_REQUIRE(inOrbit(controller.game(), p) == there[p] + said[p].probesArriving);
    }
  }
  std::cout << (rebalanced ? "rebalanced" : "original") << ": modules lost " << lost << ", arrived "
            << arriving << ", probes arrived " << probes << ", modules off " << off << '\n';
  EOS_REQUIRE(lost > 0 && arriving > 0 && probes > 0 && off > 0);
}

// A station without income: what the cash does not pay is the new loan.
void check_loan() {
  Controller controller = newGame(true, false);
  const auto first = q::quarterEnd(controller.game(), 0);
  EOS_REQUIRE(
      first.stations == 0 && first.modules == 0 && first.lost == 0 && first.loan.ticks() == 0);
  EOS_REQUIRE(controller.process(Command{PlaceModule{
      0, 0, 5, 4, 0, construction::Rotation::kZero, construction::UseState::kInactive, false}}));
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(3);
  EOS_REQUIRE(static_cast<bool>(controller.load(eos::state::save(state).blob)));
  const auto end = q::quarterEnd(controller.game(), 0);
  EOS_REQUIRE(
      end.stations == 1 && end.modules == 1 && end.off == 0 && end.selling == 0 && end.labs == 0);
  EOS_REQUIRE(
      end.expenses.ticks() > 3 &&
      end.loan.ticks() == static_cast<std::uint32_t>(end.expenses.ticks()) - 3);
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(controller.game().state().players[0].loans.ticks() == end.loan.ticks());
  EOS_REQUIRE(controller.game().state().players[0].cash.ticks() == 0);
}

// Modules that are new in commerce count with an estimate, not as nothing.
void check_new_types() {
  Controller controller = newGame(true, false);
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  auto &player = state.players[0];
  player.cash = {};
  player.module_count[13] = 2;
  player.charge[13 - eos::model::Player::kFirstCommerceType] =
      state.module_definitions[13].base_charge;
  EOS_REQUIRE(static_cast<bool>(controller.load(eos::state::save(state).blob)));
  const auto end = q::quarterEnd(controller.game(), 0);
  EOS_REQUIRE(end.selling == 2 && end.newTypes == 1 && end.income.ticks() > 0);
  const auto rest = end.expenses.ticks() - static_cast<std::int64_t>(end.income.ticks());
  EOS_REQUIRE(end.loan.ticks() == (rest > 0 ? rest : 0));
}

void check_last() {
  Controller controller = newGame(true, false);
  while (!q::quarterEnd(controller.game(), 0).last) {
    EOS_REQUIRE(controller.game().phase() == Phase::kPlayerTurn);
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  }
  EOS_REQUIRE(controller.game().phase() == Phase::kPlayerTurn);
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(controller.game().phase() == Phase::kMissionEnd);
}

} // namespace

int main() {
  check_random_play(true);
  check_random_play(false);
  check_loan();
  check_new_types();
  check_last();
  EOS_REQUIRE(eos::game::queries::quarterEnd(newGame(true, false).game(), 7).stations == 0);
  return 0;
}
