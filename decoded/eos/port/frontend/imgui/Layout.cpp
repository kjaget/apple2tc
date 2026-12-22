#include "Layout.hpp"

#include "imgui_internal.h"

namespace eos::imgui {

namespace {

// A modal whose screen or tab is gone is no longer submitted, so beginModal cannot close it,
// and ImGui would go on blocking the input for it. Every page closes such a modal.
void closeAbandonedModals() {
  const ImGuiContext &g = *ImGui::GetCurrentContext();
  for (int level = 0; level < g.OpenPopupStack.Size; ++level) {
    const ImGuiWindow *window = g.OpenPopupStack[level].Window;
    if (window && (window->Flags & ImGuiWindowFlags_Modal) && !window->Active &&
        !window->WasActive) {
      ImGui::ClosePopupToLevel(level, true);
      return;
    }
  }
}

} // namespace

void beginPage(const char *name) {
  closeAbandonedModals();
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(ImVec2(0.0f, kTopBarHeight));
  ImGui::SetNextWindowSize(ImVec2(display.x, display.y - kTopBarHeight - kStatusBarHeight));
  ImGui::Begin(name, nullptr, kFixedWindowFlags);
}

void beginFullWindow(const char *name) {
  closeAbandonedModals();
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
  ImGui::Begin(name, nullptr, kFullWindowFlags);
}

void endPage() {
  ImGui::End();
}

bool beginModal(const char *title, ImVec2 size, bool open, ImGuiWindowFlags flags) {
  if (!open) {
    if (ImGui::IsPopupOpen(title))
      ImGui::ClosePopupToLevel(ImGui::GetCurrentContext()->BeginPopupStack.Size, true);
    return false;
  }
  if (!ImGui::IsPopupOpen(title))
    ImGui::OpenPopup(title);
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  if (size.y > 0.0f) {
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
  } else {
    ImGui::SetNextWindowSizeConstraints(ImVec2(size.x, 0.0f), ImVec2(size.x, display.y * 0.9f));
    flags |= ImGuiWindowFlags_AlwaysAutoResize;
  }
  return ImGui::BeginPopupModal(title, nullptr, kModalFlags | flags);
}

void endModal() {
  ImGui::EndPopup();
}

} // namespace eos::imgui
