// Checks the Encyclopedia modal (P11 T15, 3.6 "Encyclopedia"), headless.
#include <cstddef>
#include <string>
#include <vector>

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
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, fe::SlotType::Computer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui));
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

  // One frame of the Encyclopedia modal; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] { fe::drawEncyclopedia(game(), ui, out); });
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
    const auto targets = q::launchTargets(f.game(), 0);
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

    f.ui.encyclopediaSearch = "Zzz";
    f.frame();
    EOS_REQUIRE(!f.headless.drawn("Mars"));
    EOS_REQUIRE(!f.headless.drawn(std::string(orbit.front())));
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
