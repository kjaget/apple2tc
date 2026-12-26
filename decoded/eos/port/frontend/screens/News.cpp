#include "News.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/News.hpp"
#include "../Format.hpp"
#include "../art/StationArt.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Stage.hpp"
#include "Exhibit.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;
using NewsKind = q::NewsSubject::Kind;

// How strong a market is, from the worst to the best.
constexpr const char *kMarkets[] = {"Slump", "Weak", "Steady", "Strong", "Boom"};
constexpr ImU32 kMarketLights[] = {
    IM_COL32(255, 86, 74, 255),
    IM_COL32(255, 146, 66, 255),
    IM_COL32(244, 214, 92, 255),
    IM_COL32(150, 222, 98, 255),
    IM_COL32(76, 232, 124, 255)};

struct Headline {
  Icon icon{Icon::kNews};
  ImU32 light{IM_COL32_WHITE};
  std::string words, value;
  int arrow{}; // 1 up, -1 down
  std::optional<std::size_t> player;
};

std::string activityName(const std::vector<q::ActivityInfo> &activities, std::size_t activity) {
  return activity < activities.size() ? activities[activity].name : std::string();
}

std::string nameOf(const game::Game &game, std::optional<std::size_t> player) {
  const auto &setups = game.playerSetups();
  return player && *player < setups.size() ? setups[*player].name : std::string();
}

ImU32 colourOf(const game::Game &game, std::optional<std::size_t> player) {
  const auto &setups = game.playerSetups();
  return player && *player < setups.size() ? playerColour(setups[*player].color)
                                           : IM_COL32(200, 200, 200, 255);
}

Headline headline(
    const game::Game &game,
    const q::NewsSubject &about,
    const std::vector<q::ActivityInfo> &activities) {
  Headline line;
  line.player = about.player;
  switch (about.kind) {
  case NewsKind::kShuttle: {
    constexpr const char *kDone[] = {
        "has landed", "has landed", "mission done", "modules deployed", "new in the fleet"};
    line = {
        Icon::kShuttle,
        IM_COL32(214, 226, 238, 255),
        about.name + ": " + kDone[static_cast<std::size_t>(about.shuttle)],
        {},
        0,
        {}};
    break;
  }
  case NewsKind::kTechnology:
    line = {
        activityIcon(about.activity),
        kEnhanceLight,
        activityName(activities, about.activity) + ": new findings",
        {},
        0,
        {}};
    break;
  case NewsKind::kSponsor:
    line = {
        Icon::kSponsor,
        kBreakLight,
        about.name + " sponsors " + nameOf(game, about.player),
        {},
        0,
        about.player};
    break;
  case NewsKind::kStation:
    line = {
        Icon::kStation,
        kResearchLight,
        about.name + " reports",
        "+" + std::to_string(about.points),
        0,
        about.player};
    break;
  case NewsKind::kProbe:
    line = {
        Icon::kProbes,
        kResearchLight,
        nameOf(game, about.player) + ": probe reports",
        "+" + std::to_string(about.points),
        0,
        about.player};
    break;
  case NewsKind::kUpkeep:
  case NewsKind::kPrice:
    line = {
        about.kind == NewsKind::kUpkeep ? Icon::kWrench : Icon::kPrice,
        about.trend > 0 ? kSpendLight : kEarnLight,
        about.name,
        money(about.price),
        about.trend,
        {}};
    break;
  case NewsKind::kMarket:
    line = {
        activityIcon(about.activity),
        kMarketLights[about.trend + 2],
        activityName(activities, about.activity) + " market",
        kMarkets[about.trend + 2],
        0,
        {}};
    break;
  case NewsKind::kLoan:
    line = {
        Icon::kLoan,
        IM_COL32(255, 104, 84, 255),
        nameOf(game, about.player) + ": emergency loan",
        {},
        0,
        about.player};
    break;
  default:
    break;
  }
  return line;
}

// How long the item has been on the screen, for what moves to its place.
float newsTime(std::size_t item) {
  if (still())
    return 100.0f;
  ImGuiStorage *kept = ImGui::GetStateStorage();
  int *which = kept->GetIntRef(ImGui::GetID("item"), -1),
      *frame = kept->GetIntRef(ImGui::GetID("frame"), -10);
  float *since = kept->GetFloatRef(ImGui::GetID("since"), 0.0f);
  const float now = static_cast<float>(ImGui::GetTime());
  if (*which != static_cast<int>(item) || *frame < ImGui::GetFrameCount() - 1) {
    *which = static_cast<int>(item);
    *since = now;
  }
  *frame = ImGui::GetFrameCount();
  return now - *since;
}

// A caption over a large figure on a sheet of glass, `at` its upper left corner.
void newsFigure(
    ImDrawList *draw,
    ImVec2 at,
    const char *caption,
    const std::string &value,
    ImU32 light,
    int arrow = 0) {
  const float w = std::max(
                      width(Face::kBold, 18, caption, 1.0f),
                      width(Face::kFigures, 46, value) + (arrow != 0 ? px(44) : 0.0f)) +
      px(36);
  const Box box{at, ImVec2(at.x + w, at.y + px(106))};
  glass(draw, box);
  text(
      draw,
      Face::kBold,
      18,
      ImVec2(box.lo.x + px(18), box.lo.y + px(25)),
      colours().glassDim,
      caption,
      0,
      1.0f);
  text(draw, Face::kFigures, 46, ImVec2(box.lo.x + px(18), box.lo.y + px(68)), light, value);
  if (arrow != 0)
    icon(
        draw,
        Icon::kArrow,
        ImVec2(box.hi.x - px(32), box.lo.y + px(68)),
        28,
        light,
        arrow > 0 ? 0 : 2);
}

// A picture that shows the ground at `level` (0..1) of the box: where to cut it.
float groundFocus(const Box &box, float level) {
  const float full = 1080.0f * windowScale(), rest = full - box.h();
  return rest <= 1.0f ? 0.5f
                      : std::clamp((kGround * windowScale() - box.h() * level) / rest, 0.0f, 1.0f);
}

void shuttlePicture(
    ImDrawList *draw,
    const Box &box,
    float stage,
    const q::NewsSubject &about,
    float time) {
  using Shuttle = q::NewsSubject::Shuttle;
  const float full = windowScale(), level = stage / box.h();
  const bool landed = about.shuttle == Shuttle::kDesert || about.shuttle == Shuttle::kFlorida;
  if (landed || about.shuttle == Shuttle::kNew) {
    const Place place = about.shuttle == Shuttle::kDesert ? Place::kDesert
        : landed                                          ? Place::kCape
                                                          : Place::kPad;
    const float focus = groundFocus(box, level * 0.88f);
    drawPlace(draw, place, box.lo, box.hi, focus);
    const ImVec2 spot = placePoint(box.lo, box.hi, focus, ImVec2(960, kGround));
    if (landed) { // it rolls in and comes to a stand
      const float t = std::min(1.0f, time / 4.5f), away = (1 - t) * (1 - t) * box.w() * 0.9f;
      drawGlider(
          draw,
          ImVec2(spot.x + away, spot.y),
          640 * full,
          about.shuttle == Shuttle::kDesert ? IM_COL32_WHITE : IM_COL32(236, 218, 228, 255));
    } else {
      const float high = 420 * full;
      drawLaunch(
          draw,
          ImVec2(spot.x, spot.y - 8 * full + high * 0.042f),
          high,
          IM_COL32(206, 112, 44, 255),
          false);
    }
    return;
  }
  drawPlace(draw, Place::kLowEarth, box.lo, box.hi, 0.72f);
  const auto image = textures().vehicles[0];
  const float drift = still() ? 0.0f : std::sin(time * 0.5f) * px(6),
              wide = std::min(box.w() * 0.62f, stage * 1.36f), high = wide * 8.8f / 13.8f;
  const ImVec2 mid(
      box.mid().x - box.w() * (about.shuttle == Shuttle::kDeployed ? 0.12f : 0.0f),
      box.lo.y + stage * 0.52f + drift);
  picture(
      draw,
      image,
      ImVec2(mid.x - wide * 0.5f, mid.y - high * 0.5f),
      ImVec2(mid.x + wide * 0.5f, mid.y + high * 0.5f));
  if (about.shuttle == Shuttle::kDeployed) { // what it has brought
    const float cell = wide / 13.8f * 1.05f, out = std::min(1.0f, time / 3.0f);
    for (const auto &[module, x, y] :
         {std::tuple<std::size_t, float, float>{6, 0.72f, -0.32f},
          {8, 0.80f, 0.02f},
          {3, 0.70f, 0.34f}}) {
      const ImVec2 p(
          mid.x + wide * x * (0.55f + 0.45f * out), mid.y + high * y * out - drift * 1.6f);
      cargo(
          draw,
          module,
          ImVec2(p.x - cell * 3, p.y - cell * 3),
          ImVec2(p.x + cell * 3, p.y + cell * 3),
          cell * 1.7f);
    }
  }
}

void marketPicture(
    ImDrawList *draw,
    const Box &box,
    float stage,
    const q::ActivityInfo &activity,
    int trend) {
  const int level = trend + 2;
  const ImU32 light = kMarketLights[level];
  studio(draw, box, light);
  emblem(
      draw,
      activityIcon(activity.index),
      ImVec2(box.lo.x + box.w() * 0.26f, box.lo.y + stage * 0.50f),
      std::min(box.w() * 0.28f, stage * 0.66f) / scale(),
      light);
  const Box steps{
      ImVec2(box.lo.x + box.w() * 0.50f, box.lo.y + stage * 0.36f),
      ImVec2(box.lo.x + box.w() * 0.90f, box.lo.y + stage * 0.86f)};
  meter(draw, steps, 5, level + 1, light);
  viewText(
      draw,
      Face::kHead,
      40,
      ImVec2(steps.lo.x, box.lo.y + stage * 0.22f),
      light,
      upper(kMarkets[level]),
      0,
      2.0f);
}

void pricePicture(ImDrawList *draw, const Box &box, float stage, const q::NewsSubject &about) {
  const ImU32 light = about.trend > 0 ? kSpendLight : kEarnLight;
  studio(draw, box, light);
  // On the floor of the hall, in its light.
  const ImVec2 mid(box.lo.x + box.w() * 0.36f, box.lo.y + stage * 0.55f);
  for (int i = 1; i <= 5; ++i)
    draw->AddEllipseFilled(
        ImVec2(mid.x, box.lo.y + stage * 0.86f),
        ImVec2(box.w() * 0.052f * static_cast<float>(i), stage * 0.020f * static_cast<float>(i)),
        fade(light, 0.07f),
        0.0f,
        48);
  cargo(
      draw,
      about.module,
      ImVec2(mid.x - box.w() * 0.30f, box.lo.y + stage * 0.20f),
      ImVec2(mid.x + box.w() * 0.30f, box.lo.y + stage * 0.86f),
      128 * std::max(1.0f, windowScale()));
  newsFigure(
      draw,
      ImVec2(box.lo.x + box.w() * 0.70f, box.lo.y + stage * 0.38f),
      about.kind == NewsKind::kUpkeep ? "UPKEEP NOW" : "PRICE NOW",
      money(about.price),
      light,
      about.trend);
}

void reportPicture(
    ImDrawList *draw,
    const Box &box,
    float stage,
    const q::NewsSubject &about,
    float time) {
  drawPlace(draw, placeOf(about.planet, about.body), box.lo, box.hi, 0.62f);
  const float drift = still() ? 0.0f : std::sin(time * 0.6f) * px(5);
  if (about.kind == NewsKind::kProbe) {
    // It calls home: waves from its dish.
    const float wide = std::min(box.w() * 0.46f, stage * 1.0f), high = wide * 3.4f / 5.2f;
    const ImVec2 lo(
        box.lo.x + box.w() * 0.30f - wide * 0.4f, box.lo.y + stage * 0.55f - high * 0.5f + drift),
        dish(lo.x + wide * 0.375f, lo.y + high * 0.485f);
    for (int i = 0; i < 4; ++i) {
      const float t =
          std::fmod(static_cast<float>(i) * 0.25f + (still() ? 0.1f : time * 0.22f), 1.0f);
      draw->AddCircle(
          dish, wide * (0.30f + 0.62f * t), fade(kResearchLight, 0.42f * (1 - t)), 96, px(2.5f));
    }
    picture(draw, textures().probe, lo, ImVec2(lo.x + wide, lo.y + high));
  } else if (
      hasStationPicture(about.stationClass) &&
      (about.stationClass == 10 || about.stationClass == 19 || about.stationClass == 20)) {
    surveyPicture(
        draw,
        about.stationClass,
        4,
        {ImVec2(box.lo.x + px(40), box.lo.y + stage * 0.08f),
         ImVec2(box.lo.x + box.w() * 0.62f, box.lo.y + stage * 0.98f)});
  } else {
    const float side = stage * 0.92f;
    const ImVec2 lo(box.lo.x + box.w() * 0.33f - side * 0.5f, box.lo.y + stage * 0.05f + drift);
    if (hasStationPicture(about.stationClass))
      drawStationPicture(draw, about.stationClass, 4, lo, side);
    else
      missionObject(draw, 0, {lo, ImVec2(lo.x + side, lo.y + side)});
  }
  newsFigure(
      draw,
      ImVec2(box.hi.x - px(236), box.lo.y + stage - px(106 + 20)),
      "MISSION POINTS",
      "+" + std::to_string(about.points),
      colours().goodGlass);
}

void sponsorPicture(
    ImDrawList *draw,
    const Box &box,
    float stage,
    const q::NewsSubject &about,
    const std::string &player,
    ImU32 colour) {
  studio(draw, box, colour);
  const float size = std::min(box.w() * 0.26f, stage * 0.60f) / scale(),
              x = box.lo.x + box.w() * 0.46f, room = box.hi.x - x - px(24);
  emblem(
      draw,
      activityIcon(about.activity),
      ImVec2(box.lo.x + box.w() * 0.25f, box.lo.y + stage * 0.50f),
      size,
      kBreakLight);
  viewText(
      draw,
      Face::kHead,
      std::min(52.0f, 52.0f * room / width(Face::kHead, 52, about.name)),
      ImVec2(x, box.lo.y + stage * 0.36f),
      IM_COL32_WHITE,
      about.name);
  viewText(
      draw,
      Face::kBody,
      26,
      ImVec2(x, box.lo.y + stage * 0.50f),
      colours().glassDim,
      about.kind == NewsKind::kLoan ? "" : "sponsors the labs of");
  lamp(draw, ImVec2(x + px(12), box.lo.y + stage * 0.64f), 22, colour);
  viewText(
      draw,
      Face::kHead,
      std::min(36.0f, 36.0f * (room - px(34)) / std::max(1.0f, width(Face::kHead, 36, player))),
      ImVec2(x + px(34), box.lo.y + stage * 0.64f),
      colour,
      player);
}

void loanPicture(
    ImDrawList *draw,
    const Box &box,
    float stage,
    const std::string &player,
    ImU32 colour) {
  const ImU32 light = IM_COL32(255, 104, 84, 255);
  studio(draw, box, light);
  const float x = box.lo.x + box.w() * 0.46f, room = box.hi.x - x - px(24);
  emblem(
      draw,
      Icon::kLoan,
      ImVec2(box.lo.x + box.w() * 0.25f, box.lo.y + stage * 0.50f),
      std::min(box.w() * 0.26f, stage * 0.60f) / scale(),
      light);
  viewText(
      draw, Face::kHead, 40, ImVec2(x, box.lo.y + stage * 0.38f), IM_COL32_WHITE, "Emergency loan");
  lamp(draw, ImVec2(x + px(12), box.lo.y + stage * 0.56f), 22, colour);
  viewText(
      draw,
      Face::kHead,
      std::min(36.0f, 36.0f * (room - px(34)) / std::max(1.0f, width(Face::kHead, 36, player))),
      ImVec2(x + px(34), box.lo.y + stage * 0.56f),
      colour,
      player);
}

void newsPicture(
    const game::Game &game,
    ImDrawList *draw,
    const Box &box,
    float foot,
    const q::NewsPage &page,
    const std::vector<q::ActivityInfo> &activities,
    float time) {
  const auto &about = page.subject;
  const float stage = foot - box.lo.y; // what is free above the words
  const q::ActivityInfo none;
  const auto &activity = about.activity < activities.size() ? activities[about.activity] : none;
  draw->PushClipRect(box.lo, box.hi, true);
  switch (about.kind) {
  case NewsKind::kShuttle:
    shuttlePicture(draw, box, stage, about, time);
    break;
  case NewsKind::kTechnology:
    technologyPicture(draw, box, stage, activity, std::min(1.0f, time / 0.8f));
    break;
  case NewsKind::kSponsor:
    sponsorPicture(
        draw, box, stage, about, nameOf(game, about.player), colourOf(game, about.player));
    break;
  case NewsKind::kStation:
  case NewsKind::kProbe:
    reportPicture(draw, box, stage, about, time);
    break;
  case NewsKind::kUpkeep:
  case NewsKind::kPrice:
    pricePicture(draw, box, stage, about);
    break;
  case NewsKind::kMarket:
    marketPicture(draw, box, stage, activity, about.trend);
    break;
  case NewsKind::kLoan:
    loanPicture(draw, box, stage, nameOf(game, about.player), colourOf(game, about.player));
    break;
  default:
    studio(draw, box, colours().accent);
    break;
  }
  screenLines(draw, box);
  // A new item comes in with a flicker.
  if (time < 0.25f)
    draw->AddRectFilled(
        box.lo, box.hi, fade(IM_COL32(190, 220, 255, 255), 0.7f * (1 - time / 0.25f)));
  draw->PopClipRect();
}

} // namespace

void drawNewsModal(const game::Game &game, UiState &ui) {
  Box body;
  if (!beginDialog("##news", "News", Icon::kNews, 1480, 806, ui.modal == Modal::News, body))
    return;
  const auto labels = q::newsLabels();
  const auto pages = q::newsPages(game);
  const auto activities = q::activities(game, ui.player);
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  if (ui.newsItem >= pages.size())
    ui.newsItem = 0;

  const float keys = px(46), side = px(424), gap = px(14);
  const float rim = px(look() == Look::kFlightDeck ? 18 : 0); // of the screen, over the picture
  const Box view{body.lo, ImVec2(body.hi.x - side - gap, body.hi.y - keys - gap)};
  const Box list{ImVec2(view.hi.x + gap, body.lo.y), ImVec2(body.hi.x, view.hi.y)};

  if (!pages.empty()) {
    const auto &page = pages[ui.newsItem];
    const Headline line = headline(game, page.subject, activities);
    // The words, on a sheet of glass at the foot of the picture.
    const float in = rim + px(look() == Look::kFlightDeck ? 8 : 16), mark = px(84),
                left = view.lo.x + in + px(20) + mark, room = view.hi.x - in - px(20) - left,
                step = px(33);
    int lines = 0;
    for (const auto &words : page.lines)
      lines += wrapped(nullptr, Face::kBody, 25, ImVec2(), 0, words, room, 0);
    const float high = px(16 + 24 + 14) + static_cast<float>(std::max(lines, 2)) * step + px(8);
    const Box plate{
        ImVec2(view.lo.x + in, view.hi.y - in - high), ImVec2(view.hi.x - in, view.hi.y - in)};
    newsPicture(game, draw, pane(view), plate.lo.y, page, activities, newsTime(ui.newsItem));
    glass(draw, plate, 1.0f);
    draw->AddRectFilled(plate.lo, ImVec2(plate.lo.x + px(5), plate.hi.y), line.light);
    icon(
        draw, line.icon, ImVec2(plate.lo.x + px(20) + mark * 0.42f, plate.mid().y), 54, line.light);
    float y = plate.lo.y + px(16 + 10);
    const auto after = [](const std::string &text) {
      return text.substr(std::min(text.size(), text.find(':') + 1));
    };
    text(
        draw,
        Face::kBold,
        19,
        ImVec2(left, y),
        line.light,
        upper(q::tidyNewsLine(after(page.topic))),
        0,
        1.5f);
    text(draw, Face::kBody, 18, ImVec2(left + room, y), c.glassDim, page.from, 1);
    y += px(35);
    for (const auto &words : page.lines) {
      // The game's sentences begin as they are in its tables, some with a small letter.
      std::string shown = words;
      if (!shown.empty() && shown[0] >= 'a' && shown[0] <= 'z')
        shown[0] = static_cast<char>(shown[0] - 'a' + 'A');
      y += static_cast<float>(
               wrapped(draw, Face::kBody, 25, ImVec2(left, y), c.glass, shown, room, step)) *
          step;
    }
    // Over the picture: where it comes from, and when.
    const std::string via = upper(labels.via),
                      when = upper(page.quarter.substr(0, page.quarter.find(" - ")));
    const float w = width(Face::kBold, 17, via, 1.5f) + px(46);
    const Box bug{
        ImVec2(view.hi.x - in - w, view.lo.y + in),
        ImVec2(view.hi.x - in, view.lo.y + in + px(32))};
    draw->AddRectFilled(bug.lo, bug.hi, IM_COL32(3, 9, 19, 190), px(3));
    icon(draw, Icon::kDish, ImVec2(bug.lo.x + px(17), bug.mid().y), 18, c.glass);
    text(draw, Face::kBold, 17, ImVec2(bug.lo.x + px(34), bug.mid().y), c.glass, via, 0, 1.5f);
    const float v = width(Face::kBold, 17, when, 1.0f) + px(42);
    const Box date{
        ImVec2(view.lo.x + in, view.lo.y + in),
        ImVec2(view.lo.x + in + v, view.lo.y + in + px(32))};
    draw->AddRectFilled(date.lo, date.hi, IM_COL32(3, 9, 19, 190), px(3));
    const bool blink = still() || std::fmod(ImGui::GetTime(), 1.4) < 0.9;
    lamp(
        draw,
        ImVec2(date.lo.x + px(17), date.mid().y),
        13,
        blink ? IM_COL32(255, 74, 62, 255) : IM_COL32(96, 34, 34, 255));
    text(draw, Face::kBold, 17, ImVec2(date.lo.x + px(32), date.mid().y), c.glass, when, 0, 1.0f);
  } else {
    drawPlace(draw, Place::kSpace, pane(view).lo, pane(view).hi);
    screenLines(draw, pane(view));
    text(draw, Face::kBody, 24, view.mid(), c.glassDim, "No news.", 0.5f);
  }
  piece(draw, Piece::kWindow, view.lo, view.hi);

  // The headlines, each a key.
  piece(draw, Piece::kInset, list.lo, list.hi);
  const float pad = px(8), rows = static_cast<float>(std::max<std::size_t>(pages.size(), 1));
  const float tall = std::min(px(46), std::floor((list.h() - 2 * pad) / rows));
  for (std::size_t i = 0; i < pages.size(); ++i) {
    const Box row{
        ImVec2(list.lo.x + pad, list.lo.y + pad + static_cast<float>(i) * tall),
        ImVec2(list.hi.x - pad, list.lo.y + pad + static_cast<float>(i + 1) * tall)};
    const Headline line = headline(game, pages[i].subject, activities);
    const bool on = i == ui.newsItem;
    const auto state =
        hit(line.words + "##headline" + std::to_string(i + 1),
            row.lo,
            ImVec2(row.hi.x, row.hi.y - px(1)));
    if (state.pressed)
      ui.newsItem = i;
    if (on) {
      draw->AddRectFilled(row.lo, ImVec2(row.hi.x, row.hi.y - px(2)), fade(c.accent, 0.24f), px(3));
      draw->AddRectFilled(row.lo, ImVec2(row.lo.x + px(4), row.hi.y - px(2)), c.accent);
    } else if (state.hovered) {
      draw->AddRectFilled(row.lo, ImVec2(row.hi.x, row.hi.y - px(2)), fade(c.accent, 0.10f), px(3));
    }
    const float y = row.mid().y - px(1), x = row.lo.x + px(46);
    icon(draw, line.icon, ImVec2(row.lo.x + px(25), y), 21, line.light);
    float right = row.hi.x - px(10);
    if (line.arrow != 0) {
      icon(draw, Icon::kArrow, ImVec2(right - px(7), y), 13, line.light, line.arrow > 0 ? 0 : 2);
      right -= px(22);
    }
    if (!line.value.empty()) {
      const bool words = pages[i].subject.kind == NewsKind::kMarket;
      text(
          draw,
          words ? Face::kBold : Face::kFigures,
          18,
          ImVec2(right, y),
          line.light,
          line.value,
          1);
      right -= width(words ? Face::kBold : Face::kFigures, 18, line.value) + px(12);
    }
    if (line.player) {
      lamp(draw, ImVec2(right - px(7), y), 14, colourOf(game, line.player));
      right -= px(22);
    }
    fitText(
        draw,
        on ? Face::kBold : Face::kBody,
        19,
        ImVec2(x, y),
        on ? c.glass : lerp(c.glassDim, c.glass, 0.55f),
        line.words,
        right - x);
  }

  // The keys. The arrow keys turn the pages too.
  takeKeys({ImGuiKey_LeftArrow, ImGuiKey_RightArrow});
  const float y0 = body.hi.y - keys, wide = px(168);
  const bool more = ui.newsItem + 1 < pages.size();
  const bool back = button(
                        labels.previous,
                        ImVec2(body.lo.x, y0),
                        ImVec2(body.lo.x + wide, body.hi.y),
                        ui.newsItem > 0,
                        Icon::kPrevious,
                        20) ||
      (ui.newsItem > 0 && ImGui::IsKeyPressed(ImGuiKey_LeftArrow));
  const float mid = (view.lo.x + view.hi.x) * 0.5f;
  if (!pages.empty())
    text(
        draw,
        Face::kFigures,
        21,
        ImVec2(mid, (y0 + body.hi.y) * 0.5f),
        c.ink,
        std::to_string(ui.newsItem + 1) + " of " + std::to_string(pages.size()),
        0.5f);
  const bool next = button(
                        labels.next,
                        ImVec2(view.hi.x - wide, y0),
                        ImVec2(view.hi.x, body.hi.y),
                        more,
                        Icon::kNext,
                        20) ||
      (more && ImGui::IsKeyPressed(ImGuiKey_RightArrow));
  if (next)
    ui.newsItem = q::nextNewsItem(ui.newsItem, pages.size());
  else if (back)
    ui.newsItem = q::previousNewsItem(ui.newsItem, pages.size());
  if (primary(labels.exit, ImVec2(list.lo.x, y0), body.hi))
    ui.modal = Modal::None;
  endDialog();
}

} // namespace eos::frontend
