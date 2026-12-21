#include "NewGameSetup.hpp"

#include <cstring>
#include <string>

#include "../../data/generated/records.hpp"
#include "../../game/queries/Texts.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

constexpr ImGuiWindowFlags kFullWindow = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

constexpr std::size_t kMissionCount = 7; // records 0-6; record 7 is not offered

const char *const kTypeNames[3] = {"Human", "Computer", "Off"};
const char *const kColourNames[4] = {"Amber", "Green", "Violet", "Cyan"};

// A tick box drawn as a selectable so the headless harness can click it.
bool tickBox(const std::string &name, bool &value) {
  const std::string label = std::string(value ? "[x] " : "[ ] ") + name;
  if (imgui::selectable(label, false)) {
    value = !value;
    return true;
  }
  return false;
}

void drawSlot(UiState &ui, std::size_t slot) {
  auto &s = ui.setup.slots[slot];
  const bool off = s.type == SlotType::Off;
  const std::string id = std::to_string(slot + 1);
  ImGui::PushID(static_cast<int>(slot));
  imgui::text("Slot " + id);
  ImGui::SameLine(70.0f);
  for (std::size_t t = 0; t < 3; ++t) {
    if (t != 0)
      ImGui::SameLine();
    const auto type = static_cast<SlotType>(t);
    if (imgui::selectable(std::string(kTypeNames[t]) + "##type" + id, s.type == type) &&
        s.type != type)
      setSlotType(ui.setup, slot, type);
  }
  ImGui::Indent(70.0f);
  ImGui::BeginDisabled(off);
  if (off) {
    imgui::text("New Player");
  } else {
    char buffer[kNameLimit + 1];
    std::strncpy(buffer, s.name.c_str(), sizeof buffer - 1);
    buffer[sizeof buffer - 1] = 0;
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::InputText("##name", buffer, sizeof buffer))
      s.name = sanitizeName(buffer);
  }
  for (std::size_t c = 0; c < 4; ++c) {
    ImGui::SameLine();
    const auto colour = static_cast<game::PlayerColor>(c);
    if (imgui::selectable(std::string(kColourNames[c]) + "##colour" + id, s.color == colour))
      s.color = colour;
  }
  ImGui::EndDisabled();
  ImGui::Unindent(70.0f);
  ImGui::PopID();
}

} // namespace

void drawNewGameSetup(const game::Game &, UiState &ui, Intents &out) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(display);
  ImGui::Begin("New Game Setup", nullptr, kFullWindow);
  ImGui::BeginDisabled(ui.modal != Modal::None);
  imgui::text("New Game");
  ImGui::Separator();

  imgui::splitColumns(0.5f);
  imgui::text("Players");
  for (std::size_t slot = 0; slot < 4; ++slot)
    drawSlot(ui, slot);
  imgui::nextColumn();

  imgui::text("Mission");
  for (std::size_t m = 0; m < kMissionCount; ++m) {
    const std::string name(eos::data::kGameStates[m].mission.name_text);
    if (imgui::selectable(name, ui.setup.mission == m) && ui.setup.mission != m)
      setMission(ui, m);
  }
  ImGui::Spacing();
  for (const auto &line : game::queries::missionProfile(ui.setup.mission))
    imgui::text(line);
  ImGui::Spacing();
  imgui::text("Rules (fixed for the whole game once you press Start)");
  tickBox("Shuttles", ui.setup.shuttles);
  tickBox("Sponsors", ui.setup.sponsors);
  tickBox("Ads", ui.setup.ads);
  imgui::endColumns();

  ImGui::Separator();
  if (imgui::button("Back"))
    ui.screen = Screen::Title;
  ImGui::SameLine();
  const bool startable = setupStartable(ui.setup);
  if (imgui::button("Start", startable))
    out.list.push_back(setupGameOf(ui.setup));
  if (!startable)
    imgui::text("At least one player must be Human.");
  ImGui::EndDisabled();
  ImGui::End();
}

void drawBriefingModal(const game::Game &game, UiState &ui) {
  if (ui.modal != Modal::Briefing)
    return;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(display.x * 0.7f, display.y * 0.75f), ImGuiCond_Always);
  ImGui::SetNextWindowFocus();
  ImGui::Begin(
      "Message from EOS Central",
      nullptr,
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
          ImGuiWindowFlags_NoSavedSettings);
  for (const auto line : game::queries::briefingLetter())
    imgui::text(std::string(line));
  ImGui::Separator();
  for (const auto line : game::queries::missionBriefing(game.mission()))
    imgui::text(std::string(line));
  ImGui::Separator();
  if (imgui::button("Begin"))
    ui.modal = Modal::None;
  ImGui::End();
}

} // namespace eos::frontend
