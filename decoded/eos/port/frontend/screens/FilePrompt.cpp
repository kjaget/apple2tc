#include "FilePrompt.hpp"

#include <algorithm>
#include <array>

#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

void drawFilePrompt(UiState &ui) {
  if (!imgui::beginModal("File##filePrompt", ImVec2(560.0f, 400.0f), ui.modal == Modal::FilePrompt))
    return;
  auto &prompt = ui.filePrompt;
  imgui::text(prompt.saving ? "Save the game in" : "Load a game from");
  imgui::wrappedText(prompt.folder);

  ImGui::BeginChild("##files", ImVec2(0.0f, -96.0f), ImGuiChildFlags_Borders);
  if (prompt.files.empty())
    ImGui::TextDisabled("No saved games here");
  for (const auto &file : prompt.files) {
    if (imgui::selectable(file + "##file", file == prompt.name))
      prompt.name = file;
  }
  ImGui::EndChild();

  std::array<char, 256> buffer{};
  prompt.name.copy(buffer.data(), buffer.size() - 1);
  if (prompt.focus) {
    ImGui::SetKeyboardFocusHere();
    prompt.focus = false;
  }
  const bool entered = ImGui::InputText(
      "File name", buffer.data(), buffer.size(), ImGuiInputTextFlags_EnterReturnsTrue);
  prompt.name = buffer.data();
  if (prompt.error.empty())
    imgui::text(" ");
  else
    imgui::errorText(prompt.error);

  const auto exists = [&](const std::string &name) {
    return std::find(prompt.files.begin(), prompt.files.end(), name) != prompt.files.end();
  };
  const bool named = prompt.name.find_first_not_of(' ') != std::string::npos;
  const bool overwrite = prompt.saving && (exists(prompt.name) || exists(prompt.name + ".eos"));
  const char *label = !prompt.saving ? "Load##filePrompt"
      : overwrite                    ? "Overwrite##filePrompt"
                                     : "Save##filePrompt";
  const bool pressed = imgui::button(label, named);
  ImGui::SameLine();
  const bool cancel = imgui::button("Cancel##filePrompt");
  // The other screens leave Esc to a text field, which has the focus here.
  if (cancel || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    cancelFilePrompt(ui);
  else if (pressed || (entered && named && !overwrite)) // Enter never overwrites a file
    prompt.chosen = prompt.name;
  imgui::endModal();
}

} // namespace eos::frontend
