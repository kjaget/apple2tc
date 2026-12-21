// ShiftStation command and canShift (P11 T19; construction.md R9).
#include <array>
#include <cstddef>
#include <iostream>

#include "../game/Controller.hpp"
#include "../game/queries/NewStation.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::NewGame;
using eos::game::PlayerKind;
using eos::game::PlayerSetup;
using eos::game::ShiftStation;
using Direction = ShiftStation::Direction;

constexpr std::array<Direction, 4> kDirections{
    Direction::kUp,
    Direction::kDown,
    Direction::kLeft,
    Direction::kRight};

Direction opposite(Direction direction) {
  switch (direction) {
  case Direction::kUp:
    return Direction::kDown;
  case Direction::kDown:
    return Direction::kUp;
  case Direction::kLeft:
    return Direction::kRight;
  case Direction::kRight:
    return Direction::kLeft;
  }
  return direction;
}

LegalAction place(std::size_t module, std::size_t row, std::size_t column, unsigned rotation) {
  LegalAction action;
  action.kind = LegalActionKind::kPlaceModule;
  action.player = 0;
  action.subject = 0;
  action.module = module;
  action.row = row;
  action.column = column;
  action.rotation = static_cast<eos::game::construction::Rotation>(rotation);
  return action;
}

// The placements of checks/flows/02-use.pkeys (mission 2, seed 0).
Controller flowGame() {
  NewGame request;
  request.mission = 2;
  request.rng_seed = 0;
  request.players = {
      PlayerSetup{"A", PlayerKind::kHuman},
      PlayerSetup{"B", PlayerKind::kComputer},
      PlayerSetup{"C", PlayerKind::kHuman},
      PlayerSetup{"D", PlayerKind::kComputer}};
  Controller controller;
  EOS_REQUIRE(controller.newGame(request));
  EOS_REQUIRE(controller.process(Command{place(0, 4, 4, 0)}));
  EOS_REQUIRE(controller.process(Command{place(1, 4, 6, 0)}));
  EOS_REQUIRE(controller.process(Command{place(2, 3, 4, 3)}));
  return controller;
}

// Gives every station of `state` the grids of the same station of `from`, so that two
// saves compare equal when nothing but the grids differs.
void restoreGrids(eos::state::GameState &state, const eos::state::GameState &from) {
  EOS_REQUIRE(state.stations.size() == from.stations.size());
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    state.stations[i].module_cells = from.stations[i].module_cells;
    state.stations[i].state_cells = from.stations[i].state_cells;
  }
}

bool shift(Controller &controller, Direction direction) {
  return controller.process(Command{ShiftStation{0, 0, direction}});
}

void check_shift_right() {
  auto controller = flowGame();
  const auto &game = controller.game();
  const auto before = game.state().stations[0];
  const auto saved = controller.save().blob;
  EOS_REQUIRE(eos::game::queries::canShift(game, 0, Direction::kRight));
  EOS_REQUIRE(shift(controller, Direction::kRight));
  const auto &after = game.state().stations[0];
  std::size_t anchors = 0;
  std::size_t pointers = 0;
  for (std::size_t row = 0; row < 12; ++row) {
    EOS_REQUIRE(after.module_cells[row * 12] == 0x64);
    for (std::size_t column = 0; column < 11; ++column) {
      const auto from = row * 12 + column;
      const auto to = from + 1;
      const auto old = before.module_cells[from];
      EOS_REQUIRE(after.state_cells[to] == before.state_cells[from]);
      if (old < 40) {
        ++anchors;
        EOS_REQUIRE(after.module_cells[to] == old);
      } else if (old > 0x64) {
        ++pointers;
        EOS_REQUIRE(after.module_cells[to] == old + 1);
        // The pointer names an anchor cell that holds a module id.
        EOS_REQUIRE(after.module_cells[after.module_cells[to] - 0x6E] < 40);
      } else {
        EOS_REQUIRE(after.module_cells[to] == 0x64);
      }
    }
  }
  EOS_REQUIRE(anchors == 3 && pointers > 0);
  // Nothing outside the two cell arrays changed, in this station or the others.
  EOS_REQUIRE(game.state().stations.size() == 4);
  eos::state::GameState original;
  eos::state::GameState restored;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(original, saved)));
  EOS_REQUIRE(static_cast<bool>(eos::state::load(restored, controller.save().blob)));
  restoreGrids(restored, original);
  EOS_REQUIRE(eos::state::save(restored).blob == eos::state::save(original).blob);
  EOS_REQUIRE(controller.save().blob != saved);

  // The shifted station is still a station: its grid loads and a use change works.
  LegalAction use;
  use.kind = LegalActionKind::kChangeModuleUse;
  use.player = 0;
  use.subject = 0;
  use.target = 41; // the support anchored at (3, 4) is now at (3, 5)
  use.use = eos::game::construction::UseState::kResearch; // Support (state 0)
  EOS_REQUIRE(controller.process(Command{use}));

  // Save and load keep the shifted bytes.
  const auto blob = controller.save().blob;
  Controller other;
  EOS_REQUIRE(static_cast<bool>(other.load(blob)));
  EOS_REQUIRE(other.save().blob == blob);
}

void check_directions() {
  const auto base = flowGame();
  std::size_t refused = 0;
  for (const auto direction : kDirections) {
    auto copy = base;
    const auto before = copy.save().blob;
    const bool can = eos::game::queries::canShift(copy.game(), 0, direction);
    const bool done = shift(copy, direction);
    EOS_REQUIRE(can == done);
    if (!done) {
      ++refused;
      EOS_REQUIRE(copy.save().blob == before);
    } else {
      // There and back restores the checkpoint bytes.
      EOS_REQUIRE(eos::game::queries::canShift(copy.game(), 0, opposite(direction)));
      EOS_REQUIRE(shift(copy, opposite(direction)));
      EOS_REQUIRE(copy.save().blob == before);
    }
  }
  EOS_REQUIRE(refused == 0); // no module is on an edge
  // The support reaches up to row 2 (rotation 3 runs up from its anchor at (3, 4)): two
  // shifts Up put it on row 0, which blocks Up.
  auto top = base;
  EOS_REQUIRE(shift(top, Direction::kUp) && shift(top, Direction::kUp));
  EOS_REQUIRE(!eos::game::queries::canShift(top.game(), 0, Direction::kUp));
  const auto atTop = top.save().blob;
  EOS_REQUIRE(!shift(top, Direction::kUp));
  EOS_REQUIRE(top.save().blob == atTop);
  // Left then right from the shifted position.
  auto copy = base;
  EOS_REQUIRE(shift(copy, Direction::kRight));
  const auto shifted = copy.save().blob;
  EOS_REQUIRE(shift(copy, Direction::kLeft));
  EOS_REQUIRE(shift(copy, Direction::kRight));
  EOS_REQUIRE(copy.save().blob == shifted);

  // Wrong owner, bad index and a computer turn are refused.
  auto other = base;
  const auto before = other.save().blob;
  EOS_REQUIRE(!other.process(Command{ShiftStation{0, 1, Direction::kRight}}));
  EOS_REQUIRE(!other.process(Command{ShiftStation{2, 0, Direction::kRight}}));
  EOS_REQUIRE(!other.process(Command{ShiftStation{1, 1, Direction::kRight}}));
  EOS_REQUIRE(!other.process(Command{ShiftStation{0, 99, Direction::kRight}}));
  EOS_REQUIRE(!eos::game::queries::canShift(other.game(), 99, Direction::kRight));
  EOS_REQUIRE(other.save().blob == before);
}

void check_settlement_unchanged() {
  auto plain = flowGame();
  auto moved = flowGame();
  EOS_REQUIRE(shift(moved, Direction::kRight));
  for (int i = 0; i < 3; ++i) {
    EOS_REQUIRE(plain.process(Command{eos::game::NextQuarter{}}));
    EOS_REQUIRE(moved.process(Command{eos::game::NextQuarter{}}));
  }
  eos::state::GameState a;
  eos::state::GameState b;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(a, plain.save().blob)));
  EOS_REQUIRE(static_cast<bool>(eos::state::load(b, moved.save().blob)));
  EOS_REQUIRE(a.stations.size() == b.stations.size());
  EOS_REQUIRE(a.stations[0].module_cells != b.stations[0].module_cells); // only the cells differ
  for (std::size_t i = 0; i < a.stations.size(); ++i)
    EOS_REQUIRE(a.stations[i].id == b.stations[i].id);
  restoreGrids(b, a);
  EOS_REQUIRE(a.quarter == b.quarter && a.score == b.score);
  EOS_REQUIRE(eos::state::save(a).blob == eos::state::save(b).blob);
}

} // namespace

int main() {
  check_shift_right();
  check_directions();
  check_settlement_unchanged();
  std::cout << "q_shift_station passed\n";
  return 0;
}
