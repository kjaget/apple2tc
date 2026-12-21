#include "Title.hpp"

#include "../imgui/Widgets.hpp"
#include "imgui.h"

#include <algorithm>
#include <initializer_list>

namespace eos::frontend {

namespace {

constexpr ImGuiWindowFlags kFullWindow = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

// Width of the widest label plus frame padding: one width for a whole button column.
float columnWidth(std::initializer_list<const char *> labels) {
  float widest = 0.0f;
  for (const char *label : labels)
    widest = std::max(widest, ImGui::CalcTextSize(label).x);
  return widest + ImGui::GetStyle().FramePadding.x * 2.0f;
}

// Moves the cursor so an item of this width is centered in the window's content area.
void centerNext(float width) {
  const float avail = ImGui::GetContentRegionAvail().x;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (avail - width) * 0.5f));
}

void centeredText(const char *label) {
  centerNext(ImGui::CalcTextSize(label).x);
  imgui::text(label);
}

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
  centeredText("There are no options yet.");
  const float width = columnWidth({"Close"});
  centerNext(width);
  if (imgui::button("Close", true, width))
    ui.modal = Modal::None;
  ImGui::End();
}

void drawTitle(const game::Game &, UiState &ui, Intents &out) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(display);
  ImGui::Begin("Title", nullptr, kFullWindow);
  ImGui::BeginDisabled(ui.modal != Modal::None);
  ImGui::SetCursorPosY(display.y * 0.25f);
  ImGui::BeginGroup();
  ImGui::SetWindowFontScale(2.0f);
  centeredText("Earth Orbit Stations");
  ImGui::SetWindowFontScale(1.0f);
  centeredText("Version 0.1 (port)");
  ImGui::Spacing();
  ImGui::Spacing();
  // One width for the column, the widest label plus padding, centered in the window.
  const float width = columnWidth({"New Game", "Load Game", "Options", "Quit"});
  centerNext(width);
  if (imgui::button("New Game", true, width))
    openNewGame(ui);
  centerNext(width);
  if (imgui::button("Load Game", true, width))
    out.list.push_back(LoadRequested{});
  centerNext(width);
  if (imgui::button("Options", true, width))
    openOptions(ui);
  centerNext(width);
  if (imgui::button("Quit", true, width))
    out.list.push_back(Quit{});
  ImGui::EndGroup();
  ImGui::EndDisabled();
  ImGui::End();
  drawOptionsModal(ui);
}

} // namespace eos::frontend
