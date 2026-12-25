#include "ArtTexture.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#ifdef _MSC_VER
#include <windows.h>
#endif

#include <cstddef>
#include <cstdio>

#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"

#ifndef _MSC_VER
// module_art.png and station_art_25.png to _100.png, written by embed.cmake.
extern const unsigned char kModuleArtPng[];
extern const std::size_t kModuleArtPngSize;
extern const unsigned char kStationArt25Png[];
extern const std::size_t kStationArt25PngSize;
extern const unsigned char kStationArt50Png[];
extern const std::size_t kStationArt50PngSize;
extern const unsigned char kStationArt75Png[];
extern const std::size_t kStationArt75PngSize;
extern const unsigned char kStationArt100Png[];
extern const std::size_t kStationArt100PngSize;
#endif

namespace eos::frontend::host {

namespace {

enum class Art { Module, Station25, Station50, Station75, Station100 };

struct Png {
  const unsigned char *data;
  std::size_t size;
};

// The embedded PNG file: an RCDATA resource with MSVC (art.rc, written by
// CMakeLists.txt), else an array written by embed.cmake. {nullptr, 0} on failure.
Png embeddedPng(Art art) {
#ifdef _MSC_VER
  const char *const names[] = {
      "kModuleArtPng",
      "kStationArt25Png",
      "kStationArt50Png",
      "kStationArt75Png",
      "kStationArt100Png"};
  const HRSRC resource =
      FindResourceA(nullptr, names[static_cast<int>(art)], MAKEINTRESOURCEA(10)); // RT_RCDATA
  const HGLOBAL loaded = resource != nullptr ? LoadResource(nullptr, resource) : nullptr;
  const void *data = loaded != nullptr ? LockResource(loaded) : nullptr;
  if (data == nullptr)
    return {nullptr, 0};
  return {static_cast<const unsigned char *>(data), SizeofResource(nullptr, resource)};
#else
  switch (art) {
  case Art::Module:
    return {kModuleArtPng, kModuleArtPngSize};
  case Art::Station25:
    return {kStationArt25Png, kStationArt25PngSize};
  case Art::Station50:
    return {kStationArt50Png, kStationArt50PngSize};
  case Art::Station75:
    return {kStationArt75Png, kStationArt75PngSize};
  case Art::Station100:
    return {kStationArt100Png, kStationArt100PngSize};
  }
  return {nullptr, 0};
#endif
}

// 0 on failure.
ImTextureID loadTexture(const char *what, Art art) {
  const Png file = embeddedPng(art);
  SDL_Surface *png = SDL_LoadPNG_IO(SDL_IOFromConstMem(file.data, file.size), true);
  SDL_Surface *image = png != nullptr ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32) : nullptr;
  SDL_DestroySurface(png);
  if (image == nullptr) {
    std::fprintf(stderr, "%s pictures are off: %s\n", what, SDL_GetError());
    return 0;
  }
  GLuint texture = 0;
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, image->pitch / 4);
  glTexImage2D(
      GL_TEXTURE_2D, 0, GL_RGBA8, image->w, image->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image->pixels);
  const GLenum error = glGetError();
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  SDL_DestroySurface(image);
  if (error != GL_NO_ERROR) {
    std::fprintf(stderr, "%s pictures are off: OpenGL error 0x%x\n", what, error);
    glDeleteTextures(1, &texture);
    return 0;
  }
  // Half-size images for small cells. The pictures have 8 px of border, enough for two levels.
  using GenerateMipmap = void(APIENTRY *)(GLenum);
  const auto generate = reinterpret_cast<GenerateMipmap>(SDL_GL_GetProcAddress("glGenerateMipmap"));
  if (generate != nullptr) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 2);
    generate(GL_TEXTURE_2D);
  }
  glTexParameteri(
      GL_TEXTURE_2D,
      GL_TEXTURE_MIN_FILTER,
      generate != nullptr ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return static_cast<ImTextureID>(texture);
}

} // namespace

void loadArt() {
  setModuleArtTexture(loadTexture("module", Art::Module));
  setStationArtTexture(1, loadTexture("station", Art::Station25));
  setStationArtTexture(2, loadTexture("station", Art::Station50));
  setStationArtTexture(3, loadTexture("station", Art::Station75));
  setStationArtTexture(4, loadTexture("station", Art::Station100));
}

} // namespace eos::frontend::host
