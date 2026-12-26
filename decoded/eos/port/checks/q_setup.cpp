// One-step setup, empty slots and rule flags (P11 T5).
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include "../game/Controller.hpp"
#include "../game/queries/Standings.hpp"
#include "../game/queries/Texts.hpp"
#include "../model/PlayerType.hpp"
#include "ExpectedRules.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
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
  EOS_REQUIRE(eos::model::raw(game.state().players[1].type) == 0);
  EOS_REQUIRE(eos::model::raw(game.state().players[3].type) == 0);
  EOS_REQUIRE(eos::model::raw(game.state().players[0].type) != 0);
  EOS_REQUIRE(game.state().play.shuttles && game.state().play.sponsors && game.state().play.ads);
  for (int i = 0; i < 3; ++i) {
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    EOS_REQUIRE(eos::model::raw(game.state().players[1].type) == 0);
  }
  // An empty slot takes no turn and is no trade partner.
  eos::game::TradeCash action;
  action.player = 1;
  action.recipient = 0;
  action.amount = eos::model::Megacredits::from_ticks_unchecked(1);
  EOS_REQUIRE(!controller.process(Command{action}));
  action.player = 0;
  action.recipient = 1;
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
    eos::game::LoadShuttle load;
    load.player = 0;
    load.flight = 0;
    load.module = 0;
    const bool accepted = controller.process(Command{load}).allowed;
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

// The "Rebalanced" option changes these values and Mars Rescue's quarters, nothing else.
void check_rebalanced() {
  constexpr int kKeep = 1000;
  struct Expected {
    std::size_t module;
    int price, charge, life, gym, power, need;
  };
  constexpr int K = kKeep;
  constexpr std::array<Expected, 19> kExpected{{
      {5, K, K, K, K, K, 30},      {9, K, K, K, K, 60, K},     {10, 260, 260, K, K, K, 30},
      {11, 220, K, -2, -2, K, K},  {12, 300, K, -3, -3, K, K}, {13, 190, K, K, K, K, K},
      {14, 350, K, -3, -3, K, K},  {15, 380, 180, K, K, K, K}, {16, 360, 330, K, K, K, 30},
      {17, 220, K, K, K, K, K},    {18, K, 110, K, K, K, 30},  {19, 480, 440, -3, -3, -25, 30},
      {20, K, K, K, K, K, 30},     {21, 340, K, K, K, K, K},   {22, 740, K, K, K, K, K},
      {23, 200, 210, K, K, K, 50}, {24, K, K, K, K, K, 60},    {25, 350, 330, -3, -3, K, 50},
      {26, 300, K, K, K, K, K},
  }};
  for (std::size_t mission = 0; mission < 7; ++mission) {
    for (const bool rebalanced : {false, true}) {
      auto setup = make(
          {PlayerKind::kHuman, PlayerKind::kEmpty, PlayerKind::kEmpty, PlayerKind::kEmpty},
          mission);
      setup.rebalanced = rebalanced;
      Controller controller;
      EOS_REQUIRE(controller.process(Command{setup}));
      const auto &state = controller.game().state();
      const auto record = eos::state::game_state_from_record(mission);
      EOS_REQUIRE(state.play.rebalanced == rebalanced);
      requireRules(state.play.rules, rebalanced);
      Controller loaded;
      EOS_REQUIRE(static_cast<bool>(loaded.load(controller.save().blob)));
      requireRules(loaded.game().state().play.rules, rebalanced);
      EOS_REQUIRE(
          state.mission.quarter_limit ==
          (rebalanced && mission == 3 ? 16 : record.mission.quarter_limit));
      for (std::size_t m = 0; m < state.module_definitions.size(); ++m) {
        Expected want{m, K, K, K, K, K, K};
        for (const auto &row : kExpected)
          if (rebalanced && row.module == m)
            want = row;
        const auto &got = state.module_definitions[m];
        const auto &was = record.module_definitions[m];
        const auto or_record = [](int value, int fallback) {
          return value == kKeep ? fallback : value;
        };
        const auto ticks = [](eos::model::Megacredits money) {
          return static_cast<int>(money.ticks());
        };
        // The initial settlement may already raise a price once, by 10-20 % (step 13); with
        // "Rebalanced" it may instead lower it, by 10000 / (11000 to 11999), from the value
        // at New Game.
        const int price = or_record(want.price, ticks(was.purchase_price));
        const int now = ticks(got.purchase_price);
        EOS_REQUIRE(ticks(got.first_purchase_price) == price);
        const bool fell =
            rebalanced && now >= price * 10000 / 11999 && now <= price * 10000 / 11000;
        EOS_REQUIRE(now == price || (now >= price * 11 / 10 && now < price * 12 / 10) || fell);
        EOS_REQUIRE(ticks(got.base_charge) == or_record(want.charge, ticks(was.base_charge)));
        EOS_REQUIRE(got.life == or_record(want.life, was.life));
        EOS_REQUIRE(got.galley_gym == or_record(want.gym, was.galley_gym));
        EOS_REQUIRE(got.power == or_record(want.power, was.power));
        EOS_REQUIRE(got.prerequisite_technology == was.prerequisite_technology);
        EOS_REQUIRE(got.prerequisite_letter == (want.need == K ? was.prerequisite_letter : 'A'));
        EOS_REQUIRE(got.prerequisite_number == or_record(want.need, was.prerequisite_number));
      }
    }
  }

  // The briefing names the mission's real end; only Mars Rescue's moves.
  namespace q = eos::game::queries;
  for (std::size_t mission = 0; mission < 7; ++mission) {
    const auto plain = q::missionBriefing(mission);
    const auto changed = q::missionBriefing(mission, true);
    EOS_REQUIRE((plain == changed) == (mission != 3));
  }
  EOS_REQUIRE(q::missionBriefing(3)[1].find("by Fall 1999.") != std::string::npos);
  EOS_REQUIRE(q::missionBriefing(3, true)[1].find("by Spring 2000.") != std::string::npos);
}

// The difficulty (P15 T8): the money of people and computers in quarter 1 and the time limit, for
// each mission with "Rebalanced" and Shuttles on and off, also after a load and after Restart
// mission; Mars Rescue's briefing names the end.
void check_difficulty() {
  namespace q = eos::game::queries;
  using eos::game::MissionDifficulty;
  constexpr std::size_t kMarsRescue = 3;
  struct Want {
    MissionDifficulty difficulty;
    std::uint32_t money, marsMoney; // of a person, ticks; 0: the mission's
    int plain, rebalanced, shuttles; // quarters of Mars Rescue
    const char *plainEnd, *rebalancedEnd, *shuttlesEnd;
  };
  constexpr Want kWant[] = {
      {MissionDifficulty::kEasy, 4000, 20000, 18, 18, 36, "Fall 2000", "Fall 2000", "Spring 2005"},
      {MissionDifficulty::kNormal, 0, 0, 14, 16, 32, "Fall 1999", "Spring 2000", "Spring 2004"},
      {MissionDifficulty::kHard, 1500, 10000, 14, 14, 28, "Fall 1999", "Fall 1999", "Spring 2003"}};
  EOS_REQUIRE(SetupGame{}.difficulty == MissionDifficulty::kNormal);
  for (std::size_t mission = 0; mission < 7; ++mission) {
    const auto record = eos::state::game_state_from_record(mission);
    const auto missionMoney = record.players[0].cash.ticks();
    EOS_REQUIRE(missionMoney == (mission == kMarsRescue ? 10000U : 2000U));
    for (const auto &want : kWant) {
      for (const bool rebalanced : {false, true}) {
        for (const bool shuttles : {false, true}) {
          auto setup = make(
              {PlayerKind::kHuman, PlayerKind::kComputer, PlayerKind::kHuman, PlayerKind::kEmpty},
              mission);
          setup.rebalanced = rebalanced;
          setup.shuttles = shuttles;
          setup.difficulty = want.difficulty;
          const auto person = mission == kMarsRescue ? want.marsMoney : want.money;
          const int limit = mission != kMarsRescue ? record.mission.quarter_limit
              : !rebalanced                        ? want.plain
              : shuttles                           ? want.shuttles
                                                   : want.rebalanced;
          const auto holds = [&](const Controller &controller) {
            const auto &state = controller.game().state();
            EOS_REQUIRE(state.quarter == 1);
            EOS_REQUIRE(state.play.difficulty == want.difficulty);
            EOS_REQUIRE(state.players[0].cash.ticks() == (person != 0 ? person : missionMoney));
            EOS_REQUIRE(state.players[2].cash.ticks() == state.players[0].cash.ticks());
            EOS_REQUIRE(state.players[1].cash.ticks() == missionMoney);
            EOS_REQUIRE(state.mission.quarter_limit == limit);
            // What New Game says of it before it starts.
            const auto facts = q::missionFacts(mission, want.difficulty, rebalanced, shuttles);
            const auto goal = q::missionGoal(controller.game());
            EOS_REQUIRE(facts.name == goal.name && facts.quarters == limit);
            EOS_REQUIRE(
                facts.end.has_value() == goal.endDate.has_value() &&
                (!facts.end || facts.end->quarter == goal.endDate->quarter));
            EOS_REQUIRE(facts.techGoal == goal.techGoal && facts.missionGoal == goal.missionGoal);
            EOS_REQUIRE(
                facts.people == state.players[0].cash && facts.computers == state.players[1].cash);
          };
          Controller controller;
          EOS_REQUIRE(controller.process(Command{setup}));
          holds(controller);
          Controller loaded;
          EOS_REQUIRE(static_cast<bool>(loaded.load(controller.save().blob)));
          holds(loaded);
          EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
          EOS_REQUIRE(controller.restart());
          holds(controller);
          if (mission == kMarsRescue) {
            const std::string end = !rebalanced ? want.plainEnd
                : shuttles                      ? want.shuttlesEnd
                                                : want.rebalancedEnd;
            const auto briefing =
                q::missionBriefing(mission, rebalanced, want.difficulty, shuttles);
            EOS_REQUIRE(briefing[1].find("by " + end + ".") != std::string::npos);
          }
        }
      }
    }
  }
}

} // namespace

int main() {
  check_difficulty();
  check_rebalanced();
  check_start_and_quarters();
  check_rejections();
  check_round_trip();
  check_flag_effects();
  check_defaults();
  return 0;
}
