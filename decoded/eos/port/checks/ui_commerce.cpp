// Checks the Commerce screen (P11 T11, 3.6 "F3 Commerce"), headless.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Format.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/imgui/Layout.hpp"
#include "../frontend/screens/ActivityFocus.hpp"
#include "../frontend/screens/Commerce.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Advertising.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/TopBar.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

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

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;
  std::vector<fe::Intent> sent; // every intent of every frame
  bool wholeFrame = false; // draw the whole front end, not the Commerce screen alone

  // A game from SetupGame: mission 0, slot 1 Human, slot 2 Computer, Ads as given.
  Fixture(bool ads, int height, bool rebalanced = true) : headless(1280, height) {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    ui.setup.ads = ads;
    ui.setup.rebalanced = rebalanced;
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    ui.tab = fe::Tab::Commerce;
    frames(2);
  }

  const eos::game::Game &game() const {
    return session.game();
  }

  void apply(const fe::Intents &intents) {
    if (intents.list.empty())
      return;
    fe::afterOutcomes(ui, session.apply(intents), session.game());
  }

  // One frame of the Commerce screen; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] {
      if (wholeFrame)
        fe::host::drawFrame(game(), ui, out);
      else
        fe::drawCommerce(game(), ui, out);
    });
    sent.insert(sent.end(), out.list.begin(), out.list.end());
    apply(out);
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i)
      frame();
  }

  // A click needs three frames before the widget reports pressed (T1).
  bool click(const std::string &label) {
    if (!headless.click(label))
      return false;
    frames(4);
    return true;
  }

  // Wheel over the table: the table is the only scrollable region at this place.
  void scrollTable(float x, float y) {
    ImGuiIO &io = ImGui::GetIO();
    io.AddMousePosEvent(x, y);
    for (int i = 0; i < 40; ++i) {
      io.AddMouseWheelEvent(0.0f, -1.0f);
      frame();
    }
  }

  // A press on empty space of the window: no widget is under (x, y).
  void clickEmpty(float x, float y) {
    ImGuiIO &io = ImGui::GetIO();
    io.AddMousePosEvent(x, y);
    frames(3);
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMouseButtonEvent(0, false);
    frames(2);
  }

  // Replaces the text of the focused (or the clicked) price field, without leaving it.
  void type(std::size_t module, const std::string &text) {
    EOS_REQUIRE(click("Price##" + std::to_string(module)));
    ImGui::GetIO().AddInputCharactersUTF8(text.c_str());
    frames(3);
    EOS_REQUIRE(field(module) == text);
  }

  void key(ImGuiKey which) {
    ImGui::GetIO().AddKeyEvent(which, true);
    frames(2);
    ImGui::GetIO().AddKeyEvent(which, false);
    frames(2);
  }

  // A real press on the widget's place, also when it is off.
  void press(const std::string &label) {
    ImVec2 lo;
    ImVec2 hi;
    EOS_REQUIRE(headless.bounds(label, lo, hi));
    clickEmpty((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
  }

  // Leaves a field by a press on empty space.
  void blur() {
    clickEmpty(1270.0f, 400.0f);
  }

  const std::string &field(std::size_t module) const {
    return ui.price[module - eos::model::Player::kFirstCommerceType].text();
  }

  // The SetCharge intents since the last call, as signed steps of one module.
  std::vector<std::pair<std::size_t, std::int64_t>> steps() {
    std::vector<std::pair<std::size_t, std::int64_t>> out;
    for (const auto &intent : sent) {
      const auto *command = std::get_if<eos::game::Command>(&intent);
      EOS_REQUIRE(command != nullptr);
      const auto *charge = std::get_if<eos::game::SetCharge>(command);
      EOS_REQUIRE(charge != nullptr);
      const auto ticks = static_cast<std::int64_t>(charge->amount.ticks());
      out.emplace_back(charge->module, charge->increase ? ticks : -ticks);
    }
    sent.clear();
    return out;
  }

  // Changes the state and reloads it, as ui_stations.cpp does.
  template <typename Change>
  void edit(Change change) {
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
    change(state);
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(session.load(saved.blob).accepted);
    frames(2);
  }
};

// Player 0's Energy number at 50 opens the Energy Platform (10), second in the list.
void openEnergyPlatform(Fixture &f) {
  f.edit([](auto &state) { state.technologies[0].level_progress[0] = 50; });
}

std::int64_t commerceCharge(const eos::game::Game &game, std::size_t module) {
  for (const auto &row : q::commerceRows(game, 0)) {
    if (row.id == module)
      return static_cast<std::int64_t>(row.charge.ticks());
  }
  return -1;
}

using Steps = std::vector<std::pair<std::size_t, std::int64_t>>;

std::string shownMoney(std::int64_t ticks) {
  return fe::money(
      eos::model::Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(ticks)));
}

// The charge in the game and the text of the field are both `ticks`.
bool priceIs(const Fixture &f, std::size_t module, std::int64_t ticks) {
  return commerceCharge(f.game(), module) == ticks && f.field(module) == shownMoney(ticks);
}

std::string plus(std::size_t module) {
  return "+1.0##charge" + std::to_string(module) + "+10";
}

std::string minusTenth(std::size_t module) {
  return "-0.1##charge" + std::to_string(module) + "-1";
}

// Makes the charge of `module` (player 0) `ticks`.
void setStartCharge(Fixture &f, std::size_t module, std::uint32_t ticks) {
  f.edit([&](auto &state) {
    state.players[0].charge[module - eos::model::Player::kFirstCommerceType] =
        eos::model::Megacredits::from_ticks_unchecked(ticks);
  });
}

// The typed price of the Price column (P13 T21). Modules 9 (Solar Collector, first row) and
// 11 (second row).
void checkPriceField() {
  Fixture f(false, 720);
  setStartCharge(f, 9, 30);
  setStartCharge(f, 11, 30);
  EOS_REQUIRE(priceIs(f, 9, 30) && f.headless.drawn("Price##9"));
  f.sent.clear();

  // Enter sends once; a later loss of focus sends nothing. Nothing is sent at a key.
  f.type(9, "5.0");
  EOS_REQUIRE(f.steps().empty() && commerceCharge(f.game(), 9) == 30);
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE((f.steps() == Steps{{9, 20}}) && priceIs(f, 9, 50));
  f.blur();
  EOS_REQUIRE(f.steps().empty() && priceIs(f, 9, 50));

  // Loss of focus sends.
  f.type(9, "4.5");
  f.blur();
  EOS_REQUIRE((f.steps() == Steps{{9, -5}}) && priceIs(f, 9, 45));

  // 0 is a price.
  f.type(9, "0");
  f.blur();
  EOS_REQUIRE((f.steps() == Steps{{9, -45}}) && priceIs(f, 9, 0));
  EOS_REQUIRE(!f.headless.drawn("Price##9##bad"));

  // Not editing: each of the four buttons changes the price shown.
  setStartCharge(f, 9, 30);
  const std::pair<const char *, std::int64_t> buttons[] = {
      {"+1.0##charge9+10", 10},
      {"+0.1##charge9+1", 1},
      {"-0.1##charge9-1", -1},
      {"-1.0##charge9-10", -10}};
  std::int64_t now = 30;
  for (const auto &[label, step] : buttons) {
    EOS_REQUIRE(f.click(label));
    now += step;
    EOS_REQUIRE((f.steps() == Steps{{9, step}}) && priceIs(f, 9, now));
  }

  // A typed price not yet sent, then a step: the step counts from the typed price.
  f.type(9, "5.0");
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE((f.steps() == Steps{{9, 20}, {9, 10}}) && priceIs(f, 9, 60));
  f.type(9, "5.0");
  EOS_REQUIRE(f.click(minusTenth(9)));
  EOS_REQUIRE((f.steps() == Steps{{9, -10}, {9, -1}}) && priceIs(f, 9, 49));

  // The same with the button down and up queued before one frame. (ImGui hands them to two
  // frames; with that trickling off it sees no click at all.)
  f.type(9, "2.0");
  {
    ImGuiIO &io = ImGui::GetIO();
    ImVec2 lo, hi;
    EOS_REQUIRE(f.headless.bounds(plus(9), lo, hi));
    io.AddMousePosEvent((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
    f.frames(2);
    EOS_REQUIRE(f.steps().empty());
    io.AddMouseButtonEvent(0, true);
    io.AddMouseButtonEvent(0, false);
    f.frames(4);
  }
  EOS_REQUIRE((f.steps() == Steps{{9, -29}, {9, 10}}) && priceIs(f, 9, 30));

  // A bad text: red with its message, nothing sent, the row's buttons off, other rows work.
  f.type(9, "1.25");
  EOS_REQUIRE(f.headless.drawn("Price##9##bad"));
  EOS_REQUIRE(f.headless.drawn("Use one decimal place, like 12.5"));
  for (const char *label :
       {"-1.0##charge9-10", "-0.1##charge9-1", "+0.1##charge9+1", "+1.0##charge9+10"})
    EOS_REQUIRE(!f.headless.click(label));
  f.press(plus(9));
  EOS_REQUIRE(f.steps().empty() && commerceCharge(f.game(), 9) == 30 && f.field(9) == "1.25");
  EOS_REQUIRE(f.headless.drawn("Price##9##bad"));
  EOS_REQUIRE(f.headless.drawn("Use one decimal place, like 12.5"));
  EOS_REQUIRE(f.click(plus(11)));
  EOS_REQUIRE((f.steps() == Steps{{11, 10}}) && priceIs(f, 11, 40));
  // Its correction.
  f.type(9, "1.5");
  f.blur();
  EOS_REQUIRE((f.steps() == Steps{{9, -15}}) && priceIs(f, 9, 15));
  EOS_REQUIRE(!f.headless.drawn("Price##9##bad"));
  EOS_REQUIRE(!f.headless.drawn("Use one decimal place, like 12.5"));

  // Too large is bad, and unfinished turns the buttons off.
  f.type(9, "999999999999");
  EOS_REQUIRE(f.headless.drawn("The amount is too large."));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.steps().empty() && priceIs(f, 9, 15));
  f.type(9, "7.");
  EOS_REQUIRE(!f.headless.click(plus(9)));
  f.press(plus(9));
  EOS_REQUIRE(f.steps().empty() && commerceCharge(f.game(), 9) == 15 && f.field(9) == "7.");
  EOS_REQUIRE(f.headless.drawn("Price##9##bad"));

  // Esc restores the charge now; only the step counts after it.
  f.type(9, "9.0");
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.steps().empty() && priceIs(f, 9, 15));
  EOS_REQUIRE(!f.headless.drawn("Price##9##bad"));
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE((f.steps() == Steps{{9, 10}}) && priceIs(f, 9, 25));

  // The typed price equals the charge: nothing sent, then a step works. Focus in and out
  // without typing sends nothing.
  f.type(9, "2.5");
  f.blur();
  EOS_REQUIRE(f.steps().empty() && priceIs(f, 9, 25));
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE((f.steps() == Steps{{9, 10}}) && priceIs(f, 9, 35));
  EOS_REQUIRE(f.click("Price##9"));
  f.blur();
  EOS_REQUIRE(f.steps().empty() && priceIs(f, 9, 35));

  // A typed price in one row and a button of another row, below and above.
  f.type(9, "5.0");
  EOS_REQUIRE(f.click(plus(11)));
  EOS_REQUIRE(priceIs(f, 9, 50) && priceIs(f, 11, 50));
  EOS_REQUIRE(f.steps().size() == 2);
  f.type(11, "7.0");
  EOS_REQUIRE(f.click(plus(9)));
  EOS_REQUIRE(priceIs(f, 9, 60) && priceIs(f, 11, 70));
  EOS_REQUIRE(f.steps().size() == 2);

  // A change of player, a new game or a load empties the fields.
  f.type(9, "1.25");
  f.blur();
  EOS_REQUIRE(f.field(9) == "1.25");
  fe::resetMoneyEntries(f.ui);
  f.frame();
  EOS_REQUIRE(priceIs(f, 9, 60) && !f.headless.drawn("Price##9##bad"));

  // The typed price is sent when the user leaves by a click on a tab or on Next Quarter.
  f.wholeFrame = true;
  f.frames(2);
  f.sent.clear();
  f.type(9, "3.0");
  EOS_REQUIRE(f.click("Research"));
  EOS_REQUIRE(f.ui.tab == fe::Tab::Research);
  EOS_REQUIRE((f.steps() == Steps{{9, -30}}) && commerceCharge(f.game(), 9) == 30);
  f.ui.tab = fe::Tab::Commerce;
  f.frames(2);
  f.type(9, "4.0");
  EOS_REQUIRE(f.click("Next Quarter"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmQuarter);
  EOS_REQUIRE((f.steps() == Steps{{9, 10}}) && priceIs(f, 9, 40));
}

// A field edited and then scrolled out of view still sends.
void checkScrolledField() {
  Fixture f(false, 420);
  setStartCharge(f, 9, 30);
  f.sent.clear();
  f.type(9, "5.0");
  f.scrollTable(300.0f, 170.0f);
  f.blur();
  EOS_REQUIRE((f.steps() == Steps{{9, 20}}) && commerceCharge(f.game(), 9) == 50);
}

// After the mission's end it is not the player's turn: field and buttons do nothing.
void checkNotPlayersTurn() {
  Fixture f(false, 720);
  for (int i = 0; i < 60 && f.game().phase() != eos::game::Phase::kMissionEnd; ++i) {
    fe::Intents next;
    next.list.push_back(fe::nextQuarter());
    f.apply(next);
  }
  EOS_REQUIRE(f.game().phase() == eos::game::Phase::kMissionEnd);
  f.ui.modal = fe::Modal::None;
  f.ui.tab = fe::Tab::Commerce;
  f.frames(2);
  const std::int64_t charge = commerceCharge(f.game(), 9);
  EOS_REQUIRE(priceIs(f, 9, charge));
  EOS_REQUIRE(f.click("Price##9"));
  ImGui::GetIO().AddInputCharactersUTF8("5");
  f.frames(3);
  EOS_REQUIRE(!f.headless.click(plus(9)));
  f.press(plus(9));
  EOS_REQUIRE(f.steps().empty() && priceIs(f, 9, charge));
}

// Passes every record on and counts those with one label.
struct CountingRecorder : eos::imgui::Recorder {
  eos::imgui::Recorder *next{};
  std::string label;
  int count{};

  void record(const std::string &name, ImVec2 min, ImVec2 max, bool clickable) override {
    count += name == label ? 1 : 0;
    next->record(name, min, max, clickable);
  }
};

using Columns = std::vector<std::pair<std::string, bool>>;
// The columns, true for a money column: the first is the module, 1-4 are this quarter's and
// 5-11 last quarter's.
const Columns kColumns = {
    {"Module", false},
    {"Modules", false},
    {"Price", false},
    {"To Operate", true},
    {"Expected", true},
    {"Modules##last", false},
    {"Charged", true},
    {"Expected##last", true},
    {"% Use", false},
    {"Received", true},
    {"Total Op", true},
    {"Profit", true}};
const std::string kLastQuarter = "Last quarter's results";

// The column names stand left to right in this order, none is cut (a money column also
// holds "+1,234.5"), and each group's text lies over its own columns.
void checkHeaders(const eos::imgui::Headless &headless, const Columns &columns) {
  float right = 0.0f;
  std::vector<std::pair<float, float>> spans;
  for (const auto &[name, money] : columns) {
    ImVec2 lo;
    ImVec2 hi;
    EOS_REQUIRE(headless.bounds(name + "##header", lo, hi));
    EOS_REQUIRE(lo.x > right);
    right = hi.x;
    float need = ImGui::CalcTextSize(name.c_str(), nullptr, true).x;
    if (money)
      need = std::max(need, ImGui::CalcTextSize("+1,234.5").x);
    EOS_REQUIRE(hi.x - lo.x >= need);
    spans.emplace_back(lo.x, hi.x);
  }
  const std::tuple<std::string, std::size_t, std::size_t> groups[] = {
      {"This quarter", 1, 4}, {kLastQuarter, 5, 11}};
  for (const auto &[text, first, last] : groups) {
    ImVec2 lo;
    ImVec2 hi;
    EOS_REQUIRE(headless.bounds(text, lo, hi));
    EOS_REQUIRE(lo.x >= spans[first].first && hi.x <= spans[last].second);
    ImVec2 nameLo;
    ImVec2 nameHi;
    EOS_REQUIRE(headless.bounds(columns[first].first + "##header", nameLo, nameHi));
    EOS_REQUIRE(hi.y <= nameLo.y + 1.0f);
  }
}

} // namespace

int main() {
  checkPriceField();
  checkScrolledField();
  checkNotPlayersTurn();
  // Ads on: the ten start rows, the Advertise panel.
  {
    Fixture f(true, 720);
    // Cash of 200.0 mcr, as q_advertise.cpp sets it, so Television (50.0) is affordable.
    f.edit([](auto &state) {
      state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(2000);
    });
    EOS_REQUIRE(q::commerceRows(f.game(), 0).size() == 10);
    f.frame();
    std::size_t inCommerce = 0;
    for (const auto &row : q::commerceRows(f.game(), 0))
      inCommerce += row.count;
    // The heading is the sum of the modules set to Commerce, not the types unlocked.
    EOS_REQUIRE(f.headless.drawn("Modules in Commerce: " + std::to_string(inCommerce)));
    for (const auto &name : kStartNames)
      EOS_REQUIRE(f.headless.drawn(name));
    EOS_REQUIRE(!f.headless.drawn("Energy Platform"));

    // The Module column is as wide as the longest module name.
    float widest = 0.0f;
    for (const auto &row : q::commerceRows(f.game(), 0))
      widest = std::max(widest, ImGui::CalcTextSize(row.name.c_str()).x);
    const auto tiles = q::activities(f.game(), 0);
    for (const auto &name : kStartNames) {
      // An activity tile of the same name ("Communications") owns that record.
      bool isTile = false;
      for (const auto &t : tiles)
        isTile = isTile || t.name == name;
      if (isTile)
        continue;
      ImVec2 lo;
      ImVec2 hi;
      EOS_REQUIRE(f.headless.bounds(name, lo, hi));
      EOS_REQUIRE(hi.x - lo.x >= widest);
    }
    // Two header rows: each group's text drawn once, over its columns.
    {
      CountingRecorder counter;
      counter.next = &f.headless;
      counter.label = kLastQuarter;
      fe::Intents none;
      f.headless.frame([&] {
        eos::imgui::setRecorder(&counter);
        fe::drawCommerce(f.game(), f.ui, none);
      });
      EOS_REQUIRE(counter.count == 1);
      checkHeaders(
          f.headless,
          kColumns);
      // The field and the last button stay inside the Price column, the table is 1048 wide.
      ImVec2 lo, hi, flo, fhi, blo, bhi;
      EOS_REQUIRE(f.headless.bounds("Price##header", lo, hi));
      EOS_REQUIRE(f.headless.bounds("Price##9", flo, fhi));
      EOS_REQUIRE(f.headless.bounds("+1.0##charge9+10", blo, bhi));
      EOS_REQUIRE(flo.x >= lo.x && bhi.x <= hi.x);
      ImVec2 mlo, mhi;
      EOS_REQUIRE(f.headless.bounds("Module##header", mlo, mhi));
      EOS_REQUIRE(f.headless.bounds("Profit##header", lo, hi));
      EOS_REQUIRE(hi.x - mlo.x <= 1048.0f);
    }

    // The Price column shows the charge now.
    for (const auto &row : q::commerceRows(f.game(), 0)) {
      EOS_REQUIRE(f.headless.drawn("Price##" + std::to_string(row.id)));
      EOS_REQUIRE(f.field(row.id) == eos::frontend::money(row.charge));
    }
    EOS_REQUIRE(f.headless.drawn("Type of Ad"));
    EOS_REQUIRE(f.headless.drawn("Advertise"));
    // The Advertising pane: titled, in the bottom right of the page, right of the activity
    // grid, with every ad and the button inside the page.
    {
      ImVec2 title, titleHi, grid, gridHi, lo, hi;
      EOS_REQUIRE(f.headless.bounds("Advertising", title, titleHi));
      EOS_REQUIRE(f.headless.bounds("Activities", grid, gridHi));
      EOS_REQUIRE(title.x >= 640.0f && title.y >= grid.y);
      for (const auto &t : tiles) {
        EOS_REQUIRE(f.headless.bounds(t.name, lo, hi));
        EOS_REQUIRE(hi.x < title.x);
      }
      float above = titleHi.y;
      for (const char *label : {"Type of Ad", "Pamphlet  10.0 MCr##ad0", "Orbital  70.0 MCr##ad6"}) {
        EOS_REQUIRE(f.headless.bounds(label, lo, hi));
        EOS_REQUIRE(lo.y >= above - 4.0f);
        above = hi.y;
      }
      EOS_REQUIRE(f.headless.bounds("Advertise", lo, hi));
      EOS_REQUIRE(lo.y >= above - 4.0f && hi.y <= 720.0f - eos::imgui::kStatusBarHeight - 8.0f);
      EOS_REQUIRE(f.headless.drawn("Activity: " + tiles[f.ui.activity].name));
    }

    // The Projected pane: right of the table, between the activity detail and Advertising,
    // for the activities with the most modules too.
    float paneY = 0.0f;
    for (const auto &t : tiles) {
      f.ui.activity = t.index;
      f.frames(2);
      ImVec2 title, titleHi, profit, profitHi, ads, adsHi, grid, gridHi, lo, hi;
      EOS_REQUIRE(f.headless.bounds("Projected This Quarter", title, titleHi));
      EOS_REQUIRE(f.headless.bounds("Profit##header", profit, profitHi));
      EOS_REQUIRE(f.headless.bounds("Advertising", ads, adsHi));
      EOS_REQUIRE(f.headless.bounds("Activities", grid, gridHi));
      EOS_REQUIRE(title.x > profitHi.x && titleHi.x <= 1280.0f);
      EOS_REQUIRE(paneY == 0.0f || title.y == paneY); // it does not move with the activity
      paneY = title.y;
      EOS_REQUIRE(f.headless.bounds("Modules In Activity", lo, hi));
      EOS_REQUIRE(hi.y <= title.y);
      for (const auto id : t.modules) {
        EOS_REQUIRE(f.headless.bounds("- " + q::moduleName(f.game(), id), lo, hi));
        EOS_REQUIRE(hi.y <= title.y);
      }
      for (const char *label : {"100% use", "Last use", "Income", "Expenses", "Net"}) {
        EOS_REQUIRE(f.headless.bounds(label, lo, hi));
        EOS_REQUIRE(lo.y >= titleHi.y && hi.y <= ads.y && hi.y <= grid.y && hi.x <= 1280.0f);
      }
    }
    f.ui.activity = 0;
    f.frames(2);

    // Charging: +1.0 on Solar Collector (9) raises its charge by 10 ticks.
    const std::int64_t charge = commerceCharge(f.game(), 9);
    EOS_REQUIRE(f.click("+1.0##charge9+10"));
    EOS_REQUIRE(commerceCharge(f.game(), 9) == charge + 10);

    // A grid tile selects its activity; the detail shows its name.
    const auto activities = q::activities(f.game(), 0);
    EOS_REQUIRE(activities.size() == 16);
    const std::string tile = activities[1].name;
    EOS_REQUIRE(f.click(tile));
    EOS_REQUIRE(f.ui.activity == 1);
    EOS_REQUIRE(f.headless.drawn(tile));
    EOS_REQUIRE(f.headless.drawn("Activity: " + tile));

    // The modules of every activity stand one per line, inside the display.
    for (const auto &a : activities) {
      f.ui.activity = a.index;
      f.frames(2);
      float above = 0.0f;
      for (const auto id : a.modules) {
        ImVec2 lo, hi;
        EOS_REQUIRE(f.headless.bounds("- " + q::moduleName(f.game(), id), lo, hi));
        EOS_REQUIRE(lo.y >= above && hi.x <= 1280.0f);
        above = hi.y;
      }
    }
    f.ui.activity = 1;
    f.frames(2);

    // Tile numbers are centred in the tile, not lined up with the name (within two pixels).
    for (std::size_t i = 0; i < activities.size(); ++i) {
      const auto &a = activities[i];
      const std::string demand = std::to_string(a.demand / 10) + "." + std::to_string(a.demand % 10);
      const std::int64_t mag = a.change < 0 ? -a.change : a.change;
      const std::string value = demand + "  " + (a.change < 0 ? "-" : "+") +
          std::to_string(mag / 10) + "." + std::to_string(mag % 10);
      ImVec2 tlo, thi, vlo, vhi;
      EOS_REQUIRE(f.headless.bounds(a.name, tlo, thi));
      EOS_REQUIRE(f.headless.bounds(value + "##value" + std::to_string(i), vlo, vhi));
      EOS_REQUIRE(std::abs((vlo.x + vhi.x) - (tlo.x + thi.x)) <= 4.0f);
    }

    // Cross-highlight: the clicked activity marks its module types ...
    {
      const auto marked = eos::frontend::makeActivityFocus(f.game(), f.ui, activities);
      EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Activity);
      EOS_REQUIRE(marked.modules == activities[1].modules && !marked.modules.empty());
      EOS_REQUIRE(marked.activities == std::vector<std::size_t>{1});
    }
    // The marked modules' whole rows are highlighted (every column); others are not.
    {
      const auto marked = eos::frontend::makeActivityFocus(f.game(), f.ui, activities);
      std::size_t rowsMarked = 0;
      for (const auto &row : q::commerceRows(f.game(), 0)) {
        if (!marked.hasModule(row.id)) {
          EOS_REQUIRE(!f.headless.drawn(row.name + "##markedRow"));
          continue;
        }
        ++rowsMarked;
        ImVec2 rlo, rhi, nlo, nhi;
        EOS_REQUIRE(f.headless.bounds(row.name + "##markedRow", rlo, rhi));
        EOS_REQUIRE(f.headless.bounds(row.name, nlo, nhi));
        EOS_REQUIRE(rlo.x <= nlo.x && rhi.x - rlo.x >= 900.0f);
        EOS_REQUIRE(rlo.y <= nlo.y && rhi.y >= nhi.y);
      }
      EOS_REQUIRE(rowsMarked > 0);
    }
    // ... and again clears it.
    EOS_REQUIRE(f.click(tile));
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);
    // A module type marks the activities it feeds (Solar Collector, id 9).
    EOS_REQUIRE(f.click("Solar Collector"));
    {
      const auto marked = eos::frontend::makeActivityFocus(f.game(), f.ui, activities);
      EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Module);
      EOS_REQUIRE(marked.modules == std::vector<std::size_t>{9});
      EOS_REQUIRE(marked.activities == q::activitiesOfModule(f.game(), 9));
      EOS_REQUIRE(!marked.activities.empty());
    }
    EOS_REQUIRE(f.click("Solar Collector"));
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);

    // Advertise: Television (kind 4) costs 50.0 mcr.
    const std::int64_t cash = static_cast<std::int64_t>(q::topBar(f.game(), 0).cash.ticks());
    EOS_REQUIRE(f.click("Television  50.0 MCr##ad4"));
    EOS_REQUIRE(f.ui.adKind == 4);
    EOS_REQUIRE(f.click("Advertise"));
    const std::int64_t after = static_cast<std::int64_t>(q::topBar(f.game(), 0).cash.ticks());
    EOS_REQUIRE(cash - after == 500);
    // The ad waits for the quarter end.
    {
      const std::size_t activity = f.ui.activity;
      const auto strength = [&] {
        return static_cast<int>(f.game().state().technologies[activity].ad_strength[0]);
      };
      const int before = strength();
      f.frame();
      EOS_REQUIRE(f.headless.drawn("Ordered this quarter: 5"));
      for (const char *line :
           {"Ordered this quarter: 5", "Ads take effect when the quarter ends."}) {
        ImVec2 lo, hi;
        EOS_REQUIRE(f.headless.bounds(line, lo, hi));
        EOS_REQUIRE(lo.x >= 640.0f && hi.x <= 1280.0f);
        EOS_REQUIRE(hi.y <= 720.0f - eos::imgui::kStatusBarHeight - 8.0f);
      }
      fe::Intents next;
      next.list.push_back(fe::nextQuarter());
      f.apply(next);
      // The computer of slot 2 may have advertised too.
      EOS_REQUIRE(strength() > before && strength() <= before + 5);
      EOS_REQUIRE(f.game().state().technologies[activity].ads_bought[0] == 0);
      f.ui.modal = fe::Modal::None;
      f.ui.tab = fe::Tab::Commerce;
      f.frames(2);
      EOS_REQUIRE(f.headless.drawn("Ordered this quarter: 0"));
    }

    // Energy Platform: 11 rows.
    openEnergyPlatform(f);
    EOS_REQUIRE(q::commerceRows(f.game(), 0).size() == 11);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Energy Platform"));
  }

  // Small height with 11 rows: the last row is not drawn until the table scrolls.
  {
    constexpr int kSmallHeight = 420;
    Fixture f(true, kSmallHeight);
    openEnergyPlatform(f);
    f.frame();
    EOS_REQUIRE(q::commerceRows(f.game(), 0).size() == 11);
    EOS_REQUIRE(!f.headless.drawn("Building Platform"));
    // With the scroll bar no column is cut either.
    checkHeaders(
        f.headless,
        kColumns);
    ImVec2 topLo, topHi, lo, hi;
    EOS_REQUIRE(f.headless.bounds(kLastQuarter, topLo, topHi));
    f.scrollTable(300.0f, 170.0f);
    EOS_REQUIRE(f.headless.drawn("Building Platform"));
    // Both header rows stay in view.
    EOS_REQUIRE(f.headless.bounds(kLastQuarter, lo, hi));
    EOS_REQUIRE(lo.y == topLo.y && f.headless.drawn("Price##header"));
  }

  // The Projected pane's figures follow the price.
  {
    Fixture f(false, 720);
    f.edit([](auto &state) {
      auto &player = state.players[0];
      player.module_count[9] = player.module_count_prev[9] = 3;
      player.use_percent[0] = 50;
      player.charge[0] = eos::model::Megacredits::from_ticks_unchecked(1000);
      player.module_count[11] = 1; // new in commerce
      player.charge[2] = eos::model::Megacredits::from_ticks_unchecked(110);
    });
    const auto figures = q::projection(f.game(), 0);
    EOS_REQUIRE(figures.incomeAtFullUse.ticks() == 3110);
    EOS_REQUIRE(figures.incomeAtLastUse.ticks() == 1500 && figures.typesWithoutUse == 1);
    EOS_REQUIRE(f.headless.drawn("311.0") && f.headless.drawn("150.0"));
    EOS_REQUIRE(f.headless.drawn(figures.expenses.format()));
    EOS_REQUIRE(f.headless.drawn(fe::delta(
        eos::model::MegacreditDelta::from_ticks(3110 - figures.expenses.ticks()))));
    EOS_REQUIRE(f.headless.drawn(fe::delta(
        eos::model::MegacreditDelta::from_ticks(1500 - figures.expenses.ticks()))));
    EOS_REQUIRE(f.headless.drawn("New in commerce, counted as 0: 1 type"));
    EOS_REQUIRE(f.click(plus(9)));
    EOS_REQUIRE(f.headless.drawn("314.0") && f.headless.drawn("151.5"));
  }

  // Without "Rebalanced" an ad works at once and the pane says nothing about the quarter end.
  {
    Fixture f(true, 720, false);
    f.edit([](auto &state) {
      state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(2000);
    });
    const int before = f.game().state().technologies[0].ad_strength[0];
    EOS_REQUIRE(f.click("Television  50.0 MCr##ad4"));
    EOS_REQUIRE(f.click("Advertise"));
    EOS_REQUIRE(f.game().state().technologies[0].ad_strength[0] == before + 5);
    EOS_REQUIRE(!f.headless.drawn("Ads take effect when the quarter ends."));
    EOS_REQUIRE(!f.headless.drawn("Ordered this quarter: 0"));
  }

  // Ads off: no Advertise panel.
  {
    Fixture f(false, 720);
    f.frame();
    EOS_REQUIRE(!f.headless.drawn("Advertise"));
    EOS_REQUIRE(!f.headless.drawn("Type of Ad"));
    EOS_REQUIRE(!f.headless.drawn("Advertising"));
    // A press on empty space clears the highlight.
    EOS_REQUIRE(f.click("Solar Collector"));
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Module);
    f.clickEmpty(1270.0f, 400.0f);
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);
  }
  return 0;
}
