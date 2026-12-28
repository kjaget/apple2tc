#pragma once

#include <cstddef>
#include <initializer_list>
#include <string>

#include "Skin.hpp"
#include "imgui.h"

// A page with the place in it that the chosen station orbits. At the sides of the screen are the
// things to work with, and the view between them shows what they are about: the station, the
// labs at work on the technologies, the money that comes and goes.
namespace eos::skin {

// Of every window: it stays where it is, and what is on it draws its own ground.
inline constexpr ImGuiWindowFlags kFixedWindow = ImGuiWindowFlags_NoDecoration |
    ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoScrollWithMouse;

struct Box {
  ImVec2 lo, hi;
  float w() const {
    return hi.x - lo.x;
  }
  float h() const {
    return hi.y - lo.y;
  }
  ImVec2 mid() const {
    return ImVec2((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
  }
};

// Opens a window at the box, behind the dialogs: the bar, the foot, the page between them. End it
// with ImGui::End().
void beginFixed(const char *name, const Box &box);

struct Scene {
  Box left, right; // the sides
  Box view; // between them
  Box head; // the upper end of the view, with the name of what is seen
  Box page; // from the bar to the foot
  // The open view: the sides are consoles that reach the edges of the screen. Else they are
  // panels, and the place is all round them.
  bool consoles;
  float gap; // between two parts of a side
};

// Opens the window `name` between the bar and the foot and draws the place. `left`, `right` and
// `head` are the sizes of the sides and of the head, in px.
Scene beginScene(const char *name, Place place, float left, float right, float head);
// To be called when all is drawn in the view, before the sides are.
void sceneSides(const Scene &scene);
// One part of a side, a stretch of its console or a panel, with its heading. Returns the top of
// its inside.
float scenePart(
    const Scene &scene,
    const Box &part,
    const std::string &title,
    Icon icon = Icon::kNone);
// The same with tabs in place of the heading (headings()).
float scenePart(
    const Scene &scene,
    const Box &part,
    std::initializer_list<Heading> tabs,
    std::size_t &chosen);
// The plate of the head, where the view has one.
void sceneHead(const Scene &scene);
void endScene();

// A part of the page that scrolls. End it with ImGui::EndChild().
void beginRegion(const char *id, const Box &box);
// A caption over a figure on a dark display.
void figure(
    ImDrawList *draw,
    const Box &box,
    const char *caption,
    const std::string &value,
    ImU32 colour);
// Text on the view, readable over space and planet alike: on a soft shadow.
void viewText(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &text,
    float align = 0.0f,
    float track = 0.0f);

} // namespace eos::skin
