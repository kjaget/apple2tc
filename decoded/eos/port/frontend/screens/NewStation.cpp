// The New Station dialog, which also gives an empty station another type or place. At the left are
// the types with their pictures, in the view the chosen one at the chosen place with what it is
// built from, under it the worlds with their places and what the licence takes.
#include "StationDialogs.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../game/queries/Modules.hpp"
#include "../../game/queries/NewStation.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/Texts.hpp"
#include "../Format.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Stage.hpp"
#include "Exhibit.hpp"
#include "Missions.hpp"
#include "PlaceChoice.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

void chooseType(UiState &ui, const q::StationType &type) { // it brings its usual place
  ui.newStationClass = type.code;
  ui.newStationPlanet = type.planet;
  ui.newStationBody = type.body;
}

void typeCard(UiState &ui, const q::StationType &type, const Box &box) {
  const auto &c = colours();
  const bool on = ui.newStationClass == type.code, wide = box.w() > box.h() * 1.3f;
  const auto state =
      hit(type.code == 0 ? type.name + "##stationtype"
                         : type.name + "##type" + std::to_string(type.code),
          box.lo,
          box.hi,
          type.allowed);
  if (state.pressed && !on)
    chooseType(ui, type);
  if (!type.allowed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    ImGui::SetTooltip("%s", type.reason.c_str());
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, on ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  const float in = px(8), names = px(48);
  const Box shot{
      ImVec2(box.lo.x + in, box.lo.y + in),
      ImVec2(
          wide ? box.lo.x + box.h() - in : box.hi.x - in,
          wide ? box.hi.y - in : box.hi.y - names - in)};
  // Every picture has the same dark sky behind it.
  draw->AddRectFilledMultiColor(
      shot.lo,
      shot.hi,
      IM_COL32(7, 12, 27, 255),
      IM_COL32(7, 12, 27, 255),
      IM_COL32(18, 34, 62, 255),
      IM_COL32(18, 34, 62, 255));
  draw->PushClipRect(shot.lo, shot.hi, true);
  const float air = px(3);
  typePicture(
      draw,
      type.code,
      {ImVec2(shot.lo.x + air, shot.lo.y + air), ImVec2(shot.hi.x - air, shot.hi.y - air)});
  if (!on)
    draw->AddRectFilled(
        shot.lo, shot.hi, IM_COL32(4, 9, 20, type.allowed ? (state.hovered ? 20 : 62) : 150));
  draw->PopClipRect();
  const ImU32 ink = on ? c.accent : type.allowed ? c.glass : fade(c.glassDim, 0.6f);
  if (wide) {
    const float x = shot.hi.x + px(16), room = box.hi.x - in - x;
    fitText(draw, Face::kHead, 23, ImVec2(x, box.lo.y + px(38)), ink, type.name, room);
    wrapped(
        draw,
        Face::kBody,
        18,
        ImVec2(x, box.lo.y + px(68)),
        c.glassDim,
        "Modules on a grid of 12 x 12",
        room,
        px(22),
        0,
        4);
    return;
  }
  const float mid = shot.hi.y + (box.hi.y - px(4) - shot.hi.y) * 0.5f, x = box.mid().x;
  const bool one = wrapped(nullptr, Face::kHead, 18, ImVec2(), 0, type.name, shot.w(), 0) == 1;
  wrapped(
      draw,
      Face::kHead,
      18,
      ImVec2(x, one ? mid : mid - px(10)),
      ink,
      type.name,
      shot.w(),
      px(21),
      0.5f,
      2);
}

void stationPreview(
    ImDrawList *draw,
    const Box &view,
    const UiState &ui,
    const q::StationType &type,
    const std::vector<q::ModuleInfo> &modules) {
  const auto &c = colours();
  const Box shown = pane(view);
  draw->PushClipRect(shown.lo, shown.hi, true);
  drawPlace(draw, placeOf(ui.newStationPlanet, ui.newStationBody), shown.lo, shown.hi, 0.64f);
  // The words are at the left, on a shadow; the station has the rest.
  const float edge = px(look() == Look::kFlightDeck ? 28 : 24), left = view.lo.x + edge,
              half = view.w() * 0.56f;
  draw->AddRectFilledMultiColor(
      shown.lo,
      ImVec2(view.lo.x + view.w() * 0.62f, shown.hi.y),
      IM_COL32(3, 8, 18, 214),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 214));
  const Box stage{
      ImVec2(view.lo.x + half + px(14), view.lo.y + edge),
      ImVec2(view.hi.x - edge, view.hi.y - edge)};
  if (onGround(type.code))
    surveyPicture(draw, type.code, 4, stage);
  else
    typePicture(draw, type.code, stage);
  screenLines(draw, shown);
  draw->PopClipRect();

  const float room = half - edge;
  const auto entry = q::classLibraryEntry(type.code);
  const auto library = entry ? q::libraryText("class", *entry) : std::vector<std::string_view>{};
  float y = view.lo.y + edge + px(10);
  viewText(
      draw,
      Face::kBold,
      18,
      ImVec2(left, y),
      c.accent,
      type.code == 0 ? "MODULAR STATION" : "ADVANCED STATION",
      0,
      2.0f);
  y += px(35);
  viewText(draw, Face::kHead, 38, ImVec2(left, y), IM_COL32_WHITE, type.name);
  y += px(36);
  const std::string about = type.code != 0 && !library.empty()
      ? std::string(library[0]) + "."
      : "You place its modules one by one. With enough of one kind at work it becomes a station of that kind.";
  wrapped(draw, Face::kBody, 20, ImVec2(left, y), c.glass, about, room, px(26), 0, 3);

  // What it takes, or what it can become.
  const float foot = view.hi.y - edge, gap = px(8);
  if (type.code == 0) {
    struct Kind {
      std::uint8_t code;
      std::pair<std::string, std::string> words;
      float wide;
    };
    Kind kinds[] = {{0x21, {}, 0}, {0x22, {}, 0}, {0x24, {}, 0}, {0x28, {}, 0}, {0x30, {}, 0}};
    float free = room - 4 * gap;
    for (auto &kind : kinds) { // a word a line, and each tile as wide as its words
      const std::string name = q::stationClassName(kind.code);
      const auto at = std::min(name.find(' '), name.size());
      kind.words = {name.substr(0, at), name.substr(std::min(at + 1, name.size()))};
      kind.wide = std::max(
          width(Face::kBody, 17, kind.words.first), width(Face::kBody, 17, kind.words.second));
      free -= kind.wide;
    }
    const float high = px(96);
    viewText(
        draw,
        Face::kBold,
        17,
        ImVec2(left, foot - high - px(18)),
        c.glassDim,
        "IT CAN BECOME",
        0,
        1.0f);
    float x = left;
    for (const auto &kind : kinds) {
      const Box one{ImVec2(x, foot - high), ImVec2(x + kind.wide + std::max(0.0f, free / 5), foot)};
      x = one.hi.x + gap;
      glass(draw, one, 0.85f);
      icon(
          draw,
          typeIcon(kind.code),
          ImVec2(one.mid().x, one.lo.y + px(27)),
          32,
          typeLight(kind.code));
      const float mid = one.mid().x, wide = one.w() - px(4);
      fitText(
          draw,
          Face::kBody,
          17,
          ImVec2(mid, one.lo.y + px(kind.words.second.empty() ? 69 : 59)),
          c.glass,
          kind.words.first,
          wide,
          0.5f);
      fitText(
          draw,
          Face::kBody,
          17,
          ImVec2(mid, one.lo.y + px(79)),
          c.glass,
          kind.words.second,
          wide,
          0.5f);
      if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(one.lo, one.hi)) {
        const auto line = q::classLibraryEntry(kind.code);
        const auto words = line ? q::libraryText("class", *line) : std::vector<std::string_view>{};
        if (words.size() >= 2)
          ImGui::SetTooltip(
              "%s", (std::string(words[0]) + "\nIt takes " + std::string(words[1])).c_str());
      }
    }
    return;
  }
  // Whether the player can build its cargo: the first technology that is missing.
  const q::TechnologyNeed *missing = nullptr;
  bool needs = false;
  for (const auto &part : type.parts) {
    if (part.module >= modules.size() || !modules[part.module].need)
      continue;
    needs = true;
    if (missing == nullptr && !modules[part.module].available)
      missing = &*modules[part.module].need;
  }
  const float line = foot - px(8);
  if (missing != nullptr) {
    icon(draw, Icon::kLock, ImVec2(left + px(9), line), 19, c.money);
    fitText(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(28), line),
        c.money,
        "Its cargo needs " + needText(*missing) + ". You have " +
            levelText(missing->levelLetter, missing->levelProgress) + ".",
        room - px(28));
  } else if (needs) {
    icon(draw, Icon::kCheck, ImVec2(left + px(9), line), 19, c.goodGlass);
    fitText(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(28), line),
        c.goodGlass,
        "You have the technology for its cargo.",
        room - px(28));
  }
  const float high = px(98), low = line - px(24);
  const std::size_t tiles = type.parts.size() + (type.ore != 0 ? 1U : 0U);
  const float wide = std::min(
      px(164),
      (room - gap * static_cast<float>(tiles - 1)) /
          static_cast<float>(std::max<std::size_t>(tiles, 1)));
  viewText(
      draw,
      Face::kBold,
      17,
      ImVec2(left, low - high - px(18)),
      c.glassDim,
      "BUILT FROM CARGO",
      0,
      1.0f);
  float x = left;
  for (const auto &part : type.parts) {
    const std::string name =
        part.module < modules.size() ? modules[part.module].name : std::string();
    const Box one{ImVec2(x, low - high), ImVec2(x + wide, low)};
    glass(draw, one, 0.85f);
    partTile(draw, one, std::to_string(part.count), name, part.module);
    x += wide + gap;
  }
  if (type.ore != 0) {
    const Box one{ImVec2(x, low - high), ImVec2(x + wide, low)};
    glass(draw, one, 0.85f);
    partTile(draw, one, std::to_string(type.ore), "Processed ore", std::nullopt);
  }
}

// What can be had: a new station of the type, or for one that stands empty another type and place.
q::NewStationOffer
stationOffer(const game::Game &game, const UiState &ui, const std::optional<q::ClassInfo> &now) {
  auto offer = q::newStationOffer(game, ui.player, ui.newStationClass);
  for (auto &type : offer.types) {
    if (!now)
      break;
    const auto choice =
        std::find_if(now->classChoices.begin(), now->classChoices.end(), [&](const auto &one) {
          return one.code == type.code;
        });
    if (choice != now->classChoices.end()) {
      type.allowed = choice->allowed;
      type.reason = choice->reason;
    }
  }
  return offer;
}

} // namespace

void drawNewStationModal(const game::Game &game, UiState &ui, Intents &out) {
  const bool changes = ui.modal == Modal::ChangeStation;
  Box body;
  if (!beginDialog(
          "##newstation",
          changes ? "Another type or place" : "New Station",
          Icon::kStation,
          1480,
          806,
          ui.modal == Modal::NewStation || changes,
          body))
    return;
  const auto now = changes ? q::classInfo(game, ui.station) : std::nullopt;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  auto offer = stationOffer(game, ui, now);
  const auto planets = q::planetNames(game);
  const auto modules = q::catalogue(game, ui.player);
  const float gap = px(8), side = px(436);

  // The types: Free Form takes two places of the first row.
  const float cw = std::floor((side - 2 * gap) / 3), ch = std::floor((body.h() - 3 * gap) / 4);
  for (std::size_t i = 0; i < offer.types.size(); ++i) {
    const std::size_t at = i == 0 ? 0 : i + 1;
    const ImVec2 lo(
        body.lo.x + static_cast<float>(at % 3) * (cw + gap),
        body.lo.y + static_cast<float>(at / 3) * (ch + gap));
    typeCard(ui, offer.types[i], {lo, ImVec2(lo.x + cw + (i == 0 ? cw + gap : 0.0f), lo.y + ch)});
  }
  offer = stationOffer(game, ui, now); // for the type pressed just now
  const auto chosen = std::find_if(offer.types.begin(), offer.types.end(), [&](const auto &type) {
    return type.code == ui.newStationClass;
  });
  const q::StationType &type = chosen != offer.types.end() ? *chosen : offer.types.front();

  const float left = body.lo.x + side + px(16), keys = px(54), figures = px(62),
              places = px(placesHigh(true));
  const float third = body.hi.y - keys - px(14), second = third - figures - px(10),
              first = second - places - px(10);
  stationPreview(draw, {ImVec2(left, body.lo.y), ImVec2(body.hi.x, first)}, ui, type, modules);
  piece(draw, Piece::kWindow, ImVec2(left, body.lo.y), ImVec2(body.hi.x, first));
  std::vector<PlaceOption> options;
  for (const auto &location : offer.locations)
    options.push_back(
        {location.planet, location.body, location.name, location.allowed, location.reason});
  placeChoice(
      options,
      planets,
      ui.newStationPlanet,
      ui.newStationBody,
      {ImVec2(left, second - places), ImVec2(body.hi.x, second)});

  const float launch = px(260), cancel = px(150);
  const ImVec2 at(left + px(4), body.hi.y - keys * 0.5f);
  const float room = body.hi.x - launch - gap - cancel - px(16) - at.x;
  const auto say = [&](bool refused, const std::string &words) {
    icon(
        draw,
        refused ? Icon::kAlert : Icon::kFlag,
        ImVec2(at.x + px(10), at.y),
        22,
        refused ? c.warn : c.dim);
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(at.x + px(32), at.y),
        refused ? c.ink : c.dim,
        words,
        room - px(32));
  };
  const Box yes{ImVec2(body.hi.x - launch, body.hi.y - keys), body.hi};
  if (button(
          "Cancel",
          ImVec2(yes.lo.x - gap - cancel, yes.lo.y),
          ImVec2(yes.lo.x - gap, yes.hi.y),
          true,
          Icon::kCross,
          21))
    ui.modal = Modal::None;

  if (changes) {
    if (!now) { // the station is gone
      ui.modal = Modal::None;
      endDialog();
      return;
    }
    const float half = (body.hi.x - left - 2 * gap) / 3;
    const auto tell = [&](int i, const char *caption, const std::string &value, ImU32 light) {
      const float x = left + static_cast<float>(i) * (half + gap);
      figure(draw, {ImVec2(x, second + px(10)), ImVec2(x + half, third)}, caption, value, light);
    };
    tell(0, "IT IS NOW", now->className, c.glass);
    tell(1, "AT", now->location.name.empty() ? std::string("--") : now->location.name, c.glass);
    tell(2, "A CHANGE COSTS", "Nothing", c.goodGlass);
    // A type brings its usual place; another one is a move after that.
    const bool other = ui.newStationClass != now->classCode;
    const std::size_t planet = other ? type.planet : now->location.planet,
                      spot = other ? type.body : now->location.body;
    const bool moves = ui.newStationPlanet != planet || ui.newStationBody != spot;
    const auto check = game.checkChooseClass({ui.player, ui.station, ui.newStationClass});
    say(!check.allowed,
        !check.allowed ? check.reason : "The first delivery fixes the type and the place.");
    if (primary(
            "Change##changeStation",
            yes.lo,
            yes.hi,
            check.allowed && (other || moves),
            Icon::kCheck)) {
      if (other)
        add(out, Intent{chooseClass(ui.player, ui.station, ui.newStationClass)});
      if (moves)
        add(out,
            Intent{moveStation(
                ui.player,
                ui.station,
                ui.newStationPlanet,
                static_cast<std::uint8_t>(ui.newStationBody))});
      ui.modal = Modal::None;
    }
    endDialog();
    return;
  }

  // What it takes.
  const auto &purse = game.state().players;
  const auto cash = ui.player < purse.size() ? purse[ui.player].cash : model::Megacredits{};
  const auto rest = cash.checked_subtract(offer.licence);
  const float wide = (body.hi.x - left - 4 * gap) / 5;
  const auto show = [&](int i, const char *caption, const std::string &value, ImU32 light) {
    const float x = left + static_cast<float>(i) * (wide + gap);
    figure(draw, {ImVec2(x, second + px(10)), ImVec2(x + wide, third)}, caption, value, light);
  };
  show(0, "LICENCE", money(offer.licence), c.money);
  show(1, "CASH AFTER IT", rest ? money(rest.value) : "Not enough", rest ? c.glass : c.badGlass);
  show(
      2,
      "PERMITS LEFT",
      std::to_string(offer.permits),
      offer.permits != 0 ? c.goodGlass : c.badGlass);
  show(
      3,
      "LOANS",
      offer.loansClear ? "None" : "To be paid",
      offer.loansClear ? c.goodGlass : c.badGlass);
  show(
      4,
      "STATIONS",
      std::to_string(offer.slotsUsed) + " of " + std::to_string(offer.slotsMax),
      c.glass);

  const auto check =
      game.checkNewStation({ui.player, ui.newStationPlanet, ui.newStationBody, ui.newStationClass});
  say(!check.allowed,
      !check.allowed       ? (!offer.canOpen ? offer.reason : check.reason)
          : type.code == 0 ? "It begins with an empty grid."
                           : "The first delivery fixes the type and the place.");
  if (primary("Launch##newStation", yes.lo, yes.hi, check.allowed, Icon::kShuttle)) {
    add(out,
        Intent{newStation(ui.player, ui.newStationPlanet, ui.newStationBody, ui.newStationClass)});
    ui.stationsBeforeLaunch = game.state().stations.size();
    ui.modal = Modal::None;
  }
  endDialog();
}

} // namespace eos::frontend
