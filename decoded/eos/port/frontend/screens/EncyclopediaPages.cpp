#include "EncyclopediaPages.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

#include "../../game/queries/NewStation.hpp"
#include "../../game/queries/News.hpp"
#include "../../game/queries/Texts.hpp"
#include "../Format.hpp"
#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"
#include "../skin/Stage.hpp"
#include "Exhibit.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

void openEntry(UiState &ui, std::size_t topic, std::size_t entry) {
  ui.encyclopediaTopic = topic;
  ui.encyclopediaEntry = entry;
  ui.encyclopediaPlace = 0;
  ui.encyclopediaSearch.clear();
}

// The entry of a class of station in the list of them, by its class byte.
std::optional<std::size_t> classEntry(const EncyclopediaLists &lists, std::uint8_t code) {
  for (std::size_t i = 0; i < lists.classes.size(); ++i) {
    if (lists.classes[i].classCode == code)
      return i;
  }
  return std::nullopt;
}

// A caption over a row of tiles.
void shelfCaption(ImDrawList *draw, ImVec2 at, const char *words) {
  text(draw, Face::kBold, 17, at, colours().glassDim, words, 0, 1.0f);
}

// A tile that opens something: its plate, lit under the mouse. True when it was pressed.
bool linkTile(ImDrawList *draw, const std::string &label, const Box &box) {
  const auto state = hit(label, box.lo, box.hi);
  const auto &c = colours();
  draw->AddRectFilled(box.lo, box.hi, IM_COL32(8, 15, 28, 235), px(4));
  if (state.hovered)
    draw->AddRectFilled(box.lo, box.hi, fade(c.accent, 0.14f), px(4));
  draw->AddRect(
      box.lo,
      box.hi,
      fade(state.hovered ? c.accent : c.glassDim, state.hovered ? 0.9f : 0.35f),
      px(4),
      0,
      std::max(1.0f, px(1.5f)));
  return state.pressed;
}

// The words at the left of the picture: what it is, its name, and what is to be said.
void viewWords(
    ImDrawList *draw,
    const Box &view,
    const std::string &kind,
    const std::string &name,
    const std::vector<std::string> &lines,
    float room) {
  const float edge = px(look() == Look::kFlightDeck ? 30 : 26), left = view.lo.x + edge;
  float y = view.lo.y + edge + px(8);
  viewText(draw, Face::kBold, 18, ImVec2(left, y), colours().accent, upper(kind), 0, 2.0f);
  y += px(37);
  viewText(
      draw,
      Face::kHead,
      std::min(42.0f, 42.0f * room / std::max(1.0f, width(Face::kHead, 42, name))),
      ImVec2(left, y),
      IM_COL32_WHITE,
      name);
  y += px(40);
  const float step = px(28);
  for (const auto &line : lines) {
    y += static_cast<float>(
             wrapped(draw, Face::kBody, 21, ImVec2(left, y), colours().glass, line, room, step)) *
            step +
        px(6);
  }
}

// A picture with the words on a shadow at its left: `paint` gets the box to draw in.
template <typename Paint>
void exhibit(ImDrawList *draw, const Box &view, float shadow, const Paint &paint) {
  const Box shown = pane(view);
  draw->PushClipRect(shown.lo, shown.hi, true);
  paint(shown);
  draw->AddRectFilledMultiColor(
      shown.lo,
      ImVec2(shown.lo.x + shown.w() * shadow, shown.hi.y),
      IM_COL32(3, 8, 18, 220),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 220));
  screenLines(draw, shown);
  draw->PopClipRect();
}

// ---- worlds
void worldPage(
    ImDrawList *draw,
    const game::Game &game,
    UiState &ui,
    const EncyclopediaWorld &world,
    const Box &box) {
  const auto &c = colours();
  if (ui.encyclopediaPlace >= world.bodies.size())
    ui.encyclopediaPlace = 0;
  const auto &place = world.bodies[ui.encyclopediaPlace];
  const float gap = px(8), high = px(92);
  const std::size_t across = 7,
                    rows =
                        world.bodies.size() < 2 ? 0 : (world.bodies.size() + across - 1) / across;
  const Box view{box.lo, ImVec2(box.hi.x, box.hi.y - static_cast<float>(rows) * (high + gap))};
  const bool moon = isMoon(place.planet, place.body) && place.planet != 2;
  exhibit(draw, view, 0.70f, [&](const Box &shown) {
    drawPlace(draw, placeOf(place.planet, place.body), shown.lo, shown.hi, moon ? 0.52f : 0.66f);
    if (moon) {
      const float size = 256.0f * std::max(1.0f, windowScale());
      drawBody(
          draw,
          place.planet,
          place.body,
          ImVec2(
              shown.lo.x + shown.w() * 0.74f,
              shown.lo.y + std::min(shown.h() * 0.40f, size * 0.62f)),
          size);
    }
  });
  // The planet itself has its text under "orbit", a place its own.
  std::vector<std::string> lines;
  if (place.body == 0 || place.planet == 2) {
    for (const auto line : q::libraryText("orbit", place.planet))
      lines.emplace_back(line);
  }
  for (const auto line : q::libraryText("location:" + std::to_string(place.planet), place.body))
    lines.emplace_back(line);
  const float room = view.w() * 0.50f;
  const std::string kind = moon || (place.planet == 2 && place.body == 3) ? "Moon of " + world.name
      : place.planet == 2                                                 ? "Orbit of the Earth"
                                                                          : "Planet";
  viewWords(draw, view, kind, place.name, lines, room);

  // What the player has there.
  std::size_t stations = 0, flying = 0, there = 0;
  for (const auto &station : q::stations(game, ui.player))
    stations += station.planet == place.planet && station.body == place.body ? 1U : 0U;
  for (const auto &probe : q::probes(game)) {
    if (probe.owner == ui.player && probe.planet == place.planet && probe.body == place.body)
      ++(probe.quartersLeft == 0 ? there : flying);
  }
  const float edge = px(look() == Look::kFlightDeck ? 26 : 22), foot = view.hi.y - edge,
              wide = px(212), tall = px(62);
  float x = view.lo.x + edge;
  const auto show = [&](const char *caption, const std::string &value, ImU32 light) {
    const Box one{ImVec2(x, foot - tall), ImVec2(x + wide, foot)};
    figure(draw, one, caption, value, light);
    x += wide + gap;
  };
  show(
      "A PROBE FLIES",
      std::to_string(place.eta) + (place.eta == 1 ? " quarter" : " quarters"),
      c.readout);
  show(
      "YOUR PROBES",
      there + flying == 0 ? "None"
                          : std::to_string(there) + " there" +
              (flying != 0 ? ", " + std::to_string(flying) + " on the way" : ""),
      there != 0        ? c.goodGlass
          : flying != 0 ? c.money
                        : c.glassDim);
  show(
      "YOUR STATIONS",
      stations == 0 ? "None" : std::to_string(stations),
      stations != 0 ? c.goodGlass : c.glassDim);
  // And what was found.
  for (const auto &find : q::discoveries(game, ui.player)) {
    if (find.planet != place.planet || find.body != place.body)
      continue;
    const float y = foot - tall - px(26), left = view.lo.x + edge;
    icon(draw, Icon::kFind, ImVec2(left + px(12), y), 22, c.goodGlass);
    viewText(draw, Face::kBody, 20, ImVec2(left + px(34), y), c.goodGlass, find.text);
    break;
  }
  piece(draw, Piece::kWindow, view.lo, view.hi);

  const float step = (box.w() + gap) / static_cast<float>(across);
  for (std::size_t i = 0; i < world.bodies.size() && rows != 0; ++i) {
    const auto &body = world.bodies[i];
    const ImVec2 lo(
        box.lo.x + static_cast<float>(i % across) * step,
        view.hi.y + gap + static_cast<float>(i / across) * (high + gap));
    const Box one{lo, ImVec2(lo.x + step - gap, lo.y + high)};
    const bool on = i == ui.encyclopediaPlace;
    const auto state = hit(body.name + "##place" + std::to_string(i), one.lo, one.hi);
    if (state.pressed)
      ui.encyclopediaPlace = i;
    piece(draw, on ? Piece::kCardOn : Piece::kCard, one.lo, one.hi);
    if (state.hovered && !on)
      draw->AddRectFilled(
          ImVec2(one.lo.x + 2, one.lo.y + 2),
          ImVec2(one.hi.x - 2, one.hi.y - 2),
          fade(c.accent, 0.10f),
          px(4));
    drawBody(draw, body.planet, body.body, ImVec2(one.mid().x, one.lo.y + px(36)), px(56));
    fitText(
        draw,
        on ? Face::kBold : Face::kBody,
        18,
        ImVec2(one.mid().x, one.hi.y - px(15)),
        on ? c.accent : c.glass,
        body.name,
        one.w() - px(10),
        0.5f);
  }
}

// ---- stations
// The modules that make a station one of this class, or its cargo with how many it takes.
std::vector<std::pair<std::size_t, unsigned>>
classParts(const game::Game &game, const EncyclopediaLists &lists, std::uint8_t code) {
  std::vector<std::pair<std::size_t, unsigned>> parts;
  if (code == 0x20)
    return {{0, 0}, {1, 0}};
  if (code == 0x07)
    return {{38, 0}};
  const auto group = [&](q::ModuleGroup wanted) {
    for (const auto &module : lists.modules) {
      if (module.group == wanted && module.id != 9) // the Solar Collector counts for no class
        parts.emplace_back(module.id, 0);
    }
  };
  switch (code) {
  case 0x21:
    group(q::ModuleGroup::kEnergy);
    return parts;
  case 0x22:
    group(q::ModuleGroup::kComm);
    return parts;
  case 0x24:
    group(q::ModuleGroup::kResource);
    return parts;
  case 0x28:
    group(q::ModuleGroup::kShuttle);
    return parts;
  case 0x30:
    group(q::ModuleGroup::kFabrication);
    return parts;
  default:
    break;
  }
  const auto offer = q::newStationOffer(game, 0, code);
  for (const auto &type : offer.types) {
    if (type.code == code) {
      for (const auto &part : type.parts)
        parts.emplace_back(part.module, part.count);
    }
  }
  return parts;
}

void classPage(
    ImDrawList *draw,
    const game::Game &game,
    UiState &ui,
    const EncyclopediaLists &lists,
    const q::ClassCount &cls,
    const Box &box) {
  const auto &c = colours();
  const std::uint8_t code = cls.classCode;
  const bool advanced = hasStationPicture(code);
  const auto entry = q::classLibraryEntry(code);
  const auto library = entry ? q::libraryText("class", *entry) : std::vector<std::string_view>{};
  const auto parts = classParts(game, lists, code);
  const auto offer = q::newStationOffer(game, ui.player, code);
  std::size_t planet = 2, body = 0;
  for (const auto &type : offer.types) {
    if (type.code == code) {
      planet = type.planet;
      body = type.body;
    }
  }
  const float gap = px(12), low = px(228);
  const Box view{box.lo, ImVec2(box.hi.x, box.hi.y - low - gap)};
  exhibit(draw, view, 0.66f, [&](const Box &shown) {
    drawPlace(draw, placeOf(planet, body), shown.lo, shown.hi, 0.64f);
    const float edge = px(look() == Look::kFlightDeck ? 28 : 24);
    const Box stage{
        ImVec2(view.lo.x + view.w() * 0.56f, view.lo.y + edge),
        ImVec2(view.hi.x - edge, view.hi.y - edge)};
    if (onGround(code)) {
      surveyPicture(draw, code, 4, stage);
    } else {
      typePicture(draw, code, stage);
      if (!advanced && code != 0 && code != 0x20)
        emblem(
            draw,
            typeIcon(code),
            ImVec2(view.lo.x + view.w() * 0.545f, view.hi.y - edge - px(62)),
            112,
            typeLight(code));
    }
  });
  viewWords(
      draw,
      view,
      advanced ? "Advanced station" : "Modular station",
      cls.className,
      library.empty() ? std::vector<std::string>{}
                      : std::vector<std::string>{std::string(library[0])},
      view.w() * 0.40f);
  const float edge = px(look() == Look::kFlightDeck ? 26 : 22);
  figure(
      draw,
      {ImVec2(view.lo.x + edge, view.hi.y - edge - px(62)),
       ImVec2(view.lo.x + edge + px(212), view.hi.y - edge)},
      "YOUR STATIONS",
      cls.count == 0 ? "None" : std::to_string(cls.count),
      cls.count != 0 ? c.goodGlass : c.glassDim);
  piece(draw, Piece::kWindow, view.lo, view.hi);

  const Box plate{ImVec2(box.lo.x, box.hi.y - low), box.hi};
  piece(draw, Piece::kInset, plate.lo, plate.hi);
  const float in = px(20), left = plate.lo.x + in, room = plate.w() - 2 * in;
  shelfCaption(draw, ImVec2(left, plate.lo.y + px(25)), "WHAT IT TAKES");
  if (library.size() > 1)
    wrapped(
        draw,
        Face::kBody,
        20,
        ImVec2(left, plate.lo.y + px(54)),
        c.glass,
        std::string(library[1]),
        room,
        px(26),
        0,
        2);
  const float high = px(118), top = plate.hi.y - in - high + px(4),
              wide = std::min(
                  px(176),
                  (room - px(8) * static_cast<float>(std::max<std::size_t>(parts.size(), 1) - 1)) /
                      static_cast<float>(std::max<std::size_t>(parts.size(), 1)));
  float x = left;
  for (const auto &[module, count] : parts) {
    const Box one{ImVec2(x, top), ImVec2(x + wide, top + high)};
    const std::string name =
        module < lists.modules.size() ? lists.modules[module].name : std::string();
    if (linkTile(draw, name + "##part", one))
      openEntry(ui, 2, module);
    partTile(draw, one, count != 0 ? std::to_string(count) : std::string(), name, module);
    x += wide + px(8);
  }
  if (code == 14) {
    const Box one{ImVec2(x, top), ImVec2(x + wide, top + high)};
    draw->AddRectFilled(one.lo, one.hi, IM_COL32(8, 15, 28, 235), px(4));
    partTile(draw, one, "40", "Processed ore", std::nullopt);
    x += wide + px(8);
    // Where the ore comes from.
    for (const std::uint8_t from :
         {std::uint8_t{20}, std::uint8_t{11}, std::uint8_t{12}, std::uint8_t{13}}) {
      const Box link{ImVec2(x, top), ImVec2(x + px(144), top + high)};
      if (link.hi.x > plate.hi.x - in + px(2))
        break;
      const std::string name = q::stationClassName(from);
      if (linkTile(draw, name + "##from", link)) {
        if (const auto at = classEntry(lists, from))
          openEntry(ui, 1, *at);
      }
      typePicture(
          draw,
          from,
          {ImVec2(link.lo.x + px(8), link.lo.y + px(7)),
           ImVec2(link.hi.x - px(8), link.hi.y - px(34))});
      fitText(
          draw,
          Face::kBody,
          17,
          ImVec2(link.mid().x, link.hi.y - px(17)),
          c.glass,
          name,
          link.w() - px(12),
          0.5f);
      x = link.hi.x + px(8);
    }
  } else if (parts.empty()) {
    text(
        draw,
        Face::kBody,
        19,
        ImVec2(left, top + high * 0.5f),
        c.glassDim,
        "Every new station of modules begins as one.");
  }
}

// ---- modules
// A technology and how far it has to be, against how far the player is.
void needTile(ImDrawList *draw, UiState &ui, const q::TechnologyNeed &need, const Box &box) {
  const auto &c = colours();
  if (linkTile(draw, need.name + "##need", box))
    openEntry(ui, 3, need.activity);
  const int wanted = levelValue(need.letter, need.number),
            have = levelValue(need.levelLetter, need.levelProgress);
  const bool enough = have >= wanted;
  const ImU32 light = enough ? c.goodGlass : c.money;
  icon(
      draw,
      activityIcon(need.activity),
      ImVec2(box.lo.x + px(38), box.lo.y + box.h() * 0.40f),
      44,
      kEnhanceLight);
  const float x = box.lo.x + px(74), right = box.hi.x - px(14);
  fitText(draw, Face::kHead, 21, ImVec2(x, box.lo.y + px(26)), c.glass, need.name, right - x);
  text(
      draw,
      Face::kFigures,
      26,
      ImVec2(x, box.lo.y + px(57)),
      light,
      levelText(need.letter, need.number));
  icon(
      draw,
      enough ? Icon::kCheck : Icon::kLock,
      ImVec2(right - px(10), box.lo.y + px(57)),
      20,
      light);
  bar(draw,
      ImVec2(box.lo.x + px(14), box.hi.y - px(32)),
      ImVec2(right, box.hi.y - px(22)),
      static_cast<float>(have) / static_cast<float>(std::max(1, wanted)),
      light);
  fitText(
      draw,
      Face::kBody,
      16,
      ImVec2(box.lo.x + px(14), box.hi.y - px(11)),
      c.glassDim,
      "You have " + levelText(need.levelLetter, need.levelProgress),
      box.w() - px(28));
}

void signTile(ImDrawList *draw, Icon sign, ImU32 light, const std::string &name, const Box &box) {
  icon(draw, sign, ImVec2(box.mid().x, box.lo.y + box.h() * 0.40f), 44, light);
  fitText(
      draw,
      Face::kBody,
      17,
      ImVec2(box.mid().x, box.hi.y - px(17)),
      colours().glass,
      name,
      box.w() - px(12),
      0.5f);
}

void modulePage(
    ImDrawList *draw,
    const game::Game &game,
    UiState &ui,
    const EncyclopediaLists &lists,
    const q::ModuleInfo &module,
    const Box &box) {
  const auto &c = colours();
  const ImU32 light = lerp(groupColour(module.group), IM_COL32_WHITE, 0.12f);
  const float gap = px(8), tall = px(62), low = px(168);
  const Box view{box.lo, ImVec2(box.hi.x, box.hi.y - low - 2 * (tall + gap) - gap - px(4))};
  exhibit(draw, view, 0.50f, [&](const Box &shown) {
    studio(draw, shown, light);
    const ImVec2 mid(shown.lo.x + shown.w() * 0.72f, shown.lo.y + shown.h() * 0.50f);
    for (int i = 1; i <= 5; ++i)
      draw->AddEllipseFilled(
          ImVec2(mid.x, shown.lo.y + shown.h() * 0.80f),
          ImVec2(
              shown.w() * 0.052f * static_cast<float>(i),
              shown.h() * 0.022f * static_cast<float>(i)),
          fade(light, 0.07f),
          0.0f,
          48);
    if (module.id == 39) { // a probe is no cargo
      const float wide = shown.h() * 0.92f, high = wide * 3.4f / 5.2f;
      picture(
          draw,
          textures().probe,
          ImVec2(mid.x - wide * 0.5f, mid.y - high * 0.56f),
          ImVec2(mid.x + wide * 0.5f, mid.y + high * 0.44f));
    } else {
      cargo(
          draw,
          module.id,
          ImVec2(mid.x - shown.w() * 0.25f, shown.lo.y + shown.h() * 0.12f),
          ImVec2(mid.x + shown.w() * 0.25f, shown.lo.y + shown.h() * 0.82f),
          128 * std::max(1.0f, windowScale()));
    }
  });
  std::vector<std::string> lines;
  for (const auto line : q::libraryText("module", module.id))
    lines.emplace_back(line);
  constexpr const char *kKinds[] = {
      "Core module",
      "Energy",
      "Telecommunications",
      "Resources",
      "Shuttles",
      "Fabrication",
      "Cargo",
      "Other"};
  viewWords(
      draw,
      view,
      kKinds[static_cast<std::size_t>(module.group)],
      module.name,
      lines,
      view.w() * 0.44f);
  piece(draw, Piece::kWindow, view.lo, view.hi);

  // What it gives (+) and uses (-), and what it costs.
  float y = view.hi.y + gap + px(4);
  const auto row = [&](int count) {
    return (box.w() - gap * static_cast<float>(count - 1)) / static_cast<float>(count);
  };
  const auto show =
      [&](int i, int count, const char *caption, const std::string &value, ImU32 colour) {
        const float wide = row(count), x = box.lo.x + static_cast<float>(i) * (wide + gap);
        figure(draw, {ImVec2(x, y), ImVec2(x + wide, y + tall)}, caption, value, colour);
      };
  const auto give = [&](int i, const char *caption, int value) {
    show(
        i,
        5,
        caption,
        (value > 0 ? "+" : "") + std::to_string(value),
        value > 0       ? c.goodGlass
            : value < 0 ? c.money
                        : c.glassDim);
  };
  give(0, "LIFE SUPPORT", module.life);
  give(1, "GALLEY & GYM", module.galleyGym);
  give(2, "POWER", module.power);
  show(3, 5, "CREW", std::to_string(module.crew), module.crew != 0 ? c.glass : c.glassDim);
  show(4, 5, "TONS", std::to_string(module.tons), c.glass);
  y += tall + gap;
  show(0, 4, "PRICE", money(module.price), c.money);
  show(1, 4, "TO OPERATE", money(module.opCost), c.glass);
  show(2, 4, "BASE CHARGE", money(module.baseCharge), c.glass);
  show(
      3,
      4,
      "READY ON SHUTTLES",
      std::to_string(module.readyStock),
      module.readyStock != 0 ? c.goodGlass : c.glassDim);
  y += tall + gap + px(4);

  // What it needs, what it works for and what it is a part of.
  const Box plate{ImVec2(box.lo.x, y), box.hi};
  piece(draw, Piece::kInset, plate.lo, plate.hi);
  const float in = px(16), top = plate.lo.y + px(42), foot = plate.hi.y - px(12);
  float x = plate.lo.x + in;
  shelfCaption(draw, ImVec2(x, plate.lo.y + px(23)), "TECHNOLOGY");
  if (module.need) {
    needTile(draw, ui, *module.need, {ImVec2(x, top), ImVec2(x + px(248), foot)});
  } else {
    icon(draw, Icon::kCheck, ImVec2(x + px(14), (top + foot) * 0.5f), 24, c.goodGlass);
    text(draw, Face::kBody, 19, ImVec2(x + px(36), (top + foot) * 0.5f), c.glass, "It needs none.");
  }
  x += px(248 + 28);
  const auto works = q::activitiesOfModule(game, module.id);
  if (!works.empty()) {
    shelfCaption(draw, ImVec2(x, plate.lo.y + px(23)), "IT WORKS FOR");
    for (const auto activity : works) {
      const Box one{ImVec2(x, top), ImVec2(x + px(128), foot)};
      if (one.hi.x > plate.hi.x - in)
        break;
      const std::string name =
          activity < lists.activities.size() ? lists.activities[activity].name : std::string();
      if (linkTile(draw, name + "##works", one))
        openEntry(ui, 3, activity);
      signTile(draw, activityIcon(activity), kEnhanceLight, name, one);
      x += px(128) + gap;
    }
    x += px(28) - gap;
  }
  bool first = true;
  for (std::size_t i = 0; i < lists.classes.size(); ++i) {
    const auto parts = classParts(game, lists, lists.classes[i].classCode);
    if (std::none_of(
            parts.begin(), parts.end(), [&](const auto &part) { return part.first == module.id; }))
      continue;
    const Box one{ImVec2(x, top), ImVec2(x + px(150), foot)};
    if (one.hi.x > plate.hi.x - in + px(2))
      break;
    if (first)
      shelfCaption(
          draw,
          ImVec2(x, plate.lo.y + px(23)),
          module.group == q::ModuleGroup::kCargo ? "IT BUILDS" : "IT COUNTS FOR");
    first = false;
    const auto &cls = lists.classes[i];
    if (linkTile(draw, cls.className + "##class", one))
      openEntry(ui, 1, i);
    if (hasStationPicture(cls.classCode)) {
      typePicture(
          draw,
          cls.classCode,
          {ImVec2(one.lo.x + px(8), one.lo.y + px(6)),
           ImVec2(one.hi.x - px(8), one.hi.y - px(32))});
      fitText(
          draw,
          Face::kBody,
          17,
          ImVec2(one.mid().x, one.hi.y - px(17)),
          c.glass,
          cls.className,
          one.w() - px(12),
          0.5f);
    } else {
      signTile(draw, typeIcon(cls.classCode), typeLight(cls.classCode), cls.className, one);
    }
    x += px(150) + gap;
  }
}

// ---- technologies
void activityPage(
    ImDrawList *draw,
    UiState &ui,
    const EncyclopediaLists &lists,
    const q::ActivityInfo &activity,
    const Box &box) {
  const auto &c = colours();
  const float gap = px(8), tall = px(62), low = px(172);
  const Box view{box.lo, ImVec2(box.hi.x, box.hi.y - low - tall - 2 * gap - px(4))};
  std::vector<std::string> lines;
  for (const auto line : q::libraryText("activity", activity.index))
    lines.push_back(activity.name + " activities involve " + std::string(line) + ".");
  const Box shown = pane(view);
  draw->PushClipRect(shown.lo, shown.hi, true);
  technologyPicture(draw, shown, shown.h() * 0.76f, activity);
  // The words stand over its lower edge, so that the beam stays free.
  const float words = px(150);
  draw->AddRectFilledMultiColor(
      ImVec2(shown.lo.x, shown.hi.y - words - px(70)),
      shown.hi,
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 235),
      IM_COL32(3, 8, 18, 235));
  screenLines(draw, shown);
  draw->PopClipRect();
  const float edge = px(look() == Look::kFlightDeck ? 30 : 26), left = view.lo.x + edge,
              room = view.w() - 2 * edge;
  float y = view.hi.y - edge - px(94);
  viewText(draw, Face::kHead, 42, ImVec2(left, y), IM_COL32_WHITE, activity.name);
  y += px(42);
  for (const auto &line : lines)
    wrapped(draw, Face::kBody, 21, ImVec2(left, y), c.glass, line, room, px(28), 0, 2);
  piece(draw, Piece::kWindow, view.lo, view.hi);

  y = view.hi.y + gap + px(4);
  const float wide = (box.w() - 4 * gap) / 5;
  const auto show = [&](int i, const char *caption, const std::string &value, ImU32 light) {
    const float x = box.lo.x + static_cast<float>(i) * (wide + gap);
    figure(draw, {ImVec2(x, y), ImVec2(x + wide, y + tall)}, caption, value, light);
  };
  show(0, "YOUR LEVEL", levelText(activity), levelLight(activity.levelLetter));
  show(1, "TECH POINTS PER LETTER", std::to_string(activity.pointsPerLetter), c.glass);
  show(
      2,
      "DEMAND",
      std::to_string(activity.demand / 10) + "." + std::to_string(activity.demand % 10),
      c.glass);
  const bool up = activity.change >= 0;
  const auto moved = static_cast<std::uint64_t>(up ? activity.change : -activity.change);
  show(
      3,
      "SINCE LAST QUARTER",
      (activity.change == 0 ? ""
           : up             ? "+"
                            : "-") +
          std::to_string(moved / 10) + "." + std::to_string(moved % 10),
      activity.change == 0 ? c.glassDim
          : up             ? c.goodGlass
                           : c.badGlass);
  show(
      4,
      "SPONSOR",
      activity.sponsored ? "Yours" : "None",
      activity.sponsored ? c.goodGlass : c.glassDim);

  const Box plate{ImVec2(box.lo.x, box.hi.y - low), box.hi};
  piece(draw, Piece::kInset, plate.lo, plate.hi);
  const float in = px(16), top = plate.lo.y + px(42), foot = plate.hi.y - px(12);
  float x = plate.lo.x + in;
  shelfCaption(draw, ImVec2(x, plate.lo.y + px(23)), "MODULES AT WORK");
  for (const auto module : activity.modules) {
    if (module >= lists.modules.size())
      continue;
    const Box one{ImVec2(x, top), ImVec2(x + px(136), foot)};
    if (linkTile(draw, lists.modules[module].name + "##atwork", one))
      openEntry(ui, 2, module);
    partTile(draw, one, {}, lists.modules[module].name, module);
    x += px(136) + gap;
  }
  if (activity.modules.empty()) {
    text(draw, Face::kBody, 19, ImVec2(x, (top + foot) * 0.5f), c.glassDim, "None");
    x += px(136) + gap;
  }
  // What its levels open, the first one first.
  std::vector<const q::ModuleInfo *> opens;
  for (const auto &module : lists.modules) {
    if (module.need && module.need->activity == activity.index)
      opens.push_back(&module);
  }
  std::stable_sort(opens.begin(), opens.end(), [](const auto *a, const auto *b) {
    return levelValue(a->need->letter, a->need->number) <
        levelValue(b->need->letter, b->need->number);
  });
  if (opens.empty())
    return;
  x += px(24);
  shelfCaption(draw, ImVec2(x, plate.lo.y + px(23)), "IT OPENS");
  const float room2 = plate.hi.x - in - x,
              each = std::min(
                  px(136),
                  (room2 - gap * static_cast<float>(opens.size() - 1)) /
                      static_cast<float>(opens.size()));
  for (const auto *module : opens) {
    const Box one{ImVec2(x, top), ImVec2(x + each, foot)};
    if (linkTile(draw, module->name + "##opens", one))
      openEntry(ui, 2, module->id);
    partTile(draw, {ImVec2(one.lo.x, one.lo.y + px(18)), one.hi}, {}, module->name, module->id);
    const ImU32 light = module->available ? c.goodGlass : c.money;
    text(
        draw,
        Face::kFigures,
        18,
        ImVec2(one.lo.x + px(9), one.lo.y + px(14)),
        light,
        levelText(module->need->letter, module->need->number));
    icon(
        draw,
        module->available ? Icon::kCheck : Icon::kLock,
        ImVec2(one.hi.x - px(15), one.lo.y + px(14)),
        15,
        light);
    x += each + gap;
  }
}

// ---- missions
void missionPage(ImDrawList *draw, const game::Game &game, std::size_t mission, const Box &box) {
  const auto &c = colours();
  const auto &play = game.state().play;
  const auto facts = q::missionFacts(mission, play.difficulty, play.rebalanced, play.shuttles);
  const auto lines = q::missionBriefing(mission, play.rebalanced, play.difficulty, play.shuttles);
  // The words stand beside the figures.
  const float gap = px(12), side = px(214), in = px(20), room = box.w() - side - gap - 2 * in,
              step = px(30);
  float words = 0;
  for (const auto &line : lines)
    words +=
        static_cast<float>(wrapped(nullptr, Face::kBody, 22, ImVec2(), 0, line, room, 0)) * step +
        px(8);
  const float low = std::max(words + px(26 + 30), 3 * px(62) + 2 * px(8));
  const Box view{box.lo, ImVec2(box.hi.x, box.hi.y - low - gap)};
  missionShow(
      draw, mission, view, game.mission() == mission ? "Your mission" : "Mission", facts.name);
  const Box plate{ImVec2(box.lo.x, box.hi.y - low), ImVec2(box.hi.x - side - gap, box.hi.y)};
  piece(draw, Piece::kInset, plate.lo, plate.hi);
  shelfCaption(draw, ImVec2(plate.lo.x + in, plate.lo.y + px(25)), "BRIEFING");
  float y = plate.lo.y + px(26 + 30);
  for (const auto &line : lines) {
    y += static_cast<float>(wrapped(
             draw, Face::kBody, 22, ImVec2(plate.lo.x + in, y), c.glass, line, room, step)) *
            step +
        px(8);
  }
  missionFigures(draw, facts, {ImVec2(box.hi.x - side, plate.lo.y), box.hi}, true);
}

} // namespace

void drawEncyclopediaPage(
    const game::Game &game,
    UiState &ui,
    const EncyclopediaLists &lists,
    const Box &box) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const std::size_t entry = ui.encyclopediaEntry;
  switch (ui.encyclopediaTopic) {
  case 0:
    worldPage(draw, game, ui, lists.planets[entry], box);
    break;
  case 1:
    classPage(draw, game, ui, lists, lists.classes[entry], box);
    break;
  case 2:
    modulePage(draw, game, ui, lists, lists.modules[entry], box);
    break;
  case 3:
    activityPage(draw, ui, lists, lists.activities[entry], box);
    break;
  default:
    missionPage(draw, game, entry, box);
    break;
  }
}

} // namespace eos::frontend
