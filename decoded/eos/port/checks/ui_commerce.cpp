// The Commerce page (P11 T11): the table with its prices (P13 T21), the market, the projection and
// the advertising.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../frontend/Format.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Advertising.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/TopBar.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
using eos::model::Megacredits;

constexpr std::size_t kFirst = eos::model::Player::kFirstCommerceType;

// The ten commerce types at the start of a game (q_stations.cpp).
const std::vector<std::string> kStartNames = {
    "Solar Collector",
    "Chemical Lab",
    "Space Telescope",
    "Weather Center",
    "Computer Lab",
    "Communications",
    "Resource Platform",
    "Pharmaceutic Lab",
    "ShuttlePort",
    "Building Platform",
};

// A new game with the Commerce page in front.
void startOnPage(UiFixture &f, bool ads, bool rebalanced = true) {
  f.start([&](fe::UiState &ui) {
    ui.setup.ads = ads;
    ui.setup.rebalanced = rebalanced;
  });
  EOS_REQUIRE(f.click("Commerce") && f.ui.tab == fe::Tab::Commerce);
}

// Player 0's Energy number at 50 opens the Energy Platform (10), second in the list.
void openEnergyPlatform(UiFixture &f) {
  f.edit([](auto &state) { state.technologies[0].level_progress[0] = 50; });
  EOS_REQUIRE(q::commerceRows(f.game(), 0).size() == 11);
}

std::int64_t commerceCharge(const UiFixture &f, std::size_t module) {
  for (const auto &row : q::commerceRows(f.game(), 0)) {
    if (row.id == module)
      return static_cast<std::int64_t>(row.charge.ticks());
  }
  return -1;
}

const std::string &field(const UiFixture &f, std::size_t module) {
  return f.ui.price[module - kFirst].text();
}

// The charge in the game and the text of the field are both `ticks`.
bool priceIs(const UiFixture &f, std::size_t module, std::int64_t ticks) {
  const auto shown =
      fe::money(Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(ticks)));
  return commerceCharge(f, module) == ticks && field(f, module) == shown;
}

// The changes of price since the last call, as signed steps of one module.
using Steps = std::vector<std::pair<std::size_t, std::int64_t>>;
Steps steps(UiFixture &f) {
  Steps out;
  for (const auto &one : f.sent) {
    const auto *command = std::get_if<eos::game::Command>(&one.intent);
    EOS_REQUIRE(command != nullptr);
    const auto *charge = std::get_if<eos::game::SetCharge>(command);
    EOS_REQUIRE(charge != nullptr && one.accepted);
    const auto ticks = static_cast<std::int64_t>(charge->amount.ticks());
    out.emplace_back(charge->module, charge->increase ? ticks : -ticks);
  }
  f.sent.clear();
  return out;
}

std::string priceField(std::size_t module) {
  return "Price##" + std::to_string(module);
}
std::string plus(std::size_t module) {
  return "+1.0##charge" + std::to_string(module) + "+10";
}
std::string minusTenth(std::size_t module) {
  return "-0.1##charge" + std::to_string(module) + "-1";
}

// Makes the charge of `module` (player 0) `ticks`.
void setStartCharge(UiFixture &f, std::size_t module, std::uint32_t ticks) {
  f.edit([&](auto &state) {
    state.players[0].charge[module - kFirst] = Megacredits::from_ticks_unchecked(ticks);
  });
}

// Replaces the text of a price field, without leaving it.
void typePrice(UiFixture &f, std::size_t module, const std::string &characters) {
  EOS_REQUIRE(f.click(priceField(module)));
  ImGui::GetIO().AddInputCharactersUTF8(characters.c_str());
  f.frames(3);
  EOS_REQUIRE(field(f, module) == characters);
}

// A press on nothing: the free part of the top bar at the right of the clock's display.
void pressNothing(UiFixture &f) {
  const ImVec2 heading = f.middleOf("MODULES IN COMMERCE: 0");
  f.clickAt(ImVec2(heading.x, heading.y));
}

// The typed price. Modules 9 (Solar Collector, first row) and 11 (second row).
void checkPriceField(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f, false);
  setStartCharge(f, 9, 30);
  setStartCharge(f, 11, 30);
  EOS_REQUIRE(priceIs(f, 9, 30) && f.drawn(priceField(9)));
  f.sent.clear();

  // Enter sends once; a later loss of focus sends nothing. Nothing is sent at a key.
  typePrice(f, 9, "5.0");
  EOS_REQUIRE(steps(f).empty() && commerceCharge(f, 9) == 30);
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE((steps(f) == Steps{{9, 20}}) && priceIs(f, 9, 50));
  pressNothing(f);
  EOS_REQUIRE(steps(f).empty() && priceIs(f, 9, 50));

  // Loss of focus sends.
  typePrice(f, 9, "4.5");
  pressNothing(f);
  EOS_REQUIRE((steps(f) == Steps{{9, -5}}) && priceIs(f, 9, 45));

  // 0 is a price.
  typePrice(f, 9, "0");
  pressNothing(f);
  EOS_REQUIRE((steps(f) == Steps{{9, -45}}) && priceIs(f, 9, 0));
  EOS_REQUIRE(!f.drawn("Price##9##bad"));

  // Not editing: each of the four keys changes the price shown.
  setStartCharge(f, 9, 30);
  const std::pair<const char *, std::int64_t> keys[] = {
      {"+1.0##charge9+10", 10},
      {"+0.1##charge9+1", 1},
      {"-0.1##charge9-1", -1},
      {"-1.0##charge9-10", -10}};
  std::int64_t now = 30;
  for (const auto &[label, step] : keys) {
    EOS_REQUIRE(f.click(label));
    now += step;
    EOS_REQUIRE((steps(f) == Steps{{9, step}}) && priceIs(f, 9, now));
  }

  // A typed price not yet sent, then a step: the step counts from the typed price.
  typePrice(f, 9, "5.0");
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE((steps(f) == Steps{{9, 20}, {9, 10}}) && priceIs(f, 9, 60));
  typePrice(f, 9, "5.0");
  EOS_REQUIRE(f.click(minusTenth(9)));
  EOS_REQUIRE((steps(f) == Steps{{9, -10}, {9, -1}}) && priceIs(f, 9, 49));

  // The same with the button down and up queued before one frame. (ImGui hands them to two
  // frames; with that trickling off it sees no click at all.)
  typePrice(f, 9, "2.0");
  f.pointAt(plus(9));
  EOS_REQUIRE(steps(f).empty());
  ImGui::GetIO().AddMouseButtonEvent(0, true);
  ImGui::GetIO().AddMouseButtonEvent(0, false);
  f.frames(4);
  EOS_REQUIRE((steps(f) == Steps{{9, -29}, {9, 10}}) && priceIs(f, 9, 30));

  // A bad text: red with its message, nothing sent, the keys of the row off, other rows work.
  const std::string form = "Use one decimal place, like 12.5";
  typePrice(f, 9, "1.25");
  EOS_REQUIRE(f.drawn("Price##9##bad") && f.drawn(form));
  for (const auto &[label, step] : keys)
    EOS_REQUIRE(f.drawn(label) && !f.enabled(label));
  f.clickAt(f.middleOf(plus(9)));
  EOS_REQUIRE(steps(f).empty() && commerceCharge(f, 9) == 30 && field(f, 9) == "1.25");
  EOS_REQUIRE(f.drawn("Price##9##bad") && f.drawn(form));
  EOS_REQUIRE(f.click(plus(11)));
  EOS_REQUIRE((steps(f) == Steps{{11, 10}}) && priceIs(f, 11, 40));
  // Its correction.
  typePrice(f, 9, "1.5");
  pressNothing(f);
  EOS_REQUIRE((steps(f) == Steps{{9, -15}}) && priceIs(f, 9, 15));
  EOS_REQUIRE(!f.drawn("Price##9##bad") && !f.drawn(form));

  // Too large is bad, and unfinished turns the keys off.
  typePrice(f, 9, "999999999999");
  EOS_REQUIRE(f.drawn("The amount is too large."));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(steps(f).empty() && priceIs(f, 9, 15));
  typePrice(f, 9, "7.");
  EOS_REQUIRE(!f.enabled(plus(9)));
  f.clickAt(f.middleOf(plus(9)));
  EOS_REQUIRE(steps(f).empty() && commerceCharge(f, 9) == 15 && field(f, 9) == "7.");
  EOS_REQUIRE(f.drawn("Price##9##bad"));

  // Esc restores the charge now; only the step counts after it.
  typePrice(f, 9, "9.0");
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(steps(f).empty() && priceIs(f, 9, 15) && !f.drawn("Price##9##bad"));
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE((steps(f) == Steps{{9, 10}}) && priceIs(f, 9, 25));

  // The typed price equals the charge: nothing sent, then a step works. Focus in and out without
  // typing sends nothing.
  typePrice(f, 9, "2.5");
  pressNothing(f);
  EOS_REQUIRE(steps(f).empty() && priceIs(f, 9, 25));
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE((steps(f) == Steps{{9, 10}}) && priceIs(f, 9, 35));
  EOS_REQUIRE(f.click(priceField(9)));
  pressNothing(f);
  EOS_REQUIRE(steps(f).empty() && priceIs(f, 9, 35));

  // A typed price in one row and a key of another row, below and above.
  typePrice(f, 9, "5.0");
  EOS_REQUIRE(f.click(plus(11)) && priceIs(f, 9, 50) && priceIs(f, 11, 50) && steps(f).size() == 2);
  typePrice(f, 11, "7.0");
  EOS_REQUIRE(f.click(plus(9)) && priceIs(f, 9, 60) && priceIs(f, 11, 70) && steps(f).size() == 2);

  // A change of player, a new game or a load empties the fields.
  typePrice(f, 9, "1.25");
  pressNothing(f);
  EOS_REQUIRE(field(f, 9) == "1.25");
  fe::resetMoneyEntries(f.ui);
  f.frame();
  EOS_REQUIRE(priceIs(f, 9, 60) && !f.drawn("Price##9##bad"));

  // The typed price is sent when the player leaves by a press on a tab or on Next Quarter.
  f.sent.clear();
  typePrice(f, 9, "3.0");
  EOS_REQUIRE(f.click("Research") && f.ui.tab == fe::Tab::Research);
  EOS_REQUIRE((steps(f) == Steps{{9, -30}}) && commerceCharge(f, 9) == 30);
  EOS_REQUIRE(f.click("Commerce"));
  typePrice(f, 9, "4.0");
  EOS_REQUIRE(f.click("Next Quarter") && f.ui.modal == fe::Modal::ConfirmQuarter);
  EOS_REQUIRE((steps(f) == Steps{{9, 10}}) && priceIs(f, 9, 40));
}

// The wheel over the table.
void scrollTable(UiFixture &f, float turns) {
  f.pointAt(priceField(q::commerceRows(f.game(), 0)[2].id));
  for (int i = 0; i < 12; ++i) {
    ImGui::GetIO().AddMouseWheelEvent(0.0f, turns);
    f.frame();
  }
}

// Eleven rows scroll under their captions, and a field that is edited and then out of view still
// sends.
void checkScrolling(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f, false);
  openEnergyPlatform(f);
  setStartCharge(f, 9, 30);
  f.sent.clear();
  EOS_REQUIRE(f.enabled("Solar Collector") && !f.enabled("Building Platform"));
  const float captions = f.middleOf("LAST QUARTER").y;
  typePrice(f, 9, "5.0");
  scrollTable(f, -1.0f);
  EOS_REQUIRE(!f.enabled("Solar Collector") && f.enabled("Building Platform"));
  EOS_REQUIRE(f.middleOf("LAST QUARTER").y == captions && f.drawn("PROFIT"));
  pressNothing(f);
  EOS_REQUIRE((steps(f) == Steps{{9, 20}}) && commerceCharge(f, 9) == 50);
}

// The wheel over the table, wherever it has been scrolled to.
void scrollToTop(UiFixture &f) {
  const ImVec2 caption = f.middleOf("MODULE");
  f.pointAt(ImVec2(caption.x, caption.y + 120));
  for (int i = 0; i < 40; ++i) {
    ImGui::GetIO().AddMouseWheelEvent(0.0f, 1.0f);
    f.frame();
  }
}

// A mark brings its row into view: of the last type, which the small window does not show at first
// (the large one shows all). A press on a row in view does not move the table.
void checkMarkedRow(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kFull);
  EOS_REQUIRE(f.click("Commerce"));
  const auto rows = q::commerceRows(f.game(), 0);
  const auto &last = rows.back();
  if (setting.height == 1080 && f.enabled(last.name))
    return;
  EOS_REQUIRE(!f.enabled(last.name) && f.enabled(rows.front().name));

  // As the Balance page opens it.
  EOS_REQUIRE(f.click("Balance"));
  f.ui.tab = fe::Tab::Commerce;
  f.ui.focus = fe::UiState::Focus::Module;
  f.ui.focusIndex = last.id;
  f.frames(6);
  EOS_REQUIRE(f.enabled(last.name) && f.drawn(last.name + "##markedModule"));
  EOS_REQUIRE(!f.enabled(rows.front().name));

  // The row above it is in view; a press on it moves nothing, nor does a second one.
  const auto &above = rows[rows.size() - 2];
  const float at = f.middleOf(above.name).y;
  for (int press = 0; press < 2; ++press) {
    EOS_REQUIRE(f.click(above.name) && f.middleOf(above.name).y == at);
    f.frames(40);
  }

  // And back to it when the page is opened again, scrolled away.
  f.ui.focus = fe::UiState::Focus::Module;
  f.ui.focusIndex = last.id;
  f.frames(6);
  scrollToTop(f);
  EOS_REQUIRE(!f.enabled(last.name));
  EOS_REQUIRE(f.click("Balance") && f.click("Commerce") && f.enabled(last.name));

  // An activity: the first of its modules, when none is in view.
  const auto activities = q::activities(f.game(), 0);
  std::size_t tried = 0;
  for (std::size_t i = 0; i < activities.size(); ++i) {
    const auto &a = activities[i];
    f.ui.focus = fe::UiState::Focus::None;
    f.frames(2);
    scrollToTop(f);
    std::vector<std::string> names;
    for (const auto &row : rows) {
      if (std::find(a.modules.begin(), a.modules.end(), row.id) != a.modules.end())
        names.push_back(row.name);
    }
    const auto inView = [&](const std::string &name) { return f.enabled(name); };
    if (names.empty() || std::any_of(names.begin(), names.end(), inView))
      continue;
    ++tried;
    EOS_REQUIRE(f.click(a.name + "##market") && f.enabled(names.front()));
  }
  EOS_REQUIRE(tried > 0);
}

// After the mission's end it is not the player's turn: field and keys do nothing.
void checkNotPlayersTurn(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f, false);
  for (int i = 0; i < 60 && f.game().phase() != eos::game::Phase::kMissionEnd; ++i)
    f.send(fe::nextQuarter());
  EOS_REQUIRE(f.game().phase() == eos::game::Phase::kMissionEnd);
  f.ui.modal = fe::Modal::None;
  f.ui.tab = fe::Tab::Commerce;
  f.frames(6);
  f.sent.clear();
  const std::int64_t charge = commerceCharge(f, 9);
  EOS_REQUIRE(priceIs(f, 9, charge) && f.drawn(priceField(9)));
  f.clickAt(f.middleOf(priceField(9)));
  ImGui::GetIO().AddInputCharactersUTF8("5");
  f.frames(3);
  EOS_REQUIRE(f.drawn(plus(9)) && !f.enabled(plus(9)));
  f.clickAt(f.middleOf(plus(9)));
  EOS_REQUIRE(steps(f).empty() && priceIs(f, 9, charge));
}

// The table: a row for each type that is open, every figure under its caption.
void checkTable(const Setting &setting) {
  {
    UiFixture f(setting);
    startOnPage(f, false);
    EOS_REQUIRE(q::commerceRows(f.game(), 0).size() == 10);
    for (const auto &name : kStartNames)
      EOS_REQUIRE(f.drawn(name));
    EOS_REQUIRE(!f.enabled("Energy Platform")); // no row to press, though its picture may be there
    for (const auto &row : q::commerceRows(f.game(), 0))
      EOS_REQUIRE(f.drawn(priceField(row.id)) && field(f, row.id) == fe::money(row.charge));
    openEnergyPlatform(f);
    EOS_REQUIRE(f.enabled("Energy Platform"));
  }

  UiFixture f(setting);
  f.start(Demo::kYear);
  EOS_REQUIRE(f.click("Commerce"));
  const auto rows = q::commerceRows(f.game(), 0);
  std::size_t inCommerce = 0;
  for (const auto &row : rows)
    inCommerce += row.count;
  // The heading is the sum of the modules set to Commerce, not the types that are open.
  EOS_REQUIRE(
      inCommerce > rows.size() && f.drawn("MODULES IN COMMERCE: " + std::to_string(inCommerce)));

  const auto items = f.items();
  const auto nth = [&](const std::string &label, std::size_t n) {
    for (const auto &item : items) {
      if (item.label == label && n-- == 0)
        return item;
    }
    std::cerr << "not drawn: " << label << '\n';
    EOS_REQUIRE(false);
    return items.front();
  };
  // The captions from left to right, each half under its own heading.
  const auto now = nth("THIS QUARTER", 0), last = nth("LAST QUARTER", 0);
  const std::vector<UiFixture::Item> captions = {
      nth("MODULE", 0),
      nth("NO.", 0),
      nth("PRICE", 0),
      nth("OPERATE", 0),
      nth("EXPECTED", 0),
      nth("NO.", 1),
      nth("CHARGED", 0),
      nth("USE", 0),
      nth("RECEIVED", 0),
      nth("PROFIT", 0)};
  for (std::size_t i = 1; i < captions.size(); ++i)
    EOS_REQUIRE(captions[i].lo.x > captions[i - 1].hi.x);
  EOS_REQUIRE(
      now.hi.x < captions[4].hi.x && now.hi.x < last.lo.x && now.hi.y <= captions[0].lo.y + 1.0f);
  EOS_REQUIRE(last.lo.x > captions[4].hi.x && last.hi.x < captions[9].hi.x);

  std::size_t earners = 0;
  for (const auto &row : rows) {
    const auto line = nth(row.name, 0);
    if (!line.clickable)
      continue; // out of view
    const auto under = [&](std::size_t caption, const std::string &value) {
      const bool found = std::any_of(items.begin(), items.end(), [&](const auto &item) {
        return item.label == value && item.lo.y >= line.lo.y - 1.0f &&
            item.hi.y <= line.hi.y + 1.0f && std::abs(item.hi.x - captions[caption].hi.x) <= 2.0f;
      });
      if (!found)
        std::cerr << row.name << ": no " << value << " under " << captions[caption].label << '\n';
      return found;
    };
    EOS_REQUIRE(
        under(1, std::to_string(row.count)) && under(3, fe::money(row.opCostEach)) &&
        under(4, fe::money(row.expectNow)));
    EOS_REQUIRE(under(5, std::to_string(row.countLast)) && under(6, fe::money(row.chargedLast)));
    if (row.countLast == 0)
      continue;
    ++earners;
    EOS_REQUIRE(row.usePercent && row.receive && row.profit);
    EOS_REQUIRE(
        under(7, std::to_string(*row.usePercent) + "%") && under(8, fe::money(*row.receive)) &&
        under(9, fe::delta(*row.profit)));
  }
  EOS_REQUIRE(earners >= 4);
}

// The market: what is asked for, and which modules serve it.
void checkMarket(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f, false);
  const auto activities = q::activities(f.game(), 0);
  EOS_REQUIRE(activities.size() == 16);
  const auto tenths = [](std::int64_t value) {
    return std::to_string(value / 10) + "." + std::to_string(value % 10);
  };
  const auto items = f.items();
  for (const auto &a : activities) {
    const auto tile = std::find_if(items.begin(), items.end(), [&](const auto &item) {
      return item.label == a.name + "##market";
    });
    EOS_REQUIRE(tile != items.end() && tile->clickable);
    const auto inside = [&](const std::string &value) {
      return std::any_of(items.begin(), items.end(), [&](const auto &item) {
        return item.label == value && item.lo.x >= tile->lo.x && item.hi.x <= tile->hi.x &&
            item.lo.y >= tile->lo.y && item.hi.y <= tile->hi.y;
      });
    };
    EOS_REQUIRE(inside(tenths(static_cast<std::int64_t>(a.demand))));
    EOS_REQUIRE(
        inside((a.change < 0 ? "-" : "+") + tenths(std::abs(static_cast<std::int64_t>(a.change)))));
  }

  // A press on one selects it and marks what belongs to it, and another press takes the marks away.
  for (const std::size_t i : {std::size_t{1}, std::size_t{15}, std::size_t{0}}) {
    const auto &a = activities[i];
    EOS_REQUIRE(
        f.click(a.name + "##market") && f.ui.activity == i &&
        f.ui.focus == fe::UiState::Focus::Activity);
    EOS_REQUIRE(f.drawn(a.name + "##markedActivity"));
    std::size_t marked = 0;
    for (const auto &row : q::commerceRows(f.game(), 0)) {
      const bool serves = std::find(a.modules.begin(), a.modules.end(), row.id) != a.modules.end();
      EOS_REQUIRE(f.drawn(row.name + "##markedModule") == serves);
      marked += serves ? 1 : 0;
    }
    EOS_REQUIRE(marked != 0 || i == 15);
    EOS_REQUIRE(
        f.click(a.name + "##market") && f.ui.focus == fe::UiState::Focus::None &&
        f.ui.activity == i);
    EOS_REQUIRE(!f.drawn(a.name + "##markedActivity"));
  }

  // A module marks the activities that it serves (Solar Collector, 9).
  scrollToTop(f); // the activities moved the table to their modules
  EOS_REQUIRE(
      f.click("Solar Collector") && f.ui.focus == fe::UiState::Focus::Module &&
      f.drawn("Solar Collector##markedModule"));
  const auto served = q::activitiesOfModule(f.game(), 9);
  EOS_REQUIRE(!served.empty() && served.size() < activities.size());
  for (const auto &a : activities)
    EOS_REQUIRE(
        f.drawn(a.name + "##markedActivity") ==
        (std::find(served.begin(), served.end(), a.index) != served.end()));
  EOS_REQUIRE(f.click("Solar Collector") && f.ui.focus == fe::UiState::Focus::None);
  // So does a press on nothing.
  EOS_REQUIRE(f.click("Solar Collector") && f.ui.focus == fe::UiState::Focus::Module);
  pressNothing(f);
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);
}

// Only what was pressed last is highlighted: a marked module takes that from the activity, which
// the page still names.
void checkChosen(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f, true);
  const auto activities = q::activities(f.game(), 0);
  const auto chosen = [&] {
    std::vector<std::size_t> out;
    for (const auto &a : activities) {
      if (f.drawn(a.name + "##chosenActivity"))
        out.push_back(a.index);
    }
    return out;
  };
  const std::vector<std::size_t> none, second{1};
  const std::string advertise = "Advertise " + activities[1].name + "##advertise";
  const auto pressModule = [&] {
    scrollToTop(f);
    EOS_REQUIRE(f.click("Solar Collector"));
  };

  // An activity, then a module.
  EOS_REQUIRE(f.click(activities[1].name + "##market") && chosen() == second);
  pressModule();
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Module && chosen() == none);
  EOS_REQUIRE(f.ui.activity == 1 && f.drawn(advertise));
  // The mark cleared, by the module again or by a press on nothing: the tile is chosen again.
  pressModule();
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None && chosen() == second);
  pressModule();
  pressNothing(f);
  EOS_REQUIRE(chosen() == second);

  // A module, then an activity.
  pressModule();
  EOS_REQUIRE(chosen() == none);
  EOS_REQUIRE(f.click(activities[1].name + "##market") && chosen() == second);
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Activity);
  EOS_REQUIRE(f.click(activities[1].name + "##market") && chosen() == second);
}

// What the quarter will bring, at full use and at the last one.
void checkProjection(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f, false);
  f.edit([](auto &state) {
    auto &player = state.players[0];
    player.module_count[9] = player.module_count_prev[9] = 3;
    player.use_percent[0] = 50;
    player.charge[0] = Megacredits::from_ticks_unchecked(1000);
    player.module_count[11] = 1; // new in commerce
    player.charge[2] = Megacredits::from_ticks_unchecked(110);
  });
  const auto figures = q::projection(f.game(), 0);
  EOS_REQUIRE(figures.incomeAtFullUse.ticks() == 3110);
  EOS_REQUIRE(figures.incomeAtLastUse.ticks() == 1500 && figures.typesWithoutUse == 1);
  EOS_REQUIRE(f.drawn("AT 100% USE") && f.drawn("LIKELY") && f.drawn("INCOME") && f.drawn("COSTS"));
  EOS_REQUIRE(
      f.drawn("311.0") && f.drawn(fe::money(figures.incomeLikely)) &&
      f.drawn(figures.expenses.format()));
  EOS_REQUIRE(figures.incomeLikely.ticks() > 1500 && figures.incomeLikely.ticks() <= 1610);
  for (const std::int64_t income : {std::int64_t{3110}, std::int64_t{figures.incomeLikely.ticks()}})
    EOS_REQUIRE(f.drawn(
        fe::delta(eos::model::MegacreditDelta::from_ticks(income - figures.expenses.ticks()))));
  EOS_REQUIRE(f.drawn("New in commerce, use estimated: 1 type"));
  EOS_REQUIRE(
      f.click(plus(9)) && f.drawn("314.0") &&
      f.drawn(fe::money(q::projection(f.game(), 0).incomeLikely)));
}

void checkAdvertising(const Setting &setting) {
  const auto rich = [](auto &state) {
    state.players[0].cash = Megacredits::from_ticks_unchecked(2000);
  }; // as q_advertise.cpp
  const auto cash = [](const UiFixture &f) {
    return static_cast<std::int64_t>(q::topBar(f.game(), 0).cash.ticks());
  };
  const std::string note = "Works when the quarter ends. Ordered so far: ";
  {
    UiFixture f(setting);
    startOnPage(f, true);
    f.edit(rich);
    const auto offers = q::adOffers(f.game(), 0);
    EOS_REQUIRE(offers.enabled && offers.offers.size() == 7);
    const char *const kNames[] = {
        "Pamphlet", "Newspaper", "Magazine", "Radio", "Television", "Holovision", "Orbital"};
    for (std::size_t kind = 0; kind < 7; ++kind)
      EOS_REQUIRE(
          f.enabled(std::string(kNames[kind]) + "##ad" + std::to_string(kind)) &&
          f.drawn(fe::money(offers.offers[kind].price)));

    // Television costs 50.0. It works when the quarter ends.
    const std::string activity = q::activities(f.game(), 0)[1].name;
    EOS_REQUIRE(f.click(activity + "##market") && f.drawn(note + "0"));
    EOS_REQUIRE(f.click("Television##ad4") && f.ui.adKind == 4);
    const auto strength = [&] {
      return static_cast<int>(f.game().state().technologies[1].ad_strength[0]);
    };
    const int before = strength();
    const auto had = cash(f);
    EOS_REQUIRE(f.click("Advertise " + activity + "##advertise") && had - cash(f) == 500);
    EOS_REQUIRE(f.drawn(note + "5") && strength() == before);
    f.send(fe::nextQuarter());
    // The computer of slot 2 may have advertised too.
    EOS_REQUIRE(strength() > before && strength() <= before + 5);
    EOS_REQUIRE(f.game().state().technologies[1].ads_bought[0] == 0);
    f.closeDialogs();
    f.ui.tab = fe::Tab::Commerce;
    f.frames(3);
    EOS_REQUIRE(f.drawn(note + "0"));

    // Without the money for it none can be chosen.
    f.edit([](auto &state) { state.players[0].cash = Megacredits::from_ticks_unchecked(99); });
    EOS_REQUIRE(
        f.drawn("Pamphlet##ad0") && !f.enabled("Pamphlet##ad0") &&
        !f.enabled("Advertise " + activity + "##advertise"));
  }
  // Without "Rebalanced" it works at once, and nothing is said of the end of the quarter.
  {
    UiFixture f(setting);
    startOnPage(f, true, false);
    f.edit(rich);
    const int before = f.game().state().technologies[0].ad_strength[0];
    const std::string activity = q::activities(f.game(), 0)[0].name;
    EOS_REQUIRE(f.click("Television##ad4") && f.click("Advertise " + activity + "##advertise"));
    EOS_REQUIRE(f.game().state().technologies[0].ad_strength[0] == before + 5);
    EOS_REQUIRE(!f.drawn(note + "0") && !f.drawn(note + "5"));
  }
  // A game without advertising.
  {
    UiFixture f(setting);
    startOnPage(f, false);
    EOS_REQUIRE(f.drawn("There is no advertising in this game.") && !f.drawn("Television##ad4"));
    EOS_REQUIRE(!f.drawn("Advertise " + q::activities(f.game(), 0)[0].name + "##advertise"));
  }
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkPriceField(setting);
    checkScrolling(setting);
    checkMarkedRow(setting);
    checkNotPlayersTurn(setting);
    checkTable(setting);
    checkMarket(setting);
    checkChosen(setting);
    checkProjection(setting);
    checkAdvertising(setting);
  });
  std::cout << "ui_commerce passed\n";
  return 0;
}
