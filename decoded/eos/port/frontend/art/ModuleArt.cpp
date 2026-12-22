#include "ModuleArt.hpp"

namespace eos::frontend {

namespace {

using game::construction::Rotation;
using game::construction::UseState;

struct Entry {
  std::uint8_t module, state, rotation;
  ModuleSprite sprite;
};

#include "ModuleArtTable.inc"

ImTextureID gTexture = 0;

const ModuleSprite *find(std::size_t module, unsigned state, unsigned rotation) {
  for (const auto &entry : kEntries) {
    if (entry.module == module && entry.state == state && entry.rotation == rotation)
      return &entry.sprite;
  }
  return nullptr;
}

} // namespace

const ModuleSprite *moduleSprite(std::size_t module, UseState use, Rotation rotation) {
  const auto turn = static_cast<unsigned>(rotation);
  const unsigned state = use == UseState::kInactive ? 2 : use == UseState::kCommerce ? 1 : 0;
  const auto *sprite = find(module, state, turn);
  return sprite != nullptr ? sprite : find(module, 0, turn);
}

void setModuleArtTexture(ImTextureID texture) {
  gTexture = texture;
}

bool moduleArtLoaded() {
  return gTexture != 0;
}

void drawModuleSprite(
    ImDrawList *draw,
    const ModuleSprite &sprite,
    ImVec2 lo,
    ImVec2 hi,
    float alpha) {
  draw->AddImage(
      gTexture,
      lo,
      hi,
      ImVec2(sprite.x / kSheetWidth, sprite.y / kSheetHeight),
      ImVec2(
          (sprite.x + sprite.width * kCellPx) / kSheetWidth,
          (sprite.y + sprite.height * kCellPx) / kSheetHeight),
      IM_COL32(255, 255, 255, static_cast<int>(alpha * 255.0f)));
}

// The band colours of style() in art/round3/render.py.
ImU32 groupColour(game::queries::ModuleGroup group) {
  using Group = game::queries::ModuleGroup;
  switch (group) {
  case Group::kCore:
    return IM_COL32(0xd8, 0x60, 0x2a, 255);
  case Group::kEnergy:
    return IM_COL32(0xdc, 0xab, 0x2c, 255);
  case Group::kComm:
    return IM_COL32(0x2b, 0x8f, 0xc4, 255);
  case Group::kResource:
    return IM_COL32(0x47, 0x9a, 0x50, 255);
  case Group::kShuttle:
    return IM_COL32(0xc0, 0x40, 0x3a, 255);
  case Group::kFabrication:
    return IM_COL32(0x95, 0x65, 0xbd, 255);
  case Group::kCargo:
    return IM_COL32(0xc9, 0xae, 0x88, 255);
  case Group::kOther:
    break;
  }
  return IM_COL32(0x8b, 0x92, 0xa0, 255);
}

} // namespace eos::frontend
