#include "PlaceChoice.hpp"

#include <algorithm>

#include "../../game/queries/Texts.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace q = eos::game::queries;
using namespace skin;

void placeChoice(
    const std::vector<PlaceOption> &options,
    const std::vector<std::string> &planets,
    std::size_t &planet,
    std::size_t &body,
    const Box &box,
    const std::function<std::string(std::size_t)> &mark) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, Piece::kInset, box.lo, box.hi);
  const float in = px(8), gap = px(5), high = px(88);
  const float step =
      (box.w() - 2 * in + gap) / static_cast<float>(std::max<std::size_t>(planets.size(), 1));
  std::vector<const PlaceOption *> places;
  for (std::size_t p = 0; p < planets.size(); ++p) {
    const Box one{
        ImVec2(box.lo.x + in + static_cast<float>(p) * step, box.lo.y + in),
        ImVec2(box.lo.x + in + static_cast<float>(p + 1) * step - gap, box.lo.y + in + high)};
    const PlaceOption *first = nullptr, *refused = nullptr;
    for (const auto &option : options) {
      if (option.planet != p)
        continue;
      if (p == planet)
        places.push_back(&option);
      if (option.allowed && first == nullptr)
        first = &option;
      if (!option.allowed && refused == nullptr)
        refused = &option;
    }
    const bool on = p == planet, open = first != nullptr;
    const auto state = hit(planets[p] + "##newworld", one.lo, one.hi, open);
    if (state.pressed && !on) {
      planet = p;
      body = first->body;
    }
    if (!open && refused != nullptr && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
      ImGui::SetTooltip("%s", refused->reason.c_str());
    if (on || state.hovered) {
      draw->AddRectFilled(one.lo, one.hi, fade(c.accent, on ? 0.20f : 0.08f), px(4));
      if (on)
        draw->AddRect(one.lo, one.hi, c.accent, px(4), 0, std::max(1.0f, px(2)));
    }
    drawGlobe(
        draw,
        p,
        ImVec2(one.mid().x, one.lo.y + px(35)),
        px(p == 8       ? 26
               : p == 0 ? 32
                        : 44),
        open ? IM_COL32_WHITE : IM_COL32(96, 104, 120, 255));
    fitText(
        draw,
        on ? Face::kBold : Face::kBody,
        18,
        ImVec2(one.mid().x, one.hi.y - px(14)),
        on         ? c.accent
            : open ? c.glass
                   : fade(c.glassDim, 0.6f),
        planets[p],
        one.w() - px(4),
        0.5f);
    if (mark)
      text(
          draw,
          Face::kFigures,
          17,
          ImVec2(one.hi.x - px(6), one.lo.y + px(13)),
          on ? c.accent : c.glassDim,
          mark(p),
          1);
  }

  const float top = box.lo.y + in + high + px(8), left = box.lo.x + in, right = box.hi.x - in;
  const std::size_t rows = places.size() > 7 ? 2 : 1,
                    across = rows == 2 ? (places.size() + 1) / 2
                                       : std::max<std::size_t>(places.size(), 4);
  const float tall = px(rows == 2 ? 32 : 38),
              wide = std::min(
                  px(190),
                  (right - left - gap * static_cast<float>(across - 1)) /
                      static_cast<float>(across));
  std::string about;
  for (std::size_t i = 0; i < places.size(); ++i) {
    const auto &option = *places[i];
    const ImVec2 lo(
        left + static_cast<float>(i % across) * (wide + gap),
        top + static_cast<float>(i / across) * (tall + gap)),
        hi(lo.x + wide, lo.y + tall);
    const bool on = option.body == body;
    if (segment(option.name + "##newplace", lo, hi, on, c.accent, option.allowed, 18))
      body = option.body;
    if (!option.allowed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
      ImGui::SetTooltip("%s", option.reason.c_str());
    if (on) {
      const auto own = q::libraryText("location:" + std::to_string(option.planet), option.body);
      const auto orbit = q::libraryText("orbit", option.planet);
      about = !own.empty() ? std::string(own.front())
          : !orbit.empty() ? std::string(orbit.front())
                           : std::string();
    }
  }
  const float below = top + static_cast<float>(rows) * (tall + gap) - gap;
  if (box.h() >= px(placesHigh(true)) - 1)
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(4), (below + box.hi.y - px(2)) * 0.5f),
        c.glassDim,
        about,
        right - left - px(8));
}

} // namespace eos::frontend
