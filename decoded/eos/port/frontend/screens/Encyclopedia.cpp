// The Encyclopedia (P11 T15, 3.6): five shelves of entries with their pictures at the left, the
// page of the chosen one at the right. Every number and game name comes from game::queries or the
// generated records; texts come from the library queries.
#include "Encyclopedia.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "../../data/generated/records.hpp"
#include "../../game/queries/Texts.hpp"
#include "../Format.hpp"
#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Shell.hpp"
#include "EncyclopediaPages.hpp"
#include "Exhibit.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// Topics in menu order: "16 Tech Areas" and "16 Commerce Categories" are one topic,
// and "Rules" became Missions (P11 3.6).
constexpr std::size_t kTopicCount = 5;
const char *const kTopicNames[kTopicCount] = {
    "Planets and Orbits",
    "Station Classes",
    "Modules",
    "Activities",
    "Missions",
};

constexpr Icon kTopicIcons[kTopicCount] =
    {Icon::kGlobe, Icon::kStation, Icon::kCommerce, Icon::kResearch, Icon::kFlag};

EncyclopediaLists readLists(const game::Game &game, std::size_t player) {
  EncyclopediaLists lists;
  for (const auto &target : q::launchTargets(game)) {
    auto found = std::find_if(lists.planets.begin(), lists.planets.end(), [&](const auto &p) {
      return p.planet == target.planet;
    });
    if (found == lists.planets.end()) {
      lists.planets.push_back(EncyclopediaWorld{target.planet, target.planetName, {}});
      found = lists.planets.end() - 1;
    }
    found->bodies.push_back(target);
  }
  lists.classes = q::stationsByClass(game, player);
  lists.modules = q::catalogue(game, player);
  lists.activities = q::activities(game, player);
  return lists;
}

std::vector<std::string> entryNames(const EncyclopediaLists &lists, std::size_t topic) {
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
    for (std::size_t m = 0; m < kMissions; ++m)
      names.emplace_back(eos::data::kGameStates[m].mission.name_text);
    break;
  default:
    break;
  }
  return names;
}

// The indices of the entries whose name passes the search (all when it is empty): case
// does not matter and "-word" excludes (ImGuiTextFilter).
std::vector<std::size_t> visibleEntries(
    const std::vector<std::string> &names,
    const std::string &search) {
  const ImGuiTextFilter filter(search.c_str());
  std::vector<std::size_t> visible;
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (filter.PassFilter(names[i].c_str()))
      visible.push_back(i);
  }
  return visible;
}

struct Shelf {
  std::size_t columns = 1, rows = 1; // that fill the list when nothing is searched
};

void entryRow(
    const game::Game &game,
    UiState &ui,
    const EncyclopediaLists &lists,
    std::size_t entry,
    const std::string &name,
    const Box &box) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool on = ui.encyclopediaEntry == entry;
  const auto state = hit(name, box.lo, box.hi);
  if (state.pressed) {
    ui.encyclopediaEntry = entry;
    ui.encyclopediaPlace = 0;
  }
  if (on || state.hovered) {
    draw->AddRectFilled(box.lo, box.hi, fade(c.accent, on ? 0.24f : 0.09f), px(3));
    if (on)
      draw->AddRectFilled(box.lo, ImVec2(box.lo.x + px(4), box.hi.y), c.accent);
  }
  const float y = box.mid().y, right = box.hi.x - px(12);
  const ImU32 ink = on ? c.glass : lerp(c.glassDim, c.glass, 0.6f);
  const Face face = on ? Face::kBold : Face::kBody;
  switch (ui.encyclopediaTopic) {
  case 0: {
    const auto &world = lists.planets[entry];
    drawGlobe(
        draw,
        world.planet,
        ImVec2(box.lo.x + px(46), y),
        px(world.planet == 0 || world.planet == 8 ? 34 : 50));
    text(
        draw,
        Face::kHead,
        23,
        ImVec2(box.lo.x + px(92), y - px(12)),
        on ? c.accent : c.glass,
        name);
    const std::size_t moons = world.bodies.size() - 1;
    std::string note = world.planet == 2 ? "4 places for stations"
        : moons == 0                     ? "No moon"
                     : std::to_string(moons) + (moons == 1 ? " moon" : " moons");
    text(draw, Face::kBody, 18, ImVec2(box.lo.x + px(92), y + px(14)), c.glassDim, note);
    // Lights for what the player has there.
    std::size_t probes = 0, stations = 0;
    for (const auto &probe : q::probes(game))
      probes += probe.owner == ui.player && probe.planet == world.planet && probe.quartersLeft == 0
          ? 1U
          : 0U;
    for (const auto &station : q::stations(game, ui.player))
      stations += station.planet == world.planet ? 1U : 0U;
    float x = right;
    for (const auto &[count, sign] :
         {std::pair(probes, Icon::kProbes), std::pair(stations, Icon::kStation)}) {
      if (count == 0)
        continue;
      text(draw, Face::kFigures, 19, ImVec2(x, y), c.goodGlass, std::to_string(count), 1);
      icon(draw, sign, ImVec2(x - px(26), y), 20, c.goodGlass);
      x -= px(52);
    }
    break;
  }
  case 1: {
    const auto &cls = lists.classes[entry];
    const ImVec2 mid(box.lo.x + px(28), y);
    const float half = box.h() * 0.46f;
    if (hasStationPicture(cls.classCode))
      typePicture(
          draw,
          cls.classCode,
          {ImVec2(mid.x - half, mid.y - half), ImVec2(mid.x + half, mid.y + half)});
    else
      icon(draw, typeIcon(cls.classCode), mid, 23, typeLight(cls.classCode));
    fitText(draw, face, 20, ImVec2(box.lo.x + px(56), y), ink, name, right - box.lo.x - px(100));
    if (cls.count != 0) {
      const std::string count = std::to_string(cls.count);
      text(draw, Face::kFigures, 19, ImVec2(right, y), c.goodGlass, count, 1);
      icon(
          draw,
          Icon::kStation,
          ImVec2(right - width(Face::kFigures, 19, count) - px(16), y),
          18,
          c.goodGlass);
    }
    break;
  }
  case 2: {
    const auto &module = lists.modules[entry];
    draw->AddRectFilled(
        ImVec2(box.lo.x + px(6), box.lo.y + px(6)),
        ImVec2(box.lo.x + px(9), box.hi.y - px(6)),
        fade(groupColour(module.group), module.available ? 1.0f : 0.5f));
    const Box shot{
        ImVec2(box.lo.x + px(13), box.lo.y + px(3)), ImVec2(box.lo.x + px(51), box.hi.y - px(3))};
    if (module.id == 39)
      icon(draw, Icon::kProbes, shot.mid(), 22, c.glass);
    else
      modulePicture(draw, module.id, shot, module.available ? 1.0f : 0.45f);
    fitText(
        draw,
        face,
        17,
        ImVec2(box.lo.x + px(57), y),
        module.available ? ink : fade(c.glassDim, 0.85f),
        name,
        box.hi.x - px(4) - box.lo.x - px(57));
    break;
  }
  case 3: {
    const auto &activity = lists.activities[entry];
    icon(
        draw,
        activityIcon(activity.index),
        ImVec2(box.lo.x + px(28), y),
        26,
        on ? kEnhanceLight : lerp(kEnhanceLight, c.glassDim, 0.45f));
    fitText(draw, face, 20, ImVec2(box.lo.x + px(56), y), ink, name, right - box.lo.x - px(120));
    text(
        draw,
        Face::kFigures,
        19,
        ImVec2(right, y),
        levelLight(activity.levelLetter),
        levelText(activity),
        1);
    break;
  }
  default: {
    const auto &play = game.state().play;
    const float patch = box.h() - px(10);
    missionPatch(draw, entry, ImVec2(box.lo.x + px(12) + patch * 0.5f, y), patch / scale());
    const float x = box.lo.x + px(28) + patch;
    fitText(draw, Face::kHead, 23, ImVec2(x, y - px(13)), on ? c.accent : c.glass, name, right - x);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x, y + px(14)),
        c.glassDim,
        missionLine(q::missionFacts(entry, play.difficulty, play.rebalanced, play.shuttles)),
        right - x);
    break;
  }
  }
}

} // namespace

void drawEncyclopedia(const game::Game &game, UiState &ui) {
  Box body;
  if (!beginDialog(
          "##encyclopedia",
          "Encyclopedia",
          Icon::kBook,
          1480,
          806,
          ui.modal == Modal::Encyclopedia,
          body))
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const EncyclopediaLists lists = readLists(game, ui.player);
  const bool searching = ui.encyclopediaSearch.find_first_not_of(' ') != std::string::npos;

  // The shelves; while something is searched, how much of it is on each.
  const float keys = px(48), gap = px(7), close = px(134), find = px(236);
  constexpr float kWide[] = {222, 194, 140, 150, 144};
  float x = body.lo.x;
  for (std::size_t t = 0; t < kTopicCount; ++t) {
    const ImVec2 lo(x, body.lo.y), hi(x + px(kWide[t]), body.lo.y + keys);
    if (segment(
            kTopicNames[t],
            lo,
            hi,
            ui.encyclopediaTopic == t,
            c.accent,
            true,
            18,
            kTopicIcons[t])) {
      ui.encyclopediaTopic = t;
      ui.encyclopediaEntry = 0;
      ui.encyclopediaPlace = 0;
    }
    if (searching) {
      const std::size_t found = visibleEntries(entryNames(lists, t), ui.encyclopediaSearch).size();
      const ImVec2 at(hi.x - px(12), lo.y + px(9));
      draw->AddCircleFilled(at, px(12), found != 0 ? c.goodGlass : c.glassDim, 24);
      text(draw, Face::kBold, 16, at, IM_COL32(8, 16, 26, 255), std::to_string(found), 0.5f);
    }
    x = hi.x + gap;
  }
  if (button(
          "Close##encyclopedia",
          ImVec2(body.hi.x - close, body.lo.y),
          ImVec2(body.hi.x, body.lo.y + keys),
          true,
          Icon::kCross,
          20))
    ui.modal = Modal::None;
  {
    const FieldRim rim;
    const float left = body.hi.x - close - px(12) - find;
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase);
    const float high = ImGui::GetFrameHeight();
    icon(draw, Icon::kFind, ImVec2(left + px(13), body.lo.y + keys * 0.5f), 24, c.dim);
    ImGui::SetCursorScreenPos(ImVec2(left + px(34), std::round(body.lo.y + (keys - high) * 0.5f)));
    ImGui::SetNextItemWidth(find - px(34) - (searching ? px(34) : 0.0f));
    std::array<char, 64> buffer{};
    ui.encyclopediaSearch.copy(buffer.data(), buffer.size() - 1);
    if (ImGui::InputTextWithHint("##encyclopediasearch", "Search", buffer.data(), buffer.size()))
      ui.encyclopediaSearch = buffer.data();
    imgui::record("Search##encyclopedia", ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), true);
    ImGui::PopFont();
    if (searching &&
        button(
            "##nosearch",
            ImVec2(left + find - px(30), body.lo.y + (keys - px(30)) * 0.5f),
            ImVec2(left + find, body.lo.y + (keys + px(30)) * 0.5f),
            true,
            Icon::kCross,
            16))
      ui.encyclopediaSearch.clear();
  }

  const auto names = entryNames(lists, ui.encyclopediaTopic);
  const auto visible = visibleEntries(names, ui.encyclopediaSearch);
  if (!visible.empty() &&
      std::find(visible.begin(), visible.end(), ui.encyclopediaEntry) == visible.end()) {
    ui.encyclopediaEntry = visible.front(); // the one that was chosen is hidden by the search
    ui.encyclopediaPlace = 0;
  }
  // The arrow keys go through the list, also while the search has the keyboard: it is of one line.
  takeKeys({ImGuiKey_UpArrow, ImGuiKey_DownArrow});
  if (!visible.empty()) {
    const auto at = static_cast<std::size_t>(
        std::find(visible.begin(), visible.end(), ui.encyclopediaEntry) - visible.begin());
    const bool down = ImGui::IsKeyPressed(ImGuiKey_DownArrow),
               up = ImGui::IsKeyPressed(ImGuiKey_UpArrow);
    if ((down && at + 1 < visible.size()) || (up && at > 0 && at < visible.size())) {
      ui.encyclopediaEntry = visible[down ? at + 1 : at - 1];
      ui.encyclopediaPlace = 0;
    }
  }

  const float top = body.lo.y + keys + px(12), side = px(400);
  const Box list{ImVec2(body.lo.x, top), ImVec2(body.lo.x + side, body.hi.y)};
  const Box page{ImVec2(list.hi.x + px(14), top), body.hi};
  piece(draw, Piece::kInset, list.lo, list.hi);
  constexpr Shelf kShelves[] = {{1, 9}, {1, 18}, {2, 20}, {1, 16}, {1, 7}};
  const Shelf shelf = kShelves[std::min<std::size_t>(ui.encyclopediaTopic, kTopicCount - 1)];
  const float pad = px(8),
              wide = (list.w() - 2 * pad - px(6) * static_cast<float>(shelf.columns - 1)) /
      static_cast<float>(shelf.columns);
  const float tall = (list.h() - 2 * pad) / static_cast<float>(shelf.rows);
  for (std::size_t i = 0; i < visible.size(); ++i) {
    const ImVec2 lo(
        list.lo.x + pad + static_cast<float>(i / shelf.rows) * (wide + px(6)),
        list.lo.y + pad + static_cast<float>(i % shelf.rows) * tall);
    entryRow(
        game,
        ui,
        lists,
        visible[i],
        names[visible[i]],
        {lo, ImVec2(lo.x + wide, lo.y + tall - px(2))});
  }
  const std::size_t entry = ui.encyclopediaEntry;
  if (visible.empty() || entry >= names.size()) {
    text(
        draw,
        Face::kBody,
        20,
        ImVec2(list.mid().x, list.lo.y + px(40)),
        c.glassDim,
        "Nothing here has that name.",
        0.5f);
    piece(draw, Piece::kInset, page.lo, page.hi);
    endDialog();
    return;
  }
  drawEncyclopediaPage(game, ui, lists, page);
  endDialog();
}

} // namespace eos::frontend
