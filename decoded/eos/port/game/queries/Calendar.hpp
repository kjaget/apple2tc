#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "../Game.hpp"

// Read side of the game: pure functions of a Game, no state, no I/O.
namespace eos::game::queries {

// A quarter as the game prints it. Quarter 1 is Spring 1996 and the season
// advances one name per quarter (Spring, Summer, Fall, Winter). Evidence:
// kb/notes/scenes-start.md section 3A ("print_quarter q=1 n=8" gives "Spring ",
// year "1996"); the season names are the texts.hpp keys season:1..4 (list 0
// items $50-$53, inferred). print_quarter prints list 0 item $50 + (q AND 3)
// (Winter, Spring, Summer, Fall) and the year 1996 + (q >> 2)
// (kb/notes/news.md 3.1, static), so a Winter quarter (q = 4, 8, ...) is in the
// year after the Fall before it: quarter 4 is Winter 1997.
struct Date {
  std::uint8_t quarter{}; // the quarter number this date is for (>= 1)
  std::uint8_t seasonNumber{}; // 1 Spring, 2 Summer, 3 Fall, 4 Winter
  std::string_view season; // from texts.hpp
  int year{};
};

// A quarter below 1 gives the date of quarter 1 (the game starts at quarter 1
// after the initial settlement).
[[nodiscard]] Date dateOf(std::uint8_t quarter);

// The date the mission ends: mission.quarter_limit quarters are played, and the
// game ends when the quarter counter reaches limit + 1 (turn.md section 4.1
// step 4, observed). Empty when the mission has no quarter limit (limit 0).
[[nodiscard]] std::optional<Date> missionEnd(const Game &game);
[[nodiscard]] std::optional<Date> missionEnd(const model::Mission &mission);

// The text of a length-prefixed name record (byte 0 is the length, then the
// characters; trailing spaces dropped). Evidence: checks/data_parity.cpp
// expect_text, kb/notes/data.md.
template <std::size_t N>
[[nodiscard]] std::string nameText(const std::array<std::uint8_t, N> &bytes) {
  std::size_t length = bytes[0];
  if (length > N - 1)
    length = N - 1;
  std::string text(reinterpret_cast<const char *>(bytes.data() + 1), length);
  while (!text.empty() && text.back() == ' ')
    text.pop_back();
  return text;
}

} // namespace eos::game::queries
