#include "Events.hpp"

namespace eos::game::events {

bool NewsQueue::append(const NewsItem &item) noexcept {
  if (size == items.size()) {
    return false;
  }
  items[size++] = item;
  return true;
}

bool EventService::queue_news(NewsQueue &queue, std::uint8_t type, std::uint8_t b,
                              std::uint8_t c, std::uint8_t d, std::uint8_t e,
                              eos::model::RandomSource &rng) {
  NewsItem item;
  item.type = type;
  item.subject = b;
  item.detail_a = c;
  const bool noVariant = type == 0 || type == 3 || type == 4 || type == 10;
  item.variant = noVariant ? 0 : static_cast<std::uint8_t>(rng.next(6, "news:variant"));
  bool highD = false;
  if (d == kNewsRandomField) {
    const auto drawn = rng.next(16, "news:d");
    highD = drawn >= 8;
    d = static_cast<std::uint8_t>(drawn + (type >= 5 && type <= 9 ? 16 : 0));
  }
  item.detail_b = d;
  if (e == kNewsRandomField)
    e = static_cast<std::uint8_t>(rng.next(8, "news:e"));
  item.detail_c = e;
  item.colour = static_cast<std::uint8_t>(rng.next(4, "news:last") + (highD ? 4 : 0));
  return queue.append(item);
}

}  // namespace eos::game::events
