#include "Shell.hpp"

#include <algorithm>

#include "../imgui/Widgets.hpp"
#include "imgui_internal.h"

namespace eos::skin {

Bar beginBar(
    const std::string &title,
    const std::string &note,
    const char *back,
    bool backEnabled) {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  const auto &c = colours();
  beginFixed("##topbar", {ImVec2(0, 0), ImVec2(size.x, px(kTopHeight))});
  ImDrawList *draw = ImGui::GetWindowDrawList();
  draw->PushClipRectFullScreen();
  piece(draw, Piece::kBar, ImVec2(-px(8), 0), ImVec2(size.x + px(8), px(kTopHeight)));
  drawMark(draw);
  float x = px(160);
  Bar bar{{}, false};
  if (back != nullptr) {
    const ImVec2 lo(x, px(10)), hi(x + px(124), px(kTopHeight - 11));
    bar.back = button(back, lo, hi, backEnabled, Icon::kPrevious, 20);
    x = hi.x + px(24);
  }
  text(draw, Face::kHead, 30, ImVec2(x, px(note.empty() ? 40 : 29)), c.ink, upper(title), 0, 2.0f);
  const float wide =
      std::max(width(Face::kHead, 30, upper(title), 2.0f), width(Face::kBody, 18, note));
  text(draw, Face::kBody, 18, ImVec2(x, px(56)), c.dim, note);
  imgui::record(title, ImVec2(x, px(10)), ImVec2(x + wide, px(kTopHeight - 11)), false);
  bar.free = {ImVec2(x + wide + px(24), px(10)), ImVec2(size.x - px(14), px(kTopHeight - 11))};
  return bar;
}

void endBar() {
  ImGui::GetWindowDrawList()->PopClipRect();
  ImGui::End();
}

Box beginFoot(bool place) {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  const float top = size.y - px(kFootHeight), mid = top + px(kFootHeight) * 0.5f;
  beginFixed("##statusbar", {ImVec2(0, top), size});
  ImDrawList *draw = ImGui::GetWindowDrawList();
  draw->PushClipRectFullScreen();
  piece(draw, Piece::kFoot, ImVec2(-px(8), top), ImVec2(size.x + px(8), size.y));
  const std::string hint = skinKeys(place);
  text(draw, Face::kBody, 17, ImVec2(size.x - px(24), mid), colours().dim, hint, 1);
  return {ImVec2(px(18), top), ImVec2(size.x - px(48) - width(Face::kBody, 17, hint), size.y)};
}

void endFoot() {
  endBar();
}

bool beginDialog(
    const char *id,
    const std::string &title,
    Icon icon,
    float wide,
    float high,
    bool open,
    Box &body) {
  if (!open) {
    if (ImGui::IsPopupOpen(id))
      ImGui::ClosePopupToLevel(ImGui::GetCurrentContext()->BeginPopupStack.Size, true);
    return false;
  }
  if (!ImGui::IsPopupOpen(id))
    ImGui::OpenPopup(id);
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const ImVec2 size(std::min(px(wide), display.x * 0.94f), std::min(px(high), display.y * 0.94f));
  ImGui::SetNextWindowPos(
      ImVec2(display.x * 0.5f, display.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(size, ImGuiCond_Always);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(24), px(20)));
  const bool shown = ImGui::BeginPopupModal(id, nullptr, kFixedWindow);
  ImGui::PopStyleVar();
  if (!shown)
    return false;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const ImVec2 lo = ImGui::GetWindowPos(), hi(lo.x + size.x, lo.y + size.y);
  ImGui::PushClipRect(ImVec2(0, 0), display, false); // its frame is a little outside
  if (look() == Look::kMissionControl) // its glass would let the page show through
    draw->AddRectFilled(lo, hi, IM_COL32(4, 15, 27, 245));
  const float top = panel(draw, lo, hi, title, icon);
  ImGui::PopClipRect();
  body = {ImVec2(lo.x + px(22), top + px(4)), ImVec2(hi.x - px(22), hi.y - px(20))};
  return true;
}

void endDialog() {
  ImGui::EndPopup();
}

bool beginSmall(
    const char *id,
    const std::string &title,
    Icon icon,
    float wide,
    float high,
    Box &body) {
  ImGui::SetNextWindowSize(ImVec2(px(wide), px(high)));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(16), px(12)));
  const bool open = ImGui::BeginPopup(
      id,
      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
          ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::PopStyleVar();
  if (!open)
    return false;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const ImVec2 lo = ImGui::GetWindowPos(), size = ImGui::GetWindowSize(),
               hi(lo.x + size.x, lo.y + size.y);
  draw->PushClipRect(ImVec2(0, 0), ImGui::GetIO().DisplaySize, false);
  for (const float far : {13.0f, 8.0f, 4.0f}) // it stands out from what it lies on
    draw->AddRectFilled(
        ImVec2(lo.x - px(far), lo.y - px(far)),
        ImVec2(hi.x + px(far), hi.y + px(far)),
        IM_COL32(0, 0, 0, 52),
        px(far));
  if (look() == Look::kMissionControl) // whose panels are of glass
    draw->AddRectFilled(lo, hi, IM_COL32(4, 15, 27, 250));
  const float top = panel(draw, lo, hi, title, icon);
  draw->PopClipRect();
  body = {ImVec2(lo.x + px(16), top + px(2)), ImVec2(hi.x - px(16), hi.y - px(14))};
  return true;
}

void endSmall() {
  ImGui::EndPopup();
}

void takeKeys(std::initializer_list<ImGuiKey> keys) {
  for (const auto one : keys)
    ImGui::SetKeyOwner(one, ImGui::GetID("##keys"));
}

void glass(ImDrawList *draw, const Box &box, float strength) {
  const float round = px(look() == Look::kMissionControl ? 0 : 5);
  draw->AddRectFilled(box.lo, box.hi, fade(IM_COL32(3, 9, 19, 214), strength), round);
  draw->AddRect(
      box.lo,
      box.hi,
      fade(
          look() == Look::kMissionControl ? IM_COL32(98, 216, 255, 110)
                                          : IM_COL32(236, 240, 232, 70),
          strength),
      round);
}

} // namespace eos::skin
