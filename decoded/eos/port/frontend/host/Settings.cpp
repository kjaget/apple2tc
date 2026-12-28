#include "Settings.hpp"

#include <sstream>
#include <utility>

#include "../skin/Skin.hpp"
#include "KeptFile.hpp"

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
  std::istringstream lines(readKept(path_, kMostBytes).value_or(std::string()));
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
  written_ = text;
  (void)writeKept(path_, text); // when it fails, it is not tried again until the next change
}

} // namespace eos::frontend::host
