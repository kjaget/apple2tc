#include "NewGameSetup.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <string_view>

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

  // Two panes side by side: setup on the left, the highlighted mission's briefing on the
  // right. Child windows give each pane its own padding and scrolling; the legacy Columns
  // API sized and clipped the list badly. The bottom row (Back / Start) stays outside.
  const ImGuiStyle &style = ImGui::GetStyle();
  const float footer = ImGui::GetFrameHeight() * 2.0f + style.ItemSpacing.y * 3.0f;
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float paneHeight = std::max(avail.y - footer, 100.0f);
  const float leftWidth = std::floor((avail.x - style.ItemSpacing.x) * 0.5f);

  if (ImGui::BeginChild("##setup-left", ImVec2(leftWidth, paneHeight), ImGuiChildFlags_Borders)) {
    imgui::text("Players");
    for (std::size_t slot = 0; slot < 4; ++slot)
      drawSlot(ui, slot);
    ImGui::Spacing();
    imgui::text("Mission");
    for (std::size_t m = 0; m < kMissionCount; ++m) {
      const std::string name(eos::data::kGameStates[m].mission.name_text);
      if (imgui::selectable(name, ui.setup.mission == m) && ui.setup.mission != m)
        setMission(ui, m);
    }
    ImGui::Spacing();
    imgui::text("Rules (fixed for the whole game once you press Start)");
    tickBox("Shuttles", ui.setup.shuttles);
    tickBox("Sponsors", ui.setup.sponsors);
    tickBox("Ads", ui.setup.ads);
  }
  ImGui::EndChild();

  ImGui::SameLine();
  if (ImGui::BeginChild("##setup-right", ImVec2(0.0f, paneHeight), ImGuiChildFlags_Borders)) {
    if (ui.setup.mission < kMissionCount) {
      imgui::wrappedText(
          "Briefing: " + std::string(eos::data::kGameStates[ui.setup.mission].mission.name_text));
      ImGui::Separator();
      // The briefing scrolls on its own when it is longer than the pane.
      if (ImGui::BeginChild("##setup-briefing", ImVec2(0.0f, 0.0f))) {
        for (const auto line : game::queries::missionBriefing(ui.setup.mission))
          imgui::wrappedText(std::string(line));
      }
      ImGui::EndChild();
    }
  }
  ImGui::EndChild();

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

namespace {

constexpr const char *kBriefingTitle = "Message from EOS Central";
// Gap kept between the modal and the display edges when the text is too wide.
constexpr float kBriefingMargin = 32.0f;

// The widest line of the letter and the mission briefing, in pixels.
float widestBriefingLine(const game::Game &game) {
  float widest = 0.0f;
  const auto measure = [&widest](std::string_view line) {
    const ImVec2 size = ImGui::CalcTextSize(line.data(), line.data() + line.size());
    widest = std::max(widest, size.x);
  };
  for (const auto line : game::queries::briefingLetter())
    measure(line);
  for (const auto line : game::queries::missionBriefing(game.mission()))
    measure(line);
  return widest;
}

} // namespace

void drawBriefingModal(const game::Game &game, UiState &ui) {
  if (ui.modal != Modal::Briefing)
    return;
  const ImGuiStyle &style = ImGui::GetStyle();
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  // Width fits the widest line (the text has its own line breaks), but never
  // below what the title and the Begin button need, and never past the display
  // minus the margin. Text wider than that wraps.
  const float pad = style.WindowPadding.x * 2.0f;
  const float titleWidth = ImGui::CalcTextSize(kBriefingTitle).x + style.FramePadding.x * 2.0f;
  const float buttonWidth = ImGui::CalcTextSize("Begin").x + style.FramePadding.x * 2.0f;
  const float minWidth = std::max(titleWidth, buttonWidth) + pad;
  const float maxWidth = display.x - 2.0f * kBriefingMargin;
  const float textWidth = widestBriefingLine(game) + pad;
  const bool wraps = textWidth > maxWidth;
  const float width = wraps ? maxWidth : std::max(textWidth, minWidth);

  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  // Width is fixed; height fits the content up to 90% of the display (then it scrolls).
  ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(width, display.y * 0.9f));
  ImGui::SetNextWindowFocus();
  ImGui::Begin(
      kBriefingTitle,
      nullptr,
      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
          ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);
  if (wraps)
    ImGui::PushTextWrapPos(0.0f);
  for (const auto line : game::queries::briefingLetter())
    imgui::text(std::string(line));
  ImGui::Separator();
  for (const auto line : game::queries::missionBriefing(game.mission()))
    imgui::text(std::string(line));
  if (wraps)
    ImGui::PopTextWrapPos();
  ImGui::Separator();
  if (imgui::button("Begin"))
    ui.modal = Modal::None;
  ImGui::End();
}

} // namespace eos::frontend
