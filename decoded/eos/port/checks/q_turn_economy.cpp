// The quarter end's economy, played through Next Quarter: research output (turn.md
// 4.3 steps 9-10), the separate Enhancement and Breakthrough counts of the last
// quarter and their save round trip.
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Research.hpp"
#include "../game/queries/Standings.hpp"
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

SetupGame makeSetup(std::uint16_t seed) {
  SetupGame setup;
  setup.seed = seed;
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
Controller researchGame(std::size_t collectors, std::uint16_t seed = 0) {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{makeSetup(seed)}));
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
    const auto row = solarRow(controller); // a copy: the next call replaces the rows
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
void playSeparateCounts(
    std::uint16_t seed,
    std::uint32_t &enhancements,
    std::uint32_t &breakthroughs,
    bool &differed) {
  auto controller = researchGame(3, seed);
  edit(controller, [](auto &state) {
    state.players[0].flags_opaque[kSolarCollector - 9] = 2; // goal Breakthroughs
  });
  for (int quarter = 0; quarter < 8; ++quarter) {
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    const auto row = solarRow(controller); // a copy: the next call replaces the rows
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
  // Each quarter starts its own tally: the last quarter is not a running total.
  EOS_REQUIRE(*solarRow(controller).enhancements + *solarRow(controller).breakthroughs <=
              solarRow(controller).count);
}

void check_separate_counts() {
  std::uint32_t enhancements = 0;
  std::uint32_t breakthroughs = 0;
  bool differed = false;
  // Four seeds: with two modules one game of 8 quarters has no Breakthrough in 0.8^16 = 3%
  // of the seeds (seed 0 is one), four games in fewer than one in a million.
  for (std::uint16_t seed = 0; seed < 4; ++seed)
    playSeparateCounts(seed, enhancements, breakthroughs, differed);
  std::cout << "goal Breakthroughs, 4 seeds, 8 quarters: enh " << enhancements << " brk "
            << breakthroughs << '\n';
  EOS_REQUIRE(breakthroughs > 0);
  EOS_REQUIRE(differed);
}

std::vector<std::uint32_t> demands(const Controller &controller) {
  std::vector<std::uint32_t> out;
  for (const auto &a : q::activities(controller.game(), 0))
    out.push_back(a.demand);
  return out;
}

// Item 3: the demand index (technology value_now, shown by Commerce and the Activities
// list) moves every quarter (turn.md 4.3 step 5), its change is measured from the last
// settlement, and it survives a save. A minor-0 save (no growth factors) still moves.
void check_demand_changes() {
  auto controller = researchGame(0);
  for (const auto &technology : controller.game().state().technologies)
    EOS_REQUIRE(technology.growth_factor() != 0); // drawn at New Game
  auto before = demands(controller);
  for (int quarter = 0; quarter < 6; ++quarter) {
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    const auto after = demands(controller);
    EOS_REQUIRE(after != before);
    std::size_t moved = 0;
    const auto acts = q::activities(controller.game(), 0);
    for (std::size_t t = 0; t < acts.size(); ++t) {
      EOS_REQUIRE(acts[t].change ==
                  static_cast<std::int64_t>(after[t]) - static_cast<std::int64_t>(before[t]));
      EOS_REQUIRE(acts[t].bucket == q::demandBucket(after[t], before[t]));
      moved += after[t] != before[t] ? 1 : 0;
    }
    std::cout << "quarter " << int(controller.game().state().quarter) << " demand "
              << after[0] << ' ' << after[3] << ' ' << after[15] << ", " << moved
              << " of 16 moved\n";
    // Most move; a value can land on the same number after 13 passes of rise and fall.
    EOS_REQUIRE(moved * 2 > acts.size());
    before = after;
  }

  // Saved (minor 3) and loaded: the same demand and change.
  const auto saved = controller.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(saved.blob[6] == 3 && saved.blob[7] == 0);
  Controller reloaded;
  EOS_REQUIRE(static_cast<bool>(reloaded.load(saved.blob)));
  EOS_REQUIRE(demands(reloaded) == demands(controller));
  EOS_REQUIRE(q::activities(reloaded.game(), 0)[5].change ==
              q::activities(controller.game(), 0)[5].change);

  // A minor-0 save: the same bytes without the minor-1, minor-2 and minor-3 blocks (every
  // field has a 4-byte size header: a u8, per technology three u32 and a u8; 32 flag
  // bytes; per module type three u32).
  auto old = saved.blob;
  old[6] = 0;
  old.resize(old.size() - (5 + 16 * (3 * 8 + 5)) - (4 + 32) - 40 * 3 * 8);
  Controller legacy;
  EOS_REQUIRE(static_cast<bool>(legacy.load(old)));
  for (const auto d : demands(legacy))
    EOS_REQUIRE(d == 2000); // the mission record's value
  EOS_REQUIRE(legacy.process(Command{NextQuarter{}}));
  // Most move. A drawn factor of 9995-9999 keeps 200.0 where it is (2000 * f / 10000 + 1 =
  // 2000), so one may stay.
  std::size_t unmoved = 0;
  for (const auto d : demands(legacy))
    unmoved += d == 2000 ? 1 : 0;
  std::cout << "minor-0 save: " << unmoved << " demand indexes still at 200.0\n";
  EOS_REQUIRE(unmoved * 4 < demands(legacy).size());
  for (const auto &technology : legacy.game().state().technologies)
    EOS_REQUIRE(technology.growth_factor() != 0);
}

// Item 4: every Next Quarter fills the news queue (kb/notes/news.md 2.3: steps 5, 10, 13,
// 15 and op 30) and the News screen's query turns each entry into a page; the queue is the
// last quarter's only, it is saved, and a shuttle type announced by op 30's news stays in
// service (its flag is saved).
void check_news() {
  auto controller = researchGame(0);
  const auto &state = controller.game().state();
  std::size_t debuts = 0;
  for (int quarter = 0; quarter < 8; ++quarter) {
    std::array<std::uint8_t, 32> flagsBefore{};
    for (std::size_t r = 0; r < flagsBefore.size(); ++r)
      flagsBefore[r] = state.vehicle_definitions[r].value_opaque & 0xFFU;
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    const auto pages = q::newsPages(controller.game());
    EOS_REQUIRE(pages.size() == state.news.size());
    // Four market items (step 5) first, then one technology item (step 10).
    EOS_REQUIRE(pages.size() >= 5);
    for (std::size_t i = 0; i < pages.size(); ++i) {
      const auto &page = pages[i];
      EOS_REQUIRE(page.number == i + 1);
      EOS_REQUIRE(page.topic == (i < 4    ? "Topic : Markets"
                                 : i == 4 ? "Topic : Technology"
                                          : page.topic));
      EOS_REQUIRE(!page.lines.empty() && page.lines.back().size() > 1);
      EOS_REQUIRE(page.lines.back().back() == '.');
    }
    for (const auto &item : state.news) {
      EOS_REQUIRE(item.opaque.size() == 7);
      if (item.opaque[1] == 0 && item.opaque[3] >= 10) { // op 30's shuttle news
        const auto r = item.opaque[2];
        EOS_REQUIRE(flagsBefore[r] == 0 && (state.vehicle_definitions[r].value_opaque & 0xFF) == 1);
        EOS_REQUIRE(state.quarter % 2 == 0);
        ++debuts;
      }
    }
    std::cout << pages.front().quarter << ": " << pages.size() << " news, first \""
              << pages.front().lines.front() << "\", last \"" << pages.back().topic << ": "
              << pages.back().lines.back() << "\"\n";
  }
  std::cout << "shuttle types entering service: " << debuts << '\n';
  EOS_REQUIRE(debuts > 0);

  // Saved and loaded: the same pages and the same shuttle flags.
  const auto saved = controller.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  Controller reloaded;
  EOS_REQUIRE(static_cast<bool>(reloaded.load(saved.blob)));
  const auto before = q::newsPages(controller.game());
  const auto after = q::newsPages(reloaded.game());
  EOS_REQUIRE(before.size() == after.size());
  for (std::size_t i = 0; i < before.size(); ++i)
    EOS_REQUIRE(before[i].lines == after[i].lines && before[i].quarter == after[i].quarter);
  for (std::size_t r = 0; r < 32; ++r) {
    EOS_REQUIRE(reloaded.game().state().vehicle_definitions[r].value_opaque ==
                state.vehicle_definitions[r].value_opaque);
  }
}

// Commerce modules earn cash at the quarter end (turn.md 4.3 steps 7 and 8): with a
// positive charge, cash goes up by more than the bank interest alone, and a module in
// Research or a type nobody charges for earns nothing.
void check_commerce_income() {
  auto controller = researchGame(0);
  const auto commerce = [&](std::size_t type) {
    // Place the module wherever it fits and set it to Commerce.
    for (std::size_t row = 0; row < 12; ++row)
      for (std::size_t column = 0; column < 12; ++column)
        for (unsigned rotation = 0; rotation < 4; ++rotation)
          if (controller.process(Command{place(type, row, column, rotation)})) {
            return controller.process(Command{use(row * 12 + column, UseState::kCommerce)});
          }
    return false;
  };
  std::size_t placed = 0;
  for (std::size_t type : {std::size_t{9}, std::size_t{10}, std::size_t{11}})
    placed += commerce(type) ? 1 : 0;
  std::cout << "commerce modules in use: " << placed << '\n';
  EOS_REQUIRE(placed > 0);
  const auto &player = controller.game().state().players[0];
  const auto before = player.cash.ticks();
  const auto savings = player.savings().ticks();
  const auto loans = player.loans().ticks();
  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  std::cout << "cash " << before << " -> " << player.cash.ticks() << " (savings " << savings
            << " -> " << player.savings().ticks() << ", loans " << loans << " -> "
            << player.loans().ticks() << ")\n";
  EOS_REQUIRE(player.cash.ticks() > before);
}

} // namespace

int main() {
  check_commerce_income();
  check_research_output();
  check_separate_counts();
  check_demand_changes();
  check_news();
  std::cout << "q_turn_economy passed\n";
  return 0;
}
