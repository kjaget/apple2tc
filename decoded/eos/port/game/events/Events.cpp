#include "Events.hpp"

namespace eos::game::events {

bool NewsQueue::append(const NewsItem &item) noexcept {
  if (full()) {
    return false;
  }
  items[size++] = item;
  return true;
}

bool EventService::queue_news(
    NewsQueue &queue,
    std::uint8_t type,
    std::uint8_t b,
    std::uint8_t c,
    std::uint8_t d,
    std::uint8_t e,
    eos::model::RandomSource &rng) {
  if (queue.full())
    return false; // $EF53-$EF59: before any draw
  NewsItem item;
  item.type = type;
  item.b = b;
  item.c = c;
  const bool noForm = type == kNewsShuttle || type == kNewsMissionStation ||
      type == kNewsMissionProbe || type == kNewsDisaster;
  item.form = noForm ? 0 : static_cast<std::uint8_t>(rng.next(6, "news:form"));
  std::uint32_t raw = 0; // STY $E0E5: 0 unless d is drawn
  if (d == kNewsRandomField) {
    raw = rng.next(16, "news:who");
    d = static_cast<std::uint8_t>(raw + (type >= kNewsOpCostRise && type <= kNewsLoan ? 16 : 0));
  }
  item.d = d;
  if (e == kNewsRandomField)
    e = static_cast<std::uint8_t>(rng.next(8, "news:verb"));
  item.e = e;
  item.last = static_cast<std::uint8_t>(rng.next(4, "news:when") + (raw >= 8 ? 4 : 0));
  return queue.append(item);
}

bool EventService::queue_mission_points_news(
    NewsQueue &queue,
    bool probe,
    std::uint8_t planet,
    std::uint8_t location,
    std::uint8_t sentence,
    std::uint8_t who,
    std::uint8_t points,
    eos::model::RandomSource &rng) {
  const auto b = static_cast<std::uint8_t>((planet << 4) | (location & 0x0F));
  return queue_news(
      queue, probe ? kNewsMissionProbe : kNewsMissionStation, b, sentence, who, points, rng);
}

} // namespace eos::game::events
