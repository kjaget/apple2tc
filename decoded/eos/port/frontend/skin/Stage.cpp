#include "Stage.hpp"

#include <algorithm>
#include <cmath>

namespace eos::skin {

namespace {
float now() {
  return static_cast<float>(ImGui::GetTime());
}
} // namespace

Box pane(const Box &window) {
  const float in = std::round(px(look() == Look::kFlightDeck ? 11 : 1));
  return {ImVec2(window.lo.x + in, window.lo.y + in), ImVec2(window.hi.x - in, window.hi.y - in)};
}

void studio(ImDrawList *draw, const Box &box, ImU32 light) {
  const float floor = std::round(box.lo.y + box.h() * 0.60f), mid = box.mid().x;
  const ImU32 dark = IM_COL32(5, 9, 19, 255),
              wall = lerp(IM_COL32(8, 14, 30, 255), light | IM_COL32_A_MASK, 0.13f);
  draw->PushClipRect(box.lo, box.hi, true);
  draw->AddRectFilledMultiColor(box.lo, ImVec2(box.hi.x, floor), dark, dark, wall, wall);
  const float glow = std::max(px(8), box.h() * 0.20f);
  draw->AddRectFilledMultiColor(
      ImVec2(box.lo.x, floor - glow),
      ImVec2(box.hi.x, floor),
      fade(light, 0),
      fade(light, 0),
      fade(light, 0.22f),
      fade(light, 0.22f));
  draw->AddRectFilledMultiColor(
      ImVec2(box.lo.x, floor),
      box.hi,
      fade(lerp(dark, light | IM_COL32_A_MASK, 0.26f), 1),
      fade(lerp(dark, light | IM_COL32_A_MASK, 0.26f), 1),
      dark,
      dark);
  draw->AddRectFilled(
      ImVec2(box.lo.x, floor - px(1)), ImVec2(box.hi.x, floor + px(1)), fade(light, 0.85f));
  // Lines to the horizon, and across, which come nearer.
  const float deep = box.hi.y - floor, step = box.w() / 9.0f;
  for (int i = -14; i <= 14; ++i) {
    const float x = static_cast<float>(i) * step;
    draw->AddLine(
        ImVec2(mid + x * 0.16f, floor),
        ImVec2(mid + x, box.hi.y),
        fade(light, 0.26f),
        std::max(1.0f, px(1.4f)));
  }
  const float run = still() ? 0.35f : std::fmod(now() * 0.10f, 1.0f);
  for (int i = 0; i < 9; ++i) {
    const float t = (static_cast<float>(i) + run) / 9.0f, y = floor + deep * t * t;
    draw->AddLine(
        ImVec2(box.lo.x, y),
        ImVec2(box.hi.x, y),
        fade(light, 0.08f + 0.26f * t),
        std::max(1.0f, px(1.4f)));
  }
  draw->PopClipRect();
}

void screenLines(ImDrawList *draw, const Box &box) {
  const float step = std::max(3.0f, std::round(px(4)));
  for (float y = box.lo.y; y < box.hi.y; y += step)
    draw->AddRectFilled(
        ImVec2(box.lo.x, y), ImVec2(box.hi.x, std::min(y + 1.0f, box.hi.y)), IM_COL32(0, 0, 0, 38));
  const ImU32 clear = IM_COL32(0, 0, 0, 0), dark = IM_COL32(0, 0, 0, 92);
  const float side = box.w() * 0.12f, end = box.h() * 0.12f;
  draw->AddRectFilledMultiColor(
      box.lo, ImVec2(box.lo.x + side, box.hi.y), dark, clear, clear, dark);
  draw->AddRectFilledMultiColor(
      ImVec2(box.hi.x - side, box.lo.y), box.hi, clear, dark, dark, clear);
  draw->AddRectFilledMultiColor(box.lo, ImVec2(box.hi.x, box.lo.y + end), dark, dark, clear, clear);
}

void emblem(ImDrawList *draw, Icon mark, ImVec2 middle, float size, ImU32 light) {
  const float r = px(size) * 0.5f;
  for (int i = 5; i > 0; --i)
    draw->AddCircleFilled(
        middle, r * (1.0f + 0.07f * static_cast<float>(i)), fade(light, 0.035f), 64);
  draw->AddCircleFilled(middle, r, IM_COL32(4, 10, 22, 226), 64);
  draw->AddCircleFilled(middle, r, fade(light, 0.12f), 64);
  draw->AddCircle(middle, r, light, 64, std::max(1.5f, px(size) * 0.022f));
  draw->AddCircle(middle, r * 0.88f, fade(light, 0.40f), 64, std::max(1.0f, px(size) * 0.008f));
  // Marks round the ring that turn slowly.
  const float turn = still() ? 0.0f : now() * 0.25f;
  for (int i = 0; i < 24; ++i) {
    const float a = turn + static_cast<float>(i) * 0.2618f, from = r * (i % 6 == 0 ? 0.90f : 0.93f);
    draw->AddLine(
        ImVec2(middle.x + std::cos(a) * from, middle.y + std::sin(a) * from),
        ImVec2(middle.x + std::cos(a) * r, middle.y + std::sin(a) * r),
        fade(light, 0.8f),
        std::max(1.0f, px(size) * 0.010f));
  }
  icon(draw, mark, middle, size * 0.52f, lerp(light | IM_COL32_A_MASK, IM_COL32_WHITE, 0.55f));
}

void meter(ImDrawList *draw, const Box &box, int steps, int lit, ImU32 light) {
  const float gap = box.w() * 0.035f,
              wide = (box.w() - gap * static_cast<float>(steps - 1)) / static_cast<float>(steps);
  for (int i = 0; i < steps; ++i) {
    const float x = box.lo.x + static_cast<float>(i) * (wide + gap),
                tall = box.h() *
        (0.28f + 0.72f * static_cast<float>(i) / static_cast<float>(std::max(1, steps - 1)));
    const ImVec2 lo(std::round(x), std::round(box.hi.y - tall)), hi(std::round(x + wide), box.hi.y);
    draw->AddRectFilled(lo, hi, IM_COL32(4, 9, 20, 235), px(3));
    if (i < lit) {
      if (i + 1 == lit)
        draw->AddRectFilled(
            ImVec2(lo.x - px(5), lo.y - px(5)),
            ImVec2(hi.x + px(5), hi.y + px(5)),
            fade(light, 0.20f),
            px(7));
      draw->AddRectFilledMultiColor(
          ImVec2(lo.x + px(2), lo.y + px(2)),
          ImVec2(hi.x - px(2), hi.y - px(2)),
          light,
          light,
          fade(light, 0.55f),
          fade(light, 0.55f));
    }
    draw->AddRect(lo, hi, fade(light, i < lit ? 0.9f : 0.30f), px(3), 0, std::max(1.0f, px(1.5f)));
  }
}

void drawGlider(ImDrawList *draw, ImVec2 ground, float wide, ImU32 tint) {
  // The picture is 13.8 units long and 6.6 high, and the ground is .11 above its lower edge.
  const float unit = wide / 13.8f, left = ground.x - wide * 0.5f, foot = ground.y + unit * 0.11f;
  for (int i = 0; i < 6; ++i) { // the shadow
    const float k = 1.0f - 0.10f * static_cast<float>(i);
    draw->AddEllipseFilled(
        ImVec2(ground.x + unit * 0.2f, ground.y + unit * 0.05f),
        ImVec2(wide * 0.50f * k, unit * 0.42f * k),
        IM_COL32(8, 8, 18, 34),
        0.0f,
        48);
  }
  picture(
      draw, textures().glider, ImVec2(left, foot - unit * 6.6f), ImVec2(left + wide, foot), tint);
}

} // namespace eos::skin
