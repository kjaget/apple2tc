#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

#include "../game/queries/Calendar.hpp"
#include "../model/Megacredits.hpp"

// Text forms of numbers the screens show. No ImGui.
namespace eos::frontend {

// The heading above the first table of Commerce and Research: the modules set to the
// activity type, "Modules in Commerce: 12".
inline std::string modulesInHeading(const std::string &activity, std::size_t count) {
  return "Modules in " + activity + ": " + std::to_string(count);
}

// 1 tick = 0.1 mcr: "1,234.5". The one money formatter is Megacredits::format.
[[nodiscard]] inline std::string money(eos::model::Megacredits value) {
  return value.format();
}

// "+12.0", "-3.5", "+0.0".
[[nodiscard]] inline std::string delta(eos::model::MegacreditDelta value) {
  return (value.ticks() < 0 ? "" : "+") + value.format();
}

// "Spring 1996".
[[nodiscard]] inline std::string date(const eos::game::queries::Date &value) {
  return std::string(value.season) + " " + std::to_string(value.year);
}

// A ratio as a whole percent: 0.37 -> "37%".
[[nodiscard]] inline std::string percent(double ratio) {
  return std::to_string(static_cast<long>(std::lround(ratio * 100.0))) + "%";
}

} // namespace eos::frontend
