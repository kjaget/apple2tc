// The limits of money and technology levels: debts and savings stop at Megacredits::max(),
// a level at letter 255 progress 99, and the text of a letter past 'Z'.
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../app/GameSession.hpp"
#include "../frontend/Format.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/screens/Parts.hpp"
#include "../game/queries/Finance.hpp"
#include "../game/queries/Standings.hpp"
#include "../state/State.hpp"
#include "Require.hpp"

namespace {

namespace app = eos::app;
namespace fe = eos::frontend;
namespace q = eos::game::queries;
using eos::model::Megacredits;
using eos::model::Player;

eos::state::GameState start(app::GameSession &session, bool rebalanced = true) {
  fe::UiState ui;
  fe::openNewGame(ui);
  ui.setup.seed = 0;
  ui.setup.rebalanced = rebalanced;
  fe::setMission(ui, 0);
  EOS_REQUIRE(session.apply(fe::setupGameOf(ui.setup)).accepted);
  const auto saved = session.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, saved.blob)));
  return state;
}

void load(app::GameSession &session, const eos::state::GameState &state) {
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(session.load(saved.blob).accepted);
}

// Player 0 owes and saves the most there can be, and pays upkeep with no cash, so the
// shortfall is added to the debt as well.
void checkMoney() {
  app::GameSession session;
  auto state = start(session);
  auto &player = state.players[0];
  player.cash = Megacredits{};
  player.savings = Megacredits::max();
  player.loans = Megacredits::max();
  // A type that costs money and earns none.
  std::size_t type = Player::kFirstCommerceType;
  do
    --type;
  while (type > 0 && state.module_definitions[type].operating_cost.ticks() == 0);
  EOS_REQUIRE(state.module_definitions[type].operating_cost.ticks() > 0);
  player.module_count[type] = 10;
  const auto first = state.quarter;
  load(session, state);

  for (unsigned i = 0; i < 4; ++i) {
    EOS_REQUIRE(session.apply(fe::nextQuarter()).accepted);
    const auto &game = session.game();
    const auto &after = game.state().players[0];
    EOS_REQUIRE(game.state().quarter == first + i + 1);
    EOS_REQUIRE(after.loans == Megacredits::max());
    EOS_REQUIRE(after.savings == Megacredits::max());
    const auto bank = q::bank(game, 0);
    EOS_REQUIRE(bank.loanInterestNext && bank.loanInterestNext->ticks() == 0);
    EOS_REQUIRE(bank.savingsInterestNext && bank.savingsInterestNext->ticks() == 0);
    EOS_REQUIRE(bank.loanRoom.ticks() == 0);
    for (const auto &row : q::incomeStatement(game, 0))
      EOS_REQUIRE(row.value);
    EOS_REQUIRE(!q::standings(game).empty());
  }
}

// One quarter with Breakthroughs in every module type, from the given level of player 0:
// so many modules research each type that every technology gains more than a letter.
// Without "Rebalanced": its scale of levels ends at Z 99.
void checkLevel(unsigned letter, unsigned progress) {
  app::GameSession session;
  auto state = start(session, false);
  auto &player = state.players[0];
  player.research_count.fill(100);
  player.research_goal.fill(2);
  for (std::size_t c = 0; c < Player::kCommerceTypes; ++c)
    player.module_count[Player::kFirstCommerceType + c] = 100;
  for (auto &technology : state.technologies) {
    technology.level_letter[0] = static_cast<std::uint8_t>(letter);
    technology.level_progress[0] = static_cast<std::uint8_t>(progress);
  }
  load(session, state);
  EOS_REQUIRE(session.apply(fe::nextQuarter()).accepted);
  for (const auto &technology : session.game().state().technologies) {
    EOS_REQUIRE(technology.level_letter[0] == 0xFF);
    EOS_REQUIRE(technology.level_progress[0] == 99);
  }
}

void checkText() {
  EOS_REQUIRE(fe::levelText('A', 7) == "A 07");
  EOS_REQUIRE(fe::levelText('Z', 99) == "Z 99");
  EOS_REQUIRE(fe::levelText('[', 45) == "Z+1 45");
  EOS_REQUIRE(fe::levelText(static_cast<char>(0xFF), 99) == "Z+165 99");
  EOS_REQUIRE(fe::levelLight(static_cast<char>(0xFF)) == fe::levelLight('D'));
}

} // namespace

int main() {
  checkMoney();
  checkLevel(255, 99);
  checkLevel(254, 99);
  checkText();
  std::cout << "ui_limits passed\n";
  return 0;
}
