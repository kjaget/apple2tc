// The Probes page (P11 T13, 3.6). In the view are the worlds on their rings round the Sun, two
// rings as far apart as a probe flies in whole quarters, and everybody's probes on their way. At
// the left are one's own probes and what they found, at the right the chosen world and the launch.
// Every number comes from game::queries; every change is an Intents helper.
#include "Probes.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "../../game/queries/Finance.hpp"
#include "../../game/queries/News.hpp"
#include "../../game/queries/Probes.hpp"
#include "../../game/queries/Standings.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../skin/Flow.hpp"
#include "../skin/Scene.hpp"
#include "Parts.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// "In orbit" for a probe that has arrived, else "n Q".
std::string etaText(std::uint8_t quarters) {
  return quarters == 0 ? std::string("In orbit") : std::to_string(quarters) + " Q";
}

std::string directorName(const game::Game &game, std::size_t player) {
  const auto &setups = game.playerSetups();
  return player < setups.size() ? setups[player].name : std::string("--");
}

constexpr std::size_t kHome = 2; // the Earth

std::string quartersText(unsigned quarters) {
  return std::to_string(quarters) + (quarters == 1 ? " quarter" : " quarters");
}

struct WorldInfo {
  std::string name;
  std::vector<q::LaunchTarget> places;
  unsigned eta = 1;
  int ring = 0; // in quarters of flight from the innermost ring
};

std::vector<WorldInfo> worldsOf(const game::Game &game) {
  std::vector<WorldInfo> worlds(kWorldCount);
  for (auto &target : q::launchTargets(game)) {
    if (target.planet >= worlds.size())
      continue;
    auto &world = worlds[target.planet];
    world.name = target.planetName;
    world.eta = target.eta;
    world.places.push_back(std::move(target));
  }
  // The Earth's ring is as many steps from the innermost one as a probe needs quarters to get
  // there.
  int home = 0;
  for (std::size_t p = 0; p < kHome; ++p)
    home = std::max(home, static_cast<int>(worlds[p].eta));
  for (std::size_t p = 0; p < worlds.size(); ++p)
    worlds[p].ring =
        p == kHome ? home : home + (p < kHome ? -1 : 1) * static_cast<int>(worlds[p].eta);
  return worlds;
}

// The Sun is at the lower left corner, and the worlds lie round it.
struct WorldMap {
  Box box;
  ImVec2 sun, reach;
  float globe = 1.0f, last = 1.0f; // the size of the globes, the outermost ring

  WorldMap(const Scene &scene, const std::vector<WorldInfo> &worlds) {
    box = {ImVec2(scene.view.lo.x, scene.head.hi.y), scene.view.hi};
    sun = ImVec2(box.lo.x - box.w() * 0.020f, box.hi.y + box.h() * 0.030f);
    reach = ImVec2(box.w() * 1.325f, box.h() * 1.330f);
    globe = std::clamp(std::min(box.w() / px(900), box.h() / px(700)), 0.70f, 1.30f);
    for (const auto &world : worlds)
      last = std::max(last, static_cast<float>(world.ring));
  }
  ImVec2 at(float ring, float turn) const {
    const float far = 0.215f + 0.785f * ring / last, t = turn * IM_PI / 180.0f;
    return ImVec2(sun.x + reach.x * far * std::cos(t), sun.y - reach.y * far * std::sin(t));
  }
  ImVec2 at(const std::vector<WorldInfo> &worlds, std::size_t planet) const {
    return at(static_cast<float>(worlds[planet].ring), kWorlds[planet].turn);
  }
  float size(std::size_t planet) const {
    return kWorlds[planet].size * globe * scale();
  }
  // Where the two lines of its name go: away from the Earth, so that no course runs through them.
  // The one nearest to the Sun moves aside, to where it is dark.
  float asideOf(std::size_t planet) const {
    return planet == 0 ? px(36) : 0.0f;
  }
  float nameAt(const std::vector<WorldInfo> &worlds, std::size_t planet) const {
    const float mid = at(worlds, planet).y,
                half = std::max(size(planet) * 0.5f, px(16)) + px(planet == 5 ? 6 : 0);
    return planet != kHome && mid < at(worlds, kHome).y ? mid - half - px(45) : mid + half + px(22);
  }
  // `part` of the way there: one ring step a quarter, turning as it goes.
  ImVec2 way(const std::vector<WorldInfo> &worlds, std::size_t planet, float part) const {
    const float ring = ImLerp(
        static_cast<float>(worlds[kHome].ring), static_cast<float>(worlds[planet].ring), part);
    return at(ring, ImLerp(kWorlds[kHome].turn, kWorlds[planet].turn, part));
  }
  Line course(const std::vector<WorldInfo> &worlds, std::size_t planet, float from, float to)
      const {
    Line line;
    const int steps = 2 + static_cast<int>(28.0f * (to - from));
    for (int i = 0; i <= steps; ++i)
      line.push_back(
          way(worlds, planet, ImLerp(from, to, static_cast<float>(i) / static_cast<float>(steps))));
    return line;
  }
};

ImU32 chartInk() {
  return look() == Look::kMissionControl ? colours().accent : IM_COL32(214, 224, 226, 255);
}

void ringOf(ImDrawList *draw, const WorldMap &map, float ring, ImU32 colour, float wide) {
  std::vector<ImVec2> line;
  for (int i = 0; i <= 96; ++i) {
    const ImVec2 p = map.at(ring, -4.0f + static_cast<float>(i));
    if (p.y > map.box.lo.y - px(6)) // the head is no part of the map
      line.push_back(p);
  }
  draw->AddPolyline(line.data(), static_cast<int>(line.size()), colour, ImDrawFlags_None, wide);
}

// The probes there and on their way, a light each in the colour of their owner.
struct ProbeLight {
  std::size_t planet;
  unsigned left;
  ImU32 colour;
  bool own;
};

void orbitLights(
    ImDrawList *draw,
    const WorldMap &map,
    ImVec2 mid,
    std::size_t planet,
    const std::vector<ProbeLight> &lights,
    bool front) {
  // On a tilted circle round the globe, in turn behind it and before it.
  std::vector<const ProbeLight *> here;
  for (const auto &light : lights) {
    if (light.planet == planet && light.left == 0 && here.size() < 24)
      here.push_back(&light);
  }
  const float r = map.size(planet) * 0.5f + px(planet == 5 ? 26 : 13);
  for (std::size_t i = 0; i < here.size(); ++i) {
    const float t = 2 * IM_PI * static_cast<float>(i) / static_cast<float>(here.size()) +
        static_cast<float>(ImGui::GetTime()) * 0.22f + static_cast<float>(planet);
    if ((std::sin(t) > 0) != front)
      continue;
    const ImVec2 at(
        mid.x + r * std::cos(t), mid.y + r * 0.36f * std::sin(t) + r * 0.16f * std::cos(t));
    const float size = px(here[i]->own ? 4.5f : 3.5f);
    draw->AddCircleFilled(at, size * 2.1f, fade(here[i]->colour, 0.22f));
    draw->AddCircleFilled(at, size, here[i]->colour);
    draw->AddCircleFilled(at, size * 0.45f, IM_COL32(255, 255, 255, 230));
  }
}

void drawWorlds(
    UiState &ui,
    const Scene &scene,
    const std::vector<WorldInfo> &worlds,
    const std::vector<ProbeLight> &lights) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const WorldMap map(scene, worlds);
  const ImU32 ink = chartInk();
  const std::size_t chosen = std::min(ui.probePlanet, worlds.size() - 1);

  // What is under the mouse, before anything is drawn.
  std::size_t hovered = worlds.size();
  for (std::size_t p = 0; p < worlds.size(); ++p) {
    if (worlds[p].places.empty())
      continue;
    const ImVec2 mid = map.at(worlds, p);
    const float half = std::max(map.size(p) * 0.5f, px(22)), wide = std::max(half, px(38));
    const float name = map.nameAt(worlds, p);
    const auto state =
        hit(worlds[p].name + "##world",
            ImVec2(mid.x - wide, std::min(mid.y - half - px(4), name - px(10))),
            ImVec2(mid.x + wide + map.asideOf(p), std::max(mid.y + half + px(4), name + px(29))));
    if (state.hovered)
      hovered = p;
    if (state.pressed && ui.probePlanet != p) {
      ui.probePlanet = p;
      ui.probeBody = worlds[p].places.front().body;
    }
  }

  const float sun = px(440) * map.globe; // half of its picture
  picture(
      draw,
      textures().sun,
      ImVec2(map.sun.x - sun, map.sun.y - sun),
      ImVec2(map.sun.x + sun, map.sun.y + sun));
  // A ring for each world, and between the Earth's and the chosen one a faint one for each quarter.
  for (std::size_t p = 0; p < worlds.size(); ++p)
    ringOf(
        draw,
        map,
        static_cast<float>(worlds[p].ring),
        fade(
            ink,
            p == chosen        ? 0.80f
                : p == hovered ? 0.60f
                               : 0.30f),
        std::max(1.0f, px(p == chosen ? 1.8f : 1.2f)));
  const int from = std::min(worlds[kHome].ring, worlds[chosen].ring),
            to = std::max(worlds[kHome].ring, worlds[chosen].ring);
  for (int ring = from + 1; ring < to; ++ring)
    ringOf(draw, map, static_cast<float>(ring), fade(ink, 0.13f), 1.0f);

  // The way to the chosen world, with a mark for each quarter.
  if (chosen != kHome) {
    dashes(
        draw,
        spaced(map.course(worlds, chosen, 0.0f, 1.0f), px(4)),
        px(2.0f),
        fade(c.money, 0.80f));
    for (unsigned i = 1; i < worlds[chosen].eta; ++i) {
      const ImVec2 at =
          map.way(worlds, chosen, static_cast<float>(i) / static_cast<float>(worlds[chosen].eta));
      draw->AddCircleFilled(at, px(4.5f), IM_COL32(4, 10, 20, 235));
      draw->AddCircle(at, px(4.5f), fade(c.money, 0.95f), 0, std::max(1.0f, px(1.4f)));
    }
  }

  // Those on their way: a light at the head of a trail. Those side by side fly side by side.
  std::vector<std::pair<ImVec2, const ProbeLight *>> heads;
  for (const bool own : {false, true}) {
    for (std::size_t i = 0; i < lights.size(); ++i) {
      const auto &light = lights[i];
      if (light.left == 0 || light.own != own)
        continue;
      std::size_t beside = 0, place = 0;
      for (std::size_t k = 0; k < lights.size(); ++k) {
        if (lights[k].planet == light.planet && lights[k].left == light.left) {
          place += k < i ? 1 : 0;
          ++beside;
        }
      }
      if (light.planet == kHome) { // on the way to one of the Earth's own places
        const float t = 0.9f * static_cast<float>(place) - 0.6f,
                    r = map.size(kHome) * 0.5f + px(12);
        const ImVec2 mid = map.at(worlds, kHome);
        heads.emplace_back(ImVec2(mid.x + r * std::cos(t), mid.y + r * std::sin(t)), &light);
        continue;
      }
      const float eta = static_cast<float>(worlds[light.planet].eta);
      const float part =
          std::clamp((eta - static_cast<float>(light.left) + 0.45f) / eta, 0.04f, 0.97f);
      Line line = map.course(worlds, light.planet, 0.0f, part);
      const float aside =
          (static_cast<float>(place) - static_cast<float>(beside - 1) * 0.5f) * px(9);
      for (std::size_t k = 0; k < line.size(); ++k) { // leaving the Earth together
        const ImVec2 a = line[k == 0 ? 0 : k - 1], b = line[std::min(k + 1, line.size() - 1)];
        const float d = std::max(0.01f, std::hypot(b.x - a.x, b.y - a.y)),
                    t = std::min(
                        1.0f, static_cast<float>(k) / static_cast<float>(line.size()) * 2.0f);
        line[k] = ImVec2(
            line[k].x - (b.y - a.y) / d * aside * t, line[k].y + (b.x - a.x) / d * aside * t);
      }
      beam(draw, line, px(own ? 2.4f : 1.6f), light.colour, own ? 0.85f : 0.45f);
      heads.emplace_back(line.back(), &light);
    }
  }

  for (std::size_t p = 0; p < worlds.size(); ++p) {
    const ImVec2 mid = map.at(worlds, p);
    const float half = kWorlds[p].room * map.globe * scale() * 0.5f;
    const ImVec2 at(std::round(mid.x - half), std::round(mid.y - half));
    orbitLights(draw, map, mid, p, lights, false);
    if (textures().globes[p] == 0)
      draw->AddCircleFilled(mid, map.size(p) * 0.5f, IM_COL32(120, 130, 140, 255));
    picture(draw, textures().globes[p], at, ImVec2(at.x + 2 * half, at.y + 2 * half));
    orbitLights(draw, map, mid, p, lights, true);
  }
  for (const auto &[at, light] : heads) {
    const float size = px(light->own ? 5.5f : 4.0f);
    draw->AddCircleFilled(at, size * 2.6f, fade(light->colour, 0.20f));
    draw->AddCircleFilled(at, size * 1.6f, fade(light->colour, 0.35f));
    draw->AddCircleFilled(at, size, light->colour);
    draw->AddCircleFilled(at, size * 0.5f, IM_COL32_WHITE);
  }

  // The names, how far each world is, and brackets round the chosen one.
  for (std::size_t p = 0; p < worlds.size(); ++p) {
    if (worlds[p].places.empty())
      continue;
    const ImVec2 mid = map.at(worlds, p);
    const float half = map.size(p) * 0.5f, name = map.nameAt(worlds, p);
    const bool lit = p == chosen || p == hovered;
    const std::string far = p == kHome ? "Home" : quartersText(worlds[p].eta);
    const float wide =
        std::max(
            width(Face::kBold, 19, upper(worlds[p].name)) + px(8), width(Face::kBody, 17, far)) *
            0.5f +
        px(10);
    const float x = std::clamp(mid.x + map.asideOf(p), map.box.lo.x + wide, map.box.hi.x - wide);
    viewText(
        draw,
        Face::kBold,
        19,
        ImVec2(x, name),
        lit ? IM_COL32_WHITE : IM_COL32(214, 228, 240, 255),
        upper(worlds[p].name),
        0.5f,
        1.0f);
    viewText(
        draw,
        Face::kBody,
        17,
        ImVec2(x, name + px(19)),
        p == chosen ? c.money : IM_COL32(168, 190, 208, 255),
        far,
        0.5f);
    if (p != chosen)
      continue;
    const float r = std::round(half + px(p == 5 ? 24 : 12)), arm = std::max(px(8), r * 0.32f),
                thick = std::max(1.0f, px(2.2f));
    const ImVec2 m(std::round(mid.x), std::round(mid.y));
    for (const auto &[x, y] :
         {std::pair(-1.0f, -1.0f),
          std::pair(1.0f, -1.0f),
          std::pair(-1.0f, 1.0f),
          std::pair(1.0f, 1.0f)}) {
      const ImVec2 corner(m.x + x * r, m.y + y * r);
      draw->AddRectFilled(
          ImVec2(std::min(corner.x, corner.x - x * arm), corner.y - thick * 0.5f),
          ImVec2(std::max(corner.x, corner.x - x * arm), corner.y + thick * 0.5f),
          c.money);
      draw->AddRectFilled(
          ImVec2(corner.x - thick * 0.5f, std::min(corner.y, corner.y - y * arm)),
          ImVec2(corner.x + thick * 0.5f, std::max(corner.y, corner.y - y * arm)),
          c.money);
    }
  }
}

// A place a player has probes at or on the way to, and what they reported.
struct ProbeSite {
  std::size_t planet, body;
  std::string planetName, name;
  std::vector<unsigned> left; // of each probe, the first one first
  const q::Discovery *find = nullptr;
  bool there() const {
    return left.front() == 0;
  }
};

std::vector<ProbeSite> sitesOf(
    const std::vector<q::ProbeRow> &rows,
    std::size_t owner,
    const std::vector<q::Discovery> &finds) {
  std::vector<ProbeSite> sites;
  for (const auto &row : rows) {
    if (row.owner != owner)
      continue;
    auto site = std::find_if(sites.begin(), sites.end(), [&](const auto &s) {
      return s.planet == row.planet && s.body == row.body;
    });
    if (site == sites.end())
      site = sites.insert(
          sites.end(), {row.planet, row.body, row.planetName, row.bodyName, {}, nullptr});
    site->left.push_back(row.quartersLeft);
  }
  for (auto &site : sites) {
    std::sort(site.left.begin(), site.left.end());
    const auto find = std::find_if(finds.begin(), finds.end(), [&](const auto &f) {
      return f.probe && f.planet == site.planet && f.body == site.body;
    });
    site.find = find == finds.end() ? nullptr : &*find;
  }
  // Those on their way by the time they arrive, then those that reported, then the silent ones.
  const auto order = [](const ProbeSite &s) {
    return s.there()
        ? (s.find != nullptr ? 1000U : 2000U) + static_cast<unsigned>(s.planet * 16 + s.body)
        : s.left.front();
  };
  std::stable_sort(sites.begin(), sites.end(), [&](const auto &a, const auto &b) {
    return order(a) < order(b);
  });
  return sites;
}

// A box for each quarter of the flight; the ones flown are lit.
void flightBoxes(ImDrawList *draw, const Box &box, unsigned done, unsigned all, ImU32 colour) {
  const float step = box.w() / static_cast<float>(std::max(1U, all));
  for (unsigned i = 0; i < all; ++i) {
    const float x = box.lo.x + step * static_cast<float>(i);
    draw->AddRectFilled(
        ImVec2(std::round(x), box.lo.y),
        ImVec2(std::round(x + step) - std::max(1.0f, px(2)), box.hi.y),
        i < done ? colour : fade(colour, 0.17f));
  }
}

constexpr float kSiteHigh = 66.0f, kFindHigh = 92.0f, kOtherHigh = 34.0f;

float siteHigh(const ProbeSite &site, float wide) { // px() is in it
  return px(
      site.there() && site.find != nullptr &&
              wrapped(
                  nullptr, Face::kBody, 18, ImVec2(), 0, site.find->text, wide - px(72 + 14), 0) > 1
          ? kFindHigh
          : kSiteHigh);
}

void siteCard(
    UiState &ui,
    const ProbeSite &site,
    unsigned eta,
    unsigned quarter,
    const q::ProbeReports &reports,
    ImU32 light,
    const Box &box) {
  const auto &c = colours();
  const bool chosen = ui.probePlanet == site.planet && ui.probeBody == site.body;
  const auto state = hit(site.planetName + " / " + site.name + "##site", box.lo, box.hi);
  if (state.pressed) {
    ui.probePlanet = site.planet;
    ui.probeBody = site.body;
  }
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, chosen ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  if (state.hovered && !chosen)
    draw->AddRectFilled(
        ImVec2(box.lo.x + 2, box.lo.y + 2),
        ImVec2(box.hi.x - 2, box.hi.y - 2),
        fade(c.accent, 0.08f),
        px(4));
  drawGlobe(draw, site.planet, ImVec2(box.lo.x + px(36), box.lo.y + px(33)), px(42));
  const float x = box.lo.x + px(72), right = box.hi.x - px(14), one = box.lo.y + px(22),
              two = box.lo.y + px(46);
  const unsigned left = site.left.front();
  std::string note = site.there()
      ? (site.find != nullptr ? "+" + std::to_string(site.find->points) : "In orbit")
      : std::to_string(left) + " Q";
  const Face face = Face::kFigures;
  const float size = site.there() && site.find == nullptr ? 18.0f : 23.0f,
              wide = width(face, size, note);
  text(
      draw,
      face,
      size,
      ImVec2(right, one),
      site.find != nullptr ? c.goodGlass
          : site.there()   ? c.glassDim
                           : c.money,
      note,
      1);
  std::string name = site.name;
  if (site.left.size() > 1)
    name += " x" + std::to_string(site.left.size());
  const float room = right - x - wide - px(12),
              nameWide = std::min(room, width(Face::kHead, 21, name));
  fitText(draw, Face::kHead, 21, ImVec2(x, one), c.glass, name, room);
  if (site.planetName != site.name && room - nameWide > px(64))
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x + nameWide + px(10), one + px(1)),
        c.glassDim,
        site.planetName,
        room - nameWide - px(10));
  if (!site.there()) {
    const std::string when =
        date(q::dateOf(static_cast<std::uint8_t>(std::min(255U, quarter + left))));
    text(draw, Face::kBody, 18, ImVec2(right, two), c.glassDim, when, 1);
    const float to = right - width(Face::kBody, 18, when) - px(14);
    flightBoxes(
        draw,
        {ImVec2(x, two - px(5)), ImVec2(to, two + px(6))},
        eta > left ? eta - left : 0,
        std::max(eta, left),
        light);
  } else if (site.find != nullptr) {
    wrapped(
        draw, Face::kBody, 18, ImVec2(x, two), c.glass, site.find->text, right - x, px(22), 0, 2);
  } else {
    // Why there is nothing: no base that listens, or there is nothing (yet).
    const bool deaf = q::needsBase(site.planet) &&
        (reports.aQuarter == 0 || (q::isOuterPlanet(site.planet) && !reports.outerPlanets));
    if (deaf)
      icon(draw, Icon::kDish, ImVec2(x + px(9), two), 18, c.money);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x + (deaf ? px(26) : 0.0f), two),
        deaf ? c.money : c.glassDim,
        deaf ? (reports.aQuarter == 0 ? "Waits for a Communications Base"
                                      : "Waits for a base at Jupiter or beyond")
             : "No report so far",
        right - x - (deaf ? px(26) : 0.0f));
  }
}

// The console at the left: one's own probes, then those of the others.
void ownProbes(
    const game::Game &game,
    UiState &ui,
    const Scene &scene,
    const std::vector<WorldInfo> &worlds,
    const std::vector<q::ProbeRow> &rows,
    const std::vector<ProbeSite> &own) {
  const auto &c = colours();
  const auto reports = q::probeReports(game, ui.player);
  const unsigned quarter = game.state().quarter;
  const auto players = q::standings(game);
  std::size_t count = 0, there = 0;
  for (const auto &row : rows) {
    count += row.owner == ui.player ? 1U : 0U;
    there += row.owner == ui.player && row.quartersLeft == 0 ? 1U : 0U;
  }
  std::vector<const q::ProbeRow *> others;
  for (const auto &row : rows) {
    if (row.owner != ui.player)
      others.push_back(&row);
  }
  std::stable_sort(others.begin(), others.end(), [](const auto *a, const auto *b) {
    return (a->quartersLeft == 0) != (b->quartersLeft == 0) ? b->quartersLeft == 0
                                                            : a->quartersLeft < b->quartersLeft;
  });
  float needed = px(48 + 72 + 40 + 24);
  for (const auto &site : own)
    needed += siteHigh(site, scene.left.w() - px(28)) + px(6);
  needed += own.empty() ? px(96) : 0.0f;
  needed += others.empty() ? 0.0f : px(34 + kOtherHigh * static_cast<float>(others.size()));
  Box box = scene.left;
  if (!scene.consoles)
    box.hi.y = std::min(box.hi.y, box.lo.y + needed);
  const std::string title = "Your probes (" + std::to_string(count) + ")";
  const float top = scenePart(scene, box, title, Icon::kProbes);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in, gap = px(8),
              third = (right - left - 2 * gap) / 3;
  const auto part = [&](int i) {
    return Box{
        ImVec2(left + static_cast<float>(i) * (third + gap), top),
        ImVec2(left + static_cast<float>(i) * (third + gap) + third, top + px(62))};
  };
  figure(
      draw,
      part(0),
      "UNDER WAY",
      std::to_string(count - there),
      count != there ? c.money : c.glassDim);
  figure(draw, part(1), "IN ORBIT", std::to_string(there), there != 0 ? c.goodGlass : c.glassDim);
  figure(
      draw,
      part(2),
      "REPORTS A QTR",
      std::to_string(reports.aQuarter),
      reports.aQuarter != 0 ? c.readout : c.glassDim);
  // Who lets the reports in.
  const float line = top + px(84);
  const std::string base = reports.aQuarter == 0
      ? "Beyond the Earth, probes report only through a Communications Base."
      : !reports.outerPlanets
      ? "Saturn and beyond report only through a base at Jupiter or farther out."
      : "Your bases receive reports from every world.";
  icon(
      draw,
      Icon::kDish,
      ImVec2(left + px(12), line),
      22,
      reports.aQuarter != 0 && reports.outerPlanets ? c.good : c.warn);
  const bool one =
      wrapped(nullptr, Face::kBody, 18, ImVec2(), 0, base, right - left - px(32), 0) == 1;
  wrapped(
      draw,
      Face::kBody,
      18,
      ImVec2(left + px(32), line - px(one ? 0 : 10)),
      c.ink,
      base,
      right - left - px(32),
      px(21),
      0,
      2);

  const float glow = px(8); // the light round a marked card
  const Box list{ImVec2(left - glow, top + px(110)), ImVec2(right + glow, box.hi.y - px(10))};
  beginRegion("##ownprobes", list);
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float x = origin.x + glow,
              wide = ImGui::GetWindowWidth() - 2 * glow -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize - px(4) : 0.0f);
  float y = origin.y + px(4);
  const auto me = std::find_if(
      players.begin(), players.end(), [&](const auto &p) { return p.player == ui.player; });
  const ImU32 light = me != players.end() ? playerColour(me->colour) : c.accent;
  if (own.empty()) {
    const std::string none = "No probe of yours is out there.",
                      how =
                          "To launch a probe you need " + money(q::probePrice()) + " Cash On Hand";
    fitText(draw, Face::kBold, 20, ImVec2(x + px(2), y + px(24)), c.ink, none, wide);
    fitText(draw, Face::kBody, 18, ImVec2(x + px(2), y + px(50)), c.dim, how, wide);
    y += px(90);
  }
  for (const auto &site : own) {
    const float high = siteHigh(site, wide);
    siteCard(
        ui,
        site,
        site.planet < worlds.size() ? worlds[site.planet].eta : 1,
        quarter,
        reports,
        light,
        {ImVec2(x, y), ImVec2(x + wide, y + high)});
    y += high + px(6);
  }
  if (!others.empty()) {
    y += px(4);
    text(draw, Face::kBold, 17, ImVec2(x + px(2), y + px(13)), c.dim, "OTHER DIRECTORS", 0, 1.5f);
    text(
        draw, Face::kBold, 17, ImVec2(x + wide - px(10), y + px(13)), c.dim, "ARRIVES IN", 1, 0.5f);
    y += px(28);
    for (std::size_t i = 0; i < others.size(); ++i) {
      const auto &row = *others[i];
      const Box tile{ImVec2(x, y), ImVec2(x + wide, y + px(kOtherHigh - 3))};
      piece(draw, Piece::kTile, tile.lo, tile.hi);
      const auto who = std::find_if(
          players.begin(), players.end(), [&](const auto &p) { return p.player == row.owner; });
      const float mid = tile.mid().y;
      lamp(
          draw,
          ImVec2(tile.lo.x + px(14), mid),
          12,
          who != players.end() ? playerColour(who->colour) : c.glassDim);
      const std::string eta = etaText(row.quartersLeft);
      text(draw, Face::kFigures, 18, ImVec2(tile.hi.x - px(10), mid), c.glassDim, eta, 1);
      const std::string place =
          row.bodyName == row.planetName ? row.planetName : row.planetName + " / " + row.bodyName;
      const float name =
          std::min(wide * 0.40f, width(Face::kBody, 18, directorName(game, row.owner)));
      fitText(
          draw,
          Face::kBody,
          18,
          ImVec2(tile.lo.x + px(28), mid),
          c.glassDim,
          directorName(game, row.owner),
          name + 1);
      fitText(
          draw,
          Face::kBody,
          18,
          ImVec2(tile.lo.x + px(28) + name + px(12), mid),
          c.glass,
          place,
          tile.hi.x - tile.lo.x - px(28) - name - px(34) - width(Face::kFigures, 18, eta));
      y += px(kOtherHigh);
    }
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, y - origin.y));
  ImGui::EndChild();
}

// The picture of a world in a frame, cut, not scaled down, so that its dots stay whole.
void worldCard(ImDrawList *draw, std::size_t planet, const Box &box) {
  piece(draw, Piece::kInset, box.lo, box.hi);
  const auto image = textures().worlds[planet];
  const float edge = px(3);
  const Box inner{
      ImVec2(box.lo.x + edge, box.lo.y + edge), ImVec2(box.hi.x - edge, box.hi.y - edge)};
  if (image == 0)
    return;
  const float grow = std::max({windowScale(), inner.w() / 496.0f, inner.h() / 200.0f});
  const ImVec2 part(inner.w() / (496.0f * grow), inner.h() / (200.0f * grow)),
      at((1 - part.x) * 0.72f, (1 - part.y) * 0.5f);
  draw->AddImageRounded(
      image, inner.lo, inner.hi, at, ImVec2(at.x + part.x, at.y + part.y), IM_COL32_WHITE, px(3));
}

// The console at the right: the chosen world, its places, and the launch.
void destination(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const Scene &scene,
    const std::vector<WorldInfo> &worlds,
    const std::vector<q::ProbeRow> &rows,
    const std::vector<ProbeSite> &own) {
  const auto &c = colours();
  const std::size_t planet = std::min(ui.probePlanet, worlds.size() - 1);
  const auto &world = worlds[planet];
  if (world.places.empty())
    return;
  if (std::none_of(world.places.begin(), world.places.end(), [&](const auto &place) {
        return place.body == ui.probeBody;
      }))
    ui.probeBody = world.places.front().body;
  const auto bar = q::topBar(game, ui.player);
  const auto price = q::probePrice(), cash = q::bank(game, ui.player).cash;
  const auto players = q::standings(game);

  const float rowHigh = px(36), foot = px(174), pictureHigh = px(178);
  Box box = scene.right;
  if (!scene.consoles)
    box.hi.y = std::min(
        box.hi.y,
        box.lo.y + px(48 + 12 + 34) + pictureHigh +
            rowHigh * static_cast<float>(world.places.size()) + foot);
  const float top = scenePart(scene, box, "Destination", Icon::kOrbit);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in;
  const Box card{ImVec2(left, top), ImVec2(right, top + pictureHigh)};
  worldCard(draw, planet, card);
  const float x = card.lo.x + px(18);
  viewText(
      draw,
      Face::kHead,
      32,
      ImVec2(x, card.lo.y + px(30)),
      IM_COL32(244, 248, 252, 255),
      upper(world.name),
      0,
      1.0f);
  viewText(
      draw,
      Face::kBody,
      20,
      ImVec2(x, card.lo.y + px(62)),
      c.money,
      planet == kHome ? "One quarter to each place" : quartersText(world.eta) + " away");
  const std::string when =
      date(q::dateOf(static_cast<std::uint8_t>(std::min(255U, bar.quarter + world.eta))));
  viewText(
      draw,
      Face::kBody,
      18,
      ImVec2(x, card.hi.y - px(42)),
      IM_COL32(190, 208, 224, 255),
      "Launched now, there in");
  viewText(
      draw, Face::kBold, 20, ImVec2(x, card.hi.y - px(20)), IM_COL32(232, 240, 248, 255), when);

  // The places, what of one's own is there, and who else sent a probe.
  const float caption = card.hi.y + px(20);
  text(
      draw,
      Face::kBold,
      17,
      ImVec2(left + px(2), caption),
      c.dim,
      world.places.size() == 1 ? "THE PLACE" : "CHOOSE A PLACE",
      0,
      1.5f);
  text(draw, Face::kBold, 17, ImVec2(right - px(8), caption), c.dim, "PROBES", 1, 1.5f);
  const Box list{ImVec2(left, caption + px(14)), ImVec2(right, box.hi.y - foot)};
  beginRegion("##places", list);
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f);
  for (std::size_t i = 0; i < world.places.size(); ++i) {
    const auto &place = world.places[i];
    const Box tile{
        ImVec2(origin.x, origin.y + rowHigh * static_cast<float>(i)),
        ImVec2(origin.x + wide, origin.y + rowHigh * static_cast<float>(i + 1) - px(3))};
    const bool chosen = ui.probeBody == place.body;
    const auto state = hit(place.planetName + " / " + place.name, tile.lo, tile.hi);
    if (state.pressed) {
      ui.probePlanet = planet;
      ui.probeBody = place.body;
    }
    piece(
        draw,
        chosen              ? Piece::kTileOn
            : state.hovered ? Piece::kTileHot
                            : Piece::kTile,
        tile.lo,
        tile.hi);
    const float mid = tile.mid().y;
    draw->AddCircle(
        ImVec2(tile.lo.x + px(17), mid),
        px(6),
        chosen ? c.accent : c.glassDim,
        0,
        std::max(1.0f, px(1.6f)));
    if (chosen)
      draw->AddCircleFilled(ImVec2(tile.lo.x + px(17), mid), px(3.2f), c.accent);
    float end = tile.hi.x - px(10);
    const auto site = std::find_if(own.begin(), own.end(), [&](const auto &s) {
      return s.planet == place.planet && s.body == place.body;
    });
    if (site != own.end()) {
      const std::string note = !site->there()
          ? "There in " + std::to_string(site->left.front()) + " Q"
          : site->find != nullptr ? "Reported +" + std::to_string(site->find->points)
                                  : "In orbit";
      const ImU32 tint = !site->there() ? c.money
          : site->find != nullptr       ? c.goodGlass
                                        : c.glassDim;
      text(draw, Face::kBody, 18, ImVec2(end, mid), tint, note, 1);
      end -= width(Face::kBody, 18, note) + px(10);
    }
    // A light for each other player who has one there or on its way.
    for (const auto &player : players) {
      if (player.player != ui.player && std::any_of(rows.begin(), rows.end(), [&](const auto &r) {
            return r.owner == player.player && r.planet == place.planet && r.body == place.body;
          })) {
        lamp(draw, ImVec2(end - px(6), mid), 11, playerColour(player.colour));
        end -= px(18);
      }
    }
    fitText(
        draw,
        Face::kBold,
        20,
        ImVec2(tile.lo.x + px(34), mid),
        chosen ? c.glass : c.glassDim,
        place.name,
        end - tile.lo.x - px(40));
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, rowHigh * static_cast<float>(world.places.size())));
  ImGui::EndChild();

  // The launch: the probe, what it costs, and the key.
  draw = ImGui::GetWindowDrawList();
  const float low = box.hi.y - foot + px(10), keyTop = box.hi.y - px(14) - px(58);
  const Box pad{ImVec2(left, low), ImVec2(left + px(142), keyTop - px(10))};
  const float ph = pad.h() + px(6), pw = ph * 499.0f / 326.0f;
  picture(
      draw,
      textures().probe,
      ImVec2(pad.mid().x - pw * 0.5f, pad.mid().y - ph * 0.5f),
      ImVec2(pad.mid().x + pw * 0.5f, pad.mid().y + ph * 0.5f));
  const bool enough = cash.ticks() >= price.ticks();
  const float gap = px(8), half = (right - pad.hi.x - 2 * gap) * 0.5f;
  figure(
      draw,
      {ImVec2(pad.hi.x + gap, low), ImVec2(pad.hi.x + gap + half, low + px(62))},
      "COST",
      money(price),
      c.money);
  figure(
      draw,
      {ImVec2(right - half, low), ImVec2(right, low + px(62))},
      "CASH AFTER",
      cashAfterText(cash, price),
      enough ? c.glass : c.badGlass);
  if (primary(
          "Launch Probe",
          ImVec2(left, keyTop),
          ImVec2(right, box.hi.y - px(14)),
          enough && bar.phase == game::Phase::kPlayerTurn,
          Icon::kProbes))
    add(out, launchProbe(ui.player, planet, ui.probeBody));
}

void probesHead(
    const Scene &scene,
    const UiState &ui,
    const std::vector<q::Standing> &players,
    const std::vector<q::ProbeRow> &rows,
    const std::vector<ProbeSite> &own,
    const std::vector<WorldInfo> &worlds) {
  sceneHead(scene);
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &box = scene.head;
  const bool plate = !scene.consoles;
  const ImU32 ink = plate ? c.ink : IM_COL32(240, 246, 252, 255),
              dim = plate ? c.dim : IM_COL32(176, 196, 214, 255);
  const float x = box.lo.x + px(18), right = box.hi.x - px(18), ranks = px(232);
  // Whose lights they are, and how many.
  const float step = std::min(
      px(24), (box.h() - px(20)) / static_cast<float>(std::max<std::size_t>(1, players.size())));
  float y = box.lo.y + px(20);
  for (const auto &player : players) {
    const auto count = std::count_if(
        rows.begin(), rows.end(), [&](const auto &row) { return row.owner == player.player; });
    lamp(draw, ImVec2(right - ranks + px(8), y), 12, playerColour(player.colour));
    fitText(
        draw, Face::kBody, 18, ImVec2(right - ranks + px(24), y), dim, player.name, ranks - px(66));
    text(
        draw,
        Face::kFigures,
        20,
        ImVec2(right, y),
        count != 0 ? ink : fade(dim, 0.6f),
        std::to_string(count),
        1);
    y += step;
  }
  const float room = right - ranks - px(20) - x;
  const std::string title = "Probes (" + std::to_string(rows.size()) + ")";
  text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(26)), ink, upper(title));
  const char *const hint = ui.probePlanet == kHome
      ? "Press a world to choose it."
      : "Each mark on the way is one quarter. Press a world to choose it.";
  const int lines =
      wrapped(draw, Face::kBody, 18, ImVec2(x, box.lo.y + px(55)), dim, hint, room, px(21), 0, 2);
  // What a launch to the chosen place would be good for.
  const auto site = std::find_if(own.begin(), own.end(), [&](const auto &s) {
    return s.planet == ui.probePlanet && s.body == ui.probeBody;
  });
  if (site != own.end() && ui.probePlanet < worlds.size()) {
    const std::string note =
        "You have a probe for " + site->name + ". A second one finds nothing new there.";
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x, box.lo.y + px(lines == 1 ? 82 : 101)),
        plate ? c.warn : c.money,
        note,
        room);
  }
}

} // namespace

void drawProbes(const game::Game &game, UiState &ui, Intents &out) {
  const auto rows = q::probes(game);
  const auto worlds = worldsOf(game);
  const auto finds = q::discoveries(game, ui.player);
  const auto own = sitesOf(rows, ui.player, finds);
  const auto players = q::standings(game);
  std::vector<ProbeLight> lights;
  for (const auto &row : rows) {
    const auto who = std::find_if(
        players.begin(), players.end(), [&](const auto &p) { return p.player == row.owner; });
    if (who != players.end() && row.planet < worlds.size())
      lights.push_back(
          {row.planet, row.quartersLeft, playerColour(who->colour), row.owner == ui.player});
  }

  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  const Scene page =
      beginScene("##probes", Place::kSpace, narrow ? 404 : 440, narrow ? 460 : 500, 118);
  drawWorlds(ui, page, worlds, lights);
  sceneSides(page);
  probesHead(page, ui, players, rows, own, worlds);
  ownProbes(game, ui, page, worlds, rows, own);
  destination(game, ui, out, page, worlds, rows, own);
  endScene();
}

} // namespace eos::frontend
