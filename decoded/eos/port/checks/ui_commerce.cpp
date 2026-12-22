// Checks the Commerce screen (P11 T11, 3.6 "F3 Commerce"), headless.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Format.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/Commerce.hpp"
#include "../frontend/screens/ActivityFocus.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Advertising.hpp"
#include "../game/queries/Commerce.hpp"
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

  // A game from SetupGame: mission 0, slot 1 Human, slot 2 Computer, Ads as given.
  Fixture(bool ads, int height) : headless(1280, height) {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    ui.setup.ads = ads;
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
    headless.frame([&] { fe::drawCommerce(game(), ui, out); });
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

} // namespace

int main() {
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
    // The Price column shows the charge now.
    for (const auto &row : q::commerceRows(f.game(), 0))
      EOS_REQUIRE(f.headless.drawn(eos::frontend::money(row.charge)));
    EOS_REQUIRE(f.headless.drawn("Type of Ad"));
    EOS_REQUIRE(f.headless.drawn("Advertise"));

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
    f.scrollTable(300.0f, 170.0f);
    EOS_REQUIRE(f.headless.drawn("Building Platform"));
  }

  // Ads off: no Advertise panel.
  {
    Fixture f(false, 720);
    f.frame();
    EOS_REQUIRE(!f.headless.drawn("Advertise"));
    EOS_REQUIRE(!f.headless.drawn("Type of Ad"));
    // A press on empty space clears the highlight.
    EOS_REQUIRE(f.click("Solar Collector"));
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Module);
    f.clickEmpty(1270.0f, 400.0f);
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);
  }
  return 0;
}
