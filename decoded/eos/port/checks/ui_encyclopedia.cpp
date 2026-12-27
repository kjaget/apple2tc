// The Encyclopedia (P11 T15): its five shelves, the search, what the pages say, and the ways from
// one page to another.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../data/generated/records.hpp"
#include "../game/queries/Activities.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Stations.hpp"
#include "../game/queries/Texts.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

const std::vector<std::string> kTopics =
    {"Planets and Orbits", "Station Classes", "Modules", "Activities", "Missions"};

void open(UiFixture &f) {
  f.start();
  EOS_REQUIRE(f.click("Encyclopedia") && f.ui.modal == fe::Modal::Encyclopedia);
  EOS_REQUIRE(f.ui.encyclopediaTopic == 0 && f.ui.encyclopediaEntry == 0);
}

void show(UiFixture &f, std::size_t topic, std::size_t entry) {
  f.ui.encyclopediaTopic = topic;
  f.ui.encyclopediaEntry = entry;
  f.ui.encyclopediaPlace = 0;
  f.frames(2);
}

// Each of the five shelves opens at its first entry, by a press or with the arrow keys the next.
void checkShelves(const Setting &setting) {
  UiFixture f(setting);
  open(f);
  const auto classes = q::stationsByClass(f.game(), 0);
  const auto modules = q::catalogue(f.game(), 0);
  const auto activities = q::activities(f.game(), 0);
  const auto targets = q::launchTargets(f.game());
  EOS_REQUIRE(
      classes.size() == 18 && modules.size() == 40 && activities.size() == 16 && !targets.empty());
  const std::vector<std::string> first = {
      targets.front().planetName,
      classes.front().className,
      modules.front().name,
      activities.front().name,
      std::string(eos::data::kGameStates[0].mission.name_text)};
  for (std::size_t t = 0; t < kTopics.size(); ++t) {
    EOS_REQUIRE(f.click(kTopics[t]) && f.ui.encyclopediaTopic == t && f.ui.encyclopediaEntry == 0);
    EOS_REQUIRE(f.enabled(first[t]));
    f.key(ImGuiKey_DownArrow);
    EOS_REQUIRE(f.ui.encyclopediaEntry == 1);
    f.key(ImGuiKey_UpArrow);
    f.key(ImGuiKey_UpArrow); // there is none before the first
    EOS_REQUIRE(f.ui.encyclopediaEntry == 0);
  }
  EOS_REQUIRE(f.click("Lunar Base") && f.ui.encyclopediaEntry == 4);
  EOS_REQUIRE(
      f.click("Station Classes") && f.click("Ore Mine") &&
      classes[f.ui.encyclopediaEntry].className == "Ore Mine");
  // All forty modules are in reach without scrolling.
  EOS_REQUIRE(f.click("Modules"));
  for (const auto &module : modules)
    EOS_REQUIRE(f.enabled(module.name));
  EOS_REQUIRE(f.click("Close##encyclopedia") && f.ui.modal == fe::Modal::None);
}

// A world with its places: each has its own words.
void checkWorlds(const Setting &setting) {
  UiFixture f(setting);
  open(f);
  const auto orbit = q::libraryText("orbit", 3);
  EOS_REQUIRE(orbit.size() == 1);
  EOS_REQUIRE(
      !f.drawn(std::string(orbit.front())) && f.click("Mars") &&
      f.drawn(std::string(orbit.front())));
  EOS_REQUIRE(f.click("Jupiter") && f.ui.encyclopediaEntry == 4);
  EOS_REQUIRE(
      f.click("Europa##place3") && f.ui.encyclopediaPlace == 3 &&
      !f.drawn(std::string(q::libraryText("orbit", 4).front())));
  f.key(ImGuiKey_DownArrow);
  EOS_REQUIRE(
      f.ui.encyclopediaEntry == 5 &&
      f.ui.encyclopediaPlace == 0); // the next world begins with itself
  f.key(ImGuiKey_UpArrow);
  EOS_REQUIRE(
      f.ui.encyclopediaEntry == 4 && !ImGui::GetIO().NavVisible); // they do not move ImGui's cursor
  // So it is by a press on another one, and on another shelf.
  EOS_REQUIRE(
      f.click("Europa##place3") && f.click("Saturn") && f.ui.encyclopediaEntry == 5 &&
      f.ui.encyclopediaPlace == 0);
  EOS_REQUIRE(f.click("Jupiter") && f.click("Europa##place3") && f.ui.encyclopediaPlace == 3);
  EOS_REQUIRE(f.click("Modules") && f.ui.encyclopediaEntry == 0 && f.ui.encyclopediaPlace == 0);
  // And when the search hides the world that is shown.
  EOS_REQUIRE(f.click(kTopics[0]) && f.click("Jupiter") && f.click("Europa##place3"));
  EOS_REQUIRE(f.click("Search##encyclopedia"));
  f.type("Saturn");
  EOS_REQUIRE(f.ui.encyclopediaEntry == 5 && f.ui.encyclopediaPlace == 0);
}

// The search keeps what has the word in its name, on every shelf; the case does not matter.
void checkSearch(const Setting &setting) {
  UiFixture f(setting);
  open(f);
  const std::string mars(q::libraryText("orbit", 3).front());
  for (const char *word : {"Mars", "mARS"}) {
    f.ui.encyclopediaSearch = word;
    f.frames(2);
    EOS_REQUIRE(
        f.ui.encyclopediaTopic == 0 && f.enabled("Mars") && !f.drawn("Earth") && f.drawn(mars));
  }
  f.ui.encyclopediaSearch = "Zzz";
  f.frames(2);
  EOS_REQUIRE(!f.drawn("Mars") && !f.drawn(mars) && f.drawn("Nothing here has that name."));
  EOS_REQUIRE(f.click("##nosearch") && f.ui.encyclopediaSearch.empty() && f.enabled("Earth"));

  // The arrow keys go through what is left while one types.
  EOS_REQUIRE(f.click("Search##encyclopedia"));
  f.type("ur");
  EOS_REQUIRE(
      f.enabled("Mercury") && f.enabled("Saturn") && f.enabled("Uranus") &&
      f.ui.encyclopediaEntry == 0);
  f.key(ImGuiKey_DownArrow);
  EOS_REQUIRE(f.ui.encyclopediaEntry == 5);
  f.key(ImGuiKey_DownArrow);
  f.key(ImGuiKey_DownArrow);
  EOS_REQUIRE(f.ui.encyclopediaEntry == 6);
  f.type("a");
  EOS_REQUIRE(
      f.ui.encyclopediaSearch == "ura" && f.ui.encyclopediaEntry == 6 && f.click("##nosearch"));

  EOS_REQUIRE(f.click("Search##encyclopedia"));
  f.type("ore");
  EOS_REQUIRE(f.ui.encyclopediaSearch == "ore" && f.click("Station Classes"));
  const auto classes = q::stationsByClass(f.game(), 0);
  EOS_REQUIRE(f.enabled("Ore Mine") && !f.drawn("Science Lab"));
  EOS_REQUIRE(
      classes[f.ui.encyclopediaEntry].className ==
      "Jupiter Explorer"); // the first of those that are left
  EOS_REQUIRE(f.click("##nosearch") && f.drawn("Science Lab"));
}

// The words of the game: each class has its description and what it takes, each activity its
// sentence, each mission its briefing, inside the window.
void checkWords(const Setting &setting) {
  UiFixture f(setting);
  open(f);
  const auto classes = q::stationsByClass(f.game(), 0);
  for (std::size_t i = 0; i < classes.size(); ++i) {
    show(f, 1, i);
    const auto entry = q::classLibraryEntry(classes[i].classCode);
    EOS_REQUIRE(entry);
    const auto lines = q::libraryText("class", *entry);
    EOS_REQUIRE(
        lines.size() == 2 && f.drawn(std::string(lines[0])) && f.drawn(std::string(lines[1])));
  }
  const auto activities = q::activities(f.game(), 0);
  for (std::size_t i = 0; i < activities.size(); ++i) {
    show(f, 3, i);
    const auto lines = q::libraryText("activity", activities[i].index);
    EOS_REQUIRE(
        lines.size() == 1 &&
        f.drawn(activities[i].name + " activities involve " + std::string(lines[0]) + "."));
    EOS_REQUIRE(
        f.drawn("TECH POINTS PER LETTER") &&
        f.drawn(std::to_string(activities[i].pointsPerLetter)));
  }
  show(f, 3, 10);
  EOS_REQUIRE(f.drawn(
      "Pharmaceutics activities involve the development and production of new pharmaceutic products in space."));

  const auto &play = f.game().state().play;
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  float tallest = 0.0f, lowest = size.y;
  for (std::size_t mission = 0; mission < 7; ++mission) {
    show(f, 4, mission);
    for (const auto &line :
         q::missionBriefing(mission, play.rebalanced, play.difficulty, play.shuttles)) {
      ImVec2 lo, hi;
      EOS_REQUIRE(f.headless.bounds(line, lo, hi));
      EOS_REQUIRE(lo.x > 0.0f && lo.y > 0.0f && hi.x < size.x && hi.y < size.y);
      tallest = std::max(tallest, hi.y - lo.y);
      lowest = std::min(lowest, hi.y - lo.y);
    }
  }
  EOS_REQUIRE(tallest > 1.5f * lowest); // the long ones take several lines
}

// From a station to a module that it is built from, and from there back.
void checkLinks(const Setting &setting) {
  UiFixture f(setting);
  open(f);
  const auto classes = q::stationsByClass(f.game(), 0);
  std::size_t parts = 0;
  for (std::size_t i = 0; i < classes.size(); ++i) {
    for (const auto &type : q::newStationOffer(f.game(), 0, classes[i].classCode).types) {
      if (type.code != classes[i].classCode)
        continue;
      for (const auto &part : type.parts) {
        ++parts;
        show(f, 1, i);
        EOS_REQUIRE(
            f.drawn(std::to_string(part.count)) &&
            f.click(q::moduleName(f.game(), part.module) + "##part"));
        EOS_REQUIRE(f.ui.encyclopediaTopic == 2 && f.ui.encyclopediaEntry == part.module);
        EOS_REQUIRE(
            f.click(classes[i].className + "##class") && f.ui.encyclopediaTopic == 1 &&
            f.ui.encyclopediaEntry == i);
      }
    }
  }
  EOS_REQUIRE(parts >= 10);
  // From a module to its technology, and from there to what is at work in it.
  show(f, 2, 9);
  const auto served = q::activitiesOfModule(f.game(), 9);
  const std::string activity = q::activities(f.game(), 0)[served.front()].name;
  EOS_REQUIRE(
      f.click(activity + "##works") && f.ui.encyclopediaTopic == 3 &&
      f.ui.encyclopediaEntry == served.front());
  EOS_REQUIRE(
      f.click("Solar Collector##atwork") && f.ui.encyclopediaTopic == 2 &&
      f.ui.encyclopediaEntry == 9);
  // What a module needs, and what a technology opens: the Energy Platform and Energy.
  const auto needy = q::catalogue(f.game(), 0)[10];
  EOS_REQUIRE(needy.need.has_value());
  show(f, 2, needy.id);
  EOS_REQUIRE(
      f.click(needy.need->name + "##need") && f.ui.encyclopediaTopic == 3 &&
      f.ui.encyclopediaEntry == needy.need->activity);
  EOS_REQUIRE(
      f.click(needy.name + "##opens") && f.ui.encyclopediaTopic == 2 &&
      f.ui.encyclopediaEntry == needy.id);
  // The Space Colony takes the ore of four kinds of station.
  const auto entryOf = [&](std::uint8_t code) {
    const auto found = std::find_if(
        classes.begin(), classes.end(), [&](const auto &row) { return row.classCode == code; });
    EOS_REQUIRE(found != classes.end());
    return static_cast<std::size_t>(found - classes.begin());
  };
  constexpr std::uint8_t kColony = 14;
  for (const std::uint8_t from :
       {std::uint8_t{20}, std::uint8_t{11}, std::uint8_t{12}, std::uint8_t{13}}) {
    show(f, 1, entryOf(kColony));
    EOS_REQUIRE(
        f.click(q::stationClassName(from) + "##from") && f.ui.encyclopediaTopic == 1 &&
        f.ui.encyclopediaEntry == entryOf(from));
  }
  // A page that is reached so is shown, whatever is searched.
  show(f, 1, entryOf(kColony));
  f.ui.encyclopediaSearch = "colony";
  f.frames(2);
  EOS_REQUIRE(
      f.click(q::stationClassName(20) + "##from") && f.ui.encyclopediaSearch.empty() &&
      f.ui.encyclopediaEntry == entryOf(20));
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkShelves(setting);
    checkWorlds(setting);
    checkSearch(setting);
    checkWords(setting);
    checkLinks(setting);
  });
  std::cout << "ui_encyclopedia passed\n";
  return 0;
}
