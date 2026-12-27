#include "Limits.hpp"

namespace eos::net {

namespace {
constexpr std::uint64_t kMilli = 1000;
}

TokenBucket::TokenBucket(std::uint32_t perSecond, std::uint32_t capacity, std::uint64_t nowMs)
    : perSecond_(perSecond),
      capacity_(static_cast<std::uint64_t>(capacity) * kMilli),
      milli_(capacity_),
      last_ms_(nowMs) {}

void TokenBucket::refill(std::uint64_t nowMs) {
  if (nowMs <= last_ms_)
    return;
  // perSecond tokens a second is perSecond milli-tokens a millisecond.
  const std::uint64_t elapsed = nowMs - last_ms_;
  const std::uint64_t gained = elapsed * perSecond_;
  const std::uint64_t room = capacity_ - milli_;
  milli_ += gained < room ? gained : room;
  last_ms_ = nowMs;
}

bool TokenBucket::take(std::uint64_t nowMs, std::uint64_t count) {
  refill(nowMs);
  // Divided, so that no count overflows.
  if (count > milli_ / kMilli)
    return false;
  milli_ -= count * kMilli;
  return true;
}

} // namespace eos::net
