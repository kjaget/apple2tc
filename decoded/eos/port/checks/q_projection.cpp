// The projection of the coming quarter end (game/finance/ThisQuarter.hpp) against the
// settlement itself: the expenses, and the expected income of each module type.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/finance/LastQuarter.hpp"
#include "../game/queries/Commerce.hpp"
#include "Require.hpp"

namespace {

namespace q = eos::game::queries;
namespace finance = eos::game::finance;
using eos::game::Command;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::PlaceModule;
using eos::game::PlayerKind;
using eos::model::Megacredits;
using eos::model::Player;
using UseState = eos::game::construction::UseState;

constexpr std::size_t kWeather = 13;

template <typename Change>
void edit(Controller &controller, Change change) {
  eos::state::GameState state = controller.game().state();
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
}

struct Step {
  std::size_t module, cell;
  unsigned rotation;
  UseState use;
};
// Command, connectors, Logistics, power, food, life, and three Weather Centers: two in
// commerce, one in research (q_stations.cpp's station A).
constexpr Step kStation[] = {
    {0, 61, 0, UseState::kResearch},
    {8, 63, 0, UseState::kResearch},
    {8, 65, 0, UseState::kResearch},
    {1, 75, 1, UseState::kResearch},
    {2, 76, 1, UseState::kResearch},
    {6, 77, 1, UseState::kResearch},
    {3, 51, 1, UseState::kResearch},
    {3, 52, 1, UseState::kResearch},
    {kWeather, 53, 3, UseState::kCommerce},
    {kWeather, 54, 3, UseState::kCommerce},
    {kWeather, 78, 1, UseState::kResearch}};

const q::CommerceRow &weather(const std::vector<q::CommerceRow> &rows) {
  for (const auto &row : rows) {
    if (row.id == kWeather)
      return row;
  }
  EOS_REQUIRE(!"no Weather Center row");
  return rows.front();
}

// Ends the quarter and compares what it did with what was projected.
void settleAndCompare(Controller &controller) {
  const auto &game = controller.game();
  const auto rows = q::commerceRows(game, 0);
  const auto projected = q::projection(game, 0);
  const std::int64_t cash = game.state().players[0].cash.ticks();
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));

  // This quarter's Expected is the next quarter's Expected under "Last quarter".
  const auto after = q::commerceRows(game, 0);
  EOS_REQUIRE(after.size() == rows.size());
  for (std::size_t i = 0; i < rows.size(); ++i) {
    EOS_REQUIRE(after[i].id == rows[i].id);
    EOS_REQUIRE(after[i].expect == rows[i].expectNow);
    EOS_REQUIRE(after[i].countLast == rows[i].count);
  }
  const auto last = finance::lastQuarter(game.state(), 0);
  EOS_REQUIRE(last.expected == projected.incomeAtFullUse);
  EOS_REQUIRE(last.actual.ticks() <= projected.incomeAtFullUse.ticks());
  // The cash moved by the income received less exactly the projected expenses.
  EOS_REQUIRE(
      static_cast<std::int64_t>(game.state().players[0].cash.ticks()) ==
      cash + last.actual.ticks() - projected.expenses.ticks());
}

// The first quarter of a type in commerce has no use percent to go by: how near the estimate comes
// to what then comes in, over many games.
void checkEstimate() {
  constexpr unsigned kGames = 60;
  double off = 0, worst = 0;
  std::int64_t said = 0, came = 0, full = 0;
  for (unsigned seed = 1; seed <= kGames; ++seed) {
    Controller controller;
    eos::game::SetupGame setup;
    setup.mission = 0;
    setup.seed = seed;
    setup.players[0].name = "Ann";
    setup.players[0].kind = PlayerKind::kHuman;
    for (std::size_t p = 1; p < 4; ++p)
      setup.players[p].kind = PlayerKind::kEmpty;
    EOS_REQUIRE(controller.process(Command{setup}));
    edit(controller, [](auto &state) {
      state.players[0].cash = Megacredits::from_ticks_unchecked(200000);
    });
    for (const auto &step : kStation) {
      EOS_REQUIRE(controller.process(Command{PlaceModule{
          0,
          0,
          step.cell / 12,
          step.cell % 12,
          step.module,
          static_cast<eos::game::construction::Rotation>(step.rotation),
          step.use,
          false}}));
    }
    const auto projected = q::projection(controller.game(), 0);
    EOS_REQUIRE(projected.incomeLikely.ticks() <= projected.incomeAtFullUse.ticks());
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    const auto actual = finance::lastQuarter(controller.game().state(), 0).actual;
    const double miss = std::abs(
        static_cast<double>(projected.incomeLikely.ticks()) - static_cast<double>(actual.ticks()));
    const double part = miss / static_cast<double>(projected.incomeAtFullUse.ticks());
    off += part / kGames;
    worst = std::max(worst, part);
    said += projected.incomeLikely.ticks();
    came += actual.ticks();
    full += projected.incomeAtFullUse.ticks();
  }
  std::cout << "estimate: said " << said << ", came " << came << ", at full use " << full
            << "; off by " << 100 * off << " % of full use, at most " << 100 * worst << " %\n";
  EOS_REQUIRE(off < 0.10);
}

} // namespace

int main() {
  checkEstimate();
  Controller controller;
  eos::game::SetupGame setup;
  setup.mission = 0;
  const std::array<PlayerKind, 4> kinds{
      PlayerKind::kHuman, PlayerKind::kComputer, PlayerKind::kEmpty, PlayerKind::kEmpty};
  const char *names[4] = {"Ann", "Bob", "Cy", "Di"};
  for (std::size_t p = 0; p < 4; ++p) {
    setup.players[p].name = names[p];
    setup.players[p].kind = kinds[p];
  }
  EOS_REQUIRE(controller.process(Command{setup}));
  const auto &game = controller.game();

  // Nothing placed: nothing projected. No such player: the same.
  for (const std::size_t player : {0U, 9U}) {
    const auto none = q::projection(game, player);
    EOS_REQUIRE(none.incomeAtFullUse.ticks() == 0 && none.incomeAtLastUse.ticks() == 0);
    EOS_REQUIRE(none.expenses.ticks() == 0 && none.typesWithoutUse == 0);
  }

  edit(controller, [](auto &state) {
    state.players[0].cash = Megacredits::from_ticks_unchecked(200000);
    state.players[0].loans = Megacredits{};
  });
  for (const auto &step : kStation) {
    PlaceModule action;
    action.player = 0;
    action.station = 0;
    action.module = step.module;
    action.row = step.cell / 12;
    action.column = step.cell % 12;
    action.rotation = static_cast<eos::game::construction::Rotation>(step.rotation);
    action.use = step.use;
    EOS_REQUIRE(controller.process(Command{action}));
  }

  // First quarter in commerce: no use percent yet.
  auto row = weather(q::commerceRows(game, 0));
  EOS_REQUIRE(row.count == 2 && row.countLast == 0);
  EOS_REQUIRE(row.charge.ticks() > 0 && row.expectNow.ticks() == 2 * row.charge.ticks());
  auto projected = q::projection(game, 0);
  EOS_REQUIRE(projected.incomeAtFullUse == row.expectNow);
  EOS_REQUIRE(projected.incomeAtLastUse.ticks() == 0 && projected.typesWithoutUse == 1);
  // The expenses count the support modules and the module in research too.
  EOS_REQUIRE(projected.expenses.ticks() > 3 * static_cast<std::int64_t>(row.opCostEach.ticks()));
  settleAndCompare(controller);

  // Second quarter: last quarter's use counts, and a changed charge.
  edit(controller, [](auto &state) {
    auto &charge = state.players[0].charge[kWeather - Player::kFirstCommerceType];
    charge = Megacredits::from_ticks_unchecked(charge.ticks() + 7);
  });
  row = weather(q::commerceRows(game, 0));
  EOS_REQUIRE(row.countLast == 2 && row.usePercent && *row.usePercent > 0);
  EOS_REQUIRE(row.charge.ticks() == row.chargedLast.ticks() + 7);
  projected = q::projection(game, 0);
  EOS_REQUIRE(projected.typesWithoutUse == 0);
  EOS_REQUIRE(projected.incomeAtLastUse.ticks() == row.expectNow.ticks() * *row.usePercent / 100);
  EOS_REQUIRE(projected.incomeLikely == projected.incomeAtLastUse);
  settleAndCompare(controller);

  // A sponsor pays for the module in research.
  const auto unsponsored = q::projection(game, 0).expenses.ticks();
  edit(controller, [](auto &state) {
    for (auto &technology : state.technologies) {
      technology.sponsor = 100;
      for (const auto module : technology.modules) {
        if (module == kWeather)
          technology.sponsor = 0;
      }
    }
  });
  EOS_REQUIRE(finance::isSponsored(game.state(), 0, kWeather));
  EOS_REQUIRE(
      q::projection(game, 0).expenses.ticks() ==
      unsponsored - game.state().module_definitions[kWeather].operating_cost_last.ticks());
  std::cout << "projection matches the settlement\n";
  return 0;
}
