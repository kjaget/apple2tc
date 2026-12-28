#include "Scene.hpp"

#include <algorithm>
#include <utility>

namespace eos::skin {

namespace {

// The view as an opening between the consoles: a shadow along its sides.
void viewEdges(ImDrawList *draw, const Box &view) {
  const ImU32 dark = IM_COL32(0, 2, 8, 190), none = IM_COL32(0, 2, 8, 0);
  const float deep = px(16);
  draw->AddRectFilledMultiColor(
      view.lo, ImVec2(view.lo.x + deep, view.hi.y), dark, none, none, dark);
  draw->AddRectFilledMultiColor(
      ImVec2(view.hi.x - deep, view.lo.y), view.hi, none, dark, dark, none);
  draw->AddRectFilledMultiColor(
      view.lo, ImVec2(view.hi.x, view.lo.y + deep), dark, dark, none, none);
}

} // namespace

void beginFixed(const char *name, const Box &box) {
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  ImGui::SetNextWindowPos(box.lo);
  ImGui::SetNextWindowSize(ImVec2(box.w(), box.h()));
  ImGui::Begin(name, nullptr, kFixedWindow | ImGuiWindowFlags_NoBringToFrontOnFocus);
  ImGui::PopStyleVar();
}

Scene beginScene(const char *name, Place place, float left, float right, float head) {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  const float top = px(kTopHeight), bottom = size.y - px(kFootHeight);
  Scene s;
  s.consoles = view() == View::kOpen;
  s.gap = s.consoles ? 0.0f : px(10);
  if (s.consoles)
    page();
  else
    drawPlace(ImGui::GetBackgroundDrawList(), place, ImVec2(0, 0), size);
  beginFixed(name, {ImVec2(0, top), ImVec2(size.x, bottom)});
  // Consoles stand at the edges of the screen; panels keep a distance from them.
  const float edge = s.consoles ? 0.0f : px(12);
  s.page = {ImVec2(0, top), ImVec2(size.x, bottom)};
  s.left = {ImVec2(edge, top + edge), ImVec2(edge + px(left), bottom - edge)};
  s.right = {ImVec2(size.x - edge - px(right), top + edge), ImVec2(size.x - edge, bottom - edge)};
  s.view = {ImVec2(s.left.hi.x + edge, top + edge), ImVec2(s.right.lo.x - edge, bottom - edge)};
  s.head = {s.view.lo, ImVec2(s.view.hi.x, s.view.lo.y + px(head))};
  if (s.consoles) {
    ImDrawList *draw = ImGui::GetWindowDrawList();
    drawPlace(draw, place, s.view.lo, s.view.hi, 0.62f);
    // Darker behind the name.
    const ImU32 dark = IM_COL32(2, 6, 14, 205), none = IM_COL32(2, 6, 14, 0);
    draw->AddRectFilledMultiColor(
        s.view.lo, ImVec2(s.view.hi.x, s.head.hi.y + px(16)), dark, dark, none, none);
  }
  return s;
}

void sceneSides(const Scene &s) {
  if (!s.consoles)
    return;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  if (look() != Look::kMissionControl) // plates of metal stand out over the view, lines do not
    viewEdges(draw, s.view);
  // Plates that go on beyond the edges of the screen: only the side to the view is seen.
  const float far = px(40);
  ground(draw, ImVec2(-far, s.left.lo.y - far), ImVec2(s.left.hi.x, s.left.hi.y + far));
  ground(
      draw,
      ImVec2(s.right.lo.x, s.right.lo.y - far),
      ImVec2(s.right.hi.x + far, s.right.hi.y + far));
}

namespace {

// A panel, or on a console the groove to the part above.
void partGround(ImDrawList *draw, const Scene &s, const Box &part) {
  if (!s.consoles) {
    ground(draw, part.lo, part.hi);
  } else if (part.lo.y > s.page.lo.y + 1) {
    const bool lines = look() == Look::kMissionControl;
    const float a = part.lo.x + (part.lo.x > 0 ? px(3) : 0.0f),
                b = part.hi.x - (part.lo.x > 0 ? 0.0f : px(3)), y = part.lo.y;
    draw->AddRectFilled(
        ImVec2(a, y - 1),
        ImVec2(b, y),
        lines ? fade(colours().accent, 0.45f) : IM_COL32(8, 11, 13, 210));
    if (!lines)
      draw->AddRectFilled(ImVec2(a, y), ImVec2(b, y + 1), IM_COL32(255, 255, 255, 40));
  }
}

} // namespace

float scenePart(const Scene &s, const Box &part, const std::string &title, Icon icon) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  partGround(draw, s, part);
  return heading(draw, part.lo, part.hi, title, icon);
}

float scenePart(
    const Scene &s,
    const Box &part,
    std::initializer_list<Heading> tabs,
    std::size_t &chosen) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  partGround(draw, s, part);
  return headings(draw, part.lo, part.hi, tabs, chosen);
}

void sceneHead(const Scene &s) {
  if (!s.consoles)
    piece(ImGui::GetWindowDrawList(), Piece::kPlate, s.head.lo, s.head.hi);
}

void endScene() {
  ImGui::End();
}

void beginRegion(const char *id, const Box &box) {
  ImGui::SetCursorScreenPos(box.lo);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  ImGui::BeginChild(id, ImVec2(box.w(), box.h()));
  ImGui::PopStyleVar();
}

void figure(
    ImDrawList *draw,
    const Box &box,
    const char *caption,
    const std::string &value,
    ImU32 colour) {
  piece(draw, Piece::kInset, box.lo, box.hi);
  const float mid = (box.lo.x + box.hi.x) * 0.5f;
  fitText(
      draw,
      Face::kBold,
      17,
      ImVec2(mid, box.lo.y + px(17)),
      colours().glassDim,
      caption,
      box.w() - px(10),
      0.5f);
  fitText(
      draw,
      Face::kFigures,
      24,
      ImVec2(mid, box.lo.y + px(42)),
      colour,
      value,
      box.w() - px(10),
      0.5f);
}

void viewText(
    ImDrawList *draw,
    Face face,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &label,
    float align,
    float track) {
  const ImU32 shade = IM_COL32(0, 4, 12, 120);
  const float d = std::max(1.0f, px(1.2f));
  for (const auto &[x, y] :
       {std::pair(-d, 0.0f),
        std::pair(d, 0.0f),
        std::pair(0.0f, -d),
        std::pair(0.0f, d),
        std::pair(d, d),
        std::pair(d, 2 * d)})
    text(draw, face, size, ImVec2(at.x + x, at.y + y), shade, label, align, track);
  text(draw, face, size, at, colour, label, align, track);
}

} // namespace eos::skin
