#include "Events.hpp"

#include <utility>

namespace eos::game::events {

bool EventService::queue_news(
    NewsQueue &queue,
    std::uint8_t type,
    std::uint8_t b,
    std::uint8_t c,
    std::uint8_t d,
    std::uint8_t e,
    eos::model::RandomSource &rng) {
  if (queue.size() >= kNewsCapacity)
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
  const auto bytes = item.bytes();
  eos::model::NewsItem saved;
  saved.id = eos::model::NewsId(static_cast<std::uint16_t>(queue.size()));
  saved.opaque.assign(bytes.begin(), bytes.end());
  queue.push_back(std::move(saved));
  return true;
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

// r = rand(32); in an even quarter k = rand(5) and, when kind-4 record r has its flag
// (+$0F) clear, the flag is set and news `62 00 r (10+k) $64 $64` is queued: a shuttle type
// enters service.
void quarterEndTopic(eos::state::GameState &state, eos::model::RandomSource &rng) {
  // turn.md 4.1 step 2: r = rand(32), a kind-4 record.
  const auto r = rng.next(32, "end-quarter:topic-record");
  if (state.quarter % 2 != 0)
    return;
  // turn.md 4.1 step 2: k = rand(5).
  const auto k = rng.next(5, "end-quarter:topic");
  auto &definition = state.vehicle_definitions[r];
  if (definition.flight_counter != 0)
    return;
  definition.flight_counter = 1;
  (void)EventService::queue_news(
      state.news,
      kNewsShuttle,
      static_cast<std::uint8_t>(r),
      static_cast<std::uint8_t>(10 + k),
      kNewsRandomField,
      kNewsRandomField,
      rng);
}

} // namespace eos::game::events
