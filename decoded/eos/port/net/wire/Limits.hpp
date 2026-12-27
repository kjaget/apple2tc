#pragma once

// The numbers of P17 3.2 and a token bucket that is given the time (milliseconds) by its caller.

#include <cstddef>
#include <cstdint>

namespace eos::net {

namespace limits {
inline constexpr std::uint32_t kClientFrame = 1024; // n of a frame from a client
inline constexpr std::uint32_t kHostFrame = 262144; // n of a frame from the host
inline constexpr std::uint64_t kHelloMs = 5000; // a Hello arrives within this
inline constexpr std::size_t kConnectionsPerHost = 16;
inline constexpr std::uint32_t kFramesPerSecond = 50; // from one client
inline constexpr std::uint32_t kFrameBurst = 200; // saved up at most
inline constexpr std::uint32_t kWrongCodes = 10; // wrong codes from one address ...
inline constexpr std::uint64_t kWrongCodesWindowMs = 60000; // ... within this
inline constexpr std::uint64_t kRefusedMs = 60000; // then refused for this long
inline constexpr std::uint32_t kMovesPerQuarter = 1000; // of one seat
inline constexpr std::size_t kOutboundBytes = 2u * 1024u * 1024u; // waiting for one peer
inline constexpr std::uint64_t kPingMs = 5000;
inline constexpr std::uint64_t kSilentMs = 45000; // a peer silent this long is closed
} // namespace limits

// Takes one token or several (bytes). It starts full, gains `perSecond` tokens a second up to
// `capacity`. A time that goes back gains nothing.
class TokenBucket {
public:
  TokenBucket(std::uint32_t perSecond, std::uint32_t capacity, std::uint64_t nowMs);

  // True when count tokens were taken at nowMs; else none is taken.
  [[nodiscard]] bool take(std::uint64_t nowMs, std::uint64_t count = 1);

private:
  void refill(std::uint64_t nowMs);

  std::uint64_t perSecond_;
  std::uint64_t capacity_; // in milli-tokens: 1000 is one token
  std::uint64_t milli_;
  std::uint64_t last_ms_;
};

} // namespace eos::net
