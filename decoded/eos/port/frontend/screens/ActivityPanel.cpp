#include "ActivityPanel.hpp"

#include <cstdio>

#include "../../game/queries/Modules.hpp"

namespace eos::frontend {

namespace q = eos::game::queries;

std::string levelText(const q::ActivityInfo &activity) {
  char digits[16];
  std::snprintf(digits, sizeof digits, "%02u", static_cast<unsigned>(activity.levelProgress));
  return std::string(1, activity.levelLetter) + " " + digits;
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
  if (letter >= 'D')
    return IM_COL32(150, 120, 30, 255); // D, and E and above in D's colour
  return IM_COL32(80, 80, 80, 255);
}

std::string
moduleNames(const game::Game &game, std::size_t player, const q::ActivityInfo &activity) {
  const auto modules = q::catalogue(game, player);
  std::string names;
  for (const auto id : activity.modules) {
    const auto found =
        std::find_if(modules.begin(), modules.end(), [&](const auto &m) { return m.id == id; });
    if (found == modules.end())
      continue;
    if (!names.empty())
      names += ", ";
    names += found->name;
  }
  return names.empty() ? std::string("--") : names;
}

} // namespace eos::frontend
