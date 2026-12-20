#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <thread>

namespace eos::ports {

using UiDuration = std::chrono::milliseconds;
using ClockNow = std::chrono::milliseconds;

class Clock {
 public:
  virtual ~Clock() = default;
  // Hosts supply only now(). pause() is a no-op unless a check or the
  // StartupPresenter::runOpening loop (T13 decides) advances a test clock.
  virtual void pause(UiDuration) {}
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
    } else if (duration.count() > 0) {
      std::this_thread::sleep_for(duration);
    }
  }
  [[nodiscard]] ClockNow now() const noexcept override {
    return std::chrono::duration_cast<ClockNow>(
        std::chrono::steady_clock::now() - started_);
  }

 private:
  std::function<void(UiDuration)> wait_;
  std::chrono::steady_clock::time_point started_{
      std::chrono::steady_clock::now()};
};

}  // namespace eos::ports
