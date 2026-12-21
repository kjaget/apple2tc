// Advertise command and the adOffers query (P11 T19; activities.md R10).
#include <array>
#include <cstddef>
#include <iostream>

#include "../game/Controller.hpp"
#include "../game/queries/Advertising.hpp"
#include "Require.hpp"

namespace {

using eos::game::Advertise;
using eos::game::Command;
using eos::game::Controller;
using eos::game::PlayerKind;
using eos::game::SetupGame;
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

  const auto start = game.state().technologies[0].level_number_opaque;
  std::cout << "start ad bytes of activity 0: " << int(start[0]) << ' ' << int(start[1]) << ' '
            << int(start[2]) << ' ' << int(start[3]) << '\n';
  EOS_REQUIRE(start[0] == 50 && start[1] == 50);

  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 4}}));
  const auto &bytes = game.state().technologies[0].level_number_opaque;
  EOS_REQUIRE(game.state().players[0].cash == ticks(1500));
  EOS_REQUIRE(bytes[0] == 55 && bytes[1] == 45);
  EOS_REQUIRE(bytes[2] == 45 && bytes[3] == 45);
  // Nothing else changed: another activity keeps its bytes.
  EOS_REQUIRE(game.state().technologies[1].level_number_opaque == start);
  EOS_REQUIRE(game.state().quarter == 1);
}

// The ad bytes are saved (major 4): the cap and floor are reached from a state
// with player 0 at 198 and player 1 at 3, and the byte survives a save.
void check_planned_cap_and_floor() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) {
    state.players[0].cash = ticks(5000);
    state.technologies[0].level_number_opaque = {198, 3, 50, 50};
  });
  const auto &bytes = controller.game().state().technologies[0].level_number_opaque;
  EOS_REQUIRE(bytes[0] == 198 && bytes[1] == 3);
  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 6}}));
  EOS_REQUIRE(bytes[0] == 200 && bytes[1] == 0);
}

void check_save_keeps_ad_bytes() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) { state.players[0].cash = ticks(2000); });
  EOS_REQUIRE(controller.process(Command{Advertise{0, 0, 4}}));
  const auto expected = controller.game().state().technologies[0].level_number_opaque;
  EOS_REQUIRE(expected[0] == 55 && expected[1] == 45);
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(controller.save().blob)));
  EOS_REQUIRE(other.game().state().technologies[0].level_number_opaque == expected);
  EOS_REQUIRE(other.game().state().technologies[1].level_number_opaque[0] == 50);
}

void check_cap_and_floor() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(true)}));
  edit(controller, [](auto &state) { state.players[0].cash = ticks(20000); });
  const auto &bytes = controller.game().state().technologies[0].level_number_opaque;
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
  EOS_REQUIRE(controller.game().state().technologies[15].level_number_opaque[0] == 50);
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

} // namespace

int main() {
  check_offers_and_purchase();
  check_cap_and_floor();
  check_planned_cap_and_floor();
  check_save_keeps_ad_bytes();
  check_refusals();
  std::cout << "q_advertise passed\n";
  return 0;
}
