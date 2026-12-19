#include <cstdint>

#include "../ports/Input.hpp"

#include "A2HostInternal.hpp"

namespace eos::a2 {

[[nodiscard]] ports::InputEvent originalApple2Key(std::uint8_t value) {
  switch (value & 0x7f) {
    case 0x08:
    case 'j':
    case 'J':
      return ports::KeyEvent{ports::Key::kLeft, 0};
    case 0x15:
    case 'k':
    case 'K':
      return ports::KeyEvent{ports::Key::kRight, 0};
    case 0x0b:
    case 'i':
    case 'I':
      return ports::KeyEvent{ports::Key::kUp, 0};
    case 0x0a:
    case 'm':
    case 'M':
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

class A2Input final : public ports::Input {
 public:
  explicit A2Input(ports::Input &sink) : sink_(sink) {}

  void input(const ports::InputEvent &event) override { sink_.input(event); }

  void apple2Key(std::uint8_t value) { sink_.input(originalApple2Key(value)); }

 private:
  ports::Input &sink_;
};

}  // namespace eos::a2
