#pragma once

#include "Scene.hpp"
#include "imgui.h"

// Small stages for one thing to be shown on: the News and the Encyclopedia.
namespace eos::skin {

// The part of a box under a Piece::kWindow that a picture may fill: it does not look out at the
// round corners of the frame.
Box pane(const Box &window);
// A dark hall with lines on its floor that run to a horizon, which glows in the colour of `light`.
void studio(ImDrawList *draw, const Box &box, ImU32 light);
// The lines of a screen over a picture, darker towards its corners.
void screenLines(ImDrawList *draw, const Box &box);
// A sign in a ring of light, `size` px wide.
void emblem(ImDrawList *draw, Icon icon, ImVec2 middle, float size, ImU32 light);
// Steps that rise from left to right, `lit` of `steps` alight.
void meter(ImDrawList *draw, const Box &box, int steps, int lit, ImU32 light);
// An orbiter on its wheels, `wide` pixels long, that stands or rolls on the ground at `ground`,
// which is below its middle; with its shadow.
void drawGlider(ImDrawList *draw, ImVec2 ground, float wide, ImU32 tint = IM_COL32_WHITE);

} // namespace eos::skin
