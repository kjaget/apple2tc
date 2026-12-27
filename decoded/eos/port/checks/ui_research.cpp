// The Research page (P11 T12): the labs with their goals and finds, the sixteen technologies, and
// what is told of the chosen one.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../frontend/Format.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Research.hpp"
#include "../game/queries/Texts.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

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

void startOnPage(UiFixture &f) {
  f.start();
  EOS_REQUIRE(f.click("Research") && f.ui.tab == fe::Tab::Research);
}

q::ResearchRow rowOf(const UiFixture &f, std::size_t id) {
  for (const auto &row : q::researchRows(f.game(), 0)) {
    if (row.id == id)
      return row;
  }
  EOS_REQUIRE(false);
  return {};
}

// A row for each type that is open, and the goal of each.
void checkLabs(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f);
  EOS_REQUIRE(q::researchRows(f.game(), 0).size() == 10);
  // The heading is the sum of the modules in research.
  EOS_REQUIRE(f.drawn("MODULES IN RESEARCH: 0") && f.drawn("NO LAB IS AT WORK"));
  for (const auto &name : kStartNames)
    EOS_REQUIRE(f.drawn(name));
  EOS_REQUIRE(!f.enabled("Energy Platform"));

  EOS_REQUIRE(rowOf(f, 9).goal == 1 && f.click("Breakthroughs##goal9-1") && rowOf(f, 9).goal == 2);
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None); // the key is not the card under it
  EOS_REQUIRE(f.click("Enhancements##goal9-0") && rowOf(f, 9).goal == 1);
  f.sent.clear(); // a press on the goal that is chosen sends nothing
  EOS_REQUIRE(f.click("Enhancements##goal9-0") && rowOf(f, 9).goal == 1 && f.sent.empty());

  // Player 0's Energy number at 50 opens the Energy Platform (10), as in ui_commerce.cpp.
  f.edit([](auto &state) { state.technologies[0].level_progress[0] = 50; });
  EOS_REQUIRE(q::researchRows(f.game(), 0).size() == 11 && f.enabled("Energy Platform"));
  for (const auto &name : kStartNames)
    EOS_REQUIRE(f.drawn(name));

  // After the mission there is nothing more to choose.
  f.start(Demo::kWon);
  EOS_REQUIRE(f.click("Research") && f.game().phase() == eos::game::Phase::kMissionEnd);
  EOS_REQUIRE(
      f.drawn("Breakthroughs##goal9-1") && !f.enabled("Breakthroughs##goal9-1") &&
      !f.enabled("Enhancements##goal9-0"));
}

// Last quarter's Enhancements and Breakthroughs, each with its own number (player record +$156+2m
// and +$17E+2m), in the row of the module and in this order; the modules at work and their cost.
void checkFinds(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f);
  f.edit([](auto &state) {
    state.players[0].enhancements[0] = 37;
    state.players[0].breakthroughs[0] = 59;
    state.players[0].research_count[0] = 4;
    state.players[0].research_count[3] = 2;
  });
  const auto lab = rowOf(f, 9);
  EOS_REQUIRE(lab.enhancements == 37 && lab.breakthroughs == 59 && lab.count == 4);
  EOS_REQUIRE(f.drawn("MODULES IN RESEARCH: 6") && !f.drawn("NO LAB IS AT WORK"));
  const auto items = f.items();
  const auto card = std::find_if(items.begin(), items.end(), [](const auto &item) {
    return item.label == "Solar Collector" && item.clickable;
  });
  EOS_REQUIRE(card != items.end());
  // Where the text is in the row, or a place left of everything when it is not.
  const auto within = [&](const std::string &value) {
    for (const auto &item : items) {
      if (item.label == value && item.lo.x >= card->lo.x && item.hi.x <= card->hi.x &&
          item.lo.y >= card->lo.y && item.hi.y <= card->hi.y)
        return item.lo.x;
    }
    std::cerr << "not in the row: " << value << '\n';
    EOS_REQUIRE(false);
    return 0.0f;
  };
  EOS_REQUIRE(within("37") < within("59") && within("x4") > within("59"));
  EOS_REQUIRE(within(fe::money(lab.totalOp)) > within("59"));
}

// SPONSORED stands at the labs that a sponsor of the player pays for; another player's sponsor does
// not count.
void checkSponsors(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f);
  const auto sponsored = [&](int player) {
    f.edit([&](auto &state) {
      state.players[0].research_count[0] = 1;
      if (player >= 0)
        state.technologies[0].sponsor = static_cast<std::uint8_t>(player);
    });
    return f.drawn("SPONSORED");
  };
  EOS_REQUIRE(!sponsored(-1) && f.drawn(fe::money(rowOf(f, 9).totalOp)));
  EOS_REQUIRE(!sponsored(1) && !rowOf(f, 9).sponsored);
  EOS_REQUIRE(sponsored(0) && rowOf(f, 9).sponsored);
  const float name = f.middleOf("Solar Collector").y, note = f.middleOf("SPONSORED").y;
  EOS_REQUIRE(note > name - 60.0f && note < name + 60.0f);
}

// A press on a technology chooses it and marks what belongs to it, as on the Commerce page.
void checkMarks(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f);
  const auto activities = q::activities(f.game(), 0);
  EOS_REQUIRE(activities.size() == 16);
  for (const std::size_t i : {std::size_t{1}, std::size_t{15}, std::size_t{0}}) {
    const auto &a = activities[i];
    EOS_REQUIRE(
        f.click(a.name + "##technology") && f.ui.activity == i &&
        f.ui.focus == fe::UiState::Focus::Activity);
    EOS_REQUIRE(f.drawn(a.name + "##markedActivity"));
    for (const auto &row : q::researchRows(f.game(), 0))
      EOS_REQUIRE(
          f.drawn(row.name + "##markedModule") ==
          (std::find(a.modules.begin(), a.modules.end(), row.id) != a.modules.end()));
    EOS_REQUIRE(
        f.click(a.name + "##technology") && f.ui.focus == fe::UiState::Focus::None &&
        f.ui.activity == i);
  }
  EOS_REQUIRE(
      f.click("Solar Collector") && f.ui.focus == fe::UiState::Focus::Module &&
      f.ui.focusIndex == 9);
  const auto fed = q::activitiesOfModule(f.game(), 9);
  EOS_REQUIRE(!fed.empty() && f.drawn("Solar Collector##markedModule"));
  for (const auto &a : activities)
    EOS_REQUIRE(
        f.drawn(a.name + "##markedActivity") ==
        (std::find(fed.begin(), fed.end(), a.index) != fed.end()));
  // A press on nothing: the middle of the view.
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  f.clickAt(ImVec2(size.x * 0.45f, size.y * 0.42f));
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None && !f.drawn("Solar Collector##markedModule"));

  // The same with a lab that is at work.
  f.start(Demo::kYear);
  EOS_REQUIRE(f.click("Research"));
  const auto rows = q::researchRows(f.game(), 0);
  const auto lab =
      std::find_if(rows.begin(), rows.end(), [](const auto &row) { return row.count != 0; });
  EOS_REQUIRE(lab != rows.end() && f.click(lab->name) && f.drawn(lab->name + "##markedModule"));
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::Module && f.ui.focusIndex == lab->id);
}

// Only what was pressed last is highlighted: a marked module takes that from the technology, which
// the head of the page still names.
void checkChosen(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f);
  const auto activities = q::activities(f.game(), 0);
  const auto chosen = [&] {
    std::vector<std::size_t> out;
    for (const auto &a : activities) {
      if (f.drawn(a.name + "##chosenActivity"))
        out.push_back(a.index);
    }
    return out;
  };
  const std::vector<std::size_t> none, second{1};
  const std::string row = activities[1].name + "##technology";

  // A technology, then a module.
  EOS_REQUIRE(f.click(row) && chosen() == second);
  EOS_REQUIRE(f.click("Solar Collector") && f.ui.focus == fe::UiState::Focus::Module);
  EOS_REQUIRE(chosen() == none && f.ui.activity == 1);
  // The mark cleared, by the module again or by a press on nothing: the row is chosen again.
  EOS_REQUIRE(f.click("Solar Collector") && f.ui.focus == fe::UiState::Focus::None);
  EOS_REQUIRE(chosen() == second);
  EOS_REQUIRE(f.click("Solar Collector") && chosen() == none);
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  f.clickAt(ImVec2(size.x * 0.45f, size.y * 0.42f));
  EOS_REQUIRE(f.ui.focus == fe::UiState::Focus::None && chosen() == second);

  // A module, then a technology.
  EOS_REQUIRE(f.click("Solar Collector") && chosen() == none);
  EOS_REQUIRE(f.click(row) && f.ui.focus == fe::UiState::Focus::Activity && chosen() == second);
  EOS_REQUIRE(f.click(row) && f.ui.focus == fe::UiState::Focus::None && chosen() == second);
}

// The chosen technology: its level and what the encyclopedia says, never cut; what a step takes
// from D on (Rebalanced), and the end of the scale.
void checkTechnologies(const Setting &setting) {
  UiFixture f(setting);
  startOnPage(f);
  for (const auto &a : q::activities(f.game(), 0)) {
    f.ui.activity = a.index;
    f.frames(2);
    const std::string level = std::string(1, a.levelLetter) + (a.levelProgress < 10 ? " 0" : " ") +
        std::to_string(a.levelProgress);
    EOS_REQUIRE(
        f.drawn(level + "##level" + std::to_string(a.index)) && f.drawn(eos::skin::upper(a.name)));
    // What the level counts for the score; the short form where there is little room.
    const std::string worth = std::to_string(a.points) + " Tech points";
    EOS_REQUIRE(
        f.drawn(worth) ||
        f.drawn(worth + ", " + std::to_string(a.pointsPerLetter) + " per letter"));
    std::string said;
    for (const auto line : q::libraryText("activity", a.index))
      said += (said.empty() ? "" : " ") + std::string(line);
    EOS_REQUIRE(!said.empty());
    for (const auto &item : f.items()) {
      if (item.label.size() > 5 && item.label.compare(item.label.size() - 5, 5, "##cut") == 0) {
        std::cerr << a.name << ": " << item.label << '\n';
        EOS_REQUIRE(false);
      }
    }
  }

  f.ui.activity = 0;
  f.frames(2);
  const std::string harder = "Each level takes 1.21 times the research of a level below D.";
  const std::string highest = "This is the highest level. More research brings nothing.";
  EOS_REQUIRE(!f.drawn(harder) && !f.drawn(highest));
  f.edit([](auto &state) { state.technologies[0].level_letter[0] = 'E'; });
  EOS_REQUIRE(f.drawn(harder) && !f.drawn(highest) && f.drawn("E 00##level0"));
  f.edit([](auto &state) {
    state.technologies[0].level_letter[0] = 'Z';
    state.technologies[0].level_progress[0] = 99;
    state.technologies[0].sponsor = 0;
  });
  EOS_REQUIRE(f.drawn(highest) && !f.drawn(harder) && f.drawn("Z 99##level0"));
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkLabs(setting);
    checkFinds(setting);
    checkSponsors(setting);
    checkMarks(setting);
    checkChosen(setting);
    checkTechnologies(setting);
  });
  std::cout << "ui_research passed\n";
  return 0;
}
