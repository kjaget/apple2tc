// Op 55's rand bound, by the original's rule and under the technology growth option (P12 T22,
// kb/notes/turn.md 4.3 step 5).
#include <array>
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
using eos::game::Command;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;

// The bounds the original asked for at New Game, in draw order (technologies 15..0), the
// same in all seven missions (observed, P12 T8: a probe on op 2F at $D701).
constexpr std::array<std::uint32_t, 16>
    kOriginalBounds{0, 50, 50, 50, 50, 250, 250, 250, 250, 250, 250, 50, 50, 50, 50, 50};

// Records the bound of every factor draw; answers a scripted value per label.
struct Recorder final : eos::model::RandomSource {
  std::uint32_t next(std::uint32_t ceiling, const char *label) override {
    const std::string_view name(label);
    if (name == "technologies:factor") {
      bounds.push_back(ceiling);
      return ceiling == 0 ? 0 : (high ? ceiling - 1 : 0);
    }
    if (name == "technologies:event" && event < events.size())
      return events[event++];
    return 0;
  }
  bool high{};
  std::array<std::uint32_t, 4> events{};
  std::size_t event{};
  std::vector<std::uint32_t> bounds;
};

std::array<std::uint8_t, 16> spreadsOf(std::size_t mission) {
  const auto state = eos::state::game_state_from_record(mission);
  std::array<std::uint8_t, 16> spreads{};
  for (std::size_t t = 0; t < spreads.size(); ++t)
    spreads[t] = state.technologies[t].spread;
  return spreads;
}

void check_new_game_bounds() {
  constexpr std::uint16_t kBase = settlement::kGrowthBase;
  constexpr std::uint8_t kRandom = 41;
  for (std::size_t mission = 0; mission < 7; ++mission) {
    const auto spreads = spreadsOf(mission);
    for (const bool own : {false, true}) {
      for (const bool high : {false, true}) {
        Recorder rng;
        rng.high = high;
        const auto factors = settlement::drawNewGameFactors(spreads, own, kBase, kRandom, rng);
        EOS_REQUIRE(rng.bounds.size() == 16);
        for (std::size_t i = 0; i < 16; ++i) {
          const std::size_t t = 15 - i;
          const std::uint32_t bound = own ? spreads[t] : kOriginalBounds[i];
          EOS_REQUIRE(rng.bounds[i] == bound);
          // v = rand(bound) + spread / 3, negated when odd.
          const std::int32_t drawn = (high && bound != 0 ? bound - 1 : 0) + spreads[t] / 3;
          const std::int32_t v = (drawn & 1) != 0 ? -drawn : drawn;
          EOS_REQUIRE(factors[t] == static_cast<std::uint32_t>(kBase + kRandom + v));
        }
      }
    }
  }
}

// Step 5's four events redraw technologies 6, 5, 15 and 0 (r = rand(96), r AND 15).
void check_quarter_bounds() {
  for (std::size_t mission = 0; mission < 7; ++mission) {
    const auto spreads = spreadsOf(mission);
    for (const bool own : {false, true}) {
      auto state = eos::checks::blankQuarterState();
      settlement::SettlementScratch scratch;
      state.play.own_technology_spread = own;
      for (std::size_t t = 0; t < 16; ++t)
        state.technologies[t].spread = spreads[t];
      Recorder rng;
      rng.events = {6, 16 + 5, 15, 0};
      (void)settlement::SettlementService{}.runStep(
          settlement::SettlementStep::kTechnologies, state, scratch, rng);
      const std::vector<std::uint32_t> expected = own
          ? std::vector<std::uint32_t>{spreads[6], spreads[5], spreads[15], spreads[0]}
          : std::vector<std::uint32_t>(4, spreads[0]); // technology 0, loaded last
      EOS_REQUIRE(rng.bounds == expected);
      EOS_REQUIRE(spreads[0] == 20 && spreads[5] == 50 && spreads[6] == 250);
    }
  }
}

SetupGame make(std::size_t mission, bool own) {
  SetupGame setup;
  setup.mission = mission;
  setup.players[0] = {"Ann", PlayerKind::kHuman};
  setup.players[1] = {"Bob", PlayerKind::kComputer};
  setup.players[2].kind = PlayerKind::kEmpty;
  setup.players[3].kind = PlayerKind::kEmpty;
  const auto flags = eos::game::missionRuleDefaults(mission);
  setup.shuttles = flags.shuttles;
  setup.sponsors = flags.sponsors;
  setup.ads = flags.ads;
  setup.seed = 4711;
  setup.ownTechnologySpread = own;
  return setup;
}

bool sameFactors(const eos::state::GameState &a, const eos::state::GameState &b) {
  for (std::size_t t = 0; t < 16; ++t)
    if (a.technologies[t].growth_factor != b.technologies[t].growth_factor)
      return false;
  return true;
}

// The same seed under both rules: the same generator steps, other factors.
void check_same_draws() {
  for (std::size_t mission = 0; mission < 7; ++mission) {
    Controller original, own;
    EOS_REQUIRE(original.process(Command{make(mission, false)}));
    EOS_REQUIRE(own.process(Command{make(mission, true)}));
    const auto &a = original.game().state();
    const auto &b = own.game().state();
    EOS_REQUIRE(!a.play.own_technology_spread && b.play.own_technology_spread);
    EOS_REQUIRE(a.random.state() == b.random.state());
    EOS_REQUIRE(!sameFactors(a, b));

    struct Draws final : eos::model::RandomSource {
      explicit Draws(eos::model::Random r) : random(r) {}
      std::uint32_t next(std::uint32_t ceiling, const char *) override {
        return random.draw(ceiling);
      }
      eos::model::Random random;
    } rngA(a.random), rngB(b.random);
    auto stateA = a;
    auto stateB = b;
    EOS_REQUIRE(!stateA.play.own_technology_spread && stateB.play.own_technology_spread);
    settlement::SettlementScratch scratchA, scratchB;
    settlement::SettlementService service;
    (void)service.runStep(settlement::SettlementStep::kTechnologies, stateA, scratchA, rngA);
    (void)service.runStep(settlement::SettlementStep::kTechnologies, stateB, scratchB, rngB);
    EOS_REQUIRE(rngA.random.state() == rngB.random.state());
  }
}

void check_option_kept() {
  for (const bool own : {false, true}) {
    Controller controller;
    EOS_REQUIRE(controller.process(Command{make(2, own)}));
    const auto start = controller.save();
    EOS_REQUIRE(static_cast<bool>(start));
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    EOS_REQUIRE(controller.game().state().play.own_technology_spread == own);
    const auto saved = controller.save();
    Controller other;
    EOS_REQUIRE(static_cast<bool>(other.load(saved.blob)));
    EOS_REQUIRE(other.game().state().play.own_technology_spread == own);
    EOS_REQUIRE(other.save().blob == saved.blob);
    EOS_REQUIRE(controller.restart());
    EOS_REQUIRE(controller.game().state().play.own_technology_spread == own);
    EOS_REQUIRE(controller.save().blob == start.blob);
  }
}

// The floor of the growth option. A factor of 10000 adds 0.1 per growth pass, 1.3 per quarter.
void check_floor() {
  // demand and factor before the step, the factor after it with the option
  struct Case {
    std::uint32_t demand, factor, floored;
  };
  constexpr std::array<Case, 6> kCases{{
      {500, 9000, 9260}, // falling, below 100.0
      {500, 9900, 10100}, // capped
      {500, 10200, 10200}, // above the cap: unchanged
      {986, 10000, 10100}, // ends at 99.9
      {987, 10000, 10000}, // ends at 100.0
      {8000, 9000, 9000}, // falling, ends far above 100.0
  }};
  for (const bool own : {false, true}) {
    for (const auto &test : kCases) {
      auto state = eos::checks::blankQuarterState();
      state.play.own_technology_spread = own;
      auto &technology = state.technologies[1]; // the scripted events redraw technology 0
      technology.demand = test.demand;
      technology.growth_factor = test.factor;
      settlement::SettlementScratch scratch;
      Recorder rng;
      (void)settlement::SettlementService{}.runStep(
          settlement::SettlementStep::kTechnologies, state, scratch, rng);
      // A rising technology is braked by the original's rule too; these stay below that.
      EOS_REQUIRE(technology.growth_factor == (own ? test.floored : test.factor));
    }

    // A falling technology turns upward under the option and keeps falling without it.
    auto state = eos::checks::blankQuarterState();
    state.play.own_technology_spread = own;
    auto &technology = state.technologies[1];
    technology.demand = 900;
    technology.growth_factor = 9000;
    std::uint32_t before = 0;
    for (int quarter = 0; quarter < 6; ++quarter) {
      before = technology.demand;
      settlement::SettlementScratch scratch;
      Recorder rng;
      (void)settlement::SettlementService{}.runStep(
          settlement::SettlementStep::kTechnologies, state, scratch, rng);
    }
    EOS_REQUIRE((technology.demand > before) == own);
  }
}

} // namespace

int main() {
  check_floor();
  check_new_game_bounds();
  check_quarter_bounds();
  check_same_draws();
  check_option_kept();
  std::cout << "technology spread: New Game and step 5 bounds of both rules, 7 missions\n";
  return 0;
}
