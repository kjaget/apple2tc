#pragma once

#include <string>

namespace eos::frontend::host {

// How the player wants the game to look (the look, the view and the size of the text), kept from
// one run to the next in a small text file. No SDL.
class Settings {
public:
  // Reads the file, where there is one, and sets what it says. Without a path nothing is kept.
  explicit Settings(std::string path);

  // Writes the file when something was changed. Once a frame.
  void keep();

private:
  std::string path_;
  std::string written_; // what is set, as the file says it
};

} // namespace eos::frontend::host
