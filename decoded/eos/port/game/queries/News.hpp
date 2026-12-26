#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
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

// What an item is about, for a picture beside its words. Only what goes with the kind is set.
struct NewsSubject {
  enum class Kind {
    kShuttle,
    kTechnology,
    kSponsor,
    kStation,
    kProbe,
    kUpkeep,
    kPrice,
    kMarket,
    kLoan,
    kOther
  };
  // What a shuttle did: it landed in the desert or in Florida, did its mission, brought modules
  // up, or is a new one.
  enum class Shuttle { kDesert, kFlorida, kMission, kDeployed, kNew };
  Kind kind{Kind::kOther};
  std::string name; // of the shuttle, the station, the company or the module
  Shuttle shuttle{Shuttle::kMission};
  std::size_t activity{}; // technology, sponsor, market
  std::size_t module{}; // upkeep, price
  std::optional<std::size_t> player; // whose sponsor, probe, station or loan it is
  std::size_t planet{}, body{}; // probe, station
  std::uint8_t stationClass{};
  unsigned points{}; // probe, station
  int trend{}; // market: from -2, the worst, to 2; upkeep and price: 1 dearer, -1 cheaper
  model::Megacredits price{}; // upkeep and price: what it is now
};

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
  NewsSubject subject;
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

// What a probe or a station of a player has found and been paid for, in the words of its news item.
struct Discovery {
  std::size_t planet{};
  std::size_t body{};
  bool probe{}; // else a station
  std::string text; // "Io has ..." with its full stop, without the points
  unsigned points{};
};

// The player's own finds, by planet and body. What is still to be found is nobody's to see.
[[nodiscard]] std::vector<Discovery> discoveries(const Game &game, std::size_t player);

// Every item of the last quarter end's queue, in queue order. Empty before the first
// settlement (news.md 4.4: a type >= $20 in item 1 is an empty queue).
[[nodiscard]] std::vector<NewsPage> newsPages(const Game &game);

// Next and Previous: they stop at the last and at the first item. The original goes round
// (news.md 4.3); the port stops on purpose (user, 2026-12-22). `index` is 0-based; with no
// items both return 0.
[[nodiscard]] std::size_t nextNewsItem(std::size_t index, std::size_t count) noexcept;
[[nodiscard]] std::size_t previousNewsItem(std::size_t index, std::size_t count) noexcept;

} // namespace eos::game::queries
