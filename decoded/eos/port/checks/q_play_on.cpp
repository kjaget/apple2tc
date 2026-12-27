// Playing on after the mission has ended (Game::playOn): the result comes once, every later
// quarter ends as any other, and the computers go on as in a mission without a time limit. The
// original goes on in the same way when "Leave WhoWin" is chosen.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../game/Controller.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/QuarterEnd.hpp"
#include "../game/queries/Standings.hpp"
#include "../game/queries/TopBar.hpp"
#include "Parallel.hpp"
#include "Require.hpp"

namespace {

using namespace eos::game;
using eos::state::GameState;
namespace q = eos::game::queries;

constexpr std::size_t kMissions = 7;
constexpr std::size_t kSearchLife = 6;
constexpr unsigned kLater = 10; // quarters played after the end

Controller start(std::size_t mission, bool rebalanced, bool shuttles, unsigned turn) {
  SetupGame setup;
  setup.mission = mission;
  setup.seed = static_cast<std::uint16_t>(100 + mission);
  const auto flags = missionRuleDefaults(mission);
  setup.shuttles = shuttles;
  setup.sponsors = flags.sponsors;
  setup.ads = flags.ads;
  setup.ownTechnologySpread = rebalanced;
  setup.rebalanced = rebalanced;
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  for (std::size_t p = 1; p < 4; ++p)
    setup.players[p] = {
        "Bob", PlayerKind::kComputer, {}, static_cast<ComputerLevel>((turn + p) % 5)};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  return controller;
}

GameState copyOf(const Controller &controller) {
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  return state;
}

void put(Controller &controller, const GameState &state) {
  EOS_REQUIRE(static_cast<bool>(controller.load(eos::state::save(state).blob)));
}

// The next quarter ends the mission: the time is up, or player 1 has the points of the goal.
void playToEnd(Controller &controller, unsigned quarters) {
  const auto limit = controller.game().state().mission.quarter_limit;
  while (limit != 0 ? !q::quarterEnd(controller.game(), 0).last
                    : controller.game().state().quarter < quarters &&
                 controller.game().phase() == Phase::kPlayerTurn)
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  if (controller.game().phase() == Phase::kMissionEnd)
    return; // a computer has reached the goal
  if (limit == 0) {
    auto state = copyOf(controller);
    state.players[1].mission_points = state.mission.goal_b;
    put(controller, state);
  }
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
}

unsigned failedTurns(const GameState &state) {
  unsigned failed = 0;
  for (const auto &memory : state.play.experts)
    failed += memory.failed_turns;
  return failed;
}

// The Tech points of the pages are those of the score.
void checkTechPoints(const Game &game, std::size_t mission) {
  constexpr std::uint32_t kEach[kMissions] = {20, 5, 20, 5, 5, 2, 0};
  for (std::size_t p = 0; p < 4; ++p) {
    std::uint32_t sum = 0;
    for (const auto &activity : q::activities(game, p)) {
      sum += activity.points;
      EOS_REQUIRE(activity.pointsPerLetter != 0);
      EOS_REQUIRE(mission == kSearchLife || activity.pointsPerLetter == kEach[mission]);
    }
    EOS_REQUIRE(sum == game.state().players[p].tech_points);
  }
}

void checkMission(
    std::size_t mission,
    bool rebalanced,
    bool shuttles,
    unsigned turn,
    std::atomic<unsigned> &quarters) {
  Controller controller = start(mission, rebalanced, shuttles, turn);
  EOS_REQUIRE(!controller.playOn() && !eos::state::playedOn(controller.game().state()));
  playToEnd(controller, 12);
  const Game &game = controller.game();
  EOS_REQUIRE(game.phase() == Phase::kMissionEnd && !eos::state::playedOn(game.state()));
  EOS_REQUIRE(q::topBar(game, 0).quarterLimit == game.state().mission.quarter_limit);
  checkTechPoints(game, mission);
  const auto bits = game.winnerBits();
  const Command deposit{Bank{
      0,
      finance::BankOperation::kDeposit,
      eos::model::Megacredits::from_ticks_unchecked(game.state().players[0].cash.ticks() / 2)}};
  if (game.state().players[0].cash.ticks() > 1)
    EOS_REQUIRE(!controller.process(deposit));
  EOS_REQUIRE(!controller.process(Command{NextQuarter{}}));

  // A finished game that was saved can be played on as well.
  Controller loaded;
  EOS_REQUIRE(static_cast<bool>(loaded.load(controller.save().blob)));
  EOS_REQUIRE(loaded.game().phase() == Phase::kMissionEnd && loaded.playOn());

  const auto before = copyOf(controller);
  EOS_REQUIRE(controller.playOn() && !controller.playOn());
  EOS_REQUIRE(game.phase() == Phase::kPlayerTurn && eos::state::playedOn(game.state()));
  EOS_REQUIRE(game.winnerBits() == bits && game.state().quarter == before.quarter);
  EOS_REQUIRE(loaded.save().blob == controller.save().blob);
  if (game.state().players[0].cash.ticks() > 1) {
    EOS_REQUIRE(controller.process(deposit));
    EOS_REQUIRE(loaded.process(deposit));
  }

  const auto failed = failedTurns(before);
  bool sold = false; // a computer above Novice has commerce again
  for (unsigned i = 0; i < kLater; ++i, ++quarters) {
    EOS_REQUIRE(!q::quarterEnd(game, 0).last && q::topBar(game, 0).quarterLimit == 0);
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    EOS_REQUIRE(game.phase() == Phase::kPlayerTurn && eos::state::playedOn(game.state()));
    checkTechPoints(game, mission);
    // Saved and loaded in between, it is the same game.
    if (i % 2 == 0)
      EOS_REQUIRE(static_cast<bool>(loaded.load(loaded.save().blob)));
    EOS_REQUIRE(loaded.game().phase() == Phase::kPlayerTurn);
    EOS_REQUIRE(loaded.process(Command{NextQuarter{}}));
    for (std::size_t p = 1; p < 4; ++p) {
      if (game.state().play.levels[p] == 0)
        continue;
      for (std::size_t c = 0; c < 18; ++c) {
        const auto &player = game.state().players[p];
        sold = sold ||
            player.module_count[eos::model::Player::kFirstCommerceType + c] >
                player.research_count[c];
      }
    }
  }
  EOS_REQUIRE(loaded.save().blob == controller.save().blob);
  EOS_REQUIRE(sold && failedTurns(game.state()) == failed);
  for (std::size_t p = 0; p < 4; ++p) {
    EOS_REQUIRE(game.state().players[p].tech_points >= before.players[p].tech_points);
    EOS_REQUIRE(game.state().players[p].mission_points >= before.players[p].mission_points);
  }
}

// Without a time limit the winners tell that the end has been shown. They stay when nobody has
// the points any more, and somebody else who reaches the goal does not end the mission again.
void checkWinnersStay() {
  Controller controller = start(1, true, false, 0);
  playToEnd(controller, 2);
  const auto bits = controller.game().winnerBits();
  EOS_REQUIRE(bits != 0 && controller.playOn());
  auto state = copyOf(controller);
  for (auto &player : state.players)
    player.mission_points = 0;
  put(controller, state);
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(controller.game().phase() == Phase::kPlayerTurn);
  EOS_REQUIRE(controller.game().winnerBits() == bits);
  state = copyOf(controller);
  state.players[0].mission_points = 60000;
  put(controller, state);
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(controller.game().phase() == Phase::kPlayerTurn);
  EOS_REQUIRE(controller.game().winnerBits() == 3);
}

// Restart goes back to the start of the mission, which then ends again.
void checkRestart() {
  Controller controller = start(0, true, false, 0);
  playToEnd(controller, 0);
  EOS_REQUIRE(controller.playOn() && controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(controller.restart() && controller.game().state().quarter == 1);
  EOS_REQUIRE(!eos::state::playedOn(controller.game().state()));
  playToEnd(controller, 0);
  EOS_REQUIRE(controller.game().phase() == Phase::kMissionEnd);
}

} // namespace

int main() {
  // Every mission with each of the rules, the computers at three of the levels in turn.
  constexpr unsigned kRules = 4, kTurns = 2;
  std::atomic<unsigned> quarters{0};
  eos::checks::inParallel(kMissions * kRules * kTurns, [&](unsigned i) {
    const unsigned rules = i / kMissions % kRules;
    checkMission(
        i % kMissions, (rules & 1U) != 0, (rules & 2U) != 0, i / kMissions / kRules * 3, quarters);
  });
  checkWinnersStay();
  checkRestart();
  std::cout << "q_play_on: " << quarters << " quarters after the end\n";
  return 0;
}
