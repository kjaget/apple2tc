#pragma once

#include <cstdint>
#include <variant>

#include "Scene.hpp"

namespace eos::ports {

enum class Key {
  kCharacter,
  kLeft,
  kRight,
  kUp,
  kDown,
  kReturn,
  kEscape,
};

struct KeyEvent {
  Key key{Key::kCharacter};
  std::uint8_t character{};
};

struct PointerEvent {
  Selection selection;
};

struct ShortcutEvent {
  std::uint8_t code{};
};

using InputEvent = std::variant<KeyEvent, PointerEvent, ShortcutEvent>;

class Input {
 public:
  virtual ~Input() = default;
  virtual void input(const InputEvent &event) = 0;
};

class SelectionInput final : public Input {
 public:
  explicit SelectionInput(SceneState &scene) : scene_(scene) {}

  void input(const InputEvent &event) override {
    std::visit(
        [this](const auto &value) { accept(value); }, event);
  }

 private:
  void accept(const KeyEvent &event) {
    switch (event.key) {
      case Key::kReturn:
        if (scene_.selection) {
          scene_.apply(Select{*scene_.selection});
        }
        break;
      case Key::kLeft:
        scene_.apply(MoveSelection{0, -1});
        break;
      case Key::kRight:
        scene_.apply(MoveSelection{0, 1});
        break;
      case Key::kUp:
        scene_.apply(MoveSelection{-1, 0});
        break;
      case Key::kDown:
        scene_.apply(MoveSelection{1, 0});
        break;
      default:
        break;
    }
  }
  void accept(const PointerEvent &event) {
    scene_.apply(Select{event.selection});
  }
  void accept(const ShortcutEvent &) {}

  SceneState &scene_;
};

}  // namespace eos::ports
