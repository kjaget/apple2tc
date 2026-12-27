// Pictures of the pages and dialogs in both looks, to see all of them after a change:
//   owi-shot FOLDER [--size 1920x1080] [--whole] [--large] [PAGE...]
// PAGE is a name of checks/demo/Pages.cpp or the beginning of one; without any it takes all.
// --whole is the other view of F8, --large the larger text of F11. No window is shown.
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <cfloat>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <system_error>
#include <vector>

#include "../../checks/demo/DemoGame.hpp"
#include "../../checks/demo/Pages.hpp"
#include "../Intents.hpp"
#include "../UiState.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Skin.hpp"
#include "ArtTexture.hpp"
#include "Frame.hpp"
#include "GlDevice.hpp"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"
#include "imgui_internal.h"

namespace {

namespace fe = eos::frontend;
namespace skin = eos::skin;
using eos::checks::Page;

struct Wanted {
  std::string folder;
  int width{1920}, height{1080};
  bool whole{false}, large{false};
  std::vector<std::string> names;
};

// Where the things to press are, by their labels.
class Things : public eos::imgui::Recorder {
public:
  std::map<std::string, ImVec2> middles;

  void record(const std::string &label, ImVec2 lo, ImVec2 hi, bool clickable) override {
    if (clickable)
      middles[label] = ImVec2((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
  }
};

// Shows one page. It has a context of its own, so that no picture depends on the one before.
class Shown {
public:
  Shown(const Page &page, const eos::game::Game &game, const Wanted &wanted)
      : game_(game), wanted_(wanted), ui_(stateOf(page, game)) {
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(static_cast<float>(wanted.width), static_cast<float>(wanted.height));
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::GetCurrentContext()->Time = 1.9; // the moving lights are on their way
    ImGui_ImplOpenGL3_Init("#version 330 core");
    skin::loadFonts();
    skin::applyStyle();
    frames(12); // sizes settle, and the page behind a dialog gets dark
    for (const auto &press : page.presses)
      this->press(press);
    io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    frames(6);
  }
  ~Shown() {
    eos::imgui::setRecorder(nullptr);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();
  }
  Shown(const Shown &) = delete;
  Shown &operator=(const Shown &) = delete;

  bool keep(const std::string &file) const {
    SDL_Surface *image = SDL_CreateSurface(wanted_.width, wanted_.height, SDL_PIXELFORMAT_RGB24);
    if (image == nullptr)
      return false;
    glPixelStorei(GL_PACK_ALIGNMENT, 4); // as SDL lays out the rows
    glReadPixels(0, 0, wanted_.width, wanted_.height, GL_RGB, GL_UNSIGNED_BYTE, image->pixels);
    const bool ok = SDL_FlipSurface(image, SDL_FLIP_VERTICAL) && SDL_SavePNG(image, file.c_str());
    SDL_DestroySurface(image);
    return ok;
  }

private:
  const eos::game::Game &game_;
  const Wanted &wanted_;
  fe::UiState ui_;
  Things things_;

  void frames(int count) {
    for (int i = 0; i < count; ++i) {
      ImGui_ImplOpenGL3_NewFrame();
      skin::beginFrame();
      ImGui::NewFrame();
      things_.middles.clear();
      eos::imgui::setRecorder(&things_);
      fe::Intents out; // nothing is played
      fe::host::drawFrame(game_, ui_, out);
      ImGui::Render();
      glViewport(0, 0, wanted_.width, wanted_.height);
      glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
  }

  void press(const eos::checks::Press &press) {
    const auto thing = things_.middles.find(press.label);
    if (thing == things_.middles.end()) {
      std::fprintf(stderr, "owi-shot: there is no \"%s\" to press\n", press.label.c_str());
      return;
    }
    ImGuiIO &io = ImGui::GetIO();
    io.AddMousePosEvent(thing->second.x, thing->second.y);
    frames(2);
    io.AddMouseButtonEvent(press.right ? 1 : 0, true);
    frames(1);
    io.AddMouseButtonEvent(press.right ? 1 : 0, false);
    frames(6);
  }
};

bool readArguments(int argc, char **argv, Wanted &wanted) {
  for (int i = 1; i < argc; ++i) {
    const std::string word = argv[i];
    if (word == "--whole")
      wanted.whole = true;
    else if (word == "--large")
      wanted.large = true;
    else if (word == "--size" && i + 1 < argc) {
      if (std::sscanf(argv[++i], "%dx%d", &wanted.width, &wanted.height) != 2 ||
          wanted.width < 320 || wanted.height < 200)
        return false;
    } else if (word.rfind("--", 0) == 0)
      return false;
    else if (wanted.folder.empty())
      wanted.folder = word;
    else
      wanted.names.push_back(word);
  }
  return !wanted.folder.empty();
}

std::vector<const Page *> choose(const std::vector<std::string> &names) {
  std::vector<const Page *> chosen;
  for (const auto &page : eos::checks::pages()) {
    bool wanted = names.empty();
    for (const auto &name : names)
      wanted = wanted || page.name.rfind(name, 0) == 0;
    if (wanted)
      chosen.push_back(&page);
  }
  return chosen;
}

// "Flight Deck" as part of a file name.
std::string fileWord(std::string name) {
  for (char &c : name)
    c = c == ' ' ? '-' : static_cast<char>(SDL_tolower(c));
  return name;
}

int takeAll(const Wanted &wanted, const std::vector<const Page *> &chosen) {
  std::map<eos::checks::Demo, eos::app::GameSession> games;
  skin::setView(wanted.whole ? skin::View::kWhole : skin::View::kOpen);
  skin::setLargeText(wanted.large);
  skin::setStill(true);
  int taken = 0;
  for (std::size_t l = 0; l < skin::kLooks; ++l) {
    const auto look = static_cast<skin::Look>(l);
    skin::setLook(look);
    for (const Page *page : chosen) {
      auto game = games.find(page->game);
      if (game == games.end())
        game = games.emplace(page->game, eos::checks::demoGame(page->game)).first;
      const Shown shown(*page, game->second.game(), wanted);
      const std::string file =
          wanted.folder + "/" + fileWord(skin::lookName(look)) + "-" + page->name + ".png";
      if (!shown.keep(file)) {
        std::fprintf(stderr, "owi-shot: %s: %s\n", file.c_str(), SDL_GetError());
        return 1;
      }
      ++taken;
    }
  }
  std::printf("%d pictures in %s\n", taken, wanted.folder.c_str());
  return 0;
}

} // namespace

int main(int argc, char **argv) {
  Wanted wanted;
  if (!readArguments(argc, argv, wanted)) {
    std::fprintf(stderr, "owi-shot FOLDER [--size 1920x1080] [--whole] [--large] [PAGE...]\n");
    return 2;
  }
  const auto chosen = choose(wanted.names);
  if (chosen.empty()) {
    std::fprintf(stderr, "owi-shot: no page has that name. There are:\n");
    for (const auto &page : eos::checks::pages())
      std::fprintf(stderr, "  %s\n", page.name.c_str());
    return 2;
  }
  std::error_code error;
  std::filesystem::create_directories(std::filesystem::u8path(wanted.folder), error);

  fe::host::chooseGlDriver();
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::fprintf(stderr, "owi-shot: SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_Window *window = SDL_CreateWindow(
      "owi-shot", wanted.width, wanted.height, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext gl = window != nullptr ? fe::host::createGlContext(window) : nullptr;
  if (gl == nullptr) {
    std::fprintf(stderr, "owi-shot: no OpenGL 3.3: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  fe::host::loadArt();
  const int result = takeAll(wanted, chosen);
  SDL_GL_DestroyContext(gl);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return result;
}
