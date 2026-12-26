#include "StationCargo.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "../../game/queries/Stations.hpp"
#include "../../game/queries/Texts.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../art/StationArt.hpp"
#include "../imgui/Widgets.hpp"
#include "Exhibit.hpp"
#include "Missions.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// How `need` containers are stacked in a room of that size, as large as they go.
struct Stack {
  int across{1};
  float wide{}, high{}; // of one
  float all{}; // how high the stack is
};
Stack stackOf(float wide, float high, int need) {
  constexpr float kShape = 1.45f; // of a container, wide to high
  Stack stack;
  for (int rows = 1; rows <= 10 && rows <= need; ++rows) {
    const int columns = (need + rows - 1) / rows;
    const float size = std::min(
        {wide / static_cast<float>(columns), high / static_cast<float>(rows) * kShape, px(66)});
    if (size > stack.wide * 1.02f)
      stack = {columns, size, size / kShape, size / kShape * static_cast<float>(rows)};
  }
  return stack;
}

// A container for each delivery, `have` of them full, stacked from the floor of the box.
void containers(ImDrawList *draw, const Box &box, int have, int need, ImU32 light) {
  if (need <= 0)
    return;
  const auto [across, wide, high, all] = stackOf(box.w(), box.h(), need);
  const float gap = std::max(1.0f, std::round(wide * 0.09f));
  for (int i = 0; i < need; ++i) {
    const ImVec2 lo(
        std::round(box.lo.x + static_cast<float>(i % across) * wide),
        std::round(box.hi.y - static_cast<float>(i / across + 1) * high));
    const ImVec2 hi(
        std::round(box.lo.x + static_cast<float>(i % across + 1) * wide) - gap,
        std::round(box.hi.y - static_cast<float>(i / across) * high) - gap);
    if (i >= have) {
      draw->AddRectFilled(lo, hi, fade(IM_COL32(150, 180, 210, 255), 0.07f));
      draw->AddRect(lo, hi, fade(IM_COL32(150, 180, 210, 255), 0.26f));
      continue;
    }
    draw->AddRectFilled(lo, hi, lerp(light, IM_COL32(8, 14, 24, 255), 0.18f));
    draw->AddRectFilled(
        lo, ImVec2(hi.x, lo.y + std::max(1.0f, px(2))), lerp(light, IM_COL32_WHITE, 0.45f));
    if (hi.x - lo.x > px(16)) { // the ribs of its side
      const int ribs = static_cast<int>((hi.x - lo.x) / px(7));
      for (int k = 1; k < ribs; ++k) {
        const float x =
            std::round(lo.x + (hi.x - lo.x) * static_cast<float>(k) / static_cast<float>(ribs));
        draw->AddRectFilled(
            ImVec2(x, lo.y + px(4)),
            ImVec2(x + std::max(1.0f, px(1.4f)), hi.y - px(2)),
            IM_COL32(6, 12, 20, 96));
      }
    }
  }
}

constexpr float kDeliverKey = 62; // the key of a large card with the air above it

// One sort of cargo: how much of it is here, what the next costs, and the key that delivers it.
void cargoCard(
    const game::Game &game,
    const UiState &ui,
    Intents &out,
    const q::DeliverableModule &sort,
    const q::CargoLine &line,
    const q::ModuleInfo &module,
    const Box &box,
    bool large) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool shuttles = game.ruleFlags().shuttles, stock = shuttles || sort.readyStock > 0,
             full = line.delivered >= line.needed;
  const auto check = game.checkDeliver({ui.player, ui.station, sort.module, stock});
  const std::string &name = module.name;
  piece(draw, Piece::kCard, box.lo, box.hi);
  const float in = px(12), right = box.hi.x - in - px(2);
  const Box bay{
      ImVec2(box.lo.x + in, box.lo.y + in),
      ImVec2(
          box.lo.x + in + px(large ? 158 : 106), large ? box.lo.y + in + px(118) : box.hi.y - in)};
  piece(draw, Piece::kInset, bay.lo, bay.hi);
  cargo(
      draw,
      sort.module,
      ImVec2(bay.lo.x + px(8), bay.lo.y + px(8)),
      ImVec2(bay.hi.x - px(8), bay.hi.y - px(8)),
      px(96));
  const float x = bay.hi.x + px(15);
  const ImU32 light = full ? c.goodGlass : c.accent;
  const std::string count = std::to_string(line.delivered) + "/" + std::to_string(line.needed);
  // What one costs, or that some wait at the shuttles.
  const std::string price = sort.readyStock > 0 ? std::to_string(sort.readyStock) + " ready"
      : shuttles                                ? std::string("None ready")
                                                : money(sort.price) + " MCr";
  const ImU32 tint = sort.readyStock > 0 ? c.goodGlass : shuttles ? c.glassDim : c.money;
  const std::string reason = full || check.allowed ? std::string()
      : module.need && !module.available           ? "Needs " + needText(*module.need)
      : shuttles && sort.readyStock == 0           ? "It comes by shuttle"
                                                   : check.reason;
  const std::string label = "Deliver##deliver" + std::to_string(sort.module);
  bool pressed = false;
  if (large) {
    fitText(draw, Face::kHead, 23, ImVec2(x, bay.lo.y + px(16)), c.glass, name, right - x);
    text(draw, Face::kFigures, 30, ImVec2(x, bay.lo.y + px(54)), light, count);
    text(
        draw,
        Face::kBody,
        19,
        ImVec2(x + width(Face::kFigures, 30, count) + px(10), bay.lo.y + px(56)),
        c.glassDim,
        "delivered");
    fitText(
        draw,
        Face::kBold,
        20,
        ImVec2(x, bay.lo.y + px(90)),
        tint,
        full ? "All of it is here." : price,
        right - x);
    const float key = full ? 0.0f : px(kDeliverKey), note = reason.empty() ? 0.0f : px(28);
    containers(
        draw,
        {ImVec2(bay.lo.x, bay.hi.y + px(16)), ImVec2(right, box.hi.y - in - key - note - px(4))},
        line.delivered,
        line.needed,
        light);
    if (!reason.empty()) {
      icon(draw, Icon::kAlert, ImVec2(bay.lo.x + px(9), box.hi.y - in - key - px(12)), 19, c.money);
      fitText(
          draw,
          Face::kBody,
          18,
          ImVec2(bay.lo.x + px(27), box.hi.y - in - key - px(12)),
          c.money,
          reason,
          right - bay.lo.x - px(27));
    }
    if (!full)
      pressed = button(
          label,
          ImVec2(bay.lo.x, box.hi.y - in - px(52)),
          ImVec2(right, box.hi.y - in),
          check.allowed,
          Icon::kLifter,
          21);
  } else {
    const float number = width(Face::kFigures, 23, count);
    fitText(
        draw,
        Face::kHead,
        20,
        ImVec2(x, box.lo.y + px(24)),
        c.glass,
        name,
        right - x - number - px(10));
    text(draw, Face::kFigures, 23, ImVec2(right, box.lo.y + px(24)), light, count, 1);
    const float key = px(38), top = box.hi.y - in - key;
    containers(
        draw,
        {ImVec2(x, box.lo.y + px(41)), ImVec2(right, top - px(8))},
        line.delivered,
        line.needed,
        light);
    const float mid = top + key * 0.5f, wide = px(118);
    if (full) {
      icon(draw, Icon::kCheck, ImVec2(x + px(9), mid), 19, c.goodGlass);
      text(draw, Face::kBody, 19, ImVec2(x + px(26), mid), c.goodGlass, "All of it is here.");
    } else {
      fitText(
          draw,
          Face::kBold,
          19,
          ImVec2(x, reason.empty() ? mid : mid - px(10)),
          tint,
          price,
          right - wide - px(10) - x);
      if (!reason.empty())
        fitText(
            draw,
            Face::kBody,
            17,
            ImVec2(x, mid + px(11)),
            c.glassDim,
            reason,
            right - wide - px(10) - x);
      pressed = button(
          label,
          ImVec2(right - wide, top),
          ImVec2(right, top + key),
          check.allowed,
          Icon::kNone,
          19);
    }
  }
  if (!full && !check.allowed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
    const std::string more = module.need && !module.available ? reason + ". You have " +
            levelText(module.need->levelLetter, module.need->levelProgress) + "."
        : shuttles && sort.readyStock == 0
        ? "Load it on the Shuttles page this quarter; it arrives next quarter."
        : check.reason;
    ImGui::SetTooltip("%s", more.c_str());
  }
  imgui::record(name + " " + count + "##cargo", box.lo, box.hi, false);
  if (pressed)
    add(out, Intent{deliver(ui.player, ui.station, sort.module, stock)});
}

// What there is to say of the ore of the planet.
std::string oreText(const game::Game &game, std::size_t station, const q::OreChain &chain) {
  if (!chain.colony)
    return "No Space Colony is being built here: the ore is lost.";
  const auto &colony = *chain.colony;
  const std::string needed = std::to_string(colony.needed);
  std::string held;
  for (const auto code : chain.bottleneck)
    held += (held.empty() ? "" : " and ") + q::stationClassName(code);
  const bool own = game.state().stations[station].station_class == kColonyClass;
  if (own && !game.state().stations[station].complete &&
      game.state().stations[station].id != colony.station)
    return "Another Space Colony here gets all the ore until it is complete.";
  if (colony.ore >= colony.needed)
    return "The colony has its " + needed + " units of ore.";
  if (chain.perQuarter == 0)
    return held.empty() ? "The colony gets no ore yet: it takes all four kinds of station."
                        : "The colony gets no ore until a " + held + " is complete.";
  std::string said = "The colony gets " + std::to_string(chain.perQuarter) +
      (chain.perQuarter == 1 ? " unit" : " units") + " a quarter";
  if (colony.quartersLeft)
    said += ": " + std::to_string(*colony.quartersLeft) +
        (*colony.quartersLeft == 1 ? " more quarter to " : " more quarters to ") + needed;
  return said + "." + (held.empty() ? "" : " It is held up by: " + held + ".");
}

// The ore goes from the mines by catchers and two plants to the colony.
void orePart(
    const game::Game &game,
    const UiState &ui,
    const q::ClassInfo &info,
    const Scene &scene,
    const Box &box) {
  const auto &c = colours();
  const auto chain = q::oreChain(game, ui.player, info.location.planet);
  const float top = scenePart(scene, box, "Ore supply", Icon::kMaterials);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(16), left = box.lo.x + in, right = box.hi.x - in, gap = px(15),
              high = px(110);
  const float wide = (right - left - 4 * gap) / 5;
  constexpr const char *kShort[] = {"Mines", "Catchers", "Materials", "Fabrication", "Colony"};
  for (std::size_t i = 0; i < 5; ++i) {
    const bool last = i == 4;
    const std::uint8_t code = last ? kColonyClass : chain.stages[i].classCode;
    const Box one{
        ImVec2(std::round(left + static_cast<float>(i) * (wide + gap)), top),
        ImVec2(std::round(left + static_cast<float>(i) * (wide + gap) + wide), top + high)};
    const bool there = last ? chain.colony.has_value() : chain.stages[i].stations != 0;
    const bool slow = !last &&
        std::find(chain.bottleneck.begin(), chain.bottleneck.end(), code) != chain.bottleneck.end();
    piece(draw, Piece::kInset, one.lo, one.hi);
    const Box shot{
        ImVec2(one.lo.x + px(4), one.lo.y + px(4)), ImVec2(one.hi.x - px(4), one.lo.y + px(62))};
    draw->AddRectFilledMultiColor(
        shot.lo,
        shot.hi,
        IM_COL32(7, 12, 27, 255),
        IM_COL32(7, 12, 27, 255),
        IM_COL32(18, 34, 62, 255),
        IM_COL32(18, 34, 62, 255));
    draw->PushClipRect(shot.lo, shot.hi, true);
    typePicture(
        draw,
        code,
        {ImVec2(shot.lo.x + px(2), shot.lo.y + px(2)),
         ImVec2(shot.hi.x - px(2), shot.hi.y - px(2))});
    if (!there)
      draw->AddRectFilled(shot.lo, shot.hi, IM_COL32(4, 9, 18, 176));
    draw->PopClipRect();
    const ImU32 light = slow ? c.money : there ? c.goodGlass : c.glassDim;
    const std::string count = !last ? std::to_string(chain.stages[i].stations)
        : chain.colony
        ? std::to_string(chain.colony->ore) + "/" + std::to_string(chain.colony->needed)
        : "None";
    fitText(
        draw,
        Face::kBody,
        17,
        ImVec2(one.mid().x, one.lo.y + px(75)),
        c.glassDim,
        kShort[i],
        one.w() - px(6),
        0.5f);
    fitText(
        draw,
        Face::kFigures,
        20,
        ImVec2(one.mid().x, one.lo.y + px(96)),
        light,
        count,
        one.w() - px(8),
        0.5f);
    if (slow || info.classCode == code)
      draw->AddRect(
          one.lo, one.hi, slow ? c.money : fade(c.accent, 0.9f), px(4), 0, std::max(1.0f, px(2)));
    if (i != 0)
      icon(
          draw,
          Icon::kArrow,
          ImVec2(one.lo.x - gap * 0.5f, one.lo.y + px(33)),
          13,
          chain.perQuarter != 0 ? c.goodGlass : fade(c.dim, 0.8f),
          1);
    if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(one.lo, one.hi)) {
      std::string about = q::stationClassName(code);
      if (!last)
        about += ": " + std::to_string(chain.stages[i].stations) + " complete, " +
            std::to_string(chain.stages[i].perQuarter) +
            (chain.stages[i].perQuarter == 1 ? " unit" : " units") + " a quarter";
      ImGui::SetTooltip("%s", about.c_str());
    }
  }
  const std::string said = oreText(game, ui.station, chain);
  const float y = top + high + px(19);
  wrapped(draw, Face::kBody, 18, ImVec2(left, y), c.ink, said, right - left, px(23), 0, 3);
}

// What the station is, and whether that can still be changed.
void purposePart(
    const game::Game &game,
    UiState &ui,
    const q::ClassInfo &info,
    bool open,
    const Scene &scene,
    const Box &box) {
  const auto &c = colours();
  const float top = scenePart(scene, box, info.className, Icon::kStation);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(18), left = box.lo.x + in, room = box.hi.x - in - left, step = px(25);
  const auto entry = q::classLibraryEntry(info.classCode);
  const auto library = entry ? q::libraryText("class", *entry) : std::vector<std::string_view>{};
  float y = top + px(12);
  if (!library.empty())
    y += static_cast<float>(wrapped(
             draw,
             Face::kBody,
             20,
             ImVec2(left, y),
             c.ink,
             std::string(library[0]) + ".",
             room,
             step,
             0,
             3)) *
            step +
        px(6);
  const auto line = [&](Icon sign, ImU32 light, const std::string &words) {
    if (y + px(12) > box.hi.y - px(10))
      return;
    icon(draw, sign, ImVec2(left + px(9), y), 19, light);
    fitText(draw, Face::kBody, 19, ImVec2(left + px(28), y), light, words, room - px(28));
    y += px(29);
  };
  if (info.cargoliner && info.cargoliner->state == q::LinerState::kInFlight &&
      info.cargoliner->arrival)
    line(
        Icon::kClock,
        c.ink,
        "In flight, arrives " +
            date(q::dateOf(static_cast<std::uint8_t>(
                q::topBar(game, ui.player).quarter + *info.cargoliner->arrival))));
  if (info.complete)
    line(Icon::kCheck, c.good, info.className + " is complete.");
  if (info.ore && info.complete && info.classCode != kColonyClass)
    line(
        Icon::kMaterials,
        c.ink,
        "Last quarter it passed on " + std::to_string(*info.ore) +
            (*info.ore == 1 ? " unit." : " units."));
  if (!info.complete)
    line(
        open ? Icon::kPencil : Icon::kLock,
        c.dim,
        open ? "Until the first delivery type and place can change."
             : "The type and the place are fixed.");
}

} // namespace

void drawCargoSide(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const q::ClassInfo &info,
    const std::vector<q::ModuleInfo> &modules,
    const Scene &scene) {
  const Box &side = scene.right;
  const bool chained = info.ore.has_value() || info.classCode == kMineClass;
  const std::size_t sorts = info.deliverable.size();
  const float in = px(14), gap = px(8), head = px(48), foot = px(14);
  const float ore = chained ? head + px(110 + 8 + 3 * 23 + 10) : 0.0f, about = head + px(118);
  const float parts = static_cast<float>(1 + (chained ? 1 : 0)) * scene.gap;
  float least =
      head + foot + static_cast<float>(sorts) * px(112) + static_cast<float>(sorts - 1) * gap;
  float most = least + static_cast<float>(sorts) * px(14);
  if (sorts == 1) { // a card as high as its stack makes it
    const auto line = std::find_if(info.cargo.begin(), info.cargo.end(), [&](const auto &one) {
      return one.module == info.deliverable.front().module;
    });
    const int need = line != info.cargo.end() ? line->needed : 1;
    const bool full = line != info.cargo.end() && line->delivered >= line->needed;
    const float rest = head + foot + px(12 + 118 + 16 + 4 + 12 + (full ? 0 : kDeliverKey + 28)),
                wide = side.w() - 2 * (in + px(13));
    most = rest + stackOf(wide, px(190), need).all;
    least = rest + stackOf(wide, px(100), need).all;
  }
  // The cargo has what the rest leaves; when that is too little, what it is for is not told.
  float room = side.h() - ore - about - parts;
  const bool told = room >= least;
  if (!told)
    room += about + scene.gap;
  const float high = std::min(room, most);
  const Box hold{side.lo, ImVec2(side.hi.x, side.lo.y + high)};
  const float top = scenePart(scene, hold, "Cargo", Icon::kCommerce);
  const float card = (hold.hi.y - foot - top - static_cast<float>(sorts - 1) * gap) /
      static_cast<float>(std::max<std::size_t>(sorts, 1));
  for (std::size_t i = 0; i < sorts; ++i) {
    const auto &sort = info.deliverable[i];
    const auto line = std::find_if(info.cargo.begin(), info.cargo.end(), [&](const auto &one) {
      return one.module == sort.module;
    });
    if (line == info.cargo.end() || sort.module >= modules.size())
      continue;
    const float y = top + static_cast<float>(i) * (card + gap);
    cargoCard(
        game,
        ui,
        out,
        sort,
        *line,
        modules[sort.module],
        {ImVec2(side.lo.x + in, y), ImVec2(side.hi.x - in, y + card)},
        sorts == 1);
  }
  float y = hold.hi.y + scene.gap;
  if (chained) {
    orePart(
        game,
        ui,
        info,
        scene,
        {ImVec2(side.lo.x, y), ImVec2(side.hi.x, told ? y + ore : side.hi.y)});
    y += ore + scene.gap;
  }
  if (told)
    purposePart(game, ui, info, typeOpen(info), scene, {ImVec2(side.lo.x, y), side.hi});
}

void drawCargoPicture(ImDrawList *draw, const q::ClassInfo &info, const Box &scene) {
  const auto &build = *info.build;
  const int total = build.needed + build.oreNeeded;
  const int have = std::min<int>(build.delivered, build.needed) +
      std::min<int>(info.ore ? *info.ore : 0, build.oreNeeded);
  const float inset = px(26);
  const float side = std::min(
      {scene.w() - 2 * inset, scene.h() - 2 * inset, 768.0f * std::max(1.0f, windowScale())});
  if (onGround(info.classCode))
    surveyPicture(
        draw,
        info.classCode,
        stationArtStage(have, total, info.complete),
        {ImVec2(scene.lo.x + inset, scene.lo.y + inset),
         ImVec2(scene.hi.x - inset, scene.hi.y - inset)});
  else if (hasStationPicture(info.classCode))
    drawStationPicture(
        draw,
        info.classCode,
        stationArtStage(have, total, info.complete),
        ImVec2(
            std::round((scene.lo.x + scene.hi.x - side) * 0.5f),
            std::round((scene.lo.y + scene.hi.y - side) * 0.5f)),
        side);
}

bool typeOpen(const q::ClassInfo &info) {
  return std::any_of(info.classChoices.begin(), info.classChoices.end(), [&](const auto &choice) {
    return choice.allowed && choice.code != info.classCode && choice.code != kCargolinerClass &&
        choice.code < game::constants::kModularClassFlag;
  });
}

} // namespace eos::frontend
