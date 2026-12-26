#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "../game/queries/Activities.hpp"
#include "../game/queries/Calendar.hpp"
#include "../game/queries/Modules.hpp"
#include "../model/Megacredits.hpp"

// Text forms of numbers the screens show. No ImGui.
namespace eos::frontend {

// 1 tick = 0.1 mcr: "1,234.5". The one money formatter is Megacredits::format.
[[nodiscard]] inline std::string money(eos::model::Megacredits value) {
  return value.format();
}

// "+12.0", "-3.5", "+0.0".
[[nodiscard]] inline std::string delta(eos::model::MegacreditDelta value) {
  return (value.ticks() < 0 ? "" : "+") + value.format();
}

// An amount that is hardly ever below zero: as money, and a negative one as "-3.5".
[[nodiscard]] inline std::string amountText(eos::model::MegacreditDelta value) {
  return value.ticks() < 0 ? delta(value)
                           : money(eos::model::Megacredits::from_ticks_unchecked(
                                 static_cast<std::uint32_t>(value.ticks())));
}

// The cash left after a price is paid; what is missing as a signed number: "-3.5".
[[nodiscard]] inline std::string cashAfterText(
    eos::model::Megacredits cash,
    eos::model::Megacredits price) {
  return amountText(eos::model::MegacreditDelta::from_ticks(
      static_cast<std::int64_t>(cash.ticks()) - static_cast<std::int64_t>(price.ticks())));
}

// "Spring 1996".
[[nodiscard]] inline std::string date(const eos::game::queries::Date &value) {
  return std::string(value.season) + " " + std::to_string(value.year);
}

// A level of a technology: the letter as stored and the progress inside it, "B 07". A letter past
// 'Z' is written as the letters past Z: "Z+3 45".
[[nodiscard]] inline std::string levelText(char letter, unsigned progress) {
  const unsigned code = static_cast<unsigned char>(letter);
  const std::string text = code > 'Z' ? "Z+" + std::to_string(code - 'Z') : std::string(1, letter);
  return text + (progress < 10 ? " 0" : " ") + std::to_string(progress);
}
[[nodiscard]] inline std::string levelText(const eos::game::queries::ActivityInfo &activity) {
  return levelText(activity.levelLetter, activity.levelProgress);
}

// The technology a module needs: "Energy A 50".
[[nodiscard]] inline std::string needText(const eos::game::queries::TechnologyNeed &need) {
  return need.name + " " + levelText(need.letter, need.number);
}

// A ratio as a whole percent: 0.37 -> "37%".
[[nodiscard]] inline std::string percent(double ratio) {
  return std::to_string(static_cast<long>(std::lround(ratio * 100.0))) + "%";
}

} // namespace eos::frontend
