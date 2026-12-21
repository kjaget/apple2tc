// Checks the Standings screen and its News and MissionEnd modals (P11 T14, 3.6 "F6
// Standings"), headless.
#include <cstddef>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Format.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/Standings.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Standings.hpp"
#include "../game/queries/TopBar.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;

  // A game from SetupGame: the mission, slot 1 Human, slot 2 Computer, rule flags off.
  explicit Fixture(std::size_t mission) : headless(1280, 720) {
    fe::openNewGame(ui);
    fe::setMission(ui, mission);
    fe::setSlotType(ui.setup, 1, fe::SlotType::Computer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui));
    ui.tab = fe::Tab::Standings;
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

  // One frame of the Standings screen and its modals; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] { fe::drawStandings(game(), ui, out); });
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

  // The intent the top bar's Next Quarter confirmation sends on Yes (ui_stations checks
  // the button and the confirmation).
  void nextQuarter() {
    fe::Intents in;
    in.list.push_back(fe::nextQuarter());
    apply(in);
    frames(2);
  }
};

// Next Quarter until the mission ends; the Research mission has a quarter limit of at most 12.
void playToMissionEnd(Fixture &f) {
  for (int i = 0; i < 12 && f.game().phase() != eos::game::Phase::kMissionEnd; ++i)
    f.nextQuarter();
  EOS_REQUIRE(f.game().phase() == eos::game::Phase::kMissionEnd);
}

} // namespace

int main() {
  // The page: 16 activity rows, both players, the mission; no modal before the end.
  {
    Fixture f(0);
    const auto activities = q::activities(f.game(), 0);
    EOS_REQUIRE(activities.size() == 16);
    f.frame();
    for (const auto &activity : activities)
      EOS_REQUIRE(f.headless.drawn(activity.name));
    EOS_REQUIRE(q::standings(f.game()).size() == 2);
    EOS_REQUIRE(f.headless.drawn("Player 1") && f.headless.drawn("Apple 2"));
    const auto goal = q::missionGoal(f.game());
    EOS_REQUIRE(f.headless.drawn(goal.name));
    if (goal.techGoal != 0 && goal.missionGoal != 0) {
      EOS_REQUIRE(f.headless.drawn(
          "Goal: Tech >= " + std::to_string(goal.techGoal) +
          " and Mission >= " + std::to_string(goal.missionGoal)));
    }
    EOS_REQUIRE(f.headless.drawn("Legend: A-D, E+ as D"));
    EOS_REQUIRE(!f.headless.drawn("Restart mission"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::None);
  }

  // The mission end: the MissionEnd modal, then Restart mission starts the briefing.
  {
    Fixture f(0);
    playToMissionEnd(f);
    EOS_REQUIRE(f.ui.modal == fe::Modal::MissionEnd && f.ui.tab == fe::Tab::Standings);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Restart mission"));
    EOS_REQUIRE(f.headless.drawn("Title"));
    bool anyWinner = false;
    for (const auto &row : q::standings(f.game()))
      anyWinner = anyWinner || row.winner;
    EOS_REQUIRE(f.headless.drawn(anyWinner ? "VICTORY!" : "No Winner"));
    EOS_REQUIRE(f.click("Restart mission"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(f.game().phase() != eos::game::Phase::kMissionEnd);
  }

  // The mission end: Title leaves the game for the title screen.
  {
    Fixture f(0);
    playToMissionEnd(f);
    f.frame();
    EOS_REQUIRE(f.click("Title"));
    EOS_REQUIRE(f.ui.screen == fe::Screen::Title);
  }

  // The News modal opens over any tab: date line, the news lines of the last quarter end,
  // Close.
  {
    Fixture f(0);
    f.ui.tab = fe::Tab::Stations;
    f.ui.modal = fe::Modal::News;
    f.frame();
    EOS_REQUIRE(f.headless.drawn("EOS News, " + fe::date(q::topBar(f.game(), 0).date)));
    const auto lines = q::news(f.game());
    EOS_REQUIRE(!lines.empty());
    for (const auto &line : lines)
      EOS_REQUIRE(f.headless.drawn(line));
    EOS_REQUIRE(f.headless.drawn("Close"));
    EOS_REQUIRE(!f.headless.drawn("Restart mission"));
    EOS_REQUIRE(f.click("Close"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::None);
  }
  return 0;
}
