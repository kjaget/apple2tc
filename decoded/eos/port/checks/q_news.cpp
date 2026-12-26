// The news queue and the EOS News text (kb/notes/news.md): queue_news's draws and their
// order, the 61-item capacity, the generators of the settlement in queue order, and the
// sentence of each type against the outputs the original produced (news.md section 6).
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/events/Events.hpp"
#include "../game/queries/News.hpp"
#include "../game/settlement/Settlement.hpp"
#include "BlankQuarter.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::PlayerKind;
using eos::game::SetupGame;
namespace events = eos::game::events;
namespace settlement = eos::game::settlement;
namespace q = eos::game::queries;
using Bytes = std::array<std::uint8_t, 7>;

// Answers each draw from a script (then 0) or a rule, and records the ceilings.
struct ScriptRng final : eos::model::RandomSource {
  std::vector<std::uint32_t> script;
  std::function<std::uint32_t(std::uint32_t, const std::string &)> rule;
  std::vector<std::uint32_t> ceilings;
  std::vector<std::string> labels;
  std::size_t next_{};

  std::uint32_t next(std::uint32_t ceiling, const char *label) override {
    ceilings.push_back(ceiling);
    labels.emplace_back(label);
    if (next_ < script.size())
      return script[next_++];
    return rule ? rule(ceiling, label) : 0;
  }
};

Bytes bytesOf(const eos::model::NewsItem &item) {
  Bytes bytes{};
  EOS_REQUIRE(item.opaque.size() == bytes.size());
  std::copy(item.opaque.begin(), item.opaque.end(), bytes.begin());
  return bytes;
}

Bytes last(const events::NewsQueue &queue) {
  EOS_REQUIRE(!queue.empty());
  return bytesOf(queue.back());
}

// news.md 2.2: draws and bytes, against items of the observed queue (section 6).
void check_queue_news() {
  struct Case {
    std::uint8_t type, b, c, d, e;
    std::vector<std::uint32_t> script;
    std::vector<std::uint32_t> ceilings;
    Bytes bytes;
  };
  const std::vector<Case> cases{
      // Item 1: type 8, d = rand(16) + 16, e = rand(8), last = rand(4).
      {8,
       6,
       2,
       0x64,
       0x64,
       {5, 5, 5, 1},
       {6, 16, 8, 4},
       {0x05, 0x08, 0x06, 0x02, 0x15, 0x05, 0x01}},
      // Item 5: type 1, d not raised.
      {1,
       4,
       2,
       0x64,
       0x64,
       {0, 4, 4, 0},
       {6, 16, 8, 4},
       {0x00, 0x01, 0x04, 0x02, 0x04, 0x04, 0x00}},
      // Item 6: type 5, raw d 11 >= 8, so last = 2 + 4.
      {5,
       0x1A,
       2,
       0x64,
       0x64,
       {3, 11, 6, 2},
       {6, 16, 8, 4},
       {0x03, 0x05, 0x1A, 0x02, 0x1B, 0x06, 0x06}},
      // Item 9: type 0 has no form draw; raw d 9, last 1 + 4.
      {0, 5, 8, 0x64, 0x64, {9, 7, 1}, {16, 8, 4}, {0x00, 0x00, 0x05, 0x08, 0x09, 0x07, 0x05}},
      // The poked type 4 item: d and e given, only last is drawn.
      {4, 0x23, 0x49, 0, 25, {0}, {4}, {0x00, 0x04, 0x23, 0x49, 0x00, 0x19, 0x00}},
      // The quirk: 100 points is $64 and draws rand(8); station 100 draws rand(16).
      {3, 0x20, 1, 0x64, 100, {12, 3, 0}, {16, 8, 4}, {0x00, 0x03, 0x20, 0x01, 0x0C, 0x03, 0x04}},
  };
  for (const auto &test : cases) {
    events::NewsQueue queue;
    ScriptRng rng;
    rng.script = test.script;
    EOS_REQUIRE(
        events::EventService::queue_news(queue, test.type, test.b, test.c, test.d, test.e, rng));
    EOS_REQUIRE(rng.ceilings == test.ceilings);
    EOS_REQUIRE(last(queue) == test.bytes);
  }
  // Step 4's call: 62 04 (P<<4 | L) n owner pts.
  {
    events::NewsQueue queue;
    ScriptRng rng;
    EOS_REQUIRE(
        events::EventService::queue_mission_points_news(queue, true, 2, 3, 0x49, 0, 25, rng));
    EOS_REQUIRE(rng.ceilings == std::vector<std::uint32_t>{4});
    EOS_REQUIRE(last(queue) == (Bytes{0x00, 0x04, 0x23, 0x49, 0x00, 0x19, 0x00}));
  }
  // Capacity: 61 items; the 62nd is refused before any draw.
  {
    events::NewsQueue queue;
    ScriptRng rng;
    for (std::size_t i = 0; i < 61; ++i)
      EOS_REQUIRE(events::EventService::queue_news(queue, 8, 0, 0, 0x64, 0x64, rng));
    EOS_REQUIRE(queue.size() == 61 && events::kNewsCapacity == 61);
    const auto draws = rng.ceilings.size();
    EOS_REQUIRE(draws == 61 * 4);
    EOS_REQUIRE(!events::EventService::queue_news(queue, 8, 0, 0, 0x64, 0x64, rng));
    EOS_REQUIRE(!events::EventService::queue_news(queue, 0, 0, 0, 0x64, 0x64, rng));
    EOS_REQUIRE(rng.ceilings.size() == draws && queue.size() == 61);
  }
  std::cout << "queue_news: draw order and bytes of " << cases.size()
            << " items, capacity 61 with no draws when full\n";
}

// Op 55's trend (news.md 2.3 notes): q = 2v / spread, negated when v is odd.
void check_trend() {
  struct Case {
    std::uint8_t spread;
    std::uint32_t drawn;
    std::uint8_t c; // q + 2
  };
  // v = drawn + spread / 3 (10 for 30): 18 -> q 1; 19 (odd) -> q -1; 10 -> 0; 39 -> -2.
  for (const auto &test : std::vector<Case>{{30, 8, 3}, {30, 9, 1}, {30, 0, 2}, {30, 29, 0}}) {
    ScriptRng rng;
    rng.script = {test.drawn};
    const auto draw = settlement::drawGrowth(test.spread, test.spread, 9970, 0, rng);
    EOS_REQUIRE(static_cast<std::uint8_t>(draw.trend + 2) == test.c);
  }
}

// A settlement with every draw 0 except the named labels: the queue order and the draws.
eos::state::GameState baseState() {
  auto state = eos::checks::blankQuarterState();
  for (auto &technology : state.technologies)
    technology.spread = 30;
  return state;
}

std::vector<std::uint8_t> types(const events::NewsQueue &queue) {
  std::vector<std::uint8_t> out;
  for (std::size_t i = 0; i < queue.size(); ++i)
    out.push_back(queue[i].opaque[1]);
  return out;
}

void check_settlement_order() {
  // All draws 0: step 5 four market items, step 10 one technology item, step 13 both rises
  // of modules 38, 37, ... until the queue is full (5 + 2 x 28 = 61), then no news draws.
  {
    auto state = baseState();
    for (std::size_t m = 0; m < 40; ++m) {
      state.module_definitions[m].purchase_price =
          eos::model::Megacredits::from_ticks_unchecked(700);
      state.module_definitions[m].operating_cost =
          eos::model::Megacredits::from_ticks_unchecked(30);
    }
    ScriptRng rng;
    struct Marks final : settlement::SettlementObserver {
      ScriptRng *rng{};
      std::vector<std::pair<settlement::SettlementStep, std::size_t>> at;
      void settlementStep(settlement::SettlementStep step) override {
        at.emplace_back(step, rng->ceilings.size());
      }
    } marks;
    marks.rng = &rng;
    settlement::SettlementScratch scratch;
    settlement::SettlementService(&marks).settleQuarter(state, scratch, rng);
    EOS_REQUIRE(state.news.size() == 61);
    const auto t = types(state.news);
    for (std::size_t i = 0; i < 4; ++i)
      EOS_REQUIRE(t[i] == 8);
    EOS_REQUIRE(t[4] == 1);
    for (std::size_t i = 5; i < 61; ++i)
      EOS_REQUIRE(t[i] == (i % 2 == 1 ? 5 : 6));
    EOS_REQUIRE(state.news[5].opaque[2] == 38 && state.news[6].opaque[2] == 38);
    EOS_REQUIRE(state.news[60].opaque[2] == 11 && state.news[60].opaque[1] == 6);
    // Step 5: rand(96), op 55's rand(spread), the four news draws; four passes.
    std::size_t begin = 0, end = 0;
    for (std::size_t i = 0; i < marks.at.size(); ++i) {
      if (marks.at[i].first == settlement::SettlementStep::kTechnologies) {
        begin = marks.at[i].second;
        end = marks.at[i + 1].second;
      }
    }
    std::vector<std::uint32_t> step5(rng.ceilings.begin() + begin, rng.ceilings.begin() + end);
    std::vector<std::uint32_t> expected5;
    for (int pass = 0; pass < 4; ++pass)
      expected5.insert(expected5.end(), {96, 30, 6, 16, 8, 4});
    EOS_REQUIRE(step5 == expected5);
    // Step 13: modules 38-11 with both news (14 draws each), then the queue is full and
    // modules 10-0 make only their rise draws (6 each).
    for (std::size_t i = 0; i < marks.at.size(); ++i) {
      if (marks.at[i].first == settlement::SettlementStep::kPriceRises) {
        begin = marks.at[i].second;
        end = marks.at[i + 1].second;
      }
    }
    std::vector<std::uint32_t> step13(rng.ceilings.begin() + begin, rng.ceilings.begin() + end);
    std::vector<std::uint32_t> expected13;
    for (int m = 38; m >= 0; --m) {
      const std::vector<std::uint32_t> news{6, 16, 8, 4};
      expected13.insert(expected13.end(), {100, 1000, 4});
      if (m >= 11)
        expected13.insert(expected13.end(), news.begin(), news.end());
      expected13.insert(expected13.end(), {100, 1000, 4});
      if (m >= 11)
        expected13.insert(expected13.end(), news.begin(), news.end());
    }
    EOS_REQUIRE(step13 == expected13);
    // The rises with rand(1000) = 0: op_cost x 1.2, cost x 1.1; op_cost_last is the old one.
    EOS_REQUIRE(state.module_definitions[38].operating_cost.ticks() == 36);
    EOS_REQUIRE(state.module_definitions[38].operating_cost_last.ticks() == 30);
    EOS_REQUIRE(state.module_definitions[38].purchase_price.ticks() == 770);
    EOS_REQUIRE(state.module_definitions[39].purchase_price.ticks() == 700); // m = 38..0 only
    std::cout << "settlement: " << step5.size() << " step-5 draws, " << step13.size()
              << " step-13 draws, queue full at 61\n";
  }

  // Step 13 with rand(100) >= 5: no rise, no news; the Space Colony rise of the capture
  // (70.0 -> 82.1 with rand(1000) = 730).
  {
    auto state = baseState();
    state.module_definitions[36].purchase_price =
        eos::model::Megacredits::from_ticks_unchecked(700);
    ScriptRng rng;
    std::size_t module = 39;
    rng.rule = [&](std::uint32_t ceiling, const std::string &label) -> std::uint32_t {
      if (label == "price-rises:op-cost") {
        --module;
        return 99;
      }
      if (label == "price-rises:cost")
        return module == 36 ? 0 : 99;
      if (label == "price-rises:cost-factor")
        return 730;
      if (label == "price-rises:cost-sentence")
        return 3;
      return ceiling == 96 ? 95 : 0; // step 5: technology 15
    };
    settlement::SettlementScratch scratch;
    settlement::SettlementService{}.settleQuarter(state, scratch, rng);
    EOS_REQUIRE(state.module_definitions[36].purchase_price.ticks() == 821);
    const auto t = types(state.news);
    EOS_REQUIRE(t == (std::vector<std::uint8_t>{8, 8, 8, 8, 1, 6}));
    EOS_REQUIRE(state.news[5].opaque[2] == 36 && state.news[5].opaque[3] == 3);
  }

  // Step 11 (Sponsors on), players 3..0: t = rand(16); player 0 at C 00 against S =
  // ((C + 3 x A - 260) x 100 + 0 + 20) / 2 = 110 sponsors t = 3: `62 02 03 03 $64 $64`.
  for (const bool on : {true, false}) {
    auto state = baseState();
    state.play.sponsors = on;
    state.technologies[3].level_letter = {'C', 'A', 'A', 'A'};
    ScriptRng rng;
    rng.rule = [](std::uint32_t, const std::string &label) -> std::uint32_t {
      if (label == "price-rises:op-cost" || label == "price-rises:cost")
        return 99; // no price rise
      return label == "sponsors:technology" ? 3 : 0;
    };
    settlement::SettlementScratch scratch;
    settlement::SettlementService{}.settleQuarter(state, scratch, rng);
    std::size_t sponsorDraws = 0;
    for (const auto &label : rng.labels)
      sponsorDraws += label == "sponsors:technology" ? 1 : 0;
    EOS_REQUIRE(sponsorDraws == (on ? 4U : 0U));
    EOS_REQUIRE(state.technologies[3].sponsor == (on ? 0 : settlement::kNoSponsor));
    const auto t = types(state.news);
    if (on) {
      EOS_REQUIRE(t.size() >= 6 && t[5] == 2);
      EOS_REQUIRE(bytesOf(state.news[5]) == (Bytes{0, 2, 3, 3, 0, 0, 0}));
    } else {
      EOS_REQUIRE(t.size() == 5);
    }
  }

  // Step 12's tail: a negative cash (player 1, -10.0) moves to the loan, news `62 09 01 i`,
  // cash 0. The loan has had step 1's 10 % first.
  {
    auto state = baseState();
    state.players[1].cash = eos::model::Megacredits::from_ticks_unchecked(0xFFFFFF9CU);
    state.players[1].loans = eos::model::Megacredits::from_ticks_unchecked(500);
    ScriptRng rng;
    rng.rule = [](std::uint32_t, const std::string &label) -> std::uint32_t {
      return label == "upkeep:news-sentence" ? 2 : 0;
    };
    settlement::SettlementScratch scratch;
    settlement::SettlementService{}.settleQuarter(state, scratch, rng);
    EOS_REQUIRE(state.players[1].cash.ticks() == 0);
    EOS_REQUIRE(state.players[1].loans.ticks() == 650);
    const auto t = types(state.news);
    EOS_REQUIRE(t.size() >= 6 && t[5] == 9);
    EOS_REQUIRE(state.news[5].opaque[2] == 1 && state.news[5].opaque[3] == 2);
  }
  std::cout << "settlement: price rises, sponsors and loans queue their news\n";
}

SetupGame setup() {
  SetupGame value;
  value.mission = 0;
  value.players[0] = {"Player 1", PlayerKind::kHuman, {}};
  value.players[1] = {"Player 2", PlayerKind::kComputer, {}};
  value.players[2] = {"", PlayerKind::kEmpty, {}};
  value.players[3] = {"", PlayerKind::kEmpty, {}};
  return value;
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

std::string joined(const std::vector<std::string> &lines) {
  std::string out;
  for (const auto &line : lines)
    out += (out.empty() ? "" : "|") + line;
  return out;
}

// The sentences of news.md section 6: the observed queue at frame 14700 of recording `eos`
// and the items poked into place and drawn by the original. Names and prices are set to
// those of that run.
void check_sentences() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup()}));
  const std::vector<std::pair<Bytes, std::string>> items{
      {{0x05, 0x08, 0x06, 0x02, 0x15, 0x05, 0x01},
       "in a prepared statement, EOS Bank Chmn James Buchanon reported Alleghany Resources "
       "forecasts steady growth."},
      {{0x03, 0x08, 0x05, 0x03, 0x11, 0x04, 0x00},
       "NASA Dir Dan Lokinar stated that sequels to a 1970's space fantasy movie are being "
       "released next month."},
      {{0x05, 0x08, 0x0F, 0x03, 0x10, 0x00, 0x01},
       "in a prepared statement, EOS Dir Robert Kann said new technology has improved the "
       "profitability of the construction industry."},
      {{0x01, 0x08, 0x09, 0x02, 0x1F, 0x00, 0x05},
       "biological material production is expected to remain steady."},
      {{0x00, 0x01, 0x04, 0x02, 0x04, 0x04, 0x00},
       "engineers built a prototype personal telephone network."},
      {{0x03, 0x05, 0x1A, 0x02, 0x1B, 0x06, 0x06},
       "space industry insiders reported that higher supply charges drove up the operating "
       "cost for the Building Platform module to 3.0."},
      {{0x00, 0x05, 0x18, 0x02, 0x1D, 0x04, 0x07},
       "higher supply charges drove up the operating cost for the Space Alloys Lab module to "
       "5.1."},
      {{0x00, 0x05, 0x16, 0x03, 0x1E, 0x06, 0x04},
       "skyrocketing maintenance expenses increased the cost of the ShuttlePort module to 11.7."},
      {{0x00, 0x00, 0x05, 0x08, 0x09, 0x07, 0x05},
       "Space Shuttle America successfully deployed several space station modules during its "
       "mission."},
      {{0x00, 0x00, 0x11, 0x0E, 0x0B, 0x03, 0x06},
       "Space Shuttle Plymouth is the newest Space Shuttle in a successful space transport "
       "system."},
      // Poked items: type 6 form 4, type 4 (two lines).
      {{0x04, 0x06, 0x1A, 0x03, 0x0A, 0x05, 0x04},
       "last month, a group of Space Station Directors reported Hopkins Construction "
       "announced a price increase for the Building Platform module to 34.0."},
      {{0x00, 0x04, 0x23, 0x49, 0x00, 0x19, 0x00},
       "Player 1's probe has reported.|Medical treatment is available from a Space Hospital "
       "in orbit at The Moon (25.0 mission points)."},
      // Type 9 form 5: the rule (news.md 3.2) with when 7, who 0, verb 0, sentence 2.
      {{0x05, 0x09, 0x00, 0x02, 0x10, 0x00, 0x07},
       "according to unnamed sources, EOS Dir Robert Kann said Player 1 had major "
       "expenses, warranting an emergency loan."},
      // Type 2 form 2: KedCom Computer (t 3), "has agreed to sponsor " (c 1), player 0.
      // news.md 6 quotes it with one space after "said"; the rule gives two, as for every
      // other who/verb pair.
      {{0x02, 0x02, 0x03, 0x01, 0x00, 0x00, 0x00},
       "EOS Dir Robert Kann said KedCom Computer has agreed to sponsor Player 1."},
      // The captures: type 8 t 0 c 3, type 1 t 3 c 3, type 6 m 36 at 82.1 (form 4, when 4,
      // who 26, verb 5). The disk has "a bold": the capture's "A" is a transcription (the
      // text is printed as stored, news.md 1).
      {{0x00, 0x08, 0x00, 0x03, 0x00, 0x00, 0x00},
       "Valley Energy has predicted a strong upswing in the energy market."},
      {{0x00, 0x01, 0x03, 0x03, 0x00, 0x00, 0x00},
       "a bold technology effort is being mounted by KedCom Computer."},
      {{0x04, 0x06, 0x24, 0x03, 0x1A, 0x05, 0x04},
       "last month, space economists reported Hopkins Construction announced a price "
       "increase for the Space Colony module to 82.1."},
      // Types 7 and 10: no body, only ".".
      {{0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00}, "."},
      {{0x00, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00}, "."},
  };
  edit(controller, [&](eos::state::GameState &state) {
    const auto price = [](std::uint32_t ticks) {
      return eos::model::Megacredits::from_ticks_unchecked(ticks);
    };
    state.module_definitions[26].operating_cost = price(30);
    state.module_definitions[24].operating_cost = price(51);
    state.module_definitions[22].operating_cost = price(117);
    state.module_definitions[26].purchase_price = price(340);
    state.module_definitions[36].purchase_price = price(821);
    state.news.clear();
    for (std::size_t i = 0; i < items.size(); ++i) {
      eos::model::NewsItem item;
      item.id = eos::model::NewsId(static_cast<std::uint16_t>(i));
      item.opaque.assign(items[i].first.begin(), items[i].first.end());
      state.news.push_back(item);
    }
  });
  const auto pages = q::newsPages(controller.game());
  EOS_REQUIRE(pages.size() == items.size());
  for (std::size_t i = 0; i < items.size(); ++i) {
    const auto text = joined(pages[i].lines);
    if (text != items[i].second) {
      std::cerr << "item " << i + 1 << ":\n  got  \"" << text << "\"\n  want \"" << items[i].second
                << "\"\n";
      EOS_REQUIRE(false);
    }
  }
  // From and Topic (news.md 3.1) and the header of item 1 (the queue of quarter 2).
  EOS_REQUIRE(pages[0].from == "From: Wall Street" && pages[0].topic == "Topic : Markets");
  EOS_REQUIRE(pages[4].from == "From: Space Center" && pages[4].topic == "Topic : Technology");
  EOS_REQUIRE(pages[5].topic == "Topic : Op Costs" && pages[10].topic == "Topic : Buy Modules");
  EOS_REQUIRE(pages[8].from == "From: EarthPort" && pages[8].topic == "Topic : Shuttles");
  EOS_REQUIRE(pages[11].from == "From: EOS Central" && pages[11].topic == "Topic : Probes");
  EOS_REQUIRE(pages[12].topic == "Topic : Em Loans" && pages[13].topic == "Topic : Sponsors");
  EOS_REQUIRE(pages[17].from == "From: Wall Street" && pages[17].topic == "Topic : Economy");
  EOS_REQUIRE(pages[18].topic == "Topic : Disasters");
  std::cout << pages[0].quarter << " / " << pages[0].from << " / " << pages[0].topic << '\n';
  for (std::size_t i = 0; i < pages.size(); ++i)
    std::cout << "  " << i + 1 << ": " << joined(pages[i].lines) << '\n';

  // The header names the quarter after the increment: quarter 2 is "Summer 1996", quarter
  // 4 "Winter 1997" (1996 + (q >> 2)).
  for (const auto &[quarter, header] : std::vector<std::pair<std::uint8_t, std::string>>{
           {2, "Summer 1996 - 1"}, {4, "Winter 1997 - 1"}, {7, "Fall 1997 - 1"}}) {
    edit(controller, [&](eos::state::GameState &state) { state.quarter = quarter; });
    EOS_REQUIRE(q::newsPages(controller.game()).front().quarter == header);
  }
  // A station item: "Space Station <name> has reported." and the mission sentence at
  // location b of planet P (Mercury's first location for b = 0).
  edit(controller, [&](eos::state::GameState &state) {
    state.news.resize(1);
    state.news[0].opaque = {0x00, 0x03, 0x00, 0x00, 0x07, 0x19, 0x00};
  });
  const auto station = q::newsPages(controller.game()).front().lines;
  EOS_REQUIRE(station.size() == 2);
  EOS_REQUIRE(station[0].rfind("Space Station ", 0) == 0);
  EOS_REQUIRE(
      station[0].size() > 14 && station[0].substr(station[0].size() - 14) == " has reported.");
  EOS_REQUIRE(station[1].rfind("NullMercury (25.0 mission points)", 0) == 0);

  // Next and Previous stop at the ends (the original goes round, news.md 4.3).
  EOS_REQUIRE(q::nextNewsItem(0, 3) == 1 && q::nextNewsItem(2, 3) == 2);
  EOS_REQUIRE(q::previousNewsItem(0, 3) == 0 && q::previousNewsItem(2, 3) == 1);
  EOS_REQUIRE(q::nextNewsItem(0, 1) == 0 && q::previousNewsItem(0, 1) == 0);
  EOS_REQUIRE(q::nextNewsItem(0, 0) == 0 && q::previousNewsItem(0, 0) == 0);
  EOS_REQUIRE(q::nextNewsItem(9, 3) == 2 && q::previousNewsItem(9, 3) == 2);
  // An empty queue (before the first settlement: a type >= $20 in item 1) has no page.
  edit(controller, [&](eos::state::GameState &state) {
    state.news[0].opaque = {0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00};
  });
  EOS_REQUIRE(q::newsPages(controller.game()).empty());
}

// What the items are about, for the pictures beside their words.
void check_subjects() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup()}));
  using Subject = q::NewsSubject;
  using Kind = Subject::Kind;
  const auto of = [&](const Bytes &bytes) {
    edit(controller, [&](eos::state::GameState &state) {
      state.quarter = 2;
      state.module_definitions[26].operating_cost =
          eos::model::Megacredits::from_ticks_unchecked(30);
      state.module_definitions[26].purchase_price =
          eos::model::Megacredits::from_ticks_unchecked(340);
      eos::model::NewsItem item;
      item.id = eos::model::NewsId(0);
      item.opaque.assign(bytes.begin(), bytes.end());
      state.news.assign(1, item);
    });
    const auto pages = q::newsPages(controller.game());
    EOS_REQUIRE(pages.size() == 1);
    // A name is the one that the words have.
    if (const auto &name = pages[0].subject.name; !name.empty())
      EOS_REQUIRE(joined(pages[0].lines).find(name) != std::string::npos);
    return pages[0].subject;
  };
  // The shuttles, by sentence: where one landed, what it did.
  constexpr std::array<Subject::Shuttle, 12> kShuttle{
      Subject::Shuttle::kDesert,
      Subject::Shuttle::kDesert,
      Subject::Shuttle::kDesert,
      Subject::Shuttle::kFlorida,
      Subject::Shuttle::kFlorida,
      Subject::Shuttle::kFlorida,
      Subject::Shuttle::kMission,
      Subject::Shuttle::kMission,
      Subject::Shuttle::kDeployed,
      Subject::Shuttle::kDeployed,
      Subject::Shuttle::kNew,
      Subject::Shuttle::kNew};
  for (std::uint8_t c = 0; c < kShuttle.size(); ++c) {
    const auto subject = of({0, 0, 1, c, 0, 0, 0});
    EOS_REQUIRE(
        subject.kind == Kind::kShuttle && !subject.name.empty() && subject.shuttle == kShuttle[c]);
  }
  auto subject = of({0, 1, 3, 3, 0, 0, 0});
  EOS_REQUIRE(subject.kind == Kind::kTechnology && subject.activity == 3 && !subject.player);
  subject = of({0, 2, 0x13, 1, 0, 0, 0});
  EOS_REQUIRE(
      subject.kind == Kind::kSponsor && subject.activity == 3 && subject.player == 1U &&
      !subject.name.empty());
  // A station is known by its id: type 3 holds it in d; a probe has its owner there.
  const auto &station = controller.game().state().stations.front();
  subject = of({0, 3, 0x24, 7, static_cast<std::uint8_t>(station.id.value()), 25, 0});
  EOS_REQUIRE(
      subject.kind == Kind::kStation && subject.planet == 2 && subject.body == 4 &&
      subject.points == 25);
  EOS_REQUIRE(subject.player == std::size_t{station.owner} && !subject.name.empty());
  subject = of({0, 4, 0x31, 7, 1, 10, 0});
  EOS_REQUIRE(
      subject.kind == Kind::kProbe && subject.planet == 3 && subject.body == 1 &&
      subject.points == 10 && subject.player == 1U);
  // Upkeep and price: from sentence 4 on they fall.
  for (std::uint8_t c = 0; c < 8; ++c) {
    subject = of({0, 5, 26, c, 0, 0, 0});
    EOS_REQUIRE(
        subject.kind == Kind::kUpkeep && subject.module == 26 && subject.price.ticks() == 30 &&
        subject.trend == (c < 4 ? 1 : -1));
    subject = of({0, 6, 26, c, 0, 0, 0});
    EOS_REQUIRE(
        subject.kind == Kind::kPrice && subject.price.ticks() == 340 &&
        subject.trend == (c < 4 ? 1 : -1));
  }
  // The markets from the worst to the best, and the emergency loan.
  for (std::uint8_t c = 0; c < 5; ++c) {
    subject = of({0, 8, 9, c, 0, 0, 0});
    EOS_REQUIRE(subject.kind == Kind::kMarket && subject.activity == 9 && subject.trend == c - 2);
  }
  subject = of({0, 9, 1, 0, 0, 0, 0});
  EOS_REQUIRE(subject.kind == Kind::kLoan && subject.player == 1U);
  EOS_REQUIRE(
      of({0, 7, 0, 0, 0, 0, 0}).kind == Kind::kOther &&
      of({0, 10, 0, 0, 0, 0, 0}).kind == Kind::kOther);
}

// Every template with every field value: no double space, no space at either end of a line
// and none before "." or ")". tidyNewsLine changes spaces only.
void check_spacing() {
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup()}));
  std::size_t sentences = 0;
  const auto scan = [&](const Bytes &bytes) {
    std::array<std::uint8_t, 7> item{};
    std::copy(bytes.begin(), bytes.end(), item.begin());
    for (const auto &line : q::newsSentence(controller.game(), item)) {
      EOS_REQUIRE(line.find("  ") == std::string::npos);
      EOS_REQUIRE(line.find(" .") == std::string::npos && line.find(" )") == std::string::npos);
      EOS_REQUIRE(line.empty() || (line.front() != ' ' && line.back() != ' '));
    }
    ++sentences;
  };
  // Bodies: types 0-10, every b and the c range of the longest table (85 mission sentences).
  for (std::uint8_t type = 0; type <= 10; ++type)
    for (int b = 0; b < 256; ++b)
      for (int c = 0; c < 85; ++c)
        scan({0, type, static_cast<std::uint8_t>(b), static_cast<std::uint8_t>(c), 1, 4, 0});
  // Openings: forms 0-5 with every who, verb and when.
  for (std::uint8_t form = 0; form <= 5; ++form)
    for (std::uint8_t d = 0; d < 32; ++d)
      for (std::uint8_t e = 0; e < 8; ++e)
        for (std::uint8_t last = 0; last < 8; ++last)
          scan({form, 8, 0, 0, d, e, last});
  for (const std::string raw :
       {"  a  .", "b  )  c ", "  ", " . ) ", "3.0 .", "(25.0  mission points).", "x\ty  z"}) {
    const auto tidy = q::tidyNewsLine(raw);
    const auto letters = [](std::string text) {
      text.erase(std::remove(text.begin(), text.end(), ' '), text.end());
      return text;
    };
    EOS_REQUIRE(letters(tidy) == letters(raw));
  }
  std::cout << "news spacing: " << sentences << " sentences\n";
}

} // namespace

int main() {
  check_queue_news();
  check_trend();
  check_settlement_order();
  check_sentences();
  check_spacing();
  check_subjects();
  std::cout << "news checks passed\n";
  return 0;
}
