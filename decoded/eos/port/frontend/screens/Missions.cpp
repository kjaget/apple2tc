#include "Missions.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "../Format.hpp"
#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"
#include "../skin/Stage.hpp"

namespace eos::frontend {

namespace {

using namespace skin;

// A small station with its labs at work, by module, rotation, column and row of its upper left
// cell.
struct Part {
  std::uint8_t module, rotation, column, row;
};
constexpr Part kStation[] = {
    {2, 2, 2, 0},  {7, 0, 4, 0},  {6, 0, 5, 0},  {4, 3, 4, 1},  {12, 3, 3, 3}, {9, 3, 6, 1},
    {9, 2, 0, 5},  {0, 0, 4, 5},  {8, 0, 6, 5},  {19, 0, 8, 4}, {7, 0, 4, 6},  {3, 0, 5, 6},
    {8, 1, 6, 6},  {2, 0, 7, 6},  {11, 2, 4, 7}, {1, 2, 4, 8},  {8, 1, 6, 8},  {5, 2, 1, 9},
    {20, 2, 4, 9}, {22, 0, 7, 6}, {21, 0, 6, 10}};
constexpr float kColumns = 12, kRows = 11;

void drawStation(ImDrawList *draw, const Box &box) {
  if (!moduleArtLoaded())
    return;
  const float cell = std::floor(
      std::min({box.w() / kColumns, box.h() / kRows, 64.0f * std::max(1.0f, windowScale())}));
  const ImVec2 at(
      std::round(box.mid().x - cell * kColumns * 0.5f),
      std::round(box.mid().y - cell * kRows * 0.5f));
  for (const auto &part : kStation) {
    using game::construction::Rotation;
    using game::construction::UseState;
    const auto *sprite =
        moduleSprite(part.module, UseState::kResearch, static_cast<Rotation>(part.rotation));
    if (sprite == nullptr)
      continue;
    const ImVec2 lo(at.x + cell * part.column, at.y + cell * part.row);
    drawModuleSprite(
        draw, *sprite, lo, ImVec2(lo.x + cell * sprite->width, lo.y + cell * sprite->height));
  }
}

void stationIn(ImDrawList *draw, std::uint8_t stationClass, const Box &box) {
  if (!hasStationPicture(stationClass))
    return;
  // It floats: a slow rise and fall of a few pixels.
  const float side =
      std::floor(std::min({box.w(), box.h(), 768.0f * std::max(1.0f, windowScale())}));
  const float sway = std::round(std::sin(static_cast<float>(ImGui::GetTime()) * 0.7f) * px(4));
  drawStationPicture(
      draw,
      stationClass,
      4,
      ImVec2(std::round(box.mid().x - side * 0.5f), std::round(box.mid().y - side * 0.5f + sway)),
      side);
}

// Corners as in the finder of a camera.
void finder(ImDrawList *draw, const Box &box, ImU32 colour) {
  const float arm = std::min(px(26), box.w() * 0.12f), wide = std::max(1.0f, px(2));
  for (const float sx : {0.0f, 1.0f}) {
    for (const float sy : {0.0f, 1.0f}) {
      const ImVec2 p(sx == 0.0f ? box.lo.x : box.hi.x, sy == 0.0f ? box.lo.y : box.hi.y);
      const float dx = sx == 0.0f ? 1.0f : -1.0f, dy = sy == 0.0f ? 1.0f : -1.0f;
      draw->AddRectFilled(
          ImVec2(std::min(p.x, p.x + dx * arm), std::min(p.y, p.y + dy * wide)),
          ImVec2(std::max(p.x, p.x + dx * arm), std::max(p.y, p.y + dy * wide)),
          colour);
      draw->AddRectFilled(
          ImVec2(std::min(p.x, p.x + dx * wide), std::min(p.y, p.y + dy * arm)),
          ImVec2(std::max(p.x, p.x + dx * wide), std::max(p.y, p.y + dy * arm)),
          colour);
    }
  }
}

} // namespace

Place missionPlace(std::size_t mission) {
  constexpr std::array<Place, kMissions> kPlaces{
      Place::kLowEarth,
      Place::kLowEarth,
      Place::kAscent,
      Place::kMars,
      Place::kMoon,
      Place::kLagrange,
      Place::kJupiter};
  return kPlaces[std::min(mission, kMissions - 1)];
}

const char *missionWhere(std::size_t mission) {
  constexpr std::array<const char *, kMissions> kWhere{
      "Earth Orbit",
      "Low Earth Orbit",
      "Earth Orbit",
      "Mars Orbit",
      "The Moon",
      "Lagrange 1",
      "The Solar System"};
  return kWhere[std::min(mission, kMissions - 1)];
}

void missionPatch(ImDrawList *draw, std::size_t mission, ImVec2 middle, float size, float alpha) {
  if (mission >= textures().patches.size())
    return;
  const float half = std::round(px(size) * 0.5f);
  const ImVec2 lo(std::round(middle.x) - half, std::round(middle.y) - half),
      hi(std::round(middle.x) + half, std::round(middle.y) + half);
  picture(draw, textures().patches[mission], lo, hi, fade(IM_COL32_WHITE, alpha));
}

void drawLaunch(ImDrawList *draw, ImVec2 foot, float high, ImU32 tank, bool fire) {
  // The picture is 9 units wide and 21.4 high.
  const float unit = high / 21.4f, wide = 9.0f * unit;
  const ImVec2 lo(foot.x - wide * 0.5f, foot.y - high), hi(foot.x + wide * 0.5f, foot.y);
  const auto &t = textures();
  if (fire) {
    const auto frame = static_cast<std::size_t>(ImGui::GetTime() * 13.0) % t.flames.size();
    picture(
        draw,
        t.flames[frame],
        ImVec2(lo.x, foot.y - unit * 2.8f),
        ImVec2(hi.x, foot.y + unit * 9.2f));
  }
  picture(draw, t.tank, lo, hi, tank);
  picture(draw, t.stack, lo, hi);
}

void surveyPicture(ImDrawList *draw, std::uint8_t stationClass, int stage, const Box &box) {
  const float side =
      std::floor(std::min({box.w(), box.h(), 768.0f * std::max(1.0f, windowScale())}));
  const ImVec2 lo(std::round(box.mid().x - side * 0.5f), std::round(box.mid().y - side * 0.5f)),
      hi(lo.x + side, lo.y + side);
  const float rim = px(3);
  for (const float far : {14.0f, 9.0f, 5.0f})
    draw->AddRectFilled(
        ImVec2(lo.x - px(far), lo.y - px(far) + px(4)),
        ImVec2(hi.x + px(far), hi.y + px(far) + px(4)),
        IM_COL32(0, 0, 0, 46),
        px(far));
  draw->AddRectFilled(
      ImVec2(lo.x - rim, lo.y - rim),
      ImVec2(hi.x + rim, hi.y + rim),
      look() == Look::kFlightDeck ? IM_COL32(222, 226, 220, 255) : IM_COL32(98, 216, 255, 255));
  draw->AddRectFilled(lo, hi, IM_COL32(8, 12, 18, 255));
  if (hasStationPicture(stationClass))
    drawStationPicture(draw, stationClass, stage, lo, side);
  const float in = px(12);
  finder(
      draw,
      {ImVec2(lo.x + in, lo.y + in), ImVec2(hi.x - in, hi.y - in)},
      IM_COL32(255, 255, 255, 210));
}

void missionObject(ImDrawList *draw, std::size_t mission, const Box &box) {
  switch (mission) {
  case 0:
    drawStation(draw, box);
    break;
  case 1:
    stationIn(draw, 9, box);
    break;
  case 2: {
    const float high = std::min(box.h() * 0.80f, px(560)),
                sway = std::sin(static_cast<float>(ImGui::GetTime()) * 1.7f) * px(2);
    drawLaunch(
        draw, ImVec2(box.mid().x, box.lo.y + high + sway), high, IM_COL32(206, 112, 44, 255));
    break;
  }
  case 3:
    stationIn(draw, 8, box);
    break;
  case 4: {
    // To the left of the middle, where the Earth can be seen beside it.
    const float in = std::min(box.w(), box.h()) * 0.04f, aside = std::min(box.w(), box.h()) * 0.18f;
    surveyPicture(
        draw,
        10,
        4,
        {ImVec2(box.lo.x + in - aside, box.lo.y + in),
         ImVec2(box.hi.x - in - aside, box.hi.y - in)});
    break;
  }
  case 5:
    stationIn(draw, 14, box);
    break;
  case 6:
    stationIn(draw, 15, box);
    break;
  default:
    break;
  }
}

std::string missionLine(const game::queries::MissionFacts &facts) {
  const unsigned goal = facts.missionGoal != 0 ? facts.missionGoal : facts.techGoal;
  const std::string time =
      facts.quarters != 0 ? std::to_string(facts.quarters) + " quarters" : "no time limit";
  return (goal != 0 ? "Goal " + std::to_string(goal) : std::string("Most points")) + ", " + time;
}

void missionShow(
    ImDrawList *draw,
    std::size_t mission,
    const Box &view,
    const std::string &kind,
    const std::string &name) {
  const auto &c = colours();
  const Box shown = pane(view);
  draw->PushClipRect(shown.lo, shown.hi, true);
  drawPlace(draw, missionPlace(mission), shown.lo, shown.hi, 0.66f);
  const float shift = view.w() * 0.12f, edge = px(look() == Look::kFlightDeck ? 20 : 14);
  missionObject(
      draw,
      mission,
      {ImVec2(view.lo.x + shift * 2, view.lo.y + edge), ImVec2(view.hi.x, view.hi.y - edge)});
  draw->AddRectFilledMultiColor(
      shown.lo,
      ImVec2(view.lo.x + view.w() * 0.55f, shown.hi.y),
      IM_COL32(3, 8, 18, 200),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 200));
  draw->PopClipRect();
  piece(draw, Piece::kWindow, view.lo, view.hi);
  const float patch = std::min(px(170), view.h() * 0.46f), left = view.lo.x + px(30),
              mid = view.lo.y + view.h() * 0.40f;
  missionPatch(draw, mission, ImVec2(left + patch * 0.5f, mid), patch / scale());
  viewText(
      draw,
      Face::kBold,
      19,
      ImVec2(left, mid + patch * 0.5f + px(34)),
      c.accent,
      upper(kind),
      0,
      2.0f);
  viewText(draw, Face::kHead, 40, ImVec2(left, mid + patch * 0.5f + px(68)), IM_COL32_WHITE, name);
  viewText(
      draw,
      Face::kBody,
      21,
      ImVec2(left, mid + patch * 0.5f + px(101)),
      c.glassDim,
      missionWhere(mission));
}

void missionFigures(
    ImDrawList *draw,
    const game::queries::MissionFacts &facts,
    const Box &box,
    bool upright) {
  const auto &c = colours();
  const unsigned goal = facts.missionGoal != 0 ? facts.missionGoal : facts.techGoal;
  const float gap = px(8), third = ((upright ? box.h() : box.w()) - 2 * gap) / 3;
  const auto part = [&](int i) {
    const float at = static_cast<float>(i) * (third + gap);
    return upright ? Box{ImVec2(box.lo.x, box.lo.y + at), ImVec2(box.hi.x, box.lo.y + at + third)}
                   : Box{ImVec2(box.lo.x + at, box.lo.y), ImVec2(box.lo.x + at + third, box.hi.y)};
  };
  figure(
      draw,
      part(0),
      "GOAL",
      goal != 0 ? std::to_string(goal) + " points" : "Most points",
      goal != 0 ? c.goodGlass : c.glass);
  figure(
      draw,
      part(1),
      "LENGTH",
      facts.quarters != 0 ? std::to_string(facts.quarters) + " quarters" : "No limit",
      c.glass);
  figure(draw, part(2), "ENDS", facts.end ? date(*facts.end) : "At the goal", c.money);
}

} // namespace eos::frontend
