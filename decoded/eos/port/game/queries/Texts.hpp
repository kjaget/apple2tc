#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// Game texts from data/generated/texts.hpp as lines. A text that is not in the data
// gives no lines.
namespace eos::game::queries {

// "You have started the <name> Mission." with the mission's name, then "Summary of the
// mission:" (key mission-profile:*; the name is inserted between the two items, scenes-
// start.md section 6F). Empty for a mission index outside the mission records.
[[nodiscard]] std::vector<std::string> missionProfile(std::size_t mission);

// The briefing lines of the mission (key mission-briefing:<n>). `rebalanced` is the game's or
// the New Game form's option: a date the text takes from the mission record's quarter limit is
// then that of the mission's real end.
[[nodiscard]] std::vector<std::string> missionBriefing(
    std::size_t mission,
    bool rebalanced = false);

// The letter of the Federation (key briefing-letter).
[[nodiscard]] std::vector<std::string_view> briefingLetter();

// The Library text (key library-<kind>:<index>); kind is "module", "class", "orbit" or
// "activity". The data holds only part of the library (see texts.hpp).
[[nodiscard]] std::vector<std::string_view> libraryText(std::string_view kind, std::size_t index);

} // namespace eos::game::queries
