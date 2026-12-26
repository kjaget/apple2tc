#include "ArtTexture.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#ifdef _MSC_VER
#include <windows.h>
#endif

#include <cstdio>
#include <iterator>
#include <string>

#include "../art/ModuleArt.hpp"
#include "../art/StationArt.hpp"
#include "../skin/Skin.hpp"

namespace eos::frontend::host {

#ifndef _MSC_VER
extern const Picture kPictures[]; // the last one has no path
#endif

namespace {

// {nullptr, nullptr, 0} when there is no such picture.
Picture embedded(const std::string &path) {
#ifdef _MSC_VER
  std::string name = path; // as MAKE_C_IDENTIFIER of CMake has it
  for (char &c : name) {
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
      c = '_';
  }
  const HRSRC resource = FindResourceA(nullptr, name.c_str(), MAKEINTRESOURCEA(10)); // RT_RCDATA
  const HGLOBAL loaded = resource != nullptr ? LoadResource(nullptr, resource) : nullptr;
  const void *data = loaded != nullptr ? LockResource(loaded) : nullptr;
  if (data != nullptr)
    return {
        path.c_str(), static_cast<const unsigned char *>(data), SizeofResource(nullptr, resource)};
#else
  for (const Picture *picture = kPictures; picture->path != nullptr; ++picture) {
    if (path == picture->path)
      return *picture;
  }
#endif
  return {nullptr, nullptr, 0};
}

// How a picture is made smaller. The modules and stations have 8 px of border round each part of
// their sheets, enough for two levels of half the size; the grain of the panels keeps its size.
enum class Shrink { kSheet, kSmooth, kNone };

// 0 on failure.
ImTextureID loadTexture(const std::string &path, Shrink shrink) {
  const Picture file = embedded(path);
  SDL_Surface *png = file.data != nullptr
      ? SDL_LoadPNG_IO(SDL_IOFromConstMem(file.data, file.size), true)
      : nullptr;
  SDL_Surface *image = png != nullptr ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32) : nullptr;
  SDL_DestroySurface(png);
  if (image == nullptr) {
    std::fprintf(stderr, "no picture %s: %s\n", path.c_str(), SDL_GetError());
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
    std::fprintf(stderr, "no picture %s: OpenGL error 0x%x\n", path.c_str(), error);
    glDeleteTextures(1, &texture);
    return 0;
  }
  using GenerateMipmap = void(APIENTRY *)(GLenum);
  const auto generate = reinterpret_cast<GenerateMipmap>(SDL_GL_GetProcAddress("glGenerateMipmap"));
  GLint smaller = GL_LINEAR;
  if (generate != nullptr && shrink != Shrink::kNone) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, shrink == Shrink::kSheet ? 2 : 3);
    generate(GL_TEXTURE_2D);
    smaller = shrink == Shrink::kSheet ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR;
  }
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smaller);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return static_cast<ImTextureID>(texture);
}

ImTextureID load(const std::string &name, Shrink shrink = Shrink::kSmooth) {
  return loadTexture("skin/data/" + name + ".png", shrink);
}

ImTextureID loadPlace(skin::Place place) {
  constexpr const char *kPlaces[] = {
      "title",
      "low-earth",
      "moon",
      "mars",
      "jupiter",
      "saturn",
      "lagrange",
      "space",
      "ascent",
      "desert",
      "cape",
      "pad",
      "mercury",
      "venus",
      "uranus",
      "neptune",
      "pluto"};
  static_assert(std::size(kPlaces) == static_cast<std::size_t>(skin::Place::kCount));
  return load(std::string("places/") + kPlaces[static_cast<std::size_t>(place)]);
}

void loadLooks() {
  auto &t = skin::textures();
  constexpr const char *kLookFiles[] = {"flightdeck", "missioncontrol"};
  static_assert(std::size(kLookFiles) == skin::kLooks);
  for (std::size_t i = 0; i < skin::kLooks; ++i) {
    const std::string name = kLookFiles[i];
    t.pieces[i] = load(name);
    t.grain[i] = load(name + "_grain", Shrink::kNone);
    t.page[i] = load(name + "_page");
  }
  t.place = loadPlace;
  t.name = load("name");
  t.mark = load("mark");
  t.icons = load("icons");
  for (std::size_t i = 0; i < skin::kWorldCount; ++i) {
    t.globes[i] = load(std::string("globes/") + skin::kWorlds[i].file);
    t.worlds[i] = load(std::string("worlds/") + skin::kWorlds[i].file);
  }
  t.sun = load("sun");
  t.moons = load("moons");
  t.vehicles = {load("vehicles/orbiter"), load("vehicles/lifter")};
  t.cargo = load("cargo");
  t.stack = load("vehicles/stack");
  t.tank = load("vehicles/tank");
  t.probe = load("vehicles/probe");
  t.relay = load("vehicles/relay");
  t.glider = load("vehicles/glider");
  for (std::size_t i = 0; i < t.flames.size(); ++i)
    t.flames[i] = load("vehicles/flame" + std::to_string(i));
  for (std::size_t i = 0; i < t.patches.size(); ++i)
    t.patches[i] = load("patches/" + std::to_string(i));
}

} // namespace

void loadArt() {
  setModuleArtTexture(loadTexture("art/module_art.png", Shrink::kSheet));
  for (int quarter = 1; quarter <= 4; ++quarter)
    setStationArtTexture(
        quarter,
        loadTexture("art/station_art_" + std::to_string(25 * quarter) + ".png", Shrink::kSheet));
  loadLooks();
}

} // namespace eos::frontend::host
