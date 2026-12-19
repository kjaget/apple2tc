#include "../game/Game.hpp"

#include <array>
#include <cstdlib>
#include <iostream>

namespace {

using eos::game::Game;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::NewGame;
using eos::game::PlayerColor;
using eos::game::PlayerKind;

unsigned checks = 0;

void require(bool condition, const char *what) {
  ++checks;
  if (!condition) {
    std::cerr << "FAIL: " << what << '\n';
    std::exit(1);
  }
}

eos::state::Blob blob(const Game &game) {
  const auto saved = game.checkpoint();
  require(static_cast<bool>(saved), "checkpoint");
  return saved.blob;
}

void rejected(Game &game, const LegalAction &action) {
  const auto before = blob(game);
  require(!game.acceptAction(action), "reject action");
  require(blob(game) == before, "rejection is atomic");
}

bool place(Game &game, std::size_t module, std::size_t &cell) {
  for (std::size_t row = 0; row < 12; ++row) {
    for (std::size_t column = 0; column < 12; ++column) {
      for (unsigned rotation = 0; rotation < 4; ++rotation) {
        LegalAction action;
        action.kind = LegalActionKind::kPlaceModule;
        action.subject = 0;
        action.module = module;
        action.row = row;
        action.column = column;
        action.rotation = static_cast<eos::game::construction::Rotation>(rotation);
        if (game.acceptAction(action)) {
          cell = row * 12 + column;
          return true;
        }
      }
    }
  }
  return false;
}

void check_rotated_disk_connections(const eos::model::ModuleDefinition &source) {
  namespace construction = eos::game::construction;
  construction::ModulePlan plan;
  plan.tiles_opaque = source.tiles_opaque;
  plan.core_connection_bytes = source.opaque_2c;
  plan.core_cells = {{0, 1, 4, 5}};
  constexpr std::array<std::size_t, 4> core_cells{{4 * 12 + 4, 4 * 12 + 7,
                                                  7 * 12 + 7, 7 * 12 + 4}};
  std::uint8_t expected = source.opaque_2c[0] & 0x0f;
  for (unsigned rotation = 0; rotation < 4; ++rotation) {
    construction::Station station;
    const auto result = construction::ConstructionService{}.place(
        station, {}, {4, 4, static_cast<construction::Rotation>(rotation),
                      plan, false});
    require(static_cast<bool>(result), "place rotated disk footprint");
    const auto &cell = station.cells[core_cells[rotation]];
    require(cell.placed && cell.placed->connection_bits == expected,
            "disk core connection rotates with its tile");
    expected = static_cast<std::uint8_t>(((expected << 1) & 0x0f) |
                                         (expected >> 3));
  }
}

}  // namespace

int main() {
  NewGame request;
  request.mission = 0;
  request.rng_seed = 0x12345678;
  for (std::size_t p = 0; p < 4; ++p) {
    request.players[p] = {"Player " + std::to_string(p + 1), PlayerKind::kHuman,
                          static_cast<PlayerColor>(p)};
  }
  Game game, duplicate;
  require(game.startNewGame(request), "new game");
  require(duplicate.startNewGame(request), "duplicate new game");
  require(blob(game) == blob(duplicate), "deterministic initialization");
  require(game.state().quarter == 1 && game.state().accounts.empty() &&
              game.state().stations.size() == 4,
          "initialized canonical state");
  check_rotated_disk_connections(game.state().module_definitions[0]);
  const auto before_invalid = blob(game);
  auto incomplete = request;
  incomplete.players[3].name.clear();
  require(!game.startNewGame(incomplete), "incomplete setup rejected");
  require(blob(game) == before_invalid, "setup rejection is atomic");

  // Give the fixture sufficiently distinct resources to exercise gifts and
  // purchases without depending on a particular mission's starting balances.
  eos::state::GameState fixture;
  require(static_cast<bool>(eos::state::load(fixture, before_invalid)),
          "load fixture");
  fixture.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(10000000);
  fixture.players[0].pad_1a[174] = 0;
  fixture.players[0].pad_1a[175] = 1;
  fixture.technologies[0].level_letter_opaque[0] = 'B';
  fixture.technologies[0].level_letter_opaque[1] = 'A';
  fixture.technologies[0].pad_34[0] = 0;
  fixture.technologies[0].pad_34[1] = 0;
  const auto prepared = eos::state::save(fixture);
  require(static_cast<bool>(prepared), "save fixture");
  require(static_cast<bool>(game.restore(prepared.blob)), "restore fixture");

  LegalAction action;
  action.kind = LegalActionKind::kBank;
  action.amount_ticks = 10;
  const auto cash = game.state().players[0].cash.ticks();
  const auto before_deposit = blob(game);
  require(game.acceptAction(action), "deposit");
  require(game.state().players[0].cash.ticks() == cash - 10, "deposit cash");
  require(blob(game) != before_deposit, "accepted action changes checkpoint");
  action.amount_ticks = 0xffffffffU;
  rejected(game, action);

  action = {};
  action.kind = LegalActionKind::kTradeCash;
  action.subject = 1;
  action.amount_ticks = 10;
  require(game.acceptAction(action), "cash gift");
  action.subject = 0;
  rejected(game, action);
  action = {};
  action.kind = LegalActionKind::kTradeModule;
  action.subject = 1;
  action.module = 0;
  require(game.acceptAction(action), "module gift");
  rejected(game, action);
  action = {};
  action.kind = LegalActionKind::kTradeTechnology;
  action.subject = 1;
  action.module = 0;
  require(game.acceptAction(action), "technology gift");
  rejected(game, action);

  action = {};
  action.kind = LegalActionKind::kSetCharge;
  action.subject = 9;
  action.amount_ticks = 1;
  action.flag = true;
  const auto old_charge = game.state().players[0].charges_1[0].ticks();
  require(game.acceptAction(action), "charge");
  require(game.state().players[0].charges_1[0].ticks() == old_charge + 1,
          "charge field");
  action.subject = 8;
  rejected(game, action);
  action = {};
  action.kind = LegalActionKind::kSetResearchGoal;
  action.subject = 9;
  action.option = game.state().players[0].flags_opaque[0] == 1 ? 1 : 0;
  require(game.acceptAction(action), "research goal");
  require(game.state().players[0].flags_opaque[0] == action.option + 1,
          "goal field");
  action.option = 2;
  rejected(game, action);

  action = {};
  action.kind = LegalActionKind::kLaunchProbe;
  action.subject = 2;
  action.option = 1;
  require(game.acceptAction(action), "launch probe");
  require(!game.state().probes.empty() && game.state().probes.back().opaque[0] == 1,
          "probe field");
  action.subject = 9;
  rejected(game, action);

  // Leave room on all sides for the command module's limited connections.
  action = {};
  action.kind = LegalActionKind::kPlaceModule;
  action.row = 4;
  action.column = 4;
  require(game.acceptAction(action), "place command");
  const std::size_t command_cell = 4 * 12 + 4;
  require(game.state().stations[0].metadata[0x20 + command_cell] == 0 &&
              game.state().stations[0].metadata[0x20 + command_cell + 1] ==
                  0x6e + command_cell,
          "station grid uses anchor-based continuation");
  std::size_t cell = 0;
  require(place(game, 1, cell), "place logistics");
  bool activated = false;
  for (const auto module : std::array<std::size_t, 6>{2, 3, 4, 5, 6, 38}) {
    if (!place(game, module, cell)) continue;
    action = {};
    action.kind = LegalActionKind::kChangeModuleUse;
    action.target = cell;
    action.use = eos::game::construction::UseState::kResearch;
    if (game.acceptAction(action)) {
      activated = true;
      break;
    }
  }
  require(activated, "activate support");
  action.target = 144;
  rejected(game, action);
  action = {};
  action.kind = LegalActionKind::kPlaceModule;
  action.row = 12;
  rejected(game, action);

  bool loaded = false;
  for (std::size_t module = 0; module < 40 && !loaded; ++module) {
    action = {};
    action.kind = LegalActionKind::kLoadMission;
    action.module = module;
    loaded = game.acceptAction(action);
  }
  require(loaded, "load shuttle");
  action.subject = 999;
  rejected(game, action);

  const auto saved = blob(game);
  Game restored;
  require(static_cast<bool>(restored.restore(saved)), "restore playable game");
  require(restored.mission() == game.mission() && restored.rngSeed() == game.rngSeed() &&
              restored.playerSetups()[0].name == request.players[0].name,
          "restored setup");
  require(blob(restored) == saved, "restored canonical blob");
  const auto before_quarter_rng = game.state().random.state();
  require(game.nextQuarter() && restored.nextQuarter(), "next quarter");
  require(game.state().quarter == 2, "quarter advanced");
  require(blob(game) == blob(restored), "deterministic settlement and rng");
  require(game.state().random.state() == restored.state().random.state() &&
              game.state().random.state() != before_quarter_rng,
          "deterministic rng advances");
  require(game.state().probes[0].opaque[0] == 0, "probe advanced");
  std::cout << "playable rules: " << checks << " checks passed\n";
}
