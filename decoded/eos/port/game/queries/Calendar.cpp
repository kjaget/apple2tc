#include "Calendar.hpp"

#include "../../data/generated/texts.hpp"

namespace eos::game::queries {
namespace {

constexpr int kFirstYear = 1996; // scenes-start.md 3A (observed for quarter 1)
constexpr unsigned kSeasons = 4;

std::string_view seasonName(unsigned number) {
  const std::string key = "season:" + std::to_string(number);
  for (const auto &text : eos::data::kGameTexts) {
    if (text.key == key && text.line == 0)
      return text.text;
  }
  return {};
}

} // namespace

Date dateOf(std::uint8_t quarter) {
  const unsigned index = quarter < 1 ? 0U : static_cast<unsigned>(quarter) - 1U;
  Date date;
  date.quarter = static_cast<std::uint8_t>(index + 1U);
  date.seasonNumber = static_cast<std::uint8_t>(index % kSeasons + 1U);
  date.season = seasonName(date.seasonNumber);
  date.year = kFirstYear + static_cast<int>(date.quarter / kSeasons);
  return date;
}

std::optional<Date> missionEnd(const Game &game) {
  return missionEnd(game.state().mission);
}

std::optional<Date> missionEnd(const model::Mission &mission) {
  const unsigned limit = mission.quarter_limit;
  if (limit == 0)
    return std::nullopt;
  return dateOf(static_cast<std::uint8_t>(limit + 1U));
}

} // namespace eos::game::queries
