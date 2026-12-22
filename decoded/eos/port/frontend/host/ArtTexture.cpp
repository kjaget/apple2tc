#include "ArtTexture.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <cstddef>
#include <cstdio>

#include "../art/ModuleArt.hpp"

// module_art.png, written by embed.cmake.
extern const unsigned char kModuleArtPng[];
extern const std::size_t kModuleArtPngSize;

namespace eos::frontend::host {

void loadModuleArt() {
  SDL_Surface *png = SDL_LoadPNG_IO(SDL_IOFromConstMem(kModuleArtPng, kModuleArtPngSize), true);
  SDL_Surface *image = png != nullptr ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32) : nullptr;
  SDL_DestroySurface(png);
  if (image == nullptr) {
    std::fprintf(stderr, "module pictures are off: %s\n", SDL_GetError());
    return;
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
    std::fprintf(stderr, "module pictures are off: OpenGL error 0x%x\n", error);
    glDeleteTextures(1, &texture);
    return;
  }
  // Half-size images for small cells. The sprites have 8 px of border, enough for two levels.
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
  setModuleArtTexture(static_cast<ImTextureID>(texture));
}

} // namespace eos::frontend::host
