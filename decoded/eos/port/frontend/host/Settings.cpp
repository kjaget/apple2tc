#include "Settings.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <utility>

#include "../skin/Skin.hpp"

namespace eos::frontend::host {

namespace {

constexpr std::size_t kMostBytes = 4096; // the file is not read beyond this

// One line for each: "look Mission Control".
std::string current() {
  return std::string("look ") + skin::lookName(skin::chosenLook()) + "\nview " +
      skin::viewName(skin::view()) + "\ntext " + (skin::largeChosen() ? "Large" : "Normal") + "\n";
}

} // namespace

Settings::Settings(std::string path) : path_(std::move(path)) {
  std::ifstream file(std::filesystem::u8path(path_), std::ios::binary);
  std::string text(kMostBytes, '\0');
  file.read(text.data(), static_cast<std::streamsize>(text.size()));
  text.resize(static_cast<std::size_t>(file.gcount()));
  std::istringstream lines(text);
  for (std::string line; std::getline(lines, line);) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const std::size_t blank = line.find(' ');
    if (blank == std::string::npos)
      continue;
    const std::string word = line.substr(0, blank), value = line.substr(blank + 1);
    if (word == "look")
      skin::setLook(skin::lookNamed(value, skin::chosenLook()));
    else if (word == "view")
      skin::setView(
          value == skin::viewName(skin::View::kWhole) ? skin::View::kWhole : skin::View::kOpen);
    else if (word == "text")
      skin::setLargeText(value == "Large");
  }
  written_ = current();
}

void Settings::keep() {
  const std::string text = current();
  if (path_.empty() || text == written_)
    return;
  written_ = text; // a file that cannot be written is not tried again until the next change
  const auto path = std::filesystem::u8path(path_);
  auto temporary = path;
  temporary += ".tmp";
  std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
  file << text;
  file.close();
  // Renamed, so that the file is always whole.
  std::error_code error;
  if (file)
    std::filesystem::rename(temporary, path, error);
  else
    std::filesystem::remove(temporary, error);
}

} // namespace eos::frontend::host
