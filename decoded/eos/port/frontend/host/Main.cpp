// The native application: SDL3 window, OpenGL 3.3 core, Dear ImGui (P11 T16).
// Only this directory includes SDL. The loop forwards events to ImGui (F1-F7
// and Esc are read by the screens), draws the UiState's screen, applies the
// intents to the GameSession and runs the transition table.
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../../app/GameSession.hpp"
#include "../UiState.hpp"
#include "FileDialogs.hpp"
#include "Frame.hpp"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl3.h"
#include "imgui.h"

namespace {

namespace fe = eos::frontend;

void saveTo(const eos::app::GameSession &session, fe::UiState &ui, const std::string &path) {
  const auto saved = session.save();
  if (!saved) {
    ui.status = "Save failed: the game could not be encoded";
    return;
  }
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(
      reinterpret_cast<const char *>(saved.blob.data()),
      static_cast<std::streamsize>(saved.blob.size()));
  file.flush();
  ui.status = file ? "Saved " + path : "Save failed: cannot write " + path;
}

void loadFrom(eos::app::GameSession &session, fe::UiState &ui, const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    ui.status = "Load failed: cannot read " + path;
    return;
  }
  const eos::state::Blob blob(
      (std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  const auto outcome = session.load(blob);
  fe::afterOutcome(ui, outcome, session.game());
}

} // namespace

int main() {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

  SDL_Window *window = SDL_CreateWindow(
      "Earth Orbit Stations",
      1280,
      720,
      SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if (window == nullptr) {
    std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  SDL_GLContext gl = SDL_GL_CreateContext(window);
  if (gl == nullptr) {
    std::fprintf(stderr, "OpenGL 3.3 core context failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }
  SDL_GL_MakeCurrent(window, gl);
  SDL_GL_SetSwapInterval(1);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  ImGui::StyleColorsDark();
  ImGui_ImplSDL3_InitForOpenGL(window, gl);
  ImGui_ImplOpenGL3_Init("#version 330 core");

  eos::app::GameSession session;
  fe::UiState ui;
  eos::frontend::host::FileDialogs dialogs;

  bool running = true;
  while (running && !ui.quit) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL3_ProcessEvent(&event);
      if (event.type == SDL_EVENT_QUIT ||
          (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
           event.window.windowID == SDL_GetWindowID(window)))
        running = false;
    }

    // Files the dialogs chose since the last frame (the callback may run on another thread).
    while (const auto chosen = dialogs.poll()) {
      if (chosen->kind == eos::frontend::host::ChosenFile::Kind::Save)
        saveTo(session, ui, chosen->path);
      else
        loadFrom(session, ui, chosen->path);
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    fe::Intents out;
    eos::frontend::host::drawFrame(session.game(), ui, out);
    ImGui::Render();

    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    glViewport(0, 0, width, height);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);

    if (!out.list.empty()) {
      const auto outcomes = session.apply(out);
      for (std::size_t i = 0; i < out.list.size(); ++i) {
        if (std::holds_alternative<fe::SaveRequested>(out.list[i]))
          dialogs.requestSave(window);
        else if (std::holds_alternative<fe::LoadRequested>(out.list[i]))
          dialogs.requestLoad(window);
      }
      fe::afterOutcomes(ui, outcomes, session.game());
    }
  }

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
  SDL_GL_DestroyContext(gl);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
