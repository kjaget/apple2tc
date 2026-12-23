#pragma once

#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct SDL_Window;

// Thin wrapper over the SDL3 native file dialogs (P11 3.5, D4). A system without one (Linux
// with neither zenity nor a desktop portal, as WSL) gives SaveFailed or LoadFailed, and
// Main.cpp opens the game's own prompt (screens/FilePrompt.hpp). The SDL callback may run on
// another thread, so it only queues the chosen path; the main loop drains the queue and does the
// file I/O.
namespace eos::frontend::host {

// "Earth Orbit Stations saved game (*.eos)" files end in ".eos".
[[nodiscard]] std::string withEosSuffix(const std::string &path);

struct ChosenFile {
  // SaveCancelled has no path; SaveFailed and LoadFailed mean the dialog could not be shown.
  enum class Kind { Save, Load, SaveCancelled, SaveFailed, LoadFailed };
  Kind kind{Kind::Save};
  std::string path; // for SaveFailed and LoadFailed, the SDL error text
};

class FileDialogs {
public:
  void requestSave(SDL_Window *window);
  void requestLoad(SDL_Window *window);
  // The next chosen file, if any. A cancelled save dialog queues SaveCancelled; a cancelled
  // load queues nothing; a dialog that failed queues SaveFailed or LoadFailed. A save path comes
  // back with the ".eos" suffix added.
  [[nodiscard]] std::optional<ChosenFile> poll();

  // Called by the SDL callbacks.
  void push(ChosenFile::Kind kind, const std::string &path);

private:
  std::mutex mutex_;
  std::vector<ChosenFile> queue_;
};

} // namespace eos::frontend::host
