// Advertise command and the adOffers query (P11 T19; activities.md R10).
#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Advertising.hpp"
#include "../game/settlement/Commerce.hpp"
#include "../game/settlement/Settlement.hpp"
#include "Require.hpp"

namespace {

using eos::game::Advertise;
using eos::game::Command;
using eos::game::Controller;
using eos::game::PlayerKind;
using eos::game::SetupGame;
namespace settlement = eos::game::settlement;
using eos::model::Megacredits;

SetupGame makeSetup(bool ads) {
  SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", PlayerKind::kHuman, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  setup.shuttles = false;
  setup.sponsors = false;
  setup.ads = ads;
  return setup;
}

template <typename Edit>
void edit(Controller &controller, Edit change) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
}

Megacredits ticks(std::uint32_t value) {
  return Megacredits::from_ticks_unchecked(value);
}

void check_offers_and_purchase() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) { state.players[0].cash = ticks(2000); });
  const auto &game = controller.game();
  const auto offers = eos::game::queries::adOffers(game, 0);
  EOS_REQUIRE(offers.enabled);
  EOS_REQUIRE(offers.cash == ticks(2000));
  for (std::size_t kind = 0; kind < 7; ++kind) {
    EOS_REQUIRE(offers.offers[kind].kind == kind);
    EOS_REQUIRE(offers.offers[kind].price == ticks(static_cast<std::uint32_t>(kind + 1) * 100));
    EOS_REQUIRE(offers.offers[kind].affordable);
  }
  EOS_REQUIRE(eos::game::queries::adOffers(game, 1).enabled);
  EOS_REQUIRE(!eos::game::queries::adOffers(game, 2).enabled); // empty slot

  const auto start = game.state().technologies[0].ad_strength;
  std::cout << "start ad bytes of activity 0: " << int(start[0]) << ' ' << int(start[1]) << ' '
            << int(start[2]) << ' ' << int(start[3]) << '\n';
  EOS_REQUIRE(start[0] == 50 && start[1] == 50);

  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 4}}));
  const auto &bytes = game.state().technologies[0].ad_strength;
  EOS_REQUIRE(game.state().players[0].cash == ticks(1500));
  EOS_REQUIRE(bytes[0] == 55 && bytes[1] == 45);
  EOS_REQUIRE(bytes[2] == 45 && bytes[3] == 45);
  // Nothing else changed: another activity keeps its bytes.
  EOS_REQUIRE(game.state().technologies[1].ad_strength == start);
  EOS_REQUIRE(game.state().quarter == 1);
}

// The ad bytes are saved (major 4): the cap and floor are reached from a state
// with player 0 at 198 and player 1 at 3, and the byte survives a save.
void check_planned_cap_and_floor() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) {
    state.players[0].cash = ticks(5000);
    state.technologies[0].ad_strength = {198, 3, 50, 50};
  });
  const auto &bytes = controller.game().state().technologies[0].ad_strength;
  EOS_REQUIRE(bytes[0] == 198 && bytes[1] == 3);
  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 6}}));
  EOS_REQUIRE(bytes[0] == 200 && bytes[1] == 0);
}

void check_save_keeps_ad_bytes() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) { state.players[0].cash = ticks(2000); });
  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 4}}));
  const auto expected = controller.game().state().technologies[0].ad_strength;
  EOS_REQUIRE(expected[0] == 55 && expected[1] == 45);
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(controller.save().blob)));
  EOS_REQUIRE(other.game().state().technologies[0].ad_strength == expected);
  EOS_REQUIRE(other.game().state().technologies[1].ad_strength[0] == 50);
}

void check_cap_and_floor() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) { state.players[0].cash = ticks(20000); });
  const auto &bytes = controller.game().state().technologies[0].ad_strength;
  // Kind 6 has strength 7: 50 + 7 x 21 = 197 for the buyer; the other floors at 0.
  for (int i = 0; i < 21; ++i)
    EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 6}}));
  EOS_REQUIRE(bytes[0] == 197 && bytes[1] == 0);
  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 6}}));
  EOS_REQUIRE(bytes[0] == 200 && bytes[1] == 0);
  EOS_REQUIRE(controller.game().state().players[0].cash == ticks(20000 - 22 * 700));
  // The smallest kind still moves a capped byte nowhere and a floored byte nowhere.
  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 0}}));
  EOS_REQUIRE(bytes[0] == 200 && bytes[1] == 0);
  // Other activities were not touched.
  EOS_REQUIRE(controller.game().state().technologies[15].ad_strength[0] == 50);
}

void check_refusals() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) { state.players[0].cash = ticks(99); });
  auto before = controller.save().blob;
  const auto offers = eos::game::queries::adOffers(controller.game(), 0);
  EOS_REQUIRE(offers.enabled && !offers.offers[0].affordable);
  EOS_REQUIRE(!controller.process(Command{Advertise{0, 0, 0}}));
  EOS_REQUIRE(controller.save().blob == before);
  edit(controller, [](auto &state) { state.players[0].cash = ticks(5000); });
  before = controller.save().blob;
  EOS_REQUIRE(!controller.process(Command{Advertise{0, 0, 7}}));
  EOS_REQUIRE(!controller.process(Command{Advertise{0, 16, 0}}));
  EOS_REQUIRE(!controller.process(Command{Advertise{2, 0, 0}})); // empty slot
  EOS_REQUIRE(!controller.process(Command{Advertise{4, 0, 0}}));
  EOS_REQUIRE(controller.save().blob == before);

  Controller off;
  EOS_REQUIRE(off.process(Command{makeSetup(false)}));
  edit(off, [](auto &state) { state.players[0].cash = ticks(2000); });
  EOS_REQUIRE(!eos::game::queries::adOffers(off.game(), 0).enabled);
  const auto before_off = off.save().blob;
  EOS_REQUIRE(!off.process(Command{Advertise{0, 0, 0}}));
  EOS_REQUIRE(off.save().blob == before_off);
}

// --- With "Rebalanced": ads at the end of the quarter ---

SetupGame fourPlayers(bool rebalanced) {
  SetupGame setup = makeSetup(true);
  setup.players[2] = {"Cid", PlayerKind::kHuman, {}};
  setup.players[3] = {"Dee", PlayerKind::kHuman, {}};
  setup.rebalanced = rebalanced;
  return setup;
}

using Strengths = std::array<std::array<std::uint8_t, 4>, 2>;

Strengths strengthsOf(const Controller &controller) {
  const auto &technologies = controller.game().state().technologies;
  return {technologies[0].ad_strength, technologies[1].ad_strength};
}

// Every player orders on two activities, in the given order of the players.
constexpr Strengths kBefore{{{198, 3, 100, 50}, {1, 199, 0, 200}}};

void orderAds(Controller &controller, const std::array<std::size_t, 4> &order, bool rebalanced) {
  constexpr std::array<std::size_t, 4> kFirst{6, 0, 0, 0}; // kinds: 7, 1, 1, 1 points
  constexpr std::array<std::size_t, 4> kSecond{0, 6, 2, 4}; // 1, 7, 3, 5 points
  EOS_REQUIRE(controller.process(Command{fourPlayers(rebalanced)}));
  edit(controller, [](auto &state) {
    for (auto &player : state.players)
      player.cash = ticks(5000);
    state.technologies[0].ad_strength = kBefore[0];
    state.technologies[1].ad_strength = kBefore[1];
  });
  for (const auto p : order) {
    EOS_REQUIRE(controller.process(Command{Advertise{p, 0, kFirst[p]}}));
    EOS_REQUIRE(controller.process(Command{Advertise{p, 1, kSecond[p]}}));
  }
}

void check_quarter_end() {
  // 10 points on the first activity, 16 on the second; own less the others'.
  const Strengths after{{{200, 0, 92, 42}, {0, 197, 0, 194}}};
  std::array<std::size_t, 4> order{0, 1, 2, 3};
  int orders = 0;
  do {
    Controller controller;
    orderAds(controller, order, true);
    EOS_REQUIRE(strengthsOf(controller) == kBefore); // nothing moves before Next Quarter
    const auto &technologies = controller.game().state().technologies;
    EOS_REQUIRE((technologies[0].ads_bought == std::array<std::uint16_t, 4>{7, 1, 1, 1}));
    EOS_REQUIRE((technologies[1].ads_bought == std::array<std::uint16_t, 4>{1, 7, 3, 5}));
    EOS_REQUIRE(controller.game().state().players[0].cash == ticks(5000 - 700 - 100));
    const auto offers = eos::game::queries::adOffers(controller.game(), 1);
    EOS_REQUIRE(offers.atQuarterEnd && offers.ordered[0] == 1 && offers.ordered[1] == 7);

    Controller loaded; // the notes are saved
    EOS_REQUIRE(static_cast<bool>(loaded.load(controller.save().blob)));
    EOS_REQUIRE(loaded.save().blob == controller.save().blob);
    EOS_REQUIRE(loaded.game().state().technologies[1].ads_bought == technologies[1].ads_bought);

    EOS_REQUIRE(controller.process(Command{eos::game::NextQuarter{}}));
    EOS_REQUIRE(strengthsOf(controller) == after);
    for (const auto &technology : controller.game().state().technologies)
      EOS_REQUIRE((technology.ads_bought == std::array<std::uint16_t, 4>{}));
    ++orders;
  } while (std::next_permutation(order.begin(), order.end()));
  EOS_REQUIRE(orders == 24);

  // Without the rule an ad works at once, so the order of the players counts.
  Controller forward;
  Controller backward;
  orderAds(forward, {0, 1, 2, 3}, false);
  orderAds(backward, {3, 2, 1, 0}, false);
  EOS_REQUIRE(strengthsOf(forward) != kBefore);
  EOS_REQUIRE(strengthsOf(forward) != strengthsOf(backward));
  EOS_REQUIRE(
      (forward.game().state().technologies[0].ads_bought == std::array<std::uint16_t, 4>{}));
  EOS_REQUIRE(!eos::game::queries::adOffers(forward.game(), 0).atQuarterEnd);
}

// The use percent of a module type whose technologies have strengths of 600 together.
void check_wide_sum() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  std::size_t module = 0;
  std::vector<std::size_t> linked;
  for (std::size_t m = settlement::kFirstCommerce; m <= settlement::kLastCommerce; ++m) {
    linked.clear();
    for (std::size_t t = 0; t < state.technologies.size(); ++t) {
      if (settlement::links(state.technologies[t], m))
        linked.push_back(t);
    }
    if (linked.size() >= 3) {
      module = m;
      break;
    }
  }
  EOS_REQUIRE(module != 0);
  for (const auto t : linked)
    state.technologies[t].ad_strength[0] = 0;
  for (std::size_t i = 0; i < 3; ++i)
    state.technologies[linked[i]].ad_strength[0] = 200;
  state.players[0].module_count[module] = 1;
  const auto entry = module - settlement::kFirstCommerce;
  const auto use = [&](bool wide, std::uint32_t charge) {
    auto copy = state;
    copy.play.rules.wideAdSum = wide;
    copy.players[0].charge[entry] = ticks(charge);
    settlement::SettlementScratch scratch;
    EOS_REQUIRE(
        settlement::SettlementService{}.runStep(
            settlement::SettlementStep::kUsePercent, copy, scratch, copy.random) ==
        eos::model::MoneyError::kNone);
    return static_cast<int>(copy.players[0].use_percent[entry]);
  };
  // 600 % 256 = 88. Where neither result meets a limit they differ by the difference of the levels.
  const int c = static_cast<int>(linked.size());
  bool compared = false;
  for (std::uint32_t charge = 0; charge <= 5000 && !compared; ++charge) {
    const int wide = use(true, charge);
    const int narrow = use(false, charge);
    if (wide < 251 && narrow > 1) {
      EOS_REQUIRE(wide - narrow == 600 / c - 88 / c);
      compared = true;
    }
  }
  EOS_REQUIRE(compared);
}

} // namespace

int main() {
  check_offers_and_purchase();
  check_cap_and_floor();
  check_planned_cap_and_floor();
  check_save_keeps_ad_bytes();
  check_refusals();
  check_quarter_end();
  check_wide_sum();
  std::cout << "q_advertise passed\n";
  return 0;
}
