#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>

#include "../game/Controller.hpp"
#include "../ports/Audio.hpp"
#include "../ports/Clock.hpp"
#include "../ports/Input.hpp"
#include "../ports/SaveStorage.hpp"
#include "../ports/Scene.hpp"
#include "../ui/Application.hpp"

namespace eos::a2 {

inline constexpr std::uint8_t kApple2TextSpace = 0xa0;

class A2HostState {
 public:
  static A2HostState &instance();

  void reset();
  void runEvents();
  void enqueue(const game::Command &command);
  void input(const ports::InputEvent &event);
  void setSaveStorage(std::unique_ptr<ports::SaveStorage> storage);
  void setClock(std::unique_ptr<ports::Clock> clock);
  void setAudio(std::unique_ptr<ports::Audio> audio);
  [[nodiscard]] bool saveGame();
  [[nodiscard]] bool loadGame();
  [[nodiscard]] bool restartGame();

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
  [[nodiscard]] ui::Application &application() noexcept { return application_; }
  [[nodiscard]] const ui::Application &application() const noexcept {
    return application_;
  }
  [[nodiscard]] unsigned events() const noexcept {
    return static_cast<unsigned>(commands_.size());
  }

 private:
  void handleApplication(
      const std::vector<ui::UiCommand> &commands);
  [[nodiscard]] bool savedBlob(ports::StateBlob &blob);

  std::array<std::uint8_t, 0x10000> ram_{};
  std::array<std::array<std::uint8_t, 0x0400>, 2> text_{};
  std::array<std::array<std::uint8_t, 0x2000>, 2> hires_{};
  game::Controller controller_;
  ui::Application application_{controller_.game()};
  std::unique_ptr<ports::Clock> clock_;
  std::unique_ptr<ports::Audio> audio_;
  std::unique_ptr<ports::SaveStorage> storage_;
  ports::SceneState scene_;
  std::deque<game::Command> commands_;
};

void applySceneCommand(const ports::SceneCommand &command);
void presentScene(const ports::SceneCommand &command);
void presentStartup(ui::ScreenId screen);
[[nodiscard]] ports::InputEvent originalApple2Key(std::uint8_t value);
void playApple2Sound(const ports::SoundEvent &event);
[[nodiscard]] std::unique_ptr<ports::Audio> makeApple2Audio();
void advanceAdapterCycles(unsigned cycles);

}  // namespace eos::a2
