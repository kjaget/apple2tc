#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>

#include "imgui.h"

// The looks of the front end. A look is data: an image of interface pieces that are stretched
// to size (art/skin/pieces.py), a set of colours and a few fonts. The screens draw with the calls
// below and hardly ask which look is on. No game rule, no SDL.
//
// Sizes are pixels at 1920 x 1080 and are scaled to the window by px().
namespace eos::skin {

// The grey one, metal and vacuum tube displays, and the blue one, lines on the big board.
enum class Look { kFlightDeck, kMissionControl, kCount };
inline constexpr std::size_t kLooks = static_cast<std::size_t>(Look::kCount);

enum class Piece {
  kPanel,
  kHead,
  kInset,
  kCard,
  kCardOn,
  kButton,
  kButtonHot,
  kButtonDown,
  kButtonOff,
  kPrimary,
  kPrimaryHot,
  kPrimaryDown,
  kPrimaryOff,
  kTab,
  kTabHot,
  kTabOn,
  kTrack,
  kFill,
  kSeg,
  kSegOn,
  kTile,
  kTileHot,
  kTileOn,
  kBar,
  kFoot,
  kPlate,
  kLamp,
  kField,
  kWindow,
  kTank,
  kTankFront,
  kCount
};

enum class Icon {
#include "data/icons.inc"
  kCount,
  kNone
};

enum class Face { kBody, kBold, kHead, kFigures, kReadout, kCount };

// The pictures of the places a station can be, and of the title.
// kSpace is the open sky behind the map of the worlds, kAscent the way up from the launch site.
// kDesert, kCape and kPad are seen from the ground, for the news; what stands there stands at
// kGround of the picture.
enum class Place {
  kTitle,
  kLowEarth,
  kMoon,
  kMars,
  kJupiter,
  kSaturn,
  kLagrange,
  kSpace,
  kAscent,
  kDesert,
  kCape,
  kPad,
  kMercury,
  kVenus,
  kUranus,
  kNeptune,
  kPluto,
  kCount
};
inline constexpr float kGround = 652.0f; // px from the upper end of its 1080
Place placeOf(std::size_t planet, std::size_t body);

struct Colours {
  ImU32 ink, dim; // on panels
  ImU32 glass, glassDim; // on dark displays
  ImU32 accent; // what is chosen or lit
  ImU32 readout, money; // the two displays of the top bar
  ImU32 good, bad, warn; // on panels
  ImU32 goodGlass, badGlass; // on dark displays
  ImU32 button, buttonDown, buttonOff, primary, primaryOff, tab, tabOn, head; // text on them
};

// How the place the station is at is seen: between the two consoles from bar to foot, or over the
// whole screen with the panels upon it.
enum class View { kOpen, kWhole, kCount };
View view();
void setView(View view);
void nextView();
const char *viewName(View view);

// The name of the game and its letters, from art/skin/name.py.
struct Name {
  const char *text;
  float wide, high; // of the title, in units of the letters
  float unit; // px
  float mark; // how wide the mark of the bar is, which is 132 high
  const char *tag; // the line under the title
};
inline constexpr Name kName =
#include "data/name.inc"
    ;

// The worlds on the map of the probes, by the game's number of the planet: the name of the
// pictures, the turn on its ring round the Sun in degrees, and in px the size of the globe and of
// its picture.
struct World {
  const char *file;
  float turn, size, room;
};
inline constexpr World kWorlds[] = {
#include "data/worlds.inc"
};
inline constexpr std::size_t kWorldCount = sizeof kWorlds / sizeof kWorlds[0];

// The moons, by the game's numbers of the planet and the place; `half` is half their size in px in
// their cell of 256 px, 7 cells a row.
struct Moon {
  std::uint8_t planet, body;
  float half;
};
inline constexpr Moon kMoons[] = {
#include "data/moons.inc"
};
inline constexpr std::size_t kMoonCount = sizeof kMoons / sizeof kMoons[0];

// The two kinds of shuttle, and where the cargo bay is in the picture of each, in parts of it.
enum class Vehicle { kOrbiter, kLifter, kCount };
struct Bay {
  float left, right, top, foot;
};
inline constexpr Bay kBays[] = {
#include "data/vehicles.inc"
};

// The modules as cargo, twice as large as on the station: where each is in their picture, in px.
struct Cargo {
  std::uint16_t x, y, wide, high;
};
inline constexpr Cargo kCargo[] = {
#include "data/cargo.inc"
};
inline constexpr ImVec2 kCargoSheet(
#include "data/cargo_size.inc"
);
inline constexpr float kCargoCell = 128.0f;

struct Textures {
  std::array<ImTextureID, kLooks> pieces{}, grain{}, page{};
  // Loads the picture of a place. They are large and one or two are seen at a time, so each is
  // loaded when it is first seen (placePicture).
  ImTextureID (*place)(Place){};
  ImTextureID name{}, mark{}; // the letters of the title, and the mark in the bar
  ImTextureID icons{};
  std::array<ImTextureID, kWorldCount> globes{}, worlds{}; // for the map, and from close by
  ImTextureID sun{}, moons{};
  std::array<ImTextureID, static_cast<std::size_t>(Vehicle::kCount)> vehicles{};
  ImTextureID cargo{};
  ImTextureID stack{}, tank{}, probe{}; // the launch, its tank to be tinted, and a deep space probe
  ImTextureID relay{}; // the satellite that joins the players of a network game
  std::array<ImTextureID, 3> flames{};
  std::array<ImTextureID, 7> patches{}; // of the missions
  ImTextureID glider{}; // an orbiter from its side, on its wheels
};
Textures &textures();
ImTextureID placePicture(Place place); // 0 when there is none
// Gives the current context the fonts of the looks. To be called again when another context had
// its turn (Fonts.cpp).
void loadFonts();
// `scale` makes a size mean the same height of the capitals in all fonts. Of a font whose digits
// differ in width, `mono` false, the figures are set in cells of one width.
void setFont(Face face, ImFont *font, float scale, bool mono);
void setSegmentFont(ImFont *font, float scale); // the displays of the Flight Deck

Look look();
void setLook(Look look); // from the next beginFrame() on
Look chosenLook(); // the one it takes up then
void nextLook();
const char *lookName(Look look);
Look lookNamed(const std::string &name, Look other); // `other` when none has that name
// While it lives, pieces and sizes are those of another look and scale: for a small picture of it.
class Sample {
public:
  Sample(Look look, float scale);
  ~Sample();
  Sample(const Sample &) = delete;
  Sample &operator=(const Sample &) = delete;

private:
  Look look_;
  float scale_;
};
const Colours &colours();

// Sets the ImGui style of the current context, for what the screens leave to it. Call it for a new
// context; beginFrame() does it when the look or the scale has changed.
void applyStyle();
// Once a frame, before ImGui::NewFrame(): takes up the look, and the scale of the window.
void beginFrame();
float scale();
float px(float at1080);
// Everything a step larger, on a page that is then smaller by as much: 1600 x 900 px instead of
// 1920 x 1080. In a small window it is always so.
bool largeText();
bool largeChosen(); // whatever the window
void setLargeText(bool large);
bool smallWindow();
float windowScale(); // without that step; for pictures made of dots

inline constexpr float kTopHeight = 84.0f;
inline constexpr float kFootHeight = 44.0f;

// What the keys F8, F10 and F11 are set to; F8 only where a place is seen.
std::string skinKeys(bool place);

// For checks and pictures of the pages: the station without its grid at once, not after some
// seconds; and what moves to its place is there at once.
bool bare();
void setBare(bool bare);
bool still();
void setStill(bool still);

// ---- drawing
// Fades what the calls below draw, until it is set back to 1.
void setAlpha(float alpha);
void piece(ImDrawList *draw, Piece piece, ImVec2 lo, ImVec2 hi, ImU32 tint = IM_COL32_WHITE);
// A panel with its grain and, when `title` is not empty, a heading. Returns the top of its inside.
float panel(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    const std::string &title = {},
    Icon icon = Icon::kNone);
// The two parts of it: the plate, and the heading of a box on it (which returns the same).
void ground(ImDrawList *draw, ImVec2 lo, ImVec2 hi);
float heading(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    const std::string &title,
    Icon icon = Icon::kNone);
// The heading of a box that shows one of several things: a tab for each, and `chosen` is the one
// whose tab is lit. A press on another tab changes it. Returns the same as heading().
struct Heading {
  const char *title; // and its label, "<title>##heading"
  Icon icon;
};
float headings(
    ImDrawList *draw,
    ImVec2 lo,
    ImVec2 hi,
    std::initializer_list<Heading> tabs,
    std::size_t &chosen);
void icon(
    ImDrawList *draw,
    Icon icon,
    ImVec2 middle,
    float size,
    ImU32 colour,
    int quarterTurns = 0);
float width(Face face, float size, const std::string &text, float track = 0.0f);
// `at.y` is the middle of the capitals. align 0: text starts at at.x, 1: ends there, .5: middle.
void text(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &text,
    float align = 0.0f,
    float track = 0.0f);
// Made smaller, down to 75%, and then cut, to fit in `room` pixels. Returns false when it was cut.
// Figures are never cut, only made smaller still: without its last digits a number is another one.
bool fitText(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &text,
    float room,
    float align = 0.0f,
    float track = 0.0f);
// The words in lines no wider than `room`, `step` pixels apart; at.y is the middle of the capitals
// of the first. Runs of blanks and line ends count as one blank. Returns the number of lines; with
// `draw` nullptr it only counts them. No more than `most` lines: the last takes the rest, as
// fitText() does.
int wrapped(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &words,
    float room,
    float step,
    float align = 0.0f,
    int most = 100);
std::string upper(std::string text);
// A bar of `use` against `have`.
void gauge(ImDrawList *draw, ImVec2 lo, ImVec2 hi, int use, int have);
// A bar filled to `part` (0..1) in a colour.
void bar(ImDrawList *draw, ImVec2 lo, ImVec2 hi, float part, ImU32 colour);
void lamp(ImDrawList *draw, ImVec2 middle, float size, ImU32 colour);
// A picture that covers the rectangle, cut at its sides; `focus` moves the cut (.5 middle).
void cover(
    ImDrawList *draw,
    ImTextureID image,
    ImVec2 lo,
    ImVec2 hi,
    float focusX = 0.5f,
    float focusY = 0.5f,
    float rounding = 0.0f);
// The picture of a place. Its dots stay whole: it is cut to the box, not scaled to it.
void drawPlace(
    ImDrawList *draw,
    Place place,
    ImVec2 lo,
    ImVec2 hi,
    float focusY = 0.5f,
    float rounding = 0.0f);
// Where the point `at` of that picture is on the screen, in px of its 1920 x 1080.
ImVec2 placePoint(ImVec2 lo, ImVec2 hi, float focusY, ImVec2 at);
// A picture as it is; nothing when it was not loaded.
void picture(
    ImDrawList *draw,
    ImTextureID image,
    ImVec2 lo,
    ImVec2 hi,
    ImU32 tint = IM_COL32_WHITE);
// A module as cargo in the middle of the box, a cell of it `cell` pixels wide at most. False when
// there is no picture of it.
bool cargo(
    ImDrawList *draw,
    std::size_t module,
    ImVec2 lo,
    ImVec2 hi,
    float cell,
    ImU32 tint = IM_COL32_WHITE);
// The background of a page of figures.
void page();
// The mark of the game at the left end of the bar. Returns where it ends.
float drawMark(ImDrawList *draw);

// ---- widgets, placed on the screen. `label` is what is shown up to "##".
struct Pressed {
  bool pressed, hovered, held;
};
Pressed hit(const std::string &label, ImVec2 lo, ImVec2 hi, bool enabled = true);
bool button(
    const std::string &label,
    ImVec2 lo,
    ImVec2 hi,
    bool enabled = true,
    Icon icon = Icon::kNone,
    float size = 20.0f);
bool primary(
    const std::string &label,
    ImVec2 lo,
    ImVec2 hi,
    bool enabled = true,
    Icon icon = Icon::kNone);
// One part of a switch; `colour` lights it when it is on.
bool segment(
    const std::string &label,
    ImVec2 lo,
    ImVec2 hi,
    bool on,
    ImU32 colour,
    bool enabled = true,
    float size = 18.0f,
    Icon icon = Icon::kNone);
// A switch with a caption and, under it, what it does; it fills the box. `label` is what it is
// called, `title` what is shown. Returns true when `value` changed.
bool toggle(
    const std::string &label,
    const std::string &title,
    const std::string &note,
    ImVec2 lo,
    ImVec2 hi,
    bool &value);

ImU32 fade(ImU32 colour, float alpha);
ImU32 lerp(ImU32 a, ImU32 b, float t);

// What a module is used for, as its lights show it.
inline constexpr ImU32 kResearchLight = IM_COL32(236, 92, 214, 255);
inline constexpr ImU32 kCommerceLight = IM_COL32(78, 222, 112, 255);
inline constexpr ImU32 kSupportLight = IM_COL32(255, 190, 70, 255);
inline constexpr ImU32 kOffLight = IM_COL32(150, 158, 170, 255);
// What research finds, and money that comes in and goes out.
inline constexpr ImU32 kEnhanceLight = IM_COL32(96, 212, 240, 255);
inline constexpr ImU32 kBreakLight = IM_COL32(255, 190, 70, 255);
inline constexpr ImU32 kEarnLight = IM_COL32(94, 222, 118, 255);
inline constexpr ImU32 kSpendLight = IM_COL32(255, 128, 72, 255);

} // namespace eos::skin
