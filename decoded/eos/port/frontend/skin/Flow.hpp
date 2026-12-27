#pragma once

#include <vector>

#include "imgui.h"

// What runs through the view from one side to the other: beams of light and streams of money.
namespace eos::skin {

using Line = std::vector<ImVec2>;

// From a to b in a soft S that leaves and arrives level.
Line sweep(ImVec2 a, ImVec2 b);
// From a, level, to b, which it reaches from above, as water falls over an edge.
Line fall(ImVec2 a, ImVec2 b);
// From a down to b in a soft S.
Line drop(ImVec2 a, ImVec2 b);
// Through the corners, each rounded by `radius` or as much as there is room for.
Line pipe(const std::vector<ImVec2> &corners, float radius);
// A line of points a few pixels apart, so that light can run along it.
Line spaced(const Line &line, float step);

float length(const Line &line);

// A band along the line, `from` and `to` thick at its ends and with these colours there. Lighter
// waves run along it when `running` is above 0 (their strength). `start` is where the line begins
// on the way of the waves: they go on from one line into the next when that is where it ends.
void stream(
    ImDrawList *draw,
    const Line &line,
    float from,
    float to,
    ImU32 first,
    ImU32 last,
    float running = 0.0f,
    float start = 0.0f);
// A band between two edges, measured straight up and down: their points stand above each other. It
// has colours and waves as a stream has.
void ribbon(
    ImDrawList *draw,
    const Line &upper,
    const Line &lower,
    ImU32 first,
    ImU32 last,
    float running = 0.0f,
    float start = 0.0f);
// A thin beam with a glow round it. Lights of the colours `pulses` run along it.
void beam(
    ImDrawList *draw,
    const Line &line,
    float width,
    ImU32 colour,
    float strength,
    const std::vector<ImU32> &pulses = {});
// The same path, but only marked: what could run there.
void dashes(ImDrawList *draw, const Line &line, float width, ImU32 colour);
// A pipe of metal and glass, `width` wide outside. What runs in it, of the colour given, is seen
// as bright as `strength`; 0: it is empty.
void tube(ImDrawList *draw, const Line &line, float width, ImU32 colour, float strength);
// A clamp round a pipe or a stream, `high` pixels, its middle at `at`.
void collar(ImDrawList *draw, ImVec2 at, float high);
// Where a line meets a console. `strength` 0: nothing runs there.
void socket(ImDrawList *draw, ImVec2 at, ImU32 colour, float strength);

} // namespace eos::skin
