// Checks the Standings screen, the result it shows after a mission, and the News modal (P11
// T14, 3.6 "F6 Standings"), headless.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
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
#include "../state/State.hpp"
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

// A game of mission 1 (Dry Dock, goal Mission >= 200) with a player for each score, ranked
// after the quarter that ends the mission.
struct Score {
  std::uint16_t tech, mission;
};
std::string resultOf(const std::vector<Score> &scores) {
  constexpr std::uint16_t kGoal = 200;
  std::uint32_t best = 0;
  for (const auto &score : scores) {
    if (score.mission >= kGoal)
      best = std::max<std::uint32_t>(best, score.tech + score.mission);
  }
  eos::state::GameState state;
  {
    eos::app::GameSession session;
    fe::UiState ui;
    fe::openNewGame(ui);
    fe::setMission(ui, 1);
    for (std::size_t p = 1; p < scores.size(); ++p)
      fe::setSlotType(ui.setup, p, eos::game::PlayerKind::kHuman);
    EOS_REQUIRE(session.apply(fe::setupGameOf(ui.setup)).accepted);
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
  }
  state.play.winners = 0;
  for (std::size_t p = 0; p < scores.size(); ++p) {
    state.players[p].tech_points = scores[p].tech;
    state.players[p].mission_points = scores[p].mission;
    if (best != 0 && scores[p].mission >= kGoal &&
        static_cast<std::uint32_t>(scores[p].tech + scores[p].mission) == best)
      state.play.winners = static_cast<std::uint8_t>(state.play.winners | (3U << (2 * p)));
  }
  eos::app::GameSession session;
  EOS_REQUIRE(session.load(eos::state::save(state).blob).accepted);
  EOS_REQUIRE(q::missionGoal(session.game()).missionGoal == kGoal);
  return fe::missionResultText(q::ranking(session.game()), q::missionGoal(session.game()));
}

void checkResultTexts() {
  const auto is = [](const std::vector<Score> &scores, const std::string &expected) {
    const auto text = resultOf(scores);
    if (text != expected)
      std::cerr << "got: " << text << "\nexpected: " << expected << "\n";
    EOS_REQUIRE(text == expected);
  };
  is({{12, 200}}, "VICTORY! Player 1 finishes with 212 points");
  is({{40, 220}, {95, 200}, {10, 0}}, "VICTORY! Player 2 wins by 35 over Player 1 (295 to 260)");
  is({{50, 200}, {0, 250}, {9, 0}}, "VICTORY! Player 1 and Player 2 tie with 250 points");
  is({{50, 200}, {0, 250}, {30, 220}},
     "VICTORY! Player 1, Player 2 and Player 3 tie with 250 points");
  is({{10, 200}, {300, 0}}, "VICTORY! Player 1 wins (210 to 300): Player 2 missed the goal");
  is({{10, 100}, {300, 0}}, "No Winner: nobody reached the goal (Mission >= 200)");
  is({{0, 0}, {0, 0}}, "No Winner: nobody has any points");
}

} // namespace

int main() {
  checkResultTexts();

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
    EOS_REQUIRE(f.headless.drawn("Difficulty: Normal"));
    EOS_REQUIRE(!f.headless.drawn("Restart mission"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::None);
  }

  // The Mission part names the difficulty of the game.
  {
    Fixture f(0);
    fe::openNewGame(f.ui);
    f.ui.setup.difficulty = eos::game::MissionDifficulty::kHard;
    eos::app::GameSession session;
    EOS_REQUIRE(session.apply(fe::setupGameOf(f.ui.setup)).accepted);
    fe::UiState ui;
    ui.tab = fe::Tab::Standings;
    fe::Intents out;
    f.headless.frame([&] { fe::drawStandings(session.game(), ui, out); });
    EOS_REQUIRE(f.headless.drawn("Difficulty: Hard"));
  }

  // The mission end: the result on the Standings page with no modal over it, the other tabs
  // still open; then Restart mission starts the briefing.
  {
    Fixture f(0);
    playToMissionEnd(f);
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.tab == fe::Tab::Standings);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Mission result"));
    const auto result = fe::missionResultText(q::ranking(f.game()), q::missionGoal(f.game()));
    EOS_REQUIRE(f.headless.drawn(result));
    EOS_REQUIRE(f.headless.drawn("Legend: A-D, E+ as D"));
    f.ui.tab = fe::Tab::Commerce;
    f.frames(2);
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && !f.headless.drawn("Restart mission"));
    f.ui.tab = fe::Tab::Standings;
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Restart mission"));
    EOS_REQUIRE(f.headless.drawn("Title"));
    bool anyWinner = false;
    for (const auto &row : q::standings(f.game()))
      anyWinner = anyWinner || row.winner;
    EOS_REQUIRE(f.headless.drawn("VICTORY!") == anyWinner);
    EOS_REQUIRE(result.rfind(anyWinner ? "VICTORY! " : "No Winner: ", 0) == 0);
    EOS_REQUIRE(f.click("Restart mission"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(f.game().phase() != eos::game::Phase::kMissionEnd);
  }

  // A loaded finished game opens on its result.
  {
    Fixture f(0);
    playToMissionEnd(f);
    f.ui.tab = fe::Tab::Stations;
    fe::afterOutcome(f.ui, f.session.load(f.session.save().blob), f.game());
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.tab == fe::Tab::Standings);
    f.frame();
    EOS_REQUIRE(f.headless.drawn("Mission result"));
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
  // Previous stop at the ends, greyed; Exit News closes it.
  {
    Fixture f(0);
    f.ui.tab = fe::Tab::Stations;
    f.nextQuarter();
    EOS_REQUIRE(f.ui.modal == fe::Modal::News && f.ui.newsItem == 0);
    const auto labels = q::newsLabels();
    EOS_REQUIRE(labels.title == "EOS NEWS" && labels.via == "Via Satellite");
    EOS_REQUIRE(
        labels.next == "Next" && labels.previous == "Previous" && labels.exit == "Exit News");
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
    EOS_REQUIRE(!f.headless.click(labels.previous));
    EOS_REQUIRE(f.click(labels.next));
    EOS_REQUIRE(f.ui.newsItem == 1 && shown(1));
    EOS_REQUIRE(f.click(labels.previous));
    EOS_REQUIRE(f.ui.newsItem == 0 && shown(0));
    EOS_REQUIRE(!f.headless.click(labels.previous));
    for (std::size_t i = 1; i < pages.size(); ++i)
      EOS_REQUIRE(f.click(labels.next));
    EOS_REQUIRE(f.ui.newsItem == pages.size() - 1 && shown(pages.size() - 1));
    EOS_REQUIRE(!f.headless.click(labels.next));
    EOS_REQUIRE(f.click(labels.previous));
    EOS_REQUIRE(f.ui.newsItem == pages.size() - 2);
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
