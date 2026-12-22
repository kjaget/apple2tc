#pragma once

#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct SDL_Window;

// Thin wrapper over the SDL3 native file dialogs (P11 3.5, D4): no dialog UI of
// our own. The SDL callback may run on another thread, so it only queues the
// chosen path; the main loop drains the queue and does the file I/O.
namespace eos::frontend::host {

// "Earth Orbit Stations saved game (*.eos)" files end in ".eos".
[[nodiscard]] std::string withEosSuffix(const std::string &path);

struct ChosenFile {
  enum class Kind { Save, Load, SaveCancelled, Error }; // SaveCancelled has no path
  Kind kind{Kind::Save};
  std::string path; // for Error, the SDL error text
};

class FileDialogs {
public:
  void requestSave(SDL_Window *window);
  void requestLoad(SDL_Window *window);
  // The next chosen file, if any. A cancelled save dialog queues SaveCancelled; a cancelled
  // load queues nothing; a dialog that failed queues Error. A save path comes back with the
  // ".eos" suffix added.
  [[nodiscard]] std::optional<ChosenFile> poll();

  // Called by the SDL callbacks.
  void push(ChosenFile::Kind kind, const std::string &path);

private:
  std::mutex mutex_;
  std::vector<ChosenFile> queue_;
};

} // namespace eos::frontend::host
