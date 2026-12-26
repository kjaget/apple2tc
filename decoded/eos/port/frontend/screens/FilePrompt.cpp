// The prompt for saving and loading: a card for each saved game with the patch of its mission, what
// quarter it is in and who plays.
#include "FilePrompt.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "../imgui/Widgets.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Skin.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

using skin::Box;
using skin::px;

// The card of a saved game. Pressed 1: it was chosen; 2: twice, to load it at once.
int fileCard(
    ImDrawList *draw,
    const std::string &file,
    const SavedGame *saved,
    bool chosen,
    const Box &box) {
  using namespace skin;
  const auto &c = colours();
  const auto state = hit(file + "##file", box.lo, box.hi);
  piece(draw, chosen ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  if (state.hovered && !chosen)
    draw->AddRectFilled(
        ImVec2(box.lo.x + 2, box.lo.y + 2),
        ImVec2(box.hi.x - 2, box.hi.y - 2),
        fade(c.accent, 0.08f),
        px(4));
  const float patch = box.h() - px(14), mid = box.mid().y, x = box.lo.x + px(14) + patch + px(16),
              right = box.hi.x - px(16), one = mid - px(13), two = mid + px(14);
  const bool known = saved != nullptr && saved->readable;
  if (known)
    missionPatch(
        draw, saved->mission, ImVec2(box.lo.x + px(14) + patch * 0.5f, mid), patch / scale());
  else
    icon(
        draw,
        saved != nullptr ? Icon::kAlert : Icon::kSave,
        ImVec2(box.lo.x + px(14) + patch * 0.5f, mid),
        32,
        saved != nullptr ? c.badGlass : c.glassDim);
  // At the right when it was written and who plays.
  float edge = right;
  if (saved != nullptr) {
    text(draw, Face::kBody, 18, ImVec2(right, two), c.glassDim, saved->written, 1);
    float at = right;
    for (auto who = saved->players.rbegin(); who != saved->players.rend(); ++who, at -= px(24))
      lamp(draw, ImVec2(at - px(8), one), who->computer ? 11 : 17, playerColour(who->colour));
    const auto person = std::find_if(
        saved->players.begin(), saved->players.end(), [](const auto &w) { return !w.computer; });
    if (person != saved->players.end()) {
      const float room = box.w() * 0.26f;
      fitText(draw, Face::kBold, 19, ImVec2(at - px(6), one), c.glass, person->name, room, 1);
      at -= px(6) + std::min(room, width(Face::kBold, 19, person->name));
    }
    edge = std::min(at, right - width(Face::kBody, 18, saved->written)) - px(18);
  }
  fitText(draw, Face::kHead, 22, ImVec2(x, one), chosen ? c.accent : c.glass, file, edge - x);
  std::string line = saved == nullptr ? std::string() : "Cannot be read";
  if (known) {
    line = saved->missionName + (saved->network ? ", network game, " : ", ");
    line += saved->ended ? "ended after " + std::to_string(saved->quarter) +
            (saved->quarter == 1 ? " quarter" : " quarters")
                         : saved->date + ", quarter " + std::to_string(saved->quarter) +
            (saved->limit != 0 ? " of " + std::to_string(saved->limit) : "");
  }
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(x, two),
      known || saved == nullptr ? c.glassDim : c.badGlass,
      line,
      edge - x);
  return state.hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) ? 2
      : state.pressed                                                        ? 1
                                                                             : 0;
}

} // namespace

void drawFilePrompt(UiState &ui) {
  using namespace skin;
  auto &prompt = ui.filePrompt;
  Box body;
  if (!beginDialog(
          "##filePrompt",
          prompt.saving ? "Save the game" : "Load a game",
          prompt.saving ? Icon::kSave : Icon::kFolder,
          1080,
          760,
          ui.modal == Modal::FilePrompt,
          body))
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float keys = body.hi.y - px(54);
  const Box list{body.lo, ImVec2(body.hi.x, keys - px(100))};

  // The saved games, the newest first.
  const float in = px(8), card = px(74), gap = px(8);
  piece(draw, Piece::kInset, list.lo, list.hi);
  bool twice = false;
  const Box inner{
      ImVec2(list.lo.x + in, list.lo.y + in), ImVec2(list.hi.x - px(4), list.hi.y - in)};
  beginRegion("##files", inner);
  if (prompt.files.empty()) {
    text(
        ImGui::GetWindowDrawList(),
        Face::kBody,
        21,
        inner.mid(),
        c.glassDim,
        "No saved games here",
        0.5f);
  }
  const float all = static_cast<float>(prompt.files.size()) * (card + gap) - gap,
              wide = inner.w() - px(all > inner.h() ? 18 : 4);
  const ImVec2 start = ImGui::GetCursorScreenPos();
  for (std::size_t i = 0; i < prompt.files.size(); ++i) {
    const float y = start.y + static_cast<float>(i) * (card + gap);
    const bool chosen = prompt.files[i] == prompt.name || prompt.files[i] == prompt.name + ".eos";
    const int pressed = fileCard(
        ImGui::GetWindowDrawList(),
        prompt.files[i],
        i < prompt.games.size() ? &prompt.games[i] : nullptr,
        chosen,
        {ImVec2(start.x, y), ImVec2(start.x + wide, y + card)});
    if (pressed != 0)
      prompt.name = prompt.files[i];
    twice = twice || pressed == 2;
  }
  ImGui::EndChild();

  // The name.
  const float mid = list.hi.y + px(34), label = width(Face::kBold, 20, "File name") + px(20);
  text(draw, Face::kBold, 20, ImVec2(body.lo.x + px(4), mid), c.ink, "File name");
  char buffer[256];
  buffer[prompt.name.copy(buffer, sizeof buffer - 1)] = 0;
  ImGui::SetCursorScreenPos(
      ImVec2(body.lo.x + label, std::round(mid - ImGui::GetFrameHeight() * 0.5f)));
  if (prompt.focus) {
    ImGui::SetKeyboardFocusHere();
    prompt.focus = false;
  }
  bool entered = false;
  {
    const FieldRim rim;
    ImGui::SetNextItemWidth(body.hi.x - body.lo.x - label);
    entered =
        ImGui::InputText("##fileName", buffer, sizeof buffer, ImGuiInputTextFlags_EnterReturnsTrue);
  }
  imgui::record("File name", ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), true);
  prompt.name = buffer;

  const auto exists = [&](const std::string &name) {
    return std::find(prompt.files.begin(), prompt.files.end(), name) != prompt.files.end();
  };
  const bool named = prompt.name.find_first_not_of(' ') != std::string::npos;
  const bool overwrite = prompt.saving && (exists(prompt.name) || exists(prompt.name + ".eos"));
  // What went wrong, what will be lost, or where all this is.
  const float line = mid + px(38), left = body.lo.x + label;
  if (!prompt.error.empty() || overwrite) {
    const std::string words =
        !prompt.error.empty() ? prompt.error : "This replaces the saved game of that name.";
    const ImU32 light = !prompt.error.empty() ? c.bad : c.warn;
    icon(draw, Icon::kAlert, ImVec2(left + px(10), line), 20, light);
    fitText(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(28), line),
        light,
        words,
        body.hi.x - left - px(28));
  } else {
    icon(draw, Icon::kFolder, ImVec2(left + px(10), line), 20, c.dim);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(28), line),
        c.dim,
        prompt.folder,
        body.hi.x - left - px(28));
  }

  const char *name = !prompt.saving ? "Load##filePrompt"
      : overwrite                   ? "Overwrite##filePrompt"
                                    : "Save##filePrompt";
  const float primaryWide = px(230), cancelWide = px(180);
  const bool pressed = primary(
      name,
      ImVec2(body.hi.x - primaryWide, keys),
      body.hi,
      named,
      prompt.saving ? Icon::kSave : Icon::kFolder);
  const bool cancel = button(
      "Cancel##filePrompt",
      ImVec2(body.hi.x - primaryWide - px(12) - cancelWide, keys),
      ImVec2(body.hi.x - primaryWide - px(12), body.hi.y),
      true,
      Icon::kCross);
  // The other screens leave Esc to a text field, which has the focus here.
  if (cancel || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    cancelFilePrompt(ui);
  else if (pressed || (entered && named && !overwrite) || (twice && !prompt.saving)) // Enter never
                                                                                     // overwrites a
                                                                                     // file
    prompt.chosen = prompt.name;
  endDialog();
}

} // namespace eos::frontend
