#include "Options.hpp"

#include <cmath>
#include <string>

#include "../skin/Shell.hpp"
#include "../skin/Skin.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

using namespace skin;

// A page in a look and a view, drawn small from their own pieces.
void miniature(ImDrawList *draw, Look look, View view, const Box &box) {
  draw->PushClipRect(box.lo, box.hi, true);
  {
    const Sample sample(look, box.w() / 1920.0f);
    const float k = scale();
    const auto at = [&](float x, float y) { return ImVec2(box.lo.x + x * k, box.lo.y + y * k); };
    const auto place = placePicture(Place::kLowEarth);
    // The blue one is made of lines, too thin to be seen at this size.
    const auto line = [&](ImVec2 a, ImVec2 b, float strength) {
      if (look == Look::kMissionControl)
        draw->AddRect(
            ImVec2(std::round(a.x), std::round(a.y)),
            ImVec2(std::round(b.x), std::round(b.y)),
            fade(colours().accent, strength));
    };
    const auto rows = [&](Piece which, float x0, float x1, float y, float high, int count) {
      for (int i = 0; i < count; ++i, y += high + 12) {
        piece(draw, which, at(x0, y), at(x1, y + high));
        line(at(x0, y), at(x1, y + high), 0.30f);
      }
    };
    const bool open = view == View::kOpen;
    const float edge = open ? 0.0f : 24.0f, top = 100, foot = 1026;
    if (open)
      cover(draw, place, at(460, top), at(1440, foot), 0.5f, 0.62f);
    else
      cover(draw, place, box.lo, box.hi);
    // The sides: consoles that go on beyond the edges of the screen, or panels.
    const float out = open ? 60.0f : 0.0f;
    ground(draw, at(edge - out, top + edge - out), at(460 + edge, foot - edge + out));
    ground(draw, at(1440 - edge, top + edge - out), at(1920 - edge + out, foot - edge + out));
    line(at(edge - out, top + edge - out), at(460 + edge, foot - edge + out), 0.65f);
    line(at(1440 - edge, top + edge - out), at(1920 - edge + out, foot - edge + out), 0.65f);
    rows(Piece::kTile, edge + 24, 436 + edge, top + edge + 90, 84, open ? 8 : 7);
    rows(Piece::kCard, 1464 - edge, 1896 - edge, top + edge + 90, 200, 3);
    if (!open) {
      piece(draw, Piece::kPlate, at(520, top + edge), at(1400, top + edge + 130));
      line(at(520, top + edge), at(1400, top + edge + 130), 0.65f);
    }
    piece(draw, Piece::kBar, at(-20, -20), at(1940, top));
    for (int i = 0; i < 6; ++i) {
      const float x = 180 + 104 * static_cast<float>(i);
      piece(draw, i == 1 ? Piece::kTabOn : Piece::kTab, at(x, 14), at(x + 92, 88));
    }
    piece(draw, Piece::kPrimary, at(1600, 14), at(1900, 88));
    piece(draw, Piece::kFoot, at(-20, foot), at(1940, 1100));
    line(at(-20, -20), at(1940, top), 0.65f);
    line(at(-20, foot), at(1940, 1100), 0.65f);
  }
  draw->PopClipRect();
}

// A choice with its picture. True when it is pressed.
bool pictureChoice(
    const std::string &label,
    const char *note,
    Look look,
    View view,
    bool on,
    const Box &box) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const auto state = hit(label, box.lo, box.hi);
  piece(draw, on ? Piece::kTileOn : state.hovered ? Piece::kTileHot : Piece::kTile, box.lo, box.hi);
  const float in = px(7), line = px(34);
  miniature(
      draw,
      look,
      view,
      {ImVec2(box.lo.x + in, box.lo.y + in), ImVec2(box.hi.x - in, box.hi.y - line)});
  const float y = box.hi.y - line * 0.5f - px(1);
  text(
      draw,
      Face::kBold,
      20,
      ImVec2(box.lo.x + px(12), y),
      on ? c.accent : c.glass,
      label.substr(0, label.find("##")));
  text(draw, Face::kBody, 18, ImVec2(box.hi.x - px(12), y), c.glassDim, note, 1);
  return state.pressed;
}

} // namespace

void drawOptionsModal(UiState &ui) {
  constexpr float kWide = 320, kHigh = 180 + 34, kGap = 14, kCaption = 30, kApart = 16;
  constexpr float kTall = 48 + 6 + 2 * (kCaption + kHigh + kApart) + kCaption + 38 + 22 + 46 + 22;
  Box body;
  if (!beginDialog(
          "##options",
          "Options",
          Icon::kGear,
          2 * kWide + kGap + 52,
          kTall,
          ui.modal == Modal::Options,
          body))
    return;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float wide = px(kWide), high = px(kHigh), gap = px(kGap), caption = px(kCaption);
  const float left = body.mid().x - wide - gap * 0.5f, right = left + 2 * wide + gap;
  float y = body.lo.y + px(2);
  const auto part = [&](const char *title, const char *key) {
    text(draw, Face::kBold, 18, ImVec2(left + px(2), y + caption * 0.42f), c.ink, title, 0, 1.0f);
    text(draw, Face::kBody, 17, ImVec2(right - px(2), y + caption * 0.42f), c.dim, key, 1);
    y += caption;
  };
  const auto box = [&](int i, float tall) {
    const ImVec2 lo(left + static_cast<float>(i) * (wide + gap), y);
    return Box{lo, ImVec2(lo.x + wide, y + tall)};
  };

  part("LOOK", "F10");
  const Look look = chosenLook();
  if (pictureChoice(
          "Mission Control##look",
          "Blue",
          Look::kMissionControl,
          view(),
          look == Look::kMissionControl,
          box(0, high)))
    setLook(Look::kMissionControl);
  if (pictureChoice(
          "Flight Deck##look",
          "Grey",
          Look::kFlightDeck,
          view(),
          look == Look::kFlightDeck,
          box(1, high)))
    setLook(Look::kFlightDeck);
  y += high + px(kApart);

  part("VIEW", "F8");
  if (pictureChoice(
          "Open##view", "Between consoles", look, View::kOpen, view() == View::kOpen, box(0, high)))
    setView(View::kOpen);
  if (pictureChoice(
          "Whole screen##view",
          "Behind the panels",
          look,
          View::kWhole,
          view() == View::kWhole,
          box(1, high)))
    setView(View::kWhole);
  y += high + px(kApart);

  part("TEXT", "F11");
  const bool small = smallWindow();
  const Box normal = box(0, px(38)), large = box(1, px(38));
  if (segment("Normal##text", normal.lo, normal.hi, !largeText(), c.accent, !small, 19))
    setLargeText(false);
  if (segment("Large##text", large.lo, large.hi, largeText(), c.accent, !small, 19))
    setLargeText(true);
  y += px(38 + 22);
  if (small)
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(2), y + px(23)),
        c.dim,
        "In a small window the text is always large.",
        2 * wide - px(150));
  if (button("Close", ImVec2(right - px(150), y), ImVec2(right, y + px(46))))
    ui.modal = Modal::None;
  endDialog();
}

} // namespace eos::frontend
