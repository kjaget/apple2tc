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

namespace detail {

// "1,234.5" for ticks of 0.1 mcr.
inline std::string tickText(std::uint64_t ticks) {
  std::string whole = std::to_string(ticks / 10);
  for (std::size_t at = whole.size(); at > 3; at -= 3)
    whole.insert(at - 3, ",");
  return whole + "." + static_cast<char>('0' + ticks % 10);
}

} // namespace detail

// 1 tick = 0.1 mcr: "1,234.5".
[[nodiscard]] inline std::string money(eos::model::Megacredits value) {
  return detail::tickText(value.ticks());
}

// "+12.0", "-3.5", "+0.0".
[[nodiscard]] inline std::string delta(eos::model::MegacreditDelta value) {
  const auto ticks = value.ticks();
  const std::uint64_t magnitude =
      ticks < 0 ? static_cast<std::uint64_t>(-(ticks + 1)) + 1 : static_cast<std::uint64_t>(ticks);
  return std::string(ticks < 0 ? "-" : "+") + detail::tickText(magnitude);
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
