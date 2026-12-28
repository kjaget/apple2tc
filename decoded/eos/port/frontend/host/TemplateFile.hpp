#pragma once

#include <string>

#include "../UiState.hpp"

namespace eos::frontend::host {

// The player's station templates (frontend/Templates.hpp) in a text file, from one run to the
// next. No SDL.
class TemplateFile {
public:
  // Without a path nothing is kept beyond this run.
  explicit TemplateFile(std::string path);

  // Once a frame, after the pages were drawn: writes what they changed. The file is read again
  // before that, and each time the list is opened, for another running program may have changed
  // it. A change that cannot be written stays in this run, and the status line says so.
  void keep(UiState &ui);

private:
  std::string path_;
  bool read_{false}; // once at least
  bool open_{false}; // the list was seen in the last frame
  bool behind_{false}; // the last change could not be written
};

} // namespace eos::frontend::host
