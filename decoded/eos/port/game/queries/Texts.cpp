#include "Texts.hpp"

#include <iterator>
#include <string_view>

#include "../../data/generated/records.hpp"
#include "../../data/generated/texts.hpp"
#include "../../state/Difficulty.hpp"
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

// The record of a mission below kGameStates.size() with the options of New Game that change it.
eos::state::GameState optionsState(
    std::size_t mission,
    bool rebalanced,
    state::MissionDifficulty difficulty,
    bool shuttles) {
  auto state = eos::state::game_state_from_record(mission);
  state.play.mission = static_cast<std::uint8_t>(mission);
  state.play.rebalanced = rebalanced;
  state.play.difficulty = difficulty;
  state.play.shuttles = shuttles;
  if (rebalanced)
    eos::state::applyRebalanced(state);
  eos::state::setTimeLimit(state);
  return state;
}

// "200.0"
std::string moneyText(model::Megacredits money) {
  return std::to_string(money.ticks() / 10) + "." + std::to_string(money.ticks() % 10);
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

std::vector<std::string> missionBriefing(
    std::size_t mission,
    bool rebalanced,
    state::MissionDifficulty difficulty,
    bool shuttles) {
  std::vector<std::string> result;
  for (const auto line : lines("mission-briefing:" + std::to_string(mission)))
    result.emplace_back(line);
  if (mission >= eos::data::kGameStates.size())
    return result;
  const auto printed = missionEnd(eos::state::game_state_from_record(mission).mission);
  const auto real = missionEnd(optionsState(mission, rebalanced, difficulty, shuttles).mission);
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

const char *difficultyName(state::MissionDifficulty difficulty) {
  constexpr const char *kNames[] = {"Easy", "Normal", "Hard"};
  return kNames[static_cast<std::size_t>(difficulty)];
}

std::string difficultyLine(
    std::size_t mission,
    state::MissionDifficulty difficulty,
    bool rebalanced,
    bool shuttles) {
  if (mission >= eos::data::kGameStates.size())
    return {};
  const auto state = optionsState(mission, rebalanced, difficulty, shuttles);
  const auto computers = state.players[0].cash;
  const auto people = eos::state::personStartMoney(mission, difficulty, computers);
  std::string line = people == computers
      ? "Everybody starts with " + moneyText(people) + "."
      : "People start with " + moneyText(people) + ", computers with " + moneyText(computers) + ".";
  if (mission == eos::state::kMarsRescueMission)
    line += " The mission lasts " + std::to_string(state.mission.quarter_limit) + " quarters.";
  return line;
}

MissionFacts missionFacts(
    std::size_t mission,
    state::MissionDifficulty difficulty,
    bool rebalanced,
    bool shuttles) {
  MissionFacts facts;
  if (mission >= eos::data::kGameStates.size())
    return facts;
  const auto state = optionsState(mission, rebalanced, difficulty, shuttles);
  facts.name = std::string(eos::data::kGameStates[mission].mission.name_text);
  facts.quarters = state.mission.quarter_limit;
  facts.end = missionEnd(state.mission);
  facts.techGoal = state.mission.goal_a;
  facts.missionGoal = state.mission.goal_b;
  facts.computers = state.players[0].cash;
  facts.people = eos::state::personStartMoney(mission, difficulty, facts.computers);
  return facts;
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
