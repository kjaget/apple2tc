#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/RandomSource.hpp"

namespace eos::game::events {

inline constexpr std::size_t kNewsCapacity = 43; // unexplained: GAM-24

// News types of the quarter end (turn.md 4.6): 0 topic (a kind-4 record, i.e. a shuttle
// type), 1 technology, 2 sponsor, 3/4 Mission points, 5 op-cost rise, 6 cost rise,
// 8 technology factor, 9 loan.
enum NewsType : std::uint8_t {
  kNewsTopic = 0,
  kNewsTechnology = 1,
  kNewsSponsor = 2,
  kNewsMissionPointsA = 3,
  kNewsMissionPointsB = 4,
  kNewsOpCostRise = 5,
  kNewsCostRise = 6,
  kNewsTechnologyFactor = 8,
  kNewsLoan = 9,
};

// The argument value that asks queue_news for a random field (turn.md 4.6: "when $64").
inline constexpr std::uint8_t kNewsRandomField = 0x64;

// One 7-byte queue entry ($4050 + 7n, turn.md 4.6), in the original's byte order:
// variant (byte 0), type, subject (b), detail_a (c), detail_b (d), detail_c (e), colour
// (the last byte, rand(4) + 4 when the random d was >= 8). The names of bytes 0 and 6
// are the port's; turn.md does not say what the screen does with them.
struct NewsItem {
  std::uint8_t type{};
  std::uint8_t subject{};
  std::uint8_t detail_a{};
  std::uint8_t detail_b{};
  std::uint8_t detail_c{};
  std::uint8_t variant{};
  std::uint8_t colour{};
};

struct NewsQueue {
  std::array<NewsItem, kNewsCapacity> items{};
  std::size_t size{};

  void clear() noexcept {
    size = 0;
    items = {};
  }

  bool append(const NewsItem &item) noexcept;
};

class EventService {
 public:
  [[nodiscard]] static bool queue_news(
      NewsQueue &queue, NewsItem item) noexcept {
    return queue.append(item);
  }

  // Op 62 `62 a b c d e` ($EF46, turn.md 4.6): byte 0 = rand(6) (0, with no draw, for
  // types 0, 3, 4 and 10); d = rand(16) (+16 for types 5-9) when d is $64; e = rand(8)
  // when e is $64; the last byte = rand(4), +4 when the random d was >= 8. The draws are
  // made even when the queue is full (port choice: turn.md does not say whether the full
  // test comes first).
  static bool queue_news(NewsQueue &queue, std::uint8_t type, std::uint8_t b, std::uint8_t c,
                         std::uint8_t d, std::uint8_t e, eos::model::RandomSource &rng);
};

}  // namespace eos::game::events
