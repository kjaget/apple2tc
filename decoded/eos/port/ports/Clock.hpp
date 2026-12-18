#pragma once

#include <chrono>
#include <cstdint>
#include <functional>

namespace eos::ports {

using UiDuration = std::chrono::milliseconds;
using ClockNow = std::chrono::milliseconds;

class Clock {
 public:
  virtual ~Clock() = default;
  virtual void pause(UiDuration duration) = 0;
  [[nodiscard]] virtual ClockNow now() const noexcept = 0;
};

class ImmediateClock final : public Clock {
 public:
  void pause(UiDuration duration) override {
    if (duration.count() > 0) {
      now_ += duration;
    }
  }
  [[nodiscard]] ClockNow now() const noexcept override { return now_; }

 private:
  ClockNow now_{};
};

class NormalClock final : public Clock {
 public:
  explicit NormalClock(std::function<void(UiDuration)> wait = {})
      : wait_(std::move(wait)) {}
  void pause(UiDuration duration) override {
    if (wait_) {
      wait_(duration);
    }
    now_ += duration;
  }
  [[nodiscard]] ClockNow now() const noexcept override { return now_; }

 private:
  std::function<void(UiDuration)> wait_;
  ClockNow now_{};
};

}  // namespace eos::ports
