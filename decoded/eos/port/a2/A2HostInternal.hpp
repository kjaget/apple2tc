#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>

#include "../game/Controller.hpp"
#include "../ports/Scene.hpp"

namespace eos::a2 {

inline constexpr std::uint8_t kApple2TextSpace = 0xa0;

class A2HostState {
 public:
  static A2HostState &instance();

  void reset();
  void runEvents();
  void enqueue(const game::Command &command);

  [[nodiscard]] std::uint8_t *ram() noexcept { return ram_.data(); }
  [[nodiscard]] const std::uint8_t *ram() const noexcept {
    return ram_.data();
  }
  [[nodiscard]] const std::uint8_t *textPage(std::size_t page) const;
  [[nodiscard]] const std::uint8_t *hiresPage(std::size_t page) const;
  [[nodiscard]] std::uint8_t *mutableTextPage(std::size_t page);
  [[nodiscard]] std::uint8_t *mutableHiresPage(std::size_t page);
  [[nodiscard]] game::Controller &controller() noexcept { return controller_; }
  [[nodiscard]] const game::Controller &controller() const noexcept {
    return controller_;
  }
  [[nodiscard]] ports::SceneState &scene() noexcept { return scene_; }
  [[nodiscard]] unsigned events() const noexcept {
    return static_cast<unsigned>(commands_.size());
  }

 private:
  std::array<std::uint8_t, 0x10000> ram_{};
  std::array<std::array<std::uint8_t, 0x0400>, 2> text_{};
  std::array<std::array<std::uint8_t, 0x2000>, 2> hires_{};
  game::Controller controller_;
  ports::SceneState scene_;
  std::deque<game::Command> commands_;
};

void applySceneCommand(const ports::SceneCommand &command);
void presentScene(const ports::SceneCommand &command);

}  // namespace eos::a2
