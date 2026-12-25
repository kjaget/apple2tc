#include "NewGameSetup.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "../../data/generated/records.hpp"
#include "../../game/GameConstants.hpp"
#include "../../game/opponents/Opponents.hpp"
#include "../../game/queries/Texts.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

constexpr std::size_t kMissionCount = 7; // records 0-6; record 7 is not offered

const char *const kTypeNames[3] = {"Human", "Computer", "Off"};
const char *const kLevelNames[] = {"Novice", "Average", "Skilled", "Advanced", "Expert"};
const char *const kColourNames[4] = {"Amber", "Green", "Violet", "Cyan"};

// Swatch colours for the four player colours (display only; the game owns the real palette).
constexpr ImU32 kColourRgb[4] = {IM_COL32(255, 176, 0, 255), IM_COL32(60, 200, 60, 255),
                                 IM_COL32(170, 90, 230, 255), IM_COL32(40, 200, 220, 255)};

// The slot may leave Human only while another slot is Human, or the table would have no
// Human and Start could never be enabled.
bool mayLeaveHuman(const UiState &ui, std::size_t slot) {
  for (std::size_t other = 0; other < ui.setup.players.size(); ++other)
    if (other != slot && ui.setup.players[other].kind == game::PlayerKind::kHuman)
      return true;
  return false;
}

// Each type and colour is its own item sized to its content, so a hover or click can reach
// only that item (a full-width Selectable per option overlapped its neighbours).
void drawSlot(UiState &ui, std::size_t slot) {
  auto &s = ui.setup.players[slot];
  const std::string id = std::to_string(slot + 1);
  ImGui::PushID(static_cast<int>(slot));
  imgui::text("Slot " + id);
  ImGui::SameLine(70.0f);
  for (std::size_t t = 0; t < 3; ++t) {
    if (t != 0)
      ImGui::SameLine();
    const auto kind = static_cast<game::PlayerKind>(t);
    const bool allowed = kind == game::PlayerKind::kHuman || s.kind != game::PlayerKind::kHuman ||
        mayLeaveHuman(ui, slot);
    if (imgui::radio(std::string(kTypeNames[t]) + "##type" + id, s.kind == kind, allowed) &&
        s.kind != kind)
      setSlotType(ui.setup, slot, kind);
  }
  if (s.kind != game::PlayerKind::kEmpty) {
    ImGui::Indent(70.0f);
    char buffer[game::constants::kPlayerNameLength + 1];
    std::strncpy(buffer, s.name.c_str(), sizeof buffer - 1);
    buffer[sizeof buffer - 1] = 0;
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::InputText("##name", buffer, sizeof buffer))
      s.name = sanitizeName(buffer);
    for (std::size_t c = 0; c < 4; ++c) {
      ImGui::SameLine();
      const auto colour = static_cast<game::PlayerColor>(c);
      if (imgui::swatch(std::string(kColourNames[c]) + "##colour" + id, kColourRgb[c],
                        s.color == colour))
        s.color = colour;
    }
    if (s.kind == game::PlayerKind::kComputer) {
      for (std::size_t l = 0; l < std::size(kLevelNames); ++l) {
        if (l != 0)
          ImGui::SameLine();
        const auto level = static_cast<game::ComputerLevel>(l);
        if (imgui::radio(std::string(kLevelNames[l]) + "##level" + id, s.level == level, true))
          s.level = level;
      }
    }
    ImGui::Unindent(70.0f);
  }
  ImGui::Spacing();
  ImGui::PopID();
}

// The two rules changed from the original; a lobby form does not show them.
void drawChangedRules(UiState &ui) {
  imgui::heading("Changed from the original (untick to play as the original)");
  imgui::checkbox(
      "Technology growth uses each technology's own spread", ui.setup.ownTechnologySpread);
  imgui::checkbox("Rebalanced rules and modules", ui.setup.rebalanced);
  if (ImGui::IsItemHovered())
    ImGui::SetTooltip(
        "New values for 19 modules.\n"
        "Enhancements find as much as Breakthroughs.\n"
        "Technology levels get harder from D on and end at Z 99.\n"
        "Upkeep and prices can fall as well as rise.\n"
        "All players move at the same time: ads and gifts take effect at the end of the quarter, "
        "and everybody has the whole cargo space.\n"
        "A player receives one technology a quarter, up to D 00.\n"
        "Mars Rescue lasts 16 quarters, with Shuttles 32.");
}

void drawTurnTimer(UiState &ui) {
  imgui::text("Turn timer");
  for (const int minutes : {0, 2, 5, 10, 15, 30}) {
    ImGui::SameLine();
    const std::string label = minutes == 0 ? std::string("Off") : std::to_string(minutes) + " min";
    if (imgui::radio(label + "##timer", ui.net.timerMinutes == minutes, true))
      ui.net.timerMinutes = minutes;
  }
}

} // namespace

void drawNewGameSetup(UiState &ui, Intents &out) {
  imgui::beginFullWindow("New Game Setup");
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
    imgui::heading("Players");
    for (std::size_t slot = 0; slot < 4; ++slot)
      drawSlot(ui, slot);
    const std::size_t mission = ui.setup.mission;
    if (game::opponents::computersSeekGoal(mission))
      imgui::wrappedText("Computers from Average to Expert work towards this mission's goal.");
    const bool computers = std::any_of(
        ui.setup.players.begin(), ui.setup.players.end(), [](const game::PlayerSetup &p) {
          return p.kind == game::PlayerKind::kComputer;
        });
    if (computers && ui.setup.shuttles && !ui.setup.rebalanced)
      imgui::wrappedText("Computers ignore the shuttles and build at once, as in the original.");
    ImGui::Spacing();
    ImGui::Separator();
    imgui::heading("Mission");
    for (std::size_t m = 0; m < kMissionCount; ++m) {
      const std::string name(eos::data::kGameStates[m].mission.name_text);
      if (imgui::selectable(name, ui.setup.mission == m) && ui.setup.mission != m)
        setMission(ui, m);
    }
    imgui::text("Difficulty");
    for (std::size_t d = 0; d < 3; ++d) {
      ImGui::SameLine();
      const auto difficulty = static_cast<game::MissionDifficulty>(d);
      if (imgui::radio(
              std::string(game::queries::difficultyName(difficulty)) + "##difficulty",
              ui.setup.difficulty == difficulty,
              true))
        ui.setup.difficulty = difficulty;
    }
    imgui::wrappedText(game::queries::difficultyLine(
        ui.setup.mission, ui.setup.difficulty, ui.setup.rebalanced, ui.setup.shuttles));
    ImGui::Spacing();
    ImGui::Separator();
    imgui::heading("Rules (fixed for the whole game once you press Start)");
    imgui::checkbox("Shuttles", ui.setup.shuttles);
    imgui::checkbox("Sponsors", ui.setup.sponsors);
    imgui::checkbox("Ads", ui.setup.ads);
    imgui::seedInput("Seed", ui.setup.seed);
    ImGui::Spacing();
    ImGui::Separator();
    if (ui.lobbyForm) {
      imgui::wrappedText("Network games use the rebalanced rules.");
      drawTurnTimer(ui);
    } else {
      drawChangedRules(ui);
    }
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
        for (const auto &line : game::queries::missionBriefing(
                 ui.setup.mission, ui.setup.rebalanced, ui.setup.difficulty, ui.setup.shuttles))
          imgui::wrappedText(line);
      }
      ImGui::EndChild();
    }
  }
  ImGui::EndChild();

  ImGui::Separator();
  if (imgui::button("Back"))
    ui.screen = ui.lobbyForm ? Screen::Network : Screen::Title;
  ImGui::SameLine();
  const bool startable = setupStartable(ui.setup);
  if (ui.lobbyForm) {
    if (imgui::button("Open lobby", startable))
      ui.netRequests.push_back(OpenLobby{setupGameOf(ui.setup), ui.net.timerMinutes});
  } else if (imgui::button("Start", startable)) {
    out.list.push_back(setupGameOf(ui.setup));
  }
  if (!startable)
    imgui::text("At least one player must be Human.");
  imgui::endPage();
}

namespace {

constexpr const char *kBriefingTitle = "Message from EOS Central";
// Gap kept between the modal and the display edges when the text is too wide.
constexpr float kBriefingMargin = 32.0f;

// The briefing of the game's own mission.
std::vector<std::string> gameBriefing(const game::Game &game) {
  const auto &play = game.state().play;
  return game::queries::missionBriefing(
      game.mission(), play.rebalanced, play.difficulty, play.shuttles);
}

// The widest line of the letter and the mission briefing, in pixels.
float widestBriefingLine(const game::Game &game) {
  float widest = 0.0f;
  const auto measure = [&widest](std::string_view line) {
    const ImVec2 size = ImGui::CalcTextSize(line.data(), line.data() + line.size());
    widest = std::max(widest, size.x);
  };
  for (const auto line : game::queries::briefingLetter())
    measure(line);
  for (const auto &line : gameBriefing(game))
    measure(line);
  return widest;
}

} // namespace

void drawBriefingModal(const game::Game &game, UiState &ui) {
  if (ui.modal != Modal::Briefing) {
    imgui::beginModal(kBriefingTitle, ImVec2(), false);
    return;
  }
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

  // Width is fixed; height fits the content up to 90% of the display (then it scrolls).
  if (!imgui::beginModal(kBriefingTitle, ImVec2(width, 0.0f), true))
    return;
  if (wraps)
    ImGui::PushTextWrapPos(0.0f);
  for (const auto line : game::queries::briefingLetter())
    imgui::text(std::string(line));
  ImGui::Separator();
  for (const auto &line : gameBriefing(game))
    imgui::text(line);
  if (wraps)
    ImGui::PopTextWrapPos();
  ImGui::Separator();
  if (imgui::button("Begin"))
    closeBriefing(ui, game);
  imgui::endModal();
}

} // namespace eos::frontend
