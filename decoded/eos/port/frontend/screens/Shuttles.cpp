// The Shuttles page (P11 T13, 3.6), which is there only when the Shuttles rule is on (D12). In the
// view is the chosen flight as it will be in orbit, its bay open on what it brings; at the left are
// all flights and what has arrived, at the right the modules that can be sent. Every number comes
// from game::queries; the load is a game::Command.
#include "Shuttles.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Shuttles.hpp"
#include "../../game/queries/Standings.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../art/ModuleArt.hpp"
#include "../skin/Flow.hpp"
#include "../skin/Scene.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

const q::ModuleInfo *findModule(const std::vector<q::ModuleInfo> &modules, std::size_t id) {
  for (const auto &info : modules) {
    if (info.id == id)
      return &info;
  }
  return nullptr;
}

std::string tonsText(std::size_t tons) {
  return std::to_string(tons) + (tons == 1 ? " ton" : " tons");
}

struct FlightRow {
  q::Flight flight;
  q::Hold hold;
  std::string label;
};

ImU32 ownerLight(const std::vector<q::Standing> &players, std::size_t owner) {
  const auto who = std::find_if(
      players.begin(), players.end(), [&](const auto &p) { return p.player == owner; });
  return who != players.end() ? playerColour(who->colour) : colours().glassDim;
}

// Stripes, for a bay that somebody outside the game has.
void stripes(ImDrawList *draw, const Box &box, float step, ImU32 colour, float wide) {
  draw->PushClipRect(box.lo, box.hi, true);
  for (float x = box.lo.x - box.h(); x < box.hi.x; x += step)
    draw->AddLine(ImVec2(x, box.hi.y), ImVec2(x + box.h(), box.lo.y), colour, wide);
  draw->PopClipRect();
}

// A box for each ton of a flight in the colour of who has it, from the right.
void tonBoxes(
    ImDrawList *draw,
    const q::Hold &hold,
    const std::vector<q::Standing> &players,
    float right,
    float mid) {
  const float wide = px(20), high = px(15), gap = px(3);
  const float left = right - static_cast<float>(hold.tons) * (wide + gap) + gap;
  std::vector<ImU32> tons;
  for (const auto &cargo : hold.cargo)
    tons.insert(tons.end(), cargo.tons, ownerLight(players, cargo.owner));
  for (std::size_t i = 0; i < hold.tons; ++i) {
    const ImVec2 lo(
        std::round(left + static_cast<float>(i) * (wide + gap)), std::round(mid - high * 0.5f)),
        hi(lo.x + wide, lo.y + high);
    if (!hold.outside.empty()) {
      draw->AddRectFilled(lo, hi, fade(colours().glassDim, 0.16f), px(2));
      stripes(draw, {lo, hi}, px(6), fade(colours().glassDim, 0.40f), px(1.6f));
    } else if (i < tons.size()) {
      draw->AddRectFilled(lo, hi, tons[i], px(2));
      draw->AddRectFilled(lo, ImVec2(hi.x, lo.y + px(4)), IM_COL32(255, 255, 255, 60), px(2));
    } else {
      draw->AddRect(lo, hi, fade(colours().glassDim, 0.55f), px(2), 0, std::max(1.0f, px(1.3f)));
    }
  }
}

// A module in the bay, which it fills from door to door.
void bayPicture(ImDrawList *draw, std::size_t module, const Box &box, float alpha = 1.0f) {
  const float in = px(5), down = px(6);
  cargo(
      draw,
      module,
      ImVec2(box.lo.x + in + down * 0.7f, box.lo.y + in + down),
      ImVec2(box.hi.x - in + down * 0.7f, box.hi.y - in + down),
      px(108),
      IM_COL32(0, 2, 8, static_cast<int>(125.0f * alpha)));
  const Box inner{ImVec2(box.lo.x + in, box.lo.y + in), ImVec2(box.hi.x - in, box.hi.y - in)};
  if (!cargo(draw, module, inner.lo, inner.hi, px(108), fade(IM_COL32_WHITE, alpha)))
    modulePicture(draw, module, inner, alpha);
}

// The chosen flight, large, with what is in its bay. True when the free room in it was pressed.
bool flightView(
    const game::Game &game,
    const Scene &scene,
    const FlightRow &row,
    const std::vector<q::Standing> &players,
    const q::ModuleInfo *wanted,
    bool ready) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box field{ImVec2(scene.view.lo.x, scene.head.hi.y), scene.view.hi};
  const auto kind =
      static_cast<std::size_t>(row.hold.tons > 2 ? Vehicle::kLifter : Vehicle::kOrbiter);
  constexpr float kShape = 1766.0f / 1126.0f;
  const float wide = std::min({field.w() - px(28), (field.h() - px(96)) * kShape, px(1180)}),
              high = wide / kShape;
  const float bob = std::sin(static_cast<float>(ImGui::GetTime()) * 0.7f) * px(3);
  const ImVec2 lo(
      field.mid().x - wide * 0.5f,
      std::max(field.lo.y + px(4), field.mid().y - px(26) - high * 0.5f) + bob),
      hi(lo.x + wide, lo.y + high);
  picture(draw, textures().vehicles[kind], lo, hi);

  const auto &hole = kBays[kind];
  const Box bay{
      ImVec2(lo.x + wide * hole.left, lo.y + high * hole.top),
      ImVec2(lo.x + wide * hole.right, lo.y + high * hole.foot)};
  const float ton = bay.w() / static_cast<float>(std::max<std::size_t>(1, row.hold.tons)),
              rim = px(4);
  const auto part = [&](std::size_t from, std::size_t tons) {
    return Box{
        ImVec2(bay.lo.x + ton * static_cast<float>(from) + rim, bay.lo.y + rim),
        ImVec2(bay.lo.x + ton * static_cast<float>(from + tons) - rim, bay.hi.y - rim)};
  };
  // A name under the open doors, and a line to it.
  const float below = lo.y + high * 0.800f;
  const auto tag = [&](const Box &box,
                       const std::string &name,
                       const std::string &note,
                       ImU32 light,
                       bool lit) {
    const float x = std::round(box.mid().x);
    draw->AddLine(
        ImVec2(x, box.hi.y - px(6)), ImVec2(x, below - px(2)), IM_COL32(2, 8, 18, 170), px(4));
    draw->AddLine(
        ImVec2(x, box.hi.y - px(6)), ImVec2(x, below - px(2)), light, std::max(1.0f, px(1.8f)));
    draw->AddCircleFilled(ImVec2(x, box.hi.y - px(6)), px(4), light);
    const float room =
        ton * static_cast<float>(std::max(1.0f, std::round((box.w() + 2 * rim) / ton))) - px(10);
    const float need = std::min(
        room, std::max(width(Face::kBold, 19, name), width(Face::kBody, 17, note)) + px(20));
    const Box plate{ImVec2(x - need * 0.5f, below), ImVec2(x + need * 0.5f, below + px(50))};
    draw->AddRectFilled(
        plate.lo, plate.hi, IM_COL32(3, 9, 19, 190), px(look() == Look::kMissionControl ? 0 : 5));
    draw->AddRectFilled(plate.lo, ImVec2(plate.hi.x, plate.lo.y + px(3)), light);
    fitText(
        draw,
        Face::kBold,
        19,
        ImVec2(x, below + px(17)),
        lit ? c.glass : c.glassDim,
        name,
        need - px(12),
        0.5f);
    fitText(
        draw, Face::kBody, 17, ImVec2(x, below + px(37)), c.glassDim, note, need - px(12), 0.5f);
  };

  if (!row.hold.outside.empty()) {
    const Box all = part(0, row.hold.tons);
    draw->AddRectFilled(all.lo, all.hi, IM_COL32(12, 18, 30, 215), px(3));
    stripes(draw, all, px(26), IM_COL32(150, 166, 188, 60), px(9));
    text(
        draw,
        Face::kHead,
        34,
        all.mid(),
        IM_COL32(226, 234, 244, 255),
        upper(row.hold.outside),
        0.5f,
        3.0f);
    tag(all, "Taken by " + row.hold.outside, "Room for nobody else", c.glassDim, true);
    return false;
  }
  std::size_t at = 0;
  for (const auto &cargo : row.hold.cargo) {
    const Box box = part(
        at,
        std::max<std::size_t>(
            1, std::min(cargo.tons, row.hold.tons - std::min(at, row.hold.tons))));
    at += cargo.tons;
    const ImU32 light = ownerLight(players, cargo.owner);
    draw->AddRectFilled(box.lo, box.hi, IM_COL32(4, 9, 18, 120), px(3));
    draw->AddRect(box.lo, box.hi, fade(light, 0.75f), px(3), 0, std::max(1.0f, px(1.6f)));
    if (cargo.module)
      bayPicture(draw, *cargo.module, box);
    const auto who = std::find_if(
        players.begin(), players.end(), [&](const auto &p) { return p.player == cargo.owner; });
    tag(box,
        cargo.module ? q::moduleName(game, *cargo.module) : "Freight",
        who != players.end() ? who->name : tonsText(cargo.tons),
        light,
        true);
  }
  // The room that is left, and in it, not yet real, the module that is chosen.
  bool pressed = false;
  const std::size_t free =
      std::min(row.flight.freeTons, row.hold.tons - std::min(at, row.hold.tons));
  const bool fits = wanted != nullptr && wanted->tons <= free;
  for (std::size_t i = 0; i < free; ++i) {
    if (fits && i < wanted->tons)
      continue;
    const Box box = part(at + i, 1);
    draw->AddRectFilled(box.lo, box.hi, IM_COL32(4, 9, 18, 90), px(3));
    const ImU32 line = wanted != nullptr && !fits ? c.badGlass : IM_COL32(190, 214, 238, 255);
    const ImVec2 b(box.hi.x, box.lo.y), d(box.lo.x, box.hi.y);
    for (const auto &[from, to] :
         {std::pair(box.lo, b), std::pair(b, box.hi), std::pair(box.hi, d), std::pair(d, box.lo)})
      dashes(draw, spaced({from, to}, px(4)), std::max(1.0f, px(1.6f)), fade(line, 0.70f));
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(box.mid().x, box.mid().y - px(9)),
        fade(line, 0.95f),
        "1 TON",
        0.5f,
        1.0f);
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(box.mid().x, box.mid().y + px(11)),
        fade(line, 0.95f),
        "FREE",
        0.5f,
        1.0f);
  }
  if (fits) {
    const Box box = part(at, wanted->tons);
    const float wave = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 3.2f);
    const auto state = hit("Load here##bay", box.lo, box.hi, ready);
    pressed = state.pressed;
    draw->AddRectFilled(
        box.lo, box.hi, fade(c.accent, state.hovered ? 0.30f : 0.10f + 0.08f * wave), px(3));
    draw->AddRect(box.lo, box.hi, fade(c.accent, 0.95f), px(3), 0, std::max(1.0f, px(2.2f)));
    bayPicture(draw, wanted->id, box, state.hovered ? 0.95f : 0.50f + 0.22f * wave);
    tag(box, wanted->name, ready ? "Press to load it" : "Not loaded yet", c.accent, true);
  }
  return pressed;
}

// The console at the left: all flights by the quarter they are for.
void shuttleFlights(
    UiState &ui,
    const Scene &scene,
    const Box &box,
    const std::vector<FlightRow> &rows,
    const std::vector<q::Standing> &players) {
  const auto &c = colours();
  const float top =
      scenePart(scene, box, "Flights (" + std::to_string(rows.size()) + ")", Icon::kShuttle);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in;
  if (rows.empty()) {
    fitText(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(2), top + px(24)),
        c.dim,
        "No flight is planned.",
        right - left);
    return;
  }
  beginRegion("##flightlist", {ImVec2(left, top), ImVec2(right, box.hi.y - px(10))});
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f),
              high = px(37);
  float y = origin.y;
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const auto &row = rows[i];
    if (i == 0 || rows[i - 1].flight.launchDate.quarter != row.flight.launchDate.quarter) {
      y += px(i == 0 ? 0 : 6);
      text(
          draw,
          Face::kBold,
          17,
          ImVec2(origin.x + px(2), y + px(13)),
          c.ink,
          upper(date(row.flight.launchDate)),
          0,
          1.0f);
      const unsigned ahead = row.hold.quartersToLaunch;
      text(
          draw,
          Face::kBody,
          17,
          ImVec2(origin.x + wide - px(4), y + px(13)),
          c.dim,
          ahead == 0       ? "left"
              : ahead == 1 ? "next quarter"
                           : "in " + std::to_string(ahead) + " quarters",
          1);
      y += px(27);
    }
    const Box tile{ImVec2(origin.x, y), ImVec2(origin.x + wide, y + high - px(3))};
    const bool chosen = ui.flight == i;
    const auto state = hit(row.label + "##flight" + std::to_string(i), tile.lo, tile.hi);
    if (state.pressed)
      ui.flight = i;
    piece(
        draw,
        chosen              ? Piece::kTileOn
            : state.hovered ? Piece::kTileHot
                            : Piece::kTile,
        tile.lo,
        tile.hi);
    const float mid = tile.mid().y;
    const bool taken = !row.hold.outside.empty(), full = row.flight.freeTons == 0;
    if (row.flight.ownCargo != 0) // something of one's own is on it
      draw->AddRectFilled(
          ImVec2(tile.lo.x + px(2), tile.lo.y + px(5)),
          ImVec2(tile.lo.x + px(5), tile.hi.y - px(5)),
          ownerLight(players, ui.player));
    icon(
        draw,
        row.hold.tons > 2 ? Icon::kLifter : Icon::kShuttle,
        ImVec2(tile.lo.x + px(23), mid),
        22,
        taken || full ? fade(c.glassDim, 0.6f)
            : chosen  ? c.glass
                      : c.glassDim);
    tonBoxes(draw, row.hold, players, tile.hi.x - px(10), mid);
    float end = tile.hi.x - px(10) - px(23) * static_cast<float>(row.hold.tons) - px(8);
    if (taken || full) {
      const std::string note = taken ? row.hold.outside : "Full";
      text(draw, Face::kBody, 17, ImVec2(end, mid), fade(c.glassDim, 0.85f), note, 1);
      end -= width(Face::kBody, 17, note) + px(8);
    }
    fitText(
        draw,
        Face::kBold,
        19,
        ImVec2(tile.lo.x + px(42), mid),
        chosen              ? c.glass
            : taken || full ? fade(c.glassDim, 0.8f)
                            : lerp(c.glassDim, c.glass, 0.6f),
        row.label,
        end - tile.lo.x - px(42));
    y += high;
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, y - origin.y));
  ImGui::EndChild();
}

// Under it: what has arrived and waits to be placed.
void shuttleStock(
    const game::Game &game,
    UiState &ui,
    const Scene &scene,
    const Box &box,
    const std::vector<q::ReadyStock> &stock) {
  const auto &c = colours();
  const float top = scenePart(scene, box, "Ready on shuttles", Icon::kStation);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in;
  // Twice the same rule: when nothing is there it is only a hint.
  const std::string rule = stock.empty()
      ? "What a shuttle brings must be placed in the quarter it arrives."
      : "Place these this quarter, or they are lost.";
  wrapped(
      draw,
      Face::kBody,
      18,
      ImVec2(left + px(2), top + px(10)),
      stock.empty() ? c.dim : c.warn,
      rule,
      right - left - px(4),
      px(22),
      0,
      2);
  if (stock.empty())
    return;
  beginRegion("##stocklist", {ImVec2(left, top + px(28)), ImVec2(right, box.hi.y - px(10))});
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f),
              high = px(52);
  float y = origin.y;
  for (const auto &item : stock) {
    const Box tile{ImVec2(origin.x, y), ImVec2(origin.x + wide, y + high - px(4))};
    const std::string name = q::moduleName(game, item.module);
    const auto state = hit(name + "##ready", tile.lo, tile.hi);
    if (state.pressed) { // to the station it will be placed on
      ui.module = item.module;
      ui.tab = Tab::Stations;
    }
    piece(draw, state.hovered ? Piece::kTileHot : Piece::kTile, tile.lo, tile.hi);
    modulePicture(
        draw,
        item.module,
        {ImVec2(tile.lo.x + px(8), tile.lo.y + px(5)),
         ImVec2(tile.lo.x + px(66), tile.hi.y - px(5))});
    const std::string count = "x" + std::to_string(item.count), go = "Place";
    const float mid = tile.mid().y, end = tile.hi.x - px(12);
    text(draw, Face::kBody, 18, ImVec2(end, mid), state.hovered ? c.glass : c.glassDim, go, 1);
    const float before = end - width(Face::kBody, 18, go) - px(14);
    text(draw, Face::kFigures, 22, ImVec2(before, mid), c.goodGlass, count, 1);
    fitText(
        draw,
        Face::kBold,
        19,
        ImVec2(tile.lo.x + px(78), mid),
        c.glass,
        name,
        before - width(Face::kFigures, 22, count) - px(10) - tile.lo.x - px(78));
    y += high;
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, y - origin.y));
  ImGui::EndChild();
}

// The console at the right: the modules that can be sent, and the key. True when it was pressed.
bool shuttleCargo(
    const Scene &scene,
    UiState &ui,
    const std::vector<q::ModuleInfo> &modules,
    const q::ModuleInfo *wanted,
    const FlightRow *row,
    eos::model::Megacredits cash,
    const std::string &refusal) {
  const auto &c = colours();
  const Box &box = scene.right;
  const float top = scenePart(scene, box, "Modules to send", Icon::kCommerce);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in, foot = px(180);
  beginRegion("##sendlist", {ImVec2(left, top), ImVec2(right, box.hi.y - foot)});
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float room = ImGui::GetWindowWidth() -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(6) : 0.0f),
              gap = px(6);
  const float tileW = (room - gap) * 0.5f, tileH = px(66);
  const std::size_t free = row != nullptr && row->flight.loadable ? row->flight.freeTons : 0;
  float y = origin.y;
  for (int g = 0; g <= static_cast<int>(q::ModuleGroup::kOther); ++g) {
    const auto group = static_cast<q::ModuleGroup>(g);
    int n = 0;
    for (const auto &info : modules) {
      if (info.group != group)
        continue;
      const ImVec2 lo(
          origin.x + static_cast<float>(n % 2) * (tileW + gap),
          y + static_cast<float>(n / 2) * (tileH + px(5))),
          hi(lo.x + tileW, lo.y + tileH);
      ++n;
      const auto state = hit(info.name + "##send", lo, hi);
      if (state.pressed)
        ui.loadModule = info.id;
      const bool chosen = wanted != nullptr && wanted->id == info.id,
                 fits = row == nullptr || info.tons <= free;
      piece(draw, chosen ? Piece::kTileOn : state.hovered ? Piece::kTileHot : Piece::kTile, lo, hi);
      draw->AddRectFilled(
          ImVec2(lo.x + px(2), lo.y + px(6)),
          ImVec2(lo.x + px(5), hi.y - px(6)),
          fade(groupColour(group), fits ? 1.0f : 0.5f));
      modulePicture(
          draw,
          info.id,
          {ImVec2(lo.x + px(9), lo.y + px(6)), ImVec2(lo.x + px(62), hi.y - px(6))},
          fits ? 1.0f : 0.45f);
      const float tx = lo.x + px(69), one = lo.y + px(22), two = lo.y + px(46);
      fitText(
          draw,
          Face::kBold,
          19,
          ImVec2(tx, one),
          fits ? c.glass : c.glassDim,
          info.name,
          hi.x - tx - px(6));
      text(
          draw,
          Face::kFigures,
          20,
          ImVec2(tx, two),
          info.price.ticks() > cash.ticks() ? c.badGlass
              : fits                        ? c.money
                                            : fade(c.money, 0.6f),
          money(info.price));
      // Its weight, in the boxes the flights have.
      for (std::size_t i = 0; i < info.tons; ++i) {
        const float x = hi.x - px(8) - px(13) * static_cast<float>(info.tons - i);
        draw->AddRectFilled(
            ImVec2(x, two - px(5)),
            ImVec2(x + px(10), two + px(5)),
            fits            ? c.accent
                : free == 0 ? fade(c.glassDim, 0.6f)
                            : fade(c.badGlass, 0.75f),
            px(1.5f));
      }
      if (state.hovered)
        ImGui::SetTooltip("%s: %s", info.name.c_str(), tonsText(info.tons).c_str());
    }
    if (n != 0)
      y += static_cast<float>((n + 1) / 2) * (tileH + px(5)) + px(5);
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(room, y - origin.y));
  ImGui::EndChild();

  draw = ImGui::GetWindowDrawList();
  const float low = box.hi.y - foot + px(10), keyTop = box.hi.y - px(14) - px(58), space = px(8),
              third = (right - left - 2 * space) / 3;
  const auto part = [&](int i) {
    return Box{
        ImVec2(left + static_cast<float>(i) * (third + space), low),
        ImVec2(left + static_cast<float>(i) * (third + space) + third, low + px(62))};
  };
  figure(
      draw,
      part(0),
      "TONS",
      wanted != nullptr ? std::to_string(wanted->tons) : "-",
      wanted == nullptr || row == nullptr || wanted->tons <= free ? c.glass : c.badGlass);
  figure(draw, part(1), "PRICE", wanted != nullptr ? money(wanted->price) : "-", c.money);
  const bool enough = wanted == nullptr || wanted->price.ticks() <= cash.ticks();
  figure(
      draw,
      part(2),
      "CASH AFTER",
      wanted != nullptr ? cashAfterText(cash, wanted->price) : money(cash),
      enough ? c.glass : c.badGlass);
  const std::string note = !refusal.empty() ? refusal
      : row != nullptr ? "Paid now, in orbit in " + date(row->flight.launchDate) + "."
                       : "";
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2((left + right) * 0.5f, low + px(79)),
      refusal.empty() || wanted == nullptr ? c.dim : c.bad,
      note,
      right - left,
      0.5f);
  return primary(
      "Load Module",
      ImVec2(left, keyTop),
      ImVec2(right, box.hi.y - px(14)),
      refusal.empty(),
      Icon::kShuttle);
}

void shuttleHead(
    const Scene &scene,
    const FlightRow *row,
    const std::vector<q::Standing> &players,
    std::size_t player) {
  sceneHead(scene);
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &box = scene.head;
  const bool plate = !scene.consoles;
  const ImU32 ink = plate ? c.ink : IM_COL32(240, 246, 252, 255),
              dim = plate ? c.dim : IM_COL32(176, 196, 214, 255);
  const float x = box.lo.x + px(18), right = box.hi.x - px(18);
  if (row == nullptr) {
    text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(26)), ink, "SHUTTLES");
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x, box.lo.y + px(55)),
        dim,
        "No flight is planned.",
        right - x);
    return;
  }
  const float each = px(104), gap = px(8), top = box.lo.y + px(16);
  figure(
      draw,
      {ImVec2(right - each, top), ImVec2(right, top + px(62))},
      "FREE",
      tonsText(row->flight.freeTons),
      row->flight.freeTons != 0 ? c.goodGlass : c.glassDim);
  figure(
      draw,
      {ImVec2(right - 2 * each - gap, top), ImVec2(right - each - gap, top + px(62))},
      "YOURS",
      tonsText(row->flight.ownCargo),
      row->flight.ownCargo != 0 ? ownerLight(players, player) : c.glassDim);
  const float room = right - 2 * each - gap - px(20) - x;
  fitText(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(26)), ink, upper(row->label), room);
  const unsigned ahead = row->hold.quartersToLaunch;
  const std::string when = "In orbit " +
      (ahead <= 1 ? std::string("next quarter") : "in " + std::to_string(ahead) + " quarters") +
      ", in " + date(row->flight.launchDate) + ".";
  const std::string kind =
      (row->hold.tons > 2 ? "Heavy lifter for " : "Orbiter for ") + tonsText(row->hold.tons);
  const std::string what = !row->hold.outside.empty() ? ", all taken by " + row->hold.outside + "."
      : row->hold.cargo.empty()                       ? ", still empty."
                                                      : ". This is what it brings.";
  fitText(draw, Face::kBody, 18, ImVec2(x, box.lo.y + px(55)), dim, when, room);
  fitText(draw, Face::kBody, 18, ImVec2(x, box.lo.y + px(79)), dim, kind + what, room);
}

} // namespace

void drawShuttles(const game::Game &game, UiState &ui, Intents &out) {
  if (!shuttlesTabShown(game))
    return;

  // The first look of the quarter makes flights (activities.md R7), unless all players move at
  // the same time: then they are there since the quarter began. The command is applied
  // after the frame, so this frame still shows the list without them. A tab under a modal
  // has not been looked at yet.
  if (ui.modal == Modal::None && game.isPlayerTurn(ui.player) &&
      !q::shuttlesOpened(game, ui.player))
    add(out, openShuttles(ui.player));

  const auto players = q::standings(game);
  std::vector<FlightRow> rows;
  for (auto &flight : q::flights(game, ui.player)) {
    const std::string label = flight.vehicleName + " " + std::to_string(flight.flight);
    const auto index = flight.index;
    rows.push_back({std::move(flight), q::hold(game, index, ui.player), label});
  }
  if (ui.flight >= rows.size())
    ui.flight = 0;
  const FlightRow *row = rows.empty() ? nullptr : &rows[ui.flight];
  std::vector<q::ModuleInfo> modules;
  for (auto &info : q::catalogue(game, ui.player)) {
    if (info.available)
      modules.push_back(std::move(info));
  }
  if (ui.loadModule && !findModule(modules, *ui.loadModule))
    ui.loadModule.reset();
  const auto *wanted = ui.loadModule ? findModule(modules, *ui.loadModule) : nullptr;
  const auto bar = q::topBar(game, ui.player);

  // Why the chosen module cannot go with the chosen flight, or nothing.
  std::string refusal;
  if (row == nullptr)
    refusal = "No flight is planned.";
  else if (wanted == nullptr)
    refusal = "Choose a module to load.";
  else if (bar.phase != game::Phase::kPlayerTurn || !row->flight.loadable)
    refusal = "This flight takes no more cargo.";
  else if (!row->hold.outside.empty())
    refusal = row->hold.outside + " has taken the whole flight.";
  else if (row->flight.freeTons == 0)
    refusal = "This flight is full.";
  else if (wanted->tons > row->flight.freeTons)
    refusal = "It needs " + tonsText(wanted->tons) + ", and " + tonsText(row->flight.freeTons) +
        (row->flight.freeTons == 1 ? " is free." : " are free.");
  else if (wanted->price.ticks() > bar.cash.ticks())
    refusal = "Not enough cash.";

  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  const Scene page =
      beginScene("##shuttles", Place::kLowEarth, narrow ? 404 : 440, narrow ? 460 : 500, 118);
  bool load = row != nullptr && flightView(game, page, *row, players, wanted, refusal.empty());
  sceneSides(page);
  shuttleHead(page, row, players, ui.player);

  // The flights take what the arrived modules leave.
  const auto stock = q::readyStock(game, ui.player);
  const float stockHigh = stock.empty() ? px(108)
                                        : px(48 + 28 + 14) +
          px(52) * static_cast<float>(std::min<std::size_t>(stock.size(), narrow ? 3 : 4));
  Box list = page.left;
  list.hi.y -= stockHigh + page.gap;
  shuttleFlights(ui, page, list, rows, players);
  shuttleStock(game, ui, page, {ImVec2(page.left.lo.x, list.hi.y + page.gap), page.left.hi}, stock);
  load = shuttleCargo(page, ui, modules, wanted, row, bar.cash, refusal) || load;
  endScene();
  if (load && refusal.empty() && ui.loadModule)
    add(out, loadShuttle(ui.player, row->flight.index, *ui.loadModule));
}

} // namespace eos::frontend
