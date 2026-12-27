#include "Title.hpp"

#include <cmath>
#include <iterator>
#include <string>

#include "../../app/Version.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Scene.hpp"
#include "../skin/Skin.hpp"
#include "imgui.h"

namespace eos::frontend {

void drawTitle(UiState &ui, Intents &out) {
  using namespace skin;
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  drawPlace(ImGui::GetBackgroundDrawList(), Place::kTitle, ImVec2(0, 0), size, 0.6f);
  beginFixed("##title", {ImVec2(0, 0), size});
  ImDrawList *draw = ImGui::GetWindowDrawList();

  const float left = px(104), top = px(64), unit = kName.unit * scale();
  const float rim = 4.5f * unit; // around the letters in their picture
  // On whole pixels: the letters are of the same dots as the picture behind them.
  const ImVec2 nameLo(std::round((left - rim) * 0.5f) * 2.0f, std::round(top)),
      nameHi(nameLo.x + kName.wide * unit, top + kName.high * unit);
  picture(draw, textures().name, nameLo, nameHi);
  imgui::record(kName.text, nameLo, nameHi, false);
  text(
      draw,
      Face::kHead,
      34,
      ImVec2(left + px(10), nameHi.y + px(22)),
      IM_COL32(250, 236, 200, 255),
      kName.tag,
      0,
      1.5f);

  struct Entry {
    const char *label;
    Icon icon;
  };
  constexpr Entry kEntries[] = {
      {"New Game", Icon::kShuttle},
      {"Load Game", Icon::kFolder},
      {"Network Game", Icon::kDish},
      {"Options", Icon::kGear},
      {"Quit", Icon::kExit}};
  constexpr auto kCount = static_cast<float>(std::size(kEntries));
  const float keys = px(60), gap = px(10), wide = px(310);
  const ImVec2 lo(left + px(10), nameHi.y + px(78));
  if (look() != Look::kMissionControl) // whose keys stand on the picture
    panel(
        draw,
        ImVec2(lo.x - px(22), lo.y - px(20)),
        ImVec2(lo.x + wide + px(22), lo.y + kCount * keys + (kCount - 1) * gap + px(20)));
  int chosen = -1;
  for (std::size_t i = 0; i < std::size(kEntries); ++i) {
    const ImVec2 a(lo.x, lo.y + static_cast<float>(i) * (keys + gap)), b(lo.x + wide, a.y + keys);
    if (i == 0 ? primary(kEntries[i].label, a, b, true, kEntries[i].icon)
               : button(kEntries[i].label, a, b, true, kEntries[i].icon, 22))
      chosen = static_cast<int>(i);
  }
  switch (chosen) {
  case 0:
    openNewGame(ui);
    break;
  case 1:
    out.list.push_back(LoadRequested{});
    break;
  case 2:
    openNetwork(ui);
    break;
  case 3:
    openOptions(ui);
    break;
  case 4:
    out.list.push_back(Quit{});
    break;
  default:
    break;
  }
  // Darker along the lower edge, where the land is light.
  const ImU32 none = IM_COL32(2, 5, 12, 0), dark = IM_COL32(2, 5, 12, 215);
  draw->AddRectFilledMultiColor(ImVec2(0, size.y - px(84)), size, none, none, dark, dark);
  const std::string version =
      std::string("Version ") + app::kVersion + " (port)     " + skinKeys(false);
  text(
      draw,
      Face::kBody,
      20,
      ImVec2(size.x - px(24), size.y - px(26)),
      IM_COL32(236, 240, 248, 235),
      version,
      1);
  ImGui::End();
}

} // namespace eos::frontend
