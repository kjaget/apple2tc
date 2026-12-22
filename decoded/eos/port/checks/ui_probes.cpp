// Probes and Shuttles screens, headless (P11 T13): the Launch Probe modal adds a probe,
// and Load Module on the first flight adds cargo to it.
#include <cstddef>
#include <string>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/Probes.hpp"
#include "../frontend/screens/Shuttles.hpp"
#include "../frontend/screens/TopBar.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Shuttles.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;

  // Mission 0 with the Shuttles rule on, slot 1 Human, slot 2 Computer.
  Fixture() {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    ui.setup.shuttles = true;
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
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

  // One frame of the top bar and the tab's screen; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] {
      fe::drawTopBar(game(), ui, out);
      if (ui.tab == fe::Tab::Probes)
        fe::drawProbes(game(), ui, out);
      if (ui.tab == fe::Tab::Shuttles)
        fe::drawShuttles(game(), ui, out);
    });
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
  Fixture f;
  EOS_REQUIRE(f.game().ruleFlags().shuttles);

  // F5 Probes: the header, the price line and the Launch Probe button.
  EOS_REQUIRE(f.click("Probes"));
  EOS_REQUIRE(f.ui.tab == fe::Tab::Probes);
  EOS_REQUIRE(f.headless.drawn("To launch a probe you need 40.0 Cash On Hand"));
  const auto probesBefore = q::probes(f.game()).size();

  // Launch Probe, Earth / The Moon, Launch: one more probe.
  EOS_REQUIRE(f.click("Launch Probe"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::LaunchProbe);
  EOS_REQUIRE(f.click("Earth / The Moon"));
  EOS_REQUIRE(f.click("Launch"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::None);
  EOS_REQUIRE(q::probes(f.game()).size() == probesBefore + 1);
  EOS_REQUIRE(f.headless.drawn("Probes (" + std::to_string(probesBefore + 1) + ")"));

  // F7 Shuttles: Load Module on the first flight adds the player's cargo.
  EOS_REQUIRE(f.click("Shuttles"));
  EOS_REQUIRE(f.ui.tab == fe::Tab::Shuttles);
  EOS_REQUIRE(f.headless.drawn("Flights"));
  EOS_REQUIRE(f.headless.drawn("Ready on shuttles"));
  const auto flights = q::flights(f.game(), 0);
  EOS_REQUIRE(!flights.empty());
  EOS_REQUIRE(flights.front().loadable);
  const auto ownBefore = flights.front().ownCargo;

  // The first module the player may load (the list the combo offers).
  std::size_t module = 0;
  bool found = false;
  for (const auto &info : q::catalogue(f.game(), 0)) {
    if (info.available) {
      module = info.id;
      found = true;
      break;
    }
  }
  EOS_REQUIRE(found);
  f.ui.flight = 0;
  f.ui.loadModule = module;
  f.frames(1); // the Load Module button is enabled by the frame that sees the selection
  EOS_REQUIRE(f.click("Load Module"));
  const auto after = q::flights(f.game(), 0);
  EOS_REQUIRE(after.front().ownCargo > ownBefore);
  return 0;
}
