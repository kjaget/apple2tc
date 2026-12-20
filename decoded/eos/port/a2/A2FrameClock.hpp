#pragma once

#include <apple2tc/a2engine.h>

#include <cstdint>

#include "../ports/Clock.hpp"

namespace eos::a2 {

// UI time from the engine cycle count, so that replays do not depend on the
// wall clock. The count is an unsigned 32-bit value and wraps after about 70
// minutes of emulated time.
class A2FrameClock final : public ports::Clock {
 public:
  static constexpr std::uint64_t kCyclesPerSecond = 1020484;

  [[nodiscard]] ports::ClockNow now() const noexcept override {
    return ports::ClockNow{
        static_cast<std::int64_t>(std::uint64_t{get_cycles()} * 1000u /
                                  kCyclesPerSecond)};
  }
};

}  // namespace eos::a2
