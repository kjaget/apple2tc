// Equal research goals and harder levels (P15 T3; BalanceRules::equalGoals, levelGrowth,
// lastLevel), and with them off the original's rolls and levels.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/settlement/Settlement.hpp"
#include "BlankQuarter.hpp"
#include "Require.hpp"

namespace {

namespace settlement = eos::game::settlement;
using eos::model::Player;
using eos::model::Technology;
using eos::state::BalanceRules;
using eos::state::GameState;
using settlement::SettlementStep;

constexpr BalanceRules kOn{true, 10, 2599, 0, 0, false, false};
constexpr std::size_t kFirst = 9;
constexpr std::size_t kLast = 27;

// The generator, keeping every draw.
struct Recorder final : eos::model::RandomSource {
  eos::model::Random random;
  std::vector<std::array<std::uint32_t, 2>> draws; // ceiling, value

  std::uint32_t next(std::uint32_t ceiling, const char *) override {
    const auto value = random.draw(ceiling);
    draws.push_back({ceiling, value});
    return value;
  }
};

void step(
    GameState &state,
    SettlementStep which,
    settlement::SettlementScratch &scratch,
    eos::model::RandomSource &rng) {
  settlement::SettlementService service;
  EOS_REQUIRE(service.runStep(which, state, scratch, rng) == eos::model::MoneyError::kNone);
}

int levelOf(const Technology &technology, std::size_t p) {
  return (technology.level_letter[p] - 'A') * 100 + technology.level_progress[p];
}

void setLevel(Technology &technology, std::size_t p, int level) {
  technology.level_letter[p] = static_cast<std::uint8_t>('A' + level / 100);
  technology.level_progress[p] = static_cast<std::uint8_t>(level % 100);
}

void checkCosts() {
  std::uint64_t all = 0;
  for (int level = 0; level < 2599; ++level)
    all += settlement::levelCost(kOn, level);
  std::cout << "all steps from A 00 to Z 99: " << all << "\n";
  EOS_REQUIRE(all == 9027964);
  EOS_REQUIRE(settlement::levelCost(kOn, 299) == 1000); // C 99
  EOS_REQUIRE(settlement::levelCost(kOn, 300) == 1100); // D 00
  EOS_REQUIRE(settlement::levelCost(kOn, 400) == 1210); // E 00
  EOS_REQUIRE(settlement::levelCost(kOn, 2598) == 8936); // Z 98
  EOS_REQUIRE(settlement::levelCost(BalanceRules{}, 2598) == 1000);
}

// Technology 0 of a blank state, linked to the Solar Collector alone: `breakthroughs` give
// player 0 20 points each.
GameState oneLink(int level, std::uint16_t breakthroughs) {
  auto state = eos::checks::blankQuarterState();
  state.play.rules = kOn;
  state.technologies[0].modules[0] = kFirst;
  setLevel(state.technologies[0], 0, level);
  state.players[0].breakthroughs[0] = breakthroughs;
  return state;
}

void quarterEndLevels(GameState &state) {
  settlement::SettlementScratch scratch;
  Recorder rng;
  step(state, SettlementStep::kTechnologyLevels, scratch, rng);
}

void checkLevels() {
  // D 90 and 20 points: ten steps of 1.1 to E 00, seven of 1.21, 530 kept.
  auto state = oneLink(390, 1);
  quarterEndLevels(state);
  const auto &technology = state.technologies[0];
  EOS_REQUIRE(levelOf(technology, 0) == 407);
  EOS_REQUIRE(technology.level_part[0] == 530);
  // The part counts in the next quarter.
  state.technologies[0].level_part[0] = 1000;
  quarterEndLevels(state);
  EOS_REQUIRE(levelOf(technology, 0) == 424);
  EOS_REQUIRE(technology.level_part[0] == 430);

  // Z 98 and more than enough: Z 99, the rest lost; at Z 99 nothing rises or wraps.
  state = oneLink(2598, 60000);
  for (int quarter = 0; quarter < 3; ++quarter) {
    quarterEndLevels(state);
    EOS_REQUIRE(state.technologies[0].level_letter[0] == 'Z');
    EOS_REQUIRE(state.technologies[0].level_progress[0] == 99);
    EOS_REQUIRE(state.technologies[0].level_part[0] == 0);
  }
}

// Player 0 has `count` modules of one type researching, with the goal and tries given.
GameState researchers(const BalanceRules &rules, std::uint8_t goal, std::uint16_t count) {
  auto state = eos::checks::blankQuarterState();
  state.play.rules = rules;
  state.players[0].research_goal.fill(goal);
  state.players[0].research_count[0] = count;
  return state;
}

void checkMeans() {
  constexpr std::array<double, 4> kEnhancements{0.8, 1.44, 1.952, 2.3616};
  constexpr std::array<double, 4> kPoints{4.4, 7.6, 10.2, 12.2};
  constexpr std::uint16_t kModules = 20000;
  for (std::size_t tries = 0; tries < 4; ++tries) {
    auto state = researchers(kOn, 1, kModules);
    settlement::SettlementScratch scratch;
    scratch.research_tries[0] = static_cast<std::uint8_t>(tries);
    Recorder rng;
    step(state, SettlementStep::kResearchRolls, scratch, rng);
    const double enhancements = state.players[0].enhancements[0] / double{kModules};
    const double breakthroughs = state.players[0].breakthroughs[0] / double{kModules};
    const double points = 5 * enhancements + 20 * breakthroughs;
    std::cout << "tries " << tries << ": " << enhancements << " Enhancements, " << breakthroughs
              << " Breakthroughs, " << points << " points\n";
    EOS_REQUIRE(std::abs(enhancements / kEnhancements[tries] - 1) < 0.02);
    EOS_REQUIRE(std::abs(points / kPoints[tries] - 1) < 0.02);
    // 400 are expected, too few for 2 %: within four standard deviations.
    EOS_REQUIRE(std::abs(breakthroughs - 0.02) < 0.004);
  }
}

// Step 9 as the original has it (turn.md 4.3 step 9), for player 0's first module type.
void originalRolls(Player &player, unsigned tries, eos::model::RandomSource &rng) {
  for (std::uint16_t module = 0; module < player.research_count[0]; ++module) {
    if (player.research_goal[0] == 2) {
      bool found = false;
      for (unsigned roll = 0; roll <= tries && !found; ++roll)
        found = rng.next(100, "") < 20;
      if (found)
        ++player.breakthroughs[0];
      else if (rng.next(100, "") < 10)
        ++player.enhancements[0];
    } else if (rng.next(100, "") < 80) {
      ++player.enhancements[0];
    } else {
      for (unsigned roll = 0; roll <= tries; ++roll) {
        if (rng.next(100, "") < 10) {
          ++player.breakthroughs[0];
          break;
        }
      }
    }
  }
}

// With the fields off both goals, and with equalGoals the goal Breakthroughs, make the
// original's draws; with the fields off the levels are the original's.
void checkOriginal() {
  for (const bool equalGoals : {false, true}) {
    for (std::uint8_t goal = equalGoals ? 2 : 1; goal <= 2; ++goal) {
      for (std::size_t tries = 0; tries < 4; ++tries) {
        auto state = researchers(equalGoals ? kOn : BalanceRules{}, goal, 500);
        auto expected = state.players[0];
        settlement::SettlementScratch scratch;
        scratch.research_tries[0] = static_cast<std::uint8_t>(tries);
        Recorder rng;
        Recorder reference;
        step(state, SettlementStep::kResearchRolls, scratch, rng);
        originalRolls(expected, static_cast<unsigned>(tries), reference);
        EOS_REQUIRE(rng.draws == reference.draws);
        EOS_REQUIRE(state.players[0].enhancements[0] == expected.enhancements[0]);
        EOS_REQUIRE(state.players[0].breakthroughs[0] == expected.breakthroughs[0]);
      }
    }
  }
  // Every level adds the points as they are, past Z 99 too.
  for (int level = 0; level < 3000; level += 7) {
    auto state = oneLink(level, 13);
    state.play.rules = BalanceRules{};
    quarterEndLevels(state);
    EOS_REQUIRE(levelOf(state.technologies[0], 0) == level + 260);
    EOS_REQUIRE(state.technologies[0].level_part[0] == 0);
  }
}

// The part is saved, and a gift that raises a level sets the receiver's part to 0.
void checkSaveAndGift() {
  eos::game::Controller controller;
  eos::game::SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", eos::game::PlayerKind::kHuman};
  setup.players[1] = {"Bob", eos::game::PlayerKind::kHuman};
  setup.players[2].kind = eos::game::PlayerKind::kEmpty;
  setup.players[3].kind = eos::game::PlayerKind::kEmpty;
  // Off: the gift arrives at once. With "Rebalanced" it arrives next quarter (q_gifts).
  setup.rebalanced = false;
  EOS_REQUIRE(controller.process(setup).allowed);
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  setLevel(state.technologies[0], 0, 500);
  setLevel(state.technologies[0], 1, 10);
  state.technologies[0].level_part = {700, 800, 900, 4000000000U};
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
  EOS_REQUIRE(
      controller.game().state().technologies[0].level_part == state.technologies[0].level_part);
  EOS_REQUIRE(controller.process(eos::game::TradeTechnology{0, 1, 0}).allowed);
  const auto &technology = controller.game().state().technologies[0];
  EOS_REQUIRE(levelOf(technology, 1) > 10);
  EOS_REQUIRE(technology.level_part[1] == 0);
  EOS_REQUIRE(technology.level_part[0] == 700);
  EOS_REQUIRE(technology.level_part[2] == 900);
}

} // namespace

int main() {
  checkCosts();
  checkLevels();
  checkMeans();
  checkOriginal();
  checkSaveAndGift();
  std::cout << "q_research_rules passed\n";
  return 0;
}
