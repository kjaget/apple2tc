#pragma once

#include <cstddef>

namespace eos::frontend::host {

// A picture in the program, as its PNG file. CMakeLists.txt writes a table of them, except with
// MSVC, where they are resources.
struct Picture {
  const char *path; // below frontend/
  const unsigned char *data;
  std::size_t size;
};

// Decodes the embedded pictures into textures and turns them on: those of the modules and the
// stations (setModuleArtTexture, setStationArtTexture) and those of the looks (skin::textures()).
// One that fails stays off, and why is printed: the screens then do without it. Call once, with
// the OpenGL context current, as it has to be in every frame: the backdrops are loaded when they
// are first seen.
void loadArt();

} // namespace eos::frontend::host
