// Upkeep and prices that can fall (settlement step 13 with rules.fallChance): the shares of rises
// and falls, the floor, the news sentences, the original's rule with the field off, and a save and
// load between two quarters.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/events/Events.hpp"
#include "../game/queries/News.hpp"
#include "../game/settlement/Settlement.hpp"
#include "../model/Random.hpp"
#include "../state/Rebalanced.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::Megacredits;
using eos::state::GameState;
namespace events = eos::game::events;
namespace settlement = eos::game::settlement;
namespace q = eos::game::queries;

constexpr std::size_t kPriced = 39; // step 13: modules 38..0
constexpr int kQuarters = 4000;

Megacredits ticks(std::uint32_t value) {
  return Megacredits::from_ticks_unchecked(value);
}

// Answers the draws with `answer(label)` and records them.
template <typename Answer>
struct Recorder final : eos::model::RandomSource {
  Answer answer;
  std::vector<std::pair<std::uint32_t, std::uint32_t>> draws; // ceiling, result
  explicit Recorder(Answer a) : answer(std::move(a)) {}
  std::uint32_t next(std::uint32_t ceiling, const char *label) override {
    const std::uint32_t result = answer(ceiling, std::string(label));
    draws.emplace_back(ceiling, result);
    return result;
  }
};

void priceStep(GameState &state, eos::model::RandomSource &rng) {
  settlement::SettlementScratch scratch;
  EOS_REQUIRE(
      settlement::SettlementService{}.runStep(
          settlement::SettlementStep::kPriceRises, state, scratch, rng) ==
      eos::model::MoneyError::kNone);
}

GameState rebalancedState() {
  auto state = eos::state::game_state_from_record(0);
  state.play.rebalanced = true;
  eos::state::applyRebalanced(state);
  return state;
}

void checkShares() {
  auto start = rebalancedState();
  for (auto &module : start.module_definitions) {
    module.operating_cost = module.first_operating_cost = ticks(700);
    module.purchase_price = module.first_purchase_price = ticks(700);
  }
  eos::model::Random rng;
  std::array<std::size_t, 4> counts{}; // upkeep up, down, price up, down
  for (int quarter = 0; quarter < kQuarters; ++quarter) {
    auto state = start; // every value well above its floor again
    priceStep(state, rng);
    for (std::size_t m = 0; m < kPriced; ++m) {
      const auto &module = state.module_definitions[m];
      counts[0] += module.operating_cost.ticks() > 700;
      counts[1] += module.operating_cost.ticks() < 700;
      counts[2] += module.purchase_price.ticks() > 700;
      counts[3] += module.purchase_price.ticks() < 700;
    }
  }
  const double tries = static_cast<double>(kQuarters) * kPriced;
  std::cout << "shares over " << kQuarters << " quarters, %:";
  for (const auto count : counts) {
    const double share = 100.0 * static_cast<double>(count) / tries;
    std::cout << ' ' << share;
    EOS_REQUIRE(share >= 4.5 && share <= 5.5);
  }
  std::cout << " (upkeep up, down, price up, down)\n";
}

void checkFloor() {
  auto state = rebalancedState();
  const auto first = state;
  eos::model::Random rng;
  std::size_t atFloor = 0;
  const auto require = [&](Megacredits now, Megacredits atNewGame) {
    EOS_REQUIRE(std::uint64_t{now.ticks()} * 2 >= atNewGame.ticks());
    atFloor += atNewGame.ticks() != 0 && now.ticks() == (atNewGame.ticks() + 1) / 2;
  };
  for (int quarter = 0; quarter < kQuarters; ++quarter) {
    state.news.clear();
    priceStep(state, rng);
    for (std::size_t m = 0; m < kPriced; ++m) {
      require(
          state.module_definitions[m].operating_cost, first.module_definitions[m].operating_cost);
      require(
          state.module_definitions[m].purchase_price, first.module_definitions[m].purchase_price);
    }
  }
  EOS_REQUIRE(atFloor != 0);
  std::cout << "floor: no value below half of its first one; " << atFloor
            << " times a value stood at it\n";

  // At the floor, a fall changes nothing: no news, and no sentence is drawn.
  auto low = rebalancedState();
  for (auto &module : low.module_definitions) {
    module.first_operating_cost = module.first_purchase_price = ticks(101);
    module.operating_cost = module.purchase_price = ticks(51);
  }
  Recorder falls(
      [](std::uint32_t ceiling, const std::string &) { return ceiling == 100 ? 95U : 0U; });
  priceStep(low, falls);
  EOS_REQUIRE(low.news.empty());
  EOS_REQUIRE(falls.draws.size() == 4 * kPriced); // r and the factor, twice
  for (const auto &module : low.module_definitions)
    EOS_REQUIRE(module.operating_cost == ticks(51) && module.purchase_price == ticks(51));
}

// Each of the 16 sentences once, from the draws of step 13 to the News page.
void checkSentences() {
  SetupGame setup;
  setup.mission = 0;
  setup.rebalanced = true;
  setup.players[0] = {"Player 1", PlayerKind::kHuman, {}};
  setup.players[1] = {"Player 2", PlayerKind::kHuman, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));

  const std::array<std::string, 16> sentences{
      "",
      "",
      "",
      "", // the original's four of each type, compared by their endings
      "EOS Central lowered the operating cost for the ",
      "better logistics have lowered the operating cost for the ",
      "lower supply charges brought down the operating cost for the ",
      "simpler maintenance reduced the cost of the ",
      "",
      "",
      "",
      "",
      "EOS Central announced a price cut for the ",
      "TMasters Inc, builders of station modules, lowered the price for the ",
      "lower raw material costs from Clipper Mill Alloys reduced the price for the ",
      "Hopkins Construction announced a price cut for the "};
  std::map<std::string, int> seen;
  for (std::uint32_t c = 0; c < 8; ++c) {
    GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
    state.news.clear();
    // Module 26 alone, upkeep and price.
    std::size_t module = 39;
    const bool fall = c >= 4;
    Recorder rng([&](std::uint32_t ceiling, const std::string &label) -> std::uint32_t {
      if (label == "price-rises:op-cost")
        --module;
      if (ceiling == 100)
        return module != 26 ? 50 : fall ? 95 : 0;
      return label.find("sentence") != std::string::npos ? c % 4 : 0;
    });
    priceStep(state, rng);
    EOS_REQUIRE(state.news.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
      const std::uint8_t type = static_cast<std::uint8_t>(5 + i);
      EOS_REQUIRE(state.news[i].opaque[1] == type && state.news[i].opaque[3] == c);
      std::array<std::uint8_t, 7> item{};
      std::copy(state.news[i].opaque.begin(), state.news[i].opaque.end(), item.begin());
      item[0] = 0; // the body alone, without who and when
      const auto saved = eos::state::save(state);
      EOS_REQUIRE(static_cast<bool>(saved));
      EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
      const auto lines = q::newsSentence(controller.game(), item);
      EOS_REQUIRE(lines.size() == 1);
      const auto &definition = controller.game().state().module_definitions[26];
      const auto value = (i == 0 ? definition.operating_cost : definition.purchase_price).ticks();
      const std::string tail = "Building Platform module to " + std::to_string(value / 10) + "." +
          std::to_string(value % 10) + ".";
      const auto &text = lines.front();
      EOS_REQUIRE(text.size() > tail.size());
      EOS_REQUIRE(text.compare(text.size() - tail.size(), tail.size(), tail) == 0);
      const auto &want = sentences[8 * i + c];
      if (!want.empty())
        EOS_REQUIRE(text == want + tail);
      ++seen[text.substr(0, text.size() - tail.size())];
      std::cout << "  " << static_cast<int>(type) << '/' << c << ": " << text << '\n';
    }
  }
  EOS_REQUIRE(seen.size() == 16);
  for (const auto &entry : seen)
    EOS_REQUIRE(entry.second == 1);
}

// Step 13 as it was before the falls (commit 7619048).
void originalRule(GameState &state, eos::model::RandomSource &rng) {
  const auto raised = [&](Megacredits price, std::uint32_t base) {
    const std::uint64_t factor = base + rng.next(1000, "factor");
    return ticks(static_cast<std::uint32_t>(price.ticks() * factor / 10000U));
  };
  const auto news = [&](std::uint8_t type, std::size_t m) {
    const auto sentence = rng.next(4, "sentence");
    (void)events::EventService::queue_news(
        state.news,
        type,
        static_cast<std::uint8_t>(m),
        static_cast<std::uint8_t>(sentence),
        events::kNewsRandomField,
        events::kNewsRandomField,
        rng);
  };
  for (std::size_t m = kPriced; m-- > 0;) {
    auto &prices = state.module_definitions[m];
    prices.operating_cost_last = prices.operating_cost;
    if (rng.next(100, "op-cost") < 5) {
      prices.operating_cost = raised(prices.operating_cost, 12000);
      news(events::kNewsOpCostRise, m);
    }
    if (rng.next(100, "cost") < 5) {
      prices.purchase_price = raised(prices.purchase_price, 11000);
      news(events::kNewsCostRise, m);
    }
  }
}

void checkFieldOff() {
  auto state = eos::state::game_state_from_record(0);
  EOS_REQUIRE(state.play.rules.fallChance == 0);
  auto reference = state;
  eos::model::Random first;
  eos::model::Random second;
  Recorder a([&](std::uint32_t ceiling, const std::string &) { return first.draw(ceiling); });
  Recorder b([&](std::uint32_t ceiling, const std::string &) { return second.draw(ceiling); });
  std::size_t draws = 0;
  // 60 quarters: more and the rises outgrow the game's money.
  for (int quarter = 0; quarter < 60; ++quarter) {
    state.news.clear();
    reference.news.clear();
    a.draws.clear();
    b.draws.clear();
    priceStep(state, a);
    originalRule(reference, b);
    EOS_REQUIRE(a.draws == b.draws);
    draws += a.draws.size();
    EOS_REQUIRE(state.news.size() == reference.news.size());
    for (std::size_t i = 0; i < state.news.size(); ++i)
      EOS_REQUIRE(state.news[i].opaque == reference.news[i].opaque);
    for (std::size_t m = 0; m < state.module_definitions.size(); ++m) {
      const auto &x = state.module_definitions[m];
      const auto &y = reference.module_definitions[m];
      EOS_REQUIRE(x.operating_cost == y.operating_cost);
      EOS_REQUIRE(x.operating_cost_last == y.operating_cost_last);
      EOS_REQUIRE(x.purchase_price == y.purchase_price);
    }
  }
  std::cout << "field off: " << draws << " draws and the costs as the old rule's\n";
}

void checkSaveLoad() {
  SetupGame setup;
  setup.mission = 6;
  setup.rebalanced = true;
  setup.players[0] = {"Player 1", PlayerKind::kHuman, {}};
  setup.players[1] = {"Player 2", PlayerKind::kComputer, {}};
  setup.players[2] = {"", PlayerKind::kEmpty, {}};
  setup.players[3] = {"", PlayerKind::kEmpty, {}};
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  std::size_t falls = 0;
  for (int quarter = 0; quarter < 30; ++quarter) {
    const auto saved = controller.save();
    EOS_REQUIRE(static_cast<bool>(saved));
    Controller loaded;
    EOS_REQUIRE(static_cast<bool>(loaded.load(saved.blob)));
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
    EOS_REQUIRE(loaded.process(Command{NextQuarter{}}));
    EOS_REQUIRE(controller.save().blob == loaded.save().blob);
    for (const auto &item : controller.game().state().news)
      falls += (item.opaque[1] == 5 || item.opaque[1] == 6) && item.opaque[3] >= 4;
  }
  EOS_REQUIRE(falls != 0);
  std::cout << "save and load: 30 quarters the same, with " << falls << " falls in the news\n";
}

} // namespace

int main() {
  checkShares();
  checkFloor();
  checkSentences();
  checkFieldOff();
  checkSaveLoad();
  std::cout << "q_costs passed\n";
  return 0;
}
