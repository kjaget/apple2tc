// The quarter end's economy, played through Next Quarter: research output (turn.md
// 4.3 steps 9-10), the separate Enhancement and Breakthrough counts of the last
// quarter and their save round trip.
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Research.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;
namespace q = eos::game::queries;

constexpr std::size_t kSolarCollector = 9;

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

LegalAction place(std::size_t module, std::size_t row, std::size_t column, unsigned rotation) {
  LegalAction action;
  action.kind = LegalActionKind::kPlaceModule;
  action.player = 0;
  action.subject = 0;
  action.module = module;
  action.row = row;
  action.column = column;
  action.rotation = static_cast<Rotation>(rotation);
  return action;
}

LegalAction use(std::size_t cell, UseState state) {
  LegalAction action;
  action.kind = LegalActionKind::kChangeModuleUse;
  action.player = 0;
  action.subject = 0;
  action.target = cell;
  action.use = state;
  return action;
}

// Places a Solar Collector wherever it first fits and returns its anchor cell.
std::size_t placeSolarCollector(Controller &controller) {
  for (std::size_t row = 0; row < 12; ++row) {
    for (std::size_t column = 0; column < 12; ++column) {
      for (unsigned rotation = 0; rotation < 4; ++rotation) {
        if (controller.process(Command{place(kSolarCollector, row, column, rotation)}))
          return row * 12 + column;
      }
    }
  }
  return 144; // fits nowhere
}

// The station of checks/flows/02-use.pkeys plus `collectors` Solar Collectors in Research.
Controller researchGame(std::size_t collectors) {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup()}));
  EOS_REQUIRE(controller.process(Command{place(0, 4, 4, 0)}));
  EOS_REQUIRE(controller.process(Command{place(1, 4, 6, 0)}));
  EOS_REQUIRE(controller.process(Command{place(2, 3, 4, 3)}));
  edit(controller, [](auto &state) {
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(90000);
  });
  for (std::size_t i = 0; i < collectors; ++i) {
    const auto cell = placeSolarCollector(controller);
    if (cell == 144 || !controller.process(Command{use(cell, UseState::kResearch)}))
      break; // out of support: the modules placed so far are enough
  }
  return controller;
}

const q::ResearchRow &solarRow(const Controller &controller) {
  static std::vector<q::ResearchRow> rows;
  rows = q::researchRows(controller.game(), 0);
  for (const auto &row : rows) {
    if (row.id == kSolarCollector)
      return row;
  }
  EOS_REQUIRE(false);
  return rows.front();
}

// The first technology linked to the Solar Collector.
std::size_t solarTechnology(const Controller &controller) {
  const auto &technologies = controller.game().state().technologies;
  for (std::size_t t = 0; t < technologies.size(); ++t) {
    for (std::size_t i = 0; i < eos::model::Technology::kLinkedModules; ++i) {
      if (technologies[t].linked_module(i) == kSolarCollector)
        return t;
    }
  }
  EOS_REQUIRE(false);
  return 0;
}

// Item 1: modules in Research produce Enhancements/Breakthroughs each quarter, and those
// move the linked technology's level and the player's Tech points.
void check_research_output() {
  auto controller = researchGame(3);
  const auto inResearch = solarRow(controller).count;
  std::cout << "solar collectors in research: " << inResearch << '\n';
  EOS_REQUIRE(inResearch >= 1);
  const auto t = solarTechnology(controller);
  const auto &state = controller.game().state();
  auto level = [&] {
    return (state.technologies[t].level_letter(0) - 'A') * 100 +
        state.technologies[t].level_progress(0);
  };
  const int levelBefore = level();
  const auto techBefore = state.players[0].tech_points();
  std::uint32_t produced = 0;
  for (int quarter = 0; quarter < 4; ++quarter) {
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    const auto &row = solarRow(controller);
    EOS_REQUIRE(row.enhancements && row.breakthroughs);
    // Each module rolls at most one result (turn.md 4.3 step 9).
    EOS_REQUIRE(*row.enhancements + *row.breakthroughs <= inResearch);
    EOS_REQUIRE(state.players[0].research_count_prev(kSolarCollector) == inResearch);
    produced += *row.enhancements + *row.breakthroughs;
    std::cout << "quarter " << int(state.quarter) << ": enh " << *row.enhancements << " brk "
              << *row.breakthroughs << " level " << level() << " tech "
              << state.players[0].tech_points() << '\n';
  }
  EOS_REQUIRE(produced > 0);
  EOS_REQUIRE(level() > levelBefore);
  EOS_REQUIRE(state.players[0].tech_points() > techBefore);
  // The Research screen's activity grid reads the same level.
  const auto activities = q::activities(controller.game(), 0);
  EOS_REQUIRE((activities[t].levelLetter - 'A') * 100 + activities[t].levelProgress == level());

  // No module in research: nothing is rolled for that type.
  auto idle = researchGame(0);
  EOS_REQUIRE(idle.process(Command{NextQuarter{}}));
  EOS_REQUIRE(*solarRow(idle).enhancements == 0 && *solarRow(idle).breakthroughs == 0);
}

// Item 2: Enhancements and Breakthroughs are separate per-quarter counts, both stored
// in the player record (saved), and the Breakthroughs goal yields Breakthroughs.
void check_separate_counts() {
  auto controller = researchGame(3);
  edit(controller, [](auto &state) {
    state.players[0].flags_opaque[kSolarCollector - 9] = 2; // goal Breakthroughs
  });
  std::uint32_t enhancements = 0;
  std::uint32_t breakthroughs = 0;
  bool differed = false;
  for (int quarter = 0; quarter < 8; ++quarter) {
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    const auto &row = solarRow(controller);
    const auto &record = controller.game().state().players[0];
    EOS_REQUIRE(*row.enhancements == record.enhancements(kSolarCollector));
    EOS_REQUIRE(*row.breakthroughs == record.breakthroughs(kSolarCollector));
    enhancements += *row.enhancements;
    breakthroughs += *row.breakthroughs;
    differed = differed || *row.enhancements != *row.breakthroughs;
    // The counts survive a save and load unchanged.
    const auto saved = controller.save();
    EOS_REQUIRE(static_cast<bool>(saved));
    Controller reloaded;
    EOS_REQUIRE(static_cast<bool>(reloaded.load(saved.blob)));
    EOS_REQUIRE(*solarRow(reloaded).enhancements == *row.enhancements);
    EOS_REQUIRE(*solarRow(reloaded).breakthroughs == *row.breakthroughs);
  }
  std::cout << "goal Breakthroughs over 8 quarters: enh " << enhancements << " brk "
            << breakthroughs << '\n';
  EOS_REQUIRE(breakthroughs > 0);
  EOS_REQUIRE(differed);
  // Each quarter starts its own tally: the last quarter is not a running total.
  EOS_REQUIRE(*solarRow(controller).enhancements + *solarRow(controller).breakthroughs <=
              solarRow(controller).count);
}

} // namespace

int main() {
  check_research_output();
  check_separate_counts();
  std::cout << "q_turn_economy passed\n";
  return 0;
}
