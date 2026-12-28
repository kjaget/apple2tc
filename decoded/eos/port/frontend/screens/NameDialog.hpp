#pragma once

#include <cstddef>
#include <string>

#include "../skin/Skin.hpp"

namespace eos::frontend {

struct NameDialog {
  const char *id; // of the pop-up; its keys are "OK<id>" and "Cancel<id>"
  const char *title;
  skin::Icon icon;
  std::size_t most; // characters
  std::string note; // under the field; empty: there is none
  bool allowed; // false: the name cannot be taken, whatever is in the note
};

// The small dialog that asks for a name, at the mouse once ImGui::OpenPopup(id) was called; `text`
// is the field, and `focus` puts the keyboard into it. True when the name is taken, with OK or
// Enter. Esc and Cancel close it too. Call it in every frame, in the window of the OpenPopup.
bool askName(const NameDialog &dialog, std::string &text, bool &focus);

} // namespace eos::frontend
