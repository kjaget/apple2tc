#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "../../game/queries/Activities.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

// What the Encyclopedia and other dialogs show in a picture: worlds and their moons, the types of
// station, what these are built from, and the technologies.
namespace eos::frontend {

// The globe of a world or a moon in a square of `size` pixels; the large ones fill it. The places
// in the orbit of the Earth are shown on a chart of the Earth and the Moon.
void drawBody(
    ImDrawList *draw,
    std::size_t planet,
    std::size_t body,
    ImVec2 middle,
    float size,
    ImU32 tint = IM_COL32_WHITE);
// True when the place is a moon with a globe of its own.
bool isMoon(std::size_t planet, std::size_t body);

// A type of station when it is complete, by its class byte; for one of modules a station as it can
// be built from them.
void typePicture(ImDrawList *draw, std::uint8_t code, const skin::Box &box);
// Settlements: their picture is seen from above and has no sky round it.
bool onGround(std::uint8_t code);
// The sign of a type, for the ones that are built from modules.
skin::Icon typeIcon(std::uint8_t code);
ImU32 typeLight(std::uint8_t code);
// The tip of a type at the mouse: what such a station does and what it needs, by its class byte. A
// station that is of several types has a part for each. Below that stands `refused`, why the type
// cannot be had now. Without anything to say there is no tip.
void typeTip(std::uint8_t code, const std::string &refused = {});

// So many of a module, with its picture; without one it is ore.
void partTile(
    ImDrawList *draw,
    const skin::Box &box,
    const std::string &count,
    const std::string &name,
    std::optional<std::size_t> module);

// A module at work on a technology: its beam opens (`open` 0..1) on the sign of it. `stage` is how
// much of the box is free from above.
void technologyPicture(
    ImDrawList *draw,
    const skin::Box &box,
    float stage,
    const game::queries::ActivityInfo &activity,
    float open = 1.0f);

} // namespace eos::frontend
