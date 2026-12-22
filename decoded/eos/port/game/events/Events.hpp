#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../model/RandomSource.hpp"
#include "../../state/State.hpp"

namespace eos::game::events {

// The queue $4050-$41FA holds 61 items of 7 bytes: queue_news refuses an item when the
// low byte of gen_ptr is $FB, which $4050 + 7k first reaches at $41FB (k = 61).
// kb/notes/news.md 2.1.
inline constexpr std::size_t kNewsCapacity = 61;

// News types (byte 1 of an item), kb/notes/news.md 3.1: the From and Topic of each are
// in the disk's tables. Types 7 (Economy) and 10 (Disasters) are never queued.
enum NewsType : std::uint8_t {
  kNewsShuttle = 0, // steps 15 and op 30 (EarthPort / Shuttles)
  kNewsTechnology = 1, // step 10 (Space Center / Technology)
  kNewsSponsor = 2, // step 11 (EOS Central / Sponsors)
  kNewsMissionStation = 3, // step 4 (EOS Central / Missions)
  kNewsMissionProbe = 4, // step 4 (EOS Central / Probes)
  kNewsOpCostRise = 5, // step 13 (Space Center / Op Costs)
  kNewsCostRise = 6, // step 13 (Space Center / Buy Modules)
  kNewsEconomy = 7, // nothing queues it
  kNewsMarkets = 8, // step 5 (Wall Street / Markets)
  kNewsLoan = 9, // step 12 (EOS Central / Em Loans)
  kNewsDisaster = 10, // nothing queues it
};

// The argument value that asks queue_news for a random field (news.md 2.2: "if d = $64").
inline constexpr std::uint8_t kNewsRandomField = 0x64;

// One 7-byte queue item ($4050 + 7(k-1)), in the original's byte order (news.md 2.1):
// form (rand(6), 0 for types 0, 3, 4, 10), type, b, c, d (who), e (verb), last (when).
struct NewsItem {
  std::uint8_t form{};
  std::uint8_t type{};
  std::uint8_t b{};
  std::uint8_t c{};
  std::uint8_t d{};
  std::uint8_t e{};
  std::uint8_t last{};

  [[nodiscard]] std::array<std::uint8_t, 7> bytes() const noexcept {
    return {form, type, b, c, d, e, last};
  }
};

// The queue is the game state's news list: item k has id k and the 7 bytes as its data.
using NewsQueue = std::vector<eos::model::NewsItem>;

class EventService {
public:
  // Op 62 `62 a b c d e` (queue_news $EF46, news.md 2.2). A full queue returns false at
  // once: no draw, nothing written. Else form = rand(6) (0 with no draw for types 0, 3, 4
  // and 10); when d is $64, d = rand(16) (+16 for types 5-9); when e is $64, e = rand(8);
  // last = rand(4), +4 when d was drawn and the draw was >= 8. The tests are on the
  // values, so a Mission-points item with 100 points (e = $64) or station 100 (d = $64)
  // draws too (news.md 2.2, the quirk to keep).
  static bool queue_news(
      NewsQueue &queue,
      std::uint8_t type,
      std::uint8_t b,
      std::uint8_t c,
      std::uint8_t d,
      std::uint8_t e,
      eos::model::RandomSource &rng);

  // Step 4's call when a planet entry pays (news.md 2.3 rows 1 and 2): `62 03 (P<<4 | L) n
  // s pts` for station record s, or `62 04 (P<<4 | L) n owner pts` for a probe; n is the
  // entry's "news type" byte (the Mission-points sentence index). No draws before it.
  static bool queue_mission_points_news(
      NewsQueue &queue,
      bool probe,
      std::uint8_t planet,
      std::uint8_t location,
      std::uint8_t sentence,
      std::uint8_t who,
      std::uint8_t points,
      eos::model::RandomSource &rng);
};

// Op 30's topic news, after the settlement (turn.md 4.1 step 2; news.md 2.3 row 9): may
// put a shuttle type into service (its flight counter) and queue the news about it.
void quarterEndTopic(eos::state::GameState &state, eos::model::RandomSource &rng);

} // namespace eos::game::events
