// The Standings page with the result after a mission, and the News (P11 T14).
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../frontend/Format.hpp"
#include "../frontend/screens/Standings.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Standings.hpp"
#include "../game/queries/Texts.hpp"
#include "../game/queries/TopBar.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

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

void open(UiFixture &f) {
  EOS_REQUIRE(f.click("Standings") && f.ui.tab == fe::Tab::Standings);
}

// The page: the players, the mission, sixteen technologies with everybody's level.
void checkPage(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  open(f);
  EOS_REQUIRE(f.drawn("STANDINGS") && !f.drawn("MISSION RESULT") && !f.drawn("Restart mission"));
  const auto players = q::standings(f.game());
  EOS_REQUIRE(players.size() == 2 && players[0].name == "Player 1" && players[1].name == "Apple 2");
  for (std::size_t p = 0; p < players.size(); ++p) {
    EOS_REQUIRE(f.drawn(players[p].name + "##race"));
    EOS_REQUIRE(
        f.drawn(std::to_string(players[p].total) + "##total" + std::to_string(players[p].player)));
    const auto activities = q::activities(f.game(), players[p].player);
    EOS_REQUIRE(activities.size() == 16);
    for (std::size_t a = 0; a < activities.size(); ++a) {
      const auto &level = activities[a];
      EOS_REQUIRE(f.drawn(level.name + "##ranks"));
      EOS_REQUIRE(f.drawn(
          std::string(1, level.levelLetter) + (level.levelProgress < 10 ? " 0" : " ") +
          std::to_string(level.levelProgress) + "##level" + std::to_string(p) + "." +
          std::to_string(a)));
    }
  }
  const auto goal = q::missionGoal(f.game());
  EOS_REQUIRE(
      f.drawn(goal.name) && f.drawn("DIFFICULTY") && f.drawn("Normal") && f.drawn("QUARTERS LEFT"));

  // A press on a technology goes to where it is researched.
  const auto activities = q::activities(f.game(), 0);
  for (const std::size_t a : {std::size_t{0}, std::size_t{15}}) {
    EOS_REQUIRE(f.click(activities[a].name + "##ranks"));
    EOS_REQUIRE(
        f.ui.tab == fe::Tab::Research && f.ui.activity == a &&
        f.ui.focus == fe::UiState::Focus::Activity);
    open(f);
  }
}

// What the mission asks for, and how hard it is.
void checkGoals(const Setting &setting) {
  for (const auto difficulty :
       {eos::game::MissionDifficulty::kEasy,
        eos::game::MissionDifficulty::kNormal,
        eos::game::MissionDifficulty::kHard}) {
    for (std::size_t mission = 0; mission < 7; ++mission) {
      UiFixture f(setting);
      f.start([&](fe::UiState &ui) {
        fe::setMission(ui, mission);
        ui.setup.difficulty = difficulty;
      });
      open(f);
      const auto goal = q::missionGoal(f.game());
      EOS_REQUIRE(f.drawn(goal.name) && f.drawn(std::string(q::difficultyName(difficulty))));
      const std::string points = goal.missionGoal != 0 ? std::to_string(goal.missionGoal)
          : goal.techGoal != 0                         ? std::to_string(goal.techGoal)
                                                       : "None";
      EOS_REQUIRE(f.drawn("GOAL") && f.drawn(points));
      EOS_REQUIRE(f.drawn("0 of " + points) == (points != "None"));
    }
  }
}

// After a year: places, totals and how far behind.
void checkYear(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kYear);
  open(f);
  const auto ranking = q::ranking(f.game());
  EOS_REQUIRE(ranking.size() == 4 && ranking.front().place == 1);
  for (const auto &entry : ranking) {
    const auto &row = entry.standing;
    EOS_REQUIRE(
        f.drawn(row.name + "##race") && f.drawn("Tech " + std::to_string(row.tech)) &&
        f.drawn("Mission " + std::to_string(row.mission)));
    EOS_REQUIRE(f.drawn(std::to_string(row.total) + "##total" + std::to_string(row.player)));
    if (entry.gap < 0)
      EOS_REQUIRE(
          f.drawn(std::to_string(-entry.gap) + " behind##gap" + std::to_string(row.player)));
  }
}

// To the end of the Research mission, which has at most 12 quarters.
void playToMissionEnd(UiFixture &f) {
  for (int i = 0; i < 12 && f.game().phase() != eos::game::Phase::kMissionEnd; ++i)
    f.send(fe::nextQuarter());
  EOS_REQUIRE(f.game().phase() == eos::game::Phase::kMissionEnd);
  f.frames(3);
}

// The mission end: the result on the Standings page with no dialog over it, the other pages still
// open; then Restart mission starts the briefing.
void checkEnd(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  playToMissionEnd(f);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.tab == fe::Tab::Standings);
  EOS_REQUIRE(f.drawn("MISSION RESULT") && f.drawn("Next Quarter") && !f.enabled("Next Quarter"));
  const auto result = fe::missionResultText(q::ranking(f.game()), q::missionGoal(f.game()));
  EOS_REQUIRE(f.drawn(result));
  bool anyWinner = false;
  for (const auto &row : q::standings(f.game()))
    anyWinner = anyWinner || row.winner;
  EOS_REQUIRE(f.drawn("VICTORY!") == anyWinner);
  EOS_REQUIRE(result.rfind(anyWinner ? "VICTORY! " : "No Winner: ", 0) == 0);
  EOS_REQUIRE(f.click("Commerce") && f.ui.modal == fe::Modal::None && !f.drawn("Restart mission"));
  open(f);
  EOS_REQUIRE(
      f.drawn("Main Menu##result") && f.click("Restart mission") &&
      f.ui.modal == fe::Modal::Briefing);
  EOS_REQUIRE(
      f.game().phase() != eos::game::Phase::kMissionEnd && q::topBar(f.game(), 0).quarter == 1);
  f.closeDialogs();

  // A finished game opens on its result when it is loaded.
  playToMissionEnd(f);
  f.ui.tab = fe::Tab::Stations;
  f.load(f.session.save().blob);
  EOS_REQUIRE(
      f.ui.modal == fe::Modal::None && f.ui.tab == fe::Tab::Standings && f.drawn("MISSION RESULT"));

  // Play on: the turn begins with the news on the Stations page, and the result does not come
  // again.
  const auto finished = f.session.save().blob;
  EOS_REQUIRE(f.enabled("Play on") && f.click("Play on"));
  EOS_REQUIRE(f.game().phase() == eos::game::Phase::kPlayerTurn);
  EOS_REQUIRE(f.ui.tab == fe::Tab::Stations && f.newsShown(0));
  f.closeDialogs();
  EOS_REQUIRE(f.enabled("Next Quarter"));
  open(f);
  EOS_REQUIRE(f.drawn("STANDINGS") && !f.drawn("MISSION RESULT") && !f.drawn("Play on"));
  f.send(fe::nextQuarter());
  f.frames(6);
  EOS_REQUIRE(f.game().phase() == eos::game::Phase::kPlayerTurn && f.newsShown(0));
  f.closeDialogs();
  f.load(finished);

  // Somebody else's network game: it is not restarted from here, and leaving asks first.
  f.ui.net.phase = fe::NetPhase::Playing;
  f.frames(3);
  EOS_REQUIRE(!f.drawn("Restart mission") && !f.drawn("Play on") && f.click("Main Menu##result"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmLeave && f.ui.screen == fe::Screen::Gameplay);
  EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::None);
  f.ui.net.host = true;
  f.frames(3);
  EOS_REQUIRE(f.drawn("Restart mission") && f.drawn("Play on"));
  f.ui.net = {};
  f.frames(3);
  // Main Menu asks, and then leaves the game for the title screen.
  EOS_REQUIRE(f.click("Main Menu##result") && f.ui.modal == fe::Modal::ConfirmQuit);
  EOS_REQUIRE(f.drawn("Leave this game?") && f.ui.screen == fe::Screen::Gameplay);
  EOS_REQUIRE(f.click("Leave without saving") && f.ui.screen == fe::Screen::Title && !f.ui.quit);
}

// EOS News (kb/notes/news.md 4): Next Quarter opens it at item 1 over any page, with the disk's
// labels, the quarter, where it comes from, the topic and the sentences; Next and Previous stop at
// the ends; a press on a headline goes to it; Exit News closes.
void checkNews(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(f.click("Next Quarter") && f.click("Yes"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::News && f.ui.newsItem == 0 && f.ui.tab == fe::Tab::Stations);
  const auto labels = q::newsLabels();
  EOS_REQUIRE(
      labels.via == "Via Satellite" && labels.next == "Next" && labels.previous == "Previous" &&
      labels.exit == "Exit News");
  const auto pages = q::newsPages(f.game());
  EOS_REQUIRE(pages.size() >= 5);
  const auto shown = [&](std::size_t i) { return f.newsShown(i) && f.drawn("SUMMER 1996"); };
  // Quarter 2 after the first Next Quarter.
  EOS_REQUIRE(pages[0].quarter == "Summer 1996 - 1" && f.drawn("VIA SATELLITE") && shown(0));
  EOS_REQUIRE(f.drawn(labels.previous) && !f.enabled(labels.previous));
  EOS_REQUIRE(f.click(labels.next) && shown(1) && f.click(labels.previous) && shown(0));
  for (std::size_t i = 1; i < pages.size(); ++i)
    EOS_REQUIRE(f.click(labels.next) && shown(i));
  EOS_REQUIRE(f.drawn(labels.next) && !f.enabled(labels.next));
  f.key(ImGuiKey_RightArrow);
  EOS_REQUIRE(shown(pages.size() - 1));
  f.key(ImGuiKey_LeftArrow);
  EOS_REQUIRE(shown(pages.size() - 2) && !f.drawn("Restart mission"));
  EOS_REQUIRE(!ImGui::GetIO().NavVisible); // they do not move ImGui's cursor

  // The list of all headlines at the side.
  const auto items = f.items();
  for (std::size_t i = 0; i < pages.size(); ++i) {
    const std::string end = "##headline" + std::to_string(i + 1);
    const auto row = std::find_if(items.begin(), items.end(), [&](const auto &item) {
      return item.label.size() > end.size() &&
          item.label.compare(item.label.size() - end.size(), end.size(), end) == 0;
    });
    EOS_REQUIRE(row != items.end() && row->clickable && f.click(row->label) && shown(i));
  }
  EOS_REQUIRE(f.click(labels.exit) && f.ui.modal == fe::Modal::None);
  // It can be read again, from the first item.
  EOS_REQUIRE(f.ui.newsItem != 0 && f.click("News") && f.ui.modal == fe::Modal::News && shown(0));
  f.ui.newsItem = 3;
  f.frames(2);
  EOS_REQUIRE(shown(3));
}

} // namespace

int main() {
  checkResultTexts();
  inEverySetting([](const Setting &setting) {
    checkPage(setting);
    checkGoals(setting);
    checkYear(setting);
    checkEnd(setting);
    checkNews(setting);
  });
  std::cout << "ui_standings passed\n";
  return 0;
}
