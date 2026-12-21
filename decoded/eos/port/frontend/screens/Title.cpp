#include "Title.hpp"

#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

constexpr ImGuiWindowFlags kFullWindow = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

} // namespace

void drawOptionsModal(UiState &ui) {
  if (ui.modal != Modal::Options)
    return;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(360.0f, 140.0f), ImGuiCond_Always);
  ImGui::SetNextWindowFocus();
  ImGui::Begin(
      "Options - Placeholder",
      nullptr,
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
          ImGuiWindowFlags_NoSavedSettings);
  imgui::text("There are no options yet.");
  if (imgui::button("Close"))
    ui.modal = Modal::None;
  ImGui::End();
}

void drawTitle(const game::Game &, UiState &ui, Intents &out) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(display);
  ImGui::Begin("Title", nullptr, kFullWindow);
  ImGui::BeginDisabled(ui.modal != Modal::None);
  ImGui::SetCursorPos(ImVec2(display.x * 0.5f - 120.0f, display.y * 0.25f));
  ImGui::BeginGroup();
  ImGui::SetWindowFontScale(2.0f);
  imgui::text("Earth Orbit Stations");
  ImGui::SetWindowFontScale(1.0f);
  imgui::text("Version 0.1 (port)");
  ImGui::Spacing();
  ImGui::Spacing();
  if (imgui::button("New Game"))
    openNewGame(ui);
  if (imgui::button("Load Game"))
    out.list.push_back(LoadRequested{});
  if (imgui::button("Options"))
    openOptions(ui);
  if (imgui::button("Quit"))
    out.list.push_back(Quit{});
  ImGui::EndGroup();
  ImGui::EndDisabled();
  ImGui::End();
  drawOptionsModal(ui);
}

} // namespace eos::frontend
