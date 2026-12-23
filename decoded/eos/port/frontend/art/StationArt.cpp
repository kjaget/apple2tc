#include "StationArt.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace eos::frontend {

namespace {

struct Entry {
  std::uint8_t stationClass, stage;
  std::uint16_t x, y, width, height, left, top;
};

#include "StationArtTable.inc"

static_assert(sizeof(kSheetHeight) / sizeof(kSheetHeight[0]) == kStationArtStages);

std::array<ImTextureID, kStationArtStages> gTextures{};

const Entry *find(std::uint8_t stationClass, int stage) {
  for (const auto &entry : kEntries) {
    if (entry.stationClass == stationClass && entry.stage == stage)
      return &entry;
  }
  return nullptr;
}

} // namespace

void setStationArtTexture(int stage, ImTextureID texture) {
  gTextures.at(static_cast<std::size_t>(stage - 1)) = texture;
}

int stationArtStage(int have, int needed, bool complete) {
  if (complete)
    return kStationArtStages;
  if (needed <= 0)
    return 0;
  return std::clamp(have * kStationArtStages / needed, 0, kStationArtStages - 1);
}

bool hasStationPicture(std::uint8_t stationClass) {
  for (int stage = 1; stage <= kStationArtStages; ++stage) {
    if (gTextures[static_cast<std::size_t>(stage - 1)] == 0 ||
        find(stationClass, stage) == nullptr)
      return false;
  }
  return true;
}

void drawStationPicture(
    ImDrawList *draw,
    std::uint8_t stationClass,
    int stage,
    ImVec2 lo,
    float side) {
  const bool plan = stage == 0;
  const auto *entry = find(stationClass, plan ? kStationArtStages : stage);
  if (entry == nullptr)
    return;
  const auto sheet = static_cast<std::size_t>(entry->stage - 1);
  const float height = kSheetHeight[sheet];
  const float scale = side / kPicturePx;
  const ImVec2 at(lo.x + entry->left * scale, lo.y + entry->top * scale);
  draw->AddImage(
      gTextures[sheet],
      at,
      ImVec2(at.x + entry->width * scale, at.y + entry->height * scale),
      ImVec2(entry->x / kSheetWidth, entry->y / height),
      ImVec2((entry->x + entry->width) / kSheetWidth, (entry->y + entry->height) / height),
      plan ? IM_COL32(48, 78, 140, 255) : IM_COL32_WHITE);
}

} // namespace eos::frontend
