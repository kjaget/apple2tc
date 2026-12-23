#pragma once

#include <cstdint>

#include "imgui.h"

// The pictures of the stations built from delivered cargo (Space Hospital to Ore Mine), shown
// in place of the grid as the original does (op 4C). Each station has four: a quarter, half and
// three quarters built, and complete. One image for each stage (station_art_25.png to _100.png)
// and the place of each picture in it (StationArtTable.inc), all written by
// art/pack_stations.py. The host loads the images and gives their textures to
// setStationArtTexture.
namespace eos::frontend {

inline constexpr int kStationArtStages = 4;

// stage is 1 (a quarter built) to 4 (complete). Texture 0 (the start value) turns its pictures
// off.
void setStationArtTexture(int stage, ImTextureID texture);

// How far a station is: 0 (under a quarter of its cargo) to 3, and 4 only when complete.
int stationArtStage(int have, int needed, bool complete);

// True when all pictures are on and the class has them.
bool hasStationPicture(std::uint8_t stationClass);

// Draws the picture of the stage in the square at `lo`. Stage 0 has nothing built: the complete
// station is drawn as a plan, dim and blue. Call only when hasStationPicture().
void drawStationPicture(
    ImDrawList *draw,
    std::uint8_t stationClass,
    int stage,
    ImVec2 lo,
    float side);

} // namespace eos::frontend
