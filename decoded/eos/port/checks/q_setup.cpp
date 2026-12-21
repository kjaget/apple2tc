// One-step setup, empty slots and rule flags (P11 T5).
#include <array>
#include <cstddef>

#include "../game/Controller.hpp"
#include "../model/PlayerType.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::PlayerSetup;
using eos::game::RuleFlags;
using eos::game::SetupGame;

SetupGame make(std::array<PlayerKind, 4> kinds, std::size_t mission = 2) {
  SetupGame setup;
  setup.mission = mission;
  const char *names[4] = {"Ann", "Bob", "Cy", "Di"};
  for (std::size_t p = 0; p < 4; ++p) {
    setup.players[p].name = names[p];
    setup.players[p].kind = kinds[p];
  }
  const auto flags = eos::game::missionRuleDefaults(mission);
  setup.shuttles = flags.shuttles;
  setup.sponsors = flags.sponsors;
  setup.ads = flags.ads;
  return setup;
}

void check_start_and_quarters() {
  Controller controller;
  const auto setup =
      make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kComputer, PlayerKind::kEmpty});
  EOS_REQUIRE(controller.process(Command{setup}));
  const auto &game = controller.game();
  EOS_REQUIRE(game.phase() == eos::game::Phase::kPlayerTurn);
  EOS_REQUIRE(eos::model::raw(game.state().players[1].type()) == 0);
  EOS_REQUIRE(eos::model::raw(game.state().players[3].type()) == 0);
  EOS_REQUIRE(eos::model::raw(game.state().players[0].type()) != 0);
  EOS_REQUIRE(game.state().play.shuttles && game.state().play.sponsors && game.state().play.ads);
  for (int i = 0; i < 3; ++i) {
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    EOS_REQUIRE(eos::model::raw(game.state().players[1].type()) == 0);
  }
  // An empty slot takes no turn and is no trade partner.
  LegalAction action;
  action.kind = LegalActionKind::kTradeCash;
  action.player = 1;
  action.subject = 0;
  action.amount_ticks = 1;
  EOS_REQUIRE(!controller.process(Command{action}));
  action.player = 0;
  action.subject = 1;
  EOS_REQUIRE(!controller.process(Command{action}));
}

void check_rejections() {
  Controller controller;
  const auto before = controller.save().blob;
  auto all_off =
      make({PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty});
  EOS_REQUIRE(!controller.process(Command{all_off}));
  auto all_computer = make(
      {PlayerKind::kComputer, PlayerKind::kComputer, PlayerKind::kComputer, PlayerKind::kComputer});
  EOS_REQUIRE(!controller.process(Command{all_computer}));
  auto computer_off =
      make({PlayerKind::kComputer, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty});
  EOS_REQUIRE(!controller.process(Command{computer_off}));
  auto bad_mission =
      make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty}, 7);
  EOS_REQUIRE(!controller.process(Command{bad_mission}));
  auto bad_name =
      make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty});
  bad_name.players[0].name = "";
  EOS_REQUIRE(!controller.process(Command{bad_name}));
  EOS_REQUIRE(controller.game().phase() == eos::game::Phase::kTitle);
  EOS_REQUIRE(controller.save().blob == before);
  // A name on an empty slot is ignored.
  auto named_empty =
      make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty});
  EOS_REQUIRE(controller.process(Command{named_empty}));
}

void check_round_trip() {
  Controller controller;
  auto setup =
      make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kComputer, PlayerKind::kEmpty}, 1);
  setup.shuttles = true;
  setup.sponsors = false;
  setup.ads = true;
  EOS_REQUIRE(controller.process(Command{setup}));
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  const auto saved = controller.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  // Save major 4 (T19a): the ad bytes and station permits are now written; major 5: the
  // station grids use the original footprints.
  EOS_REQUIRE(saved.blob.size() > 6 && saved.blob[4] == 5 && saved.blob[5] == 0);
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(saved.blob)));
  const auto &game = other.game();
  EOS_REQUIRE(game.state().play.shuttles && !game.state().play.sponsors && game.state().play.ads);
  EOS_REQUIRE(game.playerSetups()[0].kind == PlayerKind::kHuman);
  EOS_REQUIRE(game.playerSetups()[1].kind == PlayerKind::kEmpty);
  EOS_REQUIRE(game.playerSetups()[2].kind == PlayerKind::kComputer);
  EOS_REQUIRE(game.playerSetups()[3].kind == PlayerKind::kEmpty);
  EOS_REQUIRE(other.save().blob == saved.blob);
  // Version 2 is rejected.
  auto old = saved.blob;
  old[4] = 2;
  Controller third;
  EOS_REQUIRE(!third.load(old));
}

void check_flag_effects() {
  // Shuttles off: loading a shuttle mission fails.
  for (const bool shuttles : {false, true}) {
    Controller controller;
    auto setup =
        make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty}, 2);
    setup.shuttles = shuttles;
    EOS_REQUIRE(controller.process(Command{setup}));
    LegalAction load;
    load.kind = LegalActionKind::kLoadMission;
    load.player = 0;
    load.subject = 0;
    load.module = 0;
    const bool accepted = controller.process(Command{load});
    if (!shuttles)
      EOS_REQUIRE(!accepted);
  }
  // Sponsors off: the quarter draws fewer random numbers. The quarter end's draw-until-hit
  // loop (turn.md 4.3 step 15) can bring two streams one draw apart back in step, so the
  // generator states are compared after each of several quarters, not after one.
  std::array<Controller, 2> games;
  for (std::size_t i = 0; i < 2; ++i) {
    auto setup =
        make({PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty}, 2);
    setup.sponsors = i == 1;
    EOS_REQUIRE(games[i].process(Command{setup}));
  }
  bool differed = false;
  for (int quarter = 0; quarter < 8 && !differed; ++quarter) {
    EOS_REQUIRE(games[0].process(Command{NextQuarter{}}));
    EOS_REQUIRE(games[1].process(Command{NextQuarter{}}));
    differed = !(games[0].game().state().random.state() ==
                 games[1].game().state().random.state());
  }
  EOS_REQUIRE(differed);
}

void check_defaults() {
  const bool expected[7][3] = {
      {0, 0, 0}, {0, 1, 1}, {1, 1, 1}, {0, 1, 1}, {0, 1, 1}, {0, 1, 1}, {0, 1, 1}};
  for (std::size_t m = 0; m < 7; ++m) {
    const RuleFlags flags = eos::game::missionRuleDefaults(m);
    EOS_REQUIRE(flags.shuttles == expected[m][0]);
    EOS_REQUIRE(flags.sponsors == expected[m][1]);
    EOS_REQUIRE(flags.ads == expected[m][2]);
  }
}

} // namespace

int main() {
  check_start_and_quarters();
  check_rejections();
  check_round_trip();
  check_flag_effects();
  check_defaults();
  return 0;
}
