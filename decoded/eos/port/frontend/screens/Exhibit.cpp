#include "Exhibit.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

#include "../../game/GameConstants.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/Texts.hpp"
#include "../art/StationArt.hpp"
#include "../skin/Stage.hpp"
#include "Missions.hpp"
#include "Parts.hpp"

namespace eos::frontend {

namespace {

using namespace skin;

const Moon *moonOf(std::size_t planet, std::size_t body, std::size_t &index) {
  for (index = 0; index < kMoonCount; ++index) {
    if (kMoons[index].planet == planet && kMoons[index].body == body)
      return &kMoons[index];
  }
  return nullptr;
}

void moonPicture(ImDrawList *draw, std::size_t index, ImVec2 middle, float size, ImU32 tint) {
  const float half = std::round(size * 0.5f), x = static_cast<float>(index % 7),
              y = static_cast<float>(index / 7), rows = static_cast<float>((kMoonCount + 6) / 7);
  if (textures().moons != 0)
    draw->AddImage(
        textures().moons,
        ImVec2(std::round(middle.x) - half, std::round(middle.y) - half),
        ImVec2(std::round(middle.x) + half, std::round(middle.y) + half),
        ImVec2(x / 7, y / rows),
        ImVec2((x + 1) / 7, (y + 1) / rows),
        tint);
}

// The Earth, the Moon and between or beyond them the point that is meant.
void earthChart(ImDrawList *draw, std::size_t body, ImVec2 mid, float size, ImU32 tint) {
  const float r = size * 0.5f;
  const ImU32 line = IM_COL32(150, 190, 225, 150), mark = IM_COL32(255, 200, 90, 255);
  const bool dim = tint != IM_COL32_WHITE;
  if (body == 0) { // the low orbit, with a station on it
    draw->AddEllipse(
        mid,
        ImVec2(r * 0.94f, r * 0.34f),
        fade(line, dim ? 0.4f : 1.0f),
        -0.42f,
        40,
        std::max(1.0f, size * 0.022f));
    drawGlobe(draw, 2, mid, size * 0.64f, tint);
    // The near half of the ring goes before the globe.
    draw->PathEllipticalArcTo(
        mid, ImVec2(r * 0.94f, r * 0.34f), -0.42f, 0.15f, 3.14159265f - 0.15f, 24);
    draw->PathStroke(
        fade(line, dim ? 0.4f : 1.0f), ImDrawFlags_None, std::max(1.0f, size * 0.026f));
    const float t = 1.1f, c = std::cos(-0.42f), s = std::sin(-0.42f), x = r * 0.94f * std::cos(t),
                y = r * 0.34f * std::sin(t);
    draw->AddCircleFilled(
        ImVec2(mid.x + x * c - y * s, mid.y + x * s + y * c),
        std::max(1.5f, size * 0.055f),
        fade(mark, dim ? 0.4f : 1.0f));
    return;
  }
  const ImVec2 earth(mid.x - r * 0.52f, mid.y + r * 0.34f),
      end(mid.x + r * 0.92f, mid.y - r * 0.60f);
  const auto at = [&](float t) {
    return ImVec2(earth.x + (end.x - earth.x) * t, earth.y + (end.y - earth.y) * t);
  };
  for (int i = 0; i < 9; ++i)
    draw->AddLine(
        at(static_cast<float>(i) / 9.0f),
        at((static_cast<float>(i) + 0.55f) / 9.0f),
        fade(line, dim ? 0.4f : 0.8f),
        std::max(1.0f, size * 0.02f));
  drawGlobe(draw, 2, earth, size * 0.42f, tint);
  const float moon = body == 1 ? 0.84f : 0.62f, point = body == 1 ? 0.56f : 0.92f;
  std::size_t index = 0;
  if (moonOf(2, 3, index) != nullptr)
    moonPicture(draw, index, at(moon), size * 0.24f, tint);
  const ImVec2 p = at(point);
  const float half = std::max(2.0f, size * 0.075f);
  draw->AddCircle(p, half * 1.9f, fade(mark, dim ? 0.3f : 0.7f), 16, std::max(1.0f, size * 0.02f));
  draw->AddQuadFilled(
      ImVec2(p.x, p.y - half),
      ImVec2(p.x + half, p.y),
      ImVec2(p.x, p.y + half),
      ImVec2(p.x - half, p.y),
      fade(mark, dim ? 0.4f : 1.0f));
}

} // namespace

bool isMoon(std::size_t planet, std::size_t body) {
  std::size_t index = 0;
  return moonOf(planet, body, index) != nullptr;
}

void drawBody(
    ImDrawList *draw,
    std::size_t planet,
    std::size_t body,
    ImVec2 middle,
    float size,
    ImU32 tint) {
  std::size_t index = 0;
  if (moonOf(planet, body, index) != nullptr)
    moonPicture(draw, index, middle, size, tint);
  else if (planet == 2)
    earthChart(draw, body, middle, size, tint);
  else
    drawGlobe(
        draw,
        planet,
        middle,
        size *
            (planet == 5                      ? 0.62f
                 : planet == 0 || planet == 8 ? 0.72f
                                              : 0.94f),
        tint);
}

bool onGround(std::uint8_t code) {
  return code == 10 || code == 19 || code == 20;
}

void typePicture(ImDrawList *draw, std::uint8_t code, const Box &box) {
  if (!hasStationPicture(code)) {
    missionObject(draw, 0, box);
    return;
  }
  const float side = std::floor(std::min(box.w(), box.h()));
  drawStationPicture(
      draw,
      code,
      4,
      ImVec2(std::round(box.mid().x - side * 0.5f), std::round(box.mid().y - side * 0.5f)),
      side);
}

Icon typeIcon(std::uint8_t code) {
  switch (code) {
  case 0x21:
    return Icon::kSciences;
  case 0x22:
    return Icon::kDish;
  case 0x24:
    return Icon::kBiology;
  case 0x28:
    return Icon::kTransport;
  case 0x30:
    return Icon::kConstruction;
  case 0x07:
    return Icon::kLifter;
  default:
    return Icon::kStation;
  }
}

ImU32 typeLight(std::uint8_t code) {
  switch (code) {
  case 0x21:
    return kResearchLight;
  case 0x22:
    return kEnhanceLight;
  case 0x24:
    return kCommerceLight;
  case 0x28:
    return kSupportLight;
  case 0x30:
    return kSpendLight;
  default:
    return IM_COL32(190, 206, 224, 255);
  }
}

void partTile(
    ImDrawList *draw,
    const Box &box,
    const std::string &count,
    const std::string &name,
    std::optional<std::size_t> module) {
  const auto &c = colours();
  const float high = box.h() - px(34);
  const bool counted = !count.empty();
  if (module)
    cargo(
        draw,
        *module,
        ImVec2(box.lo.x + px(8), box.lo.y + px(7)),
        ImVec2(counted ? box.lo.x + box.w() * 0.58f : box.hi.x - px(8), box.lo.y + px(3) + high),
        px(64));
  else
    icon(
        draw,
        Icon::kMaterials,
        ImVec2(box.lo.x + box.w() * 0.31f, box.lo.y + px(4) + high * 0.5f),
        38,
        c.money);
  if (counted)
    text(
        draw,
        Face::kFigures,
        30,
        ImVec2(box.hi.x - px(12), box.lo.y + px(4) + high * 0.5f),
        c.money,
        count,
        1);
  fitText(
      draw,
      Face::kBody,
      17,
      ImVec2(counted ? box.lo.x + px(10) : box.mid().x, box.hi.y - px(17)),
      c.glass,
      name,
      box.w() - px(16),
      counted ? 0.0f : 0.5f);
}

void typeTip(std::uint8_t code, const std::string &refused) {
  namespace q = game::queries;
  constexpr auto kModular = game::constants::kModularClassFlag;
  std::vector<std::uint8_t> codes;
  if (code < kModular) {
    if (code != 0) // a Free Form station is no type yet
      codes.push_back(code);
  } else {
    for (unsigned bit = 1; bit < kModular; bit <<= 1U) {
      if ((code & bit) != 0)
        codes.push_back(static_cast<std::uint8_t>(kModular | bit));
    }
  }
  std::string tip;
  for (const auto one : codes) {
    const auto entry = q::classLibraryEntry(one);
    const auto words = entry ? q::libraryText("class", *entry) : std::vector<std::string_view>{};
    if (words.size() < 2)
      continue;
    tip += (tip.empty() ? "" : "\n\n") + q::stationClassName(one) + "\n" + std::string(words[0]) +
        ".\nNeeds: " + std::string(words[1]) + ".";
  }
  if (!refused.empty())
    tip += (tip.empty() ? "" : "\n\n") + refused;
  if (!tip.empty())
    ImGui::SetTooltip("%s", tip.c_str());
}

void technologyPicture(
    ImDrawList *draw,
    const Box &box,
    float stage,
    const game::queries::ActivityInfo &activity,
    float open) {
  drawPlace(
      draw,
      activity.index == 13       ? Place::kMoon
          : activity.index == 14 ? Place::kLagrange
                                 : Place::kLowEarth,
      box.lo,
      box.hi,
      0.66f);
  const ImVec2 ring(box.lo.x + box.w() * 0.74f, box.lo.y + stage * 0.47f);
  const float size = std::min(box.w() * 0.27f, stage * 0.62f) / scale(), r = px(size) * 0.5f;
  const ImVec2 lab(box.lo.x + box.w() * 0.29f, box.lo.y + stage * 0.52f);
  draw->AddTriangleFilled(
      ImVec2(lab.x + box.w() * 0.10f, lab.y),
      ImVec2(ring.x, ring.y - r * open),
      ImVec2(ring.x, ring.y + r * open),
      fade(kEnhanceLight, 0.17f));
  draw->AddTriangleFilled(
      ImVec2(lab.x + box.w() * 0.10f, lab.y),
      ImVec2(ring.x, ring.y - r * open * 0.6f),
      ImVec2(ring.x, ring.y + r * open * 0.6f),
      fade(kEnhanceLight, 0.15f));
  if (!activity.modules.empty()) {
    const float half = box.w() * 0.235f;
    cargo(
        draw,
        activity.modules.front(),
        ImVec2(lab.x - half, lab.y - stage * 0.38f),
        ImVec2(lab.x + half, lab.y + stage * 0.38f),
        128 * std::max(1.0f, windowScale()));
  }
  emblem(draw, activityIcon(activity.index), ring, size, kEnhanceLight);
}

} // namespace eos::frontend
