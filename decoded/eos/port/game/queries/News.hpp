#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "../Game.hpp"

// The EOS News screen (op 69, kb/notes/news.md sections 3 and 4): every string comes from
// the disk's tables (data/generated/news_texts.hpp, kb/port-data/news-texts.tsv) and the
// records in the game state when the item is shown.
namespace eos::game::queries {

// The fixed labels of the screen, list 6 items 1-5: "EOS NEWS", "Via Satellite", "Next",
// "Previous", "Exit News" (news.md 4.2).
struct NewsLabels {
  std::string title;
  std::string via;
  std::string next;
  std::string previous;
  std::string exit;
};

[[nodiscard]] NewsLabels newsLabels();

// One item of the queue as op 69 draws it (news.md 3.1-3.3).
struct NewsPage {
  std::size_t number{}; // 1-based, as in the header
  // print_quarter of the quarter after the settlement, "-", the number: "Summer 1996 - 1"
  // (the original's bytes are "Summer 1996 -1 "; its "-" glyph has blank sides).
  std::string quarter;
  std::string from; // "From: " and the source of the type, e.g. "From: Wall Street"
  std::string topic; // "Topic : " and the topic of the type, e.g. "Topic : Markets"
  // The sentence. Types 3 and 4 have two lines: op 69 starts a new line at (14, 91)
  // after " has reported.". Tabs (no glyph, no width in the EOS font) are dropped.
  std::vector<std::string> lines;
  std::array<std::uint8_t, 7> bytes{};
};

// A line of a sentence as the port shows it: a run of spaces is one space, none at either
// end, none before "." or ")". The original prints the spaces as its parts have them
// (news.md 3.4); the port removes them on purpose (user, 2026-12-22).
[[nodiscard]] std::string tidyNewsLine(std::string_view line);

// The sentence of one 7-byte item (form, type, b, c, d, e, last), from the names and
// prices in the game state now (news.md 3.2, 3.3).
[[nodiscard]] std::vector<std::string> newsSentence(
    const Game &game,
    const std::array<std::uint8_t, 7> &item);

// Every item of the last quarter end's queue, in queue order. Empty before the first
// settlement (news.md 4.4: a type >= $20 in item 1 is an empty queue).
[[nodiscard]] std::vector<NewsPage> newsPages(const Game &game);

// Next and Previous: they stop at the last and at the first item. The original goes round
// (news.md 4.3); the port stops on purpose (user, 2026-12-22). `index` is 0-based; with no
// items both return 0.
[[nodiscard]] std::size_t nextNewsItem(std::size_t index, std::size_t count) noexcept;
[[nodiscard]] std::size_t previousNewsItem(std::size_t index, std::size_t count) noexcept;

} // namespace eos::game::queries
