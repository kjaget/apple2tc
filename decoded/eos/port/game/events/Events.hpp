#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace eos::game::events {

inline constexpr std::size_t kNewsCapacity = 43; // unexplained: GAM-24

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

  bool append(const NewsItem &item) noexcept {
    if (size == items.size()) {
      return false;
    }
    items[size++] = item;
    return true;
  }
};

class EventService {
 public:
  [[nodiscard]] static bool queue_news(
      NewsQueue &queue, NewsItem item) noexcept {
    return queue.append(item);
  }
};

}  // namespace eos::game::events
