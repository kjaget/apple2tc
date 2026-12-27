// The Research page (P11 T12, 3.6): the labs at the left, the sixteen technologies at the right,
// and in the view between them the beams that run from the one to the other. Every number comes
// from game::queries; every change is an Intents helper.
#include "Research.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Research.hpp"
#include "../../game/queries/Standings.hpp"
#include "../../game/queries/Texts.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Flow.hpp"
#include "../skin/Scene.hpp"
#include "ActivityFocus.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// The research goal values of the Intents helper setGoal: 0 Enhancements (stored 1),
// 1 Breakthroughs (stored 2) (activities.md R12, Game::setResearchGoal).
constexpr std::uint8_t kGoalEnhancements = 0;
constexpr std::uint8_t kGoalBreakthroughs = 1;

// What a lab can be set to look for.
struct Goal {
  const char *name;
  Icon icon;
  ImU32 light;
  std::uint8_t value;
  const char *hint; // where the two are found equally often
};
constexpr Goal kGoals[] = {
    {"Enhancements",
     Icon::kEnhance,
     kEnhanceLight,
     kGoalEnhancements,
     "Four chances per module and quarter for 5 points each. Science Labs raise them."},
    {"Breakthroughs",
     Icon::kBreakthrough,
     kBreakLight,
     kGoalBreakthroughs,
     "One chance per module and quarter for 20 points. Science Labs raise it."}};

// The switch of a module type; with the words, or in a short row only with the icons.
void drawGoals(
    std::size_t player,
    const q::ResearchRow &row,
    bool playerTurn,
    Intents &out,
    const Box &box,
    bool words) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float gap = px(3), wide = (box.w() - gap) * 0.5f;
  for (std::size_t i = 0; i < std::size(kGoals); ++i) {
    const auto &goal = kGoals[i];
    const bool lit = (row.goal == 2) == (goal.value == kGoalBreakthroughs);
    const ImVec2 lo(box.lo.x + static_cast<float>(i) * (wide + gap), box.lo.y),
        hi(lo.x + wide, box.hi.y);
    const auto state =
        hit(std::string(goal.name) + "##goal" + std::to_string(row.id) + "-" +
                std::to_string(goal.value),
            lo,
            hi,
            playerTurn);
    if (state.pressed && !lit)
      out.list.push_back(setGoal(player, row.id, goal.value));
    const bool pale = row.count == 0; // it waits for the first lab
    piece(
        draw,
        lit ? Piece::kSegOn : Piece::kSeg,
        lo,
        hi,
        lit ? fade(goal.light, pale ? 0.62f : 1.0f) : IM_COL32_WHITE);
    if (state.hovered && !lit)
      draw->AddRectFilled(
          ImVec2(lo.x + 2, lo.y + 2), ImVec2(hi.x - 2, hi.y - 2), fade(goal.light, 0.22f));
    const ImU32 ink = lit ? IM_COL32(16, 20, 24, 255)
        : playerTurn      ? c.glassDim
                          : fade(c.glassDim, 0.5f);
    const float mid = (lo.y + hi.y) * 0.5f;
    if (words) {
      icon(draw, goal.icon, ImVec2(lo.x + px(15), mid), 16, ink);
      fitText(
          draw,
          Face::kBold,
          16.5f,
          ImVec2(lo.x + px(27), mid),
          ink,
          upper(goal.name),
          wide - px(32));
    } else {
      icon(draw, goal.icon, ImVec2((lo.x + hi.x) * 0.5f, mid), 17, ink);
    }
    if (state.hovered) {
      if (row.equalGoals)
        ImGui::SetTooltip("%s", goal.hint);
      else if (!words)
        ImGui::SetTooltip("%s", goal.name);
    }
  }
}

// What the last quarter end found, with the signs of the two: "3  1".
void drawFinds(
    ImDrawList *draw,
    float x,
    float mid,
    unsigned enhancements,
    unsigned breakthroughs,
    float size) {
  const auto &c = colours();
  for (const auto &[count, goal] :
       {std::pair(enhancements, &kGoals[0]), std::pair(breakthroughs, &kGoals[1])}) {
    const bool any = count != 0;
    const std::string value = std::to_string(count);
    icon(
        draw,
        goal->icon,
        ImVec2(x + px(size * 0.5f), mid),
        size,
        any ? goal->light : fade(c.glassDim, 0.45f));
    text(
        draw,
        Face::kFigures,
        size * 1.12f,
        ImVec2(x + px(size + 7), mid),
        any ? c.glass : fade(c.glassDim, 0.6f),
        value);
    x += px(size + 24) + width(Face::kFigures, size * 1.12f, value);
  }
}

// Where the beams of a module type leave the list, and of an activity arrive.
struct Port {
  std::size_t id;
  ImVec2 at;
  bool seen; // its row is in view
};

struct Hover {
  std::optional<std::size_t> module, activity;
};

constexpr float kLabHigh = 100.0f, kIdleHigh = 46.0f;

// A type with modules in research.
void drawLab(
    UiState &ui,
    const q::ResearchRow &row,
    bool playerTurn,
    Intents &out,
    const Box &box,
    bool marked,
    Hover &hover) {
  const auto &c = colours();
  ImGui::SetNextItemAllowOverlap();
  const auto state = hit(row.name, box.lo, box.hi);
  if (state.pressed)
    clickModule(ui, row.id);
  if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem))
    hover.module = row.id;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool on = row.count != 0;
  piece(draw, marked ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  if (marked)
    imgui::record(row.name + "##markedModule", box.lo, box.hi, false);
  if (hover.module == row.id && !marked)
    draw->AddRectFilled(
        ImVec2(box.lo.x + 2, box.lo.y + 2),
        ImVec2(box.hi.x - 2, box.hi.y - 2),
        fade(c.accent, 0.08f),
        px(4));
  modulePicture(
      draw,
      row.id,
      {ImVec2(box.lo.x + px(10), box.lo.y + px(10)), ImVec2(box.lo.x + px(98), box.hi.y - px(10))},
      on ? 1.0f : 0.5f,
      game::construction::UseState::kResearch);
  const float x = box.lo.x + px(108), right = box.hi.x - px(14), one = box.lo.y + px(22),
              two = box.lo.y + px(49);
  const std::string count = "x" + std::to_string(row.count);
  const float countWide = width(Face::kFigures, 24, count);
  text(draw, Face::kFigures, 24, ImVec2(right, one), on ? c.accent : c.glassDim, count, 1);
  fitText(
      draw,
      Face::kHead,
      22,
      ImVec2(x, one),
      on ? c.glass : c.glassDim,
      row.name,
      right - x - countWide - px(10));
  drawFinds(draw, x, two, row.enhancements.value_or(0), row.breakthroughs.value_or(0), 17);
  if (row.sponsored && on) {
    const float w = width(Face::kBold, 16, "SPONSORED");
    text(draw, Face::kBold, 16, ImVec2(right, two), c.goodGlass, "SPONSORED", 1);
    icon(draw, Icon::kSponsor, ImVec2(right - w - px(12), two), 18, c.goodGlass);
  } else {
    text(
        draw,
        Face::kFigures,
        20,
        ImVec2(right, two),
        on ? c.money : c.glassDim,
        money(row.totalOp),
        1);
  }
  drawGoals(
      ui.player,
      row,
      playerTurn,
      out,
      {ImVec2(x, box.hi.y - px(40)), ImVec2(right, box.hi.y - px(10))},
      true);
}

// A type without any: only what it would look for and what one costs to run.
void drawIdleLab(
    UiState &ui,
    const q::ResearchRow &row,
    bool playerTurn,
    Intents &out,
    const Box &box,
    bool marked,
    Hover &hover) {
  const auto &c = colours();
  ImGui::SetNextItemAllowOverlap();
  const auto state = hit(row.name, box.lo, box.hi);
  if (state.pressed)
    clickModule(ui, row.id);
  if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlappedByItem))
    hover.module = row.id;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(
      draw,
      marked                       ? Piece::kTileOn
          : hover.module == row.id ? Piece::kTileHot
                                   : Piece::kTile,
      box.lo,
      box.hi);
  if (marked)
    imgui::record(row.name + "##markedModule", box.lo, box.hi, false);
  const float mid = (box.lo.y + box.hi.y) * 0.5f;
  modulePicture(
      draw,
      row.id,
      {ImVec2(box.lo.x + px(8), box.lo.y + px(4)), ImVec2(box.lo.x + px(52), box.hi.y - px(4))},
      0.55f,
      game::construction::UseState::kInactive);
  const float keys = px(78), right = box.hi.x - px(8);
  drawGoals(
      ui.player,
      row,
      playerTurn,
      out,
      {ImVec2(right - keys, mid - px(14)), ImVec2(right, mid + px(14))},
      false);
  const std::string cost = money(row.opCostEach);
  text(draw, Face::kFigures, 18, ImVec2(right - keys - px(12), mid), c.glassDim, cost, 1);
  fitText(
      draw,
      Face::kBold,
      19,
      ImVec2(box.lo.x + px(60), mid),
      marked ? c.glass : c.glassDim,
      row.name,
      right - keys - px(26) - width(Face::kFigures, 18, cost) - box.lo.x - px(60));
}

// The console at the left. Returns where the beams leave it.
std::vector<Port> drawLabs(
    UiState &ui,
    Intents &out,
    const std::vector<q::ResearchRow> &rows,
    bool playerTurn,
    const ActivityFocus &focus,
    const Scene &scene,
    Hover &hover) {
  const auto &c = colours();
  const auto all = q::researchTotals(rows);
  const auto busy = [](const q::ResearchRow &row) {
    return row.count != 0 || row.enhancements.value_or(0) != 0 ||
        row.breakthroughs.value_or(0) != 0;
  };
  const auto working = static_cast<float>(std::count_if(rows.begin(), rows.end(), busy));
  const float idle = static_cast<float>(rows.size()) - working;
  Box box = scene.left;
  const float needed = px(48 + 78 + 14) + working * px(kLabHigh + 6) +
      (idle > 0 ? px(34) + idle * px(kIdleHigh + 4) : 0);
  if (!scene.consoles) // a panel is no longer than what is in it
    box.hi.y = std::min(box.hi.y, box.lo.y + needed);
  const float top =
      scenePart(scene, box, "Modules in Research: " + std::to_string(all.count), Icon::kResearch);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in, gap = px(8),
              third = (right - left - 2 * gap) / 3;
  const auto part = [&](int i) {
    return Box{
        ImVec2(left + static_cast<float>(i) * (third + gap), top),
        ImVec2(left + static_cast<float>(i) * (third + gap) + third, top + px(62))};
  };
  figure(draw, part(0), "TO OPERATE", money(all.cost), c.money);
  figure(
      draw,
      part(1),
      "SPONSORS PAY",
      money(all.sponsored),
      all.sponsored.ticks() != 0 ? c.goodGlass : c.glassDim);
  const Box finds = part(2);
  piece(draw, Piece::kInset, finds.lo, finds.hi);
  fitText(
      draw,
      Face::kBold,
      17,
      ImVec2(finds.mid().x, finds.lo.y + px(17)),
      c.glassDim,
      "FOUND LAST QTR",
      finds.w() - px(10),
      0.5f);
  const float findsWide = 2 * px(19 + 24) - px(17) +
      width(Face::kFigures, 19 * 1.12f, std::to_string(all.enhancements)) +
      width(Face::kFigures, 19 * 1.12f, std::to_string(all.breakthroughs));
  drawFinds(
      draw,
      finds.mid().x - findsWide * 0.5f,
      finds.lo.y + px(43),
      all.enhancements,
      all.breakthroughs,
      19);

  std::vector<Port> ports;
  const float glow = px(8); // the light round a marked card
  const Box list{ImVec2(left - glow, top + px(72)), ImVec2(right + glow, box.hi.y - px(10))};
  beginRegion("##labs", list);
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() - 2 * glow -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize - px(4) : 0.0f);
  float y = origin.y + px(4);
  // A technology that was just chosen: go to the first type that works on it, if none is seen.
  int &shown = *ImGui::GetStateStorage()->GetIntRef(ImGui::GetID("##shown"), -1);
  const int wanted = ui.focus == UiState::Focus::Activity ? static_cast<int>(ui.focusIndex) : -1;
  const bool seek = wanted != shown && wanted >= 0;
  shown = wanted;
  float first = -1.0f;
  bool seen = false;
  const auto place = [&](const q::ResearchRow &row, const Box &box) {
    if (!focus.hasModule(row.id))
      return;
    if (first < 0.0f)
      first = box.mid().y - ImGui::GetWindowPos().y;
    seen = seen || (box.lo.y >= list.lo.y && box.hi.y <= list.hi.y);
  };
  const auto port = [&](std::size_t id, float mid) {
    ports.push_back(
        {id,
         ImVec2(box.hi.x, std::clamp(mid, list.lo.y + px(10), list.hi.y - px(10))),
         mid > list.lo.y && mid < list.hi.y});
  };
  for (const auto &row : rows) {
    if (!busy(row))
      continue;
    const Box card{ImVec2(origin.x + glow, y), ImVec2(origin.x + glow + wide, y + px(kLabHigh))};
    drawLab(ui, row, playerTurn, out, card, focus.hasModule(row.id), hover);
    place(row, card);
    port(row.id, card.mid().y);
    y += px(kLabHigh + 6);
  }
  if (idle > 0) {
    if (working > 0)
      y += px(4);
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(origin.x + glow + px(2), y + px(13)),
        c.dim,
        "NOT IN RESEARCH",
        0,
        1.5f);
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(origin.x + glow + wide - px(98), y + px(13)),
        c.dim,
        "TO OPERATE",
        1,
        0.5f);
    y += px(29);
    for (const auto &row : rows) {
      if (busy(row))
        continue;
      const Box tile{ImVec2(origin.x + glow, y), ImVec2(origin.x + glow + wide, y + px(kIdleHigh))};
      drawIdleLab(ui, row, playerTurn, out, tile, focus.hasModule(row.id), hover);
      place(row, tile);
      port(row.id, tile.mid().y);
      y += px(kIdleHigh + 4);
    }
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, y - origin.y));
  if (seek && !seen && first >= 0.0f)
    ImGui::SetScrollFromPosY(first, 0.5f);
  ImGui::EndChild();
  return ports;
}

// A module type that a technology opens, and from which level on.
struct Unlock {
  std::size_t module;
  std::string name;
  int level;
};

struct Rival {
  std::string name;
  ImU32 light;
  std::vector<q::ActivityInfo> activities;
};

// The letters of the tracks. Those that are in play are twice as wide as the others.
struct Scale {
  int letters, played;
  float unit(float wide) const {
    return (wide - px(3) * static_cast<float>(letters - 1)) / static_cast<float>(letters + played);
  }
  float each(float wide, int letter) const {
    return unit(wide) * (letter < played ? 2.0f : 1.0f);
  }
  float from(float wide, int letter) const {
    return unit(wide) * static_cast<float>(letter + std::min(letter, played)) +
        px(3) * static_cast<float>(letter);
  }
};

// What the player's level counts for the score, and what a letter does.
std::string worthText(const q::ActivityInfo &a) {
  return std::to_string(a.points) + " Tech points, " + std::to_string(a.pointsPerLetter) +
      " per letter";
}

// The way from A 00 on: ten lamps a letter. Above it the levels that open a module, below it
// where the other players are.
void drawTrack(
    ImDrawList *draw,
    const Box &box,
    const Scale &scale,
    const q::ActivityInfo &a,
    const std::vector<Unlock> &unlocks,
    const std::vector<Rival> &rivals) {
  const auto &c = colours();
  const int level = levelValue(a.levelLetter, a.levelProgress);
  const auto at = [&](int value) {
    const int letter = std::clamp(value / 100, 0, scale.letters - 1);
    return box.lo.x + scale.from(box.w(), letter) +
        scale.each(box.w(), letter) * static_cast<float>(std::min(value - letter * 100, 100)) /
        100.0f;
  };
  // What the last quarter added is lit brighter; from D on a point is not a step any more.
  const int before = a.nextCost == 1000 ? std::max(0, level - static_cast<int>(a.found)) : level;
  const float mid = box.mid().y, half = px(7);
  for (int letter = 0; letter < scale.letters; ++letter) {
    const float x = box.lo.x + scale.from(box.w(), letter), each = scale.each(box.w(), letter);
    draw->AddRectFilled(
        ImVec2(x, mid - half), ImVec2(x + each, mid + half), IM_COL32(2, 6, 12, 210));
    const ImU32 light = levelLight(static_cast<char>('A' + letter));
    const int lamps = scale.letters > 8 ? 1 : 10;
    for (int i = 0; i < lamps; ++i) {
      const float a0 = x + each * static_cast<float>(i) / static_cast<float>(lamps),
                  a1 = x + each * static_cast<float>(i + 1) / static_cast<float>(lamps) -
          std::max(1.0f, px(1.2f));
      const int from = letter * 100 + i * 100 / lamps, to = letter * 100 + (i + 1) * 100 / lamps;
      const ImVec2 lo(a0, mid - half + px(2)), hi(a1, mid + half - px(2));
      draw->AddRectFilled(lo, hi, fade(light, 0.13f));
      const auto fill = [&](int first, int last, ImU32 colour) {
        const float u = std::clamp(
                        static_cast<float>(first - from) / static_cast<float>(to - from),
                        0.0f,
                        1.0f),
                    v = std::clamp(
                        static_cast<float>(last - from) / static_cast<float>(to - from),
                        0.0f,
                        1.0f);
        if (v > u)
          draw->AddRectFilled(
              ImVec2(a0 + (a1 - a0) * u, lo.y), ImVec2(a0 + (a1 - a0) * v, hi.y), colour);
      };
      fill(0, before, fade(light, 0.88f));
      fill(before, level, IM_COL32_WHITE);
    }
  }
  const float pin = px(4.5f);
  bool next = true;
  for (const auto &unlock : unlocks) {
    const float x = at(unlock.level);
    const bool open = unlock.level <= level;
    const ImU32 colour = open ? fade(c.glassDim, 0.75f) : next ? c.money : fade(c.money, 0.55f);
    next = next && open;
    draw->AddTriangleFilled(
        ImVec2(x - pin, mid - half - px(7)),
        ImVec2(x + pin, mid - half - px(7)),
        ImVec2(x, mid - half - px(1)),
        colour);
  }
  for (const auto &rival : rivals) {
    const auto &other = rival.activities[a.index];
    const float x = at(levelValue(other.levelLetter, other.levelProgress));
    draw->AddTriangleFilled(
        ImVec2(x - pin, mid + half + px(7)),
        ImVec2(x + pin, mid + half + px(7)),
        ImVec2(x, mid + half + px(1)),
        rival.light);
  }
}

// The console at the right. Returns where the beams arrive.
std::vector<Port> drawTechnologies(
    const game::Game &game,
    UiState &ui,
    const std::vector<q::ResearchRow> &rows,
    const std::vector<q::ActivityInfo> &activities,
    const std::vector<std::vector<Unlock>> &unlocks,
    const std::vector<Rival> &rivals,
    const ActivityFocus &focus,
    const Scene &scene,
    Hover &hover) {
  const auto &c = colours();
  const Box &box = scene.right;
  const float top = scenePart(scene, box, "Technologies", Icon::kAtom);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in;
  // The letters the tracks go through: A to D, or as far as anyone has come.
  Scale scale{4, 1};
  for (const auto &a : activities)
    scale.played = std::max(scale.played, levelValue(a.levelLetter, a.levelProgress) / 100 + 1);
  for (const auto &rival : rivals) {
    for (const auto &a : rival.activities)
      scale.played = std::max(scale.played, levelValue(a.levelLetter, a.levelProgress) / 100 + 1);
  }
  scale.letters = std::max(scale.letters, scale.played);
  const float nameWide = px(148), foundAt = left + px(12) + nameWide + px(42),
              levelAt = foundAt + px(66);
  const float picture = px(48), pictureAt = right - px(6) - picture, unlockAt = pictureAt - px(6);
  const Box tracks{ImVec2(levelAt + px(16), 0), ImVec2(unlockAt - px(52), 0)};
  // What the columns are.
  const float head = top + px(4);
  text(draw, Face::kBold, 16, ImVec2(foundAt, head), c.dim, "LAST QTR", 1);
  text(draw, Face::kBold, 16, ImVec2(levelAt, head), c.dim, "LEVEL", 1);
  for (int i = 0; i < scale.letters && scale.letters <= 12; ++i)
    text(
        draw,
        Face::kBold,
        16,
        ImVec2(tracks.lo.x + scale.from(tracks.w(), i) + scale.each(tracks.w(), i) * 0.5f, head),
        levelLight(static_cast<char>('A' + i)),
        std::string(1, static_cast<char>('A' + i)),
        0.5f);
  text(draw, Face::kBold, 16, ImVec2(right - px(6), head), c.dim, "OPENS NEXT", 1);

  std::vector<Port> ports;
  const float gap = px(4), from = top + px(16), high = (box.hi.y - px(12) - from - 15 * gap) / 16;
  for (const auto &a : activities) {
    const float y = std::round(from + static_cast<float>(a.index) * (high + gap));
    const Box row{ImVec2(left, y), ImVec2(right, std::round(y + high))};
    const float mid = row.mid().y;
    const auto state = hit(a.name + "##technology", row.lo, row.hi);
    if (state.pressed)
      clickActivity(ui, a.index);
    if (state.hovered)
      hover.activity = a.index;
    const bool chosen = activityChosen(ui, a.index);
    if (chosen)
      imgui::record(a.name + "##chosenActivity", row.lo, row.hi, false);
    piece(
        draw,
        chosen              ? Piece::kTileOn
            : state.hovered ? Piece::kTileHot
                            : Piece::kTile,
        row.lo,
        row.hi);
    if (focus.hasActivity(a.index)) {
      draw->AddRectFilled(
          ImVec2(row.lo.x + px(2), row.lo.y + px(2)),
          ImVec2(row.hi.x - px(2), row.hi.y - px(2)),
          fade(kResearchLight, 0.16f),
          px(2));
      imgui::record(a.name + "##markedActivity", row.lo, row.hi, false);
    }
    const ImU32 light = levelLight(a.levelLetter);
    draw->AddRectFilled(
        ImVec2(row.lo.x + px(3), row.lo.y + px(5)),
        ImVec2(row.lo.x + px(6), row.hi.y - px(5)),
        light);
    float nameRoom = nameWide;
    if (a.sponsored) {
      icon(
          draw, Icon::kSponsor, ImVec2(row.lo.x + px(12) + nameWide - px(4), mid), 18, c.goodGlass);
      nameRoom -= px(16);
    }
    fitText(draw, Face::kBold, 20, ImVec2(row.lo.x + px(14), mid), c.glass, a.name, nameRoom);
    if (a.found != 0)
      text(
          draw,
          Face::kFigures,
          20,
          ImVec2(foundAt, mid),
          c.goodGlass,
          "+" + std::to_string(a.found),
          1);
    else
      text(draw, Face::kFigures, 20, ImVec2(foundAt, mid), fade(c.glassDim, 0.5f), "-", 1);
    text(draw, Face::kFigures, 23, ImVec2(levelAt, mid), light, levelText(a), 1);
    imgui::record(levelText(a) + "##level" + std::to_string(a.index), row.lo, row.hi, false);
    const auto &opens = unlocks[a.index];
    drawTrack(
        draw,
        {ImVec2(tracks.lo.x, row.lo.y), ImVec2(tracks.hi.x, row.hi.y)},
        scale,
        a,
        opens,
        rivals);
    const int level = levelValue(a.levelLetter, a.levelProgress);
    const auto next = std::find_if(
        opens.begin(), opens.end(), [&](const Unlock &unlock) { return unlock.level > level; });
    if (next != opens.end()) {
      text(
          draw,
          Face::kFigures,
          18,
          ImVec2(unlockAt, mid),
          c.money,
          levelText(
              static_cast<char>('A' + next->level / 100), static_cast<unsigned>(next->level % 100)),
          1);
      modulePicture(
          draw,
          next->module,
          {ImVec2(pictureAt, row.lo.y + px(3)), ImVec2(pictureAt + picture, row.hi.y - px(3))});
    }
    if (state.hovered && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
      std::string tip = a.name + " is researched in";
      for (const auto id : a.modules) {
        const auto type =
            std::find_if(rows.begin(), rows.end(), [&](const auto &r) { return r.id == id; });
        tip += "\n   " + q::moduleName(game, id) +
            (type == rows.end()     ? " (not open yet)"
                 : type->count != 0 ? " x" + std::to_string(type->count)
                                    : "");
      }
      tip += "\n" + worthText(a);
      if (next != opens.end())
        tip += "\nIt opens " + next->name + " at " +
            levelText(
                   static_cast<char>('A' + next->level / 100),
                   static_cast<unsigned>(next->level % 100));
      ImGui::SetTooltip("%s", tip.c_str());
    }
    ports.push_back({a.index, ImVec2(box.lo.x, mid), true});
  }
  return ports;
}

// The chosen technology: what it is about, how far everybody is, and what comes next.
void drawTechnologyHead(
    const game::Game &game,
    const UiState &ui,
    const std::vector<q::ActivityInfo> &activities,
    const std::vector<std::vector<Unlock>> &unlocks,
    const std::vector<Rival> &rivals,
    const Scene &scene) {
  if (ui.activity >= activities.size())
    return;
  const auto &c = colours();
  sceneHead(scene);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &box = scene.head;
  const auto &a = activities[ui.activity];
  const bool plate = !scene.consoles;
  const ImU32 ink = plate ? c.ink : IM_COL32(240, 246, 252, 255),
              dim = plate ? c.dim : IM_COL32(176, 196, 214, 255);
  const float x = box.lo.x + px(18), right = box.hi.x - px(18);
  // Everybody's level, the player's own first. In a narrow view the names are two letters.
  const auto &setups = game.playerSetups();
  const bool narrow = box.w() < px(640);
  const float ranks = px(narrow ? 122 : 232);
  float y = box.lo.y + px(22);
  const float step = rivals.empty()
      ? px(24)
      : std::min(px(24), (box.h() - px(24)) / static_cast<float>(rivals.size() + 1));
  if (!plate) { // beams to the first technologies pass here
    const ImU32 dark = IM_COL32(2, 6, 14, 165), none = IM_COL32(2, 6, 14, 0);
    const float from = right - ranks - px(10),
                low = box.lo.y + px(38) + step * static_cast<float>(rivals.size());
    draw->AddRectFilledMultiColor(
        ImVec2(from - px(40), box.lo.y), ImVec2(from, low), none, dark, dark, none);
    draw->AddRectFilled(ImVec2(from, box.lo.y), ImVec2(right + px(6), low), dark);
  }
  const auto rank = [&](const std::string &name, ImU32 light, const q::ActivityInfo &level) {
    lamp(draw, ImVec2(right - ranks + px(8), y), 12, light);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(right - ranks + px(24), y),
        dim,
        narrow ? initials(name) : name,
        ranks - px(88));
    text(draw, Face::kFigures, 20, ImVec2(right, y), ink, levelText(level), 1);
    y += step;
  };
  if (ui.player < setups.size())
    rank(setups[ui.player].name, playerColour(setups[ui.player].color), a);
  for (const auto &rival : rivals)
    rank(rival.name, rival.light, rival.activities[a.index]);
  const float room = right - ranks - px(24) - x;
  const std::string name = upper(a.name);
  text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(26)), ink, name);
  text(
      draw,
      Face::kFigures,
      28,
      ImVec2(x + width(Face::kHead, 30, name) + px(16), box.lo.y + px(26)),
      levelLight(a.levelLetter),
      levelText(a));
  const float worthAt = x + width(Face::kHead, 30, name) + width(Face::kFigures, 28, levelText(a)) +
      px(32),
              worthRoom = x + room - worthAt;
  std::string worth = worthText(a);
  if (width(Face::kBody, 18, worth) > worthRoom)
    worth = std::to_string(a.points) + " Tech points";
  fitText(draw, Face::kBody, 18, ImVec2(worthAt, box.lo.y + px(28)), dim, worth, worthRoom);
  // The sentence of the encyclopedia.
  std::string about;
  for (const auto line : q::libraryText("activity", a.index))
    about += std::string(about.empty() ? "" : " ") + std::string(line);
  if (!about.empty()) {
    about.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(about.front())));
    about += ".";
  }
  const int lines = wrapped(
      draw,
      Face::kBody,
      18,
      ImVec2(x, box.lo.y + px(55)),
      dim,
      about,
      room,
      px(21),
      0,
      narrow ? 3 : 2);
  // What the next levels bring, or that they are hard to get.
  const int level = levelValue(a.levelLetter, a.levelProgress);
  std::string note;
  ImU32 colour = dim;
  if (a.lastLevel) {
    note = "This is the highest level. More research brings nothing.";
  } else if (a.nextCost != 1000) {
    char line[96];
    std::snprintf(
        line,
        sizeof line,
        "Each level takes %.2f times the research of a level below D.",
        a.nextCost / 1000.0);
    note = line;
  } else {
    for (const auto &unlock : unlocks[a.index]) {
      if (unlock.level > level) {
        note = unlock.name + " from " +
            levelText(
                   static_cast<char>('A' + unlock.level / 100),
                   static_cast<unsigned>(unlock.level % 100)) +
            " on";
        colour = plate ? c.warn : c.money;
        break;
      }
    }
  }
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(x, box.lo.y + px(static_cast<float>(59 + 21 * lines))),
      colour,
      note,
      room);
}

// From the labs to the technologies they feed. What is chosen or under the mouse stands out, and
// shows what could be: dashed for the types that have no module in research.
void drawBeams(
    ImDrawList *draw,
    const std::vector<q::ResearchRow> &rows,
    const std::vector<q::ActivityInfo> &activities,
    const std::vector<Port> &labs,
    const std::vector<Port> &technologies,
    const ActivityFocus &focus,
    const Hover &hover) {
  const bool any =
      hover.module || hover.activity || !focus.modules.empty() || !focus.activities.empty();
  const auto related = [&](std::size_t module, std::size_t activity) {
    if (hover.module)
      return *hover.module == module;
    if (hover.activity)
      return *hover.activity == activity;
    return focus.hasModule(module) && focus.hasActivity(activity);
  };
  struct Run {
    const q::ResearchRow *row;
    ImVec2 from, to;
    float strength;
  };
  std::vector<Run> runs;
  std::vector<float> lit(technologies.size(), 0.0f), out(labs.size(), 0.0f);
  for (std::size_t l = 0; l < labs.size(); ++l) {
    const auto row =
        std::find_if(rows.begin(), rows.end(), [&](const auto &r) { return r.id == labs[l].id; });
    for (std::size_t t = 0; t < technologies.size() && row != rows.end(); ++t) {
      const auto &a = activities[t];
      if (std::find(a.modules.begin(), a.modules.end(), row->id) == a.modules.end())
        continue;
      const bool chosen = any && related(row->id, a.index);
      if (row->count == 0) {
        if (chosen && labs[l].seen)
          dashes(
              draw,
              spaced(sweep(labs[l].at, technologies[t].at), px(4)),
              px(1.8f),
              fade(lerp(kResearchLight, IM_COL32_WHITE, 0.35f), 0.75f));
        continue;
      }
      const bool found = row->enhancements.value_or(0) + row->breakthroughs.value_or(0) != 0;
      const float strength = (!any         ? (found ? 0.9f : 0.62f)
                                  : chosen ? 1.0f
                                           : 0.20f) *
          (labs[l].seen ? 1.0f : 0.40f);
      runs.push_back({&*row, labs[l].at, technologies[t].at, strength});
      lit[t] = std::max(lit[t], strength);
      out[l] = std::max(out[l], strength);
    }
  }
  std::stable_sort(
      runs.begin(), runs.end(), [](const Run &a, const Run &b) { return a.strength < b.strength; });
  for (const auto &run : runs) {
    // A light for each find of the last quarter.
    std::vector<ImU32> pulses;
    for (unsigned i = 0; i < run.row->breakthroughs.value_or(0) && i < 4; ++i)
      pulses.push_back(kGoals[1].light);
    for (unsigned i = 0; i < run.row->enhancements.value_or(0) && i < 6; ++i)
      pulses.insert(
          pulses.begin() + static_cast<std::ptrdiff_t>(pulses.size() / 2), kGoals[0].light);
    beam(draw, sweep(run.from, run.to), px(2.2f), kResearchLight, run.strength, pulses);
  }
  draw->ChannelsSetCurrent(1); // on the edges of the consoles
  for (std::size_t l = 0; l < labs.size(); ++l) {
    if (labs[l].seen || out[l] > 0.0f)
      socket(draw, labs[l].at, kResearchLight, out[l]);
  }
  for (std::size_t t = 0; t < technologies.size(); ++t)
    socket(draw, technologies[t].at, kResearchLight, lit[t]);
}

} // namespace

void drawResearch(const game::Game &game, UiState &ui, Intents &out) {
  const auto rows = q::researchRows(game, ui.player);
  const auto activities = q::activities(game, ui.player);
  const bool playerTurn = q::topBar(game, ui.player).phase == game::Phase::kPlayerTurn;
  const ActivityFocus focus = makeActivityFocus(game, ui, activities);
  std::vector<Rival> rivals;
  for (const auto &other : q::standings(game)) {
    if (other.player != ui.player)
      rivals.push_back({other.name, playerColour(other.colour), q::activities(game, other.player)});
  }
  std::vector<std::vector<Unlock>> unlocks(activities.size());
  for (const auto &module : q::catalogue(game, ui.player)) {
    if (module.need && module.need->activity < unlocks.size())
      unlocks[module.need->activity].push_back(
          {module.id, module.name, levelValue(module.need->letter, module.need->number)});
  }
  for (auto &list : unlocks)
    std::sort(list.begin(), list.end(), [](const Unlock &a, const Unlock &b) {
      return a.level < b.level;
    });

  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  const Scene page = beginScene(
      "##research",
      chosenPlace(game, ui),
      narrow ? 416 : 440,
      narrow ? 600 : 676,
      narrow ? 139 : 118);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  // The beams lie under the consoles, but where they go is known only when those are drawn.
  Hover hover;
  draw->ChannelsSplit(2);
  draw->ChannelsSetCurrent(1);
  sceneSides(page);
  const auto labs = drawLabs(ui, out, rows, playerTurn, focus, page, hover);
  const auto technologies =
      drawTechnologies(game, ui, rows, activities, unlocks, rivals, focus, page, hover);
  draw->ChannelsSetCurrent(0);
  drawBeams(draw, rows, activities, labs, technologies, focus, hover);
  draw->ChannelsMerge();
  drawTechnologyHead(game, ui, activities, unlocks, rivals, page);

  const float mid = page.view.mid().x, foot = page.view.hi.y - px(26);
  if (q::researchTotals(rows).count == 0) {
    viewText(
        draw,
        Face::kHead,
        26,
        ImVec2(mid, page.view.mid().y),
        IM_COL32(240, 246, 252, 255),
        "NO LAB IS AT WORK",
        0.5f,
        1.0f);
    viewText(
        draw,
        Face::kBody,
        20,
        ImVec2(mid, page.view.mid().y + px(34)),
        IM_COL32(200, 216, 232, 255),
        "Set a module to Research on the Stations page.",
        0.5f);
  } else {
    // What the lights are.
    const std::string words[] = {"Enhancement, 5 points", "Breakthrough, 20 points"};
    const float all =
        width(Face::kBody, 18, words[0]) + width(Face::kBody, 18, words[1]) + px(2 * 26 + 30);
    float x = mid - all * 0.5f;
    piece(
        draw,
        Piece::kCard,
        ImVec2(x - px(16), foot - px(17)),
        ImVec2(x + all + px(16), foot + px(17)));
    for (std::size_t i = 0; i < 2; ++i) {
      icon(draw, kGoals[i].icon, ImVec2(x + px(9), foot + px(1)), 18, IM_COL32(0, 4, 12, 150));
      icon(draw, kGoals[i].icon, ImVec2(x + px(8), foot), 18, kGoals[i].light);
      viewText(
          draw, Face::kBody, 18, ImVec2(x + px(26), foot), IM_COL32(226, 236, 246, 255), words[i]);
      x += px(26 + 30) + width(Face::kBody, 18, words[i]);
    }
  }
  clearFocusOnEmptyClick(ui);
  endScene();
}

} // namespace eos::frontend
