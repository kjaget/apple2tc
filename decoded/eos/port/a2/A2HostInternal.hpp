#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

#include "../app/Session.hpp"
#include "../ports/Audio.hpp"
#include "../ports/Clock.hpp"
#include "../ports/Input.hpp"
#include "../ports/Presenter.hpp"
#include "../ports/SaveStorage.hpp"

namespace eos::a2 {

inline constexpr std::uint8_t kApple2TextSpace = 0xa0;

// The two text and two hi-res pages an Apple II shows.
struct A2Pages {
  std::array<std::array<std::uint8_t, 0x0400>, 2> text{};
  std::array<std::array<std::uint8_t, 0x2000>, 2> hires{};
};

// Draws a ScreenView into the pages and sets the video soft switches.
class A2Presenter final : public ports::Presenter {
 public:
  explicit A2Presenter(A2Pages &pages) : pages_(pages) {}

  void present(const ports::ScreenView &view) override;
  [[nodiscard]] const ports::ScreenView &lastView() const noexcept {
    return last_;
  }

 private:
  A2Pages &pages_;
  ports::ScreenView last_;
};

class A2HostState {
 public:
  static A2HostState &instance();

  void reset();
  void runEvents();
  void input(const ports::InputEvent &event) { session_->input(event); }
  // A replaced port takes effect with a new Session, which starts from a
  // cold game; call reset() afterwards.
  void setSaveStorage(std::unique_ptr<ports::SaveStorage> storage);
  void setClock(std::unique_ptr<ports::Clock> clock);
  void setAudio(std::unique_ptr<ports::Audio> audio);

  [[nodiscard]] std::uint8_t *ram() noexcept { return ram_.data(); }
  [[nodiscard]] const std::uint8_t *ram() const noexcept {
    return ram_.data();
  }
  [[nodiscard]] const std::uint8_t *textPage(std::size_t page) const;
  [[nodiscard]] const std::uint8_t *hiresPage(std::size_t page) const;
  [[nodiscard]] app::Session &session() noexcept { return *session_; }
  [[nodiscard]] const app::Session &session() const noexcept {
    return *session_;
  }
  [[nodiscard]] A2Presenter &presenter() noexcept { return presenter_; }

 private:
  A2HostState();
  void makeSession();

  std::array<std::uint8_t, 0x10000> ram_{};
  A2Pages pages_;
  A2Presenter presenter_{pages_};
  std::unique_ptr<ports::Clock> clock_;
  std::unique_ptr<ports::Audio> audio_;
  std::unique_ptr<ports::SaveStorage> storage_;
  std::unique_ptr<app::Session> session_;
};

[[nodiscard]] ports::InputEvent originalApple2Key(std::uint8_t value);
void playApple2Sound(const ports::SoundEvent &event);
[[nodiscard]] std::unique_ptr<ports::Audio> makeApple2Audio();
void advanceAdapterCycles(unsigned cycles);

}  // namespace eos::a2
