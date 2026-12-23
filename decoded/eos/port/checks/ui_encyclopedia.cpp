// Checks the Encyclopedia modal (P11 T15, 3.6 "Encyclopedia"), headless.
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "imgui.h"

#include "../app/GameSession.hpp"
#include "../data/generated/records.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/Encyclopedia.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Stations.hpp"
#include "../game/queries/Texts.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

const std::vector<std::string> kTopics = {
    "Planets and Orbits",
    "Station Classes",
    "Modules",
    "Activities",
    "Missions",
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
    ui.modal = fe::Modal::Encyclopedia;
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

  // One frame of the Encyclopedia modal.
  void frame() {
    headless.frame([&] { fe::drawEncyclopedia(game(), ui); });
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
};

} // namespace

int main() {
  // Each of the five topics opens and draws its first entry.
  {
    Fixture f(720);
    f.frame();
    for (const auto &topic : kTopics)
      EOS_REQUIRE(f.headless.drawn(topic));
    EOS_REQUIRE(f.ui.encyclopediaTopic == 0);

    const auto classes = q::stationsByClass(f.game(), 0);
    const auto modules = q::catalogue(f.game(), 0);
    const auto activities = q::activities(f.game(), 0);
    EOS_REQUIRE(!classes.empty() && modules.size() == 40 && activities.size() == 16);
    const auto targets = q::launchTargets(f.game());
    EOS_REQUIRE(!targets.empty());
    const std::vector<std::string> firstEntry = {
        targets.front().planetName,
        classes.front().className,
        modules.front().name,
        activities.front().name,
        std::string(eos::data::kGameStates[0].mission.name_text),
    };
    for (std::size_t t = 0; t < kTopics.size(); ++t) {
      if (t > 0)
        EOS_REQUIRE(f.click(kTopics[t]));
      EOS_REQUIRE(f.ui.encyclopediaTopic == t);
      EOS_REQUIRE(f.ui.encyclopediaEntry == 0);
      f.frame();
      EOS_REQUIRE(f.headless.drawn(firstEntry[t]));
    }
  }

  // Planets and Orbits: the Mars entry shows its Orbit Library text.
  {
    Fixture f(720);
    EOS_REQUIRE(f.click("Planets and Orbits"));
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Mars"));
    const auto orbit = q::libraryText("orbit", 3);
    EOS_REQUIRE(orbit.size() == 1);
    EOS_REQUIRE(!f.headless.drawn(std::string(orbit.front())));
    EOS_REQUIRE(f.click("Mars"));
    f.frame();
    EOS_REQUIRE(f.headless.drawn(std::string(orbit.front())));
  }

  // Search "Mars" keeps the Planets topic with Mars only; a search that matches
  // nothing draws no entry.
  {
    Fixture f(720);
    EOS_REQUIRE(f.click("Planets and Orbits"));
    f.ui.encyclopediaSearch = "Mars";
    f.frame();
    EOS_REQUIRE(f.ui.encyclopediaTopic == 0);
    EOS_REQUIRE(f.headless.drawn("Mars"));
    EOS_REQUIRE(!f.headless.drawn("Earth"));
    const auto orbit = q::libraryText("orbit", 3);
    EOS_REQUIRE(orbit.size() == 1);
    EOS_REQUIRE(f.headless.drawn(std::string(orbit.front())));

    // Case does not matter.
    f.ui.encyclopediaSearch = "mARS";
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Mars"));
    EOS_REQUIRE(!f.headless.drawn("Earth"));
    EOS_REQUIRE(f.headless.drawn(std::string(orbit.front())));

    f.ui.encyclopediaSearch = "Zzz";
    f.frame();
    EOS_REQUIRE(!f.headless.drawn("Mars"));
    EOS_REQUIRE(!f.headless.drawn(std::string(orbit.front())));
  }

  // Long texts wrap inside the detail pane: the widest mission briefing line (about 560 px,
  // the pane is about 350 px) takes several lines and stays left of the pane's right edge.
  {
    Fixture f(720);
    EOS_REQUIRE(f.click("Missions"));
    f.frame();
    std::string longest;
    float widest = 0.0f;
    for (const auto line : q::missionBriefing(0)) {
      const float width = ImGui::CalcTextSize(std::string(line).c_str()).x;
      if (width > widest) {
        widest = width;
        longest = std::string(line);
      }
    }
    EOS_REQUIRE(widest > 400.0f);
    ImVec2 lo, hi;
    EOS_REQUIRE(f.headless.bounds(longest, lo, hi));
    EOS_REQUIRE(hi.y - lo.y > 1.5f * ImGui::GetTextLineHeight());
    // The detail pane ends short of 85% of the display width (window 70%, centred).
    EOS_REQUIRE(hi.x <= 1280.0f * 0.85f);
  }

  // The window fits: Close lies inside the window's bottom padding, so no vertical scrollbar
  // is needed, at the baseline size and at a larger one. The window is centred and spans
  // 75% of the display height (Encyclopedia.cpp), so its bottom edge is at 87.5%.
  for (const int height : {720, 1080}) {
    Fixture f(height);
    f.frame();
    ImVec2 lo, hi;
    EOS_REQUIRE(f.headless.bounds("Close##encyclopedia", lo, hi));
    const float windowBottom = height * 0.875f;
    EOS_REQUIRE(hi.y <= windowBottom - ImGui::GetStyle().WindowPadding.y);
  }

  // Every class shows its description and requirements, every activity its sentence.
  {
    Fixture f(720);
    EOS_REQUIRE(f.click("Station Classes"));
    const auto classes = q::stationsByClass(f.game(), 0);
    EOS_REQUIRE(classes.size() == 18);
    for (std::size_t i = 0; i < classes.size(); ++i) {
      f.ui.encyclopediaEntry = i;
      f.frames(2);
      const auto entry = q::classLibraryEntry(classes[i].classCode);
      EOS_REQUIRE(entry);
      const auto lines = q::libraryText("class", *entry);
      EOS_REQUIRE(lines.size() == 2);
      EOS_REQUIRE(f.headless.drawn(std::string(lines[0])));
      EOS_REQUIRE(f.headless.drawn(std::string(lines[1])));
    }
    EOS_REQUIRE(f.click("Activities"));
    const auto activities = q::activities(f.game(), 0);
    for (std::size_t i = 0; i < activities.size(); ++i) {
      f.ui.encyclopediaEntry = i;
      f.frames(2);
      const auto lines = q::libraryText("activity", activities[i].index);
      EOS_REQUIRE(lines.size() == 1);
      EOS_REQUIRE(f.headless.drawn(
          activities[i].name + " activities involve " + std::string(lines[0]) + "."));
    }
    f.ui.encyclopediaEntry = 10;
    f.frames(2);
    EOS_REQUIRE(
        f.headless.drawn("Pharmaceutics activities involve the development and production of new "
                         "pharmaceutic products in space."));
  }

  // The Modules topic lists all 40 module types.
  {
    Fixture f(720);
    EOS_REQUIRE(f.click("Modules"));
    f.frame();
    for (const auto &module : q::catalogue(f.game(), 0))
      EOS_REQUIRE(f.headless.drawn(module.name));
  }
  return 0;
}
