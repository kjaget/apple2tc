#include <cstdint>

#include "../ports/Input.hpp"

#include "A2HostInternal.hpp"

namespace eos::a2 {

// Only the control codes become arrow keys; letters stay characters and
// ui::Application maps the original I/J/K/M letters to moves.
[[nodiscard]] ports::InputEvent originalApple2Key(std::uint8_t value) {
  switch (value & 0x7f) {
    case 0x08:
      return ports::KeyEvent{ports::Key::kLeft, 0};
    case 0x15:
      return ports::KeyEvent{ports::Key::kRight, 0};
    case 0x0b:
      return ports::KeyEvent{ports::Key::kUp, 0};
    case 0x0a:
      return ports::KeyEvent{ports::Key::kDown, 0};
    case 0x0d:
      return ports::KeyEvent{ports::Key::kReturn, 0};
    case 0x1b:
      return ports::KeyEvent{ports::Key::kEscape, 0};
    default:
      return ports::KeyEvent{ports::Key::kCharacter,
                             static_cast<std::uint8_t>(value & 0x7f)};
  }
}

}  // namespace eos::a2
