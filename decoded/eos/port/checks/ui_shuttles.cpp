// The Shuttles tab sends OpenShuttles once per player and quarter, however it comes up
// (P12 T23; activities.md R7).
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/BalanceSheet.hpp"
#include "../frontend/screens/Shuttles.hpp"
#include "../frontend/screens/TopBar.hpp"
#include "../game/queries/Shuttles.hpp"
#include "Require.hpp"
#include "imgui.h"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;
  std::size_t sent = 0; // OpenShuttles intents
  std::size_t accepted = 0;

  // Mission 0 with the Shuttles rule on, slots 1 and 3 Human, slot 2 Computer.
  explicit Fixture(bool rebalanced = false) {
    fe::openNewGame(ui);
    // The original's rule: the first look makes flights.
    ui.setup.rebalanced = rebalanced;
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    ui.setup.shuttles = true;
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    fe::setSlotType(ui.setup, 2, eos::game::PlayerKind::kHuman);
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

  std::size_t flightCount() const {
    return game().state().vehicles.size();
  }

  void apply(const fe::Intents &intents) {
    if (intents.list.empty())
      return;
    const auto outcomes = session.apply(intents);
    for (std::size_t i = 0; i < intents.list.size(); ++i) {
      const auto *command = std::get_if<eos::game::Command>(&intents.list[i]);
      if (command != nullptr && std::holds_alternative<eos::game::OpenShuttles>(*command)) {
        ++sent;
        accepted += outcomes[i].accepted ? 1 : 0;
      }
    }
    fe::afterOutcomes(ui, outcomes, session.game());
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i) {
      fe::Intents out;
      headless.frame([&] {
        fe::drawTopBar(game(), ui, out);
        if (ui.tab == fe::Tab::Shuttles)
          fe::drawShuttles(game(), ui, out);
        if (ui.tab == fe::Tab::Balance)
          fe::drawBalanceSheet(game(), ui, out);
      });
      apply(out);
    }
  }

  // A click needs three frames before the widget reports pressed (T1).
  void click(const std::string &label) {
    EOS_REQUIRE(headless.click(label));
    frames(20);
  }

  void key(ImGuiKey key) {
    ImGui::GetIO().AddKeyEvent(key, true);
    frames(1);
    ImGui::GetIO().AddKeyEvent(key, false);
    frames(20);
  }

  // One more accepted command and new flights since `count`.
  void openedOnce(std::size_t sends, std::size_t &count) {
    EOS_REQUIRE(sent == sends && accepted == sends);
    EOS_REQUIRE(flightCount() > count);
    count = flightCount();
  }

  void nothingNew(std::size_t sends, std::size_t count) {
    EOS_REQUIRE(sent == sends && accepted == sends);
    EOS_REQUIRE(flightCount() == count);
  }
};

} // namespace

int main() {
  // The tab by click: once; redrawing, leaving and reopening send nothing more.
  {
    Fixture f;
    std::size_t count = f.flightCount();
    EOS_REQUIRE(count == 0 && f.sent == 0);
    f.click("Shuttles");
    f.openedOnce(1, count);
    EOS_REQUIRE(count == 8);
    f.click("Probes");
    f.click("Shuttles");
    f.nothingNew(1, count);

    // Another human player with the tab left open.
    f.ui.player = 2;
    f.frames(20);
    f.openedOnce(2, count);
    f.ui.player = 0;
    f.frames(20);
    f.nothingNew(2, count);

    // Left open over Next Quarter: nothing under the News modal, once after it closes.
    f.click("Next Quarter");
    f.click("Yes");
    EOS_REQUIRE(f.ui.modal == fe::Modal::News && f.ui.tab == fe::Tab::Shuttles);
    count = f.flightCount(); // the quarter end removes the flights that left
    f.nothingNew(2, count);
    EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
    f.frames(20);
    f.openedOnce(3, count);
  }

  // Rebalanced: the flights are there since the quarter began, and a look only marks itself.
  {
    Fixture f(true);
    const std::size_t count = f.flightCount();
    EOS_REQUIRE(count == 8 && f.sent == 0);
    auto before = f.game().state();
    f.click("Shuttles");
    f.nothingNew(1, count);
    before.players[0].type = eos::model::PlayerType::kHumanOpenedShuttles;
    const auto expected = eos::state::save(before);
    const auto saved = f.session.save();
    EOS_REQUIRE(static_cast<bool>(expected) && static_cast<bool>(saved));
    EOS_REQUIRE(saved.blob == expected.blob);
  }

  // The Station Builder's module stays chosen while Balance and Shuttles are drawn.
  {
    Fixture f;
    f.ui.module = 0;
    f.click("Balance");
    EOS_REQUIRE(f.ui.tab == fe::Tab::Balance && f.ui.module == 0);
    f.click("Shuttles");
    EOS_REQUIRE(f.ui.tab == fe::Tab::Shuttles && f.ui.module == 0);
  }

  // The tab by F7, and after loading a save.
  {
    Fixture f;
    std::size_t count = f.flightCount();
    const auto unopened = f.session.save();
    EOS_REQUIRE(static_cast<bool>(unopened));
    f.key(ImGuiKey_F7);
    EOS_REQUIRE(f.ui.tab == fe::Tab::Shuttles);
    f.openedOnce(1, count);
    f.key(ImGuiKey_F5);
    f.key(ImGuiKey_F7);
    f.nothingNew(1, count);

    const auto opened = f.session.save();
    EOS_REQUIRE(static_cast<bool>(opened));
    fe::afterOutcome(f.ui, f.session.load(opened.blob), f.session.game());
    f.key(ImGuiKey_F7);
    f.nothingNew(1, count);

    fe::afterOutcome(f.ui, f.session.load(unopened.blob), f.session.game());
    count = f.flightCount();
    f.key(ImGuiKey_F7);
    f.openedOnce(2, count);
  }
  return 0;
}
