// Gifts when all players move at the same time (Rebalanced; deliberate difference, user decision,
// 2026-12-23): the giver pays at once, the receiver gets the gift once, after the settlement. Each
// case is compared with the same game without the gifts.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Trading.hpp"
#include "Require.hpp"

namespace {

namespace q = eos::game::queries;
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

// Three people (or `people`), Shuttles off. Player 0 leads in technology 0, player 1 in
// technology 1.
Controller start(std::size_t people = 3) {
  SetupGame setup;
  setup.rebalanced = true;
  setup.seed = 7;
  for (std::size_t p = 0; p < 4; ++p)
    setup.players[p] = {
        p < people ? "P" : "", p < people ? PlayerKind::kHuman : PlayerKind::kEmpty};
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
  // Changed (P17 T2): one technology from a giver to a receiver in a quarter.
  EOS_REQUIRE(!game.process(Command{TradeTechnology{0, 1, 0}}));
  // Sorted by giver, one giver's in the order made.
  const auto &gifts = stateOf(game).gifts;
  EOS_REQUIRE(
      gifts.size() == 6 && // was 7, without the second technology (P17 T2)
      gifts.front().giver == 0 && gifts.back().giver == 2);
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

void setLevel(GameState &state, std::size_t p, std::size_t t, char letter, unsigned number) {
  state.technologies[t].level_letter[p] = static_cast<std::uint8_t>(letter);
  state.technologies[t].level_progress[p] = static_cast<std::uint8_t>(number);
}

std::string refusal(Controller &game, std::size_t from, std::size_t to, std::size_t t) {
  const auto done = game.process(Command{TradeTechnology{from, to, t}});
  EOS_REQUIRE(!done);
  return done.reason;
}

bool offers(const Controller &game, std::size_t from, std::size_t to, std::size_t t) {
  for (const auto &tech : q::tradableTechnologies(game.game(), from, to)) {
    if (tech.technology == t)
      return true;
  }
  return false;
}

// A gift raises to D 00 at most.
void checkCap() {
  auto game = start();
  edit(game, [](GameState &state) {
    setLevel(state, 0, 0, 'F', 10);
    setLevel(state, 1, 0, 'C', 20);
    setLevel(state, 2, 0, 'D', 0);
  });
  bool shown = false;
  for (const auto &tech : q::tradableTechnologies(game.game(), 0, 1)) {
    if (tech.technology == 0)
      shown = tech.offered.letter == 'D' && tech.offered.number == 0;
  }
  EOS_REQUIRE(shown);
  EOS_REQUIRE(!offers(game, 0, 2, 0));
  EOS_REQUIRE(refusal(game, 0, 2, 0) == "Gifts raise a technology to D 00 at most.");
  EOS_REQUIRE(refusal(game, 0, 1, 1) == "They already have this level.");
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  nextQuarter(game);
  EOS_REQUIRE(level(game, 1, 0) == 300);
}

void checkOneFromAGiver() {
  auto game = start();
  edit(game, [](GameState &state) {
    setLevel(state, 0, 1, 'C', 0);
    setLevel(state, 1, 1, 'A', 0);
  });
  EOS_REQUIRE(offers(game, 0, 1, 1));
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  EOS_REQUIRE(q::tradableTechnologies(game.game(), 0, 1).empty());
  EOS_REQUIRE(refusal(game, 0, 1, 1) == "You already give this player a technology this quarter.");
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 2, 0}}));
  nextQuarter(game);
  EOS_REQUIRE(offers(game, 0, 1, 1)); // a new quarter
}

struct Giving {
  std::size_t giver;
  std::size_t technology;
};

// Players other than 0 give player 0 the listed technologies; every order of the commands gives
// the same state. `winner` is the one gift that counts.
void checkOneCounts(void (*levels)(GameState &), std::vector<Giving> givings, std::size_t winner) {
  // Four people; everybody at A 00 in both technologies before `levels`.
  auto base = start(4);
  edit(base, [](GameState &state) {
    for (std::size_t p = 0; p < 4; ++p) {
      for (std::size_t t = 0; t < 2; ++t)
        setLevel(state, p, t, 'A', 0);
    }
  });
  edit(base, levels);
  auto control = base;
  nextQuarter(control);
  std::vector<std::size_t> order(givings.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  eos::state::Blob first;
  do {
    auto game = base;
    for (const auto i : order)
      EOS_REQUIRE(
          game.process(Command{TradeTechnology{givings[i].giver, 0, givings[i].technology}}));
    nextQuarter(game);
    const auto saved = game.save();
    EOS_REQUIRE(static_cast<bool>(saved));
    if (first.empty())
      first = saved.blob;
    EOS_REQUIRE(saved.blob == first);

    Controller loaded;
    EOS_REQUIRE(static_cast<bool>(loaded.load(saved.blob)));
    const auto &results = stateOf(loaded).gift_results;
    EOS_REQUIRE(results.size() == givings.size());
    for (const auto &result : results)
      EOS_REQUIRE(result.arrived == (result.giver == givings[winner].giver));
    // Only the winner's technology rose; the givers lose nothing.
    for (std::size_t t = 0; t < 2; ++t) {
      if (t != givings[winner].technology)
        EOS_REQUIRE(level(loaded, 0, t) == level(control, 0, t));
      for (std::size_t p = 1; p < stateOf(base).players.size(); ++p)
        EOS_REQUIRE(level(loaded, p, t) == level(control, p, t));
    }
    const auto &won = stateOf(base).technologies[givings[winner].technology];
    const auto giver = givings[winner].giver;
    EOS_REQUIRE(
        level(loaded, 0, givings[winner].technology) ==
        (won.level_letter[giver] - 'A') * 100 + won.level_progress[giver]);
  } while (std::next_permutation(order.begin(), order.end()));
}

void checkSeveralGivers() {
  // Two givers, one technology: the bigger rise.
  checkOneCounts(
      [](GameState &state) {
        setLevel(state, 1, 0, 'B', 0);
        setLevel(state, 2, 0, 'C', 0);
      },
      {{1, 0}, {2, 0}},
      1);
  // Three givers: the biggest rise, here of the higher technology number.
  checkOneCounts(
      [](GameState &state) {
        setLevel(state, 1, 0, 'B', 0);
        setLevel(state, 2, 1, 'C', 0);
        setLevel(state, 3, 0, 'B', 50);
      },
      {{1, 0}, {2, 1}, {3, 0}},
      1);
  // Ties: the lower technology number, then the lower seat.
  checkOneCounts(
      [](GameState &state) {
        setLevel(state, 1, 1, 'C', 0);
        setLevel(state, 2, 0, 'C', 0);
      },
      {{1, 1}, {2, 0}},
      1);
  checkOneCounts(
      [](GameState &state) {
        setLevel(state, 1, 0, 'C', 0);
        setLevel(state, 2, 0, 'C', 0);
      },
      {{1, 0}, {2, 0}},
      0);
}

// The receiver's own research passes the gift: it does not count, another one does.
void checkOvertaken() {
  auto game = start();
  edit(game, [](GameState &state) {
    setLevel(state, 1, 1, 'A', 0);
    setLevel(state, 2, 1, 'C', 0);
  });
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  EOS_REQUIRE(game.process(Command{TradeTechnology{2, 1, 1}}));
  edit(game, [](GameState &state) { setLevel(state, 1, 0, 'D', 0); });
  nextQuarter(game);
  const auto mine = q::lastGifts(game.game(), 0);
  EOS_REQUIRE(mine.size() == 1 && mine[0].given);
  EOS_REQUIRE(mine[0].outcome == q::LastGift::Outcome::kNoLongerHelped);
  const auto received = q::lastGifts(game.game(), 1);
  EOS_REQUIRE(received.size() == 1 && !received[0].given && received[0].other == 2);
  nextQuarter(game);
  EOS_REQUIRE(stateOf(game).gift_results.empty());
}

// Without Rebalanced a gift is given at once, as often as it helps, with no cap.
void checkOriginal() {
  SetupGame setup;
  setup.seed = 7;
  for (std::size_t p = 0; p < 4; ++p)
    setup.players[p] = {p < 3 ? "P" : "", p < 3 ? PlayerKind::kHuman : PlayerKind::kEmpty};
  Controller game;
  EOS_REQUIRE(game.process(Command{setup}));
  edit(game, [](GameState &state) {
    EOS_REQUIRE(!state.play.rules.oneTechnologyGift && state.play.rules.giftLevelCap == 0);
    setLevel(state, 0, 0, 'F', 10);
    setLevel(state, 0, 1, 'C', 0);
    setLevel(state, 1, 0, 'A', 0);
    setLevel(state, 1, 1, 'A', 0);
    setLevel(state, 2, 0, 'G', 0);
  });
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 0}}));
  EOS_REQUIRE(level(game, 1, 0) == 510);
  EOS_REQUIRE(game.process(Command{TradeTechnology{0, 1, 1}}));
  EOS_REQUIRE(level(game, 1, 1) == 200);
  EOS_REQUIRE(game.process(Command{TradeTechnology{2, 1, 0}}));
  EOS_REQUIRE(level(game, 1, 0) == 600);
  EOS_REQUIRE(refusal(game, 0, 1, 0) != "They already have this level.");
  EOS_REQUIRE(stateOf(game).gifts.empty() && stateOf(game).gift_results.empty());
}

} // namespace

int main() {
  checkCap();
  checkOneFromAGiver();
  checkSeveralGivers();
  checkOvertaken();
  checkOriginal();
  checkArrivesOnce();
  checkSecondGift();
  checkTooLate();
  checkBothWays();
  std::cout << "q_gifts passed\n";
  return 0;
}
