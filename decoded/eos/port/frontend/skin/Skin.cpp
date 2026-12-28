#include "Skin.hpp"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <iterator>
#include <optional>

#include "../imgui/Widgets.hpp"
#include "imgui_internal.h"

namespace eos::skin {

namespace {

struct PieceAt {
  short x, y, inside, corner;
};
constexpr PieceAt kPieces[] = {
#include "data/pieces.inc"
};
static_assert(std::size(kPieces) == static_cast<std::size_t>(Piece::kCount));
constexpr float kRoom = 8.0f, kTexels = 2.0f;
constexpr ImVec2 kSheet(1344.0f, 1216.0f), kIconSheet(576.0f, 648.0f);

constexpr ImU32 hex(unsigned rgb, unsigned a = 255) {
  return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, a);
}

constexpr std::array<Colours, kLooks> kColours{{
    // Flight Deck: engraved white, amber and vacuum tube displays.
    {hex(0xf0f1ea), hex(0xb7bfbd), hex(0xe6ece4), hex(0x93a19e), hex(0xffc561),
     hex(0x7ff3dc), hex(0xffb347), hex(0x86ea94), hex(0xff7a63), hex(0xffbe55),
     hex(0x86ea94), hex(0xff7a63), hex(0x23282a), hex(0x23282a), hex(0x3f4745),
     hex(0x260c02), hex(0x9a918a), hex(0xd3dad6), hex(0x2d1e02), hex(0xf0f1ea)},
    // Mission Control: cyan lines, amber for what matters.
    {hex(0xd2f0ff), hex(0x76b0cc), hex(0xd2f0ff), hex(0x76b0cc), hex(0x62d8ff),
     hex(0x8fe6ff), hex(0xffb648), hex(0x74f2a4), hex(0xff7474), hex(0xffb648),
     hex(0x74f2a4), hex(0xff7474), hex(0xc4edff), hex(0x04202e), hex(0x40708a),
     hex(0x2a1600), hex(0x7a6a4c), hex(0x97d6f2), hex(0x03202f), hex(0xe4f7ff)},
}};

struct FaceOf {
  ImFont *font = nullptr;
  float scale = 1.0f;
  bool mono = true;
};

struct State {
  Look look = Look::kMissionControl, next = Look::kMissionControl;
  View view = View::kOpen;
  bool large = false, bare = false, still = false;
  float alpha = 1.0f;
  float window = 1.0f, scale = 1.0f;
  Textures textures;
  std::array<std::optional<ImTextureID>, static_cast<std::size_t>(Place::kCount)> places;
  std::array<FaceOf, static_cast<std::size_t>(Face::kCount)> faces;
  FaceOf segments;
} g;

const FaceOf &faceOf(Face face) {
  if (g.look == Look::kFlightDeck && face == Face::kReadout && g.segments.font != nullptr)
    return g.segments;
  return g.faces[static_cast<std::size_t>(face)];
}

ImVec4 rgba(ImU32 c) {
  return ImGui::ColorConvertU32ToFloat4(c);
}

} // namespace

Textures &textures() {
  return g.textures;
}

ImTextureID placePicture(Place place) {
  if (g.textures.place == nullptr)
    return 0;
  auto &image = g.places[static_cast<std::size_t>(place)];
  if (!image)
    image = g.textures.place(place);
  return *image;
}

void setFont(Face face, ImFont *font, float scale, bool mono) {
  g.faces[static_cast<std::size_t>(face)] = {font, scale, mono};
}
void setSegmentFont(ImFont *font, float scale) {
  g.segments = {font, scale, true};
}

View view() {
  return g.view;
}
void setView(View view) {
  g.view = view;
}
void nextView() {
  g.view = static_cast<View>((static_cast<int>(g.view) + 1) % static_cast<int>(View::kCount));
}
const char *viewName(View view) {
  constexpr const char *kNames[] = {"Open", "Whole screen"};
  return kNames[static_cast<int>(view)];
}

bool smallWindow() {
  return g.window < 0.8f;
}
bool largeText() {
  return g.large || smallWindow();
}
bool largeChosen() {
  return g.large;
}
void setLargeText(bool large) {
  g.large = large;
}
float windowScale() {
  return g.window;
}
bool bare() {
  return g.bare;
}
void setBare(bool bare) {
  g.bare = bare;
}
bool still() {
  return g.still;
}
void setStill(bool still) {
  g.still = still;
}

std::string skinKeys(bool place) {
  return (place ? std::string("F8 View: ") + viewName(g.view) + "     " : std::string()) +
      "F10 Look: " + lookName(g.look) +
      (smallWindow() ? ""
           : g.large ? "     F11 Text: Large"
                     : "     F11 Text: Normal");
}

Look look() {
  return g.look;
}
void setLook(Look look) {
  g.next = look;
}
Look chosenLook() {
  return g.next;
}
void nextLook() {
  setLook(g.next == Look::kMissionControl ? Look::kFlightDeck : Look::kMissionControl);
}
const Colours &colours() {
  return kColours[static_cast<std::size_t>(g.look)];
}
float scale() {
  return g.scale;
}
float px(float v) {
  return std::round(v * g.scale);
}

const char *lookName(Look look) {
  constexpr const char *kNames[] = {"Flight Deck", "Mission Control"};
  return kNames[static_cast<int>(look)];
}

Look lookNamed(const std::string &name, Look other) {
  for (const Look look : {Look::kFlightDeck, Look::kMissionControl}) {
    if (name == lookName(look))
      return look;
  }
  return other;
}

ImU32 fade(ImU32 colour, float alpha) {
  const auto a = static_cast<ImU32>(static_cast<float>(colour >> IM_COL32_A_SHIFT) * alpha + 0.5f);
  return (colour & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

ImU32 lerp(ImU32 a, ImU32 b, float t) {
  return ImGui::GetColorU32(ImLerp(rgba(a), rgba(b), t));
}

void applyStyle() {
  const Look look = g.look = g.next;
  ImGuiStyle &style = ImGui::GetStyle();
  style = ImGuiStyle();
  ImGui::StyleColorsDark();
  const auto &body = faceOf(Face::kBody);
  if (body.font != nullptr)
    ImGui::GetIO().FontDefault = body.font;
  const auto &c = colours();
  auto set = [&](ImGuiCol id, ImU32 colour) { style.Colors[id] = rgba(colour); };
  set(ImGuiCol_Text, c.ink);
  set(ImGuiCol_TextDisabled, c.dim);
  set(ImGuiCol_ChildBg, hex(0, 0));
  set(ImGuiCol_PopupBg, look == Look::kFlightDeck ? hex(0x1a2022) : hex(0x061726));
  set(ImGuiCol_Border, look == Look::kFlightDeck ? hex(0x0d1011) : hex(0x1f6184));
  set(ImGuiCol_FrameBg, look == Look::kFlightDeck ? hex(0x0c1011) : hex(0x03101e));
  set(ImGuiCol_ScrollbarBg, hex(0, 60));
  set(ImGuiCol_ScrollbarGrab, look == Look::kFlightDeck ? hex(0x7c8689) : hex(0x2a7ba3));
  set(ImGuiCol_ScrollbarGrabHovered, c.accent);
  set(ImGuiCol_ScrollbarGrabActive, c.accent);
  set(ImGuiCol_ModalWindowDimBg, hex(0x02060a, 150));
  set(ImGuiCol_NavCursor, c.accent);
  const float k = g.scale;
  style.FontSizeBase = std::round(22.0f * body.scale * k);
  style.WindowPadding = ImVec2(12 * k, 10 * k);
  style.FramePadding = ImVec2(11 * k, 6 * k);
  style.ItemSpacing = ImVec2(10 * k, 7 * k);
  style.ScrollbarSize = 14 * k;
  style.WindowBorderSize = 0;
  style.ChildBorderSize = 1;
  style.FrameBorderSize = 1;
  style.PopupBorderSize = 1;
  style.FrameRounding = style.PopupRounding = style.ChildRounding = style.ScrollbarRounding =
      look == Look::kMissionControl ? 0.0f : 4 * k;
}

Sample::Sample(Look look, float scale) : look_(g.look), scale_(g.scale) {
  g.look = look;
  g.scale = scale;
}
Sample::~Sample() {
  g.look = look_;
  g.scale = scale_;
}

void beginFrame() {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  g.window = std::clamp(std::min(size.x / 1920.0f, size.y / 1080.0f), 0.5f, 3.0f);
  const float now = g.window * (largeText() ? 1.2f : 1.0f);
  if (g.next != g.look || std::fabs(now - g.scale) > 0.001f) {
    g.scale = now;
    applyStyle();
  }
}

Place placeOf(std::size_t planet, std::size_t body) {
  switch (planet) {
  case 0:
    return Place::kMercury;
  case 1:
    return Place::kVenus;
  case 2:
    return body == 0 ? Place::kLowEarth : body == 3 ? Place::kMoon : Place::kLagrange;
  case 3:
    return Place::kMars;
  case 4:
    return Place::kJupiter;
  case 5:
    return Place::kSaturn;
  case 6:
    return Place::kUranus;
  case 7:
    return Place::kNeptune;
  case 8:
    return Place::kPluto;
  default:
    return Place::kLagrange;
  }
}

// ---------------------------------------------------------------- drawing

void piece(ImDrawList *draw, Piece which, ImVec2 lo, ImVec2 hi, ImU32 tint) {
  const auto image = g.textures.pieces[static_cast<std::size_t>(g.look)];
  lo = ImVec2(std::round(lo.x), std::round(lo.y));
  hi = ImVec2(std::round(hi.x), std::round(hi.y));
  if (image == 0 || hi.x <= lo.x || hi.y <= lo.y)
    return;
  if (g.alpha < 1.0f)
    tint = fade(tint, g.alpha);
  const auto &at = kPieces[static_cast<std::size_t>(which)];
  const float room = kRoom * g.scale;
  const float corner =
      std::min(static_cast<float>(at.corner) * g.scale, std::min(hi.x - lo.x, hi.y - lo.y) * 0.5f);
  const float x[4] = {lo.x - room, lo.x + corner, hi.x - corner, hi.x + room};
  const float y[4] = {lo.y - room, lo.y + corner, hi.y - corner, hi.y + room};
  const float in[4] = {
      0.0f, kRoom + at.corner, kRoom + at.inside - at.corner, 2 * kRoom + at.inside};
  float u[4], v[4];
  for (int i = 0; i < 4; ++i) {
    u[i] = (at.x + in[i] * kTexels) / kSheet.x;
    v[i] = (at.y + in[i] * kTexels) / kSheet.y;
  }
  const bool frame = which == Piece::kWindow; // nothing in the middle
  draw->PushTexture(image);
  draw->PrimReserve(frame ? 48 : 54, frame ? 32 : 36);
  for (int j = 0; j < 3; ++j) {
    for (int i = 0; i < 3; ++i) {
      if (frame && i == 1 && j == 1)
        continue;
      draw->PrimRectUV(
          ImVec2(x[i], y[j]),
          ImVec2(x[i + 1], y[j + 1]),
          ImVec2(u[i], v[j]),
          ImVec2(u[i + 1], v[j + 1]),
          tint);
    }
  }
  draw->PopTexture();
}

void setAlpha(float alpha) {
  g.alpha = alpha;
}

float panel(ImDrawList *draw, ImVec2 lo, ImVec2 hi, const std::string &title, Icon mark) {
  ground(draw, lo, hi);
  return heading(draw, lo, hi, title, mark);
}

void ground(ImDrawList *draw, ImVec2 lo, ImVec2 hi) {
  piece(draw, Piece::kPanel, lo, hi);
  if (const auto grain = g.textures.grain[static_cast<std::size_t>(g.look)]) {
    // Tile by tile: ImGui's sampler does not repeat a texture.
    const float in = px(3), tile = 256.0f;
    const ImVec2 a(std::round(lo.x) + in, std::round(lo.y) + in),
        b(std::round(hi.x) - in, std::round(hi.y) - in);
    for (float y = std::floor(a.y / tile) * tile; y < b.y; y += tile) {
      for (float x = std::floor(a.x / tile) * tile; x < b.x; x += tile) {
        const ImVec2 p(std::max(x, a.x), std::max(y, a.y)),
            q(std::min(x + tile, b.x), std::min(y + tile, b.y));
        draw->AddImage(
            grain,
            p,
            q,
            ImVec2((p.x - x) / tile, (p.y - y) / tile),
            ImVec2((q.x - x) / tile, (q.y - y) / tile));
      }
    }
  }
}

namespace {

constexpr float kHeadingHeight = 48.0f; // with the air below it

// The plate of a heading on the Mission Control look; returns how wide it is, with `draw` nullptr
// without drawing it.
float headPlate(
    ImDrawList *draw,
    ImVec2 at,
    const std::string &name,
    Icon mark,
    ImU32 ink,
    ImU32 tint = IM_COL32_WHITE) {
  const float w = width(Face::kHead, 20, name, 1.5f) + px(mark == Icon::kNone ? 36 : 66);
  if (draw == nullptr)
    return w;
  piece(
      draw,
      Piece::kHead,
      ImVec2(at.x + px(1), at.y + px(1)),
      ImVec2(at.x + w, at.y + px(36)),
      tint);
  float x = at.x + px(14);
  if (mark != Icon::kNone) {
    icon(draw, mark, ImVec2(x + px(10), at.y + px(19)), 21, ink);
    x += px(30);
  }
  text(draw, Face::kHead, 20, ImVec2(x, at.y + px(19)), ink, name, 0, 1.5f);
  return w;
}

// Ticks along the rest of the edge, as on a scale.
void headTicks(ImDrawList *draw, float from, float to, float y) {
  for (float t = from + px(14); t < to - px(20); t += px(12))
    draw->AddRectFilled(
        ImVec2(t, y + px(4)), ImVec2(t + 1, y + px(9)), fade(colours().accent, 0.40f));
}

} // namespace

float heading(ImDrawList *draw, ImVec2 lo, ImVec2 hi, const std::string &title, Icon mark) {
  if (title.empty())
    return lo.y + px(14);
  const auto &c = colours();
  const float y = lo.y + px(25);
  const std::string name = upper(title);
  switch (g.look) {
  case Look::kFlightDeck: {
    // Engraved, between flow lines that turn down at the ends.
    const float w = width(Face::kHead, 22, name, 1.5f) + (mark == Icon::kNone ? 0 : px(32));
    const float mid = (lo.x + hi.x) * 0.5f, x0 = mid - w * 0.5f, a = lo.x + px(26),
                b = hi.x - px(26);
    if (mark != Icon::kNone)
      icon(draw, mark, ImVec2(x0 + px(11), y), 22, c.ink);
    text(
        draw,
        Face::kHead,
        22,
        ImVec2(x0 + (mark == Icon::kNone ? 0 : px(32)), y),
        c.ink,
        name,
        0,
        1.5f);
    const ImU32 line = fade(c.ink, 0.75f);
    const float t = std::max(1.0f, px(1.5f));
    if (x0 - px(12) > a) {
      draw->AddRectFilled(ImVec2(a, y), ImVec2(x0 - px(12), y + t), line);
      draw->AddRectFilled(ImVec2(a, y), ImVec2(a + t, y + px(8)), line);
      draw->AddRectFilled(ImVec2(x0 + w + px(12), y), ImVec2(b, y + t), line);
      draw->AddRectFilled(ImVec2(b - t, y), ImVec2(b, y + px(8)), line);
    }
    break;
  }
  default:
    headTicks(draw, lo.x + headPlate(draw, lo, name, mark, c.head), hi.x, lo.y);
    break;
  }
  return lo.y + px(kHeadingHeight);
}

float headings(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    std::initializer_list<Heading> tabs,
    std::size_t &chosen) {
  const auto &c = colours();
  const bool plates = g.look != Look::kFlightDeck;
  const std::size_t shown = chosen;
  std::size_t i = 0;
  float x = lo.x;
  const float gap = px(6), in = px(14),
              wide = (hi.x - lo.x - 2 * in - gap * static_cast<float>(tabs.size() - 1)) /
      static_cast<float>(tabs.size());
  for (const auto &tab : tabs) {
    const std::string name = upper(tab.title), label = std::string(tab.title) + "##heading";
    const bool lit = i == shown;
    // Plates side by side as wide as their names, or keys over the whole width.
    const ImVec2 a = plates ? ImVec2(x, lo.y) : ImVec2(x + in, lo.y + px(9)),
                 b = plates ? ImVec2(x + headPlate(nullptr, lo, name, tab.icon, 0), lo.y + px(36))
                            : ImVec2(a.x + wide, lo.y + px(41));
    const auto state = hit(label, a, b);
    if (lit)
      imgui::record(label + "##on", a, b, false);
    if (state.pressed)
      chosen = i;
    if (plates) {
      const float strength = lit ? 1.0f : state.hovered ? 0.75f : 0.42f;
      headPlate(
          draw,
          a,
          name,
          tab.icon,
          fade(c.head, lit ? 1.0f : 0.72f),
          fade(IM_COL32_WHITE, strength));
      x = b.x + px(3);
    } else {
      piece(draw, lit ? Piece::kTabOn : state.hovered ? Piece::kTabHot : Piece::kTab, a, b);
      const ImU32 ink = lit ? c.tabOn : c.tab;
      const float w = width(Face::kHead, 20, name, 1.2f) + px(30), y = (a.y + b.y) * 0.5f,
                  from = (a.x + b.x - w) * 0.5f;
      icon(draw, tab.icon, ImVec2(from + px(10), y), 21, ink);
      text(draw, Face::kHead, 20, ImVec2(from + px(30), y), ink, name, 0, 1.2f);
      x += wide + gap;
    }
    ++i;
  }
  if (plates)
    headTicks(draw, x, hi.x, lo.y);
  return lo.y + px(kHeadingHeight);
}

void icon(ImDrawList *draw, Icon which, ImVec2 middle, float size, ImU32 colour, int turns) {
  if (g.textures.icons == 0 || which == Icon::kNone)
    return;
  if (g.alpha < 1.0f)
    colour = fade(colour, g.alpha);
  const int i = static_cast<int>(which);
  const float x = static_cast<float>(i % 8) * 72 + 4, y = static_cast<float>(i / 8) * 72 + 4;
  const float h = size * g.scale * 0.5f;
  const ImVec2 at(std::round(middle.x - h) + h, std::round(middle.y - h) + h);
  const ImVec2 corner[4] = {
      {at.x - h, at.y - h}, {at.x + h, at.y - h}, {at.x + h, at.y + h}, {at.x - h, at.y + h}};
  const ImVec2 uv[4] = {
      {x / kIconSheet.x, y / kIconSheet.y},
      {(x + 64) / kIconSheet.x, y / kIconSheet.y},
      {(x + 64) / kIconSheet.x, (y + 64) / kIconSheet.y},
      {x / kIconSheet.x, (y + 64) / kIconSheet.y}};
  draw->AddImageQuad(
      g.textures.icons,
      corner[0],
      corner[1],
      corner[2],
      corner[3],
      uv[(4 - turns) % 4],
      uv[(5 - turns) % 4],
      uv[(6 - turns) % 4],
      uv[(7 - turns) % 4],
      colour);
}

namespace {

// The segment displays of the Flight Deck. The font's point has no width and its comma takes a
// whole cell, so the point is drawn here and the comma is left out.
bool segments(Face face) {
  return g.look == Look::kFlightDeck && face == Face::kReadout;
}
constexpr float kPointWide = 0.24f; // of the size

float segmentText(
    ImDrawList *draw,
    ImFont *font,
    float real,
    ImVec2 at,
    ImU32 colour,
    const std::string &label) {
  const float x0 = at.x;
  const float cell = font->CalcTextSizeA(real, FLT_MAX, 0.0f, "8").x;
  for (const char &ch : label) {
    if (ch == ',')
      continue;
    if (ch == '.') {
      if (draw != nullptr) {
        const float side = std::max(2.0f, std::round(real * 0.17f)), foot = std::round(at.y + real);
        draw->AddRectFilled(
            ImVec2(std::round(at.x + real * 0.02f), foot - side),
            ImVec2(std::round(at.x + real * 0.02f) + side, foot),
            colour,
            side * 0.25f);
      }
      at.x += real * kPointWide;
      continue;
    }
    if (draw != nullptr) {
      if (ch != ' ') // the segments that are not lit
        draw->AddText(font, real, at, fade(colour, 0.09f), "~");
      draw->AddText(font, real, at, colour, &ch, &ch + 1);
    }
    at.x += ch == ' ' ? cell * 0.5f : cell;
  }
  return at.x - x0;
}

// Figures in a font whose digits differ in width: every digit in the middle of a cell of whole
// pixels, so that columns line up and a changing number does not shake.
bool cells(Face face) {
  return !faceOf(face).mono && (face == Face::kFigures || face == Face::kReadout);
}

float cellText(
    ImDrawList *draw,
    ImFont *font,
    float real,
    ImVec2 at,
    ImU32 colour,
    const std::string &label) {
  ImFontBaked *baked = font->GetFontBaked(real);
  const float k = real / baked->Size, x0 = at.x;
  float ink = 0.0f;
  for (char digit = '0'; digit <= '9'; ++digit) {
    const auto *glyph = baked->FindGlyph(static_cast<ImWchar>(digit));
    ink = std::max(ink, glyph->X1 - glyph->X0);
  }
  const float cell = std::round(ink * k + real * 0.085f);
  for (const char &ch : label) {
    const auto *glyph = baked->FindGlyph(static_cast<ImWchar>(static_cast<unsigned char>(ch)));
    const bool digit = ch >= '0' && ch <= '9';
    const float left = digit ? (cell - (glyph->X1 - glyph->X0) * k) * 0.5f - glyph->X0 * k : 0.0f;
    if (draw != nullptr && ch != ' ')
      draw->AddText(font, real, ImVec2(std::round(at.x + left), at.y), colour, &ch, &ch + 1);
    at.x += digit ? cell : std::round(glyph->AdvanceX * k);
  }
  return at.x - x0;
}

} // namespace

float width(Face face, float size, const std::string &text, float track) {
  const auto &f = faceOf(face);
  if (f.font == nullptr || text.empty())
    return 0.0f;
  if (segments(face))
    return segmentText(nullptr, f.font, size * f.scale * g.scale, ImVec2(0, 0), 0, text);
  if (cells(face))
    return cellText(nullptr, f.font, size * f.scale * g.scale, ImVec2(0, 0), 0, text);
  const float w = f.font->CalcTextSizeA(size * f.scale * g.scale, FLT_MAX, 0.0f, text.c_str()).x;
  return w + track * g.scale * static_cast<float>(text.size() - 1);
}

void text(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &label,
    float align,
    float track) {
  const auto &f = faceOf(face);
  if (f.font == nullptr || label.empty())
    return;
  if (g.alpha < 1.0f)
    colour = fade(colour, g.alpha);
  const float real = size * f.scale * g.scale;
  // Placed by the capitals: the fonts differ in the room they keep above and below them.
  ImFontBaked *baked = f.font->GetFontBaked(real);
  const ImFontGlyph *h = baked->FindGlyph('H');
  const float middle = (h->Y0 + h->Y1) * 0.5f * real / baked->Size;
  const float wide = width(face, size, label, track);
  float x = std::round(at.x - align * wide);
  const float y = std::round(at.y - middle);
  imgui::record(label, ImVec2(x, at.y - real * 0.5f), ImVec2(x + wide, at.y + real * 0.5f), false);
  if (segments(face)) {
    segmentText(draw, f.font, real, ImVec2(x, y), colour, label);
    return;
  }
  if (cells(face)) {
    cellText(draw, f.font, real, ImVec2(x, y), colour, label);
    return;
  }
  if (track == 0.0f) {
    draw->AddText(f.font, real, ImVec2(x, y), colour, label.c_str());
    return;
  }
  for (const char &ch : label) {
    draw->AddText(f.font, real, ImVec2(x, y), colour, &ch, &ch + 1);
    x += f.font->CalcTextSizeA(real, FLT_MAX, 0.0f, &ch, &ch + 1).x + track * g.scale;
  }
}

bool fitText(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &label,
    float room,
    float align,
    float track) {
  std::string shown = label;
  const bool number = face == Face::kFigures || face == Face::kReadout;
  const float w = width(face, size, shown, track);
  if (w > room) {
    size *= std::max(
        number ? 0.0f : 0.75f, 0.98f * room / w); // a little less: widths come in whole pixels
    while (!number && shown.size() > 2 &&
           width(face, size, shown + (shown == label ? "" : "."), track) > room)
      shown.pop_back();
    if (shown != label) {
      shown += ".";
      imgui::record(label + "##cut", at, at, false);
    }
  }
  text(draw, face, size, at, colour, shown, align, track);
  return shown == label;
}

int wrapped(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &words,
    float room,
    float step,
    float align,
    int most) {
  int lines = 0;
  bool whole = true;
  std::string line;
  const auto tell = [&](const std::string &label) { // the whole as one text
    if (draw == nullptr || lines == 0)
      return;
    const float left = at.x - align * room, half = size * g.scale * 0.5f;
    imgui::record(
        label,
        ImVec2(left, at.y - half),
        ImVec2(left + room, at.y + step * static_cast<float>(lines - 1) + half),
        false);
  };
  const auto end = [&] {
    if (line.empty())
      return;
    if (draw != nullptr)
      whole = fitText(
                  draw,
                  face,
                  size,
                  ImVec2(at.x, at.y + step * static_cast<float>(lines)),
                  colour,
                  line,
                  room,
                  align) &&
          whole;
    ++lines;
    line.clear();
  };
  for (std::size_t from = 0; from < words.size();) {
    const std::size_t to = std::min(words.find_first_of(" \n", from), words.size());
    if (to > from) {
      const std::string word = words.substr(from, to - from);
      const std::string longer = line.empty() ? word : line + " " + word;
      const bool more = !line.empty() && lines + 1 < most && width(face, size, longer) > room;
      if (more)
        end();
      line = more ? word : longer;
    }
    from = to + 1;
  }
  end();
  tell(whole ? words : words + "##cut");
  return lines;
}

std::string upper(std::string text) {
  for (char &c : text)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return text;
}

void bar(ImDrawList *draw, ImVec2 lo, ImVec2 hi, float part, ImU32 colour) {
  piece(draw, Piece::kTrack, lo, hi);
  part = std::clamp(part, 0.0f, 1.0f);
  const float in = px(2);
  lo = ImVec2(std::round(lo.x) + in, std::round(lo.y) + in);
  hi = ImVec2(std::round(hi.x) - in, std::round(hi.y) - in);
  // Lamps in a row.
  const float step = std::max(3.0f, px(g.look == Look::kFlightDeck ? 6 : 5));
  const int count = std::max(1, static_cast<int>((hi.x - lo.x + 1) / step));
  const int lit = part <= 0.0f
      ? 0
      : std::max(1, static_cast<int>(std::lround(part * static_cast<float>(count))));
  for (int i = 0; i < count; ++i) {
    const float x = lo.x + static_cast<float>(i) * step;
    draw->AddRectFilled(
        ImVec2(x, lo.y),
        ImVec2(x + step - std::max(1.0f, px(1.5f)), hi.y),
        i < lit ? colour : fade(colour, 0.14f));
  }
}

void gauge(ImDrawList *draw, ImVec2 lo, ImVec2 hi, int use, int have) {
  const float part = have > 0 ? static_cast<float>(use) / static_cast<float>(have)
      : use > 0               ? 1.0f
                              : 0.0f;
  const ImU32 calm = g.look == Look::kMissionControl ? hex(0x4fcdf6) : hex(0x5fe07a);
  const ImU32 near = hex(0xffb347), over = hex(0xff5a48);
  bar(draw, lo, hi, part, part > 1.0f || (have == 0 && use > 0) ? over : part > 0.9f ? near : calm);
}

void lamp(ImDrawList *draw, ImVec2 middle, float size, ImU32 colour) {
  const float h = px(size) * 0.5f;
  draw->AddCircleFilled(middle, h * 1.9f, fade(colour, 0.16f));
  piece(
      draw,
      Piece::kLamp,
      ImVec2(middle.x - h, middle.y - h),
      ImVec2(middle.x + h, middle.y + h),
      colour);
}

void cover(
    ImDrawList *draw,
    ImTextureID image,
    ImVec2 lo,
    ImVec2 hi,
    float focusX,
    float focusY,
    float rounding) {
  if (image == 0)
    return;
  const float room = (hi.x - lo.x) / (hi.y - lo.y) / (16.0f / 9.0f);
  const ImVec2 part(std::min(1.0f, room), std::min(1.0f, 1.0f / room));
  const ImVec2 a((1 - part.x) * focusX, (1 - part.y) * focusY);
  draw->AddImageRounded(
      image, lo, hi, a, ImVec2(a.x + part.x, a.y + part.y), IM_COL32_WHITE, rounding);
}

void drawPlace(ImDrawList *draw, Place place, ImVec2 lo, ImVec2 hi, float focusY, float rounding) {
  const auto image = placePicture(place);
  if (image == 0)
    return;
  const ImVec2 full(1920.0f * g.window, 1080.0f * g.window);
  if (hi.x - lo.x > full.x + 1 || hi.y - lo.y > full.y + 1) { // a window of another shape
    cover(draw, image, lo, hi, 0.5f, focusY, rounding);
    return;
  }
  const ImVec2 part((hi.x - lo.x) / full.x, (hi.y - lo.y) / full.y);
  const ImVec2 a((1 - part.x) * 0.5f, (1 - part.y) * focusY);
  draw->AddImageRounded(
      image, lo, hi, a, ImVec2(a.x + part.x, a.y + part.y), IM_COL32_WHITE, rounding);
}

ImVec2 placePoint(ImVec2 lo, ImVec2 hi, float focusY, ImVec2 at) {
  // As in drawPlace, or in cover for a box larger than the picture.
  const float grow = std::max({g.window, (hi.x - lo.x) / 1920.0f, (hi.y - lo.y) / 1080.0f});
  return ImVec2(
      lo.x + at.x * grow - (1920.0f * grow - hi.x + lo.x) * 0.5f,
      lo.y + at.y * grow - (1080.0f * grow - hi.y + lo.y) * focusY);
}

void picture(ImDrawList *draw, ImTextureID image, ImVec2 lo, ImVec2 hi, ImU32 tint) {
  if (image != 0)
    draw->AddImage(
        image, lo, hi, ImVec2(0, 0), ImVec2(1, 1), g.alpha < 1.0f ? fade(tint, g.alpha) : tint);
}

bool cargo(ImDrawList *draw, std::size_t module, ImVec2 lo, ImVec2 hi, float cell, ImU32 tint) {
  if (g.textures.cargo == 0 || module >= std::size(kCargo) || kCargo[module].wide == 0)
    return false;
  const auto &part = kCargo[module];
  const float wide = part.wide, high = part.high;
  const float grow = std::min({(hi.x - lo.x) / wide, (hi.y - lo.y) / high, cell / kCargoCell});
  const ImVec2 at((lo.x + hi.x - wide * grow) * 0.5f, (lo.y + hi.y - high * grow) * 0.5f);
  draw->AddImage(
      g.textures.cargo,
      at,
      ImVec2(at.x + wide * grow, at.y + high * grow),
      ImVec2(part.x / kCargoSheet.x, part.y / kCargoSheet.y),
      ImVec2((part.x + wide) / kCargoSheet.x, (part.y + high) / kCargoSheet.y),
      g.alpha < 1.0f ? fade(tint, g.alpha) : tint);
  return true;
}

float drawMark(ImDrawList *draw) {
  const float units = kName.mark, logo = std::min(px(44), px(129) * 132 / units),
              right = px(14) + logo * units / 132;
  const ImU32 tint = g.look == Look::kFlightDeck ? hex(0xf6ecd0) : colours().accent;
  picture(
      draw,
      g.textures.mark,
      ImVec2(px(14), px(41) - logo * 0.5f),
      ImVec2(right, px(41) + logo * 0.5f),
      tint);
  return right;
}

void page() {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  cover(
      ImGui::GetBackgroundDrawList(),
      g.textures.page[static_cast<std::size_t>(g.look)],
      ImVec2(0, 0),
      size);
}

// ---------------------------------------------------------------- widgets

Pressed hit(const std::string &label, ImVec2 lo, ImVec2 hi, bool enabled) {
  ImGui::SetCursorScreenPos(lo);
  if (!enabled)
    ImGui::BeginDisabled();
  const ImVec2 size(std::max(1.0f, hi.x - lo.x), std::max(1.0f, hi.y - lo.y));
  const bool pressed = ImGui::InvisibleButton(label.c_str(), size, ImGuiButtonFlags_EnableNav);
  if (!enabled)
    ImGui::EndDisabled();
  imgui::record(label, lo, hi, enabled);
  return {enabled && pressed, enabled && ImGui::IsItemHovered(), enabled && ImGui::IsItemActive()};
}

namespace {

bool key(
    const std::string &label,
    ImVec2 lo,
    ImVec2 hi,
    bool enabled,
    Icon mark,
    bool big,
    float size) {
  const auto state = hit(label, lo, hi, enabled);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const int first = static_cast<int>(big ? Piece::kPrimary : Piece::kButton);
  const int which = !enabled ? 3 : state.held ? 2 : state.hovered ? 1 : 0;
  piece(draw, static_cast<Piece>(first + which), lo, hi);
  const auto &c = colours();
  const ImU32 ink = big ? (enabled ? c.primary : c.primaryOff)
      : !enabled        ? c.buttonOff
      : state.held      ? c.buttonDown
                        : c.button;
  const std::string shown = upper(label.substr(0, label.find("##")));
  const float push = state.held && g.look == Look::kFlightDeck ? px(1) : 0.0f;
  const float y = (lo.y + hi.y) * 0.5f + push;
  const float side = mark == Icon::kNone ? 0.0f : px(size * 1.25f);
  const float gap = mark == Icon::kNone || shown.empty() ? 0.0f : px(size * 0.5f);
  const float room = hi.x - lo.x - px(12) - side - gap;
  const Face face = big ? Face::kHead : Face::kBold;
  const float track = g.look == Look::kFlightDeck ? 0.6f : 0.0f;
  const float w = std::min(room, width(face, size, shown, track));
  float x = (lo.x + hi.x - w - side - gap) * 0.5f;
  if (mark != Icon::kNone) {
    icon(draw, mark, ImVec2(x + side * 0.5f, y), size * 1.25f, ink);
    x += side + gap;
  }
  fitText(draw, face, size, ImVec2(x, y), ink, shown, room, 0.0f, track);
  return state.pressed;
}

} // namespace

bool button(const std::string &label, ImVec2 lo, ImVec2 hi, bool enabled, Icon mark, float size) {
  return key(label, lo, hi, enabled, mark, false, size);
}

bool primary(const std::string &label, ImVec2 lo, ImVec2 hi, bool enabled, Icon mark) {
  return key(label, lo, hi, enabled, mark, true, 22.0f);
}

bool segment(
    const std::string &label,
    ImVec2 lo,
    ImVec2 hi,
    bool lit,
    ImU32 colour,
    bool enabled,
    float size,
    Icon mark) {
  const auto state = hit(label, lo, hi, enabled);
  if (lit)
    imgui::record(label + "##on", lo, hi, false);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, lit ? Piece::kSegOn : Piece::kSeg, lo, hi, lit ? colour : IM_COL32_WHITE);
  if (state.hovered && !lit)
    draw->AddRectFilled(
        ImVec2(lo.x + 2, lo.y + 2), ImVec2(hi.x - 2, hi.y - 2), fade(colour, 0.22f));
  const ImU32 off = colours().glassDim, ink = lit ? hex(0x101418) : enabled ? off : fade(off, 0.5f);
  const std::string shown = upper(label.substr(0, label.find("##")));
  const float side = mark == Icon::kNone ? 0.0f : px(size * 1.5f);
  const float room = hi.x - lo.x - px(8) - side,
              wide = std::min(room, width(Face::kBold, size, shown)), y = (lo.y + hi.y) * 0.5f;
  const float x = (lo.x + hi.x - wide - side) * 0.5f;
  if (mark != Icon::kNone)
    icon(draw, mark, ImVec2(x + side * 0.38f, y), size * 1.1f, ink);
  fitText(draw, Face::kBold, size, ImVec2(x + side, y), ink, shown, room);
  return state.pressed;
}

bool toggle(
    const std::string &label,
    const std::string &title,
    const std::string &note,
    ImVec2 lo,
    ImVec2 hi,
    bool &value) {
  const auto state = hit(label, lo, hi);
  if (state.pressed)
    value = !value;
  if (value)
    imgui::record(label + "##on", lo, hi, false);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float mid = std::round((lo.y + hi.y) * 0.5f);
  if (state.hovered)
    draw->AddRectFilled(lo, hi, fade(c.accent, 0.10f), px(3));
  // The slot, and the key in it at the right when it is on.
  const ImVec2 a(lo.x + px(2), mid - px(12)), b(a.x + px(50), mid + px(12));
  piece(draw, Piece::kTrack, a, b);
  const ImU32 light = c.goodGlass;
  if (value)
    draw->AddRectFilled(
        ImVec2(a.x + px(3), a.y + px(3)),
        ImVec2(b.x - px(3), b.y - px(3)),
        fade(light, 0.42f),
        px(2));
  const float key = px(22), x = value ? b.x - key - px(1) : a.x + px(1);
  piece(
      draw,
      state.hovered ? Piece::kButtonHot : Piece::kButton,
      ImVec2(x, a.y + px(1)),
      ImVec2(x + key, b.y - px(1)));
  draw->AddRectFilled(
      ImVec2(x + px(9), mid - px(5)),
      ImVec2(x + px(13), mid + px(5)),
      value ? light : fade(c.button, 0.35f),
      px(1));
  const float text0 = b.x + px(12), room = hi.x - text0 - px(4);
  if (note.empty()) {
    fitText(draw, Face::kBold, 19, ImVec2(text0, mid), value ? c.ink : c.dim, title, room);
  } else {
    fitText(draw, Face::kBold, 19, ImVec2(text0, mid - px(11)), value ? c.ink : c.dim, title, room);
    fitText(draw, Face::kBody, 17, ImVec2(text0, mid + px(11)), c.dim, note, room);
  }
  return state.pressed;
}

} // namespace eos::skin
