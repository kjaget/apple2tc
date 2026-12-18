#pragma once

#include <cstdint>
#include <variant>
#include <vector>

namespace eos::ports {

struct Tone {
  std::uint8_t count{};
  std::uint8_t delay1{};
  std::uint8_t delay2{};
};

struct Tune {
  std::uint8_t voice1{};
  std::uint8_t voice2{};
};

using SoundEvent = std::variant<Tone, Tune>;

class Audio {
 public:
  virtual ~Audio() = default;
  virtual void play(const SoundEvent &event) = 0;
};

class NoAudio final : public Audio {
 public:
  void play(const SoundEvent &) override {}
};

class RecordingAudio final : public Audio {
 public:
  void play(const SoundEvent &event) override { events_.push_back(event); }
  [[nodiscard]] const std::vector<SoundEvent> &events() const noexcept {
    return events_;
  }

 private:
  std::vector<SoundEvent> events_;
};

}  // namespace eos::ports
