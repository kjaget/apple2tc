#include "StationModules.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "../Format.hpp"
#include "../art/ModuleArt.hpp"
#include "Parts.hpp"
#include "StationGrid.hpp"
#include "StationTemplates.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;
using game::construction::Rotation;
using game::construction::UseState;

const char *groupName(q::ModuleGroup group) {
  switch (group) {
  case q::ModuleGroup::kCore:
    return "Core";
  case q::ModuleGroup::kEnergy:
    return "Energy";
  case q::ModuleGroup::kComm:
    return "Comm";
  case q::ModuleGroup::kResource:
    return "Resource";
  case q::ModuleGroup::kShuttle:
    return "Shuttle";
  case q::ModuleGroup::kFabrication:
    return "Fabrication";
  case q::ModuleGroup::kCargo:
    return "Cargo";
  case q::ModuleGroup::kOther:
    break;
  }
  return "Other";
}

void drawPalette(
    const std::vector<q::ModuleInfo> &modules,
    UiState &ui,
    const Box &box,
    float top) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float in = px(14);
  const int filter = ui.moduleGroup ? static_cast<int>(*ui.moduleGroup) : -1; // a group, or all
  constexpr const char *kCodes[] = {"COR", "ENG", "TEL", "RSC", "SHU", "FAB", "CGO", "OTH"};
  const float gap = px(3), wide = (box.w() - 2 * in - 8 * gap) / 9;
  for (int i = 0; i < 9; ++i) {
    const ImVec2 lo(box.lo.x + in + static_cast<float>(i) * (wide + gap), top),
        hi(lo.x + wide, top + px(33));
    const ImU32 colour = i == 0
        ? c.accent
        : lerp(groupColour(static_cast<q::ModuleGroup>(i - 1)), IM_COL32_WHITE, 0.18f);
    if (segment(
            i == 0 ? "All##group" : (std::string(kCodes[i - 1]) + "##group").c_str(),
            lo,
            hi,
            filter == i - 1,
            colour))
      ui.moduleGroup = i == 0 ? std::nullopt : std::optional(static_cast<q::ModuleGroup>(i - 1));
    if (i > 0 && ImGui::IsItemHovered())
      ImGui::SetTooltip("%s", groupName(static_cast<q::ModuleGroup>(i - 1)));
    if (i > 0 && filter != i - 1) // the band of the group
      draw->AddRectFilled(
          ImVec2(lo.x + px(4), hi.y - px(5)),
          ImVec2(hi.x - px(4), hi.y - px(3)),
          groupColour(static_cast<q::ModuleGroup>(i - 1)));
  }
  beginRegion(
      "##palette", {ImVec2(box.lo.x + in, top + px(42)), ImVec2(box.hi.x - in, box.hi.y - px(12))});
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float room = ImGui::GetWindowWidth() - ImGui::GetStyle().ScrollbarSize - px(6);
  const float tileW = (room - px(6)) * 0.5f, tileH = px(66);
  float y = origin.y;
  for (int g = 0; g <= static_cast<int>(q::ModuleGroup::kOther); ++g) {
    if (filter >= 0 && filter != g)
      continue;
    const auto group = static_cast<q::ModuleGroup>(g);
    bool any = false;
    int n = 0;
    for (const auto &info : modules) {
      if (info.group != group || info.id == 39)
        continue;
      if (!any && filter < 0) {
        draw->AddRectFilled(
            ImVec2(origin.x, y + px(4)), ImVec2(origin.x + px(6), y + px(22)), groupColour(group));
        text(
            draw,
            Face::kBold,
            18,
            ImVec2(origin.x + px(14), y + px(13)),
            c.dim,
            upper(groupName(group)),
            0,
            1.5f);
        y += px(29);
      }
      any = true;
      const ImVec2 lo(
          origin.x + static_cast<float>(n % 2) * (tileW + px(6)),
          y + static_cast<float>(n / 2) * (tileH + px(5)));
      const ImVec2 hi(lo.x + tileW, lo.y + tileH);
      ++n;
      const auto state = hit(info.name, lo, hi);
      if (state.pressed) { // to place a new one, so none that stands there is chosen any more
        ui.module = info.id;
        ui.cell = UiState::kNoCell;
      }
      const bool chosen = ui.module && *ui.module == info.id;
      piece(draw, chosen ? Piece::kTileOn : state.hovered ? Piece::kTileHot : Piece::kTile, lo, hi);
      draw->AddRectFilled(
          ImVec2(lo.x + px(2), lo.y + px(6)),
          ImVec2(lo.x + px(5), hi.y - px(6)),
          fade(groupColour(group), info.available ? 1.0f : 0.45f));
      pictureIn(
          draw,
          info.id,
          placeUseFor(ui, info.id),
          Rotation::kZero,
          {ImVec2(lo.x + px(9), lo.y + px(6)), ImVec2(lo.x + px(62), hi.y - px(6))},
          info.available ? 1.0f : 0.35f);
      const float tx = lo.x + px(69), space = hi.x - tx - px(6), one = lo.y + px(22),
                  two = lo.y + px(46);
      fitText(
          draw,
          Face::kBold,
          19,
          ImVec2(tx, one),
          info.available ? c.glass : fade(c.glassDim, 0.8f),
          info.name,
          space);
      if (info.available) {
        text(draw, Face::kFigures, 20, ImVec2(tx, two), c.money, money(info.price));
        if (info.readyStock > 0)
          text(
              draw,
              Face::kBold,
              17,
              ImVec2(hi.x - px(8), two),
              c.goodGlass,
              std::to_string(info.readyStock) + " READY",
              1);
      } else {
        icon(draw, Icon::kLock, ImVec2(tx + px(8), two), 16, fade(c.glassDim, 0.8f));
        if (info.need) {
          fitText(
              draw,
              Face::kBody,
              17,
              ImVec2(tx + px(21), two),
              fade(c.glassDim, 0.8f),
              needText(*info.need),
              space - px(21));
          if (state.hovered)
            ImGui::SetTooltip(
                "Needs %s (your level: %s)",
                needText(*info.need).c_str(),
                levelText(info.need->levelLetter, info.need->levelProgress).c_str());
        }
      }
    }
    if (any)
      y += static_cast<float>((n + 1) / 2) * (tileH + px(5)) + px(3);
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(room, y - origin.y));
  ImGui::EndChild();
}

// A module that is cargo for another kind of station, standing on this one: it goes to the player's
// station at this place that takes it, alone or with all of its kind here.
void drawDeliverKeys(
    const game::Game &game,
    const UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const Box &box) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto module = *cells[ui.cell].module;
  std::size_t count = 0;
  for (std::size_t i = 0; i < cells.size(); ++i)
    count += cells[i].anchor == i && cells[i].module == module ? 1 : 0;
  const auto check = game.checkDeliverPlaced({ui.player, ui.station, ui.cell, false});
  const float mid = std::round(box.mid().x), top = box.lo.y + px(24), high = px(44);
  fitText(
      draw,
      Face::kBody,
      19,
      ImVec2(box.lo.x + px(2), box.lo.y + px(8)),
      check.allowed ? c.dim : c.bad,
      check.allowed ? "It can go to the station that is built from it:" : check.reason,
      box.w());
  if (button(
          "Deliver this one##deliverPlaced",
          ImVec2(box.lo.x, top),
          ImVec2(mid - px(4), top + high),
          check.allowed,
          Icon::kNone,
          19))
    add(out, Intent{deliverPlaced(ui.player, ui.station, ui.cell, false)});
  if (button(
          "Deliver all " + std::to_string(count) + "##deliverPlacedAll",
          ImVec2(mid + px(4), top),
          ImVec2(box.hi.x, top + high),
          check.allowed,
          Icon::kNone,
          19))
    add(out, Intent{deliverPlaced(ui.player, ui.station, ui.cell, true)});
}

void drawInspector(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const std::vector<q::ModuleInfo> &modules,
    const Scene &scene,
    const Box &box) {
  const auto &c = colours();
  const float in = px(14);
  if (!ui.module || *ui.module >= modules.size()) {
    const bool templates = ui.stationSide == UiState::StationSide::Templates;
    const float top = scenePart(scene, box, "Inspector");
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const float mid = (box.lo.x + box.hi.x) * 0.5f, y = (top + box.hi.y) * 0.5f;
    icon(draw, Icon::kStation, ImVec2(mid, y - px(48)), 64, fade(c.dim, 0.5f));
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(mid, y + px(14)),
        c.dim,
        templates ? "Choose a template, then a place on the grid."
                  : "Choose a module, then a place on the grid.",
        box.w() - 2 * in,
        0.5f);
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(mid, y + px(42)),
        c.dim,
        "Or press a module that is already there.",
        box.w() - 2 * in,
        0.5f);
    return;
  }
  const auto &info = modules[*ui.module];
  const auto space = inspectorHead(
      scene,
      box,
      {info.name,
       info.crew,
       info.life,
       info.galleyGym,
       info.power,
       info.tons,
       {{{"BUY", money(info.price), c.money},
         {"TO OPERATE", money(info.opCost), c.glass},
         {"BASE CHARGE", money(info.baseCharge), c.goodGlass}}}});
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &view = space.bay;
  const float left = space.left, right = space.right;
  float y = space.y;
  const bool placedHere = ui.cell < cells.size() && cells[ui.cell].module &&
      cells[ui.cell].anchor == ui.cell && *cells[ui.cell].module == info.id;
  // The group's colour above the picture.
  draw->AddRectFilled(
      ImVec2(view.lo.x + px(4), view.lo.y + px(4)),
      ImVec2(view.hi.x - px(4), view.lo.y + px(9)),
      groupColour(info.group));
  const UseState shown = placedHere ? cells[ui.cell].use : placeUseFor(ui, info.id);
  pictureIn(
      draw,
      info.id,
      shown,
      placedHere && cells[ui.cell].rotation ? *cells[ui.cell].rotation : ui.rotation,
      {ImVec2(view.lo.x + px(12), view.lo.y + px(17)),
       ImVec2(view.hi.x - px(12), view.hi.y - px(12))},
      1.0f);
  const auto note = [&](const std::string &label, ImU32 colour) {
    fitText(draw, Face::kBody, 19, ImVec2(left + px(2), y), colour, label, right - left);
    y += px(26);
  };
  if (info.need && !info.available)
    note(
        "Needs " + needText(*info.need) + ", you have " +
            levelText(info.need->levelLetter, info.need->levelProgress),
        c.bad);
  else if (info.readyStock > 0)
    note(std::to_string(info.readyStock) + " ready on shuttles: placed from there first", c.dim);
  else if (!placedHere)
    note(
        game.ruleFlags().shuttles ? "Load it on the Shuttles page; it arrives next quarter"
                                  : "Placing it buys it",
        c.dim);

  // The switch: what a new one is placed as, or what the placed one does. The word stands
  // before the keys, so that it reads as a sentence.
  const auto uses = q::allowedUses(info.id);
  const auto row = [&](const char *word, std::size_t count, float high) {
    const float from = left + px(82);
    text(draw, Face::kBold, 18, ImVec2(left + px(2), y + high * 0.5f), c.dim, word);
    std::vector<Box> all;
    const float wide =
        (right - from - static_cast<float>(count - 1) * px(4)) / static_cast<float>(count);
    for (std::size_t i = 0; i < count; ++i) {
      const float x = from + static_cast<float>(i) * (wide + px(4));
      all.push_back({ImVec2(x, y), ImVec2(x + wide, y + high)});
    }
    y += high + px(7);
    return all;
  };
  y -= px(6);
  if (placedHere) {
    if (info.id >= 27 && info.id <= 37) {
      drawDeliverKeys(game, ui, out, cells, {ImVec2(left, y), ImVec2(right, box.hi.y - px(12))});
      return;
    }
    if (uses.empty()) {
      y += px(6);
      note("Placed; always on.", c.dim);
      return;
    }
    constexpr const char *kScopes[] = {"This one##scope", "All here##scope", "All stations##scope"};
    const auto rooms = row("SWITCH", 3, px(38));
    for (int i = 0; i < 3; ++i) {
      if (segment(
              kScopes[i],
              rooms[static_cast<std::size_t>(i)].lo,
              rooms[static_cast<std::size_t>(i)].hi,
              ui.useScope == static_cast<UseScope>(i),
              c.glass))
        ui.useScope = static_cast<UseScope>(i);
    }
    const auto keys = row("TO", uses.size(), px(46));
    for (std::size_t i = 0; i < uses.size(); ++i) {
      if (!segment(
              q::useName(info.id, uses[i]) + "##use",
              keys[i].lo,
              keys[i].hi,
              cells[ui.cell].use == uses[i],
              useColour(info.id, uses[i]),
              true,
              19))
        continue;
      std::vector<StationAnchor> holding;
      if (ui.useScope == UseScope::kAllStations) {
        for (const auto &held : q::stationsHolding(game, ui.player, info.id))
          holding.push_back({held.station, held.anchor});
      }
      add(out, changeUse(ui.player, ui.station, ui.cell, uses[i], ui.useScope, holding));
    }
    return;
  }
  if (!uses.empty()) {
    UseState &pick = uses.size() == 2 ? ui.placeSupportUse : ui.placeUse;
    const auto keys = row("PLACE", uses.size(), px(44));
    for (std::size_t i = 0; i < uses.size(); ++i) {
      if (segment(
              q::useName(info.id, uses[i]) + "##placeas",
              keys[i].lo,
              keys[i].hi,
              pick == uses[i],
              useColour(info.id, uses[i]),
              true,
              19))
        pick = uses[i];
    }
  }
  if (button(
          "Turn   (R)##rotate",
          ImVec2(left, y),
          ImVec2(right, y + px(40)),
          true,
          Icon::kRotate,
          20))
    turnModule(ui);
}

} // namespace

InspectorSpace inspectorHead(const Scene &scene, const Box &box, const Inspected &what) {
  const auto &c = colours();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in,
              top = scenePart(scene, box, what.title), bay = px(158);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box view{ImVec2(left, top), ImVec2(left + bay, top + bay)};
  piece(draw, Piece::kInset, view.lo, view.hi);
  struct Stat {
    const char *name;
    Icon icon;
    int value;
    bool sign;
  };
  const Stat stats[] = {
      {"Crew", Icon::kCrew, what.crew, false},
      {"Life Support", Icon::kLife, what.life, true},
      {"Galley & Gym", Icon::kGalley, what.galleyGym, true},
      {"Power", Icon::kPower, what.power, true},
      {"Tons", Icon::kTons, what.tons, false}};
  float y = view.lo.y + px(15);
  const float sx = view.hi.x + px(18);
  for (const auto &stat : stats) {
    icon(draw, stat.icon, ImVec2(sx + px(10), y), 21, c.dim);
    text(draw, Face::kBody, 20, ImVec2(sx + px(32), y), c.ink, stat.name);
    text(
        draw,
        Face::kFigures,
        22,
        ImVec2(right - px(4), y),
        stat.sign && stat.value > 0       ? c.good
            : stat.sign && stat.value < 0 ? c.bad
                                          : c.ink,
        (stat.sign && stat.value > 0 ? "+" : "") + std::to_string(stat.value),
        1);
    y += px(32);
  }
  y = view.hi.y + px(10);
  const float third = (right - left - 2 * px(8)) / 3;
  float x = left;
  for (const auto &one : what.figures) {
    figure(draw, {ImVec2(x, y), ImVec2(x + third, y + px(58))}, one.caption, one.value, one.colour);
    x += third + px(8);
  }
  return {view, left, right, y + px(76)};
}

void drawModuleSide(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::GridCell> &cells,
    const std::vector<q::ModuleInfo> &modules,
    const q::BlueprintPlan *plan,
    const Scene &page) {
  using Side = UiState::StationSide;
  const Box &right = page.right;
  const float split = right.hi.y - std::max(px(420), right.h() * 0.46f);
  const Box bin{right.lo, ImVec2(right.hi.x, split - page.gap * 0.5f)},
      rest{ImVec2(right.lo.x, split + page.gap * 0.5f), right.hi};
  auto tab = static_cast<std::size_t>(ui.stationSide);
  const float top =
      scenePart(page, bin, {{"Modules", Icon::kCommerce}, {"Templates", Icon::kStation}}, tab);
  if (ui.stationSide == Side::Templates)
    drawTemplateList(game, ui, modules, bin, top);
  else
    drawPalette(modules, ui, bin, top);
  if (plan != nullptr)
    drawTemplateInspector(game, ui, out, *plan, modules, page, rest);
  else
    drawInspector(game, ui, out, cells, modules, page, rest);
  if (static_cast<Side>(tab) != ui.stationSide) { // from the next frame on
    ui.stationSide = static_cast<Side>(tab);
    clearStationChoice(ui);
  }
}

} // namespace eos::frontend
