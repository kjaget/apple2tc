#pragma once

// What the screens share beyond the drawing calls: the pictures of the modules, the displays of
// the bar, and the place of the station that is chosen on the Stations page.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <string>

#include "../../game/queries/Stations.hpp"
#include "../UiState.hpp"
#include "../art/ModuleArt.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

namespace eos::frontend {

// The colour of a player on every screen.
inline ImU32 playerColour(game::PlayerColor colour) {
  switch (colour) {
  case game::PlayerColor::kAmber:
    return IM_COL32(230, 170, 50, 255);
  case game::PlayerColor::kGreen:
    return IM_COL32(90, 210, 100, 255);
  case game::PlayerColor::kViolet:
    return IM_COL32(170, 120, 230, 255);
  case game::PlayerColor::kCyan:
    return IM_COL32(70, 210, 220, 255);
  }
  return IM_COL32(200, 200, 200, 255);
}

// Two letters for a name where there is no room for it.
inline std::string initials(const std::string &name) {
  const auto space = name.find(' ');
  if (space != std::string::npos && space > 0 && space + 1 < name.size())
    return skin::upper(std::string{name[0], name[space + 1]});
  return skin::upper(name.substr(0, 2));
}

// The sign of a technology, by the game's number of it.
inline skin::Icon activityIcon(std::size_t activity) {
  return static_cast<skin::Icon>(
      static_cast<std::size_t>(skin::Icon::kEnergy) + std::min<std::size_t>(activity, 15));
}

// The globe of a world, `size` pixels wide without its rings.
inline void drawGlobe(
    ImDrawList *draw,
    std::size_t planet,
    ImVec2 mid,
    float size,
    ImU32 tint = IM_COL32_WHITE) {
  if (planet >= skin::kWorldCount)
    return;
  const auto &world = skin::kWorlds[planet];
  const float half = size * 0.5f *
      (planet == 5 ? 1.35f : world.room / world.size); // the rings of Saturn need room
  skin::picture(
      draw,
      skin::textures().globes[planet],
      ImVec2(mid.x - half, mid.y - half),
      ImVec2(mid.x + half, mid.y + half),
      tint);
}

// The module's picture, as large as it goes in the middle of the box.
inline void pictureIn(
    ImDrawList *draw,
    std::size_t module,
    game::construction::UseState use,
    game::construction::Rotation rotation,
    const skin::Box &box,
    float alpha = 1.0f) {
  const auto *sprite = moduleArtLoaded() ? moduleSprite(module, use, rotation) : nullptr;
  if (sprite == nullptr)
    return;
  const float cell = std::min(
      {box.w() / static_cast<float>(sprite->width),
       box.h() / static_cast<float>(sprite->height),
       skin::px(64)});
  const ImVec2 half(
      cell * static_cast<float>(sprite->width) * 0.5f,
      cell * static_cast<float>(sprite->height) * 0.5f),
      mid = box.mid();
  drawModuleSprite(
      draw,
      *sprite,
      ImVec2(mid.x - half.x, mid.y - half.y),
      ImVec2(mid.x + half.x, mid.y + half.y),
      alpha);
}

inline void modulePicture(
    ImDrawList *draw,
    std::size_t module,
    const skin::Box &box,
    float alpha = 1.0f,
    game::construction::UseState use = game::construction::UseState::kCommerce) {
  pictureIn(draw, module, use, game::construction::Rotation::kZero, box, alpha);
}

// On the dark displays of the Flight Deck a dark field needs a rim: while it lives, fields have
// one.
class FieldRim {
public:
  FieldRim() : on_(skin::look() == skin::Look::kFlightDeck) {
    if (on_) {
      ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(36, 44, 47, 255));
      ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(104, 118, 123, 255));
    }
  }
  ~FieldRim() {
    if (on_)
      ImGui::PopStyleColor(2);
  }
  FieldRim(const FieldRim &) = delete;
  FieldRim &operator=(const FieldRim &) = delete;

private:
  bool on_;
};

// The field of an amount of money, `wide` pixels, its middle at the height `mid`. `red`: what is
// typed is no good.
inline void moneyField(
    const std::string &label,
    MoneyEntry &entry,
    float left,
    float mid,
    float wide,
    bool enabled,
    const std::function<bool()> &red) {
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase);
  const ImVec2 spot(left, std::round(mid - ImGui::GetFrameHeight() * 0.5f));
  ImGui::SetCursorScreenPos(spot);
  ImGui::BeginDisabled(!enabled);
  {
    const FieldRim rim;
    imgui::moneyInput(label, entry, wide);
  }
  ImGui::EndDisabled();
  if (red())
    imgui::markBadField(label, spot, wide);
  ImGui::PopFont();
}

// The two displays of the bar. The date, and how many quarters of the mission have gone: `limit` 0
// is one without an end.
inline void dateDisplay(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    const std::string &when,
    unsigned quarter,
    unsigned limit,
    bool ended) {
  using namespace skin;
  const auto &c = colours();
  piece(draw, Piece::kInset, lo, hi);
  text(draw, Face::kReadout, 24, ImVec2(lo.x + px(15), lo.y + px(23)), c.readout, upper(when));
  std::string count = (ended ? "ENDED Q" : "QTR ") + std::to_string(quarter);
  if (limit != 0 && !ended)
    count += "/" + std::to_string(limit);
  text(draw, Face::kBold, 18, ImVec2(hi.x - px(13), lo.y + px(23)), c.glassDim, count, 1);
  // A box for each quarter of the mission, or the four of the year when it has no end.
  const unsigned boxes = limit != 0 && limit <= 60 ? limit : 4;
  const unsigned done = boxes == 4 && limit != 4 ? (quarter + 3) % 4 + 1 : quarter;
  const float a = lo.x + px(14), b = hi.x - px(13), step = (b - a) / static_cast<float>(boxes);
  for (unsigned i = 0; i < boxes; ++i) {
    const ImVec2 p(std::round(a + step * static_cast<float>(i)), lo.y + px(44));
    const ImVec2 r(
        std::round(a + step * static_cast<float>(i + 1)) - std::max(1.0f, px(2)), lo.y + px(55));
    draw->AddRectFilled(
        p,
        r,
        i + 1 < done        ? fade(c.readout, 0.62f)
            : i + 1 == done ? c.money
                            : fade(c.readout, 0.15f));
  }
}

// The money, and under it how it changed or, without a change, `note`.
inline void cashDisplay(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    const std::string &cash,
    const std::string &change,
    bool down,
    const std::string &note = {}) {
  using namespace skin;
  const auto &c = colours();
  piece(draw, Piece::kInset, lo, hi);
  text(draw, Face::kBold, 18, ImVec2(lo.x + px(14), lo.y + px(22)), c.glassDim, "CASH");
  text(draw, Face::kBold, 18, ImVec2(lo.x + px(14), lo.y + px(48)), c.glassDim, "MCR");
  const float room = hi.x - lo.x - px(34) - width(Face::kBold, 18, "CASH");
  const float size =
      std::min(29.0f, 29.0f * room / std::max(1.0f, width(Face::kReadout, 29, cash)));
  text(draw, Face::kReadout, size, ImVec2(hi.x - px(14), lo.y + px(22)), c.money, cash, 1);
  if (change.empty()) {
    text(draw, Face::kBody, 18, ImVec2(hi.x - px(14), lo.y + px(48)), c.glassDim, note, 1);
    return;
  }
  const ImU32 tint = down ? c.badGlass : c.goodGlass;
  const float w = width(Face::kFigures, 19, change);
  text(draw, Face::kFigures, 19, ImVec2(hi.x - px(14), lo.y + px(49)), tint, change, 1);
  icon(draw, Icon::kArrow, ImVec2(hi.x - px(27) - w, lo.y + px(49)), 14, tint, down ? 2 : 0);
}

// Where the station chosen on the Stations page is, or the player's first one.
inline skin::Place chosenPlace(const game::Game &game, const UiState &ui) {
  const auto list = game::queries::stations(game, ui.player);
  const auto chosen =
      std::find_if(list.begin(), list.end(), [&](const auto &s) { return s.index == ui.station; });
  if (list.empty())
    return skin::Place::kLowEarth;
  const auto &station = chosen != list.end() ? *chosen : list.front();
  return skin::placeOf(station.planet, station.body);
}

// The light of a technology level, and the level as a number: a hundred to the letter.
inline ImU32 levelLight(char letter) {
  switch (letter) {
  case 'A':
    return IM_COL32(118, 164, 226, 255);
  case 'B':
    return IM_COL32(70, 208, 200, 255);
  case 'C':
    return IM_COL32(112, 222, 112, 255);
  default:
    return IM_COL32(255, 200, 72, 255);
  }
}

inline int levelValue(char letter, unsigned progress) {
  return (static_cast<unsigned char>(letter) - 'A') * 100 + static_cast<int>(progress);
}

} // namespace eos::frontend
