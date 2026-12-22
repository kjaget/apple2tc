// The winner of a game with 1-4 human players (turn.md 4.5): whoever leads is the only
// winner, and with nobody holding a point there is none.
#include <cstddef>
#include <iostream>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../game/queries/Standings.hpp"
#include "../state/State.hpp"
#include "Require.hpp"

namespace {

namespace app = eos::app;
namespace fe = eos::frontend;
namespace game = eos::game;
namespace q = eos::game::queries;

void start(app::GameSession &session, std::size_t mission, std::size_t players) {
  fe::UiState ui;
  fe::openNewGame(ui);
  ui.setup.seed = 0;
  fe::setMission(ui, mission);
  for (std::size_t p = 1; p < 4; ++p)
    fe::setSlotType(
        ui.setup, p, p < players ? eos::game::PlayerKind::kHuman : eos::game::PlayerKind::kEmpty);
  EOS_REQUIRE(session.apply(fe::setupGameOf(ui.setup)).accepted);
}

eos::state::GameState savedState(const app::GameSession &session) {
  const auto saved = session.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, saved.blob)));
  return state;
}

// Saves `state`, loads it into the session and runs the quarter.
void runQuarter(app::GameSession &session, const eos::state::GameState &state) {
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(session.load(saved.blob).accepted);
  EOS_REQUIRE(session.apply(fe::nextQuarter()).accepted);
}

void checkLeader(std::size_t players, std::size_t leader) {
  app::GameSession session;
  start(session, 1, players);
  auto state = savedState(session);
  state.players[leader].set_tech_points(60000);
  state.players[leader].set_mission_points(60000);
  runQuarter(session, state);

  EOS_REQUIRE(session.game().phase() == game::Phase::kMissionEnd);
  EOS_REQUIRE(session.game().winnerBits() == 3U << (2 * leader));
  std::size_t winners = 0;
  for (const auto &row : q::standings(session.game())) {
    if (!row.winner)
      continue;
    EOS_REQUIRE(row.player == leader);
    ++winners;
  }
  EOS_REQUIRE(winners == 1);
}

// Mission 0 has both goals at 0: every slot passes them, so only the lack of points rules
// a winner out.
void checkNoPoints(std::size_t players) {
  app::GameSession session;
  start(session, 0, players);
  const auto &goals = session.game().state().mission;
  EOS_REQUIRE(goals.goal_a() == 0 && goals.goal_b() == 0);
  runQuarter(session, savedState(session));

  for (const auto &row : q::standings(session.game()))
    EOS_REQUIRE(row.total == 0 && !row.winner);
  EOS_REQUIRE(session.game().winnerBits() == 0);
}

} // namespace

int main() {
  std::size_t cases = 0;
  for (std::size_t players = 1; players <= 4; ++players) {
    for (std::size_t leader = 0; leader < players; ++leader, ++cases)
      checkLeader(players, leader);
    checkNoPoints(players);
  }
  std::cout << "q_winner: " << cases << " leader cases\n";
  return 0;
}
