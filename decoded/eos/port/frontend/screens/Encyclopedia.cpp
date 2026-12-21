// Encyclopedia modal (P11 T15, 3.6 "Encyclopedia"). Every number and game name comes
// from game::queries or the generated records; texts come from the library queries.
#include "Encyclopedia.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "../../data/generated/records.hpp"
#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Probes.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/Texts.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

// Topics in menu order: "16 Tech Areas" and "16 Commerce Categories" are one topic,
// and "Rules" became Missions (3.6 changes).
constexpr std::size_t kTopicCount = 5;
const char *const kTopicNames[kTopicCount] = {
    "Planets and Orbits",
    "Station Classes",
    "Modules",
    "Activities",
    "Missions",
};

// Height kept below the panes for the Close button and its spacing. Every pane takes the
// same reserve: the group of panes is as tall as its tallest child, so one child with a
// smaller reserve pushes Close past the window's bottom edge and a scrollbar appears.
constexpr float kFooterReserve = 40.0f;

// Records 0-6 are offered; record 7 is a duplicate from the saved mission disk (3.6).
constexpr std::size_t kMissionCount = 7;

// A planet with its bodies, from the probe target list (every non-empty body slot).
struct PlanetEntry {
  std::size_t planet{};
  std::string name;
  std::vector<q::LaunchTarget> bodies;
};

// The entries of every topic, read once per frame.
struct Lists {
  std::vector<PlanetEntry> planets;
  std::vector<q::ClassCount> classes;
  std::vector<q::ModuleInfo> modules;
  std::vector<q::ActivityInfo> activities;
};

Lists readLists(const game::Game &game, std::size_t player) {
  Lists lists;
  for (const auto &target : q::launchTargets(game, player)) {
    auto found = std::find_if(lists.planets.begin(), lists.planets.end(), [&](const auto &p) {
      return p.planet == target.planet;
    });
    if (found == lists.planets.end()) {
      lists.planets.push_back(PlanetEntry{target.planet, target.planetName, {}});
      found = lists.planets.end() - 1;
    }
    found->bodies.push_back(target);
  }
  lists.classes = q::stationsByClass(game, player);
  lists.modules = q::catalogue(game, player);
  lists.activities = q::activities(game, player);
  return lists;
}

std::vector<std::string> entryNames(const Lists &lists, std::size_t topic) {
  std::vector<std::string> names;
  switch (topic) {
  case 0:
    for (const auto &planet : lists.planets)
      names.push_back(planet.name);
    break;
  case 1:
    for (const auto &cls : lists.classes)
      names.push_back(cls.className);
    break;
  case 2:
    for (const auto &module : lists.modules)
      names.push_back(module.name);
    break;
  case 3:
    for (const auto &activity : lists.activities)
      names.push_back(activity.name);
    break;
  case 4:
    for (std::size_t m = 0; m < kMissionCount; ++m)
      names.emplace_back(eos::data::kGameStates[m].mission.name_text);
    break;
  default:
    break;
  }
  return names;
}

// The lines of a library or briefing text; the not-ported "--" when there are none.
template <typename Line>
void drawLines(const std::vector<Line> &lines) {
  if (lines.empty()) {
    imgui::notPorted("");
    return;
  }
  // Long texts wrap at the right edge of the detail pane.
  for (const auto &line : lines)
    imgui::wrappedText(std::string(line));
}

// The Orbit Library text of the planet and the Library text of each body.
void drawPlanet(const PlanetEntry &planet) {
  imgui::valueRow("Planet", planet.name);
  imgui::text("Orbit Library");
  drawLines(q::libraryText("orbit", planet.planet));
  for (const auto &body : planet.bodies) {
    imgui::text(body.name);
    // Key library-location:<planet>:<slot>; the body slot is the location slot.
    drawLines(q::libraryText("location:" + std::to_string(planet.planet), body.body));
  }
}

// The class name and its station count. The Class Library text is not ported: the
// data holds two class texts and no rule maps a class to its text index.
void drawClass(const q::ClassCount &cls) {
  imgui::valueRow("Class", cls.className);
  imgui::valueRow("Stations", std::to_string(cls.count));
  imgui::text("Class Library");
  imgui::notPorted("");
}

// Name, the stats of the module record, its Library text.
void drawModule(const q::ModuleInfo &module) {
  imgui::valueRow("Module", module.name);
  imgui::valueRow("Crew", std::to_string(module.crew));
  imgui::valueRow("Life", std::to_string(module.life));
  imgui::valueRow("GGym", std::to_string(module.galleyGym));
  imgui::valueRow("Pwr", std::to_string(module.power));
  imgui::valueRow("Tons", std::to_string(module.tons));
  imgui::valueRow("Price", money(module.price));
  imgui::valueRow("To Operate", money(module.opCost));
  imgui::valueRow("Base Charge", money(module.baseCharge));
  imgui::valueRow("Ready on shuttles", std::to_string(module.readyStock));
  imgui::text("Module Library");
  drawLines(q::libraryText("module", module.id));
}

void drawActivity(const game::Game &game, std::size_t player, const q::ActivityInfo &activity) {
  imgui::valueRow("Activity", activity.name);
  imgui::text("Activity Library");
  drawLines(q::libraryText("activity", activity.index));
  imgui::text("Modules In Activity");
  const auto modules = q::catalogue(game, player);
  std::string names;
  for (const auto id : activity.modules) {
    const auto found =
        std::find_if(modules.begin(), modules.end(), [&](const auto &m) { return m.id == id; });
    if (found == modules.end())
      continue;
    if (!names.empty())
      names += ", ";
    names += found->name;
  }
  imgui::wrappedText(names.empty() ? std::string("--") : names);
}

// The profile and the briefing of a mission record.
void drawMission(std::size_t mission) {
  imgui::valueRow("Mission", std::string(eos::data::kGameStates[mission].mission.name_text));
  imgui::text("Mission profile");
  drawLines(q::missionProfile(mission));
  imgui::text("Briefing");
  drawLines(q::missionBriefing(mission));
}

// The indices of the entries whose name contains the search text (all when it is empty).
std::vector<std::size_t> visibleEntries(
    const std::vector<std::string> &names,
    const std::string &search) {
  std::vector<std::size_t> visible;
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (search.empty() || names[i].find(search) != std::string::npos)
      visible.push_back(i);
  }
  return visible;
}

// The entry list of the topic, then the detail of the selected entry. A selection the
// search hides moves to the first visible entry.
void drawTopic(
    const game::Game &game,
    UiState &ui,
    const Lists &lists,
    const std::vector<std::string> &names) {
  const auto visible = visibleEntries(names, ui.encyclopediaSearch);
  if (!visible.empty() &&
      std::find(visible.begin(), visible.end(), ui.encyclopediaEntry) == visible.end())
    ui.encyclopediaEntry = visible.front();

  ImGui::BeginChild("##entries", ImVec2(300.0f, -kFooterReserve), ImGuiChildFlags_Borders);
  for (const std::size_t i : visible) {
    if (imgui::selectable(names[i], ui.encyclopediaEntry == i))
      ui.encyclopediaEntry = i;
  }
  ImGui::EndChild();
  ImGui::SameLine();

  ImGui::BeginChild("##detail", ImVec2(0.0f, -kFooterReserve), ImGuiChildFlags_Borders);
  const std::size_t entry = ui.encyclopediaEntry;
  const bool shown = std::find(visible.begin(), visible.end(), entry) != visible.end();
  if (shown) {
    switch (ui.encyclopediaTopic) {
    case 0:
      drawPlanet(lists.planets[entry]);
      break;
    case 1:
      drawClass(lists.classes[entry]);
      break;
    case 2:
      drawModule(lists.modules[entry]);
      break;
    case 3:
      drawActivity(game, ui.player, lists.activities[entry]);
      break;
    case 4:
      drawMission(entry);
      break;
    default:
      break;
    }
  }
  ImGui::EndChild();
}

} // namespace

void drawEncyclopedia(const game::Game &game, UiState &ui, Intents &out) {
  // The encyclopedia changes no game state, so it submits no intents.
  (void)out;
  if (ui.modal != Modal::Encyclopedia)
    return;
  const ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(
      ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
      ImGuiCond_Always,
      ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x * 0.70f, io.DisplaySize.y * 0.75f));
  ImGui::Begin(
      "Encyclopedia##modal",
      nullptr,
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
          ImGuiWindowFlags_NoSavedSettings);

  const Lists lists = readLists(game, ui.player);

  // The search field edits a copy of the text; the state keeps the text between frames.
  char search[128] = {};
  std::snprintf(search, sizeof search, "%s", ui.encyclopediaSearch.c_str());
  ImGui::SetNextItemWidth(300.0f);
  if (ImGui::InputText("Search##encyclopedia", search, sizeof search))
    ui.encyclopediaSearch = search;

  ImGui::BeginChild("##topics", ImVec2(200.0f, -kFooterReserve), ImGuiChildFlags_Borders);
  for (std::size_t t = 0; t < kTopicCount; ++t) {
    if (imgui::selectable(kTopicNames[t], ui.encyclopediaTopic == t)) {
      ui.encyclopediaTopic = t;
      ui.encyclopediaEntry = 0;
    }
  }
  ImGui::EndChild();
  ImGui::SameLine();

  ImGui::BeginGroup();
  drawTopic(game, ui, lists, entryNames(lists, ui.encyclopediaTopic));
  ImGui::EndGroup();

  if (imgui::button("Close##encyclopedia"))
    ui.modal = Modal::None;
  ImGui::End();
}

} // namespace eos::frontend
