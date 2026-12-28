#include "NameDialog.hpp"

#include <cmath>
#include <vector>

#include "../skin/Shell.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

using namespace skin;

bool askName(const NameDialog &dialog, std::string &typed, bool &focus) {
  Box body;
  const bool noted = !dialog.note.empty();
  if (!beginSmall(dialog.id, dialog.title, dialog.icon, 420, noted ? 202 : 172, body))
    return false;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  std::vector<char> buffer(dialog.most + 1, '\0');
  typed.copy(buffer.data(), dialog.most);
  const float count = px(dialog.most > 9 ? 70 : 58), keys = px(46), gap = px(8);
  bool entered = false;
  {
    const FieldRim rim;
    ImGui::SetCursorScreenPos(body.lo);
    ImGui::SetNextItemWidth(body.w() - count);
    if (focus) {
      ImGui::SetKeyboardFocusHere();
      focus = false;
    }
    entered = ImGui::InputText(
        (std::string(dialog.id) + "field").c_str(),
        buffer.data(),
        buffer.size(),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
  }
  typed = buffer.data();
  text(
      draw,
      Face::kFigures,
      19,
      ImVec2(body.hi.x - px(2), body.lo.y + ImGui::GetFrameHeight() * 0.5f),
      typed.empty() ? c.warn : c.dim,
      std::to_string(typed.size()) + "/" + std::to_string(dialog.most),
      1);
  const float mid = std::round(body.mid().x), top = body.hi.y - keys;
  if (noted)
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(body.lo.x + px(2), top - px(20)),
        dialog.allowed ? c.dim : c.bad,
        dialog.note,
        body.w());
  const bool allowed = dialog.allowed && !typed.empty();
  const bool ok = button(
      "OK" + std::string(dialog.id),
      ImVec2(body.lo.x, top),
      ImVec2(mid - gap * 0.5f, body.hi.y),
      allowed,
      Icon::kCheck);
  const bool cancel = button(
      "Cancel" + std::string(dialog.id),
      ImVec2(mid + gap * 0.5f, top),
      body.hi,
      true,
      Icon::kCross);
  // The popup is closed here rather than left to keyboard navigation, which an application may
  // leave off.
  const bool left = cancel || ImGui::IsKeyPressed(ImGuiKey_Escape, false);
  const bool taken = !left && allowed && (entered || ok);
  focus = !left && entered && !taken; // the field goes on
  if (left || taken)
    ImGui::CloseCurrentPopup();
  endSmall();
  return taken;
}

} // namespace eos::frontend
