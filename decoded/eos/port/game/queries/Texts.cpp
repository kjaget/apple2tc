#include "Texts.hpp"

#include <string_view>

#include "../../data/generated/records.hpp"
#include "../../data/generated/texts.hpp"

namespace eos::game::queries {
namespace {

std::vector<std::string_view> lines(const std::string &key) {
  std::vector<std::string_view> result;
  for (const auto &text : eos::data::kGameTexts) {
    if (text.key == key)
      result.push_back(text.text);
  }
  return result;
}

} // namespace

std::vector<std::string> missionProfile(std::size_t mission) {
  std::vector<std::string> result;
  if (mission >= eos::data::kGameStates.size())
    return result;
  const std::string name(eos::data::kGameStates[mission].mission.name_text);
  for (const auto text : lines("mission-profile:*")) {
    std::string line(text);
    const auto at = line.find("<name>");
    if (at != std::string::npos)
      line.replace(at, 6, name);
    result.push_back(std::move(line));
  }
  return result;
}

std::vector<std::string_view> missionBriefing(std::size_t mission) {
  return lines("mission-briefing:" + std::to_string(mission));
}

std::vector<std::string_view> briefingLetter() {
  return lines("briefing-letter");
}

std::vector<std::string_view> libraryText(std::string_view kind, std::size_t index) {
  return lines("library-" + std::string(kind) + ":" + std::to_string(index));
}

} // namespace eos::game::queries
