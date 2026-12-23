#include "ArtTexture.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <cstddef>
#include <cstdio>

#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"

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

namespace eos::frontend::host {

namespace {

// 0 on failure.
ImTextureID loadTexture(const char *what, const unsigned char *data, std::size_t size) {
  SDL_Surface *png = SDL_LoadPNG_IO(SDL_IOFromConstMem(data, size), true);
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
  setModuleArtTexture(loadTexture("module", kModuleArtPng, kModuleArtPngSize));
  setStationArtTexture(1, loadTexture("station", kStationArt25Png, kStationArt25PngSize));
  setStationArtTexture(2, loadTexture("station", kStationArt50Png, kStationArt50PngSize));
  setStationArtTexture(3, loadTexture("station", kStationArt75Png, kStationArt75PngSize));
  setStationArtTexture(4, loadTexture("station", kStationArt100Png, kStationArt100PngSize));
}

} // namespace eos::frontend::host
