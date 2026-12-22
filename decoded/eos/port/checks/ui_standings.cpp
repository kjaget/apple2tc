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
#include "../game/queries/News.hpp"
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
    ui.setup.seed = 0;
    fe::setMission(ui, mission);
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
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

  // EOS News (kb/notes/news.md 4): Next Quarter opens it at item 1 over any tab with the
  // disk's labels, the quarter and item number, From, Topic and the sentence; Next and
  // Previous wrap around; Exit News closes it.
  {
    Fixture f(0);
    f.ui.tab = fe::Tab::Stations;
    f.nextQuarter();
    EOS_REQUIRE(f.ui.modal == fe::Modal::News && f.ui.newsItem == 0);
    const auto labels = q::newsLabels();
    EOS_REQUIRE(labels.title == "EOS NEWS" && labels.via == "Via Satellite");
    EOS_REQUIRE(labels.next == "Next" && labels.previous == "Previous" &&
                labels.exit == "Exit News");
    const auto pages = q::newsPages(f.game());
    EOS_REQUIRE(pages.size() >= 5);
    const auto shown = [&](std::size_t i) {
      const auto &page = pages[i];
      bool all = f.headless.drawn(page.quarter) && f.headless.drawn(page.from) &&
          f.headless.drawn(page.topic);
      for (const auto &line : page.lines)
        all = all && f.headless.drawn(line);
      return all;
    };
    f.frame();
    for (const auto &label : {labels.title, labels.via, labels.next, labels.previous, labels.exit})
      EOS_REQUIRE(f.headless.drawn(label));
    // Quarter 2 after the first Next Quarter: "Summer 1996 - 1".
    EOS_REQUIRE(pages[0].quarter == "Summer 1996 - 1");
    EOS_REQUIRE(shown(0));
    EOS_REQUIRE(f.click(labels.next));
    EOS_REQUIRE(f.ui.newsItem == 1 && shown(1));
    EOS_REQUIRE(f.click(labels.previous));
    EOS_REQUIRE(f.click(labels.previous));
    EOS_REQUIRE(f.ui.newsItem == pages.size() - 1 && shown(pages.size() - 1));
    EOS_REQUIRE(f.click(labels.next));
    EOS_REQUIRE(f.ui.newsItem == 0 && shown(0));
    EOS_REQUIRE(!f.headless.drawn("Restart mission"));
    EOS_REQUIRE(f.click(labels.exit));
    EOS_REQUIRE(f.ui.modal == fe::Modal::None);
    // The page shown is ui.newsItem.
    f.ui.newsItem = 3;
    f.ui.modal = fe::Modal::News;
    f.frame();
    EOS_REQUIRE(f.headless.drawn(pages[3].quarter));
  }
  return 0;
}
