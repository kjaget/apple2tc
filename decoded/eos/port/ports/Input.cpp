#include "Input.hpp"

namespace eos::ports {

void SelectionInput::accept(const KeyEvent &event) {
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

}  // namespace eos::ports
