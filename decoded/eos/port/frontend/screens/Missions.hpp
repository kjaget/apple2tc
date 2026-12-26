#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "../../game/queries/Texts.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

// How a mission looks: its patch, the place where it is decided, and what is built there.
namespace eos::frontend {

inline constexpr std::size_t kMissions = 7; // records 0-6; record 7 is not offered

skin::Place missionPlace(std::size_t mission);
// "Low Earth Orbit", in the words of its briefing.
const char *missionWhere(std::size_t mission);
// The sewn patch, `size` px wide and high.
void missionPatch(
    ImDrawList *draw,
    std::size_t mission,
    ImVec2 middle,
    float size,
    float alpha = 1.0f);
// What the mission is about, as large as it goes in the box; over the picture of its place.
void missionObject(ImDrawList *draw, std::size_t mission, const skin::Box &box);

// "Goal 300, 16 quarters": what wins and how long there is.
std::string missionLine(const game::queries::MissionFacts &facts);
// Goal, length and end in three displays, beside each other or, `upright`, above each other.
void missionFigures(
    ImDrawList *draw,
    const game::queries::MissionFacts &facts,
    const skin::Box &box,
    bool upright = false);
// The mission in a frame: its place with what is built there, its patch and its name under `kind`.
void missionShow(
    ImDrawList *draw,
    std::size_t mission,
    const skin::Box &view,
    const std::string &kind,
    const std::string &name);

// The launch of a shuttle, nose up, `high` pixels from its foot to the tip of its tank, its fire
// below it.
void drawLaunch(ImDrawList *draw, ImVec2 foot, float high, ImU32 tank, bool fire = true);
// A picture from the ground of another world: in a frame, as a camera sees it.
void surveyPicture(ImDrawList *draw, std::uint8_t stationClass, int stage, const skin::Box &box);

} // namespace eos::frontend
