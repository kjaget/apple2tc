// The native application: SDL3 window, OpenGL 3.3 core, Dear ImGui (P11 T16).
// Only this directory includes SDL. The loop forwards events to ImGui (F1-F7
// and Esc are read by the screens), draws the UiState's screen, applies the
// intents to the GameSession and runs the transition table. Each frame is paced
// (FramePacer below) so the loop never renders uncapped. A lost GPU device
// ends the program with a message (and a recovery save) instead of a crash
// (GlDevice.hpp).
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>
#include <variant>

#include "../../app/GameSession.hpp"
#include "../UiState.hpp"
#include "../skin/Skin.hpp"
#include "ArtTexture.hpp"
#include "FileDialogs.hpp"
#include "Frame.hpp"
#include "GlDevice.hpp"
#include "NetPlay.hpp"
#include "SavedGames.hpp"
#include "Settings.hpp"
#include "TemplateFile.hpp"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl3.h"
#include "imgui.h"

namespace {

namespace fe = eos::frontend;

// Every path string here is UTF-8, as SDL gives them (also on Windows).

using eos::frontend::host::NetPlay;

// The offline game, or in a network game the host's.
bool saveTo(
    const eos::app::GameSession &session,
    const NetPlay &net,
    fe::UiState &ui,
    const std::string &path) {
  if (net.active() && !net.maySave(ui))
    return false;
  eos::state::Blob blob;
  if (net.active()) {
    if (auto saved = net.save())
      blob = std::move(*saved);
  } else if (auto saved = session.save()) {
    blob = std::move(saved.blob);
  }
  if (blob.empty()) {
    ui.status = "Save failed: the game could not be encoded";
    return false;
  }
  std::ofstream file(std::filesystem::u8path(path), std::ios::binary | std::ios::trunc);
  file.write(
      reinterpret_cast<const char *>(blob.data()), static_cast<std::streamsize>(blob.size()));
  file.flush();
  ui.status = file ? "Saved " + path : "Save failed: cannot write " + path;
  return static_cast<bool>(file);
}

// A network save opens its lobby; anything else is an offline game.
bool loadFrom(
    eos::app::GameSession &session,
    NetPlay &net,
    fe::UiState &ui,
    const std::string &path) {
  if (net.active()) {
    ui.status = "A game cannot be loaded during a network game.";
    return false;
  }
  std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
  if (!file) {
    ui.status = "Load failed: cannot read " + path;
    return false;
  }
  const eos::state::Blob blob(
      (std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  const auto opened = net.openFile(ui, blob);
  if (opened != NetPlay::Opened::kNotNetwork)
    return opened == NetPlay::Opened::kLobby;
  const auto outcome = session.load(blob);
  fe::afterOutcome(ui, outcome, session.game());
  return outcome.accepted;
}

// SDL's preference folder, with its separator; empty when there is none.
std::string prefFolder() {
  char *dir = SDL_GetPrefPath("OWI", "owi");
  std::string folder = dir != nullptr ? dir : "";
  SDL_free(dir);
  return folder;
}

// The game's own save and load prompt, when the system's file dialog cannot be shown. The
// files are in SDL's preference folder, where recovery.eos goes too.
void promptForFile(fe::UiState &ui, bool saving) {
  namespace fs = std::filesystem;
  std::error_code error;
  char *dir = SDL_GetPrefPath("OWI", "owi");
  const fs::path folder = dir != nullptr ? fs::u8path(dir) : fs::current_path(error);
  SDL_free(dir);
  auto saves = eos::frontend::host::savedGames(folder.u8string());
  fe::openFilePrompt(ui, saving, folder.u8string(), std::move(saves.files), std::move(saves.games));
}

// Saves or loads the file chosen in the prompt. A failure keeps the prompt open and says why.
void takePromptChoice(eos::app::GameSession &session, NetPlay &net, fe::UiState &ui) {
  auto &prompt = ui.filePrompt;
  if (!prompt.chosen)
    return;
  const std::string name = eos::frontend::host::withEosSuffix(*prompt.chosen);
  prompt.chosen.reset();
  const std::string path =
      (std::filesystem::u8path(prompt.folder) / std::filesystem::u8path(name)).u8string();
  if (!(prompt.saving ? saveTo(session, net, ui, path) : loadFrom(session, net, ui, path))) {
    prompt.error = ui.status;
    return;
  }
  // A loaded game has set its own modal (afterOutcome).
  if (prompt.saving) {
    ui.modal = fe::Modal::None;
    fe::saveDialogDone(ui, fe::SaveDialog::Saved);
  }
}

// The GPU device is gone (a driver reset): the context and everything in it
// are unusable, and Mesa's d3d12 driver may crash on the next call into it.
// Saves a game in progress next to SDL's preference path and exits at once,
// without touching OpenGL again.
[[noreturn]] void exitOnDeviceLost(
    const eos::app::GameSession &session,
    const NetPlay &net,
    const fe::UiState &ui,
    const char *why) {
  std::fprintf(
      stderr,
      "owi: stopping, the GPU device was lost (%s).\n"
      "  Under WSL this is the d3d12 driver timing out: leave EOS_GL unset or set\n"
      "  EOS_GL=software (see README).\n",
      why);
  // A guest of a network game has nothing to save: the host has the game.
  if (ui.screen == fe::Screen::Gameplay && (!net.active() || net.hosting())) {
    const std::string path = prefFolder() + "recovery.eos";
    fe::UiState scratch;
    saveTo(session, net, scratch, path);
    std::fprintf(stderr, "  %s\n", scratch.status.c_str());
  }
  std::fflush(stderr);
  std::_Exit(3);
}

// Frame pacing. Without it the loop renders as fast as the GPU accepts frames.
// Under WSL2/WSLg the OpenGL driver is Mesa's d3d12 over the Windows driver,
// where SDL_GL_SetSwapInterval fails (measured: interval 0, ~500 frames/s on
// the Title screen), and a long uncapped run ended in a GPU timeout ("D3D12:
// Removing device"). The cap alone did not stop that timeout (see GlDevice.hpp
// for what did), but the loop still caps itself: at the display refresh
// rate when vsync is unavailable, and a little above it when vsync is on (a
// guard for drivers that accept the interval but ignore it).
class FramePacer {
public:
  explicit FramePacer(bool vsync) : vsync_(vsync) {}

  void setRefreshRate(float hz) {
    if (!(hz >= 30.0f && hz <= 500.0f))
      hz = 60.0f;
    const float cap = vsync_ ? hz * 1.25f : hz;
    period_ = static_cast<Uint64>(1e9 / static_cast<double>(cap));
  }

  // Call once per frame, after the swap: sleeps until the next frame is due.
  void wait() {
    const Uint64 now = SDL_GetTicksNS();
    if (next_ == 0 || now > next_ + period_) {
      next_ = now + period_; // first frame, or far behind: start again from now
      return;
    }
    if (now < next_)
      SDL_DelayPrecise(next_ - now);
    next_ += period_;
  }

private:
  bool vsync_;
  Uint64 period_ = 1000000000 / 60;
  Uint64 next_ = 0;
};

float refreshRateOf(SDL_Window *window) {
  const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
  return mode != nullptr ? mode->refresh_rate : 0.0f;
}

// Adaptive vsync first, then plain vsync. True if the driver accepted one.
bool enableVsync() {
  if (SDL_GL_SetSwapInterval(-1) || SDL_GL_SetSwapInterval(1))
    return true;
  std::fprintf(
      stderr, "vsync unavailable (%s); capping the frame rate instead\n", SDL_GetError());
  return false;
}

// Most of the screen, in the 16 to 9 the pages are drawn for.
SDL_Window *createWindow() {
  float part = 0.0f; // of 1920 x 1080
  SDL_Rect desk{};
  if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &desk))
    part = 0.88f *
        std::min(static_cast<float>(desk.w) / 1920.0f, static_cast<float>(desk.h) / 1080.0f);
  part = std::clamp(part, 1280.0f / 1920.0f, 2.0f);
  return SDL_CreateWindow(
      eos::skin::kName.text,
      static_cast<int>(1920.0f * part),
      static_cast<int>(1080.0f * part),
      SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
}

} // namespace

int main(int, char **) {
  eos::frontend::host::chooseGlDriver();
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

  SDL_Window *window = createWindow();
  if (window == nullptr) {
    std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  SDL_GLContext gl = eos::frontend::host::createGlContext(window);
  if (gl == nullptr) {
    std::fprintf(stderr, "OpenGL 3.3 core context failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }
  FramePacer pacer(enableVsync());
  pacer.setRefreshRate(refreshRateOf(window));
  // EOS_FRAME_STATS=1 prints the frame rate and draw size once a second.
  const char *statsEnv = SDL_getenv("EOS_FRAME_STATS");
  const bool frameStats = statsEnv != nullptr && *statsEnv != '\0' && *statsEnv != '0';
  if (frameStats) {
    GLint strategy = 0; // GL_RESET_NOTIFICATION_STRATEGY; GL_LOSE_CONTEXT_ON_RESET is 0x8252
    glGetIntegerv(0x8256, &strategy);
    glGetError();
    std::fprintf(
        stderr,
        "video %s, OpenGL %s on %s, reset notification %s\n",
        SDL_GetCurrentVideoDriver(),
        reinterpret_cast<const char *>(glGetString(GL_VERSION)),
        reinterpret_cast<const char *>(glGetString(GL_RENDERER)),
        strategy == 0x8252 ? "on" : "off");
  }
  int statsGlErrors = 0;
  Uint64 statsStart = SDL_GetTicksNS();
  int statsFrames = 0;

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  ImGui_ImplSDL3_InitForOpenGL(window, gl);
  ImGui_ImplOpenGL3_Init("#version 330 core");
  eos::frontend::host::loadArt();
  eos::skin::loadFonts();
  const std::string folder = prefFolder();
  eos::frontend::host::Settings settings(folder.empty() ? folder : folder + "settings.cfg");
  eos::frontend::host::TemplateFile templates(folder.empty() ? folder : folder + "templates.cfg");
  eos::skin::applyStyle();

  eos::app::GameSession session;
  fe::UiState ui;
  eos::frontend::host::FileDialogs dialogs;
  eos::frontend::host::NetPlayOptions netOptions;
  netOptions.folder = folder;
  NetPlay net(netOptions);

  // A fault inside the armed render-and-swap region lands here (GlDevice.hpp).
  eos::frontend::host::installGlFaultGuard();
#ifdef EOS_GL_FAULT_GUARD
  if (const int sig = sigsetjmp(eos::frontend::host::gGlFaultJump, 1); sig != 0)
    exitOnDeviceLost(
        session, net, ui, sig == SIGBUS ? "SIGBUS inside the driver" : "SIGSEGV inside the driver");
#endif

  bool swapFailureLogged = false;
  bool running = true;
  while (running && !ui.quit) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL3_ProcessEvent(&event);
      if (event.type == SDL_EVENT_QUIT ||
          (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
           event.window.windowID == SDL_GetWindowID(window)))
        fe::requestQuit(ui); // confirms first during a game; quits at once otherwise
      if (event.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED)
        pacer.setRefreshRate(refreshRateOf(window));
    }

    // Files the dialogs chose since the last frame (the callback may run on another thread).
    while (const auto chosen = dialogs.poll()) {
      using Kind = eos::frontend::host::ChosenFile::Kind;
      if (chosen->kind == Kind::Save)
        fe::saveDialogDone(
            ui,
            saveTo(session, net, ui, chosen->path) ? fe::SaveDialog::Saved
                                                   : fe::SaveDialog::Failed);
      else if (chosen->kind == Kind::SaveCancelled)
        fe::saveDialogDone(ui, fe::SaveDialog::Cancelled);
      else if (chosen->kind == Kind::Load)
        loadFrom(session, net, ui, chosen->path);
      else {
        std::fprintf(stderr, "no system file dialog: %s\n", chosen->path.c_str());
        promptForFile(ui, chosen->kind == Kind::SaveFailed);
      }
    }
    takePromptChoice(session, net, ui);
    if (ui.quit) // the last picture stays until the window closes
      break;
    // Every time round, also while nothing is drawn: the others wait for this program.
    net.poll(ui, SDL_GetTicks());
    if (net.takeFileRequest()) // "Host a saved game"
      dialogs.requestLoad(window);

    // Minimised or hidden: draw nothing, and sleep until an event (or 100 ms,
    // so files chosen in a dialog are still picked up).
    if ((SDL_GetWindowFlags(window) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) != 0) {
      SDL_WaitEventTimeout(nullptr, 100);
      continue;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    eos::skin::beginFrame();
    ImGui::NewFrame();
    fe::Intents out;
    eos::frontend::host::drawFrame(net.playing() ? net.game() : session.game(), ui, out);
    ImGui::Render();
    settings.keep();
    templates.keep(ui);

    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    eos::frontend::host::gGlFaultArmed = 1;
    glViewport(0, 0, width, height);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    if (frameStats)
      while (glGetError() != GL_NO_ERROR)
        ++statsGlErrors;
    const bool swapped = SDL_GL_SwapWindow(window);
    const unsigned reset = eos::frontend::host::graphicsResetStatus();
    eos::frontend::host::gGlFaultArmed = 0;
    if (reset != 0)
      exitOnDeviceLost(session, net, ui, eos::frontend::host::resetStatusName(reset));
    if (!swapped && !swapFailureLogged) {
      std::fprintf(stderr, "SDL_GL_SwapWindow failed: %s\n", SDL_GetError());
      swapFailureLogged = true;
    }
    if (frameStats) {
      ++statsFrames;
      const Uint64 now = SDL_GetTicksNS();
      if (now - statsStart >= 1000000000) {
        const ImDrawData *drawn = ImGui::GetDrawData();
        std::fprintf(
            stderr,
            "frames/s %d  vertices %d  indices %d  draw lists %d  GL errors %d\n",
            statsFrames,
            drawn->TotalVtxCount,
            drawn->TotalIdxCount,
            drawn->CmdListsCount,
            statsGlErrors);
        statsFrames = 0;
        statsGlErrors = 0;
        statsStart = now;
      }
    }

    if (!out.list.empty() && net.active()) {
      net.apply(ui, out);
      for (const auto &intent : out.list) {
        if (std::holds_alternative<fe::SaveRequested>(intent) && net.maySave(ui))
          dialogs.requestSave(window);
      }
    } else if (!out.list.empty()) {
      const auto outcomes = session.apply(out);
      for (std::size_t i = 0; i < out.list.size(); ++i) {
        if (std::holds_alternative<fe::SaveRequested>(out.list[i]))
          dialogs.requestSave(window);
        else if (std::holds_alternative<fe::LoadRequested>(out.list[i]))
          dialogs.requestLoad(window);
      }
      fe::afterOutcomes(ui, outcomes, session.game());
    }
    pacer.wait();
  }

  net.shutdown(ui); // a Leave made by the last frame
  if (ui.status.rfind("Autosave failed", 0) == 0) // the window is gone by now
    std::fprintf(stderr, "owi: %s\n", ui.status.c_str());

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
  SDL_GL_DestroyContext(gl);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
