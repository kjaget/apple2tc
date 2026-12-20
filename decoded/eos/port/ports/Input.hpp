#pragma once

#include <cstddef>
#include <cstdint>
#include <variant>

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

using SlotId = std::uint8_t;
using CellId = std::size_t;

struct Selection {
  SlotId slot{};
  CellId cell{};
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

}  // namespace eos::ports
