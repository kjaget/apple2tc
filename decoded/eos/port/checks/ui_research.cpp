// Checks the Research screen (P11 T12, 3.6 "F4 Research"), headless.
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
#include "../game/queries/Activities.hpp"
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
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, fe::SlotType::Computer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui));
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
  f.edit([](auto &state) { state.technologies[0].pad_34[0] = 50; });
}

const q::ResearchRow *findRow(const std::vector<q::ResearchRow> &rows, const std::string &name) {
  for (const auto &row : rows) {
    if (row.name == name)
      return &row;
  }
  return nullptr;
}

} // namespace

int main() {
  // Start: the ten rows, no Energy Platform, no module in research.
  {
    Fixture f(720);
    EOS_REQUIRE(q::researchRows(f.game(), 0).size() == 10);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Modules in research: 0"));
    for (const auto &name : kStartNames)
      EOS_REQUIRE(f.headless.drawn(name));
    EOS_REQUIRE(!f.headless.drawn("Energy Platform"));

    // Goal: Breakthrus on Solar Collector (9) changes the stored goal from 1 to 2.
    const auto before = q::researchRows(f.game(), 0);
    const auto *solar = findRow(before, "Solar Collector");
    EOS_REQUIRE(solar != nullptr && solar->goal == 1);
    EOS_REQUIRE(f.click("Breakthrus##goal9-1"));
    const auto after = q::researchRows(f.game(), 0);
    const auto *solarAfter = findRow(after, "Solar Collector");
    EOS_REQUIRE(solarAfter != nullptr && solarAfter->goal == 2);

    // The activity grid: a tile selects its activity; the detail shows its name.
    const auto activities = q::activities(f.game(), 0);
    EOS_REQUIRE(activities.size() == 16);
    const std::string tile = activities[1].name;
    EOS_REQUIRE(f.click(tile));
    EOS_REQUIRE(f.ui.activity == 1);
    EOS_REQUIRE(f.headless.drawn(tile));
  }

  // Last quarter's Enhancements and Breakthroughs are two columns with their own numbers
  // (player record +$156+2m and +$17E+2m): 37 and 59 for the Solar Collector are drawn in
  // one row, Breakthroughs right of Enhancements.
  {
    Fixture f(720);
    f.edit([](auto &state) {
      state.players[0].set_enhancements(9, 37);
      state.players[0].set_breakthroughs(9, 59);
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
    EOS_REQUIRE(enhMin.y == nameMin.y && brkMin.y == nameMin.y);
    EOS_REQUIRE(brkMin.x > enhMax.x && enhMin.x > nameMax.x);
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
