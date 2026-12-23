// Gifts when all players move at the same time (Rebalanced; deliberate difference, user decision,
// 2026-12-23): the giver pays at once, the receiver gets the gift once, after the settlement. Each
// case is compared with the same game without the gifts.
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../game/Controller.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::game::TradeCash;
using eos::game::TradeModule;
using eos::game::TradeTechnology;
using eos::model::Megacredits;
using eos::state::GameState;

constexpr std::size_t kModule = 9;
constexpr std::size_t kOtherModule = 10;

Megacredits ticks(std::uint32_t value) {
  return Megacredits::from_ticks_unchecked(value);
}

template <typename Edit>
void edit(Controller &controller, Edit change) {
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
}

// Three people, Shuttles off. Player 0 leads in technology 0, player 1 in technology 1.
Controller start() {
  SetupGame setup;
  setup.rebalanced = true;
  setup.seed = 7;
  for (std::size_t p = 0; p < 4; ++p)
    setup.players[p] = {p < 3 ? "P" : "", p < 3 ? PlayerKind::kHuman : PlayerKind::kEmpty};
  Controller game;
  EOS_REQUIRE(game.process(Command{setup}));
  edit(game, [](GameState &state) {
    EOS_REQUIRE(state.play.rules.sameTime);
    for (std::size_t p = 0; p < 3; ++p) {
      state.players[p].cash = ticks(100000);
      state.players[p].ready_stock[kModule] = 2;
      state.players[p].ready_stock[kOtherModule] = 2;
      for (std::size_t t = 0; t < 2; ++t) {
        state.technologies[t].level_letter[p] = t == p ? 'C' : 'A';
        state.technologies[t].level_progress[p] = t == p ? 50 : 0;
        state.technologies[t].level_part[p] = 500; // a gift that raises the level clears it
      }
    }
  });
  return game;
}

const GameState &stateOf(const Controller &game) {
  return game.game().state();
}

std::uint32_t cash(const Controller &game, std::size_t p) {
  return stateOf(game).players[p].cash.ticks();
}

unsigned stock(const Controller &game, std::size_t p, std::size_t module) {
  return stateOf(game).players[p].ready_stock[module];
}

int level(const Controller &game, std::size_t p, std::size_t t) {
  const auto &tech = stateOf(game).technologies[t];
  return (tech.level_letter[p] - 'A') * 100 + tech.level_progress[p];
}

void nextQuarter(Controller &game) {
  EOS_REQUIRE(game.process(Command{NextQuarter{}}));
}

// Each kind of gift: taken at once, not given at once, saved, and given once.
void checkArrivesOnce() {
  auto control = start();
  auto game = control;
  const auto before = cash(game, 1);
  EOS_REQUIRE(game.process(Command{TradeCash{0, 1, ticks(100)}}));
  EOS_REQUIRE(game.process(Command{TradeModule{0, 1, kModule}}));
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  EOS_REQUIRE(cash(game, 0) + 100 == cash(control, 0));
  EOS_REQUIRE(stock(game, 0, kModule) == 1);
  EOS_REQUIRE(cash(game, 1) == before && stock(game, 1, kModule) == 2 && level(game, 1, 0) == 0);
  EOS_REQUIRE(stateOf(game).gifts.size() == 3);

  const auto saved = game.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  Controller loaded;
  EOS_REQUIRE(static_cast<bool>(loaded.load(saved.blob)));
  EOS_REQUIRE(stateOf(loaded).gifts.size() == 3);

  nextQuarter(control);
  nextQuarter(loaded);
  EOS_REQUIRE(stateOf(loaded).gifts.empty());
  EOS_REQUIRE(cash(loaded, 1) == cash(control, 1) + 100);
  // The quarter end copied the cash before the gift came: "Last Quarter Cash" is without it.
  EOS_REQUIRE(
      stateOf(loaded).players[1].last_quarter_cash ==
      stateOf(control).players[1].last_quarter_cash);
  EOS_REQUIRE(stock(loaded, 1, kModule) == stock(control, 1, kModule) + 1);
  EOS_REQUIRE(level(loaded, 1, 0) == 250 && level(control, 1, 0) < 250);
  EOS_REQUIRE(stateOf(loaded).technologies[0].level_part[1] == 0);
  EOS_REQUIRE(stateOf(control).technologies[0].level_part[1] != 0);

  // Nothing comes again. A quarter end clears the ready modules, the gift among them.
  nextQuarter(control);
  nextQuarter(loaded);
  EOS_REQUIRE(cash(loaded, 1) == cash(control, 1) + 100);
  EOS_REQUIRE(stock(loaded, 1, kModule) == stock(control, 1, kModule));
}

void checkSecondGift() {
  auto control = start();
  auto game = control;
  EOS_REQUIRE(game.process(Command{TradeCash{2, 1, ticks(30)}}));
  EOS_REQUIRE(game.process(Command{TradeCash{0, 1, ticks(100)}}));
  EOS_REQUIRE(game.process(Command{TradeCash{0, 1, ticks(5)}}));
  EOS_REQUIRE(game.process(Command{TradeModule{0, 1, kModule}}));
  EOS_REQUIRE(game.process(Command{TradeModule{0, 1, kModule}}));
  EOS_REQUIRE(!game.process(Command{TradeModule{0, 1, kModule}})); // none left
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  // Sorted by giver, one giver's in the order made.
  const auto &gifts = stateOf(game).gifts;
  EOS_REQUIRE(gifts.size() == 7 && gifts.front().giver == 0 && gifts.back().giver == 2);
  EOS_REQUIRE(gifts[0].amount.ticks() == 100 && gifts[1].amount.ticks() == 5);
  nextQuarter(control);
  nextQuarter(game);
  EOS_REQUIRE(cash(game, 1) == cash(control, 1) + 135);
  EOS_REQUIRE(stock(game, 1, kModule) == stock(control, 1, kModule) + 2);
  EOS_REQUIRE(level(game, 1, 0) == 250);
}

// The receiver is past the level when the gift arrives.
void checkTooLate() {
  auto control = start();
  auto game = control;
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  const auto pass = [](GameState &state) {
    state.technologies[0].level_letter[1] = 'D';
    state.technologies[0].level_part[1] = 1;
  };
  edit(control, pass);
  edit(game, pass);
  nextQuarter(control);
  nextQuarter(game);
  EOS_REQUIRE(level(game, 1, 0) == level(control, 1, 0));
  EOS_REQUIRE(
      stateOf(game).technologies[0].level_part[1] ==
      stateOf(control).technologies[0].level_part[1]);
}

// Two players give each other each kind of gift in one quarter.
void checkBothWays() {
  auto control = start();
  auto game = control;
  EOS_REQUIRE(game.process(Command{TradeCash{0, 1, ticks(100)}}));
  EOS_REQUIRE(game.process(Command{TradeCash{1, 0, ticks(70)}}));
  EOS_REQUIRE(game.process(Command{TradeModule{0, 1, kModule}}));
  EOS_REQUIRE(game.process(Command{TradeModule{1, 0, kOtherModule}}));
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  EOS_REQUIRE(game.process(Command{TradeTechnology{1, 0, 1}}));
  nextQuarter(control);
  nextQuarter(game);
  EOS_REQUIRE(cash(game, 0) + 30 == cash(control, 0));
  EOS_REQUIRE(cash(game, 1) == cash(control, 1) + 30);
  // The quarter end cleared the ready modules; only the gifts are there.
  EOS_REQUIRE(stock(game, 0, kModule) == 0 && stock(game, 0, kOtherModule) == 1);
  EOS_REQUIRE(stock(game, 1, kModule) == 1 && stock(game, 1, kOtherModule) == 0);
  EOS_REQUIRE(level(game, 1, 0) == 250 && level(game, 0, 1) == 250);
}

} // namespace

int main() {
  checkArrivesOnce();
  checkSecondGift();
  checkTooLate();
  checkBothWays();
  std::cout << "q_gifts passed\n";
  return 0;
}
