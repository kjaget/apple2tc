#include "../game/Game.hpp"

#include <array>
#include <cstdlib>
#include <iostream>

namespace {

using eos::game::Bank;
using eos::game::ChangeUse;
using eos::game::Game;
using eos::game::LaunchProbe;
using eos::game::LoadShuttle;
using eos::game::PlaceModule;
using eos::game::PlayerColor;
using eos::game::PlayerKind;
using eos::game::SetCharge;
using eos::game::SetResearchGoal;
using eos::game::SetupGame;
using eos::game::TradeCash;
using eos::game::TradeModule;
using eos::game::TradeTechnology;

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

bool accept(Game &game, const PlaceModule &c) {
  return game.placeModule(c).allowed;
}
bool accept(Game &game, const ChangeUse &c) {
  return game.changeUse(c).allowed;
}
bool accept(Game &game, const Bank &c) {
  return game.bank(c).allowed;
}
bool accept(Game &game, const TradeCash &c) {
  return game.tradeCash(c).allowed;
}
bool accept(Game &game, const TradeModule &c) {
  return game.tradeModule(c).allowed;
}
bool accept(Game &game, const TradeTechnology &c) {
  return game.tradeTechnology(c).allowed;
}
bool accept(Game &game, const LaunchProbe &c) {
  return game.launchProbe(c).allowed;
}
bool accept(Game &game, const LoadShuttle &c) {
  return game.loadShuttle(c).allowed;
}
bool accept(Game &game, const SetCharge &c) {
  return game.setCharge(c).allowed;
}
bool accept(Game &game, const SetResearchGoal &c) {
  return game.setResearchGoal(c).allowed;
}

eos::model::Megacredits ticks(std::uint32_t value) {
  return eos::model::Megacredits::from_ticks_unchecked(value);
}

template <typename C>
void rejected(Game &game, const C &action) {
  const auto before = blob(game);
  require(!accept(game, action), "reject action");
  require(blob(game) == before, "rejection is atomic");
}

bool place(Game &game, std::size_t module, std::size_t &cell) {
  for (std::size_t row = 0; row < 12; ++row) {
    for (std::size_t column = 0; column < 12; ++column) {
      for (unsigned rotation = 0; rotation < 4; ++rotation) {
        PlaceModule action;
        action.station = 0;
        action.module = module;
        action.row = row;
        action.column = column;
        action.rotation = static_cast<eos::game::construction::Rotation>(rotation);
        if (game.placeModule(action)) {
          cell = row * 12 + column;
          return true;
        }
      }
    }
  }
  return false;
}

namespace construction = eos::game::construction;
using Definitions = std::array<eos::model::ModuleDefinition, 40>;

// Disk module ids (records.hpp order).
constexpr std::size_t kCommand = 0;
constexpr std::size_t kLifeA = 3;
constexpr std::size_t kShortConnector = 7;
constexpr std::size_t kComputerLab = 14;

// Side bits (construction::kSideRowStep order).
constexpr std::uint8_t kLeft = 1, kUp = 2, kRight = 4, kDown = 8;

construction::ModulePlan diskPlan(const Definitions &definitions, std::size_t id) {
  construction::ModulePlan plan;
  plan.id = static_cast<std::uint8_t>(id);
  plan.tiles = definitions[id].tiles;
  plan.core_connection_bytes = definitions[id].connections;
  return plan;
}

std::uint8_t turned(std::uint8_t bits, unsigned rotation) {
  for (unsigned i = 0; i < rotation; ++i)
    bits = static_cast<std::uint8_t>(((bits << 1) & 0x0f) | (bits >> 3));
  return bits;
}

construction::ModuleCatalogue diskCatalogue(const Definitions &definitions) {
  construction::ModuleCatalogue modules;
  for (std::size_t id = 0; id < modules.size(); ++id)
    modules[id] = diskPlan(definitions, id);
  return modules;
}

construction::ConstructionError placeOn(
    eos::model::Station &station,
    const Definitions &definitions,
    std::size_t id,
    std::size_t row,
    std::size_t column,
    unsigned rotation = 0) {
  return construction::ConstructionService{}
      .place(
          diskCatalogue(definitions),
          station,
          {},
          {row,
           column,
           static_cast<construction::Rotation>(rotation),
           static_cast<std::uint8_t>(id),
           false})
      .error;
}

std::uint8_t sidesAt(
    const eos::model::Station &station,
    const Definitions &definitions,
    std::size_t row,
    std::size_t column) {
  const auto grid = construction::stationGrid(diskCatalogue(definitions), station);
  require(static_cast<bool>(grid), "station grid");
  const auto &cell = grid->cells[row * 12 + column];
  return cell ? cell->connection_bits : 0xff;
}

// A second module next to a copy of `base`: accepted only when the two have facing
// connection points.
void expectJoin(
    const eos::model::Station &base,
    const Definitions &definitions,
    std::size_t id,
    std::size_t row,
    std::size_t column,
    bool joins,
    const char *what) {
  auto station = base;
  const auto error = placeOn(station, definitions, id, row, column);
  require(error == (joins ? construction::ConstructionError::kNone
                          : construction::ConstructionError::kBadConnection),
          what);
}

// Modules with several connection points (construction.md R2, $D42D-$D4D3, $D555): every
// core tile's byte (+$2C + 2r + c) gives points on several sides, the footprint turns
// clockwise about tile (0,0) at the anchor, and placement accepts a join through any of
// the points, of the placed module or of the new one.
void check_multi_connection_modules(const Definitions &definitions) {
  using construction::Rotation;
  // The record bytes this check relies on.
  require(
      definitions[kCommand].connections == std::array<std::uint8_t, 4>{{0x0B, 0x04, 0, 0}},
      "Command core bytes");
  require(definitions[kLifeA].connections[0] == 0x05, "Life A core byte");
  require(definitions[kShortConnector].connections[0] == 0x0F, "Short Connector core byte");
  require(
      definitions[kComputerLab].connections ==
          std::array<std::uint8_t, 4>{{0x09, 0x00, 0x02, 0x00}},
      "Computer Lab core bytes");

  // Command (1x2): left, up and down on tile (0,0), right on tile (0,1), at every rotation.
  constexpr std::array<std::array<int, 2>, 4> kSecond{{{0, 1}, {1, 0}, {0, -1}, {-1, 0}}};
  for (unsigned rotation = 0; rotation < 4; ++rotation) {
    const auto parts = construction::footprint(
        definitions[kCommand].tiles,
        definitions[kCommand].connections,
        static_cast<Rotation>(rotation));
    require(parts.size() == 2, "Command footprint has two cells");
    require(parts[0].row == 0 && parts[0].column == 0 &&
                parts[0].sides == turned(kLeft | kUp | kDown, rotation),
            "Command tile (0,0) points turn with the module");
    require(parts[1].row == kSecond[rotation][0] && parts[1].column == kSecond[rotation][1] &&
                parts[1].sides == turned(kRight, rotation),
            "Command tile (0,1) point turns with the module");
    eos::model::Station station;
    require(placeOn(station, definitions, kCommand, 5, 5, rotation) ==
                construction::ConstructionError::kNone,
            "place Command");
    require(
        sidesAt(station, definitions, 5, 5) == turned(kLeft | kUp | kDown, rotation),
        "placed Command keeps all points of tile (0,0)");
    require(
        sidesAt(
            station,
            definitions,
            static_cast<std::size_t>(5 + kSecond[rotation][0]),
            static_cast<std::size_t>(5 + kSecond[rotation][1])) == turned(kRight, rotation),
        "placed Command keeps the point of tile (0,1)");
  }

  // Every point of a placed Command (5,5)-(5,6) takes a module; its other sides do not.
  eos::model::Station command;
  require(placeOn(command, definitions, kCommand, 5, 5) == construction::ConstructionError::kNone,
          "place Command at (5,5)");
  expectJoin(command, definitions, kLifeA, 5, 7, true, "join Command's right point on (5,6)");
  expectJoin(command, definitions, kLifeA, 5, 4, true, "join Command's left point on (5,5)");
  expectJoin(command, definitions, kShortConnector, 4, 5, true, "join Command's up point");
  expectJoin(command, definitions, kShortConnector, 6, 5, true, "join Command's down point");
  expectJoin(command, definitions, kShortConnector, 4, 6, false, "(5,6) has no up point");
  expectJoin(command, definitions, kShortConnector, 6, 6, false, "(5,6) has no down point");

  // Computer Lab (2x2) at rotation 0 covers (6,6) (6,7) (5,6) (5,7): left and down on
  // (6,6), up on (5,6), the second core tile.
  eos::model::Station lab;
  require(placeOn(lab, definitions, kComputerLab, 6, 6) == construction::ConstructionError::kNone,
          "place Computer Lab");
  require(
      sidesAt(lab, definitions, 6, 6) == (kLeft | kDown) &&
          sidesAt(lab, definitions, 5, 6) == kUp && sidesAt(lab, definitions, 6, 7) == 0 &&
          sidesAt(lab, definitions, 5, 7) == 0,
      "Computer Lab points at rotation 0");
  expectJoin(lab, definitions, kShortConnector, 6, 5, true, "join Computer Lab left point");
  expectJoin(lab, definitions, kShortConnector, 7, 6, true, "join Computer Lab down point");
  expectJoin(lab, definitions, kShortConnector, 4, 6, true, "join Computer Lab up point on (5,6)");
  expectJoin(lab, definitions, kShortConnector, 4, 7, false, "(5,7) has no point");
  expectJoin(lab, definitions, kShortConnector, 6, 8, false, "(6,7) has no point");
  expectJoin(lab, definitions, kShortConnector, 5, 5, false, "(5,6) has no left point");

  // At rotation 1 it covers (6,6) (7,6) (6,7) (7,7): up and left on (6,6), right on (6,7).
  eos::model::Station turnedLab;
  require(placeOn(turnedLab, definitions, kComputerLab, 6, 6, 1) ==
              construction::ConstructionError::kNone,
          "place turned Computer Lab");
  require(
      sidesAt(turnedLab, definitions, 6, 6) == (kUp | kLeft) &&
          sidesAt(turnedLab, definitions, 6, 7) == kRight &&
          sidesAt(turnedLab, definitions, 7, 6) == 0 && sidesAt(turnedLab, definitions, 7, 7) == 0,
      "Computer Lab points at rotation 1");
  expectJoin(turnedLab, definitions, kShortConnector, 5, 6, true, "turned lab up point");
  expectJoin(turnedLab, definitions, kShortConnector, 6, 5, true, "turned lab left point");
  expectJoin(turnedLab, definitions, kShortConnector, 6, 8, true, "turned lab right point");
  expectJoin(turnedLab, definitions, kShortConnector, 7, 8, false, "turned lab (7,7) no point");
  expectJoin(turnedLab, definitions, kShortConnector, 8, 6, false, "turned lab (7,6) no point");

  // The module being placed joins through its second core tile too: a Command at (5,6)
  // reaches a Short Connector at (5,8) with the right point of (5,7).
  eos::model::Station connector;
  require(placeOn(connector, definitions, kShortConnector, 5, 8) ==
              construction::ConstructionError::kNone,
          "place Short Connector");
  expectJoin(connector, definitions, kCommand, 5, 6, true, "new Command joins by tile (0,1)");
  expectJoin(connector, definitions, kCommand, 4, 7, false, "Command tile (0,1) has no down");

  // Tile (0,0) is the anchor, so a footprint that leaves the grid is refused.
  eos::model::Station edge;
  require(placeOn(edge, definitions, kComputerLab, 0, 0) ==
              construction::ConstructionError::kOutsideGrid,
          "Computer Lab at row 0 rotation 0 reaches row -1");
  require(placeOn(edge, definitions, kComputerLab, 1, 0) ==
              construction::ConstructionError::kNone,
          "Computer Lab at row 1 rotation 0 fits");
}

// With Shuttles on a module comes by shuttle: loaded in one quarter, placed in the next,
// lost if it is not placed then.
void check_shuttle_rule() {
  SetupGame request;
  request.shuttles = request.sponsors = request.ads = true;
  request.mission = 0;
  request.seed = 0x5678;
  for (std::size_t p = 0; p < 4; ++p) {
    request.players[p] = {
        "Player " + std::to_string(p + 1), PlayerKind::kHuman, static_cast<PlayerColor>(p)};
  }
  Game game;
  require(static_cast<bool>(game.setupGame(request)), "shuttle rule: new game");
  PlaceModule command; // a Command module, bought on the spot
  command.row = 4;
  command.column = 4;
  const auto none_ready = [&](Game &g) {
    for (const bool from_stock : {false, true}) {
      auto action = command;
      action.fromReadyStock = from_stock;
      require(
          g.checkPlaceModule(action).reason == "None ready on shuttles",
          "shuttle rule: none ready");
      rejected(g, action);
    }
  };
  none_ready(game); // quarter 1
  require(game.openShuttles({0}).allowed, "shuttle rule: open shuttles");
  require(game.loadShuttle(LoadShuttle{}).allowed, "shuttle rule: load");
  none_ready(game); // loaded, not yet arrived
  require(static_cast<bool>(game.nextQuarter()), "shuttle rule: next quarter");
  require(game.state().players[0].ready_stock[0] == 1, "shuttle rule: arrived");
  require(game.checkPlaceModule(command).allowed, "shuttle rule: ready to place");

  Game late;
  require(static_cast<bool>(late.restore(blob(game))), "shuttle rule: copy");
  require(static_cast<bool>(late.nextQuarter()), "shuttle rule: quarter without placing");
  require(late.state().players[0].ready_stock[0] == 0, "shuttle rule: unplaced module lost");
  none_ready(late);

  const auto cash = game.state().players[0].cash.ticks();
  require(game.placeModule(command).allowed, "shuttle rule: place");
  require(
      game.state().players[0].cash.ticks() == cash && game.state().players[0].ready_stock[0] == 0,
      "shuttle rule: placed from ready stock, no cash");
}

}  // namespace

int main() {
  SetupGame request;
  request.shuttles = request.sponsors = request.ads = true;
  request.mission = 0;
  request.seed = 0x5678;
  for (std::size_t p = 0; p < 4; ++p) {
    request.players[p] = {"Player " + std::to_string(p + 1), PlayerKind::kHuman,
                          static_cast<PlayerColor>(p)};
  }
  Game game, duplicate;
  require(static_cast<bool>(game.setupGame(request)), "new game");
  require(static_cast<bool>(duplicate.setupGame(request)), "duplicate new game");
  require(blob(game) == blob(duplicate), "deterministic initialization");
  require(
      game.state().quarter == 1 && game.state().stations.size() == 4,
      "initialized canonical state");
  check_multi_connection_modules(game.state().module_definitions);
  const auto before_invalid = blob(game);
  auto incomplete = request;
  incomplete.players[3].name.clear();
  require(!game.setupGame(incomplete), "incomplete setup rejected");
  // A started game refuses every SetupGame, so the title screen's refusal is tested too.
  Game title;
  require(!title.setupGame(incomplete), "incomplete setup rejected at the title");
  require(
      title.phase() == eos::game::Phase::kTitle && title.state().stations.empty(),
      "title setup rejection is atomic");
  require(blob(game) == before_invalid, "setup rejection is atomic");

  // Give the fixture sufficiently distinct resources to exercise gifts and
  // purchases without depending on a particular mission's starting balances.
  eos::state::GameState fixture;
  require(static_cast<bool>(eos::state::load(fixture, before_invalid)),
          "load fixture");
  fixture.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(10000000);
  fixture.players[0].ready_stock[0] = 1;
  fixture.technologies[0].level_letter[0] = 'B';
  fixture.technologies[0].level_letter[1] = 'A';
  fixture.technologies[0].level_progress[0] = 0;
  fixture.technologies[0].level_progress[1] = 0;
  const auto prepared = eos::state::save(fixture);
  require(static_cast<bool>(prepared), "save fixture");
  require(static_cast<bool>(game.restore(prepared.blob)), "restore fixture");

  Bank deposit;
  deposit.amount = ticks(10);
  const auto cash = game.state().players[0].cash.ticks();
  const auto before_deposit = blob(game);
  require(game.bank(deposit).allowed, "deposit");
  require(game.state().players[0].cash.ticks() == cash - 10, "deposit cash");
  require(blob(game) != before_deposit, "accepted action changes checkpoint");
  deposit.amount = ticks(0xffffffffU);
  rejected(game, deposit);

  TradeCash gift;
  gift.recipient = 1;
  gift.amount = ticks(10);
  require(game.tradeCash(gift).allowed, "cash gift");
  gift.recipient = 0;
  rejected(game, gift);
  TradeModule moduleGift;
  moduleGift.recipient = 1;
  moduleGift.module = 0;
  require(game.tradeModule(moduleGift).allowed, "module gift");
  rejected(game, moduleGift);
  TradeTechnology technologyGift;
  technologyGift.recipient = 1;
  technologyGift.technology = 0;
  require(game.tradeTechnology(technologyGift).allowed, "technology gift");
  rejected(game, technologyGift);

  SetCharge charge;
  charge.module = 9;
  charge.amount = ticks(1);
  charge.increase = true;
  const auto old_charge = game.state().players[0].charge[0].ticks();
  require(game.setCharge(charge).allowed, "charge");
  require(game.state().players[0].charge[0].ticks() == old_charge + 1, "charge field");
  charge.module = 8;
  rejected(game, charge);
  SetResearchGoal research;
  research.module = 9;
  research.goal = game.state().players[0].research_goal[0] == 1 ? 1 : 0;
  require(game.setResearchGoal(research).allowed, "research goal");
  require(game.state().players[0].research_goal[0] == research.goal + 1, "goal field");
  research.goal = 2;
  rejected(game, research);

  LaunchProbe probe;
  probe.planet = 2;
  require(game.launchProbe(probe).allowed, "launch probe");
  require(
      !game.state().probes.empty() && game.state().probes.back().quarters_to_arrival == 1,
      "probe field");
  probe.planet = 9;
  rejected(game, probe);

  // Shuttles stay on for the load below, so the modules placed here are ready on shuttles.
  eos::state::GameState stocked;
  require(static_cast<bool>(eos::state::load(stocked, blob(game))), "load stock fixture");
  for (const std::size_t module : {0, 1, 2, 3, 4, 5, 6, 38})
    stocked.players[0].ready_stock[module] = 1;
  const auto stock = eos::state::save(stocked);
  require(static_cast<bool>(stock), "save stock fixture");
  require(static_cast<bool>(game.restore(stock.blob)), "restore stock fixture");

  // Leave room on all sides for the command module's limited connections.
  PlaceModule place_command;
  place_command.row = 4;
  place_command.column = 4;
  require(game.placeModule(place_command).allowed, "place command");
  const std::size_t command_cell = 4 * 12 + 4;
  require(
      game.state().stations[0].module_cells[command_cell] == 0 &&
          game.state().stations[0].module_cells[command_cell + 1] == 0x6e + command_cell,
      "station grid uses anchor-based continuation");
  std::size_t cell = 0;
  require(place(game, 1, cell), "place logistics");
  bool activated = false;
  ChangeUse change;
  for (const auto module : std::array<std::size_t, 6>{2, 3, 4, 5, 6, 38}) {
    if (!place(game, module, cell)) continue;
    change = {};
    change.cell = cell;
    change.use = eos::game::construction::UseState::kResearch;
    if (game.changeUse(change)) {
      activated = true;
      break;
    }
  }
  require(activated, "activate support");
  change.cell = 144;
  rejected(game, change);
  PlaceModule outside;
  outside.row = 12;
  rejected(game, outside);

  require(game.openShuttles({0}).allowed, "open shuttles"); // a new game has no flights
  bool loaded = false;
  LoadShuttle load;
  for (std::size_t module = 0; module < 40 && !loaded; ++module) {
    load = {};
    load.module = module;
    loaded = game.loadShuttle(load).allowed;
  }
  require(loaded, "load shuttle");
  load.flight = 999;
  rejected(game, load);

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
  require(game.state().probes[0].quarters_to_arrival == 0, "probe advanced");
  check_shuttle_rule();
  std::cout << "playable rules: " << checks << " checks passed\n";
}
