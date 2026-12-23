#include "ActivityPanel.hpp"

#include <cstdio>
#include <utility>

#include "../../game/queries/Modules.hpp"

namespace eos::frontend {

namespace q = eos::game::queries;

std::string levelText(char letter, unsigned progress) {
  const unsigned code = static_cast<unsigned char>(letter);
  char text[32];
  if (code > 'Z')
    std::snprintf(text, sizeof text, "Z+%u %02u", code - 'Z', progress);
  else
    std::snprintf(text, sizeof text, "%c %02u", letter, progress);
  return text;
}

std::string levelText(const q::ActivityInfo &activity) {
  return levelText(activity.levelLetter, activity.levelProgress);
}

ImU32 levelColour(char letter) {
  switch (letter) {
  case 'A':
    return IM_COL32(60, 80, 110, 255);
  case 'B':
    return IM_COL32(40, 120, 120, 255);
  case 'C':
    return IM_COL32(60, 130, 70, 255);
  default:
    break;
  }
  if (static_cast<unsigned char>(letter) >= 'D')
    return IM_COL32(150, 120, 30, 255); // D, and E and above in D's colour
  return IM_COL32(80, 80, 80, 255);
}

std::vector<std::string> moduleNameList(const game::Game &game, const q::ActivityInfo &activity) {
  std::vector<std::string> names;
  for (const auto id : activity.modules) {
    auto name = q::moduleName(game, id);
    if (!name.empty())
      names.push_back(std::move(name));
  }
  return names;
}

std::string moduleNames(const game::Game &game, const q::ActivityInfo &activity) {
  std::string names;
  for (const auto &name : moduleNameList(game, activity)) {
    if (!names.empty())
      names += ", ";
    names += name;
  }
  return names.empty() ? std::string("--") : names;
}

} // namespace eos::frontend
