// The Standings page (P11 T14, 3.6): a race to orbit. In the view every player's shuttle has
// climbed as high as the points that win the mission; at the left are the mission and the ranking,
// at the right the technologies of all players. After the mission's end the head says how it went.
// Every number comes from game::queries; restart and title are Intents.
#include "Standings.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <tuple>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Texts.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Flow.hpp"
#include "../skin/Scene.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// The levels of the technologies, one list per player in the order of the standings.
using Levels = std::vector<std::vector<q::ActivityInfo>>;

// "Tech >= a and Mission >= b"; a goal of 0 is left out (P11 3.6).
std::string goalText(const q::MissionGoal &goal) {
  std::string text;
  if (goal.techGoal != 0)
    text += "Tech >= " + std::to_string(goal.techGoal);
  if (goal.missionGoal != 0) {
    if (!text.empty())
      text += " and ";
    text += "Mission >= " + std::to_string(goal.missionGoal);
  }
  return text;
}

constexpr ImU32 kTechLight = kEnhanceLight, kMissionLight = kBreakLight;

// What the shuttles climb by: the points a mission has a goal for, or else all of them.
enum class Climb { kTotal, kMission, kTech };
Climb climbOf(const q::MissionGoal &goal) {
  return goal.missionGoal != 0 ? Climb::kMission
      : goal.techGoal != 0     ? Climb::kTech
                               : Climb::kTotal;
}
unsigned goalOf(const q::MissionGoal &goal) {
  return goal.missionGoal != 0 ? goal.missionGoal : goal.techGoal;
}
unsigned pointsOf(const q::Standing &player, Climb climb) {
  return climb == Climb::kMission ? player.mission
      : climb == Climb::kTech     ? player.tech
                                  : player.total;
}

// Who wins, in words.
std::string rulesText(const q::MissionGoal &goal) {
  if (goalOf(goal) == 0)
    return goal.endDate ? "The most points in " + date(*goal.endDate) + " win."
                        : "The most points win.";
  const std::string what = goal.missionGoal != 0
      ? std::to_string(goal.missionGoal) + " Mission points"
      : std::to_string(goal.techGoal) + " Tech points";
  if (goal.endDate)
    return "Reach " + what + " by " + date(*goal.endDate) +
        ". The best total among those who do wins.";
  return "The first with " + what +
      " ends the mission. The best total among those who have them wins.";
}

// Steps of a scale that goes up to `most`: a round number, not more than six of them.
unsigned stepOf(unsigned most) {
  for (unsigned ten = 1;; ten *= 10) {
    for (const unsigned step : {ten, ten * 2, ten * 5}) {
      if (most / step <= 6)
        return std::max(5U, step);
    }
  }
}

// Points of the two kinds in one row of lamps, against `most`.
void twoTone(ImDrawList *draw, const Box &box, unsigned first, unsigned second, unsigned most) {
  piece(draw, Piece::kTrack, box.lo, box.hi);
  const float in = px(2), step = std::max(3.0f, px(6));
  const ImVec2 lo(std::round(box.lo.x) + in, std::round(box.lo.y) + in),
      hi(std::round(box.hi.x) - in, std::round(box.hi.y) - in);
  const int count = std::max(1, static_cast<int>((hi.x - lo.x + 1) / step));
  const auto lamps = [&](unsigned points) {
    return most == 0 || points == 0
        ? 0
        : std::max(1, static_cast<int>(std::lround(static_cast<double>(points) * count / most)));
  };
  const int tech = lamps(first),
            all = std::max(lamps(first + second), tech + (second != 0 ? 1 : 0));
  for (int i = 0; i < count; ++i) {
    const float x = lo.x + static_cast<float>(i) * step;
    draw->AddRectFilled(
        ImVec2(x, lo.y),
        ImVec2(x + step - std::max(1.0f, px(1.5f)), hi.y),
        i < tech      ? kTechLight
            : i < all ? kMissionLight
                      : fade(colours().glassDim, 0.13f));
  }
}

void raceView(
    const Scene &scene,
    const UiState &ui,
    const std::vector<q::Standing> &players,
    const std::vector<q::Ranked> &ranking,
    const q::MissionGoal &goal,
    bool ended) {
  if (players.empty())
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Climb climb = climbOf(goal);
  const unsigned target = goalOf(goal);
  unsigned most = 0;
  for (const auto &player : players)
    most = std::max(most, pointsOf(player, climb));
  // The leader is near the upper end, but a goal is always in sight.
  const unsigned full = std::max({50U, most + most / 20, target + target / 10});
  const Box field{ImVec2(scene.view.lo.x, scene.head.hi.y), scene.view.hi};
  const float margin = px(58),
              lane = (field.w() - margin - px(12)) / static_cast<float>(players.size());
  // The picture of the launch is 9 units wide and 21.4 high.
  const float unit = std::clamp(
      std::min(std::min(lane, px(260)) * 0.44f / 9.0f, field.h() * 0.26f / 21.4f), px(3), px(14));
  const float wide = 9.0f * unit, high = 21.4f * unit;
  const float ground = field.hi.y - px(54), peak = field.lo.y + px(ended ? 96 : 74),
              range = ground - high - peak;
  const auto noseAt = [&](unsigned points) {
    return ground - high - range * static_cast<float>(points) / static_cast<float>(full);
  };
  const float now = static_cast<float>(ImGui::GetTime());

  // The heights.
  const unsigned step = stepOf(full);
  for (unsigned points = 0; points <= full; points += step) {
    const float y = std::round(noseAt(points));
    if (target != 0 && std::abs(y - noseAt(target)) < px(26))
      continue;
    dashes(
        draw,
        spaced({ImVec2(field.lo.x + margin, y), ImVec2(field.hi.x - px(14), y)}, px(5)),
        1.0f,
        IM_COL32(206, 226, 246, points == 0 ? 110 : 62));
    viewText(
        draw,
        Face::kFigures,
        17,
        ImVec2(field.lo.x + margin - px(10), y),
        IM_COL32(196, 214, 232, 255),
        std::to_string(points),
        1);
  }
  if (target != 0) {
    const float y = std::round(noseAt(target));
    const ImU32 light = c.goodGlass;
    beam(
        draw,
        spaced({ImVec2(field.lo.x + margin, y), ImVec2(field.hi.x - px(14), y)}, px(8)),
        px(2),
        light,
        0.8f);
    viewText(
        draw, Face::kBold, 17, ImVec2(field.lo.x + margin - px(8), y - px(11)), light, "GOAL", 1);
    viewText(
        draw,
        Face::kFigures,
        19,
        ImVec2(field.lo.x + margin - px(8), y + px(10)),
        light,
        std::to_string(target),
        1);
  }

  for (std::size_t i = 0; i < players.size(); ++i) {
    const auto &player = players[i];
    const unsigned points = pointsOf(player, climb);
    const float x = std::round(field.lo.x + margin + lane * (static_cast<float>(i) + 0.5f));
    const float nose =
                    noseAt(points) + std::sin(now * 1.7f + static_cast<float>(i) * 1.9f) * px(1.6f),
                foot = nose + high;
    const ImU32 light = playerColour(player.colour);
    if (player.player == ui.player) { // one's own lane is lit
      const ImU32 lit = fade(c.accent, 0.13f), none = fade(c.accent, 0.0f);
      const float half = std::min(lane, px(230)) * 0.5f, dawn = field.lo.y + px(150);
      for (const float side : {-1.0f, 1.0f}) {
        const ImVec2 upper(x + side * half, field.lo.y), lower(x + side * half, dawn);
        draw->AddRectFilledMultiColor(upper, ImVec2(x, dawn), none, none, lit, none);
        draw->AddRectFilledMultiColor(lower, ImVec2(x, field.hi.y), none, lit, lit, none);
      }
    }
    // The trail: as long as the points, the ones of the missions above those of research.
    if (points != 0) {
      const ImVec2 engine(x, foot - unit * 0.6f), start(x, scene.page.hi.y);
      for (const float soft : {1.0f, 0.82f, 0.64f, 0.46f}) // smoke, thin at its edges
        stream(
            draw,
            {engine, start},
            wide * 0.46f * soft,
            wide * 1.10f * soft,
            IM_COL32(255, 255, 255, 24),
            IM_COL32(255, 255, 255, 7));
      const unsigned upper = climb == Climb::kTotal ? player.mission
          : climb == Climb::kMission                ? points
                                                    : 0;
      const float all = start.y - engine.y,
                  split = engine.y + all * static_cast<float>(upper) / static_cast<float>(points);
      const float narrow = wide * 0.15f, broad = wide * 0.27f,
                  at = ImLerp(narrow, broad, (split - engine.y) / std::max(1.0f, all)), run = 0.55f;
      if (split > engine.y + 1)
        stream(
            draw,
            spaced({engine, ImVec2(x, split)}, px(12)),
            narrow,
            at,
            fade(kMissionLight, 0.95f),
            fade(kMissionLight, 0.80f),
            run);
      if (start.y > split + 1)
        stream(
            draw,
            spaced({ImVec2(x, split), start}, px(12)),
            at,
            broad,
            fade(kTechLight, 0.90f),
            fade(kTechLight, 0.62f),
            run,
            split - engine.y);
      const auto label = [&](float from, float to, unsigned value, const char *what, ImU32 colour) {
        if (to - from < px(50) || value == 0 || lane < px(150))
          return;
        const float mid = (from + to) * 0.5f, left = x + wide * 0.5f + px(14); // beside the fire
        const float room = std::max(
            width(Face::kFigures, 20, std::to_string(value)), width(Face::kBody, 17, what));
        draw->AddRectFilled(
            ImVec2(left - px(7), mid - px(22)),
            ImVec2(left + room + px(7), mid + px(23)),
            IM_COL32(3, 9, 19, 150),
            px(look() == Look::kMissionControl
                   ? 0
                   : 5)); // the haze of the Earth is as light as the figures
        viewText(
            draw, Face::kFigures, 20, ImVec2(left, mid - px(9)), colour, std::to_string(value));
        viewText(
            draw, Face::kBody, 17, ImVec2(left, mid + px(11)), IM_COL32(214, 226, 238, 255), what);
      };
      const float below = foot + unit * 5.0f; // clear of the fire
      label(
          std::max(engine.y, std::min(below, split - px(51))),
          split,
          upper,
          "Mission",
          lerp(kMissionLight, IM_COL32_WHITE, 0.35f));
      label(
          split, start.y - px(6), points - upper, "Tech", lerp(kTechLight, IM_COL32_WHITE, 0.35f));
    }
    const ImVec2 lo(x - wide * 0.5f, nose), hi(x + wide * 0.5f, foot);
    // The engines never stop: nothing hangs in the sky without them.
    const auto &flames = textures().flames;
    const auto frame =
        static_cast<std::size_t>(now * 13.0f + static_cast<float>(i) * 1.3f) % flames.size();
    picture(
        draw, flames[frame], ImVec2(lo.x, foot - unit * 2.8f), ImVec2(hi.x, foot + unit * 9.2f));
    picture(draw, textures().tank, lo, hi, lerp(light, IM_COL32_WHITE, 0.12f));
    picture(draw, textures().stack, lo, hi);
  }

  // The names lie over everything.
  for (std::size_t i = 0; i < players.size(); ++i) {
    const auto &player = players[i];
    const unsigned points = pointsOf(player, climb);
    const float x = std::round(field.lo.x + margin + lane * (static_cast<float>(i) + 0.5f)),
                nose = noseAt(points), room = lane - px(8);
    const auto row = std::find_if(ranking.begin(), ranking.end(), [&](const auto &r) {
      return r.standing.player == player.player;
    });
    const bool first = row != ranking.end() && row->place == 1 && player.total != 0;
    const float name = nose - px(48),
                wideName = std::min(room - px(24), width(Face::kBold, 20, player.name));
    const float from = x - (wideName + px(22)) * 0.5f;
    lamp(draw, ImVec2(from + px(7), name), 13, playerColour(player.colour));
    const ImU32 ink = player.player == ui.player ? IM_COL32_WHITE : IM_COL32(216, 228, 240, 255),
                shade = IM_COL32(0, 4, 12, 150);
    fitText(
        draw,
        Face::kBold,
        20,
        ImVec2(from + px(23), name + px(1.5f)),
        shade,
        player.name,
        wideName + 1);
    fitText(draw, Face::kBold, 20, ImVec2(from + px(22), name), ink, player.name, wideName + 1);
    const std::string figure = std::to_string(points);
    viewText(draw, Face::kFigures, 28, ImVec2(x, nose - px(19)), ink, figure, 0.5f);
    if (first && !ended)
      icon(
          draw,
          Icon::kTrophy,
          ImVec2(x + width(Face::kFigures, 28, figure) * 0.5f + px(18), nose - px(20)),
          20,
          c.money);
    if (ended && player.winner)
      viewText(draw, Face::kHead, 22, ImVec2(x, name - px(26)), c.money, "VICTORY!", 0.5f, 1.0f);
    imgui::record(
        player.name + "##race",
        ImVec2(x - lane * 0.5f, name - px(12)),
        ImVec2(x + lane * 0.5f, nose),
        false);
  }
}

constexpr float kPatchRoom = 108; // of the mission's patch, beside which its name and rules are

// The two parts of the console at the left: what the mission asks for, and who is where.
void ranksMission(
    const Scene &scene,
    const Box &box,
    std::size_t mission,
    const q::MissionGoal &goal,
    unsigned quarter,
    unsigned limit,
    bool ended) {
  const auto &c = colours();
  const float top = scenePart(scene, box, "Mission", Icon::kFlag);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in, gap = px(8);
  missionPatch(draw, mission, ImVec2(left + px(47), top + px(48)), px(100));
  const float words = left + px(kPatchRoom);
  fitText(draw, Face::kHead, 26, ImVec2(words, top + px(14)), c.ink, goal.name, right - words);
  wrapped(
      draw,
      Face::kBody,
      18,
      ImVec2(words, top + px(42)),
      c.dim,
      rulesText(goal),
      right - words,
      px(22),
      0,
      3);
  const float low = box.hi.y - px(14) - px(62), third = (right - left - 2 * gap) / 3;
  const auto part = [&](int i) {
    return Box{
        ImVec2(left + static_cast<float>(i) * (third + gap), low),
        ImVec2(left + static_cast<float>(i) * (third + gap) + third, low + px(62))};
  };
  figure(draw, part(0), "DIFFICULTY", q::difficultyName(goal.difficulty), c.glass);
  figure(
      draw,
      part(1),
      "GOAL",
      goalOf(goal) != 0 ? std::to_string(goalOf(goal)) : "None",
      goalOf(goal) != 0 ? c.goodGlass : c.glassDim);
  const unsigned left3 = limit == 0 ? 0 : limit + 1 > quarter ? limit + 1 - quarter : 0;
  figure(
      draw,
      part(2),
      "QUARTERS LEFT",
      ended              ? "0"
          : limit != 0   ? std::to_string(left3)
          : goal.endDate ? "0" // played on after it
                         : "No limit",
      !ended && limit != 0 && left3 <= 4 ? c.money : c.glass);
}

void ranksCard(
    const UiState &ui,
    const q::Ranked &entry,
    const std::vector<q::Ranked> &ranking,
    const q::MissionGoal &goal,
    unsigned most,
    bool ended,
    const Box &box) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &row = entry.standing;
  piece(draw, row.player == ui.player ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  const unsigned target = goalOf(goal);
  const float x = box.lo.x + px(56), right = box.hi.x - px(16),
              part = box.h() / px(target != 0 ? 128 : 100), one = box.lo.y + px(25) * part,
              two = box.lo.y + px(54) * part, three = box.lo.y + px(80) * part;
  const bool first = entry.place == 1 && row.total != 0;
  text(
      draw,
      Face::kFigures,
      38,
      ImVec2(box.lo.x + px(29), box.lo.y + px(36) * part),
      first ? c.money : c.glassDim,
      std::to_string(entry.place),
      0.5f);
  if (first)
    icon(draw, Icon::kTrophy, ImVec2(box.lo.x + px(29), box.lo.y + px(74) * part), 24, c.money);
  const std::string total = std::to_string(row.total);
  const float totalWide = width(Face::kFigures, 28, total);
  lamp(draw, ImVec2(x + px(7), one), 14, playerColour(row.colour));
  fitText(
      draw,
      Face::kHead,
      21,
      ImVec2(x + px(24), one),
      c.glass,
      row.name,
      right - totalWide - px(14) - x - px(24));
  text(draw, Face::kFigures, 28, ImVec2(right, one), c.glass, total, 1);
  imgui::record(total + "##total" + std::to_string(row.player), box.lo, box.hi, false);
  twoTone(draw, {ImVec2(x, two - px(8)), ImVec2(right, two + px(8))}, row.tech, row.mission, most);
  // Of what kind they are, and how far from the first.
  float at = x;
  for (const auto &[name, value, light] :
       {std::tuple("Tech ", row.tech, kTechLight),
        std::tuple("Mission ", row.mission, kMissionLight)}) {
    draw->AddRectFilled(ImVec2(at, three - px(5)), ImVec2(at + px(9), three + px(4)), light);
    const std::string words = name + std::to_string(value);
    text(draw, Face::kBody, 18, ImVec2(at + px(15), three), c.glassDim, words);
    at += px(15 + 16) + width(Face::kBody, 18, words);
  }
  std::string note;
  ImU32 tint = c.glassDim;
  const bool won = ended && row.winner; // before the end it only says who is ahead
  if (won) {
    note = "VICTORY!";
    tint = c.money;
  } else if (entry.gap != 0) {
    note = entry.gap < 0 ? std::to_string(-entry.gap) + " behind"
                         : std::to_string(entry.gap) + " more";
  } else if (first && ranking.size() > 1) {
    const auto next =
        std::find_if(ranking.begin(), ranking.end(), [&](const auto &r) { return r.place > 1; });
    note = std::count_if(
               ranking.begin(), ranking.end(), [](const auto &r) { return r.place == 1; }) > 1
        ? "Level"
        : next != ranking.end() ? std::to_string(-next->gap) + " ahead"
                                : "";
    tint = c.goodGlass;
  }
  if (!note.empty()) {
    fitText(
        draw, won ? Face::kBold : Face::kBody, 18, ImVec2(right, three), tint, note, right - at, 1);
    imgui::record(won ? note : note + "##gap" + std::to_string(row.player), box.lo, box.hi, false);
  }
  // How far the goal is: what a player has of it does not follow from the total.
  if (target != 0) {
    const unsigned have = pointsOf(row, climbOf(goal));
    const float four = box.lo.y + px(108) * part;
    const std::string words = entry.goalsReached ? "Goal reached"
        : ended                                  ? "Goal missed"
                : std::to_string(have) + " of " + std::to_string(target);
    const float wide = std::max(width(Face::kBody, 18, words), px(92));
    text(
        draw,
        Face::kBody,
        18,
        ImVec2(right, four),
        entry.goalsReached ? c.goodGlass
            : ended        ? c.badGlass
                           : c.glassDim,
        words,
        1);
    icon(
        draw,
        Icon::kFlag,
        ImVec2(box.lo.x + px(29), four),
        20,
        entry.goalsReached ? c.goodGlass : c.glassDim);
    bar(draw,
        ImVec2(x, four - px(7)),
        ImVec2(right - wide - px(12), four + px(7)),
        static_cast<float>(have) / static_cast<float>(target),
        c.goodGlass);
  }
}

// The console at the right: everybody's levels, the best of each technology in a frame.
void ranksTechnologies(
    UiState &ui,
    const Scene &scene,
    const std::vector<q::Standing> &players,
    const Levels &levels) {
  if (players.empty())
    return;
  const auto &c = colours();
  std::size_t rows = levels.front().size();
  for (const auto &list : levels)
    rows = std::min(rows, list.size());
  if (rows == 0)
    return;
  Box box = scene.right;
  const float headHigh = px(34), footHigh = px(78), gap = px(3), title = px(48);
  const float high =
      std::min(px(46), (box.h() - title - headHigh - footHigh) / static_cast<float>(rows));
  if (!scene.consoles)
    box.hi.y = std::min(
        box.hi.y, box.lo.y + title + headHigh + footHigh + high * static_cast<float>(rows));
  const float top = scenePart(scene, box, "Technologies", Icon::kAtom);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in;
  const float cell =
      std::min(px(78), (right - left - px(150)) / static_cast<float>(players.size()));
  const auto columnAt = [&](std::size_t p) {
    return right - px(6) - cell * static_cast<float>(players.size() - p);
  };
  for (std::size_t p = 0; p < players.size(); ++p) {
    const std::string letters = initials(players[p].name);
    const float x = columnAt(p) + cell * 0.5f - (px(23) + width(Face::kBold, 17, letters)) * 0.5f;
    lamp(draw, ImVec2(x + px(7), top + px(12)), 14, playerColour(players[p].colour));
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(x + px(23), top + px(12)),
        players[p].player == ui.player ? c.ink : c.dim,
        letters);
  }
  text(draw, Face::kBold, 17, ImVec2(left + px(2), top + px(12)), c.dim, "LEVELS", 0, 1.5f);
  std::vector<unsigned> leads(players.size(), 0);
  const float from = top + headHigh - px(8);
  for (std::size_t a = 0; a < rows; ++a) {
    const Box row{
        ImVec2(left, std::round(from + high * static_cast<float>(a))),
        ImVec2(right, std::round(from + high * static_cast<float>(a + 1) - gap))};
    const float mid = row.mid().y;
    const auto &first = levels.front()[a];
    const auto state = hit(first.name + "##ranks", row.lo, row.hi);
    if (state.pressed) { // to where it is researched, and there it is the one that is lit
      ui.activity = ui.focusIndex = first.index;
      ui.focus = UiState::Focus::Activity;
      ui.tab = Tab::Research;
    }
    piece(draw, state.hovered ? Piece::kTileHot : Piece::kTile, row.lo, row.hi);
    fitText(
        draw,
        Face::kBold,
        19,
        ImVec2(row.lo.x + px(12), mid),
        c.glass,
        first.name,
        columnAt(0) - row.lo.x - px(18));
    int best = 0;
    bool alike = true;
    for (std::size_t p = 0; p < players.size(); ++p) {
      const int level = levelValue(levels[p][a].levelLetter, levels[p][a].levelProgress);
      alike = alike && (p == 0 || level == best);
      best = std::max(best, level);
    }
    for (std::size_t p = 0; p < players.size(); ++p) {
      const auto &info = levels[p][a];
      const int level = levelValue(info.levelLetter, info.levelProgress);
      const ImU32 light = levelLight(info.levelLetter);
      const bool leader = level == best && best > 0 && !(alike && players.size() > 1);
      leads[p] += leader ? 1U : 0U;
      const Box tile{
          ImVec2(columnAt(p) + px(2), row.lo.y + px(4)),
          ImVec2(columnAt(p) + cell - px(2), row.hi.y - px(4))};
      draw->AddRectFilled(tile.lo, tile.hi, fade(light, leader ? 0.34f : 0.12f), px(2));
      if (leader)
        draw->AddRect(tile.lo, tile.hi, light, px(2), 0, std::max(1.0f, px(1.6f)));
      // How far to the next letter.
      draw->AddRectFilled(
          ImVec2(tile.lo.x, tile.hi.y - px(3)),
          ImVec2(
              tile.lo.x +
                  tile.w() * std::min(1.0f, static_cast<float>(info.levelProgress) / 100.0f),
              tile.hi.y),
          fade(light, 0.85f));
      fitText(
          draw,
          Face::kFigures,
          19,
          ImVec2(tile.mid().x, tile.mid().y - px(1)),
          leader ? IM_COL32_WHITE : lerp(light, c.glassDim, 0.25f),
          levelText(info),
          tile.w() - px(6),
          0.5f);
      imgui::record(
          levelText(info) + "##level" + std::to_string(p) + "." + std::to_string(a),
          tile.lo,
          tile.hi,
          false);
    }
  }
  // Who is ahead in how many, and what the colours mean.
  const float line = from + high * static_cast<float>(rows) + px(15);
  text(draw, Face::kBold, 17, ImVec2(left + px(12), line), c.dim, "AHEAD IN", 0, 0.5f);
  for (std::size_t p = 0; p < players.size(); ++p)
    text(
        draw,
        Face::kFigures,
        22,
        ImVec2(columnAt(p) + cell * 0.5f, line),
        leads[p] != 0 ? c.ink : c.dim,
        std::to_string(leads[p]),
        0.5f);
  const float legend = line + px(30);
  float x = left + px(12);
  for (const char letter : {'A', 'B', 'C', 'D'}) {
    draw->AddRectFilled(
        ImVec2(x, legend - px(6)), ImVec2(x + px(12), legend + px(6)), levelLight(letter), px(2));
    const std::string name = letter == 'D' ? "D and up" : std::string(1, letter);
    text(draw, Face::kBody, 17, ImVec2(x + px(18), legend), c.dim, name);
    x += px(18 + 16) + width(Face::kBody, 17, name);
  }
  fitText(
      draw,
      Face::kBody,
      17,
      ImVec2(right - px(6), legend),
      c.dim,
      "The best is framed",
      right - x - px(10),
      1);
}

void ranksHead(
    const Scene &scene,
    UiState &ui,
    Intents &out,
    const std::vector<q::Ranked> &ranking,
    const q::MissionGoal &goal,
    bool ended) {
  sceneHead(scene);
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &box = scene.head;
  const bool plate = !scene.consoles;
  const ImU32 ink = plate ? c.ink : IM_COL32(240, 246, 252, 255),
              dim = plate ? c.dim : IM_COL32(176, 196, 214, 255);
  const float x = box.lo.x + px(18), right = box.hi.x - px(18);
  float room = right - x;
  if (ended) {
    // In a network game only the host restarts or plays on, and leaving asks first.
    const bool network = ui.net.phase != NetPhase::Off, host = !network || ui.net.host;
    // Play on is a key as high as the two others; in a narrow view the three are in one column.
    const bool column = host && room < px(800);
    const float wide = px(208), high = px(column ? 31 : 42), gap = px(column ? 5 : 8);
    float y = box.lo.y + px(!host ? 38 : column ? 8 : 13);
    if (host) {
      const float edge = column ? right : right - wide - gap, key = column ? wide : px(170);
      if (primary(
              "Play on",
              ImVec2(edge - key, y),
              ImVec2(edge, y + (column ? high : 2 * high + gap)),
              true,
              Icon::kNext))
        out.list.push_back(PlayOn{});
      if (column)
        y += high + gap;
      else
        room -= key + gap;
      if (button(
              "Restart mission",
              ImVec2(right - wide, y),
              ImVec2(right, y + high),
              true,
              Icon::kRotate))
        out.list.push_back(RestartMission{});
      y += high + gap;
    }
    if (button("Title", ImVec2(right - wide, y), ImVec2(right, y + high), true, Icon::kExit)) {
      if (network)
        confirmLeave(ui, false);
      else
        out.list.push_back(BackToTitle{});
    }
    room -= wide + px(20);
    text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(26)), ink, "MISSION RESULT");
    const std::string result = missionResultText(ranking, goal);
    const ImU32 tint =
        !ranking.empty() && ranking.front().standing.winner ? (plate ? c.warn : c.money) : ink;
    const ImVec2 at(x, box.lo.y + px(60));
    const auto score = result.rfind(" ("); // in one piece, when it goes to the second line
    if (width(Face::kBold, 20, result) > room && score != std::string::npos &&
        width(Face::kBold, 20, result.substr(0, score)) <= room) {
      text(draw, Face::kBold, 20, at, tint, result.substr(0, score));
      fitText(
          draw, Face::kBold, 20, ImVec2(x, at.y + px(25)), tint, result.substr(score + 1), room);
      imgui::record(result, ImVec2(x, at.y - px(12)), ImVec2(x + room, at.y + px(37)), false);
    } else {
      wrapped(draw, Face::kBold, 20, at, tint, result, room, px(25), 0, 2);
    }
    return;
  }
  text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(26)), ink, "STANDINGS");
  const Climb climb = climbOf(goal);
  const std::string how = climb == Climb::kTotal ? "The higher, the more points."
                                                 : std::string("The height shows the ") +
          (climb == Climb::kMission ? "Mission" : "Tech") + " points, which count for the goal.";
  fitText(draw, Face::kBody, 18, ImVec2(x, box.lo.y + px(55)), dim, how, room);
  float at = x;
  for (const auto &[name, light, seen] :
       {std::tuple("Tech points", kTechLight, climb != Climb::kMission),
        std::tuple("Mission points", kMissionLight, climb != Climb::kTech)}) {
    if (!seen)
      continue;
    draw->AddRectFilled(
        ImVec2(at, box.lo.y + px(78)), ImVec2(at + px(18), box.lo.y + px(86)), light, px(2));
    text(draw, Face::kBody, 18, ImVec2(at + px(26), box.lo.y + px(82)), dim, name);
    at += px(26 + 24) + width(Face::kBody, 18, name);
  }
}

} // namespace

void drawStandings(const game::Game &game, UiState &ui, Intents &out) {
  const auto players = q::standings(game);
  const bool ended = game.phase() == game::Phase::kMissionEnd;
  const auto goal = q::missionGoal(game);
  const auto ranking = q::ranking(game);
  const auto bar = q::topBar(game, ui.player);
  Levels levels;
  for (const auto &player : players)
    levels.push_back(q::activities(game, player.player));

  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  const Scene page =
      beginScene("##standings", Place::kAscent, narrow ? 404 : 440, narrow ? 480 : 500, 118);
  raceView(page, ui, players, ranking, goal, ended);
  sceneSides(page);
  ranksHead(page, ui, out, ranking, goal, ended);

  // The mission, and the ranking under it.
  const float missionHigh =
      px(48 + 42 + 62 + 14 + 8) + px(22) * 3; // three lines of rules, beside the patch
  const Box mission{page.left.lo, ImVec2(page.left.hi.x, page.left.lo.y + missionHigh)};
  ranksMission(page, mission, game.mission(), goal, bar.quarter, bar.quarterLimit, ended);
  Box list{ImVec2(page.left.lo.x, mission.hi.y + page.gap), page.left.hi};
  const float full = px(goalOf(goal) != 0 ? 128 : 100), gap = px(8), glow = px(8);
  const float each =
      (list.h() - px(48 + 14)) / static_cast<float>(std::max<std::size_t>(1, ranking.size())) - gap;
  const float cardHigh = std::clamp(each, full * 0.86f, full), step = cardHigh + gap;
  if (!page.consoles)
    list.hi.y =
        std::min(list.hi.y, list.lo.y + px(48 + 12) + step * static_cast<float>(ranking.size()));
  const float top = scenePart(page, list, "Ranking", Icon::kTrophy);
  unsigned most = 0;
  for (const auto &entry : ranking)
    most = std::max(most, entry.standing.total);
  beginRegion(
      "##ranking",
      {ImVec2(list.lo.x + px(14) - glow, top - px(4)),
       ImVec2(list.hi.x - px(14) + glow, list.hi.y - px(8))});
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() - 2 * glow -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize - px(4) : 0.0f);
  float y = origin.y + px(4);
  for (const auto &entry : ranking) {
    ranksCard(
        ui,
        entry,
        ranking,
        goal,
        most,
        ended,
        {ImVec2(origin.x + glow, y), ImVec2(origin.x + glow + wide, y + cardHigh)});
    y += step;
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, y - origin.y));
  ImGui::EndChild();

  ranksTechnologies(ui, page, players, levels);
  endScene();
}

std::string missionResultText(const std::vector<q::Ranked> &ranking, const q::MissionGoal &goal) {
  if (ranking.empty() || !ranking.front().standing.winner) {
    const bool points = std::any_of(ranking.begin(), ranking.end(), [](const q::Ranked &entry) {
      return entry.standing.total != 0;
    });
    if (!points)
      return "No Winner: nobody has any points";
    return "No Winner: nobody reached the goal (" + goalText(goal) + ")";
  }

  std::string winners;
  std::size_t count = 0;
  while (count < ranking.size() && ranking[count].standing.winner) {
    if (count != 0)
      winners += count + 1 < ranking.size() && ranking[count + 1].standing.winner ? ", " : " and ";
    winners += ranking[count++].standing.name;
  }
  const std::string total = std::to_string(ranking.front().standing.total);
  if (count > 1)
    return "VICTORY! " + winners + " tie with " + total + " points";
  if (count == ranking.size())
    return "VICTORY! " + winners + " finishes with " + total + " points";
  const auto &second = ranking[count];
  const std::string score = total + " to " + std::to_string(second.standing.total);
  // Only a player who missed the goals can have as many points as the winner.
  if (second.gap >= 0)
    return "VICTORY! " + winners + " wins (" + score + "): " + second.standing.name +
        " missed the goal";
  return "VICTORY! " + winners + " wins by " + std::to_string(-second.gap) + " over " +
      second.standing.name + " (" + score + ")";
}

} // namespace eos::frontend
