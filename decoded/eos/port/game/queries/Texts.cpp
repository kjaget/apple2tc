#include "Texts.hpp"

#include <iterator>
#include <string_view>

#include "../../data/generated/records.hpp"
#include "../../data/generated/texts.hpp"
#include "../../state/Rebalanced.hpp"
#include "Calendar.hpp"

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

// "Fall 1999", as the briefings write a date.
std::string dateText(const Date &date) {
  std::string text(date.season);
  while (!text.empty() && text.back() == ' ')
    text.pop_back();
  return text + " " + std::to_string(date.year);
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

std::vector<std::string> missionBriefing(std::size_t mission, bool rebalanced) {
  std::vector<std::string> result;
  for (const auto line : lines("mission-briefing:" + std::to_string(mission)))
    result.emplace_back(line);
  if (!rebalanced || mission >= eos::data::kGameStates.size())
    return result;
  auto state = eos::state::game_state_from_record(mission);
  const auto printed = missionEnd(state.mission);
  state.play.mission = static_cast<std::uint8_t>(mission);
  eos::state::applyRebalanced(state);
  const auto real = missionEnd(state.mission);
  if (!printed || !real)
    return result;
  const std::string from = dateText(*printed);
  const std::string to = dateText(*real);
  for (auto &line : result) {
    const auto at = line.find(from);
    if (at != std::string::npos)
      line.replace(at, from.size(), to);
  }
  return result;
}

std::vector<std::string_view> briefingLetter() {
  return lines("briefing-letter");
}

std::vector<std::string_view> libraryText(std::string_view kind, std::size_t index) {
  return lines("library-" + std::string(kind) + ":" + std::to_string(index));
}

std::optional<std::size_t> classLibraryEntry(std::uint8_t classCode) {
  if (classCode == 0)
    return 0;
  if (classCode >= 0x07 && classCode <= 0x0F)
    return classCode;
  if (classCode == 0x13 || classCode == 0x14)
    return classCode; // 19 Fuel Depot, 20 Ore Mine
  // The basic modular class, then the five classes of one bit or two.
  constexpr std::uint8_t kModular[] = {0x20, 0x21, 0x22, 0x24, 0x28, 0x30};
  for (std::size_t i = 0; i < std::size(kModular); ++i) {
    if (classCode == kModular[i])
      return i + 1;
  }
  return std::nullopt;
}

} // namespace eos::game::queries
