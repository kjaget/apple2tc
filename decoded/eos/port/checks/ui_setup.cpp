// Title, New Game Setup, Briefing and Options screens (P11 T8).
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

#include "imgui.h"
#include "imgui_internal.h"

#include "../app/GameSession.hpp"
#include "../data/generated/records.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/NewGameSetup.hpp"
#include "../frontend/screens/Title.hpp"
#include "../game/queries/Texts.hpp"
#include "Require.hpp"

namespace {

using namespace eos::frontend;
namespace app = eos::app;
namespace game = eos::game;

struct Rig {
  eos::imgui::Headless gui;
  app::GameSession session;
  UiState ui;
  std::vector<Intent> emitted; // every intent a screen emitted, in order

  void frame() {
    Intents out;
    gui.frame([&] {
      switch (ui.screen) {
      case Screen::Title:
        drawTitle(session.game(), ui, out);
        break;
      case Screen::NewGameSetup:
        drawNewGameSetup(session.game(), ui, out);
        break;
      case Screen::Gameplay:
        drawBriefingModal(session.game(), ui);
        break;
      }
    });
    for (const auto &intent : out.list)
      emitted.push_back(intent);
    if (!out.list.empty())
      afterOutcomes(ui, session.apply(out), session.game());
  }

  // Draws a frame, queues a click and runs the three frames it needs.
  bool click(const std::string &label) {
    frame();
    if (!gui.click(label))
      return false;
    for (int i = 0; i < 3; ++i)
      frame();
    return true;
  }
};

template <class T>
std::size_t count(const std::vector<Intent> &list) {
  std::size_t n = 0;
  for (const auto &intent : list)
    n += std::holds_alternative<T>(intent) ? 1 : 0;
  return n;
}

void check_title_and_options() {
  Rig r;
  r.frame();
  for (const char *label : {"Earth Orbit Stations", "New Game", "Load Game", "Options", "Quit"})
    EOS_REQUIRE(r.gui.drawn(label));

  // The buttons share one width (widest label plus padding) and are centered.
  {
    const float expect = ImGui::CalcTextSize("Load Game").x + ImGui::GetStyle().FramePadding.x * 2;
    ImVec2 lo, hi;
    for (const char *label : {"New Game", "Load Game", "Options", "Quit"}) {
      EOS_REQUIRE(r.gui.bounds(label, lo, hi));
      EOS_REQUIRE(std::fabs((hi.x - lo.x) - expect) < 1.0f);
      EOS_REQUIRE(std::fabs((lo.x + hi.x) * 0.5f - 640.0f) < 1.0f);
    }
  }

  // Options opens the placeholder modal and Close closes it.
  EOS_REQUIRE(r.click("Options"));
  EOS_REQUIRE(r.ui.modal == Modal::Options);
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Close"));
  {
    ImVec2 lo, hi;
    EOS_REQUIRE(r.gui.bounds("Close", lo, hi));
    EOS_REQUIRE(std::fabs((lo.x + hi.x) * 0.5f - 640.0f) < 1.0f);
  }
  EOS_REQUIRE(r.click("Close"));
  EOS_REQUIRE(r.ui.modal == Modal::None);

  // Load Game emits LoadRequested; the session answers "host".
  EOS_REQUIRE(r.click("Load Game"));
  EOS_REQUIRE(count<LoadRequested>(r.emitted) == 1);
  EOS_REQUIRE(r.ui.screen == Screen::Title);

  // Quit emits Quit.
  EOS_REQUIRE(r.click("Quit"));
  EOS_REQUIRE(count<Quit>(r.emitted) == 1);
}

void check_start_and_briefing() {
  Rig r;
  r.frame();
  EOS_REQUIRE(r.click("New Game"));
  EOS_REQUIRE(r.ui.screen == Screen::NewGameSetup);
  r.frame();
  for (std::size_t m = 0; m < 7; ++m)
    EOS_REQUIRE(r.gui.drawn(std::string(eos::data::kGameStates[m].mission.name_text)));
  EOS_REQUIRE(r.gui.drawn("Research") && r.gui.drawn("Dry Dock") && r.gui.drawn("Shuttle!"));

  // The mission list sits inside the window's content region (padding from the left edge)
  // and lines up with the other left-pane headings.
  {
    const float padding = ImGui::GetStyle().WindowPadding.x;
    ImVec2 players_lo, players_hi, lo, hi;
    EOS_REQUIRE(r.gui.bounds("Players", players_lo, players_hi));
    EOS_REQUIRE(players_lo.x >= padding);
    for (std::size_t m = 0; m < 7; ++m) {
      EOS_REQUIRE(r.gui.bounds(std::string(eos::data::kGameStates[m].mission.name_text), lo, hi));
      EOS_REQUIRE(lo.x >= padding);
      // A selectable reaches half the item spacing left of its text.
      EOS_REQUIRE(std::fabs(lo.x - players_lo.x) <= ImGui::GetStyle().ItemSpacing.x * 0.5f + 1.0f);
      EOS_REQUIRE(hi.x <= 640.0f); // inside the left pane
    }
  }

  // The "You have started..." text and the empty summary lines are gone.
  for (const auto &line : game::queries::missionProfile(r.ui.setup.mission))
    EOS_REQUIRE(!r.gui.drawn(line));
  EOS_REQUIRE(!r.gui.drawn("You have started the Research Mission."));

  // The right pane shows the highlighted mission's briefing, right of the left pane, and
  // follows the selection.
  for (std::size_t m : {std::size_t(0), std::size_t(2), std::size_t(5)}) {
    r.ui.setup.mission = m;
    r.frame();
    const std::string name(eos::data::kGameStates[m].mission.name_text);
    EOS_REQUIRE(r.gui.drawn("Briefing: " + name));
    const auto briefing = game::queries::missionBriefing(m);
    EOS_REQUIRE(!briefing.empty());
    ImVec2 lo, hi;
    for (const auto line : briefing) {
      EOS_REQUIRE(r.gui.drawn(std::string(line)));
      EOS_REQUIRE(r.gui.bounds(std::string(line), lo, hi));
      EOS_REQUIRE(lo.x >= 640.0f);
    }
  }
  r.ui.setup.mission = 0;
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Start"));

  setSlotType(r.ui.setup, 1, SlotType::Computer);
  EOS_REQUIRE(r.ui.setup.slots[1].name == "Apple 2");
  r.frame();
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 1);
  EOS_REQUIRE(r.ui.screen == Screen::Gameplay);
  EOS_REQUIRE(r.ui.modal == Modal::Briefing);
  for (int i = 0; i < 3; ++i) // auto-resize settles over a frame or two
    r.frame();
  const auto letter = game::queries::briefingLetter();
  EOS_REQUIRE(!letter.empty());
  EOS_REQUIRE(r.gui.drawn(std::string(letter.front())));
  EOS_REQUIRE(r.gui.drawn("Begin"));

  // The modal is no wider than its widest text line plus window padding, or
  // than its title and Begin button need, and it is centred on the display.
  ImGuiWindow *modal = ImGui::FindWindowByName("Message from EOS Central");
  EOS_REQUIRE(modal != nullptr);
  const ImGuiStyle &style = ImGui::GetStyle();
  float widest = 0.0f;
  const auto measure = [&widest](std::string_view line) {
    widest = std::max(widest, ImGui::CalcTextSize(line.data(), line.data() + line.size()).x);
  };
  for (const auto line : letter)
    measure(line);
  for (const auto line : game::queries::missionBriefing(r.session.game().mission()))
    measure(line);
  const float chrome = std::max(ImGui::CalcTextSize("Message from EOS Central").x,
                                ImGui::CalcTextSize("Begin").x) +
                       style.FramePadding.x * 2.0f;
  const float pad = style.WindowPadding.x * 2.0f;
  EOS_REQUIRE(std::fabs(modal->SizeFull.x - (std::max(widest, chrome) + pad)) < 1.0f);
  // Height fits the content: the Begin button's bottom plus the bottom padding.
  ImVec2 beginMin;
  ImVec2 beginMax;
  EOS_REQUIRE(r.gui.bounds("Begin", beginMin, beginMax));
  EOS_REQUIRE(std::fabs((modal->Pos.y + modal->SizeFull.y) - (beginMax.y + style.WindowPadding.y)) <
              2.0f);
  const float displayHeight = ImGui::GetIO().DisplaySize.y;
  EOS_REQUIRE(modal->SizeFull.y < displayHeight * 0.9f + 1.0f);
  EOS_REQUIRE(std::fabs(modal->Pos.y + modal->SizeFull.y * 0.5f - displayHeight * 0.5f) < 1.0f);
  const float displayWidth = ImGui::GetIO().DisplaySize.x;
  EOS_REQUIRE(std::fabs(modal->Pos.x + modal->SizeFull.x * 0.5f - displayWidth * 0.5f) < 1.0f);
  ImVec2 textMin;
  ImVec2 textMax;
  EOS_REQUIRE(r.gui.bounds(std::string(letter.front()), textMin, textMax));
  EOS_REQUIRE(textMax.x <= modal->Pos.x + modal->SizeFull.x);

  EOS_REQUIRE(r.click("Begin"));
  EOS_REQUIRE(r.ui.modal == Modal::None);
}

void check_start_disabled() {
  Rig r;
  openNewGame(r.ui);
  setSlotType(r.ui.setup, 0, SlotType::Off);
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Start"));
  EOS_REQUIRE(!r.gui.click("Start"));
  EOS_REQUIRE(!setupStartable(r.ui.setup));
  // A computer-only table is not startable either.
  setSlotType(r.ui.setup, 1, SlotType::Computer);
  r.frame();
  EOS_REQUIRE(!r.gui.click("Start"));
  for (int i = 0; i < 4; ++i)
    r.frame();
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 0);
  EOS_REQUIRE(r.ui.screen == Screen::NewGameSetup);
}

void check_mission_rules() {
  Rig r;
  openNewGame(r.ui);
  r.frame();
  EOS_REQUIRE(r.click("Shuttle!"));
  EOS_REQUIRE(r.ui.setup.mission == 2);
  EOS_REQUIRE(r.ui.setup.shuttles && r.ui.setup.sponsors && r.ui.setup.ads);
  EOS_REQUIRE(r.click("Research"));
  EOS_REQUIRE(r.ui.setup.mission == 0);
  EOS_REQUIRE(!r.ui.setup.shuttles && !r.ui.setup.sponsors && !r.ui.setup.ads);

  // A box the player ticks reaches SetupGame, and the game keeps it.
  EOS_REQUIRE(r.click("[ ] Shuttles"));
  EOS_REQUIRE(r.ui.setup.shuttles && !r.ui.setup.ads);
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 1);
  const auto &sent = std::get<game::SetupGame>(r.emitted.back());
  EOS_REQUIRE(sent.mission == 0 && sent.shuttles && !sent.sponsors && !sent.ads);
  EOS_REQUIRE(r.session.game().ruleFlags().shuttles);
}

} // namespace

int main() {
  check_title_and_options();
  check_start_and_briefing();
  check_start_disabled();
  check_mission_rules();
  return 0;
}
