#include "Flow.hpp"

#include <algorithm>
#include <cmath>

#include "Skin.hpp"
#include "imgui_internal.h"

namespace eos::skin {

namespace {

float distance(ImVec2 a, ImVec2 b) {
  return std::hypot(b.x - a.x, b.y - a.y);
}

// How far along the line each point is.
std::vector<float> lengths(const Line &line) {
  std::vector<float> at(line.size(), 0.0f);
  for (std::size_t i = 1; i < line.size(); ++i)
    at[i] = at[i - 1] + distance(line[i - 1], line[i]);
  return at;
}

ImVec2 across(const Line &line, std::size_t i) {
  const ImVec2 a = line[i == 0 ? 0 : i - 1], b = line[std::min(i + 1, line.size() - 1)];
  const float d = std::max(0.001f, distance(a, b));
  return ImVec2(-(b.y - a.y) / d, (b.x - a.x) / d);
}

// The colour of a stream `t` of the way from `first` to `last`, with the light of a wave that runs
// `way` px along.
ImU32 shade(ImU32 first, ImU32 last, float t, float running, float way) {
  ImVec4 colour =
      ImLerp(ImGui::ColorConvertU32ToFloat4(first), ImGui::ColorConvertU32ToFloat4(last), t);
  if (running > 0.0f) {
    const float phase = static_cast<float>(ImGui::GetTime()) * px(70), wave = px(150);
    const float crest =
        std::pow(std::max(0.0f, std::cos((way - phase) / wave * 2 * IM_PI)), 3.0f) * running;
    colour = ImVec4(
        ImLerp(colour.x, 1.0f, crest * 0.7f),
        ImLerp(colour.y, 1.0f, crest * 0.7f),
        ImLerp(colour.z, 1.0f, crest * 0.7f),
        std::min(1.0f, colour.w * (1.0f + crest)));
  }
  return ImGui::ColorConvertFloat4ToU32(colour);
}

// The triangles between the corners of a band, four at each of `n` points, from `base` on.
void joinStrips(ImDrawList *draw, int n, ImDrawIdx base) {
  for (int i = 0; i + 1 < n; ++i) {
    for (int strip = 0; strip < 3; ++strip) {
      const auto a = static_cast<ImDrawIdx>(base + i * 4 + strip),
                 b = static_cast<ImDrawIdx>(a + 1), c = static_cast<ImDrawIdx>(a + 4),
                 d = static_cast<ImDrawIdx>(a + 5);
      for (const ImDrawIdx index : {a, b, d, a, d, c})
        draw->PrimWriteIdx(index);
    }
  }
}

Line curve(ImVec2 a, ImVec2 u, ImVec2 v, ImVec2 b) {
  Line line;
  constexpr int kSteps = 36;
  for (int i = 0; i <= kSteps; ++i)
    line.push_back(ImBezierCubicCalc(a, u, v, b, static_cast<float>(i) / kSteps));
  return line;
}

} // namespace

Line sweep(ImVec2 a, ImVec2 b) {
  const float reach = std::max((b.x - a.x) * 0.5f, 1.0f);
  return curve(a, ImVec2(a.x + reach, a.y), ImVec2(b.x - reach, b.y), b);
}

Line fall(ImVec2 a, ImVec2 b) {
  return curve(
      a, ImVec2(a.x + (b.x - a.x) * 0.62f, a.y), ImVec2(b.x, b.y - (b.y - a.y) * 0.62f), b);
}

Line drop(ImVec2 a, ImVec2 b) {
  const float half = (b.y - a.y) * 0.5f;
  return curve(a, ImVec2(a.x, a.y + half), ImVec2(b.x, b.y - half), b);
}

Line pipe(const std::vector<ImVec2> &corners, float radius) {
  Line line;
  if (corners.empty())
    return line;
  line.push_back(corners.front());
  for (std::size_t i = 1; i + 1 < corners.size(); ++i) {
    const ImVec2 a = corners[i - 1], b = corners[i], c = corners[i + 1];
    const float ab = distance(a, b), bc = distance(b, c);
    if (ab < 1.0f || bc < 1.0f)
      continue;
    const float r = std::min({radius, ab * 0.5f, bc * 0.5f});
    const ImVec2 p(b.x + (a.x - b.x) / ab * r, b.y + (a.y - b.y) / ab * r),
        q(b.x + (c.x - b.x) / bc * r, b.y + (c.y - b.y) / bc * r);
    // Close to a quarter of a circle.
    constexpr float kRound = 0.5523f;
    const ImVec2 u(p.x + (b.x - p.x) * kRound, p.y + (b.y - p.y) * kRound),
        v(q.x + (b.x - q.x) * kRound, q.y + (b.y - q.y) * kRound);
    for (int k = 0; k <= 14; ++k)
      line.push_back(ImBezierCubicCalc(p, u, v, q, static_cast<float>(k) / 14.0f));
  }
  line.push_back(corners.back());
  return line;
}

Line spaced(const Line &line, float step) {
  Line out;
  if (line.empty())
    return out;
  out.push_back(line.front());
  for (std::size_t i = 1; i < line.size(); ++i) {
    const float d = distance(line[i - 1], line[i]);
    const int parts = std::max(1, static_cast<int>(d / step));
    if (d < 0.01f)
      continue;
    for (int k = 1; k <= parts; ++k)
      out.push_back(
          ImLerp(line[i - 1], line[i], static_cast<float>(k) / static_cast<float>(parts)));
  }
  return out;
}

float length(const Line &line) {
  return line.empty() ? 0.0f : lengths(line).back();
}

void stream(
    ImDrawList *draw,
    const Line &line,
    float from,
    float to,
    ImU32 first,
    ImU32 last,
    float running,
    float start) {
  const auto n = static_cast<int>(line.size());
  if (n < 2)
    return;
  const auto at = lengths(line);
  const float all = std::max(1.0f, at.back());
  const ImVec2 white = draw->_Data->TexUvWhitePixel;
  // Four corners at each point: the band, and a pixel at each side where it fades out.
  draw->PrimReserve((n - 1) * 18, n * 4);
  const auto base = static_cast<ImDrawIdx>(draw->_VtxCurrentIdx);
  for (int i = 0; i < n; ++i) {
    const auto k = static_cast<std::size_t>(i);
    const float t = at[k] / all;
    const ImVec2 side = across(line, k);
    const float half = std::max(0.35f, ImLerp(from, to, t) * 0.5f);
    const ImU32 full = shade(first, last, t, running, at[k] + start),
                none = full & ~IM_COL32_A_MASK;
    const ImVec2 &p = line[k];
    draw->PrimWriteVtx(
        ImVec2(p.x + side.x * (half + 0.5f), p.y + side.y * (half + 0.5f)), white, none);
    draw->PrimWriteVtx(
        ImVec2(p.x + side.x * (half - 0.5f), p.y + side.y * (half - 0.5f)), white, full);
    draw->PrimWriteVtx(
        ImVec2(p.x - side.x * (half - 0.5f), p.y - side.y * (half - 0.5f)), white, full);
    draw->PrimWriteVtx(
        ImVec2(p.x - side.x * (half + 0.5f), p.y - side.y * (half + 0.5f)), white, none);
  }
  joinStrips(draw, n, base);
}

void ribbon(
    ImDrawList *draw,
    const Line &upper,
    const Line &lower,
    ImU32 first,
    ImU32 last,
    float running,
    float start) {
  const auto n = static_cast<int>(std::min(upper.size(), lower.size()));
  if (n < 2)
    return;
  Line middle;
  for (std::size_t i = 0; i < static_cast<std::size_t>(n); ++i)
    middle.push_back(ImVec2(upper[i].x, (upper[i].y + lower[i].y) * 0.5f));
  const auto at = lengths(middle);
  const float all = std::max(1.0f, at.back());
  const ImVec2 white = draw->_Data->TexUvWhitePixel;
  // Half of the pixel in which an edge fades out: measured up and down it is longer where the edge
  // is steep.
  const auto soft = [n](const Line &edge, std::size_t i) {
    const ImVec2 a = edge[i == 0 ? 0 : i - 1],
                 b = edge[std::min(i + 1, static_cast<std::size_t>(n) - 1)];
    const float slope = (b.y - a.y) / std::max(0.001f, b.x - a.x);
    return 0.5f * std::sqrt(1.0f + slope * slope);
  };
  draw->PrimReserve((n - 1) * 18, n * 4);
  const auto base = static_cast<ImDrawIdx>(draw->_VtxCurrentIdx);
  for (std::size_t k = 0; k < static_cast<std::size_t>(n); ++k) {
    const ImU32 full = shade(first, last, at[k] / all, running, at[k] + start),
                none = full & ~IM_COL32_A_MASK;
    const float x = upper[k].x, top = upper[k].y, bottom = std::max(lower[k].y, top),
                up = soft(upper, k), down = soft(lower, k), mid = (top + bottom) * 0.5f;
    draw->PrimWriteVtx(ImVec2(x, top - up), white, none);
    draw->PrimWriteVtx(ImVec2(x, std::min(top + up, mid)), white, full);
    draw->PrimWriteVtx(ImVec2(x, std::max(bottom - down, mid)), white, full);
    draw->PrimWriteVtx(ImVec2(x, bottom + down), white, none);
  }
  joinStrips(draw, n, base);
}

void beam(
    ImDrawList *draw,
    const Line &line,
    float width,
    ImU32 colour,
    float strength,
    const std::vector<ImU32> &pulses) {
  if (line.size() < 2 || strength <= 0.0f)
    return;
  const ImU32 light = lerp(colour, IM_COL32_WHITE, 0.45f);
  // A shadow first, or the glow is lost over clouds.
  stream(
      draw,
      line,
      width * 5,
      width * 5,
      fade(IM_COL32(0, 3, 12, 130), strength),
      fade(IM_COL32(0, 3, 12, 130), strength));
  stream(
      draw,
      line,
      width * 7,
      width * 7,
      fade(colour, 0.10f * strength),
      fade(colour, 0.10f * strength));
  stream(
      draw,
      line,
      width * 3,
      width * 3,
      fade(colour, 0.30f * strength),
      fade(colour, 0.30f * strength));
  stream(draw, line, width, width, fade(light, 0.95f * strength), fade(light, 0.95f * strength));
  if (pulses.empty())
    return;
  const auto at = lengths(line);
  const double run = ImGui::GetTime() * 0.32 +
      std::fmod(line.front().y * 0.0137 + line.back().y * 0.0071, 1.0); // not all in step
  for (std::size_t i = 0; i < pulses.size(); ++i) {
    const float t = static_cast<float>(std::fmod(
                        run + static_cast<double>(i) / static_cast<double>(pulses.size()), 1.0)) *
        at.back();
    const auto next =
        static_cast<std::size_t>(std::upper_bound(at.begin() + 1, at.end() - 1, t) - at.begin());
    const float part = (t - at[next - 1]) / std::max(0.001f, at[next] - at[next - 1]);
    const ImVec2 p = ImLerp(line[next - 1], line[next], part);
    draw->AddCircleFilled(p, width * 4.6f, fade(pulses[i], 0.24f * strength));
    draw->AddCircleFilled(p, width * 2.7f, fade(pulses[i], 0.75f * strength));
    draw->AddCircleFilled(p, width * 1.35f, fade(IM_COL32_WHITE, strength));
  }
}

void dashes(ImDrawList *draw, const Line &line, float width, ImU32 colour) {
  const auto at = lengths(line);
  const float on = px(9), step = px(17);
  std::size_t k = 1;
  const auto point = [&](float t) {
    while (k + 1 < at.size() && at[k] < t)
      ++k;
    return ImLerp(
        line[k - 1],
        line[k],
        std::clamp((t - at[k - 1]) / std::max(0.001f, at[k] - at[k - 1]), 0.0f, 1.0f));
  };
  if (line.size() < 2)
    return;
  for (float t = 0.0f; t < at.back(); t += step) {
    const ImVec2 a = point(t), b = point(std::min(t + on, at.back()));
    draw->AddLine(a, b, IM_COL32(0, 4, 12, 120), width * 2.4f);
    draw->AddLine(a, b, colour, width);
  }
}

void tube(ImDrawList *draw, const Line &line, float width, ImU32 colour, float strength) {
  const bool metal = look() == Look::kFlightDeck;
  const ImU32 edge = metal ? IM_COL32(12, 15, 16, 255) : IM_COL32(3, 14, 26, 230);
  const ImU32 wall = metal ? IM_COL32(118, 128, 131, 255) : IM_COL32(29, 100, 136, 255);
  stream(draw, line, width + px(3), width + px(3), edge, edge);
  stream(draw, line, width, width, wall, wall);
  stream(
      draw, line, width - px(4), width - px(4), IM_COL32(3, 8, 14, 255), IM_COL32(3, 8, 14, 255));
  if (strength > 0.0f)
    stream(
        draw,
        line,
        width - px(6),
        width - px(6),
        fade(colour, strength),
        fade(colour, strength),
        1.0f);
}

void collar(ImDrawList *draw, ImVec2 at, float high) {
  const bool metal = look() == Look::kFlightDeck;
  const float half = px(5), up = high * 0.5f, in = std::max(1.0f, px(1.2f));
  draw->AddRectFilled(
      ImVec2(at.x - half - in, at.y - up - in),
      ImVec2(at.x + half + in, at.y + up + in),
      metal ? IM_COL32(10, 13, 14, 255) : IM_COL32(3, 14, 26, 255),
      px(3));
  const ImU32 light = metal ? IM_COL32(176, 186, 188, 255) : IM_COL32(98, 216, 255, 255),
              dark = metal ? IM_COL32(92, 102, 104, 255) : IM_COL32(29, 100, 136, 255);
  draw->AddRectFilledMultiColor(
      ImVec2(at.x - half, at.y - up), ImVec2(at.x + half, at.y + up), light, dark, dark, light);
}

void socket(ImDrawList *draw, ImVec2 at, ImU32 colour, float strength) {
  const float r = px(8);
  draw->AddCircleFilled(at, r + px(2), IM_COL32(4, 8, 14, 255));
  draw->AddCircle(
      at,
      r + px(1),
      look() == Look::kFlightDeck ? IM_COL32(150, 158, 160, 255) : fade(colours().accent, 0.8f),
      0,
      std::max(1.0f, px(1.6f)));
  if (strength <= 0.0f) {
    draw->AddCircleFilled(at, px(3), IM_COL32(60, 70, 82, 255));
    return;
  }
  draw->AddCircleFilled(at, r * 1.9f, fade(colour, 0.20f * strength));
  draw->AddCircleFilled(at, r * 0.78f, fade(colour, 0.35f + 0.65f * strength));
  draw->AddCircleFilled(
      at, r * 0.40f, fade(lerp(colour, IM_COL32_WHITE, 0.7f), 0.35f + 0.65f * strength));
}

} // namespace eos::skin
