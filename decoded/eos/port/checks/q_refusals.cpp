// The status text of every refused command through GameSession, and the notes of an accepted
// placement (P13 T8). Commands are built by frontend/Intents.hpp only, so this check does not
// depend on the command types.
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "Require.hpp"

namespace {

using namespace eos::frontend;
namespace app = eos::app;
namespace game = eos::game;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;
using eos::model::Megacredits;
using Op = eos::game::finance::BankOperation;

int cases = 0;

Megacredits ticks(std::uint32_t value) {
  return Megacredits::from_ticks_unchecked(value);
}

void expect(const std::string &got, const std::string &want) {
  if (got != want)
    std::cerr << "got:  \"" << got << "\"\nwant: \"" << want << "\"\n";
  EOS_REQUIRE(got == want);
  ++cases;
}

game::SetupGame makeSetup() {
  game::SetupGame setup;
  setup.mission = 2; // Shuttles, Sponsors and Ads on
  setup.players[0] = {"Ann", game::PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", game::PlayerKind::kComputer, {}};
  setup.players[2] = {"", game::PlayerKind::kEmpty, {}};
  setup.players[3] = {"", game::PlayerKind::kEmpty, {}};
  setup.shuttles = setup.sponsors = setup.ads = true;
  return setup;
}

template <typename Change>
void edit(app::GameSession &session, Change change) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
  change(state);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(session.load(saved.blob).accepted);
}

// A game with 10000.0 cash, no savings and no loans for the human player 0.
app::GameSession start(bool shuttles = true) {
  app::GameSession session;
  auto setup = makeSetup();
  setup.shuttles = shuttles;
  EOS_REQUIRE(session.apply(app::Intent{setup}).accepted);
  edit(session, [](auto &state) {
    state.players[0].cash = ticks(100000);
    state.players[0].savings = ticks(0);
    state.players[0].loans = ticks(0);
  });
  return session;
}

// A refused command: the whole status text, and the state is unchanged.
void refused(app::GameSession &session, const app::Intent &intent, const std::string &want) {
  const auto before = session.save().blob;
  const auto outcome = session.apply(intent);
  EOS_REQUIRE(!outcome.accepted);
  EOS_REQUIRE(session.save().blob == before);
  expect(outcome.reason, want);
}

// An accepted command and its note.
void accepted(app::GameSession &session, const game::Command &command, const std::string &note) {
  const auto outcome = session.apply(app::Intent{command});
  if (!outcome.accepted)
    std::cerr << "refused: " << outcome.reason << "\n";
  EOS_REQUIRE(outcome.accepted);
  expect(outcome.reason, note);
}

const std::string kGeneric = "The game refused this action.";
const std::string kTurn = "It is not your turn.";

void check_bank() {
  auto session = start();
  auto bank = [](std::size_t player, Op op, std::uint32_t amount) {
    return app::Intent{bankCommand(player, op, amount)};
  };
  refused(session, bank(0, Op::kDeposit, 0), "Enter an amount first.");
  refused(session, bank(0, Op::kDeposit, 100001), "The amount is more than your cash on hand.");
  refused(session, bank(0, Op::kWithdraw, 1), "The amount is more than your savings.");
  refused(session, bank(0, Op::kPayLoan, 1), "The amount is more than your loans.");
  refused(
      session, bank(0, Op::kMakeLoan, 0xFFFFFF), "The amount is more than your loan limit allows.");
  refused(session, bank(4, Op::kDeposit, 1), kTurn);
  edit(session, [](auto &state) {
    state.players[0].cash = ticks(10);
    state.players[0].loans = ticks(100);
    state.players[1].cash = ticks(1000);
  });
  refused(session, bank(0, Op::kPayLoan, 50), "The amount is more than your cash on hand.");
  refused(session, bank(1, Op::kDeposit, 1), kTurn); // the computer's turn does not exist
}

// Trades, probe, shuttle load, charge and goal: the turn text and the specific or generic text.
void check_other_actions() {
  auto session = start();
  const auto cash = [](std::size_t p, std::size_t to, std::size_t v) {
    return app::Intent{trade(TradeKind::kCash, p, to, v)};
  };
  refused(session, cash(1, 0, 10), kTurn);
  refused(session, cash(0, 0, 10), kGeneric);
  refused(session, app::Intent{trade(TradeKind::kModule, 1, 0, 0)}, kTurn);
  refused(session, app::Intent{trade(TradeKind::kModule, 0, 1, 39)}, "None ready on shuttles");
  refused(session, app::Intent{trade(TradeKind::kTechnology, 1, 0, 0)}, kTurn);
  refused(session, app::Intent{trade(TradeKind::kTechnology, 0, 0, 0)}, kGeneric);
  refused(session, app::Intent{launchProbe(1, 3, 0)}, kTurn);
  refused(session, app::Intent{launchProbe(0, 99, 0)}, "No such place");
  refused(session, app::Intent{loadShuttle(1, 0, 0)}, kTurn);
  refused(session, app::Intent{loadShuttle(0, 999, 0)}, kGeneric);
  refused(session, app::Intent{setCharge(1, 9, true, 10)}, kTurn);
  refused(session, app::Intent{setCharge(0, 9, true, 0)}, "Enter an amount first.");
  refused(session, app::Intent{setGoal(1, 9, 0)}, kTurn);
  refused(session, app::Intent{setGoal(0, 9, 7)}, kGeneric);
}

// Every other command.
void check_commands() {
  auto session = start();
  refused(session, app::Intent{newStation(0, 3, 0)}, "New stations open in Low Earth orbit");
  refused(
      session,
      app::Intent{shiftStation(0, 99, game::ShiftStation::Direction::kUp)},
      "Couldn't find that station in orbit");
  refused(session, app::Intent{advertise(0, 0, 99)}, kGeneric);
  refused(session, app::Intent{openShuttles(1)}, kTurn);
  refused(session, app::Intent{chooseClass(0, 99, 0)}, "Couldn't find that station in orbit");
  refused(session, app::Intent{deliver(0, 99, 27, false)}, "Couldn't find that station in orbit");
  refused(session, app::Intent{moveStation(0, 99, 2, 0)}, "Couldn't find that station in orbit");
  refused(session, app::Intent{renameStation(0, 0, "")}, "The name is empty");
  refused(
      session, app::Intent{launchCargoliner(0, 99, 2, 0)}, "Couldn't find that station in orbit");

  app::GameSession title;
  refused(title, nextQuarter(), "Next Quarter is not available now.");
  auto setup = makeSetup();
  setup.players[0].kind = game::PlayerKind::kComputer;
  refused(title, app::Intent{setup}, "The game cannot start with these players.");
}

template <typename Check, typename = void>
struct Previews : std::false_type {};
template <typename Check>
struct Previews<
    Check,
    std::void_t<decltype(std::declval<const game::Game &>().checkPlaceModule(
        std::declval<const Check &>()))>> : std::true_type {};

// The builder's tooltip for a placement, game::Game::checkPlaceModule.
std::string preview(const app::GameSession &session, const game::Command &command) {
  return std::visit(
      [&](const auto &value) -> std::string {
        if constexpr (Previews<std::decay_t<decltype(value)>>::value)
          return session.game().checkPlaceModule(value).reason;
        else
          return "not a placement command";
      },
      command);
}

game::Command put(
    std::size_t module,
    std::size_t row,
    std::size_t column,
    UseState use = UseState::kInactive,
    unsigned rotation = 0,
    bool stock = false,
    std::size_t player = 0,
    std::size_t station = 0) {
  return place(player, station, row, column, module, static_cast<Rotation>(rotation), stock, use);
}

void check_placement() {
  auto session = start(false); // Shuttles off: modules are bought on the spot
  auto bad = [&](const game::Command &command, const std::string &status, const std::string &tip) {
    expect(preview(session, command), tip);
    refused(session, app::Intent{command}, status);
  };
  bad(put(0, 4, 4, UseState::kInactive, 0, false, 1), kTurn, "Not your turn");
  bad(put(0, 4, 4, UseState::kInactive, 0, false, 0, 99),
      "Couldn't find that station in orbit",
      "Couldn't find that station in orbit");
  bad(put(99, 4, 4), "This module cannot be placed", "This module cannot be placed");
  bad(put(5, 4, 4), "Technology level not reached", "Technology level not reached");
  bad(put(0, 11, 11), "It does not fit on the grid", "It does not fit on the grid");
  bad(put(0, 4, 4, UseState::kInactive, 0, true),
      "None ready on shuttles",
      "None ready on shuttles");
  accepted(session, put(0, 4, 4), "");
  bad(put(0, 4, 4), "Another module is in the way", "Another module is in the way");
  bad(put(1, 8, 8), "No docking port meets the station", "No docking port meets the station");
  edit(session, [](auto &state) { state.players[0].cash = ticks(0); });
  bad(put(1, 4, 6), "Not enough cash", "Not enough cash");
}

std::string label(const app::GameSession &session, std::size_t station) {
  return "Not changed on " + app::stationLabel(session.game(), station) + ": ";
}

game::Command useOne(std::size_t station, std::size_t cell, UseState use, std::size_t player = 0) {
  return changeUse(player, station, cell, use, UseScope::kModule).at(0);
}

// Use changes, and the notes of accepted placements with a use.
void check_use() {
  auto session = start(false);
  auto bad = [&](std::size_t station, const game::Command &command, const std::string &why) {
    refused(session, app::Intent{command}, label(session, station) + why);
  };
  bad(0, useOne(0, 40, UseState::kResearch, 1), kTurn);
  bad(99, useOne(99, 40, UseState::kResearch), "Couldn't find that station in orbit");
  bad(0, useOne(0, 40, UseState::kResearch), "No module there");

  // Station Power (2) at (3,4) with nothing else: no Command and Logistics.
  accepted(
      session,
      put(2, 3, 4, UseState::kResearch, 3),
      "Placed; Did not activate.. Need to place Command and Logistics modules");
  bad(0,
      useOne(0, 40, UseState::kResearch),
      "Did not activate.. Need to place Command and Logistics modules");
}

// Command at (4,4) and Logistics at (4,6), both Inactive.
app::GameSession core() {
  auto session = start(false);
  accepted(session, put(0, 4, 4), "");
  accepted(session, put(1, 4, 6), "");
  return session;
}

std::string needMore(const std::string &field) {
  return "Did not activate.. You need more " + field + " modules to activate it";
}

// The supply refusals, in the note of a placement and in a use change.
void check_supply() {
  const auto R = UseState::kResearch;
  const auto I = UseState::kInactive;
  {
    auto session = core();
    accepted(session, put(17, 5, 4, R, 1), "Placed; " + needMore("Power"));
    refused(session, app::Intent{useOne(0, 64, R)}, label(session, 0) + needMore("Power"));
    refused(
        session,
        app::Intent{useOne(0, 52, UseState::kCommerce)},
        label(session, 0) + "This module has no such use");
  }
  {
    auto session = core();
    accepted(session, put(2, 4, 3, R, 2), "");
    accepted(session, put(3, 5, 4, R, 1), "");
    accepted(session, put(17, 6, 4, R, 1), "Placed; " + needMore("Galley & Gym"));
    refused(session, app::Intent{useOne(0, 76, R)}, label(session, 0) + needMore("Galley & Gym"));
  }
  {
    auto session = core();
    accepted(session, put(2, 4, 3, R, 2), "");
    accepted(session, put(6, 5, 4, R, 1), "");
    accepted(session, put(17, 3, 4, R, 3), "Placed; " + needMore("Life Support"));
    refused(session, app::Intent{useOne(0, 40, R)}, label(session, 0) + needMore("Life Support"));
  }
  auto session = core();
  accepted(session, put(2, 4, 3, R, 2), "");
  accepted(session, put(4, 5, 4, R, 1), "");
  accepted(session, put(6, 7, 4, R, 1), "");
  accepted(session, put(17, 3, 4, R, 3), "");
  const auto cannot = [&](std::size_t cell, const std::string &field) {
    refused(
        session,
        app::Intent{useOne(0, cell, I)},
        label(session, 0) + "Did not deactivate.. You need " + field + " modules in the station");
  };
  cannot(51, "Power");
  cannot(64, "Life Support");
  cannot(88, "Galley & Gym");
}

} // namespace

int main() {
  check_bank();
  check_other_actions();
  check_commands();
  check_placement();
  check_use();
  check_supply();
  std::cout << "q_refusals: " << cases << " texts compared\n";
  return 0;
}
