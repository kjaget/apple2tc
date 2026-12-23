// Query layer B: stations, modules, commerce, research, activities and texts (P11 T3).
#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "../app/GameSession.hpp"
#include "../game/Controller.hpp"
#include "../game/queries/Advanced.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Research.hpp"
#include "../game/queries/Stations.hpp"
#include "../game/queries/Texts.hpp"
#include "Require.hpp"

namespace {

using eos::game::ChangeUse;
using eos::game::Command;
using eos::game::Controller;
using eos::game::PlaceModule;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;
namespace q = eos::game::queries;

SetupGame makeSetup() {
  SetupGame setup;
  setup.mission = 2; // the mission of checks/flows/02-use.pkeys
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", PlayerKind::kComputer, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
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

PlaceModule place(std::size_t module, std::size_t row, std::size_t column, unsigned rotation) {
  PlaceModule action;
  action.player = 0;
  action.station = 0;
  action.module = module;
  action.row = row;
  action.column = column;
  action.rotation = static_cast<Rotation>(rotation);
  return action;
}

ChangeUse use(std::size_t cell, UseState state) {
  ChangeUse action;
  action.player = 0;
  action.station = 0;
  action.cell = cell;
  action.use = state;
  return action;
}

// The placements and the use change of checks/flows/02-use.pkeys.
Controller flowGame() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup()}));
  EOS_REQUIRE(controller.process(Command{place(0, 4, 4, 0)}));
  EOS_REQUIRE(controller.process(Command{place(1, 4, 6, 0)}));
  EOS_REQUIRE(controller.process(Command{place(2, 3, 4, 3)}));
  EOS_REQUIRE(controller.process(Command{use(40, UseState::kResearch)}));
  return controller;
}

std::size_t anchorsIn(const std::vector<q::GridCell> &cells) {
  std::size_t count = 0;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (cells[i].anchor && *cells[i].anchor == i)
      ++count;
  }
  return count;
}

void check_grid_and_stations() {
  auto controller = flowGame();
  const auto &game = controller.game();
  const auto cells = q::grid(game, 0);
  EOS_REQUIRE(cells.size() == 144);
  EOS_REQUIRE(anchorsIn(cells) == 3);
  // The anchors are the cells the placements named: (4,4), (4,6) and (3,4).
  EOS_REQUIRE(cells[4 * 12 + 4].module == 0 && cells[4 * 12 + 4].anchor == 4 * 12 + 4);
  EOS_REQUIRE(cells[4 * 12 + 6].module == 1 && cells[4 * 12 + 6].anchor == 4 * 12 + 6);
  EOS_REQUIRE(cells[40].module == 2 && cells[40].anchor == 40);
  EOS_REQUIRE(cells[40].use == UseState::kResearch); // Support (state 0)
  // Station Power at rotation 3 runs up from its anchor: (2,4) points to (3,4).
  EOS_REQUIRE(cells[2 * 12 + 4].module == 2 && cells[2 * 12 + 4].anchor == 40);
  // The cells a footprint covers point back to their anchor; the rest is empty.
  std::size_t covered = 0;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    EOS_REQUIRE(cells[i].module.has_value() == cells[i].anchor.has_value());
    if (!cells[i].anchor)
      continue;
    ++covered;
    EOS_REQUIRE(cells[*cells[i].anchor].anchor == *cells[i].anchor);
    EOS_REQUIRE(cells[*cells[i].anchor].module == cells[i].module);
  }
  EOS_REQUIRE(covered > 3 && covered < 144);
  EOS_REQUIRE(q::grid(game, 99).empty());

  const auto list = q::stations(game, 0);
  EOS_REQUIRE(!list.empty() && list[0].index == 0);
  EOS_REQUIRE(list[0].classCode == game.state().stations[0].station_class);
  // A station with modules and no class bit has the class byte $20, "Class 2" (R5).
  EOS_REQUIRE(list[0].classCode == 0x20 && list[0].className == "Class 2");
  EOS_REQUIRE(list[0].planet == eos::model::raw(game.state().stations[0].planet));
  EOS_REQUIRE(!list[0].planetName.empty() && !list[0].location.empty());
  EOS_REQUIRE(!list[0].complete);
  // Command (crew 5) and Logistics (crew 4) count: the state of a placed module that is
  // not Inactive is the 0 the placement stored; Station Power (+35) is in Commerce.
  EOS_REQUIRE(list[0].power.have >= 35);
  EOS_REQUIRE(list[0].crew >= 9);
  EOS_REQUIRE(q::stations(game, 1).size() >= 1);
  EOS_REQUIRE(q::stations(game, 9).empty());

  const auto classes = q::stationsByClass(game, 0);
  EOS_REQUIRE(classes.size() == 18);
  // Only built stations are tallied: the one station with modules is Class 2, and the 31
  // unopened slots are not counted as Free Form.
  EOS_REQUIRE(classes[0].className == "Free Form" && classes[0].count == 0);
  EOS_REQUIRE(classes[1].className == "Class 2" && classes[1].count == 1);
  for (std::size_t i = 2; i < classes.size(); ++i)
    EOS_REQUIRE(classes[i].count == 0);
  // A station opened with no module placed is not built and is in no class either.
  edit(controller, [](auto &state) {
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(30000);
    state.players[0].loans = eos::model::Megacredits::from_ticks_unchecked(0);
  });
  EOS_REQUIRE(controller.process(Command{eos::game::NewStation{0, 2, 0}}));
  EOS_REQUIRE(q::stations(game, 0).size() == 2);
  const auto withEmpty = q::stationsByClass(game, 0);
  std::size_t tallied = 0;
  for (const auto &row : withEmpty)
    tallied += row.count;
  EOS_REQUIRE(tallied == 1 && withEmpty[0].count == 0 && withEmpty[1].count == 1);
  EOS_REQUIRE(q::stationClassName(0x20) == "Class 2");
  EOS_REQUIRE(q::stationClassName(0x23) == "Class 1");
  EOS_REQUIRE(q::stationClassName(0x28) == "Transportation Base");
  EOS_REQUIRE(q::stationClassName(0x0E) == "Space Colony");

  const auto placed = q::placedModule(game, 0, 40);
  EOS_REQUIRE(placed && placed->anchor == 40 && placed->id == 2);
  EOS_REQUIRE(placed->allowedUses.size() == 2);
  const auto command = q::placedModule(game, 0, 4 * 12 + 4);
  EOS_REQUIRE(command && command->allowedUses.empty()); // no use kind
  EOS_REQUIRE(!q::placedModule(game, 0, 143));
}

// GridCell::connections: every connection point of every placed module, on the cell it
// leaves from, in grid directions (bit 0 left, 1 up, 2 right, 3 down).
void check_connection_points() {
  constexpr std::uint8_t kLeft = 1, kUp = 2, kRight = 4, kDown = 8;
  auto controller = flowGame();
  const auto &game = controller.game();
  const auto cells = q::grid(game, 0);
  // Command at (4,4), rotation 0: left, up and down on (4,4), right on (4,5).
  EOS_REQUIRE(cells[4 * 12 + 4].connections == (kLeft | kUp | kDown));
  EOS_REQUIRE(cells[4 * 12 + 5].connections == kRight);
  // Logistics at (4,6), rotation 0: left on (4,6), which meets the Command's right.
  EOS_REQUIRE(cells[4 * 12 + 6].connections == kLeft);
  EOS_REQUIRE(cells[4 * 12 + 7].connections == 0);
  // Station Power at (3,4), rotation 3: its left point turns to down and meets the
  // Command's up point.
  EOS_REQUIRE(cells[3 * 12 + 4].connections == kDown);
  EOS_REQUIRE(cells[2 * 12 + 4].connections == 0);
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (!cells[i].module)
      EOS_REQUIRE(cells[i].connections == 0);
  }
  // The footprint the frontend previews: Computer Lab (14) at rotation 1 covers its
  // anchor, the cell below and the two to their right, with up and left on the anchor
  // and right on (0,1).
  const auto lab = q::moduleFootprint(game, 14, Rotation::kQuarter);
  EOS_REQUIRE(lab.size() == 4);
  std::size_t points = 0;
  for (const auto &part : lab) {
    EOS_REQUIRE(part.row >= 0 && part.row <= 1 && part.column >= 0 && part.column <= 1);
    if (part.row == 0 && part.column == 0)
      EOS_REQUIRE(part.sides == (kUp | kLeft));
    else if (part.row == 0 && part.column == 1)
      EOS_REQUIRE(part.sides == kRight);
    else
      EOS_REQUIRE(part.sides == 0);
    points += part.sides != 0;
  }
  EOS_REQUIRE(points == 2);
  EOS_REQUIRE(q::moduleFootprint(game, 99, Rotation::kZero).empty());
}

void check_modules_and_activities() {
  auto controller = flowGame();
  const auto &game = controller.game();
  const auto modules = q::catalogue(game, 0);
  EOS_REQUIRE(modules.size() == 40);
  EOS_REQUIRE(modules[0].id == 0 && modules[0].name == "Command" && modules[0].available);
  EOS_REQUIRE(modules[0].group == q::ModuleGroup::kCore);
  EOS_REQUIRE(modules[1].group == q::ModuleGroup::kCore);
  EOS_REQUIRE(modules[2].group == q::ModuleGroup::kCore);
  // Core: Command, Logistics, Support (2-6, 38) and both connectors, in id order.
  EOS_REQUIRE(modules[7].name == "Short Connector" && modules[7].group == q::ModuleGroup::kCore);
  EOS_REQUIRE(modules[8].name == "Long Connector" && modules[8].group == q::ModuleGroup::kCore);
  EOS_REQUIRE(modules[6].group == q::ModuleGroup::kCore);
  EOS_REQUIRE(modules[9].group == q::ModuleGroup::kEnergy && modules[9].name == "Solar Collector");
  EOS_REQUIRE(modules[9].price.ticks() == 600 && modules[9].tons == 4);
  EOS_REQUIRE(modules[9].baseCharge.ticks() == 200);
  EOS_REQUIRE(modules[10].group == q::ModuleGroup::kEnergy && !modules[10].available);
  EOS_REQUIRE(modules[16].group == q::ModuleGroup::kComm);
  EOS_REQUIRE(modules[18].group == q::ModuleGroup::kResource);
  EOS_REQUIRE(modules[22].group == q::ModuleGroup::kShuttle);
  EOS_REQUIRE(modules[25].group == q::ModuleGroup::kFabrication);
  EOS_REQUIRE(modules[29].group == q::ModuleGroup::kCargo);
  EOS_REQUIRE(modules[38].group == q::ModuleGroup::kCore);
  EOS_REQUIRE(modules[27].group == q::ModuleGroup::kOther);
  EOS_REQUIRE(!modules[39].available);
  // The technology needed (record +$18..+$1A) and the player's level in it.
  EOS_REQUIRE(!modules[0].need && !modules[9].need && !modules[39].need);
  EOS_REQUIRE(modules[10].need && modules[10].need->activity == 0);
  EOS_REQUIRE(modules[10].need->letter == 'A' && modules[10].need->number == 50);
  EOS_REQUIRE(
      modules[10].need->levelProgress == game.state().technologies[0].level_progress[0]);
  std::size_t needing = 0;
  for (const auto &m : modules) {
    needing += m.need ? 1 : 0;
    if (m.id <= 38 && !m.need)
      EOS_REQUIRE(m.available);
  }
  EOS_REQUIRE(needing == 21); // structs.tsv tech_index: 21 of the 40 records
  EOS_REQUIRE(modules[3].life == 4 && modules[3].power == -5);

  const auto acts = q::activities(game, 0);
  EOS_REQUIRE(acts.size() == 16);
  bool grown = false;
  for (const auto &a : acts) {
    // 200.0 on the disk (HA1); New Game's own settlement (turn.md 4.1: op 05 runs 30 00)
    // has moved it once (4.3 step 5), so the change is measured from 200.0.
    EOS_REQUIRE(static_cast<std::int64_t>(a.demand) - a.change == 2000);
    EOS_REQUIRE(a.bucket == q::demandBucket(a.demand, 2000));
    grown = grown || a.change != 0;
    EOS_REQUIRE(a.levelLetter == 'A' && a.levelProgress == 0);
    EOS_REQUIRE(!a.modules.empty());
  }
  EOS_REQUIRE(grown);
  EOS_REQUIRE(acts[0].name == "Energy" && acts[0].modules.size() == 2);
  EOS_REQUIRE(acts[0].modules[0] == 10 && acts[0].modules[1] == 9);

  // The inverse query: every module an activity lists names that activity, and
  // nothing else does.
  for (std::size_t m = 0; m < 40; ++m) {
    const auto of = q::activitiesOfModule(game, m);
    for (const auto &a : acts) {
      const bool listed = std::find(a.modules.begin(), a.modules.end(), m) != a.modules.end();
      const bool named = std::find(of.begin(), of.end(), a.index) != of.end();
      EOS_REQUIRE(listed == named);
    }
  }
  const auto solar = q::activitiesOfModule(game, 9);
  EOS_REQUIRE(!solar.empty() && solar[0] == 0); // Solar Collector feeds Energy

  // The unclamped letter follows the stored byte. (The buckets are checked on the pure
  // function.)
  edit(controller, [](auto &state) {
    state.technologies[4].level_letter[0] = 'E';
    state.technologies[4].level_progress[0] = 37;
  });
  const auto moved = q::activities(game, 0);
  EOS_REQUIRE(moved[4].levelLetter == 'E' && moved[4].levelProgress == 37);
  using Bucket = q::DemandBucket;
  EOS_REQUIRE(q::demandBucket(2300, 2000) == Bucket::kUpOver10); // +15%
  EOS_REQUIRE(q::demandBucket(2200, 2000) == Bucket::kUpOrEven); // +10% exactly
  EOS_REQUIRE(q::demandBucket(2000, 2000) == Bucket::kUpOrEven);
  EOS_REQUIRE(q::demandBucket(1900, 2000) == Bucket::kDown); // -5%
  EOS_REQUIRE(q::demandBucket(1800, 2000) == Bucket::kDownOver10); // -200 is over 180
  EOS_REQUIRE(q::demandBucket(1500, 2000) == Bucket::kDownOver10); // -25%
  EOS_REQUIRE(q::activities(game, 1)[4].levelLetter == 'A');
  EOS_REQUIRE(q::activities(game, 7).empty());
}

std::vector<std::size_t> ids(const std::vector<q::CommerceRow> &rows) {
  std::vector<std::size_t> result;
  for (const auto &row : rows)
    result.push_back(row.id);
  return result;
}

void check_commerce_and_research() {
  auto controller = flowGame();
  const auto &game = controller.game();
  const std::vector<std::size_t> start{9, 11, 12, 13, 14, 15, 17, 21, 22, 26};
  EOS_REQUIRE(q::commerceModuleTypes(game, 0) == start);
  EOS_REQUIRE(q::commerceModuleTypes(game, 1) == start);
  const auto commerce = q::commerceRows(game, 0);
  const auto research = q::researchRows(game, 0);
  EOS_REQUIRE(commerce.size() == 10 && research.size() == 10);
  for (std::size_t i = 0; i < start.size(); ++i) {
    EOS_REQUIRE(commerce[i].id == start[i] && research[i].id == start[i]);
    EOS_REQUIRE(commerce[i].name == research[i].name && !commerce[i].name.empty());
    EOS_REQUIRE(commerce[i].count == 0 && research[i].count == 0);
    EOS_REQUIRE(commerce[i].totalOp.ticks() == 0 && research[i].totalOp.ticks() == 0);
    EOS_REQUIRE(commerce[i].opCostEach == research[i].opCostEach);
    EOS_REQUIRE(commerce[i].expect && commerce[i].expect->ticks() == 0);
    EOS_REQUIRE(commerce[i].receive && commerce[i].receive->ticks() == 0);
    EOS_REQUIRE(commerce[i].profit && commerce[i].profit->ticks() == 0);
    // Rolled by the settlement (turn.md 4.3 step 9): none yet, with nothing in research.
    EOS_REQUIRE(research[i].enhancements == std::optional<std::uint16_t>(0) &&
                research[i].breakthroughs == std::optional<std::uint16_t>(0) && !research[i].sponsored);
    EOS_REQUIRE(research[i].goal == 1);
  }
  EOS_REQUIRE(commerce[0].name == "Solar Collector");
  EOS_REQUIRE(commerce[0].charge.ticks() == 200 && commerce[0].chargedLast.ticks() == 200);
  EOS_REQUIRE(commerce[0].opCostEach.ticks() == 20);
  // No module of the type: step 7 gives 1, which step 8 lowers once to 0 (turn.md 4.3;
  // captured in settlement-replay.tsv).
  EOS_REQUIRE(commerce[0].usePercent && *commerce[0].usePercent == 0);

  // Player 0's Energy number at 50 opens the Energy Platform (10), second in the list.
  edit(controller, [](auto &state) { state.technologies[0].level_progress[0] = 50; });
  const std::vector<std::size_t> energy{9, 10, 11, 12, 13, 14, 15, 17, 21, 22, 26};
  EOS_REQUIRE(q::commerceModuleTypes(game, 0) == energy);
  EOS_REQUIRE(ids(q::commerceRows(game, 0)) == energy);
  EOS_REQUIRE(q::researchRows(game, 0).size() == 11);
  EOS_REQUIRE(q::researchRows(game, 0)[1].id == 10);
  EOS_REQUIRE(q::commerceModuleTypes(game, 1) == start);

  // A sponsor (op 59, activities.md R13) covers every type linked to its technology, for
  // that player only.
  edit(controller, [](auto &state) { state.technologies[0].sponsor = 0; });
  const auto linked = game.state().technologies[0].modules;
  std::size_t sponsored = 0;
  for (const auto &row : q::researchRows(game, 0)) {
    const bool expected = std::find(linked.begin(), linked.end(), row.id) != linked.end();
    EOS_REQUIRE(row.sponsored == expected);
    sponsored += expected ? 1 : 0;
  }
  EOS_REQUIRE(sponsored > 0 && sponsored < 11);
  for (const auto &row : q::researchRows(game, 1))
    EOS_REQUIRE(!row.sponsored);
  edit(controller, [](auto &state) { state.technologies[0].sponsor = 100; });

  // Transport letter B opens the SpaceTug (23).
  edit(controller, [](auto &state) { state.technologies[12].level_letter[0] = 'B'; });
  auto with_tug = energy;
  with_tug.insert(with_tug.begin() + 10, 23); // after 22
  EOS_REQUIRE(q::commerceModuleTypes(game, 0) == with_tug);
  EOS_REQUIRE(q::researchRows(game, 0).size() == 12);

  // A placed module of a type the player lacks keeps its row (a traded module).
  edit(controller, [](auto &state) {
    state.technologies[0].level_progress[0] = 0;
    state.technologies[12].level_letter[0] = 'A';
  });
  EOS_REQUIRE(q::commerceModuleTypes(game, 0) == start);
}

void check_placed_commerce_module() {
  auto controller = flowGame();
  const auto &game = controller.game();
  // Find a place where the Solar Collector connects to the station.
  edit(controller, [](auto &state) {
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(30000);
  });
  bool placed = false;
  std::size_t row = 0;
  std::size_t column = 0;
  for (row = 0; row < 12 && !placed; ++row) {
    for (column = 0; column < 12 && !placed; ++column) {
      for (unsigned rotation = 0; rotation < 4 && !placed; ++rotation)
        placed = controller.process(Command{place(9, row, column, rotation)}).allowed;
    }
  }
  EOS_REQUIRE(placed);
  --row;
  --column;
  std::cout << "solar collector at " << row << "," << column << '\n';
  const auto cell = row * 12 + column;
  EOS_REQUIRE(game.state().stations[0].module_cells[cell] == 9);
  const auto cells = q::grid(game, 0);
  EOS_REQUIRE(cells[cell].module == 9 && cells[cell].anchor == cell);
  // The use is the stored high nibble of the state byte; a new kind 2 module starts Inactive
  // (construction.md R2: $F330 state 2 for kind 1/2 modules).
  EOS_REQUIRE(game.state().stations[0].state_cells[cell] >> 4U == 2U);
  EOS_REQUIRE(cells[cell].use == UseState::kInactive);
  EOS_REQUIRE(
      static_cast<unsigned>(cells[cell].use) ==
      static_cast<unsigned>(game.state().stations[0].state_cells[cell] >> 4U));
  const auto holding = q::stationsHolding(game, 0, 9);
  EOS_REQUIRE(holding.size() == 1 && holding[0].station == 0 && holding[0].anchor == cell);
  // Not in commerce yet: the module is placed and counts as research or inactive.
  EOS_REQUIRE(q::commerceRows(game, 0)[0].count == 0);
  for (const auto &row_info : q::commerceRows(game, 0))
    EOS_REQUIRE(row_info.count == 0);
  for (const auto &row_info : q::researchRows(game, 0))
    EOS_REQUIRE(row_info.count == 0);
  const auto placed_module = q::placedModule(game, 0, cell);
  EOS_REQUIRE(placed_module && placed_module->allowedUses.size() == 3);

  EOS_REQUIRE(controller.process(Command{use(cell, UseState::kCommerce)}));
  const auto commerce = q::commerceRows(game, 0);
  for (const auto &row_info : commerce)
    EOS_REQUIRE(row_info.count == (row_info.id == 9 ? 1U : 0U));
  // Total Op is last quarter's: the module was not there.
  EOS_REQUIRE(commerce[0].totalOp.ticks() == 0);
  EOS_REQUIRE(q::researchRows(game, 0)[0].count == 0);
  EOS_REQUIRE(q::stationsHolding(game, 0, 9).size() == 1);
  EOS_REQUIRE(q::stationsHolding(game, 0, 12).empty());
  EOS_REQUIRE(q::stationsHolding(game, 1, 9).empty());

  // Research instead: the count moves to the research row.
  EOS_REQUIRE(controller.process(Command{use(cell, UseState::kResearch)}));
  EOS_REQUIRE(q::commerceRows(game, 0)[0].count == 0);
  EOS_REQUIRE(q::researchRows(game, 0)[0].count == 1);
  EOS_REQUIRE(q::researchRows(game, 0)[0].totalOp.ticks() == 20);

  // Inactive: the type stays listed, with count 0 in both.
  EOS_REQUIRE(controller.process(Command{use(cell, UseState::kInactive)}));
  EOS_REQUIRE(q::stationsHolding(game, 0, 9).size() == 1);
  EOS_REQUIRE(q::researchRows(game, 0)[0].count == 0);

  // A type the player lacks keeps its row once a module of it is placed.
  edit(controller, [&](auto &state) {
    auto &station = state.stations[0];
    // Reuse the Solar Collector cell: turn it into an Energy Platform (10, needs a
    // level the player lacks) with the cells around it unchanged.
    station.module_cells[cell] = 10;
  });
  const auto kept = q::commerceModuleTypes(game, 0);
  EOS_REQUIRE(kept.size() == 11);
  bool has_10 = false;
  for (const auto id : kept)
    has_10 = has_10 || id == 10;
  EOS_REQUIRE(has_10);
}

void check_texts() {
  EOS_REQUIRE(q::briefingLetter().size() == 8);
  EOS_REQUIRE(q::missionBriefing(0).size() == 3);
  EOS_REQUIRE(q::missionBriefing(6).size() == 3);
  EOS_REQUIRE(q::missionBriefing(7).empty());
  const auto profile = q::missionProfile(0);
  EOS_REQUIRE(profile.size() == 2);
  EOS_REQUIRE(profile[0] == "You have started the Research Mission.");
  EOS_REQUIRE(profile[1] == "Summary of the mission:");
  EOS_REQUIRE(q::missionProfile(99).empty());
  EOS_REQUIRE(q::libraryText("module", 9).size() == 1);
  EOS_REQUIRE(q::libraryText("module", 10).size() == 1);
  EOS_REQUIRE(q::libraryText("class", 0).size() == 2);
  EOS_REQUIRE(q::libraryText("activity", 0).size() == 1);
  EOS_REQUIRE(q::libraryText("activity", 5).size() == 1);
  EOS_REQUIRE(q::libraryText("module", 2)[0].find("solar panel") != std::string_view::npos);
}

} // namespace

// Use changes by scope (construction.md R4): the layouts of checks/ui_stations.cpp
// (kThreeCenters on station A, kOneCenter on station B), each step {module, cell, rotation}.
struct Step {
  std::size_t module, cell;
  unsigned rotation;
};
const std::vector<Step> kStationA = {
    {0, 61, 0},
    {8, 63, 0},
    {8, 65, 0},
    {1, 75, 1},
    {2, 76, 1},
    {6, 77, 1},
    {3, 51, 1},
    {3, 52, 1},
    {13, 53, 3},
    {13, 54, 3},
    {13, 78, 1}};
const std::vector<Step> kStationB = {
    {0, 61, 0},
    {8, 63, 0},
    {8, 65, 0},
    {1, 75, 1},
    {2, 76, 1},
    {6, 77, 1},
    {3, 51, 1},
    {13, 53, 3}};

PlaceModule placeOn(std::size_t station, const Step &step, UseState state = UseState::kInactive) {
  auto action = place(step.module, step.cell / 12, step.cell % 12, step.rotation);
  action.station = station;
  action.use = state;
  return action;
}

ChangeUse useOn(std::size_t station, std::size_t cell, UseState state, bool allOfType) {
  auto action = use(cell, state);
  action.station = station;
  action.allOfType = allOfType;
  return action;
}

Controller missionZero() {
  Controller controller;
  auto setup = makeSetup();
  setup.mission = 0; // Weather Centers are available
  EOS_REQUIRE(controller.process(Command{setup}));
  edit(controller, [](auto &state) {
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(200000);
    state.players[0].loans = eos::model::Megacredits::from_ticks_unchecked(0);
  });
  return controller;
}

// The use of every anchor of the station, by anchor cell.
std::vector<std::pair<std::size_t, UseState>> anchorUses(
    const eos::game::Game &game,
    std::size_t s) {
  std::vector<std::pair<std::size_t, UseState>> result;
  const auto cells = q::grid(game, s);
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (cells[i].module && cells[i].anchor == i)
      result.emplace_back(i, cells[i].use);
  }
  return result;
}

// Every anchor of a type other than `module` keeps its use from `before`.
void othersUnchanged(
    const eos::game::Game &game,
    std::size_t station,
    std::size_t module,
    const std::vector<std::pair<std::size_t, UseState>> &before) {
  const auto cells = q::grid(game, station);
  for (const auto &[cell, state] : before) {
    if (*cells[cell].module != module)
      EOS_REQUIRE(cells[cell].use == state);
  }
}

std::size_t
countOf(const eos::game::Game &game, std::size_t station, std::size_t module, UseState state) {
  std::size_t count = 0;
  const auto cells = q::grid(game, station);
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (cells[i].module == module && cells[i].anchor == i && cells[i].use == state)
      ++count;
  }
  return count;
}

void check_use_scopes_rules() {
  auto controller = missionZero();
  const auto &game = controller.game();
  for (const auto &step : kStationA)
    EOS_REQUIRE(controller.process(Command{placeOn(0, step)}));

  // Modules with no use kind (Command 61, Long Connector 63) take no use: Commerce and
  // Inactive are refused, state 0 (op 47's one row for them) changes nothing; they stay
  // at state 0 (active) and the query offers and names no use.
  auto before = anchorUses(game, 0);
  for (const auto state : {UseState::kCommerce, UseState::kInactive}) {
    for (const std::size_t cell : {61U, 63U}) {
      EOS_REQUIRE(!game.checkChangeUse(useOn(0, cell, state, false)).allowed);
      EOS_REQUIRE(!controller.process(Command{useOn(0, cell, state, false)}));
      EOS_REQUIRE(!controller.process(Command{useOn(0, cell, state, true)}));
    }
  }
  EOS_REQUIRE(controller.process(Command{useOn(0, 63, UseState::kResearch, true)}));
  EOS_REQUIRE(anchorUses(game, 0) == before);
  EOS_REQUIRE(q::grid(game, 0)[63].use == UseState::kResearch);
  EOS_REQUIRE(q::placedModule(game, 0, 63)->allowedUses.empty());
  EOS_REQUIRE(
      q::useName(8, UseState::kResearch).empty() && q::useName(0, UseState::kResearch).empty());
  EOS_REQUIRE(q::useName(2, UseState::kResearch) == "Support");
  EOS_REQUIRE(q::useName(13, UseState::kResearch) == "Research");
  // A support module offers Support (state 0) and Inactive only: Commerce is refused.
  EOS_REQUIRE(!controller.process(Command{useOn(0, 76, UseState::kCommerce, false)}));
  EOS_REQUIRE(q::grid(game, 0)[76].use == UseState::kInactive);

  // Op 48's texts: Life A needs power first.
  auto check = game.checkChangeUse(useOn(0, 51, UseState::kResearch, false));
  EOS_REQUIRE(!check.allowed);
  EOS_REQUIRE(check.reason == "Did not activate.. You need more Power modules to activate it");
  EOS_REQUIRE(controller.process(Command{useOn(0, 76, UseState::kResearch, false)}));
  // Support scope "station": both Life A on, nothing else changes.
  before = anchorUses(game, 0);
  EOS_REQUIRE(controller.process(Command{useOn(0, 51, UseState::kResearch, true)}));
  EOS_REQUIRE(countOf(game, 0, 3, UseState::kResearch) == 2);
  othersUnchanged(game, 0, 3, before);
  EOS_REQUIRE(controller.process(Command{useOn(0, 77, UseState::kResearch, false)}));
  // Taking the power away now would leave Life A short.
  check = game.checkChangeUse(useOn(0, 76, UseState::kInactive, false));
  EOS_REQUIRE(!check.allowed);
  EOS_REQUIRE(check.reason == "Did not deactivate.. You need Power modules in the station");

  // Station B with its own Weather Center, support on.
  EOS_REQUIRE(controller.process(Command{eos::game::NewStation{0, 2, 0}}));
  const std::size_t b = q::stations(game, 0).back().index;
  EOS_REQUIRE(b != 0);
  for (const auto &step : kStationB)
    EOS_REQUIRE(controller.process(Command{placeOn(b, step)}));
  for (const std::size_t cell : {76U, 51U, 77U})
    EOS_REQUIRE(controller.process(Command{useOn(b, cell, UseState::kResearch, false)}));
  EOS_REQUIRE(countOf(game, 0, 13, UseState::kInactive) == 3);
  EOS_REQUIRE(countOf(game, b, 13, UseState::kInactive) == 1);

  // Scope "this module": one Weather Center.
  before = anchorUses(game, 0);
  auto beforeB = anchorUses(game, b);
  EOS_REQUIRE(controller.process(Command{useOn(0, 53, UseState::kCommerce, false)}));
  EOS_REQUIRE(q::grid(game, 0)[53].use == UseState::kCommerce);
  EOS_REQUIRE(countOf(game, 0, 13, UseState::kInactive) == 2);
  othersUnchanged(game, 0, 13, before);
  EOS_REQUIRE(anchorUses(game, b) == beforeB);

  // Scope "this station": every Weather Center of station A, none of B.
  EOS_REQUIRE(controller.process(Command{useOn(0, 54, UseState::kResearch, true)}));
  EOS_REQUIRE(countOf(game, 0, 13, UseState::kResearch) == 3);
  othersUnchanged(game, 0, 13, before);
  EOS_REQUIRE(anchorUses(game, b) == beforeB);

  // Scope "every station": one station-wide command per station holding the type.
  const auto holding = q::stationsHolding(game, 0, 13);
  EOS_REQUIRE(holding.size() == 2);
  for (const auto &held : holding)
    EOS_REQUIRE(
        controller.process(Command{useOn(held.station, held.anchor, UseState::kCommerce, true)}));
  EOS_REQUIRE(countOf(game, 0, 13, UseState::kCommerce) == 3);
  EOS_REQUIRE(countOf(game, b, 13, UseState::kCommerce) == 1);
  othersUnchanged(game, 0, 13, before);
  othersUnchanged(game, b, 13, beforeB);
  EOS_REQUIRE(q::commerceRows(game, 0)[3].count == 4);

  // Inactive by station scope.
  EOS_REQUIRE(controller.process(Command{useOn(0, 78, UseState::kInactive, true)}));
  EOS_REQUIRE(countOf(game, 0, 13, UseState::kInactive) == 3);
  EOS_REQUIRE(countOf(game, b, 13, UseState::kCommerce) == 1);
  othersUnchanged(game, 0, 13, before);
}

// Placing with a use (PlaceModule::use) sets it right after placing; a refused activation
// leaves the module placed and Inactive, as op 47 -> 48 does.
void check_place_with_use() {
  auto controller = missionZero();
  const auto &game = controller.game();
  // Alone, Station Power cannot be turned on: no Command and Logistics.
  EOS_REQUIRE(controller.process(Command{placeOn(0, {2, 76, 1}, UseState::kResearch)}));
  EOS_REQUIRE(q::grid(game, 0)[76].use == UseState::kInactive);
  const auto check = game.checkChangeUse(useOn(0, 76, UseState::kResearch, false));
  EOS_REQUIRE(!check.allowed);
  EOS_REQUIRE(check.reason == "Did not activate.. Need to place Command and Logistics modules");

  auto other = missionZero();
  const auto &game2 = other.game();
  for (std::size_t i = 0; i < 4; ++i)
    EOS_REQUIRE(other.process(Command{placeOn(0, kStationA[i], UseState::kResearch)}));
  // The Command, connectors and Logistics take no use: state 0 as before.
  for (const std::size_t cell : {61U, 63U, 65U, 75U})
    EOS_REQUIRE(q::grid(game2, 0)[cell].use == UseState::kResearch);
  EOS_REQUIRE(other.process(Command{placeOn(0, kStationA[4], UseState::kResearch)}));
  EOS_REQUIRE(q::grid(game2, 0)[76].use == UseState::kResearch); // Support
  EOS_REQUIRE(other.process(Command{placeOn(0, kStationA[5], UseState::kResearch)}));
  EOS_REQUIRE(other.process(Command{placeOn(0, kStationA[6], UseState::kResearch)}));
  EOS_REQUIRE(other.process(Command{placeOn(0, kStationA[8], UseState::kCommerce)}));
  EOS_REQUIRE(q::grid(game2, 0)[53].use == UseState::kCommerce);
  // The default (Inactive) places as the original does.
  EOS_REQUIRE(other.process(Command{placeOn(0, kStationA[9])}));
  EOS_REQUIRE(q::grid(game2, 0)[54].use == UseState::kInactive);
}

// The support figures of a station are "used" (the demand of the active modules, their
// negative fields) and "total" (the supply, their positive fields), each summed over the
// modules that are not Inactive (kb/notes/scenes-construction.md section 44, construction.md
// R4). The expected values are recomputed here from the grid and the definitions.
void check_support_used_and_total() {
  auto controller = flowGame();
  const auto &game = controller.game();
  const auto &state = game.state();
  const auto cells = q::grid(game, 0);
  q::SupportLine life, gym, power;
  auto add = [](q::SupportLine &line, int value) {
    (value >= 0 ? line.have : line.use) += value >= 0 ? value : -value;
  };
  std::size_t active = 0;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (!cells[i].anchor || *cells[i].anchor != i || cells[i].use == UseState::kInactive)
      continue;
    ++active;
    const auto &definition = state.module_definitions[*cells[i].module];
    add(life, definition.life);
    add(gym, definition.galley_gym);
    add(power, definition.power);
  }
  EOS_REQUIRE(active >= 1);
  const auto list = q::stations(game, 0);
  EOS_REQUIRE(!list.empty());
  EOS_REQUIRE(list[0].life.have == life.have && list[0].life.use == life.use);
  EOS_REQUIRE(list[0].galleyGym.have == gym.have && list[0].galleyGym.use == gym.use);
  EOS_REQUIRE(list[0].power.have == power.have && list[0].power.use == power.use);
  // Station Power (+35) is active: the total is at least 35 and the demand is separate.
  EOS_REQUIRE(power.have >= 35);
  // Nothing active, nothing counted: inactive modules count for neither figure.
  auto idle = flowGame();
  EOS_REQUIRE(idle.process(Command{use(40, UseState::kInactive)}));
  const auto after = q::stations(idle.game(), 0);
  EOS_REQUIRE(after[0].power.have < list[0].power.have);
}

void renameCommand(Controller &controller, std::size_t station, const std::string &name, bool ok) {
  const eos::game::RenameStation command{0, station, name};
  EOS_REQUIRE(controller.game().checkRenameStation(command).allowed == ok);
  const auto before = controller.save().blob;
  EOS_REQUIRE(controller.process(Command{command}).allowed == ok);
  if (!ok)
    EOS_REQUIRE(controller.save().blob == before); // refused: the game is unchanged
}

void check_rename_station() {
  auto controller = flowGame();
  EOS_REQUIRE(eos::app::stationLabel(controller.game(), 0) == "E 100"); // the default name
  EOS_REQUIRE(controller.game().state().stations[0].name.empty());

  renameCommand(controller, 0, "Hope", true);
  EOS_REQUIRE(controller.game().state().stations[0].name == "Hope");
  EOS_REQUIRE(eos::app::stationLabel(controller.game(), 0) == "Hope");
  // The class and the grid are not touched by the name.
  EOS_REQUIRE(q::stations(controller.game(), 0)[0].classCode == 0x20);
  EOS_REQUIRE(q::grid(controller.game(), 0)[40].module == 2);

  // Length limit: 9 characters fit (the record has room for them before the class byte),
  // 10 do not, a shorter name after a longer one leaves no stale characters.
  renameCommand(controller, 0, "Nine chrs", true);
  EOS_REQUIRE(controller.game().state().stations[0].name == "Nine chrs");
  renameCommand(controller, 0, "Ten chars!!", false);
  renameCommand(controller, 0, "0123456789", false);
  EOS_REQUIRE(controller.game().state().stations[0].name == "Nine chrs");
  renameCommand(controller, 0, "Ab", true);
  EOS_REQUIRE(controller.game().state().stations[0].name == "Ab");
  EOS_REQUIRE(controller.game().state().stations[0].name.size() == 2); // no stale characters

  // Characters: printable ASCII only; an empty or blank name is refused.
  renameCommand(controller, 0, "", false);
  renameCommand(controller, 0, "   ", false);
  renameCommand(controller, 0, "Tab\there", false);
  renameCommand(controller, 0, std::string("Caf\xC3\xA9"), false);
  renameCommand(controller, 0, " a b ", true);
  EOS_REQUIRE(controller.game().state().stations[0].name == " a b ");
  renameCommand(controller, 0, "A-1 (x)", true);

  // Not a station of the player, not a station at all, not the player's turn.
  const std::size_t other = 32; // the first station slot of player 1
  EOS_REQUIRE(!controller.game().checkRenameStation({0, other, "Mine"}).allowed);
  EOS_REQUIRE(!controller.game().checkRenameStation({0, 9999, "Mine"}).allowed);
  EOS_REQUIRE(!controller.game().checkRenameStation({1, 0, "Mine"}).allowed);

  // The name is part of the saved state: save, load into another controller, same name.
  renameCommand(controller, 0, "Orbiter", true);
  const auto saved = controller.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  Controller loaded;
  EOS_REQUIRE(static_cast<bool>(loaded.load(saved.blob)));
  EOS_REQUIRE(loaded.game().state().stations[0].name == "Orbiter");
  EOS_REQUIRE(eos::app::stationLabel(loaded.game(), 0) == "Orbiter");
  EOS_REQUIRE(loaded.save().blob == saved.blob);
}

int main() {
  check_support_used_and_total();
  check_rename_station();
  check_use_scopes_rules();
  check_place_with_use();
  check_grid_and_stations();
  check_connection_points();
  check_modules_and_activities();
  check_commerce_and_research();
  check_placed_commerce_module();
  check_texts();
  std::cout << "q_stations passed\n";
  return 0;
}
