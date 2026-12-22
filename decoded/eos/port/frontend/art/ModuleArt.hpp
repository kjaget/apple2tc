#pragma once

#include <cstddef>
#include <cstdint>

#include "../../game/construction/Construction.hpp"
#include "../../game/queries/Modules.hpp"
#include "imgui.h"

// The module pictures: one image (module_art.png) and the place of each sprite in it
// (ModuleArtTable.inc), both written by art/pack.py. The host loads the image and gives its
// texture to setModuleArtTexture. Without a texture, or for a module with no picture yet,
// nothing is drawn and the caller shows its plain cells.
namespace eos::frontend {

struct ModuleSprite {
  std::uint16_t x, y; // px in the image
  std::uint8_t width, height; // cells
  std::uint16_t cells; // cells the picture covers: bit 4 * row + column, from the top left
};

// nullptr when the module has no picture. A module with no use has one state.
const ModuleSprite *moduleSprite(
    std::size_t module,
    game::construction::UseState use,
    game::construction::Rotation rotation);

// 0 (the start value) turns the pictures off.
void setModuleArtTexture(ImTextureID texture);
bool moduleArtLoaded();

// Draws the picture over the rectangle of its footprint. Call only when moduleArtLoaded().
void drawModuleSprite(
    ImDrawList *draw,
    const ModuleSprite &sprite,
    ImVec2 lo,
    ImVec2 hi,
    float alpha = 1.0f);

// The colour of a module group: the band on its pictures and its heading in the list.
ImU32 groupColour(game::queries::ModuleGroup group);

} // namespace eos::frontend
