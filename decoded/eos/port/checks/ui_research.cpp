// Checks the Research screen (P11 T12, 3.6 "F4 Research"), headless.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/Research.hpp"
#include "../frontend/screens/ActivityFocus.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Research.hpp"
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

  // A game from SetupGame: mission 0, slot 1 Human, slot 2 Computer, rule flags off.
  explicit Fixture(int height) : headless(1280, height) {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    ui.tab = fe::Tab::Research;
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

  // One frame of the Research screen; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] { fe::drawResearch(game(), ui, out); });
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

  // Changes the state and reloads it, as ui_commerce.cpp does.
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

// Player 0's Energy number at 50 opens the Energy Platform (10), as in ui_commerce.cpp.
void openEnergyPlatform(Fixture &f) {
  f.edit([](auto &state) { state.technologies[0].level_progress[0] = 50; });
}

const q::ResearchRow *findRow(const std::vector<q::ResearchRow> &rows, const std::string &name) {
  for (const auto &row : rows) {
    if (row.name == name)
      return &row;
  }
  return nullptr;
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

// The column names stand left to right in this order, none is cut (a money column also
// holds "+1,234.5"), and columns first..last lie under the one "Last quarter".
void checkHeaders(
    const eos::imgui::Headless &headless,
    const std::vector<std::pair<std::string, bool>> &columns,
    std::size_t first,
    std::size_t last) {
  float right = 0.0f;
  std::vector<std::pair<float, float>> spans;
  for (const auto &[name, money] : columns) {
    ImVec2 lo;
    ImVec2 hi;
    EOS_REQUIRE(headless.bounds(name + "##header", lo, hi));
    EOS_REQUIRE(lo.x > right);
    right = hi.x;
    float need = ImGui::CalcTextSize(name.c_str()).x;
    if (money)
      need = std::max(need, ImGui::CalcTextSize("+1,234.5").x);
    EOS_REQUIRE(hi.x - lo.x >= need);
    spans.emplace_back(lo.x, hi.x);
  }
  ImVec2 lo;
  ImVec2 hi;
  EOS_REQUIRE(headless.bounds("Last quarter", lo, hi));
  EOS_REQUIRE(lo.x >= spans[first].first && hi.x <= spans[last].second);
  ImVec2 nameLo;
  ImVec2 nameHi;
  EOS_REQUIRE(headless.bounds(columns[first].first + "##header", nameLo, nameHi));
  EOS_REQUIRE(hi.y <= nameLo.y + 1.0f);
}

} // namespace

int main() {
  // Start: the ten rows, no Energy Platform, no module in research.
  {
    Fixture f(720);
    EOS_REQUIRE(q::researchRows(f.game(), 0).size() == 10);
    f.frame();
    // The heading is the sum of the modules in research (none at the start).
    EOS_REQUIRE(f.headless.drawn("Modules in Research: 0"));
    for (const auto &name : kStartNames)
      EOS_REQUIRE(f.headless.drawn(name));
    EOS_REQUIRE(!f.headless.drawn("Energy Platform"));

    {
      CountingRecorder counter;
      counter.next = &f.headless;
      counter.label = "Last quarter";
      fe::Intents none;
      f.headless.frame([&] {
        eos::imgui::setRecorder(&counter);
        fe::drawResearch(f.game(), f.ui, none);
      });
      EOS_REQUIRE(counter.count == 1);
      checkHeaders(
          f.headless,
          {{"Module", false},
           {"In Research", false},
           {"To Operate", true},
           {"Total Op", true},
           {"Enhancements", false},
           {"Breakthroughs", false},
           {"Goal", false},
           {"Sponsored", false}},
          4,
          5);
      ImVec2 lo, hi, blo, bhi;
      EOS_REQUIRE(f.headless.bounds("Goal##header", lo, hi));
      EOS_REQUIRE(f.headless.bounds("Breakthroughs##goal9-1", blo, bhi));
      EOS_REQUIRE(bhi.x <= hi.x);
      ImVec2 mlo, mhi;
      EOS_REQUIRE(f.headless.bounds("Module##header", mlo, mhi));
      EOS_REQUIRE(f.headless.bounds("Sponsored##header", lo, hi));
      EOS_REQUIRE(hi.x - mlo.x <= 960.0f);
    }

    // Goal radios with the full words: Breakthroughs on Solar Collector (9) changes the
    // stored goal from 1 to 2, Enhancements changes it back.
    const auto before = q::researchRows(f.game(), 0);
    const auto *solar = findRow(before, "Solar Collector");
    EOS_REQUIRE(solar != nullptr && solar->goal == 1);
    EOS_REQUIRE(f.headless.drawn("Enhancements##goal9-0"));
    EOS_REQUIRE(f.click("Breakthroughs##goal9-1"));
    const auto after = q::researchRows(f.game(), 0);
    const auto *solarAfter = findRow(after, "Solar Collector");
    EOS_REQUIRE(solarAfter != nullptr && solarAfter->goal == 2);
    EOS_REQUIRE(f.click("Enhancements##goal9-0"));
    EOS_REQUIRE(findRow(q::researchRows(f.game(), 0), "Solar Collector")->goal == 1);
    // Pressing the selected radio leaves the goal alone.
    EOS_REQUIRE(f.click("Enhancements##goal9-0"));
    EOS_REQUIRE(findRow(q::researchRows(f.game(), 0), "Solar Collector")->goal == 1);

    // The Module column is as wide as the longest module name.
    float widest = 0.0f;
    for (const auto &row : after)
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

    // The activity grid: a tile selects its activity; the detail shows its name.
    const auto activities = q::activities(f.game(), 0);
    EOS_REQUIRE(activities.size() == 16);
    const std::string tile = activities[1].name;
    EOS_REQUIRE(f.click(tile));
    EOS_REQUIRE(f.ui.activity == 1);
    EOS_REQUIRE(f.headless.drawn(tile));

    // Tile text: "<letter> <two digits>", centred within two pixels in every tile.
    for (std::size_t i = 0; i < activities.size(); ++i) {
      const auto &a = activities[i];
      const std::string value = std::string(1, a.levelLetter) + " " +
          (a.levelProgress < 10 ? "0" : "") + std::to_string(a.levelProgress);
      ImVec2 tlo, thi, vlo, vhi;
      EOS_REQUIRE(f.headless.bounds(a.name, tlo, thi));
      EOS_REQUIRE(f.headless.bounds(value + "##value" + std::to_string(i), vlo, vhi));
      EOS_REQUIRE(std::abs((vlo.x + vhi.x) - (tlo.x + thi.x)) <= 4.0f);
    }

    // Cross-highlight, as in ui_commerce.cpp.
    {
      const auto marked = eos::frontend::makeActivityFocus(f.game(), f.ui, activities);
      EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Activity);
      EOS_REQUIRE(marked.modules == activities[1].modules && !marked.modules.empty());
    }
    // The marked modules' whole rows are highlighted (every column); others are not.
    {
      const auto marked = eos::frontend::makeActivityFocus(f.game(), f.ui, activities);
      std::size_t rowsMarked = 0;
      for (const auto &row : q::researchRows(f.game(), 0)) {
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
    EOS_REQUIRE(f.click(tile));
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);
    EOS_REQUIRE(f.click("Solar Collector"));
    {
      const auto marked = eos::frontend::makeActivityFocus(f.game(), f.ui, activities);
      EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Module);
      EOS_REQUIRE(marked.activities == q::activitiesOfModule(f.game(), 9));
      EOS_REQUIRE(!marked.activities.empty());
    }
    f.clickEmpty(1270.0f, 400.0f);
    EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None);
  }

  // Last quarter's Enhancements and Breakthroughs are two columns with their own numbers
  // (player record +$156+2m and +$17E+2m): 37 and 59 for the Solar Collector are drawn in
  // one row, Breakthroughs right of Enhancements.
  {
    Fixture f(720);
    f.edit([](auto &state) {
      state.players[0].enhancements[0] = 37;
      state.players[0].breakthroughs[0] = 59;
    });
    const auto rows = q::researchRows(f.game(), 0);
    const auto *solar = findRow(rows, "Solar Collector");
    EOS_REQUIRE(solar != nullptr && solar->enhancements == std::optional<std::uint16_t>(37) &&
                solar->breakthroughs == std::optional<std::uint16_t>(59));
    f.frame();
    ImVec2 enhMin, enhMax, brkMin, brkMax, nameMin, nameMax;
    EOS_REQUIRE(f.headless.bounds("37", enhMin, enhMax));
    EOS_REQUIRE(f.headless.bounds("59", brkMin, brkMax));
    EOS_REQUIRE(f.headless.bounds("Solar Collector", nameMin, nameMax));
    // Same row: the module name is a selectable whose rect starts a little above its
    // text, so compare against its vertical extent rather than its top.
    EOS_REQUIRE(enhMin.y >= nameMin.y && enhMin.y < nameMax.y);
    EOS_REQUIRE(brkMin.y >= nameMin.y && brkMin.y < nameMax.y);
    EOS_REQUIRE(brkMin.x > enhMax.x && enhMin.x > nameMax.x);
  }

  // The modules of every activity stand one per line, inside the display.
  {
    Fixture f(720);
    for (const auto &a : q::activities(f.game(), 0)) {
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
  }

  // Sponsored: "No" in every row at the start; "Yes" once the player sponsors a technology
  // linked to the type; another player's sponsor does not count.
  {
    Fixture f(720);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("No") && !f.headless.drawn("Yes"));
    f.edit([](auto &state) { state.technologies[0].sponsor = 1; });
    f.frame();
    EOS_REQUIRE(!f.headless.drawn("Yes"));
    f.edit([](auto &state) { state.technologies[0].sponsor = 0; });
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Yes") && f.headless.drawn("No"));
    ImVec2 yesMin, yesMax, nameMin, nameMax;
    EOS_REQUIRE(f.headless.bounds("Yes", yesMin, yesMax));
    bool besideSponsored = false;
    for (const auto &row : q::researchRows(f.game(), 0)) {
      EOS_REQUIRE(f.headless.bounds(row.name, nameMin, nameMax));
      if (yesMin.y >= nameMin.y && yesMin.y < nameMax.y)
        besideSponsored = row.sponsored;
    }
    EOS_REQUIRE(besideSponsored);
  }

  // With "Rebalanced": what a step takes from D on, and the end of the scale.
  {
    Fixture f(720);
    f.frame();
    const std::string harder = "Each level takes 1.21 times the research of a level below D.";
    const std::string highest = "This is the highest level. More research brings nothing.";
    EOS_REQUIRE(!f.headless.drawn(harder) && !f.headless.drawn(highest));
    f.edit([](auto &state) { state.technologies[0].level_letter[0] = 'E'; });
    f.frame();
    EOS_REQUIRE(f.headless.drawn(harder) && !f.headless.drawn(highest));
    f.edit([](auto &state) {
      state.technologies[0].level_letter[0] = 'Z';
      state.technologies[0].level_progress[0] = 99;
    });
    f.frame();
    EOS_REQUIRE(f.headless.drawn(highest) && !f.headless.drawn(harder));
  }

  // Energy Platform: eleven rows.
  {
    Fixture f(720);
    openEnergyPlatform(f);
    EOS_REQUIRE(q::researchRows(f.game(), 0).size() == 11);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Energy Platform"));
    for (const auto &name : kStartNames)
      EOS_REQUIRE(f.headless.drawn(name));
  }
  return 0;
}
